# Sonic Mania PSP

A port of **Sonic Mania Plus** to the **PSP** (tested on a PSP-3000 and a PSP Go with CFW, and on the
[PPSSPP](https://www.ppsspp.org/) emulator), built on top of the
[Sonic Mania decompilation](https://github.com/RSDKModding/Sonic-Mania-Decompilation) and the
[RSDKv5 engine decompilation](https://github.com/RSDKModding/RSDKv5-Decompilation), both by RSDKModding.

> **This repository does not contain the game.** You need your own copy of Sonic Mania Plus: its `Data.rsdk` is
> converted, on your own computer, into the `Data.psp` the PSP reads. Do not share your `Data.psp` or `Data.rsdk`.

## Credits and license

- **Sonic Mania**: SEGA, Christian "Evening Star" Whitehead, Headcannon and PagodaWest Games.
- **Sonic Mania and RSDKv5 decompilations**: Rubberduckycooly, chuliRMG (RMGRich) and the other contributors at
  [RSDKModding](https://github.com/RSDKModding). The decompilation and the original code are **not mine**.
- **PSP port** (what this repository adds): ghurone.
- Libraries included in the engine: [stb_vorbis](https://github.com/nothings/stb) (Sean Barrett),
  [tinyxml2](https://github.com/leethomason/tinyxml2) (Lee Thomason), miniz and iniparser.

The code follows the original licenses: [SonicManiaDecomp/LICENSE.md](SonicManiaDecomp/LICENSE.md) (Sonic Mania) and
[SonicManiaDecomp/dependencies/RSDKv5/LICENSE.md](SonicManiaDecomp/dependencies/RSDKv5/LICENSE.md) (RSDKv5). Among
other things, they forbid commercial use and distributing the game's files.

## Repository layout

- `SonicManiaDecomp/`: the Sonic Mania decompilation with the port's changes. The engine lives inside it, in
  `dependencies/RSDKv5` (rather than as a submodule, since the port changes the engine): it is RSDKv5-Decompilation at
  commit [`bd59396`](https://github.com/RSDKModding/RSDKv5-Decompilation/commit/bd5939658fa9987bd2d4384799cacd57aa432eec).
- `psp/`: the Makefile that builds the EBOOT.
- `tools/`: the converters that turn your `Data.rsdk` into `Data.psp`.

The git history keeps the original code and the port's changes in separate commits.

## What the port does

- Drawing on the GE (the PSP's graphics chip): tile layers, the special stages' rotozoom, sprites and 3D models.
- Music in ATRAC3, decoded by the PSP's Media Engine.
- All the data in a single file (`Data.psp`), laid out to load quickly from the Memory Stick.
- Sleep and resume (power button) without freezing the game or losing the music.
- Portuguese as a language (a PORTUGUÊS button in the language menu).
- An achievements page in the main menu (the PSP has no system list of them).

## The easy way: Google Colab

[![Open In Colab](https://colab.research.google.com/assets/colab-badge.svg)](https://colab.research.google.com/drive/1s8eoQ2gVVd5SI3QPp-aZ9BsJkOddxF1X?usp=sharing)

The notebook does everything below in Google's cloud, for free, with nothing to install: you upload your `Data.rsdk`
(or pick it from Google Drive), click **Runtime → Run all**, and about 20 minutes later you download
`SonicManiaPSP.zip`. Extract it to the root of your Memory Stick and you are done. If the game does not boot, turn on
the extra memory option of your CFW (see [Requirements](#requirements)).

The notebook uses the EBOOT from the latest [release](https://github.com/ghurone/Sonic-Mania-PSP/releases), which is
built **without the Plus content** (Encore Mode, Mighty and Ray), as the RSDKv5 license requires of pre-built
executables. If you own the Plus DLC, build the EBOOT yourself (below) to have it.

The rest of this page is for doing it on your own computer.

## Requirements

- A **PSP with 64MB of RAM and CFW**: PSP-2000, PSP-3000, PSP Go or PSP Street (E1000). Tested on a PSP-3000 and a
  PSP Go. The PSP-1000 (32MB) needs its own build, see [PSP-1000 build](#psp-1000-build-experimental).
- The game asks the CFW for the PSP's extra memory by itself. If it does not boot (seen on a PSP Go), turn on the
  CFW's **extra memory** option (in ARK, the extra memory / +16MB setting).
- The **`Data.rsdk` of Sonic Mania Plus** (version 1.06, the Steam one), found in the game's install folder.
- **Python 3** with the `numpy`, `pillow` and `lz4` packages:
  ```
  pip install numpy pillow lz4
  ```
- **ffmpeg** and **ffprobe** on the PATH (for the music and the videos).
- **[atracdenc](https://github.com/dcherednik/atracdenc) 0.2.3**, the ATRAC3 encoder. On Windows, put `atracdenc.exe`
  in `tools/atracdenc/`. On Linux and macOS, build or install it so that `atracdenc` is on the PATH (or put the program
  in `tools/atracdenc/`). Anywhere else, point to it with `--atracdenc`.
- **[pspdev](https://github.com/pspdev/pspdev)** (toolchain and pspsdk), to build the EBOOT.

## How to use

### 1. Convert the game

```
python tools/build_psp_data.py "C:\path\to\the\game\Data.rsdk" Data.psp
```

The conversion takes a few minutes. To leave out Portuguese or the achievements page, add `--no-portuguese` or
`--no-achievements`.

### 2. Build the EBOOT

With pspdev on the PATH:

```
cd psp
make -j8
```

This produces `psp/EBOOT.PBP`. The PSP menu's icon, background image and sound are optional: put your own `ICON0.PNG`
(144x80), `PIC1.PNG` (480x272) and `SND0.AT3` in the `psp/` folder before building and they go into the EBOOT.

### 3. Install on the PSP

Create the folder `PSP/GAME/SonicMania/` on the Memory Stick and copy `EBOOT.PBP` and `Data.psp` into it.

### Playing on PPSSPP

The game also runs on [PPSSPP](https://www.ppsspp.org/) (tested on 1.20.4, Vulkan) with the default settings: the
**hardware renderer** works, no need to switch to the software renderer. Put the same `SonicMania` folder in
PPSSPP's `memstick/PSP/GAME/` (or open `EBOOT.PBP` from anywhere) and keep the emulated PSP model at its default,
PSP-2000/3000 (the game needs its 64MB). This needs v1.0.9 or newer: older EBOOTs only drew the special stages'
track and the title screen background with the software renderer.

## PSP-1000 build (experimental)

`make PSP_MEM_SAVING=1` builds an EBOOT that also runs on a PSP-1000 (24MB for the game). On a PSP with the extra
memory it uses the normal memory pools; with 24MB it switches to a low-memory mode:

- Sound effects stream from `Data.psp` into a cache instead of all being kept in memory. An effect that isn't in the
  cache starts once it has been read from the Memory Stick (about 10ms; up to ~30ms measured on a PSP-3000 limited to
  24MB, while music streams too).
- The cache and the temporary pool live in the 4MB volatile memory partition. In the heaviest stages (Mirage Saloon 1
  and Titanic Monarch 3 in Encore) the sprite sheets that don't fit in the stage pool borrow the top of the
  cache. The PSP needs that partition to sleep: the game gives it back at the end of a frame (after any save in
  progress) and reads the sheets again on resume.
- The small font keeps only its latin glyphs while the language uses them (all of them as soon as it changes to
  Japanese, Korean or Chinese).

Status: tested in PPSSPP's PSP-1000 mode (every stage, Encore included) and on a PSP-3000 limited to 24MB. **Not yet
tested on a real PSP-1000.** The default build (`PSP_MEM_SAVING=0`) is unchanged.

## Status

- Mania Mode, Encore Mode and Time Attack work, and the regular stages run at 60 fps.
- The special stages (UFO) and the pinball bonus stage run at 60 fps, with short drops: UFO6 to ~58 fps where the
  horizon sits high on the screen, UFO4 to ~54 fps (measured on a PSP-3000).
- Rarely, the PSP freezes as the intro video starts (the Media Engine stops responding). If it happens, restart the
  game.
- On PPSSPP the game runs with the hardware renderer at 60 fps, special stages included. It is made for, and
  measured on, real PSP hardware, though: performance on an emulator depends on your computer.
