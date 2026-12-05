#!/usr/bin/env python3
"""Generate the JP symbol files and the JP range table from the US->JP function map.

usage: region_gen.py --us DIR --jp DIR [--map build/region/jp] [--sym symbols/us] [--out symbols/jp]
                     [--ranges config/jp/ranges.json] [--asm-only] [MODULE ...]
(--jp is the other version's extracted ISO, whichever it is; EU: --jp build/eu/extracted --map build/region/eu
 --out symbols/eu --ranges config/eu/ranges.json --asm-only)
       region_gen.py --selftest      (anchor/interpolation sanity checks, no files needed)

DIR holds the raw extracted BOOT.BIN / gmodule/*.prx (as for tools/region_map.py). Inputs: symbols/us/<m>.txt
(US) and <map>/<m>.tsv (tools/region_map.py). Outputs:

* symbols/jp/<m>.txt: every US symbol moved to its JP address. Functions come from the map (all classes but
  `missing`); `matched src/..` is kept only for `identical` functions, the others get `jp:<class> usrc:src/..`.
  Data symbols are moved by "anchors": every lui/addiu (HI16/LO16) pair inside an identical function is the same
  global in both builds, so each pair votes for us_addr -> jp_addr; a symbol between two anchors with the same
  delta is interpolated. Symbols that cannot be placed go to <map>/unmapped.tsv. The generated import block
  (below the `// --- generated imports below` marker) is dropped: tools/link_map.py regenerates it from the JP ELFs.
* config/jp/ranges.json: for every src/<m>/*.c with `// @range`, whether the file can be reused unchanged for JP
  (every function it compiles is identical, every @data/@rodata/@bss block maps to a JP block of the same
  size and, for data, the same bytes outside relocated words) and the US->JP address of each marker, which
  tools/splat_config.py applies when VERSION=jp. A file that does not qualify becomes asm in the JP config.
Stdlib only."""
import argparse
import bisect
import glob
import json
import os
import re
import struct
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from srcfiles import c_files, file_id

BASE = 0x08804000
HEAD = "// --- generated imports below"
R32, R26, HI16, LO16 = 2, 4, 5, 6


def find_file(root, name):
    for d, _, fs in os.walk(root):
        for f in fs:
            if f.lower() == name.lower():
                return os.path.join(d, f)
    return None


class Prx:
    """Raw PRX viewed as an image: vaddr v is file offset v + off0; relocations by vaddr."""

    def __init__(self, path):
        d = self.d = open(path, "rb").read()
        ph = struct.unpack_from("<I", d, 0x1C)[0]
        _, self.off0, _, _, self.filesz, self.memsz, _, _ = struct.unpack_from("<8I", d, ph)
        shoff = struct.unpack_from("<I", d, 0x20)[0]
        es, n, si = struct.unpack_from("<HHH", d, 0x2E)
        secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * es) for i in range(n)]
        so = secs[si][4]
        self.sec = {}
        self.rel = {}
        for s in secs:
            nm = d[so + s[0]:d.index(b"\0", so + s[0])].decode()
            if s[1] == 0x700000A0:
                for j in range(s[4], s[4] + s[5], 8):
                    o, info = struct.unpack_from("<II", d, j)
                    self.rel[o] = info & 0xFF
            elif s[2] & 2:
                self.sec[nm] = (s[4] - self.off0, s[5])
        self.relsorted = sorted(self.rel)
        self.bss_start = self.filesz  # vaddr
        self.bss_end = self.memsz

    def exports(self):
        """{nid: vaddr} from .lib.ent for named library exports (raw PRX offsets + BASE)."""
        out = {}
        if ".lib.ent" not in self.sec:
            return out
        v, n = self.sec[".lib.ent"]
        pos = v
        while pos < v + n:
            nm, _, _, ln, vc, fc, tb = struct.unpack_from("<IHHBBHI", self.d, pos + self.off0)
            if nm or pos > v:  # in raw PRX, R_MIPS_32 nm at offset 0 of .rodata can be 0 before relocation; check rel or nm
                if nm or self.rel.get(pos) == R32:
                    for k in range(fc):
                        out[self.word(tb + 4 * k)] = self.word(tb + 4 * (vc + fc + k)) + BASE
            pos += 4 * max(ln, 4)
        return out

    def stubs(self):
        """{nid: vaddr of its import stub} from .lib.stub (entry: name, ver, attr, len, vcnt, fcnt, nid_ptr, stub_ptr)."""
        out = {}
        if ".lib.stub" not in self.sec:
            return out
        v, n = self.sec[".lib.stub"]
        pos = v
        while pos < v + n:
            _, _, _, ln, _, fcnt, nidp, stubp = struct.unpack_from("<IHHBBHII", self.d, pos + self.off0)
            for i in range(fcnt):
                out[(self.word(nidp + 4 * i), pos)] = stubp + 4 * 2 * i + BASE
            pos += 4 * max(ln, 5)
        return out

    def word(self, v):
        return struct.unpack_from("<I", self.d, v + self.off0)[0]

    def masked(self, lo, hi):
        """Words [lo,hi) with relocated words zeroed (address operands differ between builds)."""
        out = []
        for v in range(lo, hi, 4):
            w = self.word(v)
            t = self.rel.get(v)
            if t == R32:
                w = 0
            elif t == R26:
                w &= 0xFC000000
            elif t in (HI16, LO16):
                w &= 0xFFFF0000
            out.append(w)
        return out

    def hilo_targets(self, lo, hi):
        """{vaddr of HI16 word: absolute address} for the HI16/LO16 pairs inside [lo,hi)."""
        out = {}
        import bisect
        rs = self.relsorted
        for v in rs[bisect.bisect_left(rs, lo):bisect.bisect_left(rs, hi)]:
            if self.rel[v] != HI16:
                continue
            k = bisect.bisect_right(rs, v)
            while k < len(rs) and self.rel[rs[k]] != LO16:
                k += 1
            if k >= len(rs) or rs[k] >= hi:
                continue
            lw = self.word(rs[k]) & 0xFFFF
            lw -= 0x10000 if lw & 0x8000 else 0
            out[v] = ((self.word(v) & 0xFFFF) << 16) + lw + BASE
        return out


