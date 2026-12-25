# GTA-CE architecture

The design was approved on 2026-12-25. Everything described here is built unless a
section says otherwise. Phases 1 to 4 (streamed city, walking, cars, people, traffic)
have run on a calculator. Police, weapons, missions, shops and saves have only run in an
emulator.

Figures carry one of three labels:

- **Measured**: produced by a tool on the development machine, or read off the
  calculator where it says so.
- **Documented**: stated by the toolchain, its source, or WikiTI.
- **Estimated**: calculated here, and to be replaced by a measurement.

## 1. Development environment

| Item | Found | Label |
|---|---|---|
| Toolchain | CE C/C++ toolchain v15.0, the latest release when checked on 2026-12-24 | Measured |
| Compiler | ez80-clang 19.1.0, 24-bit `int` and pointers | Measured |
| Assembler and linker | GNU binutils for Z80 (`z80-none-elf-as`, `-ld`), with LTO on by default | Measured |
| Asset tools | `convimg` for sprites, tilesets and palettes; `convbin` for AppVars and programs | Measured |
| Emulator | CEmu's core in our own runner, `tools/emu`, without a calculator ROM | Measured |
| Test calculator | TI-84 Plus CE-T Python Edition, OS 5.8.2, arTIfiCE and CE libraries installed | Reported by its owner |

### Libraries

| Library | Used for |
|---|---|
| `graphx` | Sprites, text and double buffering |
| `keypadc` | Reading the key matrix directly, including several keys at once |
| `fileioc` | The saved game |
| `sys/timers.h`, `time.h` | 32,768 Hz frame clock |
| `compression.h` | ZX0, ZX7 and LZ4 decompression, only if map size requires it |

All three load through LibLoad, so players need the CE libraries on the
calculator. That is the normal arrangement for CE games.

### Build and debugging

- `make` builds `bin/NAME.8xp` and a `.map` file. `make debug` turns off LTO and
  enables `dbg_printf`, watchpoints and assertions in CEmu.
- Run `make clean` when switching between the two. In our test, `make debug` after
  `make` answered "Nothing to be done" and left the release binary in place.
- macOS ships GNU Make 3.81, which can miss edits made within the same second as
  the last build. A clean build avoids this too.
- The linker prints `.note.GNU-stack` warnings for the toolchain's own files.
  They also appear for the toolchain's own examples.

## 2. Hardware facts that shape the design

| Fact | Consequence | Label |
|---|---|---|
| eZ80 at 48 MHz, no data cache for RAM | Memory traffic sets the frame rate | Documented |
| RAM read costs 4 cycles, write costs 2 | Copying pixels is the main expense | Documented |
| No floating-point hardware | Fixed-point arithmetic throughout | Documented |
| 320×240 LCD, 8bpp palette mode, 153,600 bytes of VRAM | Exactly two 8bpp buffers | Documented |
| Archive is memory-mapped and readable by pointer | Map data can be read in place | Documented |
| Programs cannot write flash directly | Saves go through the OS | Documented |

### Flash speed depends on the calculator's age

| Revision | Flash read cost |
|---|---|
| Before M (parallel flash) | 9 cycles in our programs; the toolchain startup code lowers the OS setting |
| M and later, from 2019 (serial flash, 8 KB cache) | 2 to 3 cycles on a hit, about 195 to 201 on a miss |

Code that is fast on one can be slow on the other. Pixels drawn every frame
therefore live in RAM, where the cost is the same on both. Both kinds should be
tested before release. The Python Edition came out after 2019, so our test
calculator is almost certainly the serial kind. That is an inference: the revision
letter has not been checked, and parallel flash is untested.

## 3. Design

### 3.1 Modules

```text
main ── input, menu, save
  ├──── game ──── player, police, mission, shops, crates
  │                 └── shots, wanted, traffic, npc, vehicle ── world ── storage
  └──── render ── hud, sprites, and all of the above (read only)
```

