#include "npc.h"

#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "spawn.h"
#include "vehicle.h"
#include "world.h"

#define WALK 256 /* 1/256 pixel per step; TILE_UNITS must be a multiple */
#define FLEE_STEPS 75
#define DOWN_STEPS 120
#define SPARE 4 /* slots kept for drivers thrown out of their cars */

static npc_t npcs[NPC_COUNT];
static uint8_t turn; /* counts steps, to spread work over several of them */

const npc_t *npc_get(uint8_t index)
{
    return &npcs[index];
}

static bool within(const npc_t *n, int x, int y, uint8_t range)
{
    int limit = range * UNITS_PER_PIXEL;
    return abs(n->x - x) < limit && abs(n->y - y) < limit;
}

bool npc_near(int x, int y, uint8_t range)
{
    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        if (npcs[i].state != NPC_FREE && within(&npcs[i], x, y, range)) {
            return true;
        }
    }
    return false;
}

/* Only turns back or keeps going, because turning off is only safe in the
 * middle of a tile. */
static void flee(npc_t *n, int x, int y)
{
    n->state = NPC_FLEE;
    n->timer = FLEE_STEPS;
    if (n->direction & 1) {
        n->direction = n->x > x ? 1 : 3;
    } else {
        n->direction = n->y > y ? 2 : 0;
    }
}

void npc_scare(int x, int y, uint8_t range)
{
    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        npc_t *n = &npcs[i];
        if ((n->state == NPC_WALK || n->state == NPC_WAIT) && within(n, x, y, range)) {
            flee(n, x, y);
        }
    }
}

uint8_t npc_knock(int x, int y, uint8_t range)
{
    uint8_t hit = 0;

    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        npc_t *n = &npcs[i];
        if (n->state != NPC_FREE && n->state != NPC_DOWN && within(n, x, y, range)) {
            n->state = NPC_DOWN;
            n->timer = DOWN_STEPS;
            hit++;
        }
    }
    return hit;
}

static uint8_t tile_ahead(const npc_t *n, uint8_t direction)
{
    static const int8_t step_x[4] = { 0, TILE_SIZE, 0, -TILE_SIZE };
    static const int8_t step_y[4] = { -TILE_SIZE, 0, TILE_SIZE, 0 };
    int x = n->x / UNITS_PER_PIXEL + step_x[direction];
    int y = n->y / UNITS_PER_PIXEL + step_y[direction];

    /* Treat a car in the way like a wall. */
    if (vehicle_near(x * UNITS_PER_PIXEL, y * UNITS_PER_PIXEL, 14, VEHICLE_NONE) != VEHICLE_NONE) {
        return TILE_WATER;
    }
    return world_tile_at(x, y);
}

static bool can_enter(const npc_t *n, uint8_t direction, bool anywhere)
{
    uint8_t tile = tile_ahead(n, direction);

    if (anywhere) {
        return !tile_solid(tile);
    }
    return tile == TILE_PAVEMENT || tile == TILE_CROSSING_V || tile == TILE_CROSSING_H;
}

/* Picks where to go from the middle of a tile. False if boxed in. */
static bool choose_direction(npc_t *n)
{
    bool fleeing = n->state == NPC_FLEE;
    uint8_t random = spawn_random();

    /* Someone fleeing goes straight on. A walker now and then turns off. */
    bool keep = fleeing || random & 0x70;
    if (keep && can_enter(n, n->direction, fleeing)) {
        return true;
    }
    uint8_t side = random & 1 ? 1 : 3;
    uint8_t options[4] = { side, side ^ 2, 0, 2 };
    /* A walker who ended up off the pavement may cross anything to leave. */
    for (uint8_t anywhere = fleeing; anywhere < 2; anywhere++) {
        for (uint8_t i = 0; i < 4; i++) {
            uint8_t direction = (n->direction + options[i]) & 3;
            if (can_enter(n, direction, anywhere)) {
                n->direction = direction;
                return true;
            }
        }
    }
    return false;
}

static void walk(npc_t *n)
{
    bool centered = n->x % TILE_UNITS == TILE_UNITS / 2 && n->y % TILE_UNITS == TILE_UNITS / 2;

    if (centered) {
        if (!choose_direction(n) || (n->state == NPC_WALK && spawn_random() < 4)) {
            n->state = NPC_WAIT;
            n->timer = 30 + spawn_random() % 64;
            n->stride = 0;
            return;
        }
    }
    switch (n->direction) {
        case 0: n->y -= WALK; break;
        case 1: n->x += WALK; break;
        case 2: n->y += WALK; break;
        default: n->x -= WALK; break;
    }
    n->stride++;
}

static void step(npc_t *n)
{
    switch (n->state) {
        case NPC_WALK:
            walk(n);
            break;
        case NPC_FLEE:
            walk(n);
            if (n->state == NPC_FLEE) {
                walk(n);
            }
            if (n->state == NPC_FLEE && !--n->timer) {
                n->state = NPC_WALK;
            }
            break;
        case NPC_WAIT:
            if (!--n->timer) {
                n->state = NPC_WALK;
            }
            break;
        case NPC_DOWN:
            if (!--n->timer) {
                n->state = NPC_FLEE;
                n->timer = FLEE_STEPS;
            }
            break;
    }
}

/* Uses one of the first slots only. */
static npc_t *add(int x, int y, uint8_t slots)
{
    for (uint8_t i = 0; i < slots; i++) {
        if (npcs[i].state == NPC_FREE) {
            npcs[i] = (npc_t){
                .x = x, .y = y, .state = NPC_WALK,
                .direction = spawn_random() & 3, 
                .look = LOOK_CIVILIAN + spawn_random() % (LOOK_POLICE - LOOK_CIVILIAN),
            };
            return &npcs[i];
        }
    }
    return NULL;
}

static void try_spawn(void)
{
    int x, y;
    if (spawn_pick(&x, &y) &&
        world_tile_at(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL) == TILE_PAVEMENT) {
        add(x, y, NPC_COUNT - SPARE);
    }
}

void npc_eject(int x, int y)
{
    /* Walking works from tile centres. */
    x = x / TILE_UNITS * TILE_UNITS + TILE_UNITS / 2;
    y = y / TILE_UNITS * TILE_UNITS + TILE_UNITS / 2;
    if (!tile_solid(world_tile_at(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL))) {
        npc_t *n = add(x, y, NPC_COUNT);
        if (n) {
            n->state = NPC_FLEE;
            n->timer = FLEE_STEPS;
        }
    }
}

void npc_init(void)
{
    memset(npcs, 0, sizeof npcs);
    spawn_allow_on_screen(true);
    for (uint8_t i = 0; i < 100; i++) {
        try_spawn();
    }
    spawn_allow_on_screen(false);
}

void npc_step(void)
{
    turn++;
    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        npc_t *n = &npcs[i];
        if (n->state == NPC_FREE) {
            continue;
        }
        /* People out of sight take turns, a quarter of them each step. */
        if (((i ^ turn) & 3) && !spawn_on_screen(n->x, n->y)) {
            continue;
        }
        if (spawn_too_far(n->x, n->y)) {
            n->state = NPC_FREE;
            continue;
        }
        step(n);
    }
    try_spawn();
}