def read_map(path):
    rows = []
    for i, line in enumerate(open(path)):
        if i == 0:
            continue
        a, nm, n, j, cls, nd = line.rstrip("\n").split("\t")
        rows.append((int(a, 16), nm, int(n), int(j, 16) if j else None, cls))
    return rows


class Anchors:
    def __init__(self, votes, bss=None):
        self.bss = bss  # (US .bss start, JP .bss start): lets map() step over an object that changed section
        self.pairs = []
        for u, c in sorted(votes.items()):
            best = max(c.items(), key=lambda kv: kv[1])
            if best[1] * 3 >= sum(c.values()) * 2:  # clear majority
                self.pairs.append((u, best[0]))
        self.us = [p[0] for p in self.pairs]

    def map(self, s):
        import bisect
        i = bisect.bisect_right(self.us, s)
        if i and self.pairs[i - 1][0] == s:
            return self.pairs[i - 1][1]
        if 0 < i < len(self.pairs):
            (ul, jl), (uh, jh) = self.pairs[i - 1], self.pairs[i]
            if jl - ul == jh - uh:
                return s + jl - ul
            # one object that moved from .data to .bss (or back) in JP, between two anchors that agree:
            # interpolate across it
            P = self.pairs
            for lo, hi, mid in ((i - 1, i + 1, i), (i - 2, i, i - 1)):
                if 0 <= lo and hi < len(P) and P[lo][1] - P[lo][0] == P[hi][1] - P[hi][0] and s != P[mid][0] \
                        and self.bss and (P[mid][0] >= self.bss[0]) != (P[mid][1] >= self.bss[1]):
                    return s + P[lo][1] - P[lo][0]
        return None


def gather_anchors(U, J, rows):
    votes = {}
    for a, nm, n, ja, cls in rows:
        if cls not in ("identical", "close") or ja is None:  # `close` (1-2 words differ) has the same code shape: its pairs vote too
            continue
        ut = U.hilo_targets(a - BASE, a - BASE + 4 * n)
        jt = J.hilo_targets(ja - BASE, ja - BASE + 4 * n)
        for k in range(n):
            du, dj = a - BASE + 4 * k, ja - BASE + 4 * k
            if du in ut and dj in jt:
                votes.setdefault(ut[du], {}).setdefault(jt[dj], 0)
                votes[ut[du]][jt[dj]] += 1
    # the first object of .data and of .bss sits at the section start in both builds
    for sec in (".data",):
        if sec in U.sec and sec in J.sec:
            votes.setdefault(U.sec[sec][0] + BASE, {}).setdefault(J.sec[sec][0] + BASE, 1)
    votes.setdefault(U.bss_start + BASE, {}).setdefault(J.bss_start + BASE, 1)
    an = Anchors(votes, (U.bss_start + BASE, J.bss_start + BASE))
    if not POINTER_ANCHORS:
        return an
    for _ in range(4):  # pointer anchors feed each other (a mapped table maps its strings, ...)
        pv = pointer_votes(U, J, rows, an)
        merged = {u: dict(c) for u, c in votes.items()}
        for u, c in pv.items():
            for j, k in c.items():
                merged.setdefault(u, {}).setdefault(j, 0)
                merged[u][j] += k
        new = Anchors(merged, an.bss)
        if new.pairs == an.pairs:
            break
        an = new
    return an


POINTER_ANCHORS = True


def text_mapper(U, rows):
    """US code address -> JP address: inside an identical function by offset (jump table targets), else its start."""
    fs = sorted((a, n, j, cls) for a, nm, n, j, cls in rows if j is not None)
    starts = [f[0] for f in fs]
    tlo, tn = U.sec.get(".text", (0, 0))

    def m(t):
        if not (tlo + BASE <= t < tlo + tn + BASE):
            return None
        i = bisect.bisect_right(starts, t) - 1
        if i < 0:
            return None
        a, n, j, cls = fs[i]
        if t == a:
            return j
        if cls == "identical" and t < a + 4 * n:
            return j + t - a
        return None
    return m


def pointer_votes(U, J, rows, an):
    """Anchors from the R_MIPS_32 words of the data (pointers):
    * inverse: a US word pointing to T, T mapped to T', and exactly one JP word pointing to T' (and one US word to T):
      the two words are the same object -> us word address -> jp word address;
    * forward: a US word at p pointing to data T, p mapped to p' and the JP word at p' relocated -> T -> its value."""
    tmap = text_mapper(U, rows)
    tlo, tn = U.sec.get(".text", (0, 0))
    jtlo, jtn = J.sec.get(".text", (0, 0))

    def r32(P, lo, n):
        out = {}
        for v, t in P.rel.items():
            if t == R32 and not (lo <= v < lo + n):
                out.setdefault(P.word(v) + BASE, []).append(v + BASE)
        return out

    ur, jr = r32(U, tlo, tn), r32(J, jtlo, jtn)
    votes = {}

    def vote(u, j):
        votes.setdefault(u, {}).setdefault(j, 0)
        votes[u][j] += 1

    for t, ps in ur.items():
        intext = tlo + BASE <= t < tlo + tn + BASE
        t2 = tmap(t) if intext else an.map(t)
        if t2 is not None and len(ps) == 1 and len(jr.get(t2, ())) == 1:
            vote(ps[0], jr[t2][0])
        if intext:
            continue
        for p in ps:
            p2 = an.map(p)
            if p2 is not None and J.rel.get(p2 - BASE) == R32:
                vote(t, J.word(p2 - BASE) + BASE)
    return votes


