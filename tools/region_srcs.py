#!/usr/bin/env python3
"""Print the src files of MODULE that a derived version (VERSION=jp|eu) compiles as C (config/<version>/ranges.json,
`qualified`). usage: VERSION=jp region_srcs.py MODULE"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from version import CFGDIR
m = sys.argv[1]
for name, e in sorted(json.load(open(f"{CFGDIR}/ranges.json")).get(m, {}).items()):
    if e["qualified"]:
        print(f"src/{m}/{name}.c")
