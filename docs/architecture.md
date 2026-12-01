# Game architecture (phase 1)

> English translation of [original/architecture.md](original/architecture.md) (pt-BR). The Portuguese file is the reference; if they differ, it wins. Identifiers, addresses, and Evidence IDs are kept as is.

REA evidence cited in this document (Ghidra 12.1.3 session, profile `psp-elf32-exec-eabi32-allegrex-v2`): `ev_813a27b3…` (BOOT inventory: 1898 procedures, 1398 strings), `ev_1db9797e…` (xref of the directory table `0x088ee1d4` → string `gmodule/`), `ev_a7572215…` (names of the 274 imports applied by NID), `ev_967ae9bc…` (`0x0883d0f8` = `lui v0,0x890`, referenced only by the export table at `0x08871984`). The other observations come from the headless export of the same Ghidra (`tools/ghidra/ExportDecomp.java`) and can be checked at the address cited in `build/decomp/<module>/`.

Source of the observations: `build/us/elf/BOOT.elf` (SHA-256 `fd01f7ac…82f03`), analyzed with Ghidra 12.1.3 + ghidra-allegrex via REA (inventory: Evidence `ev_813a27b3…`) and via headless export (`tools/ghidra/ExportDecomp.java`, output in `build/decomp/BOOT/`). Addresses are from the ELF relocated at base `0x08804000`. Legend: **[obs]** observed in the binary, **[inf]** inferred, **[?]** unknown.

## 1. Overview

```
BOOT.BIN (module "modehsys", exports the libehsys library with 1245 functions)
  │  runtime: threads, VFS by LBN, module loader, static libgu, sound, video, fonts
  │
  ├─ ehscript thread ──► loads 1 "scene" gmodule at a time (libtitle, libfield, libshop, ...)
  │                       calls the scene's main function; when it returns, unloads and loads the next one
  │
  └─ modmgr ──────────► auxiliary modules loaded on demand by id:
                         1 libfont, 2 videocodec, 3 audiocodec, 4 mpegbase, 5 mpeg, 6 libatrac3plus (Sony)
                         8 libduel_eng, 9 libduel_draw, 10 libdeck_swap, 11 libtutorial (game)

gmodules: import the whole libehsys (1245 NIDs); libduel_draw also imports libduel_eng (143 functions)
```

**Consequence for the port [inf]:** `libehsys` is the API between the engine and the game. Reimplementing BOOT in portable C and keeping the signatures of these 1245 functions is what lets the 22 gmodules, once decompiled, run on PC without changes to their logic.

## 2. Initialization [obs]

| Address | Name | What it does |
|---|---|---|
| `0x08804000` | `_start` | `sceKernelSetCompiledSdkVersion(0x02080010)`, creates thread `_main` (`0x088040d4`, priority/stack taken from `DAT_088eb9d4..dc`) and starts it with argc/argv. |
| `0x088040d4` | `_main` | Splits argv, gets module info, calls `main` and then `exit`. It is the Metrowerks crt0. |
| `0x0883dde4` | `main` | Sequence below. |

