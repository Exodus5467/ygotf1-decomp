# Yu-Gi-Oh! Tag Force 1 (Japanese PSP): Matching-Decompilation Analysis

Status: final static-analysis report for the two supplied PRX modules. Verified findings, inferences, and unresolved work are labeled separately; no matching rebuild is claimed.

## Scope and evidence labels

This document targets automation of a **matching decompilation**: reconstructing source and build settings that reproduce the original machine code, not merely writing behaviorally equivalent code.

- **Verified** means directly measured from a supplied file or decoded from its structures.
- **Inferred** means a conclusion supported by evidence but not independently proven.
- **Hypothesis** means a lead requiring validation.

## Supplied binaries

| File | SHA-256 | Size | Format |
|---|---|---:|---|
| `yugipsp_rel.prx` | `77ac2166340b0b2d4aeb36d36c002b976be524959b26d31cc823f97b37bf8ac3` | 3,036,328 bytes | ELF32 little-endian, MIPS, PSP PRX (`ET_LOPROC + 0xa0` / `0xffa0`) |
| `yugipsp_dbg.prx` | `34da33f23f333236fbb3671083d3e23e298cf59231d20fdfb2f65ce682d645ae` | 1,582,342 bytes | Same base format |

Both are unencrypted ELF PRX containers as supplied. Entry point is zero; PSP module startup is described by export metadata rather than the ELF entry field.

## Initial high-value findings (verified)

- `yugipsp_rel.prx` has a full `.symtab`: **7,478 entries**, with named functions and function sizes. It also has `.strtab`, `.debug`, `.rel.debug`, `.line`, and `.rel.line` sections.
- `yugipsp_dbg.prx` has no ELF symbol table, but has a **0x3048-byte `.mwcats`** section (CodeWarrior debugger metadata).
- Both `.comment` sections contain **`MW MIPS C Compiler (2.4.1.01)`** and **`PSP`**.
- Both carry extensive PSP relocation sections. These are essential for reconstructing original address-bearing instructions and must not be treated as noise.
- The release has named game/engine functions such as `EfsNode_GetGeneralParam`, `YgSys_PerfectDetail_Draw`, `lEhfDraw_GetAnimMatrix`, `EhGe_WriteScreenshotBmp`, `sceDeflateDecompress`, and many others.
- The release’s largest named function is `EfsNode_GetGeneralParam` at `0x0001c9f4`, size **8,368 bytes**.

## Release memory/section map (verified)

| Section | Virtual address | Size |
|---|---:|---:|
| `.text` | `0x00000000` | `0x0006a09c` |
| `.sceStub.text` | `0x0006a09c` | `0x00000890` |
| `.lib.ent` region | `0x0006a92c` | through `0x0006a950` |
| `.lib.stub` region | `0x0006a954` | through `0x0006ab88` |
| `.rodata.sceModuleInfo` | `0x0006ab8c` | `0x34` |
| `.rodata.sceResident` | `0x0006abc0` | `0x2928` |
| `.rodata.sceNid` | `0x0006d4e8` | `0x960` |
| `.data` | `0x0006de48` | `0x6f5d8` |
| `.bss` | `0x000dd420` | zero-length section header; runtime allocation may be described elsewhere |

The release `.data` is unusually large and includes read-only compiler-generated data; section flags alone should not be used to infer source linkage or mutability.

## Debug-tool memory/section map (verified)

| Section | Virtual address | Size |
|---|---:|---:|
| `.text` | `0x00000000` | `0x00096e50` |
| `.sceStub.text` | `0x00096e50` | `0x000008a0` |
| `.lib.ent` region | `0x000976f0` | through `0x00097714` |
| `.lib.stub` region | `0x00097718` | through `0x0009794c` |
| `.rodata.sceModuleInfo` | `0x00097950` | `0x34` |
| `.rodata.sceResident` | `0x00097984` | `0x29a8` |
| `.rodata.sceNid` | `0x0009a32c` | `0x960` |
| `.data` | `0x0009ac8c` | `0xb53a4` |
| `.mwcats` | file-only | `0x3048` |

## Matching-decompilation strategy

1. Use the release symbol table as the primary function boundary/name map; do not rely on heuristic function discovery where a sized `FUNC` symbol exists.
2. Apply PRX relocations before comparing bytes or lifted code. Retain an unrelocated baseline and a relocated analysis view.
3. Recover import names from PSP NID tables and module metadata, then map each 8-byte Allegrex stub to its imported function.
4. Decode `.debug`/`.line` and `.mwcats`; source filenames and line records can establish original translation-unit grouping and object order.
5. Compare shared release/debug-tool routines to transfer signatures and identify common runtime/engine code, while allowing different optimization/codegen contexts.
6. Rebuild one translation unit at a time using the identified CodeWarrior generation as the starting toolchain hypothesis. Optimize for exact instruction bytes, register allocation, delay slots, literal layout, and section order—not only control flow.
7. Maintain per-function status and hashes so progress is automated and regressions are visible.

## Important cautions

- `yugipsp_dbg.prx` should not be assumed to be the same program with debug enabled. Its section sizes differ substantially; treat it as a separate test/tool executable unless code matching proves otherwise.
- GNU `objdump` in the analysis environment does not support this ELF/MIPS variant directly. An Allegrex-aware disassembler and PRX relocation handler are required.
- A zero-sized `.bss` section header does not prove the program uses no BSS; inspect module info, symbols, and loader behavior.

## How to use this report

- Treat the symbol, metadata, source-order, and EHP sections below as the verified extraction specification.
- Use the release PRX as the exact-match target and the debug tool as a semantic and naming aid, not as a byte donor.
- Implement the recommended ingestion and relocation-aware comparison pipeline before generating source scaffolding.
- Start compiler probes with the listed tiny functions, then reconstruct `common/ehsys/ehfolder.c` as the first nontrivial unit.
- Consult **What remains unresolved** before treating any inferred structure, build setting, or cross-module correspondence as proven.

## Release symbols and debug information (verified)

### Symbol inventory

| Kind | Count |
|---|---:|
| Functions (`STT_FUNC`) | 2,184 |
| Global functions | 1,854 |
| Local functions | 330 |
| Objects (`STT_OBJECT`) | 1,109 |
| Section symbols | 4,117 |
| Other/no-type symbols | 68 |

