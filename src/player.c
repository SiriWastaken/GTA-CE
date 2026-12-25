#include "player.h"

#include <stdlib.h>
#include <string.h>

#include "angle.h"
#include "config.h"
#include "message.h"
#include "npc.h"
#include "shots.h"
#include "spawn.h"
#include "vehicle.h"
#include "wanted.h"
#include "world.h"

/* Tile on the pavement between downtown, a park and a car park */
#define START_X 104
#define START_Y 120
#define HALF_SIZE 5 /* pixels */

/* 1/256 pixel per step. The diagonal one is WALK / sqrt(2). */
#define WALK 512
#define WALK_DIAGONAL 362

#define REACH 24        /* pixels to the centre of a car you can get into */
#define CAR_RADIUS 11   /* pixels; how close you can walk to a car's centre */
#define EXIT_SPEED 256  /* fastest you can get out at */
#define HURT_SPEED 400  /* slowest a car can knock somebody over at */
#define PUNCH_STEPS 8
#define FUSE_STEPS 150

static player_t player;

player_t *player_get(void)
{
    return &player;
}

void player_init(void)
{
    player = (player_t){ .lives = LIVES_START, .multiplier = 1 };
    player_place(START_X, START_Y);
}

void player_place(uint8_t tile_x, uint8_t tile_y)
{
    player.x = TILE_CENTER(tile_x);
    player.y = TILE_CENTER(tile_y);
    player.heading = 4;
    player.stride = player.punch = player.reload = 0;
    player.vehicle = VEHICLE_NONE;
    player.health = HEALTH_MAX;
    player.armour = 0;
    player.weapon = FIST;
    memset(player.ammo, 0, sizeof player.ammo);
}

void player_hurt(uint8_t amount)
{
    uint8_t absorbed = amount < player.armour ? amount : player.armour;

    player.armour -= absorbed;
    amount -= absorbed;
    player.health = amount < player.health ? player.health - amount : 0;
}

void player_reward(unsigned points)
{
    player.money += points * player.multiplier;
    if (player.money > MONEY_MAX) {
        player.money = MONEY_MAX;
    }
}

void player_killed(npc_hits_t hits)
{
    player.kills += hits.people + hits.police;
    for (; hits.people; hits.people--) {
        player_reward(50);
        wanted_crime(HEAT_KILL);
    }
    for (; hits.police; hits.police--) {
        player_reward(200);
        wanted_crime(HEAT_COP_KILL);
    }
}

void player_give(weapon_t weapon, uint8_t ammo)
{
    player.ammo[weapon] = ammo > 255 - player.ammo[weapon] ? 255 : player.ammo[weapon] + ammo;
    player.weapon = weapon;
}

const char *weapon_name(uint8_t weapon)
{
    static const char *const names[WEAPONS] = { "FISTS", "PISTOL", "UZI", "ROCKET", "FLAME" };
    return names[weapon];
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
        wanted_crime(HEAT_THEFT);
        player_reward(10);
    } else if (v->driver == DRIVER_POLICE) {
        npc_spawn(player.x, player.y, LOOK_POLICE);
        wanted_crime(HEAT_COP_CAR);
        player_reward(50);
    }
    v->driver = DRIVER_PLAYER;
    v->speed = 0;
    player.vehicle = car;
    player.stride = 0;
    message_show(vehicle_name(v->kind));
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
    npc_hits_t hits =
        npc_hit(player.x + angle_x(angle) * 24, player.y + angle_y(angle) * 24, 10, false);
    if (hits.people || hits.police) {
        npc_scare(player.x, player.y, 80);
        wanted_crime(hits.police ? HEAT_COP_CAR : HEAT_PUNCH);
        player_reward(10);
    }
}

static void next_weapon(void)
{
    do {
        player.weapon = (player.weapon + 1) % WEAPONS;
    } while (player.weapon != FIST && !player.ammo[player.weapon]);
}

static void attack(void)
{
    if (player.weapon == FIST) {
        if (!player.punch) {
            punch();
        }
        return;
    }
    if (player.reload) {
        return;
    }
    uint8_t angle = player.heading * 32;
    player.reload = shots_fire(player.weapon, player.x + angle_x(angle) * 16,
                               player.y + angle_y(angle) * 16, angle, false);
    if (!(spawn_random() & 3)) {
        npc_scare(player.x, player.y, 90);
        wanted_crime(HEAT_SHOT);
    }
    if (!--player.ammo[player.weapon]) {
        player.weapon = FIST;
    }
}

static void run_people_over(const vehicle_t *v)
{
    if (abs(v->vx) + abs(v->vy) < HURT_SPEED) {
        return;
    }
    npc_scare(v->x + v->vx * 16, v->y + v->vy * 16, 40);
    player_killed(npc_hit(v->x, v->y, 13, true));
}

void player_step(const controls_t *controls)
{
    if (player.punch) {
        player.punch--;
    }
    if (player.reload) {
        player.reload--;
    }
    if (controls->use) {
        if (player.vehicle == VEHICLE_NONE) {
            get_in();
        } else {
            get_out();
        }
    }
    if (controls->swap) {
        next_weapon();
    }
    if (player.vehicle == VEHICLE_NONE) {
        walk(controls->dx, controls->dy);
        if (controls->fire) {
            attack();
        }
        return;
    }
    vehicle_drive(player.vehicle, -controls->dy, controls->dx);
    vehicle_t *v = vehicle_get(player.vehicle);
    if (controls->fire && v->bomb) {
        v->bomb = false;
        v->fuse = FUSE_STEPS;
        message_show("BOMB ARMED! GET OUT!");
    }
    player.x = v->x;
    player.y = v->y;
    run_people_over(v);
}
