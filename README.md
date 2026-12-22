# Yu-Gi-Oh! GX Tag Force decompilation

[![Progress](https://bytematch.dev/Exodus5467/ygotf1-decomp.svg)](https://bytematch.dev/Exodus5467/ygotf1-decomp)

*Yu-Gi-Oh! GX Tag Force* (PSP, Konami 2006) decompiled back into C, so that it can run natively on PC
with no emulator, reading the assets from your own copy of the game.

This is a fork of [thiago-cipitelli/tagforce-decomp](https://github.com/thiago-cipitelli/tagforce-decomp),
which did most of the groundwork (tooling, the whole `.text` in C, US matching and the PC port). On top of that,
this fork makes the Japanese release the base, restores the original names and `BOOT` file tree, and adds the
European release.

## Goals

- **Source as close as possible to the original.** The aim is C that reads like what the developers might
  actually have written: the original function names, file names and file layout wherever the game itself
  gives them, and everything else inferred from the game's own files and from publicly available
  information. The Japanese `BOOT.BIN` still carries its symbol table and CodeWarrior debug records, which
  name 2,184 functions and hold the hard-coded paths of the 85 original source files (under `D:\psp_yugi_JP\`), in
  link order; `src/BOOT/` follows that tree.
  Where no original name survives (the gmodules), the names are our own.
- **Japanese release as the base, localizations as deltas.** The game shipped first in Japan
  (ULJM-05151); the North American (ULUS-10136) and European (ULES-00600) releases are treated as changes
  layered on top of it. A single `src/` builds all three byte for byte: `VERSION=jp` is the default, and
  what the localizations changed sits behind `#if VERSION >= VERSION_US` (or `VER(jp, us)` for values),
  in release order `VERSION_JP < VERSION_US < VERSION_EU`.
- **Matching as verification.** The C is checked by recompiling it with the original compiler (Metrowerks
  `mwccpsp`) and comparing the result byte for byte against the game. Matching is how we prove the code
  is right, not the end goal: the target is readable, portable C with the game logic (duel engine, story,
  menus) separated from the PSP platform layer.

## Playing on PC

The port runs the game natively on Linux (x86_64), with no emulator, from your own copy of the disc.

> **Work in progress, and not re-tested in this fork.** The port comes from upstream, where the game boots, plays
> the intro movies, and runs the menus and story mode with music and sound effects. Since the reorganization
> here it has not been built and played through, and `make host-check` currently fails on one file
> (`src/BOOT/src/main/ygfont.c`). The port is built from the North American version.

### What you need

- Linux x86_64. The game code is 32-bit, so you need a `gcc` that builds 32-bit programs and the 32-bit X11,
  OpenGL, FreeType, ALSA and libpng libraries.
- Python 3.10+, `ffmpeg` (movies and music), and a TTF font (Liberation Sans or DejaVu Sans).
- Your own dump of the North American disc (see [Supported disc](#supported-disc)).

On Arch Linux (and CachyOS, Manjaro, EndeavourOS), with the `multilib` repository enabled:

```sh
sudo pacman -S gcc lib32-gcc-libs lib32-glibc lib32-libx11 lib32-mesa lib32-freetype2 lib32-alsa-lib \
  lib32-libpng ffmpeg ttf-liberation python
```

On Debian/Ubuntu (package names may differ between releases):

```sh
sudo dpkg --add-architecture i386 && sudo apt update
sudo apt install gcc-multilib libx11-dev:i386 libgl-dev:i386 libfreetype-dev:i386 libasound2-dev:i386 \
  libpng-dev:i386 ffmpeg fonts-liberation python3-venv
```

### Build and run

```sh
git clone https://github.com/Exodus5467/ygotf1-decomp.git
cd ygotf1-decomp

# 1. extract your disc (put the ISO in the repo root; it is gitignored) and convert the game modules
python3 -m venv .venv && .venv/bin/pip install pycdlib
.venv/bin/python tools/extract_iso.py "Yu-Gi-Oh! GX - Tag Force (USA).iso" build/us/extracted
mkdir -p build/us/elf
python3 tools/prx2elf.py build/us/extracted/PSP_GAME/SYSDIR/BOOT.BIN build/us/elf/BOOT.elf
for p in build/us/extracted/PSP_GAME/USRDIR/gmodule/*.prx; do
  python3 tools/prx2elf.py "$p" "build/us/elf/$(basename "$p" .prx).elf"
done

# 2. build the game (a few minutes the first time): prints "0 undefined, 0 duplicate"
make host-link

# 3. play
TAGFORCE_ROOT=build/us/extracted build/host/tagforce
```

You don't need the matching toolchain (`tools/setup_toolchain.sh`) just to play. After a `git pull`, run
`make host-link` again.

### Controls

| PSP | Keyboard |
|---|---|
| D-pad | arrow keys |
| ✕ (confirm) | `Z` |
| ○ (cancel) | `X` |
| △ | `S` |
| □ | `A` |
| L / R | `Q` / `W` |
| START / SELECT | `Enter` / `Backspace` |

When the game asks for your name, type it on the keyboard and press `Enter` (`Esc` cancels).

### Saves and options

Saves go to `~/.local/share/tagforce/ms0` (the PSP memory stick). Environment variables:

| Variable | Default | What it does |
|---|---|---|
| `TAGFORCE_ROOT` | current directory | folder with the extracted disc (`PSP_GAME/` inside) |
| `TAGFORCE_SAVE` | `~/.local/share/tagforce/ms0` | save folder |
| `TAGFORCE_SCALE` | `2` | window size per PSP pixel (`3` = 1440×816) |
| `TAGFORCE_RENDER_SCALE` | `TAGFORCE_SCALE` | internal resolution per PSP pixel (`4` = 1920×1088): sharper 3D, and needed to see HD texture mods |
| `TAGFORCE_MODS` | `mods` | folder with the [mods](#mods-optional) |
| `TAGFORCE_AUDIO` | default ALSA device | ALSA device name, or `0` for no sound |
| `TAGFORCE_TTF` | Liberation Sans, then DejaVu Sans | font file for the in-game text |

### Mods (optional)

Mods change only what you see, never the game code, and are off unless you install them. Each mod is a folder in
`mods/` (gitignored) holding a texture pack in [PPSSPP's format](https://www.ppsspp.org/docs/reference/texture-replacement/)
(`textures.ini` plus PNGs), so the packs made for the emulator work as they are:

```
mods/
  mods.txt          # optional: enabled mods, one per line, first = highest priority
  houses/           # protagonist outfit (see below)
    textures.ini
    ...
  hd/               # e.g. the ULUS10136 folder of a Tag Force 1 HD texture pack
```

Without `mods.txt` every folder in `mods/` is enabled, in alphabetical order (the first one wins when two mods
replace the same texture). To turn a mod off, remove it from `mods.txt` or move its folder out of `mods/`.
Packs with `hash = quick` in their `textures.ini` are not supported yet (`xxh32` and `xxh64` are).

**Protagonist outfit** (the *GXTagForce1-Houses Pack*: Ra Yellow, Obelisk Blue, or the original Slifer Red
redrawn in HD). Point the tool at the unzipped pack and pick the house:

```sh
python3 tools/mod_houses.py ~/Downloads/"GXTagForce1-Houses Pack" Ra    # or Obelisk, or Original
```

It writes `mods/houses/`. Run it again with another house to switch.

**HD textures** (the *Tag Force 1 HD* pack: cards, portraits, backgrounds, menus). Point the tool at the
unzipped pack and pick the card art, `official` (TCG) or `anime`:

```sh
python3 tools/mod_hd.py ~/Downloads/"TAG FORCE 1 HD" official    # or anime
```

It writes `mods/hd/` with links to the pack's images (add `--copy` to copy the 1.5 GB instead, so you can delete
the download), and puts `hd` last in `mods/mods.txt`, so the houses mod still wins over the pack's own portraits.
Other packs in PPSSPP's format: copy their `ULUS10136` folder into `mods/` and list it in `mods/mods.txt`.

HD textures only show at a higher internal resolution: on a 1080p screen play with
`TAGFORCE_RENDER_SCALE=4 TAGFORCE_ROOT=build/us/extracted build/host/tagforce` (4 = 1920×1088).

`TAGFORCE_TEXMOD_LOG=1` prints each replaced texture and the name of each texture with no replacement (the name
a new pack would use).

## Status

All three releases rebuild byte-identical (`make VERSION=<v> check-all`). What differs is how much of each is
built from C rather than assembly:

| Version | State |
|---|---|
| `us` | the whole `.text` of every module is in C; 20 functions don't match yet and are kept as assembly (11 SDK functions in `BOOT`, 5 in `libduel_eng`, 3 in `libduel_draw`, 1 in `libstory`) |
| `jp` | 791 of 799 source files compile as C; the other 8 (`libgu` and `crt0`) are still assembly |
| `eu` | in progress, files built as C: `BOOT` 193/225, `libduel_eng` 176/196, `libduel_draw` 121/125; the other modules are complete |

A function kept as assembly has its C under `NON_MATCHING` (that C is what the PC port uses). Per-file progress
is in [docs/progress.md](docs/progress.md).

| # | Phase | State |
|---|---|---|
| 0 | Analysis setup (ISO extraction, PRX → ELF, Ghidra) | done |
| 1 | Map of the binary (`docs/architecture.md`, `docs/gmodules.md`, `symbols/`) | done |
| 2 | Data formats (EHP, GIM, CIP, card database, sound, scripts) | in progress |
| 3 | Reproducible matching build (splat + mwccpsp + Makefile) | done |
| 4 | Decompile the game code | almost done |
| 5 | Platform layer (`platform/pc`) | in progress |
| 6 | Playable PC port | in progress |
| 7 | Parity and polish (video, Atrac3+ audio, saves, input) | in progress |

## How the game is built

- `PSP_GAME/SYSDIR/BOOT.BIN` is the runtime. It loads modules on demand from
  `USRDIR/gmodule/*.prx` (title, field, story, shop, deck, `duel_eng`, `duel_draw`, `duel_mgr`, …),
  which export their functions by name.
- All of them are unencrypted relocatable PSP ELFs built with `MW MIPS C Compiler (2.4.1.01)`.
  `tools/prx2elf.py` applies the relocations at `0x08804000` so the tools see a static ELF.
- Game data lives in EHP archives, card images in CIP files, the card database in
  `duelsys/cardinfo_*.ehp`, audio in `psp_snddat.bin`.

More in [docs/architecture.md](docs/architecture.md) and [docs/gmodules.md](docs/gmodules.md).

## Supported discs

The decompilation builds the Japanese (ULJM-05151), North American (ULUS-10136) and European (ULES-00600)
releases. The PC port supports only the North American one. To check a North American dump:

| File | Size | SHA-1 | MD5 |
|---|---|---|---|
| `Yu-Gi-Oh! GX - Tag Force (USA).iso` (ULUS-10136) | 701693952 | `2b0ec3ea6bc453c806e4633aeea4ae00287959d2` | `9c84d00f5a4c19c38c38b45ac1be3cff` |
| `PSP_GAME/SYSDIR/BOOT.BIN` | | `88e20f66bffbd76fc1a0fde8533e99577cd1288d` | `929102ff4b1e3a2ff83b025bc100eed0` |

## Getting started (decompilation)

This is for working on the decompilation (to just play, see [Playing on PC](#playing-on-pc)). You need
Linux x86_64 (WSL works), Python 3.10+, `curl`, and your own dump of the game.

```sh
git clone https://github.com/Exodus5467/ygotf1-decomp.git
cd ygotf1-decomp

# 1. toolchain: wibo, mwccpsp 3.0.1 build 219, objdiff-cli in tools/ext/, pspdev in ~/opt/pspdev, .venv
tools/setup_toolchain.sh

# 2. your disc: put the ISO in the repo root (it is gitignored), extract it and convert the modules
sha1sum "Yu-Gi-Oh! GX - Tag Force (USA).iso"
.venv/bin/python tools/extract_iso.py "Yu-Gi-Oh! GX - Tag Force (USA).iso" build/us/extracted
mkdir -p build/us/elf
python3 tools/prx2elf.py build/us/extracted/PSP_GAME/SYSDIR/BOOT.BIN build/us/elf/BOOT.elf
for p in build/us/extracted/PSP_GAME/USRDIR/gmodule/*.prx; do
  python3 tools/prx2elf.py "$p" "build/us/elf/$(basename "$p" .prx).elf"
done

# 3. build and compare against the original
make VERSION=us MODULE=BOOT check      # split with splat, compile src/BOOT, link, compare: prints MATCH
make VERSION=us check-all              # every module: 23 lines ending in MATCH
```

### Game versions

One source tree builds every release; `VERSION` picks it (default `jp`, the original):

| `VERSION` | Release | Serial |
|---|---|---|
| `jp` | Yu-Gi-Oh! Duel Monsters GX Tag Force | ULJM-05151 |
| `us` | Yu-Gi-Oh! GX Tag Force | ULUS-10136 |
| `eu` | Yu-Gi-Oh! GX Tag Force (En/Fr/De/Es/It) | ULES-00600 |

Each version has its own ELFs (`build/<version>/elf`, converted from that disc as above), `symbols/<version>/`,
`config/<version>/` and objects under `build/<version>/`. The C sees `-DVERSION=VERSION_JP|_US|_EU` and the
force-included `include/version.h`; differences are written as deltas on the JP code
(`#if VERSION >= VERSION_US` for what the localized releases changed, `VER(jp, us)` for a changed constant).
`symbols/us/` is still the hand-maintained table; `symbols/jp/` is generated from it (`tools/region_gen.py`).

`make MODULE=<module>` alone builds without comparing; `make VERSION=us MODULE=<module> verify` is the full gate
to run before a commit (see [CONTRIBUTING.md](CONTRIBUTING.md)). The pipeline is described in
[docs/build.md](docs/build.md).

## Decompiling a function

1. Pick a range with no C: `MODULE=libduel_eng python3 tools/list_funcs.py --gaps`.
2. Read the asm (`tools/func_asm.sh func_XXXXXXXX`) and, if you have the Ghidra export, the
   pseudocode (`tools/decomp_view.py LO HI`).
3. Write the C in `src/<module>/<file>.c` with a `// @range LO-HI` header.
4. Name the functions in `symbols/us/<module>.txt` (`tools/sym_update.py`).
5. Compile and compare the file: `python3 tools/check_file.py <module> src/<module>/<file>.c`.
6. Look at what differs: `tools/func_diff.sh src/<module>/<file>.c <function>`.
7. If a function will not match, keep it as asm (`// @asm LO-HI`) with its C under `#ifdef NON_MATCHING`.
8. `make VERSION=us MODULE=<module> verify` must print `ALL MATCH`.

The details, and the source shapes that make `mwccpsp` produce the original code, are in
[CONTRIBUTING.md](CONTRIBUTING.md) and [docs/build.md](docs/build.md).

## Repository layout

| Path | Contents |
|---|---|
| `src/<module>/` | reconstructed C, one file per contiguous range of the original |
| `include/` | headers: PSP SDK (`psp.h`), runtime subsystems, duel state (`duel.h`) |
| `symbols/<version>/<module>.txt` | names of functions and data (splat format); `symbols/us/` is the source of truth for naming |
| `config/<version>/<module>.yaml` | splat configs, generated by `tools/splat_config.py` from the `.c` headers |
| `platform/pc/` | the PC port: PSP firmware calls on Linux (window, GE → OpenGL, audio, files, texture mods) |
| `tools/` | Python and shell tools: ISO/PRX conversion, data formats (EHP, GIM, CIP), build, matching, progress |
| `docs/` | technical docs |
| `asm/`, `assets/`, `build/`, `extracted/`, `mods/`, `tools/ext/` | generated, downloaded or your own, gitignored |

## Documentation

| File | Contents |
|---|---|
| [docs/architecture.md](docs/architecture.md) | the BOOT runtime: init, main loop, scenes, module loader, VFS, graphics |
| [docs/gmodules.md](docs/gmodules.md) | each gmodule: entry point, state machine, data, dependencies |
| [docs/formats.md](docs/formats.md) | data formats: EHP, GIM, CIP/CPM, card database |
| [docs/build.md](docs/build.md) | matching build pipeline and what `mwccpsp` does with each source shape |
| [docs/progress.md](docs/progress.md) | per-file progress and ranges still without C |
| [AGENTS.md](AGENTS.md) | project plan, decisions and conventions (also the instructions for AI agents) |

## Contributing

Contributions are welcome, from a single function to a whole module. Read
[CONTRIBUTING.md](CONTRIBUTING.md) first. AI coding agents must follow [AGENTS.md](AGENTS.md).

## Credits and legal

**Thiago Cipitelli** ([@thiago-cipitelli](https://github.com/thiago-cipitelli)) created the original
[tagforce-decomp](https://github.com/thiago-cipitelli/tagforce-decomp) and did most of the work this fork stands
on: the tooling, the whole `.text` in C, US matching and the PC port. The project is modelled on
[ygo-tf-5-decomp](https://github.com/angelof-exe/ygo-tf-5-decomp) by [@angelof-exe](https://github.com/angelof-exe).

Tools and libraries used:
[splat](https://github.com/ethteck/splat), [spimdisasm](https://github.com/Decompollaborate/spimdisasm) and
[rabbitizer](https://github.com/Decompollaborate/rabbitizer) (splitting and disassembly);
[wibo](https://github.com/decompals/wibo) and the [decomp.me](https://decomp.me) compiler collection
(`mwccpsp`, psp-gcc); [objdiff](https://github.com/encounter/objdiff) and [ByteMatch](https://bytematch.dev)
(diffing and progress); [pspdev](https://github.com/pspdev/pspdev) (assembler, linker and PSP NIDs);
[Ghidra](https://github.com/NationalSecurityAgency/ghidra) with
[ghidra-allegrex](https://github.com/kotcrab/ghidra-allegrex) and [REA](https://github.com/morluto/rea)
(analysis); [pycdlib](https://github.com/clalancette/pycdlib) (ISO extraction);
[PPSSPP](https://www.ppsspp.org) (reference emulator and texture pack format);
[FFmpeg](https://ffmpeg.org), [FreeType](https://freetype.org) and [libpng](http://www.libpng.org) (PC port).

This is an unofficial fan project, not affiliated with or endorsed by Konami. Yu-Gi-Oh! is a trademark
of its respective owners. The repository contains no game code, assets or binaries: you need your own
legally obtained copy of the game. The code and tools here are licensed under the
[GNU General Public License v3.0](LICENSE).