All 2,184 functions have nonzero sizes. Their sizes cover **430,112 of 434,332 `.text` bytes** (about 99.0%), leaving only 4,220 bytes outside sized function symbols. This is an excellent authoritative function map.

The project’s own CodeWarrior debug records cover **1,453 functions** and exactly **85 original source paths**. The remaining functions are predominantly SDK, VFPU, compression, C-runtime, and Newlib code. There are also exactly **1,453 `.line_<function>` fragments**. Their declared lengths sum to 236,244 bytes, exactly covering `.line`; this validates the fragment-boundary interpretation.

The debug stream is CodeWarrior/MIPS-specific, not a standard DWARF tree that GNU `readelf` can decode. Each function record contains plain-text metadata including:

- compiler identification;
- absolute original source path;
- function name;
- parameter and local-variable names;
- user type/enum/structure-related names in many records.

Example for `EfsNode_GetGeneralParam`:

- source: `D:\psp_yugi_JP\common\efscrsys\efscrsys_node.c`;
- parameters/locals: `pret`, `pPrim`, `nIndex`, `ppvDest`, `pchDestFmt`, `dummyRet`, `pchFormatStart`, `pnParamStart`, `pchFormat`, `pnParam`, `pnParamEnd`, and repeated `apwork` scopes;
- related type names include `_EFS_PRIM_` and `EFSNODE_GGP_RESULT`.

### Original translation units

The 85 recovered source paths, with counts of per-function debug records, are:

| Count | Source file |
|---:|---|
| 180 | `src/main/ygsys.c` |
| 73 | `src/main/ygfont.c` |
| 67 | `common/ehsys/ehpcktgu.c` |
| 64 | `common/snd/snd_main.c` |
| 61 | `src/duel_card/card_psp/d_card_info.c` |
| 58 | `src/main/ygsys_CardDetail.c` |
| 53 | `src/main/ygsys_Snd.c` |
| 43 | `common/ehsys/ehflash.c` |
| 41 | `common/ehsys/ehgum.c` |
| 33 | `src/duel_card/card_psp/Card_Info.c` |
| 33 | `src/net_src/adhoc/ygadh.c` |
| 29 | `common/ehsys/ehfile.c` |
| 29 | `src/net_src/adhoc/ygadh_game_net.c` |
| 26 | `common/efscrsys/efscrsys.c` |
| 26 | `src/main/ygsys_PerfectDetail.c` |
| 25 | `common/tgdraw/tgModel.c` |
| 24 | `src/main/ygsys_ms.c` |
| 23 | `common/efscrsys/efs_geom.c` |
| 23 | `common/ehsys/ehfolder.c` |
| 23 | `src/main/ygbasicwindow.c` |
| 21 | `common/efscrsys/efs_ptcl_emi.c` |
| 21 | `common/snd/snd_data.c` |
| 18 | `common/ehsys/ehgim.c` |
| 18 | `src/main/ygsys_CardImgPack.c` |
| 17 | `common/ehsys/ehge.c` |
| 17 | `src/main/ygselwindow.c` |
| 17 | `common/movie/display.c` |
| 15 | `common/movie/movie.c` |
| 14 | `common/efscrsys/efs_misc.c` |
| 14 | `common/movie/sound.c` |
| 13 | `common/snd/snd_thread.c` |
| 13 | `common/snd/snd_param.c` |
| 12 | `common/efscrsys/efs_prim.c` |
| 12 | `common/ehsys/ehheap.c` |
| 12 | `common/movie/fileread.c` |
| 12 | `src/net_src/adhoc/matching/utility.c` |
| 11 | `common/tgdraw/tgMeshFn.c` |
| 11 | `common/ehsys/ehpckt.c` |
| 11 | `common/ehsys/ehmodule.c` |
| 11 | `src/main/ygsys_dlfile.c` |
| 10 | `common/movie/control.c` |
| 9 | `common/effect/eff_outline.c` |
| 9 | `common/tgdraw/tgLight.c` |
| 9 | `common/ehsys/ehpad.c` |
| 9 | `src/main/ygfade.c` |
| 9 | `src/net_src/adhoc/matching/net_multi_player.c` |
| 8 | `common/tgdraw/tgMotionFn.c` |
| 8 | `common/ehsys/ehscript.c` |
| 8 | `common/ehsys/ehsys.c` |
| 8 | `common/movie/strfile.c` |
| 8 | `src/scrfunc/ygscrfunc.c` |
| 8 | `src/net_src/adhoc/matching/matching.c` |
| 8 | `src/main/ygsys_sysmsg.c` |
| 7 | `common/efscrsys/efs_ptcl_sha.c` |
| 7 | `common/movie/avsync.c` |
| 6 | `common/tgdraw/tgCamera.c` |
| 6 | `src/main/ygsys_recipe.c` |
| 6 | `src/main/ygsys_modeshift.c` |
| 6 | `src/net_src/adhoc/matching/matching_handler.c` |
| 5 | `src/duel_card/duel_card.c` |
| 5 | `common/movie/io.c` |
| 5 | `common/snd/snd_list.c` |
| 4 | `common/efscrsys/efs_frame.c` |
| 4 | `common/ehsys/ehmath.c` |
| 4 | `common/movie/decode.c` |
| 4 | `common/snd/snd_file.c` |
| 3 | `common/efscrsys/efscrsys_node.c` |
| 3 | `common/efscrsys/efs_ptcl_loc.c` |
| 3 | `common/efscrsys/efs_camera.c` |
| 3 | `src/main/ygmain.c` |
| 2 | `cwfiles/mw_psp_support.c` |
| 2 | `common/efscrsys/efs_ge.c` |
| 2 | `common/tgdraw/tgDraw.c` |
| 2 | `common/tgdraw/tgMaterialAnimFn.c` |
| 2 | `src/ygefscrsys/ygefs_flow.c` |
| 2 | `src/net_src/adhoc/matching/load_modules.c` |
| 1 each | `common/efscrsys/efs_efscr.c`, `common/efscrsys/efs_ptcl.c`, `common/efscrsys/efs_tex.c`, `common/efscrsys/efs_dbg.c`, `common/efscrsys/efs_model.c`, `common/ehsys/ehscegu.c`, `common/snd/snd_seq.c`, `src/main/ygsys_Movie.c` |

