# Build one C file (an original translation unit) from pieces of our files.
# usage: python3 tools/cmerge.py OUT.c --head "marker lines|comment" PIECE...
#   PIECE = src/BOOT/x.c:FIRST_FUNC:LAST_FUNC   (functions FIRST..LAST in source order, with the comments above them)
#           src/BOOT/x.c:FIRST_FUNC:LAST_FUNC:nopre   (no preamble from this file); :nodata (preamble without its data definitions)
# Each piece contributes its preamble (lines before its first function definition, without the leading // @ markers and
# the first comment block), deduplicated against what is already in OUT: #include by path, #define by name, typedef by
# name, prototypes/externs by identifier, #if blocks by text. Initialized definitions (`... = ...;`, data) are never
# dropped and stay where they were relative to the functions of their piece.
import re, sys

FUNC_START = re.compile(r"^[A-Za-z_][\w \t\*\(\),\[\]]*?\b(\w+)\s*\([^;]*\)\s*$")


def functions(lines):
    """[(name, start, end)] of top-level function definitions; start includes the comment block right above."""
    out, i = [], 0
    while i < len(lines):
        m = FUNC_START.match(lines[i])
        # a signature between #if/#else/#endif (PSP and port versions): the function starts at the #if
        hdr_end, s = i, i
        if m and i > 0 and re.match(r"#if", lines[i - 1]) and i + 1 < len(lines) and lines[i + 1].startswith("#else"):
            k = i + 1
            while k < len(lines) and not lines[k].startswith("#endif"): k += 1
            if k + 1 < len(lines) and lines[k + 1].startswith("{"):
                hdr_end, s = k, i - 1
        if m and hdr_end + 1 < len(lines) and lines[hdr_end + 1].startswith("{") and not re.match(r"(static\s+)?inline\b", lines[i]):
            j = hdr_end + 1
            while not lines[j].startswith("}"):
                j += 1
            if s > 0 and lines[s - 1].rstrip().endswith("*/"):
                s -= 1
                while not lines[s].lstrip().startswith("/*"):
                    s -= 1
            out.append((m.group(1), s, j + 1))
            i = j + 1
        else:
            i += 1
    return out


def items(pre):
    """Split preamble lines into (key, text) items; key None = keep always."""
    out, i, pend = [], 0, []
    while i < len(pre):
        ln = pre[i]
        if ln.strip() == "":
            i += 1
            continue
        if ln.lstrip().startswith("/*") and not ln.rstrip().endswith(";"):  # comment: attach to next item
            j = i
            while not pre[j].rstrip().endswith("*/"):
                j += 1
            pend += pre[i:j + 1]
            i = j + 1
            continue
        if ln.startswith("#if"):
            j, d = i, 0
            while True:
                if pre[j].startswith("#if"): d += 1
                if pre[j].startswith("#endif"): d -= 1
                if d == 0: break
                j += 1
            blk = pre[i:j + 1]
            out.append(("if:" + "\n".join(blk), pend + blk)); pend = []; i = j + 1
            continue
        if ln.startswith("#include"):
            out.append(("inc:" + ln.split()[1], pend + [ln])); pend = []; i += 1
            continue
        if ln.startswith("#define"):
            j = i
            while pre[j].rstrip().endswith("\\"): j += 1
            out.append(("def:" + re.match(r"#define\s+(\w+)", ln).group(1), pend + pre[i:j + 1])); pend = []; i = j + 1
            continue
        im = re.match(r"(static\s+)?inline\b.*?(\w+)\s*\(", ln)
        if im and i + 1 < len(pre) and pre[i + 1].startswith("{"):  # inline helper: a preamble item, by name
            j = i + 1
            while not pre[j].startswith("}"): j += 1
            out.append(("inl:" + im.group(2), pend + pre[i:j + 1])); pend = []; i = j + 1
            continue
        if re.match(r"(typedef\s+)?(struct|union|enum)\b.*\{\s*(/\*.*)?$", ln):
            j = i
            while not re.match(r"^\}.*;", pre[j]): j += 1
            name = re.match(r"^\}\s*(\w*)", pre[j]).group(1) or re.match(r".*?(struct|union|enum)\s+(\w+)", ln).group(2)
            out.append(("body:" + name + ("|type:" + name if ln.startswith("typedef") else ""), pend + pre[i:j + 1])); pend = []; i = j + 1
            continue
        j = i  # a declaration or definition up to `;` at depth 0
        while not re.search(r";\s*(/\*.*\*/)?\s*$", pre[j]) or pre[j].count("{") > pre[j].count("}") and j == i:
            j += 1
        blk = pre[i:j + 1]
        text = " ".join(blk)
        if re.search(r"=", text.split("/*")[0]) and not text.startswith("typedef"):
            out.append(("data:", pend + blk))  # data definition: kept unless the piece says nodata
        else:
            m = re.search(r"(\w+)\s*(\(|\[|;|\)\s*\()", text.split("/*")[0]) if "(" not in text.split("/*")[0] else \
                re.search(r"\(?\s*\**\s*(\w+)\s*\)?\s*\(", text.split("/*")[0])
            key = ("typedef:" if text.startswith("typedef") else "decl:") + (m.group(1) if m else text)
            if text.startswith("typedef"):
                key = "type:" + re.findall(r"(\w+)\s*(?:\)\s*\(|;|\[)", text.split("/*")[0])[0]
            out.append((key, pend + blk))
        pend = []
        i = j + 1
    if pend:
        out.append((None, pend))
    return out


