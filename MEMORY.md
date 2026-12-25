# GTA-CE memory budget

## Measured now

From the built program, not counting libraries:

| Program image (user memory) | Bytes |
|---|---|
| Tiles, 45 × 256 | 11,520 |
| Car, 16 headings | 5,224 |
| Person, 25 frames | 3,251 |
| Code, tables and the rest | 14,854 |
| **Total** | **34,849 of 49,152** |

| Static memory (BSS) | Owner | Bytes |
|---|---|---|
| Recoloured sprites | `sprites` | 23,000 |
| Sprite pointers | `sprites` | 444 |
| Chunks, 16 × 256, and their IDs | `world` | 4,112 |
| View map, 21 × 15 | `render` | 315 |
| People, 24 × 11 | `npc` | 264 |
| Cars, 12 × 21 | `vehicle` | 252 |
| Everything else | | 77 |
| **Total** | | **28,464 of 60,690** |

The map takes 4 × 16,390 bytes in the archive and 4,112 bytes in RAM.

The rest of this file is the budget made before Phase 1. Its pools are upper limits for
the finished game.

## Memory map

| Region | Range | Bytes | Use |
|---|---|---|---|
| BSS and heap | `D052C6`–`D13FD7` | 60,690 | All our static pools |
| Stack | Ends at `D1A87E` | About 4 KB | Calls and small locals |
| User memory | `D1A87F`–`D3FFFF` | 153,473 | Program image, libraries, the user's RAM variables, OS tables |
| VRAM | `D40000`–`D657FF` | 153,600 | Two 320×240 8bpp buffers |
| Archive | Memory-mapped flash | About 3 MB for users | Program, map, saves |

The BSS bounds and load address come from the toolchain makefile. RAM totals 256 KB
excluding VRAM, but the game cannot use all of it.

## What is not available

- **User memory is shared.** Programs and lists the player keeps in RAM reduce it,
  so its free size is only known at run time (`os_MemChk`). No required pool may
  depend on it.
- **VRAM is full.** Two buffers use every byte.
- **LCD cursor memory is not spare.** `graphx` runs its fast screen-fill code there.
- **The heap is what BSS leaves over.** We do not plan to use it.

## Planned static pools (BSS)

| Pool | Owner | Calculation | Bytes |
|---|---|---|---|
| Tile pixels | `render` | 96 × 258 | 24,768 |
| Sprite pixels | `render` | Fixed cap | 12,288 |
| Tile pointers | `render` | 96 × 3 | 288 |
| View map | `render` | 22 × 16 | 352 |
| Chunk pool | `world` | 16 × 256 | 4,096 |
| Chunk tags | `world` | 16 × 2 | 32 |
| Tile flags | `world` | 256 × 1 | 256 |
| Persistent store | `world` | Fixed cap | 2,048 |
| NPCs | `game` | 24 × 20 | 480 |
| Vehicles | `game` | 12 × 17 | 204 |
| Scratch | `storage` | Fixed cap | 1,024 |
| **Total** | | | **45,836** |
| **Unallocated** | | 60,690 − 45,836 | **14,854** |

Measured by compiling a throwaway probe with these pools: its `.bss` section is exactly 45,836 bytes. The unallocated part
covers the HUD, missions, input and mistakes in this estimate.

Graphics take 81% of the total. The entire chunk pool takes 9%. Saving memory
therefore means managing art, not shrinking map tiles.

## Program image (user memory)

| Part | Budget | Basis |
|---|---|---|
| Our code | 32,768 | Estimated |
| Constants, tables, text | 8,192 | Estimated |
| Reserve | 8,192 | |
| **Image limit** | **49,152** | |
| CE libraries | 14,076 | Measured AppVar data for `graphx`, `keypadc`, `fileioc` |

LibLoad copies library code into user memory after the program, not into BSS. The
14,076 bytes include loader metadata, so the real cost should be slightly lower.
Players would need roughly 64 KB of free RAM. The probe itself was 993 bytes before
libraries, which shows only that the baseline is small.

## Archive

| Item | Estimate |
|---|---|
| Program | Up to 48 KB |
| Map, four AppVars | 65,560 bytes |
| Tiles, sprites, palettes | About 100 KB |
| Saves, two copies | Under 5 KB |
| **Total** | **About 230 KB** |

The archive is plentiful compared with RAM. That is why map compression can wait.

## Enforcing the budget

Tested by building deliberately oversized programs:

- **BSS over the limit fails the build.** The linker reported an overflow of 1,310
  bytes for a 62,000-byte array.
- **An oversized program image does not fail.** A 70 KB image built successfully,
  and `convbin` split it into two extra AppVars. `tools/check-size.sh` runs on every
  `make` and stops the build above 49,152 bytes. Tested with a 50,378-byte image.

Rules:

1. A change to a pool updates this file in the same commit.
2. The size report comes from the built `.obj`, not from hand arithmetic.

## If memory runs short

In this order:

1. Draw rarely used sprites straight from the archive.
2. Load a different 96-tile set per district. Areas near a border may then use only
   tiles both districts share, since both can be on screen at once.
3. Generate vehicle headings by flipping and rotating.
4. Reduce entity pools, which saves very little.

Using free user memory for optional caches is possible, but the game must still run
without it.
