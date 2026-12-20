# Port survey (phase 5)

> English translation of [original/port_survey.md](original/port_survey.md) (pt-BR). The Portuguese file is the reference; if they differ, it wins.

Done on 2026-11-11, after matching round 22 (86.1% of the code matching). It answers two questions:
how far the decomp's C is from compiling outside mwcc, and which firmware API `platform/` must cover.
The numbers are *observed* (gcc and `symbols/`), except where marked *inferred*.

The port lives in this repository (`platform/psp`, `platform/pc`). Rule: no port change may break
`make verify` (ALL MATCH). Whatever is port-only goes into `platform/`, into typedefs/macros in `include/`, or into
the `#ifdef NON_MATCHING`/`#else` branches, never into the path that mwcc compiles.

## 1. Host compilation (gcc)

Gate: `make host-check` compiles each `src/*/*.c` with `gcc -m32 -std=gnu89 -fsyntax-only -w -DNON_MATCHING` (32 bits,
as on the PSP; the `NON_MATCHING` drafts in place of the asm, which is the C the port uses).

**681 of 681 compile** since 2026-11-11 (it was 670). The declarations that existed only for matching were put under
`#ifdef __MWERKS__` (mwcc sees the same source, so matching does not change); the port uses the file's prototype.
(`duel_0884F30C` and `dd_slot_xform`, which kept K&R declarations on the host in step 1, have the definition's
prototype since step 2, section 1.1.) The 11 that failed:

| File | Cause |
|---|---|
| `BOOT/sys.c` | `asm { addi $v0, $ra, 0 }` of mwcc in `EhScript_SetNextScriptStatic` (a loose instruction of the original); the same function reads the machine code of `fn` to refuse thunks, which makes no sense on the PC |
| `BOOT/font_tags.c` (`lYgFont_IsThisRequireToBeTop`), `libduel_eng/duel_finish.c` (`YgSys_Recipe_GetLevel`), `libdeck_tutorial/dt_edraw.c` (`dt_draw_count`) | K&R declaration `f();` followed by a definition with a `char`/`short`/`float` parameter: gcc rejects it (argument promotion) |
| `libdeck/dk_lists.c` (`dk_list_find`), `libduel_draw/dd_event_cmd.c` (`func_08822838`), `libduel_eng/duel_draws.c` (`duel_0884F30C`), `libduel_eng/duel_reqs2.c` (`duel_cmd`), `libduel_eng/effect_live.c` (`duel_act_target`), `libtitle/t_panel.c` (`tframe_tab`), `libduel_draw/dd_field_events.c` (`dd_slot_xform`) | local prototype and definition in the same file with different types (`unsigned short` vs `int`, struct by value) |

`-fsyntax-only` looks at one file at a time. The bigger problem is **between files**: each `.c` declares the
prototypes it uses, and the declarations diverge. Classification (`tools/proto_conflicts.py` over all modules,
per called function; a name repeated in several gmodules counts once):

| Class | Functions | Effect on the PC |
|---|---|---|
| pointer/integer of the same size only | ~1006 | none in 32 bits; type cleanup |
| only the return type differs (`void` vs `int` etc.) | ~219 | garbage read from a `void` return; review |
| **different `float` position** (`f(float*, float*, float)` vs `f(float, float*, float*)`) | ~106 | **real bug on the PC**: in the PSP's EABI floats go in their own registers and the relative order to integers does not matter; on x86 it does. Part is SDK soft-float (`__adddf3` etc.), which the port replaces |
| **different argument count** | ~97 | **real bug on the PC**: wrappers in the original that pass registers through (K&R); `tools/argaudit.py --all` lists the 73 calls |
| K&R only + one signature | 15 | replace the `f();` with the signature |
| struct by value with different types | 5 | `dd_cobj_spawn`, `dd_slot_xform`, `duel_0884F30C`, `duel_088AFD5C`, `duel_088CC8EC` |

Warning: changing the order of `float` arguments in a call can change the order in which mwcc builds the
arguments (round 18) and break a function that already matches. For that reason the fix goes through the common
prototype in a header and is checked with `make verify`.

### 1.1 Prototypes across files (step 2, done on 2026-11-11)

Gate: `make host-lto` compiles each `src/*/*.c` with `gcc -m32 -std=gnu89 -O0 -flto -DNON_MATCHING` and links everything
together (`-r`) with `-Wlto-type-mismatch`, which compares each declaration with the definition, across files and
across modules (the gmodules call BOOT through `libehsys`, so BOOT's definition is the truth). `tools/lto_mismatch.py`
rereads the two declarations of each warning in the source and separates what breaks the i386 ABI even in 32 bits
(argument count, `float` out of position or against an integer, struct by value of another type, `float` return) from
the rest. gcc warns once per type variant, so fixing one variant can reveal another: repeat until zero.

| Class (`lto_mismatch.py`) | Before | After |
|---|---|---|
| argument count | 109 | 4 (entry points, below) |
| `float` position / `float` against integer | 25 | 0 |
| struct by value | 11 | 0 |
| `float` return | 0 | 0 |
| benign: `void` return against a value | 22 | 24 |
| benign: pointer/integer/sign/width | 303 | 305 |
| benign: variable (type of global) | 48 | 48 |
| **total warnings** | 518 | 381 |

The 4 severe ones that remain are entry points, which the port replaces: `main` (the `crt0` calls `main(argc, argv)`,
defined `void main(void)`), `_start` of libcharalist/libshop and `module_entry` of libfield against that of another
gmodule. Along with them, 7 symbols are defined in more than one module or file and need their own names when the
gmodules are linked into a single executable: `cl_entry`, `dmgr_slot`, `drec_entry`, `module_entry`, `_start`,
`res_get`, `Snd_PlayVOICE` (the first two are globals without `static` repeated inside the same module).

How it was fixed without changing what mwcc compiles (the object of each touched file checked identical before and after, and
`make verify` → ALL MATCH):
- **`float` position**: mwcc evaluates the arguments in text order, so rewriting the call changes the object. The local
  declaration in the wrong order goes under `#ifdef __MWERKS__`, and the `#else` gets the definition's with a `#define` that
  reorders (`#define dl_tex_offset(list, u, v) dl_tex_offset(u, v, list)`). The `chrNN_motion` functions now have the
  bone-callback signature `(void *, void *, void *, int, float)` of `dd_mon_bone`.
- **Extra arguments** (the callee does not read them): same shape, with a `#define` that discards the excess.
- **Missing arguments** (the caller reads whatever is in a0-a3): read in the original's asm what the register contains at the
  `jal` and pass it explicitly in the `#else` (or directly, when the object does not change). Cases: caller parameters still
  in a0/a1 (handlers `(DuelAct *, int)` of the `card_desc` effect table, which gained the `int b` they do not use;
  exports of `dd_api`, event handlers of `dd_event_dispatch`, `bgm_*` wrappers, `YgSys_SndSeekPack(g)`), `a2 = p` in
  `duel_088AE548`, `a2 = link / 10` in `duel_eff_fbcd4`, the owner just written in `duel_pick_monster_zone`, `cur`
  preserved by the leaf `duel_0884F930`, `p`/`z` of the targets `(a, p, z)` for `duel_tributable`, `i` passed on by
  `duel_field_act`.
- **Struct by value**: the events (`DuelMoveEv`, `DuelLpEv`, `DuelAtkEv`, `DuelActX`) go as the word the definition
  receives; `DdLoc`/`DdLoc2`/`short` as `DdPos` (the same 16 bits); `dd_event_dispatch` receives words on the host (all
  callers pass words).

Left with a chosen value (the original reads an uninitialized register; marked `port:` in the source):
`op_wait` (n when `CMD.b` is not 1-4; 0), `tfd_regulation_select` (`lim` when the duel type is neither 0 nor 2; 1).
C bugs found: `_svfprintf_r` (0x088116A4) was newlib's `_strtod_r` (renamed; the gdtoa body is still missing, the draft
converts nothing); the C of the port's `libc_sfvwrite` passed `(reent, fp)` to `nl_swsetup(fp)`.

`tools/argaudit.py --all` (calls by K&R prototype with a different argument count) now ignores the
`#ifdef __MWERKS__` branch and lists nothing beyond two false positives (definition lines).

### 1.2 gcc warnings against the asm (step 3, done on 2026-11-11)

Gate: `make host-warn` runs `gcc -m32 -std=gnu89 -fsyntax-only -Wall -Wextra -DNON_MATCHING` on each `src/*/*.c`,
without the classes that are matching idiom or type noise (`-Wno-parentheses`, `-Wno-sign-compare`, `-Wno-unused`
etc., list in `HOST_WARN` in the Makefile), and prints the count per class (log in `build/host-warn.log`). Each warning was
classified by reading the original's asm (`tools/raw_asm.sh`) or mwcc's object, which is the original when the function matches:
**faithful** (the original does the same), **draft bug** (the C does what the asm does not do), or **port** (correct on the
PSP, undefined or wrong on the PC).