All paths are rooted at `D:\psp_yugi_JP\` in the binary. The table above shortens that prefix. Preserve filename case: both `d_card_info.c` and `Card_Info.c` occur.

### Line-record layout

Each `.line_<function>` fragment begins with:

```c
struct MwLineFragmentHeader { // little-endian
    uint32_t fragment_size;   // includes this header and all following entries
    uint32_t first_code_addr;
    uint32_t first_source_line;
    // encoded address-delta / source-line entries follow
};
```

The first field has been validated across all 1,453 fragments: lengths tile the complete `.line` section with no gaps or overflows. Examples:

| Function | Fragment bytes | First code address | First source line |
|---|---:|---:|---:|
| `_init` | 28 | `0x14ca4` | 47 |
| `EfsNode_GetPckt` | 38 | `0x1c9dc` | 34 |
| `EhFolder2_ReadFile` | 178 | `0x2fe90` | 732 |
| `EfsNode_GetGeneralParam` | 418 | `0x1c9f4` | 382 |

The remaining entry encoding is compact and not yet fully decoded. Do not mistake it for DWARF line opcodes. The known header is already sufficient to assign original starting line numbers and order functions within many files.

## PSP imports and exports (verified)

### Imports

Both modules have **28 import libraries and 274 imported functions**. Release import-library function counts are:

| Library | Functions | Library | Functions |
|---|---:|---|---:|
| `InterruptManager` | 3 | `IoFileMgrForUser` | 33 |
| `Kernel_Library` | 2 | `LoadExecForUser` | 3 |
| `ModuleMgrForUser` | 12 | `sceSuspendForUser` | 1 |
| `StdioForUser` | 3 | `SysMemUserForUser` | 8 |
| `ThreadManForUser` | 43 | `UtilsForUser` | 6 |
| `sceGe_user` | 12 | `sceDisplay` | 6 |
| `sceCtrl` | 3 | `sceLibFont` | 6 |
| `sceUmdUser` | 5 | `sceUtility` | 23 |
| `sceDmac` | 1 | `sceMpeg` | 25 |
| `sceOpenPSID` | 1 | `sceAtrac3plus` | 9 |
| `sceSasCore` | 21 | `sceAudio` | 9 |
| `sceRtc` | 1 | `sceNetAdhocMatching` | 9 |
| `sceNetAdhoc` | 14 | `sceNetAdhocctl` | 10 |
| `sceNet` | 4 | `sceWlanDrv` | 1 |

The 20-byte import records decode as:

```c
struct PspModuleImport20 {
    uint32_t library_name_va;
    uint16_t version;
    uint16_t flags;
    uint8_t entry_size;       // 5, in 32-bit words
    uint8_t variable_count;
    uint16_t function_count;
    uint32_t nid_table_va;
    uint32_t stub_table_va;   // 8 bytes per imported function
};
```

The release symbol table additionally names every import stub object, so import NID resolution should cross-check against those names rather than replace them blindly.

### Exports: the cross-module bridge

Both modules export `libehsys`:

| Module | Exported functions | Exported variables |
|---|---:|---:|
| Release | 1,245 | 2 |
| Debug tool | 1,261 | 2 |

Every release export NID is represented in the debug tool; the debug tool adds 16 NIDs. There are duplicate NIDs in the tables, so automation must compare ordered entries and addresses, not assume a NID alone is a unique key. Among unique NIDs, 1,221 occur in both.

This provides a high-confidence way to transfer release names to the debug tool even though it lacks `.symtab`. In a direct export-to-symbol join, 1,157 entries mapped to named release functions; 780 corresponding debug addresses coincide with `.mwcats` function starts. Many remaining exports are runtime/SDK routines outside `.mwcats`.

The ordinary module export contains two functions and three variables. Its start export maps to address `0x0`, stop to `0x39c`, and module-info to the appropriate `.rodata.sceModuleInfo` address in each module.

## Debug-tool `.mwcats` (verified)

`.mwcats` contains **1,545 eight-byte records**:

```c
struct MwCatsEntry {
    uint16_t tag;       // always 2 in this file
    uint16_t size;      // function byte size
    uint32_t address;   // function start
};
```

Addresses are monotonically increasing. In 1,542 of 1,544 adjacent pairs, `address + size` equals the next record’s address. Total represented function bytes are 494,696; sizes range from 8 to 17,076 bytes. This is an authoritative near-complete function-boundary table for project code, not a string or relocation table.

The largest `.mwcats` function is at `0x1d2c8`, size 17,076, consistent with an unoptimized counterpart of the release’s very large `EfsNode_GetGeneralParam` dispatcher.

## Release/debug relationship (verified + inferred)

- **Verified:** shared exports usually have different function sizes. Only three joined entries had equal release/debug sizes in the initial comparison; no byte-identical functions were found through that join.
- **Verified:** simple release wrappers become substantially larger in the debug tool. For example, release `EhFile_Read` is 12 bytes, whereas its debug-tool counterpart is 68 bytes.
- **Inferred:** the debug tool’s project code was compiled with little/no optimization, while release project code was optimized. It is therefore useful for control flow, variable lifetime, assertions, struct offsets, and semantic recovery, but not as a byte-match donor.
- **Verified:** the debug tool retains source filenames, assertion expressions, diagnostic strings, and function-name strings in `.data`, including `pEhp != NULL`, `ygsys_CardImgPack.c` assertions, and engine test/error messages.
- **Caution:** shared NID and similar semantics do not prove identical source revision. Keep a per-function revision/confidence flag when using the debug tool to explain release code.

## Runtime memory observations (verified)

Although the ELF `.bss` section header has size zero, the release contains numerous symbols in section index 24 beyond file-backed data. `_end` is `0x53c260`; the load segment’s memory size is `0x619680`. Therefore a real zero-initialized/runtime region exists despite the empty section header. Use symbols and segment memory bounds for the address map; do not discard section-24 symbols as invalid.

The release also names embedded binary assets through symbols such as `_binary_psp_sndhed_bin` (209,332 bytes), `_binary_interface_bin` (103,904 bytes), and `_binary_cname_bin` (18,512 bytes). These should be extracted as binary data contributions in a matching build rather than decompiled as code.

## Binary metadata formats suitable for automation (verified)

### CodeWarrior `.debug` stream

The entire release `.debug` section can be walked without understanding every tag:

```text
cursor = 0
while cursor < section_size:
    record_size = read_u32_le(cursor)
    require record_size >= 4 and cursor + record_size <= section_size
    emit Record(offset=cursor, size=record_size, payload=...)
    cursor += record_size