def sym_lines(path):
    for line in open(path, encoding="utf8", errors="replace"):
        yield line.rstrip("\n")


SYM = re.compile(r"(\w+)\s*=\s*0x([0-9A-Fa-f]+);\s*//\s*type:(func|data)(.*)$")


def stub_map(U, J):
    """US stub address -> JP stub address for the same imported NID (the masked matcher cannot pair 2-word stubs)."""
    uj = {nid: a for (nid, _), a in J.stubs().items()}
    return {a: uj[nid] for (nid, _), a in U.stubs().items() if nid in uj}


def export_map(U, J):
    """US export address -> target export address for the same .lib.ent NID."""
    je = J.exports()
    return {ua: je[nid] for nid, ua in U.exports().items() if nid in je}


def gen_symbols(mod, symdir, rows, anchors, out, unmapped, stubs=None, U=None, J=None, dedupe=True, ver="jp", exps=None):
    fmap = {a: (j, cls) for a, nm, n, j, cls in rows}
    for a, j in (stubs or {}).items():
        if fmap.get(a, (None, "missing"))[0] is None:
            fmap[a] = (j, "identical")
    for a, j in (exps or {}).items():
        cur_j, cur_cls = fmap.get(a, (None, "missing"))
        if cur_j != j:
            fmap[a] = (j, cur_cls if cur_cls not in ("identical", "missing") else "close")
    stats = {"func": 0, "data": 0, "func_un": 0, "data_un": 0}
    lines = []
    # dedupe: two US symbols whose fuzzy map lands on one address would make splat fail on a
    # duplicate; an identical match keeps the address, otherwise the first symbol does (aliases are exempt)
    ident = {j for j, cls in fmap.values() if cls == "identical"} if dedupe else set()
    seen = set()
    out_path = os.path.join(out, mod + ".txt")
    old_tail = []
    if os.path.exists(out_path):
        old_lines = list(sym_lines(out_path))
        hi = next((k for k, l in enumerate(old_lines) if l.startswith(HEAD)), None)
        if hi is not None:
            old_tail = old_lines[hi:]
    for line in sym_lines(os.path.join(symdir, mod + ".txt")):
        if line.startswith(HEAD):
            lines.extend(old_tail or [line])
            break
        m = SYM.match(line)
        if not m:
            lines.append(line)
            continue
        name, addr, typ, rest = m.group(1), int(m.group(2), 16), m.group(3), m.group(4)
        if typ == "func":
            j, cls = fmap.get(addr, (None, "missing"))
            if j is None:
                stats["func_un"] += 1
                unmapped.append((mod, name, addr, "func", cls))
                continue
            if cls != "identical":
                rest = re.sub(r"\bmatched (src/\S+)", rf"jp:{cls} usrc:\1", rest, count=1)
                if "jp:" not in rest:
                    rest = f" jp:{cls}" + rest
            stats["func"] += 1
        else:
            j = anchors.map(addr)
            ja = re.search(rf"\b{ver}addr:(0x[0-9A-Fa-f]+)", rest)  # read from the target code by hand (no anchor around)
            if j is None and ja:
                j = int(ja.group(1), 16)
            sz = re.search(r"size:(0x[0-9A-Fa-f]+)", rest)
            if j is None and U is not None and sz:  # no anchor around: the object's own bytes, if unique in JP
                j = content_find(U, J, addr, addr + int(sz.group(1), 16))
            if j is None:
                stats["data_un"] += 1
                unmapped.append((mod, name, addr, "data", ""))
                continue
            stats["data"] += 1
            sz = re.search(r"size:(0x[0-9A-Fa-f]+)", rest)
            stats.setdefault("dmap", []).append((addr, j, int(sz.group(1), 16) if sz else 0))
        if dedupe and " alias" not in rest:
            if (typ, j) in seen or (typ == "func" and cls != "identical" and j in ident):
                if typ == "data":
                    rest = " alias" + rest
                else:
                    stats["func_un"] += 1
                    stats["func"] -= 1
                    unmapped.append((mod, name, addr, typ, "dup"))
                    continue
            seen.add((typ, j))
        lines.append(f"{name} = 0x{j:08X}; // type:{typ}{rest}")
        # splat names an address after the JP address (D_<JP>) in the asm; a C view of that data (alias) must answer
        # to that name too, or the asm reference stays undefined
        if typ == "data" and " alias" in rest and re.fullmatch(r"D_[0-9A-Fa-f]{8}", name) and name != f"D_{j:08X}":
            lines.append(f"D_{j:08X} = 0x{j:08X}; // type:data alias jp-asm-name")
    else:
        lines.extend(old_tail or [HEAD + " (tools/link_map.py); edit lines above only ---"])
    open(out_path, "w", newline="\n", encoding="utf8").write("\n".join(lines) + "\n")
    return stats


MARK = re.compile(r"(//\s*@(?:range|asm|gcc|data|rodata|bss)\s+)0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)")


