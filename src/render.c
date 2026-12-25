#include "render.h"

#include <graphx.h>
#include <string.h>
#include <time.h>

#include "config.h"
#include "gfx/gfx.h"
#include "player.h"
#include "tile_row.h"
#include "world.h"

#define VIEW_WIDTH GFX_LCD_WIDTH
#define VIEW_HEIGHT 224
#define HUD_HEIGHT (GFX_LCD_HEIGHT - VIEW_HEIGHT)

enum { COLOR_CLEAR, COLOR_BLACK, COLOR_WHITE }; /* fixed in convimg.yaml */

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
    clock_t since, tiles, draw;
} stats;

static uint8_t hud_dirty; /* buffers whose HUD is out of date */

void render_init(void)
{
    gfx_Begin();
    gfx_SetPalette(palette, sizeof_palette, 0);
    gfx_SetTransparentColor(COLOR_CLEAR);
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

static void draw_tiles(int camera_x, int camera_y)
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
    int camera_x = camera_axis(player->x, VIEW_WIDTH);
    int camera_y = camera_axis(player->y, VIEW_HEIGHT);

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
