# GTA-CE architecture

The design was approved on 2026-12-25. Phases 1 to 4 are built: the streamed city,
walking, cars, people and traffic. Missions and saves (Phase 5) are still plans, and
sections about them say so. Phase 1 has run on a calculator; Phases 2 to 4 have only
run in an emulator.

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
| `fileioc` | Planned, for writing saves |
| `sys/timers.h`, `time.h` | 32,768 Hz frame clock |
| `compression.h` | ZX0, ZX7 and LZ4 decompression, only if map size requires it |

`graphx` and `keypadc` load through LibLoad, so players need the CE libraries on the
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
main ── input
  ├──── game ──── player ── traffic ── npc ── vehicle ── world ── storage
  └──── render ── sprites, and all of the above (read only)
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
| `player` | Walking, driving, punching |
| `game` | Runs one step of everything, in order |
| `sprites` | Makes the car and shirt colours at startup |
| `render` | Camera, tiles, sprites, HUD |

Only `render` includes `graphx.h` functions, and only `input` includes `keypadc.h`. The
rest can be compiled and tested on the host. `traffic` also reads the player's
position, to stop for them.

### 3.2 Ownership and state

- Each module owns its pools as `static` data in one `.c` file. Other modules use
  functions, never `extern` variables.
- Static storage is preferred over one large context struct. The eZ80's indexed
  addressing only reaches 128 bytes either side of the pointer, so a large struct
  needs extra arithmetic for most fields.