Sequence of `main`:
1. `malloc(0x10)`/`free` (heap warm-up), `FUN_0886a0b4` [?].
2. `sceUmdActivate(1, "disc0:")`, `sceUmdWaitDriveStat(0x20)`.
3. `EhFileUMD_CreatePathTable(0x10000)` (`0x0882f774`): opens raw `umd1:`, reads the ISO9660 directory and builds a name→(LBN, size) table sorted by `qsort`. See §3.
4. `EhSys_Init(&cfg)` (`0x0883d33c`) with `cfg = 0x088ee288` = `{dirTable=0x088ee1cc, 1, 0, heap=0x08906a80, heapSize=0x15c000, 0, fps=30}`: `EhGe_Init(heap, 30|60)`, `EhFile_Init`, `EhModule_Init(1,0)`, memory pool, `FUN_08839a8c`, `FUN_08835f48` (VRAM).
5. `FUN_0882923c` [?], `YgFont_Init(0)` (`0x08845ac0`: loads `libfont.prx` via modmgr and opens the system font), `FUN_08845df0(4)`, `FUN_08839f50(1)`, `FUN_088363cc(0x8905780,4,4,0x40,4)` [? texture pool], `EhModule_RegistUserPrx(0x088ee238)` (registers the 4 gmodules with ids 8..11), `YgSys_SndInit`, `YgSys_InitApplication` (`loading.ehf`), `FUN_0883e3d4(1)`.
6. `EhScript_Init("libtitle", 2, 0)`: initial scene. Directory index 2 = `disc0:/PSP_GAME/USRDIR/gmodule/`.
7. Registers `EXIT_CALLBACK` (`FUN_0883dd58`).
8. Infinite loop: `EhScript_Process()` → `FUN_0883e010` (frame counter, watchdog of 0x20f57f frames ≈ 20 h, `FUN_08865bc4`, `FUN_0885eddc` [? sound]) → `EhSys_MainProc` (state table at `0x08905720`, 12 bytes/entry) → `FUN_088694f0` [? system dialogs, checks UMD] → `EhGe_Flip`-like `FUN_0883d3b0` (= `FUN_08834658` swap + `EhPad_VSync` + `FUN_08839fa8`) → `lSoftReset` (`sceKernelLoadExec("disc0:/PSP_GAME/SYSDIR/BOOT.BIN")` if flags `0x309`).

## 3. VFS "ehfile" [obs]

- Directory table at `0x088ee1cc`: index 0 `USRDIR/module/`, 1 `kmodule/`, 2 `gmodule/`, 3 `USRDIR/`, 4 `duel/`, 5 `duelsys/`, 6 `main/`, 7 `snd/`.
- `lEhFile_MakeFileName(buf, dirIdx, name, flag)` (`0x0882f02c`): concatenates dir+name; if the path starts with `disc` and the LBN table exists, it is replaced by `disc0:/sce_lbn0x%04x_size0x%04x`. **The game reads files from the UMD by sector number, not by name.** For the port, a `fopen` on the logical path is enough.
- `EhFileUMD_CreatePathTable(poolSize)` (`0x0882f774`) + `lEhFileUMD_Recursive_AnalyzeDirectoryRecord` (`0x0882f4a8`): reads sector 16 (PVD) of `umd1:`, takes the size (+0x84) and LBN (+0x8C) of the L path table, and from the root extent walks the ISO9660 directory records recursively (flags +0x19, name +0x21, LBN +2, size +10). 16-byte entries `{namePtr, lbn, size, pad}` grow from the start of an FPL; the names (`prefix/NAME;1`) grow from the end. Sorting with `qsort` and lookup with `bsearch` using `stricmp` (`0x0882f6f4` → `0x08810fd0`, case-insensitive comparison). All UMD I/O goes through retry loops that wait for `sceUmdWaitDriveStat(0x20)` and repeat on specific errors. **Full C code and matching in `src/BOOT/common/ehsys/ehfile.c`.**
- `EhFile_Init` (`0x0882ecac`): thread `ehfile` (prio 0x6f) + semaphores `ehfile_sema`, `ehfile_queue`. Queue of 16 requests of 0x40 bytes at `0x08903418`: `{busy, type(0=read file, 1=load module), dirIdx, buf, offset, len, callback, cbArg, name[0x1f]}`. `EhFile_NbReadPartially` (`0x0882eef0`) and `EhFile_NbReadModule` (`0x0882f12c`) enqueue (name copied with `strncpy`, 31 bytes); `lEhFile_ThreadMain` (`0x0882f2c8`) consumes and repeats the operation until the callback returns non-zero.
- `EhFile_ReadPartially` (`0x0882edf8`): `sceIoOpen`/`sceIoLseek`/`sceIoRead` on the LBN path. `EhFile_ReadModule` (`0x0882f0f4`): `sceKernelLoadModule` on the LBN path.

## 4. Scenes: thread "ehscript" [obs]

Context at `0x089056b8` (100 bytes): `+0 dirIdx`, `+4 moduleName[32]`, `+0x24 previousName`, `+0x44 mainFn`, `+0x48 exitFn`, `+0x50 moduleId`, `+0x54 staticFn`, `+0x58 state`, `+0x5c threadId`, `+0x60 mainThread`.