```

Validation results:

- **27,362 records**;
- final cursor is exactly the 1,123,347-byte section size;
- all **1,538** `.debug*` section symbols point exactly to record starts;
- record sizes range from 4 to 1,184 bytes.

A record’s ASCII payload is immediately useful even before its binary tags are fully decoded. Join `.debug_<function>` to the same-named `FUNC` symbol, extract the source path and identifiers, and preserve unknown tag bytes for later type/location recovery.

### Relocations

PSP relocation entries decode as ordinary 8-byte records:

```c
struct PrxReloc {
    uint32_t offset;
    uint32_t info; // (symbol_index << 8) | relocation_type
};
```

Observed load-image relocation types are `R_MIPS_32` (2), `R_MIPS_HI16` (4), `R_MIPS_LO16` (5), and `R_MIPS_GPREL16` (6).

| Module / section | Entries | Types |
|---|---:|---|
| Release `.rel.text` | 14,644 | 6,635 HI16; 3,947 LO16; 4,062 GPREL16 |
| Debug `.rel.text` | 21,496 | 8,495 HI16; 6,443 LO16; 6,558 GPREL16 |
| Either `.rel.data` | 1,172 | all type 2 |
| Release `.rel.debug` | 42,477 | all type 2; 4,754 referenced symbols |
| Release `.rel.line` | 1,453 | all type 2; one referenced function per line fragment |

For example, the first `.rel.line` entry targets offset 4 and references `_init`; the next references `_fini`. This independently confirms the line-header address interpretation. GNU `readelf -r` does not recognize these PSP/custom section types, so a project-local parser is required.

At analysis base zero, most stored addresses already read as final linked addresses. For nonzero load bases and rebuilt binaries, apply relocations with correct HI16/LO16 carry handling. Keep both the stored words and relocated words.

### Export NIDs

PSP export NIDs are the first four SHA-1 digest bytes of the ASCII function name, interpreted little-endian:

```text
nid = read_u32_le(SHA1(function_name)[0:4])
```

This was checked against `module_start`, `module_stop`, `module_info`, and all **1,157** release exports that join directly to named function symbols: **1,157 matched, zero mismatched**. Use this to validate export joins, generate NIDs for rebuilt exports, and recover candidate names by hashing identifier dictionaries. The 16 debug-only NIDs were not present as plain identifiers in the debug binary, so their names remain unknown; do not invent names for them.

## Reconstructed release translation-unit order (verified)

Every recovered source file has exactly **one contiguous run** of functions. This is strong direct evidence for object/link order. Addresses below are the first function start and last function end, not a claim that every gap belongs to that source file. `mw_psp_support.c` begins at `0x14ca4`; earlier text is predominantly startup/SDK/runtime code.

| # | Source (relative to `D:\psp_yugi_JP\`) | Functions | First | Last end |
|---:|---|---:|---:|---:|
| 1 | `cwfiles/mw_psp_support.c` | 2 | `0x14ca4` | `0x14cb4` |
| 2 | `common/effect/eff_outline.c` | 9 | `0x1bad0` | `0x1c9dc` |
| 3 | `common/efscrsys/efscrsys_node.c` | 3 | `0x1c9dc` | `0x1eaa4` |
| 4 | `common/efscrsys/efs_efscr.c` | 1 | `0x1eaa4` | `0x1eb04` |
| 5 | `common/efscrsys/efs_frame.c` | 4 | `0x1eb04` | `0x1ec7c` |
| 6 | `common/efscrsys/efs_ge.c` | 2 | `0x1ec7c` | `0x1ecf0` |
| 7 | `common/efscrsys/efs_geom.c` | 23 | `0x1ecf0` | `0x200ec` |
| 8 | `common/efscrsys/efs_misc.c` | 14 | `0x200ec` | `0x20f1c` |
| 9 | `common/efscrsys/efs_prim.c` | 12 | `0x20f1c` | `0x21f6c` |
| 10 | `common/efscrsys/efs_ptcl.c` | 1 | `0x21f6c` | `0x220ec` |
| 11 | `common/efscrsys/efs_ptcl_emi.c` | 21 | `0x220ec` | `0x23e54` |
| 12 | `common/efscrsys/efs_ptcl_loc.c` | 3 | `0x23e54` | `0x240b0` |
| 13 | `common/efscrsys/efs_ptcl_sha.c` | 7 | `0x240b0` | `0x24ca4` |
| 14 | `common/efscrsys/efs_tex.c` | 1 | `0x24ca4` | `0x24d5c` |
| 15 | `common/efscrsys/efscrsys.c` | 26 | `0x24d5c` | `0x268b0` |
| 16 | `common/tgdraw/tgCamera.c` | 6 | `0x268b0` | `0x26ab0` |
| 17 | `common/tgdraw/tgDraw.c` | 2 | `0x26ab0` | `0x26b10` |
| 18 | `common/tgdraw/tgLight.c` | 9 | `0x26b10` | `0x27170` |
| 19 | `common/tgdraw/tgMeshFn.c` | 11 | `0x27170` | `0x27f34` |
| 20 | `common/tgdraw/tgModel.c` | 25 | `0x27f34` | `0x2943c` |
| 21 | `common/tgdraw/tgMotionFn.c` | 8 | `0x2943c` | `0x2a7cc` |
| 22 | `common/ehsys/ehfile.c` | 29 | `0x2a7cc` | `0x2b75c` |
| 23 | `common/ehsys/ehflash.c` | 43 | `0x2b75c` | `0x2f1d0` |
| 24 | `common/ehsys/ehfolder.c` | 23 | `0x2f1d0` | `0x3003c` |
| 25 | `common/ehsys/ehge.c` | 17 | `0x3003c` | `0x31170` |
| 26 | `common/ehsys/ehgim.c` | 18 | `0x31170` | `0x31e08` |
| 27 | `common/ehsys/ehgum.c` | 41 | `0x31e08` | `0x33648` |
| 28 | `common/ehsys/ehheap.c` | 12 | `0x33648` | `0x34be4` |
| 29 | `common/ehsys/ehmath.c` | 4 | `0x34be4` | `0x355ac` |
| 30 | `common/ehsys/ehpad.c` | 9 | `0x355ac` | `0x35a7c` |
| 31 | `common/ehsys/ehpckt.c` | 11 | `0x35a7c` | `0x35f5c` |
| 32 | `common/ehsys/ehpcktgu.c` | 67 | `0x35f5c` | `0x389d0` |
| 33 | `common/ehsys/ehscegu.c` | 1 | `0x389d0` | `0x38ac8` |
| 34 | `common/ehsys/ehscript.c` | 8 | `0x38ac8` | `0x38e5c` |
| 35 | `common/ehsys/ehsys.c` | 8 | `0x38e5c` | `0x39228` |
| 36 | `common/efscrsys/efs_camera.c` | 3 | `0x39228` | `0x3956c` |
| 37 | `common/tgdraw/tgMaterialAnimFn.c` | 2 | `0x3956c` | `0x39878` |
| 38 | `src/main/ygmain.c` | 3 | `0x39878` | `0x39a24` |
| 39 | `src/main/ygsys.c` | 180 | `0x39a24` | `0x3ef00` |
| 40 | `common/efscrsys/efs_dbg.c` | 1 | `0x3ef00` | `0x3ef08` |
| 41 | `src/main/ygbasicwindow.c` | 23 | `0x3ef08` | `0x415d8` |
| 42 | `src/main/ygfont.c` | 73 | `0x415d8` | `0x462c0` |
| 43 | `src/main/ygselwindow.c` | 17 | `0x462c0` | `0x481ac` |
| 44 | `src/main/ygsys_recipe.c` | 6 | `0x481ac` | `0x489d8` |
| 45 | `common/efscrsys/efs_model.c` | 1 | `0x489d8` | `0x48bd4` |
| 46 | `src/ygefscrsys/ygefs_flow.c` | 2 | `0x48bd4` | `0x48ce0` |
| 47 | `src/duel_card/duel_card.c` | 5 | `0x48ce0` | `0x49070` |
| 48 | `src/duel_card/card_psp/Card_Info.c` | 33 | `0x49070` | `0x49854` |
| 49 | `src/duel_card/card_psp/d_card_info.c` | 61 | `0x49854` | `0x4c34c` |
| 50 | `common/movie/fileread.c` | 12 | `0x4c34c` | `0x4c5cc` |
| 51 | `common/movie/io.c` | 5 | `0x4c5cc` | `0x4cb1c` |
| 52 | `common/movie/movie.c` | 15 | `0x4cb1c` | `0x4da20` |
| 53 | `common/movie/sound.c` | 14 | `0x4da20` | `0x4e0c4` |
| 54 | `common/movie/strfile.c` | 8 | `0x4e0c4` | `0x4e4a8` |
| 55 | `common/movie/avsync.c` | 7 | `0x4e4a8` | `0x4e6e0` |
| 56 | `common/movie/control.c` | 10 | `0x4e6e0` | `0x4e8e4` |
| 57 | `common/movie/decode.c` | 4 | `0x4e8e4` | `0x4ebb0` |
| 58 | `common/movie/display.c` | 17 | `0x4ebb0` | `0x4f308` |
| 59 | `src/main/ygsys_modeshift.c` | 6 | `0x4f308` | `0x4f5f8` |
| 60 | `src/main/ygsys_CardImgPack.c` | 18 | `0x4f5f8` | `0x501fc` |
| 61 | `src/main/ygsys_CardDetail.c` | 58 | `0x501fc` | `0x548b4` |
| 62 | `src/scrfunc/ygscrfunc.c` | 8 | `0x548b4` | `0x54b54` |
| 63 | `common/ehsys/ehmodule.c` | 11 | `0x54b54` | `0x55094` |
| 64 | `src/main/ygfade.c` | 9 | `0x55094` | `0x55660` |
| 65 | `src/main/ygsys_PerfectDetail.c` | 26 | `0x55660` | `0x57ecc` |
| 66 | `common/snd/snd_thread.c` | 13 | `0x57ecc` | `0x5972c` |
| 67 | `common/snd/snd_data.c` | 21 | `0x5972c` | `0x59b04` |
| 68 | `common/snd/snd_file.c` | 4 | `0x59b04` | `0x59c0c` |
| 69 | `common/snd/snd_list.c` | 5 | `0x59c0c` | `0x59d50` |
| 70 | `common/snd/snd_main.c` | 64 | `0x59d50` | `0x5dce0` |
| 71 | `common/snd/snd_param.c` | 13 | `0x5dce0` | `0x5e55c` |
| 72 | `src/main/ygsys_Snd.c` | 53 | `0x60a94` | `0x614b8` |
| 73 | `src/main/ygsys_Movie.c` | 1 | `0x614b8` | `0x61548` |
| 74 | `src/main/ygsys_ms.c` | 24 | `0x61548` | `0x642f0` |
| 75 | `common/snd/snd_seq.c` | 1 | `0x642f0` | `0x64368` |
| 76 | `src/net_src/adhoc/ygadh.c` | 33 | `0x64368` | `0x6551c` |
| 77 | `src/net_src/adhoc/matching/utility.c` | 12 | `0x6551c` | `0x659f8` |
| 78 | `src/net_src/adhoc/matching/load_modules.c` | 2 | `0x659f8` | `0x65adc` |
| 79 | `src/net_src/adhoc/matching/matching.c` | 8 | `0x65adc` | `0x66010` |
| 80 | `src/net_src/adhoc/matching/matching_handler.c` | 6 | `0x66010` | `0x6690c` |
| 81 | `src/net_src/adhoc/matching/net.c` | 17 | `0x6690c` | `0x67250` |
| 82 | `src/net_src/adhoc/matching/net_multi_player.c` | 9 | `0x67250` | `0x67c74` |
| 83 | `src/main/ygsys_sysmsg.c` | 8 | `0x67c74` | `0x682c0` |
| 84 | `src/main/ygsys_dlfile.c` | 11 | `0x682c0` | `0x69414` |
| 85 | `src/net_src/adhoc/ygadh_game_net.c` | 29 | `0x69414` | `0x6a09c` |

## EHP archive format and reader (verified from code)

The most useful routines are in `common/ehsys/ehfolder.c`. The release has 23 functions in one contiguous run, and original first-line numbers are preserved:

| Address | Size | First line | Function |
|---:|---:|---:|---|
| `0x2f1d0` | 152 | 95 | `EhFolder_RegistTriggerFunction` |
| `0x2f268` | 320 | 119 | `EhFolder_Create` |
| `0x2f3a8` | 64 | 160 | `EhFolder_CreateFromMemory` |
| `0x2f3e8` | 360 | 181 | `EhFolder_Destroy` |
| `0x2f550` | 144 | 243 | `lEhFolder_InitializeAfterLoad` |
| `0x2f5e0` | 248 | 294 | `lEhFolder_SearchFileSub` |
| `0x2f6d8` | 8 | 323 | `lEhFolder_SearchFile` |
| `0x2f6e0` | 8 | 324 | `lEhFolder_SearchPtr` |
| `0x2f6e8` | 140 | 333 | `EhFolder_SearchFile` |
| `0x2f774` | 52 | 364 | `EhFolder_SearchFileName` |
| `0x2f7a8` | 32 | 385 | `EhFolder_CheckMagic` |
| `0x2f7c8` | 672 | 393 | `lEhFolder_BindAddress` |
| `0x2fa68` | 148 | 492 | `lEhFolder_GetFileSizeSub` |
| `0x2fafc` | 56 | 516 | `EhFolder_GetFileSize` |
| `0x2fb34` | 56 | 534 | `EhFolder_GetFileSizeFromPtr` |
| `0x2fb6c` | 112 | 565 | `EhFolder_EnumFiles` |
| `0x2fbdc` | 92 | 584 | `lEhFolder_SearchSuffix` |
| `0x2fc38` | 108 | 598 | `lEhFolder_GimInEhf` |
| `0x2fca4` | 48 | 653 | `EhFolder2_Init` |
| `0x2fcd4` | 272 | 664 | `EhFolder2_AddHeader` |
| `0x2fde4` | 172 | 703 | `EhFolder2_DeleteHeader` |
| `0x2fe90` | 284 | 732 | `EhFolder2_ReadFile` |
| `0x2ffac` | 144 | 788 | `lEhFolder_TmsTexBindCB` |

### Header, entries, and version behavior

`EhFolder_CheckMagic` loads the first little-endian word, masks its low 24 bits, and compares against `0x00504845`, whose in-file bytes are `45 48 50` (`EHP`). The high byte is subsequently extracted as the version.

The following layout explains all observed lookup, enumeration, and size code:

```c
#define EHP_MAGIC_LOW24 0x00504845u // "EHP\0" masked to 24 bits
#define EHP_VERSION(w)  ((w) >> 24)
#define EHFOLDER_BEFOREBIND 0x20544f4eu // bytes "NOT "
#define EHFOLDER_BIND       0x444e4942u // bytes "BIND"

