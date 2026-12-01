#!/usr/bin/env python3
"""Differing words of a failed JP build, grouped by src file and function.

usage: jp_diff.py MODULE [FILE ...] [-n N]     (run in the build tree, after `make VERSION=jp MODULE=M check` failed)

Reads build/jp/elf/<M>.elf (original) against build/jp/<M>.rebuilt.elf, attributes every differing word to the src file
that owns it in config/jp/<M>.yaml, and names the function from symbols/jp/<M>.txt. With FILE names, only those files
are printed, with up to N (default 6) differing words per function (original word / rebuilt word, disassembled when
psp-objdump is available). Stdlib only."""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from region_loop import diff_words, owner, segments  # noqa: E402


def funcs(mod):
    out = []
    for ln in open(f"symbols/jp/{mod}.txt", encoding="utf8", errors="replace"):
        m = re.match(r"(\w+)\s*=\s*0x([0-9A-Fa-f]+);\s*//\s*type:func", ln)
        if m:
            out.append((int(m.group(2), 16), m.group(1)))
    out.sort()
    return out


def func_of(fs, a):
    lo, hi = 0, len(fs)
    while lo < hi:
        mid = (lo + hi) // 2
        if fs[mid][0] <= a:
            lo = mid + 1
        else:
            hi = mid
    return fs[lo - 1] if lo else (0, "?")


def dis(path, a):
    pd = os.path.expanduser("~/opt/pspdev/bin/psp-objdump")
    r = subprocess.run([pd, "-d", "-mmips:allegrex", f"--start-address={a}", f"--stop-address={a + 4}", path],
                       stdout=subprocess.PIPE, text=True)
    for ln in r.stdout.splitlines():
        m = re.match(r"\s*[0-9a-f]+:\t[0-9a-f]+\t(.*)", ln)
        if m:
            return m.group(1)
    return "?"


def main():
    args = [a for a in sys.argv[1:]]
    n = 6
    if "-n" in args:
        i = args.index("-n")
        n = int(args[i + 1])
        del args[i:i + 2]
    mod, want = args[0], set(args[1:])
    orig, new = f"build/jp/elf/{mod}.elf", f"build/jp/{mod}.rebuilt.elf"
    segs = segments(f"config/jp/{mod}.yaml")
    fs = funcs(mod)
    by = {}
    for sec, a, wo, wn in diff_words(orig, new):
        f = owner(segs, a) or "(asm/other)"
        by.setdefault(f, {}).setdefault(func_of(fs, a)[1] if sec == ".text" else sec, []).append((a, wo, wn))
    for f in sorted(by, key=lambda k: min(w[0] for v in by[k].values() for w in v)):
        tot = sum(len(v) for v in by[f].values())
        if want and f not in want:
            print(f"{f}: {tot} words in {len(by[f])} places, first {min(w[0] for v in by[f].values() for w in v):#x}")
            continue
        print(f"== {f}: {tot} words")
        for fn, ws in sorted(by[f].items(), key=lambda kv: kv[1][0][0]):
            print(f"  {fn}: {len(ws)} words")
            for a, wo, wn in ws[:n]:
                print(f"    {a:#010x}  orig {wo:08x} {dis(orig, a) if wo else '':32} rebuilt {wn:08x} {dis(new, a) if wn else ''}")


if __name__ == "__main__":
    main()
