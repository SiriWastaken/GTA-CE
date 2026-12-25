# GTA-CE architecture

The design was approved on 2026-12-25. Phase 1 (walking, camera, tile collision) is
built but not yet run on a calculator. Chunks, AppVars, vehicles, NPCs, missions and
saves are still plans.

Figures carry one of three labels:

- **Measured**: produced by a tool on the development machine.
- **Documented**: stated by the toolchain, its source, or WikiTI.
- **Estimated**: calculated here, and to be replaced by a measurement.

## 1. Development environment

| Item | Found | Label |
|---|---|---|
| Toolchain | CE C/C++ toolchain v15.0, the latest release when checked on 2026-12-24 | Measured |
| Compiler | ez80-clang 19.1.0, 24-bit `int` and pointers | Measured |
| Assembler and linker | GNU binutils for Z80 (`z80-none-elf-as`, `-ld`), with LTO on by default | Measured |
| Asset tools | `convimg` for sprites, tilesets and palettes; `convbin` for AppVars and programs | Measured |
| Test runner | `cemu-autotester`, which replays keys and compares memory CRCs | Measured |
| Emulator | CEmu app not installed, no calculator ROM found | Measured |
| Test calculator | TI-84 Plus CE-T Python Edition, OS 5.8.2, arTIfiCE and CE libraries installed | Reported by its owner |

Two of the shipped examples (`hello_world` and `graphx/tilemap`) compile and link
here. **No program has been run.** Running one needs CEmu with a ROM, or a real
calculator.

### Libraries

| Library | Used for |
|---|---|
| `graphx` | 8bpp drawing, tilemap, sprites, double buffering |
| `keypadc` | Reading the key matrix directly, including several keys at once |
| `fileioc` | Reading map AppVars, writing saves |
| `sys/timers.h`, `time.h` | 32,768 Hz frame clock |
| `compression.h` | ZX0, ZX7 and LZ4 decompression, only if map size requires it |

The first three load through LibLoad, so players need the CE libraries on the
calculator. That is the normal arrangement for CE games.

### Build and debugging

- `make` builds `bin/NAME.8xp` and a `.map` file. `make debug` turns off LTO and
  enables `dbg_printf`, watchpoints and assertions in CEmu.
- Run `make clean` when switching between the two. In our test, `make debug` after
  `make` answered "Nothing to be done" and left the release binary in place.
- macOS ships GNU Make 3.81, which can miss edits made within the same second as
  the last build. A clean build avoids this too.
- The linker prints `.note.GNU-stack` warnings for the toolchain's own files.
  They also appear for the unmodified examples.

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
  ├──── game ──── player, vehicle, npc, mission
  │                 └──── world ──── storage
  ├──── render ──── world and game (read only), storage
  └──── save ────── world, game, storage
