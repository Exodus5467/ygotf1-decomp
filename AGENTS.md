# Yu-Gi-Oh! GX Tag Force (PSP) — decompilation and native PC port

> Reverse engineering of *Yu-Gi-Oh! Duel Monsters GX Tag Force* (PSP, Konami 2006) to rebuild the source code in C the way the developers wrote it: the Japanese version (ULJM-05151) is the base, and the localizations (US ULUS-10136, Europe ULES-00600) are deltas on top of it. From it, a native PC port (Linux/Windows) and, later, the following Tag Force games reusing this base. Personal fork of [thiago-cipitelli/tagforce-decomp](https://github.com/thiago-cipitelli/tagforce-decomp), which did most of the work up to phase 4 (tools, the whole `.text` in C, US matching, port); inspired by [ygo-tf-5-decomp](https://github.com/angelof-exe/ygo-tf-5-decomp).
> **This summary is maintained manually by the developer. Do not edit without an explicit request.**

---

## Product

### Goals

- **Final goal:** the game running natively on PC, reading the assets from the user's original ISO, without an emulator.
- **Intermediate goal:** readable C code organized by module, with the game logic (duel engine, story, menus) separated from the PSP platform layer.
- **Fidelity to the original:** a single `src/` that generates JP, US and EU byte for byte, written like the original: JP as the base (`VERSION=jp` is the default), original names where the JP binary gives them (`.symtab` of the BOOT, NIDs), the 85 BOOT source files at their original paths (`.debug`/`.line` of the JP BOOT). Where there is no original source (internal functions of the gmodules), the upstream names stay.
- **Reuse between games:** after the EU, use this base for the following Tag Force games, one at a time (engine, BOOT/libehsys, formats and version-mapping tools).
- **Byte-for-byte matching** (recompile and get an identical binary) is a *verification tool*, used where fidelity matters (duel engine, data parsers). It is not a global goal: the game code adds up to ~5.7 MB of MIPS and complete matching would be years of work.

**Out of scope:** distributing any game asset or binary. The repository contains only tools, rebuilt code and documentation. The ISO is provided by the user.

### How it works (flow of the original game)

1. The PSP firmware loads `PSP_GAME/SYSDIR/BOOT.BIN` (module `modehsys`), which is the game's *runtime*: initialization, main loop, module loader, VFS, audio, video.
2. `BOOT.BIN` loads on demand the modules in `USRDIR/gmodule/*.prx` (title, field, story, shop, deck, duel_eng, duel_draw, duel_mgr etc.). Each one exports its functions by name through a PSP library (`.lib.ent`).
3. Data comes from EHP files (package files), CIP (card images), PMF (video), `psp_snddat.bin` (audio), story scripts in `USRDIR/script/` and the card database in `USRDIR/duelsys/cardinfo_*.ehp`.
4. A duel runs in `libduel_eng` (rules and state) with rendering in `libduel_draw` and orchestration in `libduel_mgr`.

### How the port will work

```
game code (portable C, rebuilt)
      ├── platform/psp  → original sce* calls  (PSP build, runs on PPSSPP: proof of fidelity)
      └── platform/pc   → SDL2 + OpenGL + stdio    (PC build: the goal)
assets: read straight from the ISO extracted by the user
```

---

## Project plan — phases

Each phase has a *verifiable deliverable*. Do not advance a phase without the deliverable.

| # | Phase | Deliverable | State |
|---|---|---|---|
| 0 | Analysis infrastructure | ISO extracted, PRX converted into static ELF, REA+Ghidra opening `BOOT.elf` | **done** (2026-10-16) |
| 1 | Binary map | `docs/architecture.md`, `docs/gmodules.md`, `symbols/*.txt` | **done** (2026-10-16): init, VFS, scenes, modmgr, graphics; 680/680 libehsys functions used by gmodules named (most `inferred`, 30 with `[?]`); 66 BOOT globals named; 22 gmodules classified (scene / sub-screen library imported by NID / imported library) with entry, state machine and data. Pending for later phases: per-gmodule state structs, 460 libehsys exports that no gmodule calls |
| 2 | Data formats | `tools/` reading EHP, CIP, cardinfo, scripts, snd; `docs/formats.md` | **in progress**: EHP, GIM, CIP/CPM and the card database are ready and validated; snd, story scripts, ehf, efs, ydc are missing |
| 3 | Reproducible build (matching) | `splat` + mwccpsp via wibo + Makefile; `libhtml_view` (21 KB) 100% matching as pipeline proof | **done** (2026-10-16): `make MODULE=libhtml_view check` → MATCH; compiler = mwccpsp 3.0.1 build 219, `-O4,p -sdatathreshold 0`; pipeline extended to all 23 modules (`make check-all` → MATCH); see `docs/build.md` |
| 4 | Decompilation of the game code | `src/<module>/*.c` functionally equivalent, with matching in the critical parts | **in progress** (started 2026-10-16): BOOT with the whole `.text` in C (today in the 85 original files plus the SDK, see 4b; runtime, VFS, scenes, sound, graphics, EHF, network, save; the SDK compiled with GCC — libgu, newlib, libgcc, libvfpu, libccc, libfpu, libdeflt, libsas/libwave — as mwcc `asm` functions with portable C under `#else`; the functions in `@asm` are missing); libduel_eng with the whole `.text` in C (2026-10-30: 196 files, 3008 matching and 415 in asm; rules, card effects, AI, presentation); liblabo, libpassword, libtutoriallist and libduelrecord entirely in C (93/99 functions matching), libhtml_view with 14/16; libtitle with the whole `.text` in C (30 files, 381 functions matching and 53 in asm); libfield with the whole `.text` in C (2026-10-28: 44 files, 556 functions matching and 91 in asm); libstory with the whole `.text` in C (2026-10-28: 27 files, 643 matching and 33 in asm); libduel_draw with the whole `.text` in C (2026-10-30: 125 files, 1306 matching and 284 in asm); libcardalbum, libconv_machine, libduelrecord and libtutoriallist with 1 function in asm each; BOOT variable imports (`.sceVstub`) defined as 0 by `fix_ld`; `make check-all` → MATCH. So the whole `.text` of every module is in C; what is left are the functions in `@asm`. As of 2026-12-21, 20 functions remain in `@asm` (US): BOOT 11 (all SDK), `libduel_eng` 5, `libduel_draw` 3, `libstory` 1; the non-SDK ones are all in `docs/matching_skip.tsv`, so `docs/matching_queue.tsv` is empty. List per file and ByteMatch numbers in [`docs/progress.md`](docs/progress.md); next step (matching the `@asm` functions) in [`docs/matching.md`](docs/matching.md) |
| 4a | JP as the base, versions | `make VERSION=jp\|us\|eu`; JP default; differences as deltas on top of JP; original names | **done** (2026-12-01): `include/version.h` (`VERSION_JP 0 < VERSION_US 1 < VERSION_EU 2`, forced with `-DVERSION=VERSION_<V> -include version.h`); `#if VERSION == VERSION_JP` / `#if VERSION >= VERSION_US`, `VER(jp, us)`, `FXID` in the JP numbering; layout `symbols/<v>`, `config/<v>`, `build/<v>/elf`; 2,083 original BOOT names applied (`symbols/jp/BOOT.names.tsv`, `tools/jp_rename.py`); `make VERSION=us check-all` and `make VERSION=jp check-all` 23/23. JP: 791 of 799 `src/` files compiled as C (`config/jp/ranges.json`); the other 8 (libgu and crt0) are still asm in JP |
| 4b | Original BOOT tree | `src/BOOT/<original path>.c` for the 85 JP BOOT files | **done** (2026-12-01): 85/85, each with exactly its own functions (`common/ehsys/ehgim.c`, `src/main/ygsys.c`, ...); the SDK without debug information stays at the top of `src/BOOT/`. Finding: 4 K&R definitions in the original (`Sndi_GetPlayerIndex`, `YgSys_UpdateTrunk`, `YgSys_SetMarkNormal`, `YgSys_SetCardInDeck`). Method in `docs/build.md`, "Original BOOT files" |
| 4c | EU (ULES-00600) | `make VERSION=eu check-all` 23/23 | **in progress**: all-asm baseline done (2026-12-01): `symbols/eu` and `config/eu` generated by `region_gen.py --asm-only`, `make VERSION=eu check-all` 23/23; per-module flags done (`config/eu/flags.json`, `tools/version.py` `opt_flags` with per-file overrides: `-O4,s` for BOOT, `libduel_eng`, `libduel_draw`, `libduel_mgr`, `libdeck_swap`, `-O4,p` elsewhere); ISO in `build/eu`, EU vs US map in `exdocs/eu-map.md`; C files for EU (2026-12-02): 17 smaller gmodules done in four batches, plus `libfield` (36/44 files), then 15 files with one differing function each, then 9 more (libdeck, libfield, libtitle, liblimitlist, libduelrecord), 16 more leftover files and 5 heavy menu and free-duel title files, `libtitle/t_lang` and the last two `libfield` files (44/44) (2026-12-02), then `libduel_mgr` (5/5, 2026-12-03), 253/253 files in C counting `libdeck_swap` (2026-12-03), `libduel_draw` 109/125 (2026-12-05), leftovers in `config/eu/eu_todo.txt`, quirks in `exdocs/eu-map.md`; `libduel_eng` 117/196 (2026-12-06); medium-tier pass (2026-12-14): BOOT 180/225, `libduel_draw` 112/125, `libduel_eng` 138/196 (EU-only text helpers `duel_wcpy_nocolor`/`duel_dialog_plain`); expensive-file pass (2026-12-14): `libduel_eng` 146/196 (index-for-pointer, hoisting and `int` loop-counter spellings, see `exdocs/eu-map.md`); after merging the parallel tier pass (2026-12-22): BOOT 193/225, `libduel_draw` 121/125, `libduel_eng` 176/196; remaining: the rest of `libduel_eng`, `libduel_draw` and BOOT, list by cost in `exdocs/eu-nonc-by-cost.md` |
| 4d | Following Tag Force games | one game at a time on top of this base | to do (check each game's compiler first; compare with ygo-tf-5-decomp for TF5) |
| 5 | Platform layer | `platform/psp` and `platform/pc` with the same API; the game compiles for both targets | to do |
| 6 | Playable PC port | Menu → story → full duel running on PC with the ISO's assets | to do |
| 7 | Parity and polish | PMF video, Atrac3+ audio, compatible save, resolution/aspect, input | to do |

### Phase 1 — Binary map

Questions to answer, in this order, each with the REA Evidence ID cited in `docs/architecture.md`:

1. `module_start` of the BOOT (`0x08804000`): threads created, init order (sceGu, sceAudio, sceCtrl, VFS).
2. Main loop and screen state machine (title → field → duel).
3. Gmodule loader: how it resolves `disc0:/PSP_GAME/USRDIR/gmodule/`, `sceKernelLoadModule`, and the table of exported functions the BOOT calls.
4. VFS and EHP parser: the function that opens `*.ehp`, header structure (`EHP\x03`, count, name→offset table).
5. sce* imports used per module (`.lib.stub`): that list **is** the API that `platform/` needs to cover.
6. Per gmodule: exported entry point, main structures, dependencies between gmodules.

Output: `symbols/<module>.txt` in splat format (`name = 0xADDR; // type:func`), because the REA's Ghidra session is ephemeral and the names given by `annotate_native_function` **are lost when it closes**. The symbol file is the source of truth.

### Phase 2 — Data formats

Order: EHP (everything depends on it) → cardinfo (card database, needed by the engine) → CIP (images) → story scripts → `psp_snddat.bin` → PMF (port only; uses ffmpeg).
Starting point: the TF5 repository already has an EHP extractor; the header here is the same (`EHP\x03`). Confirm before rewriting.

### Phase 3 — Reproducible build

- Compiler: `MW MIPS C Compiler (2.4.1.01)` (`.comment` section). Look for `mwccpsp` 2.4.1 in the decomp.me compiler collection; run it via `wibo`. Likely flags: `-O4,p` or `-O4,s`; find out by comparing a small function on decomp.me.
- `splat` with a PSP target generates `asm/` and the linker script from `build/<v>/elf/<module>.elf`; `make` rebuilds and compares SHA1 with the converted ELF (not with the PRX: relocation has already been applied, so compare against `build/<v>/elf/*.elf`).
- Pipeline proof: `libhtml_view` (smallest gmodule). Only after that is it worth decompiling in volume.

### Phase 4 — Decompilation order

1. `BOOT` (runtime, ~437 KB of `.text`): nothing loads without it.
2. `libduel_eng` (1.5 MB): the heart of the game, matching desirable in the rules.
3. `libduel_mgr`, `libduel_draw`.
4. `libfield`, `libstory` (world and story).
5. `libtitle`, `libdeck*`, `libshop`, `libselect_card`, other menus.

### Phase 5 and 6 — Platform and port

- Minimal `platform/` API: window/frame, display list submission (replaces sceGu), texture, streaming PCM audio, input, files, thread/timer, save.
- The PSP build (`platform/psp`) keeps existing and running on PPSSPP: it is the regression test that the rebuilt C behaves like the original.
- PC build with CMake, SDL2 and OpenGL 3.3. Video and Atrac3+ via ffmpeg (libavcodec supports `atrac3p`).

---

## Technologies

- **Python 3 (pyenv):** all tools in `tools/`. Stdlib only + `pycdlib` (ISO extraction).
- **Ghidra 12.1.3 + ghidra-allegrex v21.4:** static analysis. Installed in `~/opt/ghidra_12.1.3_PUBLIC`, extension in `Ghidra/Extensions/ghidra-allegrex`.
- **REA (rea-agents 6.5.0, MCP):** the agent's interface to Ghidra. Registered in `~/.claude.json` with `GHIDRA_INSTALL_DIR` and `JAVA_HOME` (JDK 21 via sdkman). Hopper is installed but **does not support MIPS**; do not use it.
- **splat64 0.50.1 + spimdisasm + rabbitizer** in the `.venv` venv; **wibo 1.1.0 + mwccpsp 3.0.1 build 219** in `tools/ext/` (gitignored); **pspdev v20261001** (`psp-as`, `psp-ld`) in `~/opt/pspdev`. Pipeline in `docs/build.md`: `make MODULE=<m> check`, `make check-all`. Compiler flags: `-O4,p -sdatathreshold 0 -i include`.
- **PPSSPP:** run and debug the original and the PSP build (not installed yet).
- **SDL2, OpenGL, ffmpeg, CMake:** PC port (phase 5+).

**External services:** none. decomp.me is used manually to test compiler flags.

### Development Setup

- **Prerequisites:** Python 3, `pip install pycdlib`, JDK 21, Ghidra 12.1.3 with ghidra-allegrex, the ISOs in `ISO/` (gitignored).
- **Extract and convert** (once per version, `v` = `jp`, `us`, `eu`):
  ```sh
  python3 tools/extract_iso.py "ISO/<iso of the version>" build/$v/extracted
  mkdir -p build/$v/elf
  python3 tools/prx2elf.py build/$v/extracted/PSP_GAME/SYSDIR/BOOT.BIN build/$v/elf/BOOT.elf
  for p in build/$v/extracted/PSP_GAME/USRDIR/gmodule/*.prx; do python3 tools/prx2elf.py "$p" "build/$v/elf/$(basename "$p" .prx).elf"; done
  ```
- **Where to run the build:** in WSL (Debian distro with glibc >= 2.38, because of pspdev), on a synced copy of the repository (`~/work/tf`); compiling directly in `/mnt/w` fails. Gate: `bash build/_check.sh us jp` and `bash build/_checkall.sh us jp` (local scripts, gitignored). Never run `tools/region_loop.py` in the real checkout: it regenerates `config/jp` and `symbols/jp` and loses hand-made qualifications.
- **Analyze via REA:** `open_binary` with the absolute `path` of `build/<v>/elf/<module>.elf` and `provider_id: "ghidra"`. The first opening of each binary runs Ghidra's auto-analysis (1 to 3 min). Close with `close_binary` when switching modules.
- **Tests:** each tool in `tools/` has an executable sanity check; `prx2elf.py` is validated by: every `j/jal` of the BOOT landing inside `.text`, entry `0x08804000` starting with a prologue, and Ghidra recognizing ~1900 functions.
- **Build (matching):** `make VERSION=<v> MODULE=BOOT check` (split → assemble/compile → link → compare sections with `build/<v>/elf/<m>.elf`; without `VERSION` it is `jp`). Whole file: `VERSION=<v> tools/check_file.py <m> src/<m>/x.c`; isolated function: `tools/mwcc_check.py src/<m>/x.c func <m> 0xADDR`; source variants in bulk: `tools/perm_decls.py`. Convention of the `.c` files: header `// @range`, `// @data`, `// @rodata`, `// @bss`, `// @asm`, `// @gcc` with US addresses; functions and globals named in `symbols/us/<m>.txt` with `matched src/...` (see `docs/build.md`, sections "Game versions" and "What mwccpsp does with the source"). The tools of the matching and port flow follow the US table (`VERSION=us` by default).

---

## Architecture

### Module / Package Structure

| Path | Responsibility |
|---|---|
| `tools/extract_iso.py` | Extracts the ISO (pycdlib) into `extracted/`. |
| `tools/prx2elf.py` | Applies PRX relocations at base `0x08804000`, converts to `ET_EXEC`, appends `.MIPS.abiflags`, resolves the entry (module_start or start of `.text`), fixes the `.bss` size. Required by REA's PSP profile. |
| `tools/ghidra/ExportDecomp.java` | Headless Ghidra: applies `symbols/<m>.txt` (creates missing functions), exports decompiled C of all functions to `build/decomp/<m>/*.c` + `index.tsv` (address, name, size, callees, callers, strings). Bulk reading: `grep` on the index. |
| `tools/nids.py`, `tools/psp_nids.txt` | Generates the (lib, NID, name) table from the pspsdk stubs; `make verify` passes the table to `link_map`, which names the gmodules' `sce*` imports. |
| `tools/link_map.py` | Resolves each gmodule's import stubs to BOOT functions (`libehsys`) by NID and regenerates the generated part of `symbols/<gmodule>.txt`. Run after naming BOOT functions. |
| `tools/rea_seeds.py` | Generates `build/rea_seeds.tsv` (`seed` lines of the symbols) for `REA_GHIDRA_SEED_FILE`. |
| `tools/ehp.py`, `tools/gim.py` | Extracts EHP packages; decodes GIM textures to PNG. |
| `build/` (gitignored) | Converted ELFs, exported decompilation, data extracted from EHP, build output. |
| `extracted/` (gitignored) | ISO contents. |
| `docs/` | `architecture.md` (binary map), `formats.md` (data formats). |
| `symbols/<v>/` | Function/data names per module and version, splat format. `symbols/us/` is the hand-maintained table (source of truth for naming and the `matched` marks); `symbols/jp/` is generated from it by `tools/region_gen.py` and carries the JP BOOT data (`BOOT.names.tsv`, `BOOT.files.tsv`, `gmodule_names.tsv`, `rename_exclude.txt`). In `symbols/<v>/<gmodule>.txt`, only edit above the `// --- generated imports below` marker. |
| `src/<module>/` | Rebuilt C. In the BOOT, the original tree (`src/BOOT/common/ehsys/ehfile.c`, `src/BOOT/src/main/ygsys.c`, `src/BOOT/cwfiles/...`); the SDK without debug information (libgu, newlib, libgcc, VFPU, ccc...) at the top of `src/BOOT/`. In the gmodules, one file per subsystem. A file's id is its path under `src/<m>/` without `.c` (`tools/srcfiles.py`). Each file covers a contiguous range of code (`@range`). |
| `include/version.h`, `include/region.h`, `tools/version.py` | Game versions: `VERSION_JP/US/EU`, per-version paths, compiler flags; constants that change per version (`VER`, `FXID`, ...). |
| `tools/region_map.py`, `tools/region_gen.py`, `tools/region_srcs.py`, `tools/jp_names.py`, `tools/jp_rename.py`, `tools/jp_diff.py`, `config/jp/ranges.json`, `config/jp/jp_edit.txt`, `config/jp/jp_todo.txt` | Derived versions: US → other version function map, `symbols/<v>` tables and `ranges.json` (which files compile as C there, marker addresses), original JP BOOT names, per-file differences. `region_loop.py` exists but must not run in the real checkout. |
| `tools/cmerge.py`, `tools/recut_book.py`, `tools/srcfiles.py` | Cutting our files into the original files: assembles a file from pieces (preambles without duplicates, `:nodata`), reassigns symbols/`ranges.json`/progress, lists a module's files with subfolders. |
| `exdocs/` | Working notes of this fork (JP, EU, names, feasibility), dated; they are not living documentation. |
| `include/` | `psp.h` (sce*), `libc.h` (MSL), one header per subsystem (`ehfile.h`). |
| `tools/splat_config.py`, `tools/splat_symbols.py`, `tools/fix_ld.py`, `tools/fix_asm.py` | Generating the splat config from the ELF, strict-format symbols, linker script and asm fixes (see `docs/build.md`). |
| `tools/mwcc.sh`, `tools/mwcc_check.py`, `tools/check_file.py`, `tools/perm_decls.py`, `tools/compare_sections.py`, `tools/diff_words.py` | The original compiler via wibo and matching verification per function, per file, per section. |
| `docs/matching.md`, `tools/asm_queue.py`, `tools/asm_try.sh`, `tools/perm_stmts.py`, `docs/matching_queue.tsv`, `docs/matching_skip.tsv` | The matching stage for the functions in `@asm` (the whole `.text` is already in C): per-session instructions, prioritized queue (high fuzzy and small function first), test of a single function with the output of the differing words, permutation of instruction order, list of non-correctable ones. **Start with `docs/matching.md`.** |
| `tools/list_funcs.py`, `tools/decomp_view.py`, `tools/func_asm.sh`, `tools/raw_asm.sh`, `tools/func_diff.sh`, `tools/sym_update.py`, `tools/perm_locals.py` | Decompilation flow (all with `MODULE=<m>`): functions without C and largest stretches (`--gaps`), Ghidra pseudocode with names, asm of a function, disassembly of the original ELF, side-by-side original/compiled diff, batch names in `symbols/`, permutation of a function's local declarations. `make MODULE=<m> verify` is the gate before the commit (config, split, check, link_map, check-all → `ALL MATCH`). |
| `README.md`, `CONTRIBUTING.md`, `LICENSE`, `docs/progress.md` | Entry point for contributors (in English), GPL-3.0 license, per-file progress. |
| `tools/setup_toolchain.sh`, `requirements.txt` | Downloads wibo, mwccpsp 219, objdiff-cli (`tools/ext/`) and pspdev (`~/opt/pspdev`) and creates the `.venv`. |
| `platform/` (to be created) | `psp/` and `pc/` implementing the same API. |
| `config/<v>/` | Splat configs per module and version, generated by `VERSION=<v> tools/splat_config.py` (regenerate when creating/changing markers). |

### Binary facts (do not reinvestigate)

- `BOOT.BIN` and `gmodule/*.prx`: relocatable PSP ELF (`e_type 0xffa0`), **no encryption**. `USRDIR/module/*.prx` are Sony libs with a `~SCE` header, encrypted: ignore them, the port replaces them.
- A single LOAD segment per module; relocations only of types R_MIPS_32, R_MIPS_26, HI16, LO16; section data starts at file offset `0x60`.
- `e_flags = 0x10a23001` (MIPS II, Allegrex, EABI32, noreorder). No module carries `.MIPS.abiflags`; the converter adds it.
- gmodules have no `module_start` (entry 0 is correct): they export `module_info` (NID `0xF01D73A7`) and a named library with the module's functions.
- Sizes: BOOT `.text` 437 KB, `.data` 516 KB; `libduel_eng.prx` 1.5 MB; `libduel_draw.prx` 644 KB; gmodule total ≈ 4.1 MB.
- Compiler: Metrowerks `MW MIPS C Compiler (2.4.1.01)` in all modules and in the three versions. JP and US: `-O4,p`. EU: BOOT, `libduel_eng`, `libduel_draw` (and part of `libdeck_swap`) with `-O4,s` (`exdocs/eu-map.md`).
- The JP BOOT is the only binary with `.symtab` (2,184 named functions) and `.debug`/`.line` (85 source files in `D:\psp_yugi_JP\`, in link order): the source of the names and the file tree. The gmodules have none of that.
- The adhoc product ID (`net_product`) is `"ULJM05151"` in the US as well.

### REA working pattern

```
open_binary(build/<v>/elf/X.elf, ghidra)
  → binary_overview                 inventory (segments, function count, strings)
  → search_strings / xrefs          find entry points by string ("fatal error", disc0:/ paths)
  → analyze_function / batch_decompile   pseudocode + calls + references
  → annotate_native_function        name in the session (ephemeral!)
  → note in symbols/us/X.txt and docs/  real persistence
  → verify_reconstruction           compare rebuilt C with the original (phase 4)
close_binary
```

Rules:
- Every claim in `docs/` about game behavior cites the REA Evidence ID or the address + instruction. Pseudocode is not proof of VFPU semantics: ghidra-allegrex does not fully model VFPU prefixes; in vector code, read the assembly.
- Always distinguish *observed* (in the binary), *inferred* and *unknown*. Open questions go to `docs/unknowns.md`.

### Key Technical Decisions

- **Functional decompilation first, matching where it matters:** the goal is the port; matching is verification. Discarded alternative: 100% matching before porting (TF5 has 15 functions left after much work).
- **Convert PRX into static ELF instead of teaching the tools about relocation:** the PSP kernel does exactly that on load; a 100-line script unlocks REA, Ghidra and splat at once. Base `0x08804000` is the default load address of user modules.
- **Compare builds against `build/<v>/elf/*.elf`, not against the PRX:** after relocation the `.text` bytes change; the matching target is the relocated ELF.
- **JP is the base, the localizations are deltas:** JP is the original; `VERSION_JP < VERSION_US < VERSION_EU` in release order, `#if VERSION >= VERSION_US` for what the localized versions changed. Discarded alternative: US as the base with `#ifdef REGION_JP` (the upstream's form until 2026-11-30).
- **Follow the original structure where it is known:** JP `.symtab` names and JP `.debug` files in the BOOT, even when that requires unifying types that our files declared differently. Each step keeps both versions byte for byte (gate on both before each commit).
- **Fork, not upstream:** the reorganization (names, tree, VERSION) diverges from the upstream; fixes from there come in by hand.
- **Symbols in the repo, not in Ghidra:** REA/Ghidra sessions are ephemeral. `symbols/*.txt` is what survives and what splat consumes.
- **Dual platform layer (psp + pc):** keeping the PSP build running on PPSSPP is the only faithful regression test of the rebuilt logic.
- **Nothing from the game in the repository:** ISO, extraction and generated binaries are gitignored. The user provides their own copy.

### External Integrations

None at runtime. External tools: REA (local MCP), Ghidra (headless, triggered by REA), decomp.me (manual, browser).

---

## Conventions for agents

- Language: **everything in the repository is English (en-US)**: code, comments, commit messages, documentation, tool output and messages, symbol-table notes, TSV reasons, scratch notes in `exdocs/`, and this file. Never write Portuguese, even if the user chats in Portuguese or a nearby file still has some: translate that part when you touch it. Replies in chat follow the user's language, but anything saved to the repo is English.
- When closing a `src/` file, add its line to `docs/progress.md` (range, matching, asm, contents) and run `make VERSION=us MODULE=<m> verify` and the gate of both versions (`make VERSION=us check-all`, `make VERSION=jp check-all`) before the commit.
- Differences between versions go in as deltas on top of the JP code (`#if VERSION ...`, `VER(jp, us)`); never `REGION_JP`. A change to a file with an entry in `config/jp/jp_edit.txt` requires the JP check of that file (`VERSION=jp tools/check_file.py`).
- Before decompiling a function, check whether it already exists in `symbols/` or `src/`. Before writing a parser, check whether the TF5 repository already has an equivalent.
- Python tools use only the stdlib (exception: `pycdlib`). No frameworks.
- Each new tool in `tools/` ships with a minimal executable sanity check.
- Small commits per phase/deliverable. Never commit `build/`, `extracted/` or `*.iso`.
- When closing a phase or changing a decision on this list, update this file (phase table and decisions section).
