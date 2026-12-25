#include "sprites.h"

#include <stdbool.h>
#include <stddef.h>

#include "gfx/gfx.h"
#include "vehicle.h"

/* Paint colours in convimg.yaml: PAINT_SHADES entries per colour, in order. */
#define PAINT_FIRST 3
#define PAINT_SHADES 3

#define CAR_HEADINGS 16

/* Copies with other colours live here, so the program only carries one set. */
static uint8_t pool[14000];
static uint8_t *pool_next;

static const gfx_rletsprite_t *cars[VEHICLE_KINDS][CAR_HEADINGS];

/* Copies a sprite, adding shift to every pixel from first to first + shades - 1.
 * An rlet line alternates between a see-through count and a run of pixels, and
 * ends when the counts add up to the width. */
static const gfx_rletsprite_t *recolor(const gfx_rletsprite_t *sprite, uint8_t first,
                                       uint8_t shades, uint8_t shift)
{
    /* The worst case is every other pixel see-through. */
    size_t worst = 2 + sprite->height * (sprite->width * 3 / 2 + 2);
    if ((size_t)(pool + sizeof pool - pool_next) < worst) {
        return sprite;
    }

    uint8_t *start = pool_next, *out = start;
    const uint8_t *in = sprite->data;
    *out++ = sprite->width;
    *out++ = sprite->height;
    for (uint8_t y = 0; y < sprite->height; y++) {
        uint8_t left = sprite->width;
        while (true) {
            left -= *out++ = *in++;
            if (!left) {
                break;
            }
            uint8_t run = *out++ = *in++;
            left -= run;
            while (run--) {
                uint8_t color = *in++;
                *out++ = (uint8_t)(color - first) < shades ? color + shift : color;
            }
            if (!left) {
                break;
            }
        }
    }
    pool_next = out;
    return (const gfx_rletsprite_t *)start;
}

void sprites_init(void)
{
    pool_next = pool;
    for (uint8_t heading = 0; heading < CAR_HEADINGS; heading++) {
        cars[0][heading] = car_tiles[heading];
        for (uint8_t kind = 1; kind < VEHICLE_KINDS; kind++) {
            cars[kind][heading] =
                recolor(car_tiles[heading], PAINT_FIRST, PAINT_SHADES, kind * PAINT_SHADES);
        }
    }
}

const gfx_rletsprite_t *sprite_car(uint8_t color, uint8_t heading)
{
    return cars[color][heading];
}
