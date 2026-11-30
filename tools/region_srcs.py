#!/usr/bin/env python3
"""Print the src files of MODULE that the JP build compiles as C (config/jp/ranges.json, `qualified`).
usage: region_srcs.py MODULE"""
import json, sys
m = sys.argv[1]
for name, e in sorted(json.load(open("config/jp/ranges.json")).get(m, {}).items()):
    if e["qualified"]:
        print(f"src/{m}/{name}.c")