struct EhpEntry {
    uint32_t name_offset; // relative to archive base; zero terminates enumeration
    uint32_t data_offset; // relative to archive base
};

struct EhpHeader {
    uint32_t magic_and_version;
    uint32_t file_size;       // used to size the final file for versions < 3
    uint32_t bind_state;      // checked/patched for version >= 2
    uint32_t file_count;
    struct EhpEntry entries[]; // starts at archive + 0x10
};
```

Evidence and behavior:

- Enumeration begins at `base + 0x10`, advances by 8 bytes, and stops when `name_offset == 0`.
- Filename lookup performs a binary search using `file_count`; it compares `base + name_offset` with the requested name using `strcasecmp`.
- Pointer lookup uses the same 8-byte entries but compares the requested pointer against `base + data_offset`.
- `EhFolder_SearchFileName` returns `base + entry->name_offset`, or null.
- Initialization extracts the high version byte. For version 2 or later, it requires `BIND` or `NOT ` at offset 8. `NOT ` is changed to `BIND` before binding; an already-`BIND` archive skips binding. Other values hit an assertion in the debug tool.
- Binding supports registered suffix triggers. Debug assertions and strings mention `.tmf`, `.gim`, `ptrs.txt`, GIM, EHFLASH, TGMESH, TGMOTION, and TGMTRLANIM signatures.

### File-size algorithm

The unoptimized debug routine makes the version distinction explicit:

```c
int ehp_file_size(uint8_t *base, EhpEntry *entry) {
    if (EHP_VERSION(*(uint32_t *)base) >= 3) {
        char *name = (char *)base + entry->name_offset;
        // Unaligned little-endian 32-bit load in the original algorithm.
        return read_u32_le((uint8_t *)name + strlen(name) + 1);
    }
    if (entry[1].name_offset != 0)
        return entry[1].data_offset - entry[0].data_offset;
    return ((EhpHeader *)base)->file_size - entry[0].data_offset;
}
```

Version 3 and later therefore stores each file’s size directly after the NUL-terminated filename. Earlier versions derive size from the next file’s data offset, or archive `file_size` for the final file. This also means a generic extractor must not assume filenames and file data share one alignment rule.

### Multi-archive layer

`EhFolder2_*` manages at most **16** open EHP handles. Each slot occupies **0x104 bytes**: a 4-byte handle followed by a 256-byte path. `EhFolder2_AddHeader` normalizes a trailing path separator and appends `.ehp` (the exact string at release VA `0xda298`), rejects a full table, and the debug build additionally diagnoses duplicate registrations. `EhFolder2_ReadFile` locates the handle, performs filename or pointer lookup, obtains the version-correct size, then calls `EhFile_ReadPartially` or `EhFile_NbReadPartially` with the archived data offset.

The release and debug tool both reference `msd.ehp`; the debug tool also references `cardinfo_.ehp`. Treat `.ehf` as related content used by the EHF animation/font code, not automatically as the same container: the folder code has a dedicated `lEhFolder_GimInEhf`, and EHF assertions include `EHF_DTYPE_TEXT` and `EHF_DTYPE_FONT`.

### Compression is separate

`EhFile_DecompGzip`, `EhFile_CheckGzip`, and `EhFile_GetGzipSize` are thin file-layer routines over named library functions `sceGzipDecompress`, `sceGzipGetInfo`, `sceGzipGetCompressedData`, `sceGzipIsValid`, and `sceDeflateDecompress`. Do not bake gzip handling into the EHP entry parser unless a specific file’s flags prove that relationship.

## Debug/diagnostic routes and identifiers (verified)

- Release `YgSys_IsDebugFlag` at `0x39a30` tests a caller-supplied mask against a global bitmask; `YgSys_SetDebugFlag` at `0x39a40` sets or clears mask bits.
- Release `Efs_TestCase` at `0x3ef00` is only `return 0`; it is a stub, not a hidden test suite.
- Both binaries contain `libdebug_menu`; the debug tool additionally contains `ygdebug.c` and a diagnostic for failure to lock volatile memory for a snapshot.
- The debug tool has 16 additional exports, including debug logging/assertion/screen-print routines around `0x3453c`–`0x349d8`. Their NIDs are known but their exact original names have not been recovered.
- Debug assertions provide source filename, function-name string, source line, and expression. They are high-value semantic anchors and can also help distinguish source revisions.
- Product/save identifiers present in the debug tool include `ULJM05151` (Japanese release), `ULUS10136`, and a placeholder `SLPS10000`. Region-specific behavior should not be inferred solely from their coexistence.
- Module path strings include `libduel_eng.prx`, `libduel_draw.prx`, `libdeck_swap.prx`, `libtutorial.prx`, and `libfont.prx`. A complete game decompilation will eventually need those modules too; they are not supplied here.

## Recommended matching-decompilation system

### Match targets and acceptance levels

Use two explicit targets so debug-section noise does not obscure real progress:

1. **Load-image match (primary):** exact `.text`, stub/import/export metadata, NIDs, file-backed `.data`, embedded binary assets, relocation semantics, and required zero-initialized extents at a common load base.
2. **Container/debug match (secondary):** symbol order, CodeWarrior debug records, line records, section layout, and other non-runtime bytes. This is valuable but should not block a load-image match.

For every function, require both expected size and exact bytes before calling it matched. A normalized instruction match is a navigation aid only, never a completed match.

Suggested status values:

```text
not_started
asm_stub
semantic_only
built_size_diff
built_size_match_code_diff
exact_function
exact_function_reloc_diff
library_reused
not_present_in_target
```

Track both function counts and byte-weighted progress. A tiny wrapper and `EfsNode_GetGeneralParam` should not count equally when reporting completeness.

### Metadata database to generate once

Create a machine-readable function record for every release `FUNC` symbol:

```json
{
  "name": "EhFolder_CheckMagic",
  "address": "0x2f7a8",
  "size": 32,
  "binding": "GLOBAL",
  "source": "common/ehsys/ehfolder.c",
  "source_index": 24,
  "debug_offset": "0x3f272",
  "line_offset": "0xd238",
  "first_source_line": 385,
  "expected_sha256": "ce6deaf0612eaa047f8c2ebac81c9794e98c763bca1f89af7304478dab7015a2",
  "export_nids": ["0x5af6dcb3"],
  "calls": [],
  "relocations": [],
  "debug_counterpart": {
    "address": "0x3cf54",
    "size": 96,
    "confidence": "export_nid"
  },
  "status": "not_started"
}
```

Generate all such fields from the binaries rather than copying this single example. Also emit:

- `sources`: ordered 85-entry link list with function/address ranges;
- `objects`: named object address/size/section and `_binary_*` asset extents;
- `imports`: ordered library, NID, stub address, and release symbol name;
- `exports`: ordered NID/address entries, preserving duplicates and variable/function position;
- `relocations`: target section, offset, type, symbol index/name, and stored word;
- `debug_functions`: source path, identifiers, debug record bytes, and line header;
- `mwcats`: all 1,545 debug-tool function boundaries;
- `strings`: address, text, and cross-references, including Shift-JIS-aware extraction where needed.

Keep unknown raw metadata. A parser should be forward-compatible: unknown debug tags must not prevent extraction of known names and paths.

### Ingestion pipeline

1. Verify the two SHA-256 hashes at the start of this document.
2. Parse ELF sections, program headers, symbols, and PSP metadata with a little-endian reader.
3. Build VA-to-file mapping from alloc sections; do not assume `file_offset == VA` because the release load image begins at file offset `0x54` and the debug tool at `0x60`.
4. Consume sized `FUNC` symbols directly. Preserve local/global binding and duplicate/section-symbol names.
5. Walk `.debug` and `.line` by their validated length prefixes. Join records by symbol name and relocation reference.
6. Parse `.mwcats` into debug-tool function boundaries.
7. Decode imports/exports and calculate name NIDs. Validate release names against NIDs before transferring any name.
8. Disassemble with an Allegrex-aware decoder. The analysis disassembly observed `rotrv`, `ins`, `ext`, `seb`, branch-likely instructions, and architectural delay slots; a generic old MIPS-I decoder is insufficient. VFPU-capable handling is also required for SDK/VFPU routines.
9. Build call, data-reference, string-reference, and relocation graphs. Delay-slot instructions belong to the preceding control-flow operation for analysis, but remain at their exact addresses for byte comparison.
10. Only then generate decompiler projects or source scaffolding. This avoids heuristic boundaries overwriting authoritative metadata.

### Cross-module name and semantics transfer

Use a confidence ladder:

1. **Highest:** release export address -> named release function -> same NID in debug export table -> exact `.mwcats` start. Validate the release name by SHA-1 NID.
2. **High:** ordered occurrence matching when duplicate NIDs exist, constrained by translation-unit order and call graph.
3. **Medium:** static-function alignment inside one known source run, supported by matching callees, constants, string references, and struct offsets.
4. **Low:** normalized instruction similarity alone. Use for suggestions, not automatic naming.

Because the debug tool is unoptimized, direct byte matching is expected to fail even for the same source. Compare semantic invariants instead:

- called function identities and argument flow;
- global/data offsets after accounting for layout changes;
- constants, magic values, array strides, and struct member offsets;
- assertion expressions and source-line immediates;
- switch structure and error paths.

The debug build’s assertions are particularly useful for recovering types. Its routine at `0x3462c` is repeatedly reached with source file, function string, line number, and formatted assertion text; its exact original name is unknown, but its role is clear from call sites.

### Compiler and linker matching

The required starting toolchain is **MW MIPS C Compiler 2.4.1.01 for PSP**, not a modern GCC/Clang PSP toolchain. Both modules agree on that version. Exact command-line flags, SDK library revisions, and linker settings are not directly present and must be established experimentally.

Recommended flag-probe functions:

| Function | Release size | Why it is useful |
|---|---:|---|
| `_init`, `_fini` | 8 each | minimal startup/epilogue sanity check |
| `Efs_TestCase` | 8 | minimal constant return |
| `lEhFolder_SearchFile`, `lEhFolder_SearchPtr` | 8 each | tail-call optimization |
| `EhFile_Read` | 12 | argument shuffle plus tail call; debug counterpart is 68 bytes |
| `EfsNode_GetPckt`, `EfsNode_SetPckt` | 12 each | global load/store and delay-slot selection |
| `EhFolder_CheckMagic` | 32 | masking, constant construction, branchless boolean return |
| `EhFolder_EnumFiles` | 112 | loop, termination, pointer arithmetic, call scheduling |

Compile the whole containing translation unit even when probing one function: optimization, inlining, literal pooling, static-function order, and GP/small-data decisions are unit-global. Cache probe results by compiler binary hash plus complete flags and source hash.

Do not begin with `EfsNode_GetGeneralParam`: its 8,368-byte optimized dispatcher (17,076-byte counterpart in the debug tool) will entangle source, switch lowering, register allocation, and flag uncertainty.

The release `_gp` symbol is `0x775c8`, and GPREL16 relocations are pervasive. Small-data/GP threshold and linker layout therefore need to be part of the flag/link search, not postponed until all C functions look plausible.

### Relocation-aware comparison

For each rebuilt function:

1. Compare size. If different, report the first control-flow or instruction-stream divergence but mark `built_size_diff`.
2. Compare stored instruction bytes at base zero and record each differing word.
3. Decode relocation records on both sides. Separate:
   - different opcode/register/branch structure;
   - different referenced symbol or section;
   - same reference but different laid-out address;
   - HI16/LO16 pairing or carry mismatch;
   - GP-relative target/layout mismatch.
4. Apply both to a common load base and compare again.
5. Compare referenced literals/data recursively enough to distinguish a correct function pointing at wrong data from a genuinely matched unit.
6. Verify export NIDs, import stubs, section order, and embedded asset bytes at link level.

Use two hashes per function:

- `exact_hash`: raw expected bytes for match acceptance;
- `canonical_hash`: opcodes with relocation/address fields normalized for clustering and reviewer assistance.

Never let a canonical-hash collision set `exact_function`.

### Source and link reconstruction order

A practical milestone order is:

1. **Infrastructure:** ingestion, manifest, Allegrex disassembly, comparison, and ordered linker script.
2. **Non-project code:** identify and reuse exact SDK/Newlib/runtime libraries where legally and technically available. This isolates the 731 functions without project debug records. Keep assembly fallback for unidentified code.
3. **Tiny project units:** `efs_dbg.c`, `mw_psp_support.c`, `efs_efscr.c`, then selected wrappers. Use these to narrow optimization/codegen flags.
4. **`ehfolder.c` and `ehfile.c`:** only 23 and 29 debugged functions respectively, excellent local names, clear format behavior, and strong debug-tool counterparts. These establish structs, file APIs, and error conventions used elsewhere.
5. **EFSCR/EHF/TG/common modules:** follow the recovered contiguous order and shared types.
6. **Game/UI, movie, sound, card, and networking units:** use the same pipeline; do not treat their many functions as one undifferentiated decompilation backlog.
7. **Final link:** embedded `_binary_*` assets, export order/NIDs, module metadata, BSS/runtime extents, and full load-image comparison.

Keep an assembly implementation for every not-yet-matched function so the project always links. Replace assembly one function/unit at a time without changing the order of remaining objects.

### Suggested project layout

```text
orig/
  yugipsp_rel.prx
  yugipsp_dbg.prx
