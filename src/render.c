#include "render.h"

#include <graphx.h>
#include <time.h>

#include "config.h"
#include "gfx/gfx.h"
#include "player.h"
#include "world.h"

#define VIEW_WIDTH GFX_LCD_WIDTH
#define VIEW_HEIGHT 224
#define HUD_HEIGHT (GFX_LCD_HEIGHT - VIEW_HEIGHT)

enum { COLOR_CLEAR, COLOR_BLACK, COLOR_WHITE }; /* fixed in convimg.yaml */

_Static_assert(tileset_num_tiles == TILE_COUNT, "tileset.png does not match world.h");

#define STAT_FRAMES 16

static gfx_tilemap_t tilemap;

/* Totals over the last STAT_FRAMES frames, in clock ticks. */
static struct {
    uint8_t frames;
    clock_t since, tiles, draw;
} stats;

static uint8_t hud_dirty; /* buffers whose HUD is out of date */

void render_init(void)
{
    tilemap = (gfx_tilemap_t){
        .map = world_map(),
        .tiles = tileset_tiles,
        .tile_width = TILE_SIZE,
        .tile_height = TILE_SIZE,
        .type_width = gfx_tile_16_pixel,
        .type_height = gfx_tile_16_pixel,
        .width = MAP_WIDTH,
        .height = MAP_HEIGHT,
    };

    gfx_Begin();
    gfx_SetPalette(palette, sizeof_palette, 0);
    gfx_SetTransparentColor(COLOR_CLEAR);
    gfx_SetClipRegion(0, 0, VIEW_WIDTH, VIEW_HEIGHT);
    gfx_SetTextFGColor(COLOR_WHITE);
    gfx_SetDrawBuffer();

    hud_dirty = 2;
    stats.since = clock();
}

void render_shutdown(void)
{
    gfx_End();
}

/* Centres the view on the player but keeps it inside the map. */
static int camera_axis(int player, int view, int map)
{
    int start = player / UNITS_PER_PIXEL - view / 2;
    if (start < 0) {
        return 0;
    }
    return start > map - view ? map - view : start;
}

static void draw_tiles(int camera_x, int camera_y)
{
    /* graphx draws exactly this many tiles. A part-scrolled view shows one more,
     * and an aligned one must not, or it would read past the end of the map. */
    tilemap.draw_width = VIEW_WIDTH / TILE_SIZE + (camera_x % TILE_SIZE != 0);
    tilemap.draw_height = VIEW_HEIGHT / TILE_SIZE + (camera_y % TILE_SIZE != 0);
    gfx_Tilemap(&tilemap, camera_x, camera_y);
}

static void draw_player(const player_t *player, int camera_x, int camera_y)
{
    gfx_TransparentSprite(player_tiles[player->heading * 3 + player_frame()],
                          player->x / UNITS_PER_PIXEL - camera_x - TILE_SIZE / 2,
                          player->y / UNITS_PER_PIXEL - camera_y - TILE_SIZE / 2);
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
    static clock_t shown_tiles, shown_draw;
    static unsigned shown_fps;

    if (stats.frames == STAT_FRAMES) {
        clock_t now = clock();
        shown_fps = STAT_FRAMES * CLOCKS_PER_SEC / (now - stats.since);
        shown_tiles = stats.tiles;
        shown_draw = stats.draw;
        stats.frames = 0;
        stats.tiles = stats.draw = 0;
        stats.since = now;
        hud_dirty = 2;
    }
    if (!hud_dirty) {
        return;
    }
    hud_dirty--;

    gfx_SetColor(COLOR_BLACK);
    gfx_FillRectangle_NoClip(0, VIEW_HEIGHT, VIEW_WIDTH, HUD_HEIGHT);
    gfx_PrintStringXY("TILES ", 4, VIEW_HEIGHT + 4);
    print_ms(shown_tiles);
    gfx_PrintString(" MS   DRAW ");
    print_ms(shown_draw);
    gfx_PrintString(" MS   FPS ");
    gfx_PrintUInt(shown_fps, 1);
}

void render_frame(void)
{
    const player_t *player = player_get();
    int camera_x = camera_axis(player->x, VIEW_WIDTH, MAP_WIDTH_PIXELS);
    int camera_y = camera_axis(player->y, VIEW_HEIGHT, MAP_HEIGHT_PIXELS);

    /* Without this the first draw call waits for the screen, and that wait
     * would be counted as drawing. */
    gfx_Wait();
    clock_t start = clock();
    draw_tiles(camera_x, camera_y);
    stats.tiles += clock() - start;
    draw_player(player, camera_x, camera_y);
    draw_hud();
    stats.draw += clock() - start;
    stats.frames++;
    gfx_SwapDraw();
}
