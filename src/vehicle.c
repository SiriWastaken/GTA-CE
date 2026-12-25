#include "vehicle.h"

#include <stdlib.h>
#include <string.h>

#include "angle.h"
#include "config.h"
#include "world.h"

/* Three ways of handling from one model. The car wants to move along its angle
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
        int dx = abs(v->x - x);
        if (dx > limit) {
            continue;
        }
        int dy = abs(v->y - y);
        if (dy > limit) {
            continue;
        }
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
    }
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
        bounce(v);
    }
}
