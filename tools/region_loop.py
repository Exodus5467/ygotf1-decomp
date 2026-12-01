#!/usr/bin/env python3
"""Let the real JP build decide which src/ files stay C (fills config/jp/auto_asm.txt).

usage: region_loop.py --us DIR --jp DIR [--offset-check off|sized|strict] [-j N] [--max-iter N] [MODULE ...]
       region_loop.py --selftest

Run it from a checkout where `make VERSION=jp` works (under WSL, not on /mnt/w). Each round:
  1. tools/region_gen.py (offset check off by default: the build decides) -> symbols/jp, config/jp/ranges.json; tools/link_map.py;
     tools/splat_config.py -> config/jp/<m>.yaml, for the modules still open;
  2. `make VERSION=jp MODULE=<m> check` for each open module (in parallel, from a clean split);
  3. a module that does not match is read for culprits, each added to config/jp/auto_asm.txt with the reason:
     * a differing word of a PROGBITS section -> the src file whose JP segment holds that address
       (.text: `c` subsegment `<file>` or `<file>_gcc`; .data: `.data` subsegment `<file>` / `<file>__rodata<k>`);
     * a psp-ld `undefined reference` / `multiple definition` -> the file of each `build/jp/src/<m>/<file>.c.o`
       named in that message.
Rounds repeat until every open module matches or a round finds no culprit (then it stops and prints the failure).
A file that tools/region_gen.py already rejects never reaches the build; tools/region_gen.py reads auto_asm.txt the
way it reads force_asm.txt. Stdlib only."""
import argparse
import concurrent.futures as cf
import os
import re
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from compare_sections import sections  # noqa: E402

AUTO = "config/jp/auto_asm.txt"
OBJ = re.compile(r"build/jp/src/(\w+)/(\w+)\.c\.o")
LINKERR = re.compile(r"undefined reference|multiple definition|first defined here")


def segments(yaml):
    """[(vram, type, name)] of the code segment's subsegments (single LOAD segment: vram = off - start + vram0)."""
    start = vram0 = None
    out = []
    for line in open(yaml):
        m = re.match(r"\s*start:\s*0x([0-9A-Fa-f]+)", line)
        if m and start is None:
            start = int(m.group(1), 16)
        m = re.match(r"\s*vram:\s*0x([0-9A-Fa-f]+)", line)
        if m and vram0 is None:
            vram0 = int(m.group(1), 16)
        m = re.match(r"\s*-\s*\[0x([0-9A-Fa-f]+),\s*([\w.]+),\s*(\w+)\]", line)
        if m and start is not None and vram0 is not None:
            out.append((int(m.group(1), 16) - start + vram0, m.group(2), m.group(3)))
        m = re.match(r"\s*-\s*\{\s*start:.*type:\s*([\w.]+),\s*vram:\s*0x([0-9A-Fa-f]+),\s*name:\s*(\w+)", line)
        if m:
            out.append((int(m.group(2), 16), m.group(1), m.group(3)))
    out.sort()
    return out


def owner(segs, addr):
    """src file name owning addr in the JP build, or None (asm / bin / data pieces)."""
    lo, hi = 0, len(segs)
    while lo < hi:
        mid = (lo + hi) // 2
        if segs[mid][0] <= addr:
            lo = mid + 1
        else:
            hi = mid
    if not lo:
        return None
    _, typ, name = segs[lo - 1]
    if typ in ("c", ".data", ".bss"):
        return re.sub(r"__rodata\d*$", "", name)
    return None


def diff_words(orig, new):
    """[(section, vram, orig word, new word)] for every differing word of the PROGBITS sections."""
    o, n = sections(orig), sections(new)
    out = []
    for name, (vram, od) in o.items():
        nd = next((d[vram - v:vram - v + len(od)] for v, d in n.values() if v <= vram < v + len(d)), b"")
        for i in range(0, len(od), 4):
            if od[i:i + 4] != nd[i:i + 4]:
                a = struct.unpack("<I", od[i:i + 4])[0] if len(od[i:i + 4]) == 4 else 0
                b = struct.unpack("<I", nd[i:i + 4])[0] if len(nd[i:i + 4]) == 4 else 0
                out.append((name, vram + i, a, b))
    return out


