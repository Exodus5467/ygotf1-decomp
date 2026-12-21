# `tools/region_loop.py` / `build/_loop.sh` regrind the JP data: do not run it on the committed state

Written on 2026-12-01 for whoever investigates (Opus). **Do not run the loop on a working tree that matters.**

## What happened (observed)

- Committed state `361b11bf`: 668/783 files in C on JP, `make check-all` and `make REGION=jp check-all` -> 23/23.
- After fixing `dt_draw_help` (`src/libdeck_tutorial/dt_parts.c`, JP help box 0xBC, same as `shop_ui_draw_help`),
  `bash build/_loop.sh` finished with `all modules MATCH` and **`reused 457 / 783`**.
- The loop copies `config/jp/` and `symbols/jp/` from the working tree (`~/work/tf`) back into the repo (`_loop.sh`, final lines):
  ~30 files (`config/jp/*.yaml`, `ranges.json`, `symbols/jp/*.txt`) were overwritten with the regenerated result.
- Syncing `config/` and `symbols/` to `~/work/tf` **before** the loop changed nothing: 457 again. So it is not a stale table
  in the working tree; the loop throws away something that the committed 668 depends on.
- "MATCH" from the loop only means that the rebuilt binary matches. It is the `reused` counter that dropped: files were thrown into
  `config/jp/auto_asm.txt` (the round 1 list included `sc_lists`, `sc_move`, `ds_lists`, `ds_mode`, `ds_move`: `orig 0e2033d0
  rebuilt 0e2033d1`, i.e. a `jal` whose target is 1 word further, an effect of an earlier function's size).

## Hypotheses (inferred, not verified)

1. The 668 depends on `#ifdef REGION_JP` edits + `config/jp/jp_edit.txt`/`jp_todo.txt` and on `jpaddr:` names in `symbols/jp`
   (commit `361b11bf`: "JP data address by jpaddr: in symbols"). `region_loop.py` regenerates `symbols/jp` and `ranges.json`
   without honoring those fields, so the data anchors/ranges come out different and files become asm.
2. The loop starts from an empty `auto_asm.txt` and rebuilds the whole list; it became non-monotonic (round 2 rebuilt 6 modules).
3. The `jal`s shifted by 1 word suggest that `region_map` placed a function symbol slightly off, not a difference in the C.

## How to recover the good state

- `git stash list`: `loop-clobber+dt_parts fix backup` and `loop run 2 backup` hold exactly the regenerated files (457/783),
  in case someone wants to compare them with the commit (`git diff HEAD stash@{N} -- symbols/jp config/jp`).
- To measure, use `bash build/_check.sh` (clean gate: it does not write back into the repo). Expected: `US 23/23  JP 23/23`.
- If you need the `reused` counter, run the loop on a **copy** of the repo (`rsync` to another directory), never in the working
  checkout, and compare `ranges.json` with the one from the commit.

## What to investigate

1. Diff of `ranges.json` and `symbols/jp/*.txt` between `HEAD` and `stash@{1}`: which fields (`jpaddr:`, `usrc:`, `jp:small`) the loop lost.
2. Whether `region_loop.py` should preserve `jp_edit.txt`/`jp_todo.txt`/`jpaddr:` or whether the regeneration has to run `region_map.py` with
   the same options as commit `361b11bf`.
3. Make the loop non-destructive: write into `build/` and only copy back with an explicit flag.

## Rules in the meantime

- Good state = committed. Before any commit that touches `config/jp` or `symbols/jp`, `bash build/_check.sh` -> 23/23 + 23/23.
- JP C changes (e.g. `dt_parts`): edit the `.c`, remove the line from `config/jp/auto_asm.txt` and check with
  `REGION=jp python3 tools/check_file.py <m> src/<m>/<f>.c` in `~/work/tf`; do not use the loop.