`lEhScript_ThreadMain` (`0x0883d1cc`), states:
1. request load: if the name is `"staticmodule"` it calls the static function; otherwise it enqueues on ehfile (type 1) with callback `0x0883d320`.
2. waiting for module: when `moduleId != 0`, `sceKernelStartModule`.
3. loaded: copies the name to `previousName`, state 5, clears the name, **calls `mainFn()`** — the whole scene runs inside that call.
5. on return: if a new name was set, calls `exitFn()`, `sceKernelStopModule` + `sceKernelUnloadModule`, back to state 1.

Cooperative scheduling: `main` calls `EhScript_Process` (`0x0883d0a4`), which does `sceKernelResumeThread(ehscript)` and sleeps; the scene, each frame, does `sceKernelWakeupThread(main)` and sleeps. One frame = one turn of the `main` loop.

**Scene registration [obs]:** the gmodule has no `_start`; with `e_entry = 0` the kernel calls the start of `.text`. In `libtitle`, `0x08804000` is `module_entry`: it calls `EhScript_RegisterScript(mainFn, exitFn, data)` = `libehsys` `0x0883d0f8` (NID `…`; Ghidra does not create it because nothing in BOOT calls it, only the export table). The next scene name is written by `EhScript_SetNextScript(name)` (`0x0883d118`, exported).

**Scene frame [obs]:** the `main` of a scene (`libtitle` `0x08804034`) is `init(); decide sub-screen from the previous transition (YgSys_ModeShift_GetLatestInfo, 0x08853c60); EhSys_ChangeMode(0xd, cb1, cb2) (0x0883d464); while (state != 0x28) blkVSync();` where `blkVSync` (`0x08859044`) returns control to the BOOT `main` until the next frame. The screen logic runs in the registered callbacks and in the gmodule's state machine (`libtitle` `0x08806ef0`, 40 states).

**Gmodule memory [obs]:** the PRX declares `.bss` with size 0 in the section header, but `PT_LOAD.memsz` is 12.7 MB: `libtitle` creates a heap of `0xc00000` at the start of `.bss` (`ehsys_08837B28(0x088306f0, 0xc00000)`) and its globals come after it, at `0x094306f0+`. `prx2elf.py` now writes the real `.bss` size so Ghidra can map those addresses.

## 5. Module manager "modmgr" [obs]

Registry at `0x08be9f78`, entries of 0x4c bytes `{id, arg, moduleId(+8), state(+0xc: 0 free, 1 loading, 2 loaded), refcount(+0x10), name[0x20](+0x14), type(+0x34: 0 PRX, 1 net, 2 av, 3 usb via sceUtility), handle(+0x38), start args(+0x3c..)}`, sorted by `qsort`, found by `bsearch` (`lEhModule_SearchItem`). Static table at `0x088f0064` (ids 1..6, Sony modules) and game table at `0x088ee238` (ids 8..11). `blkLoadModule` (`0x088591bc`) enqueues on ehfile and waits while spinning the scheduler; `EhModule_Unload` (`0x08859518`) unloads when refcount ≤ 0.

## 6. Graphics [obs/inf]

BOOT **does not import `sceGu*`**: it imports only `sceGe_user` and `sceDisplay`. Sony's libgu is statically linked into `.text` (`0x08804a0c` `sceGuInit`, `0x08804b48` `sceGuStart`, `0x08805838` `sceGuFinish`, `0x08805a60` `sceGuSync`, `0x0880523c` `sceGuSwapBuffers`, `0x08805ae8` `sceGuDisplay`, …; the rest in `symbols/us/BOOT.txt` marked `libgu`). `EhGe_Init` (`0x0883451c`) is the canonical sequence: 8888 draw buffer at 0, 480×272 display buffer at `0x88000`, depth at `0x110000`, stride 512, offset 2048−240/2048−136, viewport 480×272, depth range 50000..10000, scissor, depth func 7, front face CW. `EhSys_Init` is called with 30 or 60 fps according to `cfg+0x18`.

**Port [inf]:** the platform layer replaces the whole libgu; the rest of the engine talks only to the `sceGu*` API.

## 7. Runtime threads [obs]

