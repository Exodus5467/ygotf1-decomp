#!/usr/bin/env python3
"""The C files of a module and their ids. Files may sit in subfolders that follow the original source tree
(src/BOOT/common/ehsys/ehgim.c, from the JP BOOT's debug info: symbols/jp/BOOT.files.tsv). A file's id is its path
under src/<module>/ without `.c` ("common/ehsys/ehgim", or "gim" for a file at the top): it names the splat segment,
the object (build/<v>/src/<module>/<id>.c.o), the entry in config/<v>/ranges.json and the target of `@gcc ... NAME`.
usage: python3 tools/srcfiles.py MODULE   (lists the ids) | --selftest"""
import glob
import os
import re
import sys

ID = r"[\w/]+"  # regex for an id inside yaml lines, ld paths, markers


def c_files(module, root="."):
    """Every src/<module>/**/*.c, sorted by path."""
    base = os.path.join(root, "src", module)
    return sorted(p.replace(os.sep, "/") for p in glob.glob(os.path.join(base, "**", "*.c"), recursive=True))


def file_id(module, path):
    p = path.replace(os.sep, "/")
    pre = f"src/{module}/"
    i = p.find(pre)
    assert i >= 0 and p.endswith(".c"), path
    return p[i + len(pre):-2]


def selftest():
    assert file_id("BOOT", "src/BOOT/gim.c") == "gim"
    assert file_id("BOOT", "./src/BOOT/common/ehsys/ehgim.c") == "common/ehsys/ehgim"
    assert re.fullmatch(ID, "common/ehsys/ehgim") and not re.fullmatch(ID, "a b")
    ids = [file_id("BOOT", p) for p in c_files("BOOT")]
    stems = [i.rsplit("/", 1)[-1] for i in ids]
    dup = {s for s in stems if stems.count(s) > 1}
    assert not dup, f"two files share a name: {dup}"  # the object basenames must stay unique within a module
    print(f"srcfiles selftest ok ({len(ids)} BOOT files)")


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        selftest()
    else:
        for p in c_files(sys.argv[1]):
            print(file_id(sys.argv[1], p))
