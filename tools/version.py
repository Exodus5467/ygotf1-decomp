#!/usr/bin/env python3
"""Game version selection shared by the tools: VERSION=jp|us|eu in the environment (default jp, the original
release). Every version has the same layout: build/<v>/elf (target ELFs), build/<v>/ (objects, links),
symbols/<v>/, config/<v>/, asm/<v>/, assets/<v>/.

The C sees the version as -DVERSION=VERSION_<V> plus the force-included include/version.h (CFLAGS below).
Optimization flags (-O4,p or -O4,s) come from opt_flags(version, module, file_id), backed by an optional
config/<v>/flags.json (`default`, per-module defaults in `modules`, per-file overrides in `files` keyed by
`<module>/<file_id>`).

symbols/us is still the hand-maintained table (names, `matched src/...`); symbols/jp is generated from it by
tools/region_gen.py.
usage: python3 tools/version.py [--selftest | --opt-flags MODULE [FILE] | --make-flags MODULE]
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSIONS = ("jp", "us", "eu")  # release order; also the order of VERSION_JP/_US/_EU in include/version.h
IDS = {"jp": "ULJM-05151", "us": "ULUS-10136", "eu": "ULES-00600"}
DEFAULT_OPT = "-O4,p"
_flags_cache = {}


def current():
    v = os.environ.get("VERSION", "jp").lower()
    if v not in VERSIONS:
        raise SystemExit(f"VERSION={v}: expected one of {', '.join(VERSIONS)}")
    return v


def _load_flags(version):
    v = version.lower()
    if v not in VERSIONS:
        raise ValueError(f"VERSION={version}: expected one of {', '.join(VERSIONS)}")
    if v not in _flags_cache:
        p = os.path.join(ROOT, "config", v, "flags.json")
        _flags_cache[v] = json.load(open(p)) if os.path.exists(p) else {}
    return _flags_cache[v]


def _norm_file_id(module, file_id):
    if not file_id:
        return None
    p = file_id.replace("\\", "/")
    if module:
        pre = f"src/{module}/"
        i = p.find(pre)
        if i >= 0 and p.endswith(".c"):
            return p[i + len(pre):-2]
    if p.endswith(".c"):
        return None if "/" in p else p[:-2]
    return p


def opt_flags(version, module, file_id=None):
    """Compiler optimization flag(s) for (version, module, optional file_id or src/<module>/<id>.c path)."""
    cfg = _load_flags(version)
    fid = _norm_file_id(module, file_id)
    if module and fid:
        files = cfg.get("files", {})
        if f"{module}/{fid}" in files:
            return files[f"{module}/{fid}"]
    if module and module in cfg.get("modules", {}):
        return cfg["modules"][module]
    return cfg.get("default", DEFAULT_OPT)


def make_flags(version, module):
    """Make assignments setting MWCC_OPT for MODULE plus target-specific MWCC_OPT overrides for its files
    (spaces inside each assignment encoded as `|` so Make's $(shell) + $(foreach) preserves multi-word flags)."""
    cfg = _load_flags(version)
    out = [f"MWCC_OPT|:=|{opt_flags(version, module).replace(' ', '|')}"]
    pre = f"{module}/"
    for k, fl in sorted(cfg.get("files", {}).items()):
        if k.startswith(pre):
            fid = k[len(pre):]
            out.append(f"$(B)/src/{module}/{fid}.c.o:|MWCC_OPT|:=|{fl.replace(' ', '|')}")
    return "\n".join(out)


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
    h = open(os.path.join(ROOT, "include", "version.h")).read()
    for i, v in enumerate(VERSIONS):
        assert f"#define VERSION_{v.upper()} {i}" in h, v
    assert ELFDIR == f"build/{VERSION}/elf" and CFLAGS.index("-D") < CFLAGS.index("-include")
    for v in ("jp", "us"):
        for m in ("BOOT", "libduel_eng", "libduel_mgr", "libhtml_view"):
            assert opt_flags(v, m) == "-O4,p"
        assert opt_flags(v, "BOOT", "src/BOOT/common/ehsys/ehgim.c") == "-O4,p"
    for m in ("BOOT", "libduel_eng", "libduel_draw", "libduel_mgr", "libdeck_swap"):
        assert opt_flags("eu", m) == "-O4,s", m
    for m in ("libhtml_view", "libtitle", "libfield", "libstory"):
        assert opt_flags("eu", m) == "-O4,p", m
    assert opt_flags("eu", "libduel_eng", "field_count") == "-O4,s"
    assert opt_flags("eu", "libduel_eng", "src/libduel_eng/field_count.c") == "-O4,s"
    assert opt_flags("eu", "BOOT", "./src/BOOT/common/ehsys/ehgim.c") == "-O4,s"
    assert opt_flags("eu", "BOOT", "build/tmp/perm.c") == "-O4,s"
    saved = _flags_cache.get("eu")
    try:
        _flags_cache["eu"] = {
            "default": "-O4,p",
            "modules": {"BOOT": "-O4,s", "libduel_mgr": "-O4,p"},
            "files": {"libduel_mgr/some_file": "-O4,s", "BOOT/common/ehsys/ehgim": "-O4,p"},
        }
        assert opt_flags("eu", "libduel_mgr") == "-O4,p"
        assert opt_flags("eu", "libduel_mgr", "other") == "-O4,p"
        assert opt_flags("eu", "libduel_mgr", "some_file") == "-O4,s"
        assert opt_flags("eu", "libduel_mgr", "src/libduel_mgr/some_file.c") == "-O4,s"
        assert opt_flags("eu", "BOOT", "src/main/ygsys") == "-O4,s"
        assert opt_flags("eu", "BOOT", "common/ehsys/ehgim") == "-O4,p"
        assert opt_flags("eu", "BOOT", "src/BOOT/common/ehsys/ehgim.c") == "-O4,p"
        mk = make_flags("eu", "libduel_mgr").splitlines()
        assert mk == ["MWCC_OPT|:=|-O4,p", "$(B)/src/libduel_mgr/some_file.c.o:|MWCC_OPT|:=|-O4,s"], mk
    finally:
        if saved is None:
            _flags_cache.pop("eu", None)
        else:
            _flags_cache["eu"] = saved
    print("version.py selftest ok")


if __name__ == "__main__":
    if sys.argv[1:] == ["--selftest"]:
        selftest()
    elif sys.argv[1:2] == ["--opt-flags"]:
        print(opt_flags(VERSION, sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None))
    elif sys.argv[1:2] == ["--make-flags"]:
        print(make_flags(VERSION, sys.argv[2]))
    else:
        print(f"VERSION={VERSION} ({IDS[VERSION]}) elf={ELFDIR} symbols={SYMDIR} config={CFGDIR} cflags='{CFLAGS}'")