| Name | Entry | Created by | Role |
|---|---|---|---|
| `_main` | `0x088040d4` | `_start` | the game's `main` |
| `ehfile` | `0x0882f2c8` | `EhFile_Init` | asynchronous file and module I/O |
| `ehscript` | `0x0883d1cc` | `EhScript_Init` | runs the current scene |
| `Snd_ThreadMain`, `snd_thread_seq` | [?] | `Snd_InitParam` (`0x0885e634`) | SAS mixer + Atrac3+ + sequencer |
| `SceWaveMain` | `0x088642f8` | `wave_init` (`0x08864254`) | libwave (Sony, static) |
| `displayThread`, `readThread`, `soundThread` | `0x0885380c`, `0x08850bd4`, `0x088525e0` | `movie_init` (`0x088513e0`) | PMF player (sceMpeg) |

## 8. Static libc (Metrowerks MSL) [obs]

`memset 0x0880e140`, `memcpy 0x08811458`, `strcpy 0x0881128c`, `strcat 0x0881106c`, `strlen 0x08811324`, `strcmp 0x08811218`, `sprintf 0x08810c94`, `qsort 0x0880f69c`, `bsearch 0x0880a694`, `malloc 0x0880d2cc`, `free 0x0880d2fc`, `exit 0x0880bf40` (runs atexit, closes FILEs). The strings `libc:%s: no reent structure` confirm MSL.

## 9. BOOT imports (the Sony API the port must cover) [obs]

274 functions in 28 libraries (full list in `symbols/us/BOOT.txt`): ThreadManForUser 43, IoFileMgrForUser 33, sceMpeg 25, sceUtility 23, sceSasCore 21, sceNetAdhoc 14, sceGe_user 12, ModuleMgrForUser 11, sceNetAdhocctl 10, sceAudio 9, sceAtrac3plus 9, sceNetAdhocMatching 9, SysMemUserForUser 8, sceLibFont 7, sceDisplay 6, UtilsForUser 6, sceUmdUser 5, sceNet 4, InterruptManager 3, LoadExecForUser 3, StdioForUser 3, sceCtrl 3, Kernel_Library 2, sceDmac 1, sceOpenPSID 1, sceRtc 1, sceSuspendForUser 1, sceWlanDrv 1. Six NIDs have no name in the pspsdk table.

## 10. EHP format [obs, validated]

Recovered from `EhFolder_SearchFile` (`0x08833bc8`), `lEhFolder_SearchFile` (`0x08833bb8`), `lEhFolder_GetFileSizeSub` (`0x08833f48`) and `EhFolder_CheckMagic` (`0x08833c88`); `tools/ehp.py` lists and extracts, validated on the 303 `.ehp` files of the disc with no entry out of bounds.

```
+0  "EHP" u8 version (3 in TF1)     +4  u32 total size
+8  "NOT "                          +12 u32 count
+16 count × { u32 name_off, u32 data_off }   (offsets from the start of the file; sorted by name, binary search with strcmp 0x08810fd0)
null-terminated name; in version ≥ 3 the name is followed by a u32 size. Version < 3: size = next data_off − data_off.
```

`EhFolder_SearchFile(pack, name, &size)` returns `pack + data_off`. The packs stay whole in memory. `YgSys_GetStrFromResource` (`0x088433a4`) is an accessor for another table format `{count, tableOff, base}` used by the internal `.bin` files (e.g. `CARD_*.bin` in `duelsys/cardinfo_*.ehp`).

## 11. gmodules [obs]

| Module | Role | Entry | Exports |
|---|---|---|---|
| libtitle, libfield, libstory, libshop, libdeck, libdeck_swap, libdeck_tutorial, libselect_card, libcardalbum, libcharalist, libconv_machine, libduelrecord, libhtml_view, liblabo, liblimitlist, libpassword, librecipe_viewer, libtutorial, libtutoriallist | scene (loaded by the ehscript thread) | `.text+0` calls `EhScript_RegisterScript(main, exit, data)` | 0–7 functions (UI callbacks) |
| libduel_eng | duel engine library (id 8 in modmgr) | `.text+0` returns 0 | 143 functions, imported by libduel_draw |
| libduel_draw | duel rendering library (id 9) | `.text+0` only sorts 4 parameter tables with `qsort` (debug string `host0:../src/duel_draw/DuelViewParam.txt`: the source directory was called `src/duel_draw/`) | 38 |
| libduel_mgr | duel **scene**: loads eng+draw through modmgr and orchestrates them | `EhScript_RegisterScript(0x08804034, 0x08804a34, data)` | 0 |

