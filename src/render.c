#include "render.h"

#include <graphx.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "angle.h"
#include "colors.h"
#include "config.h"
#include "crates.h"
#include "game.h"
#include "gfx/gfx.h"
#include "gfx/places.h"
#include "hud.h"
#include "mission.h"
#include "npc.h"
#include "player.h"
#include "shots.h"
#include "spawn.h"
#include "sprites.h"
#include "tile_row.h"
#include "vehicle.h"
#include "wanted.h"
#include "world.h"

#define VIEW_WIDTH GFX_LCD_WIDTH
#define CRATE_SIZE 12

_Static_assert(sizeof tileset_data == TILE_COUNT * TILE_SIZE * TILE_SIZE, "tileset.png does not match world.h");

/* One more than fits, for when the edge tiles are cut */
#define VIEW_COLUMNS (VIEW_WIDTH / TILE_SIZE + 1)
#define VIEW_ROWS (VIEW_HEIGHT / TILE_SIZE + 1)

/* Tile numbers for the part of the world on screen. The chunk pool is not in
 * reading order, so tile_row cannot use it directly. */
static uint8_t view[VIEW_ROWS][VIEW_COLUMNS];
static int view_x, view_y; /* top left tile, or -1 if out of date */

static int camera_x, camera_y; /* top left pixel of the screen in the world */

void render_init(void)
{
    sprites_init();
    gfx_Begin();
    gfx_SetPalette(palette, sizeof_palette, 0);
    gfx_SetClipRegion(0, 0, VIEW_WIDTH, VIEW_HEIGHT);
    gfx_SetTextFGColor(COLOR_WHITE);
    gfx_SetDrawBuffer();

    render_reset();
}

void render_reset(void)
{
    view_x = view_y = -1;
    hud_init();
}

void render_shutdown(void)
{
    gfx_End();
}

/* Centres the view on the player but keeps it inside the map. */
static int camera_axis(int player, int view)
{
    int start = player / UNITS_PER_PIXEL - view / 2;
    if (start < 0) {
        return 0;
    }
    return start > WORLD_PIXELS - view ? WORLD_PIXELS - view : start;
}

static void update_view(int tile_x, int tile_y)
{
    if (tile_x == view_x && tile_y == view_y) {
        return;
    }
    view_x = tile_x;
    view_y = tile_y;
    for (uint8_t row = 0; row < VIEW_ROWS; row++) {
        world_copy_row(tile_x, tile_y + row, VIEW_COLUMNS, view[row]);
    }
}

static void draw_tiles(void)
{
    update_view(camera_x / TILE_SIZE, camera_y / TILE_SIZE);
    const uint8_t *map = view[0];
    uint8_t *dst = gfx_vbuffer[0];
    uint8_t cut_x = camera_x % TILE_SIZE;
    uint8_t line = camera_y % TILE_SIZE;

    for (uint8_t left = VIEW_HEIGHT; left; map += VIEW_COLUMNS) {
        uint8_t lines = TILE_SIZE - line;
        if (lines > left) {
            lines = left;
        }
        if (cut_x) {
            /* The last tile runs over into the start of the next screen line.
             * The first tile is drawn after it and covers that again. */
            uint8_t width = TILE_SIZE - cut_x;
            tile_row(dst + width, map + 1, VIEW_WIDTH / TILE_SIZE, line, lines);
            tile_right_part(dst, *map, width, line, lines);
        } else {
            tile_row(dst, map, VIEW_WIDTH / TILE_SIZE, line, lines);
        }
        dst += lines * GFX_LCD_WIDTH;
        left -= lines;
        line = 0;
    }
    /* The very last tile ran over into the HUD. */
    memset(dst, COLOR_BLACK, TILE_SIZE);
}

/* Draws a sprite centred on a world position, if any of it is on screen. */
static void draw_centered(const gfx_rletsprite_t *sprite, int x, int y, uint8_t size)
{
    int left = x - camera_x * UNITS_PER_PIXEL, top = y - camera_y * UNITS_PER_PIXEL;
    int margin = size * (UNITS_PER_PIXEL / 2);

    /* Dividing is slow, so only do it for what can be seen. */
    if (left > -margin && left < VIEW_WIDTH * UNITS_PER_PIXEL + margin && top > -margin &&
        top < VIEW_HEIGHT * UNITS_PER_PIXEL + margin) {
        gfx_RLETSprite(sprite, (left - margin) / UNITS_PER_PIXEL, (top - margin) / UNITS_PER_PIXEL);
    }
}

static void draw_cars(void)
{
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        const vehicle_t *v = vehicle_get(i);
        if (v->driver != DRIVER_FREE) {
            draw_centered(sprite_car(v->kind, (uint8_t)(v->angle + 8) >> 4), v->x, v->y, CAR_SIZE);
        }
    }
}

static void draw_people(bool down)
{
    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        const npc_t *n = npc_get(i);
        if (n->state == NPC_FREE || (n->state == NPC_DOWN || n->state == NPC_DEAD) != down) {
            continue;
        }
        const gfx_rletsprite_t *sprite =
            down ? sprite_person_down(n->look)
                 : sprite_person(n->look, n->direction * 2, walk_frame(n->stride));
        draw_centered(sprite, n->x, n->y, PERSON_SIZE);
    }
}

