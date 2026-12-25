#include "traffic.h"

#include "config.h"
#include "npc.h"
#include "player.h"
#include "spawn.h"
#include "vehicle.h"
#include "world.h"

#define MAX_PARKED 5
#define MAX_DRIVING 6
#define ROOM 40        /* pixels kept free around a new car */
#define CRUISE 512     /* 1/256 pixel per step; TILE_UNITS must be a multiple */
#define LOOK_AHEAD 24  /* pixels from the centre to the spot that must be free */
#define PATIENCE 90    /* steps before squeezing past other traffic */

/* Lanes are numbered like the ROAD tiles: up, right, down, left. */
static const int8_t lane_x[4] = { 0, 1, 0, -1 };
static const int8_t lane_y[4] = { -1, 0, 1, 0 };

static uint8_t turn; /* counts steps, to spread work over several of them */

static uint8_t count(driver_t driver)
{
    uint8_t n = 0;
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        n += vehicle_get(i)->driver == driver;
    }
    return n;
}

static bool is_lane(uint8_t tile)
{
    return tile >= TILE_ROAD_UP && tile <= TILE_ROAD_LEFT;
}

/* True if there is road some tiles ahead and then some tiles to the side. */
static bool road_at(const vehicle_t *v, uint8_t ahead, uint8_t lane, uint8_t aside)
{
    int x = v->x / UNITS_PER_PIXEL + (lane_x[v->lane] * ahead + lane_x[lane] * aside) * TILE_SIZE;
    int y = v->y / UNITS_PER_PIXEL + (lane_y[v->lane] * ahead + lane_y[lane] * aside) * TILE_SIZE;
    uint8_t tile = world_tile_at(x, y);

    return tile >= TILE_JUNCTION && tile <= TILE_CROSSING_H;
}

/* Called in the middle of every tile. A junction is 2x2 tiles and traffic drives
 * on the right, so the first tile can only turn right and the second only left. */
static void choose_lane(vehicle_t *v)
{
    uint8_t tile = world_tile_at(v->x / UNITS_PER_PIXEL, v->y / UNITS_PER_PIXEL);

    if (is_lane(tile)) {
        v->lane = tile - TILE_ROAD_UP;
    }
    if (tile != TILE_JUNCTION) {
        v->junction = 0;
        return;
    }

    uint8_t right = (v->lane + 1) & 3, left = (v->lane + 3) & 3;
    v->junction++;
    if (v->junction == 1 && road_at(v, 0, right, 1)) {
        bool must = !road_at(v, 2, right, 0) && !road_at(v, 1, left, 2);
        if (must || spawn_random() < 64) {
            v->lane = right;
            v->junction = 3; /* turned already */
        }
    } else if (v->junction == 2 && road_at(v, 0, left, 2)) {
        bool must = !road_at(v, 1, left, 0);
        if (must || spawn_random() < 85) {
            v->lane = left;
        }
    }
}

static void try_spawn(void)
{
    int x, y;
    if (!spawn_pick(&x, &y)) {
        return;
    }
    int px = x / UNITS_PER_PIXEL, py = y / UNITS_PER_PIXEL;
    uint8_t tile = world_tile_at(px, py);

    if (tile == TILE_PARKING && count(DRIVER_NONE) < MAX_PARKED) {
        /* A parking space is two tiles long. Park in the middle of it. */
        y += world_tile_at(px, py + TILE_SIZE) == TILE_PARKING ? TILE_UNITS / 2 : -TILE_UNITS / 2;
        if (vehicle_near(x, y, 15, VEHICLE_NONE) == VEHICLE_NONE) {
            vehicle_spawn(x, y, spawn_random() & 128, spawn_random() % VEHICLE_KINDS, DRIVER_NONE);
        }
    }
}

void traffic_init(void)
{
    spawn_allow_on_screen(true);
    for (uint8_t i = 0; i < 200; i++) {
        try_spawn();
    }
    spawn_allow_on_screen(false);
}

void traffic_step(void)
{
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        vehicle_t *v = vehicle_get(i);
        if (v->driver != DRIVER_FREE && v->driver != DRIVER_PLAYER && spawn_too_far(v->x, v->y)) {
            v->driver = DRIVER_FREE;
        }
    }
    try_spawn();
}
