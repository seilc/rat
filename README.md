# Ratatouille (Jan 18, 2006 prototype)

[![Build Status]][actions] [![DEBUG Progress]][treemap] [![RELEASE Progress]][treemap] [![MASTERDEBUG Progress]][treemap] [![MASTER Progress]][treemap] [![RenderWare Progress]][treemap] [![Dolphin Progress]][treemap] <!--[![Code Progress]][progress] [![Data Progress]][progress]--> [![Discord Badge]][discord]

[Build Status]: https://github.com/seilc/rat/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/seilc/rat/actions/workflows/build.yml
[DEBUG Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frat%2FDEBUG.json
[RELEASE Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frat%2FRELEASE.json
[MASTERDEBUG Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frat%2FMASTERDEBUG.json
[MASTER Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frat%2FMASTER.json
[RenderWare Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frat%2FRenderWare.json
[Dolphin Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frat%2FDolphin.json
[treemap]: https://seilc.github.io/rat/treemap.png
<!--
decomp.dev progress badges (hidden until the project is registered on decomp.dev)
See https://decomp.dev/api for an API overview.
-->
[Code Progress]: https://decomp.dev/seilc/rat.svg?mode=shield&measure=code&label=Code
[Data Progress]: https://decomp.dev/seilc/rat.svg?mode=shield&measure=data&label=Data
[progress]: https://decomp.dev/seilc/rat
[Discord Badge]: https://img.shields.io/discord/829152115322257436?color=%237289DA&logo=discord&logoColor=%23FFFFFF
[discord]: https://discord.gg/dVbGFdYU6A

A decompilation of a [Ratatouille prototype](https://hiddenpalace.org/Disney-Pixar_Ratatouille_(Jan_18,_2006_prototype)) for the GameCube, from January 18, 2006. All of Heavy Iron's code is decompiled, the engine included, and each build matches its original executable.

The game runs on [EvilEngine](https://heavyironmodding.org/wiki/EvilEngine), Heavy Iron Studios' (unofficially named) game engine for the PlayStation 2, GameCube, and Xbox. The game can also be built from [evilengine](https://github.com/seilc/evilengine), which merges the decompilations of the EvilEngine games into one source tree.

This prototype is the only known build of Ratatouille that runs on EvilEngine. Its disc holds 4 builds of the game, each with its debug info, and the `DEBUG` build keeps it in full. That info names the functions, types, and variables, and records which source line each piece of code came from. No other EvilEngine game's GameCube build keeps this info, so this prototype is the best starting point for decompiling EvilEngine and its games.

![Progress treemap][treemap]

This repository does **not** contain any game assets or assembly whatsoever. An existing copy of the game is required.

Code matched before October 21, 2026 was decompiled by hand. Since then, new code has been decompiled with the help of an LLM, then reviewed and checked against the original binaries. Names, types, and the layout of the source may still be guesses where the binaries and their debug info don't show them.

## Builds

The prototype disc (disc ID `RELSAB`) holds 4 builds of the game. This repository builds all of them:

| Build | Executable | Description |
| --- | --- | --- |
| `DEBUG` | `files/ratsgc_d.elf` | Unoptimized, with asserts, debug menus, and full debug info |
| `RELEASE` | `files/ratsgc_r.elf` | Optimized, with asserts and debug menus. Built from the `RT_First_Playable` branch, with prototype Wii controller support |
| `MASTERDEBUG` | `files/ratsgc_md.elf` | `MASTER` with debug info for all of its code, plus a few development features |
| `MASTER` | `files/ratsgc_m.elf` | Optimized for size, with no debug features and debug info for only part of its code |

## Dependencies

### Windows

On Windows, it's **highly recommended** to use native tooling. WSL or msys2 are **not** required.  
When running under WSL, [objdiff](#diffing) is unable to get filesystem notifications for automatic rebuilds.

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
  - Also available from the [Windows Store](https://apps.microsoft.com/store/detail/python-311/9NRWMJP3717K).
- Download [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`.
  - Quick install via pip: `pip install ninja`

### macOS

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages):

  ```sh
  brew install ninja
  ```

- Install [wine-crossover](https://github.com/Gcenx/homebrew-wine):

  ```sh
  brew install --cask --no-quarantine gcenx/wine/wine-crossover
  ```

After OS upgrades, if macOS complains about `Wine Crossover.app` being unverified, you can unquarantine it using:

```sh
sudo xattr -rd com.apple.quarantine '/Applications/Wine Crossover.app'
```

### Linux

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages).
- For non-x86(_64) platforms: Install wine from your package manager.
  - For x86(_64), [wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

## Building

- Clone the repository:

  ```sh
  git clone https://github.com/seilc/rat.git
  ```

- Using [Dolphin Emulator](https://dolphin-emu.org/), extract your game to `orig/RELSAB`.
![](assets/dolphin-extract.png)
  - To save space, the only necessary files are the following. Any others can be deleted.
    - `files/ratsgc_d.elf`
    - `files/ratsgc_m.elf`
    - `files/ratsgc_md.elf`
    - `files/ratsgc_r.elf`
- Configure:

  ```sh
  python configure.py -v DEBUG
  ```

  Replace `DEBUG` with `RELEASE`, `MASTERDEBUG`, or `MASTER` to build another one.

- Build:

  ```sh
  ninja
  ```

  The game's executable is written to `build/<BUILD>/`, such as `build/DEBUG/ratsgc_d.dol`.

## Running

To run a build, copy its executable over `sys/main.dol` in a full extracted copy of the disc, then open that file in Dolphin.

The `RELEASE` build was made for a prototype Wii controller, but it also reads a GameCube controller. It only does so when all 4 controller ports have a controller, otherwise it ignores the controller and crashes on the loading screen. In Dolphin, set every port to Standard Controller (Options > Controller Settings).

### Memory

The `DEBUG` and `RELEASE` builds need more memory than a retail GameCube has. Set the memory size to 35 MB in two places:

1. Dolphin's memory override. Right-click the game in Dolphin, open Properties > Game Config > Editor, and add this to the User Config:

   ```ini
   [Core]
   RAMOverrideEnable = True
   MEM1Size = 36700160
   ```

2. The disc's memory size. Write the bytes `02 30 00 00` at offset 4 of `sys/bi2.bin`. The game takes its memory size from this file, not from Dolphin's setting.

Don't use more memory than this. From 36 MB up, Dolphin shows some textures and text as noise.

### Debug overlay

In the `DEBUG` and `RELEASE` builds, press Z+Start to show the debug overlay. If you set `ShowMenuOnBoot = 1` in `files/rats.ini`, map your controller to both port 1 and port 2 in Dolphin first. With port 1 alone, Z+Start then turns the player's controls off and on instead of showing the overlay.

## Code style

The game code is formatted by hand, not with clang-format. The `DEBUG` build records which source line each piece of code came from, and the layout follows it wherever it can. Some code looks inconsistent because of that, on purpose:

- **Two statements on one line.** The original had them on one line.
  ```cpp
  if (m->asset->bezIndex != 1) return; if (m->spl) return;
  ```
- **No blank line where you'd expect one.** The original had none there, between statements or between functions.
  ```cpp
      xMovePoint* previousOption;
      xASSERT_L(218, m);
  ```
  ```cpp
  }
  void xMat3x3RotY(xMat3x3* m, F32 t)
  ```
- **Very long lines.** A statement the original kept on one line stays on one line.
  ```cpp
  AramMgr[segIndex].pAramAddress = AramMgr[blockIndex].pAramAddress + AramMgr[blockIndex].uAllocByteCount;
  ```
- **Wrapped calls.** A call breaks across lines where the original's line numbers leave room for it.
  ```cpp
  pre_render_buckets<ptank_pool__color_mat>(buckets[PGT_COLOR_MAT],
                                            buckets[PGT_COLOR_MAT] + buckets_size[PGT_COLOR_MAT], dt);
  ```
- **Braces on some one-statement bodies but not others.** Where the original's line numbers show whether a body had braces, the code follows them, so one file can have both forms.
  ```cpp
  if (coll->flags & k_HIT_CALC_TOHIT)
      xMat3x3RMulVec(&coll->tohit, mat, &coll->tohit);
  ```
- **Two ways to write `else if`.** Some code puts `} else if (...) {` on one line, and some breaks the line after the `}`. The original's line numbers decide it where they can.
  ```cpp
  }
  else if (ctilt > itilt) {
  ```
- **Assert conditions** are spelled exactly as the original assert messages show them.
  ```cpp
  xASSERT_FMT_L(142, 0==xSTFindAsset(assetID, NULL), "movie assets should NOT be in memory %X", assetID);
  ```

Please don't run an auto-formatter over the C/C++ source. New code that has no line information to follow uses 4-space indents, puts function braces on their own line, and keeps control-statement braces on the same line.

## Source markers

The disc's map files list every function the linker deadstripped as `UNUSED`, and the `DEBUG` build's debug info still describes most of them. The game's source declares each one, but gives it a body only where the body changes the built game, like a string kept in its original place. The RenderWare and Dolphin files in `src/rwsdk` and `src/dolphin` keep the code of most of their deadstripped functions, with no marker.

Comments in the source mark what the original binaries don't fully show:

| Comment | Meaning |
|---|---|
| `// UNUSED` after a declaration | The function or variable was deadstripped. |
| `// UNUSED (code from RotU GC)` above a body, or after a variable | Deadstripped code that another Heavy Iron game kept. The comment names those games, newest first. |
| `// UNUSED (reconstruction)` above a body, or after a variable | Our own version of deadstripped code. Its size and debug info match the original exactly, where the map files and debug info have them. |
| `// GUESSED NAME` | A name we chose, because no binary or debug info gives it. `// GUESSED NAMES` on a line of its own covers the lines below it. |
| `// FAKEMATCH: <kinds>` | Code written only to make the build match, which Heavy Iron most likely didn't write. The kinds say which part. |

## Diffing

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set `Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source files, headers, `configure.py`, `splits.txt` or `symbols.txt`.

![](assets/objdiff.png)

## Credits

**[@bluisblu](https://github.com/bluisblu)** -
Matching `iAnim.cpp`, cleaning up includes.

**[@encounter](https://github.com/encounter)** -
Creating [decomp-toolkit](https://github.com/encounter/decomp-toolkit), [dtk-template](https://github.com/encounter/dtk-template), and [objdiff](https://github.com/encounter/objdiff).
