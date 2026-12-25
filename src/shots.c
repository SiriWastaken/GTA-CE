#include "shots.h"

#include <stdlib.h>
#include <string.h>

#include "angle.h"
#include "config.h"
#include "npc.h"
#include "player.h"
#include "spawn.h"
#include "vehicle.h"
#include "wanted.h"
#include "world.h"

#define SUBSTEPS 2 /* so that nothing is jumped over */
#define BURN_STEPS 75

static const struct {
    uint8_t speed;  /* pixels per step */
    uint8_t life;   /* steps */
    uint8_t reload; /* steps */
    uint8_t damage; /* to a car */
    uint8_t range;  /* pixels to a person that is hit */
} kinds[WEAPONS] = {
    [PISTOL] = { 10, 14, 10, 12, 7 },
    [UZI] = { 10, 14, 3, 8, 7 },
    [ROCKET] = { 7, 30, 30, 0, 8 },
    [FLAME] = { 4, 14, 3, 6, 10 },
};

static shot_t shots[SHOT_COUNT];
static blast_t blasts[BLAST_COUNT];

void shots_init(void)
{
    memset(shots, 0, sizeof shots);
    memset(blasts, 0, sizeof blasts);
}

const shot_t *shot_get(uint8_t index)
{
    return &shots[index];
}

const blast_t *blast_get(uint8_t index)
{
    return &blasts[index];
}

uint8_t shots_fire(uint8_t weapon, int x, int y, uint8_t angle, bool police)
{
    for (uint8_t i = 0; i < SHOT_COUNT; i++) {
        if (shots[i].life) {
            continue;
        }
        if (weapon == FLAME) {
            angle += spawn_random() % 24 - 12;
        }
        /* angle_x is up to 127, so twice that is about a pixel. */
        uint8_t speed = kinds[weapon].speed * 2;
        shots[i] = (shot_t){
            .x = x, .y = y, .vx = angle_x(angle) * speed, .vy = angle_y(angle) * speed,
            .life = kinds[weapon].life, .weapon = weapon, .police = police,
        };
        break;
    }
    return kinds[weapon].reload;
}

static bool near(int ax, int ay, int bx, int by, uint8_t range)
{
    return abs(ax - bx) < range * UNITS_PER_PIXEL && abs(ay - by) < range * UNITS_PER_PIXEL;
}

void shots_explode(int x, int y)
{
    uint8_t oldest = 0;
    for (uint8_t i = 1; i < BLAST_COUNT; i++) {
        if (blasts[i].life < blasts[oldest].life) {
            oldest = i;
        }
    }
    blasts[oldest] = (blast_t){ x, y, BLAST_STEPS };

    player_killed(npc_hit(x, y, BLAST_RANGE, true));
    npc_scare(x, y, 120);
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        const vehicle_t *v = vehicle_get(i);
        if (v->driver != DRIVER_FREE && near(v->x, v->y, x, y, BLAST_RANGE)) {
            vehicle_hurt(i, 70);
        }
    }
    const player_t *player = player_get();
    if (player->vehicle == VEHICLE_NONE && near(player->x, player->y, x, y, BLAST_RANGE)) {
        player_hurt(60);
    }
    wanted_crime(HEAT_BLAST);
}

/* True if the shot is used up. */
static bool hit_something(const shot_t *s)
{
    uint8_t tile = world_tile_at(s->x / UNITS_PER_PIXEL, s->y / UNITS_PER_PIXEL);
    if (tile_solid(tile) && tile != TILE_WATER && tile != TILE_FENCE) {
        return true;
    }

    player_t *player = player_get();
    if (s->police) {
        if (!near(player->x, player->y, s->x, s->y, player->vehicle == VEHICLE_NONE ? 8 : 12)) {
            return false;
        }
        if (player->vehicle == VEHICLE_NONE) {
            player_hurt(8);
        } else {
            vehicle_hurt(player->vehicle, 5);
        }
        return true;
    }

    npc_hits_t hits = npc_hit(s->x, s->y, kinds[s->weapon].range, true);
    if (hits.people || hits.police) {
        player_killed(hits);
        return s->weapon != FLAME;
    }
    uint8_t car = vehicle_near(s->x, s->y, 11, player->vehicle);
    if (car == VEHICLE_NONE) {
        return false;
    }
    vehicle_hurt(car, kinds[s->weapon].damage);
    if (vehicle_get(car)->driver == DRIVER_POLICE) {
        wanted_crime(HEAT_SHOT);
    }
    return true;
}

static void step_shot(shot_t *s)
{
    s->life--;
    if (s->weapon == FLAME && s->life & 1) {
        /* There are many of these and they are slow, so look half as often. */
        s->x += s->vx;
        s->y += s->vy;
        return;
    }
    for (uint8_t i = 0; i < SUBSTEPS; i++) {
        s->x += s->vx / SUBSTEPS;
        s->y += s->vy / SUBSTEPS;
        if (hit_something(s)) {
            s->life = 0;
            break;
        }
    }
    if (!s->life && s->weapon == ROCKET) {
        shots_explode(s->x, s->y);
    }
}

static void blow_up(vehicle_t *v)
{
    if (v->driver == DRIVER_PLAYER) {
        player_get()->vehicle = VEHICLE_NONE;
        player_hurt(255);
        player_hurt(255); /* the first may only take the armour */
    } else if (v->driver == DRIVER_POLICE) {
        wanted_crime(HEAT_COP_CAR);
    }
    v->driver = DRIVER_FREE;
    player_reward(100);
    shots_explode(v->x, v->y);
}

static void step_car(vehicle_t *v)
{
    if (v->fuse && !--v->fuse) {
        blow_up(v);
        return;
    }
    if (v->damage < BROKEN) {
        return;
    }
    if (v->driver == DRIVER_TRAFFIC) {
        v->driver = DRIVER_NONE;
        v->bailed = true;
    }
    if (++v->burning == BURN_STEPS) {
        blow_up(v);
    }
}

void shots_step(void)
{
    for (uint8_t i = 0; i < SHOT_COUNT; i++) {
        if (shots[i].life) {
            step_shot(&shots[i]);
        }
    }
    for (uint8_t i = 0; i < BLAST_COUNT; i++) {
        if (blasts[i].life) {
            blasts[i].life--;
        }
    }
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        vehicle_t *v = vehicle_get(i);
        if (v->driver != DRIVER_FREE) {
            step_car(v);
        }
    }
}
