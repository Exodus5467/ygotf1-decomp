#!/usr/bin/env python3
"""Brute-force source variants against the original bytes. Permutes local declaration order: TEMPLATE has {NAME} and {DECLS}; DECLS is a list of declaration strings.
Emits one function per permutation into a TU, compiles, compares each with the original bytes (relocs masked).
usage: perm_decls.py [--flags "..."] [--file SRC] TEMPLATE_FILE ADDR decl1 decl2 ...  or  --alts alt1 alt2 ...
  (TEMPLATE_FILE: C with {NAME}/{DECLS}; header lines before '//--' are kept once)"""
import itertools, os, struct, subprocess, sys
os.environ.setdefault("VERSION", "us")  # follows the hand-maintained US tables (symbols/us, build/us/elf)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import version as V
from mwcc_check import object_function, BASE, SEG, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16

args = sys.argv[1:]
flags_arg = file_arg = None
while len(args) >= 2 and args[0] in ("--flags", "--file"):
    if args[0] == "--flags":
        flags_arg = args[1]
    else:
        file_arg = args[1]
    args = args[2:]
tpl_path = args[0]
tpl = open(tpl_path).read(); addr = int(args[1], 16); decls = args[2:]
mod = os.environ.get("MODULE", "BOOT")
flags = (flags_arg if flags_arg is not None
         else f"{V.opt_flags(V.VERSION, mod, file_arg or os.environ.get('FILE') or tpl_path)} -sdatathreshold 0 -i include")
flags += " " + V.CFLAGS
head, body = tpl.split("//--\n")
if decls and decls[0] == "--alts":  # each remaining arg is a complete alternative for {DECLS}
    perms = [(d,) for d in decls[1:]]
else:
    perms = list(itertools.permutations(decls))
src = head + "\n".join(body.replace("{NAME}", f"f_{i}").replace("{DECLS}", "\n    ".join(p)) for i, p in enumerate(perms))
os.makedirs("build/tmp", exist_ok=True)
open("build/tmp/perm.c", "w").write(src)
r = subprocess.run(["tools/mwcc.sh", *flags.split(), "-c", "build/tmp/perm.c", "-o", "build/tmp/perm.o"], capture_output=True, text=True)
if r.returncode: print(r.stdout, r.stderr); sys.exit(1)
orig = open(f"{V.ELFDIR}/{mod}.elf", "rb").read()
best = []
for i, p in enumerate(perms):
    code, relocs = object_function("build/tmp/perm.o", f"f_{i}")
    want = orig[addr - BASE + SEG: addr - BASE + SEG + len(code)]
    d = 0
    for k in range(0, len(code), 4):
        w, v = struct.unpack_from("<I", code, k)[0], struct.unpack_from("<I", want, k)[0]
        t = relocs.get(k)
        ok = (w >> 26) == (v >> 26) if t == R_MIPS_26 else (w >> 16) == (v >> 16) if t in (R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16) else w == v
        d += not ok
    best.append((d, i, p))
best.sort()
for d, i, p in best[:5]:
    print(d, "diffs:", " | ".join(p))
d, i, p = best[0]
code, relocs = object_function("build/tmp/perm.o", f"f_{i}")
want = orig[addr - BASE + SEG: addr - BASE + SEG + len(code)]
for k in range(0, len(code), 4):
    w, v = struct.unpack_from("<I", code, k)[0], struct.unpack_from("<I", want, k)[0]
    t = relocs.get(k)
    ok = (w >> 26) == (v >> 26) if t == R_MIPS_26 else (w >> 16) == (v >> 16) if t in (R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16) else w == v
    if not ok: print(f"  +{k:#x}: orig {v:08x} new {w:08x}")
