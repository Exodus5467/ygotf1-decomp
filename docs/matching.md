# Matching of the functions in `@asm` — working instructions

> English translation of [original/matching.md](original/matching.md) (pt-BR). The Portuguese file is the reference; if they differ, it wins.

Since 2026-10-30 all the `.text` of all modules is in C. What remains for fidelity are the functions
kept as `// @asm A-B`, with the equivalent C under `#ifdef NON_MATCHING`. This file is the starting point
of each session of this stage: read only it (and the stretch of `docs/build.md` that it indicates), not the whole repository.

State on 2026-11-18, after round 43 (6 Opus agents): the cc1 hook empties the post-increment queue before the assignment of `expand_increment` (`_dtoa_r` with newlib 1.12.0's dtoa.c without change), repeated tails per branch for the crossjump (`sceGupSetStatus`, `sceGuDebugPrint`), `$9` in the clobber of the asm (`sceVfpuMemcpy`). ByteMatch: 99.0% of the code, 99.8% fuzzy, 10999/11036 functions (BOOT 97.7%/98.4%); 17 with C that does not match. Skip list with 24 entries, all register allocation/regrename or scheduling (the mechanism of each family is in `docs/build.md` "GCC track" and in the round sections). **Empty queue**: every
remaining `@asm` is in `docs/matching_skip.tsv` with the reason (every function has
C that compiles), apart from the SDK of BOOT (including files with a single `@asm` covering
the whole `@range`), those in `docs/matching_skip.tsv` and those marked `matched` in `symbols/`.
Task 0 (drafts that did not compile) is complete. **libfield no longer has any function without C** (76.2% code, 98.4% fuzzy).

**Watch out when promoting a dense `switch`:** the jump table starts coming out of the object's `.rodata` and the original
stays in the data asm, which shifts the whole module (`check_file` does not see it; only the `make check` of the module does). Declare
`// @rodata A-B` with the address of the table (the `lui/addiu` before the `jr`), as in `dd_event_cmd.c` (`dd_ev_04`).

**All `.text` with C (2026-11-04):** of the 18 lines with 0% fuzzy in the queue, only 5 had no C (`duel_088C4864`,
`duel_088C5510`, `duel_act_0887E140`, `shop_glow_super`, `shop_glow_ultra`); now all have it, and `duel_088C5510`,
`duel_act_0887E140` and the three `*_save_panes`/`ds_set_panes` match. The other 13 have C and objdiff just does not give
them fuzzy (the report omits the field when the similarity is low, ~25% of words different): they are ordinary matching.

## Session protocol (small token window)

1. **Choose a batch** of 3 to 8 functions, preferably from the same `.c` file (one build and one commit):
   `python3 tools/asm_queue.py --next 15` (or `--next 15 libstory` for one module). The queue is sorted from the
   easiest (high fuzzy, small function) to the hardest.
2. **For each function**, follow the loop below. Limit: **4 real rewrites** per function. If it does not match, move on to the
   next one; if the cause is one of the "Non-correctable" ones, add it to `docs/matching_skip.tsv`.
3. **Close the batch**: gate, commit, and stop. Do not start another batch in a session that is already long: a new session is better.

Context economy (matters more than anything):
- Never `cat` a whole `.c` or `.s`. Find the function with `grep -n "^nome\|@asm 0xADDR" src/<m>/<f>.c` and read
  only that stretch (`Read` with offset/limit).
- Use `tools/asm_try.sh` (only the differing words) instead of the full `mwcc_check.py` or `func_diff.sh`.
  `func_diff.sh` only with a line limit, and only when you need to see the context of a difference.
- `make VERSION=us MODULE=<m> verify` is expensive (it runs the check-all of 23 modules): **once per batch**, at the end, filtered by
  `grep "ALL MATCH\|BAD\|check-all"`. During the loop, use only `asm_try.sh`.
- Do not run `objdiff_gen.py`/`bytematch.py` after each batch (minutes and large output): once a day or at the end of a
  module, to regenerate the queue (`python3 tools/asm_queue.py`).
- Prefer the strongest model available. Measured on 2026-10-22: Opus made 29 functions match where Sonnet made 0
  (Sonnet adjusts details; what works is rewriting the shape of the C from the asm).

## Loop per function

```sh
M=libstory; F=st_chr_pick                       # module and function (from the queue)
MODULE=$M tools/asm_try.sh $F                   # differing words + "N differing words"
MODULE=$M tools/raw_asm.sh 0xLO 0xHI            # the original asm (the truth), when needed
```

1. Run `asm_try.sh`. It compiles the file with `-DNON_MATCHING` and compares the function with the original
   (relocated operands masked), without editing anything.
2. Read the difference and the stretch of the original asm that corresponds to it; classify it (table below) and rewrite the
   **shape** of the C under `NON_MATCHING`. Repeat step 1.
3. When it gives `0 differing words`, promote the function:
   - delete the line `// @asm 0xA-0xB` of the function and the `#ifdef NON_MATCHING` / `#endif` around its C;
   - if the C emits strings, local templates or jump tables, the file's `// @data`/`// @rodata` needs to cover
     that data (and a global defined only for the asm stops existing);
   - in `symbols/us/<m>.txt`, change the status of the line to `matched src/<m>/<f>.c`
     (`MODULE=<m> python3 tools/sym_update.py arquivo` with `0xADDR nome type:func matched src/<m>/<f>.c`);
   - `python3 tools/check_file.py <m> src/<m>/<f>.c` must give OK for the function;
   - remove the function from the queue: `sed -i "/\t$F\t/d" docs/matching_queue.tsv` (goes in the same commit).
   Before promoting: compile without `-DNON_MATCHING` as well (`asm_try.sh` does not see prototypes that exist only under
   `NON_MATCHING`), and keep the functions in address order in the file. A function whose jump table comes after
   those of a function still in asm in the same `.c` cannot be promoted even with 0 words.
   `asm_try.sh` and `check_file.py` mask the relocated operands: stores to fields of the same global in swapped
   order (`sw a0,%lo(g+0x0C)` against `%lo(g+0x08)`) give 0 words and only the `make check` complains (`fbm_setup`,
   2026-11-03). Run `make VERSION=us MODULE=<m> check` after promoting.
   Cheap logic check: compare the sequence of `jal` targets of the original with the `R_MIPS_26` relocations of
   the `-DNON_MATCHING` object (it found swapped calls and nonexistent functions in several drafts).
   Draft with `static` helpers that the original expands inline: compile a copy with `static inline` and `-inline all`
   to compare instruction by instruction (this is how the bugs of cards 0x18F1 and 0x1A0C in `battle_calc.c` appeared).
   Counting the original's constants against the draft's exposes a wrong field or global; also compare the float constants
   (`lui/ori`: found -400 for -800 and constants wrong by 1 bit) and `void` definitions whose return the callers use.
   `check_file` masks relocations: after promoting, only `make check` sees two globals loaded in swapped order. Pending for the port: in code that already
   matches there are local prototypes with a number of arguments different from the definition (`dd_mode_de48`, `dd_lp_load`,
   `func_08820E58`, `dd_field_camera0`, `dd_fx_start`/`dd_fx_stop`/`dd_fx3_*`, `dd_mon_on_*`, `duel_slot_ef098`,
   `duel_field_card_deb2c`, `duel_place_monster` with `pos` int in the caller and `unsigned short` in the definition, `dl_tex_offset` with
   `(list, u, v)` in the gmodules and `(u, v, list)` in BOOT, `dk_list_find` redeclared in a block with u16 in `dk_deck_load`,
   `*_list_filter` declared `void` in dt_fmenu/dt_sort/dk_sortmenu, `func_08820E58`/`dd_fx_start`/`dd_fx_stop` with
   extra arguments in the callers, `dd_popup_now` which should return `DdTask *`): the PSP tolerates it, the PC does not; check each one against the asm before the port.
4. If it does not match after 4 rewrites: update the comment of the `NON_MATCHING` (pt-BR, what still differs, how many
   words) and move on. This saves the next session.

Permuters (when the shape is already right and only registers or stack positions differ):
- `MODULE=<m> python3 tools/perm_stmts.py src/<m>/<f>.c <func> LINHA N`: tries all orders of N consecutive lines
  (up to 6) and leaves in the file the first one that matches. It is the first to try: the **order of the instructions**
  decides registers and stack positions more often than that of the declarations (`fmoney_number`, 2026-10-30: 24
  orders of the 4 assignments of a `case`, the 21st matched).
- `MODULE=<m> python3 tools/permute.py src/<m>/<f>.c <func> --minutes 25 -j 4` (round 39): random permuter of
  rewrites that preserve the semantics (see "Round 39 (rB)"); it does not edit the source, it writes `build/tmp/permute/<func>/`.
- `tools/perm_decls.py` (all orders of declarations in a single TU; `--alts` for body variants) and
  `MODULE=<m> python3 tools/perm_locals.py <f> <func> --apply` (slow: at most 5 declarations).

## Diagnosis: difference → what to change in the C

The full catalog is in `docs/build.md`, section "What mwccpsp does with the source" (read only the part that matches).
The most common cases at this stage:

| No original asm | C shape that reproduces it |
|---|---|
| `beq x,K → body; b else` on a single test | `switch (x) { case K: ...; break; default: ...; }` (not `if`) |
| tests of a `switch` | order of the tests = reverse of the order of the `case`s; bodies in source order; `case A: default:` leaves the dead `li` |
| `default` body that reloads the test constants (`li v1,3` instead of reusing the `a1` of the `beq`) | `case 0: default:` instead of only `default:` (`fld_bg_doors_update`) |
| long chain of `if` | it was a `switch`; the first test of each group becomes `beql` |
| `$s` swapped between two variables | order of the **instructions** (not of the declarations) decides; reuse an old variable for a new value; split a variable used in two branches |
| fields loaded out of the loop in swapped stack positions | order of the assignments at the first use (`perm_stmts.py`) |
| value computed before the call in the original | assign the temporary after the call, instead of initializing it in the declaration |
| global reloaded by `lui` vs base in `$s` | `T *const p = &g;` declared first; or first access through the global and the rest through `p` |
| base `lui`+`addiu` in a single `$s` only from a store; the earlier stores absolute | `T *p;` uninitialized and `(p = &g)->campo = v;` at the first store through the base (`fbm_cmd_open`, `fmsg_set_text`); `p = &g; p->campo = v;` on two lines does not work |
| `slti at` vs `slti v0` | `a > b`/`a <= b` give `$at`; `b < a`/`a >= b` give a temporary; `x < 0` → `bgez`, `x <= -1` → `slti at` |
| extra or missing `andi 0xFFFF`/`0xFF` | parameter type (`unsigned short`/`char`); `(int)` cast on a 1-bit bitfield; prototype absent in the original (`int f();`) |
| extra `seh` | `(short)(int)expr` |
| order of the `mtc1`/`a0` in a call | order of the parameters in the prototype (int before float, or the reverse) |
| `mul.s fd, var, const` (constant in the second operand) | mwcc always puts the literal constant in `fs`; with it in a local (`float k = 38.0f; x * k`) it comes out in the original's order (`fld_hud_move_draw`); an integer `mult` with the result swapped is solved with the partial product in a local `int` |
| struct copy through the stack that mwcc propagates | block with `T tmp = {...}; x = *(T *)&tmp;` |
| local `Mat4`/array above the others on the stack | `__attribute__((aligned(16)))` **on the variable**, not on the typedef |
| loop with the test at the top and a back `b` | `for (;;) { if (!c) break; ... }` (the `while` is rotated) |
| zeroing bytes with `beqz p; li n; sb/addiu/bnez` | `if (p) do { *d++ = 0; } while (--n);` |
| field loaded after the index arithmetic | `(T *)((char *)base + i * sizeof(T))` |
| `sltu v0,zero,v0` right after `jal` | `int on = f() != 0; if (on)` |
| `case` ranges in a tree of `slti` | `case A ... B:` (mwcc accepts it) |
| dead blocks `li; b; nop` after a chain of `slti`/`beql` tests | it is a `switch` with ranges: the tests come out in the reverse order of the `case`s, the bodies stay as dead blocks in source order (`fld_chr_kind`, `fld_in_range`: `switch (x) { case 100 ... 449: return 1; } return 0;`) |
| dead `case` bodies that mwcc removes (`li a1,K; b; nop` after the `beql`s) | every `case` assigns a **local** (`int n = id; switch (id) { case A: n = X; break; … case B: n = id; break; }`), not the parameter; a `case` that only does `break` needs an explicit `n = id;` (`duel_088B52F0`); with values equal to the test constant, a `switch` instead of a chain of `if` (`op_deck_select`: order of the `case`s by search) |
| copying a table to the stack (`lb/lh` or `lwc1/swc1` loop) | `T loc = *(T *)tabela_global;` or an initialized local `short pos[4] = {...}` (the template stays in `@data`) |
| `sll/ext` rereading the value just written | chained assignment `m->a = m->b = 0;` |
| `ext x,16,16` / `srl` instead of `sra` | `(pos >> 16) & 0xFFFF` / `(unsigned int)u16 >> 1` |
| parameter passed on without `andi`, but masked in the index | `int` parameter (or K&R), index `[(unsigned short)p]` |
| base at `&campo - 4` (`addiu s,base,16`, fields at `+4`) | view struct starting at that field |
| `mflo; bgezl; addiu +1` after `div` | it is in the source: `q = a / b; if (q < 0) q++;` |
| locals declared inside the loop in the wrong stack positions | raise them to function scope, in stack order |
| `static` on the helper of the same file | mwcc keeps `$t`/`$a` registers alive across the `jal` (`move t0,a0` in the delay slot) |
| body of the `default` right after the tests | `default:` as the first label of the `switch` |
| `b L; nop` to a common `return K` | paths fall into the common `return` instead of having their own |
| global pointer loaded only after a call | assign `s = &g;` right before the use, not in the declaration |
| field reread after a comparison | `((volatile T *)p)->campo` |
| `MAX(x, f())` in a draft | the original calls `f()` only once: logic bug, not shape |
| one test that fails goes straight to the epilogue and the others do `beqz; nop` to a common return block | remove the inner `return K`s: all the failures fall into the final `return K` |
| `bnezl` to the body and `b` to the epilogue on the other path / `beqzl` straight to the epilogue | `if (!c) return x;` before the body / body inside `if (c) { ... }` |
| function table called by index | `T *t = tabela;` testing through the global and calling by `t[x].f()` |
| loop that is not rotated (`beqzl exit; ...; b top`) | `switch ((int)p) { case 0: goto out; }` as the exit test |
| twin functions between modules (dk_/ds_/dt_/sc_, tut_text_*/dt_text_*) | same size and asm equal except for addresses: port the shape that already matches, with prototypes and auxiliary types |
| `$s` of the request fields (p, arg, loc, w) swapped | order of the declarations and `int`×`unsigned`: exhaustive search over permutations (up to 6 declarations) solved most `duel_req_*` |
| `DuelCard`/`DuelActX` of 4 bytes zeroed on the stack (byte loop) | `{ int n = 4; unsigned char *d = (unsigned char *)&x; if (d) do { *d++ = 0; } while (--n); }`; `= {0}` does not reproduce it |
| field of a width different from the shared struct | local view struct with the bitfield at the width the original reads (`DuelListCard.placed` of 2 bits) |
| local bitfield written with `lhu/and/or/sh` (mwcc gives `lbu/sb`) | initializer with values `DdLoc l = { p, zone };` (section "Halfword bitfield" below) |
| if/else-if on `a->id` with tests in reverse order | it was a linear `switch` |
| global reread after a store to it (no forwarding) | declare it as an array `extern T g[]` and use `g[0]`, or `*(volatile T *)&g` |
| `n = 2; if (c) n = 4;` pulls the next command into the delay slot of a `bnel` | ternary `n = c ? 4 : 2;` |
| `li x,-1; addiu s,x,1` before a counted loop | `i = -1; while (++i < n)` |
| Fisher–Yates swap with `$s` rotated | the swap's own temporary (`k = z[i]; z[i] = z[j]; z[j] = k;`), not the loop's `t` |
| whole switch filling a struct (one stack slot per case) | `{ T t = {...}; *p = t; }` in each case |
| permuting commands quickly | `perm_decls.py --alts` with `{DECLS}` in place of the commands: 720 orders in a TU in seconds |
| call argument coming from a register with a comparison constant | the real argument **is** that constant (common logic bug in drafts) |
| linear `switch` (`li; beq(l)` chain): tests in the **reverse** order of the `case`s, bodies in source order | write the labels in the reverse order of the tests; targets 4 bytes apart are the same body (the `beql` copies the 1st instruction) |
| bitfields of an event reread from the stack after each call | the address escapes: pass `*(unsigned int *)&ev` (prototype with `unsigned int`) |
| same function called with a struct and with `0` as the 3rd argument | redeclare in block scope: `{ extern int f(unsigned int, unsigned short, unsigned int); ... }` (mwcc accepts it) |
| `blez; sw; move zero; sw` / `bgez; nop; move zero; negu` | `if (n > 0) n = 0;` with a local; `-(n < 0 ? 0 : n)` |
| `x * -K` in shifts against `mult` | shifts = signed multiplication: `(int)` on the `unsigned` field; `mult` = field really `unsigned` |
| `n = cond ? 1 : x` with the `1` coming from a previous comparison register | `n = cond == 0 ? x : 1` |
| call with fewer arguments than the definition (K&R prototype `f();`; list: `tools/argaudit.py`) | check in the original the register of the argument right before the `jal`: if it is loaded (often in the previous test: `li a0,1` of a `switch`, the global compared in `a2`), the argument exists (`dd_ev_61`, `YgSys_PerfectDetail_Main`, `duel_088A7C88`, `duel_ai_0881D0D8`); if not, the original also calls with fewer |
| one-parameter function whose callee receives `a1` without anyone loading it | the function has 2 parameters and passes the second on (`duel_088A3CB4(a, b)`) |
| `lhu x,OFF(base)` with the field offset outside the relocation | pointer to the element: `DsList *l = &d->list[tab]; return l->count;` |
| `v0` already holds the test constant, but the original jumps to its own `li v0,K` | group the `case`s with the same body (`case 1: case 3:`) |
| common `return` after the `if/else` becomes `li v0,1` in each branch | one `return 1;` in each branch |
| `lui` of a global in `.bss` **before** the last `sw $s/ra` of the prologue (only the prologue differs) | the global was **function-`static`** (only it uses it): `static int sorted;` inside the function and `// @bss A-B` in the header (see below); file `static`/global does not reproduce it |
| `b fim; move v0,zero` and then `beqz/bnez; nop` to the same `move v0,zero` (mwcc does `b??l` + copy in the 1st) | `default: break;` (or `goto` to the common `return`) instead of `default: return 0;`: the copy goes to the `b` |
| dead copy of the first command of the `else` after the `b` of the `then` | `else { if (...) {...} return r; } return r;` instead of `else if` |
| vertices with `lui K; sw` and `mtc1 K; neg.s` of the same value (dd_fx_*) | radius in a local: `float r = 75.0f; ... -r, r` (the literal `-75.0f` and the inline parameter are folded) |
| `lui/lw gEhMath_nRandIndex` repeated at each draw | macro that reassigns `r = &rand3_seeds[gEhMath_nRandIndex]` in each `DD_RAND` |
| `andi; sltu; xori; beq x,1` on the test of a bit | `if (!(p->flags & 1) != 1) { ... }` |
| counter and loop pointer with `$s` swapped | a counter of its own per loop (the inner loop's declared in the outer's block); two consecutive loops may share the same one |
| byte loop zeroing a local vector inside a loop without calls, not hoisted | `float p[3] = { x, 0.0f, z };` (the `do { *d++ = 0; }` idiom is hoisted) |
| order of the vectors on the stack | the function's locals from top to bottom in declaration order, block locals below them; `aligned(16)` sends the vector to the bottom (`dd_fx_twist`) |
| `mul.s` with the constant hoisted into `ft` (second operand) | constant in a local (`float du = 0.25f; x * du`) |
| `beqzl i; sw A` / `bnel i,n-1; sw B` / `sw A` | `if (i == 0 \|\| i == n - 1) A; else B;` |
| `base + 8` in a `$s` and fields from it | pointer to a sub-struct (`DdRingTex *q = &r->p`, `dd_fx_bolt`) |
| fields of a local array hoisted to the stack before an outer loop (`lh` of `spr[0].w` in the preheader), but in the draft computed inside the loop | another loop over the same array with an affine index (`spr[17 + i]`) is reduced to a pointer by mwcc and kills the hoisting in the whole function; the original indexes without reduction (`addiu; sll; addu sp` on each pass): `spr[(unsigned int)(17 + i)]`, neighbors such as `spr[(unsigned int)(17 + i) - 1]` (`tcfg_draw`) |
| `short` locals initialized at the top (`li s3,131` etc.) that are only read after a `switch` without `default` | initialize in the declaration (`short x = 131;`): the path without a `case` keeps the value alive and changes the register pressure (`tcfg_draw`) |
| operand order of a `mult` (`mult v1,t0` with the remainder of the division first) | the factor in its own local `int`: `{ int col = i % m->count; cx = x + col * m->item_w; }` (`*_draw_fmenu_values`) |
| bitfield decremented with `addiu x,255` | `f->page--;` (not `f->page = old - 1`) and the `old` u16 read after the first test (`*_fmenu_values`) |

## `static` in `.bss`: `// @bss 0xA-0xB`

Sign: the original loads the address (`lui`) of a `.bss` global before it finishes saving the registers in the prologue (`lui v0; sw ra; sw s0` against `sw ra; sw s0; lui v0`). Only a **function-`static`** variable produces this in mwcc; global, `extern` and file-`static` give the normal order. Check that
only that function uses the variable (`grep` in `src/` and `asm/`), declare the variable inside the function and put in
the header of the `.c` the `.bss` range of the object: `// @bss 0x08C5B3C0-0x08C5B438`. `splat_config.py` splits the
`.bss` around it (a `.bss` segment with the file's name) and the C object occupies that address.

Order of the objects in a `.c`'s `.bss` (mwcc): function-`static` and definitions with zero initializer
(`int x = 0;`, `T s = { 0 };`) come out at the point where they appear in the source; definitions without an initializer
(`int x;`, `static` or not) come out at the **end** of the object, in the **reverse** order of the source (`dd_scene_mode.c`:
four `= 0` at the top, the `static` of `dd_text`, and four attempts in reverse order). A file `static` used only by one function can become
`static` of that function to fall at the right position (`dd_movie_buf` in `dd_movie_preload`).


Caveats: the `@bss` range must cover exactly what the object defines (the rest stays `extern`, defined
by the `.bss` asm); a function in `@asm` cannot reference a symbol inside the range (the asm stops
defining it); all the functions with file `static` leave the asm together (the C under `NON_MATCHING` does not emit
the `static`, and the hole shifts the rest of the `.bss`); taking out of the asm a function with a dense `switch` requires the
`@rodata`/`@data` of the table (`dd_event_dispatch`: `@rodata 0x08870074-0x088700A8`). Done in
`dd_chr_models*.c` (36 bone searches), `dd_event.c`, `dd_chara06.c`, `dd_disc_hook.c`, `dd_scene_mode.c`,
`dd_mon_anim.c`, `f_sys.c` (`fld_sys_term`, 5 flags) and `movie.c` (`pad_read`, `pad_prev/pad_cur`).

### Zone before the player (`duel.players[p & 1].field[z]`)

Symptom: the original extracts the zone (`ext …,8,8` or `srl`) and/or computes `z * 20` (`sll; addu; sll`) before the
`andi p,1; mult p,4012`; ordinary C comes out with the player first. Observed (round 7): in pointer arithmetic mwcc
puts the base `&duel + p * 4012` first, and a player in a local defined earlier (or a bitfield that becomes an `ext` fused with
the `& 1`) also comes out first; the original had the zone first in one of two ways:

1. **Origin in an `unsigned short` (`src`, `loc`, `t`): integer sum with the zone on the left.** Macro `ZSLOT(p, z)` in
   `duel.h`: `((DuelPlayer *)(z * sizeof(DuelSlot) + (unsigned int)&duel.players[p & 1]))->field`, with `sz`/`sp` in
   `unsigned int` locals (`sz = src >> 8 & 0xFF; sp = src & 0xFF;`). Pointer arithmetic (`&…field[z]`,
   `(char *)… + z * 20`) is recanonicalized with the base first and does not work. With two uses of the same zone, `ZSLOT` in both
   gives the whole address in CSE (matches `duel_088C2BA0`); if the original recomputes base+player at the 2nd use, do not use it.
   Matched: `duel_slot_count_14c0`, `duel_effect_set`, `duel_08887618`, `duel_eff_fa288`, `duel_088C2BA0` (this one with
   `tz = (unsigned int)(v & 0xFFFF) >> 8 & 0xFF;` in a single assignment: two assignments to `tz` undo the effect).
2. **Player from a `DuelAct` bitfield (`a->player`, `a->src.player`): no local for the player at the address.**
   `duel.players[(unsigned int)a->src.player & 1].field[z]` at each use (the cast avoids an extra `andi 0xff`) and
   `a->src.player` directly in the call. Matched: `duel_08870848`, `duel_eff_fbac8` (this one with `return 0;` after the
   inner `switch`, for the `b fim; move v0,zero`).

3. **Field offset folded into the base** (`lui; addiu duel+0x38; addu p*4012; addu z*20; lhu 0(…)`): the
   original adds the field's constant to the symbol's address. `*(unsigned short *)(y * 20 + ((q & 1) *
   sizeof(DuelPlayer) + (unsigned int)&duel.players[0].field[0].faceup))` (`duel_0888FC28`, which also needed
   `p`/`z` locals of the block of the `if` in step 0x7F for the `$s`). `ZSLOT` gives the right order but `lhu 56(…)`.
   `DuelAct` bitfield with the player in a `unsigned char` local (`duel_088862DC`, `duel_08884118`): u8 `z`/`p`
   locals of the block, or `a->player` directly in the index and `p = a->player` only after the test.

Inverse (`duel_slot_src_attr8`): there the original has the player first; `(unsigned char)src & 1` and
`(unsigned char)(src >> 8)` directly in the index pull the zone up; `sz`/`sp` locals solve it.
Not solved: `duel_0888BA00` (the original reads `a->uid` before the index: a `uid` local is propagated back; 22
words), `duel_0888B9A8`/`duel_0888BBE4` (load order of the arguments: `a->id` and `duel_turn_player` before
`1 - a->player`; only an assignment inside the argument, `f(q, …, (t == (q = 1 - a->player)) …)`, matches, and that is
undefined behavior in C: do not use it).

## Likely branches: who receives the copy (round 7 research)

The delay slot filling belongs to the scheduler (`#pragma schedule off` removes all of it). Rules observed in
mwcc 219, which also explain the original:

- **One copy per target.** The 1st instruction of a block is copied to the delay slot of **only one** branch that
  reaches it: the first in code order (an unconditional `b` counts). The other branches to the same block
  stay `bXX; nop`. When the original has `b fim; move v0,zero` before and the following tests with `nop`, the `b` is
  the source's jump to the common `return`: a `switch` with `default: break;` (and not `default: return 0;`) falling
  into the final `return 0`, or a `goto` to the label of the common `return`. This matched `st_cond_daytime`,
  `st_cond_weekday`, `st_cond_day`, `st_cond_date` (libstory) and, in testing, `duel_08870DC4`/`duel_0887AD38`
  (`default: goto none;` + `none: return 0;`).
- **Copy (stays in the original) × moved (disappears from the target).** The dead copy after the `b` appears when the
  likely's target block ends in its own `return`: `if (a) {...} else { if (b) {...} return r; } return r;`
  instead of `else if` (`sdate_is_daytime`). With `else if` or a `goto` to the end, mwcc moves the instruction.
  The `||` followed by `return` (`if (a || b) return; ...`) also leaves the copy.
- **Separate `case`s that join again:** `duel_08865ABC` had `case 0xB: case 0xC: case 0x10: return
  0x800;` (the `beql` of 0x10 takes the copy, those of 0xB/0xC stay `beq; nop`) and `default: goto none;` in the 1st
  `switch`; `CARD_IsTextedMonster`, two `case …: break;` for the same `return 0`. `Snd_SetEffectTyp`: `return r`
  inside the `if` and `r = snd_EffectTyp` read **before** the writes (the load comes out after anyway, but the
  coloring changes).
- **Loop head:** in the original the copy of the head's 1st instruction is from the loop's back branch (`bnel` to
  head+4, `dd_cobj_find`) or from nobody (the back one already has its delay filled: `st_scr_find_es`,
  `st_pl_card_bit_set`); the entry branch stays `bnez; nop`. The 219 gives the copy to the first in code order,
  the entry. No form (while/for/do/goto, loop before the entry in the text, `opt_*`) reproduced it: skip it.
- **`#pragma no_branch_likely on`** (undocumented; `#pragma no_branch_likely reset` after the function)
  turns off all the likelys of the function, including the loop ones. It is only useful for a function with no likely at all in the original;
  build 121 behaves the same as it (and has a different stack frame). The other backend pragmas
  (`peephole`, `debug_1..5`, `late_conditional_move`, `opt_*`, `-O` levels) do not change this choice.

## Halfword bitfield written with lhu/and/or/sh (initializer with values)

mwcc 219 narrows **every** write or read of a bitfield that fits in a byte to `lbu`/`sb` (including with `volatile`, a `union` with u16, base type `int`/`short`/`char`/enum, `#pragma pack`/`options align`, and with any
of the ~1900 pragmas of the binary on or off; even at `-O0`: it is the front-end's generation). Build 121 never
narrows, but it is no use for the rest. Where the original writes a local with `lhu; li -2/-63/…; and; or; sh` per field,
the source was an **aggregate initializer with run-time values**: mwcc zeroes the local (byte loop,
if a field is missing), copies the constant template (if there is one) and inserts each field with a halfword RMW, without
narrowing, with the original's registers.

| No original asm | Source |
|---|---|
| `sb zero` loop of 2 bytes + `lhu/sh` RMW per field (`player`, `zone`, …) | `DdLoc l = { p, zone };` (omitted fields = 0) |
| the same with a middle field zeroed | `DdPos at = { p, zone, 0, o->b5 };` |
| `lwc1/swc1` copy of a template + RMW `lhu/and -256/or/sh` + `sb` of a constant afterwards | `UiCounterB c[3] = { {0, {0}, 0, 0}, {5, {0}, 0xFF000000, it->partners}, … };` and `c[2].value = 99;` (the isolated write narrows) |
| RMW without zeroing first (reads the uninitialized local) | initializer with all the fields |

Matched this way: `popup_place`, `dd_hl_push`, `dd_hl_pop` (`DdLoc z = { 0 };`), `dd_cobj_flip` and
`func_08822E30` (this one also with `__attribute__((aligned(16)))` on the `float[4]`). Explicit masks
(`*(u16 *)&l = (*(u16 *)&l & -2) | (p & 1)`) also give `lhu/sh`, but the optimizer treats them as
ordinary arithmetic (CSE between fields, another coloring): do not use them. Family still in asm with this pattern (RMW of `lhu` in a stack local
in the original): `dd_cobj_goto`, `dd_cobj_to_top` (complete initializer of `DdLoc` + 2-bit field
written separately), `dd_mark_move`, `dd_ev_11`, `dd_board_piles`, `dd_board_cards`, `dd_board_card_draw`,
`shop_list_row` (the stretch of the counters already matches) and several `duel_req_*` of libduel_eng.

**Struct copies (`dt_draw_hint2/3`)**: mwcc 219 decomposes every struct copy field by field (with `lhu` RMW
if the type has bitfields); the original decomposes the first ones and copies the last in a block (`lwc1` + `lh`).
`#pragma opt_decomposeaggregates off` gives the block copy, but for the whole function. Not reproduced.

## Large functions (round 7): shape by section

For functions of 2 to 7 KB with hundreds of differing words, the count from `asm_try.sh` is no guide (a shift of one instruction changes everything after it). What worked in `ai_08839360.c` and `ai_08815E90.c`:
- **Structural diff**: disassemble the original and the compiled one, replace registers with `R`, memory offsets with
  `N`, relocated `lui`/`addiu` immediates and branch targets with constants, and compare with `difflib`
  (`SequenceMatcher(autojunk=False)`: the default discards repeated lines and miscounts in large functions). Solve
  the structure first (0 lines), then the registers.
- **Variants in a single TU**: the function body with substitutions `old → new` (several per variant), one `f_N` per
  variant, one compilation, ranked by the structural diff and the word diff. Dozens of variants per minute.
- **Declaration permutation in batches** of 40 functions per TU: with 720 copies of a 7 KB function the `.o` goes past
  20 MB and `object_function` rereads the file for each copy (`perm_decls.py` takes more than 20 minutes).

New idioms (each one solved at least one stretch):
- **The parameter type in the prototype decides the load order of the arguments**: passing an `int` field to an
  `unsigned int` parameter makes mwcc load the field before the global of the previous argument; with the prototype equal to the definition
  (`duel_088C4448(..., int uid)`, `duel_slot_effect_with(..., int src)`, `duel_088D1438(..., int a, int b)`,
  `duel_088C77D4(p, unsigned short id, int a, unsigned short b)`) the order matches. An extra `andi 0xFFFF` on the argument
  also points to the parameter's type (the 4th of `duel_088C87A8` receives `(unsigned short)(...)`).
- **A chain from another `case` changes the colors of the following ones**: `ev`/`r` swapped (`s4`/`s5`) in the `case 1` of
  `duel_0883B4A8` were solved by using another variable (`xv`) for the event of `case 0`; in `duel_08839360`,
  `int id; int r; int v;` declared in the block of each section.
- **`(unsigned char)x | (unsigned char)g << 8`** instead of `(x & 0xFF) | ...` inverts the temporaries (`v0`/`v1`) of the
  `or`; `e * 4` instead of `e << 2` and `(unsigned int)(i & 1) << 31` instead of `(unsigned int)i << 31` change the
  evaluation order of the operands of a `|` (the "heavier" subtree comes out first).
- **Global reread after a join**: the original reloads `duel_atk_tp/tz` in a `switch` reached by two paths;
  `*(volatile int *)&duel_special.unk24 = ...` in the intermediate store prevents the CSE (`duel_08839360`).
- **`if (c == 10) {...}` with `beql`+`b` in the original**: `switch (k = ef->kind & 0xF) { case 10: case 11: ... }`;
  field loaded before the `SLOT_ACTIVE` test = `id = ...card.id;` before the `if`; base `&duel.players[q]` with the
  `+48` inside the loads = direct expression `duel.players[sp & 1].field[sz]` (no `slot` pointer).
- **`!f()` in `if (!f()) continue;` materializes `sltu/xori/bnezl`**; `f() == 0` gives `beqz`. Conversely, inside a
  `for` with `return`, `if ((mask & 1 << b) != 0)` avoids the `sltu/xori` that `if (mask & 1 << b)` generated.
- **Loop counters swapped between loops of the same `switch`**: swapping which variable is the counter and which is the bit
  (`for (b = 0, z = p << 4; b < 5; b++, z++)`), using another free variable (`q`) in one of the loops, and the order of the
  increments (`b++, z++`) decide the `$s` of each loop.
- **Inlining the original**: `act_x_init` became a macro with the byte loop (`ACT_X_INIT`); with the `static` helper the
  code came out 556 bytes smaller.

- **New variable for a loop of a `case`** (round 8, `duel_0883E63C`): mask and induced pointer swapping `$s`
  only in one `case`, with the same loop matching in another `case`: the mask reused a local used in other `case`s
  (`i`). A new block-local (`{ unsigned int bits; ... }`) matched; permuting declarations and renaming to other
  existing locals changes nothing (the interference comes from the sharing, not from the order).
- **Order of the operands of a `|` with a bitfield field** (round 8, `duel_0883BB00`): `or a0,resto,id` in the original
  against `or a0,id,resto` — mwcc reorders the `|` by itself (the order in the source changes nothing); what matched was rereading the
  field through the full expression `duel.players[sp & 1].field[sz].card.id` (CSE with the `slot` pointer) instead of
  `slot->card.id`.
- No shape so far: a stack slot of two spilled locals swapped (`ocard`/`oon` in `duel_0883BB00`: order,
  type, name, `register` and early initialization do not change it) and the `sll` of `i` with `i & 1` reused by the CSE
  (`duel_0883D798`: copies of `i`, `% 2`, `unsigned` and reassociation of the `|` do not break the CSE).

## Large effect functions (`dd_fx_*`, round 7)

Six of the 2–4 KB effect functions of libduel_draw matched with the same rules (`dd_fx_swirl_update`,
`dd_fx_beam_update`, `dd_fx_splash_update`, `dd_fx_rock_update`, `dd_fx_aura_circle`). Order that worked:
1. **Fidelity first**: sequence of `jal` against the relocations and the multiset of immediates (`lui/ori`, offsets of
   `lw/sw`) of the original against the compiled one; it found `x = -6` written as `-3` and 14.4 = `0x41666667` (not `0x41666666`).
2. **Constants in locals**: `neg.s` of a constant and the `sw` of the same value as an integer (`-r`/`r` in the vertices of a
   square), or `mul.s`/`add.s` with the constant in `ft` (`cu + cw`, `x + cx`), are a local variable (`float r = 20.0f;`).
   The literal constant always goes to `fs`; the local follows the source order. `x * 1.0f` only survives with the 1 in a local.
3. **One counter per loop**: when counter and induction pointer swap `$s` only in some loops, each loop has its
   own `int` (the original does not reuse `i`/`j`). Automatic search: rename the counter of each loop to a name from a
   set and keep what reduces the words (coordinate descent; it got 4 of 4 in `dd_fx_beam_update`). The same
   applies to `list` and to the particle pointer in a drawing loop.
4. **Sub-struct where the original keeps `base + 8`**: `addiu s0,p,8` used for the following fields indicates an
   inner struct (`{flags, t, {cell, dir}}`); the access goes through a pointer to it.
5. **Local models** (`FxVec3 a = {...}`, `float` tables) go to `.data` (declare `// @data`); the position of the
   copy on the stack says the block where the local was declared (`{ FxVec4 up = {...}; ... }`). Among models, an `FxVec4`
   aligns to 16 (the 12 zero bytes at `0x08876DC4` are padding).
6. Others: `sinf(x) * 0.0f * cosf(y)` (mwcc folds the sine but keeps the call), a one-iteration loop
   (`for (j = 0; j < 1; j++) b = &w->beam[j];`) that hoists `buf * 1224` above the test, the test `!(f & 1) != 1`
   (`sltu/xori/beq 1`), `x % 16` instead of `& 0xF` (`bgez`+`beqzl`), `if (on == 1)` with `li v0,1` in the delay slot.

### Round 8 (`dd_fx_fusion_update` matching, `dd_fx_glow_update` at 1 instruction)
- **Structural diff with the real size**: `asm_try.sh` compares only `len(código compilado)` of the original; with the function
  smaller than the original the diff does not show what is missing. Compare up to the next symbol in `symbols/` and normalize the
  relocated `%lo` (`REL`) and the variable imports of BOOT (`rand3_*`, which are worth 0 in the ELF).
- **Order of evaluation between calls**: a value computed in the original between two calls (in the `jal` delay) or
  kept in a `$f20+` across a call is a separate statement in the source: `alpha = ... << 24; spin = ...;
  EhPckt_GuAmbient(list, alpha | 0xFFFFFF)`; `k = ang; sceVfpuMatrix3Unit(); sceVfpuMatrix3RotZ(m3, m3, k)`; `in = 0.8f * a255;`
  before the expression with `sinf` (reuse a variable of the function; a new single-use local is propagated back).
- **`fade * (x * 255.0f)` against `fade * x * 255.0f`**: the order of the `mul.s` says the associativity; `a | (b | K | c)`
  likewise for `or`.
- **Struct base instead of an element pointer**: `sw x,1232+k(s)` with `s` walking by 48 = `fx->ring[i][k].campo`
  directly (not `DdColVert *rv = fx->ring[i]`); the same for `note_quad`, `mesh`. The inverse (`addiu s0,s2,8`) is a pointer to
  a named sub-struct (`DdFusionPart *q = &s->p[j]`).
- **Stack**: a local array used only in one block (`FxVec3 q`) stays with the block (each block has its own `q`, below the
  block's arrays); `__attribute__((aligned(16)))` on the matrix `mvp` sends it to the bottom and frees the rest.
- **`switch` with `default:` first** for `if (s == 1) … else if (s == 0) … else …` with the body of the `else` right
  after the tests; `case 0: if (n == 1) r = 0; else r = 75;` instead of the ternary when the final `b` takes the `mtc1`.
- **Loop counters: automatic descent with new names** (`n0..n7`, declared at the end of the declarations) solved
  13 of 14 `$s` swaps in `dd_fx_fusion_update` (101 → 0) and reduced `dd_fx_glow_update`. Only new names: renaming to
  an existing variable can collide with an outer loop or with a use after the loop.
### Effect functions (round 8)

`dd_ripple_update` matched and `dd_ring/halo/tunnel_update` and `dd_orb_draw` stayed with the identical shape (only registers differ):
- **Stack**: `ScePspFMatrix4`/`ScePspFVector4` with `__attribute__((aligned(16)))` on the variable and declared in the top-down
  order of the original stack; a vector zeroed by a byte loop in the middle of the function is a local of the function zeroed
  with `{ unsigned char *c = (unsigned char *)v; int n = 12; if (c) do { *c++ = 0; } while (--n); }` at the point of use
  (`= {0}` zeroes in the prologue). Copy of a `.data` model = `off = dd_ripple_off;` from a named global.
- **Bit test `andi; sltu; (xori;) beq/bne x,1`**: `#define DD_BIT(f, m) ((f) & (m) ? 1 : 0)` and
  `DD_BIT(x, 2) == 1` / `!DD_BIT(x, 1) == 1` / `DD_BIT(x, 1) == 0`.
- **u/v in temporaries** (`tu = i % 4 * du; ... tu + du`), constants `0.25f`, `10.0f` in locals, and the array element
  through a pointer (`f = &d->flame[i]; f->...`, `mt = &d->mote[i]`) when the original keeps `base + off` in a `$s`.
- **Inline sign draw**: `x * (DD_RAND(r) % 2 * 2 - 1)` in the same statement (not in a separate `sign`), and index loops
  (`idx_a/idx_b`) in their own `for` after the vertex loop (mwcc only unrolls that one).
- One counter per loop (`build/tmp/fxd/ctr.py` from the fxd worktree does the coordinate descent) solved dozens of
  words in each function.
### Round 9 (`dd_burst_update`, `dd_pyre_update` matching; `dd_burst2_update` at 23 words, `dd_trail_update` at 16)
- **Vector zeroed in the middle of the loop**: `ScePspFVector3 v = { 0 };` declared in an **inner block** after the draws
  (`y = ...; a = ...; b = ...; { ScePspFVector3 v = { 0 }; ScePspFMatrix3 rot; v.y = ...; mat3_...(&rot, ...); }`)
  gives the byte loop at the right point and puts `v`/`rot` on the block's stack; the manual loop `do { *c++ = 0; }` at the
  same point does not reproduce the allocation of the LCG's temporaries.
- **Stack by blocks**: the function's locals (not aligned) at the top, then those of each block **in source order, without overlap
  between sibling blocks**, and the function's variables with `aligned(16)` at the bottom. For a frame like that of
  `dd_pyre_update` (656 bytes) it was enough to put each vector/matrix in the block where it is used (`node`/`tmp` in each branch of the
  `if (flip == 1)`, `w` in the spark loop, `axis`/`tilt`/`up` in the flame block, `off`..`rot` in the inner loop).
  In `dd_trail_update` (function only) the order of the declarations with `aligned(16)` on all the 16-aligned vectors gave the frame.
- **4-turn loop without calls unrolled by mwcc** (the original does not): `i = 0; do { ... } while (++i < 4);` or
  `(unsigned int)i < 4` keep the loop (`dd_pyre_update`, flame draw).
- **Field-by-field model copy**: `scale.x = g.x; scale.y = g.y; scale.z = g.z; ...; scale.y = in;` (the first write of `y`
  survives) reproduces the order lw/lw/sw/sw/lw/sw; the struct copy schedules differently.
- **Expression that the original computes before a branch** (float→u32 conversion of the color): a single-use temporary is
  propagated to the use; reassigning a variable already used (`ca = -ca + x; sa = -sa + y;` after writing `q[0]`) keeps it
  in the basic block above (`dd_burst2_update`, 1058 → 23 words).
- **Tests**: `if (id == 80) 0.2 else 1.0` with `beql`+`b` = `switch (s->id) { case 80: ...; default: ...; }`;
  `if (a == 18 && b == 1)` with `beql`+`b; nop` = `switch (a) { case 18: if (b == 1) ...; break; }`;
  `beq` to `move s0,zero` + `b; li s0,1` = `if (id != 90 && id != 84) flip = 1; else flip = 0;`.
- **Loop with a bit test and a pointer in the `beq` delay slot**: `{ T *p2 = &d->arr[i]; if (!DD_BIT(d->arr[i].flags, 1) != 1)
  { int jb; ... } }` (pointer and inner counter in the block: `$s` as in the original).
- **Three vertex pointers** (`base+0x44/0x54/0x64` in three `$s`): `v0 = &d->strip[n][k][0]; v1 = ...[1]; v2 = ...[2];`
  instead of one pointer with offsets; the curve point pointer (`cv = &d->curve[i][j]`) at the top of the loop.
- **Constants in a local with swapped operand**: `du * (i % 4)` / `tv + du` (constant first in the multiplication and
  second in the sum) = `du` local in source order; the literal `0.25f` always goes to `fs`.
- **Partially folded constants** (`dd_fx_shatter_update`): the original keeps half-cell and offset in locals
  (`hw = 7.75f; ox = 2.5833333f;`); `hw + ox` comes out folded (the `sw` of the integer) and `-hw + ox` at run time (`neg.s`).
- **Counter search** (`build/tmp/burst/ctr.py` from the `burst` worktree, not versioned): for each `for (x = ...` it renames
  `x` only in the loop to a new name declared at the top, at the end of the declarations or in a surrounding block, and keeps the best; it
  took `dd_trail_update` from 107 to 16 words. What remains in `dd_trail_update` is a pair of spill positions (`list` and the outer
  counter of the tapes, 0x60/0x64) that does not change with declaration order or a new variable.
## Order of variable creation decides the `$s` (round 8 research, `dd_fx32.c`)

The "swapped pair" of a loop (`s3`/`s4` between the particle pointer and the inner loop counter, `dd_fx32_s0/s2/s3/s5`)
is not instruction order: it is the order in which mwcc creates the virtual registers. Rule observed:
- the function's locals are created first, in declaration order; in a conflict, the one created first gets the higher `$s`
  (`s4` before `s3`); this also holds for float (`float z; float tv;` swapped `f8`/`f9` in `dd_fx32_s6`);
- a local declared in a block is created at the block's entry, after the function's: it gets the lower `$s`;
- induction pointers from strength reduction are created last (`s0`/`s1`/`s2`).

Recipe (matched `dd_fx32_s0`, `s2`, `s4`, `s5`, `s6`, `s7`, `s8`):
1. Inner loop counter declared in the block of the outer loop: `for (j3 ...) { int jd; sp = &d->spin[j3]; ... }`.
2. Pointer of the draw loop that is the same as the creation loop's (`b`, `bl`, `sp`): its own variable (`b_0`) declared
   after the others (or right after an `int` from the end of the list), and the inner counter in the block.
3. A counter that has to be *above* the others: a new variable declared **before** all of them (`int col;` in
   `dd_fx32_s0`, 64x32 loop); the accumulator that has to be below, in the block (`{ int x; ... }`).
4. Row value hoisted out of the inner loop into a `$s` (`trunc` of `i / 15.0f * 272.0f`): `int gy` computed in the outer
   loop (`gy = i / 15.0f * 272.0f;` and `... = gy + sceVfpuScalarRound(...)`), not `(int)(...)` inside the inner one.
5. Automatic search: rename the counter of each `for` to a new variable declared at the top of the function, at the end of the
   declarations or at the start of the block that contains the loop, and keep the one that reduces the words (greedy descent; script
   `build/tmp/fx32/loops.py` from the `fx32` worktree, not versioned). It found 74 → 18 in `dd_fx32_s5`, 71 → 3 in `dd_fx32_s4` and 107 → 21 in `dd_fx32_s1`.
6. The same holds for float: a value used in two different loops (`rad` in the tube and in the sparks of `dd_fx32_s1`) gets
   `f20`/`f21` swapped; a separate variable per use (`float rd;`) undoes the swap.
The 9 `dd_fx32_s*_update` are variations of the same mold (tube, sparks, grid): the shape that matches in one serves as a model
for the others (tube of `s2` in `s1/s4/s5/s8`, grid of `s5` in `s4`, blades of `s0` in `s7`, `out = 1.0f - lin`).

## Round 9 (`dd_fx_*`): registers that creation order alone does not solve

`dd_fx_glow_update`, `dd_fx32_s1_update`, `dd_ring_update`, `dd_halo_update`, `dd_tunnel_update` and `dd_fx_summon_update` matched; the shape
was already identical and only registers were missing. What solved it, besides the round 8 rule:
- **Loop pointer declared at the top of the function** (before all the others, including the first one with an initializer): the element pointer in a draw loop that has the same name as the creation loop (`f`, `sp`, `st`)
  becomes its own variable declared on the first line (`DdRingFlame *fl;`, `DdHaloSpark *ns;`, `DdStreak *sk;`). It also holds for float
  (`float place;` in `dd_ring_update`). Automatic search: rename each use by line range to a new variable at the top / at the end of the
  declarations / in the block, or to an existing variable, in greedy descent (`build/tmp/fxe/ren.py` from the `fxe` worktree, not versioned).
- **Repeated expression instead of a variable**: `void *tb = d->tube_buf[buf]; memcpy(tb, ...); f(..., tb)` gives `$s`
  different from `memcpy(d->tube_buf[buf], ...); f(..., d->tube_buf[buf])` (the CSE temporary is created later),
  with the loop counter being the function's `i` (`dd_fx32_s1_update`).
- **`&local` kept in a `$s` across a call** (`addiu s1,sp,404` before `sinf`, passed to the sprite later):
  mwcc rematerializes `&c` in any direct form; what reproduces it is an induction pointer of a one-turn loop,
  declared before `list`: `pos = &c; for (n = 0; n < 1; n++) { in = ...; list = f(list, pos++, ...sinf...); }`
  (`dd_fx_glow_update`).
- **Field-by-field model copy**: `scale.x = g.x; scale.y = g.y; scale.z = g.z;` interleaves `lwc1/swc1` as the
  original does (`lw x; lw y; sw x; sw y; lw z; sw z`); `scale = *(V3 *)&g` schedules the last load before the `sw y`.
- **Order of the commands without dependency decides the `$s` of a flag**: `off = tmpl; tilt = 0.0f; flip = 1;` (not
  `tilt; off; flip`) made `flip` inherit the `s` register (`dd_halo_update`).
- **Constant in `ft`** in a `fr * K + C`: local in the block of the loop (`float dr = -600.0f; radius = fr * dr + 800.0f;`).
- **`list` split into two variables** (`dd_orb_draw`, 12 → 2 words): from the first `EhPckt_GuDrawSprite` on, the
  rest of the function uses `l2 = EhPckt_GuDrawSprite(list, ...)`; the halo value of 31 reuses `v` instead of `t`.
- **`dd_fx_summon_update` (290 → 0)**: greedy descent of names (own counters at the top, ring colors in their own
  variables) reached 30; the rest: `bb[16] __attribute__((aligned(16)))` (the matrix goes to the bottom of the stack),
  `alpha` without the `<< 24` and the shift in the call (`alpha << 24 | 0xFFFFFF`), constants of the vertex sums in
  locals (`tv + q`, `q = 0.25f`; the literal in the products stays), and the model `{0, 0, 1}` with the `e` written between the copy
  of the 1st and the 2nd field = field-by-field copy of a named global (`s[0] = g[0]; s[1] = g[1]; s[2] = g[2]; s[0] = e;`).
  The other model of the same `@data` becomes a global too (`DdSumVec3 ofs = *(DdSumVec3 *)g;`), to keep the order in `.data`.
- **Check the operands that `-d` masks**: the structural diff with normalized relocations hid 2 words that
  were another form of the same logic (`&ring_idx[0]` over `ring[i] + 1` in the second range of the ring, not `&ring_idx[4]` over `ring[i]`: same vertices, different offsets).

### Round 10 (libdeck twins and near-matches of libduel_draw)
- **Twins**: `hguide_draw`, `list_draw`, `ui_nine_patch`, `hscene_init`, `hscene_update` matched by copying the shape of
- **Twins**: `hguide_draw`, `list_draw`, `ui_nine_patch`, `hscene_init`, `hscene_update` matched by copying the shape of
  `dk_help_bar_draw`, `dk_pager_draw`, `dk_help_frame`, `dk_help_init`, `dk_help_update` (only names changed). When promoting
  a copied dense `switch`, extend the `// @rodata` until it covers the new table (`hguide_draw`: +0x18).
- **Out-of-order float parameter**: in the PSP's EABI the first float goes to `$f12` in any position of the prototype;
  the position only changes the evaluation order of the arguments. `dd_die_tex(float scale, list, ...)` → `dd_die_tex(list, ...,
  face, float scale)` moved the `mtc1` of 1.5f to after `y + 40` (`dd_dice_draw`). Worth testing when a `mtc1` of a
  constant comes out before/after an integer argument.
- **Swapped `mul.s` operand** that no association changes: the product in an inline (`static inline float m(float a,
  float b) { return a * b; }` called with `m(expr, in)`) fixes the order of the operands (`dd_fx_spin_update`).
- **Induction pointer with the field offset in the argument** (`move s1,d` and `addiu a0,s1,0x5610` in the call,
  counter below the pointer): `char *pc` at the top, `for (n = 0, pc = (char *)d; ...; n++, pc += sizeof(T))` and
  `((Struct *)pc)->campo[0]` (`dd_trail_update`, loop of `EhMath_Spline_Interp`: 16 → 9 words, not applied; the spill remains).

### Round 11 (dk_/dt_ family, librecipe_viewer)
- **Temporaries of a loop identical to another one that matches** (`dk/dt_set_mode`, 39 → 0): the 2nd reread loop of the panels
  had the same shape as the 1st and other `$v`/`$a`/`$t`. The original takes the pointer before the writes:
  `keep = 0; p = &v.pane[i]; p->top = p->list->u18; ...` (in the 1st loop, `v.pane[i].top = ...; p = &v.pane[i];`).
  The order in which the pointer and the temporaries are born decides the colors of the whole loop.
- **Initial zeros as commands, not initializers** (`dt_draw_highlight`, 121 → 0): the order of the `move sN,zero`
  of the original (`pane, v, fixed, h, w, y, x`) came out with declarations without an initializer and `pane = 0; v = 0; ...` in
  the original's order before the `switch`; the `$s` come from the order of the declarations (found by moving two at a time:
  `build/tmp/fam/mv2.py` from the `fam` worktree, not versioned). The alpha was `unsigned short t` (0..8 mirrored) and
  `unsigned char a = t * 0xA0 / 8` (two `andi 0xffff` / `andi 0xff` in the original).
- **Reused parameter** (`rv_draw_grid_cursor`): `x1` declared in the place of `x0` (before `d`) and `x0` at the end.

## Known non-correctable cases (record them in `docs/matching_skip.tsv` and move on)

- **Dead copy of the target after a `b`** (`bnezl/beql; b; <delay>; <copy of the target's 1st instruction>`) and
  **`bXX; nop` that mwcc 219 makes likely**: partly correctable, see "Likely branches" above. No shape: the
  target is the head of a loop (`st_scr_find_es`, `st_pl_card_bit_set`). `tools/likely_family.py` lists those in the queue.
- **Original reads an uninitialized stack local**, or **keeps a dead store** that mwcc eliminates.
- **SDK of BOOT compiled with GCC** (files with mwcc `asm` under `__MWERKS__`): separate track, outside the queue;
  those that load data through `lui`+`%lo` stay in `@asm` (see `docs/build.md`, "GCC code as asm functions").

## Gate and commit (once per batch)

```sh
make VERSION=us MODULE=<m> verify 2>&1 | grep "ALL MATCH\|BAD\|check-all"   # must print ALL MATCH
```
If it gives `BAD`, `make VERSION=us MODULE=<m> check 2>&1 | grep -A3 "Error\|undefined"` shows the reason. Headers have no
dependency in make: after editing `include/`, `rm -rf build/src/<m>`. Never two `verify` at the same time.

Commit in pt-BR, only the files of the batch (`config/us/<m>.yaml` changes every time a `@asm` line leaves — do not forget it): `src/<m>/`, `symbols/us/<m>.txt`, `config/us/<m>.yaml`, `docs/matching_queue.tsv`, `docs/matching_skip.tsv`.
Message: `<m> <arquivo>: <funções> matching (<idioma que resolveu>); <m> MATCH, check-all MATCH`.
New idiom that solved more than one function: add a line to the section of `docs/build.md` and to the table above.

## Task 0: NON_MATCHING drafts that do not compile

These files have the C under `NON_MATCHING` broken; that is why objdiff shows 0% for their asm functions and
the port has no C for them. Fixing them (making them compile with `-DNON_MATCHING`, faithful to the asm) comes before matching:
`src/BOOT/libm.c`, `src/libdeck/dk_filter.c`, `src/libdeck/dk_icons.c`, `src/libdeck_swap/ds_word.c`,
`src/libdeck_tutorial/dt_filter.c`, `src/libdeck_tutorial/dt_sort.c`, `src/libdeck_tutorial/dt_word.c`,
`src/libshop/shop_list.c`, `src/libtitle/t_partner.c`.
Test: `tools/mwcc.sh -c -O4,p -sdatathreshold 0 -i include -DNON_MATCHING src/<m>/<f>.c -o /tmp/x.o`.

## Fidelity review (before the port, not matching)

C under `NON_MATCHING` written without detailed comparison with the asm (it may have logic divergence, not only in registers): libduel_eng `ai_08839360.c` (5 functions), `battle_calc.c`, `chain_resolve.c`; libduel_draw, the large effect update functions (`dd_fx_*`). When one of them appears in the queue, compare the flow with the
asm before changing the shape.

## Parallel sessions

If more than one session works at the same time, each one on a **different module** and in its own worktree
(`git worktree add ../tf-wt/<x> -b agent-<x>`; link `build/us/elf`, `build/decomp`, `tools/ext`, `.venv`, `extracted`
by symlink and copy the rest of `build/`; auxiliary scripts in a subfolder of its own scratchpad). The agents do not
edit `docs/matching_queue.tsv`/`docs/matching_skip.tsv` (the coordinator regenerates them after the merge). A `check-all`
that fails only in a foreign module is usually an old split copied over: `rm -rf build/asm/<m> build/src/<m>`. Merge: `symbols/us/<m>.txt` in conflict is resolved by address
(`build/tmp/resolve_status.py`, which discards `alias` lines: check them afterwards), `config/us/<m>.yaml` is regenerated
(`python3 tools/splat_config.py <m> > config/us/<m>.yaml`), and `make VERSION=us MODULE=<m> verify` before committing the merge.

## Structural rewrite of large functions (round 7)

Functions of several KB with low fuzzy usually have the right logic and the wrong shape. Procedure that took
`duel_088087C0` (5 KB, 2.7%) to match and `duel_088CC8EC` (8.9 KB, 57.8%) to 24 words:
1. Align by opcode before looking at registers: `difflib.SequenceMatcher` over the mnemonic column of the
   original and of the `-DNON_MATCHING` object shows only the regions of different shape (script in the agent's scratchpad).
2. Large linear `switch`: extract (value, target) from the `li; beq/beql` (the `beql` target − 4 = same body) and write
   the `case`s in the order of the bodies, labels of each group in the reverse order of the tests. A `beql` whose target is the end of the
   `switch` with the assignment in the delay is a one-line `case` (the body exists further on).
3. Code of `duel_0884F30C` assembled with masks: `((unsigned int)p << 31 & 0x80000000) | (kind << 25 & 0x7E000000)
   | flags | ((unsigned int)z << 16 & 0x1F0000) | (id & 0xFFFF)`. Without the `unsigned` cast, mwcc reduces the strength of the
   shift of the loop variable (`addu s0,s0,0x80000000` per turn); with the cast, it recomputes as the original does.
4. `slti at` in the test of a counted loop: `i <= 4` (not `i < 5`). Index and pointer of the loop swapped in `$s`:
   loop variable declared in the block (`{ int j; for (j = 0; ...) }`), not the function's.
5. Two `case`s that use `&&` with the same body `trig = 1` and `beql ..., end; li s3,1`: it was `||` in a single `if`.

## libduel_mgr (round 8): idioms of `dmgr_janken.c`/`dmgr_result.c`

- **`andi x,zero,1` / `andi x,v0,1` before writing a 1-bit bitfield**: the value came from a **local variable**
  (`on = 1; dmgr_jk->bg_on = on; on = 0; dmgr_jk->partner_on = on;`), propagated after the bitfield demotion; the literal constant gives `li`. The reused register (`v0` of the `li v0,1` of a `switch` test) also comes from there.
  The order of the writes and of the other assignments in the `case` comes out by `perm_stmts.py` (`dmgr_jk_bg_anim`).
- **Source address computed before the test** (`addu a1,netbuf,off` in the delay of the `beqz`): the source kept the pointer
  in a local before the `if` (`unsigned char *src = netbuf + s->net_id * 0x180; if (s->type < 2) memcpy(..., src, ...)`).
- **`x * -K` in `negu/sll/subu` without strength reduction in a loop**: `-i * 45 - 0x14` (not `-0x14 - i * 45`, which becomes induction).
- **Positions `base + N` with a shifted N** (`addiu a1,s5,347` where the draft had `x + 0x199`): the original added to a
  local `l = x + 0x3E` (`l + 0x15B`); rewrite all the positions relative to `l` (`dmgr_res_page_summary`).
- **Called `static` keeps `$t` alive across the `jal`**: values of the caller in `t4`-`t7` after calling a function
  of the same file (loop variables, the result of the 1st call) only come out with the called `static` and defined earlier. If
  another function still in asm calls it, the `static` breaks the link: use `#ifdef NON_MATCHING static #endif` until all match
  (`dmgr_jk_cards_move`; `dmgr_jk_reveal` matches this way, tied to `dmgr_jk_pick`).
- **Struct copies that do not kill the global, field writes that do**: the original rereads `dmgr_jk` after
  `p->to.x = K` but not after `p->from = p->cur`; the source recalculated the pointer for each group
  (`a = &dmgr_jk->card[0][2]; a->from = a->cur; a->to = a->cur; if (...) a->to.x = 200;`).
- **Initialized local array** (`lui; lh` of each element of the model in `.data`, `sh` on the stack): `unsigned short div[4] =
  { 0, 5, 6, 8 };` in the block where it is copied; the model's global only stays out of `NON_MATCHING` (`dmgr_result_init`).
- **Index instead of a loop pointer**: `((DmgrResItem *)tab)[i].on` in place of `it++` changes the order of the increments
  of the inductions; and `x` computed at the use (`0xDC + i * 0x3B`) instead of a `for` variable swaps the `$s` (`dmgr_res_draw_series`).

### Round 9 (`dmgr_result.c` all matching except `dmgr_res_summary_row`)

- **Address of a byte of bitfields in a register** (`addiu v0,s1,376` in the delay of the test and then `sb x,0(v0)` /
  `lbu x,0(v0)` in distant cases): all the accesses to these fields go through a view pointer
  (`DmgrResMf *m = (DmgrResMf *)&r->pad179 - 1;`, recomputed together with `r = dmgr_res`), including the tests; mwcc folds
  `m->campo` into `376(s1)` in the tests and materializes `v0` for the other uses. Mixing `r->campo` and `m->campo` prevents the reuse of the `lbu` of the test in the RMW (`dmgr_result_update`).
- **`dmgr_res` in `s1` across calls**: a local `r = dmgr_res;` at the top, reloaded after `YgSelWnd_Cont`, and
  `switch (r->state)` / `r->sub` / `r->state = 7` where the original uses `s1`; the rest with `dmgr_res->` (reread).
- **Bitfield written with the literal 0** comes out as `andi x,zero,K` (like the local of round 8); only non-zero constants give `li`.
- **`k = (prev + 4 - i) % 4` in a `for (i = 1; i < 4; i++)`** with `int k` (signed remainder, `bgez/andi/addiu -4`) and
  `tab + 4` hoisted: the shape of the previous/next page searches of `dmgr_res_input`/`dmgr_res_draw_footer`.
- **Induction `i * 2` above a counter** (`s2` for the offset, `s1` for `partners`, `s0` for `i`): mwcc creates the
  reduced induction after all the variables, so it ends up below; only an explicit offset declared earlier
  (`int off; int partners; int c;` in a block, `off += 2`) and the guarded loop (`c = 0; if (c < n) { off = 0; do {...}
  while (c < n); }`, so that `off = 0` comes out after the `blez`) reproduced it (`dmgr_result_init`).
- **Twins between modules**: `dmgr_res_draw_scrollbar` is `tlist_draw_scrollbar` (libtutoriallist); porting the shape (track
  reused as the offset, `h - 2 - len` recomputed, `period_up`/`period_down`, `len + (y + track - 3)`) matched
  on the first try, after declaration orders and local rewrites changed nothing.
- **`andi a0,v0,0xff` before `YgFont_SetSize`** = `YgFont_GetFontSizeFit64` returns `int` (the local prototype said `unsigned char`).
- **`dmgr_jk_pick` (janken, 25 words, no solution)**: in `case 2` the original does not use `v0` after `lb v1,2(v0)` until the
  end of the loop (all the temporaries shifted by one register). The same effect appears in `case 3` (which matches): after a
  `YgAdh_Game_GetRcvPtr` mwcc avoids `v0` in the rest of the loop, but when `peer` is read in the join block (`peer[2]`) the `lb` reuses
  `v0`. A read of `peer` after the `if` reproduces all the registers (proof that `peer` lives until there in the original),
  but adds instructions. What did not change: scope/position of the declaration of `peer`, `peer[2]` in a local, `switch (i)`,
  `continue`, `do/while`, `goto`, `volatile`, `inline` function, chained assignments, dead reads of `peer`.

## Round 8 (option screens and shop brightness)

- **Twin functions between modules with the same size**: `opt_*` of libduel_draw (`dd_duel_options.c`) and `tcfg_*` of
  libtitle (`t_cfg.c`/`t_cfgdraw.c`) are the same code (asm equal except for addresses: check with `raw_asm.sh` of
  the two ranges, addresses masked). Generating one from the other with a swap of field/function names matched `opt_update`, `opt_row`, `opt_switch_draw` all at once; the old draft
  of libduel_draw had prototypes and a field with the wrong type (`frame` `unsigned int`, it was `int`: `% 16` and
  `%= 0x1000000` change). Before rewriting a large function, look for its twin by size in `symbols/`.
- **Struct copy scheduled out of order** (`off = s[1]` with the `lh/sh` of u,v,w before the `sh` of h in the
  original): `off = ((TCfgSpr2 *)s)->s[1];` after the reads of `s[0]` (`tcfg_meter`, `tcfg_arrows`).
- **`static` of a leaf called by asm functions**: `shop_glow_ratio` and `shop_glow_ratio_inv` became `static` (line `type:func static
  matched` in `symbols/`, the `PROVIDE` of `fix_ld.py` serves the asm); `shop_glow_draw_bar` went from 266 to 21
  words and matched with a counter per loop (`i`, `j`, `k`). Sign: the original keeps a temporary `$f`/`$v` (not
  `$s`/`$f20+`) alive across the `jal` of the leaf.
- **Same address by two expressions = two induction pointers**: the original had `a0` and `a2` of
  `sceVfpuMatrix4Transform(out, &mvp, in)` in different `$s`, both `&scr[i]`; `(Vec4 *)((char *)scr + i * 16)` in
  one of them and `&scr[i]` in the other reproduces it (`shop_glow_ultra`).
- **Float temporary computed before a call** (`div.s $f20` in the delay slot of the `jal`): the local `f` declared
  at function scope, not in the loop's block (in the block mwcc keeps the int in `$s` and converts after the call).
- **Coordinate descent on the name of each loop's counter**: rename the counter of each
  `for (x = ...)` to a name from a set (without repeating between nested loops) and keep what reduces the
  words; it took `shop_glow_ultra` from 144 to 20 words (it then matched with `aligned(16)` on the `Mat4 mvp` of the block) and
  `shop_glow_super` from 411 to 31 (this one also with `ShopGlowSparks *q = &g->spark_a[i][j];` in the middle loop: the
  original keeps the base of the group and reads `q->s[n]`).
Round 8 (`leave_field.c`: `duel_leave_mark` from 748 words to 0, `duel_088CFBA4` from 797 to 22):
6. **Dead copies spread through the function came from a single `return`**: the three dead copies of `duel_leave_mark`
   (including two far from there, in the `if/else` at the top and in `case 0x12BE`) vanished when writing
   `if (id == 0 || (duel.zone_off & 1 << (z + p * 16))) return;` instead of two `if (...) return;` in a row
   (the `||` followed by `return` from the "Likely branches" section). Before marking a dead copy as non-correctable,
   look in the function for a pair of early `return`s that could be a `||`.
7. **`andi 0xFFFF`/`0xFF` on the arguments that the original does not have**: the original called without a prototype
   (`int duel_card_can_affect();`, as in `effects_s.c`); the prototype with `unsigned short`/`unsigned char`
   masks each argument.
8. **Loop-invariant expression that the original recomputes inside the loop** (`xor; sltu; addiu a3,v0,2` before each
   call, and mwcc hoists it to a `$s`): `(q != p ? 1 : 0) + 2` instead of `(q != p) + 2`. The `?:` only becomes
   `sltu` after LICM, so it is not hoisted; `(q != p ? 3 : 2)` gives branches. `q != p` alone (2 instructions) is no longer
   hoisted.
9. **Redundant `andi 0xFFFF` after `andi 0x1FFF`** in the `switch` of a 13-bit field:
   `switch ((unsigned short)(int)SLOT_AT(p, i)->card.id)`; the direct cast `(unsigned short)` is discarded.
10. **Parameter reread from the stack at each use** (`lw a0,60(sp)` before each `andi`): it is a spilled parameter; the order
    of the initializations of the flags derived from it decides the coloring (`keep` before `destroy` in `duel_088CFBA4`).
## `duel_req_*` family (round 8): coloring and CSE

Research in `req_effect.c`/`req_step.c`. **The halfword bitfield does not apply**: the local `DuelLoc`s of these functions
are filled field by field (`lbu/sb` narrowed, only the 8-bit `idx` comes out `lhu/sh`), as mwcc 219 already does; what
stalls the family is `$s` coloring, address CSE and scheduling. Idioms that solved it:
- **A block-local changes the coloring** (`duel_req_088D9504`, 553 → 0 words): the original used one more `$s8` because
  the card pointer of the `if (keep)` branch was another variable: `DuelCard *c = ...;` declared **inside** the block
  (the one in the `else` remains the function's). Sign: the original uses one extra `$s` and one of the registers has only one use.
- **Selection by ternary + `return` in each `case`** (`duel_req_088D9DBC`, 475 → 0): `beq; nop; b` in the choice of a
  pointer = `s = c1 && c2 ? &a : &b;`; dead copy of the 1st instruction of each `case` after the `b` of the previous one =
  the `case`s end in `return;` (not `break;`).
- **Zone offset in a local** (`zo = z * sizeof(DuelSlot)` before the player): when the original computes
  `z * 20` before the player's `mult` **and** puts it as the left operand of the `addu`, neither `ZSLOT` nor form 3 is enough;
  `ZOSLOT(p, zo)` / `ZOFF(p, zo, T, campo)` in `req_effect.c` (change_pos 201 → 7, flip 202 → 2, move_zone 238 → 15).
- **Declare separately from assigning**: the order of the declarations decides the coloring and the order of the commands decides the order of
  the loads; with initializers they move together. Declare without initializing (in the order that gives the original's `$s`) and
  assign in the order of the original's loads (change_pos 22 → 9, flip 22 → 2).
- **Repeated field address without CSE**: the original recomputes `lui/addiu duel+0x36` in a second use and mwcc keeps it in a
  `$s8`; writing the second one as `(unsigned int)((char *)&duel.players[0].field[0] + 6)` avoids the CSE.
- `(unsigned int)(x & 1) << 14` in a term of an `|` changes the evaluation order (flip); `MIN(-n, max)` as the ternary
  `max < -n ? max : -n` gives `beqz; nop; move` without likely (counters).
Still in asm (registers/scheduling, shapes exhausted): `duel_req_effect_set` and `duel_req_order` (4),
`duel_req_flip` (2: second `lui` of `duel_order_ctr` before the `addiu`, same family as `duel_place_monster/st`),
`duel_req_activate` (2), `duel_req_change_pos` (7), `duel_req_mill` (9, p/n swapped), `duel_req_move_zone` (15,
ap/az swapped), `duel_req_counters` (20), `duel_req_move_card` (51: `ext 16,16` of `t >> 16`, which mwcc 219 gives as `srl`).
### Round 9 (`req_effect.c`/`req_step.c`): type before order, search of the command order

`duel_req_change_pos`, `duel_req_move_zone`, `duel_req_counters`, `duel_req_send` and `duel_req_banish` matched (333 → 0);
`duel_req_move` 470 → 19 (rewritten from the asm), `duel_req_move_card` 51 → 25.
- **The type of the local decides whether the order of the declarations matters.** With all the locals `unsigned int`, 1000+ permutations of the
  declarations gave the same result; changing just one (`az` from `int` to `unsigned int` in move_zone: 15 → 2; `z` from
  `unsigned` to `int` in counters: 20 → 16) made the order of the declarations decide again (counters 16 → 1 with search).
  Try `int`/`unsigned` for each local before permuting; comparisons that change from `slti` to `sltiu` come back with
  `(int)x`.
- **Order of the assignments at the top** (with separate declarations): in `duel_req_move` only the order of the 7 assignments of the
  fields of `arg`/`loc` changed the `$s` (37 → 19, search over the 5040 orders in a single TU); declarations and types changed nothing.
- **Argument assembled with block temporaries** (change_pos 7 → 0): `{ unsigned int fu = flip ^ s->faceup; unsigned int ps
  = 1 - s->pos; f(..., (ps & 1) << 15 | ((fu & 1) << 14 | lo), ...); }` gave the loads and the temporaries of the original.
- **`lvl = c->b15:16` and rewrite** (banish): the original rereads the word (`lw` again) after the test: a 2-bit field
  in a view struct (`DuelCardB15`), not `*(unsigned int *)c` with a mask (mwcc reuses the load). The maximum is
  `down = lvl < down ? down : lvl;` (`sltu at; beqzl; move`), not `if`.
- `tz == 0xC || tz == 0xD || tz == 0xB` with separate tests in the original (`beql`/`beq` to the same body) = `switch`
  with `case 0xB: case 0xD: case 0xC:`; the `||` becomes `addiu -11; sltiu 3`.
- `(int)t >> 16 & 0xFFFF` gives the original's `ext x,16,16` (`t >> 16 & 0xFFFF` with `t` unsigned gives `srl`).
- Tools (not versioned, `build/tmp/req2/` of the `req2` worktree): `hill.py` (greedy descent over the order and type
  of the declarations, one TU per round) and `batch.py` (replaces a stretch with N variants, all in one TU).
Still in asm: `duel_req_move` (19: ti/sp swapped), `duel_req_move_card` (25: scheduling after the call),
`duel_req_swap_zones` (the original recomputes the address of zone A and keeps bo on the stack; mwcc 219 does CSE: 7
fewer instructions), `duel_req_host_3b_table` (7), `duel_req_end_turn` (15): no order/type/shape changed it.

## `return 0` out of line and `if (x == y) { ... }` (round 8, `ai_08811BDC.c`)

`duel_08811BDC` (4.5 KB, 60 cases) and `duel_08812DBC` matched by correcting the **shape of the returns**, not registers:
- `bnel x,y,end; move v0,zero` (likely straight to the epilogue with the `0` in the delay) is a test whose `return 0` is **out of line**:
  `if (ap == q) { ... } return 0;` (or `break` up to the final `return 0`), not `if (ap != q) return 0;` (this one gives
  `beq; nop; b end; move v0,zero`). The body of the `if` does not end with its own `return 0`: the internal failures fall into the
  `return 0` after the `if` (`bnez; nop` to it; only the first branch takes the copy).
- `beqz; nop` to the **final** `move v0,zero` of the function = `break` of the `switch` up to the common `return 0`.
- Test with `return 1` as a dead block after `b next` = `switch (f()) { case K: return 1; }` with a single case.
- `if (a || b) return 1;` when the `beqzl` of the first test copies the `li v0,1` of the second's block.
- `sltu`/`xori` of `return f() != 0` / `return x >= K` outside the delay slot of the `b end` (mwcc joins the neighboring `return 0` into the
  same `b`): write `if (f() != 0) return 1; return 0;` — mwcc still generates the `sltu`, but in the delay slot.
- Materialized `&&` (`xor; sltiu; beqz; sltu`) and `beqz v0,end` reusing the 0: `i = a && b; if (i) i = !f(); return i;`.
- `if (!c) {A} else {B}` when the original puts the `!c` branch first and a common stretch after both (`case 0x1316`).
- **The order of the declarations** decided the `$s` again in a large function: 400 random permutations of the first 8
  (`direct, atk, pl, tz, tv, ap, az, tp`) took 142 words to 11; the last 11 were `a >= b` × `b <= a` (`slt at`).
- Constant count: `t = dv + t` with the result in a new `$` = new variable (`n = dv + t; if (av <= n) t = n - av;`).

`duel_ai_atk_update`: the flags (`f0/f6/f7`) and the `mode` are read through the symbol `duel_w_08914A2A` (`lbu 18986(v0)`), not
through the base `a`; the event codes are assembled with masks (`(q << 31 & 0x80000000) | (kind << 25 & 0x7E000000)`, the
slot id `& 0xFFFF` instead of the compared constant, `kind` instead of the constant 8/6 that the `if` guarantees).
## Round 8 idioms (BOOT: ehf.c, menu_draw.c, cardinfo.c, cardlist.c)

| No original asm | Source |
|---|---|
| `andi a0,sX,0xFFFF` before **each** call, with no extra register for the u16 copy | `int` parameter in the function and prototype of the callee with `unsigned short` (`lYgSys_PerfectDetail_DrawAOCGPack` → `lYgSys_PerfectDetail_GetOCGPackName(unsigned short)`); a u16 local or `(unsigned short)p` costs one extra `$s` |
| `addu` with the operands swapped in a sum of fields + globals | break into `mw = a + 2 + b; mw += G1; mw += G2;` (mwcc reassociates the whole expression, parentheses do not change it) |
| search pointer reused as the data pointer in the same `$t` (`addiu t1,t1,2`) | reuse the variable: `k += 2;` instead of `pa = k + 2` (`lEhfDraw_GetAnimMatrix`) |
| `b exact; move t1,t2` right after the test | `if (!(*lo < f)) { k = lo; goto exact; }` (assignment inside the branch, not before) |
| `slt at` in a test that the C gave a temporary | invert the comparison (`*hi <= f` instead of `!(f < *hi)`), the `$at` rule of the table above |
| `lwc1/swc1` matrix copy in groups of 3 inside a loop | 16 assignments `g2[i] = m[i];` (a struct with `float[16]` gives a `lw/sw` loop) |
| `bc1f; nop; lui; mtc1; swc1` (unconditional write) | `d->s = d->s == 0.0f ? 1.0f : d->s;` (with `if` or a local it comes out `bc1fl` with a copy) |
| field read once, saved and used (`lw; sll; sw saved`) | local: `c = d->color; it->saved = c; d->color = lerp(c & 0xFFFFFF, c);` |
| `beqzl x; li K` / `b; subu` / `subu` | `cw = x != 0 ? x - mw : K - mw;` |
| `add.s` grouped as `k + (a + b)` | write the parentheses: float addition is not associative (fidelity bug in `ygBasicWindow_Draw1Window`) |

Also: a `static` helper defined earlier in the same `.c` (`EhfGeom_DetMatrix`, `lEhfDraw_GetAnimMatrix`) makes the caller keep
`$a`/`$t` across the `jal` (see `docs/build.md`); when an asm still calls it, the line in `symbols/` takes
`type:func static`. Unresolved family: dead copy of the target in the `u32 → float` (`bltzl; srl` with the `srl`
of the original kept after the `b`) in `YgSys_CardDetail_Raw_DrawScrollArray`: mwcc 219 removes it in that function, although it keeps it in
`lEhfDraw_GetAnimMatrix`.

## Round 9: dk_/ds_/dt_/sc_ family and `tools/find_twins.py`

`python3 tools/find_twins.py` lists the twins between modules (identical masked words, `=`; or, for functions in the queue,
≥ 90% equal to one that already matches, `~`; `--ratio 0.85` widens it, `--all` also shows groups of the queue only). With the
group at hand: take the closest copy as the model, compare the sources of the others with `sed` swapping the prefix and apply the
same substitutions (the four `*_draw_detail` and `*_sort_value` matched this way).

| No original asm | Source |
|---|---|
| `addiu v1,cols,-1; addu v1,count,v1` | `(count + (cols - 1)) / cols` (mwcc does not reassociate `count + cols - 1`) |
| `y + q` first, then `- h / 2` | `y = y + hh * r / rows - h / 2;` (with `y += ...` the subtraction comes first) |
| `bXX; nop` from a test and from the inner `default` to the same `li v0,K` at the end, and the first (`b end; li K`) with the copy | `switch (x) { case 8: ...; break; default: goto none; }` and `default: none: v = K;` in the inner `switch` (`*_sort_value`) |
| `case 0` of a `switch` that ends in `return 0` with `beqzl; move v0,zero` and the inner `default` `b; nop` | `break` in place of the case's `return 0` (falls to the common `return 0`: `dt_press_update`) |
| fields of a small table each loaded with its own `lui` (no common base) | the table is `const` (`.rodata`, `// @rodata`): `dt_text_icon_spr` like `fmsg_cursor_spr` |
| `or v1,a2,v1` with the ternary of the columns as the 1st operand | without the `view` local: both expressions directly in the argument (`*_set_mode`, loop 1) |

When promoting a function with a dense `switch` (`sltiu; lui; addiu; jr`), the jump tables go to the object's `.rodata`:
declare `// @rodata` covering them (the two tables of `*_draw_detail` stay together, the one of the 2nd `switch` first).
Open (all the copies with the same cause): `*_draw_info` (3 words: `list` in `$s1` in the original, here it splits
`$s0` with `r`), `*_draw_rows[_small]` (12: the original loads `row_w` after the join of the ternary of `DK_ENT`),
`ds/sc_input_move` and `dk/dt_flight_undo` (3–5: side 0/1 with `bnezl; li 1; move zero`, mwcc 219 makes an `sltu` or
inverts the branch); `*_set_mode` matched in round 11 (the panel pointer before the writes in the 2nd loop).
## Round 9 (libtitle, libcharalist, librecipe_viewer): returns, counters and copied parameters

Matched `title_newgame_update`, `tfd_adhoctop_init`, `tfd_duelinfo_draw`, `tmenu_update`, `cl_costume_anim`,
`cl_draw_number`, `rv_build_list`, `rv_fill_grid`, `rv_apply_select`. Idioms:
- **`case K: return;` or `case K: r = -1; goto done;` in an inner `switch` → `case K: break;`** when the code after the `switch` does the
  same. With `break` mwcc *moves* the body into the delay of the `beql` (it disappears from the target); with `return` it
  *copies* it and the neighboring `b`s carry copies (`li a0,1`, `li v0,-1`) that the original does not have. A test that jumps to the
  `return K` block of the `default` (and not to its own `return`) is a `goto` to the label inside `default:` (`tmenu_update`:
  `if (mode != 1) goto dflt;`). A one-instruction change at the top shifted 315 words.
- **Reused counter**: the 2nd loop of `tfd_duelinfo_draw` and the last one of `rv_build_list` use the function's `i` (created
  first), not a block counter of their own; an `int i` in place of `unsigned int` solves `bgez`/`sltu`.
  The inverse also holds (`tmenu_update`: `int i, k, found;` in the block of each search; `tpanel_draw_split`: new counter
  declared before all the others in the tabs loop, 114 → 39). `build/tmp/tcl/loops.py` (`tcl` worktree) does the descent.
- **Coordinate as induction**: `x2 = 0xA6 + i2 * 0x3C` inside the loop (mwcc creates the induction in the preheader, after
  the guard test) instead of `x2 += 0x3C` in the `for`; and `ps->card[i]` indexed instead of its own pointer.
- **Parameter copied to a local** (`move sX,aY` after a zeroing loop, not at entry): `cx = x; v = n; if
  (v > 999) v = 999;` (`cl_draw_number`).
- **Argument value that also goes to a field** (`move t0,zero; sw t0,268(a2)` with `t0` = the 5th argument):
  `deck = 0;` before the writes and the call with `k->deck` (forwarded from the write), `tfd_adhoctop_init`.
- **`ptr = &arr[i]` declared before the other locals of the loop** (`RvEntry *e = &c->main[i];` first) when the original
  computes `e + 2` in a `$s` before the 1st use (`rv_fill_grid`); `RvPos *p = &rv.pos[t]; p->top + p->cursor` when the
  original reads the two fields through the element's base (`rv_apply_select`).
- **List entry without the inline**: `cl_entry()` (inline with two `return`s) leaves the result in the lower `$s`; the
  computation in a block (`if (i >= cl.count[t]) e = 0; else e = &cl.list[t][i];`) gives the original's order.
- `x = (b = &tab[set])->campo` inside the test when the original loads the global compared before computing `b`.
- Promoting a function with a dense `switch` requires the table's `@rodata`: `title_newgame_update` (0x0882AD1C) and
  `tmenu_update` (0x0882AC40) shifted the whole module until they entered the header.
No shape found (registers/scheduling): `tcfg_draw` (229: the two `li 1` hoisted, `found = 0` in the delay, the copy of `rows[]` in pairs), `tpanel_init` (2), `ll_move_grid` (6), `tfd_main_text` (8: `y + 16` before the `move a1`),
`rv_draw_grid_cursor` (9), `tut_script_preload_faces` (8 after `int i` before `done`: the `!done` after the increment of `tut_pc`), `tdl_rules_draw` and `ttab_draw` (the original uses `beqzl` for the next instruction with the body
in the delay; the 219 gives `bnez; nop`), `tfd_chr_copy_draw` (the 219 joins the equal `case 2`/`case 3`), `tfd_regulation_select`
(constant 1 in a register compared with `slt`).
## Round 9 (libfield: PDA screens, `fld_scene_frame`, `fld_cell_marked`)

| No original asm | Source |
|---|---|
| mask assembled at run time (`move v1,zero; ori 1; ori 2; ori 4; sw`) that mwcc folds into `li 7` | `|=` directly on the struct's field: `s->padac[2] = 0; s->padac[2] |= 1; …` (the dead stores disappear after the folding; a local does not work) (`fld_scene_frame`) |
| arguments kept in `$s` (`(x + 9) << 6`, `480 - …`, `rows + i`) computed **after** the `jal` of the last call-argument; mwcc computes them before | the call's result in a block temporary and the arguments afterwards: `{ unsigned short *t = YgSys_GetStrFromResource(…); lw = …; lx = …; YgFont_PrintLine64(lx, …, lw, t); }` (`pda_draw_status`, `pda_draw_options`: from ~450 to 0 words with this and the item below) |
| loops with several induction variables (`x + i*K`, table pointer, `i*2`) only after the entry test | write the expressions as functions of the counter (`x + 3 + row * 0x36`, `pda_tab_names[i]`) and let mwcc create the induction variables; with commas in the `for` they come out before the test (`pda_draw_calendar`, `pda_draw_tabs`) |
| `$s` of counters swapped in nested loops | swap which variable is the outer and which the inner counter (exhaustive search of the 4 choices per pair of loops); an own `tx` in the block of a loop puts it below the induction pointers |
| `i*2` kept as an induction variable and `+ 2` added at the use (the C gave the induction variable `i*2+2`) | `n <= (int)(i * 2 + 2u)` / `d = i * 2 + 2u - n` (`pda_draw_tabs`) |
| byte offset as an induction variable and `base + desl` at each turn | `(FieldCell *)((char *)b->cells + (unsigned int)(i * 4))` (signed reduces to pointer, with `sizeof` it redoes the `sll`) (`fld_cell_marked`) |
| function return without `andi 0xFF` | check the return type of the definition: `fpda_cal_day` returns `int`, the local prototype said `unsigned char` (fidelity bug) |
| `lh/lh/sh/sh` copy of a global of 2 halfwords to the stack, the global at the start of `@data` | view struct: `PdaText2 t = *(PdaText2 *)pda_times_text;` (an initialized local puts the template at the end of the object's `.data`) |
| `ty = y + 0x17` in the delay of the next `jal` | the assignment right before the command that uses it (after the source calls), not before them |
| `(x + 9) << 6` repeated and `tx` in the same `$s` | `tx = x + 9; if (i >= 2) tx += 7;` (not `tx = x + 0x10`) |
| data pointer (`gim`) and `list` with `$s` swapped | declare the initialized local last |

Unresolved: order of the `sw` of the stack argument against a `move` of argument (`fbm_icon`, `fld_digits`: 2
words, both in opposite directions); `move a0,v0; jal; nop` before `fld_voice_play` in `fld_scene_update` (1
instruction, shifts the rest); constant 0.5 in `v1` instead of `v0` (`fld_scene_input`); dead copies `li s4,18`/`b; nop`
of `fbm_draw_marks` (the "copy × moved" family); `fld_dir_vec` (`lui` of `field_dirs` before the `sw ra`, but the table is
used by two functions, so it is not a function `static`).
## Round 9 (libduel_draw outside `dd_fx*`)

| No original asm | Source |
|---|---|
| local filled after several calls (zeroing `sb` loop in the middle of the function), but at the **top** of the stack | open a block at the point of initialization with that local declared **first** and all the other locals and the rest of the function inside it (`dd_coin_tex`/`dd_die_tex`, `dd_sel_draw_item`); mwcc does not accept a declaration in the middle of the block |
| `mul.s fd, resultado, const` with the constant reloaded at each use | inline `static inline float dd_dice_mul(float x, float k) { return x * k; }` called with the literal (a local `k` is propagated) |
| `lb` (not `lbu`) rereading a byte of a 1-bit bitfield | the bitfield's base type is `signed char` |
| `and; sltu v0,zero,v0; bnezl v0` (the bit materialized as 0/1 before the test) | `if (((*flags & bit) ? 1 : 0) == 0 && ...)` (`dd_cue_*`) |
| field loaded before the previous argument (a global) in the call | cast `(unsigned int)campo` in the argument (`dd_card_ready_m/h`, `dd_ev_attack_done`), the parameter-type rule of round 7 |
| `beqzl` with the copy of `move v0,zero` and the last test `beqz; nop; b; li 1` with `move v0,zero` separate | direct `return` in each case and a common `return 0;` at the end, with the equality tests inside `if (a == b) { ... } else { ... }` (`dd_sel_cmp_*`) |
| flag kept in a `$s` and always written (`move s0,zero` in the delay, `li s0,1`, `sw s0`) | `hl = 0; if (A == 0 \|\| B == 0) { } else { hl = 1; } g = hl;` (`&&` or a nested `if` become `sltu`); it was a logic bug: the draft only wrote the 1 (`dd_board_piles`) |
| `beql first,head` to the `switch` and soon another `beq first,head` to skip the loop | `if (first != head) { for (o = first; o != head; ...) }` |
| "card = 0" block shared between two distant tests | `if (!(t < dur)) { if (b5) break; if (A && B) break; } card = 0; break;` |
| stack locals in another order | declare in the top-down order of the original (`float sc[3] = { s, s, s };` with the initialization before the test `n <= 0` in `dd_board_pile`; `up`, `target`, `fwd` in `dd_camera_from_anim`); 8 bytes of slack above a vector `char opts[0x60]` = `__attribute__((aligned(16)))` on it (`lpc_panel_2d`) |
| loop pointer with the field offset in the `lw` (`lw s0,32(s1)`, `addiu s1,s1,4`) | the pointer walks through the struct: `DdTasks *g = &dd_tasks; ... g = (DdTasks *)((DdCard **)g + 1)` and `g->glow[0]` (`dd_glow_all_off`, `dd_mark_all_off`) |
| `move s1,v0` of the 1st result and the 2nd in another `$s` | two variables: `dl = f(dl, ...); list = g(dl, ...);` (`dd_sel_draw_item`) |
| `c->cur` loaded before `c->speed` in `1 - MIN(MAX(cur, 0), speed) / speed` | the clamped value in a block local before the conversions: `{ int v = MIN(MAX(c->cur, 0), c->speed); k = 1.0f - (float)v / (float)c->speed; }` (`lpc_panel_2d`) |
| `near < 1.0f ? 1.0f : near` with the result in another float register | ternary instead of `if (near < 1.0f) near = 1.0f;` |
| `c.lt.s; bc1tl → epilogue; move v0,zero` followed by bit tests with `bnez` to a common `return 0` (the C gave the float materialized as 0/1) | a single `if (o->t < o->dur \|\| o->a7 \|\| o->b0 \|\| o->a6) return 0;` (`dd_cobjs_idle`) |
| `move s5,v0; beqz s5` (assignment separate from the test) and `beqzl first → epilogue; lw ra` / `beqz last; nop` | `o = f(); if (o != 0) {...}` instead of `(o = f()) != 0` in the `&&`; the rest inside `if (first != 0 && last != 0) {...}`; `if (first == 0) first = o;` before `last = o;` (`dd_cobj_gather`) |

Families with no shape in this round:
- **Inner loop with the test at the top kept** (`slti at,z,16; beqzl` before the body, the outer one rotated without
  an entry test, and the inner index without strength reduction): `dd_cobjs_update`, `dd_cobjs_busy`,
  `dd_cobjs_counters`, `dd_counter_tick`, `dd_zone_anim_update`, `dd_zone_anim_busy`, `func_08822520`, `func_08822B90`, `func_08822C2C`. mwcc 219 always removes
  the entry test of the inner loop (`z = 0` known); `while`, `do`/`if`, `for (;;)`+`break`, `z = 0` in the
  increment of the outer, inline, types of `z` and `opt_*` pragmas tested. Probably a difference of the compiler build.
- **`bnez v, body; nop; b epilogue; nop`** in the 2nd test of `if (!a && !b) return;` (`dd_voice_enable`,
  `dd_info_hide`): the 219 inverts it to `beqz v, epilogue`; `goto`, `do { break; } while (0)`, `switch` and nested `if`
  tested.
## Round 9 (BOOT: postfx.c, efs.c, cardlist.c, font_tags.c)

| No original asm | Source |
|---|---|
| parameter with the **lowest** `$s` (created last), the others in order | parameter `void *in` copied to a typed local: `EfsInst *inst = in;` (`Efs_EfScrCreate`, 28 → 0); with the same type in the parameter nothing changes |
| new values of a block in the `$s` of parameters already dead (`ty` in the register of `y`, `x - scroll` in that of `mask`) | new variables declared in the block (`int sc, sx, ty;` in the `if` of the rolling name), instead of reassigning the parameter (`lYgSys_CardDetail_DrawCurrentStatus`, 72 → 0) |
| second loop over the same vector with `i`/`pos` and `id`/`s` swapped | the loop's pointer in its own block around the `for` (`{ int *pos2; for (...) }`) and `int id2;` as the **first** declaration of the function (`YgSys_CardDetail_Draw2_WithPosition`, 47 → 0); the local vector's model leaves the object: delete the global the asm used (`cardlist_pair_init`) |
| `edram + fb` computed right after the call in a `$s` (`addu s6,s0,v0`), not at the use | `frame = edram; frame += (*EhGe_GetInfo() & 1) ? 0 : 0x88000;` (`frame = edram + fb` and the whole ternary are folded into the use); addresses of the vertex tables in locals assigned before the call (`Effect_Outline_InnerDraw256/b`, `lEffect_Outline_DrawCore`) |
| `move a0,sX` with the raw `u16` for a callee and the `andi` only in the test | local K&R declaration `int lYgFont_IsThisRequireToBeTop();` inside the function (the header's prototype masks and mwcc joins the test's mask with the argument's) (`lYgFont_PrintRuby`) |
| load of the 4th argument before the 2nd (`lw a3,12(s0)` before `lw a1,4(s0)`) | parameter type in the local prototype: `unsigned int slot` instead of `int` reordered the loads (`lYgFont_OpBufFlash`, 7 → 2) |
| `s6 = f + i*16` and `s0 = s6 + off` at each turn | index loop with `c = &f->cmds[i];` in the body, not an incremented pointer (`lYgFont_OpBufFlash`, 273 → 7) |

Automatic search: generate whole variants of the function (declarations in blocks, renamings, orders) and compile
all of them in a single TU in batches of 200 (`perm_decls.py --alts` overflows the argument limit with more than ~1000
variants; the script `build/tmp/boot2/alts.py` from the boot2 worktree reads the variants from a JSON). 1100 variants of
`YgSys_CardDetail_Draw_WithPosition` (subsets and orders of locals moved into a block) in ~3 min took 14 → 5 words.
## Round 9 (`duel_draws.c`, `duel_result.c`, `effects_0886AAB4.c`, `effects_088B7D94.c`, `field_active.c`)

| No original asm | Source |
|---|---|
| loop counter in a `$s` **above** a parameter copied in the prologue (`move s3,a2` and the counter in `s4`) | the loop uses the **unused parameter** as its counter (`for (b = 0; ...)` in `duel_088B94F4(p, b, c)`): parameters are created before the locals |
| event uid recomputed at each call after being written to the event (mwcc reuses it) | `ev.uid = CARD_UID(*(DuelCard *)c);` (the cast breaks the CSE); `id` fields read through the base (`duel.players[p & 1].zone_d[i].id`) when the original uses `928(s1)` (`duel_088C5E78`) |
| `addu v1,rec,i; sb a0,0xA0(v1)` without an induction pointer | `*(unsigned char *)((unsigned int)rec + i + 0xA0) = 1;` (the form with `[]` becomes an induction pointer); `for (i = 0, best = rec; ...)` puts `i = 0` before the copy (`duel_records_update`) |
| induced pointer and a local swapped in `$s` in a loop per player | without `pl = &duel.players[q & 1]`: `duel.players[q & 1].field[z]` directly; `1 << (z + q * 16)` instead of an own `bits += 16` (`duel_0886B6B8`) |
| `beql id,K → body; b next` inside a loop | a single-case `switch (f(...)) { case K: ... }` (also valid inside `for`) |
| argument loaded before the constant of the delay (`srl a3; jal; li a2,K`) | K&R prototype in the block: `extern int duel_slot_effect_with();` (`duel_088C4864`) |
| redeclaration `unsigned int p;` in a block identical to the function's | delete the block's: the new variable changes the coloring (`duel_count_active`) |
| loop `$s` swapped in many functions of the queue | greedy search per loop (`build/tmp/misc/greedy_for.py` from the `misc` worktree, not versioned): rename the counter/variable of each `for` to a new one (top, end of the declarations or block around the loop), only when the variable is assigned before being read in the loop and is not read after it |
## Round 9 (`ai_*` of libduel_eng): constants the original does not fold, loop counters, stack positions

Matched `duel_ai_atk_update`, `duel_0881657C`, `duel_08816A74`, `duel_0880DC1C`, `duel_0880E690`, `duel_0880C60C`, `duel_08827DA4`,
`duel_08828740`. New idioms:
- **`r |= a; r |= b;` in separate statements** (`duel_08827DA4`, `duel_08828740`): mwcc folds `r = r | a | b` (and
  `r = 4`) when `r == 0` is known, but does not fold `r |= x`. When the original has `or v0,s1,s0; or s1,v0,s5` /
  `ori s1,s1,4` on a path where `r` can only be 0, the source was `r |= a; r |= b;` / `r |= 4;`.
  `#pragma opt_propagation off` also reproduces it, but it is not necessary. In the `case`s that return, `if (c) r |= x; return r;`
  gives the original's `or s1; move v0,s1; b; nop` (with `{ r |= x; return r; } return r;` mwcc merges into `v0`).
- **u16 value masked after the test** (`andi s7,a1,0xffff` right after `beqz a1; nop`): the id goes through an
  `int` (`faceup = slot.card.id; if (faceup != 0) { id = (unsigned short)faceup; ...`) with `id` declared `int`; with
  `id` u16 mwcc re-masks each use.
- **Zone of the index without CSE with the event's**: `field[(unsigned char)a->zone]` in the index and `ev.zone = a->zone`,
  with `p` assigned inside the index (`duel.players[(p = a->player) & 1]`), separated `z & 0xFF` from `a->zone` as in the original.
- **Stack position of a local whose address is taken**: `*(unsigned short *)&atk` puts `atk` at the top of the locals area; the original
  had it at the bottom of everything: it was `(atk & 0xFFFF)` (mwcc rereads the spill with `lhu`).
- **Creation order in the inline**: the `$s` of the inline key of `duel_0880DC1C` matched with `int i;` before the other
  locals and the parameter copied to a local (`int zz` → `int z = zz;`): parameters are created before the locals.
- **Same inline twice with different `$s`**: in `duel_0880E690` the second `duel_ai_view_refresh()` only matched
  when writing both loops in the function with the **same** variables `q`/`t` (joined live ranges change the coloring).
- **`if (x < 0 || duel_rand(2)) x = i;`** instead of `if (x >= 0) { if (rand) x = i; } else x = i;` (`bltzl` to
  after the assignment + `move; b; nop`), and `if (keep) return -1; return other;` (`duel_08816A74`).
- **Struct copy with scalar fields**: `duel_0880C60C` copies `duel_special` with `lw/sw` in the first 11
  fields (scalars in the original; an `int[2]` comes out `lwc1/swc1`), a loop for `act[2]` and `lwc1/swc1` for the
  small arrays. A view struct with the fields in the original's form only decomposes if the copy is from a **global**
  (`extern DuelSpecialCopy duel_special_save;`, alias in `symbols/`); through a pointer (`*(T *)&g`) it comes out as a block copy.
- Loops: `for (i = 0; i <= 4; i++)` (`slti at`), `pb` assigned in the `for` (`for (i = 0, b = pb = p << 4; ...)`) so that the
  `sw` of the spill comes out after `i = 0`, and the descent by loop counters (a new name per loop/player).
- `duel_0880C60C` also: `forced = 0;` after the copy (not in the declaration), `n = g->dmg_opp > 0; if (n == 0) n =
  g->won > g->lost; g->ok = n;` (the common `sw` with `bnezl` + copy), fields of `st[p][z]` without a pointer, `atk > def`,
  `level <= 4`, the order of the `case`s by their bodies and `(int)` in the `+=` of a field for the order of the loads.
- Jump tables of a file that comes out whole from the asm: the two tables of `ai_08827DA4.c` are contiguous
  (`@rodata 0x08907908-0x08907940`); with only the first one, `make check` reports the `.data` shifted.
- Still in asm: `duel_0880C15C` (16 lines: mwcc schedules `tz * 44` and the player's `mult` before `(1 - p) * 220`;
  swapped operands, line pointer, flattened index and `ZSLOT` do not solve it), `duel_ai_sum_088239EC` (875 against
  846 instructions: the original rereads fields of `a` (`lbu 0(s0)`) after calls/writes that the current C reuses,
  besides the dead copies of the `?:`), `duel_08817598` (not tried).
## Round 10 (BOOT, libdeck, libstory, libtitle): creation order also by assignment and by use

| No original asm | Source |
|---|---|
| loop counter and pointer with `$s` swapped only in the 2nd and 3rd loop of a series of blocks (`dk_deck_load`) | `dst` and `i` **of the function**, shared by the blocks, and only `id` in each block (`DkList *dst; unsigned int i;` at the top, `dst = &dk_lists[k];` in each block) |
| `li` of a constant in the delay of a `bnezl` (mwcc gives `bnez`) | initialize the local **after** the first test (`int i; if (day > 99) return 0; i = 1;`), not in the declaration (`lYgSys_Lv2Exp`) |
| locals initialized in the declaration with `$s` higher than expected | declare without initializing, in the order of the `$s` (from the highest to the lowest), and assign after all the declarations (`st_mail_open`: `int k;` first, `p = st_mail_find(id) + 10;` later) |
| induction variables (`x+8`, `x+10`, `x+0x22`, table pointer) in a different order | mwcc creates them in the order of the first use in the body: `x = i * 0x74 + 0x22;` between the 2nd call and the access to the table (`tfd_adhoc_pass_init`) |

Search: `build/tmp/bootdeck/alts.py` (bootdeck worktree) compiles whole variants of a function in batches of 150
in a single TU (header = the `.c` without `NON_MATCHING`); `greedy.py` does the greedy descent moving each declaration
(top, another position, block marked `{BLK}`): `movie_play_simple2` 35 → 20.
No shape: `lYgFont_OpBufFlash` (2: `n * 32` in v1), `YgSys_CardDetail_Draw_WithPosition` (3, scheduling of the arguments),
`Snd_StopAll` (1: `bne v0,s3` with swapped operands, types/orders/shapes tested), `*_draw_info` (3, `list` and `r`
split `$s0`; declaration order, `r` in a block, inverted branches tested), `vm_skip` (10: `depth`/`ca` swapped,
3600 variants), `Sndi_PlayGo` (43, the greedy descent does not touch it).

## Round 10 (small twins: libshop, libtutorial, libfield, libcharalist)

Matched `shop_msgwin_draw`, `tut_text_draw` (shape of `dt_text_draw`), `fmsg_create` (`dt_text_build`), `cl_draw_portrait`
(`dmgr_pt_draw_chr`), `pda_draw_frame`, `fdate_draw`, `fld_bg_draw`, `shop_glow_super`. Idioms:
- **Icon table `const` even in a module without `.rodata`** (`tut_text_icon_spr`): each field with its own `lui` only comes out of a
  `const` object; in the gmodules the object's `.rodata` comes right after its `.data`, so the table at the end of `@data` serves.
- **Stack positions of local structs**: mwcc groups by alignment; a `{ Vec3; int w; }` without `aligned(16)` goes
  after the `Vec4`s (`fld_bg_draw`). With the same alignment, the order of the declarations decides (`perm_decls.py`).
- **`$f` swapped in `240 - w * 0.5f`**: the width in an `int` local before the conversion (`fdate_draw`).
- **Arguments `u + 8`/`v + 8` after `x + 8`/`y + 8`**: reuse dead locals (`rx = u + 8; by = v + 8;`) (`pda_draw_frame`).
- **Counter per inner loop** declared in the block of the outer loop, after the element pointer (`ShopGlowOrb *o = …; int jb;`):
  it solved the `$s` rotation of the three loops of `shop_glow_super` (search in `build/tmp/twsmall/gl.py`).
- Care with an unanchored `sed` when changing an argument: `ygBasicWindow_GetWndStringRect(&m->menu, d, …)` appeared in three other functions and
  broke two that matched (the `check_file` reports it).
No shape: `fld_scene_update` (`move a0,v0; jal; nop` of `fld_voice_play`), `fld_chr_draw_model` and `fclk_time_draw` (order of
two `lw` of neighboring arguments, 4 words), `pda_draw_tabs` (4: `bne`+`b; li` against `beql`).

## Round 10 (`engA`: libduel_eng, functions at 99% fuzzy)

Matched `duel_08865658`, `duel_0884E02C`, `duel_0888293C`, `duel_088C914C`, `duel_0880FFAC`, `duel_088C7954`,
`duel_0888B434`, `duel_088B6A04`. Almost all were `$s` swapped that no declaration order solved:
- **The `int` × `unsigned int` type of a local decides the coloring** even without changing any instruction: `int p` in
  `duel_08865658`, `int id` in `duel_0880FFAC`, `int q` in `duel_088C7954`. When permuting the declarations does
  nothing, vary the types (one local at a time) and then **types × orders together**: `duel_0888B434`
  (`int z0` + order) and `duel_0888293C` (`int z`, `int qz` + order) matched only in the combination.
- **Parameter not used as a counter** (idiom of round 9) also in the three loops of `duel_088B6A04(p, b, mode)`,
  with `b` `unsigned int` in the definition (the `sltu` of the test).
- **`ZSLOT` with `sz`/`sp` of a block** in a `case` that falls into the next: `case 6: { unsigned int sz = …, sp = …;
  if (ZSLOT(sp, sz)->card.id != K) break; }` (`duel_088C914C`).
- **"Strange" argument register for a global** (`lw a2,duel_w_08919650` used in a `switch`): the
  next call receives this value as an extra argument. `duel_0884E02C` called `duel_088348BC(0, p)`
  without the 3rd argument (zone) — a logic bug; the same call without an argument is in `chain_prompt.c`.
- **Inner `switch` whose `case`s jump to a common `b`** (without threading to the end): the outer `case` ends in
  `return;` instead of `break;` (`duel_0884E02C`). When promoting a dense `switch`, the table's `@rodata`.

## Round 10 (`libduel_eng`: near-matches)

Matched `duel_req_move`, `duel_088CFBA4` (counter `q` and player `v` in case 0x150E, as in 0x12BE), `duel_088B1854`, `duel_0880A54C`, `duel_088B0C88` and `duel_req_088D31F0`. What solved them:
- **Scan of the position of 1 or 2 declarations** (`duel_req_move`, 19 → 0): moving only the two swapped variables
  (`ti`, `sp`) to all the positions of the list (N² variants in one TU at a time, seconds) found the order that the search
  of complete permutations did not find (`sp` first, `ti` right after `tp`). Cheap; try it before permuting everything.
- **Counter reused from another loop** (`duel_088B1854`: the `k` of the uid loop becomes `q`; `duel_req_088D31F0`: the
  loops on `z` start using `i`, and `z` disappears): the descent of names per loop (`ren.py`) includes "rename to an
  existing local that does not appear in the loop".
- **Missing argument** (logic bugs): `duel_088348BC(0, p, duel_w_08919650)` in `chain_prompt.c` (the `a2` of the
  difference was the zone compared in the `switch`; `duel_end.c` has the same call with 2 arguments) and
  `duel_slot_ef098(p, z, a->id)` in `ai_util.c` (a K&R prototype hid the 3rd argument). A difference in `a2`/`a3` of a
  "swapped" register just before a `jal`: check the number of arguments before changing registers.
- `case A: case B: v += 500; break; case C: v += 500; break;`: the original had the three labels in the same body.

## Round 11 (`engC`: libduel_eng, near-matches)

Matched `duel_0880ADF4`, `duel_0882AAA0`, `duel_08830E94`, `duel_0886268C`. Idioms:
- **Global that is a field of `duel`** (`duel_08830E94`): the original reread `duel_w_0891968C` after the `sh` into
  `duel.unk3832[k]`; mwcc only stops advancing the load when both accesses are to the same object. That address is
  `duel + 0x3830` (`duel.unk3830`): use the field. It is worth checking `address - 0x08915E5C` of every global of libduel_eng
  that falls inside `Duel` when a load rises above a store.
- **Local pointer to a field × repeated expression** (`duel_0880ADF4`): `unsigned int *n = &…n_hand` gave swapped `$s` in any
  order/type (3840 variants); `duel.players[q & 1].n_hand` in both loops (mwcc's CSE) matched.
- **`(c ? 1 : 0) + 1`** instead of `(c) + 1` changed the coloring of a temporary (`duel_0882AAA0`).
- **`ZSLOT` with `sz`/`sp` of a block** in a `case` that only uses the zone for the address (`duel_0886268C`).
- Batch search: `build/tmp/engC/varb.py ARQ FUNC VARIANTES` (engC worktree, not versioned) compiles hundreds of
  whole variants of the function in a single TU (header = the `.c` up to the function) and gives the differing words of each.
No shape (round 11): the family "bit counter × slot pointer" (`duel_min_order`, `duel_find_effect_card`,
`duel_count_id_flag18`, `duel_count_monster_active`: order/types/block/explicit pointer/`ZSLOT`/inline tested),
`duel_wfmt_s`/`duel_wfmt_d` (`dst` and the 3rd parameter swap `$s0`/`$s2`; K&R, `register`, local copies, loop shapes tested),
`duel_08858440` (prologue `lhu` of `a->kind`, like `duel_08856860`), `duel_08863780` (mwcc knows that `v0` is 1 in the `default`),
`duel_piles_swap` (the original adds `sp+24` and `+6` in two steps; mwcc folds it in any tested form), `duel_bonus_calc` (36: 1680
declaration positions with no effect).
## Round 11 (`bfs`: BOOT, libstory, libfield, libshop)

Matched `YgSys_Recipe_SetRentalCardInDuel`, `EhHeap_Create`, `vm_skip`, `vm_update`, `movie_play_simple2`. What solved them:
- **Counter from another loop reused** also in `$a`/`$t` (not only `$s`): the three deck loops use the `k` of the partners'
  loop and `j` disappears (`YgSys_Recipe_SetRentalCardInDuel`; order/types of declaration changed nothing).
- **`x - x` that the original does not fold** (`subu v0,a0,a0`): the copy goes through `+ 0` (`h = (Heap *)((char *)mem + 0);
  h->pad = (char *)h - (char *)mem;`); `h = mem` or a chained assignment fold to 0. A 6-bit bitfield written with
  `li 252` without the registers of `0x3F`: `h->pad = -1` (`EhHeap_Create`).
- **`default:` first in the inner `switch`** with `return K` (`vm_update`); the `@rodata` of the outer `switch`'s table
  can fall into an ownerless `data_N` (before `@data`): declare `// @rodata` and regenerate the config.
- **Missing argument**: `lw a0,reader; beqzl a0` before `jal read_delete` = `read_delete(reader)`
  (definition with an unused parameter). Search for the position of 2 declarations + `(int)mem + es_size` + moving a zeroing
  command (`avc_es = 0;` right after `mem = ...`) took `movie_play_simple2` from 20 to 0.
No shape (skip): `fld_chr_collide`, `fld_player_update` (and `fpt_update`, `fld_draw_add`, same family: the original
divides `q.x / 0.5f` before loading `q.z` reusing `$f0`; locals, inline, pointer, cast, order and `float h` change nothing),
`l_tgMesh_DrawPolyGrps` (7, `d` in v0), `pda_draw_mail_item` (13, `face` in t0, arg 4 = 0 materialized late),
`fld_map_walkable` (5, last test `beqz; nop` + its own `r = 0` block), `lEhGim_PrintChunk` (dead copy of `case 0xFF`),
`lYgFont_GetAndSetCharCodeInChache` (60, `f`/`font` swapped in s1/s5; position and initialization of the declarations do not change it),
`shop_shelf_input` (tests 1 then 2 with the bodies in the same order; no shape of switch/if came close).

## Round 12 (`engE`: libduel_eng, functions at 97-98% never tried)

Matched `duel_0888D74C`, `duel_088C8F04`, `duel_eff_f9c00`, `duel_088766B0`, `duel_eff_fdaf8`. Idioms:
- **`a->player`/`a->zone` directly instead of locals `p`/`z`** (`duel_eff_fdaf8`, 26 → 0): the temporaries (`$v`/`$t`)
  change only this way; mwcc reuses the read of `a->player` up to the `case` that uses it (no calls on the path).
  Types and order of the locals changed nothing (36 identical variants).
- **Own variable for a value from the 2nd half** (`duel_0888D74C`: the uid of `a->idx >> 1` is not the `uid` of the branch
  above; 25 → 5) and a sum with the result of a call in a local (`int c = f(); g(c + uid * 2)` gives `addu v0,v0,v1`).
- **Common return by fallthrough**: `if (f()) { ... }` without an inner `return 0;`, falling into the outer `return 0`, gives the
  `beqz; nop` to the `move v0,zero; b end` block of the original (with the inner `return 0` mwcc makes a direct `beqzl`).
- **`if/else if` without `default`** (`duel_eff_f9c00`): `if (k == 6) { switch ... case 0x7D: ...; return 0; } } else if
  (k == 15) ... return 0;` gives the `b end; move v0,zero` of the inner `switch` and the own `move v0,zero` at the end.
- **Declarations without an initializer + order of the assignments** (`duel_088C8F04`: `next, sp, sz, v, k` declared and
  assigned `sp, next, k, sz`; search in 600 of 2880 combinations of order × type × order of the assignments).
- **Counter reused** again (`duel_088766B0`: the 2nd loop uses the `i` of the 1st) and `case 0xB: case 0xC: case 0x10:
  return 1;` in a single body (the `beql` of the 1st test takes the copy, the others `beq; nop`).
- `duel_088C6BC8` (75 → 54): the unused parameter `i` is the original's `grave`.
No shape: `duel_count_tributes` (3 instructions fewer: dead copies after `b` in the `blezl` at the start and in the
`beql` of `case 0x194C`, and `b; nop` without filling after the `xori`; `else`/`goto`/`switch` in the test at the start
and 5 shapes of the `case` tested).

## Round 12 (`engD`): `bnezl` + `li K` of an early `return K`

When the original does `bnezl …; li v0,K` for a `return K` at the start and mwcc generates `beqz; nop; b; li`, invert the
test and leave the return last: `if (!A || !B || !C) { …rest… } return K;` (`duel_0888BF08`). Other findings: the 5th argument of
`duel_088C87A8` is the player's byte (`duel_088859A8`, it was a logic bug); initialized local tables (`t0[side][k]`) ask for
`// @data` with the models (`duel_tag_slot`).
`bootx`: `- 12U` in `x + 20 + (d + 2) - 12U` prevents mwcc from folding `20 - 12` and reproduces the original's arithmetic
(`shop_shelf_cursor`); in `EhFolder_Destroy`, assigning the auxiliary pointer only after the loop's entry test puts
the entry pointer in the delay slot of the first branch.

## Round 13 (`engF`: libduel_eng, functions at 95-98% never tried)

Matched `duel_088ADF28`, `duel_088ABE60`, `duel_hand_add`, `duel_088CA184`, `duel_088C28A4`, `duel_0888EB8C`,
`duel_0886D828`, `duel_08887B34`. Idioms:
- **`void` that was `int`** (`duel_088ADF28`, 19 → 0): `li v0,1; sh v0,…` at the end (and `v0`/`v1` swapped in the whole body)
  is `a->w[0] = 1; return 1;`; the return value occupies `v0` and also changes the coloring of the `$s`.
- **`if (c != 0 || bit) return;`** gives `bnez c, end; nop` + `beqz bit, body; nop; b end; nop` (`duel_088C28A4`);
  `if (c == 0 && !bit) {…}`, a `switch` with one `case` and nested `if`s do not.
- **Global that is a struct field** (`duel_w_0891525C` = `duel_w_08915258.cards`, `DuelCandList`): with the struct and a
  local pointer (`c = duel_w_08915258.cards; o = c->owner; f(o, c, …)`) the `lui; addiu a1` before the `lbu 1(a1)` comes out;
  through the array's symbol mwcc generates two `lui`s (`duel_08887B34`). The new jump table of the `switch` extended the file's
  `@data` backwards (`0x089117B8`): the object's `.rodata` comes right after the empty `.data`.
  Care: taking a function out of `@asm` requires the functions of the `.c` in address order; `duel_08887ED8` was before
  `duel_08887B34` and `duel_088C9878` before `duel_088C96EC` (`duel_reqs2.c`), which only shows up in `make check`
  (shifted `jal`s), not in `check_file`.
- **Zone before the player in a hand pointer** (`duel_hand_add`): `((DuelPlayer *)(*n * sizeof(DuelCard) +
  (unsigned int)&duel.players[p & 1]))->hand` (the same idea as `ZSLOT`).
- **Test value in a local at the top** (`duel_088CA184`): `unsigned int pb = b & 0xFF;` declared together with `pa`,
  `za`, `zb` (order search) and nested `if`s give the `beqz` with the `andi` in the original's delay slot.
- **`?:` in the clamp** (`v = v > 0xFFFF ? 0xFFFF : v;`) gives `bnez; nop; li` without likely; `atk = f(); v = atk * n / 10;` gives
  the operand order of the `mult`; `p`/`z` of the `if` block fixed the `$s` (`duel_0888EB8C`), and `default:`
  `break;` + `else if` brought the `default` of the `switch` straight to the common `return 0`.
- **`(unsigned short)id` in both calls** (CSE of the `andi` in a `$s`) and the counter `i` of another loop reused
  (`duel_0886D828`, 233 → 0: the frame dropped from 32 to 16 bytes).
No shape: `duel_088D1F1C` (8: the original copies `lbu a0,a->player` in both paths of the `||` and mwcc copies the
`xori` of `grave`; order/type of the locals, shape of the `!`, position of `opp` and of the zeroing loop tested),
`duel_088A6F00` (108-115: coloring `p`/`a`/`k` rotated; order and types of the declarations with no effect).
## Round 13 (`engG`: libduel_eng, functions at 95-97% never tried)

- **`andi 0xFF` on a bitfield bit passed as an argument** (`duel_0884C8E4`, 8 bytes more): declaring the callee
  **without a prototype** (`unsigned int duel_grave_find_uid();`) removes the `andi` and puts the read of `uid_hi` before that of the owner.
- **Slot pointer walking from the player's base** (`addu s1,duel,p*4012` and accesses `54(s1)` = `field[0].pos`
  with `s1 += 20`) with the zone bit `b` in a `$s` below it: `DuelPlayer *s` advanced by `sizeof(DuelSlot)` per turn
  (`s->field[0]` is `field[i]`), started in the `for` **after** `b` (`for (i = 0, b = p << 4, s = &duel.players[p & 1];
  ...)`) and the card in a block local (`int c = field_get_card(p, i); if (c == id ...)` gives `bnel v0,sN`; `id == c` does not)
  (`duel_count_monster_active`, `_atk`; `duel_find_effect_card` 10 → 2).
- **Globals that fall inside `duel_chain`** (`duel_w_089149F0/F8` = `+0x6A0/+0x6A8`, `duel_w_089147E4/E8` =
  `uids_head`/`uids`): accessed as fields of `duel_chain` (macros `CHAIN_N`/`CHAIN_I` over `pad638` in
  `ai_0882D398.c`), mwcc rereads after each store in the ring as the original does, without `volatile` (`duel_0882E1B8`, 23 → 0).
  Only in the stretches that reread: in step 0 the stores to `ids[]` still have to go through the globals.
- **`beql` to the epilogue with the `li` in the delay and the other tests `beq; nop` to a body `li v0,1; b end`**: it is a single
  `case` with all the ids (the 1st test is chained to the epilogue), not two groups with `return 1` (`duel_08810D08`);
  `n_hand` reread in the `for` condition instead of in a local.
- `jogador | zona << 8` halfword tested with `andi 0xFF` and `ext 8,8` after `andi 0xFFFF`: read the halfword in a local
  `unsigned int w` and use `w & 0xFF` / `(unsigned short)w >> 8 & 0xFF`; `(unsigned int)ef->kind << 8` fixes the order of the
  `or` (`duel_setup_load_text`).
- Declaration search: types × order × order of the assignments (`duel_ai_0881A7C0`: `int id; int uid; int n;` in the
  function, `id` assigned before `uid`).
## Round 13 (`menus`): twins of `*_set_mode`, unsigned sum, indirect call with float

- **The prototype of the call decides the temporaries** (`ds_set_mode`, `sc_set_mode`, 56 → 0): besides the shape of
  `dk_set_mode` (the pointer of the 2nd loop before the writes), the 2nd parameter of `*_layout_scroll` has to be `int` as
  in libdeck; with `unsigned short` mwcc loads `u1a` before the ternary and 36 words remain.
- **Sum that the original does not fold**: `x = x + 5U` (`cl_draw_detail_frame`) and `x = (d + 2) + (x + 20) - 12U` with `x`/`y`
  reused (`shop_shelf_cursor`): the `U` suffix cuts the constant folding; the order of the operands decides which
  `addiu` comes out first.
- **Counter incremented in the body and before the `continue`** (`shop_shelf_icons`): `pack++` inside the loop, not in the
  `for` increment, gives the order `pack`, `col` of the `addiu`s.
- **Swap constants as locals** (`tpartner_update`): `f2 = b2` (not the literal) and the declarations `f1..e1` before
  `a1..b1` put `b2` on the stack as in the original; `mv.py` (moving 1 or 2 declarations) went from 55 to 3.
- **Indirect call with float** (`dd_tasks_update`): the original sets up `a0` before `$f12`; the pointer's type had `dt`
  last (same registers in the EABI). Cast under `#ifdef __MWERKS__`, portable call in the `#else`.
- **No solution**: `dk/dt/sc_draw_rows(_small)` (mwcc 219 puts the `lhu` of `row_w` from the join in the delay of the ternary
  test instead of doing `bnezl` with the `sll` of the branch; 12 words in all); `Sndi_Get3DVolRate` (6, position of the
  `lhu vol_far`); `ygBasicWindow_Draw` (67, unrolled copy).
## Round 14 (`engH`: libduel_eng, functions at 94-98% never tried)

- **Local prototype of `duel_088C77D4` per file** (`effects_z.c`): with `(unsigned int p, unsigned short id,
  unsigned short a, unsigned short b)` they matched `duel_0888C10C` (3 → 0, `move s0,a0` before the 1st load) and the two
  `matching_skip` entries `duel_0888B9A8`/`duel_0888BBE4` ("argument load order"): the `andi a2,0xFFFF` in the `jal`
  delay betrays the 3rd parameter as `unsigned short`. The prototypes of `duel_088C77D4`/`duel_088C87A8` vary between the
  files (`grep -rn "void duel_088C77D4(" src/`); before changing the shape, try the prototype of another file.
- **Parameter type decides who stays in `$s`** (`duel_088BC910`): `int k` → `unsigned int k` swapped `s1`/`s2`.
- **Mixed player index** (`duel_08873B8C`): `int p = a->player;`, `duel.players[p & 1]` in the test and in the loop's `id`,
  `duel.players[a->player & 1]` in `CARD_UID`: the original has one IV for the `id` and base+`i*20` for the uid.
  A grid search (type of `p` × index shape at each use, 216 variants) found it.
- **Count reread in the `for` condition** (`duel_088AFEE0`): `i < duel_chain.n_kinds` (not a local `c`) and
  `m[n++] = …` without an auxiliary pointer gave the `sh` in the delay of the `beqz` and the two IVs with the same base.
- **`goto` to the `return 1` of another `case`** (`duel_088ADA84`, 83 → 0): `case 4: goto one;` instead of
  `return 1;` prevents mwcc from reusing the `1` of the `switch` tests in `v0`; the constant goes to `v1`.
No shape: `duel_0886E590` (16: `i++` late and `k`/pointer swapped in the chain loop), `duel_08865C10` (51:
register of the `switch` value without `return` in the `default`), `duel_088977BC` (18: load of `duel_w_089148FC` before the test of the cut),
`duel_0886981C` (684 B against 688: one instruction missing in the initial test), `duel_08889BE4` (115).
## Round 14 (`engI`: libduel_eng/mgr/draw, functions at 94-98% never tried)

Matched `dmgr_partner_update` (twin of `tpartner_update`; `dmgr_partner_draw` came out with it, only waiting for the jump tables:
extended `@rodata`), `duel_088C8DC4`, `duel_ai_0881D17C`, `duel_req_088D6168`, `duel_ai_0881F58C`, `duel_0884D72C`,
`duel_08843AE0`, `duel_0882F320`, `func_088250E8`, `dd_m1_update`. Idioms:
- **Two `return 1`s that share a block** (`li v0,1; b end; nop` without likely, with another test `bnezl … li v0,1`
  before it): it is a single `if` with `||` (`if ((a && b) || c) return 1;`, `duel_0884D72C`). The `li` does not go into the delay because
  the block is the target of another branch.
- **`bnel x,y,end; li v0,1` + `b end; move v0,zero`**: `if (x != y) goto ret1; return 0;` with `ret1: return 1;` at the end
  of the function (`duel_ai_0881F58C`; if/else, `==`, `?:` and `switch` do not give it).
- **Global inside `Duel` with two consecutive masks** (`and -3; and -2` in a single `lw`/`sw`): `duel.mode &= ~2;
  duel.mode &= ~1;` (`duel_w_08917DB4` = `duel.mode`); through the symbol mwcc fuses the masks.
- **`&pl->field[z]` in one more `$s`**: the original reads one of the fields through `duel.players[p & 1].field[z]` (`duel_08843AE0`).
- **Zone in a `$s` and the masked halfword in the other swapped**: recompute `loc >> 8 & 0xFF` in the argument instead of
  storing it in a local (`duel_088C8DC4`).
- **`slt v0` (not `at`) with the field read after the `?:`**: `((volatile T *)&g)->n >= max` (`duel_0882F320`);
  `max <= n` reads in the right order but gives `at`, `n >= max` gives `v0` but mwcc hoists the load.
- **`beqzl v0; move s,zero` + `b; nop` + `move s,zero`**: `card = f() ? card : 0;` (`dd_m1_update`).
- **Bitfield struct copied by `lh/sh`**: `*(short *)&l2 = *(short *)&l;` (`l2 = l` copies field by field).
- **`void` function that returns the `dl`** (`func_088250E8`, type `MenuDrawRectFn`): `return dl;` and
  `th / 2 + (y + 20) + 1U` (the `U` prevents `y + 21`; the order gives `addu s0,v1`).

## Round 14 (`mix`: BOOT, libshop, libstory, libfield, liblimitlist)

- **Function loop counter reused in consecutive loops** (`YgSys_Recipe_DoUseDuel`, 105 -> 0): the three loops that
  copy main/side/extra use the same `k` as the following loop (neither the `i` of the partners' loop nor a block counter).
  Together with the order of the declarations (`cur`, `run` first; `used_partner` before `n`), which only started to matter
  after that. Testing each loop with each existing local is cheap (combinations in a script).
- **Loop variables declared in the `if` block, in order** (`Sndi_OutputEffectPrg`, 37 -> 0): pointer, counter, `any` and
  sample of the last loop declared inside `if (fx->vpl >= 0) { ... }` in that order; also `in = buf;` before
  the computations of `lvl`/`pos` (the `in` has to be born first) and `pos = ...; pos += fx->pos;` on two lines for the order
  of the operands of the `addu`. Permuting subsets of declarations moved into the block (24 variants) found the order.
- **Row address of a table that the original does not join** (`shop_box_tex_get`): `if ((row = tab[pack])[i]) return row[i];`
  and, at the store, `row += i; return *row = EhFolder_SearchFile(...);` keep the row and the `i*4` in separate registers until the end.
- **Parameter as the variable that changes** (`Sndi_Play`, 46 -> 24): when the original copies the parameter into a
  `$s` and uses the copy as a fixed value, the parameter is the one the loop changes and the local keeps the original.
- A `static` used by pointer and defined in the middle of the file may have to go later (`lDuelCard_CallBack` after
  `DuelCard_IsReady`): when promoting the last asm function of `card_db.c`, `make check` reported the shift.

## Round 15 (`misc`: BOOT, libduel_draw, libstory, libshop, libfield)

- **Duplicate dead `li` in a `switch` of two values** (`help_result`: `li v0,1; li v0,1` after the test of 2):
  `default: case 1: r = 1; break; case 2: r = 2; break;` (`default:` before the `case`, not after).
- **Stack frame 16 bytes larger with no visible local** (`func_08820CC0`): the parameter is a struct passed by
  value (`DdLoc at`, as the callers pass it); the `seh` in the delay of the `jal` comes from the conversion to `short`.
- **`andi x,zero,0xFFFF; seh x` written to a field** (`Snd_GetAtracWaveVolume`): `short t; t = s->meter = 0; ...
  s->tick = t;` (chained assignment to a local of another type, written afterwards).
- **Induction pointer in the lowest `$s`** (`YgSys_SndCvCue_Act`): the inner loop does not advance `q`, it indexes
  `&tab.ch[slot].q[i]`; mwcc creates the induction pointer last.
- **Return added in the delay of the `b` to the epilogue** (`EhPckt_GuSetMatrix`, 60 -> 0): the common block inside the
  `switch` (`case 1: ...; goto m43; case 3: ... m43: ...; p += 12; break; default: return list;` with the `default`
  at the end); outside the `switch` the return pointer coalesces with the parameter.
- **Dead `lw a0` in the delay of a `beqzl` before a `jal` with no arguments** (`playMovie`): the original
  passes an argument that the callee ignores (`pad_read(vid->disp)`, K&R prototype).
- **`script[pc - 1]` with `addiu -1` before the `mult`** (`op_choice`): `pc - 1U` prevents the folding into the offset.
## Round 15 (`proto`: divergent local prototypes)

- **Mechanism:** each `.c` of libduel_eng declares its own prototypes of the callees, and they diverge
  (`duel_088C77D4` had 5 signatures in 48 files). The original had a single header: there is (almost always) **one**
  signature with which all the code that already matches agrees, and the divergent ones were local guesses that only did not break
  because the argument passed was already `u16`/constant. With the single signature the `@asm`s that depended on it match.
- **Tool:** `tools/proto_conflicts.py <m> -n 20` lists the callees with divergent signatures (count, files, `DEF`,
  files with `@asm` drafts that call them). `--unify CALLEE ["decl;" ...]` puts each candidate signature (all the ones
  seen, K&R and the given ones) in every file that declares the callee and shows functions that
  stop matching (`check_file`) and words of the `@asm`s that change: the candidate with `lost 0` is the original's header.
  Of the 140 divergent callees used by the `@asm`s of libduel_eng, 89 have a typed signature with `lost 0`, 30 only
  K&R and 21 none (structs by value such as `DuelMoveEv`, `duel_cmd`, `card_*` of `card_db.h`).
- **Unified:** `duel_088C77D4(unsigned int, unsigned short, unsigned short, unsigned short)`,
  `duel_088C87A8(unsigned int, int, unsigned short, unsigned short, unsigned short)` (definition with
  `(unsigned char)a << 8`), `duel_08832960`/`duel_08832974(unsigned int, int, int)` (the one of the definition).
  `duel_0888BA00`, `duel_0888BD08` (both in the skip/queue as "load order"), `duel_088A83B4`,
  `duel_088AC6A0` matched (0 words; the promotion stays with whoever edits the body); `duel_088999B8` (`break;` after the
  inner `switch` instead of `return 0;`) and `duel_0888E5D4` (`h = w >> 8 & 0xFF` in a local before the test)
  dropped to a few words with the prototype and closed with the shape.
- Before changing the shape of an `@asm` that calls a callee from `proto_conflicts`, run `--unify` on it.
- **Next step (round 16):** unify the remaining ~85 callees of libduel_eng with a `lost 0` candidate
  (only one agent per module, because each callee touches dozens of files), run `proto_conflicts` on the other modules and
  retest the items of `docs/matching_skip.tsv` with a reason of "load order"/argument. The 30 K&R-only callees and the
  21 with no common signature are left for the port (real arguments, structs by value). Open K&R leads:
  `duel_0884C588();`/`duel_088BFF78();` in `duel_0888F82C` (224 → 132), `duel_0884ACD8();` in `duel_088862DC`
  (25 → 23). Full script of the round in `build/tmp/PROMPT_R16.md` (local, outside git).
- **Result of round 16:** 89 callees unified in libduel_eng without losing any function, but only
  `duel_0888F82C` (224 → 0 with `(int)` in the bitfield arguments) and `shop_list_find_group` (libshop) matched, and
  no skip left. libduel_draw/libduel_mgr have no relevant divergence (only pointer types); BOOT and the menus
  almost nothing. The lead is exhausted for matching; the gain is consistency for the port.
## Round 16 (`protoB`: prototypes outside libduel_eng)

- In the gmodules most of the divergences of `proto_conflicts` are only pointer ones (`void *` against `unsigned int *`,
  `Vec4 *` against `ScePspFVector4 *`) or from headers of other modules (the script reads all of `include/`): no effect on
  the code. Filtering for integer width/return and for `@asm` callees: BOOT 100, libshop 27, libfield 15,
  libdeck 10, libdeck_tutorial 7, libtitle 5, libselect_card 3, libstory 3, libdeck_swap 1.
- `--unify` on these callees (with the BOOT definition as an extra candidate) found one case:
  `shop_item_key(ShopItem *, unsigned short)` (the one of the definition) took `shop_list_find_group` from 177 to 108 words
  and closed with `--i` in the 1st call, `key == 8 || key == 9` and a `return i` common to both directions; the only function
  that lost with the prototype (`shop_list_key_bubble`) matches again with the local key `unsigned short`.
- When the "right" prototype makes the `@asm` worse (`Sndi_GetPlayerIndex(..., unsigned short)` against `Sndi_Play`, 24 -> 147;
  `dk_draw_flag_icon` K&R changes the size by 2 instructions, the original has 1 fewer), the cause is another one: do not force it.
- `proto_conflicts.py` does not find the `@asm` drafts of the gmodules (`#ifdef NON_MATCHING /* comment */` on the same
  line; the regex requires `\n` right after `NON_MATCHING`), so the `asm:` column comes out empty outside libduel_eng.

## Round 15 (`engJ`: libduel_eng, functions at 93-94% never tried)

- Global draft written and reread in the same function (`duel_w_089148FC`, `duel_w_08914900`, inside `duel_chain`):
  the original loads the global before computing the other arguments; `*(volatile int *)&g` in the read reproduces it
  (`duel_eff_f943c`, `duel_0888E1A4`: 12 and 13 words -> 0).
- Stores to globals that fall inside `Duel` (`duel_ai_player` = +0x37EC) made by the global's name let mwcc
  advance the reads of `duel.players[...]` that come after; writing it as a field of `duel`
  (`((unsigned int *)&duel)[0x37EC / 4] = p;`) the aliasing holds the original's order (`duel_088044C8`).
- A local prototype different from the definition changes the registers of the whole function: with `duel_08832974(..., unsigned short id, ...)`
  `a` comes out of `$a0`; the definition is `(unsigned int, int, int)` (`duel_088AC6A0`, declaration in the block).
- List index that the original redoes with `sll` on each turn: `for (i = 0, j = q; ...) { duel.list[(int)j] ...; j += 2; }`
  (the `(int)` cast prevents the reduction to a pointer; `duel_list_find_id`).
- Global array field at its own offset (`lui/addiu sym+2`, `lhu 0`): struct array through the alias
  (`duel_cards[uid].effects`), not `((unsigned short *)&duel.list[uid])[1]` (`duel_088B4D54`).
- `x = c ? x : f()` (maximum in a ternary) gives `beqzl; b end; nop` with the call out of line (`duel_0887C93C`).
- `(b & 0xF) & 1` is folded; `(unsigned char)(b & 0xF) & 1` keeps the two `andi`s (`duel_zone_usable`).

## Round 16 (`protoE`: unified prototypes in libduel_eng)

- **Done:** 89 callees now have a single signature in all the `.c` files of libduel_eng (61 with the one of the definition or,
  with no definition in the module, the `lost 0` candidate; 17 with the definition retyped to the signature of the calls, which
  keeps matching; `duel_host_call`, `CARD_GetType`, `CARD_IsThisSpiritMonster/8/9`, `CARD_IsThisFusionMonster`,
  `CARD_IsThisReverseMonster`, `duel_088BFC64`, `duel_088D1AC8`, `duel_08845070`, `duel_088328E8` with an adjustment in the
  caller that lost). By itself, the unification hardly touches the `@asm`s (only `duel_field_base_stats` 91 -> 90): the
  divergences that mattered had already been corrected in round 15.
- **When the candidate loses 1–2 functions**, the adjustment stays in the caller, without changing the semantics:
  `unsigned short` parameter in the prototype of the one that lost = explicit `(unsigned short)x` in the argument
  (`CARD_GetType((unsigned short)id)`); the reverse (the common prototype is `int` and the local was `unsigned short` already
  stored in a `u16` local) = `int` local; counter passed to an `unsigned` parameter = `unsigned` counter with
  `(int)i < 5` to keep the `slti`; global passed to an `unsigned` parameter = `extern unsigned int` as in the other
  files (`duel_w_0891964C`).
- **K&R lead without K&R:** the effect of declaring the callee `f();` (a bitfield/`u8` argument passed without conversion
  to `unsigned int`) is reproduced with the typed prototype and `(int)` in the argument: `duel_088BFF78((int)a->player,
  (int)a->id, cid)` and `duel_0884C588((int)a->player, 6, (int)a->id, cid)` closed `duel_0888F82C` (224 -> 0);
  `duel_0884ACD8((int)p, 0x27)` gives in `duel_088862DC` the same 25 -> 23 of the K&R lead. Not every K&R gain is reproduced
  this way: the K&R `field_get_card` takes `duel_08844C2C` from 68 to 50 and no cast does the same.
- Not unifiable without touching code that matches (they stay for the port): `duel_grave_find_uid`/`duel_f_find_uid`
  (`duel_0884C8E4` only matches with the K&R declarations `unsigned int f();`; the return `int`/`unsigned` changes the tests
  `>= 0`), `duel_check_request` (`duel_0884F30C` passes `uid` as int without `andi`), `duel_count_free_monster_zones`,
  `duel_slot_value_1909`, `duel_088D1438`, `duel_0884F91C`, `duel_0884AF68` (the definition or an `@asm` gets worse), those with
  an arity different from the definition (`duel_088619C4`, `duel_0886191C`, `duel_08861964`, `duel_0883F174`,
  `duel_ai_088204A8`) and the K&R/no common signature of round 15.

## Round 17 (`drawK`: libduel_draw, functions at 85-97% never tried)

Matched `zone_cmd`, `func_08822914`, `func_08823344`, `dd_face_frame`, `dd_fx_mark_update`, `dd_lp_show`,
`dd_fx_rock_spray`, `dd_fx_lpjump_update`, `dd_lpp_draw`, `dd_fx_eyes_update`. New idioms:
- **Constant kept in a `$s` and computed at run time** (`li s0,132` in the prologue and `sra` of it later;
  `li s4,255` repeated in both branches): mwcc only propagates a constant when **one** definition reaches the use. Two
  definitions with the same value turn propagation off: `default: top = 132;` in a previous `switch`
  (`func_08823344`), `a = 255;` in each `case` (`dd_fx_aura_halo`). `#pragma opt_propagation off` also reproduces it,
  but it changes the rest of the function.
- **Narrowing `andi` repeated in the same register** (`andi s0,s0,0xffff` before each call, unnecessarily): `unsigned char`/`unsigned short`
  parameters of a `static inline` helper (`zone_cmd`: `zc_at(side,
  zone, index)` around `dd_cobj_at`), with the `int`/`unsigned char` locals assigned from `(unsigned short)(int)campo`.
- **Single-use temporary sunk until after a call**: mwcc substitutes a variable with a single definition further on; reusing an
  already dead variable (`dx`/`dy` from the start for the caption offset in `func_08822914`) keeps the computation before the call,
  as in the original.
- **Loop variables**: a random search (250 draws) renaming `i`/`v`/`show` per block to new variables at the top,
  at the end of the declarations or in the block matched `dd_lp_show` (34 -> 0), where the greedy descent stopped at 13.
  `(float)(i * 2 - 1)` instead of an own `side += 2`: the induction created by mwcc stays with the lowest `$s`
  (`dd_fx_eyes_update`).
- **Operand order of `or`/`mul.s`**: with a floating-point expression as an operand, mwcc puts it last;
  keeping the value in a local (`unsigned int al = ...; al << 24 | b << 16`, `a = ...; a *= in;`) restores the
  source order (`dd_fx_lpjump_update`, `dd_fx_mark_update`).
- **Base `w + buf*48` with the field in the immediate**: `((DdFxEyes *)((char *)w + buf * sizeof(w->screen[0])))->screen[0]`
  (in a local pointer) instead of `w->screen[buf]`.
- **`ALLEGREX_MIN`/`MAX` without `#include "allegrex.h"`** become an implicit function call (`jal min`): check the
  include before looking for a shape (`dd_lpp_draw`).
- **Local array larger than the `memset`**: `int opts[26]` with `memset(opts, 0, 0x60)` gives the 8-byte hole on the stack.
## Round 17 (`otherK`: BOOT and menus, functions at 85-97% never tried)

Matching: `lYgFont_SearchCharCode`, `lAdh_Game_CheckSendQueue2`, `net_recv_members_ptp` (BOOT), `fld_npc_facing`, `ftalk_choice` (libfield),
`sc_layout_scroll` (libselect_card). Reduced: `rv_menu_open` 210 -> 39, `shop_open_layout` 114 -> 14.
- **Global next to a struct is a field of it** (`netsync_q_delay`/`netsync_send_size` = `NetQueue.delay`/`.send_size`
  at +0x10C/+0x110 of `netsync_q`): with separate symbols mwcc knows the store does not touch the queue and raises it above the
  load of `q->size[i]`; as a field (`netsync_q.delay`, still with its own `lui`), aliasing keeps it after. Symptom:
  a `sw` to a global scheduled after a `lw` of the neighboring struct in the original and before in ours.
- **Store whose value is already ready rises in scheduling** (`ftalk_choice`: `item_w = width + 0x23` with `width` in a
  `$s` came out right after the `memset`): write it lower in the source (after `selected`) and permute the neighbors with
  `perm_stmts.py`. The opposite symptom (`fclk_list_setup`, `rv_menu_open`: the original leaves stores
  before the bitfield read-modify-writes / the heap `lw`) gave way neither to permutation nor to `(T *)(char *)&g`.
- **"Dead copies after a `b`" are not non-correctable** (`sc_layout_scroll`, which was annotated that way): the
  `else` block emptied by the likely filling stays in the original when the source shape creates it: default value
  before the `if` (`i = count; if (keep == 1) { ... }` instead of `else i = count;`), `if (A || B) i = cur; else i = -1;`
  instead of two nested `if`s, and the early `return` without `else` (`if (keep == 0) { ... } return;`). The twins
  `dk_layout_scroll`, `ds_layout_scroll` and `dt_layout_scroll` should accept the same shape. In `lEfScrSys_RecursiveDispatcher` (68 bytes of
  dead copies after `return -1` in loops) neither an explicit `else` nor a `goto` reproduced it.
- **`-1` not folded into the offset** (`(mid - 1) * 4` + `lhu 0x800`, not `mid * 4` + `0x7FC`): index in a block-local
  `int i = mid - 1;` (`- 1U` and a cast are not enough). Return computed in the variable itself (`if (lo >= mid) mid +=
  0x100; else mid--; return mid;`) puts `mid` in `v0` and materializes the test in `v1`.
- **Induction reduction**: `ptp_buf + (unsigned int)i * 6 + 4` recomputes the address on each turn as the original does
  (`ptp_buf + 4 + i * 6` becomes an induction pointer).
- **Struct copy through a pointer**: `f = *(Vec3 *)&t;` schedules the `addiu a0` before the last `swc1` as the original does
  (`fld_npc_facing`); `f = t` does not. Copy of a global into the middle of a matrix via a local `Vec4`
  (`v4 = g; *(Vec4 *)&m->m[12] = *(Vec4 *)&v4;`) gives the extra stack temporary of the original (`shop_open_layout`).
## Round 17 (`engK`: libduel_eng, functions at 85-93% never tried)

15 of the 20 match. New idioms (all from `libduel_eng`):
- **Two inductions in the same loop (pointer + offset):** the original walks with `a1 = base + z*20` (pointer) and
  `a0 = z*20` (offset added to the fixed base) when one field comes from `duel.players[q & 1].field[z]` and the other from
  an integer base: `unsigned int b = (unsigned int)&duel.players[q & 1]; ... *(unsigned int *)(b + z * 20 + 64)`
  (`duel_088102DC`). `ZSLOT` and `sizeof(DuelSlot)` do not work (the `z * 20` has to be `int`).
- **Field offset that the original does not fold:** `&g->slot[i].recipe` gives `addiu 416`; the original does
  `addiu 288` and then `addiu 128`: `(RecipeData *)((unsigned int)&g->slot[i] + 0x80U)` (`duel_finish`).
- **`r | f()` that mwcc folds because `r` is 0 on the path:** `unsigned int r = 0;` in the declaration and `r |= f();
  r |= g();` in two commands keep the `or s0,s2,v0` (`duel_08834A84`).
- **Writes through a base pointer instead of the field:** the original writes `r->bonus[3..5]` as `cur[43..45]`
  (`cur = r->cur`, already in `$s`): the offset of the `sw` reveals the base (`duel_finish`). Return without `andi` from an
  `unsigned short` function in the header: `{ extern int YgSys_Recipe_GetLevel(); ... }` in the block.
- **`case K: break;` + code after the `switch`** = the `beq K` goes straight to the common code and the `default` disappears
  (`duel_finish`, tests 3,2,1,0 with `case 0, 1, 2, 3` in the source).
- **More internal globals of `Duel` as fields:** `duel_w_08917DC4 = duel.unk1f68`, `duel_w_089195E4 =
  duel.unk3788` (`duel_req_088D42C8`); `duel_ai_player` (+0x37EC) and `duel_w_0891964C` (+0x37F0) written as
  fields keep the stores before the reads of `duel.players` (`duel_088042D4`, 35 -> 21; the late copy of
  parameter `a` is still missing).
- `1 - a->player` without a local (`duel_088823E0`); `if (c->id == 0 || z >= 5) return;` in a single test and the player of
  `x` reread in the last call (`duel_088D1DF4`); `&a->src` in the `else` block to fall into the delay slot
  (`duel_088731C0`); shuffle with its own pointer `q` declared before `j` and a stored `do/while`
  (`duel_deck_build_uids`); `if (id == want) { loop }` and `||` tests for the common `return 0x800`
  (`duel_0882EA4C`, `duel_0882A680`); common `return 1` after the `switch` with `break` (`duel_08868F80`).
- **Open block:** `x = &duel_chain.srcs[i]` materialized in a register (`addiu a1,t0,1528; lbu 1(a1)`)
  when it is used only once in the loop: mwcc folds the offset (`1529(t0)`) in all the forms tried (type
  `DuelSrc *`, view `DuelActY`, declaration in the function or in the block). `duel_0886DE70` (17 words) and
  `duel_08865838` (85, almost all offset) stop there.
## Round 18 (`engL`: libduel_eng, functions at 60-92% never tried)

Matching: `duel_088719DC`, `duel_088770C0`, `duel_08881054`, `duel_08890730`, `duel_08837250`, `duel_08809DA8`,
`duel_088860BC`, `duel_088619FC`, `duel_08898608`, `duel_088977BC` (was in `matching_skip`), `duel_08888ED0`,
`duel_088AFF8C`. New idioms:
- **Field addresses materialized in `$s`** (`addiu s1,s2,290` / `addiu s0,s2,289` and then `lhu 0(s1)`, the open block
  of round 17): pointer to the **player** and index in a local, `pl = &duel.players[q & 1];
  i = duel_w_08919654;` and `CARD_UID(pl->hand[i])` at each use; mwcc does CSE of `pl + i*4` and keeps `&campo` in `$s`
  (`duel_088860BC`, 94 -> 0; in case 10 of `duel_field_controller` the `&slot` = `pl->field[zz]` comes out in `$s` the same
  way). Worth trying on `duel_0886DE70`/`duel_08865838`.
- **Product `(p & 1) * 0xFAC` redone after a call** (mwcc kept it in a `$s`): `(int)p & 1` in the index of the access after the call;
  the expression of a different type does not enter the CSE (`duel_08809DA8`, 88 -> 0).
- **Argument recomputed after the others** (`a->player` and a global loaded before the clamp test  `v > 0xFFFF ? 0xFFFF : v`): `static inline void f(int z, unsigned int p, int id, int v)` helper with the clamp; only
  with the parameters in this order does mwcc load v, p and z in the original's order (`duel_token_set_stat`, `duel_08898608`,
  `duel_088977BC`).
- **5th argument u16 with `andi` repeated in both paths**: `int n = 0;` (or `n = 0;` in the block) and `switch (a->id)
  { case K: n = ...; }` with a single `case` (`duel_08881054`, `duel_08890730`).
- **Dead bodies of a single-`case` `switch`** (`beql; li v0,1; b cont; nop; li v0,1; b end; nop`): mwcc sometimes keeps them,
  sometimes not, depending on the rest of the function; in `duel_088AFF8C` they appeared only after rewriting the tests of two other
  `case`s as in the original (two separate `if`s, `switch (id) { case 0x1AA8: return 1; }`).
- **Switch value register in `a2` instead of `a1`**: `a1` is alive because the function has the 2nd parameter `b`
  and passes it on to a call (`duel_08870188(a, b)`, activation condition with the signature of the others); `duel_08888ED0`.
- `z * 20` offset computed before the player's product: in a local (`k = z * 20;` and
  `(DuelSlot *)((char *)duel.players[p & 1].field + k)`), with `z = a->w[j]` before `ev.s_player` (`duel_08888ED0`).
- `CARD_UID(...)` in a local before the `!=` with `a->uid` (`duel_088770C0`); `||` in the tests that return 1
  (`duel_08837250`); `case 1:` with the body inside `if (g == 0) { ... } return 1;` and `default: m = 0xFA;` in the inner
  switch (`duel_088619FC`).
- Still in asm: `duel_08871B14` (13: `bnezl/li 1` and `bnez; nop; b; move zero; li 1` of the two final tests),
  `duel_0883449C` (20: scheduling of `p != duel_ai_player` and the sum z), `duel_place_st` (24: `duel_order_ctr`
  written before `s->unk4`, as in `duel_place_monster`), `duel_088A2950` (13: `li v0,0x7D; b end; nop` unfilled),
  `duel_field_controller` (102: `$s` of {base, cur, p} and {ef, src, &slot} swapped in a block).

## Round 18 (`otherL`: menus and BOOT, functions at 60-92% never tried)

Matched `scal_period_a`/`scal_period_b` (libstory), `tpt_flip` (libtitle) = `dmgr_pt_flip` (libduel_mgr),
`st_cond_partner_flag` (libstory), `dmgr_attr_single` (libduel_mgr), `EhPckt_GuDepthOffset` (BOOT). New idioms:
- **`static inline` helper with `return` in each branch** explains two symptoms that no direct form reproduced:
  (1) `bne; nop; b end; nop` with no chaining of branches (the `return` of the inline becomes a `b` to the end of the
  inlined body, which mwcc does not fuse with the test: `scal_period_a`, search of the range with `return i;`); (2) **dead copies
  after each `b`** spread through a stretch (`li a1,1; b; nop`, the repeated `slti`): the card side of
  `tpt_flip` in a `static inline int side(mode, i)` with `if (i == 0) return 0; else return 1;`. Before marking a
  dead copy as non-correctable, put the stretch in an inline helper with `return`s.
- **`return` inside each `case` + failures with `goto` to a final `return 0`** (`st_cond_partner_flag`): the `case`s
  ended in `return` leave the dead copy of the `lw` of the `beql`; `default: goto fail;` (and not `return 0;`) makes the
  `b` of the `default` take the `move v0,zero` copy and the tests of the `case`s become `beqz; nop` to it.
- **`if (on == 0) return 0; else { if (len != 0) { ...; return r; } } return 0;`** gives `bnezl` + `b end` + dead copy and the
  separate `return 0` after the `return r` (`tpt_flip`).
- **Return type**: `Snd_InitUseAllInFile` was `void` and the original leaves `r` in `v0` in both returns (31 -> 8).
- **Locals not initialized in the declaration**, assigned in the order of the original's `move`s (`n = 0; i = 0;`), and
  `if (n == 0 || n > 1) return 7;` (`dmgr_attr_single`).
- No shape (list for `matching_skip`): `fclk_list_item`, `fld_hud_name_init` (the original keeps `&global`
  in a `$s` at the start even with a single use; casts, `register`, order and inline do not hold it); `fld_sys_init` (loop of 25
  unrolled x8 with a remainder in the original, x5 here); `soundbuf_swapbuf`, `EhPckt_GuTexImage` (scheduling).

## Round 18 (`drawL`: libduel_draw, functions at 68-85% never tried)

Matched `dd_lp_rect`, `dd_chr_init`, `dd_rand_dir`, `declare_update`, `dd_ev_49`, `func_088215A0`, `dd_zone_sync`,
`lpc_drum`, `dd_face_panel`, `dd_lp_shine`, `dd_roll_number`, `dd_sel_draw_after`, `dd_wline_draw`,
`dd_fx_coinfly_update`. `dd_zone_rebuild` 173 -> 24. New idioms:
- **The order of the `mtc1`/`a0` of a call or of the prologue tells the position of the float parameter**: with EABI the ints and the
  floats have independent registers, so moving the float in the prototype does not change the ABI, but changes the
  evaluation order. `move a0` before the `mov.s` → the pointer comes before the floats (`dd_lp_rect(v, x, y, ...)`); `mov.s
  $f20,$f12` after the `move s*,a*` in the prologue → the float is the last parameter (`dd_roll_number(x, y, from, to, t)`,
  `dd_roll_digit(..., t)`). Change the definition and all the callers together (the ones that already matched keep matching).
- **Stack: the last declared goes at the bottom**, but `aligned(16)` types (`FxVec4`, `DdVec4A`, `DdMat4`) go to the
  bottom before the others: a vector that the original puts below the matrices must be `DdVec4A`, not `ChrVec4`.
- **`x + 0.0f` and `0 + x` are folded**; the original had a zeroed float variable (`oy = 0.0f; ... oy + a[1]`,
  `dd_wline_draw`) that gives the `mtc1 zero; add.s`.
- **Summed constant that mwcc folds** (`y += 174; ... y - 6` becomes `y + 168`): `{ int ty = y + 174; ... }` in a
  block keeps the `addiu s1,s1,174` (`dd_sel_draw_after`).
- **`if (c) v = 1; else v = 0;` comes out as `sltiu`**; the original's `beq; move v,zero; b; li v,1` is
  `v = 0; switch (id) { case 6: v = 1; break; }` (`dd_ev_49`). `n = n < 9 ? n : 0` gives `beqzl at; move n,zero`
  where `if (n > 8) n = 0` gives `bnezl` (`dd_lp_shine`).
- **Search loop with `beq` at the top and `bnel ...; lw` at the end** is `do { if (o->uid == uid) break; ... } while ((o =
  o->next) != head);` (`dd_zone_sync`, `dd_zone_rebuild`); the draft with `for (...; p->uid != uid; p = p->next)` and
  `if (p == head) break` tested head before advancing (different logic).
- **Body duplicated in both branches** (list link in the alloc and in the unlink): mwcc does not duplicate a tail; write the
  code in both branches (`dd_zone_sync`).
- **Chain `beql x,K1; ...; beql x,K2; ...; b end` inside a `case`** is another nested `switch`, with the `case`s in the
  reverse order of the tests (`dd_wline_draw`).
- **Index of two vectors with the same offset** (`lw 80(t0)`, `lw 72(t0)` with `t0 = f * 4 + sp`): they were two vectors
  (`offx[2]`, `offy[2]`), not `off[f + 2]`/`off[f]` of a single one (`dd_face_panel`).
- **`&tab[i]` kept in a `$s` before a call** (`s0 = lp_digit3d_uv + cur * 8` before `EhPckt_GuGetMemory`):
  local pointer assigned before the call (`lpc_drum`). Conversely, when the original recomputes
  `d->ids[pos]` without a pointer, remove the pointer from the draft (`declare_update`).
- **Local function template still in asm inside `@data`**: a `.c` has only one `@data`; when the template of
  another function (in asm) sits in the middle, define it in C with the name the asm uses (`float D_088777F0[3]`, non-zero so it
  does not go to `.bss`) and the other labels as `type:data alias` in `symbols/` (`dd_lp_panel.c`).
- **Logic bugs found**: `lpc_drum` did not zero the translation of the view (`view.m[12..14] = 0`);
  `dd_fx_coinfly_update` passed 40.0f instead of `grow / 8` to `vec3_lerp_w`; `dd_zone_sync` (above).
- **Open**: `dd_zone_rebuild` (24 words: scheduling of the inline unlink/add_tail; the zone loaded after
  `o->next`/`o->prev` in the original; `uid` `unsigned short` got the `$s` right); `dd_cobj_find` (4: likely swapped between the first test and the loop,
  do/while and `goto` tested); `ui_scrollbar` (52: order max/thumb/frac and early assignment of top/bottom
  tested, none changes the permutation of the `$s`); `dd_face` (74: `$s` of id/size/x0/y0 and `big / 2` recomputed twice in the original).

## Round 19 (`menuM`: menus and BOOT, functions never tried)

Matched `lYgSysDLFile_GetLimitList` (BOOT), `fld_res_update` (libfield), `shop_open_cards_done` (libshop),
`st_chr_g_update` (libstory), `rv_input_recipe` (librecipe_viewer). New idioms:
- **Order of the initial assignments by search** (`st_chr_g_update`): declaring the table pointers without an initializer and permuting the assignments (`gs = ...; s = ...; gp = ...`) got the order of the loads of the prologue right
  after the order of the declarations (greedy search) had already got the `$s` right. 3 of 60 orders give 0.
- **Explicit `case K: k = 0; break;`**, with `k = 0` already assigned before the `switch` (`fld_res_update`): keeps the test
  of the `case` and the dead bodies `li; b; nop` of the original (with only `break;` mwcc merges the case into the `default`).
- **Common subexpression forced by the shape** (`lYgSysDLFile_GetLimitList`): the original computes `count << 1` before the test
  `count > 0xA28` because the size test is `(count << 1) * sizeof(short)`; mwcc reuses `count << 1`
  in the loop guard `i < count << 1`.
- **Loop offset as its own variable** (`shop_draw_open`): `$s` of counter and offset `k * 96` swapped are resolved with `int off;` declared before `k`, `for (k = 0, off = 0; ...; k++, off += sizeof(T))`
  and `((T *)((char *)base + off))->campo` (the base first in the `addu`).
- **Counter reused between loops with different roles** (`shop_draw_open`): the counter of the 1st loop is the `x`
  of the names in the 2nd (same `$s1`), and the 2nd loop has its own counter.
- **`if (k >= n)` instead of `if (n <= k)`** and **local pointer to the sub-struct** (`RvGrid *g = &rv.grid;` in `$s0`,
  `rv_input_recipe`); **level read before the `if`** (`lv = f(); if (lv == gs[0] ...)`) so that the original rereads `gs[0]`
  after the call instead of hoisting it (`st_chr_g_update`).
- **Parameter without `andi`/`seh` in the prologue** (`shop_open_cards_done`): `int speed` and `c->timer = c->timer + speed;`
  (with `+=` mwcc narrows). Align the caller's prototype.
- Greedy search of the order of the declarations (`build/tmp/menuM/greedy.py` in the `menuM` worktree, not versioned: moves
  one declaration to every position, compiles all the candidates in a single TU, accepts the best, repeats) brought
  `dk/dt_draw_headers` 291 -> 203 and `sc_draw_counts` 95 -> 82.
- Did not match (remaining words): `shop_pack_open` 39 (counters of the loops of the unowned ones), `shop_draw_open` 3
  (the `k = 0` before the `blez` guard), `lEhfDraw_SetupShape` 57 (coloring of the temporaries of the clamps, already searched),
  `fld_npc_cmd_place` 118 (mwcc hoists the addresses of `fld_npc_loaded_a/b` out of the loop; the original
  recomputes them), `tfd_lobby_handler` 171 and `dk/dt_select_tab` (dead copies after `b??l` in the whole chain; a
  `static inline` helper with `return`s does not reproduce it), `fcal_draw_tabs` 162 (spills of `unfolding/last`).
## Round 19 (`dead`): dead copies after `b` = `return;` target of a branch (research)

**Mechanism (measured in test files with mwcc 219):** when a `void` function has a `return;` **in the middle**
(with code after it in the layout) and that `return` is **the target of a conditional branch** (not the simple
`if (c) return;`, where the return is the path that falls through), mwcc turns off, in the whole function, the cleanup after the conversion
to likely: what stays are (1) the **dead copies** of the 1st instruction of the target after each `b` (`bXXl; b; <delay>;
<copy>`), (2) the **test that skips a `b`** (`bnez L; nop; b end; nop; L:`) with no inversion, (3) `b` to the epilogue
with no filling. Forms that turn the mode on (each one tested in isolation):
- `if (A || B) return;` (the `A` true branches to the return) — also `if (!(a && b)) return;` and the `||`
  in place of two tests: `if ((on && f()) || (!on && !f())) return;` (`dd_voice_enable`, `dd_info_hide`);
- `if (c) { ... } else return;` with code after it (`dmgr_bgm_mood_update`: `if (cur == a[1]) id = a[0]; else
  return;`);
- `if (c) { ... } return;` with the `return` after an `if` without `else` (`dmgr_ev_start`: `if (kind != 2) {
  push(...); } return;` in place of `if (kind == 2) return; push(...); return;`);
- `switch (x) { case 7: case 0: return; }`.

They do not turn it on: a simple `if (c) return;`, `&&` with return, `goto`, `return` at the end of the function (with no code after it),
a `static inline` helper (the effect of the inline of `tpt_flip`/`scal_period_a` is **local** to the inlined stretch), and
**any `return value`** (in a function that returns a value only `return;` without a value turns the mode on, which is not
a plausible source). The mode is per function (a function with the trigger does not affect the next one in the file).

Practical consequence: in a `void` function with dead copies everywhere, look in the original asm for the `b` to the
epilogue with no filling (`b end; nop`) or the test that skips a `b`, and write there a `return` that is a branch target
(`else return;`, `|| ... return;`, `if (...) {...} return;`). This matched `dd_voice_enable` (20 -> 0),
`dd_info_hide` (6 -> 0), `dmgr_ev_start` (168 -> 0) and `dmgr_bgm_mood_update` (103 -> 0); after the trigger the
rest was the order of the `if/else` (`else if (score > 1) mood = 1; else mood = 0;`: the original branches to the `else`),
`score > 1` instead of `>= 2` (gives `slti at` and not `slti v1`) and pointer `o` with `i` declared in the block,
`for (i = 0, o = order; ...)` (order of the `$s`).

**Menu screens `*_draw` (same family):** the whole body is inside `if (state != K && state != 0) {...}` and nothing
comes after; `if (state == K || state == 0) return;` turns the mode on but changes the `beql/beqz` at the start into `bnez; nop;
b; nop`. The form that turns the mode on **without changing the start** is the `return` inside a `case` (the case label is the
target of the switch's branch): `switch (state) { case K: return; } if (state == 0) return; {...}` (or `if (state != K) {
switch (state) { case 0: return; } ... }`), giving `beql K -> epilogue; beqz -> epilogue` as in the original. These matched
`duelrecord_draw`, `charalist_draw`, `cardalbum_draw` (directly), `tlist_draw` (+ `i`/`y` of the 2nd loop in the block),
`limitlist_draw` (+ menu in a `switch case 3: case 5:` and `llres_get` directly in the argument) and `conv_draw`
(`switch (cm.state) { case 0: return; }` + `case 3` before `case 4: case 5:`; mwcc tests the `case`s in the reverse
order of the source).

**No known trigger:** functions that return a value (`duel_ai_0881E27C`, `lEfScrSys_RecursiveDispatcher`, `lEhGim_PrintChunk`,
`fld_map_walkable`, `duel_count_tributes`, `duel_act_e3920`, `dmgr_res_summary_row`, `YgSys_CardDetail_Raw_DrawScrollArray`,
`fbm_draw_marks`): no `return value` turns the mode on (`||`, `else return`, `switch`/`case` tested). `op_bgm`,
`rv_scroll_add` and `dk_help_topics_result` are another phenomenon (no dead copies; `b; nop` unfilled / repeated `li`).
`EhGe_WriteScreenshotTga`/`EhGe_WriteScreenshotBmp` (void) have another 200+ words of difference; the trigger alone does not change it.

**Registers (`duel_0886DE70`, `duel_08865838`):** the address `&duel_chain.srcs[i]` comes out in its own `$a1`/`$s0`
when the pointer `x = &duel_chain.srcs[i]` is declared in the block of the test of `kinds[i]` and **all** the fields
(including the 1st test, `x->s_b16` / `x->s_player == a->player`) are read through it; with the 1st field read by
`duel_chain.srcs[i].campo` mwcc folds the offset (`1528(t0)`) and creates `x` only later.
## Round 19 (`drawM`: libduel_draw/libduel_eng/libduel_mgr, large functions little tried)

Matching: `dd_fx_throb_update`, `dd_fx_blink_update`, `dd_fx_counter_update`, `dd_fx_note_update`, `dd_fx_petal_update`,
`dd_cobj_tick`, `dd_cobjs_rebuild`, `dd_lp_frame` (8, all from libduel_draw). New idioms:
- **BOOT number generator read by the value of the `+=`**: `(seed.lcg *= K, (int)((seed.lcg += 0x3039) >> 16 & 0x7FFF))`
  instead of rereading `seed.lcg` afterwards. With the reread mwcc reloads the seed and reorders everything around it (the `ext`
  of the draw comes out of the `addiu` register in the original). `dd_fx_note`/`dd_fx_petal` matched with this and
  `dd_orbs_update` went from 121 to 65 words with a local `DD_RAND`. It holds for the other `RAND15`/`DD_RAND`/
  `DD_RAND3` still in asm.
- **Random ±1 sign**: `k = RAND15(); f = c * RANDF(); x = f * (float)(k % 2 * 2 - 1);` (the sign draw before,
  `% 2` with `bgez`, product already computed as the first operand).
- **`slti at,x,K` against `slti v0,x,K`**: `x < K` comes out in `v0`; `x <= K - 1` (and `x > K - 1` in the `if`) comes out in `at`.
  E.g.: `for (z = 0; z <= 10; z++)`, `if (du > 2)`, `(int)cfg() <= 1`. Cheap to test when only the register of the
  `slti` differs.
- **Test materialized with `sltu` + `bnez`**: `if (!!(f & 1) == 0)` (`dd_fx_note`); `!(f & 1) != 1` gives `xori` + `beq 1`.
- **Store after a draw**: the original rereads `n->flags` after the first `RAND15()` (the store to the seed may alias)
  when the `flags |= 1` comes after the draw in the source.
- **Constant as the second operand** (`add.s f0,f0,f1` with f1 = 0.25): it was a variable (`cw = 0.25f`) or `u += K`;
  the literal always goes as the first operand. Half the negated width with `neg.s` = variable `h` and `-h`.
- **`(p & 1) * 0xFAC` kept in a `$s` between the `case`s** (libduel_eng): variable `ofs` and access to the fields by
  `*(T *)((char *)&duel.players[0].f + ofs)` (the `lui/addiu` points to the field, not to `duel`). It removed ~190
  words of `duel_0883F3A0`. A `switch` whose dispatch does `addiu v1,v1,-13` and compares with 3/5 is
  `switch (x - 13) { case 3: case 5: }` (`duel_08842D98`).
- **`switch` with `default` and `case 11` in the same body**: the dispatch loads `li v0,11` but does not compare
  (`dd_cobjs_rebuild`). The `case`s come in the reverse order of the comparisons.
- **Local initializer after other instructions**: the model `{0,0,0,1}` read after the `dd_ease_*` = block
  `{ float in = ...; FxVec4 v = {...}; ... }` after the `if (state == 1)` (`dd_fx_throb`, `dd_fx_counter`).
  Matrices in the loop's block together with the local with an initializer reproduce the stack order (`dd_lp_frame`).
- **Loop invariant expressions**: the original recomputes inside the loop and mwcc hoists (keeping the source variables alive);
  computing them earlier in the source changes the allocation (`dd_lp_frame`: angle and center).
- **`static` callee changes the scheduling of the caller**: with `dd_lp_quad` static, the `sw` of the 9th argument goes to the
  delay slot of the `jal` (without static it came before). Mark `type:func static matched` in `symbols/`.
- **`static` helpers of the draft that the original expands**: `dd_fx_throb/blink` are the body of `dd_fx_tally_update`
  repeated; copy the shape of the twin that already matches and do not factor it.
- **Dead parameters reused**: `dmgr_pt_sprite` keeps x + w and the u of the extra icon in `v`/`u` (161 → 127).
- **Logic bugs**: `dd_cobjs_rebuild` built the free list with `add_tail` (the original inserts at the head: the allocation order
  is the reverse).
- **Open**: `dd_orbs_update` (65: rotation of `f20`-`f25` and the `$s` of the spark loop), `dmgr_pt_sprite` (127: the
  original keeps `x` in `s8` and spills `p`; order of declarations and `register` do not change it), `duel_0883F3A0` (231),
  `duel_08842D98` (328: the original does not reduce `z << 16` to an induction and duplicates the `z++`), `duel_08838A84`,
  `duel_eff_f8b34`, `duel_088BD4E0`, `dd_counter_draw` not touched or with no gain.

## Round 20 (`trig`): the trigger of the dead copies, edge cases

- `if (side != 0) return;` (the simple `if (c) return;`) does **not** turn the mode on; rewritten as
  `if (side == 0) { ... } else return;` it does (`dk_select_tab`/`dt_select_tab` 137 → 0, `duel_088C07FC` 76 → 0 with
  `if (c != 0 || flags >> 5 & 1) return;` inside the outer `if`).
- A loop whose counter is zeroed in the delay slot of the guard (`blez` + `move k,zero`) and whose other induction
  variable starts inside the guard is a guarded `do/while`: `k = 0; if (k < n) { off = 0; do { ... continue; ... }
  while (k++, off += K, k < n); }` (`shop_draw_open`).
- It is not this family when our build already has the mode on and what differs is a branch that the original never
  converted to likely (`st_pl_card_bit_set`, `lps_glyph`, `fld_chr_draw_sprite`, `pda_draw_tabs`), nor when the
  original shows no dead copy nor an unfilled `b` (`*_focus_update`, `dd_cobjs_update/counters`). Functions that
  return a value remain out of the trigger's reach.
## Round 20 (`uiN`: menus, libstory, libfield, little-tried functions)

Matched `story_date_in_range`, `stext_names` (libstory), `fld_bg_loaded` (libfield), `tfd_icon_draw` (libtitle),
`recipe_viewer_draw` (librecipe_viewer). New idioms:
- **Order of the `addu` operands with a product**: `m * 100 + d` comes out `addu r,d,prod`; the original (`addu r,prod,d`) is
  `m *= 100; m += d;` (`story_date_in_range`); `id = a * 100 + b * 10; id += c;` likewise (`stext_names`).
- **Redundant `andi 0xFFFF` after `lhu`**: `(e[0] & 0xFFFF)` in the comparison (`stext_names`).
- **`2*i` induction without the stack base, with the offset in the `lhu`** (`addu v0,s7,sp; lhu 590(v0)`):
  `*(unsigned short *)((char *)buf + (unsigned int)(i * 2) + 14)`; with `buf[i + 7]` mwcc reuses the loop pointer and with
  `(i * 2 + 14)` it puts the 14 in the induction.
- **Initialization order of pointer and loop counter**: `for (j = 0;; j++) { e = &tab[j * 3]; ... }` instead of
  `for (j = 0, e = tab;; j++, e += 3)` (the counter's `move` comes before the pointer's, correct registers).
- **Block counter per loop** (`fld_bg_loaded` 30 -> 0): `{ int m; int x; for (m ...) { for (x ...) } }` and
  `{ int n; for (n ...) }` when the greedy search of the order of the declarations changes nothing (the `$s` of the counters of
  different loops come out swapped). Shadowing a variable in a block without changing the counter changes nothing (mwcc
  already separates the webs).
- **Block pointer in the search loop** (`FieldBgAnim *q = &tmas[x];` in the body) gives the induction in the preheader
  after the guard; **indexed append** `tmas[ntma].data = d; ntma++;` instead of a walking pointer (`pa++`) gets
  the spill slots right (139 -> 30).
- **Spill slots in the order of the declarations** of the spilled variables (`tfd_icon_draw`: b, sx, sy, v from 76 to 64);
  the greedy search (one move at a time) does not find it when two are needed: permute only the spilled ones.
- **Value computed before the call**: `v += row * 0x11;` before `EhPckt_GuSpriteMode` (the original adds before
  setting up the arguments); `row = 1;` before `u += 0x88;` decides what goes into the delay slot of the `b`.
- **Dead-copy trigger by `case 0: ...; return;`** (`recipe_viewer_draw` 283 -> 0): the final branch
  `if (state == 0) {...} else {...}` rewritten as `switch (state) { case 0: ...; return; } {...}` (the `switch case 7:
  return;` at the start alone did not turn the mode on in this function). To find it: in the original, the test that skips a `b`
  (`beqz then; sw; b else; <copy>`).
- **Local matrices with `__attribute__((aligned(16)))`** when the original puts them right above a `FxVec4` and leaves
  12 free bytes at the top (`dd_fx_flipup_update`); block constants (`hw = 54.0f; hh = 77.0f;`) assigned after the
  copy of the model stay in `f20/f21` as in the original.
- Search tools (not versioned, `build/tmp/uiN/` in the `uiN` worktree): `vary.py` (Cartesian product of alternative
  stretches of the function in a single TU) and `perm2.py` (`perm_decls.py` with `NOBR=1`: compares by difflib and ignores
  branch offsets, useful when the size changes).
- Did not match: `st_fld_setup_items` (needs the mode of the dead copies: `case 14/26/27` with the test that skips `b`,
  equal bodies kept, `b; nop` in `case 5`; no plausible position of `return;` found, a `static inline` helper
  with `return` per `case` does not turn it on), `ll_draw_row` (1 instruction: the magic branch re-masks `x` with `andi` from `s1`),
  `dd_fx_flipup_update` (6: `f0/f1` of `hh`/`-hw`), `dd_fcam_from_tms` (89, induction of `k`), family
  `*_draw_headers` (allocation; shadowing the variables of the 2nd panel changes nothing).
## Round 20 (bootN): all of libcharalist, menu screens rewritten from the asm

- **Whole screen in a `case` of the state `switch`**: when the block of `case 4` appears at the end of the function, after the main
  logic, the main body goes inside `case 3:` (with `break` in place of the `return`s) and `case 4` comes
  after it in the source (`cl_detail_update`, 534 -> 0).
- **`if / else if` chain with no `return` to the common epilogue**: `b epilogue` with the delay occupied (and not `b` to the
  `lw ra`) indicates that each branch falls to the end of the function; the intermediate `return`s become `else if` (`cl_input`).
- **Branch to the end of the loop without `likely`**: `case 'F': case 'f': q++; break;` together reproduce the `beq` + separate block
  of the F and, as a bonus, the `beqz ...; nop` of the rest of the loop (`lYgFont_GetNextStringNoTaboo` 199 -> 25); in
  `lYgFont_GetWordWidth` the final `else break;` (instead of `else return w;`) did the same.
- **`lh` + `andi` at each pass**: the local is `int` receiving a `short` (the `short` makes mwcc load with `lhu`
  and not mask), `cl_voices_build` 133 -> 0. The return value compared without `andi`: local prototype `int f();`
  instead of `unsigned char f(int)` (`YgSys_GetSndVolume`).
- **`unsigned short` parameter deduced from the callers**: all the callers pass the `u16` without `andi` and the definition
  masks only at the use: the prototype is `unsigned short` (`lYgFont_GetAndSetCharCodeInChache`; the `c` of `YgFont_RectPrintRaw64`, which was
  `int` only to avoid the mask, went back to `unsigned short`).
- **Pointer initialization after the loop test** (`blez n; sw zero,k` and only then `sw a1,p`): `k = 0; if (k <
  n) { p = src; do { ... } while (p++, ++k < n); }` (`cl_entries_build`). `continue` inside the `do` falls into the condition.
- **Order of stores of bitfield fields**: permuting the 4–5 assignments of the record (120 variants, seconds) found
  `id, num, simple, count++, info` (`cl_entries_build`).
- **Structural diff**: comparing the disassembly with relocated operands, global offsets and masked targets
  (`sed` over `full_orig.txt`/`full_new.txt`) shows only the shape differences; the `asm_try` count is useless
  while the size differs.
## Round 21 (`near`): three near-matches

Matched `dd_fx_flipup_update` (libduel_draw) and `YgFont_Init` (BOOT); `ll_draw_row` (liblimitlist) went from 1 to 3
words (more faithful shape, one scheduler order missing).
- **Order of the operands of `mul.s` with a constant**: mwcc canonicalizes `2.0f * hh` and `hh * 2.0f` to the same
  `mul.s fd,hh,k`; the original (`mul.s fd,k,hh`) is `2.0F * (float)hh` (the redundant cast swaps it). The position of the
  multiplication (after `quad[0].x = -hw`) decides which register the product falls in.
- **Struct model copied by `lwc1/swc1` to a temporary and from it to the destination**: `params = (T){ ... };` (compound literal)
  after the declarations; the stack locals come out in the **reverse** order of the declaration (the last declared
  stays at the lowest address, just above the temporary). Two `err` at different addresses = two variables.
- **`while ((f->id = load()) <= 0);`** rereads `f->id` from memory after the loop; `do { f->id = load(); } while
  (f->id <= 0);` reuses the `v0`.
- **`switch` with two `case`s together**: the order of the tests follows the source's reversed (`case 0: case 1:` tests 1 first).
- **Global in `.data` copied by `lwc1/swc1`**: an `extern const T g;` generates `lwc1`; when defining `g` in the file, `const`
  sends it to `.rodata` and without `const` the copy becomes `lw/sw`. Reading through `*(const T *)&g` keeps `lwc1` with `g` in
  `.data` (`lYgFont_DrawOneChara`, with the `@data` of `font.c` extended over the model).
- **Scheduler and variable death** (`ll_draw_row`): mwcc assembles the argument `or a1,s0,s4` before the `move`s only
  when the value in `s0` dies there; in the magic branch this came from `x += 18; draw(x | yy); x += 175;` (the x + 18
  re-masked from `s1`, as in the original). In the monster branch the original does the same with `s0` still alive
  afterwards; no shape found.

## Round 21 (`tmenu`): tmenu_draw and tscroll_draw (libtitle) redone from the asm

- **Sparse `switch` (chain of comparisons)**: mwcc compares the `case`s in the REVERSE order of the source and puts the
  bodies in source order. Chain `70, 73, 102, 93, 84, 75` with bodies `84/75, 93, 102, 73, 70` = source
  `case 75: case 84: ... case 93: ... case 102: ... case 73: ... case 70: ... default:` (`tframe`).
- **`beql x,K,body` + `b end` instead of `bnel x,K,end`**: `switch (x) { case K: ...; break; }` with a single case
  (`tframe`, `mode == 1`; also the `switch (k) { case 1: ...; case 2: ... }` of `tmenu_draw`).
- **Fields loaded (and stored on the stack) before the `switch`/`if` of the pieces**: the original copied the fields of the
  struct to locals right after the copy (`u = s.u; v = s.v; tw = s.tw; ph = s.th;`) and used the locals in the calls;
  this also changes the frame size (`tscroll_draw` 229 -> 64). The order of the assignments decides who stays in `$s`
  and who goes to the stack (`px = ...; py = ...; u = t.u;` -> 21).
- **`short` values used in the loop with `seh` + `sw` right after the computation**: declare `int su = (short)(expr);`.
  With `short su = expr;` mwcc keeps the short in a register and creates in the loop's preheader an extra `int` copy
  (duplicated `seh` + late spill) (`tmenu_draw` 398 -> 263). And `u`/`v` that go as a `short` argument
  (`seh` in the call) are `short u = tu + selu;` with `int tu = s.u;` loaded before the `if`.
- **`sx += x;` before the first call** when the original sums in `$s` before `EhPckt_GuSpriteMode` and only does `seh`
  in the next call; `px = sx + x` in a new variable is propagated to after the call.
- **`unsigned char a = m->mode; if (!a)`** gives `andi v0` + `bnezl v0` with the `andi v1,v0` of the next test in the delay
  slot; `if (a == 0)` puts the value in `v1` and the `li` of the next test in the slot. Assigning constants with `if/else`
  (not a ternary) avoids the `andi 0xFF` at the join point.
- **Operand order of `and`**: `c = a | ...; EhPckt_GuColor(list, c & mask)` gave `and a1,a1,v0`; the same expression
  inline comes out inverted in any source order.
- **Initialized local table copied with `lwc1/swc1`**: `int ids[4] = {10, 11, 12};` inside the function (the template
  stays in the file's `@data`; the old global disappears).

## Round 22 (`bootP`): copy kept by a redundant cast, callee already static and matching

- **`p = param` copy kept in a `$s`** (`move s3,a2; move v0,s3` in the original, `move v0,a2` in ours): a redundant cast
  in the assignment, `p = (unsigned short *)text;` with `text` already `unsigned short *`, prevents the copy from being propagated. They matched
  `lYgFont_GetStrSizeLocal` and `lYgFont_PrintLine64Local` (1 instruction each; order of declarations, `p = end =
  text`, labels and blocks changed nothing). Worth trying on any `move sN,aK` followed by `move vX,sN`.
- **Matching callee already marked `static` under `NON_MATCHING`** changes the caller's allocation outside the loops too:
  `Sndi_ThreadAtracReverbMixProg` static gave `lw a0,idx` + `addu a0,v1,a0` in the final call of `Sndi_MainThreadProgAtrac` (21 -> 15).
- **`andi 0xFFFF` and `andi 0x8000` separated** from an `unsigned int` parameter: `(unsigned short)flags & 0x8000`
  (`(flags & 0xFFFF) & 0x8000` is folded into a single `andi`). With that and `SndObj *o;` declared before the initializers
  (`data`, `d`), `Sndi_Play` went from 24 to 0.
- **Rereading an element of a local array already loaded** (`lwc1 c[5]` twice, with no store between them): only
  `((volatile float *)c)[5]` at the 2nd use reproduced it (`EhGum_CheckInView`, same size from then on, 125 -> 60).
  The order of the float computations follows the original: `c[2]` before `c[5]`, `kx` computed only before the 3rd plane.
- **`switch (cond) { case 0: ... }`** keeps the `b; nop` of a test that skips a `b` (mwcc does not invert branches of
  `switch`), but materializes the condition with `slt` (`Snd_InitUseAllInFile`, did not match).
## Round 22 (`menuP`): libshop, libstory, libtitle, libfield

Matched `shop_pack_open` (39), `op_choice` (1), `tfd_chr_copy_draw` (62), `fld_draw_add` (5), `fpt_update` (20),
`fpt_place` (10) and `fld_chr_collide` (6, was in `matching_skip`).
- **`x / 0.5f` divided before loading `z`** (family `fld_chr_collide`/`fld_player_update`/`fpt_*`/`fld_draw_add`,
  the original reads `x` in `$f0`, divides into `$f1` and only then reads `z` in `$f0`): read `x` through a `volatile` pointer,
  `((volatile Vec3 *)&q)->x / 0.5f` (or both through `((volatile Mat4 *)shadow)->m[12]`/`m[14]`, `fld_draw_add`).
  On a constant `FieldChr *c` (`&field_partner.c`), casting the whole struct makes mwcc materialize addresses: use the
  cast on the field's `Vec3` (`(volatile Vec3 *)&c->pos`). `fld_player_update` (f_player.c, not touched) is of the same family.
- **Two `case`s with the same body, one in its own block (`li; b; nop`) and the other in the delay of a `beql` to the end**:
  `case 2: case 3: swap = 1; break;` (a single body); with repeated bodies mwcc 219 merges the two (`tfd_chr_copy_draw`).
- **`default` that does `li a1,1` instead of reusing the `1` of the `case 1` test**: `case 0: default: n = 1;` as the
  FIRST label of the `switch` (`op_choice`; search over the 120 orders of the labels × 4 forms of the `default`).
- **Loop counters created below the induction variables** (`$s` of `c` lower than `j*2`/`c*2`): the counter was a local of the
  FUNCTION already used earlier (`i`), not a block local; `int cnt = 0;` in the declaration (dead initializer)
  changes the creation order of `cnt`/`ids` without generating code; search loop by pointer `for (l++, j = 1; j <= 3; j++,
  l++)` (`shop_pack_open`).
- **`lui/addiu` of a table in `.data` before the `sw ra` of the prologue** (`fld_dir_vec`): reproduced with the function's `static`
  with an initializer (`static Vec3 dd[8] = {...}`), but `field_dirs` is also read by `fld_dir_from_vec`: no shape.
- No shape: `st_mail_find` (the only `lui; addiu; lw 0(r)` in the whole game: `&st_mail_tbl` materialized before the `lw`;
  tested whole constant, pointer, zero index, `volatile`, indexed loop), `tdl_rules_draw`/`ttab_draw` (the mode
  with no cleanup after a likely in a function that returns a value: `beqzl` to the next instruction, `b; nop` unfilled),
  `tpanel_draw_split` (24: arguments of `tframe_cursor` and `i`/`iy` of the loop of `b->draw`, searched counter × `y` ×
  order), `shop_open_layout` (14: the `sceVfpuVector4Set` of `card_ctrl1` reads `card_up.z` first with `shop_open` in `v1`).
## Round 22 (`drawP`): libduel_draw/libduel_mgr, near-matches and medium rewrites

Matched `dd_fx_aura_halo` (241 -> 0), `dd_cobj_goto` (192 -> 0), `dd_fcam_from_tms` (89 -> 0), `guide_draw`
(224 -> 0) and `dd_orb_draw` (2 -> 0). New idioms:
- **Boolean materialized with the test that skips a `b`** (`slti at; beqz at,L1; nop; b J; move v0,zero; L1: li v0,1`)
  in a function that returns a value: `static inline int f(int id) { if (id >= 247 && id <= 289) return 0;
  return 1; }` and `if (!on) x = 0.0f; else x = 1.0f;` (`dd_fx_aura_halo`). Other forms of the helper (`||`, `else`,
  `return !(...)`) do not give it.
- **`a << 24` recomputed (no CSE) at the second use**: `(unsigned int)a << 24` in one of the two.
- **Fields of a struct parameter reread from the stack after each call** (mwcc kept them in `$s`): take the address of the
  parameter in a copy, `*(DdPos *)&o->home = *(DdPos *)&from;` (`dd_cobj_goto`: zeroed the rest of the function at once).
- **`(unsigned int)(z - 12) < 4` = `sltiu`**; the signed `z - 12 < 4` of the draft was a bug (it held for zones 0-11).
- **A condition with `||` for two paths that write the same field and fall into the same block** (`beqzl ... sh` with the
  copy of the first store in the slot): `if ((t < dur && !b7 && !c0) || a1 || a6 || a7 || b0) { ... return; }` instead
  of a `goto` into the middle of the block.
- **Controlled strength reduction** (`dd_fcam_from_tms`): `TRACK(k + 0U)` prevents `k * 8` from becoming an induction (the
  original does `sll` at each use); `(tms->chan + 1)[i]` gives the induction `i * 8` with the `+8` in the offset of the `lhu`;
  `for (...; k += 16, i++)` puts the increment of `k` before the inductions, as in the original.
- **Parameter with a `$s` lower than the loop counter**: parameter `void *in`, local `DdTms *tms;` declared
  right AFTER `int i;` and assigned at the start (`tms = in;`), with the initializations of the other declarations
  moved to after it.
- **Induction created after the loop pointer** (`li s3,4; addiu s1,s7,160; li s0,180`): `xo = io * 45;` inside the body
  instead of `xo` in the header of the `for` (`dd_orbs_update`).
- **Copy of a pair of floats with both loads before the two stores**: `*(DdXy *)&sp->x = *(DdXy *)&o->x;` (local struct
  `{ float x, y; }`); a `DdXyz` copy interleaved in the original = three field-by-field assignments
  (`dd_fcam_from_tms`, light case 2). Test both forms.
- **New block pointer for a loop** (`{ DdSpark *q; ... }` in the loop that draws the sparks) fixed the rotation of
  `$s` of `list`/`set`/`p`/`sp` all at once.
- **Local model copied only inside an `if`** (`lh/sh` after the test): declare the initialized vector in the block of the
  `if` (`guide_draw`); at the top of the function the copy moves up to the prologue. The global that served the asm disappears.
- **Allegrex `max` in rewrites**: `w[0] = w[1] = ALLEGREX_MAX(w[0], w[1]);` writes `w[1]` before `w[0]`.
- Unresolved: `dd_orbs_update` (16 words: `$f20`/`$f22` swapped between `one` and `amp` and two stack spills swapped;
  order of declarations, blocks and names tested) and `dmgr_pt_sprite` (the original keeps `x` in
  `s8` and spills `p`, the pointer of `file` and `y`).
## Round 22 (`engP`: libduel_eng, near-matches)

Matched `duel_place_monster`, `duel_place_st` (was in `matching_skip`), `duel_088A2950`, `duel_08889BE4` and
`duel_req_move_card`; `duel_088C4864` went from 65 to 7 words.
- **`duel_order_ctr` is `duel+0x3770`**: read as a field (`*(int *)((char *)&duel + 0x3770)`) with a prefix `++` in the
  assignment (`s->unk4 = ++CTR;`), the store of the counter comes before the `sh`s in the slot, as in the original (mwcc no longer
  separates the two accesses to the same object `duel`). With the loose symbol, `CTR++; s->unk4 = CTR;` or only the
  field without the prefix `++` do not reproduce it.
- **Two tests that fall into the same `return K`** (`beqzl` + `li K` straight to the epilogue in the 1st, `li K; b end; nop` in the 2nd):
  a single `if (A == 0 || B == 0) return K;` (`duel_088A2950`). The common `return 0x7C` of `duel_08889BE4` came out of
  `if (CARD_IsMonster(id) != 0) { ... } return 0x7C;` instead of the inverted test with its own `return`.
- **Address `&a->w[p]` kept in a `$s` between the test and `a->w[p]--`**: `a->w[(int)p]--` makes mwcc redo the
  address (different type, no CSE). Global struct pointer in `$s` (`lui/addiu s2` in case 0x7D): the global that is a
  field of another struct (`duel_w_0891525C` = `duel_w_08915258.cards`) accessed as a field.
- **Searching the order of the commands solves the scheduling** (`duel_req_move_card`, 25 -> 0): `i = t >> 16` right after
  the call and the fields of `loc` before `w`; 3360 topological orders of the 8 assignments, 3 processes, ~8 min.
- **Expression temporary instead of a variable** (`duel_088C4864`): `q = 1 - tp;` before each loop gave `q` and the
  induction pointer of the loop swapped; with `1 - tp` directly in the arguments mwcc creates the temporary after the
  pointer and the colors match (65 -> 10). The loop counters (which variable each loop reuses and the position of the
  declaration) came from random search (`build/tmp/<x>/` with a copy of the `.c`, evaluation ~0.4 s). The `or a0,v1,v0`
  of `case 0x15D6` only stayed in the original's order by rereading `card.id` (CSE with the value of the `switch`).
- Still in asm: `duel_088042D4` (21: copy of parameter `a` to `s7` scheduled before the 1st `jal` in the original;
  local `f = a` in any position, types, K&R, player pointer: nothing changes), `duel_088C6BC8` (54: rotation
  p/ban/grave; order and type of the declarations, own or block counters, order of the commands at the top:
  1500 mutations with no improvement), `duel_field_controller` (102: the order of the declarations changes nothing, not even with all
  the loop variables at the top; explicit `ofs`/`zo` give the same CSE), `duel_0880C15C` (20: the original computes
  `(1 - p) * 55` before `tz * 11`; integer forms, comma and local `q` do not reproduce it).
## Round 23 (`deckQ`): dk_/ds_/dt_/sc_ family, `volatile` and a cast that cuts the CSE

Matched the four `*_draw_row`, the eight `*_draw_rows[_small]` and the four `*_focus_update` (the last two families were in `matching_skip`); `sc_draw_counts` 82 -> 21, `dk/ds_search_finish` 16 -> 8.
- **Load moved into the delay of a branch** (`*_draw_rows`: the `lhu row_w` of the join of the `?:` of `DK_ENT` went into the delay of the `bnez`, and the original does `bnezl` with the `sll` of the branch): read the field through a volatile pointer,
  `*(volatile unsigned short *)&lay->row_w`. The cast of the whole struct (`(volatile DkLayout *)lay`) makes it worse.
- **Loads of two calculations interleaved** (`*_focus_update`: the original reads `x, grid_x, cx, y, ...` and writes `w = 23`
  after all the loads): only `*(volatile short *)&lay->x` in the first part of `x`, and the writes in the natural order
  `x, y, w, h` (24 write orders without the volatile did not work). It is worth testing the volatile on ONE read at a time and
  then permuting the commands. `sc_draw_counts`: `*(volatile int *)&...total` puts the load before the `sh`.
- **`andi` of a u16 local reused between branches** (`*_draw_row`: in the original `tx << 6` redoes `andi v0,s4` and
  each branch has its own): `(unsigned int)tx << 6` (the cast changes the expression and mwcc does no CSE with the uses of `tx`
  in the branches) and the name read before (`name = CARD_GetCardName(id); YgFont_PrintLine64(..., name)`).
- **`addiu; andi` repeated at the end of both branches and `andi sN,sN` at the join**: the assignment (`tx += 193`) is at the end
  of each branch, not after the `if`.
- **First turn of a loop unrolled with the pointer already in `$s`** (`sc_draw_counts`, `lui s5` + `move s4,zero`
  before a loose call, `i` continuing in the next loop): it is a one-turn loop `for (i = 0; i < 1; i++)`.
- **`beqz` for `case 0` + `b` for the rest** (`sc_draw_row`): `switch (sc.kind) { case 0: ...; break; default: }`.
- **Halves of a packed return** (`ds_list_count_id`, `ext a0,v0,16,16` + `andi` in u16 locals): `hi = r >> 16;`
  `unsigned short` locals, and the low half reassigned to itself, `a = (unsigned short)a;` (with a new local mwcc swaps the `$s`).
- **u16 local spilled with `sh` at the moment of the assignment** (`*_draw_headers`, `id`): `volatile unsigned short id`
  reproduces the `sh`/`lhu` (203 -> 113), but passes `andi a0` instead of the constant; not applied.
## Round 23 (`engQ`: libduel_eng, queue and retests of `matching_skip`)

Matched `duel_088C4864` (7 -> 0), `duel_08871B14`, `duel_08844C2C`, `duel_08884118`, `duel_field_base_stats` (90 -> 0)
and, from `matching_skip`, `duel_req_flip`, `duel_req_order`, `duel_req_activate`, `duel_088D2760`, `duel_088C626C`,
`duel_088119FC`, `duel_088905D0`; `duel_088042D4`, `duel_08858440` and `duel_08858E2C` already matched without changing the source
(it is worth running `asm_try.sh` over the whole `matching_skip` from time to time).
- **Two identical loops that change only one constant = `static inline` helper called twice**
  (`duel_dmg_trigger` in `duel_088C4864`): mwcc creates the variables of the inline again at each call, in the order of the
  declaration in the helper, and the rotation of `$s` between the outer counter and `q` that no order of the function's declarations
  solved vanishes. The type of `q` (`int` instead of `unsigned int`) decided between `q` and the induction pointer.
- **`(z & 0x1F) * 2 | ((int)p & 1)`** instead of `(z & 0x1F) << 1 | (p & 1)`: the original does the `andi p,1` before the
  `sll` of `z`. Only the combination (`* 2` and the cast) reproduces it; it solved three functions of `matching_skip`.
- **Unfilled `b L; nop` to a final `move v0,zero`** (the `default` of `switch (duel_step)`): the `switch` was in the
  `else` of `if (a->b3_4 != 2) {...} else { switch ... }` with a single `return 0` at the end (`duel_08884118`).
- **`bnezl` + `li v0,1` of the shared end**: `goto ok;` to an `ok: return 1;` at the end instead of `return 1` in the
  `default` (`duel_08871B14`). `return best == q ? 1 : 0;` in place of `return best == q;` gave the `b` filled with
  the `lw ra` and the `v0 = 1` reused (`duel_088119FC`).
- **Operands computed before the `jal` that goes into an argument** (`field_get_card(p, z) & 0xFFFF` in the 1st argument,
  with the rest of the code and the address of the slot ready before): the `z` of the `default` read into its own `int`
  (`w = duel_w_08919608;`) instead of reusing the `unsigned int z` of the loop (`duel_08844C2C`).
- **Effects loop with chained tests** (`duel_field_base_stats`): `switch (k) { case 2: case 4: case 5: switch
  (src) {...} }` (the `beq; nop` + `b` are from a `switch`, not from `||`), the effect pointer reused for the next one
  (`ef = &duel.effects[ef->next]`), `unsigned int` index with `(unsigned short)e` only where the original does `andi`;
  `((unsigned short)r >> 8) & 0xFF` gives the `ext` that `(r & 0xFFFF) >> 8 & 0xFF` folds into `srl`.
- **Dead initializer `unsigned int z = 0;`** in a reused variable (zone and then offset) swapped the `$s` of `1 - p` and
  of the offset (`duel_088905D0`). A sweep of `= 0` on each local of the other `matching_skip` entries changed nothing.
## Round 23 (`uiQ`: libshop, libfield, libstory, libtitle, libtutorial, librecipe_viewer)

Matched `shop_open_add` (71% fuzzy), `fld_scene_input` and `fclk_time_draw` (these two were in `matching_skip`);
`fld_chr_draw_model` reaches 0 words but cannot be promoted without `fld_chr_sprite_quad` (jump table).
Drafts: `shop_result_input` 344 -> 2, `st_chr_update` 145 -> 15, `shop_item_key` 56 -> 20, `shop_list_row`
294 -> 159, `shop_open_layout` 14 -> 4, `tut_script_preload_faces` 12 -> 9.
- **A `volatile` read fixes the order of the argument loads**: `((volatile FclkPos *)p)[6].x` makes `p[6].x` be read
  before `p[6].y` (`fclk_time_draw`); `((volatile Vec3 *)&pl->pos)->x / 0.5f` puts the constant 0.5 in the original's register
  (`fld_scene_input`); `*(volatile int *)&c->anim` reads `anim` before `dir` (`fld_chr_draw_model`). For an argument that the
  original loads FIRST although it comes last: read it through a volatile into a block temporary before the call
  (`float z = vol->z + 2.0f; sceVfpuVector4Set(..., z, 1.0f)`, `shop_open_layout`). The volatile only orders the loads
  among themselves; it does not stop the scheduler from moving stores (the `rv_menu_open`/`fclk_list_setup` family remains).
- **Constant reused from a register** (`move a0,s1` / `move v0,s1` with `s1 = speed = 1` in place of `li 1`):
  the variable is `int` and changes by `speed += 2` (not `speed = 3`); with `+=` mwcc knows that `s1` is 1 on the path to the
  `return 1` and uses the register (`shop_result_input`). Probably the same cause in `tfd_regulation_select` (the constant 1
  in `a0`), not found.
- **Several `Vec4`s of different blocks on the stack**: the original declared them all at the top of the function; the order on the stack
  (higher address = declared earlier) gives the order of the declarations, and the copies become assignments (`e = shop_open_v3;`).
- **`andi` of a parameter computed before the `jr` of a `switch`** and reused in a `case`: the callee's prototype in the
  caller's file is `unsigned short` (the original declared it this way; the definition is `int`): prototype under
  `#ifdef __MWERKS__`, the `int` in the `#else` for the port. An explicit `(unsigned short)` in the call masks again.
- **Backward search loop with a pointer** (`addiu t5,-10` with the guard `bltz` and `bgez` at the end): `k = n - 1; if (k >=
  0) { T *it = &tab[k]; do { ...; it--; } while (--k >= 0); }`; the `for` with the pointer in the header does not give the guard.
  Index read before `n_items++`: `int j = idx[i];` as the FIRST declaration of the block (`shop_open_add`).
- **`li K; addu r,K,x`** instead of `addiu`: `y = row * 0x2D; y += 0x1A;` (`shop_list_row`); a repeated `andi` at the use of an
  already masked value came from the macro `PT(0, atk)` (its `(unsigned short)`), not from `atk << 16`.
- **Search loop not rotated** (test at the top, back `b`): `for (;;) { if (*t == key) break; t += 25; }`;
  `switch (mode) { case 0: ...; break; case 1: break; }` gave the `b` with the `lw` copy of the empty branch (`st_chr_update`).
- No shape: `tfd_main_text` (8: the original computes `y + 16` and the `move a1,a2` before the `sw ra`), `fface_free` (5: the copy of
  `f` to `$s1` comes out in the delay of the 2nd `beqz`), `fld_chr_tex` (6: the tests come out 3, 1, 2 with bodies equal to those of the
  original; 72 orders of `case`/`default` tested), `st_chr_step_value` (10: registers of `level`/table; 288
  orders of declaration/assignment × types), `shop_result_input` (2: `b; nop` after the `YgSys_SndPlaySE` of step 1, ours fills it with the
  `move v0,zero` of the target), `op_bgm` (4: the mode with no cleanup after a likely appears with an artificial `return`;
  no plausible one found).
## Round 23 (`bootQ`): BOOT, rewrites from the asm

Matched `EhMath_Spline_Prepare` (was in `matching_skip`), `EhMath_Spline_Prepare_RingBuffer`, `Efs_PrimXYZListF32_BillboardLineStrip` and `menu_draw`;
`YgSys_PerfectDetail_Draw` 588 -> 89, `ltgModel_Draw_DynamicToonTexUse_Pre` 306 -> 40, `Efs_Misc_VectorLinear` 102 -> 51, `YgSelWnd_Cont` 415 -> 282.
- **Address that the original recomputes instead of sharing** (`addu v0,base,i16; addiu a2,v0,512` after having already used
  `base + i16`, or two induction pointers with the same start): write one of the uses as a byte offset,
  `(Vec4 *)((char *)w + (i << 4) + 512)` or `(Vec4 *)((char *)w + (i << 4))`. The different tree prevents the CSE and the single
  induction (`EhMath_Spline_Prepare` 56 -> 0, `EhMath_Spline_Prepare_RingBuffer`).
- **Divisions computed before the first call but sunk by mwcc to the use**: mwcc propagates to the use a local assigned only once;
  reusing the same local in another loop (`cur`/`next` also assigned in the back loop) keeps the computation in the
  source's place.
- **`{0, 0, 0, 1}` model from which the original copies only the word that is not overwritten** (an isolated `lw v0,modelo+12; sw`,
  and the other words come from the fields): mwcc 219 copies the whole model with `Vec4 t = {v[0], v[1],
  v[2], 1.0f}`. It reproduces with `t.x = v[0]; t.y = v[1]; t.z = v[2]; *(int *)&t.w = *(int *)&modelo.w;` with the model
  a named global (`Efs_PrimXYZListF32_BillboardLineStrip`).
- **Locals of an inline function sit below the caller's locals on the stack**: the `size`s of `TOON_ALLOC` (macro
  with `&size`) were above the vertex models; as `static inline` the sublist's allocation puts the
  sizes at the end of the frame, as in the original (`ltgModel_Draw_DynamicToonTexUse_Pre`). It holds for any macro with a local whose address is taken and whose stack position does not match.
- **`b X; ... X: b end; nop` (branch to a branch in only one path)**: ternary in place of `if/else` with the same
  assignment (`*dl = f ? f(...) : g(...);`): the common `sw` goes into the delay slot and the branch points to the
  next `b` (`menu_draw`).
- **Early exit of a `*_draw` screen with `beql K -> epilogue; beqz -> epilogue; nop`**: `switch (estado) { case 0:
  case 4: return; }` turns the mode on with no post-likely cleanup without inverting the tests (`YgSys_PerfectDetail_Draw`, as in the screens of
  round 19).
- **Field test after another `return`**: `if ((d = &w->def)->visible == 0) return;` puts the `addiu d` in the delay
  slot of the test, as in the original.
- **New expression temporary instead of reusing the variable**: the count of the centering block in
  `menu_draw` was another local (`int m`) and not the `n` of the list (the spilled `n` changed its position on the stack).
- Logic bugs found in the drafts: `YgSelWnd_Cont` read `pad->b.dir_rep`/`trig` where the original reads `trig`/`rep`;
  `menu_draw` did not keep the return of `YgSelWnd_DrawSelectItemBG` (which returns the list: `void *` in `menu.h`);
  `YgSys_PerfectDetail_Draw` had `EhGe_GetInfo()[1]`/`[0]` swapped between the two calls.
- No shape: `YgSelWnd_Cont` (the mode with no post-likely cleanup in a function that returns a value, `li v0,-1; b; nop`),
  `Snd_StopAll`/`YgAdh_Game_ActTrans128` (order of the operands of `bne`/`addu`; tested the order of the operands, casts,
  `volatile`, own variable for the offset).
## Round 23 (`drawQ`): libduel_draw, rewrites from the asm

Matched `dd_ev_11`, `dd_cobj_to_top`, `dd_mark_move`, `dd_face`, `dd_board_card_draw` and `dd_counter_draw` (2744 B,
615 -> 0). `dd_board_cards` was redone from the asm and stays in `@asm` (the second pair of loops belongs to the family of the kept entry test). New idioms:
- **Chained halfword RMW without a zeroing loop** (`lhu` of the uninitialized local; `and/or; andi 0xffff` per
  field; a single `sh`) followed by a copy of a `.data` "global" (`lhu`+`ext` or `lbu`+`sb`): it is an initializer with a
  **non-zero constant** field (`DdPos at = { p, zone, 0, 1 };`). mwcc copies the constant fields from an anonymous template
  that it puts in the object's `.data` itself: the "globals" `dd_pos_up`/`dd_pos_up2` were these templates
  (`// @data` in the file and the symbols disappear). Without a non-zero constant field, it comes out as the zeroing loop + `sh` per field.
- **Stack order of `DdLoc` locals passed by value**: compound literals directly in the arguments
  (`dd_view_locs_set((DdLoc){ me, zone }, (DdLoc){ tp, tz })`, the arguments evaluated from right to left).
- **Locals of a `static inline` are created after all those of the function**: they stay below them on the stack
  (`dd_board_card_draw`: the dead scale vector in an inline helper went below the `DdLoc`).
- **Order of the commands decides the `$s` of the parameters**: in `dd_mark_move`, writing all the fields of `m->at`/`m->to`
  before those of `p` (and not interleaved) put the parameters in `s0-s3` below the pointers; no declaration order changed it.
- **Float in the parameter position**: `move`/`mov.s $f20` of the prologue and `a0` before the `mov.s $f12` in the `jal`'s slot
  tell where the float is in the list (`dd_face(list, x, y, k, ...)`, `dd_board_card_face(card, scale)`); the callee's code does not change.
- **`x / 2L`** in one of the two uses prevents the CSE of a division that the original does twice (`dd_face`).
- **`ext v,v,4,1`** of a word bit: `(*p >> 4) & 1` (not `& 0x10`).
- **Float constant written with an integer `sw`** (`lui; sw` instead of `mtc1`): `if/else` assigning the field in each
  branch; the ternary goes through `$f0`.
- **`#pragma opt_decomposeaggregates off` only in one function** (with `reset` afterwards, under `#ifdef __MWERKS__`): struct/array copies
  in a block (`lwc1/swc1`) through a temporary. With it: struct value returned by a `static inline` that copies field by field
  (`t.r = c->r; ...; return t;`) = `lbu/sb` to a temporary + block copy; compound literal
  `v = (DdI2){ { a, b } };` = zeroing loop in the temporary + copy; `x.b = x.b * 1.0f` keeps the conversions
  and folds the product (`*= 1.0f` disappears entirely; an inline's `1.0f` parameter does not fold: use a macro).
- **Variables that exist only in one stretch** (`w`, `h` of `dd_counter_draw`) in a block: they swap `$s` with a parameter
  when no declaration order solves it.
- Still in asm: `dd_board_cards` (the family of the entry test; the `DdLoc` of the 2nd `dd_cursor_get` entire in `s0`),
  `func_08822C2C` (logic checked: only the family of the entry test).

## Round 24 (`fableE`: libduel_eng, rewrites from the asm of the large functions with low fuzzy)

Matched `duel_eff_f8b34`; `duel_08842D98` 328 -> 1, `duel_088BD4E0` 277 -> 8, `duel_08838A84` 552 -> 32,
`duel_08817598` 1274 -> 441 (same structure, only `$s` coloring), `duel_ai_sum_088239EC` 431 -> 92 structure lines. Tools of the worktree (`build/tmp/fableE/`, not versioned): `sw.py LO HI` (extracts the chain
`li; beq(l)` of a linear `switch` from the asm and prints the `case` groups by body, in the order of the bodies, labels in
the reverse order of the tests), `reorder.py` (reorders the `case`s of a draft to that order), `fd.py --struct`
(side-by-side diff with registers, relocations and masked targets: separates structure from coloring), `jals.py` and
`consts.py` (multiset of `jal` and of constants/offsets of the original against the `-DNON_MATCHING` object,
with `EXTRA_FLAGS="-inline all"` for drafts with `static` helpers), `vt.py` (N textual variants per
compilation), `hill.py` (random descent over the order and `int`/`unsigned` of the declarations).
- **Order of the `case`s of a large linear `switch` = order of the bodies in the asm.** The draft of `duel_08817598`
  (5.8 KB, 37% fuzzy) had the 33 groups in the order of the tests (that of the pseudocode), which is the reverse of the source: just
  reordering took the structure from 2191 to 262 lines. Groups whose labels come out of `sw.py` already in the right order.
- **Logic bugs found in the asm** (`duel_08817598`): the 2nd call of `duel_0880A54C(a, 1 - q, -1, 1)` had the 4th
  argument 0 (the `bltzl` repeats `li a3,1` in the delay slot before the call); the condition of case 0x1889 is
  `(f >> 22 & 1) + (f >> 23 & 1) != 0` (`ext; ext; addu; beqz`), the draft had `!=` between the bits; case
  0x1362/0x1420 calls `duel_088A8D40(a, a->player, duel_atk_tz)` (the original reloads `lbu 2(s3)`), the draft passed `duel_atk_tp`.
- **Shared byte of bitfields**: the original keeps `lbu v0,2(a)` alive from the top to case 0x1690 (the chain
  chain of tests uses `v1` until there and `v0` afterwards) and extracts `a->zone` from it with `sll 26; srl 27`. mwcc does not CSE
  `a->player`/`a->zone` (test in `t/cse.c`): the source read the byte into a local, `w = ((unsigned char *)a)[2]; p = w
  & 1;` and `w << 26 >> 27` as the zone. Only then does the chain change from `v0` to `v1`.
- **Inline helper of the original with the player as parameter** (`duel_10D3`): `andi a1,a0,1; beq; move s2,a1` and
  `subu s2,v0,a1` = `p = a->player; q = p;` with the `case`s writing `q = 1 - p` and the test `duel_atk_tp == p`; a
  `static inline` with `q` modified in place (`q = 1 - q`) gives `andi s0` directly and a materialized return.
- **Maximum in a ternary with the repeated call**: `beqzl at,body; copy; b continues; nop` inside a `for` =
  `v = duel_field_atk(...) < v ? v : duel_field_atk(...);` (`if (v <= f()) v = f();` gives `bnez; nop`).
- **`duel_phase` is `unsigned int`** (`sltiu` for `< 2`); `(unsigned int)(a->kind - 0x12) < 2`.
- **Ring `duel_chain.uids` with unrolling by 8** (`duel_088BD4E0`): the original rereads the header and `cnt[j]` at
  each `sh` and unrolls the loop by 8 with `lui` in `t1..t9`; the source wrote `duel_chain.uids[(duel_chain.uids_head
  + n) & 0x7F] = j` (fields of the same object). With `duel_w_089147E8[...]`/`duel_w_089147E4` (loose symbols) the
  mwcc hoists the header, does not unroll and reserves 112 bytes of stack instead of 128. `(int)c >> 16 & 0xFFFF` gives the
  `ext`; `int i` for the zeroing loop (`slti` instead of `sltiu`); `i <= 12`/`lv <= 4` for `slti at`.
  7 words remain at the top (`sw` of `p` before the `ext` and `sw` of `max` before the `bnez`): no shape changed it.
- **`switch` with 2 cases instead of `if`/`if`** (`duel_08842D98`, case 0x14): tests `beql 5; beql 3; b default`
  with the body of 5 after the body of 3 = `switch (w) { case 3: ...; break; case 5: ...; return 0; }`.
  `if (f() != 0) { if (w != 0) return 1; ...; w = 2; } return 0;` gives `beqzl; move v0,zero` directly + `beqz; nop; b;
  li v0,1`. The loop of case 0x1E is the same as that of `duel_08843344` (matching neighbor): `pl = (DuelPlayer *)((char *)&duel +
  ofs)` as the 1st instruction of the body (the `beq; nop` of `if (phase == 2 || phase == 4)` only comes out without a copy if the body
  starts with `lui v0`, which the next test uses), the mask `(p << 31 & 0x80000000) | 0x600000 | ...` inline in the
  argument (mwcc hoists it after `z = 0`; in a local it comes out earlier). The types of the declarations (`int b24`) came out of
  `hill.py`. One word remains: `or a0,v0,s0` against `or a0,s0,v0` in the argument of `duel_0884AF20(1 << phase | n | m)`;
  no association, type or order of the assignments reverses it.
- **CSE of the player's base between two loops** (`duel_08838A84`): the original recomputes `&duel + (q & 1) * 4012`
  before the 2nd loop; the 219 kept the one of the 1st in a `$s`. `&duel.players[(int)q & 1]` in the 2nd loop (different type, outside the
  CSE: idiom of round 18) removed 300 words.
- **Two equal bodies that the 219 merges** (`case 0x154C: f = 1; break; case 0x1954: f = 1; break;`; the original has
  `li; b join` for one and `li` falling into the join for the other): the source was `case 0x154C: f = 1;` **without `break`**
  falling into `case 0x1954: f = 1; break;` (the dead store stays as its own body). The same pair appears in the `ok` `switch`
  of `duel_ai_sum_088239EC` (group 0x12B1 falling into 0x19F4).
- **Dead copies in a function that returns a value** (`duel_ai_sum_088239EC`): the original has the "mode" of round 19
  on (1st instruction of each `case` body copied to the delay slot **and** kept in the body); an `else return;`
  with no value in case 8 turns the mode on in the 219 (92 -> 73 lines) but loses the `li v0,1` of the original `return 1`. A lead
  for research: the original source had a `return;` with no value in an `int` function in some branch.
- **Coloring without a shape** (falls into the "register rotation" family): `duel_08817598` (a/id/mask/b in
  s1/s2/s0/s3 in the original, s2/s0/s1/s3 here; order/type of the declarations, K&R, `register`, type of `id`,
  loop counters by random search change nothing; the mini-test `t/col.c` shows that a loop or the number of
  `case`s changes the color of the parameters with no visible rule), `duel_0883F3A0` (79: p/ofs/prot/b24 rotated),
  `duel_08838A84` (32: 2nd definition of `q` becomes another web), `duel_088862DC` (14: the original narrows `p` with
  `andi 0xff` before the `andi 1` of the index; 20 forms tested).

## Round 25 (`drawR`): all of `dd_hand.c` and `chr_icon_draw`

Matched `dd_cobjs_init`, `dd_hand_layout0`, `dd_hand_layout1` (52%/49% fuzzy, redone from the asm) and `chr_icon_draw`.
`dd_fx_shatter_update` stays in `@asm` (see the end).
- **"Globals" read by `lui/lwc1` only at the top of a function and copied to the stack were templates of local initializers**
  (`dd_hand_pos0/tilt0/down0/zaxis0`...): `DdXyzw tilt = { 0, 0, 1, 0 };`, and a `DdPos at = { 0, 11 };` all constant
  passed by value comes out as `lh a2,%lo(template)` directly in the argument. Each template is its own `.data` section
  in the object, in the order of the **declarations** (not of the use): the 2-byte `DdPos` went after the vectors until it was
  declared first in the block. The file's `// @data` covering the templates and the symbols disappear. Check the values
  against the original `.data` when rewriting (`make check` reports the swapped template; player 1's axis is `{0,1,0,0}`).
- **Zeroing loop + `lui; sw` of a float constant + `lwc1/swc1` copy** to another vector: a compound literal with a
  **non-constant** value for the compiler (`float w = 65.0f; step = (DdXyzw){ w };`); with the literal `65.0f` the
  copy of a template comes out. One `temp` per branch (each compound literal has its own slot).
- **`start = base;` repeated in each branch** (three copies in the asm) was in the source in each branch; mwcc does not duplicate.
- **Copy of the cursor's `DdLoc` by `lh/sh`**: `*(short *)&cur = *(short *)&t;` (idiom of `dd_board_cards`), `cur`
  declared before `t` for the stack order.
- **`seb` before the `andi 1` of a 1-bit bitfield** written from an `int`: `o->b6 = (signed char)quick;`.
- **Doubly linked list**: `o->prev->next = o;` (store through the pointer just written) instead of `b->free.next = o;`;
  the loop counter that swaps `$s` with the pointer is resolved by reusing the counter of an earlier loop.
- `chr_icon_draw` (94.9%): linear `switch` with the `case`s in the reverse order of the tests and `u = v = 0` assigned after the
  call (the original zeroes in the delay slot of the 1st `beq`).
- **Logic bug** (`dd_hand_layout1`): the original calls `memcmp2(&o->rot1, &rot, 16)` and discards the result,
  passing `sound = 0` to `dd_cobj_move` (the draft computed `snd` as for player 0, with the test of `a5`).
- `dd_fx_shatter_update` (4.8 KB, 1079 words, 205 structure lines): the rest is the scheduling order of the
  draws/divisions in the block of the speeds and sparks (the original divides `R2/32767` right after the 2nd draw) and
  coloring; the inverted sign macro, a `static inline` helper, `+=` with a value and per-axis temporaries make it worse.
## Round 25 (`engR3`: libduel_eng, near-matches)

Matched `duel_08842D98` (1 -> 0) and `duel_088420F4` (167 -> 0, it had never entered the queue); `duel_08850164` 34 -> 9.
- **Order of the operands of `|` with calls = evaluation order**: mwcc evaluates the RIGHT operand of `|` first.
  `m = f() ? 0x20 : 0; n = g() ? 8 : 0; h(1 << ph | n | m)` left `or a0,s0,v0` (no association, type or
  order of the assignments reversed it); with the calls inside the expression, `h((g() ? 8 : 0) | 1 << ph | (f() ? 0x20 : 0))`
  calls `f` first and comes out `or a0,v0,s0`. Test the 12 permutations/associations (`build/tmp/engR3/v1.py`).
- **Machine step that is a field of `Duel` read through a pointer** (`duel_w_08919600` = `duel.unk37a4`):
  `#define DSTEP (*(unsigned int *)&duel.unk37a4)` at all the accesses of the function. With the loose symbol mwcc
  eliminates the `step++` at the end of a `case` that falls into a `case` that overwrites the step in both branches (the original
  keeps the store) and fills a `beq` of the `switch` with `li v0,1` (`beql`); through the pointer, none of that. In
  `duel_08838A84` (`duel_w_08919610` = `duel+0x37B4`) the same change gets worse (32 -> 532): it is only worth it where the dead store
  appears.
- **Invariant hoisted after the loop guard**: `p = 1 - p;` before `for (; g < 10; g++)` computes `1 - p` before the test; the
  original computes it in the preheader (after the `sltiu; beqz`). With `1 - p` written as an expression at each use
  inside the loop (`duel.players[(1 - p) & 1]`, `f(1 - p, z, 1)`) mwcc does the CSE, hoists it to the right place and the colors
  `z`/`1 - p` match (a local `q = 1 - p` in the body, of any variable or type, does not).
- **Block variable/reuse to separate webs**: the zone of `duel_slot_e1854` in two `case`s was the same function-level `lz`; with
  `unsigned int lz` declared in the body of the loop of one `case`, `n` (already declared, unused there) for the
  player, and `k` for the zone in the other `case`, the colors of the two match. Mass renaming with `re.sub(r"\bnome\b")`
  per `case` (search of name pairs, `v15.py`) is cheap and found both.
- **Callee called with no argument in the original** (`jal; nop` with no `move a0` right after another call with the same
  argument): `duel_0884ED08()` after `duel_0884F930(cur)`, which is a leaf and does not touch `a0`, so the callee receives
  `cur` by chance. Under `__MWERKS__` a K&R prototype `int duel_0884ED08();` and a call with no argument; in the port, with `cur`.
- **Locals of a `case` declared in the block by random search** (`brand.py`: order × `int`/`unsigned` × presence,
  6 processes, 500 variants in ~2 min) took the case 0xB of `duel_08850164` from 32 to 9; the rest is the swap of the
  field pointer/`code` (s2/s1), which neither the explicit pointer, the mask in a local, the inline helper for the three
  equal tests nor the forms of the test change.
- No solution: `duel_088BD4E0` (8: `sw` of `p` before the `ext` and `max` before the `bnez` in the original; the index
  `c & 0xFFFF` in a local, in `i/j/k/n`, `(unsigned short)c`, `if ((max = ...) == 0)`, `volatile`, order/type of
  the declarations (hill 150) do not move them), `duel_08838A84` (32: the colors of `1 - p`/`q & 0xFF` in case 2 with locals of
  block, variable swap of flag/counter and types; permutations of the final `|`; `volatile`/FIELDQ macro/local for
  `duel_atk_zone` in the body 0x18AB).
## Round 25 (`fldR`): libfield, libstory, BOOT

Matched `fld_chr_sprite_quad` (121 -> 0; promoted together with `fld_chr_draw_model` and `fld_chr_model_quads`, whose
jump tables are contiguous: `@rodata 0x08834DB4`), `st_chr_update` (15 -> 0) and `ltgModel_Draw_DynamicToonTexUse_Pre` (40 -> 0).
`Efs_Misc_VectorLinear` 51 -> 49.
- **Float scheduling that "loads all the constants first"** (`fld_chr_sprite_quad`): the draft kept the
  `u0/u1/v0/v1` in locals; the original wrote each vertex in full (`q[2].u = (u + 51) / 512.0f;` repeated in
  `q[0].u`) and mwcc does the CSE. The creation order of the float registers changes and the 121 words disappear all at
  once. Before searching the order of instructions in vertex code, try the version without intermediate locals.
- **Search loop with `bnel` + `slt` in the delay and an unfilled `b` in a `void` function with no `return`** (`st_chr_update`):
  the stretch is a `static inline` with a `return` at each exit (`if (cur == key) return k; if (cur < key || key == 0)
  return k - 1;`), which locally turns on the no-cleanup mode of round 18. The position of the `move a2,zero` before the `move
  a1,s3` came out of also putting the call that produces `cur` inside the helper.
- **`$s` of locals of an inline function used twice** (`ltgModel_Draw_DynamicToonTexUse_Pre`): the value reread at the end of the helper
  (`layer = EhPckt_GetCurType()` for the 2nd time) was **another variable** (`cur`), and `unsigned int size;` comes before in the
  declarations of the helper. The search was by permuting the declarations of a 2nd copy of the inline only for the half
  that differed (37 -> 8); the shape that matched served both calls.
- **`move` of the loop pointer after the `blez`/`bnez` of the guard** (ours puts it before): guarded do/while with the pointer
  assigned inside the guard, `i = 0; if (i < n) { p = v; do { ... } while (i++, p += 2, i < n); }`
  (`ltgModel_Draw_DynamicToonTexUse_Pre` 8 -> 0, `Efs_Misc_VectorLinear` 51 -> 49). `for (i = 0, p = v; ...)` and `p = v;` before the `for` do not work.
- **Sum of shifts** `sll a2,k,4; sll t0,k,8; addu a2,k,a2; addu a2,t0,a2`: `k + (k << 4) + (k << 8)` (not
  `k * 0x101 + k * 0x10` nor `k * 0x111`).
- Initializer models: `toon_ramp0/1` were mwcc's own templates (`RampVtx t = {...}`); when promoting,
  the definitions and the symbols go and the `@data` keeps covering the range.
- No shape: `YgSys_PerfectDetail_Draw` (89: `id` and the temporary of the `lhu` always stay in the highest `$s`; order/position in
  a block of the declarations, explicit assignments of the `= 0`s and types do not change it), `Efs_Misc_VectorLinear` (49: only `$t/$v`;
  720 declaration orders), `tut_script_preload_faces` (8-9: the `sltu` of `!done` rises above the `tut_pc++`; `tut_pc`
  as a field of `tut_script`, volatile, do/while tested), `st_fld_setup_items` (240: equal bodies kept
  separate in `case 1`/`case 27` besides the no-cleanup mode; an artificial `return` turns the mode on but does not separate
  the bodies — the "other mwcc builds" family), `st_fld_place_chrs`/`fbm_input` (stack and order of the stores, not tried
  in depth).
## Round 25 (`engR2`: `duel_run_duel_routine_with_second_argument_zero`, the battle calculation in `battle_calc.c`)

Rewrite from the asm of a 10.7 KB function (never tried): 2543 -> 20 words with `static inline` helpers
(the old asm_try gave 1138 because the `static` helpers were not expanded and only 4.7 KB were compared). The logic
of the draft was right block by block (multiset of `jal` and equal constants); everything was shape. New tool in the worktree:
`fdm.py --regs` (`fd.py` with masked relocations but visible registers), to see the coloring after the structure
(`fd.py --struct`) matches.
- **A `static` helper without `inline` is not expanded**: always compare against the `static inline` helpers (the compiled size
  has to come close to the original's before looking at words).
- **Loose globals that are fields** (`duel_atk_tp/direct/zone/tz` = `duel_special.player[1]/unk8/zone[0]/zone[1]`):
  only as fields (`ATK_*` macros) does mwcc reread each one in the place of the original.
- **Inline helper parameter that the original rereads at each use**: the original rereads `duel_atk_zone` at each call
  of the attacker/defender parts; an `int mz` parameter becomes a `$s` loaded once. Passing the address
  (`const int *mz`, called with `&ATK_ZONE`) and using `*mz` reproduces the reread (406 -> 152 structure lines).
- **Copies of the same code with different `case`s**: the attacker's switch lacks the `case 0x1292` (body
  `if (!attacker ...)`) and the defender's lacks 0x14BC/0x1140/0x1A93. A helper with a constant `attacker` leaves the
  `case` test with an empty body (`li; beq end`); the original was two copies. Separate helpers per side.
- **Order of the operands fixed in the two copies**: in the defender's copy the original compares `p` before `tp`
  (`xor v0,s4,s3`, `beq s4,s3`, `lw 28(s2)` before `28(s1)`): write `fp != mp`, `foe->atk == me->atk` in the defender's
  copy; in the common helper, `defender ? ap != mp : mp != ap` (it disappears after expansion).
- **`if (A == 1) ... else if (A == 16 || A == 12 || A == 11)` with the body of 1 after** = `switch` with
  `case 0xB: case 0xC: case 0x10:` before `case 1:`; `x == 2 || x == 3` becomes `addiu; sltiu` (range); the
  original with `li 2; beql; li 3; beq` is `switch (x) { case 3: case 2: ... }`.
- **Body that falls into the next `case`**: `if (!check) me->destroyed = 0; break;` before a `case` whose body is
  `me->destroyed = 0; break;` = `if (check) break;` with no final `break` (the original falls into the next body).
- **CSE that the original does not do**: `1 - p` recomputed in each block (the 219 kept the `1 - p` of the top in a `$s`):
  `FIGHTER(1 - (int)p)` at the top. The product `(p & 1) * 4012` of `a_neg` kept on the stack: `(int)p & 1` only at the top.
  And the reverse: `&DAMAGE[1]` kept in `$s8` from the top up to 0x151E = a local `r1 = &DAMAGE[1]; r1->w0 = 0;`.
- Small items: `(unsigned int)w > 0xFFFF ? 0xFFFF : w` (the `MIN` gives `beqz` with the branch swapped); `link >= 4` (`sltiu v0`,
  not `at`); `foe->atk >= 1900`; `duel_slot_e1854() != 0xFFFF` (returns u16, no `seh`); `(unsigned char)mp |
  (*mz & 0xFF) << 8` for the order of the `andi`; in the loop of the effects, `hit = 0` after `q/sz/id` removes the hoisted `li 13`;
  `((volatile DuelSpecRec *)r)->a[0]` removes the `lw a0` from the delay slot.
- **Remains** (20 words): in `case 0x13CB` (two copies) the original puts the counter in `a0` and the loop pointer
  in `a1`; here they come out swapped. Per-block counter, `j` in the helper (all the combinations of the three loops), `do/while`,
  `++i`, nested tests, swapped operands, inline helper for the loop and `hill.py` on the declarations of the function
  changed nothing (or made it worse).
## Round 25 (`twinR`): `*_parts.c` (dk/ds/dt/sc/shop_ui), three twin families

Matched the five `*_draw_counters` and the five `*_draw_help`; `*_draw_digits` 60 -> 2 words in the five.
Path: match the libdeck copy and copy the shape to the other four (only renaming), as in round 9.
- **Look for the twin outside the family before rewriting** (`grep` of the short name in `symbols/us/*.txt`):
  `ll_draw_counters` (liblimitlist) already matched; its shape, with the local arrays `offs`/`widths` and `p = c` before the loop,
  matched on the first try after the right prototype of the callee.
- **`short` parameter in the callee** (`*_draw_num_text(list, short x, short y, ...)`, as `ll_draw_number`): the
  invariant `y + 1` is hoisted as `int` and reread with `lh` (the `seh` of the parameter's conversion stays in the call and mwcc
  fuses it with the reload of the spill); with `int y` and `(short)(y + 1)` in the caller the `seh` is hoisted along.
  The body becomes `int px = (unsigned short)x;` and `y << 6`. In the other files the prototype may stay `int`: in
  `ds_bg.c`/`dt_edraw.c` it **has** to be `int` (`ds_draw_stream` does `seh` of a `short x` only with an `int` parameter),
  so the prototype left `libdeck_swap.h` and became local in `ds_bg.c`.
- **Globals `*_counter_xs/ws`, `*_help_plus` were initializer templates** (`.data`): with the function in C the local
  array comes back and the globals disappear (the file's `@data` already covered the addresses).
- **Constant not folded** (`*_draw_help`): `0xD4 - w - 0x1CU`, `y + 7 + lh + 12U` (the `U` stops mwcc 219 from joining the constants; it was already an idiom of rounds 12–13).
- **`if (c) A else B` with the `bnezl` branch to B**: invert the condition (`if (fit >= 12) {...} else {wtext}`) when the original
  falls into the branch that the draft had as `else`; the same in the `if (alt != 0)` of the final icon.
- **Value measured in a local before the computation** (`tx = YgFont_GetStrWidth(text) >> 6; tx = x + 5 + ((0x4Du - tx) >> 1);`):
  gives the `sra a0` and the `x + 5` before the original's `srl`.
- **`*_draw_digits`**: `case 3: step = -1;` **falling into** `case 0: w = 7; break;` (with `w = 7` in both cases mwcc
  creates `w` after `px` and swaps s4-s8), `int px = (short)(pos & 0xFFFF)` (with `short px` a extra `seh` comes out),
  and `w + step` written in both uses instead of `step += w`. Two words remain: the original puts `move t0,a2` before the
  `jal EhPckt_GuSpriteMode` and `move a3,s7` in the delay; here it is the reverse (args `9U`, `(short)`, local `h`, K&R
  prototype, inline helper, copy of `w`, bodies of `case 1/2` do not change). `rv_draw_digits` (librecipe_viewer) is the
  same function.
- **`*_draw_headers` (dk/ds/dt/sc, in `matching_skip` since round 13; 168-205 words -> 0)**: three steps.
  (1) Order of the loads = **reverse** order of the neighboring assignments: `y = ...; x = ...;` at the start of each panel
  and `sx; by; h` on the bar (the original loads `h` first). Permuting 3 lines per panel (6 orders each) took it from
  ~110 to 9–18. (2) `id` u16 spilled on the stack with `andi v0,a0` before the `sh` (without `volatile`, which puts the `id` no
  wrong offset and rereads): `dt_eres_get((id = 0x8007, id))` in both branches. (3) The remaining 9 were `$s6-$s8`
  rotated in the bar of panel 0: **which variable receives each value** decides the color. A renaming search (the three
  values in all the permutations of existing names, regex `(?<![>.\w])nome\b` only in the block) found
  `by = sx; h = by; fx|x = h` in panel 0 (panel 1 keeps the natural names). It holds as a general idiom when the shape
  already matches and only the coloring of a stretch differs: reassign the value to another, already dead, variable.
- Did not match: `sc_draw_counts` (21; the original loads `d[i]` after the `sh r.x` and `total` before; 64 combinations
  of `volatile`, a local for the total and a store through a pointer change nothing).
## Round 25 (`uiR`: libshop, libtitle, librecipe_viewer)

Matched `tosk_open`/`tosk_update` (64%/69%: byte-for-byte twins of `ds_osk_open`/`ds_osk_update`; the draft had
`sceUtilityOskUpdate(1)` instead of 2 and another treatment of the states; the symbol `tosk` pointed to `intext`, +0x78),
`shop_list_row` (159), `tdl_deck_item` (212), `rv_draw_recipe` (343), `shop_buy_step` (307) and `shop_draw_shelf_3d` (248).
Before rewriting a 64–70% function in a menu module, look for its twin by size (`symbols/us/*.txt`): `t_osk.c` was the same
thing as `ds_osk.c`/`dk_osk.c`/`rv_menu.c`, which already match.
- **Stack positions = order of the declarations** (higher address = declared earlier), including the pointer `text`
  that only receives the return of a call (`tdl_deck_item`) and the `done`/`limit` of each section, which were their own
  variables (`rv_draw_recipe`: `limit, done, sel_x, sel_y, sel, done2, limit2` at the top). A `Mat4` without alignment rises
  to the top of the stack even when declared in a block; `Mat4 id __attribute__((aligned(16)))` in the block puts it below the
  `Vec4`s (which are `aligned(16)` by the typedef) as in the original (`shop_buy_step`).
- **Struct templates**: `f(&(Vec4){...})` gives a single copy (to the temporary, passed directly); `c = (Vec4){...};`
  gives two (temporary and variable). The globals `shop_fly_*` were these anonymous templates (they leave `symbols/`).
- **Constant not folded `li K1; addiu r,K1,K2`** in both branches of an `if`: `x = K1; x += K2;` in each branch
  (`shop_list_row`); `y + 29` followed by `+ 3` without folding: a local `sy = y + 0x1D` used in both expressions.
- **`int a, b, c;` on one line against one per line** changed the color of `type`/`row` (`shop_list_row`: 85 -> 55 words);
  `unsigned char chara` against `int chara` decides who goes to `$s8` and who to the stack (`tdl_deck_item` 212 -> 52).
- **Array base in a temporary register between stores** (the original reuses `&shop.stock` in `v1`): writing the
  last access as `&((unsigned char *)&shop.stock)[pack]` (3 instructions fewer, 307 -> 18).
- **Counter reused**: `rv_draw_recipe` uses the same `k` in both sections (an own `k2` rotates the `$s` of the
  induction variables) and `k++` in both branches of the cursor test; `dl = f(...)` + a single `return dl` instead of
  `return f(...)` inside the `if` (the `bnel` to the epilogue with the `lw ra` copied).
- **State test with `default: return;` in a `switch`** (`shop_draw_shelf_3d`): turns on the no-cleanup mode
  (round 19), which explains the `b; nop` at the end of the last `case` before the `return`.
- Order of `if/else` reversed from the draft (`if (n <= 0) {...} else {...}` when the original `then` is at the end,
  reached by `bgtzl`), `if (ok == 2) ... else if (ok == 0)` was `switch (ok) { case 0: ...; case 2: ...; }`,
  `a = u * u` before `b = 2.0f * t * u` decides the float registers, `step++` before `timer = 0`.
- No shape: `shop_result_input` (2: `b; nop` after the `YgSys_SndPlaySE` of step 1, ours fills it with the `move v0,zero` of the
  target; `default:` first/last, `return 0` in the `then`, inverted `if`, early `break` tested) and
  `shop_item_key` (20: the `default` of the inner `switch` sits in its own block `li v0,-2` before the epilogue with `b; nop`
  in the dispatch; `int v = -2`, `goto`, final `return -2`, `return` in all the cases, `default` without `break` tested).
  In both, the original leaves a `b` unfilled that ours fills with the 1st instruction of the target; the `b; nop` of the
  other `case`s of `shop_item_key` come from the copy `move v0,v` of `return v`, removed after the filling.
## Round 25 (`engR4`: libduel_eng, large whole-file functions in `@asm`)

`duel_08846584` 1687 -> 264 words (identical structure: `fd.py --struct` 0 lines, only coloring), `duel_088451E8`
1139 -> 1165 words but structure 55 -> 19 lines, `duel_field_stats` 2911 -> 2214 (structure 589 -> 207),
`duel_ai_sum_088239EC` no change of shape. With functions of this size the word count misleads (one offset changes
hundreds of words): use `fd.py --struct` as the metric. `build/tmp/engR4/vs.sh FUNC VARIANTS.py` runs `vt.py` and prints the two
measures per variant; `reorder2.py` reorders the `case`s by the order of the tests of `sw.py` (accepts labels whose body the 219
doubled in the delay slot of the test, which `reorder.py` discarded).
- **Pointer to the loop element at the top of the body** (`a = &duel_special.act[k];` and `a->campo`): the original computes
  `s1 = s6 + 44` in the delay slot of the 1st test; with `duel_special.act[k].campo` the 219 uses the index with the offset.
- **Same subexpression in two places that the original does NOT merge**: `ta = &act[1 - ap]` at the top and `op = 1 - ap`
  after the 1st call; the 219 merges it (CSE) and keeps `1 - ap` on the stack. `1 - (int)ap` on one side (different type)
  prevents the merge; without a variable `op` (the expression at each use) the stack slot comes out in the original's order.
- **Materialized `||`**: `li a1,1; beq ..; bnez ..; move a1,zero; beqz a1` = `(A || B) != 0 && C`; the variant
  `xori; sltiu; bnez; ...; sltu; beqz` = `((A == 4) || ((B & 0x10) != 0)) != 0 && C` (parentheses on each side).
- **Argument that the original does not reload**: the `a2` of the callees of a `switch` was the tested value itself
  (`id = ta->id; switch (id)` and `f(.., id, ..)`), not the constant of the `case`.
- **`slti at` + `bnezl`**: `if (mode > 1)` instead of `mode >= 2`.
- **Immunity tested with sign** (`duel_field_stats`, 14 sites): the original does `and; bgtz` = `(int)(imm & m) <= 0`
  (`AFFECTS(x)` in the file); `== 0` gives `bnez`. Isolated bits with `ext` = `flags >> 4 & 1`, high half with `ext 16,16`
  = `x >> 16 & 0xFFFF`, `(short)(b & 0xFFFF)` for `andi; seh`.
- **Left-to-right evaluation**: `s0 = s1 + A; s1 = s0 + B` = two instructions `x += A; x += B;` (not
  `x += A + B`); `x -= f() * K` instead of `x += f() * -K` (shifts and `subu`); `700 - n * 200`.
- **Chained assignment** `st->atk = st->def = X` writes `def` first (`sw 24; b; sw 20`); `atk_eff = def_eff = X`
  in the cases of the 1st `switch` where the original overwrites (`addu s8,s0,v0; move s1,s8`, values still 0).
- **Indexed slot instead of a pointer**: loops `for (i...) { s = &duel.players[p & 1].field[i]; ... }` give the
  `addu` with the player's base per iteration as in the original (the `s++` becomes another induction): -90 structure lines.
- **Reads of the effect list** in `duel.effects[e]` (not in the loose symbol `duel_effects`) and in the order
  `src, kind, arg, next`; zone `src >> 8 & 0xFF` (`ext`), not `sra`.
- **`if` with two tests that become `beql`+`beql`+`b`** = a two-case `switch` (`0x18C7/0x19EF`, `0x1281/0x1284`,
  `0x1782/0x19ED`) with the labels in the reverse order of the tests; an isolated `if (x == K) {...}` with `beql; b` =
  `switch (x) { case K: ... }`.
- **Zeroing by `do/while` with a null test** (`c = (unsigned char *)cnt; n = 8; if (c) do *c++ = 0; while (--n);`)
  as in the neighbors that match: the descending `for` is unrolled by the 219.
- **Return without a value** (`duel_ai_sum_088239EC`): the `default` of the `switch` leaves by `b epilogue; nop` without `li v0`
  (the v0 = 1 is leftover from the comparisons): the source had no `default`/`return`. Removing `default: return 1;` from the mwcc
  build (kept for the port) does NOT turn on the no-cleanup mode in the 219: the original's trigger remains unknown.
- **Logic bugs**: `duel_field_stats` passed `(short)s->unk4` to `duel_field_type_ex` (the original uses `lhu`,
  unsigned) and had `duel_slot_value_1909` with an `unsigned short` return in the local prototype (the original does not narrow).
## Round 25 (`engR1`): `duel_08850F44` (resolution of the chain link) redone from the asm

`chain_resolve.c` (9.2 KB, 17.7% fuzzy, never in the queue): the draft had steps 4 and 7 in separate `static` functions and the
resolution's globals as loose symbols. Structural difference (`fd.py --struct`, aligned) from
~2300 lines to 15; all registers equal except 3 `v0/v1`; the multiset of `jal` matches (135).
Metric: with a different size, the positional count of `asm_try`/`mwcc_check --size` is no use (a 3-instruction shift
in the middle becomes 1000 words); use the number of `!` lines of `fd.py --struct` and of
`fd.py` without `--struct`, filtering only the relocations/branch targets (`build/tmp/engR1/nr.sh`).
- **Loose globals that are fields of the `DuelChain`**: `duel_w_089148F0..08914900` (+0x5A0..+0x5B0, including
  `duel_step` = +0x5A8), `duel_w_08914920` (`n_kinds`), `08914924` (`unk5d4`), `089149D4` (+0x684),
  `089147D8/DC` (+0x488/+0x48C). Named in `include/duel.h` (`res_step`, `card_step`, `res_target`,
  `res_cnt`, `resolving`, `n_cleanup`, `unk5a0`, `unk684`). This alone removed hundreds of lines.
- **`duel_w_0891968C` is `duel.unk3830` (halfword)**: the draft declared it `int` and did 32-bit `sw`/`lw` (also erasing `unk3832`):
  a logic bug; the original does `sh zero`/`lhu` (0x290, 0x1370).
- **Variables of the `case` in their own block** (`case 4: { unsigned int t; ... }`): block variables are
  created after the function's and receive the low `$s`; as a separate `static` function or `static inline`
  the coloring came out wholly shifted (`a` in `s4`/`s5` instead of `s2`) and, with `static inline`, the middle `return 1`s
  went to the end of the inline body (a `b` to another `b`) instead of the epilogue.
- **One new variable per loop** (round 8) in the 2nd loop of step 7 (`q2`, `z2`, `i2` declared in this order in the
  `if` block): 3 `$s` swaps solved.
- **Unsigned `int` parameter of an inline helper keeps the index and avoids the CSE of the address**:
  `duel_link_announce(duel_chain.unk480 - 1)` with `unsigned int i` recomputes `&acts[i]` (as the original) and
  gives `i + 1` as the `addiu` of the index; with `int i` the 219 reused `a`.
- **`(unsigned int)z << 16 & 0x1F0000`**: with `int z` the 219 reduces `z << 16` to an induction variable
  (`lui 1; addu` per turn) and a register is missing (the counter goes to the stack, frame +16).
- **CARD_UID with two indices of different text** (`hand[...]` with `(unsigned char)p & 1` in `owner` and
  `p & 1` in `uid_hi`): the original recomputes the player's base after each `duel_hand_find_name`; with the
  same text the 219 hoists the base to before the 1st call. The `andi 0xff` before the `andi 1` is missing (the 219 knows
  that `p` comes from a 1-bit bitfield): same family as `duel_088862DC` (round 24), 3 words per block.
- `if (c) { if (z >= 5) continue; } else if (z < 5) continue;` (not the ternary) for the `beqzl; slti` +
  `bnezl; li` of the original; `switch (id) { case 0x1596: case 0x1598: ...; break; }` for `beql; beq; nop; b`;
  `if (unk480 > 1) prev = a - 1; else prev = 0;` for the `bnez` with the `prev = 0` out of line.

## Round 26 (`engS1`): `duel_run_duel_routine_with_second_argument_zero` matches (counter and loop pointer swapped)

The 20 words of round 25 (loop of `case 0x13CB` in the two copies: the original puts the counter in `a0` and the
pointer in `a1`) come out with an **explicit pointer declared before the counter, at the helper level**:
```c
DuelSpecial *s;   /* before `int i;` */
int i;
...
for (i = 0, s = &duel_special; i < 2; i++, s = SPEC_NEXT_REC(s)) {
    if (s->recs[0].b[0] == mp && s->recs[0].b[1] == me->zone) s->recs[0].w0 = 0;
}
```
- **A variable created earlier receives the highest register** also among the `$a`/`$v` temporaries: with the pointer
  only as an induction variable (created by the optimizer after `i`) it stays in `a0`; declared before `i`, it goes to
  `a1`. The same order with block variables (`{ DuelSpecial *s; int k; ... }`) fixes this loop but swaps the next loop (`case 0x14AF`, which uses `i`): the `i` shared between the loops of the helper has to remain
  the counter of the first loop. A pointer after `i` (or `for (s = ..., i = 0; ...)`, 4 words) does not work.
- **Base of the pointer**: `DuelSpecRec *s = DAMAGE; s++` folds the `+0x9C` into the `addiu` (`lw 12(a1)`); the original
  keeps `&duel_special` and the offsets `0xA8/0xAC/0x9C` in the accesses: a `DuelSpecial *` pointer walking by a
  `DuelSpecRec` (`(DuelSpecial *)((DuelSpecRec *)s + 1)`) and the access `s->recs[0]`.
- No effect (before finding it): unsigned counter, counting down (changes the structure), `q = &DAMAGE[i]` in the
  body (18, another shape), `static inline` helper with the pointer as a parameter (`(r, i)` gets the registers right
  but folds the offset; `(i, r)` swaps), `volatile` on `me->zone` (changes the structure).
## Round 26 (`engS2`): `duel_08850164` (9 -> 0)

Matched and promoted (`@data 0x089116C0-0x089116FC` for the jump table of the 15-case `switch`).
- **Swap of `$s` that no isolated change moves = combination of order and type**: in the loop of case 0xB the
  induction pointer of the field and `code` came out `s2/s1` (the original `s1/s2`). Nothing isolated moved it: order of
  the block's declarations (every position of each one), `code` reusing a local of the function (`card`, `r`),
  an own variable per block (`c2`, `c3`), dead initializer, copy (`c2 = code`), cast, 101 forms and
  associations of the expression of `code`, `code` split into `|=`, `static inline` helper for the call, explicit pointer
  (`DuelSlot *f`, `DuelPlayer *pz` walking 20 bytes, in all the positions), `ZSLOT`, `volatile`,
  `q & 1U`, shapes of the loop (`&&`, `||`, nested, `goto`, do/while), order of 600 lists of declarations of the
  function. What matched came out of a random search that changes **at the same time** the order and the type of all the
  block's locals (`build/tmp/engS2/rs.py`, 1500 variants, 14 with the swap undone, 2 with 0 words):
  `unsigned int uid; unsigned int q; int z; int i; int n; unsigned int code;` (`uid` first, `code` last and
  `unsigned`). Only `unsigned int code` gave 14; only the order, 9. It holds for "immovable" swaps: before giving up,
  run a joint search of order × type (× discarded locals) with a detector of the swap (addresses of the diff), not just the
  total of words.
## Round 26 (`uiS`): `rv_menu_open`, `fbm_input`, `st_fld_place_chrs`

All three matched (39, 490 and 278 words -> 0), with no logic bug (only equivalences: `!(a >= b)` was `a < b`,
`e = &list[n]` per row was the same pointer).
- **"Stores that do not rise above the bitfield RMW" is not aliasing, it is the creation order of the constants**
  (`rv_menu_open`): the test with an opaque `d` (read from a global) reproduced the original's order and seemed to prove a lack of
  disambiguation, but the real cause was the `1` and the `2` being born in `visible = 1` / `open_anim = 2`
  right after the `memset`: writing them first changes the registers (`a0` first, `v1 = 1`, `a3 = 2`) and with them
  the scheduler's dependencies. Found with `build/tmp/uiS/ins.py` (moves a line to all the positions
  of the block) and `greedy.py` (climbing by the best one-line change): 39 -> 9 -> 0 in two moves. The same
  holds for `fclk_list_setup` (`matching_skip`): `d->visible = 1;` as the first command after the `memset` gives
  0 words (tested, not promoted: a file outside the scope of this round).
- **A draft that transcribes the order of the stores of the asm gets worse** (`st_fld_place_chrs`): cases 3/5/25 were in the
  order of the asm and gave ~100 words; the natural order (route `x`, `y`, `a = b = c = d = 1` per node, then the entity,
  `flag_a`, `route`, `nroute`) matches on the first try. `a = b = c = d = 1` chained gives the stores `d, c, b, a`.
- **Spills and two copies of the pointer** (`68(sp)` and `$s2`, both `+= 64`): the source indexed `list[n]` after
  `n++` instead of keeping `e`; and the row by index `st_crowd_spots[k]` gives the pointer + offset pair
  (`72(sp)`, `64(sp)`). With that the stack grew the 16 missing bytes.
- **Test that jumps over a `b`** (`beqzl` to the body, `b` to the `continue`): `switch (perm[seq]) {
  case 0: ...; break; }` (round 21), not `if (perm[seq] != 0) continue;` nor `if (== 0) {...}`.
- **Struct copies through a stack temporary** (`fbm_input`: `lwc1/swc1` to `116(sp)`, then to `v`):
  `{ Vec2 t = fbm_dirs[i]; v = *(Vec2 *)&t; }` in each branch; the temporaries stay below all the named locals of the block,
  so `p`, `dv`, `n` of the inner loop rose to the outer block (in stack order).
  `Vec2 st` passed to `fld_vec3_len` (the `z` is the next `v.x`; `#ifndef __MWERKS__` uses a `Vec3` with z = 0).
  `switch (m->cur) { default: state = 4; break; case 13: ...; return; case 4: ...; return; } m->dest = m->cur;`
  gives the block of `dest` after `case 4`; the chosen id goes through `sel = -1; if (best[0].id != -1) sel = ...`.
  The shift loop unrolled by 8 already came out the same from mwcc.
## Round 26 (`engS3`): `duel_field_stats` matches (2214 -> 0 words)

`field_stats.c` whole in C (12 KB, `@rodata 0x08911EE8-0x08911F20` for the table of `switch (kind)`). Order that
worked: structure first (`fd.py --struct`), then stack slots, finally registers.
- **Equal bodies in separate `case`s vs one group**: the 219 does not merge equal bodies. When the original has
  `beql` (body in the delay slot) on the 1st test and `beq; nop` on the other labels that reach the same body, the labels are
  ONE group `case A: case B: ...` (14 groups were split into `case A: x; break; case B: x; break;`, which gives
  `beql` on both). A single `case` that the original folds (`beql`) and whose body exists out of line with `b; nop`
  stays separate (`0x14EB`/`0x15F8`). Automatic merge script: `build/tmp/engS3/merge.py`.
- **Slot pointer vs base without the `+48`**: when the original accesses `48(s5)`, `56(s5)`, `64(s5)` (s5 = player + z*20)
  the source is `pl->field[sz].campo` / `duel.players[p & 1].field[i].campo`, not `s = &...; s->campo`; the pointer `s`
  exists only where the original keeps it (on the stack, for the test at the end). This alone took the frame from
  176 to the 192 of the original and 2214 -> 699 words.
- **`if ((id = x) != 0)` with `unsigned short id`**: the test uses the wide value and the `andi 0xffff` comes out afterwards, where
  `id` is used (`andi s0,a0,0xffff` before the `jal CARD_GetType`). `id = x; if (id != 0)` does not generate the `andi`.
- **Stack slots of the spilled variables = declaration order** (the first declared at the highest address), but
  each independent use of a variable (a counter that exists only in one `case`) and each CSE temporary (`1 - p`
  used twice) come in as new variables: give them their own variable (`k` for the counter of `0x19EF`, `op =
  1 - p`) and move the declaration; `build/tmp/engS3/slots.py` prints the pairs (original slot, compiled slot).
- **`$v/$a` registers in a loop**: counter, flag and count of `0x18D3` swapped; it solved using as the counter a variable
  declared last (`j`) and as the flag an earlier one (`k`).
- Others: `atk_bon + (atk_eff + atk_eq)` in the final sums; `pl->lp > opp.lp` (order of the loads); argument =
  value of the `switch` (`duel_grave_count_id(p, st->id)`); `st->def = st->atk = 1000` writes `atk` first;
  `n = n < 0 ? 0 : n` gives `bgez; nop; move` (the `if` gives `bgezl`); `(unsigned short)v >> 8 & 0xFF` gives `ext`;
  `i <= 4` for `slti at`; `def_bon`/`fixed` without an initializer in the declaration (zeroed as the 1st command) for the
  `sw` in the delay slot of the 1st call; `switch (link) { case 1: ...; case 2: ... }` at `0x12C6`.
- **Logic**: `duel_field_type_ex` compared as `unsigned short` at `0x149F` (the original does `andi 0xffff` on the
  return); the rest of the changes are equivalent (merges, order of sums, indices).
## Round 27 (`skE2`): retest of `matching_skip` (libduel_eng, second half)

Matched 7 of the 31: `duel_req_host_3b_table`, `duel_count_id_flag18`, `duel_min_order`, `duel_088BAF7C`,
`duel_088BECC0`, `duel_0886981C` (and with it `field_find.c` and `effects_08869190.c` lost their `@asm`).
- **Random search order × type × initializer** (`build/tmp/skE2/rs.py FUNC CFG.py SEED N`: `DECL` = text of the
  declarations, `VARS` = (name, types, initializer or None; half the time it becomes an assignment after the
  declarations), `EXTRA` = alternative body swaps, fixed `PREFIX`/`SUFFIX`; 8 compilations in parallel, writes the
  best to `build/tmp/skE2/best_FUNC.c`). In 200 variants it found `duel_req_host_3b_table` (`int k; int p = ...;
  int *id;`: `p` int and declared after the counter) and `duel_088BAF7C` (parameter `unsigned int c` and `int i; int
  j; int n;`), both after 1000+ orders tested before (without the types). A parameter with no callers having a prototype can
  change type freely.
- **Family `duel_min_order`/`duel_count_id_flag18`** ("bit counter and slot pointer swap `$s`"): the shape of the
  twin that already matches `duel_count_monster_active` — `for (i = 0, b = p << 4, s = &duel.players[p & 1]; i < 5; s =
  (DuelPlayer *)((char *)s + sizeof(DuelSlot)), b++, i++)` with `s->field[0]`, `int n;` without an initializer and `n =
  0;` before the loop. Before searching for permutations, look in the same file for the twin that already matches and copy the loop.
- **Rereading a field after the comparison** (`if (x->unk4 < m) m = x->unk4;`, the original does `lhu` again):
  `m = ((volatile DuelSlot *)&s->field[0])->unk4;` in the assignment (the `volatile` only on the second read).
- **Pointer to `duel_chain.srcs[j]` created only after the type test** (`duel_088BECC0`: the original reads the
  `player` by `t1+1529` and builds `a1 = t1 + 1528` in the delay): `if (kinds[j] == 0x19) { DuelSrc *s = (DuelSrc
  *)&duel_chain.srcs[j]; if (s->player == p && s->uid == uid) ... }`. With the pointer declared at the top of the loop the
  mwcc computes it before the 1st test (10 words); with everything through `duel_chain.srcs[j]` it folds the offset (16).
- **Test expression in a local before the `if`** (`duel_0886981C`, 162 -> 0, including the 4 missing bytes):
  `unsigned int v = a->player ^ a->opp; if (v == duel_view_player)` gives the original's order of loads (opp, player,
  then the global) and the `bnel` with the 1st instruction of the next block in the delay; with the expression inside the `if` mwcc
  hoists the load of the global to the top and uses `bne` + `nop`.
- **`duel_msg_poll` (mechanism, not correctable with the 219)**: `duel_msg_count` (defined earlier in the same file) does not
  touch `v0` nor `a1`, and the original takes advantage of both: the `size` of `duel_net_recv` survives in `v0`
  across the call (it does not go to `$s`) and the `a1 = 0` of `duel_msg_count(cmd, 0)` is reused in `duel_msg_send3(3, 0,
  0, 0)`. It is interprocedural allocation (the compiler knows the registers that the called function of the same file
  uses); the mwccpsp 219 has no visible option for it (`-help all`), and the cast to a function pointer becomes `jalr`.
  Probably a family of another compiler build.
- No gain with the techniques of rounds 22–26 (command order `ins2.py`, joint order × type search, `volatile`, block locals,
  prototypes): `duel_req_mill`, `duel_req_end_turn`, `duel_slot_e1390`, `duel_wfmt_s/d` (K&R with the
  order of the parameters also changes nothing), `duel_find_effect_card`, `duel_088C1B88`, `duel_088995A0`,
  `duel_088BD4E0`, `duel_088CC8EC`, `duel_0888A88C`, `duel_0888A938`, `duel_req_effect_set`, `duel_08865C10`,
  `duel_card_fits_zone`, `duel_088C0CD0`, `duel_088A6F00` (108 with the search, not promoted).
## Round 27 (`skM`): retest of `matching_skip` (libtitle, libshop, libdeck*, libselect_card, liblimitlist, librecipe_viewer)

Matched `dt_draw_hint2`/`dt_draw_hint3` (29% -> 0), `rv_scroll_add` (+ `rv_scroll_pad`, which was only waiting for it) and
`dk_help_topics_result`; `rv_draw_digits` 18 -> 2 (shape of `dk_draw_digits`).
- **Look for the EXACT twin that already matches before anything else**: `rv_scroll_add` was in the skip since round 7 and is
  byte for byte `ll_scroll_add`/`sc_scroll_add`/`shop_ui_scroll_add` (`if ((d < 0 && pos < -d) || max == 0) pos = 0;
  else {...}`). `find_twins.py` only compares functions of the queue; for the skip, run the same `load()` against the
  `matched` functions (`build/tmp/skM/twins.py`). `dk_help_topics_result` is `help_result` (libduel_draw) with another name:
  `switch (p->result) { default: case 1: r = 1; break; case 2: r = 2; break; }` gives the `li v0,1; li v0,1`.
- **Struct copy "decomposed only in part" = initializer templates** (`dt_draw_hint2/3`): the global
  `dt_hint_btns[5]` (8 bytes per button, aligned to 4) were the anonymous templates of `DtButton x = {consts};` in the `.data`.
  The buttons assembled field by field (`lhu` + `ext` + RMW of `sh`) are a type with bitfields
  (`unsigned short u : 8, v : 8;`) initialized with constants; the last one, copied in a block (`lwc1` + `lh`), is a type
  with no decomposable fields (`struct { unsigned short h[3]; }`: mwcc 219 does not decompose arrays). Each button in a block
  after the previous call (the copy comes out after the `jal`, and the later block sits lower on the stack). The
  templates come out in the `.data` at the function's position; a global that in the original comes before them (`dt_cmds`) has to be
  defined before the functions.
- No shape: the 2 of `*_draw_digits` (prototypes with types, varargs, K&R, equivalent expressions, local `h`,
  positions of the declarations: ~60 shapes), `*_draw_info` (`list` in `$s1`), `*_search_finish` (len/v swapped; order ×
  type × assignment, block, indexed loop, inline helper), `*_flight_undo` (mwcc turns every
  `if/else` of 0/1 into `slti/xori`; only `side = 1; if (...) side = 0;` keeps the branch, without the `likely`),
  `tpanel_init`, `tfd_main_text` (inline wrapper, types), `shop_open_layout`, `shop_draw_shelf` (prototype types,
  volatile), `shop_shelf_input` (`default: return;` turns on the no-cleanup mode of round 19 and fixes the `b; b` of the join,
  but the tests remain 2 before 1).
## Round 27 (`skE1`): retest of `matching_skip` (libduel_eng, first half)

Matched `duel_0884ADAC` (4 -> 0), `duel_ai_atk_08822000` (7 -> 0), `duel_08863780` (21 -> 0), `duel_0886E590`
(16 -> 0) and `duel_08813A6C` (36 -> 0); `duel_08862E5C` dropped from 13 to 2. Idioms:
- **`li v0,1` repeated in the original (mwcc knows that `v0` is already 1)** = `goto` to a shared `return 1`.
  `duel_08863780`: `default: goto ret1;` in the 1st `switch` and `ret1: return 1;` at the end of the function (the direct `return 1`
  in the `default` let mwcc skip the `li`). `duel_08813A6C`: the `bnel ... li v0,1` of the test `n_targets != 1` is a
  `goto ret1` INTO the `default` of the inner `switch` (`default: ret1: return 1;`); mwcc chains the branch
  to the epilogue and repeats the `li` in the delay. The shared `return 1` also removed the missing `andi 0xff`
  (`p = (unsigned char)t` with `z` `unsigned char`).
- **`b end; nop` after the last `case` of an inner `switch` in an `int` function** (`duel_08862E5C`): `default:
  return r;` in the inner `switch`, even though it is the same `return r` that comes after.
- **Swap of counter/index registers (or counter/induction pointer)**: reusing variables the function already has, with
  swapped roles. An exhaustive search of pairs (index, counter) among the locals (264 compilations,
  `for (j = 0, i = 0; i < n; i++) ... j++;`) found `duel_ai_atk_08822000`; in `duel_0886E590` the chain loop
  started using `ok` (already dead) as the counter. The order/scope/type of the declarations did not matter in these cases.
- **`i++` scheduled late** in the loop step: `for (...; i++, p = a->player)` (the `p = a->player` at the end of the body
  gave the `addiu` of `i` early).
- **Sum into a global field** instead of a local (`duel_0884ADAC`): `duel_dlg_cards.n += id[i] != 0;` with the field
  zeroed before the loop reproduces the `move v0,zero` + `addu t5,v0,a1` of the 1st unrolled pass; with a local `n` mwcc
  put the zero in the accumulator's own register.
- No shape in this round (tested with the techniques of 22–26): `duel_0883D798` (1), `duel_ai_0881E27C` (6, `return;`
  with no value, `goto`, `else return r` do not turn on the dead-copy mode in an `int` function), `duel_088D1F1C` (8;
  `grave = ...; opp = ...; grave ^= 1;` fixes the delay slot but swaps a0/v0: 10), `duel_08871674` (9),
  `duel_0882E0A8` (9: all the role assignments among `zz/id/k/z/i` give 9), `duel_088441D0` (12),
  `duel_0880C15C` (20), `duel_0883449C` (20: all 120 associations of the `|` give 20), `duel_0883BB00` (25: order of the
  declarations does not change the slots), `duel_piles_swap` (106), `duel_field_controller` (102: explicit `ofs`/`zo`
  become a slot pointer, 315).
## Round 27 (`skF`): retests of `matching_skip` of libfield, libstory and libtutorial

Matched `fld_sys_init`, `fld_dir_vec`, `fld_npc_cmd_place`, `fclk_list_item`, `fbag_item1_draw` and
`fld_hud_name_init`; `fld_sprite_quad` 55 -> 17. Three of the six were **wrong type in the declarations**, not code shape:
- **Size of the global array** (`fld_sys_init`): the loop unrolled x8 with a remainder of 1 and the test `slti 25` against the
  count of the sum of 8 is a 33-turn loop (4x8 + 1), not 25 (which mwcc unrolls x5). `field_cmds` goes from
  0x0883C640 to 0x0883C7CC = 33 x 12 bytes; the draft zeroed only 25 (logic bug). Before looking for a shape for a
  strange unrolling, redo the count of turns and check the object's size against the next symbol.
- **`const` in an extern table** (`fld_dir_vec`): `extern const Vec3 field_dirs[8]` puts the `lui/addiu` of the table
  before the `sw ra` of the prologue, as the function's `static` did; the non-const readers need a cast.
- **Callback passed as `int`** (`fld_npc_cmd_place`, 118 -> 22): `fld_chr_setup(..., (int)fld_npc_loaded_a, ...)`
  lets mwcc take the addresses of the functions out of the loop (`$s8` and stack); with the parameters `void (*a)()` (the type of
  `fld_load_chr`) it recomputes them at each call as the original does. The rest (22 -> 0) was the order of the declarations and
  `(unsigned short)rand() % 120` (the original does `div` with sign, `rand() & 0xFFFF` gives `divu`).
- **Global address kept in a `$s` from the entry** (`lui s0; ... addiu s0` in the delay of the 1st call, used much later): it is mwcc **without copy propagation**.
  `#pragma opt_propagation off` ... `reset` around the function (under `#ifdef __MWERKS__`) matched `fclk_list_item` directly; `fbag_item1_draw` needed to read `field_bag.ids1[i]` through the global (only `b->w[1].cursor_w` goes through the pointer) and `fld_hud_name_init` to remove the casts and put the `-1` of
  `text_color`/`pad_b` in a block local (with the pragma, the repeated `-1` becomes a `$s`). Sweep of the pragmas over
  all the entries: `build/tmp/skF/prag.py MODULE FUNC FILE "PRAGMA"...` (wraps the function in push/pop).
  `opt_lifetimes off` changes a lot (`fld_scene_update` 379 -> 11, one variable per register in the whole function),
  but no entry matched with it; `global_optimizer`, `scheduling`, `register_coloring` etc. change nothing.
- `fld_sprite_quad`: u/v written in full at each vertex (round 25) and `y1` declared before `y0`; the order of creation of the
  float constants is missing (the original materializes 0.23, -0.5, 0.5).
- No shape (tested again): `fld_chr_draw_sprite`, `fld_digits`, `fbm_icon`, `st_pl_card_bit_set`,
  `st_scr_find_es`, `pda_draw_tabs`, `op_bgm` (the inverted `if` gives the `bnezl`, the `b; nop` after the `-2` is missing),
  `fld_map_walkable`, `fface_free`, `st_mail_find` (a `static const` pointer to the table gives the `lw 0(r)` but loads the
  pointer; `peephole off` also does not), `tut_event_hook`, `fld_scene_update`.
## Round 27 (`skB`): retest of the BOOT skip, inline helpers in functions that return a value

Matched `soundbuf_swapbuf`, `Snd_InitUseAllInFile`, `Sndi_GetPlayerIndex`, `EhGe_WriteScreenshotBmp` and `EhGe_WriteScreenshotTga`; `YgSelWnd_Cont` 282 -> 275.
- **`b; nop` unfilled / `bltzl` to the next instruction in a function that returns a value**: it is not the no-cleanup mode of round 19
  (which only turns on in `void`), it is a **`static inline` helper with a `return` at each exit** (the `return` of the
  inline becomes a `b` to the end of the inlined body, which mwcc does not fuse with the next test).
  `Snd_InitUseAllInFile`: `open + wait` in a helper (`if (r < 0) return r; ... if (ret == 0) return (int)res;
  return ret;`) gives the `bgezl` + `b; nop` and the `bnez; nop` (8 -> 0); `Sndi_GetPlayerIndex`: `if (same >= 0) return same;
  return low;` in a helper gives the degenerate `bltzl` + `b end` (34 -> 0). The sense of the test inside the helper matters
  (`if (same < 0) return low;` does not work). `YgSelWnd_Cont`: cases 2/5 with a helper `menu_opened` and
  `if (aberto) { ... } else return -1;`.
- **Trampoline block (`b X; sll` to a `b top; nop`)** in a duplication loop (`gfx_save_*`, 219/253 -> 0): the exit test
  is `if (fd >= 0) { close(fd); } else { if (n < 2) { count += n; goto done; } break; }` inside the
  `for (n = 1; ; n <<= 1)`; the `else` comes out of line (`bltzl`), the increment goes to the delay slot of the `b` to the
  trampoline. Then: order of the declarations of the macro (`lo` before `n`), of the function (`path` last), order
  `s = p + 4; d = p + 3;` and `s += 4; d += 3;`, and `(void *)((int)base + fb)` for the operands of the `addu`.
- **`static` function in `.bss` (`soundbuf_swapbuf`, 26 -> 0)**: `lui` of the global before the `sw ra`; the `@bss` of
  `movie.c` was extended from `0x08BE8EDC` to `0x08BE8EFC` by defining in the C the middle globals (`= 0`, in source order,
  after the `static` of `pad_read`) and `static int snd_out_idx;` in the function; `int n = s->bufsize;`
  before the `memcpy` gives the order of the arguments.
- `lYgFont_GetAndSetCharCodeInChache` (302 words now): with `code` `unsigned short` in the definition mwcc does an `andi` at the entry;
  the original does not (it passes `code` raw to `lYgFont_SearchCharCode` and masks only in the test `< 0x2300`). With `unsigned int code`
  (prototype in `font.h`) it goes back to 60 words (f/font swap s1/s5); not applied (it touches a shared header and the
  callers that already match).
- Script: `build/tmp/skB/perm.py SRC FUNC N [--types]` (random search of the order/type of the declarations in copies,
  without touching the source; found the order of `EhGe_WriteScreenshotTga`).
## Round 27 (`skD`): retest of the skip of libduel_draw/libduel_mgr

- **Signed draws before the computations** (`dd_fx_shatter_update`, 1079 -> 639 words, 205 -> 60 structure lines): `DD_RAND(r) / 32767.0f * s * (DD_RAND(r) % 2 * 2 - 1)` in the three arguments of a `sceVfpuVector3Set` generates, for
  each argument, the signed `% 2` (`bgez; beqzl`), and these branches split the basic block: the draws and divisions
  come out interleaved and the `32767.0f` is reloaded at each use. The original does the six draws in a row (z, y, x;
  sign before the magnitude), divides each magnitude right after its draw with the `32767.0f` in a single register,
  and only then computes the signs and the products. Source: block locals `int zs, ys, xs; float zm, ym, xm;` filled in
  order (`zs = DD_RAND(r); zm = DD_RAND(r) / 32767.0f; ...`, macro `DD_RAND6`) and `sceVfpuVector3Set(p, xm * 35.0f * (xs % 2
  * 2 - 1), ...)`; with an external factor, `step * (xm * k * sg)` in parentheses (without them `step` is converted once
  and multiplies first). Locals at the function level get worse (308 -> 412 lines). It holds for any repeated `DD_RAND_SGN`
  in the same command; the order is the same as the port's (`#ifndef __MWERKS__`).
- **Volatile read of part of a copy** (`dd_info_stats`, 7 -> 4): `((volatile int *)si)[2]` in 3 of the 7 copies
  of `si[]` to `st`; ~800 combinations of command order x volatile subset (random search) do not get past
  4 (the original reads `si[2]` before `si[6]` and writes `def` before `kind`).
- **One-line greedy search** (`build/tmp/fableE_tools/greedy.py`) took 7 from `dd_burst2_update` (writing `flame[1].u = 0.2f` before `flame[0].x`). Caution: in `dd_zone_rebuild` the best move (24 -> 12) put
  `o->next->prev = o->prev` after `o->prev = o->next = 0` (null dereference): check the logic of every accepted move.
- **Family of the kept entry test** (9 entries): the original tests both ends of the inner loop with
  `slti at` (`z <= 4`, not `z < 5`, which gives `slti v1` at the end); the 219 keeps the entry test only when it does not know
  the initial value (`z = p >> 31 >> 1` keeps it, but generates `sra`; zeroing `z` after the inner loop instead of before
  keeps it, but puts an entry `b` in the outer one). Opaque zero (`p - p`, `p ^ p`, `p * 0`, `(int)0.0f`), local/global `const`,
  types and shapes of the increment: all folded. The only function matching with this test
  (`dd_cursor_cycle`) has the loop inside a `case` reached by the jump table.
- `debug_menu_draw`/`debug_menu_update` (fuzzy 0 in the report): they exist, but have no C at all (only `@asm`, an unreachable debug menu), so `asm_try` does not find the function in the object.
## Round 28 (`r28D`): retest of the skip of libduel_draw/libduel_mgr with the pragma and the inline helper

Matched `dd_cobj_find` (4 -> 0, in the skip since round 7). The other 30 entries do not change their count.
- **Search loop in a `static inline` and the `return`s in the caller** (`dd_cobj_find`): the original does `bne; nop` in the
  empty-list test and gives the likely (with the copy of the loop's head, `bnel ...; lw v1,136(a0)`) to the back branch; the
  219 with everything in one function gives the likely to the first test and `bne; nop` on the way back. Only the loop in the
  helper (`static inline DdCobj *scan(head, o, uid) { while (o->uid != uid && (o = o->next) != head) ; return o; }`) and
  `if (o == head) return 0; o = scan(...); if (o == head) return 0; return o;` in the caller reproduces it. With the
  `return`s inside the helper the result goes through `a0` (11 words); `for` with entry test, `do/while` and
  `goto` give 4–18. It holds for any "copy of the loop head in the back branch" in a function that returns a value.
- **Pragma sweep** (`build/tmp/fableE_tools/prag.py`, 6-17 pragmas per function) on `lps_glyph`,
  `dd_disc_tex_hook`, `dd_ev_47`, `dd_fx_lines_update`, `dd_info_stats`, `dd_cobjs_counters`, `dmgr_jk_pick`,
  `dd_chr_attach_mtx`, `func_0882228C`: none lowers the count (`opt_propagation off` makes all of them worse; `peephole off`
  gives 65 in `dd_chr_attach_mtx` but by another path). The **kept entry test** family also does not yield to the
  inline helper (inner loop in the helper, initial index by parameter, by pointer, returned: 16 in all the forms).
- **Random search of the order × type of the declarations** (`build/tmp/r28D/rs.py MODULE FUNC SRC N --types [--fixed K]
  [--order "A|B"]`, 240-300 variants): `dd_fx_lines_update` (6), `dd_orbs_update` (16), `dd_trail_update` (16),
  `dd_burst2_update` (16), `ui_scrollbar` (52) do not leave the base. `build/tmp/r28D/tryv.py MODULE FUNC SRC VAR...`
  compiles variants of a function (files with the text of the function, `//SUB: old|new` at the top to swap a
  prototype) without touching the source.
- No shape (tested in this round): `lps_glyph` (`beq; nop` in the `'?'` test: 11 forms of if/switch/goto/helper,
  all 2 or worse), `dd_disc_tex_hook` (the `+0x158` test does not go by `bnezl` to the epilogue: 14 forms with and without
  helper), `dd_ev_47` (temporaries `v1/a1/a0` x `a0/v1/a1` in the computation of `h`: 24 expressions, view struct,
  helper), `dd_fx32_s3_update` (order of hoisting `700` and `-1,0`: 10 forms, local, order of the factors),
  `dmgr_jk_pick` (the `lb` of `peer[2]` avoids `v0` and `a1`: prototype of `YgAdh_Game_GetRcvPtr` without a cast, `void *`, K&R, copy
  `q`, volatile), `dmgr_res_summary_row` (the inline helper with `return` at each exit does not generate the dead copy
  `move a0` after the `b`; 157), `func_0882228C` (the `move a0,v0` goes to the delay slot of the `beqz` instead of
  `beqzl` with `lw ra`: helper, early `return`, `else return`, `goto`), `dd_chr_attach_mtx` (copy `move a3,a2`
  of `id`: `(int)id`, `unsigned`, `const`, assignment before/after `b = 0`, pragma), `dd_zone_rebuild` (the load
  of `zone` between those of `o->next`/`o->prev`: `volatile` in 4 positions makes it worse, 171; position before the unlink 27).
## Round 28 (`r28F`): retest #2 of the `matching_skip` of libfield, libstory and libtutorial

Matched `pda_draw_tabs` (4 -> 0) and `fld_scene_update` (379 -> 0, promoted with `@rodata 0x08838878-0x088388F0`
for the two jump tables); `tut_script_preload_faces` 9 -> 6. The two techniques of round 27 (pragma and helper with
`return` per exit) were tried on all the entries; only the helper paid off, in a new variant:
- **Inline helper that returns the value RECEIVED on the "keep" path** (`pda_draw_tabs`): the original does `bne x,1,L;
  nop; b M+4; li v0,1 (copy of the target); L: li a0,1` (a test without inversion that skips a `b`) for `if (leaving) { if
  ((wait >> 1 & 1) != 1) hl = 1; } else hl = 1;`. No form of `if`/`||`/`switch` gives that in a function that
  returns a value; `static inline int pda_tab_hl(FieldPda *p, int hl) { if (p->leaving && (p->wait >> 1 & 1) ==
  1) return hl; return 1; }` called as `hl = pda_tab_hl(field_pda, hl);` does. The `return hl` (empty path) becomes the
  `b` to the end of the inlined stretch and the `&&` keeps the 1st test in likely and the 2nd without inversion. The same helper with
  `return 0` in place of `return hl` gives 7-10 words (the `move a0,zero` is left over).
- **`switch` with two empty `case`s in place of `if (r != 0 && r != -1) f(r);`** (`fld_scene_update`): the original
  leaves `move a0,v0` before the `jal` with a `nop` in the delay; `switch (r) { case -1: case 0: break; default:
  fld_voice_play(r); break; }` reproduces it (mwcc does not fill the delay of the `jal` when the argument comes from the
  dispatch block of the `switch`). The order `case -1: case 0:` gives the tests `beqzl` (0) and then `beq` (-1): mwcc tests the
  `case`s in the reverse order of the source. It was the only word out of place in a 1840-byte function.
- **Pointer to the global struct declared first** (`TutBox *const b = &tutbox;` as the 1st declaration,
  `tut_script_preload_faces`): the `lui/addiu` of the address comes out before the `move`s of `i`/`done` (creation order), 9 ->
  6. What remains (the `sltu` of `!done` rises above `tut_pc++`, `$a0`/`$v1` swapped) does not change with for/while/do,
  inline helper for the increment, volatile or types.
- No shape (techniques 22-27 and the above tested): `fld_chr_draw_sprite` (2: the only conditional `beq` to the next
  instruction in the whole game — `bnext.py`; 36 orders of case/default in a helper and outside), `fld_digits` and
  `fbm_icon` (2: position of the `sw` of the stack argument between the `move`s; other callers that match put the `sw`
  first; only the scheduler decides), `st_scr_find_es` and `st_pl_card_bit_set` (2: the original does not copy the head of the
  loop into the entry branch; the only matching precedents — `lYgSys_PerfectDetail_SetScrollArea`, `duel_088087C0` — have the head
  with a `jal` and the back branch also unfilled; helpers with `return`, `goto`, `switch (p != 0)`, do/while: nothing),
  `op_bgm` (4: the inverted `if` gives the `bnezl` + `sw` in the delay and only the unfilled `b; nop` is missing — family
  `rv_scroll_add`, but without the `||`; ternary, `switch`, `id = -2; if (a) id = a`, helpers), `fld_map_walkable` (5:
  `beqz; nop` + `b; lbu` of the last test; helpers with `return a[i]`/`return r` and the whole chain in a helper: 5-51),
  `fface_free` (5: the copy of the parameter to `$s1` after the test itself and the loads is unique in the game —
  `latecopy2.py`), `fld_chr_tex` (6: helpers in 36 orders of case: >= 8), `st_chr_step_value` (10: helper 13),
  `pda_draw_mail_item` (13: `face` in `$t0` and the `9` of the `%` in `$a3`; locals for u/v, search helper, order of the
  declarations: 13-30), `tut_event_hook` (15: the original does not use `$v0` in the whole `switch`; helper of case 2 and orders:
  15-225), `fld_sprite_quad` (17: mwcc creates 0.5 before -0.5 in any order of declaration/expression, even
  with `top = 0.23f * sh` in a local), `fld_bg_draw_sky` (18: the natural order of the stores per vertex gives 26-34),
  `fbag_draw` (54: `list` kept in `$a0` + stack at each assignment; local `l`, `void **lp`, volatile, helpers: 54-65),
  `fbm_draw_marks` (153: the loop body in a helper with `return list` at each `continue` gives 120 words in 816 B but
  swaps the `$s`). Not retested in depth (the old reasons still hold): `st_mail_find`, `st_mail_view_list`,
  `st_chr_dn_find`, `fcal_draw_tabs`, `st_fld_setup_items`.
- Scripts in `build/tmp/r28F/`: `tv.py` (variants of a function from the text, 8 per batch), `sbs.sh MODULE FUNC
  [FILE]` (side-by-side diff original | NON_MATCHING, aligned), `bnext.py` (branches to the next instruction),
  `loophead.py` (branches with `nop` to loop heads), `latecopy2.py` (late copy of a parameter).
## Round 28 (`r28E1`): retest of the `matching_skip` (libduel_eng, first half), pragmas and helpers across the whole list

Matched `duel_08862E5C` (2 -> 0; `ai_08862E24.c` lost its `@asm`); `duel_08807C7C` 334 -> 154 words (structure 31 -> 10
lines) and `duel_piles_swap` structure 3 -> 1 line (126 words, positional). Sweep of 10 pragmas (`opt_propagation`,
`opt_lifetimes`, `opt_common_subs`, `opt_dead_assignments`, `opt_loop_invariants`, `opt_strength_reduction`,
`scheduling`, `peephole`, `opt_vectorize_loops`, `opt_unroll_loops`, all `off`) on the 20 entries: none lowers the
count (those of `duel_088451E8`/`duel_08807C7C` only change positional words). The `static inline` helper with `return` at
each exit (round 27) does not turn on the dead-copy mode of `duel_ai_sum_088239EC` (whole body wrapped: 818 -> 810,
same structure) nor reproduces the `b; nop` of `duel_ai_0881E27C` (the helper `if (atk <= 1000) return 0; return 1;` becomes
a materialized `slti; xori`; with 3 exits the structure gets closer but the 1st `return 1` loses the `lw ra` in the delay).
- **`lui` of the step in `v0` and `lw` in `v1`** (`switch (duel_w_08914904)` as the 1st command): with `int r = 1;` at the top and
  `return r` at the exits mwcc keeps the `1` of the `case 1` comparison as `r` and the `lui` goes to `v1`; with `return 1`
  directly at each exit (and `return f(a, b)` in the inner `case`s, `default: return 1;`) the `li v0,1` is only the constant of the
  test and the `lui` comes out in `v0` (`duel_08862E5C`). Same lesson as round 27 ("mwcc knows that `v0` is already 1").
- **Bitfield byte reused through a store to a global** (`duel_08807C7C`, family of round 24): `w =
  ((unsigned char *)a)[2]; pl = w & 1;` and `w << 26 >> 27` as the zone in the `case`s that the original reads from `a2`; the store to
  `duel_w_08913CF4` in the middle does not prevent it. Also: `if (A != B) { ... } return 0;` with the `return 0` last in the
  cases 0x1657/0x14C4 (`beql; move v0,zero` straight to the epilogue) and `n = 0;` before the call that the original schedules before the `jal`.
- **Address of a local computed in two steps** (`addiu v0,sp,24; addiu v0,v0,6`): `u = (unsigned short *)((unsigned
  int)&t + 6)`; `&t.uid[0]`, `((DuelPileSave *)&t)->uid`, `(char *)&t + 6U` and an intermediate pointer fold into a single `addiu`.
- No shape (tested with techniques 22-27 and the random searches `rs.py` order × type × initializer):
  `duel_0883D798` (1: `(unsigned int)i << 31` removes the CSE of the `andi`, but the scheduler postpones the `and 0x80000000` to
  after the `lw` of `duel_turn_player`, 26 words; `duel.turn_player` as a field, `%`, locals, permutations of the `|`),
  `duel_ai_0881E27C` (6), `duel_088D1F1C` (8: the 24 orders of `f/grave/opp/memset` and `grave ^= 1` with a local `pl` give 8
  or 15), `duel_08871674` (9, 160 variants), `duel_0882E0A8` (9, 120 variants; `z += i` on the parameter gets worse: 65),
  `duel_088441D0` (12: loop shape of the twin `duel_088420F4`, `z` int/block, `q` local, `p ^ 1`), `duel_0880C15C`
  (20: order of the operands of the `&`), `duel_0883449C`, `duel_0883BB00`, `duel_08838A84`, `duel_0883F3A0`,
  `duel_field_controller`, `duel_08846584`, `duel_08817598`, `duel_088451E8`, `duel_08850F44` (pragmas only).
## Round 28 (`r28E2`): retest of the `matching_skip` (libduel_eng, second half)

Matched 6 of the 25: `duel_0888A88C`, `duel_0888A938`, `duel_088C1B88`, `duel_wfmt_s`, `duel_wfmt_d` and `duel_088C0CD0`
(`effects_y.c`, `effects_088C134C.c`, `duel_text.c` and `effects_088C004C.c` stayed whole in C); `duel_088862DC`
14 -> 4. The pragma `opt_propagation off` did not help in any entry of this batch (worsening from 8 to 1225 words).
- **Parameter copy with a change of type** (`duel_wfmt_s/d`, 16/13 -> 0): the parameters copied to locals in the
  reverse order (`a = arg; f = fmt; d = dst;`) give `s2/s1/s0` (variable created first = highest register), and the
  copy `const char *f = fmt` (or `volatile char *`, or `(char *)(void *)fmt`) changes the type, so mwcc keeps the
  copy and tests `f` instead of `a1` (the `move s1,a1` before the `and`). With `char *f = fmt` it propagates and tests
  the argument. It is the family of the redundant cast of round 22, applied to parameters.
- **Inline helper with `return` per exit inside a `case`** (`duel_0888A88C`, 5 -> 0): the `if/else` branch of case 0x137E becomes
  `if (c) return X; return 1;` in a helper; it gives the `bnel` to the `b join; nop` (empty delay) and the
  `sll` before the `b`. `(unsigned int)duel_phase < 1` gives the direct `sltiu` (`duel_phase == 0` comes out `xor` + `sltiu`).
- **Explicit slot pointer declared before the zone bit** (`duel_0888A938`, 7 -> 0): `DuelPlayer *s;` before
  `int b;` and `for (z = 0, s = &duel.players[q & 1], b = q * 16; ...; s = (DuelPlayer *)((char *)s +
  sizeof(DuelSlot)), b++)` with `s->field[0]`; the same rule as round 26 (pointer before the counter).
- **Order × type search + swapped roles** (`rs_skE2.py` with `EXTRA` swapping the player counter and the inner index):
  `duel_088C1B88` (9 -> 0: `uid` unsigned first, `i` unsigned with `(int)i` in the tests, the deck loop with `i`
  as the player and `q` as the index) and `duel_088C0CD0` (28 -> 0: `best[5][2]` declared first, `p/q/j`
  unsigned with `(int)` in the tests, `q` last, the selection loop with `q` as the owner and `p` as the column). After the
  search, the `sltiu` left over are the tests of the variables that became `unsigned`: `(int)x < K` solves it without changing
  the order of creation. The search alone did not find `duel_088995A0`, `duel_slot_e1390`, `duel_bonus_calc`,
  `duel_088C6BC8` (200 variants each) nor `duel_088A6F00` (108, only with `x/y/k/id` unsigned; not promoted).
- **Local initializer model in `.data`** (`duel_088C0CD0`): `int best[5][2] = {{-1,-1},...}` becomes 40 anonymous bytes in the
  object's `.data`; without `// @data 0x089134F0-0x08913518` `fix_ld` has nowhere to put the object's `.data` (it goes to 0x08904288, together with `.lib.ent`) and ALL the sections of the module diverge in `make check` (the
  `check_file` passes). The 16 following -1 bytes (0x08913518) are the model of `duel_checks.c`: check, through the `.data`
  subsegments of `config/us/<m>.yaml`, which file owns each piece of a sequence of -1s.
- **Loop shape of the twin that already matches** (`duel_088862DC`, 14 -> 4): `for (i = 0; i < n_hand; i++, p = a->player)`
  (from `duel_0886E590`); the 4 words missing are the `andi 0xff` of `p` before the `p & 1` of the index at the top
  of the loop (the original narrows `p` once and derives the index from the narrowed value).
- No shape (tested pragmas, inline helper with return, parameter copies, order × type search, volatile):
  `duel_req_effect_set` (4: `id` in `v0` and an early `sltu`, even with K&R prototype/types), `duel_find_effect_card`
  (2: order of `move s5,zero` and `sll s3` — all 6 orders of the `for` and dead initializers give 2 or worse),
  `duel_req_mill` (9: `opt_lifetimes off` keeps `p/n` swapped, so it is not only creation order), `duel_088BD4E0`
  (8), `duel_slot_e1390` (12), `duel_088995A0` (13), `duel_req_end_turn` (15: explicit `pl` gives 50), `duel_card_fits_zone`
  (17: helper with `return` per exit gives 18/69), `duel_088CC8EC` (20), `duel_bonus_calc` (36), `duel_08865C10` (51: the
  value of the `switch` in `v1` before the `move s0,a0` does not come out even with a local, volatile or helper), `duel_088C6BC8` (54),
  `duel_act_e3920` (99: the inline wrapper does not reproduce the dead copies), `duel_088A6F00` (115), `duel_0887F8E4`
  (132), `duel_count_tributes` (144: helper with an early `return 0` does not create the dead copy of the `blezl`),
  `duel_req_swap_zones` (246: `(int)ap & 1`, byte-offset forms and volatile do not undo the CSE),
  `duel_msg_poll` (642, interprocedural allocation, see round 27).

## Round 28 (`r28M`): retest of the `matching_skip` of libtitle, libshop, libdeck*, libselect_card, liblimitlist, librecipe_viewer

Matched `dk/ds/dt/sc_draw_info` (3 words each, in the skip since round 10) and `tdl_rules_draw` (31, round 22);
`ttab_draw` 37 -> 34. None of the other 32 entries moved with the pragma `opt_propagation off` (sweep of
`opt_propagation`, `opt_lifetimes`, `opt_dead_assignments`, `opt_common_subs` and `peephole` on all: they only get worse), nor
with the `static inline` helper with `return` per exit, nor with twins that already match (`twins_matched.py`: none).
- **Two variables for the same value in different branches** (`*_draw_info`: `list` in `$s1` and `r` in `$s0` in the
  original, ours joined both in `$s0`): the branch of one panel uses `r = YgSys_CardDetail_DrawSimple(list, ...)` and the branch of
  several panels reassigns the **parameter itself** (`list = dk_draw_kind_icon(list, ...)`, ..., `list =
  YgFont_GetEhPckt()`) and only the last call goes to `r` (`r = EhPckt_GuDisable(list, 2)`), which the common `return r`
  returns. The sign in the asm: one branch does `move sN,v0` in one register and the other in another, and the input parameter
  stays in the register of the second branch. Initializer `r = list`, redundant cast, `volatile`, order of the
  declarations and `opt_propagation off` change nothing; the right shape is which variable receives each call.
- **Likely branch to the next instruction with the body in the delay** (`tdl_rules_draw`: `slti at,s1,3; beqzl at,+1;
  addiu s1,s1,-1`): it is not the "no-cleanup mode" nor an inline helper, it is an **if/else whose `then` disappears**. mwcc generates
  `if (c) A; else B;` with `B` of one instruction as `b!c-likely JOIN; B(delay); A; JOIN:`; if `A` is a coalesced copy
  (`n = k` with `k` `short` already extended in `$s1`) it becomes nothing and the degenerate likely remains. It matched
  `if (k <= 2) n = k; else n = k - 1;` (`short k`); `n = k; if (n > 2) n--;` gives `bnez; nop; addiu`, and `int k` gives
  `bnezl at; move s1,v0; addiu s1,v0,-1` (the then does not disappear because `k` is still in `v0`). The same idiom in
  `ttab_draw` (`beqzl s1,JOIN; move v1,zero` + `b JOIN; nop` of the `break`): `case 1: if (sel) show = 1; else show =
  0;` (the `show = 1` disappears because `show` is already 1). Look for it where the original has `bXXl` to the instruction
  itself, or a likely whose delay is the body of the `else` and the `then` does not appear.
- No shape (tested again, 10-20 variants each): `*_draw_digits` (2: `move t0,a2` before the `jal` and `move
  a3,s7` in the delay; locals `h`/`w2`, inline wrapper, `9U`, types, order), `shop_result_input` (2: inline helper
  with `return 0` in both branches of step 1 keeps filling the `b` with the `move v0,zero` of the target and does not fold the
  returned value), `shop_item_key` (20: the shape of `shop_sort_value`, which matches, has the `v = -2` after the switch
  of the attributes with 3 predecessors; here the `li v0,-2` block at the end has only 1 and mwcc copies it into the delay of the `b`
  of the `default`; with everything as `return` the block becomes orphaned but the `b` stays filled), `*_flight_undo`/`*_input_move`
  (3-5: `bnezl v0; li v0,1; move v0,zero` is a 0/1 if/else that mwcc transforms into `slti`/`sltu` in all
  forms, including via helper and a `switch` on the negated value; the `switch (h.dst)` gives the likely with case 0 in the delay),
  `ll_draw_row` (3: the `or a1,s0,s4` of the branch without a monster comes out after the `move`s; local, `volatile`, inline
  expression, order change nothing), `tpanel_init` (2), `shop_open_layout` (4: the volatile read of `card_up.z` without the `+2`
  gets the order of the loads right but swaps the `$f`s, 6 words), `dk_search_finish` (8: `v` in `$s0` reusing the dead
  `l` and `len` in `$s2`; order/type, `v` in a block, reusing `l` as the loop pointer do not work),
  `ll_move_grid` (6, random search of 240 orders × types), `tfd_main_text` (8), `shop_draw_shelf` (24: `jal
  shop_shelf_cursor; nop`; K&R prototype, local, `volatile`, rewritten condition), `tfd_regulation_select` (64: the
  `1` of `lim` and of `n >= 1` lives in `a0`; variable `one` with and without `opt_propagation off`, `lim` local with a
  parameter `1`). Scripts: `build/tmp/r28M/vt.py` (variants in parallel by text substitution, without touching the
  source), `rs.py` (random search order × type × initializer), `nasm.sh`/`fa.sh` (compiled and original asm numbered),
  `promote.py` (removes the `#ifdef NON_MATCHING`, the exact `@asm` line and marks `matched`).
## Round 28 (`r28B`): retest #2 of the BOOT skip (pragmas and helpers on all entries)

Matched `l_tgMesh_DrawPolyGrps` (7 -> 0), `YgSys_ModeShift_ForceJump` (27 -> 0) and `Sndi_3DSoundMain` (27 -> 0); improved `playMovie`
(52 -> 2), `Sndi_ThreadAtracLowPassFilter` (31 -> 11) and `EhPckt_GuEnable` (9 -> 2). The pragmas were swept on ALL the entries
(`build/tmp/fableE_tools/prag.py` with `opt_propagation off` and `opt_lifetimes off`): only two entries reacted.
- **`#pragma opt_lifetimes off` per function** (`playMovie`, 52 -> 2): when the original has *one variable per register*
  (`r` in `s0`, parameters in `s1..s5`) and no declaration order moves the `$s` of the local, it is mwcc without the fusion of
  lifetimes. It is worth trying together with `opt_propagation off` on every entry that is "only registers".
- **`opt_propagation off` + `int` copy of an `unsigned short` parameter in a block** (`YgSys_ModeShift_ForceJump`): `int id =
  scene;` inside a block after `s = lYgSys_GetModeShiftWorkPtr()`, used only in the last call; without the pragma mwcc
  propagates the copy (27 words), with the pragma and the local at the function level 1 remains.
- **Volatile read of two fields to delay the load of a third** (`l_tgMesh_DrawPolyGrps`): `EhGumPckt_DrawArray(list,
  *(volatile int *)&d->prim, p->vtype, *(volatile int *)&d->count, 0, t->verts + d->offset)` makes mwcc read
  `offset` last and add it in the delay slot of the `jal`, and puts `&draws[k]` in `v0` instead of `a2`. A variant of the
  rule of round 23 (volatile forces the order of the loads): here the volatile goes on the fields that the original reads FIRST.
- **Float constant before the address of a local array** (`Sndi_3DSoundMain`): `pv = v;` after `in[3] = 1.0f;`
  (the `lui 0x3f80` comes out before the `addiu s2,sp,80`); **product in a block local to fix the 1st operand of the
  `mul.s`**: `float k = dot * 4096.0f; pitch = -(int)(k * sp);` (with the whole expression the `sp` in `$f20` came
  first).
- **Exhaustive search of the 720 orders of declaration** (`build/tmp/r28B/exh.py SRC FUNC`, 8 compilations in
  parallel, ~3 min): `Sndi_ThreadAtracLowPassFilter` 31 -> 11 (`save, k, l, r, idx, i`); the random search with types (perm_skB)
  found 13 by changing `i` to `unsigned` (wrong `sltiu`). For blocks of up to 7 declarations it is cheaper than the
  random one.
- **Family "operand of the `addu` with a hoisted invariant"** (`YgAdh_Game_ActTrans128`, 1 word): mwcc always puts the hoisted
  invariant (`(chunk - 1) << 7` in `s0`) as the 1st operand, in any form (`&dst[...]`, `int + ptr`,
  `* 128U`; an explicit variable changes the size). Not correctable from the source.
- **`case` constant shared with an argument** (`YgSys_SysMsg_Init`): `2U`, `(short)2`, `switch` on `unsigned`, block with
  `if/else`, order of the `case`s and pragmas do not separate the `li a3,2` of the test from the `a3 = 2` of the
  4th argument; the original still hoists the `li v0,1` of the `flag` test into the delay slot of the `beql` of case 2.
- No effect (tested with pragmas, inline helpers, volatile, order × type): `Snd_StopAll` (operands of the `bne`),
  `lYgFont_OpBufFlash` (`v1` instead of `v0` for `n << 5`), `Efs_GeomMatrix_Event` (copy of `st` in the delay slot of the 1st `beq`
  instead of the `addiu` of `a`), `YgSys_CardDetail_Draw_WithPosition` (`&v->shown_cmp` before `a0/a2`), `Sndi_Get3DVolRate`
  (`vol_far` read between the load and the `c.lt` of `far`; any form that reads it in the block loses the `move v0,a1`),
  `lYgSys_PerfectDetail_DrawNameFrame`/`lYgSys_PerfectDetail_DrawFrame` (order of the argument `move`s; `v5` reusing the variable
  `x5` gives the same code), `EhPckt_GuClear`, `Snd_UnLoadPackDataAll` (`i` in a block, `start`, copy of `free`),
  `lEfs_Ptcl_EmitOpt_Pos_Cone_Clbk` (the original keeps `a0..a2` alive in the 1st block and uses `t0/t1`; 4th parameter, K&R, `void *`,
  copy with a cast do not change it), `lYgSysDLFile_DoCheckFile` (new variables per loop make it worse), `lYgFont_GetNextStringNoTaboo`,
  `Sndi_PlayGo` (swapping `smp`/`t` of `s0/s3` resists the declaration order), `lEhGim_PrintChunk` (inline helper does not restore
  the dead copy of `case 0xFF`), `lEfScrSys_RecursiveDispatcher` (inline helpers with `return` per exit for cases 1 and 2 do not
  restore the 68 bytes of dead copies), `lYgFont_GetAndSetCharCodeInChache` (K&R with `unsigned int code` conflicts with the prototype
  of `include/font.h`; only changing the header), and the large ones `Efs_Misc_VectorLinear`, `ygBasicWindow_Draw`, `EhGum_CheckInView`,
  `lEhfDraw_SetupShape`, `YgSys_PerfectDetail_Draw` (150 orders × types each, no gain).

## Round 29 (`r29M1`): retest of the near-matching entries of libdeck*, libselect_card, libshop, librecipe_viewer

Matched the six `*_draw_digits` (dk, ds, dt, sc, shop_ui, rv; 2 words since round 25, ~70 shapes tested);
`dk/dt_flight_undo` 5 -> 2, `shop_open_layout` 4 -> 2.
- **Constant repeated in the arguments that come from a variable assigned in a `case`** (`*_draw_digits`: the original
  does `move t0,a2` before the `jal EhPckt_GuSpriteMode` and puts `move a3,s7` in the delay; ours, the reverse): the height
  `9` was a variable `h` assigned together with the width in `case 0` (`case 0: w = 7; h = 9; break;`) and the call
  `EhPckt_GuSpriteMode(list, w, h, w, h)`. The constant still comes out as `li a2,9` at the join, but the order of the
  copies into the argument registers changes. `int h = 9` at the top or in a block, `9U`, casts, prototype and
  wrapper do not affect it. Sign: the original copies a constant argument from another argument register in an order
  different from ours only around a `jal`.
- **0/1 flag with a likely branch, `beqzl rT; li v,1; move v,zero`** (`*_flight_undo`): every `if/else`, `?:`, helper and
  type of mwcc 219 becomes `slti/xori`; `switch (src < 3) { case 0: side = 1; break; default: side = 0; break; }` gives
  exactly the `beqzl` with the `li 1` in the delay and the `move zero` falling through. What is left is the test in `v0` (`slti v0`) against
  the `slti at` of the original (the `at` is from an `if` with a direct branch). In the form `bnezl x; li 1; move zero` (`ds/sc_input_move`,
  `x` a bitfield) the `switch` always starts with the `beqz` of `case 0`, and there is no shape.
- Useful survey: `objdump` of all the ELFs looking for the exact sequence of the original (here `bXXl; li r,1;
  move r,zero`) and crossing the address with `symbols/` finds functions ALREADY matching with the same idiom
  (`YgSys_SndGetCvPack_Kind`, `lpc_digit_update`, `fld_hud_hidden`): in them the 0/1 `if/else` does not become `slti` because
  the join has more than two predecessors (chained `else if`, `||`) or is a `switch`.
- No shape: `shop_result_input`/`shop_item_key` (2/20: in both the original leaves unfilled a `b` whose target is a
  one-instruction block that falls into the epilogue — `move v0,zero` / `li v0,-2`; return variable, `goto` to the label
  of the inner `default`, pragmas and helpers tested), `*_search_finish` (8: search of order × type × initializer and indexed loop; the `len` always inherits the `$s0` of the parameter `l`, which in the original goes to the loop pointer),
  `shop_draw_shelf` (24: `jal shop_shelf_cursor; nop` with the `move a0` before; `return` in the then, `switch`, inline wrapper and `#pragma scheduling off` change nothing), `sc_draw_counts` (21: inline helpers and shapes of the loop body).
## Round 29 (`r29E`): retest of the libduel_eng entries with up to 30 words

Matched `duel_card_fits_zone` (17 -> 0, `grave.c` whole in C). The other 19 did not change; the sweep of 6 pragmas
(`opt_propagation`, `opt_lifetimes`, `opt_common_subs`, `opt_dead_assignments`, `opt_strength_reduction`,
`opt_loop_invariants`) lowers none of them.
- **`goto` to the block of the `then` with the `return` of the `else` written before** (`duel_card_fits_zone`): the original does
  `bnezl at,L; <1st instruction of L>; b end; li v0,1; L: ...; b end; sltu v0,...` (the inline `return 1` before the block and the
  value of the block computed in the delay of the final `b`). `if (z < 11) return expr; return 1;` puts the block first;
  `if (z >= 11) return 1; return expr;` gets the order right but the final `b` steals the `lw ra` (69 words); `if (z <= 10)
  goto fu; return 1; fu: return expr;` reproduces everything. With `z < 11` `slti v0` remains instead of `slti at` (rule of
  round 19: `<= K-1`). In `duel_ai_0881E27C` the same shape gets the 1st test right (`b; lw ra`) but the 2nd becomes a
  materialized `slti/xori` instead of `bnez; nop; b; nop` (8 words, base 6).
- **Loop of `duel_088862DC` right, first block not**: a copy `unsigned int q = p;` (or `(unsigned
  int)(unsigned char)p` in the index and in the argument) makes the `andi 0xff` of `p` feed the `& 1` of the index at the top of the loop
  (the original's shape), but rotates `a1/a2/a3` in the test of the uid at the start (7 words; 240 variants of order × type ×
  shape of the test do not undo it). The 4-word shape stays.
## Round 29 (`r29M2`): retest of the short entries of the skip (libtitle, liblimitlist, libtutorial, libstory)

Matched `st_mail_find` (6 -> 0) and `tfd_main_text` (8 -> 0), both with the same recipe: **`#pragma opt_propagation
off` per function + an explicit local for the value that the original materializes early**. The pragma alone changes nothing
in either (6 and 8); the local alone is propagated (6 and 8); together they match.
- `st_mail_find` (`lui; addiu; lw 0(r)`, "the only one in the game"): `StMailTables *t = &st_mail_tbl; unsigned short *p =
  t->esm;`. Without propagation the address of the global stays whole in a register and the load uses offset 0. Sign: a
  `lui/addiu` of a global followed by `lw/lh 0(r)` that mwcc would normally fold into `lw %lo(g)(r)`.
- `tfd_main_text` (the original computes `y + 0x10` before the `move`s of arguments): `int yy = y + 0x10;` and `yy` in the
  call. Sign: an argument expression computed before the copies of the parameters into the argument registers, in a wrapper without `$s`.
- No shape (pragmas `opt_propagation`/`opt_lifetimes`/`opt_dead_assignments`/`opt_common_subs`, local + pragma,
  order × type of the declarations, volatile): `tpanel_init` (2: 576 orders of declaration × shape of the `n`), `ll_draw_row`
  (3), `op_bgm` (4: the inverted shape gives the `bnezl` with `sw` in the delay, but the `b` of the `else` comes out filled with the `sw`;
  the `b; nop` is missing — `else return`, `return` in the loop, inline helpers, `id[1]`/struct, `volatile` do not turn the no-cleanup mode on just there),
  `ll_move_grid` (6: types of `t`/`rep`, order of the initial assignments), `tut_script_preload_faces`
  (6: condition/increment/type of `done`, 8 pragmas), `st_chr_step_value` (10: 108 orders × assignments × type of
  `level`), `tut_event_hook` (15), `ll_move_list` (22: 72 orders × type of `t`, volatile on each load, locals
  removed), `tpanel_draw_split` (24: counter/`iy` swapped with other variables, block locals in 120 orders,
  shapes of the `iy - 1` of `tframe_cursor`, local + pragma).
## Round 29 (`r29B`): retest of the BOOT skip entries with up to 30 words

Matched `lYgSysDLFile_DoCheckFile` (17 -> 0) and `Efs_GeomMatrix_Event` (2 -> 0); `EhPckt_GuTexImage` 29 -> 23. Sweep of
`opt_lifetimes`, `opt_propagation`, `opt_strength_reduction`, `opt_loop_invariants`, `opt_common_subs`,
`opt_dead_assignments` and `opt_unroll_loops` (all `off`) on all 19 entries: only `opt_unroll_loops` paid off.
- **`#pragma opt_unroll_loops off` per function** (`lYgSysDLFile_DoCheckFile`): the draft used a `do/while` guarded by
  `if (n != 0)` because the natural `for` was unrolled by mwcc and the original does not unroll the loop of the 3rd checksum
  (`sum += *p++ >> (k & 3)`). With the pragma (under `#ifdef __MWERKS__`, `push`/`pop` around the function) the three loops
  go back to being `for (k = 0; (unsigned int)k < hdr - 2; k++)` and the swapped sum/index disappear: 17 -> 8.
  Sign in the asm: a loop with a counter and an `sltu` test that mwcc, without the pragma, would unroll into 4 copies of the body.
- **Own pointer per loop** (`lYgSysDLFile_DoCheckFile`, 8 -> 0): `q` for the 2nd checksum (declared first) swaps the
  `$t` of the pointer and of the counter; reusing `p` gave `t1/t2` swapped. Same family as round 26
  (pointer before the counter), now with `$t`.
- **`void *` parameter with a typed copy after the other declarations** (`Efs_GeomMatrix_Event`): the other EHF
  handlers receive `void *ctx`; with `int argc = cmd->argc; int *a = cmd->a.i; EhfMtxState *st = ctx;` the `move s0,a0` goes
  to the delay of the 1st `beq` and the `addiu` of `a` rises before it, as in the original. It is the parameter copy with a
  change of type from round 28 (`duel_wfmt_s/d`) applied to the 1st parameter: look for it when the `move sN,aK` of a parameter
  comes out in the wrong place relative to the 1st branch.
- No shape (tested in this round): `Snd_StopAll` (operands of the `bne`: 11 forms of the test, parameter copies,
  inline helper), `lYgFont_OpBufFlash` (n * 32 in `v0`: 10 forms of the address), `EhPckt_GuEnable` (the two
  `addiu -1`: 8 forms), `Snd_UnLoadPackDataAll` (`free`/`i` in `s0/s1`: counter in the parameter `which`, inline helper
  of the loop, copies of `free` with swapped type), `lYgFont_GetNextStringNoTaboo` (`w`/`c`: the 49 positions of the two
  declarations and the types of `c` do not change it), `lYgSys_PerfectDetail_DrawNameFrame` (90 combinations of locals × expressions),
  `lYgSys_PerfectDetail_DrawFrame` (the `x + 5` of the last call is always the CSE of `x5`, even with `5U`, `5 + x`, `x - -5`
  and `x5` reused for `v + 5`: mwcc separates the webs), `YgSys_CardDetail_Draw_WithPosition`, `Sndi_Get3DVolRate`
  (`volatile` on `far`/`near`/`vol_far`, early returns), `playMovie` (helpers with `return` and
  `goto` to the common `return r`), `lEfs_Ptcl_EmitOpt_Pos_Cone_Clbk` (`void *` with a typed copy in `out`/`c`), `EhPckt_GuClear`
  (`opt_unroll_loops off` undoes the zeroing loop), `EhPckt_GuTexImage` (the 630 orders of the 7 stores: best 23).
## Round 29 (`r29D`): retest of the short entries of the skip of libduel_draw, libduel_mgr and libfield

Matched `fface_free` (5), `dd_fx_lines_update` (6), `fld_map_walkable` (5) and `dd_trail_update` (16). The other 14 entries
did not change (pragmas `opt_lifetimes`/`opt_propagation`/`opt_common_subs`/`opt_dead_assignments` swept on all).
- **Late copy of a parameter = `volatile` pointer** (`fface_free`, `latecopy` family of round 28): the original tests and reads the
  fields through `a0` and copies `f` to `$s1` only in the delay of the 2nd `beqz`. `volatile FieldFace *g;` declared BEFORE `heap`
  and `g = f;` after `heap = f->heap;` (passed as `(void *)g`) keeps the separate copy at the right point; without the
  `volatile` the compiler propagates `g` into the parameter (any order, pragma or helper gives 5).
- **Counters of a pair of nested loops in a block, the inner one declared first** (`dd_fx_lines_update`): `{ int jj;
  int ii; for (ii...) { ... for (jj...) } }` gives the inner counter in `s3` and the induction pointer in `s1`; with the
  counters of the function (`i`/`j`, used in other loops) or only the inner one in the block, 6-8 words remain.
- **Swapped spill positions = swap the loop counter for an already existing one** (`dd_trail_update`, 9 -> 0 after the
  shape of round 10): the tapes' loop with `n5` (the counter of the history loop, just above) instead of `i` puts `list` and
  the counter in the positions 0x64/0x60 of the original; the order of the declarations (2401 positions of `list` x `i`) does not change it.
  `build/tmp/r29D/ren.py MODULE FUNC SRC` swaps the counter of each `for` for each other `int` local and compiles all.
- **`goto` to the `r = 0` at the end** (`fld_map_walkable`): the original leaves the last test (`i < n_vert`) by `beqz; nop` to the
  `move v0,zero` block that falls into the epilogue (the outermost `else r = 0`). `if (i >= m->n_vert) goto zero; r = a[i];` with
  the label `zero:` in the final `else` reproduces it; the ternary/local `if-else` gives its own `r = 0` in `beqzl`.
- No shape (tested in this round): `fbm_icon`/`fld_digits` (2: pragmas, volatile, local prototypes with `short`, locals,
  helper), `dd_disc_tex_hook` (2: 25 shapes of `if/else`/helpers; the best new one gives 3), `dd_info_stats` (4: the 256
  volatile subsets of `si[]` in two orders), `fld_chr_tex` (6: 48 orders of `case` with separate bodies, `return`
  per `case`, chains of `if`), `dd_ev_47` (7: 9 shapes of the address of the link), `dd_fx32_s3_update` (12: the original hoists 700
  before -1; 21 shapes of the expression, constants in locals, pragmas), `pda_draw_mail_item` (13: helpers, volatile, types),
  `dd_burst2_update` (16: 685 positions of `ca = -ca + x`/`sa = -sa + y`/`u = 0.2f`), `dd_orbs_update` (16: shapes of
  `one`/`k`, swap of counters), `fld_sprite_quad` (17: 768 orders × operands, constants in locals), `fld_bg_draw_sky`
  (18: natural order per vertex with `bot` in each position, `volatile` on the pointer: 26), `dd_zone_rebuild` (24: with the
  two `lw`s of the unlink volatile in locals the order `next, prev, zone` gets it right, but the rest of the scheduling gives 25-27),
  `dmgr_jk_pick` (25).
- Scripts in `build/tmp/r29D/`: `tv.py` (variants of a function, `//----` separates them), `gen.py` (generates variants by
  substitution `old>>>new`, `@@` separates, `PRE>>>` inserts before the function), `ren.py` (counter swapping),
  `dmove.py` (moves 1-2 declarations to all positions), `sbs.sh`/`nd.sh` (side-by-side and normalized diff).

## Round 30 (`bA`): `YgSelWnd_Cont` (275 -> 0), inline helpers in a function that returns a value

The "no-cleanup mode" that seemed to have no trigger in a function that returns a value was, in `YgSelWnd_Cont`, the shape
of the source: three stretches are `static inline` helpers with `return` at each exit, and the final `return -1` of each inlined body is the
target of the unfilled `b; nop`s.
- **Input after the `switch` in a helper**: `return menu_input(w, pad);` with the body `if (cancelar) {...} else if
  (aceitar) {...} else if (estilo) {...} else if (botões) {...} return -1;`. The paths that fall into the final `return -1` become
  `b <li v0,-1>; nop` / `beqz ...; nop`; the explicit `return -1`/`return -2` go straight to the epilogue.
  `if (!bloqueado) {...} else YgSys_SndPlaySE(...);` puts the locked branch out of line (`bnezl` + `li a0`), as in the original.
- **Reading the pad in a helper** (`static inline PadState *menu_pad(w) { if (w->pad == 0) return EhPad_Get(); return
  w->pad; }`): fixed the swap `s1`/`s2` of `pad` with the variables of the entry (28 -> 4). With a local `p` in the helper
  it stayed swapped: what counts is the `return` at each exit.
- **`if (keep_open) { ...; if (botões) return botão; } else { YgSelWnd_ReqestCloseAnim(w); } return -1;`** instead of
  `if (botões) return botão; return -1; } YgSelWnd_ReqestCloseAnim(w);`: mwcc stops merging the two returns into one block and the
  `jal` falls into the shared `li v0,-1` (4 -> 0, and the dead `b; nop` of the `default` appears as in the original).
- Materialized boolean test `sltu; xori 1; bnezl`: helper `return !((bits & (1 << k)) ? 1 : 0);` used in
  `if (menu_bit_off(...)) continue;` (with `!= 0` or `!helper()` mwcc folds the `!` into the branch).
- `unsigned int accept = YgSys_GetAssignButton(0)` (which returns `unsigned short`): without the repeated `andi 0xFFFF` in the `and`.
  `ygBasicWindow_Draw` stays at 67: only the coloring of the temporaries (the item of the 1st loop in `a1` against `t0`, constants of the
  unrolling one position above); no shape of search/offset/copy changes that.
## Round 30 (`bB`): the trigger of the no-cleanup mode in functions that return a value

The no-cleanup mode of round 19 (dead copies after `b`, `b` over dead blocks) **also turns on in functions that return a value**: the trigger is a conditional branch to an **empty** `return`, that is, one whose value is already in
`v0` (measured with mwcc 219 in a test file and checked in the BOOT functions that already match):
- `case K: return K;` compared right after the `li v0,K` of the dispatch (`EhModule_Unload`: `case 1: return 1;`;
  `Efs_EfScrLink`: `case 1: return 4;` after the `li v0,4`);
  mwcc compares the `case`s in the reverse order of the source, so the `case` of the return has to come BEFORE in the source;
- `if (A || B) return r;`, `if (r == 0) {...} else return r;` and `switch (r) { case 0: return r; }` with `r` in `v0`
  (call result); `if (c) {...} return size;` with `size` computed in `v0` (`Efs_Misc_HistoryBuffer`, `case 2`);
- do not turn it on: `return -1`/`return 0` with `||` (the `li` goes to the block), simple `if (r < 0) return r;`, dead code
  (`if (0)`, `int k = 0; if (k)`, after `for (;;)`), `if (...) ; else`, an empty assignment that is not a `return`,
  and a redundant return (`if (r == 0) return r; return r;` disappears first).
Sign in the asm: a direct conditional branch to the epilogue (`beqz v0,end` / `beql ...,end+4` with `lw ra`).
`lEfScrSys_RecursiveDispatcher` and `lEhGim_PrintChunk` are in the mode without any of these in the original: with an artificial trigger (`case 0:
return 1;` in `lEfScrSys_RecursiveDispatcher`, `if (r == 0 || end == 0) return r;` in `lEhGim_PrintChunk`) the rest matches word by word, but
the trigger costs 2 words. There is then another trigger, with no code, still unknown; tested with no effect: inline helpers (per `case`, of the body of
`case 0xFF`, of the loop condition, with `return` at each `case`), `goto`/`break` to a common `return`, `default: break;`, `do {} while (0)`,
an empty `switch`, labels, pragmas (`opt_*`, `peephole`, `scheduling`, `optimization_level`), build 121.
`#pragma opt_common_subs off` explains the rereads of `child`/`size` in `lEhGim_PrintChunk` without the `volatile`.
`lEfScrSys_RecursiveDispatcher`: the `default` reads `id = cmd->h.id & 0xFFFFFF` before the 1st test (`lw v1,0(s2)` before
`lw v0,36(sp)`), 26 -> 17 aligned words, all of the mode.
## Round 30 (`bC`): u16 parameter that the original does not mask at entry

`lYgFont_GetAndSetCharCodeInChache(img, unsigned short code)`: mwcc only does the `andi 0xFFFF` of a u16 parameter **at entry** (and keeps the
masked copy in a `$s`) when some use requires the extended value, for example passing it to a callee whose prototype has
`unsigned int`/`int`. In the original the u16 stays raw in a `$s` and there is only an `andi` at the arithmetic use (`code < 0x2300`): the callees
that receive `code` (`lYgFont_SearchCharCode`, `sceFontGetCharInfo`, `sceFontGetCharGlyphImage`) had the prototype `unsigned short`.
The callers confirm the parameter's type: `move a1,s2` raw before the `jal` = u16 prototype (with `unsigned int` it comes out
`andi a1,s2,0xffff`). Changing the parameter to `unsigned int` in the draft lowers the words but breaks the callers that already match; the right thing is to change the prototype of the callees (under `#ifdef __MWERKS__` when it is firmware API that the port implements).
302 -> 55 words (only `f`/`font` with `s1`/`s5` swapped remains).
## Round 30 (`bD`): `YgSys_PerfectDetail_Draw` and `lEhfDraw_SetupShape` (BOOT) matching

- **Variable that ignores the order of the declarations = the loops split a counter** (`YgSys_PerfectDetail_Draw`, 54 -> 0): the `id`
  (`unsigned short` read from a global) always stayed in `s4` and the `n` in `s5`, in any position of the declaration (17 positions
  of each tested); only `title`/`hint_l`/`hint_r`/`i` rotated among `s0`..`s3`. With an own counter per loop (`i` in the
  genre tab, `k` in the list, `j` in the icons) and an own `y` per loop (`y`, `ly`), all declared at the end, the `id` falls to
  `s2` as in the original (54 -> 33); then the simple order solves it: `title` before `hint_l` (15) and `n` declared after the
  new counters (0). When a `$s` does not move with the order of the declarations, split the loops first and only then look for the order. The unused `i` ceases to exist (declared and unused variables changed nothing here).
- **Clamp on the struct's fields, not on the locals** (`lEhfDraw_SetupShape`, 57 -> 0): the draft did `g = MAX(g, 0); g =
  MIN(g, 0xFF); ...` on the locals before writing `cx.mul[]`; the original writes the locals and clamps the fields:
  `cx.mul[k] = ALLEGREX_MIN(ALLEGREX_MAX(cx.mul[k], 0), 0xFF);` in the order 2,1,0,3 (the same as the loop with `cx.add`) and the color
  is `c[0] + ((c[1] << 8) + ((c[3] << 24) + (c[2] << 16)))` in both places (57 -> 15). Remainders: `(alpha << 24) + cor`
  instead of `alpha * 0x1000000 + cor` (operands of the `addu`) and the declarations `r, a, g, b` (joint search of 24 orders
  of declaration × 24 orders of clamp). `if`/ternary do not generate `max`/`min`; a `static inline` clamp helper changes nothing.
- No shape: `lYgSys_PerfectDetail_DrawNameFrame` (7: the 16 combinations of variable × expression for `x1/y1/x5/y5`, the orders of
  declaration, reuse of `y1` for `y5` and the positions of each assignment do not change the order of the argument `move`s),
  `lYgSys_PerfectDetail_DrawFrame` (9: `x5 = x + 5U`/`5 + x`/`(unsigned)x + 5` against `x + 5` at the end remain CSE).

## Round 31 (`cD`): sweep of return types in the gmodules

Question: after `func_0882228C` (a `void` callback whose caller uses the return, 58 -> 0), how many `void` definitions
are there in the gmodules that return a value in the original? Answer: few, and none in `@asm`. The method (disposable scripts;
the description is enough to redo it):

1. **Binary evidence, per function** (`objdump` of the ELF + `symbols/us/<m>.txt`): walk back from each `jr ra` through
   all the paths and classify `v0`: `W` written and not read afterwards, `C` the last thing is a `jal`/`jalr`,
   `R` only read, `E` untouched; and count the direct callers (`jal`) that read `v0` after the call.
   Only the second measure is reliable. `W` has false positives (mwcc leaves `li v0,10` from a division in the delay slot of
   the loop) and so does a `static` function (the caller keeps `v0` alive across the `jal`: `*_scroll_add`). The delay slot of a
   `jal` runs before the call: it does not count as a read of the return; the one of the next `jal` (`jal g; move a0,v0`) does.
   A function that ends in `j target` (tail call: `duel_088D184C/1920/1D58` -> `duel_act_apply`) has no `jr ra`
   and returns what the target returns.
2. **Imports**: the same test on the `jal`s to the stubs (`import:` in `symbols/`), against the definition in the exporting module.
   It found only BOOT functions (list in the round's report; the main one is `EhfDraw_SetupViewPre`, `void` in
   `src/BOOT/ehp.c` and with the return used in 48 of 48 calls: `return EhGumPckt_SetCurMatrix(list);` is missing).
3. **Prototype x definition** (text): a `void` definition with a local non-`void` prototype in another file AND use of the
   value in that file (`x = f(`, `return f(`, `if (f(`). It is the complete criterion for callers that already match (their C only
   compiles using the value if the local prototype returns a value). The K&R `int f();` of `dd_event_cmd.c` is noise:
   no value is used.
4. **Function pointers**: gcc itself lists every conversion between function types
   (`gcc -m32 -std=gnu89 -fsyntax-only -DNON_MATCHING -Wincompatible-pointer-types -Wcast-function-type`; without `-w`) and
   `-Wpedantic` lists those that go through `void *`. Filtering those that swap `void` for a value: zero in the gmodules after
   the fix of 2026-11-14. `void (*)(void)` is a wildcard for gcc (scene callbacks in `EhScript_RegisterScript` /
   `EhSys_ChangeMode`): checked by hand, the BOOT does not read their return. On the binary side, the list of
   consumers is "functions with `jalr` whose `v0` is read afterwards"; since almost all match, the pointer type in their C
   already returns a value.

Fixes (all still match): `fclk_draw` (libfield; the original does NOT have a `return`: the caller uses the `v0`
that the last drawing call left, which is the list; `void *` with `return list;` only under `#ifndef __MWERKS__`),
`dd_popup_now` (`return dd_task_add(&t);`, `dd_counter` keeps the task), `duel_0887DBB4` (`return
duel_088D13CC(a, mask);`), `duel_088D184C`, `duel_088D1920`, `duel_088D1D58` (`return duel_act_apply(...)`).
`make host-lto` classifies `void` x value as benign; it is only benign when the `void` side is the caller's.
## Round 31 (`cC`): `YgSys_CardDetail_Raw_DrawScrollArray`, `lYgSys_PerfectDetail_DrawFrame` and `lYgSys_PerfectDetail_DrawNameFrame` (BOOT) matching

- **No-cleanup-mode trigger with several early exits** (`YgSys_CardDetail_Raw_DrawScrollArray`, 156 -> 0): the three exits in a
  single `if (t0 == 0 || (t1 != 0 && now > t1 + period) || (t1 != 0 && now < t1)) return list;` (`list` is the result of the
  previous call, still in `v0`). Signs in the asm: the 1st term becomes `beqzl ...,epilogue+4` with the `lw ra` in the delay, the middle
  term branches directly to the epilogue (`bnez at,end; nop`) and only the last term stays as a test that skips a `b end; nop`.
  With two separate `if`s, with `if (...) {...} else return list;` or with nested tests the mode turns on but the shape of
  one of the three tests changes (or `list` goes to `a0`, with `move v0,a0` in each exit).
- **Expression written in full at the last use** (`lYgSys_PerfectDetail_DrawFrame` 9 -> 0, `lYgSys_PerfectDetail_DrawNameFrame` 7 -> 0): the
  value reuse of mwcc depends on the registers. An expression equal to the one assigned to a variable
  (`x5 = x + 5; ... f(x + 5)`) reuses the variable's register only while it has not been overwritten, and the
  expressions written in full keep the operands (`y`, `v`) alive, which prevents mwcc from giving their register to another
  value. In the window the original has ONE temporary variable reused (`t = v + 12`, then `t = x + 5`, then
  `t = v + 5`) and the last call is `EhPckt_GuDrawSprite(list, x + 5, y + 5, 0, 5, v + 5, 0, 0)`: `y + 5` and `v + 5` come out of the
  registers of `y1`/`t` and `x + 5` is recomputed (`addiu a1,s5,5`). In the frame, `x5`/`y5` are variables and only the
  last call uses `x + 5, y + 5` in full: this changes the order of the argument `move`s of three PREVIOUS calls.
  When the difference is the order of the `move`s after a call or a reused `$s`, test for each
  value {variable at all uses, expression at all, variable and expression only at the last use} (256 combinations in
  the frame, 7 match).
- No shape (new measurements for the skip list):
  - `lYgFont_GetNextStringNoTaboo` (25): `c` always stays in the lowest `$s` (120 declaration orders, types, own variable in the tail,
    `for(;;)`/`continue` loop, inline helper for the advance, 320 random variants of 16 mutations). Without the
    `c = rtotal` of the ruby `c` rises one register, but stays below `w`; the original has `w` below `c`.
  - `lYgFont_OpBufFlash` (2): the `n * 32` of case 1 of the 2nd loop comes out in `v1` when `n` is not zeroed inside the loop (without the
    `n = 0` of cases 3 and 4) and in `v0` with them; own variables (`n2`, `verts2`) in the 2nd loop are fused.
  - `YgSys_CardDetail_Draw_WithPosition` (3): `sh`/`cmp`/`mask` as variables or in full in any order (48 shapes) do not change
    the order `a0, a2, jal, a3`; `&v->shown` in full in the two uses is not reused between calls.
  - `YgSys_SysMsg_Init` (11): the 2 of the test stays in `a3` together with the 4th argument with any form of the argument (ternary,
    if/else, variable, inline helper with `return` per exit, parameter type `initial`, cast in the `switch`).
  - `YgAdh_Game_ActTrans128` (1): 84 forms of the sum (`((chunk - 1) << 7) + x->size * i`, order, casts, hoisted variable)
    always give `addu v1,s0,v1`.
## Round 31 (`cA`): BOOT sound, variable identity

Four old skip entries matched (`Sndi_PlayGo` 43, `Sndi_MainThreadProgAtrac` 15, `Sndi_ThreadAtracLowPassFilter` 11,
`Sndi_Get3DVolRate` 6); in all of them the cause was **which variable holds what**, not declaration order:

- **Call result stored in one variable and converted into another** (`Sndi_PlayGo`): `t = Snd_DataGetToneDatAddressFromWaveBank(...)`
  (local prototype returning `SndTone *`) kept `t` always in the lowest register (`s0`), whatever the
  order of the declarations, the type, the block or the place of the call. With the prototype equal to the definition (`unsigned char *`) and
  `e = Snd_DataGetToneDatAddressFromWaveBank(grp, p); t = (SndTone *)e;` (the existing `e`), `t` starts to follow the order of the declarations like
  the others. The direct cast `t = (SndTone *)Snd_DataGetToneDatAddressFromWaveBank(...)` does not work; there has to be the intermediate variable.
  After that, `pitch` declared in the loop's block (a block variable = lowest register) closes the `$s`.
  Symptom to recognize it: a `$s` that **no** declaration order moves and that is defined directly from a `jal`.
- Probe used to find it: compile mutilated variants (removing stretches, changing the definition of a variable) and read
  only the variable -> `$s` map of fixed points of the asm (`move sX,v0` after each `jal`), instead of counting words.
  It showed that with register pressure the cheap variables (few uses in the loop) receive the highest `$s` in
  increasing order of cost, the others follow the order of the declarations (earlier = higher), and that adding uses to a
  cheap variable (`grp` +5 uses) returns it to the order of the declarations.
- **Reusing the function's temporary variable** (`Sndi_MainThreadProgAtrac`): in the two mixing loops of saturated sound, the left sample
  is computed in `tmp` (the same variable as the right channel, whose address is taken by
  `sceAtracGetLoopStatus`) and summed into a separate variable (`sum = tmp + dst[0]`); with its own `lo` mwcc chooses
  other `$t` (t1/t0/t1 instead of t0/t1/t3). The dead stores in `tmp` of the left half disappear; only those of the right
  channel stay (`sw t0,152(sp)`), which is the clue: a local whose address is taken, stored on the stack inside a loop
  that does not need it, is the function's general temporary.
- **Order of the assignments in the `for`** (`Sndi_ThreadAtracLowPassFilter`): `for (k = (n - 16) * 2, i = 0; ...)` instead of `i = 0, k = ...`
  swaps `t0/t1` of `k` and `i` **in the next loop** (the same variables); then `idx = k; r = 0; l = 0; i = 0;` in the order of the asm. The
  search over the 720 declaration orders could not find it: the order that matters is that of the first assignment.
- **Compute in the result itself** (`Sndi_Get3DVolRate`): `v = (c->vol_mid - base) * ... ; if (v < 0) v = -v; v = v +
  base;` instead of a separate `d`. `v` redefined with `base` alive makes the two interfere, mwcc stops fusing
  `v = base` (`lhu v1` + `move v0,v1` in the delay slot instead of `lhu v0`), and `base = c->vol_far` can stay inside the
  `if` (where the original loads it) without shrinking the function.
- `Sndi_ThreadAtracReverbMixProg`, `Sndi_ThreadAtracSurroundFilter` and `Sndi_ThreadAtracLowPassFilter` are truly `static` (`#ifdef __MWERKS__`, `type:func
  static` in `symbols/` for the `PROVIDE` that `snd_out.c` uses): `snd_mix.c` and `snd_out.c` were a single unit in the original.
- No shape: `Snd_UnLoadPackDataAll` (12: the original gives `s1` to `free` and `s0` to the counter; types, intermediate start/end variable,
  block counter, inline helper of the loop, `which` reused as counter or limit (196 B), local copy of `free`, extra uses:
  `free` always stays last), `Snd_StopAll` (1: `bne v0,s3`; `val = mask` in the cases, types × order of the operands,
  `continue`, `goto`, local for the masked value).
## Round 31 (`cB`): four new families in BOOT (5 skip functions matching)

- **`if (p) do { *p++ = 0; } while (--n);` is what mwcc generates for `T x = { 0 };`** (`Efs_Misc_VectorLinear`,
  49 -> 0). Written by hand, the two temporaries of the loop are source variables and enter the coloring at another position:
  the symptom is "only `$t`/`$v` allocation" around a byte loop with a pointer `beqz` over a stack address. Replace it with
  `Vec4 kv = { 0 };` (or `unsigned int cmd[4] = { 0 };`, as in `dl.c`) before any order search. It is worth retesting the
  skip entries that have this loop written by hand.
- **Expression written in full in place of the local variable** (`EhGum_CheckInView` 60 -> 0, `EhPckt_GuClear` 11 -> 0):
  when the code is identical and only the numbering of the registers differs, repeat the expression (`c[1] * (c[2] * v[1])`,
  `c->clear_depth << 24 | c->clear_color & 0xFFFFFF` inside the loop) and let the CSE/hoisting create the temporary.
  The value becomes a compiler temporary, colored after the source variables, and frees the register that the local variable
  occupied. Test per use (only the late uses written in full are enough) and then search the order of the declarations.
- **`x &= M; x |= v;` in two instructions** (`EhPckt_GuTexImage` 23 -> 0) is not the same as `x = x & M | v`: it changes which
  operand keeps the destination register of the `or` and undoes the delayed scheduling of the previous stores.
- **State of the translation unit: the first function that uses `double` arithmetic** (`lEfs_Ptcl_EmitOpt_Pos_Cone_Clbk` 13 -> 0).
  In the first function of the file that calls `__muldf3`/`__adddf3`, mwcc gives `a0`/`a1` to the temporaries of the first
  block; in the following ones, `t0`/`t1` (and the copy of the parameter to `$s` goes down). The original had `ring`, `shell` and
  `cone` in the same unit; our file cut put `cone` as the first function of `particle3.c`. Fix: move the function to the
  previous file (adjusting the two `@range`s). A cheap test for other skip entries whose symptom is "`a0`/`a1` in place of
  `t0`/`t1` at the start of the function": paste before it `double dummy_(double x, double y) { return x * y; }` in a copy of the
  file and measure; if it matches, the function belongs to the unit of the previous file. `__extendsfdf2`/`__truncdfsf2` alone and ordinary calls do not trigger it.
- Not resolved: `EhPckt_GuEnable` (2 words, order of the two `addiu -1`; 40 new shapes, none below 2).
## Round 32 (`dA`): the kept entry test is an `enum` counter (libduel_draw, 12 functions matching)

- **Family "inner loop with the kept entry test" solved** (in the skip since round 9, 10 functions): the counter of the
  loop is of **enum** type. With `DdZone z;` (`typedef enum DdZone {...} DdZone;` in `libduel_draw.h`) and
  `for (z = 0; z <= 4; z++)`, mwcc 219 does not fold the entry test of the rotated loop even with `z = 0`
  known (`move s0,zero; slti at,s0,5; beqzl at,exit` before the body) and does not reduce the index to a pointer; with `int`
  (or `long`, `register`, struct of an `int`, union, pointer) the test always disappears. The outer counter (`p`) is `int`.
  The shape of the end test still holds: `z <= 4` gives `slti at`, `z < 16` gives `slti v0`. Symptom to recognize it in
  any module: entry test `slti at,sX,K; beqzl` right after `move sX,zero`, with the outer loop without a test.
  Matched this way: `dd_cobjs_counters`, `dd_cobjs_busy`, `dd_cobjs_update`, `dd_zone_anim_busy`, `dd_zone_anim_update`,
  `dd_counter_tick`, `func_08822B90`, `func_08822C2C`, `func_08822520`, `dd_board_cards` and `dd_cursor_cycle`.
  A copy of a parameter into an enum variable is still propagated (it does not work for `dd_chr_attach_mtx`), and an
  enum flag does not separate two hoisted `li 1`s (`opt_draw`).
- **`sltu v0,zero,v0; xori v0,v0,1; bnezl` in the exit test of a loop** = an integer condition used directly as truth,
  without a comparison: `if (f(p, z, i) & ~0x402) { found = 1; goto out; }` or `if (g(o)) return 1;`. With
  `!= 0` written (`if ((f() & m) != 0)`) it comes out `beqzl v0`. It holds for float (`if (za->t < za->dur) return 1;`).
- **Other shapes of this round:**
  - `dd_zone_anim_busy`: `DdCobjs *b = &dd_cobjs;` + `za = &b->za[p][z]` (base in a register, `+0x16908` added afterwards).
  - `dd_counter_tick`: `if (!(za->t >= za->dur))` (`c.nge.s; bc1fl`), not `za->t < za->dur`.
  - `func_08822C2C`: `(t + 32)[z] != kind` gives `bne v1,s3` (value loaded first); `t[z + 32] != kind` and
    `kind != t[z + 32]` give the two `bne s3,v1` (the order of the source does not change the order of the operands). `kind` is `int`
    (`(unsigned char)row[z]` on the load, `(unsigned char)kind == 7` in the test) and so is the parameter of `func_08822E30`.
  - `dd_board_cards` (283 -> 0): separate empty-list test (`o = head->next; if (o == head) continue; for (i = 0;
    o != head; ...)` gives the two tests `o == head`); `*(short *)&cur2 = *(short *)&t; ... cur2.idx` leaves the whole `DdLoc`
    in a register (`lh s0`; `andi 0xffff; sll 16; srl 22`); `DdLoc cur; DdLoc cur2;` at the function level
    (after `drawn`) and the `DdLoc t` in the blocks get the positions 160/156/152/148 right.
  - `dd_ev_47` (7 -> 0, identity of variables of round 31): `int n = *(int *)(eng + 0x480); DdChainLink *h =
    (DdChainLink *)(eng + 0x300); ... n--; h += n;` instead of the single expression (the result stays in the register of `n`).
- No shape (new measurements): `ui_scrollbar` (52: with `h += y; bottom = h - 6;` after `ui_track`, as the original does in `s0`,
  8 `$s` and 174 words remain, because `dl` inherits the register of `top` and `bottom` that of `gim`; the original gives
  `s8`/`s7` of their own to `top`/`bottom` and `dl` inherits that of `thumb`; 400 random shapes of order × shape × own variable
  for `dl` and 57 of variable × expression do not go below 52), `dd_info_stats` (4: the 5040 orders of the seven
  copies without `volatile` give at least 7; a copy in pairs of `int` gives 10), `lps_glyph` (2: six orders of `switch` with
  range `'0' ... '9'`, `default` first, `if/else`, `goto`), `dd_disc_tex_hook` (2: separate `return 0`s give 10),
  `dd_chr_attach_mtx` (90: enum copy, second dead assignment, `id = b->bone` at the end and inline helpers of the 1st loop
  do not keep the `move a3,a2`; only a second live definition of `k` changes the code, and for the worse), `opt_draw` (229: 49
  combinations of type of `found` × `sel_row` and the enum flag do not separate the two `li 1`s).
- Scripts in `build/tmp/dA/`: `tv.py` (variants by substitution, without touching the source, 8 in parallel), `sbs.sh` (side-by-side diff
  with relative branches, accepts the file of a variant), `promote.py` (removes the `@asm`, the
  `#ifdef NON_MATCHING`/`#endif` and marks `matched`), `sb.py` (random search of shapes of `ui_scrollbar`),
  `t.sh`/`sig.sh` (compiles a draft `.c`; `x/a2.c` is the probe that found the enum).
## Round 32 (`eB`): retest of the libduel_eng skip (`effects_*`, `effect_*`, `act_*`), 8 of 9 matching

None of the eight came out by declaration order; in `duel_088A6F00` the 5040 orders of the 7 declarations give the SAME code.
- **`return A && B;` turns on the no-cleanup mode in a function that returns a value** (`duel_act_e3920`, 99 -> 0): the `case`
  was `return a[-1].zone >= 5 && a[-1].zone <= 10;` (no local). Sign in the asm: `bnez x,epilogue; move v0,zero` followed by
  `beqz at,epilogue; nop` and `li v0,1; b epilogue; nop`. With `z` in a local, or `if (z < 5) return 0; if (z > 10) return
  0; return 1;`, the mode does not turn on. It is a "natural" trigger for the skip entries with dead copies in a function that
  returns a value: look for a range test whose two branches go straight to the epilogue with the 0 already in `v0`.
- **Mask × cast decides whether the local is a variable or a temporary** (`duel_slot_e1390`, 12 -> 0): `sp = src & 0xFF`
  always left `sp` in the highest `$s` (432 variants of order, type and shape); `sp = (unsigned char)src; sz =
  (unsigned char)(src >> 8);` returns it to the order of the declarations. Symptom: a `$s` that no order moves and that is defined
  by `andi`/`ext` of a freshly loaded value.
- **Use the variable as a call argument before the loop** (`duel_08871674`, 9 -> 0): `p = a->player; if
  (duel_count_monsters(p) == 0) return 0; i = 0; p = a->player;` puts `p` below the induction pointer. Also matches
  `p = duel_count_monsters(a->player); if (p == 0) return 0;` (the result of the call in the same variable).
- **The argument is the field, not the constant of the `case`** (`duel_0887F8E4`, 132 -> 0): `duel_slot_has_effect(p, 11,
  a->id)` and `duel_grave_count_id(p, a->id)` inside `case 0x17D6:`/`case 0x1888:`. The sign is the value of the `switch`
  in an argument register (`a2`) throughout the dispatch and `move a1,a2` before the `jal`. Afterwards, `n = a->w[2] == 1
  ? 1 : 2;` gives the `bnel` to the next instruction with the `li` in the delay.
- **`default: return 1;` without `li`** (`duel_08865C10`, 51 -> 0): the original "with no return in the default" returned the `v0 = 1`
  of the last test of the `switch`; written as `return 1`, mwcc reuses the register (`b end; nop`) and starts
  loading the value of the `switch` before the `move s0,a0`. A `b end; nop` right after the chain of tests with `v0` equal
  to one of the tested constants is a `return K`, not an empty return.
- `DuelAct x = { 0 };` **in a block after the calls** (`duel_088995A0`, 13 -> 0): the rule of round 31 (cB) also
  holds in libduel_eng; the block puts the zeroing in the right place.
- `(unsigned char)p & 1` with `p` `unsigned int` gives the `andi 0xff` before the `& 1` (`duel_088862DC`, 4 -> 0), and
  `(DuelPlayer *)((unsigned int)&duel.players[...] + zone * sizeof(DuelSlot))` swaps the operands of the `addu` in
  relation to `ZSLOT`. An index used on both sides of a test is a local assigned before it (`duel_088BD4E0`).
- No shape: `duel_088A6F00` (115 -> 101; the card pointer written in full, without the local `c`, gets the temporaries of the
  hand and graveyard branches right; `k` stays in the highest `$s` instead of `$s0`).
- Scripts (in `build/tmp/eB/`): `var.py`/`pvar.py` (variants of a function in a COPY of the file, in series or in
  parallel: 5040 variants in 2.5 min), `rmap.py` (variable -> `$s` map by regex), `fdis.py`, `sbs.sh` (side-by-side).
## Round 32 (`eA`): `ai_*` of libduel_eng, store aliasing and variable identity

Four skip entries matching (`duel_08807C7C` 154, `duel_088441D0` 12, `duel_0882E0A8` 9, `duel_ai_0881E27C` 6) and
`ai_088070A8.c`, `ai_0882D398.c`, `ai_08844024.c` and `ai_cond.c` without `@asm`.

- **A store to a scalar global invalidates the pointer reads; a store to a struct member (or array element) does not**
  (`duel_08807C7C`). With `extern unsigned int g; g = p;` mwcc rereads `a->player`/`a->zone` (`lbu 2(a)`) in each `case`
  after the store; with `extern struct { unsigned int player; ... } g; g.player = p;` the byte read before the store stays in a
  register across the `switch`, as in the original. The draft imitated this with a local `w = ((unsigned char
  *)a)[2]` (the "idiom of round 24") and `pl = w & 1`, which gets the structure right and the color of all the temporaries wrong; with
  the global declared as the struct it is (`DuelAiView duel_w_08913CF4`) the natural source (`p = a->player ^ a->opp;`,
  `duel.players[a->player & 1].field[a->zone]`) gives 154 -> 7. Symptom in the asm: a byte/halfword of a bitfield loaded
  once, kept in an `$a`/`$v` after a `sw` to a global, and the `andi 1` of the index redone over the field already extracted
  (`andi a1,a2,1` ... `andi v1,a1,1`: the `& 1` over a bitfield is not folded, over `w & 1` written by hand it is).
  It holds for any skip entry with "rereads the field after writing a global" or with a local that keeps the byte
  of a bitfield: check whether the written global is a scalar in our `extern` and a struct member in the original
  (still scalars: `duel_w_08913CF4` in `ai_08804000.c`, `ai_08830E94.c`, `ai_08842C24.c`, `ai_cond6.c`, `ai_util.c`).
- **Loop counter = another variable of the function** (`duel_08807C7C`, 7 -> 0): `i` (only of this loop) stayed below
  the induction pointer; with `z` (the counter of another `case`) as the counter, the counter rises one `$s`. It is the reverse of
  the "one counter per loop" of round 30: test both directions.
- **Chain of copies of a call result** (`duel_0882E0A8`): `card = field_get_card(p, zz); id = card; if
  (card == 0) return 0; ... { int want = id; for (...) if (ids[k] == want) ... }` swaps `s0`/`s1` between the zone and the
  card. Only `t = f(); id = t;` or only the block copy do not suffice (7 and 9 words); the order of the declarations does not matter.
- **Hoisted invariant in a swapped register = write the loop already rotated** (`duel_088441D0`): `z = g; if (z < 10) {
  q = 1 - p; do { ... } while ((z = ++g) < 10); }` with `q` declared before `z`. With `for` and `1 - p` in full (or
  `q = 1 - p` inside the loop) the hoisted temporary always stays below `z`; with `q = 1 - p;` before the `for` the color
  matches but the computation comes out before the test.
- **No-cleanup mode with `return K` and `K` already in `v0` by a constant** (`duel_ai_0881E27C`): `if (lp <= atk) return
  1; if (atk > 1000) return 1;` inside `if (z >= 0)`, with the `li v0,1` of `1 - player` still alive: the two `return 1`s
  are empty and the first becomes `bnezl; b end; lw ra`. `lp <= atk` (and not `atk >= lp`) gives `slt at`.
- `duel_ai_sum_088239EC`: the `default` is a real `return 1`. Without it mwcc takes the `v0` out of the constants of the dispatch (step
  in `a0`, constants in `v1/a2/a1`); with it the dispatch matches and the `b epilogue` comes out without a `li` (the 1 of the
  `case 1` test is already in `v0`). The no-cleanup mode stays off: `default` before each `case` and `return;` with no
  value do not turn it on, and the original has no conditional branch to the epilogue.
- Tools (in `build/tmp/eA/`): `var.py SRC FUNC VARIANTES.py` compiles in parallel the variants generated by a
  Python function over the text of the function (`METRIC=lcs` replaces the positional count with the aligned distance, `NAME=`
  chooses the variant shown), `lcs.py SRC FUNC --show N` gives the aligned distance with the relocated operands
  masked (the right measure when the code is shifted: 818 words were 204 instructions), `dis.sh FUNC [CTX]`
  shows the original and the compiled side by side only at the words that `mwcc_check` reports, `promote.py SRC FUNC` promotes.
- No shape: `duel_0883D798` (1: `sll v1,s0,31`; 500 shapes of the event word, of the index and of the counter),
  `duel_0880C15C` (20: order `(1 - p) * 220` / `tz * 44`; 250 shapes of the index, line pointer, locals),
  `duel_0883449C` (20: scheduling; 120 trees of the `|`, `p & 1` in a variable, shapes of `f` and of `z`),
  `duel_0883F3A0` (79: `p` in `s0` in the original; 240 declaration orders with separate assignment, `b24`/`f` in full, `p`
  coming from another variable), `duel_08817598` (441: `id` in `s2` in the original and in `s0` here; copy of `id`
  and of `mask` through another variable), `duel_08846584` (264: own counter in each loop, `ap` in full),
  `duel_0883BB00` (25: stack slots), `duel_088451E8` (aligned distance 145: `me` on the stack from the start).
## Round 32 (`fA`): retest of the skip of libfield, libstory and libtutorial (9 of 19 matching)

Matched `fld_sprite_quad`, `pda_draw_mail_item`, `fbag_draw`, `fcal_draw_tabs`, `fbm_draw_marks`, `fld_chr_tex`
(libfield), `st_mail_view_list`, `st_chr_dn_find`, `st_fld_setup_items` (libstory). None was declaration order:

- **`case 0: case K: default:` keeps the test of K** (`st_fld_setup_items`, `fld_chr_tex`). Symptom: a `li v1,K;
  beql x,v1,body+4` whose target is the body of the `default` itself right below (the `beql` copies the 1st instruction). With
  `case K: default:` mwcc removes the test and leaves only the dead `li`; with equal bodies separated it merges them or folds the
  constants. With one more `case 0:` in the same group the test of K stays and the one of 0 disappears. It was the family "other builds
  of mwcc" of `st_fld_setup_items` and the "~100 orders of case" of `fld_chr_tex`.
- **`if/else` that was a `switch` with `default`** (`st_fld_setup_items`: cases 14, 26 and 27; `fbm_draw_marks`): when the
  conditional branch goes to the 1st body and the other path leaves by `b` (`beql x,K,A+4; b B+4`), the source is
  `switch (x) { case K: A; break; default: B; break; }`, even with A and B equal (case 27). An `if (n > 0 && n < 4)
  ... else ...` with `blezl; slti v0; bnezl; b; nop` is `switch (n) { case 1 ... 3: ...; break; default: ... }`.
  `fbag_draw`: `switch (b->state) { case 0: case 12: return list; }` and the idiom by `switch (YgSys_GetLang())
  { case 1: default: en; break; case 0: jp; break; }` (the dead `li v1,1`).
- **Uninitialized locals copied from the stack in the prologue** (`st_chr_dn_find`, `lw v0,92(sp); sw v0,60(sp)` and
  `lw s7,76(sp)` before any store): it is a **local struct** filled in only some paths (`struct { int
  level, ..., id; } c;` written in a `switch (mode)` of two cases). mwcc breaks the fields into registers and loads the initial
  value of each from the struct's slot; the order of the fields is the order of the stack offsets.
- **Output pointer that is an index** (`st_mail_view_list`): `st_mail_view[n].m.id = ...` with `n++` at the end, instead of
  `v = st_mail_view; ... v++`. The pointer becomes part of the strength reduction, created after the one of `st_mail_list[i]`, and
  keeps the lowest `$s`. Symptom: a write pointer and an offset `i * K` with `$s` swapped that no declaration order moves. The id passed to `st_text_at` needed its own variable (`text = st_mail_find(...)[9]`).
- **Compute in the variable itself** (round 31, again): `y0 = y + 0.5f * sh; y0 += 0.23f * sh;` (`fld_sprite_quad`:
  the order of creation of the float constants 0.23 / -0.5 / 0.5 comes out of there), `u = face / 9; face = face % 9;`
  (`pda_draw_mail_item`: `face` stays in the argument's register).
- **Twin already matching in the same module** (`fcal_draw_tabs` = `pda_draw_tabs` of `f_pdapage.c`): inline helper of the
  highlight, `unsigned char alpha` with `alpha -= (unsigned char)(...)`, `step <= (int)(i * 2 + 2u)`. The chained `move v0,sN`
  that looked like `opt_propagation off` came from this shape; the pragma was not needed.
- **Expression written in full instead of a local** (`fbm_draw_marks`): the offset `0.5f * (float)((n - 1) * size)`
  inside the call (mwcc hoists it); own counter in the counting loop, own `x` in the 2nd row, `p++, i++`.
- **Wrong size hides the end of the function**: `asm_try.sh` compares only the compiled size. `fbag_draw`
  ("28 bytes fewer"), `fcal_draw_tabs` and `st_chr_dn_find` had the draft shorter than the original; check the size
  against the `@asm`/next symbol before reading the word count.
- When promoting a function with a dense `switch`, the `@rodata` has to cover the tables (`s_story.c`: up to 0x0881C484).
- No shape (tested): `fld_bg_draw_sky` (18: in the natural order of the stores it gives 26; the original loads 136 and 272 together
  with the use and only 480 is hoisted; loop, inline helper, field copy, constant types, 17 pragmas), `st_chr_step_value`
  (10: ~3300 variants of identity/type/helper), `tut_script_preload_faces` (6: 1760 shapes of loop/condition,
  `done` enum gets worse), `tut_event_hook` (15: 36 shapes of the copy), `op_bgm` (4), `fld_chr_draw_sprite` (2: `case 0:
  case 2: default:` changes nothing), `fbm_icon`/`fld_digits` (2), `st_scr_find_es`/`st_pl_card_bit_set` (2).
- Scripts (`build/tmp/fA/`): `var.py` (variants of a function in parallel, without editing the source; ~50 per second),
  `vs.py` (the same with a STRUCTURE note, without registers), `vshow.py`/`vshape.py` (side-by-side / structural diff of
  a variant), `decl.py` (random orders of declaration), `prag.py` (sweep of pragmas), `mcheck.sh`
  (config + check of just the module, 2 s).
## Round 32 (`eC`): retest of the libduel_eng skip (rules and request files)

Nine old entries matching, one at 4 instructions. In none was the cause declaration order alone:

- **`static` callee in the same file** (`duel_msg_poll`, 642 -> 0, before "non-correctable: the original reads the `$v0` left over by `duel_msg_count` and does not load `$a1`"): with `duel_msg_count` `static`, mwcc knows which registers it does not touch and keeps alive, across the `jal`, the `size` in `v0` (without `$s`) and the `0` in `a1` (reused as the 2nd argument of the next call). Symptom: a value read from `v0`/`a1` after a call to a function of the SAME file, or a constant argument that "is missing". Before classifying it as a bug of the original, make the local callee `static`.
- **`static inline` helper with `return` in each `case`** (`duel_count_tributes`, 144 -> 0): the `ok` of each monster
  comes out of `trib_ok_()` with `return ok;` at the end of each `case`; that gives the unfilled `b; nop`s, the dead `xor` and the dead copy after the `blezl` (no-cleanup mode) all at once. With `break` and a single `return` nothing changes.
- **`T x = { 0 };` inside the block, with the other locals of the block initialized in the declaration** (`duel_088D1F1C`,
  8 -> 0): `if (id != 0) { unsigned int f = 2; int grave = ...; int opp = ...; struct DuelActX1 x = { 0 }; ...`.
  The hand-written byte loop swapped `a0/v0` and the load of `a->player`; `x = { 0 }` at the function scope zeroes at the
  start of the function (203 words): it has to be in the block.
- **Call result through its own temporary, one per call** (`duel_bonus_calc`, 36 -> 0): `t =
  YgSys_GetDuelResultLatestPtr(); r = (DuelResults *)t;` and `u = YgSys_GetDuelRecordPtr(); rec = (unsigned char *)u;` (`void *t,
  *u`). Without them `r` does not move and `rec` always stays one register below `k` (table of order → registers with
  `build/tmp/eC/regs.py`: 24 results for 120 orders = a tied pair). With both, the order `b, t, u, i, k, rec`
  matches. When the table shows two variables always adjacent, one of them needs another identity.
- **Reused counter** (`duel_req_end_turn`, 15 -> 0): the graveyard loop uses the `z` (int, with `(unsigned
  int)z <`) of the first pair of loops and only the one of zone F has its own counter; `t1/t2/t3` stop rotating. The reverse
  (`duel_find_effect_card`, 2 -> 0): the 2nd loop has its own pointer and bit (`t`, `c`) and only the counter `i` is shared,
  with `s, i, b` in the order of the `for`. Test the 2^n combinations {shared variable, own} per loop × order.
- **Only one of the fields in a local** (`duel_req_effect_set`, 4 -> 0): `unsigned int id = duel_req.id;` and
  `duel_effect_set((id & 0x8000) ? 1 : 0, duel_req.arg & 0xFF, duel_req.arg >> 8 & 0xFF, ...)`: the ternary delays the
  `sltu` to the delay slot and `arg` without a local swaps `v0/v1`.
- **Order of the assignments at the top with a field of `f` last** (`duel_088CC8EC`, 20 -> 0, only the prologue):
  `p` first, then `id`, `owner`, `uid`, `z`, `destroyed`, and `by_effect = (f & 0x80000) != 0` AFTER
  `special`. The earlier search did not move `by_effect` out of the group of the fields of `x`.
- **Global argument read before the `&&`** (`duel_08850F44`, step 4): `rt = duel_chain.res_target; if (z < 5 &&
  f(a, rt, &loc))` puts the `lui` before the `slti` and the load in the delay slot, and the `beqzl` + `li 14` goes to the 2nd test.
  Four instructions remain (`andi 0xff` of the player in the hand triggers; `build/tmp/eC/adiff.py` aligns functions of
  different size and lists only the stretches that differ).
- `lnot_()` (`static inline int lnot_(int x) { return !x; }`) reproduces the materialized booleans `sltu; xori;
  beqz` of `duel_088C6BC8` without the blocks `{ int u = !ban; if (u) ... }`, but it does not change the registers.
- No shape: `duel_req_mill` (9: the 2nd field read always stays in `s3` and `p` in `s5`, whatever the variable;
  5040 orders × types, masks/casts, card pointer, block for `c`), `duel_088C6BC8` (54: `grave` as a local leaves
  the class of `ban`/`p`/`c` and goes to that of `id`/`o`; as a parameter it stays below `p`), `duel_field_controller`
  (102: no order, scope, `zo` local with `ZOFF` or shape of the loop changes the block {base,cur,p} x {ef,src,q}),
  `duel_piles_swap` (126: `s = &t; u = s->uid` is folded, 106 with wrong size), `duel_req_swap_zones` (246, 7
  instructions fewer: the original uses `s8` for `(bz & 0xFF) << 8` and spills `bo`; a local `bh` does not reproduce it).
## Round 32 (`mA`): retest of the menus skip (libtitle, libshop, libdeck*, libselect_card, liblimitlist, libduel_mgr)

20 of the 29 entries matching; in none was the cause pure declaration order. Families, from the cheapest to test:

- **Variable of enum type is not folded nor converted into `slti/xori`** (`dk/dt_flight_undo`, `ds/sc_input_move`,
  in the skip since round 9): `DkSide side; if (src < 3) side = DK_SIDE_LEFT; else side = DK_SIDE_RIGHT;` keeps the
  `slti at; beqzl at; li v0,1; move v0,zero` of the original; with `int` every form (if/else, ternary, helper, `switch`, loop)
  becomes `slti/xori`. The same type holds a constant in a register: `TfdOne one = TFD_ONE; lim = one; if (one <= n)`
  (`tfd_regulation_select`, 64 -> 2: the `li a0,1` + `move a3,a0` + `slt at,s0,a0`). Test enum whenever the original
  stops doing an obvious simplification with 0/1 or a small constant.
- **Variable only at the use that needs it, expression in full at the others** (`dk_help_scrollbar`, 52 -> 0, twin of
  `ui_scrollbar`): `top = y + 6;` before the 1st call, BUT `scroll_track(list, x, y + 6, h - 12)` in full and `top`
  only in the thumb (`(float)top + pos * ((float)((y + h) - thumb - 6) - (float)top)`); `end` is not a variable:
  `(y + h) - 6` in full in the arrows and in the down arrow (the CSE creates the `s7` and the `h += y` of the original); `max`/`thumb`
  assigned in instructions, declarations `pos, thumb, max, top`. With `top` a variable at all uses the nine `$s`
  rotate, in any order of declaration. The path: a random search of structural mutations scored by the ALIGNED diff
  (`build/tmp/mA/sbr.py`), which showed "all the registers right except `top`" with `top` in full, and then
  variable × expression per use (`sb5.py`, 280 shapes).
- **Call result by an `unsigned` variable before the `int`** (`*_search_finish` x4, 8 -> 0):
  `unsigned int n; n = YgSys_wcslen(word); len = n;` with the declarations `i, n, k, len, v`. It is the "identity" of round 31
  with another type: `len` defined directly from the `jal` always stayed in the lowest `$s`.
- **Initializer in the declaration x assignment in an instruction** decides the order of the loads and the temporaries:
  `tpanel_init` (2 -> 0: `TTab *t = p->tab; TBox *b = &p->box;` at the top, before the writes through the parameter),
  `ll_move_list` (22 -> 0) and `ll_move_grid` (6 -> 0: everything in instructions, `changed = 0` right after `t`, `dx`/`dy`
  last). The old searches permuted only declarations OR only assignments; the one that solves it draws the three things
  together (order of declarations × initializer-or-instruction per variable × order of the instructions, respecting the
  dependencies): `build/tmp/mA/ds_rand.py MODULE FUNC "1st line of the body" N seed`, 1500-4000 samples, and then a
  local search around the best (`lg5.py`).
- **Redundant cast holds the load** (`shop_open_layout`, 2 -> 0): `(float)o->card_mid.x + 2.0f` and
  `(float)o->card_up.z + 2.0f` in the arguments (without the `volatile` locals of the draft) give the three loads before the
  sums and `z` before `x`.
- **Copy into a new variable after the use that kills the value** (`ll_draw_row`, 3 -> 0): `race(dl, x | yy, ...);
  xb = x;` (`unsigned int xb`) and the following calls with `(unsigned short)(xb + K)`: the `or a1,s0,s4` comes out before the `move`s
  because the masked `x` dies there.
- **Triggers of the no-cleanup mode in a function that returns a value, confirmed in three more**: `if (page < 0 || page >=
  4) return list;` in a single chain (`dmgr_res_summary_row`, 98 -> 0); `switch (u86c) { case 1: return 1; case 2:
  ...; break; }` with the `case` of the return BEFORE it in the source, sign `li v0,1; beql v1,v0,epilogue` (`tfd_lobby_handler`,
  171 -> 0). In a `void` function: tests in the order 1, 2 with the bodies in the same order = the `case` above leaves the `switch`
  to the code that comes after a `return` (`switch (r) { case 2: goto two; case 1: ...; break; } return; two:
  ...; return;`, `shop_shelf_input`, 161 -> 0); and a `b` to a block that is only another `b` (without chaining) calls for an
  explicit `return;` at the end of that branch.
- Arguments computed in a temporary and only converted afterwards (`addiu a0,a0,-1; seh a2,a0`) = assignments to the
  `short` variables that already exist before the call (`ix = b->ix - 1; ...; tframe_cursor(list, color, ix, iy, iw,
  ih)`, `tpanel_draw_split` 24 -> 8).
- **Tool**: `build/tmp/mA/ad.py` aligns original × compiled per instruction (difflib, masked numbers), so that one
  extra instruction does not count 200 words; it serves to order variants of DIFFERENT size. It
  ignores the target of the branches: the final word is always that of `asm_try.sh` (in `shop_shelf_input` 1 branch was left over).
- No shape: `shop_result_input` (2), `shop_item_key` (20) and `tfd_regulation_select` (2) are the same family: a branch to the FINAL block of an
  instruction (`move v0,zero` / `li v0,-2`) that the original does not copy into the delay (`b; nop`, `bne; nop`) and ours does;
  it is not the no-cleanup mode (no trigger turns it on: `default: return`, `return` per `case`, `||`, inline helper of the whole `switch`, enum in the return). `shop_draw_shelf` (`jal; nop` with the `move
  a0,s0` before: 16 block-boundary shapes), `sc_draw_counts` (the `lhu` of `d[i]` after the `sh r.x`: 10 pointer types,
  temporaries, shuffled head), `dmgr_jk_pick` (25: `v0` avoided after `lb peer[2]`), `tpt_sprite`
  / `dmgr_pt_sprite` (127: the original leaves `x` in `s8` and spills `p`, `y` and `&spr[i]`; here `x` and `y` even lose
  to the temporary, even with `p` volatile).

## Round 33 (`hB`): the 7 libduel_eng entries outside the `ai_*.c` (2 matching)

- **Two equal conversions are merged and folded; two of different shape are not** (`duel_08850F44`, 4 instructions -> 0):
  the original has `andi v0,s1,0xff` twice (before the `& 1` of the owner's index and before the `<< 31` of the event), with no common
  register. With `(unsigned char)ph` in both places mwcc merges them (CSE) and, as `ph = a->player` has a single
  definition, folds the mask; with `(unsigned char)(unsigned short)ph` in one and `(unsigned char)ph` in the other the trees
  differ, there is no CSE and both `andi 0xff` remain (each in its own temporary). The same double cast in BOTH
  places folds again. It holds for any "redundant" `andi 0xff/0xffff` repeated without `$s`: write the occurrences with
  different shapes. It did not help: a variable with two definitions (the CSE goes to a `$s`), an `unsigned char` copy,
  an inline helper with an `unsigned char` parameter (the same, one `$s`), `volatile` (spills to the stack).
- **"Only registers, no declaration order changes anything" = a web missing in a variable** (`duel_088A6F00`,
  101 -> 0): the names do not matter (swapping `k` for the parameter `b`, blocks, own counters: all the same); what
  matters is which value lives in which variable. Three steps, in this order:
  1. the globals 0x089149E8..0x08914A04, 0x089147E4/E8 and `duel_step` as FIELDS of `duel_chain` (`unk698`..`unk6ac`,
     `ids[]`, `uids_head`, `uids`, `card_step`, added in `duel.h` in place of the pad) drop the
     `volatile` of `CHAIN_F8` and get the order `sh`/`lw` right (101 -> 89). A cast overlay struct
     (`((struct X *)&duel_chain)->f`) does NOT work: mwcc joins the base and the code shrinks; they have to be real fields;
  2. an anonymous temporary that crosses a call (the `owner` bit of `CARD_UID(*f())`, which calls `f` twice)
     belonged to a variable: `y = CARD_UID(*duel_get_current_duel_pick_card_address()); duel_chain.unk69c = y;` moved ALL the `$s` into place
     (87 -> 13). Test each local of the function as the destination (`k`, `id`, `x`, `y`): only one works;
  3. a value in an argument register (`a0`) with the `lui` of the two globals advanced = the same variable receives the next
     global and goes as an argument: `y = duel_chain.unk698; if (duel_088A6B5C(p, y) == 0)` (7 -> 0); a vector index that
     comes out of a call into a local (`k = duel_c_find_uid(...); &...zone_c[k]`) swaps `a1/v1` (13 -> 7).
  The order of the loads of global arguments (`a1` before `a2` or the reverse) is the TYPE: the argument that needs an
  implicit conversion (unsigned -> int of the prototype) is loaded first. Sweep int/unsigned of the globals
  (`duel_w_08919654` is unsigned) and, where the unified prototype gets in the way, read the global with the type of the parameter
  (`*(int *)&duel_w_0891964C`) instead of changing the prototype.
- `CARD_GetType(pl->field[zz].card.id & 0xFFFF)` gives `andi a0,a0,0xffff` in the delay slot when the id is already in
  `a0` from the previous test (`duel_field_controller`, 102 -> 101); `(unsigned short)` is folded.
- No shape (see the comment of each `NON_MATCHING`): `duel_req_mill` (9; `p` always in `$s5`: joint search of order ×
  initializer × types, 150 samples, the best is the current one; body or only the computation of `banish` in an inline; id
  in a temporary; second role for `n/id/uid/how/show` at 7 points), `duel_088C6BC8` (54), `duel_field_controller`
  (101), `duel_piles_swap` (126; the original reads `n_hand` of the 1st restore loop by the address of the previous store and
  the other two loops by `pl + 16/24`; explicit pointer shrinks the function) and `duel_req_swap_zones` (246; the
  original reuses the `$s` of `bz/az/bp` for `fa/fb/fl`, keeps `(bz & 0xFF) << 8` in `$s8` and spills `bo` and
  the offset of player B; variable `bh` and reusing `bz/az/bp` by hand do not change the spill).
- Scripts (in `build/tmp/hB/`): `fv.py` (variants applied only inside the function, with a variable -> `$s` map by
  regex: `RX = [(nome, regex)]` in the variants file), `ad.py` (aligned diff, with an optional variant), `sbs.sh`
  (side by side without the differences of `$s` alone), `mrand.py` (random search of the header of `duel_req_mill`).
## Round 33 (`kA`): `debug_menu_draw` and `debug_menu_update` (libduel_draw) written from scratch, matching

The last two functions without any C. Written from the asm and matching within the first hour; what decided it:

- **UTF-16 text = `static unsigned short s[] = { 'M', 'R', 'K', 0 };` arrays**: mwccpsp's `wchar_t` is 32 bits
  (`L"Ab"` comes out `41 00 00 00 62 00 00 00`), so the original did not use `L""`. The arrays come out in the `.data` in the order of
  definition (here before the template `int step[4]` of the function), which gives the original's order even when it is not
  the order of use ("Undo" before "FildMagic").
- **Macro × `static inline` by the moment the argument is read**: the highlight block repeated 6 times rereads
  `m->sel` AFTER the calls (`lw` right before `EhPckt_GuDrawSprite`) = macro (the inline evaluates the argument first and
  keeps it in `$s`). The send to `zone_cmd` is a `static inline` receiving `m`: its local ends up BELOW the
  function's locals on the stack, and the global `debug_target` is read by absolute address inside it, while the function
  has it in `$s1`.
- `DdPos arg = { side, zone, index, m->face, m->pos };` (initializer with values) gives the `sb zero` loop + `lhu/sh` RMW even with all the
  fields; a 10-bit field copied to an 8-bit one = `sll 16; ext 22,8`.
- `x >= K` gives `slti v0,x,K`; `x > K-1` gives `slti at,x,K` (both appear in the same function).
- `if (A) { ... return; } switch ...` makes each `b` of the first block jump to the `b` of the `return`; the original
  jumps straight to the epilogue: `if (A) { ... } else { switch ... }`.
- `(unsigned int)x << 6` in the argument prevents the strength reduction of the `x << 6` of the digits loop.
- `switch` with ranges (`case 0 ... 4:`, `case 5 ... 9: case 10:`) = tree `beql 10; slti 5; slti 10; bltz; slti 5`.

## Round 33 (`hA`): the 10 `ai_*.c` entries of libduel_eng (2 matching, 5 better)

`duel_08838A84` (28 -> 0) and `duel_0883BB00` (25 -> 0) match; `duel_0883449C` 20 -> 5, `duel_0883F3A0` 79 -> 23,
`duel_08817598` 441 -> 406, `duel_088451E8` aligned distance 145 -> 106. New mechanisms:

- **Derived value in its OWN variable, not in an existing one** (`duel_08838A84`, 28 -> 5): the `1 - p` of case 2
  was in `q` (which at the top keeps `duel_atk_tp`); with `unsigned int o` declared before `z` and `o = 1 - p;` the
  `1 - p` stays in `s0` and `o & 0xFF` in `s2` as in the original. It is the inverse of the "reuse the variable" of round 32:
  test both directions for each value (here 128 combinations of counter/flag/variable; only this one moves it).
- **Assignment inside the argument decides the order of the loads** (`duel_08838A84`, 5 -> 1): the original loads
  `duel_atk_zone` (2nd argument) before forming `pl = &duel + ofs`; `duel_088C4448(p, duel_atk_zone, CARD_UID((pl =
  &duel.players[p & 1])->field[duel_atk_zone].card));` and the next call with `pl->`. With `pl` initialized
  before the call, or without `pl`, the base comes out first.
- **Event word (`p << 31 & 0x80000000 | ...`) in instructions × in an expression**: the order of the operands of the final
  `or` and the scheduling change depending on whether the `|` is done in the expression of the call or in its own instruction.
  `e = m | (z << 16 & 0x1F0000); e |= id & 0xFFFF; f(e, ...)` gives `or a0,v1,v0` (`duel_08838A84`, 1 -> 0; the 13
  trees of the single expression give `or a0,v0,v1`). In `duel_0883449C` what fixes the branch with `(p != duel_ai_player)
  << 24` is a **`static inline` helper with `p` as `int`** (`duel_ai_ev_word(int p, int opp, int k, int z, unsigned
  id)`, 20 -> 5): the `p << 31` comes out before the load of `duel_ai_player` and goes to the delay slot of the `beqzl`. 240
  trees of the `|` with `p << 31` in a local change nothing (the local is propagated).
- **Stack slots of two spilled locals swapped = shape of the DEFINITIONS, then the order** (`duel_0883BB00`):
  no declaration order moved it with `ocard = c ? A : B;` and `oon = 0; if (X && Y) oon = 1;`. With `ocard` by
  `if/else` and `oon = X && Y;` (same generated code) `oon` goes to the right slot, and only then does the order of the declarations
  have an effect: `both` declared before the card pointers closes it (25 -> 14 -> 0).
- **`int` × `unsigned int` of a local that only receives the return of a call** (`duel_0883F3A0`, 79 -> 23): `v`
  (`(int)v >= 0` in the source) as `int` puts `p` in `s0` and `ofs` in `s1`. Cheap sweep: `build/tmp/hA/vtype.py`
  swaps the sign of each local, one at a time.
- A local with an initializer declared LAST (`mask = duel_0884E4A0(a)` in `duel_08817598`): goes to `s0`.
- No effect in these entries: the globals 0x08919600..0x08919658 and `duel_ai_player` as fields of `Duel` (tested with
  real fields in `duel.h`, in the 7 functions that use them: same code, not committed); enum in the counter of the
  loop 0x143E of `duel_0883D798` (creates the entry test); in `duel_ai_sum_088239EC`, as a trigger of the no-cleanup
  mode: inline helper with `return` per `case` for the `ok`, `return 1` after the `switch`, `default` first,
  `break`/`goto` to a common `return 1`, case 9 wrapped in `if (f() == 0) { ... } return 0;`, a `switch` with a
  single `case` for 0x14D5, each `case` with `break` and a common `return 0`.
- `duel_088451E8`: the original spills `me` (3 uses) from the start and keeps in `$s` the pointer `&duel.players[me]` of
  case 200; the 219 does the opposite. Explicit `pl`/`ofs`, `p & 1` in full and types of `me` do not invert the choice.
- Scripts (in `build/tmp/hA/`): `hrand.py` (variants for the `var.py` of `eA`: order of declarations × initializer
  or instruction × sign swap, vectors kept in place; `METRIC=lcs` for shifted functions), `vtype.py`,
  `fld.py` (defines the internal globals of `Duel` as fields only around a function), `t.sh`.
## Round 33 (`iA`): second pass on the skip of libduel_draw/libduel_mgr (6 functions matching)

Matched `dd_fx32_s3_update` (12), `dd_orbs_update` (16), `dmgr_pt_sprite` (127), `dmgr_jk_pick` (25) and, with it,
`dmgr_jk_reveal` (already at 0 and waiting for its neighbor); `dd_fx_shatter_update` went from 639 to 41. In none was the cause
declaration order; the mechanisms, from the most general to the most specific:

- **Variable that does not exist in the original (the expression is repeated and the temporary belongs to the CSE)**. Sign: stack positions
  or `$f`/`$s` swapped that no declaration order moves. A named local is created in declaration order;
  the CSE temporary is created when mwcc finds the SECOND occurrence, in the order in which the redundancies appear.
  - `dd_fx_shatter_update`: without `alpha`/`tint`; `EhPckt_GuAmbient(list, (unsigned)(255.0f * fade) << 24 | 0xFFFFFF)`
    written in the 3 calls and the expression of the tint in the 2 (macros `DD_SHATTER_ALPHA`/`DD_SHATTER_TINT`). The tint gets the
    slot 116 and the alpha the 112 (the 2nd occurrence of the tint comes before the 2nd of the alpha), below the induction pointer of the 1st
    drawing loop (120). With locals, the alpha (declared earlier) stayed in 120.
  - `dd_orbs_update`: without the variable `one`; the literal `1.0f` in the three uses (`k = 1.0f + k * 3.0f`, `k = 1.0f`,
    `(1.0f - dist)`). mwcc keeps the CONSTANT in a saved `$f` (two `mtc1 v0,$f20`, one in each branch of the `if`) and it is
    colored after the locals. Sign: a float constant in a `$f20+` loaded more than once.
- **The inverse: intermediate value in its own variable**. `dd_fx32_s3_update`: `fj = j; z0 = (fj + -1.0f) * 700.0f *
  0.2f; ... tv + fj * 0.25f` (and not `j` converted twice nor the `z` of the second loop). The hoisting order of the
  loop's constants (`700` before `-1`) and the `$f17-$f19` of the next loop come out of these two identities; no
  shape of the expression changes the order (22 tested). Found by a short search: for each role of the loop (conversion of the
  counter, result, term) try {expression, new variable, each existing float variable}.
- **One counter per loop, also for loops that do not nest**. `dd_orbs_update`: the three `for (i...)` loops in a row were `i`, `i2`, `i3`
  (the spilled counter of each has its own slot: 92 and 88 in the original; with a single `i` the slots of the counter and of the
  induction pointer come out swapped). `dd_fx_shatter_update`: `i3/j3/k3` in BOTH drawing loops (the 2nd pass reuses those of the 1st:
  with its own `k` in the 2nd, `k` and `list` swap `$s`) and `i6/i7/i8` in the spark loops (counter in `$s3`, pointer in `$s2`).
  Only the counters of the assembly of the shards are `i/j/k`.
  With that `fx` goes back to `$s7` and `step` to `$s0` (the counter of the 1st pass takes `$s8`).
- **`(arr + K)[i]` instead of `arr[K + i]`** (`(sh->tri + 2)[k]`): the original has an induction variable for the
  element (`addiu t1,s3,120` with `s3` walking by 60 each time); `tri[2 + k]` generates base + `k * 60` without induction and one more
  register alive in the loop (which spilled the line pointer).
- **Block of the local up to its last use**: `DdShatterTint c` lives in a block that goes to the end of the 2nd pass (the tint is
  recomputed there); declared at the function level it sits 24 bytes higher on the stack.
- **Parameter modified in place** (`dmgr_pt_sprite`, 127 -> 0; holds for the twin `tpt_sprite`): `x += w; y += 9;
  u = (i - 0xE) * 0xC + 0x79; ... EhPckt_GuDrawSprite(list, x, y, 0, u, 0xC0, 0, 0);` instead of `v = x + w` and `(short)(y +
  9)` in the argument. With the two new definitions `x` and `y` gain cost and mwcc spills `p` (2 uses) and not `x`:
  that is the "x in s8, p on the stack" of the old reason. Sign: `lh v1,62(sp); move s2,v1` (the spilled parameter reread
  into a `$s` that has just become free) = the parameter has a second definition further on.
- **One more hidden `static`** (`dmgr_jk_pick`, 25 -> 0): "the original avoids `v0` after the `lb` of `peer[2]`"
  was `dmgr_jk_cards_hover`, called right after the loop, being `static` (like `dmgr_jk_cards_move`). Before
  looking for a shape in a function that "avoids a register", mark as `static` each function of the same file that
  it calls, one at a time (`tv.py` with two substitutions: prototype and definition). The two jump tables went into the
  file's `@rodata`.
- No shape (new measurements):
  - `dd_fx_shatter_update` (41, all in the loop that assembles the shards): in the outer loop the constant `0.4921875` stays in
    `a0` and `14.67` in `v1` (here `a1`/`a0`); in the inner one the original schedules `15.5 * j` and the sum of `-23.25` before
    the first stores, which swaps `$f1`/`$f2` between `u0 + du` and `-u0`. No effect: the 26 positions of the
    `cx` instruction, `cx` in two instructions, `(float)i`/`(float)j` in a variable, each local of the block as an expression (15
    isolated + 200 subsets), the 20 orders of the instructions of the outer loop.
  - `dd_burst2_update` (16): `n1 = -sa; sa = sa + y; flame[0].y = sa; ... flame[2].y = n1 + y` gets half of
    `sa` right (the original negates before adding and adds `y` only at the use), but with `flame[1].u = 0.2f` in the natural place the
    scheduling of the constants goes up to 23; 240 random shapes of `ca`/`sa` × position do not get below 14.
  - `dd_zone_rebuild` (24): the load of `dd_pile_zones[k]` before the unlink (7 positions), inside the store
    (`o->home.zone = zone = ...`) and unlink/add_tail/set in inline helpers do not reproduce the order `prev, next, zone`.
  - `dd_info_stats` (4), `lps_glyph` (2), `dd_disc_tex_hook` (2), `dd_chr_attach_mtx` (90): local temporaries for the
    copies (8 shapes), 23 flow shapes with and without inline helper, 17 shapes of separate/nested `return 0`s,
    copy of `id` in 10 types (`unsigned`, `long`, `short`, `volatile`, `register`, `const`): nothing changes the result
    for the better. Each function of the same file that they call was tested as `static` (`build/tmp/iA/st.py`:
    `dd_burst_kind`, `dd_disc_material`, `dd_chr_bone_mtx`, `dd_chr_cb_pos`, `opt_tex`, `opt_text_left`, `opt_row`):
    no effect.
  - `opt_draw` (229): not resumed beyond the reading (twin of `tcfg_draw`, with the agent jA).
- Scripts in `build/tmp/iA/`: `tv.py`/`sbs.sh` (those of dA pointed at this worktree; `sbm.sh` for libduel_mgr),
  `sh.py` (splits `dd_fx_shatter_update` into stretches by loop and swaps names per stretch), `shr.py` (random search of
  own counter × order of declaration), `fm.py` (map of characteristics of a variant: register of a
  constant, position of an instruction), `shmap.sh` (stack slots used), `st.py` (each callee of the same file
  as `static`), `orbr.py`, `b2.py`/`b2r.py`, `pt.py`.
## Round 33 (`jA`): a block gives the copy of the `likely` to only one branch; parameter enum; 16-bit operation in the variable itself

8 of the 20 entries of libtitle/libshop/libfield/libstory matching (`tframe`, `ttab_draw`, `tpt_sprite`,
`tfd_regulation_select`, `shop_result_input`, `shop_item_key`, `fld_chr_draw_sprite`, `op_bgm`) and `tcfg_draw` 229 -> 5.

- **A block only hands the copy of its 1st instruction to ONE branch** (the conversion `bne X; nop` -> `bnel X+4; <copy>`).
  It was the family "`bne; nop` / `b; nop` against `bnel; move v0,zero`" (given as "another compiler mode" in
  rounds 23-32). Sign: two branches to the SAME one-instruction block, one with the copy in the delay slot (target +4) and the
  other with `nop` (target at the block). When our build copies in both, the draft has TWO blocks where the original
  has one: remove the duplicated `return 0;` / `v = K;` and make both paths arrive at the same one.
  - `tfd_regulation_select`: the inner `return 0;` does not exist (the `if` falls into the final `return 0`).
  - `shop_result_input`: `break;` in `case 0` instead of `return 0;`.
  - `shop_item_key`: `switch (key) { case 12: ...; break; default: goto none; }` with `none:` in the `default` of the
    lower `switch` (a single `v = -2`; the `beql; b` is the `switch` of one `case`).
  - `fld_chr_draw_sprite`: `case 0: case 2: case 3: default: frame = 0; break;` (one body; with `case 0:` the tests
    of 3 and 2 stay, 3 takes the copy and 2 branches to the body right below).
  - `op_bgm`: the value passes through a local (`a = script.a; if (a == 0) a = -2; id = a;`): a single write, reached by
    both paths (`bnezl; sw` + `li; sw; b; nop`).
  It did not explain `st_scr_find_es` / `st_pl_card_bit_set` (entry branch to the loop head without a copy).
- **`enum` parameter** (`tframe`, 169 -> 0): `move a1,t2` before the `switch`, `move v1,s6` repeated in the multiplication
  of the index and `move a0,s6; slt` in the comparisons = enum conversion at each use. With `TFrameKind kind` mwcc
  does not reuse `kind * 22` in the index `title_sprites2[i]` (the induction pointer stays on the stack, as in the original).
- **`x += field` in the `short` variable itself** instead of `px = x + field` (`ttab_draw`, 33 -> 0): the 16-bit sum
  uses the operands without `seh` and only normalizes the result. `v = s.v; v += (short)(cap << 5);` likewise. In an `int`
  context the same value asks for a block `int` local (`tcfg_draw`: `int tu = spr[..].u; int bx = gx + 4; x = bx + tu;`).
- `tw = s.tw; th = s.th;` in locals when the original keeps the raw field in a `$v/$a` and uses it twice (`seh a1,v1`
  + `move a3,v1`); loop variable that is an induction of mwcc (`dv = pass << 5`, not a hand-written `uv += 32`).
- `found` of 1 byte (`unsigned char`) zeroed BEFORE the following read: two hoisted `li 1`s in different registers and the
  `move sN,zero` in the delay slot of the `jal` (`tcfg_draw`).
- Order of the assignments in a `case` changes the temporary (`mode = 0;` before `du = style * 14;`: the expression comes out in
  `a1` because `v1` is already busy).
- `tpt_sprite` = shape of `dmgr_pt_sprite` (iA): `x += w; y += 9;` on the parameters themselves.
- Scripts in `build/tmp/jA/`: `t.py` (words + aligned diff of a variant), `asm.py`, `perm.py` (declaration order),
  `promote.py` (removes `@asm`/`#ifdef`, marks the symbol, config + check of the module).
## Round 33 (`gA`): second pass on the BOOT skip (8 of 14 matching)

- **Translation-unit state with no neighboring function that explains it: a `static` function discarded by the linker**
  (`YgSys_swprintf`, 276 -> 0). The symptom was the one of round 31 (`cB`): the original never uses `a2`/`a3` as temporaries
  (`t0`/`t1`/`t2` in their place). Pasting `double dummy_(double x, double y) { return x * y; }` before the function takes 293
  -> 186 aligned words, and `pad` declared before `sign` closes the rest. What sets the state, measured with test functions:
  any function EARLIER in the file that generates a runtime call of `double` (`__muldf3`, `__adddf3`,
  `_dpflt`/comparison) or a 64-bit multiplication (`(long long)a * b`, `(unsigned long long)a * b`, including only the high
  half). They do not set it: `__extendsfdf2`/`__truncdfsf2`/`__fixdfsi`/`__floatsidf` alone, sum/shift/
  comparison of `long long`, division, float, varargs, calls with 8+ arguments, prototypes, `double` globals,
  an unused `static inline` (it is not compiled), `f *= 10.0` (mwcc narrows it to `mul.s`). No function of the binary
  between 0x0881A000 and 0x08870000 near `YgSys_swprintf` calls these helpers, so the function that set the state is not
  in the module: the original linker (dead-strip) removed it. Reproduction without touching the tools, under `__MWERKS__`:
  `static double wfmt_tu_state(double x, double y) __attribute__((section(".init")));` + the definition. A `static`
  with no use IS emitted by mwcc (its own `.text` section, 8 bytes) and would shift the module; in `.init` (the attribute only
  accepts section names that the compiler knows, and has to come in a separate declaration, after the parameters) it
  is left out by the `/DISCARD/ *(*)` of the linker script, because the script only places `.text .text.* .data .rodata .bss` of each
  object. `asm_try.sh`/`check_file.py` do not see the extra function: only `make check` shows whether it shifts something.
  Worth retesting in the skip every entry whose reason is "temporaries one register higher" / "`a2`/`a3` in place of
  `t0`" with the dummy pasted before (`build/tmp/gA/tu3.py` runs a battery of 33 dummies per function and lists only those that
  change the aligned count; in the other 13 BOOT entries none changes anything).
- **Call result in a temporary of the SAME narrow type** (`lYgFont_GetNextStringNoTaboo`, 25 -> 0): `c` (`unsigned
  short`) defined directly from `lYgFont_GetNextChar(...)` always stayed in the lowest `$s`; `ch = lYgFont_GetNextChar(...); c =
  ch;` with `unsigned short ch` returns it to the order of the declarations (with `ch` `int`/`unsigned int`, or passing through
  `slot`, nothing changes: 25-26). After that the joint search (order of the declarations × initializer or instruction
  × order of the instructions, `build/tmp/gA/f2.py`) finds the order in 150 samples. It is the "identity" of rounds 31/32 with
  the new condition that the temporary has the type of the destination.
- **Field address with integer arithmetic changes the order of the arguments** (`YgSys_CardDetail_Draw_WithPosition`, 3 -> 0):
  `(CardStats *)((int)v + 0xD8)` in place of `&v->shown_cmp` makes mwcc compute this argument BEFORE the `move`s of the
  others (it stops being a "simple address", which mwcc emits last and puts in the delay slot of the `jal`). The forms with
  `char *`, `&(&v->shown)[1]`, `&v[0].shown_cmp`, `volatile` and the local variable do not change it. Under `__MWERKS__`; the port
  keeps `&v->shown_cmp`.
- **Joint search of SHAPE × order of the instructions** (`EhPckt_GuEnable`, 2 -> 0, 40 manual shapes before): drawing at the
  same time the shape of each value (one expression / two instructions / own temporary / `--`) and the order of the
  instructions respecting the dependencies (`build/tmp/gA/d1.py`), 2 of 500 samples match: `sx` read before `sy`,
  `right = sx + c->scissor_w; x = right - 1;` (own temporary for the edge) and `y` in a single expression. When promoting,
  the `@rodata` of `dl.c` had to grow to cover the jump table of 22 entries (0x0887539C).
- **Nested `if` in place of `switch` fixes the `jal` delay of the `default` branch** (`YgSys_SysMsg_Init`, 10 -> 8
  aligned): `if (type != 2) { if (type != 1) A else B } else C` gives the `move a1` in the delay of the `jal` of `A` (with the
  `switch`, the argument comes from the dispatch block and mwcc leaves a `nop`). What remains is the 2 of the test in `a3` together
  with that of the 4th argument (`type - 2 != 0` / `type ^ 2` separate them, but change the instruction of the test).
- No effect on `lEfScrSys_RecursiveDispatcher`/`lEhGim_PrintChunk` (no-cleanup mode): the triggers of round 32 (`return A && B` in a helper, void helper with
  `||`/`else return`, `case 0: case K: default:`, `switch` with the `case` of the return first), all the ~190 boolean
  pragmas of the compiler (list taken from the strings of `mwccpsp.exe`, `build/tmp/gA/ps.py`), `-inline`/`-opt`
  on the command line, `static`/`inline`/K&R in the definition, and an earlier function (emitted or `static`) with the trigger
  (the mode does not leak between functions). Both are recursive; `inline` on the definition makes mwcc expand the recursion one
  level (0x21C bytes in `lEhGim_PrintChunk`), that is not it.
- **Operands of `addu`/`bne` swapped (the original puts the temporary first, mwcc the long-lived term)**: the temporary was a
  VARIABLE of the source. `Snd_StopAll` (1 -> 0): `if ((int)val < 0 || (id = cur->id & mask, id ==
  val))` with `unsigned int id` (assignment inside the condition, with a comma; `(id = ...) == val` and the assignment in an
  instruction before the `if` do not work). `YgAdh_Game_ActTrans128` (1 -> 0): `p = YgAdh_Game_GetRcvPtr(i) + 4; done = x->size * i;
  memcpy(x->dst + (done + ((chunk - 1) << 7)), p, 0x80);` reusing `done` and `p` (a new variable gains a
  `$s` and enlarges the frame; the assignment has to come AFTER the call that produces the source). They had been in the skip since
  rounds 9/10 as "operand order, no shape".
- `playMovie` (2 -> 0) with the mechanism of agent jA (a block gives the likely copy to ONE branch only): a single `out: return r;`
  reached by the three exits (`goto out` at the input exit and at the normal exit, `fail:` falling into it).
  In `lEfScrSys_RecursiveDispatcher` the same (a single label for the three `return 0`s and/or the two `return -1`s) gets worse: 20-31 aligned.

## Round 34 (lG): the BOOT SDK with Sony's GCC

Research: can the 292 SDK functions that do not match leave C through a real GCC? In part. Details of the pipeline in `docs/build.md`, "GCC track".

- The compiler is Sony's psp-gcc (GCC 3.3.x + allegrex). The 1.7.1 (`3.3.3+allegrex-2.2.2`), which is the one obtainable, with `-O2 -G0 -mext`, reproduces the functions that do not zero bitfields by mask; the game's is a later revision (mask → `ins rd,zero`, inline 64-bit shifts, unused `static const` discarded).
- Matching by real C (27 functions, 292 → 266 in the local objdiff): `strtol.c` (`_strtol_r`, `_strtoll_r`, `_strtoul_r`, `_strtoull_r`), `libgcc.c` (`__udivdi3`, `__umoddi3`), `fpbit_df.c` (`_fpadd_parts`, `__muldf3`, `__divdf3`, `__floatsidf`), libm (`__kernel_cosf`, `__kernel_rem_pio2f`, `atan2f`, `libm_sqrtf`), `libc_strcasecmp.c` (`stricmp`) and 12 of the 13 newlib drafts moved to `*_gcc.c` because they already matched with GCC (the 13th already counted as matching). Another 20 functions that matched as mwcc `asm` became real source (`__muldi3`, the wrappers of `strtol.c`, 13 of `fpbit_df.c`, `libm_fabsf`, `msl_sinf`).
- To probe a function: compile the public source (newlib 1.13.0, `fp-bit.c`/`libgcc2.c` of GCC 3.3.3) and compare with the ELF masking relocations. A size difference right away is usually a flag (`-fno-builtin`, `-fexceptions -fnon-call-exceptions`, `FINE_GRAINED_LIBRARIES`) or a translation unit (an already seen function), not a version.
- Ready to convert, already measured with the newlib source (0 words): `memchr`, `strcat`, `strcpy`, `strchr`, `memcmp`, `strstr`, `strrchr` (today mwcc `asm`) and the whole `mprec.c` except `__hi0bits` and `__d2b` (includes `_mprec_log10`, today `@asm`); it is missing to bring `mprec.h` and Sony's `struct _reent`.
- `func_0880E270` (4 `nop` of padding after `mlock.o`) started to appear as its own function: before it was inside the `@asm` range of `__malloc_unlock`.

## Round 34 (`lA`): the 13 libduel_eng skip entries (1 matching, 1 better) and a model of the `$s` allocator

`duel_0883D798` (1 -> 0) matches; `duel_0883F3A0` 23 -> 17. New mechanisms:

- **Assignment inside the expression separates two uses of the same value** (`duel_0883D798`): the original does `sll v1,s0,31`
  (bit 31 straight from the counter) and `andi v1,s0,1` for the player's index. With `(i & 1) << 31` mwcc reuses the
  `andi` (CSE); with a pure `i << 31` the evaluation order of the `|` inverts (26 words). `((unsigned int)(q = i) << 31 &
  0x80000000) | ...` with the index still `i & 1` keeps the order and removes the CSE (`q` is a local with no other use; the copy is fused
  with `i`). Also `(q = i) & 1` in the index with `q << 31` in the event.
- **`a || b` in place of `x = a; if (!x) x = b;`** (`duel_0883F3A0`): same code (`sltu; bnez; sltu`), but `prot`
  and `b24` swap `$s` (the value is now born in a temporary, created after `b24`).
- **`volatile` read does not fold the field offset into the relocation** (`duel_0880C15C`): it fixes the order of the loads
  (20 -> 1), but comes out `lw 36(v1)` with the pure base instead of `lw 0(v1)` with `sym+0x24`. Where the original has the
  offset folded, `volatile` does not help.

### Allocator model (synthetic experiments in `build/tmp/lA/syn/`)

Test function: N locals `int x = gx;`, one call, then `f0(x)` for each one (`gen.py`, `k.py`, `s.py`).
Result (register per local, in declaration order a, b, c...):

    N=4: s3 s2 s1 s0        N=5: s1 s0 s4 s3 s2        N=6: s3 s2 s1 s0 s5 s4
    N=7: s5 s4 s3 s2 s1 s0 s6    N=8: s6..s0 s7    N=9: s6..s0 s7 s8

This is explained by a Chaitin with a **degree threshold of 7** (observed; degree = interferences with ALL the live
virtual registers, including the temporaries of `lui`/`andi` created while the variable is alive):

1. passes in index order (locals in DECLARATION order, then temporaries in creation order): whoever has degree < 7 is stacked and the neighbors lose a degree at once;
2. if no one fits, a spill candidate is chosen: the one with the LOWEST cost (fewest uses), tie = HIGHEST index
   (`s.py`: with 9 equal locals i and h come out; giving 4 uses to h, g comes out in its place);
3. unstacking gives the lowest free `$s`: the last stacked gets `s0`.

Consequences that already appeared as loose rules: a short-lived variable / few uses gets the highest `$s`;
whoever is defined last (interferes with fewer temporaries) rises; "the order of the declarations changes nothing" means that the variable is a candidate (step 2) or that the value lives in a temporary (index = order of the INSTRUCTIONS, not of the declarations). How to read a map: the high `$s` are the candidates in the order in which they were chosen; the low ones are the final pass in reverse index order.

What changes the index or the cost without changing the code:

- in `duel_req_mill` the locals with a single definition per load (`n`, `how`, `show`) follow the order of the INSTRUCTIONS
  (60 declaration orders do not move them, 80 assignment orders do), while `banish` (several definitions) and
  `p = (x & K) != 0` follow that of the declarations; in the harness of 4 locals the loads follow the declaration, so what decides there is the degree (whoever is loaded later crosses fewer temporaries), not the index;
- a value that comes from an **inline that returns `unsigned`** (`p = req_player()`) moves to after the locals of the function
  (in `duel_req_mill` it swaps `p`/`banish`); returning `int` changes nothing;
- number of MACHINE uses: uses that mwcc folds (`n + n - n`, `(void)n`, duplicated store) do not count. In `duel_req_mill`, `n` with 1 use becomes the first candidate (`s6`), with 2 it stays in the final pass, with 3 it rises to the
  place of the original; in `duel_088C6BC8` one use less of `grave` makes it a candidate.

Not closed: in `duel_req_mill`, `duel_088C6BC8` and `duel_field_controller` the original has **one more candidate** than the
build 219 with identical machine code (5 chosen against 4; in `duel_field_controller` the CSEs `ofs`/`z*20` are
chosen before the pass of `p`/`cur`/`base`). With the same code the graph should be the same; either there is a source
difference that disappears after the coloring, or it is a difference of compiler version (2.4.1.01 x 3.0.1 b219) in the threshold.
An targeted experiment is worth doing before new order searches on these three.

### Second leg (after the merge of `lB`/`lC`)

- **`duel_piles_swap` matches (126 -> 0): a field read by its byte address inside a loop.** The original keeps
  `&duel.players[q].n_hand` in a register (the one of the store before the loop) and rereads the limit through it on each turn; the 219,
  with `duel.players[q].n_hand`, recomputes the address as `base + 12` from the player's pointer that the loop already uses
  for `hand[i]` (one more instruction in the preheader). Writing the store AND the loop limit as
  `*(unsigned int *)((char *)&duel.players[0].n_hand + q * sizeof(DuelPlayer))` removes the field from the tree
  `players[q]` and the CSE keeps the address ready. Only that loop; the other two stay in the normal form. A local pointer
  `n = &...` does not work (it shrinks the function). Sign: an extra `addiu rX,base,K` in the preheader of a loop whose
  limit is a field written right before.
- **Local `struct { unsigned short w; }` stays in a register but reserves the stack slot** (`duel_req_swap_zones`):
  three of them give the 12 "unowned" bytes of the original's frame (96 bytes, `tmp` at sp+76). A frame larger than ours
  by a multiple of 4 with no stack access = aggregate locals of a single field. (A struct of two `unsigned char` goes to
  the stack with `sb`; bitfields likewise.) Aligned distance 118 -> 86; the CSE of the address of zone A remains.
- Question of the extra candidate (`duel_req_mill`, `duel_088C6BC8`, `duel_field_controller`): build 121 gives the SAME map as
  219 in the first two (with code of a different size from the original), so it is not the threshold of a neighboring version:
  it is source. It is not a `static` callee (no callee of the three is before them in the same unit; the only neighbor,
  `duel_088C4448`, calls `duel_cmd`), nor a parameter type in the prototypes (27 swaps int/unsigned/K&R in
  `duel_req_mill`: same map), nor a variable copy (`m = n` in 7 positions), nor the body in an inline with the request
  fields as parameters (64 signatures). Still open.
- No effect on `duel_0880C15C` and `duel_0883449C`: `const` on the object, separate object × field of the table, rows of
  a table, byte form of the mask and of the link (56 pairs).

Scripts (in `build/tmp/lA/`): `ad_all.sh` (aligned distance of all the variants of a file, in parallel), `show.py` (aligned diff of ONE variant of a variants file of `eC/v.py` or
`hB/fv.py`), `syn/` (synthetic harness), `m*.py` (`duel_req_mill`), `f*.py` (`duel_0883F3A0`), `g*.py`
(`duel_088C6BC8`), `c*.py` (`duel_0880C15C`), `v*.py` (`duel_0883D798`), `w*.py` (`duel_0883449C`).
## Round 34 (`lC`): dead copy at the loop head, `const` alias in the scheduler, `static` callee that keeps v0, files that are a single unit

Third pass on the 16 entries of BOOT, libfield, libstory and libtutorial: 8 matching (`st_scr_find_es`,
`st_pl_card_bit_set`, `fbm_icon`, `fld_digits`, `lYgFont_OpBufFlash`, `tut_event_hook`, `fld_bg_draw_sky`; `YgSys_swprintf` already
matched). None was declaration order. New mechanisms:

- **Copy `p = e` that becomes a move from a register to itself** (`st_scr_find_es`, `st_pl_card_bit_set`, 2 -> 0;
  they had been in "non-correctable: the target is the head of a loop" since round 7). Symptom: entry branch `bnez
  X; nop` to the head of a non-rotated loop (`while (1)`/`goto`), where mwcc 219 always gives `bnezl X+4` with the
  copy of the 1st instruction. In the original the loop variable is NOT the one that was tested before: `e = ST_CHR(i)->es; if (e ==
  0) return 0; for (p = e;; p += 5)` and `m = n;` after `if (n == 0 || n >= 51) return;`. The copy stays in the same
  register (mwcc only deletes it at the end), but it occupies the start of the block at the time of the conversion to likely, so the
  entry branch gets no copy at all. It holds for any "`bXX; nop` that our build makes likely" whose
  target starts where a variable could have been copied to another.
- **The scheduler uses aliasing: `const` on the global object changes the position of a store** (`fbm_icon`, 2 -> 0). With
  the table declared `const`, mwcc knows that the `sw` of the stack argument cannot change the `lw`s of `p->x`/`p->y`
  and emits it one instruction later; with the non-`const` table the `sw` has to come before the loads and rises. What counts is the
  `const` of the OBJECT'S DECLARATION (const pointer, cast, `volatile`, type of the fields: nothing changes). The original
  saw `fbm_icons` without `const` (the table is in `.rodata`, so it was defined `const` elsewhere).
  Reproduction: `extern FieldBmPt fbm_icons_rw[8];` under `__MWERKS__` + `fbm_icons_rw = 0x...; // type:data alias` in
  `symbols/` (in the port, `#define fbm_icons_rw fbm_icons`). Symptom to look for: 2 words, a `sw`/`sh` swapped in place with a neighboring
  `move`/`li`, a function that reads a global `const` table. Quick probe: compile the function in a loose file with the
  `extern` table with and without `const` (`build/tmp/lC/probe.py`).
- **Position of the `float` parameter in the callee's prototype** (`fld_digits`, 2 -> 0; same family "order of the `sw` of the
  stack argument"): `fld_digit(list, x, y, z, u, v, w, h, frame, float scale)`, not `(float scale, list, ...)`.
  The float goes in `$f12` in any position, but the order in which mwcc evaluates the arguments follows the prototype;
  any position from the 5th on matches, the last was kept (as in `fld_digits`). The other callers keep
  matching.
- **`static` callee of the same file keeps `v0` alive across the call** (`tut_event_hook`, 15 -> 0;
  `lYgFont_OpBufFlash`, 2 -> 0). mwcc treats `v0` as alive at the exit of every function (including `void`): in a stretch
  where one reaches the end without going through a call that spoils `v0`, it does not use `v0` for temporaries. A call
  to a `static` function already compiled in the file, which does not touch `v0`, does NOT count as a definition. Symptom: the original uses
  `v1/a0` (or `a0/a1`) where ours uses `v0/v1` in temporaries BEFORE a call to a function of the module itself
  that does not return a value; check with `raw_asm.sh` whether the body of the callee never writes `v0` and mark it `static`
  (`tut_ev_clear`; in `symbols/`, `type:func static, matched ...`). It is the same register knowledge that
  keeps `$t`/`$a` alive (rounds 8/32), now seen from the side of `v0`.
- **Four BOOT files were a single translation unit** (`font.c` + `font_text.c` + `font_flags.c` +
  `font_tags.c`, now only `src/BOOT/src/main/ygfont.c`, 0x08845AC0-0x0884A9B4). `lYgFont_OpBufFlash` (ex-`font_tags.c`) only matches
  with `lYgFont_SetOneCharaArray` (ex-`font.c`) `static` and defined before it in the same file; as the `.text` and
  `.data` ranges of the four are contiguous, the merge touches nothing else (72/72 functions, `make check` MATCH). The
  divergent local prototypes between the files had to be unified (`YgSys_islower(int)`; the slot passed to
  `lYgFont_SetOneCharaArray` with the cast `(unsigned int)c->c`, which reproduces the load of `c->c` before the other arguments).
  When a callee "from another file" has to be `static` for the caller to match, the files between the two are
  a single unit: test by concatenating them in a copy (`cat a.c b.c > build/tmp/x.c` + `mwcc_check.py`).
- **`fld_bg_draw_sky` (18 -> 0, second leg, with the `const` finding of `lB`)**: `field_bg_sky` declared
  `const` (only this function reads it), stores in the natural order (vertex by vertex: color, x, y, z) and `mid = c[1]` as
  an instruction before the 2nd row (not in the initializer). With the `const` table the loads of the colors can cross
  the stores of the vertices, the scheduler uses `mid`/`bot` to fill the load intervals and the `li`s of 136 and 272
  stay next to the use (before, they were pulled up and changed the coloring). The "order of the stores found by greedy search"
  (round 27) was the symptom, not the cause. When removing the `@asm`, the functions of `f_bgdraw.c` had to go back to
  address order (`fld_bg_draw_models/objs/shadow` were before `fld_bg_doors_update`).
- No shape (tested in this round): `YgSys_SysMsg_Init` (the 2 of the test stops being shared only if the 4th argument
  is not the literal 2; `flag != 1 ? type : 3` reaches 5 words with the right size, but loads `type`),
  `tut_script_preload_faces` (480 shapes of loop × type × increment: the `sltu` of `done` is created before the
  increment of `tut_pc`), `Snd_UnLoadPackDataAll` (144 identity shapes; `static` callee changes nothing),
  `ygBasicWindow_Draw` (the original colors the constants of the unrolling before `j`; 20 shapes of `j`/counters),
  `lYgFont_GetAndSetCharCodeInChache` (the merging of the files and `lYgFont_SearchCharCode` `static` do not change the f/font swap), `lEhGim_PrintChunk`
  (unreachable blocks before `case 0xFF`, inline helpers of the body and of the `switch`), `st_chr_step_value`,
  `lEfScrSys_RecursiveDispatcher`.
- Scripts in `build/tmp/lC/`: `var.py` (variants in parallel), `t.py` (substitutions -> words), `sbs.py`
  (side-by-side disassembly original | compiled, with substitutions), `probe.py` + `cc.sh` (loose function in a test file,
  list of instructions), `promote.py`.
## Round 34 (`lB`): empty block that holds the likely, `case A ... B`, pointer provenance and `const` in the scheduler

Third pass on the 12 entries of libduel_draw, libtitle, libshop and libselect_card: 8 matching (`lps_glyph`,

Third pass on the 12 entries of libduel_draw, libtitle, libshop and libselect_card: 8 matching (`lps_glyph`,
`dd_disc_tex_hook`, `tcfg_draw`, `opt_draw`, `shop_draw_shelf`, `sc_draw_counts`, `dd_zone_rebuild`,
`dd_burst2_update`; nothing more in `dd_info_stats`, `tpanel_draw_split`, `dd_chr_attach_mtx`, `dd_fx_shatter_update`).
None was declaration order. New mechanisms:

- **Copies that mwcc merges leave an empty block, and the branch to it does not become likely** (`lps_glyph`, 2 -> 0). The
  original had `beq; nop` where the 219 made `beql` + copy. The default values live in their own variables (`qu`,
  `qv`, defined in the `if` of the region) and the path that computes nothing copies them: `if (c != '?') { ...; u = uv[d][0];
  v = uv[d][1]; } else { u = qu; v = qv; }`. The copies disappear in the coloring (same register), but at the time of the
  conversion to likely the `else` block still has instructions, so the branch does not get the copy of the next block.
  It is the same cause as the "copy erased at the loop head" of `lC`, outside a loop. Sign: `bXX; nop` to a block
  also reached by fallthrough, in a function with default values assigned before.
- **Two `return 0`s in the original where the draft had one** (`dd_disc_tex_hook`, 2 -> 0; the inverse of the "one block only"
  of `jA`): two `bnezl` + `move v0,zero` straight to the epilogue and a third `move v0,zero; b; nop` = the first test has its own
  `return 0` (in an `else` at the end) and the other two share one: `else if (strcmp(...) == 0) {
  if (A || B) return 0; ...; return 1; } else return 0;`. The `b; nop` without filling is the block split by the
  conversion to likely (the 1st instruction went to the branch); counting how many branches take the copy tells how many blocks there are.
- **Range test written as a `switch` with `case A ... B:`** (`shop_draw_shelf`, 24 -> 0): `slti 2; bnez; slti 6;
  bnez` comes out the same with `if (x < 2 || x >= 6)`, but only `switch (x) { case 2 ... 5: break; default: f(); break; }`
  leaves the delay of the `jal` of the body empty (`move a0,s0; jal; nop`). Sign: `jal; nop` with the `move` of the argument
  right before, after two chained `slti` tests. (`pat.py` lists the occurrences of `move a0,sN; jal; nop` in a module with the function and its state: useful for finding examples that already match.)
- **Two conversions of different shapes for the same value in arguments** (`tcfg_draw`/`opt_draw`, 5 -> 0;
  extension of the finding of `hB`): `EhPckt_GuSpriteMode(list, (short)(long)rw, (short)(long)rh, (short)(rw << 16 >> 16),
  (short)(rh << 16 >> 16))` with `rw`/`rh` `short`. The four come out as expressions (in the order of the arguments, before the `move a0`), and only
  afterwards mwcc notices that the 3rd and the 4th repeat the 1st and the 2nd (`seh a1; seh a2; move a3,a1; move
  t0,a2`). With `rw, rh, rw, rh` the CSE creates the temporaries first and the `move`s come out as simple arguments (after
  `a0`). When promoting both, the templates of the local arrays start to come out of the function: the globals that named them
  (`tcfg_gims`..., `opt_gims_a`...) were removed and, in `dd_duel_options.c`, the following templates went
  after `opt_draw` (order of the `.data`).
- **mwcc knows where a pointer points: a `[3][2]` table × three separate arrays** (`sc_draw_counts`,
  21 -> 0; "volatile in 64 combinations" since round 23). With `d = sc_count_digits[k]` (rows of the SAME table) mwcc
  knows that `d[i]` cannot be `r.x` and hoists the load to before the `sh`; with `d = sc_count_digits_a / _b / _c`
  (three objects) it gives up, treats `d[i]` as a possible alias of the store and keeps `sh r.x` before the `lhu`, and the load
  of `sc.list[i].total` rises by itself (without `volatile`). Same memory layout. Found with a loose test file
  (`build/tmp/lB/t/al2.c` + `run.sh`: 8 ways of choosing the pointer, only the one with separate objects inverts).
  Sign: a load through a pointer that the original leaves AFTER a store and the 219 hoists; pointer chosen in a `switch`.
- **`const` on the global object** (`dd_zone_rebuild`, 24 -> 0; the same finding as `lC`, in the opposite direction): with
  `extern const int dd_pile_zones[5]` the load `zone = dd_pile_zones[k]` is scheduled before the stores of the
  unlink/add_tail (they cannot change it). In every entry "the original loads X before/after the stores", test
  `const` on the declaration of the object that is read before anything else.
- **Intermediate value in its own variable, in two steps** (`dd_burst2_update`, 16 -> 0): `nx = -ca; ny = -sa;`
  before the edges of vertex 0 and `nx = nx + x; ny = ny + y;` after it, with `flame[2].x = nx`. The draft reused `ca`/`sa` and advanced a store to imitate the scheduling; with the natural order of the 18 stores the
  search over (shape × position) of the two computations (`b2.py`, 2401 variants in 55 s) finds dozens of shapes that match,
  all with the own variable negated before and summed after. Small exhaustive searches are cheap: 700 to 3000
  compilations per minute with `vt.sweep`.
- No shape:
  - `dd_info_stats` (4): 720 orders without `volatile`, 46656 combinations of (position of the load × position of the store ×
    `volatile`) and 8192 of read type do not get below 4. The original has `L1 L4 L2 S1 L6 S4 L5 S6 L7 S2 S5 S7`; the 219 gives `LLL SSS LLL SSS` (scheduler: the oldest ready, 3-cycle load latency). Only `si[2]` and `si[6]`
    swapped.
  - `tpanel_draw_split` (8): `iy` always stays in `s0` and `i` in `s1` (the original the other way round); 3000 samples of
    (variable of the function or of the block, per block) × order, shapes of the loop, of the increment and identity of `i`/`iy`
    with other variables do not change it; block `i` goes to `s6`.
  - `dd_chr_attach_mtx` (90 for one instruction): only `k = (int)(short)id` keeps the copy (as a `seh`); 26 "no effect" copy
    shapes (`+ 0U`, enum, `long long`, an extra parameter), a second definition of the copy, the inline helper of the table part and
    `static` callees are all propagated.
  - `dd_fx_shatter_update` (41): `cx` in one or two instructions in every position of the block (3255 variants)
    stays at 41; the `add.s` of `cx` always comes out late, in the original 6 instructions after the `mul.s`.
- Scripts in `build/tmp/lB/`: `fb.py` (variants of the body of a function; `AD=1`/`AD=2` gives the aligned diff),
  `dump.py` (asm of a variant), `prom.py` (removes `@asm` and marks the symbol), `pat.py`, `t/` (loose tests).
### Round 34 (lG), second part: the whole newlib 1.12.0

- **Finding:** the SDK's newlib is **1.12.0** compiled with `__DYNAMIC_REENT__`. Compiling the whole `libc/` and `libm/` of 1.12.0 with the `cc1` of 1.7.1 (`-O2 -G0 -mext`) and searching each function in the `.text` of BOOT gives 197 identical functions; the wrong version (1.13.0) hid `fflush`, `__sfp`, `__sfvwrite`, `_fwalk`, `__swsetup`, `sscanf`, `snprintf`, `vfprintf`/`vfscanf`.
- **Converted:** 128 functions of BOOT now come out of C through the SDK's GCC (127 at 100% in objdiff; the other is the cold block `strtod_r_tail`). BOOT not matching: 292 → 258 (local objdiff count; includes two padding pieces that became `func_0880E270` and `func_0880BF2C`). New since the first part: `fflush`, `libc_std`, `libc_sfp`, `libc_cleanup`, `libc_fwalk`, `_sscanf_r`, `_wctomb_r`, `_mprec_log10`, `__errno`; the rest swapped mwcc `asm` for original source (stdio, stdlib, search, string, mprec, fp-bit float).
- **Mechanics:** `build/tmp/lG/mknl.py dir/base` (local copy) compiles the object, finds which functions match (masked relocations, coherent call names), infers `@rodata`/`@bss`, generates `src/BOOT/nl_<base>.c` and edits the mwcc file (`#ifndef __MWERKS__` in the port's C, `@gcc` ranges).
- **What is left in the libc** is almost only the `ins rd,zero` difference (list in `docs/build.md`, "GCC track"): functions at 1-5 words (`__sread`, `__sbprintf`, `__srefill`, `fread`, `ungetc`) and the large ones (`_malloc_r`, `_dtoa_r`, `_vfprintf_r`, `__svfscanf_r`, `_strtod_r`).

## Round 35 (`mA`): fourth pass on the 11 libduel_eng entries (3 matching, 1 better)

`duel_0880C15C` (20 -> 0), `duel_0883F3A0` (17 -> 0) and `duel_08817598` (406 -> 0) match; `duel_088451E8` 101 -> 86
aligned. In none was the cause declaration order. New mechanisms:

- **Local copy of a PARAMETER with a redundant cast, declared late** (`duel_08817598`, 406 -> 109): "a/id swapped,
  K&R and copies of the parameters with no effect" was `DuelAct *a = (DuelAct *)a_;` declared right before `mask`. Without the
  cast (`a = a_`) the copy is propagated and the node is still the parameter's (index 0); with the redundant cast the copy
  survives until the coloring and the variable of the body takes the index of the local DECLARATION (here the penultimate: `a`
  in `s1`, `id` in `s2`). It is the "redundant cast keeps the copy alive" of round 22 applied to parameters: in every
  entry "parameter X always in `$sN`, no order changes it", test the copy with a cast in each position of the list.
- **Copy that mwcc does not merge: reading the source by address** (`duel_08817598`, case 0x10D3): the original has
  `andi a1,a0,1; move s2,a1` (p stays in `a1`, the register of the argument of `TARGET(p, ...)`, and `q` in `s2`); with
  `q = p` the 219 merges the two into `s2`. `q = *(unsigned int *)&p;` keeps the `move` and leaves `p` in `a1`, with no
  access to the stack. Side effect that confirms the shape: `p` now has a reserved stack slot (address taken), and declaring it
  AFTER `DuelStats st` puts the slot below `st` (`st` at sp+36 as in the original; before, sp+32). Sign: 4 bytes of "unowned" frame below a stack local + a copy `move sX,aY` that the 219 merges.
- **Own counter for just ONE loop, signed** (`duel_08817598`, 36 -> 0): after the two items above, the rotations of `$s` remained in two cases. Identity search per case (for each role of the case: counter, accumulator,
  temporary, each existing local of the function + a new one): the 1st loop of case 0x1913 counts in `i` (the 2nd in `z`) and
  the loop of case 0x1889 in an `int k` of its own, declared before `m`. An `unsigned` counter reused (`t`)
  fixes the registers and swaps `slti` for `sltiu`: it is the sign that the counter is one variable too many.
- **`(int)` in an `unsigned` operand of `&` changes the evaluation order** (`duel_0880C15C`): `link & (int)st[1 -
  p][tz].mask` makes mwcc build the index of `st` first and leave the player's `andi/mult` for later (it was the
  effect of the `volatile` of round 34, but with the field's offset folded into the relocation). `-O2,p` shows the order
  before the scheduler: with the cast the load of the mask comes out right after its address; without it, it is postponed to
  after the load of `link`. Swapping the operands without a cast changes nothing; `(int)` on the other operand makes it worse.
- **Local that does not exist + shared counter, together** (`duel_0883F3A0`): the two field loops of case 3
  use the SAME counter `m` and the player's pointer is not a variable: `((DuelPlayer *)((char *)duel.players +
  ofs))->field[m]` written at each use (macro `PLO`). Each change alone makes it worse (single counter with `pl`: 72
  registers, `pl` always in the lowest `$s`, in any scope/position; without `pl` with two counters: 19). Reading the
  variable -> `$s` map of the variants showed that only `pl` was out of place: a local that takes the lowest `$s`
  in any order is a candidate to not exist.
- Small shapes in `duel_088451E8`: `lp <= f(id)` / `lp > n * 2` (the `slt` in `$at`), `f(p) <= 0` in place of
  `!(f(p) > 0)`, and `duel_w_0891964C` declared `unsigned int` (order of the loads of the arguments of
  `duel_088D1AC8`/`duel_088CC284`).
- No shape (new measurements):
  - `duel_0883449C` (5): the original adds `z` before the `li 4012; mult` and the 219 after, as in all the sister functions that
    match (`duel_summon_tributes`: 12 occurrences of the SAME sequence with the `addu` after the `mult`). The registers (`a0/v0`
    against `a1/a0`) show that the order already differs before the coloring. `-O2,p` gives the sum
    first; it is the `-O4` scheduler that advances the `mult`. No effect: 400 draws of type/cast of p, z and of the
    terms, 16 shapes of pointer arithmetic, `volatile` on the loads, `ofs`/`q` in a variable, sum in two
    instructions, inline helper, block boundaries with no code (`do/while (0)`, label, `switch (0)`), longer chains in `z`.
  - `duel_088451E8` (86 aligned): with one use fewer of `me` mwcc spills `me` at 60(sp) as the original does, but
    keeps spilling the base of case 200; 400 draws of a counter per loop × order do not spill `me`.
  - `duel_088C6BC8` (54), `duel_field_controller` (101), `duel_req_mill` (9): the copy with a redundant cast moves `p`
    (in `duel_088C6BC8`, `p` goes to any `$s` from 0 to 4 depending on the position), but `ban` remains a candidate in
    `s5` and the block `{p, cur, base}` stays above `{ef, src}`; in `duel_field_controller` a local `o = z *
    sizeof(DuelSlot)` with `ZOFF/ZOSLOT` (the folded forms of the original are these) is propagated in 184 orders; in
    `duel_req_mill` casts on the loads of `n`/`p` and reading `n` by address do not change the map.
  - `duel_req_swap_zones` (79 aligned): the natural form (`&duel.players[ap & 1].field[az]`) generates the same code
    as the draft with `ZOSLOT`; the original keeps the two products in `$s` and redoes only the sum after the 1st `memcpy`.
  - `duel_08846584`, `duel_ai_sum_088239EC`: read only.
- Scripts in `build/tmp/mA/`: `t.py` (variants file -> words, aligned distance and map by regex `RX`;
  `XF="-O2,p"` adds flags, useful for seeing the order before the scheduler), `q*.py` (`duel_08817598`), `f*.py`
  (`duel_0883F3A0`), `c*.py` (`duel_0880C15C`), `w*.py` (`duel_0883449C`), `h*.py` (`duel_088451E8`), `g*.py`
  (`duel_088C6BC8`), `fc*.py` (`duel_field_controller`), `m*.py` (`duel_req_mill`), `s1.py` (`duel_req_swap_zones`).
## Round 35 (`mB`): trigger with no code for the no-cleanup mode, a block that holds the scheduler, the loop's `y` in another loop's `int`

Fourth pass on the 12 entries outside libduel_eng: 4 matching (`lEhGim_PrintChunk`, `lEfScrSys_RecursiveDispatcher`, `tut_script_preload_faces`,
`tpanel_draw_split`). New mechanisms:

- **Trigger WITHOUT CODE for the no-cleanup mode in a function that returns a value** (`lEfScrSys_RecursiveDispatcher`, 17 dead words -> 0;
  `lEhGim_PrintChunk`, 1 -> 0; searched since round 30). The call, with the result unused, of a `static inline` whose
  body has an `if (...) return ...;` (`static inline int ok(T *p) { if (p == 0) return 0; return 1; }`; the
  `void` version with `if (p == 0) return;` also works; `return p != 0;` and the ternary do NOT) generates no instruction at all,
  but turns on the mode when it is the ONLY content of the target block of a conditional branch that already exists:
  - the body of an empty `case` (`case 6: gim_block_ok(b); break;` in `lEhGim_PrintChunk`: the "treatment by type" that came out
    in the compilation);
  - an `else` added to an `if (...) { return x; }` at the end of the body of a loop (`cmd = cmd->next; if (cmd ==
    0) { return size; } else { efs_cmd_ok(cmd); }` in `lEfScrSys_RecursiveDispatcher`: holds for the whole function, the 9 dead copies
    of the other `case`s appear).
  It does not turn it on: the loose call in the middle of a block with code, at the start of a `case` with a body, in a new `if` with
  only one arm (it disappears entirely), in a `default`. A new `if/else` with the call in both arms turns it on, but leaves the
  `beqz; nop` of the test. Cheap sweep: insert the call at each position and look at the COMPILED SIZE
  (`build/tmp/mB/gen_ef5.py`: an `else` on each `if` without `else`).
  `build/tmp/mB/dead.py MODULE [lo hi]` lists the functions of the ORIGINAL ELF with unreachable instructions (those in the mode) and `dead2.py` says which ones have a conditional branch to the epilogue (the known trigger). In BOOT only
  `lEfScrSys_RecursiveDispatcher`, `lEhGim_PrintChunk` and `YgSys_SetMovieFlag` did not have it; the last one (main.c, 22 dead blocks) is a candidate for the
  same trigger.
- **Without `@asm` in the file, the order of the functions goes back to that of the source**: with `@asm` the `fix_ld` places each function
  by the address in `symbols/`; when removing the last `@asm` of `efs.c` the `make check` broke because `lEfScrSys_CompareFuncID` and
  `lEfs_NullNode` were before `lEfScrSys_SearchFunction` (`check_file` gives 26/26). Check the order when promoting
  the last asm function of a file.
- **A `else return;` closes the block and the scheduler does not cross** (`tut_script_preload_faces`, 6 -> 0): the original
  does not raise the `sltu` of the loop test to the delay slot of the load of `tut_pc++` because the increment is at the end of the
  `then` of `if (cmd == 0x67 && a == 0x17) { ...; tut_pc++; } else return;` and the `while` test is in another block. With the two
  `if (...) return;` at the top and the increment in the body, everything is one block. Sign: an instruction without dependency that the 219 uses to fill the delay of a `lw` and the original leaves after the `sw`.
  `#pragma schedule off` (it is `schedule`, not `scheduling`) shows the order before the scheduler.
- **Short variable of a loop that was the `int` of another loop** (`tpanel_draw_split`, 8 -> 0): the y of the loop of
  `b->draw` is the `int x` of the loop of the tabs (`x = b->iy; ... (short)x ...; x = (short)(x + b->ih);`), not `iy`.
  Same code, `i`/y swap `$s`. Found by a joint search (identity of each role among the existing locals × order of the declarations × order of the assignments, `build/tmp/mB/gen_tpl.py`, 4 of 760 samples).
- No shape: `st_chr_step_value` (10; the order `k, level, t` fixes the position of the `lbu` and shifts the registers,
  `level, k, t` the reverse; `-`/struct/inline/redundant cast with no effect), `Snd_UnLoadPackDataAll` (12; the
  parameter is always the last in the queue: copy with cast, `*(int *)&free`, inline, loop with its own induction),
  `YgSys_SysMsg_Init` (1 instruction: with `flag != 1 ? (type & 2) : 3` everything matches except the `andi a3,s2,2` in place of the `li
  a3,2`; every form that folds to 2 goes back to sharing the 2 of the test), `dd_chr_attach_mtx` (redefining `id`,
  enum, `*(int *)&id` enlarges the frame), `dd_info_stats` (struct `DuelStats` in place of the vector: 7),
  `lYgFont_GetAndSetCharCodeInChache` (500 samples with redundant cast/copy of `img`/reused counter: 52),
  `ygBasicWindow_Draw` (700 samples of identity × order × shape of the loops: 67), `dd_fx_shatter_update` (only the battery of
  state of the unit: no effect). The battery of earlier functions (`tu.py`) changes none of the 6 of the gmodules.

### Round 35 (`mA`), second leg (after the merge of `mB`)

- **`duel_ai_sum_088239EC` matches (810 -> 0).** The trigger with no code of `mB` (`else { ok(a); }` in an `if` of an
  inner `case`; the sweep "an `else` on each `if`" turns on the mode in 2 of 15 positions, visible by the SIZE: 3392
  -> 3492 of 3500) served to see the rest: with the mode on the aligned distance drops from 174 to 152 and what remains are
  differences of shape and of LOGIC, each local. In the end the real trigger was another one, already known from round 32:
  `ok = a->atk_id == a->id && !((duel_h_08914A18 & 0x20) != 0);` (value of an assigned `&&`) in case 0x190A; with it the
  artificial `else` comes out and the function keeps matching. Corrections to the draft:
  `duel_h_08914A1A`/`duel_b_08914A1D` are `a->atk_id`/`a->count` (the original reads through the pointer, `lhu 6(s0)`), case
  0x190A compares `atk_id` with `a->id` and not with the constant, the ids passed to `duel_088C87A8`/`duel_088C77D4` are
  the fields (the value of the `switch` is already in `a2`), `(a->player ^ f()) ? 0x8000 : 0`, `switch` of one `case` for
  0x14D5, `v = (int)v > 0xFFFF ? 0xFFFF : v;`, `x > 0xFFFF ? 0xFFFF : x` (the `lui at,1; sltu at`) and `(unsigned
  char)((a != b) + 1) << 4 | 2`. Recipe for the others of the mode: turn on the mode with the artificial trigger first,
  fix the rest, and only then look for the natural trigger among the shapes that remain.
- `duel_08846584` (264 -> 253): the last loop counts in `i` and, with the declaration order written in the file, `k` and
  `pk` stay in `s5`/`s4`; `ap`/induction of `st` remain swapped and the attacker stretch has a permutation of
  `add`/`n`/`h`. 240 draws (counters × copies of `mode`/`view` with redundant cast × order) and 600 climbing steps
  (`build/tmp/mA/ehill.py`) do not get past 253.
- `duel_0883449C`: `#pragma schedule off` gives `lw, lw, addu, andi, li, mult`; the original (`lw, andi, lw, addu | li,
  mult`) is what would come out with a block end between the sum/`p & 1` and the product. The call of the inline with no code loose
  between the two instructions does not hold the block (12 shapes); there is no branch there to hang an `else` on.
- Second leg: `YgSys_SetMovieFlag` (main.c, 616 B with 22 dead blocks) matches on the first try with the same trigger in the
  empty `case 0x18c8` (`case 0x18c8: stat_save_ok(s); break;`); `YgSys_GetExp` (save.c, 14 -> 0) was already in the mode and
  only lacked `t -= s->day_progress; return t;` on the variable itself (the `subu` goes to the delay of the `b`). The sweep
  of `dead.py` over the other modules (except libduel_eng) finds no other function in `@asm` in the mode. `menu.c` and
  `msgbox.c` are not a unit with their neighbors for the purpose of these two: `wfmt.c + menu.c` and `net_ctl.c +
  msgbox.c` concatenated, the battery of earlier functions and the `static` callees (all defined AFTER the
  callers) leave `ygBasicWindow_Draw` at 67 and `YgSys_SysMsg_Init` at 36 by position.

## Round 36 (`oD`): CSE that the original did not do (spill and address recomputed)

Fifth pass on the skip: `duel_088451E8` (86 aligned -> 0) and `duel_req_swap_zones` (86 -> 0) match. Both were
"the original spills X / recomputes an address that the 219 keeps", and the cause was the same: a value that the 219 joins by CSE
between two distant uses and that in the original were DIFFERENT trees. The CSE stretches the life of the value, changes who
is spilled and shifts the whole map of `$s`.

- **Sign**: the original redoes `lui/addiu base; addu prod; addu ofs` (or an `me | 0x16`) further on, where the 219
  reuses a register or a reload from the stack; or the original spills a variable and the 219 spills an address.
  Read in the original WHICH parts of the address come from `$s` (the player's product, the offset of the zone) and which are
  recomputed: the recomputed part is the one that had another form in the source.
- **Base with another tree, same address**: `((DuelPlayer *)&duel)[me]` instead of `duel.players[me]` (the players are at the start of `Duel`). The product `me * 0xFAC` stays joined (it stays in the `$s`), the sum base + product does not.
  `duel_088451E8`: the `n_hand` of block 0x12C8; `duel_req_swap_zones`: `sa` after the 1st `memcpy`. `(int)me | 0x16`
  separates the expression of `me | 0x16` in case 200 (with that `me` starts to be spilled at 60(sp) as in the original).
  `[(int)me]` / `[(unsigned int)me]` also separate, but they redo the product (an extra `mult`).
- **Natural form in one place, macro in the other**: in `duel_req_swap_zones` the test uses `ZOSLOT(bp, bo)->card.id` and
  `sb = &duel.players[bp & 1].field[bz];` comes AFTER the test: the slot's pointer is not joined with that of the test (only the sum), and `addiu sb,soma,48` comes out in the delay of the `bnezl` as in the original. The fields of case 1 in the natural form
  (`duel.players[ap & 1].field[az].pos`) give the order product-before-offset that `ZOFF` had inverted.
- **Value computed right before the call that uses it first**: `fl = ...` between the 1st and the 2nd `duel_effects_move_src`
  (the original assembles it after the 1st call); with `fa/fb/fl` `unsigned int` the 12 "unowned" bytes of the frame (round
  34, `struct { unsigned short w; }`) are no longer needed: they were an effect of the CSE, not locals.
- Minor: the id of case 102 in an already declared `unsigned` (`uid`, `loc` or `e` work; `k`, declared later, does not),
  `(int)` in the bitfield passed as the 4th argument (`duel_088D1438(p, z, 0, (int)...card.id)`) puts the `move
  a2,zero` in the delay of the `jal`. When promoting `duel_088451E8` the `// @rodata` of the jump table was missing
  (0x08907F54-0x08907F70, inside a `data` blob): `make check` reports the whole `.text` from +0x184.
- No shape (tested in this round): `dd_info_stats` (struct pointer, copies in locals), `duel_0883449C`
  (body in an inline with p/z as parameters: the sum comes out before the `mult` only when z is evaluated before p; pragmas
  `schedule`/`opt_*`; base `((DuelPlayer *)&duel)`), `YgSys_SysMsg_Init` (the 2 of the test stays in `a3` with a block variable,
  if/else, `switch` in all the orders, casts), `st_chr_step_value` (192 orders × types × assignment, without
  `level`/without `t`, pointer of the save, pairs in a struct), `Snd_UnLoadPackDataAll` (copy of `free` with a cast in 3
  positions, counter = `which`, unit dummies), `duel_req_mill` (785 copies with/without a cast of each local at each
  position and each `case`: mwcc propagates copies of locals, only those of parameters remain), `duel_field_controller` (copy
  of p/z with a cast: p goes from s5 to s3/s4, never s2), `dd_fx_shatter_update` (cx before the stores gets worse: 41 -> 64),
  `duel_08846584` (the 253 differences are all register renaming; callee `duel_08846498` `static` in the
  same unit changes nothing). Scripts in `build/tmp/oD/` (`t.py` = `mA_r35/t.py` with the directory changed,
  `v_*.py` variant files, `dump.sh` disassembly of a function compiled with extra flags).

## Round 37 (`pA`): eight `@asm` hidden in libduel_draw (7 matching) and `tools/asm_status.py`

The 7 functions of `dd_cursor_model.c` and `dd_cursor_move` were `// @asm` with C under `NON_MATCHING`, but `symbols/`
said `matched`, so no round had seen them. `python3 tools/asm_status.py [módulo]` (sanity: `--test`) lists a
function `matched` inside a `// @asm` and an `asm` function that no `// @asm` covers; it exits with 1 if it finds anything. It also found
`strtod_r_tail` (BOOT, cold block of `strtod_r` in the GCC file), now `asm`.

They match `dd_cursor_update`, `dd_cursor_first_target`, `dd_cursor_nearest_slot`, `dd_cursor_nearest_hand`,
`dd_cursor_draw_icons`, `dd_cursor_next_target` and `dd_cursor_move`; `dd_cursor_draw_arrow` 162 -> 28. What solved it:

- **Globals that were templates of a local initializer** (`dd_cursor_zone_order`, `dd_cursor_icons_up/down`,
  `dd_cursor_rot0`): with the function in C mwcc generates the template in the same place in the `.data`; the global disappears from the C. The template inherits the alignment of the TYPE, not of the local's attribute: `float rot[4] __attribute__((aligned(16))) =
  {...}` comes out aligned to 4 and shifts the `.data`; `DdVec4A rot = {...}` (aligned struct) comes out aligned to 16.
- **Frame 16 bytes larger / block vector at the top**: matrices `float m[16] __attribute__((aligned(16)))` (and
  `pos`/`rot` of 4 floats). With them the block's vector `= { 0 }` stays above the matrices as in the original.
- **Screen position by local struct** (`DdVec4A scr; scr.x = 480.0f * res[12] / res[15]; scr.y = ...; scr.x +=
  2122.0f; scr.y += 2044.0f; ...`): mwcc breaks the struct into registers and gets the mul/div/add order of the
  original right, which the macro in a single expression does not give.
- **`l = cur; l.zone = 0xB;`** gives the `lhu/and/or/sh` of the field `player` read from the register that keeps `cur`;
  `l.player = cur.player` gives `lbu/sb` reread from the stack.
- `DdLoc t = { player, zone, idx };` (initializer with values) gives the zeroing loop + `lhu/sh` per field;
  `c->cur.idx += step;` and not `c->cur.idx = c->cur.idx + (unsigned short)step;` (order of the operands);
  `switch` with `default: return;` as the first label gives the dead `b; nop` before the body; `DdZone zone` keeps the
  entry test of the zones loop (round 32); `if (n <= 0) {A} else {B; return;}` with the tests inverted
  (`if (zone != 0xD)`, `if (cur.player != 0)`) when the original puts the short case first.
- Logic bug fixed in `dd_cursor_update`: `!((char *)card)[0x8D] >> 5 & 1` is `(!x >> 5) & 1`, always 0;
  the original tests bit 5 (`((signed char *)card)[0x8D] << 26 >> 31`).

`dd_cursor_draw_arrow` (28 words): `list`/`raised` stay in `s4/s5` and `dx`/`dy` in `s0/s1`; in the original it is the
reverse (`dx`/`dy` are the candidates of the allocator). Declaration order (5000 orders), order of the assignments,
`if/else` and ternaries do not swap them. Scripts in `build/tmp/pA/` (`t.py` variants, `rs.py` order search with
`FIX=1` to keep the lines with an initializer, `ad.py` aligned diff, `apply.py` promotes and fixes `symbols/`).


## Round 39 (`rB`): `tools/permute.py`, random permuter of expressions

`tools/permute.py` (stdlib only, `--selftest`) applies to the `NON_MATCHING` draft of ONE function rewrites that
preserve the semantics and that `perm_decls`/`perm_stmts` do not do: swapping operands (`+ * & | ^ == !=`, `<`
turned into `>`), `a += b` <-> `a = a + b`, `x * 2^k` <-> `x << k` / `x + x`, `!x` <-> `x == 0`, `if (x)` <->
`if (x != 0)`, temporary for a subexpression (`{ __typeof__(e) t = e; ... }`) and the reverse (substituting a single-use
local), redundant cast of a scalar local/parameter to its own type, `a[i]` <-> `*(a + i)`, `p->f` <->
`(*p).f`, `for` <-> `while`, `while` -> `if/do-while`, splitting/joining a declaration and its initializer, swapping
neighboring declarations, late copy of a parameter with a cast (round 35), `if (a && b)` -> nested `if`, inverted
`if/else`, forms of `x++`. It compiles the whole file (mwcc ~0.1 s) and scores by differing words like `mwcc_check`
(the alignment padding after the function does not count). It keeps a set of the 32 best (ties enter, to walk the plateau)
and writes `score_N.c` (the function's text) and `log.txt`; `--start score_N.c` continues from a variant.
~100 thousand candidates in 25 min with `-j 4`. Flow: run it; reduce the variant to the changes that matter (apply one
difference at a time and keep only those that do not make it worse); clean up (`((int) k)` -> `(int)k`, `__typeof__` -> the type); continue
with `perm_stmts`/order of the declarations, because a change of shape reopens searches that were already exhausted.

Results on the 14 mwcc entries of the skip (25 min each, plus 25 from the best in those that moved):
- `dd_cursor_draw_arrow` **matches** (28 -> 5 by the permuter -> 0): `switch ((int)k)` and `dd_zone_count(loc.player,
  (int)k)` with `k` already `int` (redundant cast at the use: mwcc stops propagating the value and the web of `k` changes), plus
  the declarations `uv, dx, dy, du` together (5 -> 2) and `dx = 0; dy = -0xB; du = 0;` in that order (`perm_stmts`, 2 -> 0).
- `dd_chr_attach_mtx` 90 -> 20: `((DdChrBone *)e)->id == id` in the loop (redundant cast on the loop pointer) gives the right
  size and gets almost the whole body right; the `move a3,a2` before the `jal` remains.
- Minor gains not applied (positional only): `lYgFont_GetAndSetCharCodeInChache` 55 -> 52 (`for` loop as `while`),
  `duel_field_controller` 101 -> 100, `YgSys_SysMsg_Init` 36 -> 35 (inverted if/else).
- No effect (~90-130 thousand candidates each): `dd_info_stats` (4), `duel_0883449C` (5), `duel_req_mill` (9),
  `st_chr_step_value` (10), `Snd_UnLoadPackDataAll` (12), `dd_fx_shatter_update` (41), `duel_088C6BC8` (54),
  `ygBasicWindow_Draw` (67), `duel_08846584` (253; only ~28 thousand candidates, larger file).
- Lesson: the redundant cast to the type itself at a USE (not only the parameter copy of round 35) is what moved the most;
  in the two functions that moved, it was the first change found (dozens of candidates).

## Round 41 (`tB`): `tools/permute.py` on the SDK's GCC

`permute.py` now scores functions of the GCC track: given the `_gcc.c` (`permute.py src/BOOT/vfpu_mem_gcc.c
sceVfpuMemset`), the function is the LAST definition of it in the included `.c` (the `#else` branch of the GCC; a `_gcc.c` without an
`#include` is edited itself), compiled by `tools/psp_gcc.sh`; the score applies the relocations whose target has a known
address (`symbols/us/BOOT.txt`, `D_XXXXXXXX`, the section itself) and masks the others. New mutations (also valid for mwcc):
swapping two neighboring independent commands (locals/memory/calls checked), `if/else` of an assignment <-> ternary, order of two
`case` groups that end in `break`/`return`, `(int)` on the `switch` operand or on an `int/short/char` comparison operand. The redundant
cast is not applied to `asm` operands (it would become a cast lvalue). Each candidate costs 0.2-0.6 s (cc1 + peephole), ~3-20 thousand candidates in 25 min with `-j 3`.

Results (25 min, `-j 3`):
- `sceVfpuMemset` **matches** (3 -> 0 in 38 candidates): late copies `unsigned int len = n;` and `void *p = dst;`
  (after `__builtin_allegrex_ins`) as operands of the asm: the copy of `dst` to `v0` goes back to before the `ins`.
  Same family as the late copy of a parameter of round 35.
- `libc_quorem`: it had no GCC branch. With newlib's `quorem` (Storeinc with two `unsigned short`, which by the aliasing rule leaves `*bxe` in a register, and `carry` also in the second loop) it goes from 123 to 103 words, 78 by the permuter; only register allocation remains (`t4/t5` against `t5/t6`). The port's draft did not have the `carry`
  of the second loop: a logic error fixed in `libc_stdlib.c`.
- No effect: `sceFpuNormalizePhase` (6: the original computes in `$f3` and does `mov.s $f0,$f3` in the slot of the `jr`), `sinf` (9, only
  `$f0`/`$f2`), `sceVfpuInit` (18; only 68 candidates, almost all asm), `sceVfpuMemcpy` (36, names of the regrename),
  `sceVfpuQuaternionToRotXYZ` (33), `wave_thread` (46: the copy `move s2,s0` of `off` is missing, the rest is displacement),
  `vag_decode_block` 37 -> 32 (not applied: positional only). They look like differences of the compiler revision (allocation), not of the source shape.

## Round 42 (`uE`): order of the assignments inside the `case`s and the copy of the argument's value

- **Counter and parameter `$s` swapped by ORDER OF ASSIGNMENT in the `case`s** (`Snd_UnLoadPackDataAll`, 12 -> 0;
  found by `permute.py`): `free` and `i` swapped `s0/s1` with any order of declarations or copy of `free`. What matches is declaring `i` before `n` **and** assigning `i = 0;` before `n = ...;` in each `case` (as in the `case`
  that loads the two). Only one of the two changes gives 15 words. In functions where the variables receive a value in several branches, test the order of the assignments in each branch together with the order of the declarations.
- **Test constant shared with the argument** (`YgSys_SysMsg_Init`, 36 -> 2): with `lYgSys_SysMsg_CreateSelWindow(..., flag
  != 1 ? 2 : 3)` in the argument, or `init = 2; if (flag == 1) init = 3;`, mwcc loads the 2 of `type != 2` directly into
  `a3` and does not repeat the `li a3,2`. `init = flag != 1 ? 2 : 3;` in a separate command with the test written `type - 2 != 0`
  reproduces the rest (the `li v0,2; beql` of the test is left over, which becomes `addiu; beqzl`).
## Round 42 (`uF`): hidden mwccpsp pragmas, the `move a3,a2` copy and the `li` held by a WAR

Eight mwcc entries of the skip (`dd_info_stats`, `duel_0883449C`, `duel_req_mill`, `dd_chr_attach_mtx`,
`dd_fx_shatter_update`, `duel_088C6BC8`, `duel_field_controller`, `duel_08846584`): none matched. What is new:

- **All the optimization pragmas of the executable** (`strings mwccpsp.exe`: ~70 undocumented `opt_*`, such as
  `opt_scalarizeliveranges`, `opt_repositioncode`, `opt_defineargorder`, `opt_marknonregtemps`, `opt_serializeassignments`,
  plus `peephole`, `schedule`, `tailcall`, `conditional_move`, `no_branch_likely`, `global_optimizer`), `on` and `off`
  before the function: none lowers `dd_info_stats`, `duel_0883449C`, `duel_req_mill`, `dd_chr_attach_mtx` or
  `dd_fx_shatter_update`. Several crash the compiler (internal error). `#pragma dumpir`/`opt_alwaysdumpopts` generate nothing in the
  release build (the strings "After register coloring" etc. belong to a disabled dump). Script:
  `build/tmp/uF/prag.sh MODULE SRC FUNC "LINHA DO CABEÇALHO"`.
- **`dd_chr_attach_mtx`**: the `move a3,a2` of the original is the FIRST instruction of the block after `if (id < 0x24) {
  ...; return; }`, carried to the delay of the `beqz` (the branch goes to target+4). The 1st loop uses `a2` (the parameter) and
  everything else uses `a3`: they are two webs of the same value, the second being born at the start of the `else`. Without the
  redundant cast of the loop (90 words) the difference is ONLY that copy and the name of the register after it. Neither the copy
  comes out: local `k = id` (with/without cast, in 10 positions), types of the parameter (enum, long, K&R, const, register),
  4th argument in the call, `dd_chr_bone_mtx` `static`, parts in an inline (4 cuts), shapes of the loop comparison
  (`e->id - id == 0` changes the loop, not the copy), `no_branch_likely`.
- **`duel_0883449C`**: the `li v0,4012` after the `addu` in the original is not a scheduler choice: the load of
  `duel_w_08919654` is in `v0`, and the `li v0` cannot rise before the `addu` that reads it (WAR). It is coloring: in
  the original the loads of `z` do not interfere with the constant. With `z` computed BEFORE `p` (order of the instructions) the
  219 already puts the `addu` before the `li` (18 words: `p`/`z` swap `$s` and the loads follow the source order); `z` in full
  (without a variable), the shapes of the address and `duel_w_*` as fields of `Duel` do not change it.
- `dd_info_stats` with the 11-field struct (`DuelStats`) in place of `si[11]`: ~140 of the 5040 orders of the seven
  copies, none below 7. The original's coloring (`si1 v0, si4 v1, si2 a0, si6 v0`) is exactly that of "lowest free
  register" in the order `L1 L4 L2 S1 L6 S4 L5 S6 L7 S2 S5 S7`, but the 219 colors by simplification stack, not in program order.
- `tools/permute.py` with the mutations of round 41 (swapping neighboring commands, ternary, order of `case` groups,
  `(int)` on operands): `duel_08846584` 10424 candidates (253), `duel_0883449C` 34274 (5), `dd_info_stats` 30456 (4): nothing.

## Round 43 (`vE`): the five smallest leftovers of mwcc

> 2026-12-21: `lYgFont_GetAndSetCharCodeInChache` matches (`i` reused as the insertion point, `dst` built in steps, `font`
> assigned after the declarations), and with it every project function of the BOOT in US and JP.
>
> `ygBasicWindow_Draw` matches too, by the same route: one variable for both inner loops, the insertion point in
> its own local and the items through a local pointer.
>
> `YgSys_SysMsg_Init` matches. The source is two nested `switch` with `default:` on top of `case 0:`, read off the
> unoptimized copy of the function in `yugipsp_dbg.prx` (the JP debug-tool executable; its tools and notes are on the `jp-dbg-tools` branch), where each `default` is an assert that falls
> into `case 0`. The notes on it below and in earlier rounds are history.

None of the five matched (`YgSys_SysMsg_Init` 2, `dd_info_stats` 4, `duel_0883449C` 5, `duel_req_mill` 9,
`st_chr_step_value` 10). What is recorded here so as not to repeat:

- **`YgSys_SysMsg_Init`: the 2 of the test is reused by ANY definition of `init` dominated by the test.** With
  `type != 2` the 219 puts the 2 in a register and uses it in the `flag != 1` branch of `init`: in `a3` with `init` int, in `v1`
  (followed by `andi a3,v1,0xff`) with `init` char/short. It holds for `if/else`, ternary, `init = 2; if (...) init = 3`,
  `goto` to a label, `switch` in all the orders (the `case` also generates the `li` before the coloring) and blocks
  before the test linked by `goto`. Does not change: the type of the 4th parameter of `lYgSys_SysMsg_CreateSelWindow` (int/char/short/
  unsigned, prototype and definition), the type of `init`, `type ^ 2` (= 2 words, the same as `type - 2 != 0`). The form
  `init = flag != 1 ? type : 3;` with `type != 2` gets the test right (5 words), but the φ goes to `s2` (the dead `type`)
  and `move a3,s2` comes out instead of `li a3,2`; the permuter starting from it (78739 candidates) does not get below 5.
- **`dd_info_stats`: volatile reads AND writes do not fix the order of the writes.** All the 5040 orders of the seven
  copies with {} and {2,5,7} volatile, and the 128 volatile subsets of the 6 best: minimum 4 (the current form). The loads
  in the order of the original (`L1 L4 L2 S1 L6 S4 L5 S6 ...`, through locals `a..e` and volatile reads) come out in the
  right order, but `v0/a0` rotate and the writes of `def`/`kind` swap even with `((volatile DdCardStats *)&st)->campo`:
  2048 combinations of loads × volatile writes, minimum 6.
- `duel_0883449C`: the 120 orders of declaration with `z` assigned before `p` all stay at 18 (the `addu` rises,
  `p`/`z` swap `$s`); `z` through an intermediate local (`z0`/`z1`) or through volatile reads: 5.
- `duel_req_mill`: shapes of `case 0` (`(duel_req_count = n) == 0`, rereading `duel_req_count`, `!n` with `break`) do not
  change the pair `p`/`n` (9).
- `st_chr_step_value`: volatile read of `level`/`step`, `level` without a local (32), pointer `s` to the save (18),
  array indices (`st_chr_save[i]`, 21), `i * 152`, `for`/`while`/pointer loop and the 108 orders of declaration ×
  assignment × type: minimum 10; permuter (47159 candidates): 10.
