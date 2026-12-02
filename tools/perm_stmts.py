#!/usr/bin/env python3
"""Try every order of N consecutive lines of a C file (statements whose order mwcc turns into register or
stack-slot choices) and keep the first order that makes FUNC match (tools/asm_try.sh reports 0 differing words).
The file is restored when no order matches. Up to 6 lines (720 builds); each build takes ~1 s.
usage: MODULE=<m> perm_stmts.py src/<m>/f.c FUNC FIRST_LINE N [--flags "..."]   (lines FIRST_LINE..FIRST_LINE+N-1, 1-based)
       perm_stmts.py --check"""
import itertools, os, subprocess, sys


def differing(func, flags=None):
    cmd = ["sh", "tools/asm_try.sh"] + (["--flags", flags] if flags else []) + [func]
    out = subprocess.run(cmd, capture_output=True, text=True).stdout.strip()
    last = out.splitlines()[-1] if out else ""
    return int(last.split(" differing")[0].split()[-1]) if " differing" in last else 10**6


def run(path, func, first, n, flags=None):
    norm = path.replace("\\", "/")
    if norm.startswith("src/") and "/" in norm[4:]:
        os.environ.setdefault("MODULE", norm[4:].split("/", 1)[0])
    src = open(path).read().splitlines(keepends=True)
    block = src[first - 1:first - 1 + n]
    best = (differing(func, flags), tuple(range(n)))
    for p in itertools.permutations(range(n)):
        open(path, "w").write("".join(src[:first - 1] + [block[i] for i in p] + src[first - 1 + n:]))
        d = differing(func, flags)
        if d < best[0]:
            best = (d, p)
            print(f"{d:4d} differing  order {p}", flush=True)
        if d == 0:
            return 0
    open(path, "w").write("".join(src))
    print(f"no order matches; best {best[0]} differing with order {best[1]} (file restored)")
    return 1


if sys.argv[1:] == ["--check"]:  # permuting one line is the identity: the file must come back byte-identical
    p = "src/BOOT/common/tgdraw/tgMotionFn.c"; before = open(p).read()
    os.environ["MODULE"] = "BOOT"
    assert run(p, "anim_eval", 1, 1) == 0 and open(p).read() == before
    print("perm_stmts.py: ok"); sys.exit(0)
args = sys.argv[1:]
flags = None
if "--flags" in args:
    i = args.index("--flags")
    flags = args[i + 1]
    del args[i:i + 2]
if len(args) != 4:
    sys.exit(__doc__)
sys.exit(run(args[0], args[1], int(args[2]), int(args[3]), flags))