### Tutorial and puzzle duels are data [obs]

`libduel_eng` exports `duel_start_tutorial` (`0x0884b3c4`, mode 3) and `duel_start_puzzle` (`0x0884b47c`, mode 4), which call `duel_setup_load_text` (`0x0884c140`): LP 8000, turn 1, then reads line by line (`duel_read_line`) and interprets with `duel_setup_parse_line` (`0x0884b684`), which places cards via `duel_cmd` (`0x088d4c00`, commands 0x44 and 0x3a). The text comes from `USRDIR/tutorial/tutorial_<language>.ehp`, entries `NN_field_set.txt` (next to `NN_duel_command.bin` and `NN_message_res.bin`). INI-like format, `//` comments in Shift-JIS with the card name:

```
[DUEL QUESTION]
Phase=Draw
[Player0]
PlayerLP0=8000
CardInDeck0_001=4367	//	<card name>
EquipAct=... SrcPlayer/SrcLocate/SrcCardID/DstPlayer/DstLocate, durations ONLYINTURN|ONLYFACETURN|ONLYFACE|DURINGFACE|PERMANENT|FOREVER
```

All of them import the whole `libehsys` (1245 NIDs). Actual use: 680 distinct functions. Ranking by call points in `build/ehsys_usage.tsv`; the 10 most called: `EhPckt_GuDrawSprite` (997), `ehsys_0883AF84` (800), `YgSys_SndPlaySE` (702), `memset` (700), `YgSys_GetStrFromResource` (470), `EhPckt_GuAmbientColor` (453), `EhGimPckt_SetTextureSimple` (398), `YgFont_SetSize` (370), `ehsys_0883A4E4` (354), `EhPckt_GuTexFilter` (346).

## 12. Engine: subsystems identified in libehsys [obs/inf]

