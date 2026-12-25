#include "render.h"

#include <graphx.h>
#include <string.h>
#include <time.h>

#include "config.h"
#include "gfx/gfx.h"
#include "npc.h"
#include "player.h"
#include "sprites.h"
#include "tile_row.h"
#include "vehicle.h"
#include "world.h"

#define VIEW_WIDTH GFX_LCD_WIDTH
#define VIEW_HEIGHT 224
#define HUD_HEIGHT (GFX_LCD_HEIGHT - VIEW_HEIGHT)

enum { COLOR_BLACK = 1, COLOR_WHITE }; /* fixed in convimg.yaml */

_Static_assert(sizeof tileset_data == TILE_COUNT * TILE_SIZE * TILE_SIZE, "tileset.png does not match world.h");

/* One more than fits, for when the edge tiles are cut */
#define VIEW_COLUMNS (VIEW_WIDTH / TILE_SIZE + 1)
#define VIEW_ROWS (VIEW_HEIGHT / TILE_SIZE + 1)

#define STAT_FRAMES 16

/* Tile numbers for the part of the world on screen. The chunk pool is not in
 * reading order, so tile_row cannot use it directly. */
static uint8_t view[VIEW_ROWS][VIEW_COLUMNS];
static int view_x, view_y; /* top left tile, or -1 if out of date */

/* Totals over the last STAT_FRAMES frames, in clock ticks. */
static struct {
    uint8_t frames;
    clock_t since, simulation, draw;
} stats;

static int camera_x, camera_y; /* top left pixel of the screen in the world */

static uint8_t hud_dirty; /* buffers whose HUD is out of date */

void render_init(void)
{
    sprites_init();
    gfx_Begin();
    gfx_SetPalette(palette, sizeof_palette, 0);
    gfx_SetClipRegion(0, 0, VIEW_WIDTH, VIEW_HEIGHT);
    gfx_SetTextFGColor(COLOR_WHITE);
    gfx_SetDrawBuffer();

    view_x = view_y = -1;
    hud_dirty = 2;
    stats.since = clock();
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
    int left = x / UNITS_PER_PIXEL - camera_x - size / 2;
    int top = y / UNITS_PER_PIXEL - camera_y - size / 2;

    if (left > -size && left < VIEW_WIDTH && top > -size && top < VIEW_HEIGHT) {
        gfx_RLETSprite(sprite, left, top);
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
        if (n->state == NPC_FREE || (n->state == NPC_DOWN) != down) {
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

    if (player->vehicle == VEHICLE_NONE) {
        uint8_t frame = player->punch ? 1 : walk_frame(player->stride);
        draw_centered(sprite_person(LOOK_PLAYER, player->heading, frame), player->x, player->y, PERSON_SIZE);
    }
}

/* Prints ticks / STAT_FRAMES as milliseconds with one decimal. */
static void print_ms(clock_t ticks)
{
    unsigned tenths = ticks * 10000 / CLOCKS_PER_SEC / STAT_FRAMES;
    gfx_PrintUInt(tenths / 10, 1);
    gfx_PrintChar('.');
    gfx_PrintUInt(tenths % 10, 1);
}

/* The HUD changes rarely, so it is redrawn only when dirty. */
static void draw_hud(void)
{
    static clock_t shown_simulation, shown_draw;
    static unsigned shown_fps;
    static uint8_t shown_vehicle = VEHICLE_NONE;

    if (stats.frames == STAT_FRAMES) {
        clock_t now = clock();
        shown_fps = STAT_FRAMES * CLOCKS_PER_SEC / (now - stats.since);
        shown_simulation = stats.simulation;
        shown_draw = stats.draw;
        stats.frames = 0;
        stats.simulation = stats.draw = 0;
        stats.since = now;
        hud_dirty = 2;
    }
    if (player_get()->vehicle != shown_vehicle) {
        shown_vehicle = player_get()->vehicle;
        hud_dirty = 2;
    }
    if (!hud_dirty) {
        return;
    }
    hud_dirty--;

    gfx_SetColor(COLOR_BLACK);
    gfx_FillRectangle_NoClip(0, VIEW_HEIGHT, VIEW_WIDTH, HUD_HEIGHT);
    gfx_PrintStringXY("SIM ", 4, VIEW_HEIGHT + 4);
    print_ms(shown_simulation);
    gfx_PrintString("  DRAW ");
    print_ms(shown_draw);
    gfx_PrintString("  FPS ");
    gfx_PrintUInt(shown_fps, 1);

    uint8_t vehicle = player_get()->vehicle;
    if (vehicle != VEHICLE_NONE) {
        const char *name = vehicle_name(vehicle_get(vehicle)->kind);
        gfx_PrintStringXY(name, VIEW_WIDTH - 4 - gfx_GetStringWidth(name), VIEW_HEIGHT + 4);
    }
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
    draw_people(false);
    draw_player();
    draw_cars();
    draw_hud();
    stats.draw += clock() - start;
    stats.simulation += simulation;
    stats.frames++;
    gfx_SwapDraw();
}
