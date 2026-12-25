#include "vehicle.h"

#include <stdlib.h>
#include <string.h>

#include "angle.h"
#include "config.h"
#include "world.h"

/* All ways of handling from one model. The car wants to move along its angle
 * at speed. Every step its real velocity closes grip / 8 of the gap, so a low
 * grip makes it slide in corners. */
typedef struct {
    const char *name;
    int top_speed;
    int acceleration;
    int brake;
    uint8_t turn; /* angle per step at full steering */
    uint8_t grip; /* 1 to 8 */
} handling_t;

static const handling_t handling[VEHICLE_KINDS] = {
    [SEDAN] = { "SEDAN", 1000, 20, 60, 6, 6 },
    [SPORTS] = { "SPORTS", 1500, 36, 70, 7, 2 },
    [TAXI] = { "TAXI", 850, 28, 80, 7, 8 },
    [POLICE] = { "POLICE CAR", 1250, 32, 80, 7, 6 },
    [VAN] = { "VAN", 700, 14, 45, 5, 7 },
};

static vehicle_t vehicles[VEHICLE_COUNT];

void vehicle_init(void)
{
    memset(vehicles, 0, sizeof vehicles);
}

vehicle_t *vehicle_get(uint8_t index)
{
    return &vehicles[index];
}

const char *vehicle_name(uint8_t kind)
{
    return handling[kind].name;
}

uint8_t vehicle_free_slots(void)
{
    uint8_t n = 0;
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        n += vehicles[i].driver == DRIVER_FREE;
    }
    return n;
}

void vehicle_hurt(uint8_t index, uint8_t amount)
{
    vehicle_t *v = &vehicles[index];
    v->damage = amount > BROKEN - v->damage ? BROKEN : v->damage + amount;
}

uint8_t vehicle_spawn(int x, int y, uint8_t angle, vehicle_kind_t kind, driver_t driver)
{
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        if (vehicles[i].driver == DRIVER_FREE) {
            vehicles[i] = (vehicle_t){
                .x = x, .y = y, .angle = angle, .kind = kind, .driver = driver,
                .lane = angle >> 6,
            };
            return i;
        }
    }
    return VEHICLE_NONE;
}

uint8_t vehicle_near(int x, int y, uint8_t range, uint8_t skip)
{
    int limit = range * UNITS_PER_PIXEL;
    int best = limit + 1;
    uint8_t found = VEHICLE_NONE;

    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        const vehicle_t *v = &vehicles[i];
        if (v->driver == DRIVER_FREE || i == skip) {
            continue;
        }
        /* One unsigned test per axis is faster than two. */
        int dx = v->x - x, dy = v->y - y;
        if ((unsigned)(dx + limit) > (unsigned)limit * 2 ||
            (unsigned)(dy + limit) > (unsigned)limit * 2) {
            continue;
        }
        dx = abs(dx);
        dy = abs(dy);
        /* Close enough to the real distance, without a square root. */
        int distance = dx > dy ? dx + dy / 2 : dy + dx / 2;
        if (distance < best) {
            best = distance;
            found = i;
        }
    }
    return found;
}

/* The body is two 12-pixel squares, 5 pixels ahead of and behind the centre. */
static bool fits(int x, int y, uint8_t angle)
{
    int px = x / UNITS_PER_PIXEL, py = y / UNITS_PER_PIXEL;
    int ox = angle_x(angle) * 5 / 128, oy = angle_y(angle) * 5 / 128;

    return !world_blocked(px + ox, py + oy, 6) && !world_blocked(px - ox, py - oy, 6);
}

/* Shoves a car that is in the way. True if this one has to stop. */
static bool hit_other(uint8_t index, int x, int y)
{
    vehicle_t *v = &vehicles[index];
    uint8_t other_index = vehicle_near(x, y, 18, index);

    if (other_index == VEHICLE_NONE) {
        return false;
    }
    vehicle_t *other = &vehicles[other_index];
    int dx = (other->x - v->x) / UNITS_PER_PIXEL, dy = (other->y - v->y) / UNITS_PER_PIXEL;
    if (dx * v->vx + dy * v->vy <= 0) {
        return false; /* already moving apart */
    }
    if (other->driver == DRIVER_TRAFFIC) {
        other->driver = DRIVER_NONE;
        other->bailed = true;
    }
    other->lane = LANE_FREE;
    uint8_t impact = (abs(v->vx) + abs(v->vy)) / 128;
    vehicle_hurt(index, impact / 2);
    vehicle_hurt(other_index, impact);
    other->vx += v->vx / 2;
    other->vy += v->vy / 2;
    return true;
}

static void bounce(vehicle_t *v)
{
    v->vx = -v->vx / 4;
    v->vy = -v->vy / 4;
    v->speed = -v->speed / 4;
}

static void move(uint8_t index)
{
    vehicle_t *v = &vehicles[index];
    int x = v->x + v->vx, y = v->y + v->vy;

    if (hit_other(index, x, y)) {
        bounce(v);
    } else if (fits(x, y, v->angle)) {
        v->x = x;
        v->y = y;
    } else if (abs(v->vy) > abs(v->vx) && fits(v->x, y, v->angle)) {
        v->y = y; /* scraping along a wall */
        v->vx = 0;
        v->speed -= v->speed / 16;
    } else if (abs(v->vx) > abs(v->vy) && fits(x, v->y, v->angle)) {
        v->x = x;
        v->vy = 0;
        v->speed -= v->speed / 16;
    } else {
        vehicle_hurt(index, (abs(v->vx) + abs(v->vy)) / 256);
        bounce(v);
    }
}

void vehicle_drive(uint8_t index, int throttle, int steer)
{
    vehicle_t *v = &vehicles[index];
    const handling_t *h = &handling[v->kind];

    if (throttle > 0) {
        v->speed += v->speed < 0 ? h->brake : h->acceleration;
        if (v->speed > h->top_speed) {
            v->speed = h->top_speed;
        }
    } else if (throttle < 0) {
        v->speed -= v->speed > 0 ? h->brake : h->acceleration;
        if (v->speed < -h->top_speed / 3) {
            v->speed = -h->top_speed / 3;
        }
    } else if (abs(v->speed) <= 8) {
        v->speed = 0;
    } else {
        v->speed -= v->speed > 0 ? 8 : -8;
    }

    if (steer && v->speed) {
        /* Slow cars turn less, and reversing swaps the direction. */
        int speed = abs(v->speed);
        int turn = speed >= 512 ? h->turn : h->turn * speed / 512 + 1;
        uint8_t angle = v->angle + ((steer > 0) == (v->speed > 0) ? turn : -turn);
        if (fits(v->x, v->y, angle)) {
            v->angle = angle;
        }
    }

    /* A shoved car has nobody on the brake, so let it slide. */
    uint8_t grip = v->driver == DRIVER_NONE ? 1 : h->grip;

    /* At most 1500 * 127, so this fits in 24 bits. */
    v->vx += (v->speed * angle_x(v->angle) / 128 - v->vx) * grip / 8;
    v->vy += (v->speed * angle_y(v->angle) / 128 - v->vy) * grip / 8;
    if (!v->speed && abs(v->vx) < 8 && abs(v->vy) < 8) {
        v->vx = v->vy = 0; /* rounding would keep it creeping forever */
    }
    if (v->vx || v->vy) {
        move(index);
    }
}

void vehicle_step_empty(void)
{
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        vehicle_t *v = &vehicles[i];
        if (v->driver == DRIVER_NONE && (v->speed || v->vx || v->vy)) {
            vehicle_drive(i, 0, 0);
        }
    }
}
