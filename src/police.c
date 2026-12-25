#include "police.h"

#include <stdint.h>
#include <stdlib.h>

#include "angle.h"
#include "config.h"
#include "npc.h"
#include "player.h"
#include "shots.h"
#include "spawn.h"
#include "traffic.h"
#include "vehicle.h"
#include "wanted.h"
#include "world.h"

/* All in pixels */
#define GRAB_RANGE 14     /* to a player on foot */
#define GRAB_CAR_RANGE 27 /* to the middle of the player's car */
#define SHOOT_RANGE 120
#define LEAVE_ROAD_RANGE 90
#define STOP_RANGE 48

#define ARREST_STEPS 12
#define SLOW 200 /* car speed at which the police can open the door */
#define RAM_SPEED 400
#define STUCK_SPEED 200
#define STUCK_STEPS 100
#define OFFICERS_MAX 8 /* including the ones that got out of cars */

/* By wanted level */
static const uint8_t max_officers[WANTED_MAX + 1] = { 1, 1, 2, 3, 5 };
static const uint8_t max_cars[WANTED_MAX + 1] = { 0, 1, 2, 3, 4 };
static const uint8_t reload[WANTED_MAX + 1] = { 0, 0, 55, 35, 18 }; /* 0 does not shoot */

static uint8_t held; /* steps an officer has been touching the player */
static uint8_t officers;

void police_init(void)
{
    held = 0;
    officers = 0;
}

bool police_arrested(void)
{
    return held >= ARREST_STEPS;
}

/* Distance along the longer axis, in pixels */
static int distance(int x, int y)
{
    const player_t *player = player_get();
    int dx = abs(player->x - x), dy = abs(player->y - y);
    return (dx > dy ? dx : dy) / UNITS_PER_PIXEL;
}

static uint8_t angle_to_player(int x, int y)
{
    const player_t *player = player_get();
    return angle_to((player->x - x) / UNITS_PER_PIXEL, (player->y - y) / UNITS_PER_PIXEL);
}

/* True if the player is on foot or in a car that hardly moves. */
static bool player_slow(void)
{
    uint8_t car = player_get()->vehicle;
    return car == VEHICLE_NONE || abs(vehicle_get(car)->speed) < SLOW;
}

/* Returns whether this officer has got hold of the player. */
static bool step_officer(npc_t *n, uint8_t level)
{
    if (!level) {
        if (n->state == NPC_CHASE) {
            n->state = NPC_WALK;
        }
        return false;
    }
    n->state = NPC_CHASE;

    int far = distance(n->x, n->y);
    if (far < (player_get()->vehicle == VEHICLE_NONE ? GRAB_RANGE : GRAB_CAR_RANGE)) {
        return player_slow();
    }
    if (n->reload) {
        n->reload--;
    } else if (reload[level] && far < SHOOT_RANGE) {
        uint8_t angle = angle_to_player(n->x, n->y) + spawn_random() % 16 - 8;
        shots_fire(PISTOL, n->x, n->y, angle, true);
        n->reload = reload[level] + spawn_random() % 16;
    }
    return false;
}

/* The officer steps out on a free side. The car stays behind. */
static void leave_car(vehicle_t *v)
{
    v->driver = DRIVER_NONE;
    if (officers >= OFFICERS_MAX) {
        return;
    }
    for (uint8_t side = 64; side; side += 64) {
        uint8_t angle = v->angle + side;
        int x = v->x + angle_x(angle) * 36, y = v->y + angle_y(angle) * 36;
        if (!tile_solid(world_tile_at(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL)) &&
            npc_spawn(x, y, LOOK_POLICE)) {
            officers++;
            return;
        }
    }
}

/* Drives off the road, straight at the player. */
static void pursue(uint8_t index)
{
    vehicle_t *v = vehicle_get(index);
    int far = distance(v->x, v->y);
    int8_t turn = angle_to_player(v->x, v->y) - v->angle;
    int steer = turn > 6 ? 1 : turn < -6 ? -1 : 0;
    int throttle = 1;

    if (!wanted_level() || (far < STOP_RANGE && player_slow())) {
        if (abs(v->speed) < SLOW) {
            leave_car(v);
            return;
        }
        throttle = v->speed > 0 ? -1 : 1;
    } else {
        /* Back off now and then when stuck, and get out in the end. */
        if (abs(v->vx) + abs(v->vy) > 2 * STUCK_SPEED && v->speed > 0) {
            v->waiting = 0;
        } else if (++v->waiting > STUCK_STEPS) {
            leave_car(v);
            return;
        }
        if (v->waiting % 32 > 16) {
            throttle = -1;
            steer = -steer;
        }
    }
    vehicle_drive(index, throttle, steer);

    if (player_get()->vehicle == VEHICLE_NONE && distance(v->x, v->y) < 13 &&
        abs(v->vx) + abs(v->vy) > RAM_SPEED) {
        player_hurt(25);
        v->speed /= 4;
        v->vx /= 4;
        v->vy /= 4;
    }
}

static void step_car(uint8_t index, uint8_t level)
{
    vehicle_t *v = vehicle_get(index);

    if (v->damage >= BROKEN) {
        leave_car(v);
        return;
    }
    if (v->lane != LANE_FREE) {
        bool close = level && distance(v->x, v->y) < LEAVE_ROAD_RANGE;
        if (!close && (traffic_follow_lane(index, level) || !level)) {
            return;
        }
        v->lane = LANE_FREE;
        v->waiting = 0;
        v->speed = 700;
    }
    pursue(index);
}

static void try_spawn_officer(void)
{
    int x, y;
    if (spawn_pick(&x, &y) &&
        world_tile_at(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL) == TILE_PAVEMENT) {
        npc_spawn(x, y, LOOK_POLICE);
    }
}

/* A car across the road, with somebody next to it */
static void try_roadblock(void)
{
    uint8_t car = traffic_spawn_on_lane(POLICE, DRIVER_NONE);
    if (car != VEHICLE_NONE) {
        vehicle_t *v = vehicle_get(car);
        v->angle += 64;
        leave_car(v);
    }
}

void police_step(void)
{
    const player_t *player = player_get();
    uint8_t level = wanted_level(), cars = 0;
    bool seen = false, touching = false;

    npc_set_goal(player->x, player->y);
    officers = 0;
    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        npc_t *n = npc_get(i);
        if (n->state == NPC_FREE || n->look != LOOK_POLICE) {
            continue;
        }
        officers++;
        if (n->state == NPC_DEAD || n->state == NPC_DOWN) {
            continue;
        }
        seen |= spawn_on_screen(n->x, n->y);
        touching |= step_officer(n, level);
    }
    held = touching ? held + 1 : 0;

    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        vehicle_t *v = vehicle_get(i);
        if (v->driver == DRIVER_POLICE) {
            cars++;
            seen |= spawn_on_screen(v->x, v->y);
            step_car(i, level);
        }
    }
    wanted_step(seen);

    if (officers < max_officers[level]) {
        try_spawn_officer();
    }
    if (cars < max_cars[level]) {
        if (!vehicle_free_slots()) {
            traffic_make_room();
        }
        traffic_spawn_on_lane(POLICE, DRIVER_POLICE);
    }
    if (level >= 3 && vehicle_free_slots() > 1 && spawn_random() < 4) {
        try_roadblock();
    }
}
