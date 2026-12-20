#!/usr/bin/env python3
"""slad_names.py: propose (and optionally apply) names for placeholder symbols from ext/SLAD-tf-eu-decomp.

SLAD's decomp/<module>/ names functions in two places: `constexpr uint32_t Name = offsetOf(0xADDR)` constants (headers and
.cpp) and README tables (`Name` | `FUN_xxxxxxxx`). Their addresses are EU guest addresses of the module as loaded; ours
are EU ELF addresses based at 0x08804000, so  ours = theirs - (module base - 0x08804000).

Only symbols whose current name is a placeholder (ends in a hex suffix such as duel_card_e5b88, or func_/FUN_ plus an
address) and whose line is `type:func` get a proposal. The CamelCase name becomes snake_case with the module's usual prefix
(`duel_` in libduel_eng). Collisions (new name already used as any symbol) and two proposals for one address are reported
and skipped. Renaming is simultaneous and by whole word over the repo, reusing tools/jp_rename.py (strings untouched).

usage: slad_names.py [--module M ...] [--apply] [--map OUT.tsv] [--slad DIR]
       without --apply it only reports. Sanity check: --selftest."""
import argparse, os, re, subprocess, sys, collections

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import jp_rename as jr  # rename_text, files, CODE

OUR_BASE = 0x08804000
# where each SLAD module sits when it is loaded (decomp/<m>/*.h `kModuleBase`/`kBase`); BOOT is left out: its names come from the JP .symtab
BASES = {"libduel_eng": 0x09E6B800, "libduel_draw": 0x09A15300, "libfield": 0x091C4600,
         "libstory": 0x08EFCA00, "libtitle": 0x08EFCA00, "libduel_mgr": 0x08EFCA00, "libconv_machine": 0x08EFCA00,
         "libhtml_view": 0x08EFCA00, "liblabo": 0x08EFCA00, "libpassword": 0x08EFCA00, "libtutoriallist": 0x08EFCA00}
OUR_MODULE = {"boot": "BOOT"}

HEXSUF = re.compile(r"_[0-9a-fA-F]{3,8}$")
ADDRNAME = re.compile(r"^(func|FUN|sub|libduel_eng|libfield|libstory)_?[0-9A-Fa-f]{6,8}$")
CONST = re.compile(r"\b([A-Z]\w*)\s*=\s*(?:offsetOf|off)\(\s*0x([0-9A-Fa-f]{8})\s*\)")
ROW = re.compile(r"^\|\s*`([A-Z]\w*)`[^|]*\|\s*`FUN_([0-9a-f]{8})`", re.M)
IDENT = re.compile(r"^[A-Za-z_]\w*$")


def is_placeholder(name):
    if ADDRNAME.match(name):
        return True
    m = HEXSUF.search(name)
    return bool(m) and any(c.isdigit() for c in m.group(0)) and not name.startswith("_")  # `__adddf3` is an SDK name, not a placeholder


def snake(name):
    hexes = []
    name = re.sub(r"0x[0-9A-Fa-f]+", lambda m: hexes.append(m.group(0).lower()) or f"zqz{len(hexes) - 1}zqz", name)
    s = re.sub(r"(?<=[a-z])(?=[A-Z])|(?<=[0-9])(?=[A-Z][a-z])|(?<=[A-Z])(?=[A-Z][a-z])", "_", name).lower()
    s = re.sub(r"_+", "_", s)
    return re.sub(r"zqz(\d+)zqz", lambda m: hexes[int(m.group(1))], s)


def read_symbols(mod, version="eu"):
    """addr -> (name, whole line); also all names of every symbols/<v>/*.txt (for collisions)."""
    out = {}
    p = os.path.join(ROOT, "symbols", version, f"{mod}.txt")
    for ln in open(p, encoding="utf8"):
        m = re.match(r"(\w+) = 0x([0-9A-Fa-f]+); // (.*)", ln.rstrip("\r\n"))
        if m:
            out[int(m.group(2), 16)] = (m.group(1), m.group(3))
    return out


def all_names():
    names = set()
    for v in ("us", "eu", "jp"):
        d = os.path.join(ROOT, "symbols", v)
        if os.path.isdir(d):
            for f in os.listdir(d):
                if f.endswith(".txt"):
                    for ln in open(os.path.join(d, f), encoding="utf8", errors="replace"):
                        m = re.match(r"(\w+) = 0x", ln)
                        if m:
                            names.add(m.group(1))
    return names


def slad_entries(slad, module, all_sources=False):
    """[(Name, theirAddr)] from the module's sources, in file order, names deduplicated by address."""
    d = os.path.join(slad, "decomp", module)
    res = []
    for root, _, fs in sorted(os.walk(d)):
        for f in sorted(fs):
            if f.endswith((".h", ".md")) or (all_sources and f.endswith(".cpp")):
                t = open(os.path.join(root, f), encoding="utf8", errors="replace").read()
                pat = ROW if f.endswith(".md") else CONST
                res += [(m.group(1), int(m.group(2), 16)) for m in pat.finditer(t)]
    return res


