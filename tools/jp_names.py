#!/usr/bin/env python3
"""Pair the JP BOOT.BIN `.symtab` (the only unstripped Tag Force binary) with symbols/jp/BOOT.txt.

BOOT.BIN is a raw PRX (module-relative values, base 0x08804000). This tool reads its .symtab, .debug and
.line (the CodeWarrior records name the original source file of every project function), pairs every JP
symbol with the entry of symbols/jp/BOOT.txt at the same JP address, and writes:

  symbols/jp/BOOT.names.tsv    us_name jp_name jp_addr kind source_file jp_size us_size flags us_aliases jp_aliases
  symbols/jp/BOOT.files.tsv    link order of the original source files (first/last function, count)
  symbols/jp/gmodule_names.tsv one row per imported NID: names for gmodule imports of libehsys, carried over from the JP BOOT by NID
                               (a proposal only: symbols/jp/*.txt are NOT modified)

NID = SHA1(name)[0:4] as little endian u32, so every JP export name can be checked against the NIDs the
gmodules import. Only the stdlib is used.

usage: jp_names.py [--boot RAW_BOOT.BIN] [--sym symbols/jp/BOOT.txt] [--out symbols/jp] [--check] [--selftest]
  --check     print the report only (no files written)
  --selftest  unit checks, plus invariants on the real files when they are found
"""
import argparse
import collections
import difflib
import glob
import hashlib
import os
import re
import struct
import sys

BASE = 0x08804000
SRC_ROOT = "D:\\psp_yugi_JP\\"
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
AUTO = re.compile(r"^(D|func|sub|FUN|jp|L|lbl|data)_[0-9A-Fa-f]{6,8}$")
LINE = re.compile(r"^(\S+)\s*=\s*0x([0-9A-Fa-f]+);\s*//\s*(.*)$")
STT = {0: "notype", 1: "object", 2: "func", 3: "section"}


# ---------------------------------------------------------------- JP side

def nid(name):
    return struct.unpack("<I", hashlib.sha1(name.encode("latin1")).digest()[:4])[0]


def cstr(d, off):
    return d[off:d.index(b"\0", off)].decode("latin1")


