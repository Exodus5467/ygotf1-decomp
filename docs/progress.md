# Decompilation progress

> English translation of [original/progress.md](original/progress.md) (pt-BR). The Portuguese file is the reference; if they differ, it wins.

Generated from the `@range` headers of `src/` and the `matched`/`asm` marks in `symbols/`;
update when a file is closed. Numbers from the ByteMatch report of 2026-11-18 (round 43) (`python3 tools/bytematch.py`).

| Module | Code matching | Fuzzy | Functions matching |
|---|---|---|---|
| total | 99.0% | 99.8% | 10999 / 11036 |
| BOOT | 97.7% | 98.4% | 2177 / 2205 |
| libduel_eng | 98.8% | 100.0% | 3424 / 3429 |
| libhtml_view | 100.0% | 100.0% | 16 / 16 |
| liblabo | 100.0% | 100.0% | 13 / 13 |
| libpassword | 100.0% | 100.0% | 33 / 33 |
| libtutoriallist | 100.0% | 100.0% | 26 / 26 |
| libduelrecord | 100.0% | 100.0% | 27 / 27 |
| libduel_mgr | 100.0% | 100.0% | 158 / 158 |
| libselect_card | 100.0% | 100.0% | 207 / 207 |
| libcardalbum | 100.0% | 100.0% | 68 / 68 |
| libcharalist | 100.0% | 100.0% | 50 / 50 |
| libconv_machine | 100.0% | 100.0% | 47 / 47 |
| liblimitlist | 100.0% | 100.0% | 62 / 62 |
| librecipe_viewer | 100.0% | 100.0% | 69 / 69 |
| libdeck | 100.0% | 100.0% | 328 / 328 |
| libdeck_swap | 100.0% | 100.0% | 204 / 204 |
| libdeck_tutorial | 100.0% | 100.0% | 293 / 293 |
| libshop | 100.0% | 100.0% | 223 / 223 |
| libtitle | 100.0% | 100.0% | 434 / 434 |
| libtutorial | 100.0% | 100.0% | 207 / 207 |
| libfield | 100.0% | 100.0% | 652 / 652 |
| libstory | 99.8% | 100.0% | 675 / 676 |
| libduel_draw | 98.6% | 100.0% | 1606 / 1609 |

Functions "in asm" stay in the `.c` as `// @asm A-B`, with the equivalent C under `#ifdef NON_MATCHING`
(functional draft, not yet byte-identical).

## Largest pieces still without C

None (2026-10-30): all the `.text` of every module is in `.c`. What is missing are the functions in `@asm` (C under `NON_MATCHING`), listed per file in the sections below. Since 2026-11-15 (round 33) the debug menu (`src/libduel_draw/dd_debug_menu.c`) also has C and matches: there is no function without C.