config/
  sources.yaml          # ordered 85 units and library objects
  linker.layout         # addresses, alignment, GP, metadata order
  exports.yaml          # ordered NIDs, duplicates included
metadata/
  functions.jsonl
  objects.jsonl
  imports.jsonl
  exports.jsonl
  relocations.jsonl
  debug_records/
src/
  common/...
  src/...
  cwfiles/...
asm/
  unmatched/...
assets/
  psp_sndhed.bin
  interface.bin
  cname.bin
tools/
  prx_metadata
  mw_debug_extract
  transfer_debug_names
  compare_build
  probe_compiler
build/
```

Names are recommendations, not files generated during this analysis.

## Recommended first reconstruction target: `ehfolder.c`

This unit is the best nontrivial starting point after flag probes:

- exact release range: `0x2f1d0`–`0x3003c`, 23 named/sized functions;
- original path and first source line for every function;
- parameter/local names recovered from `.debug`;
- clear contiguous counterpart in the debug tool, beginning with `EhFolder_RegistTriggerFunction` at `0x3c3d0` and ending with the counterpart of `lEhFolder_TmsTexBindCB` at `0x3df74`;
- exported functions provide high-confidence anchors, while source order aligns static functions between them;
- the debug-only extra function at `0x3e0c0` must not be inserted into the release source merely because it shares the unit.

Reconstruct `EhpHeader`/`EhpEntry`, search and size helpers first, then creation/binding and trigger callbacks, then the 16-slot `EhFolder2` layer. Validate each against both release bytes and debug assertions. The EHP pseudocode in this document is a semantic guide; final C declarations and types must be tuned against offsets, signedness, and generated code.

## What remains unresolved

- Exact release compiler/linker flags, SDK revisions, and library-object provenance.
- Full binary tag semantics in CodeWarrior `.debug` records, including complete type and storage-location recovery.
- The compact address/line entries following each 12-byte `.line` fragment header.
- Exact original names of the 16 debug-only exports.
- Full EHP binding-trigger behavior and complete EHF animation/font structures.
- The 4,220 release `.text` bytes outside sized function symbols; classify them before assuming padding.
- Whether every debug-tool shared function is from exactly the same source revision as release. Similarity and assertions help, but export NID equality alone does not prove revision equality.
- Other game PRX modules and game assets, which were not supplied.
- An actual matching rebuild. No original CodeWarrior installation was supplied or tested during this analysis, so this document does not claim a successful byte-exact compilation.

## High-confidence bottom line

The release is an unusually strong matching-decompilation target: authoritative names and sizes for 2,184 functions, original paths and local names for 1,453 project functions, first-line records, a perfectly contiguous 85-unit link order, embedded-asset symbols, and full PSP metadata are all present. The debug tool adds 1,545 function boundaries, unoptimized semantic counterparts, assertions, and diagnostic routes. The correct automation strategy is therefore **metadata-first, translation-unit-oriented, and relocation-aware**, using the debug tool for semantic recovery while reserving exact-match acceptance for the optimized release binary.
