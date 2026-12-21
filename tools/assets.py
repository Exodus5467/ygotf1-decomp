#!/usr/bin/env python3
"""Loose, editable copies of the files BOOT.BIN carries inside itself (tools/assets_manifest.py, docs/assets.md).

  assets/<v>/embedded/<orig>/...   an EHP archive as a folder of its files (cname, interface, rcpset, load_fl, sysmsg)
  assets/<v>/embedded/dummy.gim    a raw file (also psp_sndhed.bin)
  assets/<v>/embedded/README.md    what each one is and what to change (generated from the manifest)

usage: assets.py [--version jp|us|eu] extract      build/<v>/elf/BOOT.elf -> assets/<v>/embedded (needs the ISO converted, AGENTS.md "Setup")
       assets.py [--version jp|us|eu] build        assets/<v>/embedded -> build/<v>/ehp/<key>.bin (`make MODULE=BOOT` links those in place of the original)
       assets.py [--version jp|us|eu] verify       extract + build to a scratch dir, every blob must come back byte-identical
       assets.py doc                               regenerate docs/assets.md from the manifest
       assets.py selftest
Packing needs xan1242's ehppack: `make ehppack` (tools/ext/ehppack), or --ehppack / $EHPPACK.
The assets/ folder is gitignored: it holds the user's own game data.
"""
import argparse
import os
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ehp_embed as E
from assets_manifest import ENTRIES, describe

ROOT = E.ROOT


def src_path(root, key):
    e = ENTRIES[key]
    return os.path.join(root, e["orig"])


def extract_to(version, root, exe):
    """Write every embedded blob under root; returns {key: original bytes}."""
    os.makedirs(root, exist_ok=True)
    orig = {}
    for key, va, data, kind in E.embedded(version):
        orig[key] = data
        dst = src_path(root, key)
        if kind == "ehp":
            tmp = tempfile.mkdtemp()
            try:
                folder = E.unpack(exe, data, tmp, key)
                shutil.rmtree(dst, ignore_errors=True)
                shutil.copytree(folder, dst)
            finally:
                shutil.rmtree(tmp, ignore_errors=True)
        else:
            open(dst, "wb").write(data)
    return orig


def pack_from(root, outdir, exe, keys=None):
    """Pack/copy each present source under root into outdir/<key>.bin; returns the keys built."""
    os.makedirs(outdir, exist_ok=True)
    built = []
    for key, e in ENTRIES.items():
        src = src_path(root, key)
        out = os.path.join(outdir, key + ".bin")
        if e["kind"] == "ehp" and os.path.isdir(src):
            E.run(exe, "-p", os.path.abspath(src), os.path.abspath(out))
        elif e["kind"] != "ehp" and os.path.isfile(src):
            shutil.copyfile(src, out)
        else:
            continue
        built.append(key)
    return built


def readme(version, root):
    L = [f"# Embedded files of BOOT.BIN ({version})", "",
         "Extracted from your own copy of the game by `tools/assets.py extract`. Edit the files here, then run",
         f"`python3 tools/assets.py --version {version} build` and `make VERSION={version} MODULE=BOOT`: the repacked blobs in `build/{version}/ehp/` are linked in place of the originals.",
         "A blob that changes size no longer fits the original layout (`make check` fails; see docs/build.md). Same-size edits are safe.", ""]
    for key, e in ENTRIES.items():
        p = src_path(root, key)
        if not os.path.exists(p):
            continue
        L += [f"## {e['orig']}  (`{key}`)", "", e["what"], "", f"Used by: {e['used']}", ""]
        if e["kind"] == "ehp":
            L += [f"`{e['orig']}/` is an EHP archive unpacked to a folder: put the files back under the same names (the packer sorts them as the original tool did).", ""]
            for f in sorted(os.listdir(p)):
                d = describe(key, f) or "(undocumented)"
                L.append(f"- `{f}` ({os.path.getsize(os.path.join(p, f))} bytes): {d}")
            L.append("")
        else:
            L += [f"`{e['orig']}` is a raw file ({os.path.getsize(p)} bytes), not part of any EHP.", ""]
    return "\n".join(L)


def cmd_extract(a):
    exe = E.find_ehppack(a.ehppack)
    root = os.path.join(ROOT, "assets", a.version, "embedded")
    orig = extract_to(a.version, root, exe)
    undoc = [(k, f) for k in orig if ENTRIES[k]["kind"] == "ehp" for f in os.listdir(src_path(root, k)) if not describe(k, f)]
    open(os.path.join(root, "README.md"), "w", encoding="utf8").write(readme(a.version, root))
    print(f"{len(orig)} blobs -> {os.path.relpath(root, ROOT)} (README.md inside)")
    for k, f in undoc:
        print(f"warning: {k}/{f} is not in tools/assets_manifest.py")


