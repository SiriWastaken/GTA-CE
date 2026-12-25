#include "traffic.h"

#include <stdlib.h>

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
#define LONG_PATIENCE 200 /* and past a car without a driver */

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

static vehicle_kind_t random_kind(void)
{
    uint8_t kind = spawn_random() & 3;
    return kind == POLICE ? VAN : kind;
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

/* Pixels to the player when going along a lane. Negative is backwards. */
static int player_along(const vehicle_t *v, uint8_t lane)
{
    const player_t *player = player_get();
    return (player->x - v->x) / UNITS_PER_PIXEL * lane_x[lane] +
           (player->y - v->y) / UNITS_PER_PIXEL * lane_y[lane];
}

/* Whether to take a turn that is not necessary. Police go for the player. */
static bool wants_turn(const vehicle_t *v, uint8_t lane, uint8_t chance)
{
    if (v->driver != DRIVER_POLICE) {
        return spawn_random() < chance;
    }
    int along = player_along(v, lane);
    return along > 0 && along > player_along(v, v->lane);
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
        if (must || wants_turn(v, right, 64)) {
            v->lane = right;
            v->junction = 3; /* turned already */
        }
    } else if (v->junction == 2 && road_at(v, 0, left, 2)) {
        bool must = !road_at(v, 1, left, 0);
        if (must || wants_turn(v, left, 85)) {
            v->lane = left;
        }
    }
}

static bool must_wait(uint8_t index)
{
    vehicle_t *v = vehicle_get(index);
    int x = v->x + lane_x[v->lane] * LOOK_AHEAD * UNITS_PER_PIXEL;
    int y = v->y + lane_y[v->lane] * LOOK_AHEAD * UNITS_PER_PIXEL;

    const player_t *player = player_get();
    if (player->vehicle == VEHICLE_NONE &&
        abs(player->x - x) < 12 * UNITS_PER_PIXEL && abs(player->y - y) < 12 * UNITS_PER_PIXEL) {
        return true;
    }
    if (npc_near(x, y, 12)) {
        return true;
    }
    uint8_t other = vehicle_near(x, y, 15, index);
    if (other == VEHICLE_NONE) {
        v->waiting = 0;
        return false;
    }
    /* Two cars can end up waiting for each other, so patience runs out. */
    switch (vehicle_get(other)->driver) {
        case DRIVER_TRAFFIC: return v->waiting < PATIENCE;
        case DRIVER_NONE: return v->waiting < LONG_PATIENCE;
        default: return true;
    }
}

bool traffic_follow_lane(uint8_t index, bool fast)
{
    vehicle_t *v = vehicle_get(index);

    /* Looking around is the slow part, so each car does it every fourth step. */
    if (((index ^ turn) & 3) == 0) {
        v->speed = must_wait(index) ? 0 : CRUISE;
    }
    if (!v->speed) {
        if (v->waiting < 255) {
            v->waiting++;
        }
        return false;
    }

    if (v->x % TILE_UNITS == TILE_UNITS / 2 && v->y % TILE_UNITS == TILE_UNITS / 2) {
        choose_lane(v);
    }
    /* Twice the speed only from where that still ends up on tile centres. */
    int step = fast && !((v->x | v->y) % (2 * CRUISE)) ? 2 * CRUISE : CRUISE;
    v->vx = lane_x[v->lane] * step;
    v->vy = lane_y[v->lane] * step;
    v->x += v->vx;
    v->y += v->vy;

    int8_t difference = v->lane * 64 - v->angle;
    v->angle += difference > 12 ? 12 : difference < -12 ? -12 : difference;
    return true;
}

uint8_t traffic_spawn_on_lane(vehicle_kind_t kind, driver_t driver)
{
    int x, y;
    if (!spawn_pick(&x, &y)) {
        return VEHICLE_NONE;
    }
    uint8_t tile = world_tile_at(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL);
    if (!is_lane(tile) || vehicle_near(x, y, ROOM, VEHICLE_NONE) != VEHICLE_NONE) {
        return VEHICLE_NONE;
    }
    return vehicle_spawn(x, y, (tile - TILE_ROAD_UP) * 64, kind, driver);
}

void traffic_make_room(void)
{
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        vehicle_t *v = vehicle_get(i);
        if ((v->driver == DRIVER_NONE || v->driver == DRIVER_TRAFFIC) && !v->special &&
            !spawn_on_screen(v->x, v->y)) {
            v->driver = DRIVER_FREE;
            return;
        }
    }
}

static void try_park(void)
{
    int x, y;
    if (!spawn_pick(&x, &y)) {
        return;
    }
    int px = x / UNITS_PER_PIXEL, py = y / UNITS_PER_PIXEL;
    if (world_tile_at(px, py) != TILE_PARKING) {
        return;
    }
    /* A parking space is two tiles long. Park in the middle of it. */
    y += world_tile_at(px, py + TILE_SIZE) == TILE_PARKING ? TILE_UNITS / 2 : -TILE_UNITS / 2;
    if (vehicle_near(x, y, 15, VEHICLE_NONE) == VEHICLE_NONE) {
        vehicle_spawn(x, y, spawn_random() & 128, random_kind(), DRIVER_NONE);
    }
}

static void try_spawn(void)
{
    if (vehicle_free_slots() <= VEHICLE_SPARE) {
        return;
    }
    if (count(DRIVER_NONE) < MAX_PARKED) {
        try_park();
    }
    if (count(DRIVER_TRAFFIC) < MAX_DRIVING) {
        traffic_spawn_on_lane(random_kind(), DRIVER_TRAFFIC);
    }
}

/* Puts the driver of a crashed car on the street next to it. */
static void bail_out(vehicle_t *v)
{
    v->bailed = false;
    for (uint8_t lane = 0; lane < 4; lane++) {
        int x = v->x + lane_x[lane] * TILE_UNITS, y = v->y + lane_y[lane] * TILE_UNITS;
        if (!tile_solid(world_tile_at(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL))) {
            npc_eject(x, y);
            return;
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
    turn++;
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        vehicle_t *v = vehicle_get(i);
        if (v->driver == DRIVER_FREE || v->driver == DRIVER_PLAYER) {
            continue;
        }
        if (v->bailed) {
            bail_out(v);
        }
        if (spawn_too_far(v->x, v->y)) {
            if (!v->special) {
                v->driver = DRIVER_FREE;
            }
        } else if (v->driver == DRIVER_TRAFFIC) {
            traffic_follow_lane(i, false);
        }
    }
    try_spawn();
}