def elf_symbols(path):
    """{name: value} of the defined symbols of an ELF32-LE file."""
    d = open(path, "rb").read()
    shoff = struct.unpack_from("<I", d, 0x20)[0]
    n = struct.unpack_from("<H", d, 0x30)[0]
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * 40) for i in range(n)]
    out = {}
    for s in secs:
        if s[1] != 2:  # SHT_SYMTAB
            continue
        strtab = secs[s[6]][4]
        for o in range(s[4], s[4] + s[5], 16):
            nm, val, _, _, _, shndx = struct.unpack_from("<IIIBBH", d, o)
            if nm and shndx:
                out[d[strtab + nm:d.index(b"\0", strtab + nm)].decode(errors="replace")] = val
    return out


def first_shift(mod, new, segs):
    """(file, why) when the rebuilt ELF places a symbol of symbols/jp/<mod>.txt elsewhere: everything after a
    wrongly sized object moves, so only the object before the first moved symbol is to blame."""
    got = elf_symbols(new)
    want = []
    for line in open(f"symbols/jp/{mod}.txt", encoding="utf8", errors="replace"):
        m = re.match(r"(\w+)\s*=\s*0x([0-9A-Fa-f]+);\s*//\s*type:(func|data)", line)
        if m and m.group(1) in got and " alias" not in line:
            want.append((int(m.group(2), 16), m.group(1)))
    want.sort()
    prev = None
    for a, nm in want:
        if got[nm] != a:
            for cand in ([prev] if prev is not None else []) + [a]:
                f = owner(segs, cand)
                if f:
                    return f, f"{nm} placed at {got[nm]:#010x}, expected {a:#010x} (object size)"
            return None, f"{nm} placed at {got[nm]:#010x}, expected {a:#010x}"
        prev = a
    return None, None


def culprits(mod, log, yaml, orig, new):
    """{file: reason} that explain a failed build of mod, and a list of what could not be attributed."""
    found, loose = {}, []
    lines = log.splitlines()
    for i, line in enumerate(lines):
        if not LINKERR.search(line):
            continue
        ctx = line + " " + (lines[i - 1] if i else "")
        sym = re.search(r"(?:reference to|definition of) [`']([^'`]+)'", line)
        objs = [f for m_, f in OBJ.findall(ctx) if m_ == mod]
        for f in objs:
            kind = "undefined" if "undefined" in line else "multiple definition"
            found.setdefault(f, f"link: {kind} {sym.group(1) if sym else '?'}")
        if not objs:
            loose.append(line.strip())
    if found or loose:
        return found, loose
    if not os.path.exists(new):
        return found, [x for x in lines[-5:]]
    segs = segments(yaml)
    f, why = first_shift(mod, new, segs)
    if f:
        return {f: "layout: " + why}, []
    if why:
        loose.append(why)
    for sec, a, wo, wn in diff_words(orig, new):
        f = owner(segs, a)
        if f:
            found.setdefault(f, f"{sec} {a:#010x} orig {wo:08x} rebuilt {wn:08x}")
        else:
            loose.append(f"{sec} {a:#010x} orig {wo:08x} rebuilt {wn:08x} (no C owner)")
    return found, loose


def run(cmd, **kw):
    return subprocess.run(cmd, shell=isinstance(cmd, str), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          text=True, **kw)


def build(mod, jobs):
    for p in (f"asm/jp/{mod}", f"build/jp/asm/{mod}"):
        shutil.rmtree(p, ignore_errors=True)
    for p in (f"build/jp/{mod}.ld", f"build/jp/{mod}.rebuilt.elf"):
        if os.path.exists(p):
            os.remove(p)
    r = run(["make", f"-j{jobs}", "--no-print-directory", "VERSION=jp", f"MODULE={mod}", "check"])
    ok = r.returncode == 0 and r.stdout.rstrip().endswith("MATCH")
    return mod, ok, r.stdout


def generate(a, mods):
    r = run([sys.executable, "tools/region_gen.py", "--us", a.us, "--jp", a.jp,
             "--offset-check", a.offset_check] + mods)
    if r.returncode:
        sys.exit("region_gen failed:\n" + r.stdout)
    run([sys.executable, "tools/link_map.py", "build/jp/elf", "symbols/jp", "tools/psp_nids.txt"])
    for m in mods:
        r = run([sys.executable, "tools/splat_config.py", m], env=dict(os.environ, VERSION="jp"))
        if r.returncode:
            sys.exit(f"splat_config {m} failed:\n" + r.stdout)
        open(f"config/jp/{m}.yaml", "w", newline="\n").write(r.stdout)


