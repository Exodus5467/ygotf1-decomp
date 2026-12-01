#!/usr/bin/env python3
"""Map every US function (from symbols/us/<m>.txt) to its address in another region's build.

usage: region_map.py --us DIR --jp DIR [--out build/region/jp] [--sym symbols/us] [MODULE ...]
       region_map.py --selftest --us DIR

DIR holds the extracted raw PRX files either flat (boot.bin, libx.prx) or as extracted/PSP_GAME/...
(case-insensitive). Words that carry a relocation (jal targets, HI16/LO16, R_MIPS_32) are masked, so
a function is "identical" when only addresses differ. Output per module: <out>/<m>.tsv with columns
us_addr name words jp_addr class ndiff, plus <out>/summary.txt. Stdlib only.

Classes: identical (exact normalized body found, order-consistent), moved (found, out of order),
close (<=2 words differ), small (<=10%), medium (<=50%), large (>50%), missing (no similar code).
"""
import argparse
import difflib
import os
import re
import struct
import sys

BASE = 0x08804000
SRC = {}  # (offset, name) -> src file from the 'matched' tag


def find_file(root, name):
    for d, _, fs in os.walk(root):
        for f in fs:
            if f.lower() == name.lower():
                return os.path.join(d, f)
    return None


def load_text(path):
    """Return the normalized .text word list (relocated words masked)."""
    d = open(path, "rb").read()
    shoff = struct.unpack_from("<I", d, 0x20)[0]
    es, n, si = struct.unpack_from("<HHH", d, 0x2E)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * es) for i in range(n)]
    so = secs[si][4]
    names = [d[so + s[0]:d.index(b"\0", so + s[0])].decode() for s in secs]
    t = secs[names.index(".text")]
    taddr, toff, tsz = t[3], t[4], t[5]
    words = list(struct.unpack_from("<%dI" % (tsz // 4), d, toff))
    for k, s in enumerate(secs):
        if names[k] != ".rel.text":
            continue
        for j in range(s[4], s[4] + s[5], 8):
            o, info = struct.unpack_from("<II", d, j)
            ty = info & 0xFF
            if not 0 <= o - taddr < tsz:
                continue
            i = (o - taddr) // 4
            if ty == 4:
                words[i] &= 0xFC000000
            elif ty in (5, 6):
                words[i] &= 0xFFFF0000
            elif ty == 2:
                words[i] = 0
    return words


def read_funcs(symdir, mod):
    """(addr_offset, name) for every type:func symbol, one per address, sorted."""
    seen = {}
    for line in open(os.path.join(symdir, mod + ".txt"), encoding="utf8", errors="replace"):
        m = re.match(r"\s*(\S+)\s*=\s*0x([0-9A-Fa-f]+);\s*//\s*type:func", line)
        if m:
            a = int(m.group(2), 16) - BASE
            if a >= 0 and a not in seen:
                seen[a] = m.group(1)
                sm = re.search(r"matched (src/\S+\.c)", line)
                SRC[(a, m.group(1))] = sm.group(1) if sm else "(asm/none)"
    return sorted(seen.items())


def lis_indices(pairs):
    """pairs: list of (i, pos), i increasing. Longest strictly increasing run of pos; returns kept set of i."""
    import bisect
    tails, tail_idx, prev = [], [], [-1] * len(pairs)
    for k, (_, pos) in enumerate(pairs):
        b = bisect.bisect_left(tails, pos)
        if b == len(tails):
            tails.append(pos)
            tail_idx.append(k)
        else:
            tails[b] = pos
            tail_idx[b] = k
        prev[k] = tail_idx[b - 1] if b else -1
    keep, k = set(), tail_idx[-1] if tail_idx else -1
    while k != -1:
        keep.add(pairs[k][0])
        k = prev[k]
    return keep


JR_RA = 0x03E00008
SNAP = 8  # words searched around the estimate for a function boundary


def func_start(U, J, res, fl, q, est, padded=()):
    """JP start (word index) of a changed function fl[q]. `est` = first equal word minus its US offset: wrong by
    the words JP inserted/removed before that word (a changed prologue, an extra argument move). Prefer, in order:
    the end of the previous function when it is identical, padding included (US functions are contiguous by construction); else the
    word after the nearest `jr ra` + delay slot within SNAP words of the estimate, when the US function also follows
    a `jr ra` + delay slot; else the estimate."""
    if q and res[q - 1] and res[q - 1][0] is not None and res[q - 1][1] == "identical" and q - 1 not in padded:
        e = res[q - 1][0] + len(fl[q - 1][2])
        if abs(e - est) <= SNAP:
            return e
    b = fl[q][0] // 4
    if b < 2 or U[b - 2] != JR_RA or (2 <= est < len(J) and J[est - 2] == JR_RA):
        return est
    lo = res[q - 1][0] + 1 if q and res[q - 1] and res[q - 1][0] is not None else 0
    for d in range(1, SNAP + 1):
        for p in (est - d, est + d):
            if lo + 2 <= p < len(J) and J[p - 2] == JR_RA:
                return p
    # the first equal word may sit in the previous function (tlang_update: its first equal word is in tlang_enter,
    # 53 words before its JP start): the next `jr ra` + delay slot within the function's US length
    for p in range(est + SNAP + 1, min(len(J), est + len(fl[q][2]))):
        if J[p - 2] == JR_RA:
            return p
    return est


def map_module(U, J, funcs):
    """Return list of rows (us_addr, name, nwords, jp_addr|None, cls, ndiff)."""
    jb = b"".join(struct.pack("<I", w) for w in J)
    fl = []  # (addr, name, words)
    for k, (a, nm) in enumerate(funcs):
        e = funcs[k + 1][0] if k + 1 < len(funcs) else len(U) * 4
        w = U[a // 4:min(e // 4, len(U))]
        if w:
            fl.append((a, nm, w))
    cands = []
    for a, nm, w in fl:
        pat = struct.pack("<%dI" % len(w), *w)
        pos, i = [], jb.find(pat)
        while i != -1 and len(pos) < 64:
            if i % 4 == 0:
                pos.append(i // 4)
            i = jb.find(pat, i + 1)
        cands.append(pos)
    # anchors: unique hits, order-consistent subset
    uniq = [(k, c[0]) for k, c in enumerate(cands) if len(c) == 1]
    anchors = lis_indices(uniq) if uniq else set()
    res = [None] * len(fl)  # (jp_word_pos, cls, ndiff)
    padded = set()  # identical except for trailing padding: their US length does not give the JP end
    for k in anchors:
        res[k] = (cands[k][0], "identical", 0)
    # ambiguous: first candidate inside the gap between neighbouring anchors
    def bounds(k):
        lo = hi = None
        for p in range(k - 1, -1, -1):
            if res[p] and res[p][1] == "identical":
                lo = res[p][0] + len(fl[p][2])
                break
        for p in range(k + 1, len(fl)):
            if res[p] and res[p][1] == "identical":
                hi = res[p][0]
                break
        return lo if lo is not None else 0, hi if hi is not None else len(J)
    last_end = 0  # end (JP words) of the previous identical function, in US order
    for k, c in enumerate(cands):
        if res[k] and res[k][1] == "identical":
            last_end = res[k][0] + len(fl[k][2])
            continue
        if res[k] or not c:
            continue
        _, hi = bounds(k)
        inside = [p for p in c if last_end <= p and p + len(fl[k][2]) <= hi]
        if inside:
            res[k] = (inside[0], "identical", 0)
            last_end = inside[0] + len(fl[k][2])
        elif len(c) == 1:
            res[k] = (c[0], "moved", 0)
    # remaining: align inside the gap between anchors
    k = 0
    while k < len(fl):
        if res[k]:
            k += 1
            continue
        k2 = k
        while k2 < len(fl) and not res[k2]:
            k2 += 1
        lo, hi = bounds(k)
        ua, ub = fl[k][0] // 4, (fl[k2 - 1][0] // 4 + len(fl[k2 - 1][2]))
        # extend the JP window a little: functions may have grown
        jlo, jhi = lo, min(len(J), hi + 0)
        sm = difflib.SequenceMatcher(None, U[ua:ub], J[jlo:jhi], autojunk=False)
        eq = {}  # us index -> jp index for equal words
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == "equal":
                for t in range(i2 - i1):
                    eq[ua + i1 + t] = jlo + j1 + t
        for q in range(k, k2):
            a, nm, w = fl[q]
            base = a // 4
            hit = [(base + t, eq[base + t]) for t in range(len(w)) if base + t in eq]
            nd = len(w) - len(hit)
            if not hit:
                res[q] = (None, "missing", len(w))
                continue
            ui, jp = hit[0]
            # trailing zero words are alignment padding before the next function (64-aligned `exit` after
            # `__errno`: 5 words in US, none in JP): the code is identical when everything before them is, in one run
            core = len(w)
            while core > 1 and w[core - 1] == 0:
                core -= 1
            if nd and core < len(w) and all(base + t in eq and eq[base + t] == eq[base] + t for t in range(core)):
                res[q] = (eq[base], "identical", 0)
                padded.add(q)
                continue
            r = nd / len(w)
            cls = "identical" if nd == 0 else "close" if nd <= 2 else "small" if r <= 0.10 else "medium" if r <= 0.5 else "large"
            res[q] = (func_start(U, J, res, fl, q, jp - (ui - base), padded), cls, nd)
        k = k2
    out = []
    for q, (a, nm, w) in enumerate(fl):
        p, cls, nd = res[q]
        out.append((a, nm, len(w), None if p is None else p * 4, cls, nd))
    return out


def selftest_func_start():
    """Synthetic check: a changed function whose JP prologue gained one word before the first equal word."""
    J0, P = 0x27BDFFF0, 0x11111111  # addiu sp,-16 / filler
    U = [P, JR_RA, P, J0, 0xA, 0xB, JR_RA, P, J0, 0xC]
    J = [P, JR_RA, P, J0, 0xE, 0xA, 0xB, JR_RA, P, J0, 0xC]
    fl = [(0, "f0", U[0:3]), (12, "f1", U[3:8]), (32, "f2", U[8:10])]
    res = [(0, "identical", 0), None, None]
    assert func_start(U, J, res, fl, 1, 2) == 3, "previous identical: start = its end"
    res = [(0, "small", 1), None, None]
    assert func_start(U, J, res, fl, 1, 4) == 3, "snap to the word after jr ra + delay slot"
    res = [(0, "small", 1), (3, "small", 1), None]
    assert func_start(U, J, res, fl, 2, 9) == 9, "estimate already after jr ra: kept"
    # map_module: f1 ends in 2 words of padding in US, none in JP; f0 and f2 are unique anchors
    A, B, C = [0x27BD0001, 0x1, JR_RA, 0x2], [0x27BD0002, 0x3, JR_RA, 0x4, 0, 0], [0x27BD0003, 0x5, JR_RA, 0x6]
    rows = map_module(A + B + C, A + B[:4] + C, [(0, "f0"), (16, "f1"), (40, "f2")])
    assert [(r[3], r[4]) for r in rows] == [(0, "identical"), (16, "identical"), (32, "identical")], rows
    print("selftest func_start: OK")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--us", required=True)
    ap.add_argument("--jp")
    ap.add_argument("--out", default="build/region/jp")
    ap.add_argument("--sym", default="symbols/us")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("modules", nargs="*")
    a = ap.parse_args()
    if a.selftest:
        selftest_func_start()
        a.jp = a.us
    if not a.jp:
        ap.error("--jp required")
    os.makedirs(a.out, exist_ok=True)
    mods = a.modules or sorted(f[:-4] for f in os.listdir(a.sym) if f.endswith(".txt"))
    tot = {}
    FILES = {}
    lines = []
    for mod in mods:
        fn = "boot.bin" if mod == "BOOT" else mod + ".prx"
        up, jp = find_file(a.us, fn), find_file(a.jp, fn)
        if not up or not jp:
            print(f"{mod}: file missing ({fn})", file=sys.stderr)
            continue
        funcs = read_funcs(a.sym, mod)
        rows = map_module(load_text(up), load_text(jp), funcs)
        with open(os.path.join(a.out, mod + ".tsv"), "w") as f:
            f.write("us_addr\tname\twords\tjp_addr\tclass\tndiff\n")
            for ad, nm, n, p, cls, nd in rows:
                f.write(f"{BASE + ad:#010x}\t{nm}\t{n}\t{'' if p is None else format(BASE + p, '#010x')}\t{cls}\t{nd}\n")
        for ad, nm, n, p, cls, nd in rows:
            f = SRC.get((ad, nm), "(asm/none)")
            e = FILES.setdefault(f, [0, 0, 0])
            e[0] += 1
            e[1] += cls == "identical"
            e[2] += n
        cnt, wds = {}, {}
        for _, _, n, _, cls, _ in rows:
            cnt[cls] = cnt.get(cls, 0) + 1
            wds[cls] = wds.get(cls, 0) + n
        order = ["identical", "moved", "close", "small", "medium", "large", "missing"]
        line = f"{mod:18} {len(rows):5} funcs " + " ".join(f"{c}={cnt.get(c, 0)}" for c in order)
        ident = cnt.get("identical", 0) + cnt.get("moved", 0)
        line += f" | exact {100 * ident / max(len(rows), 1):.1f}% of funcs, {100 * (wds.get('identical', 0) + wds.get('moved', 0)) / max(sum(wds.values()), 1):.1f}% of words"
        print(line, flush=True)
        lines.append(line)
        for c in order:
            tot[c] = tot.get(c, 0) + cnt.get(c, 0)
    with open(os.path.join(a.out, "files.tsv"), "w") as f:
        f.write("\t".join(["src", "funcs", "identical", "words", "status"]) + "\n")
        for fn, (n, i, w) in sorted(FILES.items()):
            status = "ALL-IDENTICAL" if n == i else "changed"
            f.write("\t".join([fn, str(n), str(i), str(w), status]) + "\n")
    t = sum(tot.values())
    final = f"TOTAL {t} funcs " + " ".join(f"{c}={tot.get(c, 0)}" for c in tot)
    print(final)
    open(os.path.join(a.out, "summary.txt"), "w").write("\n".join(lines + [final]) + "\n")
    if a.selftest:
        bad = t - tot.get("identical", 0)
        print("selftest:", "OK (100% identical)" if bad == 0 else f"FAIL: {bad} not identical")
        sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
