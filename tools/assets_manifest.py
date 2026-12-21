"""What BOOT.BIN carries inside itself (linked in with `ld -r -b binary`), for tools/assets.py and docs/assets.md.

Every entry is keyed by the name used in symbols/ and in the build (assets/<v>/BOOT/<key>.bin, build/<v>/ehp/<key>.bin).
`orig` is the original file name (the `_binary_<orig>_bin` symbol of the JP .symtab). Evidence marks follow AGENTS.md:
[obs] seen in the binary or a file, [inf] inferred, [?] unknown.
"""

LANGS = "j Japanese, e English, f French, g German, i Italian, s Spanish"

ENTRIES = {
    "pack_chr_name": dict(
        orig="cname", kind="ehp", symbol="_binary_cname_bin",
        what="EHP of the character-name string tables, one file per language.",
        used="`ygsys.c` (`YgSys_*` loads `chr_name_<l>.bin` by the language setting) [obs]",
        files=[("chr_name_?.bin", "String table of the character names for one language (" + LANGS + "). Header: u32 count, u32 0x0c (offset table), u32 text start, u32 0; then the u32 offset table and UTF-16LE strings [inf]")]),
    "pack_sysgfx": dict(
        orig="interface", kind="ehp", symbol="_binary_interface_bin",
        what="EHP of the system UI graphics (the system resource pack, `YgSys_GetResourceHandle`). Every file is a GIM texture.",
        used="`ygselwindow.c`, `ygbasicwindow.c`, `ygfont.c`, `ygsys_CardDetail.c`, `ygsys_PerfectDetail.c`, `dd_face.c`, `dk_help.c`, `dd_help_scene.c`, `dd_pick.c` [obs]",
        files=[("buttom_icon1.gim", "Icon sheet of the OK / YES / NO / CANCEL buttons (60x24 cells) and the arrows (file name spelled `buttom` in the game) [obs]"),
               ("cil_0000?.gim", "Card-detail frame; `cil_0000j.gim` when the sale zone is 0 (Japan), `cil_0000e.gim` otherwise [obs]"),
               ("rubi_font00.gim", "Ruby (furigana) glyphs: 8x8 kana, code points 0x3041..0x30FF [obs]"),
               ("window01.gim", "Window sheet: 9-slice frames (24 px rows per style), title bars, help-screen pieces [obs]")]),
    "pack_recipes": dict(
        orig="rcpset", kind="ehp", symbol="_binary_rcpset_bin",
        what="EHP of the 351 built-in deck recipes and their names.",
        used="`ygsys_recipe.c` (`YgSys_Recipe_Id2Deck`, `YgSys_Recipe_GetNameFromID`) [obs]",
        files=[("RCP???.ydc", "One deck recipe (YDC, see docs/formats.md; `tools/ydc.py` lists and converts them to .ydk). RCP000..RCP350 [obs]"),
               ("recipe_name_?.bin", "Names of the recipes for one language (" + LANGS + "); the code opens it as `recipe_name_x.bin` with the language letter filled in [obs]")]),
    "pack_loading": dict(
        orig="load_fl", kind="ehp", symbol="pack_loading (JP: _binary_load_fl_bin)",
        what="EHP of the loading screen.",
        used="`ygsys.c` (`EhFolder_CreateFromMemory(0, pack_loading)`, then `EhFolder_SearchFile(pack_loading, \"loading.ehf\")`) [obs]",
        files=[("loading.ehf", "EHF effect/animation data of the loading screen (header `EHF\\x1a`) [obs]; its internal format is not documented yet [?]"),
               ("loading000?.gim", "Textures the .ehf draws (loading0003.gim is the large one, 17.7 KB) [inf]")]),
    "pack_sysmsg": dict(
        orig="sysmsg", kind="ehp", symbol="_binary_sysmsg_bin",
        what="EHP of the system messages, one file per language.",
        used="`ygsys.c` (`sysmsg_<l>.bin` picked by the language) [obs]",
        files=[("sysmsg_?.bin", "String table of the system messages (" + LANGS + "). Same layout as chr_name: u32 count, u32 0x0c, u32 text start, u32 0, offset table, UTF-16LE strings [inf]")]),
    "ehf_default_gim": dict(
        orig="dummy.gim", kind="gim", symbol="_binary_dummy_gim_bin",
        what="A 16x16 GIM texture, a raw file (not in any EHP).",
        used="`efs_tex.c` (`Efs_Tex_Setup`) and `efs_ptcl_sha.c` read its first word as the texture pointer: the default texture of the EHF effects [obs]",
        files=[]),
    "snd_bank_cfg": dict(
        orig="psp_sndhed.bin", kind="shds", symbol="_binary_psp_sndhed_bin",
        what="Sound bank configuration, a raw `SHDS` ... `SHDE` file of 209,332 bytes (not in any EHP).",
        used="passed to `Snd_Init` [obs]; the layout is not documented yet [?]",
        files=[]),
}


def describe(entry, fname):
    """Description of a file inside an EHP entry (fnmatch-style patterns, ? = one character), or None."""
    import fnmatch
    for pat, text in ENTRIES[entry]["files"]:
        if fnmatch.fnmatchcase(fname, pat):
            return text
    return None
