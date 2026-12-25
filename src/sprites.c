#include "sprites.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "gfx/gfx.h"
#include "npc.h"
#include "vehicle.h"

/* Colours in convimg.yaml that get swapped: all shades of one colour, then all
 * shades of the next. */
#define PAINT_FIRST 3
#define PAINT_SHADES 3
#define SHIRT_FIRST 18
#define SHIRT_SHADES 2

#define PERSON_FRAMES 3
#define PERSON_DOWN (person_num_tiles - 1)

/* The program carries a quarter of the headings in one colour. The rest is made
 * at the start and lives here. */
static uint8_t pool[41000];
static uint8_t *pool_next;

static const gfx_rletsprite_t *cars[VEHICLE_KINDS][16];
static const gfx_rletsprite_t *people[LOOKS][8 * PERSON_FRAMES + 1];

/* Unpacks a square sprite. An rlet line alternates between a see-through count
 * and a run of pixels, and ends when the counts add up to the width. */
static void unpack(const gfx_rletsprite_t *sprite, uint8_t *out)
{
    const uint8_t *in = sprite->data;

    for (uint8_t y = 0; y < sprite->height; y++) {
        uint8_t left = sprite->width;
        while (true) {
            uint8_t skip = *in++;
            memset(out, 0, skip);
            out += skip;
            left -= skip;
            if (!left) {
                break;
            }
            uint8_t run = *in++;
            memcpy(out, in, run);
            in += run;
            out += run;
            left -= run;
            if (!left) {
                break;
            }
        }
    }
}

/* Copies a sprite, turned clockwise by quarter turns and with shift added to
 * every pixel from first to first + shades - 1. NULL if the pool is full. */
static const gfx_rletsprite_t *copy(const gfx_rletsprite_t *sprite, uint8_t turns,
                                    uint8_t first, uint8_t shades, uint8_t shift)
{
    static uint8_t pixels[CAR_SIZE * CAR_SIZE];
    uint8_t size = sprite->width;

    /* The worst case is every other pixel see-through. */
    if (pool + sizeof pool - pool_next < 2 + size * (size * 3 / 2 + 2)) {
        return NULL;
    }
    unpack(sprite, pixels);

    /* Where the first pixel is, and how far to the next one and the next line */
    int start = 0, right = 1, down = size;
    switch (turns) {
        case 1: start = size * (size - 1); right = -size; down = 1; break;
        case 2: start = size * size - 1; right = -1; down = -size; break;
        case 3: start = size - 1; right = size; down = -1; break;
    }

    uint8_t *made = pool_next, *out = made;
    *out++ = size;
    *out++ = size;
    for (uint8_t y = 0; y < size; y++, start += down) {
        const uint8_t *in = pixels + start;
        uint8_t left = size;
        while (left) {
            uint8_t *count = out++;
            *count = 0;
            for (; left && !*in; left--, in += right) {
                ++*count;
            }
            if (!left) {
                break;
            }
            count = out++;
            *count = 0;
            for (; left && *in; left--, in += right) {
                ++*count;
                *out++ = (uint8_t)(*in - first) < shades ? *in + shift : *in;
            }
        }
    }
    pool_next = out;
    return (const gfx_rletsprite_t *)made;
}

void sprites_init(void)
{
    static const uint8_t shapes[VEHICLE_KINDS] = {
        [SEDAN] = 0, [SPORTS] = 1, [TAXI] = 0, [POLICE] = 0, [VAN] = 2,
    };

    pool_next = pool;
    for (uint8_t kind = 0; kind < VEHICLE_KINDS; kind++) {
        for (uint8_t heading = 0; heading < 16; heading++) {
            cars[kind][heading] = copy(car_tiles[shapes[kind] * 4 + heading % 4], heading / 4,
                                       PAINT_FIRST, PAINT_SHADES, kind * PAINT_SHADES);
        }
    }
    for (uint8_t look = 0; look < LOOKS; look++) {
        for (uint8_t i = 0; i < 8 * PERSON_FRAMES; i++) {
            uint8_t heading = i / PERSON_FRAMES, frame = i % PERSON_FRAMES;
            people[look][i] = copy(person_tiles[heading % 2 * PERSON_FRAMES + frame], heading / 2,
                                   SHIRT_FIRST, SHIRT_SHADES, look * SHIRT_SHADES);
        }
        people[look][8 * PERSON_FRAMES] =
            copy(person_tiles[PERSON_DOWN], 0, SHIRT_FIRST, SHIRT_SHADES, look * SHIRT_SHADES);
    }
}

const gfx_rletsprite_t *sprite_car(uint8_t kind, uint8_t heading)
{
    return cars[kind][heading];
}

const gfx_rletsprite_t *sprite_person(uint8_t look, uint8_t heading, uint8_t frame)
{
    return people[look][heading * PERSON_FRAMES + frame];
}

const gfx_rletsprite_t *sprite_person_down(uint8_t look)
{
    return people[look][8 * PERSON_FRAMES];
}