def cmd_build(a):
    exe = E.find_ehppack(a.ehppack)
    root = os.path.join(ROOT, "assets", a.version, "embedded")
    if not os.path.isdir(root):
        raise SystemExit(f"{root} missing: run `assets.py extract` first")
    out = os.path.join(ROOT, "build", a.version, "ehp")
    shutil.rmtree(out, ignore_errors=True)
    orig = {k: d for k, _, d, _ in E.embedded(a.version)}
    for key in pack_from(root, out, exe):
        d = open(os.path.join(out, key + ".bin"), "rb").read()
        print(f"{key:16s} {'unchanged' if d == orig.get(key) else 'MODIFIED (%d -> %d bytes)' % (len(orig.get(key, b'')), len(d))}")


def cmd_verify(a):
    exe = E.find_ehppack(a.ehppack)
    bad = 0
    with tempfile.TemporaryDirectory() as tmp:
        orig = extract_to(a.version, os.path.join(tmp, "x"), exe)
        pack_from(os.path.join(tmp, "x"), os.path.join(tmp, "o"), exe)
        for key, data in orig.items():
            p = os.path.join(tmp, "o", key + ".bin")
            ok = os.path.exists(p) and open(p, "rb").read() == data
            bad += not ok
            print(f"{'MATCH   ' if ok else 'MISMATCH'} {key:16s} {len(data):8d} {ENTRIES[key]['orig']}")
    print(f"{len(orig) - bad}/{len(orig)} embedded blobs rebuild identically")
    return 1 if bad or not orig else 0


def cmd_doc(_):
    L = ["# Files embedded in BOOT.BIN", "",
         "Generated by `tools/assets.py doc` from `tools/assets_manifest.py`; edit the manifest, not this file.", "",
         "BOOT.BIN links a few files into its `.data` (the original build used `ld -r -b binary`, hence the `_binary_<file>_bin` symbols). "
         "Everything else the game reads comes from the disc (`USRDIR/...`). `tools/assets.py extract` writes the ones below as editable files "
         "under `assets/<version>/embedded/` (gitignored: your own game data), `build` repacks them, and `make MODULE=BOOT` links the repacked blobs in "
         "place of the originals. Evidence marks: [obs] observed, [inf] inferred, [?] unknown.", "",
         "| Folder / file | Build key | Kind | What it is |", "|---|---|---|---|"]
    for key, e in ENTRIES.items():
        k = {"ehp": "EHP archive (a folder of files)", "gim": "raw GIM texture", "shds": "raw SHDS file"}[e["kind"]]
        L.append(f"| `{e['orig']}` | `{key}` | {k} | {e['what']} |")
    for key, e in ENTRIES.items():
        L += ["", f"## {e['orig']} (`{key}`)", "", e["what"], "", f"- Symbol: `{e['symbol']}`", f"- Used by: {e['used']}"]
        if e["files"]:
            L += ["- Files (inside the EHP):"] + [f"  - `{p}`: {t}" for p, t in e["files"]]
        else:
            L += ["- Raw file: edit it directly; it is not packed."]
    L += ["", "## Modding notes", "",
          "- Same-size edits link and match everywhere else; a different size shifts the rest of `.data` (the layout is still address-pinned, docs/build.md).",
          "- EHP contents are packed with xan1242's `ehppack` (sorted names, 16-byte alignment), which reproduces all of the originals byte for byte (`make ehp-verify`).",
          "- Language letters: " + __import__("assets_manifest").LANGS + "."]
    open(os.path.join(ROOT, "docs", "assets.md"), "w", encoding="utf8", newline="\n").write("\n".join(L) + "\n")
    print("docs/assets.md written")


def cmd_selftest(_):
    for k, e in ENTRIES.items():
        assert e["kind"] in ("ehp", "gim", "shds") and e["what"] and e["used"], k
    assert describe("pack_sysgfx", "cil_0000e.gim") and describe("pack_recipes", "RCP123.ydc") and describe("pack_chr_name", "chr_name_s.bin")
    assert describe("pack_loading", "loading0005.gim") and not describe("pack_loading", "x.bin")
    print("selftest OK")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="jp", choices=["jp", "us", "eu"])
    ap.add_argument("--ehppack")
    sub = ap.add_subparsers(dest="cmd", required=True)
    for n, f in (("extract", cmd_extract), ("build", cmd_build), ("verify", cmd_verify), ("doc", cmd_doc), ("selftest", cmd_selftest)):
        sub.add_parser(n).set_defaults(f=f)
    a = ap.parse_args()
    sys.exit(a.f(a) or 0)


if __name__ == "__main__":
    main()
