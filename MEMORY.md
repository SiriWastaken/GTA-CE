# GTA-CE memory budget

Phase 0 proposal. "Measured" figures come from building a throwaway probe with
toolchain v15.0. It declared the pools below and linked `graphx`, `keypadc` and
`fileioc`. It was compiled but not run.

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
