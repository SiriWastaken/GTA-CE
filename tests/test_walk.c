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

static void test_walls(void)
{
    /* Spawn is on the pavement at tile (10, 14), with a roof from tile 12. */
    player_init();
    walk(1, 0, 200);
    int touching = 12 * TILE_SIZE - 5;
    assert(px() <= touching && px() > touching - 2);

    /* Pushing into the wall at an angle still moves along it. */
    int y = py();
    walk(1, 1, 10);
    assert(px() <= touching && px() > touching - 2);
    assert(py() >= y + 13);
}

static void test_wander(void)
{
    /* walk() checks every step. The box can only cross a wall unseen if one
     * step is longer than a tile, so also bound the step. */
    player_init();
    srand(1);
    for (int i = 0; i < 20000; i++) {
        int x = player_get()->x, y = player_get()->y;
        int dx = rand() % 3 - 1, dy = rand() % 3 - 1;
        walk(dx, dy, 1);
        assert(abs(player_get()->x - x) < TILE_SIZE * UNITS_PER_PIXEL);
        assert(abs(player_get()->y - y) < TILE_SIZE * UNITS_PER_PIXEL);
        walk(dx, dy, rand() % 60);
        assert(player_frame() < 3 && player_get()->heading < 8);
    }
}

int main(void)
{
    test_map();
    test_walls();
    test_wander();
    puts("walk ok");
    return 0;
}
