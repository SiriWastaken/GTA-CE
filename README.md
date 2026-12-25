# GTA-CE

A top-down open-world game for the TI-84 Plus CE and CE-T, written in C. It is
inspired by the early top-down GTA games. The code, map and art are original; it
uses no Rockstar source, assets or map data.

## Status

You can walk and drive around a city of 256×256 tiles, with people and traffic. There
are no missions and no saves yet.

| Phase | Goal | State |
|---|---|---|
| 0 | Research, architecture, memory budget | Done |
| 1 | Tile renderer, walking player, camera, collision | Done, run on a CE-T Python Edition |
| 2 | Chunked world larger than RAM holds | Built, run in an emulator only |
| 3 | Vehicles | Built, run in an emulator only |
| 4 | People, traffic and simulation budget | Built, run in an emulator only |
| 5 | Missions and saves | Not started |
| 6 | Profiling, optimisation, polish | Not started |

- [ARCHITECTURE.md](ARCHITECTURE.md): environment, design, project layout, risks
- [MEMORY.md](MEMORY.md): memory map and byte budget

## Setup

1. Install the [CE C/C++ toolchain v15.0](https://github.com/CE-Programming/toolchain/releases/tag/v15.0)
   in a path without spaces.
2. Put its `bin` directory on `PATH`, for example `export PATH="$HOME/CEdev/bin:$PATH"`.
3. Run `sh tools/check-env.sh`. Every line should start with `ok`.

## Build and test

```sh
make            # builds bin/GTACE.8xp and checks its size
make check      # runs the tests on this computer
```

Run `make clean` if a change does not seem to be picked up.

## Play

The calculator needs the
[CE libraries v15.0](https://github.com/CE-Programming/libraries/releases/tag/v15.0)
(`clibs.8xg`). Send `bin/GTACE.8xp` with TI Connect CE and start
`GTACE` the way you start other native programs, for example from a shell like Cesium. On OS 5.5
and later, native programs also need
[arTIfiCE](https://github.com/YvanTT/arTIfiCE/releases).

| Key | Action |
|---|---|
| Arrows | Walk, two at once for diagonals |
| Clear | Quit |

The bar at the bottom shows, averaged over 16 frames, the time to draw the map
tiles, the time to draw the whole frame, and frames per second. Neither time
includes waiting for the screen.

## Changing the art and map

- `tools/make_art.py` draws the PNGs in `src/gfx`. Run it after editing it.
- `assets/maps/test.csv` holds the tile numbers listed in `src/world.h`.