def prefix_of(syms):
    """most common first token (before `_`) among non-placeholder function names of the module."""
    c = collections.Counter(n.split("_")[0] for n, l in syms.values() if "type:func" in l and not is_placeholder(n) and "_" in n)
    return c.most_common(1)[0][0] if c else ""


def propose(slad, module, taken, all_sources=False):
    our = OUR_MODULE.get(module, module)
    syms = read_symbols(our)
    delta = BASES[module] - OUR_BASE
    pre = prefix_of(syms)
    cand = collections.defaultdict(set)
    for name, a in slad_entries(slad, module, all_sources):
        cand[a - delta].add(name)
    rows, skipped = {}, []
    used = collections.Counter()
    for a, names in sorted(cand.items()):
        if a not in syms:
            continue
        old, line = syms[a]
        if not is_placeholder(old) or "type:func" not in line:
            continue
        if len(names) > 1:
            skipped.append((old, "/".join(sorted(names)), "several SLAD names for one address"))
            continue
        if re.search(r"[Uu]nknown", next(iter(names))):
            skipped.append((old, next(iter(names)), "SLAD name is a field placeholder (unknown)"))
            continue
        base = snake(next(iter(names)))
        new = base if (not pre or base.startswith(pre + "_")) else f"{pre}_{base}"
        if not IDENT.match(new):
            skipped.append((old, new, "not an identifier"))
        elif new in taken:
            skipped.append((old, new, "name already used"))
        else:
            used[new] += 1
            rows[old] = new
    for old, new in list(rows.items()):
        if used[new] > 1:
            del rows[old]
            skipped.append((old, new, "same new name proposed twice"))
    return rows, skipped


def selftest():
    assert snake("FindCardEffectEntryOfKind") == "find_card_effect_entry_of_kind"
    assert snake("CountSlotEffectCode0x1A90") == "count_slot_effect_code0x1a90", snake("CountSlotEffectCode0x1A90")
    assert snake("IsGlobal7D4C8SetAndState11") == "is_global7d4c8_set_and_state11", snake("IsGlobal7D4C8SetAndState11")
    assert not is_placeholder("__adddf3")
    assert snake("CardHasAttribute") == "card_has_attribute"
    assert is_placeholder("duel_card_e5b88") and is_placeholder("duel_dfc10") and is_placeholder("func_088E24A0")
    assert not is_placeholder("duel_cmd") and not is_placeholder("duel_can_pay") and not is_placeholder("duel_add")
    t = "| `FooBar` | `FUN_09f49ca0` | x |\nconstexpr uint32_t BazQux = offsetOf(0x09F4A6B8);\n"
    assert ROW.findall(t) == [("FooBar", "09f49ca0")] and CONST.findall(t) == [("BazQux", "09F4A6B8")]
    print("selftest ok")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--module", action="append", help="SLAD module dir (default: all with a known base)")
    ap.add_argument("--slad", default=os.path.join(ROOT, "ext", "SLAD-tf-eu-decomp"))
    ap.add_argument("--all-sources", action="store_true", help="also read the .cpp files: their constants are file-local labels (ForwardStep, OwnerQuery...) that are often not meaningful names")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--map", help="write old<TAB>new TSV")
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    os.chdir(ROOT)
    taken = all_names()
    m, skipped = {}, []
    for mod in a.module or sorted(BASES):
        if not os.path.isdir(os.path.join(a.slad, "decomp", mod)):
            continue
        try:
            rows, sk = propose(a.slad, mod, taken | set(m.values()), a.all_sources)
        except FileNotFoundError:
            continue
        print(f"{mod}: {len(rows)} renames, {len(sk)} skipped")
        for old in rows:
            if old in m:
                sk.append((old, rows[old], "already proposed by another module"))
        m.update({k: v for k, v in rows.items() if k not in m})
        skipped += sk
    for old, new, why in skipped:
        print(f"  SKIP {old} -> {new}: {why}")
    # same placeholder name defined in several modules would make a global word rename ambiguous: keep only unique old names
    for old, new in sorted(m.items()):
        print(f"  {old} -> {new}")
    fl = jr.files()
    changed, n_occ = [], 0
    for f in fl:
        try:
            t = open(f, encoding="utf8", newline="").read()
        except (OSError, UnicodeDecodeError):
            continue
        c = {}
        n = jr.rename_text(t, m, f.endswith(jr.CODE), c)
        if n != t:
            changed.append(f)
            n_occ += sum(c.values())
            if a.apply:
                with open(f, "w", encoding="utf8", newline="") as o:
                    o.write(n)
    print(f"{len(m)} renames, {n_occ} occurrences in {len(changed)} files", "(applied)" if a.apply else "(dry run, use --apply)")
    if a.map:
        with open(a.map, "w", encoding="utf8", newline="\n") as o:
            for old, new in sorted(m.items()):
                o.write(f"{old}\t{new}\n")


if __name__ == "__main__":
    sys.exit(main())