| Class | Before | After | Verdict |
|---|---|---|---|
| `-Wimplicit-function-declaration` | 159 | 0 | port: 155 calls got the definition's prototype (84 in `s_vmops`); `strcmp` in `libc.h`, `sceIoWrite`, `sceKernelDcacheWritebackInvalidateAll`, `sceKernelTryAllocateVpl`/`FreeVpl` in `psp.h`; the remaining 4 were `__builtin_args_info` from `stdarg.h`, which on the host uses gcc's `va_list` |
| `-Wsequence-point` | 7 | 0 | port (RNG, below) |
| `-Wincompatible-pointer-types` | 10 | 0 | faithful; types corrected (below) |
| `-Wlogical-not-parentheses` | 50 | 50 | faithful: `!(x & 1) == 1` / `!= 1` is matching idiom and has the same semantics in gcc; the 9 in drafts (`dd_fx32_s3_update`, `dd_fx_lines_update`, `dd_orbs_update`, `dd_trail_update`, `duel_0887F8E4`) differ from the original only in registers/order |
| `-Wtype-limits` | 8 | 8 | faithful (below) |
| `-Wint-to-pointer-cast` | 6 | 6 | port, not fixed: `HeapEnt.addr` (`BOOT/heap.c`) has 31 bits, so the heap arena must stay below `0x80000000` on the host (noted in the source) |
| `-Wint-conversion` | 3 | 3 | faithful: `duel_is_record_bit_differs_and_state5`/`duel_088807F0` receive a `DuelAct *` as `b`, which the definition ignores (step 2) |
| `-Waddress` | 3 | 3 | faithful: `&r != 0` in `Efs_GeomStaticVar` (matches); `&sce_newlib_stop_func != 0` in `_stop` is the weak-symbol test, the same as the asm (0x08804364: address, then `lw` and `jalr`) |
| `-Wreturn-type` | 2 | 2 | faithful: `lYgSys_LoadingProc`/`lYgSys_LoadingTerm` (`BOOT/deck.c`) are `jr ra` and `EhSys_MainProc`/`EhSys_ChangeMode` ignore the return |
| `-Woverflow` | 2 | 2 | faithful: `idx = 0xFFFF` in an `unsigned char` (`duel_req_088D63FC`, `duel_req_088D9DBC`, both match): the original stores `0xFF` |
| `-Wmemset-elt-size` | 1 | 1 | faithful (original bug): `duel_net_poll` (matches) zeroes 4 bytes of `int duel_net_done[4]`, only for player 0 |
| `-Wbool-compare` | 1 | 1 | faithful (original bug): `!duel_count_monsters(p) < 3` in `duel_ai_08820260` (matches; asm `sltu`/`xori`/`slti 3`): the function always returns 0 |
| `-Wmain` | 1 | 1 | entry point (`void main(void)`), which the port replaces |
| **total** | 253 | 77 | |

No draft bug appeared: all warnings in `NON_MATCHING` code agree with the asm. Details:
- **Prototypes that change mwcc's object**: with an `unsigned char`/`unsigned short` argument or return, the prototype makes
  mwcc narrow the value (`andi`, `lbu` instead of `lhu`) or reallocate registers. These go under `#ifndef __MWERKS__`
  (`s_vmops` 14, `stt_branch_find` in `s_story`, `YgSys_Recipe_GetLevel` in `t_deckpick`, `duel_088BFFD8` in
  `ai_08864044`). The callers checked store the byte (`sb`), so narrowing on the PC gives the same result. In `s_vmops` the
  getters that return a pointer and `st_text_at` stay declared with `int`, the type of the fields that receive the value
  (benign in 32 bits).
- **RNG (`DD_RAND`)**: two calls in the same expression have no defined order in C. In the asm, mwcc draws the sign
  (`DD_RAND(r) % 2 * 2 - 1`) before the magnitude on both sides of the `*` (`dd_fx32` ×4, `dd_burst_update` and the original
  of `dd_burst2_update`, `dd_fx_shatter_update` at 0x0882DA98), evaluates the arguments of `sceVfpuVector3Set` from right to
  left (`dd_fx_shatter`), and draws the 6th argument of `EhPckt_GuDrawSprite` before the 5th (`dd_fx_noise_update`, 0x088307D8).
  The `#else` branch of `__MWERKS__` uses temporaries in that order (`dd_rand_sgn` in `dd_fx_shatter`). The search covered every
  expression with two draws, not only those gcc warns about (`dd_fx_burst` and `dd_fx32` did not warn).
- **`-Wtype-limits`**: `flight->idx < 0` with `idx` an `unsigned short` (`dk_flight_undo`, `ds_input_move`,
  `dt_flight_undo`, `sc_input_move`, drafts): the original does `lhu` + `bgez`, so the test also never fails there
  (when the card is not found, `idx` stays `0xFFFF` and the flow continues); `v >= 0` with unsigned `v` (`YgSys_SetLimitation`,
  `YgSys_SetRentalCount`), `play_counter < 0xFFFFFFFFF` (`YgSys_SubProc`) and `a->w[q2] < 0` (`duel_08899D34`) match.
- **Types**: `struct EhfEmitter` declared before `EhfPosFn` (`particle3.c`; before, it had prototype scope);
  `DkRecipeCfg.save/load` with the signature of `RvParams.on_delete/on_select` on the host; `dd_cobj_link_add/del` with the type
  of the callback of `func_08820D40` on the host; cast of the callback of `duel_08865C10` (draft) to the parameter type.

Open point for `platform/`: gcc in `-m32` uses x87 with extended precision; for `float`s to give the same bits as the
PSP's FPU, compile with `-msse2 -mfpmath=sse` (*inferred*, not tested).

**64 bits** (`-m64`, *inferred* as big work): 398 pointer→integer casts and 241 integer→pointer casts in 124
files, plus structs with pointers that are loaded from file (EHP relocated in place). Start the port in
`-m32` and treat 64 bits as a separate step.

## 2. Firmware API that `platform/` must cover

Only BOOT imports from the firmware: **274 functions in 28 libraries** (`symbols/us/BOOT.txt`, `type:func import:`).
The gmodules have almost no firmware imports of their own (exceptions: 23 from `libhtml_view`, network/HTTP/browser, and
`sceRtcGetCurrentClockLocalTime` from `libdeck`; found in step 4a), but BOOT **re-exports** some of them through `libehsys`
(the export points straight to the stub): 18 `sce*` functions are called from gmodules that way (Fpl, Module start/stop,
OSK, `sceGeEdramGetAddr`, `sceNetInit/Term`, `sceKernelChangeCurrentThreadAttr`).

| Library | Imports | Used in BOOT | Via gmodule | No call in C | `platform/` area | Priority |
|---|---|---|---|---|---|---|
| ThreadManForUser | 43 | 41 | 5 | 1 | thread/timer/sync | high |
| IoFileMgrForUser | 33 | 13 | 0 | 20 | files | high |
| sceGe_user | 12 | 12 | 1 | 0 | graphics | high |
| sceDisplay | 6 | 6 | 0 | 0 | window/frame | high |
| sceCtrl | 3 | 3 | 0 | 0 | input | high |
| sceAudio | 9 | 9 | 0 | 0 | PCM audio | high |
| sceSasCore | 21 | 21 | 0 | 0 | audio (voice mixer) | high |
| SysMemUserForUser, UtilsForUser, Kernel_Library, InterruptManager, sceDmac, StdioForUser | 23 | 19 | 1 | 4 | memory, cache, time | high (almost all become no-op or stdlib) |
| ModuleMgrForUser, LoadExecForUser | 14 | 10 | 3 | 4 | gmodule loader | high (on the PC the gmodules are linked together) |
| sceUtility | 23 | 19 | 6 | 0 | save, dialogs, OSK | medium |
| sceLibFont | 7 | 7 | 0 | 0 | system font | medium |
| sceUmdUser, sceSuspendForUser, sceRtc, sceOpenPSID | 8 | 8 | 0 | 0 | stubs | low |
| sceMpeg | 25 | 25 | 0 | 0 | PMF video | done (step 7a, ffmpeg) |
| sceAtrac3plus | 9 | 9 | 0 | 0 | Atrac3+ music | phase 7 (ffmpeg) |
| sceNet, sceNetAdhoc, sceNetAdhocctl, sceNetAdhocMatching, sceWlanDrv | 38 | 38 | 2 | 0 | ad hoc network | stub (no network) |

"No call in C": 29 imports with no direct call in any `src/` (20 from `sceIo`, such as `sceIoMkdir`,
`sceIoRemove`, the `*Async` ones). They are re-exported by `libehsys` and called from gmodules by address, or are not
used. Check before implementing.

**Graphics: the boundary is not `sceGu`.** `sceGu` (79 functions used, in 12 BOOT files and 7 gmodule files)
is linked into BOOT and is already decomp C. But `BOOT/dl.c` writes GE commands straight into the display list
(`0xD4000000 | ...`, `0xD5000000 | ...`, line 241). So `platform/pc` has two options: interpret the GE display lists
(as PPSSPP does; covers `sceGu` and `dl.c` at once) or rewrite `dl.c` on top of an own API.
*Inferred*: interpreting the GE gives fewer changes to the game code and keeps the PSP build identical.

## 3. Suggested order

1. ~~Zero out `make host-check`~~ (done).
2. ~~Prototypes consistent with the definition for the classes that break on the PC~~ (done, section 1.1; gate
   `make host-lto`). Missing: unify the ~380 benign warnings into one header per module (type cleanup), the body of
   `_strtod_r`, and own names for the 7 repeated symbols when the gmodules are linked together.
3. ~~Review the gcc warnings against the asm~~ (done, section 1.2; gate `make host-warn`).
4. `platform/` in 32 bits: ~~files, thread/timer~~ (done, section 5, gate `make host-run`), input, window, PCM audio; ~~gmodules linked together~~ (done, section 4, gate `make host-link`).
5. ~~Graphics~~ (done, section 6: GE interpreter), then font (`sceFont*`), save/OSK, real sound (SAS,
   Atrac3+ via libavcodec); network and video as stubs.