| Module | Purpose |
|---|---|
| `input` | Turns key state into game actions |
| `storage` | Finds, validates and reads the map AppVars |
| `world` | Chunk pool, tile lookup, collision with tiles |
| `vehicle` | Car pool, handling, collision of cars |
| `npc` | Pool of people and their states |
| `traffic` | Drives the cars that have a driver, parks new ones |
| `spawn` | Picks places just off screen; decides what is on screen or too far away |
| `player` | Walking, driving, weapons, health, money |
| `shots` | Bullets, rockets, flames, explosions, burning cars and bombs |
| `wanted` | How much the police want the player |
| `police` | What officers and police cars do, roadblocks, arrests |
| `mission` | Runs the mission table and the frenzy |
| `shops`, `crates` | Spray, bomb and sale shops; things to pick up |
| `message` | The one line of text at the top |
| `game` | Runs one step of everything, in order; wasted, busted, respawn |
| `save` | Reads and writes the saved game |
| `menu`, `hud` | Title, pause and map screens; status bar and messages |
| `sprites` | Makes the car and shirt colours at startup |
| `render` | Camera, tiles, sprites, HUD |

Only `render`, `hud`, `menu` and `sprites` use `graphx.h`, only `input` uses `keypadc.h`
and only `save` uses `fileioc.h`. The rest can be compiled and tested on the host. `traffic` also reads the player's
position, to stop for them.

### 3.2 Ownership and state

- Each module owns its pools as `static` data in one `.c` file. Other modules use
  functions, never `extern` variables.
- Static storage is preferred over one large context struct. The eZ80's indexed
  addressing only reaches 128 bytes either side of the pointer, so a large struct
  needs extra arithmetic for most fields.
- Lasting references between entities are slot numbers: `player.vehicle`, and the car and
  person of the current mission. A slot is not recycled while its driver is the player or
  while it is marked `special` for a mission.
- There is no `malloc` or `free` in our code. Pools are sized at link time, and the
  linker rejects a build that exceeds the BSS region.
- The stack is about 4 KB. No local array may exceed 64 bytes.

### 3.3 Coordinates

World positions are signed 24-bit integers in 1/256 pixel.

- The world is 4,096 pixels wide, which is 2^20 units. The type holds up
  to 2^23, leaving room for a world eight times wider.
- 24 bits is the CPU's native width; 16-bit and 32-bit values are slower.
- Multiplying two such values overflows. Only small factors, such as a speed and a
  sine table entry, may be multiplied, and the code must state their range.

### 3.4 World format

| Item | Value |
|---|---|
| Tile | 16×16 pixels, one byte |
| Chunk | 16×16 tiles, 256 bytes, 256×256 pixels |
| First full world | 16×16 chunks, 65,536 bytes of tiles |
| Chunk ID | One byte, `cy << 4 \| cx` |

Tile numbers are ordered so that everything from water up is solid, which makes the
collision test one comparison. Each road lane has its own tile number that gives its
direction, so traffic needs no separate road map.

16×16-tile chunks are small enough to load in one step and large enough that a
224-pixel-high view never spans more than two vertically. Smaller 8×8 chunks would
need more loads and headers. 32×32 chunks would need about four times the RAM.

### 3.5 Chunk streaming

The brief suggests LRU eviction. **This design does not use it.** The player moves
continuously, so the chunks needed are always a square around them, and a chunk's
coordinates can choose its slot directly:

```text
slot = (cy & 3) << 2 | (cx & 3)        16 slots × 256 bytes = 4,096 bytes
```

Any four consecutive values of `cx` have different `cx & 3`, and the same holds
for `cy`. The 3×3 square around the player therefore never maps two chunks to one
slot. Lookup is a mask and a tag comparison, with no search, timestamps or list.
LRU would need all of those to reach the same result.

When the player enters a new chunk, `world_center` compares the ID of each slot in the
3×3 square with the chunk that belongs there, and copies it from its AppVar if they
differ. Reading a tile that is not loaded, or outside the map, gives water, which is
solid.

Tags must be set to an invalid value at startup. BSS starts as zeros, which would
otherwise look like chunk (0, 0) already being loaded.

Eviction is simply overwriting a slot. A straight crossing loads at most three
chunks and a diagonal one at most five. The fourth row and column hold the chunks
just left, so stepping back and forth over a border loads nothing.

A load copies 256 bytes. No frame-time spike was visible in the emulator while driving
across borders, so loads are not spread over several frames.

### 3.6 Is streaming necessary?

Not strictly, at first. The archive is memory-mapped, so an uncompressed 64 KB map
could be read in place with no chunk pool. The pool is still worth 4 KB because it:

