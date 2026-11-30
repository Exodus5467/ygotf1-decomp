# JP port feasibility: matching the Japanese release against the US decomp

Date: 2026-11-29. English documentation lives in `exdocs/`; `docs/` is the original Portuguese US documentation.
Labels: **observed** = measured here, **inferred** = reasoning, **unknown** = not checked.

## 1. Verdict

**Feasible, and much cheaper than the original US effort.** The JP and US builds come from one source tree.
About 94.6% of US functions are byte-identical in JP once address operands are masked, and the JP BOOT
carries full symbols and debug info. The work is re-targeting existing US C, symbols and configs to JP,
then fixing about 600 changed functions and a minority of data blocks (gmodule `.data` is 95-100% identical; BOOT `.data` is 76%).

## 2. Inputs (observed)

- `ISO/Yu-Gi-Oh! Duel Monsters GX Tag Force (Japan).iso` (739,508,224 bytes), game ID `ULJM05151`.
- JP `SYSDIR/BOOT.BIN` is byte-identical to the Kimi report's `yugipsp_rel.prx` (SHA-256 `77ac2166...bf8ac3`).
- `ISO/yugipsp_dbg.prx` (added by the user 2026-11-29; 1,582,342 bytes, SHA-256 `34da33f2...645ae` = Kimi's file) is
  **not on the disc**. Observed: no `.symtab`/`.debug`/`.line`, but `.mwcats` (1,545 function boundaries);
  `.text` 618,064 bytes; 1,263 exports, of which 1,221 unique NIDs are exactly the JP release set
  (JP-only-vs-dbg: 0) plus 16 debug-only NIDs; 1,220 of those also exist in the US BOOT. Contains
  `ULJM05151`, `ULUS10136`, `SLPS10000`, `ygdebug.c`, and `libdebug_menu`/`libcutin_viewer` strings.
  Masked comparison with the JP release over 1,157 NID-paired functions: 377 are byte-identical (SDK, libc,
  VFPU and other code outside the project's own sources); the rest are unoptimized project code.
  **inferred:** same source tree built without optimization and with the debug menu. Useful as a semantic
  aid (assertions, source names), not a byte donor. Treat as JP-lineage; it does not change the verdict.
- JP ships 28 gmodules in `USRDIR/gmodule/`: the 22 the US disc has, plus 6 JP-only:
  `libcutin_viewer` (187 KB code), `libsdchr_viewer` (17 KB), `libdebug_menu` (14 KB), `libmovie_viewer`,
  `libsand_box`, `libtemp`. Both BOOTs reference the first five by name, so they are developer tools the
  US disc simply omits. They are out of scope for a game port.

## 3. What differs from US (observed)

Only the JP BOOT is unstripped: `.symtab` with 2,184 sized functions and 1,109 objects, `.debug`,
`.line`; 85 original source files under `D:\psp_yugi_JP\`, one contiguous run per file (this gives link
order). The 22 shared gmodules are stripped, like US.

`.text` words, US vs JP: BOOT 109,387 / 108,583; libduel_eng 259,816 / 259,855; libduel_draw 105,623 /
105,262; libfield 40,864 / 40,391; libtitle 35,555 / 35,294. Several modules are exactly equal in size
(libcardalbum, libconv_machine, libhtml_view, liblimitlist, librecipe_viewer).

## 4. Function-level comparison (observed)

Method: take each US function (boundaries from `symbols/*.txt`), mask relocated words (jal targets,
HI16/LO16, R_MIPS_32) using the PRX `.rel.text` table, align the whole module with `difflib`, count
differing words per function. All 23 US modules, 11,026 functions:

| Class | Functions | Share |
|---|---:|---:|
| Identical | 10,430 | 94.6% |
| 1-2 words differ | 199 | 1.8% |
| <=10% of words differ | 177 | 1.6% |
| 10-50% differ | 159 | 1.4% |
| >50% differ | 61 | 0.6% |

By module (identical / total): libcardalbum 68/68, libconv_machine 47/47, libduel_eng 3,415/3,429,
libstory 670/676, libduel_draw 1,559/1,609, BOOT 2,066/2,195, libfield 612/652, libtitle 296/434 (weakest,
57 functions with 1-2 word changes), libselect_card 171/207, libduel_mgr 131/158, libdeck 282/328,
libdeck_swap 170/204, libdeck_tutorial 254/293, liblabo 10/13.

Cross-check for BOOT: pairing by export NID (1,157 functions) gives 1,077 identical in the first
JP-size words, and 1,094 of 1,157 differ in 10% of words or less.

**inferred:** the "1-2 words" and "<=10%" classes (about 376 functions) are mostly constants, struct
offsets, region/language branches and inlined data addresses, i.e. small edits to existing C.
The 220 functions with larger diffs are the real rewrite work. **unknown:** the cause of each change.
The EU notes' "differences are just relinking" claim does not hold for JP: raw word counts there
included relocation noise, masked counts here are far lower.

## 5. Open risks

1. **`.data` layout (observed, low risk for gmodules).** Aligned word comparison with `.rel.data`
   pointers masked: 19 of 22 gmodules are 98-100% identical (libduel_eng 99.9%, libfield 99.3%,
   libtitle 98.2%, libduel_draw 97.2%). Weak spots: libselect_card 70.8% (`.data` 2,212 JP vs 3,120 US),
   libhtml_view 67.2% (168 vs 232 bytes), liblabo 89.8%, libduel_mgr 95.2%. BOOT is the real cost:
   76.0% equal (`.data` 456,152 JP vs 516,584 US, 60 KB smaller), consistent with embedded assets and
   tables differing. Per-file `// @data` blocks need edits where the data differs; a JP-only string
   table (Shift-JIS) is the likely cause in the small modules. **unknown:** which BOOT data blocks differ.
2. **Linker layout.** Function order and sizes shift, so `config/*.yaml`, `symbols/*.txt` and
   `build/elf` need JP variants and a `REGION=jp` switch (the EU notes propose the same).
3. **Region switch in source.** US `region_get` returns constant 1; `region_game_id` already selects among
   `ULJM05151`/`ULUS10136`/`SLPS10000`, which suggests `#if`-style selection exists in the original.
   Where US code compiled out the JP branch, the C must be reconstructed from JP bytes.
4. **Corrections to the Kimi report:** relocation types 4/5/6 are R_MIPS_26/HI16/LO16, not
   HI16/LO16/GPREL16; there is no GP-relative relocation type in `.rel.text`.
5. **Assets:** JP card database, scripts and fonts need parser checks (EHP/CIP tools are region-agnostic
   in principle; **unknown**).

## 6. Recommended order

1. Add `REGION=jp`: extract JP ISO, convert with `tools/prx2elf.py`, generate `symbols/jp/`, `config/jp/`.
2. Auto-map US symbols to JP addresses (masked-instruction alignment, as in section 4); import JP BOOT
   names, source paths and local names. Expect about 95% of functions to carry over unchanged.
3. Make `make check-all` pass for JP with changed functions left as `@asm`; this gives a linking JP build early.
4. Fix `@data` blocks per file (risk 1): gmodules first (small), then BOOT's differing blocks.
5. Port the ~375 small-diff functions, then the ~220 large-diff ones, largest modules first
   (libtitle, BOOT, libfield, libdeck family).
6. PC port: run the existing `platform/pc` on JP assets; this needs only the C plus JP data, not matching.
7. JP-only viewer/debug modules last, if at all.

## 7. US to JP function map (observed, `tools/region_map.py`)

`python tools/region_map.py --us DIR --jp DIR` maps every US function in `symbols/*.txt` to its JP address:
exact masked-body match, order-checked with a longest-increasing-subsequence over unique hits, then
`difflib` alignment inside the gaps. `--selftest --us DIR` compares US with itself and must report 100%
identical (it does: 11,026/11,026). Output goes to `build/region/jp/<module>.tsv` and `files.tsv`.

| Class | Functions |
|---|---:|
| identical (same C should reproduce JP bytes) | 10,433 |
| close (1-2 words) | 195 |
| small (<=10%) | 176 |
| medium (<=50%) | 158 |
| large (>50%) | 53 |
| missing (no similar code found) | 11 |

- **No function moved out of order** (0 "moved"): JP keeps the US link order, so the per-file layout carries over.
- Per source file (754 entries incl. an `(asm/none)` bucket): 565 are fully identical, covering 460,819 of
  748,114 `.text` words (61.6%). Because every JP function body that is identical is spread over many
  partly changed files, the function count (94%) is the better progress number than the file count.
- Largest changed files: `libduel_eng/act_cond2.c` (1 of 429 changed), `ai_08820618.c` (1 of 40),
  `effects_088A8B94.c` (1 of 84), `libduel_mgr/dmgr_result.c` (3 of 40), `BOOT/font.c` (49 of 68 changed,
  the biggest real JP-specific file: fonts and text), `BOOT/cardlist.c` (3 of 58).
- The 11 "missing" functions (likely JP-only rewrites or removed in JP): `sceGuSwapBuffers`,
  `gu_set_display_hooks`, `vfpu_memmove`, `msd_run_autoload`, `net_finish`, `hl_allowed`, `opt_text_left`,
  `fld_bgm_volume`, `tcfg_label`, `tfd_entry_update`, `tfd_entry_draw`.
- Limits: this finds code, not proof of a link match. Identical bodies still depend on `.data` and symbol
  layout (section 5) and on JP having no extra functions absent from the US list. JP-only functions
  (JP BOOT has 2,184 named vs 2,195 US entries incl. aliases) are not yet enumerated.

## 8. Reproducing

```
python tools/region_map.py --selftest --us <dir with US boot.bin + lib*.prx>
python tools/region_map.py --us <US dir> --jp <JP dir> --out build/region/jp
```

Inputs are the raw `BOOT.BIN` and `gmodule/*.prx` extracted from each ISO (not the `prx2elf` output).
