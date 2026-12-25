/* Host test for the map files and chunk loading. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <ti/vars.h>

#include "../src/config.h"
#include "../src/storage.h"
#include "../src/world.h"

#define CHUNK_UNITS (256 * UNITS_PER_PIXEL)

extern const char *hidden_var;

/* Reads a tile straight from the files, without the chunk code. */
static int file_tile(int tx, int ty)
{
    char name[] = "GTAMAP0";
    name[6] = '0' + ty / 128 * 2 + tx / 128;
    int chunk = ty / 16 % 8 * 8 + tx / 16 % 8;
    return os_GetAppVarData(name, NULL)->data[6 + chunk * 256 + ty % 16 * 16 + tx % 16];
}

static void test_bad_files(void)
{
    hidden_var = "2";
    assert(!storage_open());
    hidden_var = "";
    uint8_t *version = &os_GetAppVarData("GTAMAP3", NULL)->data[4];
    ++*version;
    assert(!storage_open());
    --*version;
    assert(storage_open());
}

/* Visits every chunk and checks all tiles that should be loaded around it. */
static void test_every_chunk(void)
{
    world_init();
    for (int cy = 0; cy < 16; cy++) {
        for (int cx = 0; cx < 16; cx++) {
            world_center(cx * CHUNK_UNITS + 99, cy * CHUNK_UNITS + 99);
            for (int ty = cy * 16 - 16; ty < cy * 16 + 32; ty++) {
                for (int tx = cx * 16 - 16; tx < cx * 16 + 32; tx++) {
                    int inside = tx >= 0 && ty >= 0 && tx < 256 && ty < 256;
                    int want = inside ? file_tile(tx, ty) : TILE_WATER;
                    assert(want < TILE_COUNT);
                    assert(world_tile_at(tx * 16 + 5, ty * 16 + 15) == want);
                }
            }
        }
    }
}

static void test_load_counts(void)
{
    int middle = 8 * CHUNK_UNITS;

    world_init();
    assert(world_center(middle, middle) == 9);
    assert(world_center(middle + 1000, middle) == 0);
    assert(world_center(middle - 1, middle) == 3);
    assert(world_center(middle, middle) == 0);          /* stepping back is free */
    assert(world_center(middle + CHUNK_UNITS, middle + CHUNK_UNITS) == 5);
    assert(world_tile_at(100, 100) == TILE_WATER);      /* far away, not loaded */
    assert(world_tile_at(-1, 2048) == TILE_WATER);
    assert(world_tile_at(4096, 2048) == TILE_WATER);

    /* The corner is the one place where a zeroed table would look loaded. */
    world_init();
    assert(world_center(0, 0) == 4);
    world_init();
    assert(world_center(15 * CHUNK_UNITS, 15 * CHUNK_UNITS) == 4);
}

static void test_copy_row(void)
{
    uint8_t row[21];

    world_center(8 * CHUNK_UNITS, 8 * CHUNK_UNITS);
    for (int tx = 112; tx <= 144 - 1 + 16 - 21; tx++) {
        world_copy_row(tx, 130, 21, row);
        for (int i = 0; i < 21; i++) {
            assert(row[i] == file_tile(tx + i, 130));
        }
    }
}

int main(void)
{
    test_bad_files();
    test_every_chunk();
    test_load_counts();
    test_copy_row();
    puts("world ok");
    return 0;
}