- allows compression per chunk, so the city can outgrow its raw size;
- gives persistent changes, such as an opened gate, a writable copy;
- makes collision lookups cost the same on every hardware revision;
- limits exposure to AppVar pointers, which become invalid when variables move.

Chunks are stored raw. Compression is worth adding only if a larger city needs it.

### 3.7 Map storage

The map is split into four district AppVars, `GTAMAP0` to `GTAMAP3`, of 8×8 chunks. One
AppVar cannot hold it, because its size is a 16-bit number.

```text
"GTMP"   4 bytes
version  1 byte, now 2
district 1 byte
chunks   64 × 256 bytes of tiles, row by row
```

That is 16,390 bytes each. An earlier plan had a directory and spawn records. Neither
is needed: chunks all have the same size, and spawn places follow from the tiles.

`storage` looks the files up once with `os_GetAppVarData` and keeps the pointers, which
stay valid because nothing creates or moves variables while the game runs. The game only
saves on its way out, when the map is no longer needed. A missing or wrong file gives a readable message and a clean exit.

`tools/make_city.py` generates the city from a fixed seed. It also places the shops,
hospitals, police stations, phones, mission spots and crates and writes them to
`src/gfx/places.h`, which is compiled into the program. Map and program therefore belong
together, and the version number changes when the map does.

### 3.8 Persistent state

Chunk slots are disposable copies and are never written back. What lasts is kept by its
owner instead: `crates` counts down until a taken crate is back, `mission` has one bit per
finished mission. An earlier plan had a 2 KB store with flags per chunk. Nothing needs
it, so it was not built.

### 3.9 Rendering

Use `graphx` in 8bpp mode with two full buffers and redraw the whole play area each
frame. The play area is 320×224, with a 16-pixel HUD strip redrawn only on change,
once per buffer.

Scrolling the previous frame and drawing only the new edge sounds cheaper, but it
is not on this hardware. Shifting a pixel is one RAM read and one RAM write, the
same as copying it from a tile in RAM. It would also need the previous sprites
erased, and it complicates double buffering.

A single buffer would free 76,800 bytes but show tearing and flicker.

`gfx_Tilemap` took 25.3 ms per frame on the calculator. It runs about 19 bytes of code
for each 16-pixel line of a tile, and each byte costs 4 cycles to fetch. Our own
`src/tile_row.S` needs 7 bytes per line and takes about 15 ms. It borrows the stack pointer, which is safe because interrupts
stay off for the whole program. The host test uses a C stand-in to check that
the view has no gaps at any camera position; the assembly itself is checked by looking at
emulator screenshots.

`render` keeps the visible tile numbers in a 21×15 view map, filled only when the camera
crosses a tile boundary.

### 3.10 Frame budget

Target: 30 frames per second, or 33.3 ms. Minimum acceptable: 20.

| | Phase 1 | Phase 4 | Now, quiet street | Now, fight at level 4 |
|---|---|---|---|---|
| Where | calculator | calculator | emulator | emulator |
| Drawing | 26.4 ms | 18.7 ms | 20 to 22 ms | 22 to 27 ms |
| Simulation | not shown | 1.7 ms | 5 to 6 ms | 8 to 22 ms per frame |
| Frames per second | 30 | 30 | 29 to 30 | 20 to 30 |

All **measured**. In Phase 1 the emulator and the calculator agreed within 0.1 ms, which is
why we use it for speed. The 30 fps is a limit set by the simulation clock.

Once a frame takes longer than 33.3 ms, the next one runs two simulation steps, so the
simulation time doubles as well. That is why the last column jumps. The game keeps its
speed down to 15 fps.

The first version ran at 12 fps while the flame thrower fired. The profiler in
`tools/emu` showed the time went into checking every flame against every person. Flames now
check every second step, and range checks use one unsigned comparison per axis.

### 3.11 Main loop

```text
read keys → update simulation → load chunks if needed → draw → swap
```

The simulation runs in fixed steps of 1/30 second, timed by the 32,768 Hz clock. If
drawing falls behind, at most two steps run per frame and the game slows down after
that. This keeps vehicle physics repeatable and prevents a runaway backlog.

Swapping comes last because `gfx_SwapDraw` does not wait. The next drawing call
does, so input and simulation use time that would otherwise be spent waiting.