def main():
    out_path = sys.argv[1]
    head = sys.argv[sys.argv.index("--head") + 1].split("|")
    pieces = [a for a in sys.argv[2:] if a != "--head" and a not in sys.argv[sys.argv.index("--head") + 1:sys.argv.index("--head") + 2]]
    seen, res = set(), list(head)
    for p in pieces:
        path, first, last, *opt = p.split(":")
        lines = open(path, encoding="utf8").read().split("\n")
        fs = functions(lines)
        names = [f[0] for f in fs]
        a, b = names.index(first), names.index(last)
        if "nopre" not in opt:
            k = 0
            while k < len(lines) and lines[k].startswith("// @"): k += 1
            if lines[k].lstrip().startswith("/*"):  # the file's leading comment
                while not lines[k].rstrip().endswith("*/"): k += 1
                k += 1
            pre = lines[k:fs[0][1]]
            res.append("")
            for key, blk in items(pre):
                if key == "data:" and "nodata" in opt: continue
                if key is None or key == "data:" or key.split("|")[0] not in seen:
                    res += blk
                    if key and key != "data:": seen.update(key.split("|"))
        # anything between the first function of the piece and the previous function end (data definitions,
        # comments) belongs with the piece when the piece starts mid-file
        start = fs[a][1]
        if a > 0:
            gap = lines[fs[a - 1][2]:fs[a][1]]
            for key, blk in items(gap):
                if key is None or key.split("|")[0] not in seen:
                    res += [""] + blk
                    if key and key != "data:": seen.update(key.split("|"))
        res += [""] + lines[start:fs[b][2]]
        seen.update("decl:" + f[0] for f in fs[a:b + 1])  # later prototypes of these functions are dropped
    open(out_path, "w", encoding="utf8", newline="\n").write("\n".join(res).rstrip("\n") + "\n")
    print(f"{out_path}: {len(res)} lines")




def selftest():
    src = ["#include \"a.h\"", "typedef struct S {", "    int x;", "} S;", "int f(int a);", "int g = 3;", "",
           "/* f */", "int f(int a)", "{", "    return a;", "}", "", "static void h(void)", "{", "}"]
    fs = functions(src)
    assert [(n, s) for n, s, e in fs] == [("f", 7), ("h", 13)], fs
    fs = functions(["#ifdef A", "void g(void)", "#else", "int g(void)", "#endif", "{", "}"])
    assert fs == [("g", 0, 7)], fs
    keys = [k for k, _ in items(src[:6])]
    assert keys == ["inc:\"a.h\"", "body:S|type:S", "decl:f", "data:"], keys
    print("cmerge selftest ok")


if __name__ == "__main__":
    selftest() if sys.argv[1:] == ["--selftest"] else main()