class Prx:
    """Sections and symbols of the raw JP BOOT.BIN."""

    def __init__(self, path):
        d = self.d = open(path, "rb").read()
        if d[:4] != b"\x7fELF":
            raise ValueError("not an ELF/PRX: " + path)
        shoff = struct.unpack_from("<I", d, 0x20)[0]
        shentsize, shnum, shstr = struct.unpack_from("<HHH", d, 0x2E)
        raw = [struct.unpack_from("<10I", d, shoff + i * shentsize) for i in range(shnum)]
        names = raw[shstr]
        self.sec = []   # (name, type, addr, off, size, link)
        for s in raw:
            self.sec.append((cstr(d, names[4] + s[0]), s[1], s[3], s[4], s[5], s[6]))
        self.byname = {}
        for i, s in enumerate(self.sec):
            self.byname.setdefault(s[0], i)
        st = self.sec[self.byname[".symtab"]]
        strtab = self.sec[st[5]]
        self.syms = []  # (name, value, size, type, bind, shndx)
        for i in range(st[4] // 16):
            no, val, sz, info, _, shn = struct.unpack_from("<IIIBBH", d, st[3] + i * 16)
            self.syms.append((cstr(d, strtab[3] + no), val, sz, info & 15, info >> 4, shn))

    def addr_of(self, sym):
        """Absolute JP address of a symbol, or None for symbols that are not memory locations we map."""
        name, val, sz, typ, bind, shn = sym
        if shn == 0 or shn >= len(self.sec):
            return None
        sname, _, saddr, _, _, _ = self.sec[shn]
        if sname in (".text", ".sceStub.text", ".data", ".bss"):
            return BASE + saddr + val
        return None

    def section_data(self, name):
        s = self.sec[self.byname[name]]
        return self.d[s[3]:s[3] + s[4]]

    def shname(self, sym):
        return self.sec[sym[5]][0] if 0 < sym[5] < len(self.sec) else ""


def kind_of(prx, sym):
    name, val, sz, typ, bind, shn = sym
    sn = prx.shname(sym)
    if typ == 2 and sn == ".text":
        return "func"
    if typ == 1 and sn == ".sceStub.text":
        return "import"
    if typ == 1 and sn in (".data", ".bss"):
        return "object"
    if typ == 0 and sn == ".text" and name:
        return "label"
    return None


def source_map(prx):
    """{function address -> source path} from .debug_<f> (path text) and .line_<f> (first code address).

    Duplicate local names are paired by order of appearance in both sections."""
    dbg = prx.section_data(".debug")
    line = prx.section_data(".line")
    dsyms, lsyms = [], []
    for s in prx.syms:
        if s[3] != 3:
            continue
        sn = prx.shname(s)
        if sn == ".debug" and s[0].startswith(".debug_"):
            dsyms.append((s[1], s[0][7:]))
        elif sn == ".line" and s[0].startswith(".line_"):
            lsyms.append((s[1], s[0][6:]))
    dsyms.sort()
    lsyms.sort()
    all_off = sorted(set(s[1] for s in prx.syms if s[3] == 3 and prx.shname(s) == ".debug"))
    key = SRC_ROOT.encode()
    byname = collections.defaultdict(list)
    for off, name in dsyms:
        byname[name].append(off)
    nxt = {all_off[i]: (all_off[i + 1] if i + 1 < len(all_off) else len(dbg)) for i in range(len(all_off))}
    paths = {}
    for name, offs in byname.items():
        for j, off in enumerate(offs):
            i = dbg.find(key, off, nxt[off])
            if i >= 0:
                paths.setdefault(name, []).append(dbg[i:dbg.index(b"\0", i)].decode("latin1")[len(SRC_ROOT):])
    cnt = collections.Counter()
    out = {}
    for off, name in lsyms:
        addr = struct.unpack_from("<I", line, off + 4)[0]
        j = cnt[name]
        cnt[name] += 1
        if name in paths and j < len(paths[name]):
            out[BASE + addr] = paths[name][j]
    return out


# ---------------------------------------------------------------- US side (symbols/jp/BOOT.txt)

class UsEntry:
    __slots__ = ("name", "addr", "typ", "attrs", "size", "alias", "auto", "line")

    def __init__(self, name, addr, typ, attrs, line):
        self.name, self.addr, self.typ, self.attrs, self.line = name, addr, typ, attrs, line
        self.alias = "alias" in attrs
        self.auto = bool(AUTO.match(name)) or "jp-asm-name" in attrs
        self.size = None
        for a in attrs:
            if a.startswith("size:"):
                self.size = int(a[5:], 0)


def parse_us_line(line):
    m = LINE.match(line.strip())
    if not m:
        return None
    toks = m.group(3).split()
    typ, attrs = None, []
    for t in toks:
        if t.startswith("type:") and typ is None:
            typ = t[5:]
        else:
            attrs.append(t)
    if typ is None:
        return None
    return UsEntry(m.group(1), int(m.group(2), 16), typ, attrs, m.group(3))


def load_us(path):
    out = []
    for ln in open(path, encoding="utf-8"):
        e = parse_us_line(ln)
        if e:
            out.append(e)
    return out


def norm(n):
    return re.sub(r"[^a-z0-9]", "", n.lower())


# ---------------------------------------------------------------- pairing

def build(prx, us, srcs):
    by_addr = collections.defaultdict(list)
    for e in us:
        by_addr[e.addr].append(e)
    jp = []   # dict rows
    for s in prx.syms:
        k = kind_of(prx, s)
        if k is None:
            continue
        jp.append(dict(name=s[0], addr=prx.addr_of(s), size=s[2], kind=k, bind=s[4], sect=prx.shname(s)))
    jp_by_addr = collections.defaultdict(list)
    for r in jp:
        jp_by_addr[(r["addr"], r["kind"] == "object")].append(r)
    name_count = collections.Counter(r["name"] for r in jp if r["kind"] in ("func", "object"))

    # link-order runs (for inferred sources of SDK functions sitting inside a file's run)
    run = {}
    funcs = sorted((r for r in jp if r["kind"] == "func"), key=lambda r: r["addr"])
    order = []
    for r in funcs:
        f = srcs.get(r["addr"])
        if f:
            if f not in run:
                run[f] = [r["addr"], r["addr"] + r["size"], 0]
                order.append(f)
            run[f][1] = max(run[f][1], r["addr"] + r["size"])
            run[f][2] += 1

    us_funcs = sorted({e.addr for e in us if e.typ == "func" and "import" not in " ".join(e.attrs)})
    nxt_func = {a: (us_funcs[i + 1] if i + 1 < len(us_funcs) else None) for i, a in enumerate(us_funcs)}
    data_cover = sorted((e.addr, e.size) for e in us if e.typ == "data" and e.size)

    rows, used = [], set()
    for r in sorted((r for r in jp if r["kind"] != "label"), key=lambda r: (r["kind"] == "object", r["addr"])):
        if r["kind"] == "func":
            us_here = [e for e in by_addr.get(r["addr"], []) if e.typ == "func"]
        elif r["kind"] == "import":
            us_here = [e for e in by_addr.get(r["addr"], []) if e.typ == "func" and any(a.startswith("import:") for a in e.attrs)]
        else:
            us_here = [e for e in by_addr.get(r["addr"], []) if e.typ == "data"]
        used.update(id(e) for e in us_here)
        prim = [e for e in us_here if not e.alias and not e.auto]
        auto = [e for e in us_here if e.auto or e.alias]
        flags = []
        src = ""
        if r["kind"] == "func":
            src = srcs.get(r["addr"], "")
            if not src:
                for f, (a, b, _) in run.items():
                    if a < r["addr"] < b:
                        src, flags = f, flags + ["src_inferred"]
                        break
        if r["bind"] == 0:
            flags.append("static")
        if not IDENT.match(r["name"]):
            flags.append("jp_name_invalid")
        if name_count[r["name"]] > 1 and r["kind"] in ("func", "object"):
            flags.append("jp_name_dup")
        us_name, us_size, aliases = "", "", []
        if prim:
            us_name = prim[0].name
            aliases = [e.name for e in prim[1:]]
            if len(prim) > 1:
                flags.append("multi_us")
        elif us_here:
            us_name = us_here[0].name
            flags.append("us_auto")
            aliases = [e.name for e in us_here[1:]]
        else:
            flags.append("jp_only" if r["kind"] != "object" or not _covered(data_cover, r["addr"]) else "inside_us_block")
        if prim or us_here:
            if us_name == r["name"]:
                flags.append("same")
            elif "us_auto" not in flags:
                flags.append("renamed_nearly" if norm(us_name) == norm(r["name"]) else "renamed")
        sz = (prim or us_here or [None])[0]
        if r["kind"] == "func" and us_here:
            nx = nxt_func.get(r["addr"])
            if nx is not None:
                us_size = nx - r["addr"]
                if us_size < r["size"]:
                    flags.append("size_overlap")
                elif us_size - r["size"] >= 16:
                    flags.append("size_gap")
        elif r["kind"] == "object" and sz is not None and sz.size is not None:
            us_size = sz.size
            if us_size != r["size"]:
                flags.append("size_mismatch")
        jal = ",".join(x["name"] for x in jp_by_addr[(r["addr"], r["kind"] == "object")] if x is not r and x["kind"] == r["kind"])
        rows.append([us_name, r["name"], "0x%08X" % r["addr"], r["kind"], src, r["size"], us_size, ",".join(flags), ",".join(aliases), jal])
    # a US function symbol a few bytes off a JP-only function is the same function with a shifted start
    jo = [r for r in rows if r[3] == "func" and "jp_only" in r[7].split(",")]
    ucand = {}
    for e in us:
        if id(e) not in used and e.typ == "func" and not e.alias and not any(a.startswith("import:") for a in e.attrs):
            ucand[e.addr] = e
    for r in jo:
        ja = int(r[2], 16)
        best = min((a for a in ucand if abs(a - ja) <= 16), key=lambda a: abs(a - ja), default=None)
        if best is not None:
            e = ucand.pop(best)
            used.add(id(e))
            r[0] = e.name
            r[7] = ",".join(f for f in r[7].split(",") if f != "jp_only") + ",us_near(%+d)" % (best - ja)
    for e in us:
        if id(e) in used or e.alias or any(a.startswith("import:") for a in e.attrs):
            continue
        ev = "us_only" + (",auto" if e.auto else "")
        where = [r for r in jp if r["kind"] == ("func" if e.typ == "func" else "object") and r["addr"] < e.addr < r["addr"] + r["size"]]
        ev += (",inside_jp(%s)" % where[0]["name"]) if where else ",jp_gap"
        rows.append([e.name, "", "0x%08X" % e.addr, e.typ, "", "", e.size or "", ev, "", ""])
    return rows, order, run


def _covered(cover, addr):
    for a, s in cover:
        if a <= addr < a + s:
            return True
    return False


# ---------------------------------------------------------------- gmodule proposal

def gmodule_rows(prx, symdir, jp_names):
    """Imports of libehsys in symbols/jp/<gmodule>.txt carry `nid:XXXXXXXX`; the JP BOOT name hashing to it
    is the carried-over name (the JP symbols the NID is computed from are authoritative)."""
    by_nid = collections.defaultdict(list)
    for r in jp_names:
        if r["kind"] == "import" or (r["kind"] in ("func", "object") and r["bind"] == 1):
            by_nid[nid(r["name"])].append(r)
    rows = []
    for path in sorted(glob.glob(os.path.join(symdir, "lib*.txt"))):
        mod = os.path.basename(path)[:-4]
        if mod == "BOOT":
            continue
        for ln in open(path, encoding="utf-8"):
            e = parse_us_line(ln)
            if not e:
                continue
            if "import:libehsys" not in e.attrs:
                continue
            n = [a for a in e.attrs if a.startswith("nid:")]
            if not n:
                continue
            v = int(n[0][4:], 16)
            c = by_nid.get(v, [])
            if not c:
                st, jn, ba = "nid_not_in_jp_symtab", "", ""
            else:
                jn, ba = c[0]["name"], "0x%08X" % c[0]["addr"]
                st = "same" if jn == e.name else ("us_auto" if AUTO.match(e.name) or e.name.startswith("ehsys_") else "rename")
                if len(c) > 1:
                    st += ",nid_collision"
            rows.append([mod, "0x%08X" % e.addr, "%08X" % v, e.name, jn, ba, st])
    return rows


# ---------------------------------------------------------------- report / output

def by_nid_rows(gm):
    """One row per imported NID: the same NID is imported by many gmodules under one (US) name."""
    g = collections.OrderedDict()
    for mod, stub, n, usn, jpn, ba, st in gm:
        e = g.setdefault(n, [n, jpn, ba, [], set(), set(), []])
        if usn not in e[3]:
            e[3].append(usn)
        e[4].add(st)
        e[5].add(mod)
    out = []
    for n, e in sorted(g.items()):
        st = sorted(e[4])
        out.append([n, e[1], e[2], ",".join(e[3]), "/".join(st), len(e[5]), ",".join(sorted(e[5]))])
    return out


def write_tsv(path, header, rows):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\t".join(header) + "\n")
        for r in rows:
            f.write("\t".join(str(x) for x in r) + "\n")


NAMES_HDR = ["us_name", "jp_name", "jp_addr", "kind", "source_file", "jp_size", "us_size", "flags", "us_aliases", "jp_aliases"]


def report(rows, order, run, gm, out):
    P = lambda *a: print(*a, file=out)
    F = lambda r: set(r[7].split(",")) if r[7] else set()
    for kind in ("func", "object", "import"):
        ks = [r for r in rows if r[3] == kind and r[1]]
        f = [F(r) for r in ks]
        paired = [x for r, x in zip(ks, f) if r[0]]
        P("%-7s JP symbols %5d  paired with a BOOT.txt entry %5d  | jp_only %4d | us_auto(placeholder) %4d"
          % (kind, len(ks), len(paired), sum("jp_only" in x for x in f), sum("us_auto" in x for x in f)))
        cnt = [sum(k in x for x in f) for k in ("same", "renamed_nearly", "renamed", "multi_us", "static", "jp_name_invalid", "jp_name_dup")]
        cnt.append(sum(("size_overlap" in x or "size_gap" in x or "size_mismatch" in x) for x in f))
        P("        same name %d, renamed_nearly %d, renamed %d, multi_us %d, static %d, jp_name_invalid %d, jp_name_dup %d, size flags %d" % tuple(cnt))
        if kind == "object":
            P("        inside an existing sized US data block: %d" % sum("inside_us_block" in x for x in f))
        if kind == "func":
            P("        with source file: %d (inferred %d)" % (sum(1 for r in ks if r[4]), sum("src_inferred" in x for x in f)))
    uo = [r for r in rows if not r[1]]
    P("US entries with no JP symbol at their address (us_only): funcs %d, data %d (placeholder names %d); inside a JP symbol %d, in an unsized JP gap %d"
      % (sum(r[3] == "func" for r in uo), sum(r[3] != "func" for r in uo), sum("auto" in r[7].split(",") for r in uo),
         sum("inside_jp" in r[7] for r in uo), sum("jp_gap" in r[7] for r in uo)))
    P("source files: %d, functions with a source: %d" % (len(order), sum(v[2] for v in run.values())))
    st = collections.Counter(r[6] for r in gm)
    nr = by_nid_rows(gm)
    P("gmodule libehsys imports: %d lines, %d distinct NIDs -> lines %s; NIDs %s"
      % (len(gm), len(nr), dict(st), dict(collections.Counter(r[4] for r in nr))))


def selftest(boot, symfile, symdir):
    assert nid("module_start") == 0xD632ACDB, hex(nid("module_start"))
    assert IDENT.match("EfsNode_GetPckt") and not IDENT.match("@750") and not IDENT.match("$LC0") and not IDENT.match(".text")
    e = parse_us_line("sceGuInit = 0x08804A44; // type:func jp:close usrc:src/BOOT/libgu_gcc.c")
    assert e and e.addr == 0x08804A44 and e.typ == "func" and not e.auto and not e.alias
    e = parse_us_line("D_088DBA1C = 0x088DBA1C; // type:data alias jp-asm-name")
    assert e.auto and e.alias
    e = parse_us_line("cardlist = 0x08BD21F8; // type:data size:0x44 CardList")
    assert e.size == 0x44 and e.typ == "data"
    assert parse_us_line("// comment only") is None
    assert norm("Sce_Gu-Init") == "scegu" + "init"
    # synthetic pairing: 3 JP symbols vs a hand-made US list
    class FakePrx(Prx):
        def __init__(self):
            pass
        sec = [("", 0, 0, 0, 0, 0)] * 4 + [(".text", 1, 0, 0, 0, 0)]
        syms = [("A", 0x10, 0x20, 2, 1, 4), ("B", 0x30, 0x10, 2, 0, 4), ("@1", 0x40, 4, 2, 0, 4)]
    us = [parse_us_line("old_a = 0x%08X; // type:func" % (BASE + 0x10)),
          parse_us_line("old_a2 = 0x%08X; // type:func" % (BASE + 0x10)),
          parse_us_line("gone = 0x%08X; // type:func" % (BASE + 0x80))]
    rows, _, _ = build(FakePrx(), us, {BASE + 0x10: "x/a.c"})
    ra = [r for r in rows if r[1] == "A"][0]
    assert ra[0] == "old_a" and "multi_us" in ra[7] and ra[4] == "x/a.c" and "old_a2" in ra[8], ra
    rb = [r for r in rows if r[1] == "B"][0]
    assert "jp_only" in rb[7] and "static" in rb[7], rb
    assert "jp_name_invalid" in [r for r in rows if r[1] == "@1"][0][7]
    assert any(r[0] == "gone" and "us_only" in r[7] for r in rows)
    n_real = 0
    if boot and os.path.exists(boot) and os.path.exists(symfile):
        prx = Prx(boot)
        srcs = source_map(prx)
        us = load_us(symfile)
        rows, order, run = build(prx, us, srcs)
        # 1. all 85 source files, one contiguous run each (the notes' claim)
        assert len(order) == 85, len(order)
        # 2. exported JP names hash to the NIDs the .rodata.sceNid table lists
        nids = prx.section_data(".rodata.sceResident")
        have = set(struct.unpack_from("<I", nids, o)[0] for o in range(0, len(nids) - 3, 4))
        exp = [s for s in prx.syms if s[4] == 1 and s[3] == 2 and nid(s[0]) in have]
        assert len(exp) > 1000, len(exp)
        # 3. imports: nearly every JP stub name equals the BOOT.txt import name at that address (rest: NID-only names)
        imp = [r for r in rows if r[3] == "import"]
        assert len(imp) == 274 and sum("same" in r[7].split(",") for r in imp) > 250, len(imp)
        # 4. data pairing hit rate is far above chance (the section mapping is right)
        obj_hit = sum(1 for r in rows if r[3] == "object" and r[0])
        assert obj_hit > 150, obj_hit
        # 5. most paired functions are not size_overlap (address mapping sane)
        fp = [r for r in rows if r[3] == "func" and r[0]]
        assert sum("size_overlap" in r[7] for r in fp) < len(fp) * 0.05
        n_real = len(rows)
    print("selftest ok" + ("; real-file invariants checked on %d rows" % n_real if n_real else "; real BOOT.BIN not found, unit checks only"))


def find_boot(hint):
    if hint:
        return hint
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.dirname(here)
    cands = [os.path.join(root, "build/jp/extracted/PSP_GAME/SYSDIR/BOOT.BIN")]
    p = root
    for _ in range(5):          # worktrees live under <repo>/.claude/worktrees/<name>
        p = os.path.dirname(p)
        cands.append(os.path.join(p, "build/jp/extracted/PSP_GAME/SYSDIR/BOOT.BIN"))
    for c in cands:
        if os.path.exists(c):
            return c
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--boot")
    ap.add_argument("--sym", default="symbols/jp/BOOT.txt")
    ap.add_argument("--out", default="symbols/jp")
    ap.add_argument("--check", action="store_true", help="report only, write nothing")
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args()
    boot = find_boot(a.boot)
    if a.selftest:
        selftest(boot, a.sym, os.path.dirname(a.sym))
        return
    if not boot:
        sys.exit("raw JP BOOT.BIN not found; pass --boot")
    prx = Prx(boot)
    srcs = source_map(prx)
    us = load_us(a.sym)
    rows, order, run = build(prx, us, srcs)
    jpn = [dict(name=s[0], addr=prx.addr_of(s), size=s[2], kind=kind_of(prx, s), bind=s[4]) for s in prx.syms if kind_of(prx, s)]
    gm = gmodule_rows(prx, a.out, jpn)
    report(rows, order, run, gm, sys.stdout)
    if a.check:
        return
    write_tsv(os.path.join(a.out, "BOOT.names.tsv"), NAMES_HDR, rows)
    files = [[i + 1, f, "0x%08X" % run[f][0], "0x%08X" % run[f][1], run[f][2]] for i, f in enumerate(order)]
    write_tsv(os.path.join(a.out, "BOOT.files.tsv"), ["order", "source_file", "first", "last_end", "funcs"], files)
    write_tsv(os.path.join(a.out, "gmodule_names.tsv"),
              ["nid", "jp_name", "boot_addr", "us_names", "status", "n_modules", "modules"], by_nid_rows(gm))
    print("wrote BOOT.names.tsv (%d rows), BOOT.files.tsv (%d), gmodule_names.tsv (%d NIDs)" % (len(rows), len(files), len(by_nid_rows(gm))))


if __name__ == "__main__":
    main()
