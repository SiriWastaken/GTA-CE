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

static gfx_tilemap_t tilemap;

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
    gfx_SetDrawBuffer();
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
