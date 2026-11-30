# JP build: raising C reuse from the US sources (handoff)

Date: 2026-11-30. Labels: **observed** = measured, **inferred** = reasoning, **unknown** = not checked.

## State (observed)

- `make REGION=jp check-all` -> MATCH on 23/23 modules; `make check-all` (US) -> 23/23.
- 506 of 783 `src/` files are compiled as C in the JP build; the other 277 are asm from the JP disassembly.
- Generators: `tools/region_map.py` (function map) -> `tools/region_gen.py` (symbols/jp, config/jp/ranges.json) ->
  `tools/link_map.py` (imports) -> `tools/splat_config.py` with `REGION=jp` (config/jp/*.yaml).
  Run them under WSL (Debian, glibc 2.41): the pspdev binaries need glibc >= 2.38. Scripts used: `build/_gen.sh`, `build/_all.sh`
  (rsync to `~/work/tf`, then `check-all` for both regions). Building on `/mnt/w` fails (32-bit gcc cannot stat it).
- Rule: a file is C-reusable only if (1) every function it compiles is `identical` after masking relocated words,
  (2) its jal / lui+addiu operands still name the same function/data in JP (`call_mismatch`), (3) its `@data/@rodata/@bss`
  blocks map to same-size JP blocks with equal masked bytes, (4) no own `.bss` in the US object, (5) no companion `_gcc`
  file failing, (6) not in `config/jp/force_asm.txt`.

## Why the 277 files stay asm (observed, `config/jp/ranges.json` field `why`)

| Count | Reason |
|---:|---|
| 55 | `reaches 0xADDR (offset N into a symbol) at another offset in JP` (data reference differs) |
| 64 | `@data` / `@rodata` range not mappable (no anchor at one end) |
| 78 | a compiled function is `close/small/medium/large` (real JP edits needed) |
| 18 | a call goes to another function in JP |
| 9 | data bytes differ; 9 own `.bss`; 11 companion/parent |

## Findings

1. **The offset check cannot be loosened by symbol size alone.** Limiting it to targets inside the symbol's `size:`
   recovered 15 files (521/783) but broke `libselect_card`, `libdeck_tutorial` and BOOT: the masked comparison hides the
   addend in LO16, so a struct whose layout changed (`sc`, `dt_menu`) looks identical, and unsized/undersized symbols
   hide it. Keep the strict check until something replaces it (see plan).
2. **Failures only show at link/compare time.** `check` reports differing words; the link reports undefined names.
3. `libdeck_tutorial/dt_eres` is forced to asm (`config/jp/force_asm.txt`): rebuilt data references land 0x90 above the
   original at `dt_files_poll` (orig `lw ... 3b7c`, rebuilt `3c0c`). Cause unknown; worth root-causing, it is probably the
   same unsized-symbol effect.
4. `.bss` of C files with statics shifts when earlier files become asm; `obj_bss` (US object `.bss` size) disqualifies
   them. A better fix is `@bss` markers per file (position is derivable: US bss start + cumulative sizes, mapped by anchors).

## Plan (suggested order)

1. **Build-driven qualification loop** (replaces guessing): generate with the relaxed offset check, build each JP module,
   take the differing `.text` words from `tools/diff_words.py`, map each JP address to the C file that owns it
   (from `config/jp/*.yaml` segment offsets), add that file to an auto list (e.g. `config/jp/auto_asm.txt`), rebuild,
   repeat until MATCH. Link errors (undefined/multiple) need a second rule: parse the `psp-ld` message for the object
   name (`build/jp/src/<m>/<f>.c.o`) and disqualify that file. Expected gain: the 55 offset-check files, minus the true
   struct changes.
2. **Better data anchors** for the 64 unmappable ranges: add anchors from `R_MIPS_32` words in `.data` (pointers to
   already-mapped addresses) and from string/table starts; for a range endpoint with no anchor, accept `start+size`
   from the mapped start when the neighbouring objects' sizes are equal.
3. **`@bss` for files with statics**: compute from US objects, map via anchors, emit `@bss` markers in the JP table.
4. Only then edit C for the ~96 files with real JP differences (functions `small/medium/large`, changed calls).

## JP names (decision pending)

`symbols/jp/*.txt` keeps US names at JP addresses so the shared C links. The JP BOOT `.symtab` (about 2,184 functions,
1,109 objects, 85 source paths under `D:\psp_yugi_JP\`) is authoritative for BOOT names; gmodule names can only be carried
over by address/NID. Importing them means renaming in `src/` for both regions; do it after the reuse work above, in one
pass, with `make verify` for both regions.

## Reproduce

```sh
# under WSL (Debian), from the repo; ELFs for both regions in build/elf and build/jp/elf
python3 tools/region_map.py --us build/us/extracted --jp build/jp/extracted --out build/region/jp
python3 tools/region_gen.py --objs ~/work/tf/build/src --us build/us/extracted --jp build/jp/extracted
python3 tools/link_map.py build/jp/elf symbols/jp tools/psp_nids.txt
for m in $(ls symbols/jp | sed 's/.txt//'); do REGION=jp python3 tools/splat_config.py $m > config/jp/$m.yaml; done
make REGION=jp check-all
```

## Update 2026-11-30: build-driven loop, data anchors, `@bss` (observed)

- **552 of 783** files reused (was 506). `make check-all` and `make REGION=jp check-all` -> 23/23 each.
- `tools/region_loop.py`: generate -> build each JP module -> blame -> `config/jp/auto_asm.txt` -> repeat until MATCH.
  Blame order: psp-ld undefined/multiple definition (object `build/jp/src/<m>/<f>.c.o`); a *layout shift* (a symbol
  of `symbols/jp` placed elsewhere in the rebuilt ELF: only the object before the first moved symbol is blamed, otherwise
  one wrong-sized object blames every later file); else the owner of each differing word (JP segment in `config/jp/<m>.yaml`).
  `region_gen.py --offset-check off` is the loop default (strict/sized kept): the byte compare is the judge.
- Anchors: R_MIPS_32 pointer anchors (inverse: unique pointer to a mapped target; forward: mapped pointer word),
  start+size for one-sided blocks and `@asm/@gcc` holes, unique masked-content search for blocks/sized symbols without
  any anchor, interpolation across one object that moved between `.data` and `.bss`. Unmappable ranges 64 -> 6
  (all 6 also have real code differences); "size changed" is now reported as such (it used to say "not mappable").
- `.bss`: every mwcc object with a `.bss` already had `// @bss`; the 4 without are GCC objects whose `.bss` never enters
  the link (`tools/fix_ld.py`). The "own .bss" rule and `--objs` are gone.
- `dt_eres` root cause: `DtState dts` is laid out differently in JP (0x10 removed before +0x100, 0x90 before `.cip`
  at +0x3BC); the same family: `DsState ds` and `ScState sc` 0x80 shorter. Not an unsized-symbol bug in the tools:
  the old offset check measured from the nearest symbol (`dt_menu` alias, mapped right), the C addresses `dts+off`.
  Now caught by the loop; `force_asm.txt` is empty. Needs JP struct variants (step 4).
- Fixed in shared src: `ds_res.c` `@data` started 4 bytes early (0x08819CFC, inside `ds_parts`' rodata): invisible in US.
- Not reusable without C edits: functions close/small/medium/large (~115), calls to another function (30), data bytes
  differ / size changed (35), unmapped data symbols (22), struct layout (9 in auto_asm), plus parents/companions.

Reproduce (WSL Debian; the build tree is `~/work/tf`, synced from the repo):
```sh
# once: the raw BOOT.BIN/gmodule prx of both regions into ~/work/tf/build/rin/{us,jp}, the map into build/region/jp
bash build/_setup_work.sh
bash build/_loop.sh            # = cd ~/work/tf; python3 tools/region_loop.py --us build/rin/us --jp build/rin/jp; copy tables back
bash build/_check.sh           # clean check of both regions, parallel
bash build/_checkall.sh        # make check-all; make REGION=jp check-all
```