def add_auto(entries):
    have = set()
    if os.path.exists(AUTO):
        have = {ln.split("  ")[0].strip() for ln in open(AUTO, encoding="utf8") if ln.strip() and ln[0] != "#"}
    new = not os.path.exists(AUTO)
    with open(AUTO, "a", encoding="utf8", newline="\n") as f:
        if new:
            f.write("# module/file  reason  -- written by tools/region_loop.py: the JP build of this file as C differs\n")
        for k, why in entries:
            if k not in have:
                f.write(f"{k}  {why}\n")
                have.add(k)


def selftest():
    import tempfile
    y = os.path.join(tempfile.mkdtemp(), "t.yaml")
    open(y, "w").write("segments:\n  - name: m\n    type: code\n    start: 0x60\n    vram: 0x8804000\n"
                       "    subsegments:\n      - [0x60, asm, text_0]\n      - [0x100, c, foo]\n"
                       "      - [0x200, asm, foo_asm_08804300]\n      - [0x300, c, foo]\n      - [0x400, asm, text_1]\n"
                       "      - [0x500, .data, foo__rodata1]\n      - [0x600, data, data_1]\n"
                       "      - { start: 0x700, type: .bss, vram: 0x8805000, name: bar }\n")
    s = segments(y)
    assert owner(s, 0x08804000) is None
    assert owner(s, 0x08804000 + 0x100 - 0x60) == "foo"
    assert owner(s, 0x08804000 + 0x1FC - 0x60) == "foo"
    assert owner(s, 0x08804000 + 0x200 - 0x60) is None
    assert owner(s, 0x08804000 + 0x504 - 0x60) == "foo"
    assert owner(s, 0x08805004) == "bar"
    log = ("psp-ld: build/jp/src/libx/aa.c.o: in function `f':\n(.text+0x8): undefined reference to `g'\n"
           "psp-ld: build/jp/src/libx/bb.c.o:(.data+0x0): multiple definition of `h'; "
           "build/jp/asm/libx/text_0.s.o:(.data+0x0): first defined here\n")
    f, loose = culprits("libx", log, y, None, None)
    assert f == {"aa": "link: undefined g", "bb": "link: multiple definition h"} and not loose, (f, loose)
    print("selftest OK")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--us")
    ap.add_argument("--jp")
    ap.add_argument("--offset-check", default="off", choices=("strict", "sized", "off"))
    ap.add_argument("-j", type=int, default=6, help="modules built at the same time")
    ap.add_argument("--make-j", type=int, default=4)
    ap.add_argument("--max-iter", type=int, default=30)
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("modules", nargs="*")
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not (a.us and a.jp):
        ap.error("--us and --jp required")
    mods = a.modules or sorted(f[:-4] for f in os.listdir("symbols/us") if f.endswith(".txt"))
    # biggest first, so the long builds start early
    mods.sort(key=lambda m: -os.path.getsize(f"build/jp/elf/{m}.elf"))
    open_ = list(mods)
    for it in range(1, a.max_iter + 1):
        generate(a, open_)
        print(f"round {it}: building {len(open_)} module(s)", flush=True)
        with cf.ThreadPoolExecutor(a.j) as ex:
            res = list(ex.map(lambda m: build(m, a.make_j), open_))
        still, stuck = [], []
        for mod, ok, log in res:
            if ok:
                print(f"  {mod}: MATCH", flush=True)
                continue
            found, loose = culprits(mod, log, f"config/jp/{mod}.yaml", f"build/jp/elf/{mod}.elf",
                                    f"build/jp/{mod}.rebuilt.elf")
            for k, why in sorted(found.items()):
                print(f"  {mod}: asm {k}  ({why})", flush=True)
            if loose:
                print(f"  {mod}: {len(loose)} unattributed: " + " | ".join(loose[:4]), flush=True)
            add_auto([(f"{mod}/{k}", why) for k, why in sorted(found.items())])
            (still if found else stuck).append(mod)
            if not found:
                open(f"build/jp/{mod}.loop.log", "w").write(log)
        if stuck:
            print("no culprit found for: " + " ".join(stuck) + " (logs in build/jp/<m>.loop.log)")
            return 1
        if not still:
            print("all modules MATCH")
            return 0
        open_ = still
    print("max rounds reached: " + " ".join(open_))
    return 1


if __name__ == "__main__":
    sys.exit(main())
