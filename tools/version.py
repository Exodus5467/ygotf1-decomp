#!/usr/bin/env python3
"""Game version selection shared by the tools: VERSION=jp|us|eu in the environment (default jp, the original
release). Every version has the same layout: build/<v>/elf (target ELFs), build/<v>/ (objects, links),
symbols/<v>/, config/<v>/, asm/<v>/, assets/<v>/.

The C sees the version as -DVERSION=VERSION_<V> plus the force-included include/version.h (CFLAGS below).
symbols/us is still the hand-maintained table (names, `matched src/...`); symbols/jp is generated from it by
tools/region_gen.py. usage: python3 tools/version.py [--selftest]   (prints the paths of the current version)
"""
import os
import sys

VERSIONS = ("jp", "us", "eu")  # release order; also the order of VERSION_JP/_US/_EU in include/version.h
IDS = {"jp": "ULJM-05151", "us": "ULUS-10136", "eu": "ULES-00600"}


def current():
    v = os.environ.get("VERSION", "jp").lower()
    if v not in VERSIONS:
        raise SystemExit(f"VERSION={v}: expected one of {', '.join(VERSIONS)}")
    return v


VERSION = current()
BUILD = f"build/{VERSION}"
ELFDIR = f"build/{VERSION}/elf"
SYMDIR = f"symbols/{VERSION}"
CFGDIR = f"config/{VERSION}"
ASMDIR = f"asm/{VERSION}"
# the order matters for mwcc: -D before -include (the forced include is read where it appears)
CFLAGS = f"-DVERSION=VERSION_{VERSION.upper()} -include version.h"


def selftest():
    assert VERSIONS.index("jp") == 0 and VERSIONS.index("us") == 1 and VERSIONS.index("eu") == 2
    h = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "include", "version.h")).read()
    for i, v in enumerate(VERSIONS):
        assert f"#define VERSION_{v.upper()} {i}" in h, v
    assert ELFDIR == f"build/{VERSION}/elf" and CFLAGS.index("-D") < CFLAGS.index("-include")
    print("version.py selftest ok")


if __name__ == "__main__":
    if "--selftest" in sys.argv:
        selftest()
    else:
        print(f"VERSION={VERSION} ({IDS[VERSION]}) elf={ELFDIR} symbols={SYMDIR} config={CFGDIR} cflags='{CFLAGS}'")
