#!/usr/bin/env python3
"""Compile one reconstructed C file and compare every function of its `// @range` against the original
module bytes (relocated fields masked, see mwcc_check.py). Function names come from symbols/<m>.txt.
usage: check_file.py MODULE src/MODULE/file.c [--flags "..."]   (exit 0 when every function matches)
VERSION=jp|us|eu (default jp): -DVERSION, that version's ELF and function addresses (symbols/<version>/<m>.txt, same names
as symbols/us, which says which functions a file defines)."""
import os, re, struct, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import version as V
from mwcc_check import object_function, BASE, SEG, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16, elf_sections

if sys.argv[1:] == ["--selftest"]:  # GCC-track range lookup: every BOOT `@cc gcc` file is named by some `@gcc` range
    sys.argv[1:] = ["BOOT", "--selftest"]
module, src = sys.argv[1], sys.argv[2]
jp = V.VERSION != "us"  # derived version: addresses from its own table
flags = sys.argv[sys.argv.index("--flags") + 1] if "--flags" in sys.argv else "-O4,p -sdatathreshold 0 -i include"
flags += " " + V.CFLAGS
GCC = re.compile(r"//\s*@gcc\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)(?:[ \t]+(\w+))?")


def gcc_ranges(src, module):
    """A GCC-track file (`// @cc gcc`, no `@range`) covers the `// @gcc lo-hi [name]` ranges of the other files of
    its module that name it (no name: the range belongs to <that file>_gcc.c), as in tools/region_gen.py."""
    me = os.path.basename(src)[:-2]
    out = []
    for p in sorted(os.listdir(f"src/{module}")):
        if p.endswith(".c"):
            for g in GCC.finditer(open(f"src/{module}/{p}").read()):
                if (g.group(3) or p[:-2] + "_gcc") == me:
                    out.append((int(g.group(1), 16), int(g.group(2), 16)))
    return out


if src == "--selftest":
    gcc = [p for p in sorted(os.listdir("src/BOOT")) if p.endswith(".c")
           and re.search(r"^// @cc gcc", open(f"src/BOOT/{p}").read(), re.M)
           and not re.search(r"//\s*@range\s", open(f"src/BOOT/{p}").read())]
    empty = [p for p in gcc if not gcc_ranges(f"src/BOOT/{p}", "BOOT")]
    print(f"selftest: {len(gcc) - len(empty)}/{len(gcc)} GCC-track BOOT files have @gcc ranges", *empty)
    sys.exit(1 if empty or not gcc else 0)
text = open(src).read()
rng = re.search(r"//\s*@range\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", text)
if rng:
    ranges = [(int(rng.group(1), 16), int(rng.group(2), 16))]
elif re.search(r"^// @cc gcc", text, re.M):
    ranges = gcc_ranges(src, module)
else:
    sys.exit(f"{src}: no // @range and not a // @cc gcc file")
asm = [(int(a, 16), int(b, 16)) for a, b in re.findall(r"//\s*@asm\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", text)]
asm += [(int(g.group(1), 16), int(g.group(2), 16)) for g in GCC.finditer(text)]  # @gcc: in the GCC companion
FUNC = re.compile(r"^(\w+)\s*=\s*(0x[0-9A-Fa-f]+);\s*//\s*type:func", re.M)
funcs = sorted((int(m.group(2), 16), m.group(1)) for m in FUNC.finditer(open(f"symbols/us/{module}.txt").read())
               if any(lo <= int(m.group(2), 16) < hi for lo, hi in ranges)
               and not any(a <= int(m.group(2), 16) < b for a, b in asm))
if jp:  # same names at this version's addresses (a function that does not exist there is skipped)
    jaddr = {m.group(1): int(m.group(2), 16) for m in FUNC.finditer(open(f"{V.SYMDIR}/{module}.txt").read())}
    funcs = [(jaddr[n], n) for a, n in funcs if n in jaddr]
obj = f"build/{os.path.basename(src)[:-2]}.check.o"
r = subprocess.run(["tools/mwcc.sh", *flags.split(), "-c", src, "-o", obj], capture_output=True, text=True)
if r.returncode:
    print(r.stdout, r.stderr); sys.exit("compile failed")
orig = open(f"{V.ELFDIR}/{module}.elf", "rb").read()
_, secs = elf_sections(orig)
bad = 0
for addr, name in funcs:
    try:
        code, relocs = object_function(obj, name)
    except SystemExit:
        print(f"??  {name:28s} not in object"); bad += 1; continue
    t0 = next((s for s in secs if s[1] == 1 and s[3] <= addr < s[3] + s[5]), None)
    o = t0[4] + addr - t0[3] if t0 else addr - BASE + SEG
    want = orig[o: o + len(code)]
    d = 0
    for k in range(0, len(code), 4):
        w, v = struct.unpack_from("<I", code, k)[0], struct.unpack_from("<I", want, k)[0]
        t = relocs.get(k)
        ok = (w >> 26) == (v >> 26) if t == R_MIPS_26 else (w >> 16) == (v >> 16) if t in (R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16) else w == v
        d += not ok
    bad += d > 0
    print(f"{'OK ' if not d else 'BAD'} {name:28s} {addr:#010x} {len(code):5d} B" + ("" if not d else f"  {d} words differ"))
print(f"{len(funcs) - bad}/{len(funcs)} functions match")
sys.exit(1 if bad else 0)
