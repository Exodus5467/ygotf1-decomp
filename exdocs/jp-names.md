# JP names: what the JP BOOT symbol table says about our names

Date: 2026-11-30. Tool: `tools/jp_names.py` (`--selftest`, `--check`). Inputs: raw JP `BOOT.BIN` (`.symtab`, `.debug`, `.line`)
and `symbols/jp/BOOT.txt`. Nothing in `symbols/jp/*.txt`, `src/` or `include/` was changed. Labels: **observed**/**inferred**.

## Outputs

- `symbols/jp/BOOT.names.tsv`: `us_name jp_name jp_addr kind source_file jp_size us_size flags us_aliases jp_aliases`.
  Flags: `same`, `renamed`, `renamed_nearly` (equal after dropping case/underscores), `us_auto` (US entry is a placeholder
  like `func_xxxxxxxx`), `multi_us`, `static`, `jp_name_invalid` (`@750`, `$LC0`, `dither.0`, `tbl$867`), `jp_name_dup`
  (same JP name on several symbols, i.e. file statics), `jp_only`, `us_near(+N)` (US symbol N bytes off a JP function),
  `us_only` (+`inside_jp(name)` or `jp_gap`), `size_overlap`/`size_gap`/`size_mismatch`, `src_inferred`.
- `symbols/jp/BOOT.files.tsv`: the 85 source files in link order (first/last address, function count).
- `symbols/jp/gmodule_names.tsv`: one row per NID imported from `libehsys`, with the JP BOOT name (proposal only).

## Address mapping (observed, validated by hit rates against BOOT.txt)

value + 0x08804000 for `.text`; `.data` objects: 0x08804000 + 0x6DE48 + value; `.bss` objects: 0x08804000 + 0xDD420 + value;
import stubs (`.sceStub.text`): 0x08804000 + 0x6A09C + value. Data hits against BOOT.txt: 180/541 (`.data`), 193/206 (`.bss`).
Function source files come from the path string in `.debug_<f>` paired with the `.line_<f>` header address (1,453 functions,
85 files, one contiguous run each). Names are NID-consistent: `sha1(name)[0:4]` of the JP exports hits the NIDs in `.sceResident`.

## Numbers (observed)

| | JP symbols | paired at the same JP address | JP-only | same name | different name |
|---|---:|---:|---:|---:|---:|
| functions | 2,184 | 2,181 | 3 | 200 | 1,974 (24 of them only case/underscore) |
| objects (`.data`/`.bss`) | 747 | 373 | 368 | 15 | 349 |
| import stubs | 274 | 273 | 1 | 267 | 6 |

- Different-name functions are not conflicts of facts: the US names were chosen by us, the JP names are the originals
  (`gu_draw_sprite` -> `sceGuDrawSprite`, `_times` -> `clock`, `rand_next` -> `rand`). 1,974 functions, 247 objects and 6 imports
  can be renamed mechanically (valid C identifier, unique). 2,328 of those US names occur in src/include/platform (37,886 tokens).
- Objects: 376 of 747 JP objects have names that are not C identifiers (311 `@NNN` literal labels, 65 like `dither.0`/`tbl$867`);
  102 US-named objects sit on such a symbol and keep their US name. 89 JP object names repeat (file statics, e.g. `mbid`); 639 objects are local.
  274 invalid + 100 valid JP objects have no US name at all (new names to add).
- JP-only functions (3, no US entry at the address): `sceGuDrawBuffer2`, `sceGuCopyImage`, `sceGuDebugPrint`. Five more JP gu functions
  (`sceGuDispBuffer2`, `sceGuDrawBuffer`, `sceGuSwapBuffers`, `sceGupLight`, `sceGuDebugFlush`) pair with US entries 4-16 bytes off (`us_near`).
  9 US functions have no JP symbol: `sceGuCopyImage`/`sceGuDebugPrint` (US start differs, JP symbol 80/56 bytes away) and `wave_*`/`vag_decode_block`
  (inside an unsized JP gap: the SDK sound library has no symtab entries). 82 US data entries are struct members/array elements inside a bigger
  JP object (`inside_jp`).
- Size flags (9 functions): US symbol boundaries differ from JP, e.g. `gu_draw_sprite` (US 12 bytes vs JP 92), `gu_update_stall`,
  `sceGuSendList`; `exit`/`memcpy`/`memmove`/`__malloc_unlock` have 16-24 bytes of gap. 36 objects have a different size.
- Placeholders replaced: `func_08818E64`/`func_08818E6C` are `_init`/`_fini` (`cwfiles/mw_psp_support.c`); 11 US data placeholders.
- Contradictions worth a look (low name similarity, `renamed` list sorted by similarity): `_times` = `clock`; `ehf_*` data = literal pools
  (`@1072`, ...), not named tables; `libm_*`/`msl_*` wrappers that are plain `atanf`/`sinf`; `memcmp2` = `memcmp`.
- gmodules: 27,742 libehsys import lines, 1,235 distinct NIDs: 149 same, 1,064 rename, 6 us_auto, 16 not in the JP symtab (unnamed exports:
  keep `libehsys_<NID>`). Gmodule-to-gmodule imports are not covered (no JP names for those).

## Proposed rename plan (not applied; needs a decision)

1. **Keep the build green by never renaming in only one place.** US names live in `symbols/*.txt`, `symbols/jp/*.txt` (generated
   from the US names by `tools/region_gen.py`), `src/`, `include/`, `platform/`, `config/auto_asm.txt`/`force_asm.txt`, `docs/matching_*.tsv`.
   Renaming only `symbols/jp` would make the JP C define `us_name` while asm and symbols say `jp_name`.
2. **One mechanical pass, after the `src/` editing session has merged** (word-boundary replace driven by `BOOT.names.tsv`, plus the NID table
   for gmodules): apply to all of the places above at once, US and JP alike (US names map 1:1 to JP names, so the US build renames the same way).
   Keep `us:<old>` as an attribute in the symbol lines, so history stays greppable.
3. **Skip or resolve first**: `jp_name_invalid` (keep the US name, add `jp:@750`), `jp_name_dup` statics (prefix with the file stem,
   `ygsys__mbid`), JP names that already exist elsewhere as another identifier (305 names appear in src/include/platform, 8 are the US name of a
   different entry, e.g. `rand`, `sinf`, `memcmp`, `clock`/`_times`). The apply tool must print these collisions and refuse to run until they are mapped.
4. **Gate**: `make MODULE=BOOT verify`, `make REGION=jp check-all`, `make check-all` all `ALL MATCH`; renaming changes no bytes.
   Run it on a quiet tree and commit it alone, so it can be reverted wholesale.
5. Fallback that needs no decision: add the JP name only as an attribute (`jp:<name>`) in `symbols/jp/BOOT.txt` and rename later.
