#!/usr/bin/env python3
"""Applies the original JP BOOT names (symbols/jp/BOOT.names.tsv) across the whole repository, in both regions.

usage: jp_rename.py [--apply] [--skip FILE] [--map OUT.tsv]
Without --apply it only reports (map, collisions, occurrence count per folder). Simultaneous per-word replacement
(swaps and chains work); string and character literals in .c/.h are not touched (the bytes have to keep
matching). Names that are not C identifiers, repeated ones (statics) or ones that already exist as another identifier go into the
collision list and keep the US name (the `jp:` stays in the table). Each renamed line of symbols/us/BOOT.txt and
symbols/jp/BOOT.txt gets the attribute `us:<old name>` at the end of the line (the parsers require `// type:` first).
Sanity check: --selftest."""
import argparse
import csv
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
TOK = re.compile(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'|[A-Za-z_][A-Za-z0-9_]*", re.S)
WORD = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
CODE = (".c", ".h", ".inc")
TEXT = CODE + (".txt", ".tsv", ".md", ".py", ".yaml", ".s", ".sh", ".mk", ".ld")
SKIP_FILES = {"symbols/jp/BOOT.names.tsv", "symbols/jp/BOOT.files.tsv", "symbols/jp/gmodule_names.tsv"}
DIRS = ["src", "include", "platform", "symbols", "config", "docs", "tools", "Makefile"]
SKIP_PREFIX = ("tools/ext/", "tools/jp_names.py", "tools/jp_rename.py", "tools/psp_nids.txt")


def load_map(path):
    rows = list(csv.DictReader(open(path, encoding="utf8", newline=""), delimiter="\t"))
    jp_count = {}
    for r in rows:
        jp_count[r["jp_name"]] = jp_count.get(r["jp_name"], 0) + 1
    m, skipped = {}, []
    for r in rows:
        us, jp, fl = r["us_name"], r["jp_name"], set(r["flags"].split(","))
        if not us or not jp or us == jp or r["kind"] not in ("func", "object", "import"):
            continue
        if not ({"renamed", "renamed_nearly", "us_auto"} & fl):
            continue
        why = None
        if re.match(r"^(D_|func_|jtbl_|L)[0-9A-Fa-f]{8}$", us):
            why = "US name is an address placeholder (no symbols line defines it)"
        elif not IDENT.match(jp) or "jp_name_invalid" in fl:
            why = "jp name is not a C identifier"
        elif "jp_name_dup" in fl or jp_count[jp] > 1:
            why = "jp name repeated (static)"
        elif "size_mismatch" in fl or "inside_us_block" in fl:
            why = "size/block differs"
        if why:
            skipped.append((us, jp, why))
        else:
            m[us] = jp
    return m, skipped


def files():
    out = subprocess.run(["git", "ls-files"] + DIRS, cwd=ROOT, capture_output=True, text=True, check=True).stdout.split("\n")
    return [f for f in out if f and f.endswith(TEXT + ("Makefile",)) and f not in SKIP_FILES and not f.startswith(SKIP_PREFIX)]


def repl_words(text, m, counts):
    def one(x):
        n = m.get(x.group(0))
        if n:
            counts[x.group(0)] = counts.get(x.group(0), 0) + 1
            return n
        return x.group(0)
    return WORD.sub(one, text)


def rename_text(text, m, code, counts):
    if not code:
        return repl_words(text, m, counts)

    def one(x):
        s = x.group(0)
        if s[0] in "\"'":
            return s
        if s[0] == "/":
            return repl_words(s, m, counts)
        n = m.get(s)
        if n:
            counts[s] = counts.get(s, 0) + 1
            return n
        return s
    return TOK.sub(one, text)


def add_us_attr(text, m):
    """symbols lines `old = 0x...; // attrs` -> `new = 0x...; // attrs us:old` (call after the word rename)."""
    inv = {v: k for k, v in m.items()}
    out = []
    for ln in text.split("\n"):
        x = re.match(r"^(\w+) = 0x[0-9A-Fa-f]+; // ", ln)
        if x and x.group(1) in inv and " us:" not in ln:
            cr = ln.endswith(chr(13))
            ln = ln.rstrip(chr(13)) + " us:" + inv[x.group(1)] + (chr(13) if cr else "")
        out.append(ln)
    return "\n".join(out)


def selftest():
    m = {"a_b": "sceA", "x": "y", "y": "x"}
    c = {}
    assert rename_text('f(a_b, x); /* a_b */ s = "a_b"; c = \'x\'; // y\n', m, True, c) == 'f(sceA, y); /* sceA */ s = "a_b"; c = \'x\'; // x\n'
    assert rename_text("a_b x_y", m, False, {}) == "sceA x_y"
    assert add_us_attr("sceA = 0x08804000; // type:func foo", m).count("us:a_b") == 1
    print("selftest ok")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--selftest", action="store_true")
    ap.add_argument("--map", help="write the applied map as TSV")
    ap.add_argument("--exclude", help="file with us names to leave alone, one per line")
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    os.chdir(ROOT)
    m, skipped = load_map("symbols/jp/BOOT.names.tsv")
    if a.exclude and os.path.exists(a.exclude):
        for ln in open(a.exclude, encoding="utf8"):
            ln = ln.split("#")[0].strip()
            if ln:
                m.pop(ln, None)
    fl = files()
    # collisions: the new name already exists as an identifier that is not itself being renamed
    existing = {}
    for f in fl:
        d = f.split("/")[0]
        if d not in ("src", "include", "platform", "symbols") or f.startswith("symbols/jp/") and not f.endswith(".txt"):
            continue
        try:
            t = open(f, encoding="utf8", errors="replace", newline="").read()
        except OSError:
            continue
        if f.endswith(CODE):  # identifiers in code only: comments and strings do not collide
            ids = {x for x in TOK.findall(t) if x[0] not in "/\"'"}
        elif d == "symbols":  # symbol names only (first token of each line)
            ids = {ln.split(" ")[0] for ln in t.splitlines() if " = 0x" in ln}
        else:
            continue
        for w in ids:
            existing.setdefault(w, set()).add(d)
    # macros: a `#define OLD ...` whose left side is a renamed function changes what every use resolves to
    macros = set()
    for f in fl:
        if f.endswith((".c", ".h")):
            for x in re.finditer(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)", open(f, encoding="utf8", errors="replace", newline="").read(), re.M):
                macros.add(x.group(1))
    for us in [k for k in m if k in macros]:
        print(f"  MACRO {us} (defined with #define) stays")
        del m[us]
    coll = {}
    while True:  # a skipped rename keeps its US name, which can make another rename collide: repeat until stable
        bad = [us for us, jp in m.items() if jp in existing]  # chains (new name = another entry's old name) are skipped too: macros in headers cross them
        if not bad:
            break
        for us in bad:
            coll[us] = (m[us], sorted(existing[m[us]]))
            del m[us]
    print(f"map: {len(m)} renames; skipped {len(skipped)} (invalid/dup/size); collisions {len(coll)}")
    for us, (jp, where) in sorted(coll.items()):
        print(f"  COLLISION {us} -> {jp} (already used in {','.join(where)})")
    counts, per_dir, changed = {}, {}, []
    for f in fl:
        try:
            t = open(f, encoding="utf8", newline="").read()
        except (OSError, UnicodeDecodeError):
            continue
        c = {}
        n = rename_text(t, m, f.endswith(CODE), c)
        if f in ("symbols/us/BOOT.txt", "symbols/jp/BOOT.txt"):
            n = add_us_attr(n, m)
        if n != t:
            changed.append(f)
            d = f.split("/")[0]
            per_dir[d] = per_dir.get(d, 0) + sum(c.values())
            for k, v in c.items():
                counts[k] = counts.get(k, 0) + v
            if a.apply:
                with open(f, "w", encoding="utf8", newline="") as o:
                    o.write(n)
    print("occurrences per dir:", per_dir, "| files", len(changed), "| names used", len(counts), "of", len(m))
    if a.map:
        with open(a.map, "w", encoding="utf8", newline="\n") as o:
            for us, jp in sorted(m.items()):
                o.write(f"{us}\t{jp}\n")
    print("applied" if a.apply else "dry run (use --apply)")


if __name__ == "__main__":
    sys.exit(main())