def text_map(rows):
    """Return (start_of(addr) -> jp|None, end_of(addr) -> jp|None, cls_of(addr))."""
    starts = {a: (j, cls) for a, nm, n, j, cls in rows if j is not None}
    order = sorted(starts)
    sizes = {a: n for a, nm, n, j, cls in rows}

    def start(a):
        return starts[a][0] if a in starts else None

    def end(b):
        if b in starts:
            return starts[b][0]
        import bisect
        i = bisect.bisect_left(order, b) - 1
        if i < 0:
            return None
        p = order[i]
        if starts[p][1] == "identical" and b <= p + 4 * sizes[p]:
            return starts[p][0] + (b - p)
        return None

    return start, end


def call_mismatch(rows, anchors, U, J, stubs, lo, hi, holes, dmap=()):
    """First identical C function of [lo,hi) whose jal/lui+addiu operands name a different target in JP
    (the masked comparison ignores operands, so `jal YgFont_PrintLine64` vs `jal YgFont_PrintLineFit64` looks identical)."""
    fm = {a: j for a, nm, n, j, cls in rows if j is not None}
    for a, nm, n, j, cls in rows:
        if not (lo <= a < hi) or j is None or cls != "identical" or any(x <= a < y for x, y in holes):
            continue
        ut = U.hilo_targets(a - BASE, a - BASE + 4 * n)
        jt = J.hilo_targets(j - BASE, j - BASE + 4 * n)
        for k in range(n):
            u, w = a - BASE + 4 * k, j - BASE + 4 * k
            if U.rel.get(u) == R26 and J.rel.get(w) == R26:
                t = ((U.word(u) & 0x3FFFFFF) << 2) + BASE
                want = fm.get(t, stubs.get(t))
                if want is not None and want != ((J.word(w) & 0x3FFFFFF) << 2) + BASE:
                    return f"{nm} calls another function in JP"
            if u in ut and w in jt:
                m = anchors.map(ut[u])
                if m is not None and m != jt[w]:
                    return f"{nm} uses other data in JP"
                # symbol+offset: the offset hides in the masked LO16, so a struct whose layout changed looks identical
                i = bisect.bisect_right(dmap, (ut[u], 1 << 40, 0)) - 1
                lim = {"strict": dmap[i][2] or 0x1000, "sized": dmap[i][2], "off": 0}[OFFSET_CHECK] if i >= 0 else 0
                if i >= 0 and dmap[i][1] + ut[u] - dmap[i][0] != jt[w] and ut[u] - dmap[i][0] < lim:
                    return f"{nm} reaches {ut[u]:#x} (offset {ut[u] - dmap[i][0]:#x} into a symbol) at another offset in JP"
    return None


def read_asm_list(path):
    """{"module/file": reason} from a list of files kept as asm (`module/file  reason`, `#` comments)."""
    out = {}
    try:
        for ln in open(path, encoding="utf8"):
            if ln.strip() and not ln.startswith("#"):
                k, _, r = ln.strip().partition("  ")
                out[k] = r.strip()
    except OSError:
        pass
    return out


def version_of_ranges(ranges_path):
    """(cfg_dir, ver) for a ranges.json path (e.g. config/eu/ranges.json -> ('config/eu', 'eu'))."""
    cfg_dir = os.path.dirname(os.path.normpath(ranges_path)) or "config/jp"
    base = os.path.basename(cfg_dir).lower()
    return cfg_dir, (base if base in ("jp", "us", "eu") else "jp")


def merge_ranges(existing, updates, partial):
    """When regenerating selected modules (`partial=True`), keep untouched modules in ranges.json as they are."""
    base = dict(existing) if partial else {}
    base.update(updates)
    return base


def merge_unmapped(old_lines, new_rows, updated_mods, partial):
    """Keep unmapped.tsv rows for untouched modules when regenerating a module subset."""
    kept = []
    if partial:
        skip = set(updated_mods)
        for i, ln in enumerate(old_lines):
            if i == 0 or not ln.strip():
                continue
            if ln.split("\t", 1)[0] not in skip:
                kept.append(ln.rstrip("\n"))
    for mod, nm, ad, t, c in new_rows:
        kept.append(f"{mod}\t{nm}\t{ad:#010x}\t{t}\t{c}")
    return ["module\tname\tus_addr\ttype\tclass", *kept]


# hand-kept list, and the list tools/region_loop.py fills from the real build (differing words, link errors)
FORCE = read_asm_list("config/jp/force_asm.txt")
AUTO_ASM = read_asm_list("config/jp/auto_asm.txt")
# files edited for the target version (`config/<v>/<v>_edit.txt`): the function-class, call/data-reference, data-bytes and
# data-size checks do not apply to them (the byte compare of the build decides); "uses a name with no <V> address" looks at
# that version's preprocessor branches only
JP_EDIT = read_asm_list("config/jp/jp_edit.txt")
# offset check of call_mismatch: "strict" = symbol size, or 0x1000 for unsized symbols; "sized" = only inside a known
# size (the relaxed check); "off" = no check. tools/region_loop.py relaxes it and lets the build decide.
OFFSET_CHECK = "strict"

AUTO = re.compile(r"(?<!\w)D_([0-9A-Fa-f]{8})(?!\w)")