static void draw_player(void)
{
    const player_t *player = player_get();

    if (game_state() != GAME_PLAY) {
        draw_centered(sprite_person_down(LOOK_PLAYER), player->x, player->y, PERSON_SIZE);
    } else if (player->vehicle == VEHICLE_NONE) {
        uint8_t frame = player->punch ? 1 : walk_frame(player->stride);
        draw_centered(sprite_person(LOOK_PLAYER, player->heading, frame), player->x, player->y, PERSON_SIZE);
    }
}

static void draw_crates(void)
{
    for (uint8_t i = 0; i < CRATES; i++) {
        const crate_place_t *place = &crate_places[i];
        /* Unsigned, so tiles before the view count as far away. */
        if ((uint8_t)(place->x - view_x) < VIEW_COLUMNS &&
            (uint8_t)(place->y - view_y) < VIEW_ROWS && crate_present(i)) {
            draw_centered(crate_tiles[place->kind], TILE_CENTER(place->x), TILE_CENTER(place->y),
                          CRATE_SIZE);
        }
    }
}

/* A square of colour centred on a world position */
static void draw_dot(int x, int y, uint8_t size, uint8_t color)
{
    gfx_SetColor(color);
    gfx_FillRectangle(x / UNITS_PER_PIXEL - camera_x - size / 2,
                      y / UNITS_PER_PIXEL - camera_y - size / 2, size, size);
}

static void draw_shots(void)
{
    for (uint8_t i = 0; i < SHOT_COUNT; i++) {
        const shot_t *s = shot_get(i);
        if (!s->life) {
            continue;
        }
        switch (s->weapon) {
            case FLAME: draw_dot(s->x, s->y, 3 + (14 - s->life) / 2, s->life & 1 ? COLOR_ORANGE : COLOR_YELLOW); break;
            case ROCKET: draw_dot(s->x, s->y, 4, COLOR_ORANGE); break;
            default: draw_dot(s->x, s->y, 2, COLOR_WHITE); break;
        }
    }
}

static void draw_circle(int x, int y, uint8_t radius, uint8_t color)
{
    gfx_SetColor(color);
    gfx_FillCircle(x / UNITS_PER_PIXEL - camera_x, y / UNITS_PER_PIXEL - camera_y, radius);
}

static void draw_blasts(void)
{
    for (uint8_t i = 0; i < BLAST_COUNT; i++) {
        const blast_t *b = blast_get(i);
        if (b->life && spawn_on_screen(b->x, b->y)) {
            uint8_t age = BLAST_STEPS - b->life;
            draw_circle(b->x, b->y, 8 + age * 2, b->life < 4 ? COLOR_GREY : COLOR_ORANGE);
            if (b->life > 5) {
                draw_circle(b->x, b->y, 4 + age, COLOR_YELLOW);
            }
        }
    }
}

/* Fire on broken cars, lights on police cars and a warning on armed bombs */
static void draw_car_lights(void)
{
    static uint8_t frame;
    bool alarm = wanted_level();

    frame++;
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        const vehicle_t *v = vehicle_get(i);
        if (v->driver == DRIVER_FREE || !spawn_on_screen(v->x, v->y)) {
            continue;
        }
        if (v->damage >= BROKEN) {
            draw_circle(v->x, v->y, 4 + (frame & 3), frame & 4 ? COLOR_ORANGE : COLOR_YELLOW);
        } else if (v->fuse) {
            draw_dot(v->x, v->y, 4, frame & 4 ? COLOR_RED : COLOR_WHITE);
        } else if (v->driver == DRIVER_POLICE && alarm) {
            draw_dot(v->x, v->y, 4, frame & 4 ? COLOR_RED : COLOR_BLUE);
        }
    }
}

/* An arrow next to the player, or a mark on the goal once it is close */
static void draw_goal(void)
{
    const player_t *player = player_get();
    int x, y;

    if (!mission_goal(&x, &y)) {
        return;
    }
    gfx_SetColor(mission_running() ? COLOR_YELLOW : COLOR_WHITE);
    int dx = (x - player->x) / UNITS_PER_PIXEL, dy = (y - player->y) / UNITS_PER_PIXEL;
    if (abs(dx) < 60 && abs(dy) < 60) {
        gfx_Rectangle(x / UNITS_PER_PIXEL - camera_x - 11, y / UNITS_PER_PIXEL - camera_y - 11, 22, 22);
        return;
    }
    uint8_t angle = angle_to(dx, dy);
    int center_x = player->x / UNITS_PER_PIXEL - camera_x;
    int center_y = player->y / UNITS_PER_PIXEL - camera_y;
    gfx_FillTriangle(center_x + angle_x(angle) * 36 / 128, center_y + angle_y(angle) * 36 / 128,
                     center_x + angle_x(angle + 10) * 26 / 128, center_y + angle_y(angle + 10) * 26 / 128,
                     center_x + angle_x(angle - 10) * 26 / 128, center_y + angle_y(angle - 10) * 26 / 128);
}

void render_frame(clock_t simulation)
{
    camera_x = camera_axis(player_get()->x, VIEW_WIDTH);
    camera_y = camera_axis(player_get()->y, VIEW_HEIGHT);

    /* Without this the first draw call waits for the screen, and that wait
     * would be counted as drawing. */
    gfx_Wait();
    clock_t start = clock();
    draw_tiles();
    draw_people(true); /* on the ground, so under everything else */
    draw_crates();
    draw_people(false);
    draw_player();
    draw_shots();
    draw_cars();
    draw_car_lights();
    draw_blasts();
    draw_goal();
    hud_draw_messages();
    hud_draw();
    hud_count_frame(simulation, clock() - start);
    gfx_SwapDraw();
}
