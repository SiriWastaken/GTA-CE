#include "player.h"

#include <stdlib.h>

#include "angle.h"
#include "config.h"
#include "npc.h"
#include "vehicle.h"
#include "world.h"

/* On the pavement between downtown, a park and a car park */
#define SPAWN_X TILE_CENTER(104)
#define SPAWN_Y TILE_CENTER(120)
#define HALF_SIZE 5 /* pixels */

/* 1/256 pixel per step. The diagonal one is WALK / sqrt(2). */
#define WALK 512
#define WALK_DIAGONAL 362

#define REACH 24        /* pixels to the centre of a car you can get into */
#define CAR_RADIUS 11   /* pixels; how close you can walk to a car's centre */
#define EXIT_SPEED 256  /* fastest you can get out at */
#define HURT_SPEED 400  /* slowest a car can knock somebody over at */
#define PUNCH_STEPS 8

static player_t player;

const player_t *player_get(void)
{
    return &player;
}

void player_init(void)
{
    player = (player_t){
        .x = SPAWN_X, .y = SPAWN_Y, .heading = 4, .vehicle = VEHICLE_NONE,
    };
}

uint8_t walk_frame(uint8_t stride)
{
    static const uint8_t frames[4] = { 1, 0, 2, 0 };

    return stride ? frames[stride / 4 % 4] : 0;
}

static bool blocked(int x, int y)
{
    if (world_blocked(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL, HALF_SIZE)) {
        return true;
    }
    uint8_t car = vehicle_near(x, y, CAR_RADIUS, VEHICLE_NONE);
    if (car == VEHICLE_NONE) {
        return false;
    }
    /* Moving away from a car is always allowed, or it could trap you. */
    const vehicle_t *v = vehicle_get(car);
    return abs(v->x - x) + abs(v->y - y) < abs(v->x - player.x) + abs(v->y - player.y);
}

static void walk(int dx, int dy)
{
    static const uint8_t headings[3][3] = { { 7, 0, 1 }, { 6, 0, 2 }, { 5, 4, 3 } };

    if (!dx && !dy) {
        player.stride = 0;
        return;
    }
    player.heading = headings[dy + 1][dx + 1];
    player.stride++;

    /* One axis at a time, so walking into a wall at an angle slides along it. */
    int speed = dx && dy ? WALK_DIAGONAL : WALK;
    int x = player.x + dx * speed;
    int y = player.y + dy * speed;
    if (!blocked(x, player.y)) {
        player.x = x;
    }
    if (!blocked(player.x, y)) {
        player.y = y;
    }
}

static void get_in(void)
{
    uint8_t car = vehicle_near(player.x, player.y, REACH, VEHICLE_NONE);

    if (car == VEHICLE_NONE) {
        return;
    }
    vehicle_t *v = vehicle_get(car);
    if (v->driver == DRIVER_TRAFFIC) {
        npc_eject(player.x, player.y);
    }
    v->driver = DRIVER_PLAYER;
    v->speed = 0;
    player.vehicle = car;
    player.stride = 0;
}

/* Steps out on the first free side: left, right, behind, then in front. */
static void get_out(void)
{
    static const uint8_t sides[4] = { 192, 64, 128, 0 };
    vehicle_t *v = vehicle_get(player.vehicle);

    if (abs(v->speed) > EXIT_SPEED) {
        return;
    }
    for (uint8_t i = 0; i < 4; i++) {
        uint8_t angle = v->angle + sides[i];
        uint8_t distance = i < 2 ? 14 : 19;
        int x = v->x + angle_x(angle) * distance * 2;
        int y = v->y + angle_y(angle) * distance * 2;
        if (!world_blocked(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL, HALF_SIZE) &&
            vehicle_near(x, y, CAR_RADIUS, player.vehicle) == VEHICLE_NONE) {
            v->driver = DRIVER_NONE;
            player.vehicle = VEHICLE_NONE;
            player.x = x;
            player.y = y;
            player.heading = (uint8_t)(angle + 16) >> 5;
            return;
        }
    }
}

static void punch(void)
{
    uint8_t angle = player.heading * 32;

    player.punch = PUNCH_STEPS;
    if (npc_knock(player.x + angle_x(angle) * 24, player.y + angle_y(angle) * 24, 10)) {
        npc_scare(player.x, player.y, 80);
    }
}

static void run_people_over(const vehicle_t *v)
{
    if (abs(v->vx) + abs(v->vy) < HURT_SPEED) {
        return;
    }
    npc_scare(v->x + v->vx * 16, v->y + v->vy * 16, 40);
    npc_knock(v->x, v->y, 13);
}

void player_step(const controls_t *controls)
{
    if (player.punch) {
        player.punch--;
    }
    if (controls->use) {
        if (player.vehicle == VEHICLE_NONE) {
            get_in();
        } else {
            get_out();
        }
    }
    if (player.vehicle == VEHICLE_NONE) {
        walk(controls->dx, controls->dy);
        if (controls->punch && !player.punch) {
            punch();
        }
        return;
    }
    vehicle_drive(player.vehicle, -controls->dy, controls->dx);
    const vehicle_t *v = vehicle_get(player.vehicle);
    player.x = v->x;
    player.y = v->y;
    run_people_over(v);
}