- **Display lists (`dl_*`)**: the engine builds GE commands directly (`EhGe_SetReg1 0x0883529c`, `EhGe_SetRegs 0x08835308`) into lists per layer (`EhPckt_Open 0x0883a29c`, `EhPckt_Close 0x0883a3b4`), with `EhPckt_GuColor` (AMC/AMA/DMC/SMC), `EhPckt_GuTexMode` (TMODE/TPSM), `EhPckt_GuTexImage` (TSIZE/TBP/TBW), `dl_tex_filter`, `EhPckt_GuDrawArray` (VTYPE/BASE/VADDR). `EhPckt_GuDrawSprite` (`0x0883ad8c`, 8 parameters) is the 2D primitive.
- **VFPU matrices (`mtx_*`)**: M300 matrix stack at `0x08905100` (`EhGum_PushMatrix/pop/identity/store`), `_EhGum_CheckUpdate` (`0x0883636c`) dumps the dirty ones into the display list.
- **GIM textures**: `EhGimPckt_SetTextureSimple` (`0x08835704`) reads the header `MIG.00.1PSP` and emits TPSM/TSIZE.
- **Fonts**: context at `PTR_DAT_088ee900+0x50c00..`; `YgFont_SetSize`, `YgFont_SetDefaultColor`, `YgFont_PrintLine64`, `font_print`.
- **Sound**: `YgSys_SndPlaySE(id)` (`0x0886568c`) → `Snd_PlaySE`; SAS/Atrac3+ system in `snd_*`.
- **Heap**: `EhHeap_Create` (magic `"HOGE"` `0x45474f48`), `EhHeap_Alloc`, `heap_malloc_cur` + MSL `malloc/free`.
- **UI**: `YgSelWnd_Cont` (`0x0884b6cc`, 1.5 KB) reads the pad and plays SE; `YgSelWnd_Term`, `YgSelWnd_Init/add_item/remove_item/draw/draw_item/draw_frame/cursor_y/wait_select`. Default window `window01.gim` from the system pack (`YgSys_GetResourceHandle`).
- **Cards in play**: `DuelCard_IsReady` + accessors `card_get_*` (see formats.md), `YgSys_CardDetail_DrawSimpleFace`, `YgSys_CardDetail_Raw_DrawScrollArray_H`, `YgSys_PerfectDetail_Init/update/draw/close` (details panel, `0x0885a1a4` 3 KB), `cardlist_*` (lists with `cil_0000<l>.gim`), ~40 predicates `card_is_in_group_<id>` with fixed id lists (special card rules encoded in the engine, not in data), `CARD_IsThisSameCard`, `card_id_remap_*` (alternative artwork), `CARD_GetCardIDByPassword`.
- **Inventory and decks**: `inv_*` (`0x0883f3xx..0x0883f8xx`): 1 record of 2 bytes per card via `FUN_0883f340(id)`; byte 1 bits 0-6 = quantity, bit 7 flag; byte 0 = flags (bit0, bits1-2 state, bit3, high nibble). `deck_slot_*`: 18-byte records (`FUN_08840d2c`), `YgSys_Recipe_DoUseDuel` (`0x0884cb1c`: main 40..80, extra ≤30, side ≤15, duplicates via `qsort`), `deck_build_from_recipe` reads `RCP%03d.ydc`.
- **Save / game state**: main struct via `YgSys_GetPersonalInfoPtr` (`0x0883e90c`): flags at +4 (`YgSys_SetExtra/test`), money at +0x54 (`YgSys_UpdateDuelPoint`, cap 999999999), day at +0x4c (`YgSys_AddExp`, 99 = end), player name at +0x4b76 (`YgSys_SetLimitationTitle`), 0x200 blob at +0x4976, checksum in `YgSys_IsUpdatedPersonalInfo`; `YgSys_InitPersonalInfo` (`0x0883e670`) zeroes 0xfca4 bytes. Second block `sysstate2_*` (via `0x0883eec8`) with `YgSys_AddVsRecord`. `YgSys_GetDuelSettingPtr` (`0x08840a6c`, `DAT_08a76840`) has slots of 0x188 bytes (partners) and is loaded by `YgSys_DuelOrder`.
- **Config**: `YgSys_GetOption/set_*` over the record of `FUN_0884065c` (language in `YgSys_GetLang`, 3 bits).
- **Ad hoc network**: `net_*`/`peer_*` (`0x0886e5xx..0x08869dxx`): send queue of 32, peer records of 0x100 bytes, scan/MAC, states 0xb/0x15/0x1e.
- **3D models**: `TGMT` format (`tgMotion_Setup` `0x0882d91c` converts offsets into pointers, `tgm_get_bone_matrix`), `model_*`/`anim_*` with `sceVfpuQuaternionSlerp`, `EhPckt_GuBoneMatrix`. 2D `EHF` animations (magic `EHF\x1a`, `ehf_*`).
- **EFS effects**: `efs_*` (`0x0882923C`-`0x0882AD90`, `src/BOOT/common/efscrsys/efscrsys.c`): .efs files with trees of EHF commands, 0x300 instances in a circular list.
- **Compression**: `sceGzipDecompress` (`0x0881f6e4`), `sceGzipIsValid`; the story scripts come as `.bin.gz` inside the EHPs.
- **Math**: `vec2/3/4_*`, `mat3/mat4_*`, `quat_*`, `sinf/cosf/atanf/acosf/powf/sqrtf` (MSL) and VFPU variants (`*_vfpu`).
- **Region**: `YgSys_GetSaleZone` (`0x088418f0`) returns constant 1 (US build); `YgSys_Ms_GetDirName` chooses `ULJM05151`/`ULUS10136`/`SLPS10000`.

State of the naming: the 680 `libehsys` functions called by gmodules have names in `symbols/us/BOOT.txt`; 32 are marked `ehsysq_` (purpose not identified) and most are `inferred` from behavior. 460 exports never called by gmodules remain `ehsys_<addr>`.

## 13. How the NIDs help [inf]

NID = first 4 bytes of the SHA-1 of the function name. When naming a `libehsys` function by its behavior, you can test candidate names against the exported NID (`build/boot_exports.json`) and recover the original name. Not explored yet.
