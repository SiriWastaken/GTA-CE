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

int main(void)
{
    test_bad_files();
    test_every_chunk();
    puts("world ok");
    return 0;
}
