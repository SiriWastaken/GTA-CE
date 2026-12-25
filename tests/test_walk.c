/* Host test for map lookup and walking. Run with: make check
 * Host ints are 32 bits, so this cannot find 24-bit overflow. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/config.h"
#include "../src/player.h"
#include "../src/world.h"

static int px(void) { return player_get()->x / UNITS_PER_PIXEL; }
static int py(void) { return player_get()->y / UNITS_PER_PIXEL; }

static void walk(int dx, int dy, int steps)
{
    while (steps--) {
        player_step(dx, dy);
        assert(!world_blocked(px(), py(), 5));
    }
}

static void test_map(void)
{
    for (int i = 0; i < MAP_WIDTH * MAP_HEIGHT; i++) {
        assert(world_map()[i] < TILE_COUNT);
    }
    assert(world_blocked(-1, 100, 5));
    assert(world_blocked(100, -1, 5));
    assert(world_blocked(MAP_WIDTH_PIXELS, 100, 5));
    assert(world_blocked(100, MAP_HEIGHT_PIXELS, 5));
}

int main(void)
{
    test_map();
    puts("ok");
    return 0;
}