```

| Module | Purpose | May include |
|---|---|---|
| `input` | Turns key state into game actions | `keypadc` |
| `storage` | Finds, validates and reads AppVars | `fileioc` |
| `world` | Chunk pool, tile lookup, collision queries, persistent changes | `storage` |
| `game` | Entity pools and fixed-step update | `world` |
| `render` | Camera, tiles, sprites, HUD | `graphx`, `storage`, read-only game and world state |
| `save` | Writes and restores persistent state | `storage`, `world`, `game` |

Only `render` includes `graphx.h`. Simulation logic can then be compiled and
tested on the host through a small header that supplies the 24-bit type names.

### 3.2 Ownership and state

- Each module owns its pools as `static` data in one `.c` file. Other modules use
  functions, never `extern` variables.
- Static storage is preferred over one large context struct. The eZ80's indexed
  addressing only reaches 128 bytes either side of the pointer, so a large struct
  needs extra arithmetic for most fields.
- Entities refer to each other by an 8-bit slot index plus an 8-bit generation, so
  a reference to a recycled slot is detected.
- There is no `malloc` or `free` in our code. Pools are sized at link time, and the
  linker rejects a build that exceeds the BSS region.
- The stack is about 4 KB. No local array may exceed 64 bytes.

### 3.3 Coordinates

World positions are signed 24-bit integers in 1/256 pixel.

- The proposed world is 4,096 pixels wide, which is 2^20 units. The type holds up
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

Collision and surface type come from a 256-byte table indexed by tile number, with
flags such as solid, road and water. This keeps a chunk at one byte per tile. The
trade-off is that a solid and a walkable version of the same picture need two tile
numbers. Tile 255 is reserved because `graphx` treats it as blank.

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

When the player enters a new chunk:

1. Compute the 3×3 square around them, clipped to the world edge.
2. For each chunk, compare the slot's tag with the chunk's coordinates.
3. If they differ, copy the chunk from its AppVar and apply its persistent changes.

Tags must be set to an invalid value at startup. BSS starts as zeros, which would
otherwise look like chunk (0, 0) already being loaded.

Eviction is simply overwriting a slot. A straight crossing loads at most three
chunks and a diagonal one at most five. The fourth row and column hold the chunks
just left, so stepping back and forth over a border loads nothing.

A load copies 256 bytes, so three are estimated at well under 1 ms. If compressed
chunks make this visible, loads can be spread out one per frame. The nearest
unloaded chunk is then at least 96 pixels beyond the screen edge horizontally.

### 3.6 Is streaming necessary?

Not strictly, at first. The archive is memory-mapped, so an uncompressed 64 KB map
could be read in place with no chunk pool. The pool is still worth 4 KB because it:

- allows compression per chunk, so the city can outgrow its raw size;
- gives persistent changes, such as an opened gate, a writable copy;
- makes collision lookups cost the same on every hardware revision;
- limits exposure to AppVar pointers, which become invalid when variables move.

Version one stores raw chunks. Compression is added per chunk only if archive size
requires it, because the directory format already allows for it.

### 3.7 Map storage

The map is split into four district AppVars of 8×8 chunks, about 18 KB each. One
AppVar cannot hold it: `fileioc` reports sizes in 16 bits, and the tiles alone are
65,536 bytes.

```text
header     magic, format version, district number
directory  64 entries: offset, encoding (raw or ZX0)
chunks     tile data
spawns     vehicles, NPCs and pickups, grouped by chunk
```

AppVars are opened with mode `"r"`, which leaves them in the archive, and read
through `ti_GetDataPtr`. A missing or wrong-version file must produce a readable
message and a clean exit.

### 3.8 Persistent state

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

`gfx_Tilemap` needs one contiguous map, and the chunk pool is not one. `render`
copies the visible tile numbers into a small view map, only when the camera crosses
a tile boundary or a visible tile changes. The library draws exactly
`draw_width` × `draw_height` tiles; the C comment in its source suggests one more
of each, but the assembly and the shipped library do not. A partly scrolled view
therefore needs 21×15, and an aligned one 20×14. The view map is 22×16, which
leaves one spare in each direction.

A custom assembly tile loop is a Phase 6 option, only if profiling calls for it.

### 3.10 Frame budget

Target: 30 frames per second, or 1,600,000 cycles. Minimum acceptable: 20.

Filling 320×224 pixels, assuming 1 cycle plus one read and one write per byte:

| Pixels come from | Cycles | Time |
|---|---|---|
| RAM | 501,760 | 10.5 ms |
| Parallel flash | 860,160 | 17.9 ms |
| Serial flash, every read a cache hit | 358,400 to 430,080 | 7.5 to 9.0 ms |

These are **estimated lower bounds**. They leave out per-tile overhead, sprites,
clipping and LCD memory contention. Phase 1 must measure the real figure.

| Work | Planned share of a 30 fps frame |
|---|---|
| Tiles | 45% |
| Sprites and HUD | 20% |
| Simulation | 20% |
| Reserve | 15% |

### 3.11 Main loop

```text
read keys → update simulation → load chunks if needed → draw → swap
```

The simulation runs in fixed steps of 1/30 second, timed by the 32,768 Hz clock. If
drawing falls behind, at most two steps run per frame and the game slows down after
that. This keeps vehicle physics repeatable and prevents a runaway backlog.

Swapping comes last because `gfx_SwapDraw` does not wait. The next drawing call
does, so input and simulation use time that would otherwise be spent waiting.

### 3.12 Entities

Fixed pools of 12 vehicles and 24 NPCs exist only near the player. Entities
outside the 3×3 chunk square are removed, and spawn records recreate them when the
player returns. Mission-critical entities are kept in the persistent store.

Entities on screen update every step. The rest update in turn, one quarter per
step. Collision between entities compares only those in the same or adjacent
chunks. With 36 entities a more elaborate spatial index is not justified.

### 3.13 Saving

Saving writes a new AppVar, checks it, then replaces the old one, so an interrupted
save cannot destroy the only copy. It happens at chosen points such as a safe house
or on exit, never during play.

Archiving can make the OS ask to garbage-collect, which needs the normal 16-bit
screen mode and moves variables. `main` registers callbacks with
`ti_SetGCBehavior`: `render_shutdown` runs before, and `render_init` after. The
latter must also restore the palette, draw buffer and HUD. `storage` then looks up
every AppVar pointer again.

### 3.14 Proposed interfaces

This was the proposal. `input` and `render` exist in simpler form, and `world` reads
one fixed map; see the headers in `src/`. `storage` does not exist yet.

```c
/* storage */
bool           storage_open(void);              /* false: missing or wrong version */
bool           storage_read_chunk(uint8_t id, uint8_t dst[256]);

/* world */
void           world_set_center(uint8_t cx, uint8_t cy);
uint8_t        world_tile(unsigned tx, unsigned ty);
uint8_t        world_tile_flags(uint8_t tile);

/* input */
void           input_poll(void);
bool           input_held(action_t action);
bool           input_pressed(action_t action);

/* render */
void           render_init(void);
void           render_frame(void);
void           render_shutdown(void);
```

### 3.15 Subsystem costs

| Subsystem | Static memory | Main performance concern |
|---|---|---|
| `input` | Under 32 bytes | None expected |
| `storage` | 1,024 bytes of scratch | Flash reads on chunk load |
| `world` | 6,432 bytes | Tile lookups during collision |
| `game` | 684 bytes of entities | Number of active entities |
| `render` | 37,696 bytes | Pixel copying |

[MEMORY.md](MEMORY.md) breaks these down.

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
