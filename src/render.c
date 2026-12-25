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