### 3.12 Cars, people and the simulation budget

Fixed pools of 16 cars and 30 people exist only near the player. Every step tries one
random tile in a ring just off screen, and puts a parked car, a driving car or a person
there if the tile suits one. Ordinary traffic and
walkers leave 5 car slots and 10 person slots free for police, missions and drivers thrown
out of their cars. They are removed at 248 pixels from the view's centre, just
inside the area that is certain to be loaded. A car you leave far behind is gone.

**Handling.** A car has a speed it wants along its heading and a real velocity, and each
step the velocity closes part of the gap, `grip / 8`. High grip follows the wheels; low
grip slides. One table row per kind sets top speed, acceleration, brakes, turning and
grip. A full tyre model would cost more and is hard to notice from above.

**Traffic** moves 2 pixels per step, so it passes exactly through tile centres. It only
makes decisions there: a lane tile sets its direction, and at a junction it picks a
turn. It stops for cars and people ahead. Two cars waiting for each other give up after
3 seconds and squeeze past. A car that is rammed loses its driver and becomes a wreck
that others queue behind until the player moves away.

**People** have the states walk, wait, flee and down. Walkers keep to pavements and
crossings. A punch or a fast car near them makes them flee, over grass and roads too.

**Budget.** Work is spread out in two ways:

- People off screen take turns, a quarter of them each step, so they move at quarter
  speed where nobody can see it.
- Traffic moves every step, but looks ahead only every fourth step.

Collisions check all pairs near a point. With 46 entities a spatial index is not
justified yet. In quiet streets a step takes about 5 ms in the emulator.

### 3.13 Saving

The save is a 14-byte AppVar, `GTASAVE`, with a version, a checksum and limits that are
checked on loading. It is written as `GTASAVEN` first. Only then is the old one deleted and
the new one renamed, so an interrupted save cannot destroy the only copy; loading looks at
both names.

Saving happens only on SAVE AND QUIT, after `graphx` has ended. An earlier plan was to save
during play and restore the screen after a garbage collection. Saving last avoids that:
the screen is already normal and no map pointer is used afterwards. If the archive has no room without a collection, the save stays in RAM, where a
RAM reset deletes it.

### 3.14 Police and the wanted level

`wanted` holds one number, heat, that crimes raise. Four limits turn it into a level. Out
of sight of all police for 15 seconds, it drops to the level below.

| Level | Officers | Cars | Also |
|---|---|---|---|
| 1 | 1 | 1 | Chase and arrest |
| 2 | 2 | 2 | Shoot |
| 3 | 3 | 3 | Roadblocks |
| 4 | 5 | 4 | Shoot most often |

These are the numbers sent. Officers who get out of cars come on top, up to 8 in all.

Police use the slots and the movement of ordinary people and cars. An officer walks from
tile to tile, choosing the open way nearest to the player. That is not path finding, so a
long wall can hold them up; it costs four tile lookups per tile. A police car follows lanes
like traffic, but turns towards the player at junctions. Within 90 pixels it leaves the
lane and drives straight at the player with the same physics as the player's car. If it is
stuck, it reverses, and in the end the officer gets out.

An arrest takes 12 steps in a row of touching a player who is on foot or in a car that
hardly moves.

### 3.15 Weapons and explosions

16 shots and 4 explosions, in fixed pools. A shot moves in several short parts per step so it
cannot jump over a person. A car at 100 damage burns, then explodes, which hurts people and
cars nearby.

### 3.16 Missions

One constant table, `script` in `src/mission.c`, holds all missions as rows of task, place,
argument, time limit and text. There are eight tasks: go, get a car, deliver it, kill,
destroy, rampage, lose the police, and end. A mission is a few rows, so new ones need no
code. The table is checked by a test that plays all of them.

### 3.17 Interfaces and costs

The headers in `src/` document each function. [MEMORY.md](MEMORY.md) has the sizes.

| Subsystem | Main performance concern |
|---|---|
| `input` | None expected |
| `storage` | Flash reads on chunk load |
| `world` | Tile lookups during collision |
| `vehicle`, `npc`, `traffic`, `police` | Number of entities near each other |
| `shots` | Every shot looks for people and cars several times per step |
| `hud` | Large text; the bar is only redrawn when a value changes |
| `mission`, `shops`, `crates`, `wanted`, `save`, `menu` | None |
| `render` | Pixel copying |

