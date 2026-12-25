# GTA-CE

A top-down open-world game for the TI-84 Plus CE and CE-T, written in C. It is
inspired by the early top-down GTA games. The code, map and art are original; it
uses no Rockstar source, assets or map data.

## Status

Phase 1. You can walk around a small test town. It builds and its host tests pass,
but **it has not been run on a calculator yet**.

| Phase | Goal | State |
|---|---|---|
| 0 | Research, architecture, memory budget | Done |
| 1 | Tile renderer, walking player, camera, collision | Built, needs a calculator test |
| 2 | Chunked world larger than RAM holds | Not started |
| 3 | Vehicles | Not started |
| 4 | NPCs and simulation budget | Not started |
| 5 | Missions and saves | Not started |
| 6 | Profiling, optimisation, polish | Not started |

- [ARCHITECTURE.md](ARCHITECTURE.md): environment, design, project layout, risks
- [MEMORY.md](MEMORY.md): memory map and byte budget

## Setup

1. Install the [CE C/C++ toolchain v15.0](https://github.com/CE-Programming/toolchain/releases/tag/v15.0)
   in a path without spaces.
2. Put its `bin` directory on `PATH`, for example `export PATH="$HOME/CEdev/bin:$PATH"`.
3. Run `sh tools/check-env.sh`. Every line should start with `ok`.

To run the game later, the calculator or emulator also needs the
[CE libraries v15.0](https://github.com/CE-Programming/libraries/releases/tag/v15.0)
(`clibs.8xg`). Emulation uses [CEmu](https://github.com/CE-Programming/CEmu/releases)
and a ROM dumped from a calculator you own. ROMs must not be committed here.
