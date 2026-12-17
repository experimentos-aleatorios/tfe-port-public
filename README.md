# The Fifth Element — Native Linux Port

Native 32-bit **Linux** (ILP32 / SDL2) port of *The Fifth Element* (PC, 1998, Kalisto Entertainment), compiled directly from the [tfe-decomp-public](https://github.com/experimentos-aleatorios/tfe-decomp-public) decompilation sources.

> **Platform:** This is a **Linux port** (32-bit x86 / `-m32` on x86-64 Linux with SDL2). Windows and macOS are not targeted.
>
> **Copyright notice:** Original game executables, disc images, FMV cutscenes, audio tracks, and level data (`PC.EXE`, `MAP0`–`MAP5`, `MOVIES/`, `music/`, `WAV/`) are **not** included. Supply your own legally obtained copy of the 1998 PC release to build and play.

## Features

- **Native Linux SDL2 video & input** (`src/hal/hal_sdl2.c`, `src/hal/hal_ddraw.c`) — windowed/scaled rendering, keyboard input, and optional Hor+ 16:9 widescreen expansion (`--aspect 16:9`).
- **Complete software 2D/3D rasterizer** (`m32/semantic/s_sw_rast.c`) — Gouraud-shaded and flat-lit textured 3D triangles, clipping, and optional perspective-correct texturing (`--no-jiggly`).
- **Smooth monitor-synced interpolation** (`m32/compat/tfe_smooth.c`) — `--smooth` interpolates 3D rendering to monitor refresh while keeping the authentic 23.8 Hz simulation tick.
- **Native SDL2 audio & Redbook CD music** (`src/hal/hal_audio.c`, `m32/compat/tfe_ps1_audio.c`) — multi-voice DirectSound software mixer, streaming CD audio WAV playback (`music/track02.wav`–`track09.wav`), and optional `--ps1-audio` restoration of SFX missing from the retail PC release.
- **Native FMV AVI playback** (`src/hal/hal_video.c`, `m32/tools/tfe_avi_stream.py`) — Indeo 5 + MS-ADPCM cutscene decoding via GStreamer/libav.

## Repository Layout

- `include/` — HAL header (`tfe_hal.h`).
- `src/hal/` — Linux SDL2 video, DirectDraw, audio, and FMV video HAL implementation.
- `m32/compat/` — Win32/DirectX compatibility shim, entry point, smooth interpolation, PS1 audio helper, cheats, and headers.
- `m32/overrides/` — Minimal platform overrides for specific upstream decompiled units.
- `m32/semantic/` — Semantic C implementations of remaining gameplay/3D renderer modules and the software rasterizer.
- `m32/data/` — CRT VA-to-symbol mapping table (`crt_symbols.tsv`).
- `m32/tools/` — Build-time data/symbol generators (`extract_data.py`, `gen_syms.py`, `peimg_lite.py`) and the FMV decoder helper (`tfe_avi_stream.py`).
- `Makefile` — Top-level build, debug, smoke-test, and clean targets.

## Prerequisites (Linux)

- 32-bit GCC / G++ (`gcc-multilib`, `g++-multilib` on x86-64 Linux)
- 32-bit SDL2 runtime & headers (`libsdl2-dev` + `libsdl2-2.0-0:i386` / `/usr/lib/i386-linux-gnu/libSDL2-2.0.so.0`)
- `python3`, `make`, `binutils` (`ar`, `nm`)
- Optional (for FMV cutscenes): GStreamer + `gst-libav` (`avdec_indeo5`, `avdec_adpcm_ms`)
- A checkout of [tfe-decomp-public](https://github.com/experimentos-aleatorios/tfe-decomp-public) placed alongside this repo (`../tfe-decomp-public`), or specified via `UPSTREAM_DIR=/path/to/tfe-decomp-public`
- Your extracted PC game data directory (`GAME_DIR=/path/to/game` containing `PC.EXE`, `MAP0`–`MAP5`, `WAV/`, `MOVIES/`, `music/`, etc.)

## Building

```sh
# Release build -> m32/build/tfe
GAME_DIR=/path/to/game make -j$(nproc)

# Build and run headless smoke test
GAME_DIR=/path/to/game make smoke

# Debug build (DWARF symbols) -> m32/build/tfe_dbg
GAME_DIR=/path/to/game make debug -j$(nproc)

# Custom decomp checkout path
UPSTREAM_DIR=/path/to/tfe-decomp-public GAME_DIR=/path/to/game make -j$(nproc)

# Clean all build artifacts and extracted section blobs
make clean
```

## Running

```sh
# Standard 4:3 windowed launch
./m32/build/tfe --play --game-dir /path/to/game --scale 2

# Widescreen 16:9 + smooth interpolation + perspective-correct textures + restored PS1 SFX
./m32/build/tfe --play --game-dir /path/to/game --scale 2 --aspect 16:9 --smooth --no-jiggly --ps1-audio

# Testing cheats (invincibility, stage select, weapons, items)
./m32/build/tfe --play --game-dir /path/to/game --scale 2 --cheats
```

### Common Command-Line Options

- `--play` — Launch interactive windowed gameplay.
- `--game-dir DIR` — Path to your extracted game data directory (`PC.EXE`, `MAP0`–`MAP5`, `WAV/`, `MOVIES/`, `music/`).
- `--scale N` — Integer window scale factor.
- `--aspect 16:9` — Enable Hor+ widescreen 3D expansion (2D menus/HUD/FMVs remain centered in 4:3).
- `--smooth` — Monitor-synced 3D interpolation.
- `--no-jiggly` — Perspective-correct software texture mapping.
- `--ps1-audio` — Restore retail-missing PC SFX from embedded PS1 VAGp banks.
- `--no-fmv` / `--play-fmv` — Disable or enable AVI cutscene playback.
- `--cheats` / `--invincible` / `--stage-select` / `--stage N` / `--weapons` / `--items` — Testing options.
- `--smoke` / `--headless` — Headless self-test and automated boot options.
- `--help` — Print all supported options.