## 4. Project structure

```text
GTA-CE/
├── makefile
├── README.md  ARCHITECTURE.md  MEMORY.md
├── src/                  the modules listed in 3.1, and tile_row.S
│   └── gfx/              convimg.yaml and PNGs
├── tests/                host tests, with fakes for the calculator headers
└── tools/                environment and size checks, art and city generators
    └── emu/              emulator runner
```

## 5. Other decisions

### Program, not flash application

The toolchain can also build a flash application (`.8ek`), whose code runs from the
archive and leaves more RAM free. We start with a normal program (`.8xp`) because
that is the toolchain's default path and is simple to transfer. Reconsider if the
program image passes 56 KB. Signing, installation on current OS versions and code
speed on older parallel-flash units would all need checking first.

### C first, assembly by exception

Assembly is allowed only for a loop that profiling identifies, with the C version
kept for comparison and testing. `src/tile_row.S` is the only case so far.

### No scripting VM

Missions are constant C tables. MiniJVM-CE stays a separate project.

## 6. Testing

| Level | Covers |
|---|---|
| Host tests, `make check` | Tiles, collision, driving, police, missions, saves, and random games with checks on every person and car after every step |
| Build check | Program image and BSS size against the budget |
| Both compared, `make same` | 24-bit overflows, compiler bugs |
| Emulator, `make emu` | The real program and libraries, screenshots, frame times, clean exit |
| Calculator | Real speed, the OS, long sessions |

The emulator runner has no calculator ROM. It imitates the few ROM routines we call, so
it cannot show problems between the game and the real OS. This matters most for saving,
where creating, archiving and deleting variables are all imitated.

Desktop `int` is 32 bits, so a host test cannot reveal a 24-bit overflow. `make same`
covers that: it builds the simulation for this computer and for the calculator, plays the
same 3,600 steps on both, and compares checksums of every entity. Then it plays all
missions, shops and crates on both. It was written after a
compiler bug showed up only on the calculator side. ez80-clang 19.1.0 started a counter in
`npc_hit` at 5 instead of 0, so every hit paid as five; the function has a comment.

A feature is called working only after it has run in the emulator or on a
calculator. Frame-rate claims say which of the two they come from.

## 7. Technical risks

| Risk | Effect | Response |
|---|---|---|
| Calculator runs need a person | Slow feedback on real hardware | Host tests, emulator, timings on screen |
| Tile and sprite art outgrows RAM | BSS overflow | Cap the tileset at 96; swap tilesets by district, with only shared tiles near borders; draw rare sprites from flash |
| Rotated vehicle sprites are large | 16 headings of one car take 5,224 bytes | One shape in several paint colours; flip headings if more shapes are needed |
| Free user RAM varies | Program will not start | Keep the image under 56 KB and document the free RAM needed |
| AppVar pointer goes stale | Crash or corrupt map | Only `storage` holds pointers, and saving happens after the last use |

### OS compatibility

TI blocked native programs from OS 5.5 onward. On those versions players need the
community tool [arTIfiCE](https://github.com/YvanTT/arTIfiCE/releases): its authors
recommend v2.1 for OS 5.8.4 and earlier, and v3 only for 5.8.5. A future OS update
could close this again, so the README must tell players to check before updating.

## 8. Next

1. Run Phase 5 on the calculator, saving first.
2. If fights are too slow there, speed up `vehicle_near` and `npc_hit`, the two largest
   parts of the simulation.

Left out of what the 1997 game had: sound, trains, motorbikes, ambulances and fire engines,
several cities, and burnt-out wrecks.

## Sources

- Toolchain v15.0 headers, makefile, linker script, startup code and `graphx` source
- [Toolchain hardware overview](https://ce-programming.github.io/toolchain/static/hardware.html)
  and [FAQ](https://ce-programming.github.io/toolchain/static/faq.html)
- WikiTI: [wait states](https://wikiti.brandonw.net/index.php?title=84PCE:Wait_States),
  [flash controller](https://wikiti.brandonw.net/index.php?title=84PCE:Ports:1000),
  [LCD controller](https://wikiti.brandonw.net/index.php?title=84PCE:Ports:4000)
- [arTIfiCE releases](https://github.com/YvanTT/arTIfiCE/releases)