def add_aliases(path, mod, symdir, extra):
    """Define the D_<US addr> names that qualified C files use but the symbol file does not list."""
    have = {m.group(1) for m in (SYM.match(l) for l in sym_lines(path)) if m}
    new = []
    for n, a in sorted(extra.items()):
        if n not in have:
            new.append(f"{n} = 0x{a:08X}; // type:data alias jp-auto")
            if f"D_{a:08X}" not in have and f"D_{a:08X}" != n:
                new.append(f"D_{a:08X} = 0x{a:08X}; // type:data alias jp-asm-name")
    if not new:
        return
    lines = list(sym_lines(path))
    i = next((k for k, l in enumerate(lines) if l.startswith(HEAD)), len(lines))
    lines[i:i] = new
    open(path, "w", newline=chr(10), encoding="utf8").write(chr(10).join(lines) + chr(10))


_JDATA = {}


def content_find(U, J, a, b):
    """JP address of the only place in JP .data whose masked words equal the US block [a,b), or None
    (blocks of fewer than 3 words or of zeros only are too common to locate this way)."""
    if a & 3 or b - a < 12 or ".data" not in J.sec or ".data" not in U.sec:
        return None
    ulo, un = U.sec[".data"]
    if not (ulo <= a - BASE and b - BASE <= ulo + un):
        return None
    want = U.masked(a - BASE, a - BASE + ((b - a) & ~3))
    if not any(want):
        return None
    if id(J) not in _JDATA:
        lo, n = J.sec[".data"]
        _JDATA[id(J)] = (lo, struct.pack(f"<{n // 4}I", *J.masked(lo, lo + n // 4 * 4)))
    lo, blob = _JDATA[id(J)]
    pat = struct.pack(f"<{len(want)}I", *want)
    hits, i = [], blob.find(pat)
    while i >= 0 and len(hits) < 2:
        if i % 4 == 0:
            hits.append(i)
        i = blob.find(pat, i + 1)
    return lo + hits[0] + BASE if len(hits) == 1 else None


VERSION_IDS = {"JP": 0, "US": 1, "EU": 2}  # include/version.h
VERSION_IF = re.compile(r"#if\s+VERSION\s*(==|!=|>=|<=|>|<)\s*VERSION_(JP|US|EU)\b")


def version_if(t, version):
    """True/False for `#if VERSION <op> VERSION_X` evaluated for `version`; None for any other conditional."""
    m = VERSION_IF.match(t)
    if not m:
        return None
    a, b = VERSION_IDS[version.upper()], VERSION_IDS[m.group(2)]
    return {"==": a == b, "!=": a != b, ">=": a >= b, "<=": a <= b, ">": a > b, "<": a < b}[m.group(1)]


def jp_text(src, version="jp"):
    """The text of src that `version` compiles: keeps one branch of each `#if VERSION <op> VERSION_X ... (#else) ...
    #endif` (other conditionals kept as they are, not nested; the forms that test __MWERKS__ too stay unevaluated)."""
    out, stack = [], []  # stack: per open #if, None (not ours) or True/False (keep this branch)
    for ln in src.split("\n"):
        t = ln.strip()
        if t.startswith("#if"):
            stack.append(version_if(t, version))
            continue
        if t.startswith("#else") and stack:
            if stack[-1] is not None:
                stack[-1] = not stack[-1]
            continue
        if t.startswith("#endif") and stack:
            stack.pop()
            continue
        if all(k is not False for k in stack):
            out.append(ln)
    return "\n".join(out)


def gen_ranges(mod, rows, anchors, U, J, stubs=None, bad_names=(), extra=None, dmap=(), ver="jp", ends=None, funcs_at=None):
    start, end = text_map(rows)
    stubs = stubs or {}
    extra = {} if extra is None else extra
    res = {}
    files = {file_id(mod, cf): open(cf, encoding="utf8", errors="replace").read() for cf in c_files(mod)}
    parent = {}  # GCC companion file -> the file whose @range holds its functions
    for cname, src in files.items():
        for g in re.finditer(r"//\s*@gcc\s+0x[0-9A-Fa-f]+-0x[0-9A-Fa-f]+(?:[ \t]+([\w/]+))?", src):
            parent[g.group(1) or cname + "_gcc"] = cname
    # non-edited ranged files first (so their verified data/rodata/bss ends populate bmap for adjacent edited files),
    # then edited ranged files, then the companions (no @range of their own) that follow their parent
    order = sorted(files, key=lambda c: (c in parent, f"{mod}/{c}" in JP_EDIT))
    bmap = {}  # US boundary -> target boundary from verified unchanged @data/@rodata/@bss slices
    dexact = {u: j for u, j, _ in dmap}
    for cname in order:
        src = files[cname]
        if not re.search(r"//\s*@range\s", src) and cname not in parent:
            continue
        ent = {"qualified": True, "why": "", "map": {}}
        rng = re.search(r"//\s*@range\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", src)
        ra, rb = (int(rng.group(1), 16), int(rng.group(2), 16)) if rng else (0, 0)
        holes = []  # ranges that stay asm
        for mm in re.finditer(r"//\s*@asm\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)", src):
            holes.append((int(mm.group(1), 16), int(mm.group(2), 16)))
        why = []
        edited = f"{mod}/{cname}" in JP_EDIT
        for kind, a, b in ((m.group(1), int(m.group(2), 16), int(m.group(3), 16)) for m in MARK.finditer(src)):
            k = re.search(r"@(\w+)", kind).group(1)
            if k in ("range", "asm", "gcc"):
                ja, jb = start(a), end(b)
                if ja is None and k in ("asm", "gcc"):  # a hole that starts inside a function (its padding)
                    ja = end(a)
            else:
                ja, jb = anchors.map(a), anchors.map(b)
                if edited:
                    if ja is None:
                        ja = bmap.get(a, dexact.get(a))
                    if jb is None:
                        jb = bmap.get(b, dexact.get(b))
                if k in ("data", "rodata", "bss"):  # a hand-read start (`file^US`, hand_ends)
                    ja = (ends or {}).get((cname + "^", a), ja)
                # one end without an anchor: the other end +/- the size (the byte check below, and the build,
                # confirm it; a block whose size changed fails both)
                if ja is None and jb is not None:
                    ja = jb - (b - a)
                elif jb is None and ja is not None:
                    jb = ja + (b - a)
                elif ja is None and k in ("data", "rodata"):  # no anchor at either end: the block's own bytes
                    ja = content_find(U, J, a, b)
                    jb = None if ja is None else ja + b - a
            if k in ("range", "asm", "gcc"):  # a boundary that is a hand-placed function (<v>_syms.txt)
                ja, jb = (funcs_at or {}).get(a, ja), (funcs_at or {}).get(b, jb)
            if k in ("range", "data", "rodata", "bss"):
                jb = (ends or {}).get((cname, b), jb)
            if k in ("asm", "gcc") and (ja is None) != (jb is None):  # a hole that starts or ends off the map
                ja, jb = (jb - (b - a), jb) if ja is None else (ja, ja + (b - a))
            if ja is None or jb is None:
                why.append(f"{k} {a:#x}-{b:#x} not mappable")
                continue
            if k in ("data", "rodata", "bss") and jb - ja != b - a and not (edited and ja < jb):
                why.append(f"{k} {a:#x}-{b:#x} size changed ({b - a:#x} -> {jb - ja:#x})")
                continue
            ok_bytes = True
            if k in ("data", "rodata") and jb - ja == b - a and not edited:
                if U.masked(a - BASE, b - BASE) != J.masked(ja - BASE, jb - BASE):
                    why.append(f"{k} {a:#x}-{b:#x} bytes differ")
                    ok_bytes = False
            if not edited and k in ("data", "rodata", "bss") and jb - ja == b - a and ok_bytes:
                bmap[a] = ja
                bmap[b] = jb
            ent["map"][f"{a:#x}"] = ja
            ent["map"][f"{b:#x}"] = jb
        if rng and not edited:
            why += [x for x in [call_mismatch(rows, anchors, U, J, stubs, ra, rb, holes, dmap)] if x]
        # file statics: every mwcc object with a .bss has `// @bss`, mapped above like @data (a GCC object's .bss
        # enters the link only where the file declares it: tools/fix_ld.py); a misplaced static is a differing word
        # in the build (tools/region_loop.py), so there is no rule on the object's own .bss any more
        vsrc = jp_text(src, ver)  # inspect only preprocessor branches compiled for `ver`
        ids = set(re.findall(r"\w+", vsrc))
        hit = sorted(ids & set(bad_names))
        if hit:
            why.append(f"uses {hit[0]}, which has no {ver.upper()} address")
        for d in AUTO.finditer(vsrc):  # splat's auto names for unlabeled data (`D_08873880`) need a target symbol
            ua = int(d.group(1), 16)
            ja = anchors.map(ua)
            if ja is None:
                why.append(f"{d.group(0)} not mappable")
            else:
                extra[d.group(0)] = ja
        for a, nm, n, j, cls in rows:  # the functions the file compiles must be byte-identical
            if ra <= a < rb and not any(x <= a < y for x, y in holes) and cls != "identical" and not edited:
                why.append(f"{nm} is {cls}")
                break
        if cname in parent and not res.get(parent[cname], {}).get("qualified"):
            why.append(f"parent {parent[cname]} is asm")
        if f"{mod}/{cname}" in FORCE:
            why.append("forced asm: " + FORCE[f"{mod}/{cname}"])
        if f"{mod}/{cname}" in AUTO_ASM:
            why.append("build: " + AUTO_ASM[f"{mod}/{cname}"])
        if why:
            ent["qualified"], ent["why"] = False, "; ".join(why[:3])
        res[cname] = ent
    # a file whose @gcc companion cannot be reused stays asm as a whole (its object would be missing at link time)
    for comp, par in parent.items():
        if comp in res and not res[comp]["qualified"] and res.get(par, {}).get("qualified"):
            res[par]["qualified"], res[par]["why"] = False, f"companion {comp}: {res[comp]['why']}"
    return res


def hand_syms(path, mod):
    """[(name, addr)] of `mod` in config/<v>/<v>_syms.txt: data addresses read by hand from the target's code."""
    try:
        rows = [ln.split() for ln in open(path, encoding="utf8") if ln.strip() and not ln.startswith("#")]
    except OSError:
        return []
    return [(n, int(a, 16)) for m, n, a in rows if m == mod and "@" not in n]


def hand_ends(path, mod):
    """{(file, US end): target end} from `module file@0xUS 0xTARGET` lines: a marker end that the next symbol
    does not give (the target pads between two blocks). `file^0xUS` rows give a data block start."""
    try:
        rows = [ln.split() for ln in open(path, encoding="utf8") if ln.strip() and not ln.startswith("#")]
    except OSError:
        return {}
    return {(n.split("@")[0] + ("^" if "^" in n else ""), int(n.split("@")[1].rstrip("^"), 16)): int(a, 16)
            for m, n, a in rows if m == mod and "@" in n}


def hand_funcs(path, mod, ussym):
    """{US address: target address} of the functions of `mod` that <v>_syms.txt places by hand."""
    us = {m.group(1): int(m.group(2), 16) for m in re.finditer(r"^(\w+) = 0x([0-9A-Fa-f]+); // type:func",
                                                              open(ussym, encoding="utf8").read(), re.M)}
    return {us[n.rstrip("()")]: a for n, a in hand_syms(path, mod) if n.rstrip("()") in us}


def add_hand_syms(path, mod, symfile, unmapped):
    """Adds the hand-read data symbols to `symfile` and drops them from `unmapped`."""
    hand = hand_syms(path, mod)
    if not hand:
        return
    # `name()` rows are functions the map does not have (new in this version)
    new = {n for n, _ in hand if n.endswith("()")}
    hand = [(n[:-2] if n in new else n, a) for n, a in hand]
    kinds = {n[:-2]: "func" for n in new}
    names = {n for n, _ in hand}
    unmapped[:] = [r for r in unmapped if not (r[0] == mod and r[1] in names)]
    old = open(symfile, encoding="utf8").read().split("\n")
    # a function the map put at the wrong address keeps its line (type, source file), with the hand-read address
    funcs = {ln.split(" ", 1)[0]: ln for ln in old if "// type:func" in ln}
    lines = [ln for ln in old if ln.split(" ", 1)[0] not in names]
    at = next((i for i, ln in enumerate(lines) if ln.startswith(HEAD)), len(lines))
    lines[at:at] = [re.sub(r"= 0x[0-9A-Fa-f]+;", f"= 0x{a:08X};", funcs[n]) if n in funcs
                    else f"{n} = 0x{a:08X}; // type:{kinds.get(n, 'data')}" for n, a in hand]
    open(symfile, "w", newline="\n").write("\n".join(lines).rstrip("\n") + "\n")


def selftest():
    src = "a\n#if VERSION == VERSION_JP\nb\n#else\nc\n#endif\n#if VERSION >= VERSION_US\nd\n#endif\n#if 0\ne\n#endif"
    jt = jp_text(src)
    assert jt.split("\n") == ["a", "b", "e"], jt
    assert jp_text(src, "us").split("\n") == ["a", "c", "d", "e"]
    assert jp_text(src, "eu").split("\n") == ["a", "c", "d", "e"]
    assert version_if("#if defined(__MWERKS__) && VERSION >= VERSION_US", "jp") is None
    an = Anchors({0x100: {0x200: 5}, 0x110: {0x210: 3}, 0x200: {0x300: 2}, 0x300: {0x500: 4}})
    assert an.map(0x100) == 0x200 and an.map(0x108) == 0x208  # same delta on both sides
    assert an.map(0x250) is None  # different delta: not interpolated
    assert an.map(0x50) is None
    an2 = Anchors({0x1: {0x10: 1, 0x20: 1}})  # tie: no clear majority
    assert an2.map(0x1) is None
    mv = Anchors({0x100: {0x200: 1}, 0x200: {0x900: 1}, 0x300: {0x400: 1}}, (0x800, 0x800))  # 0x200 moved to .bss
    assert mv.map(0x150) == 0x250 and mv.map(0x250) == 0x350 and mv.map(0x200) == 0x900
    sh = Anchors({0x100: {0x200: 1}, 0x200: {0x2F0: 1}, 0x300: {0x400: 1}}, (0x800, 0x800))  # same section: a shift
    assert sh.map(0x150) is None
    rows = [(0x08804000, "a", 4, 0x08804100, "identical"), (0x08804010, "b", 4, 0x08804110, "close")]
    s, e = text_map(rows)
    assert s(0x08804010) == 0x08804110 and e(0x08804010) == 0x08804110 and e(0x08804010 + 8) is None
    assert e(0x08804010 - 4) == 0x08804100 + 12

    class Fake:  # words by vaddr (offset form), .data section, R32 relocations
        def __init__(self, words, data, rel=None):
            self.w, self.sec, self.rel = words, {".data": data, ".text": (0, 0x40)}, rel or {}

        def word(self, v):
            return self.w.get(v, 0)

        def masked(self, lo, hi):
            return [0 if self.rel.get(v) == R32 else self.word(v) for v in range(lo, hi, 4)]
    blk = {0x100: 7, 0x104: 8, 0x108: 9}
    U = Fake(blk, (0x100, 0x10))
    J = Fake({0x220: 1, 0x224: 7, 0x228: 8, 0x22C: 9}, (0x200, 0x40))
    assert content_find(U, J, 0x100 + BASE, 0x10C + BASE) == 0x224 + BASE
    J2 = Fake({0x220: 7, 0x224: 8, 0x228: 9, 0x230: 7, 0x234: 8, 0x238: 9}, (0x200, 0x40))
    assert content_find(U, J2, 0x100 + BASE, 0x10C + BASE) is None  # two places: ambiguous
    # pointer anchors: a US table at 0x100 pointing to function 0x10, JP table at 0x204 pointing to its JP copy 0x20
    rows2 = [(0x10 + BASE, "f", 4, 0x20 + BASE, "identical")]
    U3 = Fake({0x100: 0x10}, (0x100, 0x10), {0x100: R32})
    J3 = Fake({0x204: 0x20}, (0x200, 0x10), {0x204: R32})
    assert text_mapper(U3, rows2)(0x14 + BASE) == 0x24 + BASE
    pv = pointer_votes(U3, J3, rows2, Anchors({}))
    assert pv == {0x100 + BASE: {0x204 + BASE: 1}}, pv
    assert version_of_ranges("config/eu/ranges.json")[1] == "eu"
    assert version_of_ranges("config/jp/ranges.json")[1] == "jp"
    eu_src = "#if VERSION == VERSION_JP\njponly\n#else\n#if VERSION >= VERSION_EU\neuonly\n#else\nusonly\n#endif\n#endif"
    assert jp_text(eu_src, "eu").split("\n") == ["euonly"]
    assert jp_text(eu_src, "us").split("\n") == ["usonly"]
    assert jp_text(eu_src, "jp").split("\n") == ["jponly"]
    assert merge_ranges({"BOOT": {}, "liblabo": {"old": 1}}, {"liblabo": {"new": 2}}, True) == {"BOOT": {}, "liblabo": {"new": 2}}
    assert merge_ranges({"BOOT": {}}, {"liblabo": {"new": 2}}, False) == {"liblabo": {"new": 2}}
    um = merge_unmapped(["module\tname\tus_addr\ttype\tclass\n", "BOOT\tx\t0x08804000\tfunc\tmissing\n", "liblabo\ty\t0x08804010\tfunc\tdup\n"],
                        [("liblabo", "z", 0x08804020, "data", "")], ["liblabo"], True)
    assert um == ["module\tname\tus_addr\ttype\tclass", "BOOT\tx\t0x08804000\tfunc\tmissing", "liblabo\tz\t0x08804020\tdata\t"], um
    print("selftest OK")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--us", default="build/us/extracted")
    ap.add_argument("--jp")
    ap.add_argument("--map", default="build/region/jp")
    ap.add_argument("--sym", default="symbols/us")
    ap.add_argument("--out", default="symbols/jp")
    ap.add_argument("--ranges", default="config/jp/ranges.json")
    ap.add_argument("--offset-check", choices=("strict", "sized", "off"), default="strict",
                    help="symbol+offset check of the data references (OFFSET_CHECK)")
    ap.add_argument("--asm-only", action="store_true",
                    help="symbols only; ranges.json lists no C file (every file of the version stays asm: EU baseline)")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("modules", nargs="*")
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    global OFFSET_CHECK, FORCE, AUTO_ASM, JP_EDIT
    OFFSET_CHECK = a.offset_check
    if not (a.us and a.jp):
        ap.error("--us and --jp required")
    cfg_dir, ver = version_of_ranges(a.ranges)
    FORCE = read_asm_list(os.path.join(cfg_dir, "force_asm.txt"))
    AUTO_ASM = read_asm_list(os.path.join(cfg_dir, "auto_asm.txt"))
    JP_EDIT = read_asm_list(os.path.join(cfg_dir, f"{ver}_edit.txt"))
    os.makedirs(a.out, exist_ok=True)
    os.makedirs(os.path.dirname(a.ranges) or ".", exist_ok=True)
    mods = a.modules or sorted(f[:-4] for f in os.listdir(a.sym) if f.endswith(".txt"))
    existing, updates, unmapped = {}, {}, []
    try:
        existing = json.load(open(a.ranges)) if a.modules else {}
    except OSError:
        pass
    for mod in mods:
        fn = "boot.bin" if mod == "BOOT" else mod + ".prx"
        up, jp = find_file(a.us, fn), find_file(a.jp, fn)
        if not up or not jp:
            print(f"{mod}: file missing ({fn})", file=sys.stderr)
            continue
        U, J = Prx(up), Prx(jp)
        rows = read_map(os.path.join(a.map, mod + ".tsv"))
        an = gather_anchors(U, J, rows)
        exps = export_map(U, J)
        st = gen_symbols(mod, a.sym, rows, an, a.out, unmapped, stub_map(U, J) if mod == "BOOT" else None, U, J,
                         dedupe=True, ver=ver, exps=exps)
        add_hand_syms(os.path.join(cfg_dir, f"{ver}_syms.txt"), mod, os.path.join(a.out, mod + ".txt"), unmapped)
        if a.asm_only:
            updates[mod] = {}
            print(f"{mod:18} anchors={len(an.pairs):5} func {st['func']}/{st['func'] + st['func_un']} "
                  f"data {st['data']}/{st['data'] + st['data_un']} (asm only)", flush=True)
            continue
        stubs = stub_map(U, J)
        bad = {nm for m_, nm, _, _, _ in unmapped if m_ == mod}
        extra = {}
        rg = gen_ranges(mod, rows, an, U, J, stubs, bad, extra, sorted(st.get('dmap', [])), ver=ver,
                        ends=hand_ends(os.path.join(cfg_dir, f"{ver}_syms.txt"), mod),
                        funcs_at=hand_funcs(os.path.join(cfg_dir, f"{ver}_syms.txt"), mod, os.path.join(a.sym, mod + ".txt")))
        add_aliases(os.path.join(a.out, mod + ".txt"), mod, a.sym, extra)
        updates[mod] = rg
        q = sum(e["qualified"] for e in rg.values())
        print(f"{mod:18} anchors={len(an.pairs):5} func {st['func']}/{st['func'] + st['func_un']} "
              f"data {st['data']}/{st['data'] + st['data_un']} files C-reusable {q}/{len(rg)}", flush=True)
    allr = merge_ranges(existing, updates, bool(a.modules))
    json.dump(allr, open(a.ranges, "w", newline="\n"), indent=1, sort_keys=True)
    um_path = os.path.join(a.map, "unmapped.tsv")
    old_um = open(um_path).readlines() if a.modules and os.path.exists(um_path) else []
    with open(um_path, "w", newline="\n") as f:
        for ln in merge_unmapped(old_um, unmapped, updates.keys(), bool(a.modules)):
            f.write(ln + "\n")


if __name__ == "__main__":
    main()
