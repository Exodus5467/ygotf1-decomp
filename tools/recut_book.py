# Bookkeeping after re-cutting BOOT files into original translation units.
# usage: python3 tools/recut_book.py --old a b ... --new common/x/y src/main/z ...   (ids under src/BOOT, new files written)
#        [--jp-addr 0xUS=0xJP ...] extra US->JP boundary addresses (data markers), [--keep-old] [--dry]
import argparse, json, os, re
ap = argparse.ArgumentParser()
ap.add_argument("--old", nargs="+", required=True); ap.add_argument("--new", nargs="+", required=True)
ap.add_argument("--jp-addr", nargs="*", default=[]); ap.add_argument("--dry", action="store_true")
a = ap.parse_args()
M = "BOOT"
MARK = re.compile(r"//\s*@(range|asm|gcc|data|rodata|bss)\s+0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)")
def rd(p): return open(p, encoding="utf8", newline="").read()
def wr(p, s):
    if not a.dry: open(p, "w", encoding="utf8", newline="").write(s)
new_marks = {n: [(k, int(x, 16), int(y, 16)) for k, x, y in MARK.findall(rd(f"src/{M}/{n}.c"))] for n in a.new}
new_range = {n: next((lo, hi) for k, lo, hi in ms if k == "range") for n, ms in new_marks.items()}
# 1. symbols: functions of the old files -> the new file whose @range holds their US address
FUNC = re.compile(r"^(\w+) = (0x[0-9A-Fa-f]+);(.*?)matched src/BOOT/(\S+)\.c\b", re.M)
us = rd("symbols/us/BOOT.txt"); owner = {}; old_of = {}
for m in FUNC.finditer(us):
    if m.group(4) in a.old:
        ad = int(m.group(2), 16)
        if "type:func" in m.group(3):
            tgt = [n for n, (lo, hi) in new_range.items() if lo <= ad < hi]
        else:  # data: the file whose @data/@rodata/@bss range holds it
            tgt = sorted({n for n, ms in new_marks.items() for k, lo, hi in ms if k in ("data", "rodata", "bss") and lo <= ad < hi})
            if not tgt:  # no marker holds it (common/.bss without @bss): the new file that defines it
                d = re.compile(rf"^(?!extern)[^\n(]*\b{m.group(1)}\b[^\n(]*(=|;)", re.M)
                tgt = [n for n in a.new if d.search(rd(f"src/{M}/{n}.c"))]
        assert len(tgt) == 1, (m.group(1), hex(ad), tgt)
        owner[m.group(1)] = tgt[0]; old_of[m.group(1)] = m.group(4)
for p in ("symbols/us/BOOT.txt", "symbols/jp/BOOT.txt"):
    wr(p, FUNC.sub(lambda m: m.group(0) if m.group(1) not in owner else
                   f"{m.group(1)} = {m.group(2)};{m.group(3)}matched src/BOOT/{owner[m.group(1)]}.c", rd(p)))
print(f"symbols: {len(owner)} functions reassigned", {n: sum(1 for v in owner.values() if v == n) for n in a.new})
# 2. JP table: map every marker address of the new files
usaddr = {m.group(1): int(m.group(2), 16) for m in FUNC.finditer(us) if "type:func" in m.group(3)}
jpt = rd("symbols/jp/BOOT.txt")
jpaddr = {m.group(1): int(m.group(2), 16) for m in re.finditer(r"^(\w+) = (0x[0-9A-Fa-f]+); // type:func", jpt, re.M)}
by_us = {ad: jpaddr[n] for n, ad in usaddr.items() if n in jpaddr}
extra = {int(k, 16): int(v, 16) for k, v in (x.split("=") for x in a.jp_addr)}
p = "config/jp/ranges.json"; r = json.load(open(p)); b = r[M]
olds = [b.get(o) for o in a.old]
known = {}
for e in olds:
    if e: known.update({int(k, 16): v for k, v in e["map"].items()})
known.update(extra)
qual = all(e and e["qualified"] for e in olds)
for o in a.old: b.pop(o, None)
for n, ms in new_marks.items():
    mp = {}
    for k, lo, hi in ms:
        for ad in (lo, hi):
            v = known.get(ad, by_us.get(ad))
            if v is None and k == "range" and ad == new_range[n][1]:  # end of a range = start of the next function
                v = by_us.get(ad)
            assert v is not None or not qual, f"{n}: no JP address for {hex(ad)} (@{k}); pass --jp-addr"
            if v is not None: mp[format(ad, "#x")] = v
    b[n] = {"map": dict(sorted(mp.items(), key=lambda kv: int(kv[0], 16))), "qualified": qual,
            "why": "".join(e["why"] for e in olds if e)}
r[M] = dict(sorted(b.items()))
if not a.dry: json.dump(r, open(p, "w", newline="\n"), indent=1)
print("ranges.json:", {n: (len(b[n]["map"]), b[n]["qualified"]) for n in a.new})
# 3. progress rows
pg = rd("docs/original/progress.md").split("\n")
idx = [i for i, l in enumerate(pg) if any(l.startswith(f"| [`{o}.c`](../src/BOOT/{o}.c)") for o in a.old)]
assert idx, "no progress rows"
desc_of = {}
for i in idx:
    o = re.match(r"\| \[`(\S+)\.c`\]", pg[i]).group(1); desc_of[o] = pg[i].split(" | ")[4].rstrip(" |")
descs = list(desc_of.values())
rows = []
for n in sorted(a.new, key=lambda n: new_range[n][0]):
    lo, hi = new_range[n]
    asm = [(x, y) for k, x, y in new_marks[n] if k == "asm"]
    fns = [ad for nm, ad in usaddr.items() if owner.get(nm) == n]
    src_olds = sorted({old_of[nm] for nm in owner if owner[nm] == n}, key=a.old.index)
    na = sum(1 for ad in fns if any(x <= ad < y for x, y in asm))
    rows.append(f"| [`{n}.c`](../src/BOOT/{n}.c) | 0x{lo:08X}-0x{hi:08X} | {len(fns) - na} | {na} | arquivo original `{n}.c` (antes {' + '.join(o + '.c' for o in src_olds)}): {'; '.join(desc_of[o] for o in src_olds)} |")
pg[idx[0]:idx[0] + 1] = rows
for i in reversed(idx[1:]):
    del pg[i + len(rows) - 1]
wr("docs/original/progress.md", "\n".join(pg))
if not a.dry:
    for o in a.old: os.remove(f"src/{M}/{o}.c")
print("old rows:", " / ".join(descs)[:300])
# 4. lists keyed by `BOOT/<id>` (JP edits, JP todo, matching queues): name the new file by hand
for lp in ("config/jp/jp_edit.txt", "config/jp/jp_todo.txt", "config/jp/force_asm.txt", "config/jp/auto_asm.txt",
           "docs/original/matching_queue.tsv", "docs/original/matching_skip.tsv"):
    if os.path.exists(lp):
        for i, ln in enumerate(open(lp, encoding="utf8"), 1):
            if any(re.match(rf"{M}/{re.escape(o)}(\s|$)", ln) for o in a.old):
                print(f"UPDATE BY HAND {lp}:{i}: {ln.rstrip()}")