## BOOT (225 files, 2173 functions matching, 11 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`crt0.c`](../src/BOOT/crt0.c) | 0x08804000-0x08804A0C | 0 | 1 | crt0 and the newlib syscall layer (GCC, `asm` functions with portable C under `#else`): _start, entry threads, `_exit`, sbrk, file stubs |
| [`crt0_gcc.c`](../src/BOOT/crt0_gcc.c) | 0x08804000-0x08804A04+ | 28 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libgu.c`](../src/BOOT/libgu.c) | 0x08804A0C-0x08805EC4 | 0 | 0 | SDK libgu (sceGu*, names from the NIDs): display lists, signals, calls, state, screen buffers and drawing |
| [`libgu_gcc.c`](../src/BOOT/libgu_gcc.c) | 0x08804A0C-0x08805E98+ | 41 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libgu_state.c`](../src/BOOT/libgu_state.c) | 0x08805EC4-0x08807070 | 0 | 1 | libgu: GE state commands (drawing arrays/bezier/spline, sprites, image copy, clear, lights, material, texture, CLUT, fog, tests, blend, bone matrices) |
| [`libgu_state_gcc.c`](../src/BOOT/libgu_state_gcc.c) | 0x08805EC4-0x08807034+ | 56 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libgu_ctx.c`](../src/BOOT/libgu_ctx.c) | 0x08807070-0x088087F8 | 5 | 0 | libgu: list contexts, initialization, sceGuDebugPrint/Flush, sceDisplaySetVblankCallback |
| [`libgu_ctx_gcc.c`](../src/BOOT/libgu_ctx_gcc.c) | 0x08807070-0x08808790+ | 20 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libm.c`](../src/BOOT/libm.c) | 0x088087F8-0x0880A5C0 | 0 | 0 | newlib float libm (fdlibm): sin/cos/tan kernels, atan2f, sqrtf and SVID wrappers, abs |
| [`nl_ef_asin.c`](../src/BOOT/nl_ef_asin.c) | 0x088087F8-0x088087F8+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_ef_atan2.c`](../src/BOOT/nl_ef_atan2.c) | 0x08808AE0-0x08808AE0+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_ef_rem_pio2.c`](../src/BOOT/nl_ef_rem_pio2.c) | 0x08808D2C-0x08808D2C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_ef_sqrt.c`](../src/BOOT/nl_ef_sqrt.c) | 0x0880907C-0x0880907C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libm_kf_cos.c`](../src/BOOT/libm_kf_cos.c) | 0x088091A0-0x088091A0+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libm_kf_rem_pio2.c`](../src/BOOT/libm_kf_rem_pio2.c) | 0x088092C0-0x088092C0+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libm_kf_sin.c`](../src/BOOT/libm_kf_sin.c) | 0x08809A80-0x08809A80+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_s_isinf.c`](../src/BOOT/nl_s_isinf.c) | 0x08809B54-0x08809B54+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_s_isnan.c`](../src/BOOT/nl_s_isnan.c) | 0x08809B88-0x08809B88+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_s_matherr.c`](../src/BOOT/nl_s_matherr.c) | 0x08809BAC-0x08809BAC+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_sf_atan.c`](../src/BOOT/nl_sf_atan.c) | 0x08809BB4-0x08809BB4+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_sf_copysign.c`](../src/BOOT/nl_sf_copysign.c) | 0x08809E50-0x08809E50+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_sf_cos.c`](../src/BOOT/nl_sf_cos.c) | 0x08809E70-0x08809E70+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libm_sf_fabs.c`](../src/BOOT/libm_sf_fabs.c) | 0x08809F38-0x08809F38+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_sf_floor.c`](../src/BOOT/nl_sf_floor.c) | 0x08809F4C-0x08809F4C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_sf_isnan.c`](../src/BOOT/nl_sf_isnan.c) | 0x0880A028-0x0880A028+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_sf_scalbn.c`](../src/BOOT/nl_sf_scalbn.c) | 0x0880A03C-0x0880A03C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libm_sf_sin.c`](../src/BOOT/libm_sf_sin.c) | 0x0880A154-0x0880A154+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_wf_asin.c`](../src/BOOT/nl_wf_asin.c) | 0x0880A220-0x0880A220+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libm_wf_atan2.c`](../src/BOOT/libm_wf_atan2.c) | 0x0880A340-0x0880A340+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libm_wf_sqrt.c`](../src/BOOT/libm_wf_sqrt.c) | 0x0880A484-0x0880A484+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_abs.c`](../src/BOOT/nl_abs.c) | 0x0880A5B4-0x0880A5B4+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_stdlib.c`](../src/BOOT/libc_stdlib.c) | 0x0880A5C0-0x0880C040 | 1 | 0 | newlib: atexit, bsearch, `_calloc_r`, quorem/`_dtoa_r`, `__errno`, exit |
| [`libc_stdlib_gcc.c`](../src/BOOT/libc_stdlib_gcc.c) | 0x0880A5C0-0x0880A820+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_bsearch.c`](../src/BOOT/nl_bsearch.c) | 0x0880A694-0x0880A694+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_callocr.c`](../src/BOOT/nl_callocr.c) | 0x0880A764-0x0880A764+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_dtoa.c`](../src/BOOT/nl_dtoa.c) | 0x0880AAC4-0x0880AAC4+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_errno.c`](../src/BOOT/nl_errno.c) | 0x0880BF10-0x0880BF10+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_exit.c`](../src/BOOT/nl_exit.c) | 0x0880BF40-0x0880BF40+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_stdio.c`](../src/BOOT/libc_stdio.c) | 0x0880C040-0x0880CDD4 | 0 | 0 | newlib stdio: fflush, `__sinit`, findfp, fvwrite |
| [`nl_fflush.c`](../src/BOOT/nl_fflush.c) | 0x0880C040-0x0880C040+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_findfp.c`](../src/BOOT/nl_findfp.c) | 0x0880C13C-0x0880C330+ | 5 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_fread.c`](../src/BOOT/nl_fread.c) | 0x0880C3B4-0x0880C3B4+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_freer.c`](../src/BOOT/nl_freer.c) | 0x0880C4D0-0x0880C74C+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_stdio_gcc.c`](../src/BOOT/libc_stdio_gcc.c) | 0x0880C888-0x0880C888+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_fvwrite.c`](../src/BOOT/nl_fvwrite.c) | 0x0880C8EC-0x0880C8EC+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_fwalk.c`](../src/BOOT/nl_fwalk.c) | 0x0880CCCC-0x0880CCCC+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_malloc.c`](../src/BOOT/libc_malloc.c) | 0x0880CDD4-0x0880DC98 | 0 | 0 | newlib dlmalloc: `_malloc_r`, `_free_r`, smakebuf, trim, memalign |
| [`libc_malloc_gcc.c`](../src/BOOT/libc_malloc_gcc.c) | 0x0880CDD4-0x0880CF34+ | 7 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_iswspace.c`](../src/BOOT/nl_iswspace.c) | 0x0880CDFC-0x0880CDFC+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_makebuf.c`](../src/BOOT/nl_makebuf.c) | 0x0880CF9C-0x0880CF9C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_malign.c`](../src/BOOT/nl_malign.c) | 0x0880D104-0x0880D104+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_memalignr.c`](../src/BOOT/nl_memalignr.c) | 0x0880D144-0x0880D144+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_malloc.c`](../src/BOOT/nl_malloc.c) | 0x0880D2CC-0x0880D2FC+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_mallocr.c`](../src/BOOT/nl_mallocr.c) | 0x0880D32C-0x0880D554+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_mbrtowc.c`](../src/BOOT/nl_mbrtowc.c) | 0x0880DA9C-0x0880DB10+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_mbtowc_r.c`](../src/BOOT/nl_mbtowc_r.c) | 0x0880DB70-0x0880DB70+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_memchr.c`](../src/BOOT/libc_memchr.c) | 0x0880DBB0-0x0880DBB0+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_mem.c`](../src/BOOT/libc_mem.c) | 0x0880DC98-0x0880E700 | 0 | 0 | newlib: memchr/memcpy/memmove/memset and related |
| [`libc_memcmp.c`](../src/BOOT/libc_memcmp.c) | 0x0880DC98-0x0880DC98+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_memcpy.c`](../src/BOOT/nl_memcpy.c) | 0x0880DD1C-0x0880DD1C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_mem_gcc.c`](../src/BOOT/libc_mem_gcc.c) | 0x0880DE40-0x0880E234+ | 3 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_memset_gcc.c`](../src/BOOT/libc_memset_gcc.c) | 0x0880E140-0x0880E140+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_reent.c`](../src/BOOT/libc_reent.c) | 0x0880E280-0x0880E520+ | 4 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_mprec.c`](../src/BOOT/libc_mprec.c) | 0x0880E700-0x0880F60C | 0 | 0 | newlib mprec: Balloc, multadd, hi0bits/lo0bits, i2b, mult, pow5mult, lshift, cmp, diff, ulp, b2d/d2b, ratio |
| [`libc_mprec_gcc.c`](../src/BOOT/libc_mprec_gcc.c) | 0x0880E700-0x0880F56C+ | 17 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_misc.c`](../src/BOOT/libc_misc.c) | 0x0880F60C-0x08810BA8 | 0 | 0 | newlib: printf, qsort, rand/srand, `__srefill`, `_snprintf_r`, reent.c functions |
| [`nl_printf.c`](../src/BOOT/nl_printf.c) | 0x0880F60C-0x0880F64C+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_qsort.c`](../src/BOOT/nl_qsort.c) | 0x0880F69C-0x0880F69C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_rand.c`](../src/BOOT/nl_rand.c) | 0x0880FF70-0x0880FFA8+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_misc_gcc.c`](../src/BOOT/libc_misc_gcc.c) | 0x08810038-0x08810ADC+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_reallocr.c`](../src/BOOT/nl_reallocr.c) | 0x088100A0-0x088100A0+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_reent.c`](../src/BOOT/nl_reent.c) | 0x088105F8-0x08810854+ | 4 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_refill.c`](../src/BOOT/nl_refill.c) | 0x08810904-0x08810940+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_snprintf.c`](../src/BOOT/nl_snprintf.c) | 0x08810B38-0x08810BA8+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_string.c`](../src/BOOT/libc_string.c) | 0x08810BA8-0x088126F8 | 0 | 0 | newlib: strcat/strchr/strcmp/strcpy/strlen/strncmp/strncpy/strstr and strtok |
| [`nl_sprintf.c`](../src/BOOT/nl_sprintf.c) | 0x08810C2C-0x08810C94+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_sscanf.c`](../src/BOOT/nl_sscanf.c) | 0x08810D14-0x08810D9C+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_stdio.c`](../src/BOOT/nl_stdio.c) | 0x08810E24-0x08810FA0+ | 4 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_strcasecmp.c`](../src/BOOT/libc_strcasecmp.c) | 0x08810FD0-0x08810FD0+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_strcat.c`](../src/BOOT/libc_strcat.c) | 0x0881106C-0x0881106C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_strchr.c`](../src/BOOT/libc_strchr.c) | 0x08811118-0x08811118+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_strcmp_gcc.c`](../src/BOOT/libc_strcmp_gcc.c) | 0x08811218-0x08811218+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_strcpy.c`](../src/BOOT/libc_strcpy.c) | 0x0881128C-0x0881128C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_strlen_gcc.c`](../src/BOOT/libc_strlen_gcc.c) | 0x08811324-0x08811324+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_strncmp.c`](../src/BOOT/nl_strncmp.c) | 0x0881133C-0x0881133C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_strncpy.c`](../src/BOOT/nl_strncpy.c) | 0x08811458-0x08811458+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_strrchr.c`](../src/BOOT/libc_strrchr.c) | 0x088115E0-0x088115E0+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`libc_strstr.c`](../src/BOOT/libc_strstr.c) | 0x08811648-0x08811648+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_strtod.c`](../src/BOOT/nl_strtod.c) | 0x088116A4-0x088116A4+ | 1 | 0 | GCC track: newlib 1.12.0 `strtod.c` unchanged (`_strtod_r`) |
| [`strtol.c`](../src/BOOT/strtol.c) | 0x088126F8-0x08813108 | 8 | 0 | newlib strtod/strtof/strtol/strtoul and the `_r` versions for long, long long and unsigned |
| [`nl_ungetc.c`](../src/BOOT/nl_ungetc.c) | 0x08813108-0x088131F8+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`ungetc.c`](../src/BOOT/ungetc.c) | 0x08813108-0x08813390 | 0 | 0 | newlib ungetc, `__submore` |
| [`nl_vfprintf.c`](../src/BOOT/nl_vfprintf.c) | 0x08813390-0x088150E0+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfprintf.c`](../src/BOOT/vfprintf.c) | 0x08813390-0x088151B8 | 0 | 0 | newlib `__sprint`, `__sbprintf`, vfprintf, cvt, exponent; `_vfprintf_r` in asm |
| [`nl_vfscanf.c`](../src/BOOT/nl_vfscanf.c) | 0x088151B8-0x08816284+ | 5 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfscanf.c`](../src/BOOT/vfscanf.c) | 0x088151B8-0x0881635C | 0 | 0 | newlib vfscanf and `__sccl`; `__svfscanf_r` transcribed from the asm |
| [`nl_vsprintf.c`](../src/BOOT/nl_vsprintf.c) | 0x0881635C-0x088163D0+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`wcrtomb.c`](../src/BOOT/wcrtomb.c) | 0x0881635C-0x08816B1C | 0 | 0 | newlib vsprintf, wcrtomb/wcsrtombs, `_wctomb_r` (UTF-8/SJIS/EUC-JP/JIS), `_write_r` |
| [`nl_wcrtomb.c`](../src/BOOT/nl_wcrtomb.c) | 0x08816420-0x0881648C+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_wcsrtombs.c`](../src/BOOT/nl_wcsrtombs.c) | 0x088164DC-0x08816634+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_wctomb_r.c`](../src/BOOT/nl_wctomb_r.c) | 0x08816694-0x08816694+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`wcrtomb_gcc.c`](../src/BOOT/wcrtomb_gcc.c) | 0x08816AB4-0x08816AB4+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`nl_wsetup.c`](../src/BOOT/nl_wsetup.c) | 0x08816B1C-0x08816B1C+ | 1 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`wsetup.c`](../src/BOOT/wsetup.c) | 0x08816B1C-0x08816C3C | 0 | 0 | newlib `__swsetup` |
| [`libgcc.c`](../src/BOOT/libgcc.c) | 0x08816C3C-0x08817784 | 3 | 0 | libgcc `__muldi3`, `__udivdi3`/`__umoddi3` |
| [`fpbit.c`](../src/BOOT/fpbit.c) | 0x08817784-0x08817D70 | 0 | 0 | libgcc fp-bit: pack/unpack, add/subtract, comparisons, conversions, negation |
| [`fpbit_pkf.c`](../src/BOOT/fpbit_pkf.c) | 0x08817784-0x088178B4+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`fpbit_sf.c`](../src/BOOT/fpbit_sf.c) | 0x08817978-0x088179A8+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`fpbit_pkd.c`](../src/BOOT/fpbit_pkd.c) | 0x088179F4-0x08817C5C+ | 2 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`fpbit_df.c`](../src/BOOT/fpbit_df.c) | 0x08817D70-0x08818E64 | 17 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`cwfiles/mw_psp_support.c`](../src/BOOT/cwfiles/mw_psp_support.c) | 0x08818E64-0x08818E74 | 2 | 0 | original file `cwfiles/mw_psp_support.c` (before, the first two functions of ccc.c): CodeWarrior runtime `_init`/`_fini`, empty |
| [`ccc.c`](../src/BOOT/ccc.c) | 0x08818E74-0x08819BEC | 1 | 2 | Sony's libccc (sceCcc*): UTF-8/UTF-16/SJIS encoding, validation, strlen, error characters, tables |
| [`ccc_gcc.c`](../src/BOOT/ccc_gcc.c) | 0x08818E64-0x08819BCC+ | 26 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`fpu.c`](../src/BOOT/fpu.c) | 0x08819BEC-0x08819F0C | 0 | 0 | Sony's libfpu (sceFpu*): rounding, max/min, fmod/frac, sign/zero/denormal/inf tests, NaN, FCR31 |
| [`fpu_gcc.c`](../src/BOOT/fpu_gcc.c) | 0x08819BEC-0x08819EDC+ | 36 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_math.c`](../src/BOOT/vfpu_math.c) | 0x08819F0C-0x0881AB1C | 0 | 2 | libvfpu (`asm` functions with portable C): sceFpuIsInfOrNaN, sceFpuSin/Cos/Atan/Asin/Acos, Vector2 |
| [`vfpu_math_gcc.c`](../src/BOOT/vfpu_math_gcc.c) | 0x08819F0C-0x0881AAA0+ | 39 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_vec3.c`](../src/BOOT/vfpu_vec3.c) | 0x0881AB1C-0x0881B244 | 0 | 0 | libvfpu: sceVfpuVector3* |
| [`vfpu_vec3_gcc.c`](../src/BOOT/vfpu_vec3_gcc.c) | 0x0881AB1C-0x0881B1BC+ | 35 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_vec4.c`](../src/BOOT/vfpu_vec4.c) | 0x0881B244-0x0881B974 | 0 | 0 | libvfpu: sceVfpuVector4* |
| [`vfpu_vec4_gcc.c`](../src/BOOT/vfpu_vec4_gcc.c) | 0x0881B244-0x0881B904+ | 47 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_mat.c`](../src/BOOT/vfpu_mat.c) | 0x0881B974-0x0881C4E4 | 0 | 0 | libvfpu: Matrix2, Matrix3 and the first Matrix4 functions |
| [`vfpu_mat_gcc.c`](../src/BOOT/vfpu_mat_gcc.c) | 0x0881B974-0x0881C4BC+ | 36 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_mat4.c`](../src/BOOT/vfpu_mat4.c) | 0x0881C4E4-0x0881CD50 | 0 | 0 | libvfpu: 4x4 matrix product, transforms, rotations, trace, determinant, adjugate, inverse, shadow, orthonormalization |
| [`vfpu_mat4_gcc.c`](../src/BOOT/vfpu_mat4_gcc.c) | 0x0881C4E4-0x0881CCFC+ | 17 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_scalar.c`](../src/BOOT/vfpu_scalar.c) | 0x0881CD50-0x0881D214 | 0 | 0 | libvfpu: sceVfpuScalar* (trig, exp/log, pow, rounding) |
| [`vfpu_scalar_gcc.c`](../src/BOOT/vfpu_scalar_gcc.c) | 0x0881CD50-0x0881D1F0+ | 22 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_color.c`](../src/BOOT/vfpu_color.c) | 0x0881D214-0x0881D8A8 | 0 | 0 | libvfpu: sceVfpuColor* (8888/4444/5551/565 conversions) and sceVfpuRand* |
| [`vfpu_color_gcc.c`](../src/BOOT/vfpu_color_gcc.c) | 0x0881D214-0x0881D870+ | 38 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_proj.c`](../src/BOOT/vfpu_proj.c) | 0x0881D8A8-0x0881DE88 | 0 | 0 | libvfpu: view, perspective, ortho, frustum, look_at, point projection |
| [`vfpu_proj_gcc.c`](../src/BOOT/vfpu_proj_gcc.c) | 0x0881D8A8-0x0881DE30+ | 9 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_quat.c`](../src/BOOT/vfpu_quat.c) | 0x0881DE88-0x0881EB0C | 0 | 0 | libvfpu: quaternions, slerp, log/exp, Euler zyx/xyz/yxz |
| [`vfpu_quat_gcc.c`](../src/BOOT/vfpu_quat_gcc.c) | 0x0881DE88-0x0881EAD0+ | 23 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`vfpu_mem.c`](../src/BOOT/vfpu_mem.c) | 0x0881EB0C-0x0881F6E4 | 1 | 0 | libvfpu: memcpy/memmove/memset through the VFPU, register context, random generator state |
| [`vfpu_mem_gcc.c`](../src/BOOT/vfpu_mem_gcc.c) | 0x0881EB0C-0x0881F63C+ | 9 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`gzip.c`](../src/BOOT/gzip.c) | 0x0881F6E4-0x0881FFB0 | 1 | 0 | libdeflt: gzip header and the hand-written deflate decoder (portable C: full inflate) |
| [`gzip_gcc.c`](../src/BOOT/gzip_gcc.c) | 0x0881F6E4-0x0881F9B8+ | 6 | 0 | GCC track: original source (newlib/libgcc) compiled with Sony's psp-gcc |
| [`common/effect/eff_outline.c`](../src/BOOT/common/effect/eff_outline.c) | 0x0881FFB0-0x08820EBC | 9 | 0 | original file `common/effect/eff_outline.c` (before postfx.c): full-screen effects using work textures in VRAM: reduction, darkened copy, additive blends of shifted copies, and a CLUT threshold |
| [`common/efscrsys/efscrsys_node.c`](../src/BOOT/common/efscrsys/efscrsys_node.c) | 0x08820EBC-0x08822F84 | 3 | 0 | original file `common/efscrsys/efscrsys_node.c` (before postfx.c + ehf_args.c): full-screen effects using work textures in VRAM: reduction, darkened copy, additive blends of shifted copies, and a CLUT threshold; `EfsNode_GetGeneralParam`: conversion of EHF command arguments by destination letter (n o p q / O P Q N integers, f g h i / G H I F floats, r raw word) and source (F N f n V I v i), via macros |
| [`common/efscrsys/efs_efscr.c`](../src/BOOT/common/efscrsys/efs_efscr.c) | 0x08822F84-0x08822FE4 | 1 | 0 | original file `common/efscrsys/efs_efscr.c` (before ehf_cmd.c): EHF command handlers: windows and frame loops, raw GE words, transforms, per-message matrices, visibility spheres, billboards, bone matrix, scale, random shake, ring trails of one or two tracks smoothed by cyclic spline, key interpolation, callbacks |
| [`common/efscrsys/efs_frame.c`](../src/BOOT/common/efscrsys/efs_frame.c) | 0x08822FE4-0x0882315C | 4 | 0 | original file `common/efscrsys/efs_frame.c` (before ehf_cmd.c): EHF command handlers: windows and frame loops, raw GE words, transforms, per-message matrices, visibility spheres, billboards, bone matrix, scale, random shake, ring trails of one or two tracks smoothed by cyclic spline, key interpolation, callbacks |
| [`common/efscrsys/efs_ge.c`](../src/BOOT/common/efscrsys/efs_ge.c) | 0x0882315C-0x088231D0 | 2 | 0 | original file `common/efscrsys/efs_ge.c` (before ehf_cmd.c): EHF command handlers: windows and frame loops, raw GE words, transforms, per-message matrices, visibility spheres, billboards, bone matrix, scale, random shake, ring trails of one or two tracks smoothed by cyclic spline, key interpolation, callbacks |
| [`common/efscrsys/efs_geom.c`](../src/BOOT/common/efscrsys/efs_geom.c) | 0x088231D0-0x088245CC | 23 | 0 | original file `common/efscrsys/efs_geom.c` (before ehf_cmd.c + ehf_cmd2.c + ehf_cmd3.c + ehf_cmd4.c): EHF command handlers: windows and frame loops, raw GE words, transforms, per-message matrices, visibility spheres, billboards, bone matrix, scale, random shake, ring trails of one or two tracks smoothed by cyclic spline, key interpolation, callbacks (the same list repeats for each of the four sources) |
| [`common/efscrsys/efs_misc.c`](../src/BOOT/common/efscrsys/efs_misc.c) | 0x088245CC-0x088253FC | 14 | 0 | original file `common/efscrsys/efs_misc.c` (before ehf_cmd4.c): EHF command handlers: windows and frame loops, raw GE words, transforms, per-message matrices, visibility spheres, billboards, bone matrix, scale, random shake, ring trails of one or two tracks smoothed by cyclic spline, key interpolation, callbacks |
| [`common/efscrsys/efs_prim.c`](../src/BOOT/common/efscrsys/efs_prim.c) | 0x088253FC-0x0882644C | 12 | 0 | axis gizmo and primitives whose vertices come from following commands: start with a space in the list or external vertices, texture coordinates, colors, positions, camera-facing ribbon |
| [`common/efscrsys/efs_ptcl.c`](../src/BOOT/common/efscrsys/efs_ptcl.c) | 0x0882644C-0x088265CC | 1 | 0 | original file `common/efscrsys/efs_ptcl.c` (before particle.c): EHF particles: pool with aging, periodic emitter with position/velocity callbacks, box generators, moving box and disc with the rand3 generator |
| [`common/efscrsys/efs_ptcl_emi.c`](../src/BOOT/common/efscrsys/efs_ptcl_emi.c) | 0x088265CC-0x08828334 | 21 | 0 | original file `common/efscrsys/efs_ptcl_emi.c` (before particle.c + particle2.c + particle3.c): EHF particles: pool with aging, periodic emitter with position/velocity callbacks, box generators, moving box and disc with the rand3 generator; ring, tetrahedral, spherical-shell and cone generators, positions taken into model space, constant and radial velocities, movement, acceleration and drag |
| [`common/efscrsys/efs_ptcl_loc.c`](../src/BOOT/common/efscrsys/efs_ptcl_loc.c) | 0x08828334-0x08828590 | 3 | 0 | original file `common/efscrsys/efs_ptcl_loc.c` (before particle3.c): ring, tetrahedral, spherical-shell and cone generators, positions taken into model space, constant and radial velocities, movement, acceleration and drag |
| [`common/efscrsys/efs_ptcl_sha.c`](../src/BOOT/common/efscrsys/efs_ptcl_sha.c) | 0x08828590-0x08829184 | 7 | 0 | original file `common/efscrsys/efs_ptcl_sha.c` (before ptcl_draw.c): particles drawn as triangle-strip quads in camera space, fixed color or color by age keys, texture, size and sprite uv |
| [`common/efscrsys/efs_tex.c`](../src/BOOT/common/efscrsys/efs_tex.c) | 0x08829184-0x0882923C | 1 | 0 | original file `common/efscrsys/efs_tex.c` (before ptcl_draw.c): particles drawn as triangle-strip quads in camera space, fixed color or color by age keys, texture, size and sprite uv |
| [`common/efscrsys/efscrsys.c`](../src/BOOT/common/efscrsys/efscrsys.c) | 0x0882923C-0x0882AD90 | 26 | 0 | .efs effects: load with bytecode relocation, named roots with binary search, 0x300 instances in a circular list in the effects heap, per-phase command-tree interpreter, per-format arguments, nested instance commands |
| [`common/tgdraw/tgCamera.c`](../src/BOOT/common/tgdraw/tgCamera.c) | 0x0882AD90-0x0882AF90 | 6 | 0 | original file `common/tgdraw/tgCamera.c` (before camera.c): camera with look-at and the four GE lights, with activation bits re-emitted into the list |
| [`common/tgdraw/tgDraw.c`](../src/BOOT/common/tgdraw/tgDraw.c) | 0x0882AF90-0x0882AFF0 | 2 | 0 | original file `common/tgdraw/tgDraw.c` (before camera.c): camera with look-at and the four GE lights, with activation bits re-emitted into the list |
| [`common/tgdraw/tgLight.c`](../src/BOOT/common/tgdraw/tgLight.c) | 0x0882AFF0-0x0882B650 | 9 | 0 | original file `common/tgdraw/tgLight.c` (before camera.c): camera with look-at and the four GE lights, with activation bits re-emitted into the list |
| [`common/tgdraw/tgMeshFn.c`](../src/BOOT/common/tgdraw/tgMeshFn.c) | 0x0882B650-0x0882C414 | 11 | 0 | original file `common/tgdraw/tgMeshFn.c` (before camera.c + tms.c): camera with look-at and the four GE lights, with activation bits re-emitted into the list; TGMS geometry: relocation, materials with four texture layers, texture and draw hooks, environment-map callbacks, prims with a cache of eight bone matrices, culling by bounding box |
| [`common/tgdraw/tgModel.c`](../src/BOOT/common/tgdraw/tgModel.c) | 0x0882C414-0x0882D91C | 25 | 0 | original file `common/tgdraw/tgModel.c` (before tms.c + model.c + toon.c): TGMS geometry: relocation, materials with four texture layers, texture and draw hooks, environment-map callbacks, prims with a cache of eight bone matrices, culling by bounding box; models: TGMS geometry with bone and skin matrices, TGMT animations with cross-fade, decompressed animation buffers, TGMA material animation, copies of materials and textures, two draw passes with stencil and outline; toon shading ramps drawn in VRAM from the draw-context tables, texture hook for the layers lit by light 0, TGMT relocation |
| [`common/tgdraw/tgMotionFn.c`](../src/BOOT/common/tgdraw/tgMotionFn.c) | 0x0882D91C-0x0882ECAC | 8 | 0 | original file `common/tgdraw/tgMotionFn.c` (before toon.c + anim.c): toon shading ramps drawn in VRAM from the draw-context tables, texture hook for the layers lit by light 0, TGMT relocation; TGMT skeletal animation: depth-first walk of the hierarchy, translation/rotation/scale by Bezier keys and quaternions with slerp, cross-fade between two animations, quaternions packed into 16 bits |
| [`common/ehsys/ehfile.c`](../src/BOOT/common/ehsys/ehfile.c) | 0x0882ECAC-0x0882FC3C | 29 | 0 | VFS, 29 functions |
| [`common/ehsys/ehflash.c`](../src/BOOT/common/ehsys/ehflash.c) | 0x0882FC3C-0x088336B0 | 43 | 0 | original file `common/ehsys/ehflash.c` (before ehf.c + ehp.c): EHF animation player, Flash-like format in twips: file/instance accessors, timeline with place/remove commands, clip pool in depth-ordered circular lists, per-tick advance, drawing with stencil mask, color transform and 2D matrices; EHP packages: binary search by name or pointer, relocation by extension with ptrs.txt, TGMA/TGMT, TMS, EHF and GIM, registered handlers, synchronous and asynchronous loading, table of mounted packages, 2D projection |
| [`common/ehsys/ehfolder.c`](../src/BOOT/common/ehsys/ehfolder.c) | 0x088336B0-0x0883451C | 23 | 0 | original file `common/ehsys/ehfolder.c` (before ehp.c): EHP packages: binary search by name or pointer, relocation by extension with ptrs.txt, TGMA/TGMT, TMS, EHF and GIM, registered handlers, synchronous and asynchronous loading, table of mounted packages, 2D projection |
| [`common/ehsys/ehge.c`](../src/BOOT/common/ehsys/ehge.c) | 0x0883451C-0x08835650 | 17 | 0 | GE/libgu initialization, end of frame with the 30 fps limit and the flip callback, drawing targets, BMP/TGA captures to host0:, GE state tracker with the table of default values |
| [`common/ehsys/ehgim.c`](../src/BOOT/common/ehsys/ehgim.c) | 0x08835650-0x088362E8 | 18 | 0 | original file `common/ehsys/ehgim.c` (before `gim.c` + `vram.c`): GIM textures (block lookup, mode and image of a frame or cell, CLUT, image resident in VRAM in place of the PSP signature, texture switch outside the draw list) and the texture area in VRAM after the framebuffers (linear allocator, frame upload, block walk) |
| [`common/ehsys/ehgum.c`](../src/BOOT/common/ehsys/ehgum.c) | 0x088362E8-0x08837B28 | 41 | 0 | original file `common/ehsys/ehgum.c` (before mtx.c + draw.c): matrix stacks per GE type with the current matrix in VFPU M300: init, emission/flush of the dirty ones to the list, save/restore state, identity, rotations, translation, scale, perspective, ortho, look-at, push/pop; VFPU `asm` blocks in C with a C equivalent for the port; primitives inside the list or immediate, closing and reopening the sublist, sphere test against the frustum, dirty-matrix flags |
| [`common/ehsys/ehheap.c`](../src/BOOT/common/ehsys/ehheap.c) | 0x08837B28-0x088390C4 | 12 | 0 | HOGE heap: ordered table of boundaries with a free bit, kept in a block of the heap itself and doubled when full, best-fit allocation with splitting from the top, release with merging, compaction |
| [`common/ehsys/ehmath.c`](../src/BOOT/common/ehsys/ehmath.c) | 0x088390C4-0x08839A8C | 4 | 0 | cubic splines through the keys: second-derivative terms by tridiagonal system, open or ring, and evaluation at a fractional index |
| [`common/ehsys/ehpad.c`](../src/BOOT/common/ehsys/ehpad.c) | 0x08839A8C-0x08839F5C | 9 | 0 | original file `common/ehsys/ehpad.c` (before pad.c + dl.c): controls: per-frame sample with reuse, edge masks and per-button auto-repeat, analog mapped to directional with its own repeat, repeat times from the frame rate, analog or directional angle; GE command lists: heap in two halves with a table of 16 layers chained by JUMP, layer switch, and one function per GE state or primitive building the words on the stack and pushing them with EhGe_SetRegs: enable/disable, matrices, lights, material, texture, CLUT, fog, scissor, tests, blend, dither, sprite, clear, image copy; SysConf with the real fields |
| [`common/ehsys/ehpckt.c`](../src/BOOT/common/ehsys/ehpckt.c) | 0x08839F5C-0x0883A43C | 11 | 0 | original file `common/ehsys/ehpckt.c` (before dl.c): GE command lists: heap in two halves with a table of 16 layers chained by JUMP, layer switch, and one function per GE state or primitive building the words on the stack and pushing them with EhGe_SetRegs: enable/disable, matrices, lights, material, texture, CLUT, fog, scissor, tests, blend, dither, sprite, clear, image copy; SysConf with the real fields |
| [`common/ehsys/ehpcktgu.c`](../src/BOOT/common/ehsys/ehpcktgu.c) | 0x0883A43C-0x0883CEB0 | 67 | 0 | original file `common/ehsys/ehpcktgu.c` (before dl.c): GE command lists: heap in two halves with a table of 16 layers chained by JUMP, layer switch, and one function per GE state or primitive building the words on the stack and pushing them with EhGe_SetRegs: enable/disable, matrices, lights, material, texture, CLUT, fog, scissor, tests, blend, dither, sprite, clear, image copy; SysConf with the real fields |
| [`common/ehsys/ehscegu.c`](../src/BOOT/common/ehsys/ehscegu.c) | 0x0883CEB0-0x0883CFA8 | 1 | 0 | original file `common/ehsys/ehscegu.c` (before sys.c): system glue: display defaults, the "ehscript" scene thread (one gmodule at a time, cooperative with BOOT's main loop), init order and the per-scene state stack |
| [`common/ehsys/ehscript.c`](../src/BOOT/common/ehsys/ehscript.c) | 0x0883CFA8-0x0883D33C | 8 | 0 | original file `common/ehsys/ehscript.c` (before sys.c): system glue: display defaults, the "ehscript" scene thread (one gmodule at a time, cooperative with BOOT's main loop), init order and the per-scene state stack |
| [`common/ehsys/ehsys.c`](../src/BOOT/common/ehsys/ehsys.c) | 0x0883D33C-0x0883D708 | 8 | 0 | original file `common/ehsys/ehsys.c` (before sys.c): system glue: display defaults, the "ehscript" scene thread (one gmodule at a time, cooperative with BOOT's main loop), init order and the per-scene state stack |
| [`common/efscrsys/efs_camera.c`](../src/BOOT/common/efscrsys/efs_camera.c) | 0x0883D708-0x0883DA4C | 3 | 0 | original file `common/efscrsys/efs_camera.c` (before ehf_cam.c): EHF camera commands (perspective/ortho/look-at) and TGMA material animation |
| [`common/tgdraw/tgMaterialAnimFn.c`](../src/BOOT/common/tgdraw/tgMaterialAnimFn.c) | 0x0883DA4C-0x0883DD58 | 2 | 0 | original file `common/tgdraw/tgMaterialAnimFn.c` (before ehf_cam.c): EHF camera commands (perspective/ortho/look-at) and TGMA material animation |
| [`src/main/ygmain.c`](../src/BOOT/src/main/ygmain.c) | 0x0883DD58-0x0883DF04 | 3 | 0 | original file `src/main/ygmain.c` (before main.c): BOOT entry after the C runtime: init order, the frame loop, soft reset, the loading overlay and small accessors of the game globals |
| [`src/main/ygsys.c`](../src/BOOT/src/main/ygsys.c) | 0x0883DF04-0x088433E8 | 179 | 0 | original file `src/main/ygsys.c` (before main.c + save.c + inv.c + cfg.c + deck.c + wstr.c + wfmt.c): BOOT entry after the C runtime: init order, the frame loop, soft reset, the loading overlay and small accessors of the game globals; save state ("sysstate"): new-game defaults, checksum, player name, day counter, money and duel record counters; card inventory records (one 4-byte bitfield per card index), the current deck, tag partner slots and the player name inside the save state; save-state flag records, option bitfields and the session game state (player slots filled from recipes / saved decks); stage progress, per-character deck slots, deck/recipe comparison, request flags, region and language, and the language-dependent name/message packs; charmap, wcs*; UCS-2 formatting |
| [`common/efscrsys/efs_dbg.c`](../src/BOOT/common/efscrsys/efs_dbg.c) | 0x088433E8-0x088433F0 | 1 | 0 | original file `common/efscrsys/efs_dbg.c` (before wfmt.c): UCS-2 formatting |
| [`src/main/ygbasicwindow.c`](../src/BOOT/src/main/ygbasicwindow.c) | 0x088433F0-0x08845AC0 | 23 | 0 | original file `src/main/ygbasicwindow.c` (before menu.c + menu_draw.c): window item registration; 9-slice frame |
| [`src/main/ygfont.c`](../src/BOOT/src/main/ygfont.c) | 0x08845AC0-0x0884A9B4 | 73 | 0 | font: sceFont glyph cache, UCS-2 text layout with $R/$C/$f/$F tags, flags and line emission (font.c, font_text.c, font_flags.c and font_tags.c were one unit; merged in round 34) |
| [`src/main/ygselwindow.c`](../src/BOOT/src/main/ygselwindow.c) | 0x0884A9B4-0x0884C8D0 | 17 | 0 | window with a scrolling list and buttons |
| [`src/main/ygsys_recipe.c`](../src/BOOT/src/main/ygsys_recipe.c) | 0x0884C8D0-0x0884D0FC | 6 | 0 | original file `src/main/ygsys_recipe.c` (before card_db.c): deck recipes RCP*.ydc, cardinfo_<lang>.ehp, card accessors, 64 + 2 scene callbacks |
| [`common/efscrsys/efs_model.c`](../src/BOOT/common/efscrsys/efs_model.c) | 0x0884D0FC-0x0884D2F8 | 1 | 0 | original file `common/efscrsys/efs_model.c` (before card_db.c): deck recipes RCP*.ydc, cardinfo_<lang>.ehp, card accessors, 64 + 2 scene callbacks |
| [`src/ygefscrsys/ygefs_flow.c`](../src/BOOT/src/ygefscrsys/ygefs_flow.c) | 0x0884D2F8-0x0884D404 | 2 | 0 | original file `src/ygefscrsys/ygefs_flow.c` (before card_db.c): deck recipes RCP*.ydc, cardinfo_<lang>.ehp, card accessors, 64 + 2 scene callbacks |
| [`src/duel_card/duel_card.c`](../src/BOOT/src/duel_card/duel_card.c) | 0x0884D404-0x0884D794 | 5 | 0 | original file `src/duel_card/duel_card.c` (before card_db.c): deck recipes RCP*.ydc, cardinfo_<lang>.ehp, card accessors, 64 + 2 scene callbacks |
| [`src/duel_card/card_psp/Card_Info.c`](../src/BOOT/src/duel_card/card_psp/Card_Info.c) | 0x0884D794-0x0884DF78 | 33 | 0 | original file `src/duel_card/card_psp/Card_Info.c` (before card_db.c): deck recipes RCP*.ydc, cardinfo_<lang>.ehp, card accessors, 64 + 2 scene callbacks |
| [`src/duel_card/card_psp/d_card_info.c`](../src/BOOT/src/duel_card/card_psp/d_card_info.c) | 0x0884DF78-0x08850A70 | 61 | 0 | original file `src/duel_card/card_psp/d_card_info.c` (before card_db.c + card_groups.c): deck recipes RCP*.ydc, cardinfo_<lang>.ehp, card accessors, 64 + 2 scene callbacks; hard-coded id lists as `switch`, special classes and alternative ids |
| [`common/movie/fileread.c`](../src/BOOT/common/movie/fileread.c) | 0x08850A70-0x08850CF0 | 12 | 0 | original file `common/movie/fileread.c` (before pmf_umd.c): sceMpeg ring buffer thread, Sony's DvdUmdRetry* wrappers, loading of codec modules |
| [`common/movie/io.c`](../src/BOOT/common/movie/io.c) | 0x08850CF0-0x08851240 | 5 | 0 | original file `common/movie/io.c` (before pmf_umd.c): sceMpeg ring buffer thread, Sony's DvdUmdRetry* wrappers, loading of codec modules |
| [`common/movie/movie.c`](../src/BOOT/common/movie/movie.c) | 0x08851240-0x08852144 | 15 | 0 | original file `common/movie/movie.c` (before pmf_umd.c + movie.c): sceMpeg ring buffer thread, Sony's DvdUmdRetry* wrappers, loading of codec modules; Sony's PSMF player: movie_play_simple2, display/read/sound threads, pts queues and A/V sync |
| [`common/movie/sound.c`](../src/BOOT/common/movie/sound.c) | 0x08852144-0x088527E8 | 14 | 0 | original file `common/movie/sound.c` (before movie.c): Sony's PSMF player: movie_play_simple2, display/read/sound threads, pts queues and A/V sync |
| [`common/movie/strfile.c`](../src/BOOT/common/movie/strfile.c) | 0x088527E8-0x08852BCC | 8 | 0 | original file `common/movie/strfile.c` (before movie.c): Sony's PSMF player: movie_play_simple2, display/read/sound threads, pts queues and A/V sync |
| [`common/movie/avsync.c`](../src/BOOT/common/movie/avsync.c) | 0x08852BCC-0x08852E04 | 7 | 0 | original file `common/movie/avsync.c` (before movie.c): Sony's PSMF player: movie_play_simple2, display/read/sound threads, pts queues and A/V sync |
| [`common/movie/control.c`](../src/BOOT/common/movie/control.c) | 0x08852E04-0x08853008 | 10 | 0 | original file `common/movie/control.c` (before movie.c): Sony's PSMF player: movie_play_simple2, display/read/sound threads, pts queues and A/V sync |
| [`common/movie/decode.c`](../src/BOOT/common/movie/decode.c) | 0x08853008-0x088532D4 | 4 | 0 | original file `common/movie/decode.c` (before movie.c): Sony's PSMF player: movie_play_simple2, display/read/sound threads, pts queues and A/V sync |
| [`common/movie/display.c`](../src/BOOT/common/movie/display.c) | 0x088532D4-0x08853A2C | 17 | 0 | original file `common/movie/display.c` (before movie.c): Sony's PSMF player: movie_play_simple2, display/read/sound threads, pts queues and A/V sync |
| [`src/main/ygsys_modeshift.c`](../src/BOOT/src/main/ygsys_modeshift.c) | 0x08853A2C-0x08853D1C | 6 | 0 | original file `src/main/ygsys_modeshift.c` (before cip.c): scene stack YgSys_ModeShift_Call/pop_to/reset_to + CIP/CPM reader for card images with a ring of slots and prefetch |
| [`src/main/ygsys_CardImgPack.c`](../src/BOOT/src/main/ygsys_CardImgPack.c) | 0x08853D1C-0x08854920 | 18 | 0 | original file `src/main/ygsys_CardImgPack.c` (before cip.c): scene stack YgSys_ModeShift_Call/pop_to/reset_to + CIP/CPM reader for card images with a ring of slots and prefetch |
| [`src/main/ygsys_CardDetail.c`](../src/BOOT/src/main/ygsys_CardDetail.c) | 0x08854920-0x08859044 | 58 | 0 | card and panel drawing: image with cross-fade, cil_0000 frame, stars, attribute, ATK/DEF, description box with scroll bar, comparison column of the deck editor, 16-bit vertex tables |
| [`src/scrfunc/ygscrfunc.c`](../src/BOOT/src/scrfunc/ygscrfunc.c) | 0x08859044-0x088592E4 | 8 | 0 | original file `src/scrfunc/ygscrfunc.c` (before modmgr.c): frame wait, a debug text menu, synchronous file/module loads and the module manager |
| [`common/ehsys/ehmodule.c`](../src/BOOT/common/ehsys/ehmodule.c) | 0x088592E4-0x08859824 | 11 | 0 | original file `common/ehsys/ehmodule.c` (before modmgr.c): frame wait, a debug text menu, synchronous file/module loads and the module manager |
| [`src/main/ygfade.c`](../src/BOOT/src/main/ygfade.c) | 0x08859824-0x08859DF0 | 9 | 0 | screen fades: linear/quadratic/wipe |
| [`src/main/ygsys_PerfectDetail.c`](../src/BOOT/src/main/ygsys_PerfectDetail.c) | 0x08859DF0-0x0885C688 | 26 | 0 | card detail viewer: state in globals 0x08BEA44C, tabs description/genres/lists, scroll, button hints |
| [`common/snd/snd_thread.c`](../src/BOOT/common/snd/snd_thread.c) | 0x0885C688-0x0885DEE8 | 13 | 0 | original file `common/snd/snd_thread.c` (before snd_mix.c + snd_out.c + snd_bank.c): mixer: per-frame faders, parameters and key on/end of the SAS voices, 0x3000-frame echo buffer, stream ordering, block level, Atrac decoder that fills each stream's PCM ring and mixes it into the output block; sound thread that mixes SAS voices and streams into two buffers and hands them to the audio channel; 1 + global effect in asm; SHDS header of psp_snddat.bin, groups, handle cache, intrusive lists |
| [`common/snd/snd_data.c`](../src/BOOT/common/snd/snd_data.c) | 0x0885DEE8-0x0885E2C0 | 21 | 0 | original file `common/snd/snd_data.c` (before snd_bank.c): SHDS header of psp_snddat.bin, groups, handle cache, intrusive lists |
| [`common/snd/snd_file.c`](../src/BOOT/common/snd/snd_file.c) | 0x0885E2C0-0x0885E3C8 | 4 | 0 | original file `common/snd/snd_file.c` (before snd_bank.c): SHDS header of psp_snddat.bin, groups, handle cache, intrusive lists |
| [`common/snd/snd_list.c`](../src/BOOT/common/snd/snd_list.c) | 0x0885E3C8-0x0885E50C | 5 | 0 | original file `common/snd/snd_list.c` (before snd_bank.c): SHDS header of psp_snddat.bin, groups, handle cache, intrusive lists |
| [`common/snd/snd_main.c`](../src/BOOT/common/snd/snd_main.c) | 0x0885E50C-0x088624AC | 64 | 0 | original file `common/snd/snd_main.c` (before snd_bank.c + snd_engine.c + snd_alloc.c + snd_play.c + snd_core.c + snd_obj.c): SHDS header of psp_snddat.bin, groups, handle cache, intrusive lists; initialization: state, lists, callbacks or group buffer, semaphores, SAS, object pool and threads; thread start, direct bank opening, pause/resume step with fader, per-frame update of all active sounds; history of randomly chosen variants, choice of the object slot for a new sound, start of SAS voices with random pitch and envelope or of the Atrac stream; pitch tables in C, the 3 functions in asm; object reset/attach, sound start with random and sequential variants, BGM slots with suspension, voice, stop with fade and callback, ducking, stop by group or class; SAS voice mask, volumes per channel, level meter for lip sync, reverb; sound object pool handles, lookup by id, start order, current-sound slots, group loading through the callbacks or VPL, distance curve and 3D model with pan and Doppler, faders, per-object SAS volumes |
| [`common/snd/snd_param.c`](../src/BOOT/common/snd/snd_param.c) | 0x088624AC-0x08862D28 | 13 | 0 | original file `common/snd/snd_param.c` (before snd_obj.c + snd_rand.c): sound object pool handles, lookup by id, start order, current-sound slots, group loading through the callbacks or VPL, distance curve and 3D model with pan and Doppler, faders, per-object SAS volumes; the sound library's random generator |
| [`libsas.c`](../src/BOOT/libsas.c) | 0x08862D28-0x088634EC | 0 | 0 | libsas: sceSas* wrappers over the `__sceSas*` syscalls |
| [`libsas_gcc.c`](../src/BOOT/libsas_gcc.c) | 0x08862D28-0x088634C4+ | 24 | 0 | GCC track: reconstructed C; Sony shipped this library to developers only as a compiled object (`libsas.a`, docs/build.md) |
| [`libwave.c`](../src/BOOT/libwave.c) | 0x088634EC-0x08865260 | 0 | 5 | libwave: 8 software VAG/PCM channels mixed by the SceWaveMain thread, 4 hardware channels, fades |
| [`libwave_gcc.c`](../src/BOOT/libwave_gcc.c) | 0x088634EC-0x08864410+ | 26 | 0 | GCC track: reconstructed C; Sony shipped this library to developers only as a compiled object (`libwave.a`, docs/build.md) |
| [`src/main/ygsys_Snd.c`](../src/BOOT/src/main/ygsys_Snd.c) | 0x08865260-0x08865CB0 | 53 | 0 | original file `src/main/ygsys_Snd.c` (before sndapi.c): sound API exported to gmodules: BGM/SE, read/heap callbacks of the sound library, per-character voice tables, per-player voice queues, YgSys_Movie_PlayFile, save-data paths |
| [`src/main/ygsys_Movie.c`](../src/BOOT/src/main/ygsys_Movie.c) | 0x08865CB0-0x08865D40 | 1 | 0 | original file `src/main/ygsys_Movie.c` (before sndapi.c): sound API exported to gmodules: BGM/SE, read/heap callbacks of the sound library, per-character voice tables, per-player voice queues, YgSys_Movie_PlayFile, save-data paths |
| [`src/main/ygsys_ms.c`](../src/BOOT/src/main/ygsys_ms.c) | 0x08865D40-0x08868DC8 | 25 | 0 | original file `src/main/ygsys_ms.c` (before sndapi.c + savedata.c + msd.c): sound API exported to gmodules: BGM/SE, read/heap callbacks of the sound library, per-character voice tables, per-player voice queues, YgSys_Movie_PlayFile, save-data paths; sceUtilitySavedata parameter block, SFO texts, msd.ehp icons, key, starts per mode; save-data state machines per operation: new game, check, autoload, load, save, delete; msd.ehp loading and per-frame dispatch |
| [`common/snd/snd_seq.c`](../src/BOOT/common/snd/snd_seq.c) | 0x08868DC8-0x08868E40 | 1 | 0 | original file `common/snd/snd_seq.c` (before net_main.c): state entry, lobby lists, per-frame driver with pad/UMD/link watchdogs, exports to gmodules, netconf/message dialogs, loading of the network modules |
| [`src/net_src/adhoc/ygadh.c`](../src/BOOT/src/net_src/adhoc/ygadh.c) | 0x08868E40-0x0886A12C | 34 | 0 | original file `src/net_src/adhoc/ygadh.c` (before net_main.c): state entry, lobby lists, per-frame driver with pad/UMD/link watchdogs, exports to gmodules, netconf/message dialogs, loading of the network modules |
| [`src/net_src/adhoc/matching/utility.c`](../src/BOOT/src/net_src/adhoc/matching/utility.c) | 0x0886A12C-0x0886A608 | 12 | 0 | original file `src/net_src/adhoc/matching/utility.c` (before net_main.c): state entry, lobby lists, per-frame driver with pad/UMD/link watchdogs, exports to gmodules, netconf/message dialogs, loading of the network modules |
| [`src/net_src/adhoc/matching/load_modules.c`](../src/BOOT/src/net_src/adhoc/matching/load_modules.c) | 0x0886A608-0x0886A6EC | 2 | 0 | original file `src/net_src/adhoc/matching/load_modules.c` (before net_main.c): state entry, lobby lists, per-frame driver with pad/UMD/link watchdogs, exports to gmodules, netconf/message dialogs, loading of the network modules |
| [`src/net_src/adhoc/matching/matching.c`](../src/BOOT/src/net_src/adhoc/matching/matching.c) | 0x0886A6EC-0x0886AC20 | 8 | 0 | original file `src/net_src/adhoc/matching/matching.c` (before net_match.c): sceNetAdhocMatching host/guest, callback that queues events in a ring of Mbx packets, peer table |
| [`src/net_src/adhoc/matching/matching_handler.c`](../src/BOOT/src/net_src/adhoc/matching/matching_handler.c) | 0x0886AC20-0x0886B51C | 6 | 0 | original file `src/net_src/adhoc/matching/matching_handler.c` (before net_match.c): sceNetAdhocMatching host/guest, callback that queues events in a ring of Mbx packets, peer table |
| [`src/net_src/adhoc/matching/net.c`](../src/BOOT/src/net_src/adhoc/matching/net.c) | 0x0886B51C-0x0886BEE0 | 17 | 0 | original file `src/net_src/adhoc/matching/net.c` (before net_match.c + net_ctl.c): sceNetAdhocMatching host/guest, callback that queues events in a ring of Mbx packets, peer table; sceNetAdhocctl, net_update state machine, PTP handshake with the MAC list, 22 + 1 in asm; `include/net.h` with NetSession/NetPeer |
| [`src/net_src/adhoc/matching/net_multi_player.c`](../src/BOOT/src/net_src/adhoc/matching/net_multi_player.c) | 0x0886BEE0-0x0886C904 | 9 | 0 | original file `src/net_src/adhoc/matching/net_multi_player.c` (before net_ctl.c): sceNetAdhocctl, net_update state machine, PTP handshake with the MAC list, 22 + 1 in asm; `include/net.h` with NetSession/NetPeer |
| [`src/main/ygsys_sysmsg.c`](../src/BOOT/src/main/ygsys_sysmsg.c) | 0x0886C904-0x0886CF50 | 8 | 0 | in-game message box, simple or with OK/YES/NO buttons via a menu widget |
| [`src/main/ygsys_dlfile.c`](../src/BOOT/src/main/ygsys_dlfile.c) | 0x0886CF50-0x0886E0A4 | 11 | 0 | YGTF files .YGC/.YGR/.YGL in the save folder: listing, reading, verification and unscrambling |
| [`src/net_src/adhoc/ygadh_game_net.c`](../src/BOOT/src/net_src/adhoc/ygadh_game_net.c) | 0x0886E0A4-0x0886ED2C | 29 | 0 | exchange of 0x100-byte records per player via ad hoc PDP, packet queue, block transfer in 0x80 chunks, local-player side |


## libduel_eng (196 files, 3424 functions matching, 5 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`ai_08804000.c`](../src/libduel_eng/ai_08804000.c) | 0x08804000-0x088070A8 | 22 | 0 | AI: steps of the computer's main phase (invocation, attack/defense position, `duel_ai_phases` table) |
| [`ai_088070A8.c`](../src/libduel_eng/ai_088070A8.c) | 0x088070A8-0x08809B50 | 21 | 0 | AI: choice of targets and of cards to play in the main phase |
| [`ai_util.c`](../src/libduel_eng/ai_util.c) | 0x08809B50-0x0880B448 | 27 | 0 | AI helpers: choosing cards for a dialog, comparing the strongest monsters of both players, best attack target, cards the AI prefers, counts by type in hand and graveyard |
| [`ai_0880B448.c`](../src/libduel_eng/ai_0880B448.c) | 0x0880B448-0x0880FDF4 | 29 | 0 | AI: evaluation of attacks and saving/restoring of `duel_special`, sorting by priority |
| [`ai_cond3.c`](../src/libduel_eng/ai_cond3.c) | 0x0880FDF4-0x08810370 | 11 | 0 | more per-card AI conditions: strongest ATK against the opponent's LP, phase and turn, monsters by position |
| [`ai_cond4.c`](../src/libduel_eng/ai_cond4.c) | 0x08810370-0x08811BDC | 39 | 0 | AI conditions: LP against the strongest ATK, monsters and special cards on the field, chain cards, hand and graveyard, phase and turn |
| [`ai_08811BDC.c`](../src/libduel_eng/ai_08811BDC.c) | 0x08811BDC-0x088137BC | 2 | 0 | conditions of the computer player for battle cards (60-case switch for types 18/19; type 20: does the ATK/DEF change decide the battle?) |
| [`ai_cond5.c`](../src/libduel_eng/ai_cond5.c) | 0x088137BC-0x08814EC8 | 32 | 0 | AI conditions against the card being activated: field targets, type and owner of the card, monsters and special cards, LP |
| [`ai_cond6.c`](../src/libduel_eng/ai_cond6.c) | 0x08814EC8-0x08815E90 | 12 | 0 | choice of the card to activate through the card tables and AI conditions; shuffled zones masked with the one of highest ATK/DEF; hand card by score |
| [`ai_08815E90.c`](../src/libduel_eng/ai_08815E90.c) | 0x08815E90-0x08819F94 | 27 | 0 | AI: choice of targets per card (5.8 KB selector) and counts by position |
| [`ai_cond2.c`](../src/libduel_eng/ai_cond2.c) | 0x08819F94-0x0881C118 | 63 | 0 | AI conditions: descriptor targets, cards with the same name, per-zone counters, monster position bits, LP against predicted damage, field spell, hand monsters summonable by tribute |
| [`ai_cond1.c`](../src/libduel_eng/ai_cond1.c) | 0x0881C118-0x0881D0D8 | 18 | 0 | AI conditions: number of monsters, high-ATK targets, ATK/DEF of the chosen monster against the opponent's strongest, table of cards the AI summons from the graveyard |
| [`ai_cond0.c`](../src/libduel_eng/ai_cond0.c) | 0x0881D0D8-0x0881E0A0 | 25 | 0 | more per-card AI conditions: hand and graveyard without forbidden cards, LP, level and ATK of the chosen monster |
| [`ai_cond.c`](../src/libduel_eng/ai_cond.c) | 0x0881E0A0-0x08820618 | 78 | 0 | conditions the computer player checks before activating each card: opponent's LP, counts on the field, in hand and in the graveyard, targets accepted by the descriptor |
| [`ai_08820618.c`](../src/libduel_eng/ai_08820618.c) | 0x08820618-0x08827618 | 40 | 0 | AI: choice of the card to activate (card tables on the field and in hand), attack steps, attack/summon record (`DuelAtkRec`) |
| [`ai_08827618.c`](../src/libduel_eng/ai_08827618.c) | 0x08827618-0x08827DA4 | 9 | 0 | AI: preparation of the summon record |
| [`ai_08827DA4.c`](../src/libduel_eng/ai_08827DA4.c) | 0x08827DA4-0x0882926C | 2 | 0 | AI: summon options from hand and special-summon check per card |
| [`ai_0882926C.c`](../src/libduel_eng/ai_0882926C.c) | 0x0882926C-0x0882A23C | 6 | 0 | AI: tribute checks (tributable by zone) |
| [`ai_0882A23C.c`](../src/libduel_eng/ai_0882A23C.c) | 0x0882A23C-0x0882AFA4 | 10 | 0 | zone filters for tributes and `duel_summon_init`; table `duel_ritual_ids` |
| [`ai_0882AFA4.c`](../src/libduel_eng/ai_0882AFA4.c) | 0x0882AFA4-0x0882CAC0 | 11 | 0 | `duel_summon_tributes` and per-card summon step state machines |
| [`ai_0882CAC0.c`](../src/libduel_eng/ai_0882CAC0.c) | 0x0882CAC0-0x0882D398 | 7 | 0 | more summon step state machines; table `duel_ritual_ids2` |
| [`ai_0882D398.c`](../src/libduel_eng/ai_0882D398.c) | 0x0882D398-0x0882EE74 | 10 | 0 | summons by attribute, summons without tributes, named materials |
| [`ai_0882EE74.c`](../src/libduel_eng/ai_0882EE74.c) | 0x0882EE74-0x0882FF4C | 6 | 0 | filters for 0x19A3/0x19A4/0x19C8 and `duel_summon_run` (dispatch by card id) |
| [`ai_0882FF4C.c`](../src/libduel_eng/ai_0882FF4C.c) | 0x0882FF4C-0x08830E94 | 14 | 0 | event questions and their zone filters |
| [`ai_08830E94.c`](../src/libduel_eng/ai_08830E94.c) | 0x08830E94-0x088324F0 | 8 | 0 | more event questions and `duel_ev_run` |
| [`duel_event.c`](../src/libduel_eng/duel_event.c) | 0x088324F0-0x08832B54 | 32 | 0 | duel events for the presentation: one pending player record, type and two half-words or a short list, sent to the other console as message 0x1E; 32 wrappers by type |
| [`ai_08832B54.c`](../src/libduel_eng/ai_08832B54.c) | 0x08832B54-0x08834734 | 19 | 1 | AI: choice of a hand card for an effect, steps of the chain messages |
| [`ai_08834734.c`](../src/libduel_eng/ai_08834734.c) | 0x08834734-0x08835AEC | 18 | 0 | AI: computer action steps, which hand and field cards can act, choice by zone |
| [`ai_08835AEC.c`](../src/libduel_eng/ai_08835AEC.c) | 0x08835AEC-0x08836868 | 15 | 0 | AI: choice dispatcher through `duel_w_08919630`, choice setters, reading of the `duel_ai_tab` table (23 entries id/zone/check/apply) |
| [`ai_08836868.c`](../src/libduel_eng/ai_08836868.c) | 0x08836868-0x08837500 | 9 | 0 | AI: battle-phase locks, checks of who can attack, attack portrait |
| [`ai_08837500.c`](../src/libduel_eng/ai_08837500.c) | 0x08837500-0x08838548 | 3 | 0 | AI: battle state machines (attacker, then target) |
| [`ai_08838548.c`](../src/libduel_eng/ai_08838548.c) | 0x08838548-0x08839360 | 4 | 0 | AI: effects on attack declaration |
| [`ai_08839360.c`](../src/libduel_eng/ai_08839360.c) | 0x08839360-0x0883F0DC | 7 | 0 | damage step state machines: start, attacker/target cards, damage events, destruction and sending to the graveyard, post-battle effects |
| [`ai_0883F0DC.c`](../src/libduel_eng/ai_0883F0DC.c) | 0x0883F0DC-0x088400B0 | 22 | 0 | AI: evaluation of moves by zone and step counter in a register |
| [`ai_088400B0.c`](../src/libduel_eng/ai_088400B0.c) | 0x088400B0-0x08840B5C | 13 | 0 | AI: checks of field and hand cards for the computer's move |
| [`ai_08840B5C.c`](../src/libduel_eng/ai_08840B5C.c) | 0x08840B5C-0x088415C4 | 29 | 0 | AI: per-card conditions and final call stubs |
| [`ai_088415C4.c`](../src/libduel_eng/ai_088415C4.c) | 0x088415C4-0x088420F4 | 21 | 0 | AI: choice of targets and zone masks |
| [`ai_088420F4.c`](../src/libduel_eng/ai_088420F4.c) | 0x088420F4-0x08842C24 | 1 | 0 | step state machine of the computer's wait phase (cards 0xFEE/0x150E/0x1A9C/..., counters, check tables) |
| [`ai_08842C24.c`](../src/libduel_eng/ai_08842C24.c) | 0x08842C24-0x08843858 | 7 | 0 | AI: state machines with a jump table (`duel_0884356C`) |
| [`ai_08843858.c`](../src/libduel_eng/ai_08843858.c) | 0x08843858-0x08844024 | 17 | 0 | AI: computer conditions and choices |
| [`ai_08844024.c`](../src/libduel_eng/ai_08844024.c) | 0x08844024-0x0884451C | 27 | 0 | AI: short per-card conditions |
| [`ai_0884451C.c`](../src/libduel_eng/ai_0884451C.c) | 0x0884451C-0x08844C2C | 21 | 0 | AI: short per-card conditions |
| [`ai_08844C2C.c`](../src/libduel_eng/ai_08844C2C.c) | 0x08844C2C-0x088451E8 | 14 | 0 | AI: choice state machines |
| [`ai_088451E8.c`](../src/libduel_eng/ai_088451E8.c) | 0x088451E8-0x08846498 | 1 | 0 | final-phase state machine: upkeep costs (paying LP, tribute), yes/no prompts, end-of-turn effects |
| [`ai_08846498.c`](../src/libduel_eng/ai_08846498.c) | 0x08846498-0x08846584 | 1 | 0 | AI: isolated helper between two large state machines |
| [`ai_08846584.c`](../src/libduel_eng/ai_08846584.c) | 0x08846584-0x088480D0 | 0 | 1 | battle: attacker and target ATK/DEF with all modifiers, written to `duel_special.act[]` |
| [`ai_088480D0.c`](../src/libduel_eng/ai_088480D0.c) | 0x088480D0-0x088482F8 | 2 | 0 | records of the targets answered by special cards (`DuelSpecial.recs` at +0x9C) |
| [`battle_calc.c`](../src/libduel_eng/battle_calc.c) | 0x088482F8-0x0884ACD0 | 1 | 0 | battle result: ATK x ATK/DEF, damage to each player, destroyed monsters, cards that change the result |
| [`duel_dialog.c`](../src/libduel_eng/duel_dialog.c) | 0x0884ACD0-0x0884B094 | 19 | 0 | dialog requests to the host, `duel_host_call` 0x31 per subcommand: messages, question with cards or text, yes/no, local player only |
| [`duel_start.c`](../src/libduel_eng/duel_start.c) | 0x0884B094-0x0884C718 | 11 | 0 | duel start: reset, normal start, tutorial/puzzle read from text (EquipAct, CardIn*, PlayerLP, Phase, TurnPlayer) |
| [`duel_pick.c`](../src/libduel_eng/duel_pick.c) | 0x0884C718-0x0884D050 | 22 | 0 | list of cards a dialog offers, `DuelPick` at 0x0891524C with zone and number of each card in a bitfield, display flags, the duel's LCG random generator, pile sizes, Exodia and special victory cards |
| [`duel_end.c`](../src/libduel_eng/duel_end.c) | 0x0884D050-0x0884E228 | 19 | 0 | duel end: victory reason of each player at +0x20..+0x2C of `DuelPlayer`, end presentation, replay of the input log, final steps by table, counters and flags of the duel record at 0x08913C1C, surrender request |
| [`card_desc.c`](../src/libduel_eng/card_desc.c) | 0x0884E228-0x0884F038 | 25 | 0 | card effect descriptors: four tables of 0x18 bytes sorted by id per action type, `static` binary search whose callers keep arguments in t-regs, calling the condition, target and resolution handlers, mask and counts of the zones accepted by the target |
| [`ai_0884F038.c`](../src/libduel_eng/ai_0884F038.c) | 0x0884F038-0x08850164 | 11 | 0 | AI: resolution of messages and chain choices |
| [`ai_08850164.c`](../src/libduel_eng/ai_08850164.c) | 0x08850164-0x08850F44 | 1 | 0 | chain resolution state machine (in asm) |
| [`chain_resolve.c`](../src/libduel_eng/chain_resolve.c) | 0x08850F44-0x08853340 | 1 | 0 | resolution of the last chain link: announcement, costs, targets still legal, card steps, reactions |
| [`ai_08853340.c`](../src/libduel_eng/ai_08853340.c) | 0x08853340-0x08853CE8 | 11 | 0 | AI: pending chain actions (`DuelChain.pending`) |
| [`ai_08853CE8.c`](../src/libduel_eng/ai_08853CE8.c) | 0x08853CE8-0x08854D4C | 1 | 0 | `duel_act_check_08853CE8`: check of 4 KB of actions by id |
| [`ai_08854D4C.c`](../src/libduel_eng/ai_08854D4C.c) | 0x08854D4C-0x08855214 | 6 | 0 | AI: action-check helpers |
| [`ai_08855214.c`](../src/libduel_eng/ai_08855214.c) | 0x08855214-0x08855908 | 1 | 0 | AI: isolated action check |
| [`ai_08855908.c`](../src/libduel_eng/ai_08855908.c) | 0x08855908-0x08856860 | 14 | 0 | AI: target filters and per-card conditions |
| [`ai_08856860.c`](../src/libduel_eng/ai_08856860.c) | 0x08856860-0x08856EE0 | 1 | 0 | AI: per-card condition |
| [`ai_08856EE0.c`](../src/libduel_eng/ai_08856EE0.c) | 0x08856EE0-0x08857B34 | 13 | 0 | AI: target filters and per-card conditions |
| [`ai_08857B34.c`](../src/libduel_eng/ai_08857B34.c) | 0x08857B34-0x08858A30 | 16 | 0 | AI: target filters and per-card conditions |
| [`ai_08858A30.c`](../src/libduel_eng/ai_08858A30.c) | 0x08858A30-0x088594D0 | 6 | 0 | AI: target filters and per-card conditions |
| [`ai_088594D0.c`](../src/libduel_eng/ai_088594D0.c) | 0x088594D0-0x08859AC8 | 6 | 0 | AI: target filters and per-card conditions |
| [`ai_08859AC8.c`](../src/libduel_eng/ai_08859AC8.c) | 0x08859AC8-0x0885B4B8 | 21 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_0885B4B8.c`](../src/libduel_eng/ai_0885B4B8.c) | 0x0885B4B8-0x0885C594 | 17 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_0885C594.c`](../src/libduel_eng/ai_0885C594.c) | 0x0885C594-0x0885D4E4 | 19 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_0885D4E4.c`](../src/libduel_eng/ai_0885D4E4.c) | 0x0885D4E4-0x0885E1DC | 16 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_0885E1DC.c`](../src/libduel_eng/ai_0885E1DC.c) | 0x0885E1DC-0x0885F2E4 | 18 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_0885F2E4.c`](../src/libduel_eng/ai_0885F2E4.c) | 0x0885F2E4-0x088601AC | 17 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_088601AC.c`](../src/libduel_eng/ai_088601AC.c) | 0x088601AC-0x08860A88 | 7 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_08860A88.c`](../src/libduel_eng/ai_08860A88.c) | 0x08860A88-0x0886191C | 5 | 0 | AI: id→constant tables in a switch (includes a switch nested by id and option) |
| [`ai_0886191C.c`](../src/libduel_eng/ai_0886191C.c) | 0x0886191C-0x08861E7C | 11 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_08861E7C.c`](../src/libduel_eng/ai_08861E7C.c) | 0x08861E7C-0x08862E24 | 9 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_08862E24.c`](../src/libduel_eng/ai_08862E24.c) | 0x08862E24-0x08863284 | 8 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_08863284.c`](../src/libduel_eng/ai_08863284.c) | 0x08863284-0x08864044 | 12 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`ai_08864044.c`](../src/libduel_eng/ai_08864044.c) | 0x08864044-0x08864DF0 | 8 | 0 | AI: target filters `(DuelAct *a, unsigned p, int z)` and computer handlers selected by the counter `duel_w_08914904` |
| [`effects_q.c`](../src/libduel_eng/effects_q.c) | 0x08864DF0-0x08865F2C | 29 | 0 | effect descriptor callbacks at 0x08864DF0: steps with counter, zone masks, zone values, hand choices |
| [`effects_08865F2C.c`](../src/libduel_eng/effects_08865F2C.c) | 0x08865F2C-0x08867F54 | 29 | 0 | handlers with steps in `duel_w_08914904` (hand card, ATK/DEF, marking field cards, choice by attribute) |
| [`effects_08867F54.c`](../src/libduel_eng/effects_08867F54.c) | 0x08867F54-0x08869190 | 15 | 0 | handlers for drawing, choosing field and hand cards, paying LP |
| [`effects_08869190.c`](../src/libduel_eng/effects_08869190.c) | 0x08869190-0x0886AAB4 | 12 | 0 | effect handlers and `duel_act_resolve_6a230` |
| [`effects_0886AAB4.c`](../src/libduel_eng/effects_0886AAB4.c) | 0x0886AAB4-0x0886CB44 | 12 | 0 | effect handlers with lists of final ids |
| [`act_cond.c`](../src/libduel_eng/act_cond.c) | 0x0886CB44-0x0886F23C | 51 | 0 | card activation conditions over the `DuelAct`: discard from hand, free zones, phase and turn, tributes, cards in the piles, special card as target, traps as chain targets, counters and position in the zone, special card and opponent's hand, cards in the deck |
| [`act_cond2.c`](../src/libduel_eng/act_cond2.c) | 0x0886F23C-0x0887DB24 | 429 | 0 | more conditions: graveyard and hand, monsters in hand, targets of a chain, cards that return to the graveyard or deck, face-down monsters, tributes, special cards, face-up targets of a group, opponent's special card, cost discards, full hand and field, low LP, hand searches, level of the special monster, opponent's cards sent to the graveyard, free spell zones, counters required in the zone, entering the battle phase, counter sums, five cards in the graveyard, LP difference, cards required on the field, zone F, targets in the graveyard, field spell, 7000 LP difference, DEF of the special monster, attack targets of the special monster, chain targets in the zone, highest ATK in hand, zone state bits, type 0x12 defense monsters, attributes 3 to 6 on the field, copies in the graveyard, attributes of tributable monsters, cards in zone F, attributes of the card that caused the action, names in the graveyard and hand, type of the card that caused the action, named cards in the graveyard, player bits 16 and 17, cards 0x19A3/0x19A4, origin zone by zone value, level of the chain cards, 8000 LP difference, zone immunity to 0x1A77, opponent's free spell zones |
| [`effects_p.c`](../src/libduel_eng/effects_p.c) | 0x0887DB24-0x0888146C | 29 | 0 | Card effect handlers (`DuelAct *a`): what a's card does when it resolves |
| [`effects_r.c`](../src/libduel_eng/effects_r.c) | 0x0888146C-0x08883114 | 28 | 0 | effect handlers after effects_p: steps through `duel_step`, targets and zone masks, control swaps, turn counters, draws and discards |
| [`effects_s.c`](../src/libduel_eng/effects_s.c) | 0x08883114-0x08884118 | 12 | 0 | handlers: flip and destroy by DEF, face-down cards revealed, spell zone swaps, half the ATK as damage |
| [`effects_t.c`](../src/libduel_eng/effects_t.c) | 0x08884118-0x08884F18 | 13 | 0 | handlers: special summon from hand, flip commands, original ATK/DEF kept in the zone, discarding hand cards |
| [`effects_u.c`](../src/libduel_eng/effects_u.c) | 0x08884F18-0x08885B70 | 9 | 0 | handlers: cards of the same name sent from all piles, tokens summoned by table, hands returned and redrawn, half the ATK as damage, forced attack |
| [`effects_v.c`](../src/libduel_eng/effects_v.c) | 0x08885B70-0x08886984 | 11 | 0 | handlers: highest or lowest ATK/DEF among the targets, three targets at once, graveyard cards returned, card chosen from the opponent's hand, opponent's zone masks |
| [`effects_w.c`](../src/libduel_eng/effects_w.c) | 0x08886984-0x08887618 | 18 | 0 | handlers: zones with an effect destroyed, all face-up cards at once, summon by the turn's special card, discard and redraw |
| [`effects_x.c`](../src/libduel_eng/effects_x.c) | 0x08887618-0x08889BE4 | 20 | 0 | handlers: control and target swaps, revealed cards from the opponent's hand, special summons from the deck, hand and graveyard with free zones per player, damage and LP by the number of cards in the graveyard or face-up; jump tables in `@data` |
| [`effects_y.c`](../src/libduel_eng/effects_y.c) | 0x08889BE4-0x0888B904 | 22 | 0 | handlers: deck summons by alternating player, graveyard and zone F cards back to the field, swap of zone with the special card, damage equal to the target's ATK, zone masks by card type |
| [`effects_z.c`](../src/libduel_eng/effects_z.c) | 0x0888B904-0x0888C1A8 | 10 | 0 | handlers that call `duel_088C87A8` without a prototype: marks on field cards by the player whose turn it is, draws for both players, graveyard card to the spell zone, card 0x13EA from the deck |
| [`effects_za.c`](../src/libduel_eng/effects_za.c) | 0x0888C1A8-0x0888E5D4 | 23 | 0 | choice filter in hand, exchange of three hand cards with the opponent, fixed ATK and marks on the target, tokens by card id, summon in phase 5, monsters from the graveyard back by list choice, swap with the special card, marks with ATK/5 and counters, summon by the turn's special card, face-down cards in the zone, monster swap between players, fixed damage, draws from hand |
| [`effects_zb.c`](../src/libduel_eng/effects_zb.c) | 0x0888E5D4-0x0888F420 | 10 | 0 | handlers: zone mask by targets, graveyard cards of both players, sum of ATK of controlled monsters, LP of both players, marks by graveyard cards, hand or deck cards to the field |
| [`effects_zc.c`](../src/libduel_eng/effects_zc.c) | 0x0888F420-0x08890094 | 5 | 0 | handlers: exchange of hand cards between the players, graveyard card to the spell zone, level counter 0x1497-0x149A, forced attack against the special card |
| [`effects_zd.c`](../src/libduel_eng/effects_zd.c) | 0x08890094-0x08890820 | 6 | 0 | handlers: deck summon with a request to the opponent, damage by the ATK of the chosen monster, field card returned, mask of monsters with DEF up to the target's ATK |
| [`effects_ze.c`](../src/libduel_eng/effects_ze.c) | 0x08890820-0x088917D4 | 14 | 0 | handlers: summon by tributing the monster itself, summon by the opponent, target in S/T with a per-player mask, face-down card with special flip |
| [`effects_zf.c`](../src/libduel_eng/effects_zf.c) | 0x088917D4-0x08892554 | 10 | 0 | handlers: damage to all of the opponent's monsters, damage/gain by target count (switch of ids), ATK swap between two targets, uid queue in `duel_chain`, effect callback 0x14C0 |
| [`effects_zg.c`](../src/libduel_eng/effects_zg.c) | 0x08892554-0x08894158 | 27 | 0 | handlers: tribute by level from the graveyard, effects 0x14C4/0x17C2, double targets, hand exchange between players, unk3832 cards back, damage by mask, end of turn with jump table, dispatch by id (0x14FD-0x1694), summon alternating between both players |
| [`effects_zh.c`](../src/libduel_eng/effects_zh.c) | 0x08894158-0x08895C8C | 29 | 0 | handlers: choice of hand card type (700 damage / destroy the special card), discard from the top of the graveyard, counters by zone, machines with jump table (0x7B-0x80), bet between players, hand refill up to 4, token summon by id (0x12A0-0x1A37), guess 0/1, card in zone D by name |
| [`effects_zi.c`](../src/libduel_eng/effects_zi.c) | 0x08895C8C-0x088966D8 | 8 | 0 | handlers: card face-down for the owner with target swap, multiple summon by level (0x157A/0x1978), damage/destruction by w[2], top card of the deck revealed (0x159D) |
| [`effects_088966D8.c`](../src/libduel_eng/effects_088966D8.c) | 0x088966D8-0x08898B10 | 24 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_08898B10.c`](../src/libduel_eng/effects_08898B10.c) | 0x08898B10-0x0889A75C | 25 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_0889A75C.c`](../src/libduel_eng/effects_0889A75C.c) | 0x0889A75C-0x0889C150 | 23 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_0889C150.c`](../src/libduel_eng/effects_0889C150.c) | 0x0889C150-0x0889CD38 | 10 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_0889CD38.c`](../src/libduel_eng/effects_0889CD38.c) | 0x0889CD38-0x088A1904 | 64 | 0 | effect handlers / candidate callbacks (parallel agents, 2026-10-21) |
| [`effects_088A1904.c`](../src/libduel_eng/effects_088A1904.c) | 0x088A1904-0x088A3430 | 26 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088A3430.c`](../src/libduel_eng/effects_088A3430.c) | 0x088A3430-0x088A49F8 | 19 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088A49F8.c`](../src/libduel_eng/effects_088A49F8.c) | 0x088A49F8-0x088A6464 | 26 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088A6464.c`](../src/libduel_eng/effects_088A6464.c) | 0x088A6464-0x088A67D8 | 2 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088A67D8.c`](../src/libduel_eng/effects_088A67D8.c) | 0x088A67D8-0x088A8B94 | 14 | 0 | effect handlers / candidate callbacks (parallel agents, 2026-10-21) |
| [`effects_088A8B94.c`](../src/libduel_eng/effects_088A8B94.c) | 0x088A8B94-0x088AF390 | 84 | 0 | effect handlers / candidate callbacks (parallel agents, 2026-10-21) |
| [`effects_088AF390.c`](../src/libduel_eng/effects_088AF390.c) | 0x088AF390-0x088AFD5C | 11 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088AFD5C.c`](../src/libduel_eng/effects_088AFD5C.c) | 0x088AFD5C-0x088B08B8 | 6 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`chain_prompt.c`](../src/libduel_eng/chain_prompt.c) | 0x088B08B8-0x088B153C | 3 | 0 | response window "activate a card?": event text, question after an event and after a link |
| [`effects_088B153C.c`](../src/libduel_eng/effects_088B153C.c) | 0x088B153C-0x088B1EAC | 5 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088B1EAC.c`](../src/libduel_eng/effects_088B1EAC.c) | 0x088B1EAC-0x088B2D0C | 7 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088B2D0C.c`](../src/libduel_eng/effects_088B2D0C.c) | 0x088B2D0C-0x088B3360 | 4 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088B3360.c`](../src/libduel_eng/effects_088B3360.c) | 0x088B3360-0x088B4560 | 21 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088B4560.c`](../src/libduel_eng/effects_088B4560.c) | 0x088B4560-0x088B7D94 | 63 | 0 | effect handlers (63 functions) |
| [`effects_088B7D94.c`](../src/libduel_eng/effects_088B7D94.c) | 0x088B7D94-0x088B9CC8 | 36 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088B9CC8.c`](../src/libduel_eng/effects_088B9CC8.c) | 0x088B9CC8-0x088BB8C0 | 30 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088BB8C0.c`](../src/libduel_eng/effects_088BB8C0.c) | 0x088BB8C0-0x088BC9E0 | 18 | 0 | effect handlers / candidate callbacks (parallel work by 4 agents, 2026-10-21) |
| [`effects_088BC9E0.c`](../src/libduel_eng/effects_088BC9E0.c) | 0x088BC9E0-0x088C004C | 53 | 0 | effect handlers / candidate callbacks (parallel agents, 2026-10-21) |
| [`effects_088C004C.c`](../src/libduel_eng/effects_088C004C.c) | 0x088C004C-0x088C134C | 12 | 0 | effect handlers / candidate callbacks (parallel agents, 2026-10-21) |
| [`effects_088C134C.c`](../src/libduel_eng/effects_088C134C.c) | 0x088C134C-0x088C2F80 | 21 | 0 | effect handlers / candidate callbacks (parallel agents, 2026-10-21) |
| [`duel_checks.c`](../src/libduel_eng/duel_checks.c) | 0x088C2F80-0x088C4448 | 17 | 0 | state checks between steps: continuous cards whose condition ended are destroyed or lose their effect |
| [`duel_lp.c`](../src/libduel_eng/duel_lp.c) | 0x088C4448-0x088C4864 | 9 | 0 | LP changes: damage and recovery with the cards that prevent them, commands 0x25-0x30, `DuelLpEv` event |
| [`duel_draws.c`](../src/libduel_eng/duel_draws.c) | 0x088C4864-0x088C77D4 | 18 | 1 | LP payment, draw and sending of cards from the deck and zone D with their commands; the long steps in asm |
| [`duel_cmds.c`](../src/libduel_eng/duel_cmds.c) | 0x088C77D4-0x088C7F18 | 15 | 0 | commands to the presentation via `duel_cmd` with 0x8000 for player 1, nesting counter of the displayed effect |
| [`field_watch.c`](../src/libduel_eng/field_watch.c) | 0x088C7F18-0x088C87A8 | 2 | 0 | control changed (monster switches sides) and effects tied to the monster zone that destroy or are destroyed |
| [`duel_reqs.c`](../src/libduel_eng/duel_reqs.c) | 0x088C87A8-0x088C936C | 17 | 0 | presentation commands about a zone: 0x36 card arrives, 0x37 effect of a card, 0x38 counter, 0x42 movement with its effects |
| [`duel_reqs2.c`](../src/libduel_eng/duel_reqs2.c) | 0x088C936C-0x088CA4E8 | 12 | 0 | more presentation commands: flip/change position 0x35, move between zones 0x3D/0x3E, from hand or graveyard to the field 0x3F |
| [`duel_hand.c`](../src/libduel_eng/duel_hand.c) | 0x088CA4E8-0x088CAF24 | 9 | 0 | cards that leave the hand for the graveyard, zone D or the field, command 0x33 and event with the `DuelMoveEv` bitfield |
| [`hand_add.c`](../src/libduel_eng/hand_add.c) | 0x088CAF24-0x088CB400 | 3 | 0 | cards from the graveyard / zone 0xF / opponent's graveyard to the hand (command 0x3F, reveal, event 0x1A) |
| [`duel_moves.c`](../src/libduel_eng/duel_moves.c) | 0x088CB400-0x088CC178 | 16 | 0 | movement commands between piles and the field 0x33/0x3F/0x41, attacks 0x29, shuffle zones 0x49, card leaving a zone 0x43 |
| [`duel_counters.c`](../src/libduel_eng/duel_counters.c) | 0x088CC178-0x088CC8EC | 8 | 0 | value and counter commands on a card 0x3A-0x3C and the cards that react to them |
| [`leave_field.c`](../src/libduel_eng/leave_field.c) | 0x088CC8EC-0x088D13CC | 7 | 0 | leaving the field: triggers, reach of an action, recursive marking of the zones that leave together, sending to a pile, `duel_act_apply` |
| [`act_apply.c`](../src/libduel_eng/act_apply.c) | 0x088D13CC-0x088D1DF4 | 30 | 0 | wrappers of `duel_act_apply` 0x088D1094: an effect of type 0xB, 0xD, 0xE or 0xF on a zone mask, test of a zone, action card built on the stack with `= {0}` |
| [`battle_088D1DF4.c`](../src/libduel_eng/battle_088D1DF4.c) | 0x088D1DF4-0x088D28F8 | 5 | 0 | building battle events (`DuelActX` field by field) |
| [`req_088D28F8.c`](../src/libduel_eng/req_088D28F8.c) | 0x088D28F8-0x088D6DE8 | 38 | 0 | duel request queue: `duel_cmd` (dispatch with jtbl), `duel_req_dispatch`, LP gain/loss |
| [`req_effect.c`](../src/libduel_eng/req_effect.c) | 0x088D6DE8-0x088DA5EC | 16 | 0 | requests that change effect entries and the values of a zone: add, change, free, activation order, value, counters, flip a card, change position, swap two zones, move to another zone or place, move from anywhere to a pile |
| [`req_step.c`](../src/libduel_eng/req_step.c) | 0x088DA5EC-0x088DEB2C | 57 | 1 | requests the engine runs one step per frame, `duel_req` 0x08914A30: input log, messages, graveyard and hand, summon and lower from hand, requests that only pass through to the host, phase change, end of turn, next turn, draw, send from deck to graveyard, effect and counter on a zone, place a card in a place, announce, activate and point at cards, banish, send to a pile, deck (shuffle, invert, return a card), mode, player and slot bits; 16-bit locations in the host messages |
| [`rules_check.c`](../src/libduel_eng/rules_check.c) | 0x088DEB2C-0x088DFFC0 | 23 | 0 | card, id and uid, position, face and count per zone as seen by the rules, mode, player and slot bits, paying costs, cards that prohibit activating, summoning or setting, locks of both players, who must respond |
| [`effect_mod.c`](../src/libduel_eng/effect_mod.c) | 0x088DFFC0-0x088E0890 | 11 | 0 | allocate/free effect entries, add and remove by source, type or card |
| [`effect_scan.c`](../src/libduel_eng/effect_scan.c) | 0x088E0890-0x088E1FE0 | 26 | 0 | countdown of temporary entries, cleanup at end of turn and on leaving a zone, swap of the origin zone, counts and searches of the entries a card placed in a zone, zone a card affects |
| [`effect_list.c`](../src/libduel_eng/effect_list.c) | 0x088E1FE0-0x088E2964 | 26 | 0 | effect lists of zones, special cards and the card list: search, count, add, walk |
| [`effect_live.c`](../src/libduel_eng/effect_live.c) | 0x088E2964-0x088E5800 | 11 | 0 | effect entry still in force, bit counting, usable cards per zone, `switch` by id of the activated card: whether it has a target, what it waits for before resolving, how many choices, who can respond, which side the cards go to the graveyard |
| [`card_place.c`](../src/libduel_eng/card_place.c) | 0x088E5800-0x088E5F84 | 14 | 0 | targets of an activation, copying and swapping cards, placing a card in a monster or spell/trap zone |
| [`card_find.c`](../src/libduel_eng/card_find.c) | 0x088E5F84-0x088E6998 | 19 | 0 | locating a uid on the field, in the piles and in special cards, index of a uid in each pile, values stored in the zone |
| [`piles.c`](../src/libduel_eng/piles.c) | 0x088E6998-0x088E7518 | 17 | 0 | card of a zone as seen by the rules, deck and zone C: stacking, shuffling, searching, removing, drawing, counts |
| [`deck_setup.c`](../src/libduel_eng/deck_setup.c) | 0x088E7518-0x088E80CC | 7 | 0 | deck from the recipe with uids, duel card list, swap of saved piles, removing and placing a card in a zone |
| [`field_active.c`](../src/libduel_eng/field_active.c) | 0x088E80CC-0x088E8CF4 | 10 | 0 | active copies of a card, disabled zones, special cards outside the zones |
| [`field_find.c`](../src/libduel_eng/field_find.c) | 0x088E8CF4-0x088E94E4 | 10 | 0 | copies of a card on the field by id or name, minimum activation order |
| [`field_count.c`](../src/libduel_eng/field_count.c) | 0x088E94E4-0x088EA23C | 20 | 0 | counts on the field by type, attribute, name, free zones |
| [`tribute.c`](../src/libduel_eng/tribute.c) | 0x088EA23C-0x088EAC0C | 9 | 0 | free zones in placement order, monsters that can be offered as tribute, double tribute, tribute counts |
| [`field_st.c`](../src/libduel_eng/field_st.c) | 0x088EAC0C-0x088EB710 | 17 | 0 | cards on the field by face, free spell/trap zones and zone choice, counts in the graveyard by type, same name on the field |
| [`protect.c`](../src/libduel_eng/protect.c) | 0x088EB710-0x088EBF44 | 4 | 0 | protection by 0x1368 with the same name, checks before acting with a monster, and reason code in `duel_err` |
| [`attack.c`](../src/libduel_eng/attack.c) | 0x088EBF44-0x088EC5D8 | 3 | 0 | attack restrictions per card, state and effects; can attack and has any target |
| [`attack_check.c`](../src/libduel_eng/attack_check.c) | 0x088EC5D8-0x088ED2E0 | 1 | 0 | monster attack conditions: protections, effects that prevent attacks, per-card conditions, stats and life points; 1 function of 3.3 KB |
| [`attack_target.c`](../src/libduel_eng/attack_target.c) | 0x088ED2E0-0x088EDE6C | 2 | 0 | attack targets: attacker restrictions, cards that protect or divert, conditions at declaration |
| [`direct_attack.c`](../src/libduel_eng/direct_attack.c) | 0x088EDE6C-0x088EE93C | 4 | 0 | direct attack: allowed, blocked while the opponent has a target, cards that attack directly |
| [`control.c`](../src/libduel_eng/control.c) | 0x088EE93C-0x088EF170 | 3 | 1 | attack mark, monster controller through control-change effects, two placement checks |
| [`immunity.c`](../src/libduel_eng/immunity.c) | 0x088EF170-0x088EF5EC | 5 | 0 | per-card immunity to effects and targets, via 0x1693, 0x1667 and 0x17A1, immunity to an activated card |
| [`act_target.c`](../src/libduel_eng/act_target.c) | 0x088EF5EC-0x088EFEE4 | 7 | 0 | target and effect of an activated card on the monster, counts on the field |
| [`grave.c`](../src/libduel_eng/grave.c) | 0x088EFEE4-0x088F1190 | 22 | 0 | chain targets, counters on the field, entering and leaving the graveyard and zone F, card on top, searches and counts in the graveyard and zone F, swap of zone D with the graveyard |
| [`hand.c`](../src/libduel_eng/hand.c) | 0x088F1190-0x088F1E5C | 15 | 0 | usable cards from the graveyard and zone F, hand: entry, exit, searches, counts, shuffling, level of a card from the work list |
| [`field_bonus.c`](../src/libduel_eng/field_bonus.c) | 0x088F1E5C-0x088F2D70 | 3 | 0 | ATK/DEF bonuses of field spells by type and of named cards, bonuses of monster effects and continuous cards, base ATK/DEF |
| [`field_stats.c`](../src/libduel_eng/field_stats.c) | 0x088F2D70-0x088F5D54 | 1 | 0 | `duel_field_stats`: effective ATK/DEF (own effect of ~70 cards, bonuses of cards and field spells, equipment, halves/doubles, inversion 0x1257) |
| [`stat_reason.c`](../src/libduel_eng/stat_reason.c) | 0x088F5D54-0x088F6380 | 6 | 0 | reason of each card that changes a monster, markers of all slots, ATK/DEF accessors; 6, with a jump table in `@data` |
| [`field_props.c`](../src/libduel_eng/field_props.c) | 0x088F6380-0x088F71D8 | 7 | 0 | effective level, type and species of the monster, species mask |
| [`msg.c`](../src/libduel_eng/msg.c) | 0x088F71D8-0x088F7EB4 | 4 | 0 | engine messages for the presentation, with a count of the pending ones |
| [`effects_a.c`](../src/libduel_eng/effects_a.c) | 0x088F7EB4-0x088F85D4 | 11 | 0 | message state, class of each command, first card effect handlers |
| [`effects_b.c`](../src/libduel_eng/effects_b.c) | 0x088F85D4-0x088F9024 | 5 | 0 | handlers |
| [`effects_c.c`](../src/libduel_eng/effects_c.c) | 0x088F9024-0x088F9668 | 3 | 0 | handlers |
| [`effects_d.c`](../src/libduel_eng/effects_d.c) | 0x088F9668-0x088F9C00 | 6 | 0 | handlers |
| [`effects_e.c`](../src/libduel_eng/effects_e.c) | 0x088F9C00-0x088FA288 | 3 | 0 | handlers |
| [`effects_f.c`](../src/libduel_eng/effects_f.c) | 0x088FA288-0x088FA920 | 5 | 0 | handlers |
| [`effects_g.c`](../src/libduel_eng/effects_g.c) | 0x088FA920-0x088FAEFC | 4 | 0 | handlers |
| [`effects_h.c`](../src/libduel_eng/effects_h.c) | 0x088FAEFC-0x088FB5E4 | 5 | 0 | handlers |
| [`effects_i.c`](../src/libduel_eng/effects_i.c) | 0x088FB5E4-0x088FBAC8 | 5 | 0 | handlers |
| [`effects_j.c`](../src/libduel_eng/effects_j.c) | 0x088FBAC8-0x088FC114 | 7 | 0 | handlers |
| [`effects_k.c`](../src/libduel_eng/effects_k.c) | 0x088FC114-0x088FCA90 | 10 | 0 | handlers; `DuelSrc` at +0x14 of `DuelAct` |
| [`effects_l.c`](../src/libduel_eng/effects_l.c) | 0x088FCA90-0x088FD2DC | 6 | 0 | handlers |
| [`effects_m.c`](../src/libduel_eng/effects_m.c) | 0x088FD2DC-0x088FD690 | 3 | 0 | handlers |
| [`effects_n.c`](../src/libduel_eng/effects_n.c) | 0x088FD690-0x088FDE68 | 7 | 0 | handlers |
| [`effects_o.c`](../src/libduel_eng/effects_o.c) | 0x088FDE68-0x088FE160 | 2 | 0 | handlers |
| [`duel_net.c`](../src/libduel_eng/duel_net.c) | 0x088FE160-0x088FE638 | 11 | 0 | online duel: duel messages through the BOOT netsync records, target mask by class, waiting for all players, duel state accessors |
| [`duel_api.c`](../src/libduel_eng/duel_api.c) | 0x088FE638-0x088FF0DC | 73 | 0 | accessors exported to libduel_draw: LP, counts and uids per zone, slot fields, player whose turn it is, phase, player type, `DuelSetup` at 0x089139F0 with the decks; player on each side in a tag duel, input log, host callback |
| [`duel_text.c`](../src/libduel_eng/duel_text.c) | 0x088FF0DC-0x088FF3FC | 7 | 0 | module memset/memcpy, YgSys_wcscpy/YgSys_wcscat accepting a dialog text id, decimal number in UCS-2, %s/%d substitution |
| [`duel_result.c`](../src/libduel_eng/duel_result.c) | 0x088FF3FC-0x08900C94 | 7 | 0 | result of a series of tag duels, deck statistics for the rewards, flags set at once in the save, update of the 40 duel records, computation of the 82 duel bonuses |
| [`duel_finish.c`](../src/libduel_eng/duel_finish.c) | 0x08900C94-0x08901BA0 | 5 | 0 | duel end: results, 118 titles, character table with binary search |

## libhtml_view (5 files, 16 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`html_net.c`](../src/libhtml_view/html_net.c) | 0x08804000-0x0880439C | 9 | 0 | scene entry (EhScript_RegisterScript), per-frame loop and push/pop of the viewer's network stack: network modules, sceNet/Inet/Resolver/Apctl, SSL, HTTP/HTTPS and cookies |
| [`lang_remap.c`](../src/libhtml_view/lang_remap.c) | 0x0880439C-0x08804414 | 1 | 0 | 0x0880439c: maps the config language id to the download-site language index |
| [`html_url.c`](../src/libhtml_view/html_url.c) | 0x08804414-0x088044B8 | 1 | 0 | viewer home page: Tag Force download page on Konami's site by region (jp, us, eu) |
| [`save_path.c`](../src/libhtml_view/save_path.c) | 0x088044B8-0x08804508 | 1 | 0 | 0x088044b8: builds "/PSP/SAVEDATA/<GAMEID>" |
| [`html_viewer.c`](../src/libhtml_view/html_viewer.c) | 0x08804508-0x088047F4 | 4 | 0 | sceUtilityHtmlViewer session: parameters (download folder = save folder, 3 tabs, 6 MB of memory in .bss) and the network → viewer → end state machine |

## liblabo (2 files, 13 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`labo_menu.c`](../src/liblabo/labo_menu.c) | 0x08804000-0x08804AD0 | 7 | 0 | entry of scene 9 "Labo Debug Menu" (development menu left in the game): state machine with 12 states, on-demand loading of the sub-screen gmodules, drawing table per state |
| [`voicetest.c`](../src/liblabo/voicetest.c) | 0x08804AD0-0x088054F8 | 6 | 0 | voice test in the Labo menu ("Japanese Only"): character/sub/pack/voice, BGM and voice, speech read from labo/voicetest.ehp; BGM tables, formats and SJIS labels |

## libtutoriallist (4 files, 26 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`tlist_main.c`](../src/libtutoriallist/tlist_main.c) | 0x08804000-0x088042F4 | 5 | 0 | entry of the tutorial list (init/update/result/draw, imported by libtitle, libstory and liblabo): caller's heap or a 2 MB FPL, preselected lesson, fades, result |
| [`tlist_draw.c`](../src/libtutoriallist/tlist_draw.c) | 0x088042F4-0x08805B0C | 10 | 0 | drawing: background bg.ehf, title, window with two tabs, rows with number and title in a 9-slice frame, pulsing cursor, scroll bar |
| [`tlist_res.c`](../src/libtutoriallist/tlist_res.c) | 0x08805B0C-0x08805F10 | 9 | 0 | asynchronous read of database/tutoriallist.ehp and resource table by id (qsort, binary search, cache), language letter |
| [`tlist_list.c`](../src/libtutoriallist/tlist_list.c) | 0x08805F10-0x088065B0 | 2 | 0 | assembly of the two lists by completed lessons (8-23 on tab 0, 0-7 under "basic"), title height, scrolling to the preselected one, pad input |

## libduelrecord (3 files, 27 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`drec_main.c`](../src/libduelrecord/drec_main.c) | 0x08804000-0x08804690 | 13 | 0 | duel record entry (init/update/draw, imported by libtitle, libstory and liblabo): screen state machine, loading of database/duelrecord.ehp and file lookup by id |
| [`drec_draw.c`](../src/libduelrecord/drec_draw.c) | 0x08804690-0x088060A4 | 10 | 0 | drawing: header with percentage, tabs, rows (number, text, value, time mm:ss, blinking new mark), scroll bar |
| [`drec_build.c`](../src/libduelrecord/drec_build.c) | 0x088060A4-0x08806A2C | 4 | 0 | building the three tabs from the save (40 counters, 83 items, 118 items; tab 2 only with sysflag 7), completion percentage, pad input, item tables |

## libpassword (4 files, 33 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`password_main.c`](../src/libpassword/password_main.c) | 0x08804000-0x08804844 | 11 | 0 | entry of the Password Machine, state dispatch, resources from labo/password.ehp (asynchronous read, id→name table with qsort and binary search, language letter) |
| [`draw.c`](../src/libpassword/draw.c) | 0x08804844-0x0880597C | 8 | 0 | drawing: background, monitor, message window with scrolling text and blinking cursor, card image in 154 lines with sinusoidal wave, keypad and digits (EHF) |
| [`states.c`](../src/libpassword/states.c) | 0x0880597C-0x08807460 | 8 | 0 | scenes: introduction, 8-digit keypad, password check (CARD_GetCardIDByPassword, range 0xFA7-0x1B2D, 6 excluded ids), card found and added, not found, exit |
| [`keypad.c`](../src/libpassword/keypad.c) | 0x08807460-0x088078D0 | 6 | 0 | 3x4 keypad layout and cursor, animation ranges of key.ehf/nixi.ehf, excluded card ids |

## libduel_mgr (5 files, 158 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`dmgr_main.c`](../src/libduel_mgr/dmgr_main.c) | 0x08804000-0x08805FF8 | 23 | 0 | scene 6 entry, scene thread (loading libduel_draw and codecs, deck change, tutorial, duel, result, network), exit and draw callbacks, duel preparation (players, decks, LP, music) |
| [`dmgr_event.c`](../src/libduel_mgr/dmgr_event.c) | 0x08805FF8-0x08808A20 | 31 | 0 | duel presentation event queue (character cut-ins by signature card, music by LP mood, turn and partner change, duel end), dispatch of the engine callback and frame-by-frame playback |
| [`dmgr_janken.c`](../src/libduel_mgr/dmgr_janken.c) | 0x08808A20-0x0880C8E8 | 26 | 0 | duel start menu: rock-paper-scissors for the first turn (local or ad hoc), play first or second, partner deck swap over the network, drawing |
| [`dmgr_partner.c`](../src/libduel_mgr/dmgr_partner.c) | 0x0880C8E8-0x0880F9C0 | 38 | 0 | partner and opponent panel (faces, names, decks, EHF animations), face table per character, text and sprite utilities |
| [`dmgr_result.c`](../src/libduel_mgr/dmgr_result.c) | 0x0880F9C0-0x08815888 | 40 | 0 | result screen (bonuses, records and titles in scrolling pages, cash payout, series scoreboard, rematch and network-wait dialogs) |

## libselect_card (15 files, 207 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`sc_main.c`](../src/libselect_card/sc_main.c) | 0x08804000-0x08804D0C | 18 | 0 | entry, init/update/unload, EHP packs and resources by id, lookups by id and type→icon |
| [`sc_parts.c`](../src/libselect_card/sc_parts.c) | 0x08804D0C-0x08807630 | 24 | 0 | drawing parts (digits, frames, icons, ATK/DEF, card figure, marks, type line, counters, scroll bar with arrows, help window) |
| [`sc_draw.c`](../src/libselect_card/sc_draw.c) | 0x08807630-0x08808040 | 8 | 0 | per-frame drawing (export), popup layer, bg.ehf background, type window, separator lines and title |
| [`sc_panes.c`](../src/libselect_card/sc_panes.c) | 0x08808040-0x088099CC | 9 | 0 | pane headers, tab counts, figure grid, wide/narrow lines |
| [`sc_lists.c`](../src/libselect_card/sc_lists.c) | 0x088099CC-0x0880AD2C | 16 | 0 | lists of the two panes (caller's ids, swap/conversion, rental, partner), add/remove, totals, saving the result |
| [`sc_input.c`](../src/libselect_card/sc_input.c) | 0x0880AD2C-0x0880C940 | 18 | 0 | layouts/modes/tabs by type and language, input dispatch, grid/list cursors, paging, group jumps, focus frame |
| [`sc_state.c`](../src/libselect_card/sc_state.c) | 0x0880C940-0x0880D54C | 11 | 0 | card under the cursor, information screen, preparation after loading, tab switch, scroll adjustment, undo history |
| [`sc_info.c`](../src/libselect_card/sc_info.c) | 0x0880D54C-0x0880E64C | 12 | 0 | card information strip, icons, button with caption, panel shadow, sort value, opening the action menu |
| [`sc_action.c`](../src/libselect_card/sc_action.c) | 0x0880E64C-0x0880FFCC | 22 | 0 | action menu and submenus (mark, information, clear/restore, layout, new-mark) |
| [`sc_sort.c`](../src/libselect_card/sc_sort.c) | 0x0880FFCC-0x08810BF4 | 9 | 0 | live sort menu, order/direction icons |
| [`sc_filter.c`](../src/libselect_card/sc_filter.c) | 0x08810BF4-0x088119C8 | 13 | 0 | stable sort by the nine keys, key values, mark filter, incremental search with history, filters by type/attribute/race |
| [`sc_match.c`](../src/libselect_card/sc_match.c) | 0x088119C8-0x088121D0 | 7 | 0 | remaining filters and text search (Horspool) over normalized names/text |
| [`sc_fmenu.c`](../src/libselect_card/sc_fmenu.c) | 0x088121D0-0x08813CF4 | 15 | 0 | filter menu (value grid per page), value icons/captions, opening the word window |
| [`sc_word.c`](../src/libselect_card/sc_word.c) | 0x08813CF4-0x08815168 | 11 | 0 | word search (system keyboard, history, progress bar) |
| [`sc_move.c`](../src/libselect_card/sc_move.c) | 0x08815168-0x08816DD4 | 14 | 0 | system keyboard update, moving a card between panes with a curved flight and undo, message popup and exit confirmation |

## libcardalbum (7 files, 68 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`ca_main.c`](../src/libcardalbum/ca_main.c) | 0x08804000-0x08804408 | 4 | 0 | entry, exported init/update, and album release |
| [`ca_res.c`](../src/libcardalbum/ca_res.c) | 0x08804408-0x08804D08 | 13 | 0 | resources (database/cardalbum.ehp, textures and models by id, CIP readers, figure preload queue) |
| [`ca_gfx.c`](../src/libcardalbum/ca_gfx.c) | 0x08804D08-0x08805CA4 | 11 | 0 | 3D part: GE state, light, camera, cover, page models with the figures as texture, 3D cursor |
| [`ca_draw.c`](../src/libcardalbum/ca_draw.c) | 0x08805CA4-0x0880681C | 6 | 0 | 2D part: background, title bar with percentage, jump menu, cursor hand, digits |
| [`ca_input.c`](../src/libcardalbum/ca_input.c) | 0x0880681C-0x08807CD0 | 13 | 0 | input (cells, corners, menu), preload of the visible sides, card under the cursor, page turn and animated jump |
| [`ca_list.c`](../src/libcardalbum/ca_list.c) | 0x08807CD0-0x08808E5C | 15 | 0 | album list in sort order, jump to index/group, detail screen, page-turn acceleration, page objects |
| [`ca_index.c`](../src/libcardalbum/ca_index.c) | 0x08808E5C-0x08809B30 | 6 | 0 | index window by initial letter (kana/alphabet) and extra pages |

## libcharalist (4 files, 50 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`cl_res.c`](../src/libcharalist/cl_res.c) | 0x08804000-0x08804810 | 12 | 0 | database/charalist.ehp, resources by id, compressed bust-ups from field/bustup/ and voice tables |
| [`cl_main.c`](../src/libcharalist/cl_main.c) | 0x08804810-0x08804F48 | 7 | 0 | entry, exported init/update/result, drawing a duelist for the story, and release |
| [`cl_draw.c`](../src/libcharalist/cl_draw.c) | 0x08804F48-0x08807F68 | 21 | 0 | window with three tabs, duelist rows (face, number, name, level, stars, record), cursor, scroll bars and detail page |
| [`cl_list.c`](../src/libcharalist/cl_list.c) | 0x08807F68-0x0880A34C | 10 | 0 | tabs built from the encounters, list and detail entry (outfits, profile, voice test), character table and portrait |

## libconv_machine (4 files, 47 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`cm_main.c`](../src/libconv_machine/cm_main.c) | 0x08804000-0x08804B50 | 15 | 0 | entry, exported init/update, release, loading of the packs and files by language, resource and model lookup |
| [`cm_draw.c`](../src/libconv_machine/cm_draw.c) | 0x08804B50-0x08805FF8 | 10 | 0 | exported drawing, background, machine panel, EHF animations, message window, cards, flash, dimming, name and hint |
| [`cm_gfx.c`](../src/libconv_machine/cm_gfx.c) | 0x08805FF8-0x08806D4C | 10 | 0 | GE state, lights, cameras, machine lid, cards entering and a card leaving with a rendered texture |
| [`cm_states.c`](../src/libconv_machine/cm_states.c) | 0x08806D4C-0x08808A38 | 12 | 0 | states (introduction, card choice, insertion, conversion, result with name and ticket, retry question), drawing the card by group, gauge and animation slots |

## liblimitlist (8 files, 62 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`ll_util.c`](../src/liblimitlist/ll_util.c) | 0x08804000-0x08804128 | 3 | 0 | index into fileTbl.dat, pair lookup (card, value), type icon and the official forbidden/limited list |
| [`ll_draw.c`](../src/liblimitlist/ll_draw.c) | 0x08804128-0x08805948 | 14 | 0 | numbers, 9-slice frame, icons, ATK/DEF, card figure (alternative artwork), type band, counters, arrows, scroll bar |
| [`ll_scroll.c`](../src/liblimitlist/ll_scroll.c) | 0x08805948-0x08805A00 | 2 | 0 | text scrolling with the analog stick |
| [`ll_res.c`](../src/liblimitlist/ll_res.c) | 0x08805A00-0x088060C4 | 9 | 0 | asynchronous deck/all packs and limitlist.ehp, id->resource tables (qsort/bsearch), CIP reader, card list |
| [`ll_main.c`](../src/liblimitlist/ll_main.c) | 0x088060C4-0x08806490 | 4 | 0 | entry, init (5 MB heap), state machine, step-by-step release |
| [`ll_screen.c`](../src/liblimitlist/ll_screen.c) | 0x08806490-0x0880740C | 8 | 0 | screen drawing: background, tabs with sizes, header, rows or grid, deck/partner/owned counters |
| [`ll_list.c`](../src/liblimitlist/ll_list.c) | 0x0880740C-0x08808934 | 13 | 0 | assembling the lists, list/grid cursor with paging, tabs, card sheet, deck checking |
| [`ll_menu.c`](../src/liblimitlist/ll_menu.c) | 0x08808934-0x08809538 | 9 | 0 | help menus, illegal-card warning, lists (official/clear/extra data) |

## librecipe_viewer (7 files, 69 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`rv_res.c`](../src/librecipe_viewer/rv_res.c) | 0x08804000-0x08804778 | 9 | 0 | deck/all packs (or the caller's) and deck/recipe_view, id->resource tables, CIP, card list |
| [`rv_util.c`](../src/librecipe_viewer/rv_util.c) | 0x08804778-0x08804918 | 4 | 0 | index into fileTbl.dat, pair lookup, type icon, partners who have the card |
| [`rv_draw.c`](../src/librecipe_viewer/rv_draw.c) | 0x08804918-0x08805874 | 11 | 0 | sprite digits, numbers, frame, card figure and marks, button with text, arrows, analog scrolling |
| [`rv_screen.c`](../src/librecipe_viewer/rv_screen.c) | 0x08805874-0x08807A44 | 16 | 0 | background, title by mode, counts/bars by type, recipe grid, lists with scroll bar, cursor |
| [`rv_list.c`](../src/librecipe_viewer/rv_list.c) | 0x08807A44-0x08809274 | 12 | 0 | lists of the extra data, list and grid entry, card sheet, menu blink, animations, grid assembly |
| [`rv_menu.c`](../src/librecipe_viewer/rv_menu.c) | 0x08809274-0x0880A248 | 13 | 0 | cards per row, entry under the cursor, reveal, confirm/option menus, on-screen keyboard |
| [`rv_main.c`](../src/librecipe_viewer/rv_main.c) | 0x0880A248-0x0880A99C | 4 | 0 | entry, init (lists, 4 MB heap), update with result, release |

## libtitle (30 files, 434 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`t_main.c`](../src/libtitle/t_main.c) | 0x08804000-0x08804348 | 6 | 0 | module entry, scene 13 thread, init and callbacks |
| [`t_menu.c`](../src/libtitle/t_menu.c) | 0x08804348-0x088056EC | 16 | 0 | main menu (save check, main list and sublists) |
| [`t_sub.c`](../src/libtitle/t_sub.c) | 0x088056EC-0x088062B4 | 27 | 0 | sub-screens loaded by the title (PRX, callbacks, init/update/draw) |
| [`t_state.c`](../src/libtitle/t_state.c) | 0x088062B4-0x08806EF0 | 13 | 0 | state change after the fade, save warnings, new-game flow |
| [`t_update.c`](../src/libtitle/t_update.c) | 0x08806EF0-0x08807C98 | 10 | 0 | per-frame update/draw (dispatch by state, boot, logos, movie) |
| [`t_gfx.c`](../src/libtitle/t_gfx.c) | 0x08807C98-0x08808D48 | 33 | 0 | resources and drawing (logos, packs by language, messages, sprites, fade) |
| [`t_tmenu.c`](../src/libtitle/t_tmenu.c) | 0x08808D48-0x08809DC4 | 10 | 0 | panel menus (staggered fade, cursor, accept/cancel) |
| [`t_scene.c`](../src/libtitle/t_scene.c) | 0x08809DC4-0x0880A41C | 6 | 0 | exit to the duel (random-duel GameState, lessons, free duel, tutorials) |
| [`t_res.c`](../src/libtitle/t_res.c) | 0x0880A41C-0x0880AFA0 | 16 | 0 | EHF layers, screen plate, sub-screen modules, sound reset |
| [`t_screen.c`](../src/libtitle/t_screen.c) | 0x0880AFA0-0x0880B7D0 | 7 | 0 | title screen, new game, continue |
| [`t_screen2.c`](../src/libtitle/t_screen2.c) | 0x0880B7D0-0x0880C0F0 | 11 | 0 | menu options screen |
| [`t_msg.c`](../src/libtitle/t_msg.c) | 0x0880C0F0-0x0880C998 | 12 | 0 | message window (up to three lines, paging) |
| [`t_cfg.c`](../src/libtitle/t_cfg.c) | 0x0880C998-0x0880D454 | 8 | 0 | options screen (state 17) and copying of the system options |
| [`t_cfgdraw.c`](../src/libtitle/t_cfgdraw.c) | 0x0880D454-0x0880EB20 | 8 | 0 | options drawing (groups, volume gauge, arrows, ON/OFF) |
| [`t_lang.c`](../src/libtitle/t_lang.c) | 0x0880EB20-0x0880F438 | 6 | 0 | language selection (state 19), reload of the pack and card database; JP has its own `tlang_update`, EU adds 5 functions for the boot-time state 40 |
| [`t_osk.c`](../src/libtitle/t_osk.c) | 0x0880F438-0x0880F900 | 2 | 0 | on-screen keyboard (SceUtility OSK), same code as librecipe_viewer |
| [`t_name.c`](../src/libtitle/t_name.c) | 0x0880F900-0x088106D8 | 14 | 0 | new game (state 8: name, confirmation, saving) and title_prompt |
| [`t_panel.c`](../src/libtitle/t_panel.c) | 0x088106D8-0x08813088 | 27 | 0 | cell box with scrolling, tabs, window with tabs, nine-piece frames, blinking cursor, ready boxes and hints |
| [`t_ext.c`](../src/libtitle/t_ext.c) | 0x08813088-0x08813AC4 | 8 | 0 | extra data cards (state 6): .YGC from the Memory Stick, new card received in three copies |
| [`t_freeduel.c`](../src/libtitle/t_freeduel.c) | 0x08813AC4-0x0881494C | 8 | 0 | free duel: player and deck lists, options panel, sub-screen dispatch, ad hoc network events |
| [`t_fdnet.c`](../src/libtitle/t_fdnet.c) | 0x0881494C-0x088162CC | 8 | 0 | ad hoc free duel: player packets, deck-swap state machine, network duel GameState, readiness and seats |
| [`t_fdvscpu.c`](../src/libtitle/t_fdvscpu.c) | 0x088162CC-0x08818A88 | 24 | 0 | free duel: drawing dispatch, duel vs CPU, duel configuration (cursor), rules and player grid |
| [`t_fdduelist.c`](../src/libtitle/t_fdduelist.c) | 0x08818A88-0x088195B4 | 6 | 0 | free duel: choice of duelist |
| [`t_fdadhoc.c`](../src/libtitle/t_fdadhoc.c) | 0x088195B4-0x0881BA64 | 10 | 0 | free duel: top of the ad hoc mode (panels, handlers, drawing) |
| [`t_fdlobby.c`](../src/libtitle/t_fdlobby.c) | 0x0881BA64-0x0881E0CC | 32 | 0 | free duel: password lobby (cards via libselect_card), duel info, entry vs CPU, option list |
| [`t_fddraw.c`](../src/libtitle/t_fddraw.c) | 0x0881E0CC-0x0881F02C | 10 | 0 | free duel: box titles, icons, character choice (libcharalist), entry message |
| [`t_partner.c`](../src/libtitle/t_partner.c) | 0x0881F02C-0x08821D3C | 39 | 0 | partner/opponent panel (copy of dmgr_partner.c with four more functions) |
| [`t_duel.c`](../src/libtitle/t_duel.c) | 0x08821D3C-0x08824DA8 | 39 | 0 | duel against the computer (state 12, menu item 1): rules (tag, deck swap, LP, time), partner, opponents, character through libcharalist |
| [`t_deckpick.c`](../src/libtitle/t_deckpick.c) | 0x08824DA8-0x0882647C | 13 | 0 | deck choice in the duel settings (state 12 and ad hoc): own and saved decks, recipes, extra data files, rows with owner and record, accelerated cursor repeat |
| [`t_chr.c`](../src/libtitle/t_chr.c) | 0x0882647C-0x08826B8C | 5 | 0 | numbers with the font and with digit sprites, character portrait, face table |

## libdeck (21 files, 328 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`dk_lists.c`](../src/libdeck/dk_lists.c) | 0x08804000-0x088060B0 | 23 | 0 | editor card lists (main, side, extra, chest, extra view, lent to the partner): assembly from sysstate, adding/removing, visible order, totals, save/load deck |
| [`dk_move.c`](../src/libdeck/dk_move.c) | 0x088060B0-0x0880931C | 17 | 0 | moving a card between lists: target window, curved flight, undo, copy/forbidden limits, slot positions |
| [`dk_input.c`](../src/libdeck/dk_input.c) | 0x0880931C-0x0880A694 | 12 | 0 | input of the list screen: dispatch by state, move/action/tab/layout keys, L/R, cursors, analog scrolling, focus frame |
| [`dk_mode.c`](../src/libdeck/dk_mode.c) | 0x0880A694-0x0880B874 | 10 | 0 | deck check before saving, message popup, panel layout switch, tabs, background animation |
| [`dk_main.c`](../src/libdeck/dk_main.c) | 0x0880B874-0x0880BD30 | 7 | 0 | module entry, scene thread (init, loop, fade, saving), exit, drawing callbacks |
| [`dk_pane.c`](../src/libdeck/dk_pane.c) | 0x0880BD30-0x0880C728 | 10 | 0 | list sprites, cursor input, text of the card under the cursor, list switch in the pane, scroll limits, undo |
| [`dk_scene.c`](../src/libdeck/dk_scene.c) | 0x0880C728-0x0880D6C0 | 9 | 0 | rewards when entering through the story, deck name, per-frame update and sub-screens (info, help, librecipe_viewer, libdeck_tutorial) |
| [`dk_res.c`](../src/libdeck/dk_res.c) | 0x0880D6C0-0x0880DBD0 | 9 | 0 | asynchronous deck/all_%c.ehp pack, card image reader, resource table and lookup by id |
| [`dk_draw.c`](../src/libdeck/dk_draw.c) | 0x0880DBD0-0x0880E4D0 | 8 | 0 | drawing callback, popup layer, bg.ehf, d_window0.ehf, deck name, pane lines |
| [`dk_panes.c`](../src/libdeck/dk_panes.c) | 0x0880E4D0-0x0880F1E4 | 6 | 0 | pane headers, copies on the tabs, deck cards by attribute |
| [`dk_cards.c`](../src/libdeck/dk_cards.c) | 0x0880F1E4-0x088103A0 | 7 | 0 | cards in a grid or rows and the strip for the card under the cursor with scrolling description |
| [`dk_icons.c`](../src/libdeck/dk_icons.c) | 0x088103A0-0x08810CD0 | 8 | 0 | card icons, button with label, panel/tab shadow, sort-value balloon |
| [`dk_sortmenu.c`](../src/libdeck/dk_sortmenu.c) | 0x08810CD0-0x08812510 | 15 | 0 | sort menu (keys and direction, live reordering) and type list of the filter menu |
| [`dk_fmenu.c`](../src/libdeck/dk_fmenu.c) | 0x08812510-0x08813268 | 8 | 0 | filter value window, value icons, mark and label |
| [`dk_action.c`](../src/libdeck/dk_action.c) | 0x08813268-0x08815280 | 26 | 0 | card action menu and submenus (info, favorite, sort/filter/search, deck operations, layout, new-mark) |
| [`dk_parts.c`](../src/libdeck/dk_parts.c) | 0x08815280-0x08817D18 | 28 | 0 | common drawing parts (digits, frames, icons, ATK/DEF, image, counters, scroll bar, button help) |
| [`dk_filter.c`](../src/libdeck/dk_filter.c) | 0x08817D18-0x088192C8 | 20 | 0 | list filters and sorting (incremental search, filters by type/race/level/limit/genre, Horspool, stable sort by 9 keys) |
| [`dk_word.c`](../src/libdeck/dk_word.c) | 0x088192C8-0x0881A69C | 11 | 0 | word search (window with history, system keyboard, progress bar) |
| [`dk_osk.c`](../src/libdeck/dk_osk.c) | 0x0881A69C-0x0881AB64 | 2 | 0 | system keyboard (SceUtilityOsk) for the deck name |
| [`dk_help_ui.c`](../src/libdeck/dk_help_ui.c) | 0x0881AB64-0x0881D918 | 74 | 0 | help widgets: button bar, callback-driven scrollable list, topics, pages, text panel with image, nine/three-part sprites |
| [`dk_help.c`](../src/libdeck/dk_help.c) | 0x0881D918-0x0881E870 | 18 | 0 | help screen (duel and editor): opening by id, fade states, page image read from help/ |

## libshop (17 files, 223 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`shop_main.c`](../src/libshop/shop_main.c) | 0x08804000-0x088052F8 | 28 | 0 | scene entries (init/update/draw/term), resources by id (bsearch), number, 2D, shelf |
| [`shop_gfx.c`](../src/libshop/shop_gfx.c) | 0x088052F8-0x08805AB4 | 8 | 0 | 3D layers of the shop and of the cards, GE state, selection, waiting for the deck pack, purchase saved |
| [`shop_state.c`](../src/libshop/shop_state.c) | 0x08805AB4-0x08807CAC | 11 | 0 | shop state machine, secret code, main and shelf input, purchase steps |
| [`shop_clerk.c`](../src/libshop/shop_clerk.c) | 0x08807CAC-0x08808B44 | 13 | 0 | models, the clerk (loading, sliding, blinking, speech, voice) |
| [`shop_msgwin.c`](../src/libshop/shop_msgwin.c) | 0x08808B44-0x08809D2C | 20 | 0 | message window with typed text |
| [`shop_points.c`](../src/libshop/shop_points.c) | 0x08809D2C-0x0880A960 | 16 | 0 | DP counter |
| [`shop_packs.c`](../src/libshop/shop_packs.c) | 0x0880A960-0x0880C238 | 14 | 0 | state, price, name and unlocking of the packs, stock, collection percentage |
| [`shop_shelf.c`](../src/libshop/shop_shelf.c) | 0x0880C238-0x0880D298 | 12 | 0 | counter, spending, shelf and layers |
| [`shop_list.c`](../src/libshop/shop_list.c) | 0x0880D298-0x0880EF74 | 13 | 0 | list of purchased cards (rows, counters, cursor, key balloon) |
| [`shop_parts.c`](../src/libshop/shop_parts.c) | 0x0880EF74-0x088117B8 | 26 | 0 | UI parts (same source as sc_parts of libselect_card) |
| [`shop_open.c`](../src/libshop/shop_open.c) | 0x088117B8-0x08812C60 | 12 | 0 | opening the purchased packs, cards added to the list |
| [`shop_anim.c`](../src/libshop/shop_anim.c) | 0x08812C60-0x08813808 | 6 | 0 | animation of the opened pack and the cards' curves |
| [`shop_detail.c`](../src/libshop/shop_detail.c) | 0x08813808-0x08813FF4 | 9 | 0 | menu for a purchased card |
| [`shop_sort.c`](../src/libshop/shop_sort.c) | 0x08813FF4-0x08814BE8 | 9 | 0 | sort dialog (keys and direction, live reordering) |
| [`shop_dialog.c`](../src/libshop/shop_dialog.c) | 0x08814BE8-0x08814F58 | 3 | 0 | yes/no dialogs (exit, buy, open the list) |
| [`shop_glow.c`](../src/libshop/shop_glow.c) | 0x08814F58-0x08817DD4 | 18 | 0 | glow of rare cards (light bar with scissor, super/ultra effects), GE and matrix helpers |
| [`shop_lsort.c`](../src/libshop/shop_lsort.c) | 0x08817DD4-0x08818554 | 5 | 0 | list sorting (13 keys, stable qsort), value shown in the row |

## libdeck_swap (20 files, 204 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`ds_res.c`](../src/libdeck_swap/ds_res.c) | 0x08804000-0x08804608 | 10 | 0 | deck packs `all_%c.ehp` and `deck/deckswap.ehp`, resources by id, loading steps and screen assembly |
| [`ds_state.c`](../src/libdeck_swap/ds_state.c) | 0x08804608-0x08804E2C | 8 | 0 | cursor input, information text, tab switch, scrolling, undo history |
| [`ds_lists.c`](../src/libdeck_swap/ds_lists.c) | 0x08804E2C-0x08805E58 | 14 | 0 | main/side/extra lists built from RecipeData with the partners' cards fixed, totals, saving the deck |
| [`ds_mode.c`](../src/libdeck_swap/ds_mode.c) | 0x08805E58-0x08806654 | 7 | 0 | panel layouts, tabs, window and swap-flow animation |
| [`ds_draw.c`](../src/libdeck_swap/ds_draw.c) | 0x08806654-0x08806F0C | 3 | 0 | per-frame drawing export, popup layer, information strip |
| [`ds_icons.c`](../src/libdeck_swap/ds_icons.c) | 0x08806F0C-0x08807828 | 8 | 0 | icons, button with label, panel shadow, detail |
| [`ds_bg.c`](../src/libdeck_swap/ds_bg.c) | 0x08807828-0x08808A54 | 13 | 0 | background, swap-flow window with the difference to the deck size, headers and totals, attributes, time remaining |
| [`ds_cards.c`](../src/libdeck_swap/ds_cards.c) | 0x08808A54-0x08809804 | 6 | 0 | card grid and rows, small rows |
| [`ds_input.c`](../src/libdeck_swap/ds_input.c) | 0x08809804-0x0880AB28 | 12 | 0 | input dispatch, help states, cursors, pages, groups, scrolling, focus |
| [`ds_sortmenu.c`](../src/libdeck_swap/ds_sortmenu.c) | 0x0880AB28-0x0880B750 | 9 | 0 | sort menu |
| [`ds_sort.c`](../src/libdeck_swap/ds_sort.c) | 0x0880B750-0x0880BE1C | 5 | 0 | stable sort, key value |
| [`ds_move.c`](../src/libdeck_swap/ds_move.c) | 0x0880BE1C-0x0880D23C | 11 | 0 | moving a card between main and extra (curved flight, undo), slot positions |
| [`ds_filter.c`](../src/libdeck_swap/ds_filter.c) | 0x0880D23C-0x0880DFFC | 14 | 0 | incremental search, filters, Horspool search |
| [`ds_word.c`](../src/libdeck_swap/ds_word.c) | 0x0880DFFC-0x0880F3E0 | 11 | 0 | word search window |
| [`ds_fmenu.c`](../src/libdeck_swap/ds_fmenu.c) | 0x0880F3E0-0x08810D64 | 14 | 0 | filter menu and values |
| [`ds_action.c`](../src/libdeck_swap/ds_action.c) | 0x08810D64-0x08812510 | 20 | 0 | action menu and submenus |
| [`ds_anim.c`](../src/libdeck_swap/ds_anim.c) | 0x08812510-0x08812880 | 2 | 0 | time limit (time-up popup), cursor timer, information screen |
| [`ds_parts.c`](../src/libdeck_swap/ds_parts.c) | 0x08812880-0x08815318 | 28 | 0 | drawing parts |
| [`ds_osk.c`](../src/libdeck_swap/ds_osk.c) | 0x08815318-0x088157E0 | 2 | 0 | system keyboard |
| [`ds_scene.c`](../src/libdeck_swap/ds_scene.c) | 0x088157E0-0x08815ED4 | 7 | 0 | exports (init/update) and popups |

## libtutorial (9 files, 207 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`tut_main.c`](../src/libtutorial/tut_main.c) | 0x08804000-0x088046B4 | 15 | 0 | exports, per-frame state machine, lock |
| [`tut_cmd.c`](../src/libtutorial/tut_cmd.c) | 0x088046B4-0x08805034 | 30 | 0 | commands coming from libduel_mgr |
| [`tut_res.c`](../src/libtutorial/tut_res.c) | 0x08805034-0x088056E0 | 24 | 0 | pack and resources, sprintf helpers |
| [`tut_window.c`](../src/libtutorial/tut_window.c) | 0x088056E0-0x08806BC0 | 25 | 0 | message windows |
| [`tut_sprite.c`](../src/libtutorial/tut_sprite.c) | 0x08806BC0-0x08807A10 | 26 | 0 | sprites, highlights, pause |
| [`tut_arrow.c`](../src/libtutorial/tut_arrow.c) | 0x08807A10-0x08807E24 | 8 | 0 | arrows |
| [`tut_script.c`](../src/libtutorial/tut_script.c) | 0x08807E24-0x08809A5C | 50 | 0 | lesson script, duel assembly (%02d_field_set.txt), action filter, event hook, yes/no |
| [`tut_text.c`](../src/libtutorial/tut_text.c) | 0x08809A5C-0x0880AC6C | 23 | 0 | speech box (typed text, pages, blinking icon) |
| [`tut_face.c`](../src/libtutorial/tut_face.c) | 0x0880AC6C-0x0880B284 | 6 | 0 | face animation (bust-up) |

## libdeck_tutorial (17 files, 293 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`dt_main.c`](../src/libdeck_tutorial/dt_main.c) | 0x08804000-0x088058E0 | 14 | 0 | init/load/release, frame, highlight shapes, button hints, notice board |
| [`dt_res.c`](../src/libdeck_tutorial/dt_res.c) | 0x088058E0-0x08805BE4 | 7 | 0 | tutorial pack |
| [`dt_edraw.c`](../src/libdeck_tutorial/dt_edraw.c) | 0x08805BE4-0x08808C6C | 29 | 0 | editor drawing (lines, grid, counters, information) |
| [`dt_parts.c`](../src/libdeck_tutorial/dt_parts.c) | 0x08808C6C-0x0880B704 | 28 | 0 | copy of sc_parts.c (icons, digits, card figure) |
| [`dt_lists.c`](../src/libdeck_tutorial/dt_lists.c) | 0x0880B704-0x0880CDC8 | 19 | 0 | card lists (copy of dk_lists.c) |
| [`dt_move.c`](../src/libdeck_tutorial/dt_move.c) | 0x0880CDC8-0x088100AC | 17 | 0 | move/undo card (dk_move.c) plus the lesson's goal counter |
| [`dt_input.c`](../src/libdeck_tutorial/dt_input.c) | 0x088100AC-0x08811BB8 | 16 | 0 | editor input, cursors, deck check, popup |
| [`dt_fmenu.c`](../src/libdeck_tutorial/dt_fmenu.c) | 0x08811BB8-0x088135A8 | 14 | 0 | filter menu, with the lesson's entry and item lock |
| [`dt_filter.c`](../src/libdeck_tutorial/dt_filter.c) | 0x088135A8-0x08814460 | 15 | 0 | filters, Horspool text search |
| [`dt_mode.c`](../src/libdeck_tutorial/dt_mode.c) | 0x08814460-0x08814D44 | 6 | 0 | panel layouts, tabs, background animation (no partner list) |
| [`dt_action.c`](../src/libdeck_tutorial/dt_action.c) | 0x08814D44-0x08816C34 | 25 | 0 | card action menu (no rename, no help pages) |
| [`dt_pane.c`](../src/libdeck_tutorial/dt_pane.c) | 0x08816C34-0x088175FC | 11 | 0 | panes, tab switch, undo history |
| [`dt_eres.c`](../src/libdeck_tutorial/dt_eres.c) | 0x088175FC-0x08817B78 | 8 | 0 | cursor update, deck/all_%c.ehp resources |
| [`dt_sort.c`](../src/libdeck_tutorial/dt_sort.c) | 0x08817B78-0x08818E94 | 14 | 0 | sort menu and keys |
| [`dt_word.c`](../src/libdeck_tutorial/dt_word.c) | 0x08818E94-0x0881A20C | 11 | 0 | word search (the lesson sets the word with `dt_word_set`) |
| [`dt_lesson.c`](../src/libdeck_tutorial/dt_lesson.c) | 0x0881A20C-0x0881C0E8 | 37 | 0 | lesson cards, start of the editor, script interpreter (24 opcodes), message/exit windows |
| [`dt_text.c`](../src/libdeck_tutorial/dt_text.c) | 0x0881C0E8-0x0881D318 | 22 | 0 | copy of tut_text.c |

## libfield (44 files, 652 functions matching, 0 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`f_main.c`](../src/libfield/f_main.c) | 0x08804000-0x088044D8 | 10 | 0 | module entry, scene 5 thread (room chosen by menu, field command sequence), exit, init, room → bg |
| [`f_bustup.c`](../src/libfield/f_bustup.c) | 0x088044D8-0x08805220 | 23 | 0 | bust-up portraits (up to 3, body and mouth EHF): fades, blinking, speech, load/open/anim/close/unload commands |
| [`f_chr.c`](../src/libfield/f_chr.c) | 0x08805220-0x08805DF4 | 16 | 0 | map SD characters: setup by type, animation counters, draw registration, eight directions, collision (asm) |
| [`f_chrdraw.c`](../src/libfield/f_chrdraw.c) | 0x08805DF4-0x08806FC4 | 12 | 0 | drawing of SD characters (model, sprite sheet, flat sprite in asm), orthographic projection, draw type per chara |
| [`f_bg.c`](../src/libfield/f_bg.c) | 0x08806FC4-0x08807844 | 13 | 0 | room: models, doors, marked cells, player area with crossfade, cell map |
| [`f_map.c`](../src/libfield/f_map.c) | 0x08807844-0x08808214 | 8 | 0 | cell map: position/cell, marked cells, doors, special hall (walkable and height in asm) |
| [`f_bgdraw.c`](../src/libfield/f_bgdraw.c) | 0x08808214-0x08809C40 | 20 | 0 | room loading and drawing: models per area, stencil shadows, objects, mesh mask, door hook, door sound |
| [`f_npc.c`](../src/libfield/f_npc.c) | 0x08809C40-0x0880AC74 | 23 | 0 | NPCs (32 with a path) and extras (80): reset, drawing, next, NPC in front, position, turn to face the player |
| [`f_player.c`](../src/libfield/f_player.c) | 0x0880AC74-0x0880BB98 | 19 | 0 | player: setup, drawing, input lock, effect, cell marking (update/entry/movement in asm) |
| [`f_res.c`](../src/libfield/f_res.c) | 0x0880BB98-0x0880C1C4 | 13 | 0 | loader: 7.5 MB heap, card reader, cache of the shared GIMs |
| [`f_pool.c`](../src/libfield/f_pool.c) | 0x0880C1C4-0x0880CA9C | 16 | 0 | file pools (SD, room, sprites, voices): unload, size, typed requests, cancellation, lookups |
| [`f_req.c`](../src/libfield/f_req.c) | 0x0880CA9C-0x0880D4F4 | 20 | 0 | request and callback queues, asynchronous reads, context, time of day, length, color lerp, sprites |
| [`f_tab.c`](../src/libfield/f_tab.c) | 0x0880D4F4-0x0880F228 | 5 | 0 | index tables (bust-up, room, group, voice) generated from the jump tables; chara → model in asm |
| [`f_item.c`](../src/libfield/f_item.c) | 0x0880F228-0x0880FBB4 | 21 | 0 | field sound effects and objects on cells (place, shadow, pick up, draw) |
| [`f_sys.c`](../src/libfield/f_sys.c) | 0x0880FBB4-0x08810814 | 27 | 0 | field system (update, drawing, init/free/term of the subsystems) and script commands through the command table |
| [`f_scene.c`](../src/libfield/f_scene.c) | 0x08810814-0x08811BE0 | 24 | 0 | scene commands: story, player position, camera target, saving positions, doors, waits, scene GIM |
| [`f_hud.c`](../src/libfield/f_hud.c) | 0x08811BE0-0x08812FBC | 24 | 0 | HUD: room name window, cell event icon, blinking, sliding, menu texts |
| [`f_hud2.c`](../src/libfield/f_hud2.c) | 0x08812FBC-0x08813308 | 6 | 0 | room name and sliding clock, dispatch of the clock drawing |
| [`f_hud3.c`](../src/libfield/f_hud3.c) | 0x08813308-0x08814D94 | 22 | 0 | sliding HUD parts (day, date, flying icon, panel, message box); drawings in asm |
| [`f_digits.c`](../src/libfield/f_digits.c) | 0x08814D94-0x08815FD8 | 7 | 0 | sprite digits, day-part icons, clock hands |
| [`f_msg.c`](../src/libfield/f_msg.c) | 0x08815FD8-0x08817218 | 27 | 0 | message window (field_msg; the libtitle tmsg is a reduced copy): frame that slides in and out, up to three lines at the option speed, pages, "next" cursor, advance and skip by the player |
| [`f_talk.c`](../src/libfield/f_talk.c) | 0x08817218-0x08817AA4 | 14 | 0 | speech and choice commands (field_talk): a slot's speech in the message window (closing at the end), centered numbered choice list, R hides the window |
| [`f_money.c`](../src/libfield/f_money.c) | 0x08817AA4-0x08818724 | 18 | 0 | HUD money counter (field_money): icon and value sliding in, amount gained or spent that appears and flies to the counter, value roll with random low digits, digit sprites |
| [`f_cam.c`](../src/libfield/f_cam.c) | 0x08818724-0x08818FFC | 18 | 0 | field camera, light and GE state (field_cam): camera following the player, time-of-day light, shake command, full-screen quad |
| [`f_bmap.c`](../src/libfield/f_bmap.c) | 0x08818FFC-0x0881BA90 | 31 | 0 | campus map (field_bm): island with 14 places, cursor by d-pad or analog (nearest place in a 45/60/75 degree cone), marks for people to find, academy room list, saving on the map, fades; setup, command opening, input, marks, icon and cursor in asm |
| [`f_partner.c`](../src/libfield/f_partner.c) | 0x0881BA90-0x0881C240 | 11 | 0 | partner walking behind the player (field_partner): follows the previous frame's position (double speed when running), avoids nearby NPCs, marks the cells, starts on the first walkable cell around the player; update and placement in asm |
| [`f_shadow.c`](../src/libfield/f_shadow.c) | 0x0881C240-0x0881CE68 | 15 | 0 | field draw list (field_draw) sorted by depth, stencil shadows (12-sided cylinder lit by field_shadow) and room cell attributes (fld_map_attr/fld_cell_mark) |
| [`f_bag.c`](../src/libfield/f_bag.c) | 0x0881CE68-0x0881EDC8 | 28 | 0 | bag window (field_bag): item and card tabs switched with L/R, input help under the cursor in the message window, choose/discard card menu |
| [`f_cal.c`](../src/libfield/f_cal.c) | 0x0881EDC8-0x0881FFEC | 11 | 0 | PDA (field_pda, in the heap): opening, page slide, states, frame, lines, title, note box and tabs |
| [`f_pdapage.c`](../src/libfield/f_pdapage.c) | 0x0881FFEC-0x08822898 | 13 | 0 | PDA pages: player status (days, duels W/L/D, record, cards), options, page titles, month calendar, e-mail list and open e-mail; 9-slice frame, cursor, gauge and right-aligned number; EU: labels fitted to fixed widths |
| [`f_pdaparts.c`](../src/libfield/f_pdaparts.c) | 0x08822898-0x08824028 | 10 | 0 | PDA page parts: calendar cell and mark, date text (ja/en), arrow and scroll bar, e-mail item and header, progress bar, selected-text mask, page bar entry |
| [`f_pdamenu.c`](../src/libfield/f_pdamenu.c) | 0x08824028-0x08825F7C | 22 | 0 | PDA page logic: options (cfg/volumes), choice between two options, event log and reader with scrolling and voice, calendar, pdapack files (cover, event_name, option_msg_%c) and 3D cover |
| [`f_get.c`](../src/libfield/f_get.c) | 0x08825F7C-0x08826BB0 | 15 | 0 | "you obtained" message: item with icon, or a card spinning in 3D (face rendered to VRAM by the model hook) that opens the card viewer |
| [`f_fx.c`](../src/libfield/f_fx.c) | 0x08826BB0-0x088274B4 | 10 | 0 | emotion balloons over characters (pool of 32), animated icon or the caller's sprite, facing the camera |
| [`f_date.c`](../src/libfield/f_date.c) | 0x088274B4-0x08827C44 | 10 | 0 | strip with the date of the new day (JP: month/day (weekday); US: 3rd month (weekday)) with outline, optional second line and fade; EU: one builder per language (JP, EN, DE, FR, IT, ES) |
| [`f_clock.c`](../src/libfield/f_clock.c) | 0x08827C44-0x08827FE4 | 4 | 0 | start of the time menu (field_hour_menu): opening, update, drawing, result |
| [`f_hour.c`](../src/libfield/f_hour.c) | 0x08827FE4-0x088290BC | 17 | 0 | menu for the time to wait until: title window, list with help text, and time picker in quarter hours up to 23:45 |
| [`f_egg.c`](../src/libfield/f_egg.c) | 0x088290BC-0x08829F5C | 14 | 0 | golden egg draw: items spinning over the player until a button is pressed; the golden egg shows the goldegg_pan model and the Effect_04 effect |
| [`f_pict.c`](../src/libfield/f_pict.c) | 0x08829F5C-0x0882A3A8 | 9 | 0 | full-screen image for scene commands, with a 15-frame fade; id -2 fades to black |
| [`f_choice.c`](../src/libfield/f_choice.c) | 0x0882A3A8-0x0882A918 | 8 | 0 | five-choice menu (texts 0x2B..0x2F); returns 1..5, or 0 if cancelled |
| [`f_amb.c`](../src/libfield/f_amb.c) | 0x0882A918-0x0882ABD4 | 3 | 0 | ambient sound per room, plus the volume of room source 0x1D by the player's distance |
| [`f_face.c`](../src/libfield/f_face.c) | 0x0882ABD4-0x0882B238 | 7 | 0 | animated tutorial faces (EHF body/mouth from tutorial/face/bu_xxx.ehp) with blinking and talking mouth |
| [`f_mark.c`](../src/libfield/f_mark.c) | 0x0882B238-0x0882B7C8 | 3 | 0 | stencil marker: prism over the target point and a pulsing color on the screen where the stencil is marked |
| [`f_dlg.c`](../src/libfield/f_dlg.c) | 0x0882B7C8-0x0882BE80 | 5 | 0 | yes/no dialog (fld_dlg_*), face button choice and the button-panel drawing |

## libstory (27 files, 675 functions matching, 1 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`s_main.c`](../src/libstory/s_main.c) | 0x08804000-0x08804270 | 7 | 0 | module entry, scene thread (init of all subsystems, story loop, term and exit) |
| [`s_chr.c`](../src/libstory/s_chr.c) | 0x08804270-0x088062FC | 104 | 1 | story characters (150): script tables Scr<i>_G/Step/Deck/DH/DN/Sche/ES/EI/EL, saved state (level, affinity, flags, position, look, deck), conditions and the daily update that picks look, place and deck |
| [`s_player.c`](../src/libstory/s_player.c) | 0x088062FC-0x08806A18 | 51 | 0 | player state in the story: current/previous room and position, event ids, points (0..999), count of the 20 items and 50 cards, bits of cards already obtained |
| [`s_vm.c`](../src/libstory/s_vm.c) | 0x08806A18-0x088075F4 | 12 | 0 | story script interpreter: story_vm state (script, pc, status, choice texts), start of the pending script, dispatch loop of the 165 opcodes 0xC351-0xC3F5 |
| [`s_vmcond.c`](../src/libstory/s_vmcond.c) | 0x088075F4-0x08808E68 | 44 | 0 | instructions 0xC351-0xC37E: speech, choice window (field command 0x14), random branch and conditional blocks that skip to the marker op+0x23 |
| [`s_vmops.c`](../src/libstory/s_vmops.c) | 0x08808E68-0x0880B3E4 | 89 | 0 | instructions 0xC3A0-0xC3F5 (inventory, money, points, flags, field commands, duel assembly, sound, characters on the map, partner) and interpreter helpers |
| [`s_cal.c`](../src/libstory/s_cal.c) | 0x0880B3E4-0x0880C728 | 56 | 0 | story calendar (month 1..8 = May..December, day, 73 periods of 15 min from 5:45; weekday, days remaining), story flags and flag2, chapter by date and text/branch tables |
| [`s_res.c`](../src/libstory/s_res.c) | 0x0880C728-0x0880C9E4 | 7 | 0 | scene heaps, reading a whole EHP waiting frame by frame, and extraction of a gzip member from an EHP |
| [`s_story.c`](../src/libstory/s_story.c) | 0x0880C9E4-0x0880DE58 | 12 | 0 | story mode: start (save areas handed to the subsystems, new game or return from a sub-scene), per-frame dispatch of ~0x35 states, exit, date and time advance, field commands 0/3/10 |
| [`s_fldset.c`](../src/libstory/s_fldset.c) | 0x0880DE58-0x0880EC38 | 11 | 0 | field setup by the story (room characters with routes and the crowd of event days, partner, events, items, night flag, room links, fade) |
| [`s_mode.c`](../src/libstory/s_mode.c) | 0x0880EC38-0x0880FBE4 | 10 | 0 | story mode states around the field (open the field, room map, free walk and result dispatch, script menu results, ending check) |
| [`s_modtab.c`](../src/libstory/s_modtab.c) | 0x0880FBE4-0x08810520 | 27 | 0 | table of the 12 PRX the story loads (libfield, libshop and sub-screens), module switch and init/update/term callbacks of each |
| [`s_ending.c`](../src/libstory/s_ending.c) | 0x08810520-0x08810AE4 | 13 | 0 | item gain, destination of the free-walk ending, crowd names, credits movie (HeapMovie pool, duel modules unloaded) and completion save |
| [`s_sv.c`](../src/libstory/s_sv.c) | 0x08810AE4-0x08810D24 | 23 | 0 | story variables in the save (chapter 0..199, alternative position, crowd type) and ES/EI/EL script tables with lookup by id |
| [`s_idmap.c`](../src/libstory/s_idmap.c) | 0x08810D24-0x08812728 | 16 | 0 | id remappings from the scripts to BOOT table indices (characters, records, items, deck slots) and room↔field bg, in dense switches |
| [`s_msg.c`](../src/libstory/s_msg.c) | 0x08812728-0x088132FC | 12 | 0 | story text packs (script/st0N_t01_brain.ehp and the language pack; residual route e3/), tables handed to each subsystem and per-character/event messages on demand |
| [`s_mail.c`](../src/libstory/s_mail.c) | 0x088132FC-0x088138AC | 13 | 0 | PDA e-mails (100 records with bitfields in the save, MailESM table, MailEL/MailEI texts, receipt via fld_cmd 0x12, list and attachments) |
| [`s_evlist.c`](../src/libstory/s_evlist.c) | 0x088138AC-0x08813C84 | 9 | 0 | story map events: table filtered by date, level and flags, plus the 128 bits of events already seen |
| [`s_talk.c`](../src/libstory/s_talk.c) | 0x08813C84-0x088156A4 | 23 | 0 | dialogues: message window and speakers' bust-ups through the libfield commands 0xE/0xF/0x10/0x13/0x14; expansion of text tags ($Mnnnn, 《Cnnn?v》, 《PLAYER》) |
| [`s_pickup.c`](../src/libstory/s_pickup.c) | 0x088156A4-0x08815B54 | 10 | 0 | items on the map (table filtered by place, date, level and flags; bits of items already picked up by route) |
| [`s_duel.c`](../src/libstory/s_duel.c) | 0x08815B54-0x088165F8 | 31 | 0 | assembly of the duel requested by the script (GameState: rule, opponents, partner, decks, outfits), lesson duels and lesson parameters |
| [`s_free.c`](../src/libstory/s_free.c) | 0x088165F8-0x08816890 | 18 | 0 | free-duel calendar (dates → table entry, today's entry) and three state words |
| [`s_ev.c`](../src/libstory/s_ev.c) | 0x08816890-0x088171F4 | 31 | 0 | normal/alternative character getters, start of the event script by type, story mode, requests to the field (lesson, exit, night), field fade |
| [`s_morning.c`](../src/libstory/s_morning.c) | 0x088171F4-0x08817500 | 18 | 0 | morning plan (dates → ESM script), morning text packs, bridges to the calendar |
| [`s_mod.c`](../src/libstory/s_mod.c) | 0x08817500-0x088177C4 | 8 | 0 | sub-screen modules (12 slots, loading via EhFile_NbReadModule + sceKernelStartModule, unloading, per-frame hook) |
| [`s_bu.c`](../src/libstory/s_bu.c) | 0x088177C4-0x08817930 | 4 | 0 | portraits (bust-up) requested from the field (loading by command 12, unloading by 13) |
| [`s_snd.c`](../src/libstory/s_snd.c) | 0x08817930-0x08817E64 | 16 | 0 | music and sounds (room BGM by day/night/duel, play/stop/wait, point-change variation effect) |

## libduel_draw (125 files, 1606 functions matching, 3 in asm)

| File | Range | Matching | Asm | Content |
|---|---|---|---|---|
| [`dd_res.c`](../src/libduel_draw/dd_res.c) | 0x08804000-0x08804788 | 11 | 0 | resource tables: EHP packs by region/language, models, textures, EHF, string tables |
| [`dd_cache.c`](../src/libduel_draw/dd_cache.c) | 0x08804788-0x08805BF4 | 26 | 0 | card image cache (CIP m/h), duel backgrounds duel/bg/fmagicNNNN.ehp, cut-ins with faces/voices, binary search |
| [`dd_api.c`](../src/libduel_draw/dd_api.c) | 0x08805BF4-0x08806434 | 26 | 0 | _start and the libduel_mgr API (25 dd_api_* exports) |
| [`dd_scene.c`](../src/libduel_draw/dd_scene.c) | 0x08806434-0x08807064 | 31 | 0 | scene flags, standalone test scene (loads libduel_eng.prx), per-layer drawing, view state, game-state queries |
| [`dd_view.c`](../src/libduel_draw/dd_view.c) | 0x08807064-0x0880720C | 5 | 0 | view init/free/draw/update |
| [`dd_field.c`](../src/libduel_draw/dd_field.c) | 0x0880720C-0x08807CD4 | 14 | 0 | 3D background with two slots and switching by field spell |
| [`dd_fieldcam.c`](../src/libduel_draw/dd_fieldcam.c) | 0x08807CD4-0x08808D10 | 8 | 0 | field camera, fog and lights (tracks or default), field spell effects |
| [`dd_info.c`](../src/libduel_draw/dd_info.c) | 0x08808D10-0x08809B1C | 15 | 1 | card information panel (one or two, sliding, values on the field) |
| [`dd_cobj.c`](../src/libduel_draw/dd_cobj.c) | 0x08809B1C-0x0880A8E0 | 11 | 0 | 3D card objects: lists, decks, movement between positions |
| [`dd_slot.c`](../src/libduel_draw/dd_slot.c) | 0x0880A8E0-0x0880C48C | 7 | 0 | position/rotation of each zone, searches in the lists, rebuild from the engine |
| [`dd_cobj2.c`](../src/libduel_draw/dd_cobj2.c) | 0x0880C48C-0x0880D31C | 26 | 0 | object states/links, stack height, counters, highlight stack |
| [`dd_hand.c`](../src/libduel_draw/dd_hand.c) | 0x0880D31C-0x0880E45C | 3 | 0 | pool init and layout of the two hands |
| [`dd_board.c`](../src/libduel_draw/dd_board.c) | 0x0880E45C-0x0880FCFC | 14 | 0 | field drawing, piles with counts, cards with texture |
| [`dd_cmove.c`](../src/libduel_draw/dd_cmove.c) | 0x0880FCFC-0x08810758 | 10 | 0 | lists, allocator, movement with arc and sound, list per zone, duration by speed option |
| [`dd_counter.c`](../src/libduel_draw/dd_counter.c) | 0x08810758-0x08811718 | 7 | 0 | animated ATK/DEF, selection marker |
| [`dd_lp.c`](../src/libduel_draw/dd_lp.c) | 0x08811718-0x0881299C | 17 | 0 | LP and phase panel (count, turn, deck cards, series, phase animation) |
| [`dd_face.c`](../src/libduel_draw/dd_face.c) | 0x0881299C-0x0881351C | 6 | 0 | duelist portraits, pad button, sprite table |
| [`dd_chr.c`](../src/libduel_draw/dd_chr.c) | 0x0881351C-0x088143A4 | 24 | 1 | duel characters: cut-in pack model, gzip TGMT animations, voice, bones, part mask |
| [`dd_disc_hook.c`](../src/libduel_draw/dd_disc_hook.c) | 0x088143A4-0x08814DFC | 19 | 0 | hooks of the disc and field models (card texture in VRAM, duel_disc_02 material, per-bone callback, bone and pose tables) |
| [`dd_field_cursor.c`](../src/libduel_draw/dd_field_cursor.c) | 0x08814DFC-0x08815678 | 7 | 0 | field cursor: packed player/zone/index position, 7x7 grid, movement by d-pad, save/restore |
| [`dd_cursor_model.c`](../src/libduel_draw/dd_cursor_model.c) | 0x08815678-0x08816FD0 | 18 | 0 | 3D cursor: pose following the card, field_cursor00/01/02 model, arrow and action icons, first target and cycling between targets |
| [`dd_cutin.c`](../src/libduel_draw/dd_cutin.c) | 0x08816FD0-0x088175E4 | 7 | 0 | full-screen EHF cut-in player (one-request queue, caption, loop, speed from the option) |
| [`dd_event.c`](../src/libduel_draw/dd_event.c) | 0x088175E4-0x0881794C | 5 | 0 | dispatch of the duel events (sorted table of 72 commands and the argument format) |
| [`dd_event_cmd.c`](../src/libduel_draw/dd_event_cmd.c) | 0x0881794C-0x08819A70 | 65 | 0 | handlers of events 1..73 (banners, attack, flip, movements, messages, choices) |
| [`dd_voice.c`](../src/libduel_draw/dd_voice.c) | 0x08819A70-0x08819C04 | 7 | 0 | exports of the commentary and of the sounds by duel state |
| [`dd_card_select.c`](../src/libduel_draw/dd_card_select.c) | 0x08819C04-0x0881CA2C | 43 | 0 | card list window for prompts (choose N, sort, filter, options) |
| [`dd_scene_mode.c`](../src/libduel_draw/dd_scene_mode.c) | 0x0881CA2C-0x0881DF94 | 56 | 0 | stack of scene input modes (field, list, window, numbers, card sheet), heaps, texts, replay pad, animation camera |
| [`dd_task_list.c`](../src/libduel_draw/dd_task_list.c) | 0x0881DF94-0x0881EBA0 | 19 | 0 | presentation task list, name strip for the summoned/set card, large card |
| [`dd_card_fx.c`](../src/libduel_draw/dd_card_fx.c) | 0x0881EBA0-0x0881F0A8 | 9 | 0 | card/text popups that wait for the camera and commentary, card glow |
| [`dd_card_fx2.c`](../src/libduel_draw/dd_card_fx2.c) | 0x0881F0A8-0x08820138 | 28 | 0 | summon beams, target marks, damage and ATK/DEF counters, destruction, cursor lock |
| [`dd_field_events.c`](../src/libduel_draw/dd_field_events.c) | 0x08820138-0x08820F88 | 28 | 0 | field effects driven by events (LP, shuffle, wait tasks, angles) |
| [`dd_action_menu.c`](../src/libduel_draw/dd_action_menu.c) | 0x08820F88-0x08822B0C | 32 | 0 | action window over the position, message windows 0-2 and their hooks |
| [`dd_field_marks.c`](../src/libduel_draw/dd_field_marks.c) | 0x08822B0C-0x0882308C | 5 | 0 | markers over the field positions |
| [`dd_chain_menu.c`](../src/libduel_draw/dd_chain_menu.c) | 0x0882308C-0x08823674 | 9 | 0 | window of the actions of the card under the cursor |
| [`dd_prompt_win.c`](../src/libduel_draw/dd_prompt_win.c) | 0x08823674-0x08825088 | 27 | 0 | prompt windows for messages 3-10 |
| [`dd_msg_win.c`](../src/libduel_draw/dd_msg_win.c) | 0x08825088-0x08825DDC | 32 | 0 | shared message window, formatted texts, buffers |
| [`dd_wait_dots.c`](../src/libduel_draw/dd_wait_dots.c) | 0x08825DDC-0x088260A4 | 3 | 0 | waiting dots of a duel window |
| [`dd_task.c`](../src/libduel_draw/dd_task.c) | 0x088260A4-0x088264DC | 12 | 0 | table of 254 effect tasks (create, kill, free, flags) |
| [`dd_rstate.c`](../src/libduel_draw/dd_rstate.c) | 0x088264DC-0x08826A64 | 7 | 0 | default GE state of the layers and texture, depth and blend on/off |
| [`dd_tex.c`](../src/libduel_draw/dd_tex.c) | 0x08826A64-0x08826E30 | 5 | 0 | pack GIM by index, frame buffer as texture, card rendered in VRAM |
| [`dd_cam.c`](../src/libduel_draw/dd_cam.c) | 0x08826E30-0x088279A4 | 27 | 0 | camera, viewport, billboard, MVP, save/restore of matrix stacks |
| [`dd_ease.c`](../src/libduel_draw/dd_ease.c) | 0x088279A4-0x08827F68 | 17 | 0 | easing curves, random direction, limited step, model helpers |
| [`dd_sfx.c`](../src/libduel_draw/dd_sfx.c) | 0x08827F68-0x088282E4 | 8 | 0 | SE/BGM triggered in a frame with a flag bit, random SE, speed tables |
| [`dd_mon_anim.c`](../src/libduel_draw/dd_mon_anim.c) | 0x088282E4-0x08828DD0 | 11 | 0 | monster model callbacks (animation by voice, bones, speech, LP/ATK panels) |
| [`dd_wline.c`](../src/libduel_draw/dd_wline.c) | 0x08828DD0-0x088299C8 | 14 | 0 | window01.gim frame along a polyline, 8 styles |
| [`dd_pick.c`](../src/libduel_draw/dd_pick.c) | 0x088299C8-0x0882A94C | 15 | 0 | grid selector (min..max marked) with OK window |
| [`dd_dice.c`](../src/libduel_draw/dd_dice.c) | 0x0882A94C-0x0882BF00 | 11 | 0 | coin/die rendered into a VRAM texture, die-face window |
| [`dd_menu_hooks.c`](../src/libduel_draw/dd_menu_hooks.c) | 0x0882BF00-0x0882BF84 | 4 | 0 | hooks of the menu layer |
| [`dd_card_quad.c`](../src/libduel_draw/dd_card_quad.c) | 0x0882BF84-0x0882C214 | 3 | 0 | card lying flat as a textured quad |
| [`dd_fx_rays.c`](../src/libduel_draw/dd_fx_rays.c) | 0x0882C214-0x0882C7A0 | 3 | 0 | card with 24 spinning rays |
| [`dd_fx_summon.c`](../src/libduel_draw/dd_fx_summon.c) | 0x0882C7A0-0x0882D994 | 5 | 0 | summon: pillars, sparks, ring, notes |
| [`dd_fx_shatter.c`](../src/libduel_draw/dd_fx_shatter.c) | 0x0882D994-0x0882ED38 | 2 | 1 | card shattering into 48 triangles |
| [`dd_fx_spiral.c`](../src/libduel_draw/dd_fx_spiral.c) | 0x0882ED38-0x0882F728 | 3 | 0 | card fading away, spiral sparks, light cylinder |
| [`dd_fx_twist.c`](../src/libduel_draw/dd_fx_twist.c) | 0x0882F728-0x08830468 | 3 | 0 | card mesh twisted into a vortex |
| [`dd_fx_card2d.c`](../src/libduel_draw/dd_fx_card2d.c) | 0x08830468-0x08830AAC | 4 | 0 | aura and noise over a card on screen |
| [`dd_fx_orb.c`](../src/libduel_draw/dd_fx_orb.c) | 0x08830AAC-0x08831290 | 2 | 0 | arc orb with a trail |
| [`dd_fx_flipup.c`](../src/libduel_draw/dd_fx_flipup.c) | 0x08831290-0x08831788 | 3 | 0 | card on screen rising until it faces forward |
| [`dd_fx_ringglow.c`](../src/libduel_draw/dd_fx_ringglow.c) | 0x08831788-0x08831C58 | 3 | 0 | glow with rings behind a card on screen |
| [`dd_fx_mark.c`](../src/libduel_draw/dd_fx_mark.c) | 0x08831C58-0x08832138 | 3 | 0 | pulsing icon on the field |
| [`dd_fx_spin.c`](../src/libduel_draw/dd_fx_spin.c) | 0x08832138-0x0883264C | 3 | 0 | pulsing disc spinning on the field |
| [`dd_roll.c`](../src/libduel_draw/dd_roll.c) | 0x0883264C-0x08832B54 | 2 | 0 | rolling digits / rolling number |
| [`dd_fx_counter.c`](../src/libduel_draw/dd_fx_counter.c) | 0x08832B54-0x08833340 | 3 | 0 | counter balloon with pointer |
| [`dd_fx_tally.c`](../src/libduel_draw/dd_fx_tally.c) | 0x08833340-0x088338C8 | 3 | 0 | falling counter icon |
| [`dd_fx_lpicon.c`](../src/libduel_draw/dd_fx_lpicon.c) | 0x088338C8-0x08834418 | 4 | 0 | pulsing/blinking counter icons |
| [`dd_fx_lpjump.c`](../src/libduel_draw/dd_fx_lpjump.c) | 0x08834418-0x08834AA0 | 4 | 0 | damage/gain number with jumping digits |
| [`dd_fx_toss.c`](../src/libduel_draw/dd_fx_toss.c) | 0x08834AA0-0x08835364 | 6 | 0 | coin and die toss animations |
| [`dd_fx_coinfly.c`](../src/libduel_draw/dd_fx_coinfly.c) | 0x08835364-0x088357B0 | 2 | 0 | coin flying, spinning and shrinking |
| [`dd_fx_fusion.c`](../src/libduel_draw/dd_fx_fusion.c) | 0x088357B0-0x08837098 | 2 | 0 | fusion vortex (polar mesh over VRAM) |
| [`dd_fx_orbs.c`](../src/libduel_draw/dd_fx_orbs.c) | 0x08837098-0x08838068 | 3 | 0 | spirit orbs: up to 5 flames in a row with halo and sparks |
| [`dd_fx_ring.c`](../src/libduel_draw/dd_fx_ring.c) | 0x08838068-0x08838CDC | 3 | 0 | 3D ring of 20 flames with sparks, sound and final flash |
| [`dd_fx_slot.c`](../src/libduel_draw/dd_fx_slot.c) | 0x08838CDC-0x088395D4 | 11 | 0 | table of 4 effect slots, dispatcher of effects 13-376 (dd_fx_start) and slots +0xB0/+0xB4 |
| [`dd_fx_trail.c`](../src/libduel_draw/dd_fx_trail.c) | 0x088395D4-0x0883AB6C | 4 | 0 | trail of effects 13-23: spline ribbons, glow, sparks and a ring that refracts the screen |
| [`dd_fx_tunnel.c`](../src/libduel_draw/dd_fx_tunnel.c) | 0x0883AB6C-0x0883B62C | 4 | 0 | tunnel of effects 27-31/38-41/54: disc of rolling rings and rays |
| [`dd_fx32.c`](../src/libduel_draw/dd_fx32.c) | 0x0883B62C-0x08842824 | 24 | 0 | effects 32-37/52-53: 9 styles, field stencil mask, helpers |
| [`dd_fx_ripple.c`](../src/libduel_draw/dd_fx_ripple.c) | 0x08842824-0x08843248 | 3 | 0 | effects 51/55-62: ring that refracts the screen and a glowing diamond on a model node |
| [`dd_fx_halo.c`](../src/libduel_draw/dd_fx_halo.c) | 0x08843248-0x08844024 | 3 | 0 | effects 42-50/63-64/71-77/82: 16-petal ring under a node and sparks |
| [`dd_fx_burst.c`](../src/libduel_draw/dd_fx_burst.c) | 0x08844024-0x08846348 | 7 | 0 | effects 78-81: light explosion (glow, petals, ring, particles) |
| [`dd_fx_pyre.c`](../src/libduel_draw/dd_fx_pyre.c) | 0x08846348-0x0884774C | 4 | 0 | effects 83-90/118-128: petals, sparks and flames |
| [`dd_fx_nsea.c`](../src/libduel_draw/dd_fx_nsea.c) | 0x0884774C-0x08847D0C | 3 | 0 | nsea effect, glowing frame on bone 39 (effects 24-26, 100, 101, 113, 114) |
| [`dd_fx_lines.c`](../src/libduel_draw/dd_fx_lines.c) | 0x08847D0C-0x08848B40 | 4 | 0 | speed lines in a 33x33 tunnel, sparks and lens flares (effects 102-106) |
| [`dd_fx_flare.c`](../src/libduel_draw/dd_fx_flare.c) | 0x08848B40-0x08849060 | 2 | 0 | yellow/blue lens flares on bone 38 with sounds (effects 247-281) |
| [`dd_fx_glow.c`](../src/libduel_draw/dd_fx_glow.c) | 0x08849060-0x0884A86C | 6 | 0 | sound-only effect of the strike (204-376) and orange glow projected onto the bones (effect 18) |
| [`dd_fx_eyes.c`](../src/libduel_draw/dd_fx_eyes.c) | 0x0884A86C-0x0884AE24 | 2 | 0 | white flash on screen and magenta flares in the eyes |
| [`dd_fx_aura.c`](../src/libduel_draw/dd_fx_aura.c) | 0x0884AE24-0x0884BA1C | 2 | 0 | halo on bone 38 and a magic circle of 24 blades |
| [`dd_fx_times.c`](../src/libduel_draw/dd_fx_times.c) | 0x0884BA1C-0x0884BDB0 | 2 | 0 | start/strike/duration tables by effect id |
| [`dd_fx_cardse.c`](../src/libduel_draw/dd_fx_cardse.c) | 0x0884BDB0-0x0884D488 | 3 | 0 | table of effect sounds and the aura task |
| [`dd_fx_fade.c`](../src/libduel_draw/dd_fx_fade.c) | 0x0884D488-0x0884D65C | 2 | 0 | character fade-in (layer 11 callback) |
| [`dd_chara.c`](../src/libduel_draw/dd_chara.c) | 0x0884D65C-0x0884DF2C | 27 | 0 | 4 character slots, per-character setup callback, _kao-ptrs.txt |
| [`dd_ryusen.c`](../src/libduel_draw/dd_ryusen.c) | 0x0884DF2C-0x0884E0F4 | 4 | 0 | ryusen01.ehf lines behind the character |
| [`dd_arrow.c`](../src/libduel_draw/dd_arrow.c) | 0x0884E0F4-0x0884F3D0 | 22 | 0 | cursor marker over the zone and attack arrow (Hermite curve, billboard) |
| [`dd_fx_swirl.c`](../src/libduel_draw/dd_fx_swirl.c) | 0x0884F3D0-0x0884FD60 | 5 | 0 | screen transitions (31x21 swirl or fade to black) |
| [`dd_fx_note.c`](../src/libduel_draw/dd_fx_note.c) | 0x0884FD60-0x0885036C | 2 | 0 | musical notes next to bone 4 |
| [`dd_fx_splash.c`](../src/libduel_draw/dd_fx_splash.c) | 0x0885036C-0x088513A4 | 2 | 0 | water splashes in a loop of 420 frames |
| [`dd_fx_rock.c`](../src/libduel_draw/dd_fx_rock.c) | 0x088513A4-0x088522F0 | 3 | 0 | vortex with stones and spray rings |
| [`dd_fx_bolt.c`](../src/libduel_draw/dd_fx_bolt.c) | 0x088522F0-0x08853674 | 2 | 0 | lightning bolts with flashes and rings on the ground |
| [`dd_fx_beam.c`](../src/libduel_draw/dd_fx_beam.c) | 0x08853674-0x088546C4 | 2 | 0 | 12-layer light beam |
| [`dd_fx_bubble.c`](../src/libduel_draw/dd_fx_bubble.c) | 0x088546C4-0x08854C44 | 2 | 0 | sparks rising from the feet |
| [`dd_fx_petal.c`](../src/libduel_draw/dd_fx_petal.c) | 0x08854C44-0x0885538C | 2 | 0 | 128 falling petals |
| [`dd_chara06.c`](../src/libduel_draw/dd_chara06.c) | 0x0885538C-0x08855B10 | 19 | 0 | character 6 (2 variants) and movies movie/*_summon|attack.pmf (dd_movie_preload/show) |
| [`dd_lp_panel.c`](../src/libduel_draw/dd_lp_panel.c) | 0x08855B10-0x08857100 | 12 | 0 | LP panel (textures by region, count, display, 2D camera, 9-color edge glow) |
| [`dd_lp_digits.c`](../src/libduel_draw/dd_lp_digits.c) | 0x08857100-0x08858224 | 12 | 0 | LP count object: 3D drums / 2D digits, bars, digit rolling |
| [`dd_lp_show.c`](../src/libduel_draw/dd_lp_show.c) | 0x08858224-0x088587EC | 7 | 0 | object that shows the LP of both players |
| [`dd_caption_box.c`](../src/libduel_draw/dd_caption_box.c) | 0x088587EC-0x088589FC | 5 | 0 | caption box (table entry on a dark frame) |
| [`dd_debug_menu.c`](../src/libduel_draw/dd_debug_menu.c) | 0x088589FC-0x08859CC0 | 4 | 0 | debug test menu (unreachable in the game; large functions only in asm, no C) |
| [`dd_zone_cmd.c`](../src/libduel_draw/dd_zone_cmd.c) | 0x08859CC0-0x08859F18 | 8 | 0 | zone command to the engine, view matrices, confirmation |
| [`dd_chr_models.c`](../src/libduel_draw/dd_chr_models.c) | 0x08859F18-0x0885F76C | 210 | 0 | handlers of the models of 30 characters (slot→bone map, rest pose); bone lookup in asm for using a local static (.bss) |
| [`dd_field_browse.c`](../src/libduel_draw/dd_field_browse.c) | 0x0885F76C-0x0885F980 | 11 | 0 | field browsing mode |
| [`dd_chr_models2.c`](../src/libduel_draw/dd_chr_models2.c) | 0x0885F980-0x08861238 | 21 | 0 | generic model (switch by type/subtype of the charmap) and characters 38, 19 |
| [`dd_help_window.c`](../src/libduel_draw/dd_help_window.c) | 0x08861238-0x088621A0 | 25 | 0 | help window and scrolling list widget |
| [`dd_help_index.c`](../src/libduel_draw/dd_help_index.c) | 0x088621A0-0x08862A60 | 16 | 0 | help index |
| [`dd_ui_sprites.c`](../src/libduel_draw/dd_ui_sprites.c) | 0x08862A60-0x08862DCC | 4 | 0 | sprites and nine-patch frame |
| [`dd_help_text.c`](../src/libduel_draw/dd_help_text.c) | 0x08862DCC-0x088632F4 | 9 | 0 | help text page with figure and scrolling |
| [`dd_ui_panels.c`](../src/libduel_draw/dd_ui_panels.c) | 0x088632F4-0x08863998 | 10 | 0 | panels with pulse/blink and scroll bar |
| [`dd_help_scene.c`](../src/libduel_draw/dd_help_scene.c) | 0x08863998-0x088649D4 | 19 | 0 | duel/deck help screen (window01.gim, help/*.gim, button guide) |
| [`dd_list_input.c`](../src/libduel_draw/dd_list_input.c) | 0x088649D4-0x08864B80 | 6 | 0 | list widget input |
| [`dd_help_launch.c`](../src/libduel_draw/dd_help_launch.c) | 0x08864B80-0x08865060 | 9 | 0 | opening help from the duel |
| [`dd_chr_voice.c`](../src/libduel_draw/dd_chr_voice.c) | 0x08865060-0x08866074 | 11 | 0 | character speech by event |
| [`dd_card_declare.c`](../src/libduel_draw/dd_card_declare.c) | 0x08866074-0x088666D8 | 9 | 0 | list for declaring a card name |
| [`dd_duel_view.c`](../src/libduel_draw/dd_duel_view.c) | 0x088666D8-0x08866EC8 | 76 | 0 | screen side <-> player and libduel_eng wrappers |
| [`dd_card_popup.c`](../src/libduel_draw/dd_card_popup.c) | 0x08866EC8-0x088676D8 | 7 | 0 | field card action menu |
| [`dd_chr_models3.c`](../src/libduel_draw/dd_chr_models3.c) | 0x088676D8-0x08867EE0 | 21 | 0 | models of characters 15, 40 and 1000 |
| [`dd_chr_icon.c`](../src/libduel_draw/dd_chr_icon.c) | 0x08867EE0-0x088682AC | 1 | 0 | duelist portrait at scale |
| [`dd_duel_options.c`](../src/libduel_draw/dd_duel_options.c) | 0x088682AC-0x0886A3F4 | 20 | 0 | options window (cfg, volumes, option_msg_*.bin) |
| [`dd_pad_guide.c`](../src/libduel_draw/dd_pad_guide.c) | 0x0886A3F4-0x0886AE68 | 7 | 0 | guide for the field cursor's d-pad |
| [`dd_select_anim.c`](../src/libduel_draw/dd_select_anim.c) | 0x0886AE68-0x0886B25C | 8 | 0 | zone selection animation |