- The only lasting reference between entities is `player.vehicle`, a slot number. That
  slot cannot be recycled while its driver is the player.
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
version  1 byte
district 1 byte
chunks   64 × 256 bytes of tiles, row by row
```

That is 16,390 bytes each. An earlier plan had a directory and spawn records. Neither
is needed: chunks all have the same size, and spawn places follow from the tiles.

`storage` looks the files up once with `os_GetAppVarData` and keeps the pointers, which
stay valid because nothing creates or moves variables while the game runs. Saving will
change that. A missing or wrong file gives a readable message and a clean exit.

`tools/make_city.py` generates the city from a fixed seed.

### 3.8 Persistent state (planned)

Chunk slots are disposable copies and are never written back. Lasting changes go
in a separate 2 KB store owned by `world`:

- 4 bytes of flags per chunk (1,024 bytes) for pickups, doors and similar;
- 1,024 bytes for player, mission and parked-vehicle state.

Loading a chunk applies its flags to the fresh copy. Saving writes only this store,
so save size does not depend on how much of the city was visited.

### 3.9 Rendering

Use `graphx` in 8bpp mode with two full buffers and redraw the whole play area each
frame. The play area is 320×224, with a 16-pixel HUD strip redrawn only on change,
once per buffer.

Scrolling the previous frame and drawing only the new edge sounds cheaper, but it
is not on this hardware. Shifting a pixel is one RAM read and one RAM write, the
same as copying it from a tile in RAM. It would also need the previous sprites
erased, and it complicates double buffering.

A single buffer would free 76,800 bytes but show tearing and flicker.

`gfx_Tilemap` took 25.3 ms per frame on the calculator. Its tiles are drawn with
`LDIR`, which spends most of its time on instruction fetches. `src/tile_row.S` instead
draws one row of pixels across all visible tiles with unrolled 24-bit loads and pushes,
and takes about 15 ms. It borrows the stack pointer, which is safe because interrupts
stay off for the whole program. The C version is in the host test, which compares the
two in meaning: no gaps at any camera position.

`render` keeps the visible tile numbers in a 21×15 view map, filled only when the camera
crosses a tile boundary.

### 3.10 Frame budget

Target: 30 frames per second, or 33.3 ms. Minimum acceptable: 20.

| Work | Phase 1, calculator | Phase 1, emulator | Now, emulator |
|---|---|---|---|
| Tiles | 25.3 ms | 25.4 ms | about 15 ms |
| All drawing | 26.4 ms | 26.4 ms | 18 to 21 ms |
| Simulation | not shown | not shown | 2 to 6 ms |
| Frames per second | 30 | 30 | 29 to 30 |

All **measured**. The Phase 1 columns agree, which is why we trust the emulator for
speed. The last column still has to be confirmed on the calculator. The 30 fps is a
limit set by the simulation clock, so about 6 to 13 ms per frame is spare.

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

Fixed pools of 12 cars and 24 people exist only near the player. Every step tries one
random tile in a ring just off screen, and puts a parked car, a driving car or a person
there if the tile suits one. They are removed at 248 pixels from the view's centre, just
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

Collisions check all pairs near a point. With 36 entities a spatial index is not
justified: the whole simulation stayed at or below 6.0 ms in all emulator readings.

### 3.13 Saving (planned)

Saving writes a new AppVar, checks it, then replaces the old one, so an interrupted
save cannot destroy the only copy. It happens at chosen points such as a safe house
or on exit, never during play.

Archiving can make the OS ask to garbage-collect, which needs the normal 16-bit
screen mode and moves variables. `main` registers callbacks with
`ti_SetGCBehavior`: `render_shutdown` runs before, and `render_init` after. The
latter must also restore the palette, draw buffer and HUD. `storage` then looks up
every AppVar pointer again.

### 3.14 Interfaces and costs

The headers in `src/` document each function. [MEMORY.md](MEMORY.md) has the sizes.

| Subsystem | Main performance concern |
|---|---|
| `input` | None expected |
| `storage` | Flash reads on chunk load |
| `world` | Tile lookups during collision |
| `vehicle`, `npc`, `traffic` | Number of entities near each other |
| `render` | Pixel copying |

## 4. Proposed project structure

Directories are created when their first real file arrives.

```text
GTA-CE/
├── makefile
├── README.md  ARCHITECTURE.md  MEMORY.md
├── src/
│   ├── main.c
│   ├── config.h          pool sizes and world constants
│   ├── input.c/.h
│   ├── storage.c/.h      Phase 2
│   ├── world.c/.h
│   ├── player.c/.h
│   ├── vehicle.c/.h      Phase 3
│   ├── npc.c/.h          Phase 4
│   ├── mission.c/.h      Phase 5
│   ├── save.c/.h         Phase 5
│   ├── render.c/.h
│   └── gfx/              convimg.yaml and source PNGs
├── assets/maps/          editable map sources
├── tests/                host tests for world and game logic
└── tools/                environment check, map converter
```

## 5. Other decisions

### Program, not flash application

The toolchain can also build a flash application (`.8ek`), whose code runs from the
archive and leaves more RAM free. We start with a normal program (`.8xp`) because
that is the toolchain's default path and is simple to transfer. Reconsider if the
program image passes 48 KB. Signing, installation on current OS versions and code
speed on older parallel-flash units would all need checking first.

### C first, assembly by exception

Assembly is allowed only for a loop that profiling identifies, with the C version
kept for comparison and testing.

### No scripting VM

Missions start as constant C tables. MiniJVM-CE stays a separate project.

## 6. Testing

| Level | Covers | Needs |
|---|---|---|
| Host tests | Tile lookup, collision, and that the view has no gaps at any camera position (`make check`) | clang, available now |
| Build check | Program image and BSS size against the budget | Toolchain, available now |
| Compile-time asserts | Struct sizes and 24-bit ranges, target build only | Toolchain, available now |
| Emulator | Scripted keys and screen CRCs with `cemu-autotester` | A ROM |
| Calculator | Real speed, both flash types, long sessions | Hardware |

Desktop `int` is 32 bits, so a host test cannot reveal a 24-bit overflow.

A feature is called working only after it has run in the emulator or on a
calculator. Frame-rate claims need a real calculator.

## 7. Technical risks

| Risk | Effect | Response |
|---|---|---|
| Every run needs a person with the calculator | Slow feedback, no scripted hardware tests | Keep logic testable on the host; show timings on screen |
| Drawing is slower than estimated | Under 20 fps | Measure first in Phase 1; then shrink the play area or write an assembly tile loop |
| Tile and sprite art outgrows RAM | BSS overflow | Cap the tileset at 96; swap tilesets by district, with only shared tiles near borders; draw rare sprites from flash |
| Rotated vehicle sprites are large | 16 headings of one 24×24 car take 9,248 bytes | Derive headings by flipping and rotating a few originals |
| Free user RAM varies | Program will not start | Keep the image under 48 KB and document the free RAM needed |
| AppVar pointer goes stale | Crash or corrupt map | Only `storage` holds pointers, and it refreshes them |

### OS compatibility

TI blocked native programs from OS 5.5 onward. On those versions players need the
community tool [arTIfiCE](https://github.com/YvanTT/arTIfiCE/releases): its authors
recommend v2.1 for OS 5.8.4 and earlier, and v3 only for 5.8.5. A future OS update
could close this again, so the README must tell players to check before updating.

## 8. Phase 1 proposal

Four steps, each of which builds and can be tested:

1. Makefile, program skeleton, clean exit, size check.
2. A 32×32 tile test map with camera scrolling and an on-screen frame time.
3. Player movement and animation.
4. Tile collision, with host tests.

The renderer comes before gameplay because the frame-time estimate is the least
certain number in this document. Chunk streaming stays out until Phase 2.

## 9. Decisions for review

1. Direct-mapped 4×4 chunk pool instead of LRU.
2. 16-pixel tiles, 16×16-tile chunks, a 256×256-tile first city.
3. Full redraw every frame, with a 30 fps target and a 20 fps minimum.
4. 96 tiles in RAM at once.
5. `.8xp` program with the standard CE libraries.

## Sources

- Toolchain v15.0 headers, makefile, linker script, startup code and `graphx` source
- [Toolchain hardware overview](https://ce-programming.github.io/toolchain/static/hardware.html)
  and [FAQ](https://ce-programming.github.io/toolchain/static/faq.html)
- WikiTI: [wait states](https://wikiti.brandonw.net/index.php?title=84PCE:Wait_States),
  [flash controller](https://wikiti.brandonw.net/index.php?title=84PCE:Ports:1000),
  [LCD controller](https://wikiti.brandonw.net/index.php?title=84PCE:Ports:4000)
- [arTIfiCE releases](https://github.com/YvanTT/arTIfiCE/releases)
