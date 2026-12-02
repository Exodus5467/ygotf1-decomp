# EU (ULES-00600): first map against US

Date: 2026-12-01. Labels: **observed** = measured, **inferred** = reasoning, **unknown** = not checked.
Disc: `Yu-Gi-Oh! GX - Tag Force (Europe) (En,Fr,De,Es,It).iso`, extracted to `build/eu/extracted`, ELFs in `build/eu/elf`
(`tools/prx2elf.py`, 23 modules, the same module set and `USRDIR` layout as US/JP).

## Function map (observed)

`tools/region_map.py --us build/us/extracted --jp build/eu/extracted --out build/region/eu` (the `--jp` argument is just
"the other version"). Masked comparison: relocated words ignored.

| Module | funcs | identical | close | small | medium | large | missing | exact funcs | exact words |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| BOOT | 2195 | 1868 | 52 | 47 | 158 | 65 | 5 | 85.1% | 66.3% |
| libduel_eng | 3429 | 2500 | 19 | 121 | 480 | 257 | 52 | 72.9% | 50.6% |
| libduel_draw | 1609 | 1350 | 6 | 43 | 165 | 44 | 0 | 84.0% | 44.5% |
| libduel_mgr | 158 | 97 | 4 | 21 | 29 | 7 | 0 | 61.4% | 37.5% |
| libdeck_swap | 204 | 128 | 8 | 13 | 34 | 20 | 1 | 62.7% | 54.0% |
| libtitle | 434 | 328 | 46 | 35 | 25 | 0 | 0 | 75.6% | 62.5% |
| other 17 gmodules | | | | | | | | 85-100% | 84-100% |
| **total** | 11026 | 9132 | 198 | 312 | 926 | 399 | 58 | | |

For comparison, US -> JP: 10433 identical, 53 large, 11 missing. EU looks far from US, but most of the distance is the
compiler flag, not the code (next section).

## Compiler flags (observed)

Same `.comment` (`MW MIPS C Compiler (2.4.1.01)`) in all three versions. `duel_count_monsters` (`src/libduel_eng/field_count.c`,
EU 0x088E6354): `-O4,p` 11 words differ, **`-O4,s` 0** (also `-O3,s`). The EU loop recomputes `base + i*20` each iteration
(`sll`/`addu`) where US/JP increment a pointer: the `,s` (size) strategy described in `docs/build.md`.

Sample of up to 6 differing (small/medium/large) functions with US C per module, each tried with `-O4,p` and `-O4,s` against EU
(`build/_euflags.py`):

| Module | tested | match `-O4,p` | match `-O4,s` | neither |
|---|---:|---:|---:|---:|
| BOOT | 6 | 0 | 6 | 0 |
| libduel_eng | 6 | 0 | 4 | 2 |
| libduel_draw | 6 | 0 | 3 | 3 |
| libdeck_swap | 6 | 0 | 4 | 2 |
| libduel_mgr | 6 | 0 | 1 | 5 |
| libdeck, libdeck_tutorial, libselect_card, libshop, libtitle, libfield, libstory, ... | 1-6 each | 0 | 0 | all |

**Inferred:** BOOT, `libduel_eng`, `libduel_draw` and `libdeck_swap` were rebuilt with `-O4,s` for EU; the remaining
gmodules keep `-O4,p` (their identical functions are identical under the `,p` codegen) and differ by real code changes, mostly the
UI of a 5-language release (text placement, language tables). `libduel_mgr` is mixed (1 of 6 sampled functions matched with `,s`),
so it stays at `-O4,p` at the module level and will use per-file overrides where needed.

## Consequences for the build (inferred)

- Per-version, per-module (and optional per-file) optimization flags live in `config/<v>/flags.json`, read by `tools/version.py`
  `opt_flags(version, module, file_id)` and shared by the `Makefile` and `tools/`: `config/eu/flags.json` sets `-O4,s` for BOOT,
  `libduel_eng`, `libduel_draw`, and `libdeck_swap`, and leaves `libduel_mgr` (mixed) and the other 17 gmodules at `-O4,p`.
- The EU symbol table can be generated like JP's (`tools/region_gen.py` from `symbols/us`), but `region_map.py` will under-count
  identical functions for the `,s` modules: it compares code, and the same C gives different code. A better map for those
  modules compiles the US C with `-O4,s` first and compares that against EU.
- EU is downstream of US (shares the US edits against JP, e.g. `FXID`, struct sizes): **unknown** until checked function by
  function; the `#if VERSION >= VERSION_US` form assumes it.

## Reproduce

```sh
# WSL (wsl), from the repo
python3 tools/extract_iso.py "ISO/Yu-Gi-Oh! GX - Tag Force (Europe) (En,Fr,De,Es,It).iso" build/eu/extracted
python3 tools/prx2elf.py build/eu/extracted/PSP_GAME/SYSDIR/BOOT.BIN build/eu/elf/BOOT.elf   # and every gmodule/*.prx
python3 tools/region_map.py --us build/us/extracted --jp build/eu/extracted --out build/region/eu
VERSION=eu python3 tools/mwcc_check.py src/libduel_eng/field_count.c duel_count_monsters libduel_eng 0x088e6354
```

EU tables (all-asm baseline, 2026-12-01): `python3 tools/region_gen.py --us build/us/extracted --jp build/eu/extracted --map build/region/eu --out symbols/eu --ranges config/eu/ranges.json --asm-only`, then `VERSION=eu tools/splat_config.py <m> > config/eu/<m>.yaml` per module. `--asm-only` writes no C files into `ranges.json` and drops symbols whose fuzzy mapping lands on an address already taken (splat rejects duplicates). `make VERSION=eu check-all` is 23/23.

`// @rodata-eu 0xA-0xB` in a source header declares a `.rodata` block that only the EU object has (a jump table of an EU-only
`switch`), in EU addresses; `tools/splat_config.py` places it. Functions EU added that the map does not know are
`module name() 0xADDR` rows of `config/eu/eu_syms.txt`.
