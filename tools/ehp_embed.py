#!/usr/bin/env python3
"""Find the EHP archives embedded in BOOT.elf and check that ehppack rebuilds them byte for byte.

The original build linked these in with `ld -r -b binary` (symbols `_binary_<file>_bin`).
This tool scans the BOOT image for EHP headers instead of trusting a symbol table, so it works
for every version; names are looked up in symbols/<v>/BOOT.txt by address when available.

usage: ehp_embed.py [--version jp|us|eu] list
       ehp_embed.py [--version jp|us|eu] verify          unpack + repack each blob with ehppack, compare bytes
       ehp_embed.py [--version jp|us|eu] extract OUT     write OUT/<name>.ehp and OUT/<name>/ (loose files)
       ehp_embed.py [--version jp|us|eu] repack DIR [OUT]  pack DIR/<name>/ of each blob into OUT/<name>.bin (default build/<v>/ehp: the Makefile links
                                                 those in place of the carved assets/<v>/BOOT/<name>.bin)
       ehp_embed.py selftest                             no ISO needed

ehppack: tools/ext/ehppack (`make ehppack` builds it from ext/ehppack/ehppack/ehppack.cpp, xan1242's tool).
Override with --ehppack or $EHPPACK.
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HDR = re.compile(rb"EHP[\x01-\x03].{4}NOT ", re.S)


def load_image(path):
    """[(vaddr, bytes)] of the PT_LOAD segments of a 32-bit LE ELF."""
    d = open(path, "rb").read()
    if d[:4] != b"\x7fELF":
        raise SystemExit(f"{path}: not an ELF")
    phoff, = struct.unpack_from("<I", d, 28)
    phentsize, phnum = struct.unpack_from("<HH", d, 42)
    segs = []
    for i in range(phnum):
        t, off, va, _pa, fsz, _msz, _fl, _al = struct.unpack_from("<8I", d, phoff + i * phentsize)
        if t == 1:
            segs.append((va, d[off:off + fsz]))
    return segs


def scan(segs):
    """[(vaddr, bytes)] of every EHP found (outermost only)."""
    found = []
    for va, img in segs:
        pos = 0
        while True:
            m = HDR.search(img, pos)
            if not m:
                break
            o = m.start()
            total, count = struct.unpack_from("<II", img, o + 4)[0], struct.unpack_from("<I", img, o + 12)[0]
            if (va + o) % 4 == 0 and 16 + 8 * count <= total <= len(img) - o and 0 < count < 100000:
                found.append((va + o, img[o:o + total]))
                pos = o + total
            else:
                pos = o + 1
    return found


def names(version):
    """{addr: symbol} of the data symbols in symbols/<v>/BOOT.txt."""
    out = {}
    p = os.path.join(ROOT, "symbols", version, "BOOT.txt")
    if os.path.exists(p):
        for line in open(p, encoding="utf-8", errors="replace"):
            m = re.match(r"\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+);", line)
            if m and "type:data" in line:
                alias = re.search(r"\bus:(\w+)", line)  # JP rows carry the US name; use it so all versions agree
                out.setdefault(int(m.group(2), 16), alias.group(1) if alias else m.group(1))
    return out


# An embedded EHP is named by the files in it (the same in every version); an unknown one falls back to its symbol.
EHP_BY_FILE = [("loading.ehf", "pack_loading"), ("window01.gim", "pack_sysgfx"), ("RCP000.ydc", "pack_recipes"),
               ("chr_name_e.bin", "pack_chr_name"), ("sysmsg_e.bin", "pack_sysmsg")]


def ehp_name(data):
    import ehp
    files = {n for n, _, _ in ehp.parse(data)}
    return next((n for f, n in EHP_BY_FILE if f in files), None)


def scan_raw(segs, ehps):
    """[(name, vaddr, bytes, kind)] of the non-EHP blobs: the GIM that EhfTex falls back to and the SHDS sound bank config."""
    out = []
    inside = lambda a: any(x <= a < x + len(b) for x, b in ehps)
    for va, img in segs:
        for m in re.finditer(rb"MIG\.00\.1PSP\0", img):
            a = va + m.start()
            if a % 4 == 0 and not inside(a):  # the root block (id 2) at +0x10 spans the whole file
                out.append(("ehf_default_gim", a, img[m.start():m.start() + 16 + struct.unpack_from("<I", img, m.start() + 20)[0]], "gim"))
        for m in re.finditer(rb"SHDS\0\0\0\0\x24\0\0\0", img):
            a = va + m.start()
            end = img.find(b"SHDE", m.start())  # the bank ends with an SHDE tag
            if a % 4 == 0 and not inside(a) and end > 0:
                out.append(("snd_bank_cfg", a, img[m.start():end + 4], "shds"))
    return out


def embedded_from(elf, version):
    """[(name, vaddr, bytes, kind)] of every blob BOOT links in with `ld -r -b binary`, by address; kind: ehp|gim|shds."""
    segs = load_image(elf)
    nm = names(version)
    ehps = scan(segs)
    out = [(ehp_name(d) or re.sub(r"^_binary_|_bin$", "", nm.get(va, f"ehp_{va:08X}")), va, d, "ehp") for va, d in ehps]
    out += scan_raw(segs, ehps)
    return sorted(out, key=lambda x: x[1])


def embedded(version):
    elf = os.path.join(ROOT, "build", version, "elf", "BOOT.elf")
    if not os.path.exists(elf):
        raise SystemExit(f"{elf} missing (see AGENTS.md, Setup)")
    return embedded_from(elf, version)


def blobs(version):
    return [(n, va, d) for n, va, d, k in embedded(version) if k == "ehp"]


def run(exe, *args):
    r = subprocess.run([exe, *args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if r.returncode != 0:
        raise SystemExit(f"{exe} {' '.join(args)} failed:\n{r.stdout.decode(errors='replace')}")


def find_ehppack(arg):
    exe = arg or os.environ.get("EHPPACK") or os.path.join(ROOT, "tools", "ext", "ehppack")
    if not os.path.isfile(exe):
        raise SystemExit(f"{exe} not found: run `make ehppack`")
    return os.path.abspath(exe)


def unpack(exe, data, workdir, name):
    src = os.path.join(workdir, name + ".ehp")
    dst = os.path.join(workdir, name)
    open(src, "wb").write(data)
    shutil.rmtree(dst, ignore_errors=True)
    run(exe, src, dst)
    return dst


def cmd_list(a):
    for n, va, d in blobs(a.version):
        print(f"{va:#010x} {len(d):8d} {n}")


def cmd_verify(a):
    exe = find_ehppack(a.ehppack)
    bl = blobs(a.version)
    bad = 0
    with tempfile.TemporaryDirectory() as tmp:
        for n, va, data in bl:
            folder = unpack(exe, data, tmp, n)
            out = os.path.join(tmp, n + ".re.ehp")
            run(exe, "-p", folder, out)
            re_data = open(out, "rb").read()
            if re_data == data:
                print(f"MATCH     {va:#010x} {len(data):8d} {n}")
            else:
                bad += 1
                first = next((i for i, (x, y) in enumerate(zip(data, re_data)) if x != y), min(len(data), len(re_data)))
                print(f"MISMATCH  {va:#010x} {len(data):8d} {n}: repacked {len(re_data)} bytes, first difference at +{first:#x}")
    print(f"{len(bl) - bad}/{len(bl)} embedded EHPs rebuild identically")
    return 1 if bad or not bl else 0


def cmd_extract(a):
    exe = find_ehppack(a.ehppack)
    os.makedirs(a.out, exist_ok=True)
    for n, va, data in blobs(a.version):
        unpack(exe, data, os.path.abspath(a.out), n)
        print(f"{n}: {len(data)} bytes -> {a.out}/{n}/")


def cmd_repack(a):
    exe = find_ehppack(a.ehppack)
    out = a.out or os.path.join(ROOT, "build", a.version, "ehp")
    os.makedirs(out, exist_ok=True)
    for n, va, data in blobs(a.version):
        folder = os.path.join(a.dir, n)
        if os.path.isdir(folder):
            run(exe, "-p", os.path.abspath(folder), os.path.abspath(os.path.join(out, n + ".bin")))
            print(f"{n}: packed from {folder}")


def cmd_selftest(_):
    names_ = b"a.bin\0" + struct.pack("<I", 16)
    blob = bytearray(b"EHP\x03" + struct.pack("<I", 0) + b"NOT " + struct.pack("<I", 1))
    blob += struct.pack("<II", 24 + 8, 24 + 8 + 0) + b"\0" * 8  # one entry + terminator
    blob[16:24] = struct.pack("<II", 32, 0)
    blob += names_
    blob += b"\0" * (-len(blob) % 16)
    blob += b"x" * 16
    struct.pack_into("<I", blob, 4, len(blob))
    img = b"junk" * 4 + bytes(blob) + b"tail"
    got = scan([(0x08800000, img)])
    assert len(got) == 1 and got[0][0] == 0x08800010 and got[0][1] == bytes(blob), got
    print("selftest OK")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="jp", choices=["jp", "us", "eu"])
    ap.add_argument("--ehppack")
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list").set_defaults(f=cmd_list)
    sub.add_parser("verify").set_defaults(f=cmd_verify)
    p = sub.add_parser("extract"); p.add_argument("out"); p.set_defaults(f=cmd_extract)
    p = sub.add_parser("repack"); p.add_argument("dir"); p.add_argument("out", nargs="?"); p.set_defaults(f=cmd_repack)
    sub.add_parser("selftest").set_defaults(f=cmd_selftest)
    a = ap.parse_args()
    sys.exit(a.f(a) or 0)


if __name__ == "__main__":
    main()
