/* Host test for walking. Run with: make check
 * Host ints are 32 bits, so this cannot find 24-bit overflow. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/config.h"
#include "../src/player.h"
#include "../src/storage.h"
#include "../src/vehicle.h"
#include "../src/world.h"

static int px(void) { return player_get()->x / UNITS_PER_PIXEL; }
static int py(void) { return player_get()->y / UNITS_PER_PIXEL; }

static void walk(int dx, int dy, int steps)
{
    while (steps--) {
        player_step(&(controls_t){ .dx = dx, .dy = dy });
        world_center(player_get()->x, player_get()->y);
        assert(!world_blocked(px(), py(), 5));
    }
}

static void test_walls(void)
{
    /* Spawn is on tile (104, 120). There is a roof up to tile 99 on its left
     * and nothing solid in between. */
    player_init();
    walk(-1, 0, 200);
    int touching = 100 * TILE_SIZE + 5;
    assert(px() >= touching && px() < touching + 2);

    /* Pushing into the wall at an angle still moves along it. */
    int y = py();
    walk(-1, 1, 10);
    assert(px() >= touching && px() < touching + 2);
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
        walk(dx, dy, rand() % 200);
        assert(walk_frame(player_get()->stride) < 3 && player_get()->heading < 8);
    }
}

int main(void)
{
    assert(storage_open());
    world_init();
    vehicle_init();
    player_init();
    world_center(player_get()->x, player_get()->y);
    assert(!world_blocked(px(), py(), 5));
    test_walls();
    test_wander();
    puts("walk ok");
    return 0;
}