Pending item from round 27, resolved in round 33: `debug_menu_draw` and `debug_menu_update` (libduel_draw,
`dd_debug_menu.c`, debug menu unreachable in the retail game) have matching C, with the prototypes from the table in
`dd_scene_mode.c` (`unsigned int *debug_menu_draw(unsigned int *list)`, `void debug_menu_update(void)`). The two empty
stubs in `platform/pc/missing.c` duplicated those definitions; the file was removed (2026-11-15).

## 4. Step 4a: all modules in one 32-bit executable (done on 2026-11-14)

Gate: `make host-link` (`tools/host_link.py`) links the 681 `src/*/*.c` of the 23 modules, the data of each module, and
`platform/pc` into `build/host/tagforce` (i386 ELF, no PIE) and prints **`host-link: 0 undefined, 0 duplicate`**.
Nothing in `src/`, `include/` or `symbols/` changed: matching is not affected. There were 1295 undefined and 7 duplicated.

| Step | What |
|---|---|
| objects | `gcc -m32 -std=gnu89 -w -O0 -g -fno-common -fno-pie -DNON_MATCHING` per file → `build/host/obj/<m>/` (cache by date); editable copies in `build/host/work/` |
| header `inline` | `gnu89` emits an external definition of `inline` in each object: `cl_entry` (libcharalist), `dmgr_slot` (libduel_mgr), `drec_entry` (libduelrecord) become `weak` (identical copies) |
| `static` called from another file | `objcopy --globalize-symbol` when there is only one: `Sndi_ThreadAtracSurroundFilter`, `Sndi_ThreadAtracLowPassFilter` (`static` only under `NON_MATCHING` in `BOOT/snd_mix.c`, called from `snd_out.c`) and `duel_088A8B94` (libduel_eng; matching resolves it through the linker script) |
| data | `tools/host_data.py` → `build/host/data/<m>.s` (x86, `as --32`): `.data` and `.bss` of `build/us/elf/<m>.elf` in address order; each `R_MIPS_32` (read from the PRX relocation sections that `prx2elf` leaves in the ELF) becomes `.long target`; global labels for the `type:data` of `symbols/us/<m>.txt` and the requested `D_XXXXXXXX` that the C does not define; `--selftest MODULE` reassembles and compares each unrelocated word with the ELF |
| names without `symbols/` | `extern ... name; /* 0x08XXXXXX */` in the module's C (`gu_debug_*`, `gu_one`, `sce_newlib_stop_func`...), plus `__fdlib_version` (0x08873880, address in the comment of `libm.c`); `func_XXXXXXXX` becomes `--defsym` to the name of the address in `symbols/` (`func_088047B8` = `_write` etc.) |
| aliases inside C tables | a `type:data` that falls inside an object the C defines (the `alias` entries of `symbols/`) becomes `--defsym name=object+off` in the module's `ld -r`, to point at the C table and not the copy (155 `--defsym` in all, counting the `func_` ones) |
| module | `ld -r` of objects + data → `build/host/mod/<m>.o` |
| repeated across modules | they stay in BOOT; in each gmodule they become `<m>_name` (`objcopy --redefine-sym`; whoever imports from a gmodule follows the `import:<lib>` line): `module_entry` (13), `_start` (8 + BOOT), `res_get` (libdeck_swap, libpassword, libselect_card), `Snd_PlayVOICE` (libduel_draw against BOOT). Table generated in `platform/pc/modules.c` (`host_mod_syms`: module, original name, address) for the PC's gmodule loader |
| firmware | `platform/pc/stubs.c` (`tools/host_stubs.py`, `--selftest` compiles): 294 `sce*`/NIDs from all `symbols/us/*.txt` (not only BOOT's); 98 with the prototype from `include/psp.h`, the rest `int name()`; each logs its name once and returns 0 |
| rest of `platform/pc` | `libc.c`: `platform_malloc/free/realloc/memalign` (over the glibc's `__libc_*`), `libc_init/fini` empty, `libc_thread_reent` → 0; `missing.c` removed on 2026-11-15 (the debug menu has C) |

Log per module (weak, globalize, data statistics) in `build/host/host_link.log`; `ld` output in
`build/host/link.log`.

### 4.1 Findings

- **Entry point: the game has `main`** (`BOOT/main.c`), so glibc's `_start` calls the game's `main` directly; `_start`
  (crt0) only creates the `_main` thread, which calls `main`. `platform/pc/main.c` was not needed.
- **How far it runs:** `main` → `EhSys_Init` → `EhGe_Init` → `sceGuStart` → `sceGuSetDither` → `gu_push`:
  SIGSEGV at `BOOT/libgu.c:63`. `sceGuStart` does `list & 0x1FFFFFFF | 0x40000000` (the uncached mirror of the PSP) on the
  display list pointer, which on the PC is a stack address (`0xffffc32c` → garbage). Before that they pass through the stubs:
  Fpl, UMD, `sceIoOpen/Lseek/Read/Close`, `sceGeEdramGetAddr`, `sceGeListEnQueue`, event flag.
- **PSP addresses in the C** (not counting comments): ~47 lines with `0x08xxxxxx`/`0x09xxxxxx`, ~21 with VRAM
  `0x04xxxxxx`/`0x44xxxxxx`, 9 with `| 0x40000000` and 3 with `& 0x1FFFFFFF` (GU, `dl.c`, GU debug, `font.c`,
  `ehp.c`, `gfx.c`; `libduel_eng/effects_ze.c`, `libduel_mgr/dmgr_main.c`). The VRAM constants of `EhGe_Init`
  (`sceGuDispBuffer(..., (void *)0x88000, ...)`) are EDRAM offsets: `platform/pc` needs a fake EDRAM and address masks
  that do not destroy host pointers.
- **The game intercepts glibc:** BOOT defines 48 libc names (`malloc`, `free`, `memcpy`, `sprintf`,
  `vfprintf`, `exit`, `_exit`, `qsort`, `strtod`, `setlocale`, `fread`...). In a dynamic executable they
  also replace glibc's own for glibc itself. The game's `malloc` falls into `platform_malloc` →
  `__libc_malloc`, which worked until the crash above; `exit`/`_exit` are also the game's.
- **Jump tables:** 8416 of 17198 `R_MIPS_32` in the data point into the middle of functions (mwcc `switch` tables, 6 of them
  to `strtod_r_tail`, a cold block without C): they become `0` (the host C has its own `switch`es). Pointers to function and
  imports: 6164 resolved by name.
- **Duplicated data:** when the C defines a global (`@data`), the bytes stay in the copy in the `.s` without a label;
  pointers from the data to it go to the C object only when `symbols/` has the name (4 cases); the rest point to the
  copy (local labels, 2614). Possible divergence if the C writes to an object the data references.
  *Resolved in step 4b* (section 5).
- **`.bss` summed: 84 MB** (internal heaps of each gmodule at the start of `.bss`; on the PSP the gmodules share
  memory because only some stay loaded).
- `-fno-pie` is required: with PIE, `gcc` generates `__x86.get_pc_thunk.*` in each module, and the game's code uses
  absolute addresses everywhere.

## 5. Step 4b: the binary gets past initialization (done on 2026-11-14)

Gate: `make host-run` (links and runs `build/host/tagforce` for `HOST_RUN_SECONDS`, default 60, with
`TAGFORCE_ROOT=extracted`; passes if the process is still alive at the end; log in `build/host/run.log`). In a worktree,
`extracted/` is a link to the main repository: `cd extracted && ../build/host/tagforce` runs the binary **from the main
repository**; use `make host-run` or `TAGFORCE_ROOT`.

**What runs (180 s without failure, ~1% CPU):** `main` → `EhSys_Init` → `EfScrSys_RegistToEhsys` → `YgFont_Init` (loads `libfont.prx`,
no-op) → `YgSys_SndInit` (sound threads) → `EhScript_Init("libtitle")` → main loop at 30 fps (`lEhGe_gi.fps` 30).
`libtitle` opens `msd.ehp`, `cardinfo_eng.ehp`, `title_menu_e.ehp`, tries the video `opening_a.pmf` (sceMpeg as a stub:
it fails and continues), stays on the title screen and, with no buttons pressed, enters the **demo duel**: unloads `libtitle`,
loads `libduel_mgr`, `libduel_draw`, `libduel_eng`, reads `duel/start/start_all.ehp`, `basic_ue.ehp`, `cutin_*.ehp`,
`bg/fmagic0000.ehp` and the card images (`cardh_e.cip`, `cardm_e.cip`, 92 openings of each), and returns to the title.
Nothing is drawn (the display lists are built and never executed, step 5) and there is no sound.

| File | What |
|---|---|
| `platform/pc/kernel.c` | ThreadManForUser on pthreads, time, `sceDisplayWaitVblank*` (60 Hz by the clock), `sceCtrl*` (no buttons, `Read` waits for vblank), audio output that only sets the pace (44.1 kHz) for the sound thread, fake 2 MB EDRAM (`sceGeEdramGetAddr`) |
| `platform/pc/io.c` | `sceIo*` over POSIX; `disc0:`/`umd0:` → `TAGFORCE_ROOT` (default `.`), `ms0:` → `TAGFORCE_SAVE` (default `~/.local/share/tagforce/ms0`), path without a device → `PSP_GAME/SYSDIR`; synchronous `*Async` with the result stored for `sceIoWaitAsync`; `sceUmd*` always ready; `TAGFORCE_TRACE_IO` shows each translation |
| `platform/pc/module.c` | `sceKernelLoadModule` stores the name; `sceKernelStartModule` calls the gmodule's `_start`/`module_entry` through the table `host_mod_syms` (step 4a); Sony modules become no-ops |
| `tools/host_stubs.py` | does not generate a stub for a name that another `platform/pc/*.c` defines |
| `tools/host_link.py` | compiles every `platform/pc/*.c` (with `-iquote include`: `include/stdarg.h` was hiding the system one), `-mno-sse`, object cache rebuilt when the flags change |
| `tools/host_data.py` | objects that the C defines are no longer copied (below) |

**Scheduler (`kernel.c`).** The PSP has one core and strict priority scheduling, and the game depends on it:
`EhScript_Process` wakes the scene thread, which runs one frame and wakes the main thread; the main thread (higher priority)
takes the CPU and suspends the scene in the middle of `sceKernelWakeupThread`. Model: **a global lock is the CPU**; a thread runs
only while holding it and releases it only in a call that blocks; it returns from a wait only when it is the ready thread,
not suspended, with the highest priority (lowest number). Any call that makes a thread of higher priority ready (signal, set,
wakeup, start, resume, change priority) yields the CPU right away. A single `pthread_cond` with broadcast on every change;
the end of a delay does not preempt the running thread (it is seen at the next scheduling point). Threads: 5
(main 0x20, scene 0x21, ehfile 0x6F, sound 0x10 and 0x11). `TAGFORCE_TRACE_SCHED` records each switch.

### 5.1 Changes in `src/` and `include/` (only the host changes; mwcc compiles the same tokens)

- `include/libgu.h`: `PSP_PHYS(p)` (`& 0x1FFFFFFF`) and `PSP_UNCACHED(p)` (`| 0x40000000`), identity outside mwcc;
  used in `sceGuStart` (`libgu.c`) and in `sceGuDebugFlush` (`libgu_ctx.c`). They were the segfault of step 4a.
- `include/allegrex.h`: `ALLEGREX_UNCACHED(a)` = `__builtin_allegrex_ins(a, 4, 28, 4)` in mwcc, identity on the host;
  used in `EhPckt_Init` (display list heap) and in the uncached copy of `lEhGe_RecoverParam` (`gfx.c`).
- **`void` functions whose caller uses the `$v0` of the final call** (to match, their C is `void`; on MIPS the value of the
  last call stays in `$v0`): under `#ifndef __MWERKS__` they now return it: `EhPckt_GuGetMemory` (result of
  `EhGe_SetRegs`: the bytes reserved), `lEhGe_ChangeDrawDepthBuffer` (result of `EhPckt_Open`), `EhGe_StartRenderBuffer`,
  `EhGe_FinishRenderBuffer`, `YgSys_CardDetail_DrawSimpleFace` (`YgSys_CardDetail_Raw_DrawCardFace`/`YgSys_CardDetail_Raw_DrawCardBack`). `make host-lto` classifies this
  class as "benign: void return" (24 cases) and does not see these five (the divergent declarations are in the same
  file or do not cross); each one brought the port down at its first use. Of the 24 in `host-lto`, only two have the
  `void` definition and a declaration with a value: `Snd_PlaySE` (`snd_play.c`, declared `int` in `sndapi.c`) and
  `dd_fx2_set_param` (`dd_fx_slot.c`, `int` in `include/dd_duelui.h`); check whether the caller uses the value when the
  path reaches them. The other 22 define a value that the caller ignores (truly benign).

Matching: `make VERSION=us MODULE=BOOT verify` → ALL MATCH (includes `check-all` of the 23 modules); `tools/check_file.py` on the 5
files of `src/BOOT` that were touched: all functions matching.

### 5.2 Findings

- **Host data without double copy (task 1 of the step):** the address of each global or `static` with a unique name that the C
  defines comes from `symbols/` or from the link symbol table of the matching build (`build/us/<m>.rebuilt.elf`); the bytes and
  relocations inside those objects are removed from the `.s` (69527 bytes, 1544 relocations, which were the pointers of the
  C's own tables). No data in asm points to a C object: the 1070 local labels left are asm → asm.
  `--selftest` still matches (without host objects nothing is removed).
- **Fixed PSP addresses in the C:** outside comments, only GE command words remain: `0x08000000 | addr &
  0xFFFFFF` (JUMP), `0x09000000` (BJUMP), `0x10000000 | (addr >> 24 & 0xF) << 16` (BASE) in `dl.c`, `libgu*.c`,
  `font_tags.c`, `ehf_prim.c`, `gfx.c` (template list with `0x08000178`) and `font.c` (`glyph_cmds_template`). They keep 28 bits
  of the pointer: on the host pointers range from `0x08048000` (code/data) to `0x0Dxxxxxx` (heap) and
  `0xF7xxxxxx` (stacks), so the GE interpreter of step 5 must keep the base on the host side. The VRAM constants (`0x88000`, `0x110000`, `0x160000`, `0x1F0000`...) are offsets added to `sceGeEdramGetAddr()` and work with the
  fake EDRAM. `sndapi.c:152` tests `(int)name >= 0x08000000` to separate a file name from a handle: it holds on the host for
  strings in the data (`0x08xxxxxx`); a name on the stack (`0xFFxxxxxx`, negative) would fail.
- **31 address bits in the HOGE heap** (`HeapEnt.addr : 31`): glibc's large `malloc` uses `mmap` (`0xF7xxxxxx`).
  `mallopt(M_MMAP_MAX, 0)` at the start keeps everything in the `brk` heap, below `0x80000000`.
- **`-mno-sse`:** the `Mat4`/`Vec4` are `aligned(16)` in `vfpu_mat4.c` but not in all callers; gcc copied with `movaps` and
  fell into an unaligned stack matrix. The floats were already x87 (`-mfpmath=387`), so nothing changes in the calculations.
- **`umd1:`** (raw disc in sectors): `EhFileUMD_CreatePathTable` reads the volume descriptor and the root directory to swap names
  for `disc0:/sce_lbn0x..._size0x...`. The host delivers an empty volume (PVD, path table, root without entries): every
  search fails and the game opens the files by name, as it does when the table lacks the file.
- **Original bugs that the PSP tolerates:** `movie_play_simple2` restores the priority with an uninitialized `prio` when the video
  does not open (`sceKernelChangeThreadPriority` now refuses a priority outside 1-126, as the firmware does);
  `dmgr_load_draw` passes local `&status`/`&argp` to a `sceKernelStartModule` that the ehfile thread does after the
  return: on the PSP it writes to dead stack, here it wrote to the live frame of the scene thread (`module.c` does not write
  `*status`; nobody reads it).
- Stubs still called on the path: GE (`sceGeListEnQueue`, `sceGeListSync`...), `sceFont*` (zeroed font), `__sceSas*`
  and `sceAtrac*` (sound), `sceMpeg*` (video), `sceUtilitySavedata*` (status 0, the game continues), `sceDisplaySetMode/
  SetFrameBuf`, `sceKernelDcacheWritebackInvalidateAll`, `sceKernelStdout`.

## 6. Step 5a: the GE drawn in OpenGL (done on 2026-11-14)

Decision (from the brief): interpret the GE command stream, without rewriting `sceGu`/`dl.c`. The game builds the display
lists as on the PSP and hands them to `sceGeListEnQueue`; `platform/pc` executes the commands and draws with OpenGL 3.3
core. **Nothing in `src/` changes what the GE receives.**

**What appears (frames dumped with `TAGFORCE_DUMP`, checked one by one):** Konami logo with the fade, full title screen (art, logo, "PRESS START BUTTON" blinking, copyright), the title menu with Start (items without text),
the "NORMAL DUEL / Versus" screen with the portraits, the 3D character presentations (models with skinning, toon,
duel disc, line backgrounds), the duel field (lit board, 3D background with DXT1 texture, cards in hand and
on the field with the DXT images of the `.cip`, LP, "Draw/Standby/Main Phase" phases, "Next Player's Turn"), close-up cards (ATK/DEF), and the return to the title after ~3600 frames of demonstration (the `dmgr` limit). Eight frames
exported to `build/host/frames_5a/*.png` (gitignored). ~30 fps with the vertex CPU at `-O2`.

| File | What |
|---|---|
| `platform/pc/ge.c` | command-list queue (`EnQueue`/`EnQueueHead`/`UpdateStallAddr`: runs until the stall or END, then the next), JUMP/CALL/RET/BASE/ORIGIN/OFFSETADDR, SIGNAL (handler, CALL/RET/JUMP by signal) and FINISH with the `sceGeSetCallback` callbacks called after the interpreter (like the interrupt); registers in `reg[op]`; matrices (bone/world/view/projection/texgen), morph, CLUT (`LOADCLUT` copies), block transfer; PRIM: vertices decoded and transformed on the CPU (morph, skinning, world/view/projection, PSP lighting, texgen UV/projection/shade map, viewport/offset, fog), strips/fans/sprites turned into triangles, flat shading copies the color of the last vertex; one shader does the texture function (modulate/decal/blend/replace/add, TCC, double), specular, fog and alpha test; blend/depth/stencil/scissor/color mask/culling in the GL state; textures 5650/5551/4444/8888, CLUT4/8/16/32 (shift/mask/start), swizzle, DXT1/3/5 in the PSP layout, cache by address+format+CLUT with content hash once per frame; one RGBA8 FBO + depth/stencil per (EDRAM offset, width): it is the drawing target and the texture for whoever samples that address; `sceDisplaySetFrameBuf` presents the FBO of the address and dumps the frame; fake 2 MB EDRAM aligned to 4 MB (the `& 0x1FFFFF` of the address gives the offset, as on the PSP) |
| `platform/pc/window.c` | X11 window + GLX 3.3 core context (the system's 32-bit libX11/libGL), integer scale (`TAGFORCE_SCALE`, default 2), keyboard → buttons (arrows, Z=×, X=○, A=□, S=△, Q/W=L/R, Enter=Start, Backspace=Select), closing the window = `exit(0)`, `TAGFORCE_PAD` (buttons scripted per frame) |
| `platform/pc/atrac.c` | `sceAtrac*` with no decoder: silence with the duration and the loops of the RIFF header (`fact`, `smpl`) |
| `platform/pc/kernel.c` | the EDRAM moved out (to `ge.c`); `block()` releases the GL context; `sceCtrl*` reads `host_buttons()`; `__sceSasGetEndFlag` = all voices finished; `TAGFORCE_RTC` fixes the clock that seeds `rand()` |
| `tools/host_link.py` | `-O2` on `platform/pc`, `-lX11 -lGL`, version script that exports nothing |
| `tools/ppm_sheet.py` | PPM frames → PNG in a grid (half scale) or integers (`--full`), to look at dozens of frames at once |
| `Makefile` | `make host-run` runs without a window (`TAGFORCE_HEADLESS=1`) by default |

Variables: `TAGFORCE_HEADLESS=1` (window not mapped; GL draws and the dump works; with no display at all there is no GL and the GE only follows the lists), `TAGFORCE_DUMP=dir/f%05d.ppm` and `TAGFORCE_DUMP_EVERY=N`, `TAGFORCE_PAD="400:8,500:4000"`
(frame:hex mask[:frames]), `TAGFORCE_RTC=1` (repeatable runs: same demo duel; the thread timing still varies), `TAGFORCE_GE_TRACE=<frame>` (one line per draw of that frame), `TAGFORCE_GE_SKIP=<n>`,
`TAGFORCE_GE_SKIP_VT=<hex>` (drops draws to find who draws what).

### 6.1 Changes in `src/` and `include/` (only the host changes; mwcc compiles the same tokens)

- `include/libduel_draw.h`: `DD_OBJ_DT` (empty in mwcc, `float dt_,` on the host) in front of the parameters of
  `lpc_update`, `lps_update` (`dd_lp_digits.c`, `dd_lp_show.c`, `dd_lp_panel.c`), `dd_mark_glide` and
  `dd_arrow_update` (`dd_arrow.c`). `dd_tasks_update` calls `update(dt, task, data)`; in the PSP's EABI the float goes in
  `$f12` and those callbacks of type `DdObj`, written without it, receive `(task, data)` in `a0/a1`. On x86 `dt` takes the
  first slot: `lps_update` wrote to its own list node and the next `lps_free` did `dd_free(NULL)`
  (segfault at the first LP change of the duel). New class, which `host-lto` does not see: **float before integers in a
  function pointer called with another prototype** (the other callbacks of the list declare `float dt` first).

`make VERSION=us MODULE=libduel_draw verify` → ALL MATCH (with the `check-all` of the 23 modules); `make host-check` 0 failures;
`make host-lto` 4 severe (the same as before); `make host-run` alive after 60 s.

### 6.2 Findings

- **There is no 32-bit SDL on the machine** (`lib32-sdl2` does not exist in the repositories, `lib32-sdl3` is not installed; no
  sudo). The window is X11/GLX directly, isolated in `window.c` (five functions), to swap for SDL when one is available.
- **The game defines `EhGum_SetMatrixStack`** (a matrix function) and ~50 more libc/libm names (`malloc`, `exit`, `strtod`,
  `sinf`...). In a dynamic executable they interposed the glibc ones also for the libraries: Mesa called the game's
  `EhGum_SetMatrixStack` instead of the C11 one and fell into the first draw. The version script `{ local: *; }` solves it: the game uses
  its own, the libraries use glibc's (the `platform/pc` code keeps calling the game's, linked statically).
- **Addresses:** the GE lists keep 24 bits + 4 (BASE) or 8 (TBW, CBW, ZBW of `dl.c`) high bits. Host pointers fit in 28 bits outside the stack (`0x08...`-`0x0D...`); for lists on the stack (`EhGe_Init` builds one at
  `0xFFxxxxxx`) the high nibble comes from the pointer of the current list when bits 24-27 match. No wrong case seen.
- **Culling:** with GL's row 0 = the PSP's row 0 (image upside down for GL), `CULL 0` → `GL_FRONT`;
  the other way the characters' eyes and mouths come out black. Strips: the odd triangles are inverted first.
- **The dark vertical bar in the middle of the screen** (on the characters and on the message windows) is text: the glyphs come from
  the `sceFont*` stub (zero metrics), all at the same x. It disappears with `TAGFORCE_GE_SKIP_VT=800182`. It is not from the GE.
- **The demo duel stopped at the first presentation** (also in the binary of step 4b): `dd_chr_anim_done`
  waits for `voice_is_playing` → the voice sound object to finish, and with the Atrac stubs the flow never ends. The
  `atrac.c` gives each stream the duration of the header; `__sceSasGetEndFlag` says all SAS voices have finished.
  With this the demo goes from the title to the duel and back to the title. `SetLoopNum` of a stream without a loop fails as
  on the firmware (the mixer reads "0 loops" as "end"; before that a stream without a loop trapped the sound thread in a loop).
- **Toon (`toon.c`):** the ramps are drawn at 0x1F0000 in 5650 and 4444 and sampled as 4444, with a shade map
  (TMAP 2). No draw with TMAP 2 appeared in the frames traced from the demo; when one does, the FBO is RGBA8 and is
  sampled directly (`ge: frame buffer sampled with a non-8888 format` in the log), not the PSP's bit reinterpretation.
- **Not checked against a reference** (PPSSPP not installed): the gray background with the red silhouette of Chazz's field,
  the colors of the "loading" icon, and the factor of the `2×alpha` blends (approximated by `alpha`). No unknown command
  on the title → duel path; no BEZIER/SPLINE, color test or logic op appeared (the only warning in the log was DXT, already implemented).
- **Intermittent freeze:** in 3 of ~15 rounds the frames stopped being presented (the process stayed alive);
  the rounds under gdb and the last ones (after the Atrac and `DD_OBJ_DT` fixes) did not repeat. Not reproduced; if it returns, `TAGFORCE_RTC=1` + gdb with `SIGINT`.
- Pressing Start on the title and × the game opens the menu and enters the save check (the message window with the stacked text, waiting on `sceUtilitySavedata*`): the story-mode path depends on font and save.

## 7. Step 5b: text, save and the start of story mode (done on 2026-11-14)

Two pieces of the firmware that the title → story path required, both only in `platform/pc/` (**nothing in `src/` or
`include/` changes**; `make host-check` 0 failures, `make host-lto` 4 severe, the same; `make host-run` alive).

**What appears (frames dumped and checked):** the title menu with "New Game"/"Continue" as text; the "ENTER NAME" screen with "Press the × button to change your name." and the confirmation prompt ("Yes"/"No"); the MAIN MENU
(Story Mode, Free Duel, Deck Menu, ..., Save Data) and the story submenu ("Start from Part 1"); "1st May (Mon.)
Transference first day."; the field map (`libfield`, `bg_11_01.ehp`, player sprite) with the HUD ("Chancellor's
Office", "1st May Monday", clock, "7:30 AM", "0 DP", "92 Days Until Tournament"); the first story dialogue
(`libstory`, `st01_t01_e.ehp`) with the director's bust and the window "You must be [name]. Welcome to Duel Academy.";
"Save Data" in the main menu writes `DATA0` (64 KB) and, in the next round, the title's check (GETSIZE) finds it (result 0). The "Continue" path was not checked: the scripted Down on the title menu does not register
with 1, 2 or 4 frames and moves twice with 6 (the BOOT's `EhPad_VSync` runs in the main loop, not per presented frame; the scale from presented frame → pad read is left for the next step). Frames in
`build/host/frames_5b/*.png` (gitignored).

| File | What |
|---|---|
| `platform/pc/font.c` | `sceFont*` over the system's 32-bit FreeType (`/usr/lib32/libfreetype.so`, headers in `/usr/include/freetype2`) with a free TTF: `TAGFORCE_TTF` or, in order, Liberation Sans and DejaVu Sans; size `TAGFORCE_TTF_PX` (default 18 px). `NewLib`/`Open` return fixed handles; `GetFontInfo` gives the metrics of the size (26.6: ascender, descender, height = ascender + descender, maximum advance; bpp 4); `GetCharInfo` gives `bitmap_w/h`, `bitmap_left/top` (from `horiBearing`), `advance_h` (26.6); `GetCharGlyphImage` writes the coverage in 4 bpp (format 0, low nibble = even x; format 1 inverted; 2 = 8 bpp) at the top-left `(x64, y64) >> 6` of the buffer, clipped to `buf_w` × `buf_h`; a missing glyph uses the code from `SetAltCharacterCode` (0x25A1). `TAGFORCE_FONTDIR` (the PSP's `.pgf` files) is only a hook: it logs and falls back to the TTF |
| `platform/pc/utility.c` | `sceUtilitySavedata*`, `sceUtilityMsgDialog*` and `sceUtilityOsk*` with no interface: `InitStart` does the work at once and leaves the result in the common header (+0x1C); `GetStatus` returns 1, 2, 3 (the game calls `ShutdownStart`), 4 and 0; `Update` does nothing. Save in `TAGFORCE_SAVE/PSP/SAVEDATA/<gameName><saveName>/<fileName>` (`ULUS101360001/DATA0`), the bytes exactly as the game passes them (no cipher, no PARAM.SFO or icons). Modes: AUTOLOAD(0)/LOAD(2) → reads (`0x80110307` with no file); AUTOSAVE(1)/SAVE(3) → writes; DELETE(7)/AUTODELETE(9); SIZES(8) → fixed free space and this save's usage in `utilityData`; GETSIZE(22) → `0x80110327` (`RW_NO_DATA`) with no file, `neededKB` 0. MsgDialog logs the text or the error code and answers YES/OK; OSK returns the input text (`TAGFORCE_OSK=text` "types" another) |
| `platform/pc/io.c` | `host_save_dir`/`host_make_parents` exported for `utility.c` |
| `tools/host_link.py` | `-I/usr/include/freetype2`, `-lfreetype` |
| `tools/ppm_sheet.py` | the PPM header is read by regex: `split()` ate the first pixel byte when it was 9, 10, 13 or 32 and the whole frame came out with rotated channels (it looked like an intermittent color bug in the renderer) |

### 7.1 Findings

- **How the game uses `sceFont` (`BOOT/font.c`):** opens font 0 of the library (on the PSP, `flash0:/font/ltn0.pgf`;
  with the US region `font2 = font`, the half-width glyphs do not use another font), requests the 20×20 style and reads the
  metrics once: `line_h = max_glyph_h`, `baseline = max_ascender + 1 px`. Each glyph is rendered into a 32×32 buffer at 4 bpp
  (`bytes_per_line` 16) at `(8 + bitmap_left, 8 + baseline − bitmap_top)` px and copied into a
  16×16 cell atlas (T4 swizzled texture 512 px wide: one cell = a block of 16 bytes × 4 blocks of
  8 lines); the glyph quad is the 28×28 region from (1, 1) of the cell, drawn at `(pen − 7, top − 7)` px and scaled by `size/20`. So `(x64, y64)` is the top-left of the glyph's bitmap and each glyph has to fit in 28×28
  with the baseline at `ascender + 1`: 18 px of Liberation Sans (ascender 17, descender 4, line 21) fits; the real size of the PSP's `.pgf` files was not checked (they are not on the disc).
- **`utilityData` in SIZES mode:** the game reserves 0x1C bytes and copies 8 bytes from `+0x14` as the *text* it prints in the
  "needs %s" messages (`s_size32Str`); the public SDK puts an integer `usedKB32` at `+0x14` and `usedString32`
  at `+0x18` (0x20 bytes). `utility.c` follows the game and writes the string "N KB" at `+0x14`.
- **Result 2 of `sceUtilitySavedata`:** `msd.c` treats `result == 2` as "repeat" (`abort_status` instead);
  it is never returned here.
- **Scripted flow** (`TAGFORCE_RTC=1`; frame:mask): `400:8` Start, `520:4000` × on New Game, `700:8`
  Start on the name screen, `780:4000` confirms, `900:4000` Story Mode, `1000:4000` Start from Part 1 → map at ~1100,
  dialogue at ~1200. Save: `900:10` (Up, goes to Save Data), `980:4000`.
- GE: a new warning in the field, `blend with two different fixed colors` (different fixed factor for source and destination;
  approximated), besides the DXT already implemented.

## 8. Step 6: sound (SAS, Atrac3+ via ffmpeg, ALSA) and two input adjustments (done on 2026-11-14)

Three pieces of the firmware, only in `platform/pc/` (**nothing in `src/` or `include/` changes**; `make host-check` 0 failures,
`make host-lto` 4 severe, the same; `make host-run` alive), plus an adjustment in the host data generator.

**What plays (checked by the `TAGFORCE_WAV` dump, RMS per second, without listening):** the title music (Atrac3+,
loop at 245626..1722583 samples), the duel music (loop from the start, ~58 s), the character voices in the presentations and cut-ins (Atrac3+ clips of 1 to 4 s) and the effects (SAS voices, VAG from `psp_snddat.bin`: card, cursor,
attack). The title segment in the WAV has correlation 1.0000 with the PCM that ffmpeg decodes from the same AT3 file
(`build/host/snd6/`, scripts in `/tmp`): the path decoder → `Sndi_MainThreadProgAtrac` → `sceWaveAudioWriteBlocking` →
`sceAudioOutputPannedBlocking` → WAV is just a volume scale. With the window and real ALSA (PipeWire): channel open on
`default`, 25 s without write error or freeze.

| File | What |
|---|---|
| `platform/pc/audio.c` | `sceAudio*`: each reserved channel is its own PCM stream on 32-bit ALSA (`default`; PipeWire or dmix mix the streams, as the PSP's hardware mixes the 8 channels). `OutputBlocking`/`OutputPannedBlocking` scale the block by the volume (`× vol >> 15`), add it to the WAV and write to the device **outside the CPU** (`host_cpu_leave`/`host_cpu_enter` of `kernel.c`: the thread leaves the scheduler as in a wait and returns only when it is the highest-priority ready one; the sound thread then preempts at the next scheduling point, as the end of a delay does). Without a device (`TAGFORCE_HEADLESS=1`, `TAGFORCE_AUDIO=0`, or opening failing) the host clock sets the pace, as before. `TAGFORCE_AUDIO=<name>` chooses the ALSA device (also without a window). `TAGFORCE_WAV=path` records the mix of all channels (each added at its own cursor, with saturation; header rewritten at every block, so the file is valid even with `_Exit`). In practice the game writes only one channel (`wave_hw_ch[2]`, the sound thread; libwave's `SceWaveMain` only writes when a wave channel plays, and the game uses none) |
| `platform/pc/sas.c` | `__sceSas*`: the PSP's 32-voice mixer, following `Core/HW/SasAudio.cpp` of PPSSPP: VAG ADPCM (16-byte blocks: filter/shift, flag — 7 ends, 6 marks the start of the loop, 3 returns when the loop is on —, 28 nibbles; the 5 PS1 filters), linear resampling at `pitch/0x1000`, ADSR envelope from 0..0x40000000 walked once per output sample (the linear/curve/exponential modes, the decoding of the "simple" ADSR1/ADSR2 words that the game uses — `sceSasSetSimpleADSR` in `snd_alloc.c` —, plus `SetADSR`/`SetADSRmode`/`SetSL`), volumes in 1/0x1000, `GetEndFlag` with each stopped voice's bit, `GetEnvelopeHeight`, pause by mask. `__sceSasCore` writes one grain (256 frames) into `WaveOutBuf`; `CoreWithMix` adds to what is already there. No 32-sample delay at key-on, no noise or PCM voices, no reverb (the game uses only the dry signal); `TAGFORCE_TRACE_SAS` records the key-ons and the first grains with signal |
| `platform/pc/atrac.c` | `sceAtrac*` with real decoding: the game hands `sceAtracSetDataAndGetID` a whole RIFF/AT3 file from the sound bank; it is hashed (FNV-1a 64), decoded once by the system's `ffmpeg` (64 bits, subprocess via `posix_spawnp`: `-i <hash>.at3 -f s16le -ac 2 -ar 44100`) into `$XDG_CACHE_HOME/tagforce/at3/<hash>.pcm` (default `~/.cache/tagforce/at3`) and the PCM is `mmap`ed. Sample 0 of the game is sample `368 + fact[1]` of the decoder (PPSSPP's `FirstSampleOffsetFull` for Atrac3+: the encoder delay, which ffmpeg also delivers; checked: `decoded − fact` = exactly `368 + fact[1]` in the title music); the loop points of `smpl` are decoder samples and `sceAtracGetSoundSample` returns them from sample 0, as the firmware does — it can be negative (the duel music starts its loop at `fact[1]`: −368), and the game's `Sndi_PlayGo` handles that (`if (loop < 0) loop = 0`). `DecodeData` gives 2048 frames per call, wrapping at the loop while there are loops left (−1: always), the last short frame in the non-loop case. Without ffmpeg (or if decoding fails) the stream is silence with the header's duration, as in step 5a. `TAGFORCE_TRACE_ATRAC` records each stream (size, `fact`, decoded frames, jump, loop) and leaves the `.at3` in the cache to compare by hand |
| `platform/pc/kernel.c` | the audio output left (it went to `audio.c`); `host_sleep_until`, `host_cpu_leave`/`host_cpu_enter`; `host_pad_polls` counts the pad reads (`sceCtrlPeek/ReadBufferPositive`); `TAGFORCE_TRACE_PAD` prints the count against time and frames every 100 reads |
| `platform/pc/window.c` | `TAGFORCE_PAD="read:mask[:reads],..."`: **the unit is now the pad read, not the presented frame**, and the default duration is 1 read. The BOOT's `EhPad_VSync` runs once per round of the main loop (`p.trig` = edge), so a one-read Down moves exactly once — checked on the title menu (New Game → Continue → "There is no data from this game"). The syntax is the same; the numbers of step 5b still hold (on the title there is one read per presented frame, 30/s) |
| `platform/pc/utility.c` | OSK without `TAGFORCE_OSK` and with an empty field "types" `Player` |
| `platform/pc/font.c` | records (once per code, up to 16) each glyph the TTF does not have and the substitute used |
| `tools/host_data.py` | each `.data`/`.bss` block copied from the ELF starts with `.balign 4096` + `.skip (address & 0xFFF)`, and the objects the C defines become padding instead of holes: **the address of each object in the copy keeps the PSP's phase (mod 4096)**. This was the reason SAS did not play: `sceSasCore` refuses a mix buffer not aligned to 64 bytes (`0x80420005`); `WaveOutBuf` is at `0x08BF6680` on the PSP and fell at `...824` on the host. `--selftest` checks the offset |
| `tools/host_link.py` | `-lasound` |

### 8.1 Findings

- **How the game produces sound (`BOOT/snd_out.c`, `libsas.c`, `libwave.c`):** the sound thread (`Snd_ThreadMain`, priority
  0x10) every block of 256 frames: `__sceSasCore` to `WaveOutBuf` (mode 0x10), global effect, `Sndi_MainThreadProgAtrac`
  (decodes the Atrac streams into the PCM rings and adds 256 frames of each to the block, with pan), then
  `sceWaveAudioWriteBlocking(2, vol, vol, buf)` → `sceAudioOutputPannedBlocking(wave_hw_ch[2], ...)` with the master volume
  (`m->cur << 1`). The SAS voices: `Sndi_PlayGo` (`snd_alloc.c`) does `SetVoice` (raw VAG from the bank, without a `VAGp` header),
  `SetPitch` (tuning with random spread), `SetVolume(0)` and `SetSimpleADSR`; `Sndi_MainThreadProgVag`
  applies the volume/pan and gives the `KeyOn` in the next block, and frees the voice when `GetEndFlag` sets the bit. No non-blocking
  `sceAudioOutputPanned`, `ChangeChannelConfig` or `GetChannelRestLength` is called on this path.
- **The duel music is mastered at the limit:** the ffmpeg PCM hits ±32768 every 5 s; in the WAV the constant peak
  6543 is just `32767 × master volume` (0x1990/0x8000 ≈ 0.2), not our saturation. The title one is at ~13700.
- **The game's "simple" envelope:** curved attack with rate 0x1C000000 (2 samples), exponential decay with rate
  0x7FFFFFFF (one step to half), linear sustain at 0 (holds) and instant release: in practice the voice plays the VAG
  at half height and ends with the block of flag 7 or the key-off. Same arithmetic as PPSSPP (`WalkCurve`).
- **The duel music's loop failed in the first round:** the loop start (−368) was treated as "no loop" and
  `sceAtracSetLoopNum(-1)` was refused; the music stopped at 57.6 s. Now a stream has a loop when the loop end exists.
- **The player's name is not a substitution glyph:** it is empty in a new game (the `SysSave.name` that the title reads
  is only filled by the OSK; `sysmsg 0x17`, "Default Settings", goes to another field, `player_name`). The icon on the field
  is from the screen art. With `TAGFORCE_OSK=Jaden` (× on the name screen opens the OSK) the name appears in the TTF; without the variable the
  OSK now gives `Player`. No "font: no glyph" on the whole title → story path.
- **ffmpeg warns "non monotonically increasing dts"** for every packet of the WAV demuxer with Atrac3+; the output is right
  (correlation 1.0 with what the game mixes); `-loglevel fatal` hides it.
- **Missing:** SAS reverb (`RevType/RevParam/RevVON` accepted and ignored: only the dry signal comes out; `Snd_SetEffectTyp` turns the wet on
  when a scene asks for an effect type), noise and PCM voices (not used), the 32-sample delay at key-on, `sceAudioOutputPanned` non-blocking
  (treated as blocking), PMF video (done in step 7a), the
  `.at3` decoded synchronously the first time (hundreds of ms per new clip; the cache solves it for the next ones).

## 9. Step 7a: PMF video (sceMpeg via ffmpeg) and the "frames stop" freeze (done on 2026-11-14)

Only `platform/pc/` changes (**nothing in `src/` or `include/`**; `make host-check` 0 failures, `make host-lto` 4 severe, the
same; `make host-run` alive). Two pieces: `sceMpeg` at the API level, and the cause of the intermittent freeze of
step 5a, which was reproduced, explained and fixed.

**What plays (frames dumped and checked; WAV checked by correlation):** the title opening
(`movie/opening_a.pmf`, 89.5 s, 480×272 at 29.97 fps, stereo Atrac3+) in full, from the Konami logo to the final art
"TAG FORCE", with the return to the title and the demo duel afterwards; the same opening a second time in the same
process (after the demo), and skipping with a button (`TAGFORCE_PAD="240:4000:3"`: × at read 240 ends the video and the title
goes on). The video's audio in `TAGFORCE_WAV` has **correlation 1.0000** with the PCM that ffmpeg decodes from the
Atrac3+ stream extracted by hand (gain 0.80 = BGM volume 12/15; the WAV starts 2048 samples later: it is the `init` buffer
the game discards). **Duel clip:** `movie/dm_attack.pmf` (Dark Magician's attack, 6 s, 133
audio frames) plays in full through the same player with `TAGFORCE_PMF=<file>` (test hook of `mpeg.c`: swaps the
file of any movie the game opens; here the title's), with the sound in the WAV and the return to the title. Inside a duel the clip comes out through the same `movie_play_simple2` (`dd_movie_show`, `libduel_draw/dd_chara06.c`: block of `0x17CC00`, ring of
160 packets, which fits: 160 × 2152 + 2 frames + sound < 0x17CC00), but it was not seen in a match: it only plays when the pair (character, card) of the summoner is in `dmgr_cutin_attack`/`dmgr_cutin_effect`
(`libduel_mgr/dmgr_event.c`: Jaden + Flame Wingman 6344, Zane + Cyber Dragon 6485...) or in the card zoom of the
tutorial events (cards 4027 and 5224, `YgSys_IsDuelOption(0)`); nine attract-mode demos (`TAGFORCE_RTC=1..9`,
250-330 s) summoned none, and the Database → Tutorial path shows the `libtutoriallist` list empty (see the findings). Frames in `build/host/frames_7a/*.png` (gitignored).

| File | What |
|---|---|
| `platform/pc/mpeg.c` | `sceMpeg*` (all 25 that `movie.c`/`pmf_umd.c` call). The ring (the game's `SceMpegRingbuffer` of 0x80 bytes) keeps only capacity, packets with data, callback and argument: `RingbufferPut` calls the game's callback (`ringbufferCallBack`, reads N blocks of 2 KB from the file) and adds what it returned; `AvailableSize` = capacity − packets; each `GetAvcAu`/`GetAtracAu` drains the ring to 1 packet (the game's reader thread keeps feeding until the end of the stream) and, when both streams have ended, to 0 (the main loop ends on "reader paused and ring free"). Nothing in the ring is demultiplexed: the file behind it is found by the fd (`cbArg` is the game's `MovieFile`, fd in the first word; `host_io_fd_path` of `io.c`). Video: one `ffmpeg -i x.pmf -an -f rawvideo -pix_fmt rgba -fps_mode passthrough pipe:1` per movie, read one frame ahead in `GetAvcAu` (end of the pipe = `0x80618001`, no data) and copied in `AvcDecode` into the game's 512-wide 8888 buffer (`got` = 1). Audio: the MPEG-PS private stream 1 is demultiplexed here (walking the packets from the PSMF header offset: pack `BA` of 14 + stuffing, PES with a 16-bit size, 4-byte private sub-header); the Atrac3+ frames (`0F D0 ss ss 00 00 00 00`, size = `(ss & 0x3FF) * 8 + 16`) lose the 8-byte header and go into a RIFF/AT3 with the `fmt` of the game's own clips (`WAVE_FORMAT_EXTENSIBLE`, Atrac3+ GUID, block align 744 in the opening) for `host_at3_decode` of `atrac.c` (cache `~/.cache/tagforce/at3/<hash>.pcm`, mmap); `AtracDecode` delivers 2048 stereo frames per call, zeros at the end. Timestamps as PPSSPP does: first pts from the header (0x56, 90000 in all PMFs), +3003 per video AU, +4180 per audio AU; the game's `avsync_Compare` stays "in sync". `QueryStreamOffset/Size` read the PSMF header (offset at 8, size at 0xC, width/height at 0x8E/0x8F × 16); `QueryMemSize` 0x10000, `RingbufferQueryMemSize` packets × 2152, `QueryAtracEsSize` 2112/8192, `InitAu` pts/dts −1; `Delete` kills the ffmpeg and unmaps the PCM. Without ffmpeg: empty video and silent audio with the stream's duration (the game shows nothing and ends), without freezing |
| `platform/pc/kernel.c` | `sceKernelRegisterSubIntrHandler/Release/Enable/DisableSubIntr` for interrupt 30 (vblank): a kernel thread of priority 0 (`vblank_intr`, created on the first registration) calls the handlers at every vblank; `movie.c` registers `vblankHandler`, which sets the event flag that the display thread and the main loop wait on (without it the video never advanced). `thread_end` and `host_cpu_leave` release the GL context (`host_gfx_release`): the movie's display thread draws (`sceDisplaySetFrameBuf`) and then dies; dying as the owner of the context, the next `glXMakeCurrent` from another thread gave `BadAccess` and killed the process at the end of the video. **Freeze fix** (below) and `SIGUSR1` prints the state of each game thread (name, priority, what it waits on, object, deadline) |
| `platform/pc/ge.c` | real `sceDmacMemcpy` (memcpy) that notes the last EDRAM address written by the CPU; `sceDisplaySetFrameBuf` of that address uploads the pixels (8888, 272 lines, `bufw` stride) to the FBO of the offset before presenting: this is the path of the movie's frames (`swap_buffer`: DMA to 0x88000/0x110000 and `SetFrameBuf`) |
| `platform/pc/io.c` | keeps the host path of each fd; `host_io_fd_path` |
| `platform/pc/atrac.c` | `decode` became `host_at3_decode` (exported) |

### 9.1 Findings

- **The "frames stop" freeze (step 5a, 3 in ~15 rounds) was a race condition in the scheduler's `block()`.** Reproduced in 3 of 3 demos of 330 s (`TAGFORCE_RTC=1,2,3`, stopping at 97, 153 and 193 s, on different screens: title, duel, presentation). The `SIGUSR1` dump showed `_main`, `Snd_ThreadMain` and
  `vblank_intr` all in "delay" with the deadline 14 s in the past, and gdb (the game must run *under* gdb: `ptrace_scope` prevents attaching) showed them in `pthread_cond_wait` **without timeout**. `block()` read the clock twice: `ready(me)` (has the deadline passed?) and then `now < deadline` (sleep with timeout?). When the deadline passed between the two reads, the thread considered itself "not ready" and went to the wait without timeout, counting on a broadcast that only comes from whoever calls `block()`; the others woke, saw it as the best (priority 0) and also waited for it. With the vblank thread (a deadline every 16 ms) the window was hit within minutes.
  Fix: one clock read per round, used in both tests (`ready_at`). Afterwards: 3 of 3 demos of 330 s
  whole (title → opening → demo → title → opening again), none stopped.
- **How the game plays a PMF (`BOOT/movie.c`, Sony's PSMF sample code):** `movie_play_simple2` receives the memory block
  (5 MB on the title, `0x17CC00` for the duel clips), a ring of `packets << 2` packets (256 and 160), `sceMpegCreate` with
  width 512, mode 0; reads 2 KB of the header for `QueryStreamOffset/Size`; registers the AVC and Atrac streams; two frame buffers of 0x88000
  (512×272×4, `sceDisplaySetFrameBuf(buf, 0x200, 3, 1)` = 8888) and two sound buffers of `out_size`
  (8192: 2048 stereo frames, `sceWaveAudioSetSample(0, 0x800)`); three threads (display 0x3E, reader 0x40,
  sound 0x3D; the main thread moves to 0x3F) and a vblank handler. Main loop, per vblank: `GetAtracAu` →
  `AtracDecode` (the first one, `init` = 1, is not committed), `GetAvcAu` → `AvcDecode` (`got` = 1 commits the
  frame with the AU's pts, `((int *)au)[1]`); `0x80618001` from the `GetAu`s is "no data" and is tolerated. The display starts
  when both rings are full and the reader stopped (`startCheck`); the display thread shows one frame every
  two vblanks, holding or dropping it by the sound's `pts` (`avsync_Compare`, ±2 frames); end = reader
  paused (whole stream fed) and ring free; then `AvcDecodeStop` (`got` = 0 here) and the threads end with
  flags 8/0xFF. `YgSys_Movie_PlayFile` (`sndapi.c`) always passes `flags | 1`: "mute" only skips `sceWaveInit`/`sceWaveExit`,
  the sound comes out through `sceWaveAudioWriteBlocking(0, vol, vol)` with the BGM volume. Skipping: any button with `flags & 2`
  (opening), × or Start.
- **PMF = 2048-byte PSMF header + MPEG-PS:** all 47 `movie/*.pmf` are 480×272, stereo 44.1 kHz,
  first pts 90000, `offset + size == file size`. ffmpeg demultiplexes the H.264 directly from the `.pmf`
  (without `-skip_initial_bytes`), but **does not see the Atrac3+ of private stream 1** (sub-id 0x00), hence the hand demux.
  Opening: 21897 video PES, 1940 audio frames of 752 bytes (90.09 s) against 89.5 s of video.
- **No frame cache**: 90 s of RGBA 480×272 is 1.4 GB; ffmpeg decodes that size at hundreds of fps,
  so the pipe (1 MB, ~2 frames of slack) is enough and the cost per `AvcDecode` is one `read` of 522 KB. The whole audio
  is decoded at the first `GetAu` (once per machine, then cached), ~150 ms for the opening.
- The real `sceMpegRingbufferPut` calls the callback with up to `packets` packets and the game reads whole blocks; at the end of the
  file the read falls to 0 and the reader stops only by `total == stream_size`: that is why the header size has to
  match the file (it matches in all 47).
- **Pad script up to the main menu with the opening playing** (`TAGFORCE_RTC=1`, read:mask): `240:4000:3`
  skips the opening, `400:8` Start, `520:4000` New Game, `700:4000` opens the OSK (the empty name is refused by Start:
  "A name must be entered"), `850:8` Start, `930:4000` confirms, `1050:40,1060:40` Database (the disabled Free Duel is
  skipped by the cursor), `1100:4000`, `1200:40,1210:40,1250:4000` Tutorial. The tutorial list
  (`database/tutoriallist.ehp`) appears with the Duel/Deck Edit tabs and **no entries**: × does nothing. To check whether it is
  the list text that is not drawn or whether the entries depend on something (save, region).
- **Variables:** `TAGFORCE_PMF=<file.pmf>` plays that file in place of the movie the game opened;
  `TAGFORCE_TRACE_ATRAC=1` leaves the demultiplexed `.at3` of the movie in the cache to compare by hand.
- **Missing:** the clip inside a real duel (path and conditions above); `sceMpegAvcDecodeMode` (the game does not call it:
  always 8888); `got` = 0 in `AvcDecodeStop` (the firmware may return the last delayed frame of the decoder;
  the game would only do one extra `dispbuf_dataSet`); the 2 KB header and the offset are read from the PSMF, but the size and
  sample rate of the audio are fixed at 2 channels / 44.1 kHz (all 47 PMFs are like that).

## 10. Step 7b: first test with a real keyboard (2026-11-14)

Only `platform/pc/` and `tools/host_link.py` change (`make host-check` 0 failures, `make host-run` alive). Findings from a
session played by hand (title → story → Deck Edit → start of a duel in Slifer Red Dorm):

- **The window under a tiling WM (Hyprland):** the WM ignored the requested size and the frame came out in a corner. `host_present`
  fits the frame to the real size (`ConfigureNotify`), with the 480:272 ratio and black bars.
- **"Cancel load?" on Continue:** the game's newlib defines `fread` (`BOOT/libc_stdio.c`, with its `FILE`) and that
  definition interposes glibc's in the executable; `fread` in `utility.c` on a glibc `FILE` read 0 bytes and the game
  reported corrupted data (`0x80110326`). The load uses `read()`; `host_link.py` refuses `platform/pc` objects that call
  `fread`/`fwrite`/`fflush`/`fgets`/`fputs`/`fseek`/`ftell`/`getc`/`putc`/`ungetc`/`vfprintf` when BOOT defines them.
  With a save, the title's cursor already starts on "Continue".
- **Card frame in blocks (Deck Edit):** a sprite (prim 6) flipped on exactly one axis is drawn rotated
  (the texture coordinates of the two corners off the diagonal swap, PPSSPP's `RotateUV`). The frame stores the
  side borders lying down (78×15 texels) and draws them that way; the art (DXT1 128×64 in three pieces) was right.
- **Player name:** with a window and without `TAGFORCE_OSK`, the OSK stays VISIBLE and the keyboard types (text in the
  title bar; Enter confirms, Esc cancels). Without a window the previous behavior holds (`TAGFORCE_OSK` or "Player").
- **Duel stuck before rock-paper-scissors:** the game requests `duel/cutin_da_faces/DA_boy_R10.gim` and the disc has
  `da_boy_R10.gim`; the PSP's file systems ignore case. `host_path` swaps each missing component
  for the directory entry that matches without case. (The game repeats the opening forever: 13.5 million lines in the log.)
- **Test tools:** `TAGFORCE_PADFILE=file` (the pad mask, in hex, read from the file on every read:
  drives a round without a live window, together with `TAGFORCE_DUMP` with a fixed name); `TAGFORCE_GE_TRACE` also
  prints the position and texel of the vertices (all of them when the draw has up to 8).
- **Cards with red and blue swapped:** the colors of the DXT blocks are RGB565 with red in the HIGH bits (as in
  PPSSPP's `DecodeColors` and the `c565` of `tools/gim.py`), the opposite of the GE's 5650; `dxt_decode` used 5650. Every DXT texture came out swapped: the blue back of the cards on the field and the art of the cards (`cardh`/`cardm`).
- **SIGSEGV at the start of the duel:** `func_0882228C` (`libduel_draw/dd_action_menu.c`, `draw_before` callback of the current window)
  was `void` in the draft; `menu_draw` uses the return as the list (`*dl = ...`) and on x86 it came out 0. With the return the function matches (58 → 0). Same class, fixed without losing the match: `func_08821954`,
  `func_0882382C`, `func_08824D7C`, `fld_sctab_draw_text(2)` (they ended on a call that returns the list; on the PSP the `v0` survived by chance). Check the other `MenuWidget` callbacks when writing new ones.
