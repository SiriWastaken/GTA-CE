# GTA-CE

A top-down open-world game for the TI-84 Plus CE and CE-T, written in C. It is
inspired by the early top-down GTA games. The code, map and art are original; it
uses no Rockstar source, assets or map data.

## Status

A city of 256×256 tiles with people, traffic, police, weapons, shops, ten phone
missions and a saved game. The police, missions and saves have not been on a real
calculator yet.

| Phase | Goal | State |
|---|---|---|
| 0 | Research, architecture, memory budget | Done |
| 1 | Tile renderer, walking player, camera, collision | Done, run on a CE-T Python Edition |
| 2 | Chunked world larger than RAM holds | Done, run on a CE-T Python Edition |
| 3 | Vehicles | Done, run on a CE-T Python Edition |
| 4 | People, traffic and simulation budget | Done, run on a CE-T Python Edition |
| 5 | Police, weapons, missions, shops, saves | Built, run in an emulator only |
| 6 | Profiling, optimisation, polish | First round done, emulator only |

- [ARCHITECTURE.md](ARCHITECTURE.md): environment, design, project layout, risks
- [MEMORY.md](MEMORY.md): memory map and byte budget

## Setup

1. Install the [CE C/C++ toolchain v15.0](https://github.com/CE-Programming/toolchain/releases/tag/v15.0)
   in a path without spaces.
2. Put its `bin` directory on `PATH`, for example `export PATH="$HOME/CEdev/bin:$PATH"`.
3. Run `sh tools/check-env.sh`. Every line should start with `ok`.

## Build and test

```sh
make            # builds bin/GTACE.8xp and bin/GTAMAP0-3.8xv and checks the size
make -j4 check  # runs the tests on this computer
```

Run `make clean` if a change does not seem to be picked up.

There is also a small emulator that needs no calculator ROM. It downloads
[CEmu](https://github.com/CE-Programming/CEmu) and the CE libraries once:

```sh
sh tools/emu/setup.sh
make emu        # plays tools/emu/smoke.txt, screenshots go to obj/
make same       # plays one game here and in the emulator and compares them
```

## Play

The calculator needs the
[CE libraries v15.0](https://github.com/CE-Programming/libraries/releases/tag/v15.0)
(`clibs.8xg`). Send **all five files** in `bin` with TI Connect CE: `GTACE.8xp` and
`GTAMAP0.8xv` to `GTAMAP3.8xv`. Put them in the archive. Start `GTACE` the way you
start other native programs, for example from a shell like Cesium. On OS 5.5 and
later, native programs also need
[arTIfiCE](https://github.com/YvanTT/arTIfiCE/releases).

**Coming from an older build, replace all five files.** The game refuses old map
files. It needs about 72 KB of free RAM; see [MEMORY.md](MEMORY.md).

| Key | On foot | In a car |
|---|---|---|
| Up, Down | Walk | Accelerate; brake and reverse |
| Left, Right | Walk | Steer |
| 2nd or Enter | Get into the nearest car | Get out, when almost stopped |
| Alpha | Punch or shoot; hold to keep shooting | Arm the bomb, if there is one |
| Mode | Next weapon | |
| Clear | Pause: map, quit with or without saving | The same |
| Graph | Show frame times instead of the status bar | The same |

In the menus, use the arrows and Enter.

- **Goal.** Make $500,000. Everything pays: hits, wrecks, stolen cars you sell, and
  most of all missions. The multiplier (`x2`) multiplies all of it.
- **Missions.** The white arrow leads to the nearest ringing phone. Walk up to it. The
  yellow arrow then leads to the job. Each mission you finish raises the multiplier.
- **Police.** Crimes raise the wanted level, shown as caps at the bottom right. From
  level 2 they shoot, from level 3 they block roads. Stay out of their sight for 15
  seconds to lose a level, or find a bribe or a spray shop.
- **Busted** halves the multiplier. **Wasted** costs a life. Both take your weapons and
  fail the mission.
- **Shops** work by stopping a car on their sign: spray ($500, repairs the car and
  clears the wanted level), bomb ($300) and car sale. They are marked on the map.
- **Crates** hold weapons, armour, health, bribes, lives and a timed frenzy. They come
  back after two minutes.
- **Saving** happens only with SAVE AND QUIT. It keeps money, lives, multiplier and
  finished missions, not your position or weapons. There is one save: starting a new game
  and saving it replaces the old one. Clear in the pause menu also saves and quits.

## Known limits

- No sound: the calculator has no speaker.
- In a big fight at wanted level 4 the frame rate drops to 20 to 26 per second in the
  emulator, and single frames take up to 55 ms. The game itself keeps its speed.
- A car you leave far behind is gone.
- Turning the calculator off or resetting it during play loses progress since the last save.

## Changing the art and map

- `tools/make_art.py` draws the PNGs in `src/gfx`. Run it after editing it.
- `tools/make_city.py` generates the city. `make` runs it. To see the whole map:
  `mkdir -p obj/city && python3 tools/make_city.py obj/city src/gfx/places.h map.ppm`.
