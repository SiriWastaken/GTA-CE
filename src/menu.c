#include "menu.h"

#include <graphx.h>
#include <stdbool.h>

#include "colors.h"
#include "config.h"
#include "gfx/gfx.h"
#include "gfx/places.h"
#include "input.h"
#include "mission.h"
#include "player.h"
#include "storage.h"
#include "world.h"

#define MAP_X 4
#define MAP_TOP 4 /* first tile row shown; the map is a bit taller than the screen */

static void print_centered(const char *text, uint8_t y)
{
    gfx_PrintStringXY(text, (GFX_LCD_WIDTH - (int)gfx_GetStringWidth(text)) / 2, y);
}

static void draw_menu(const char *title, const char *const *items, uint8_t count, uint8_t chosen)
{
    gfx_FillScreen(COLOR_BLACK);
    gfx_SetTextScale(4, 4);
    gfx_SetTextFGColor(COLOR_YELLOW);
    print_centered(title, 40);
    gfx_SetTextScale(2, 2);
    for (uint8_t i = 0; i < count; i++) {
        gfx_SetTextFGColor(i == chosen ? COLOR_WHITE : COLOR_GREY);
        print_centered(items[i], 100 + i * 24);
    }
    gfx_SetTextScale(1, 1);
    gfx_SetTextFGColor(COLOR_GREY);
    print_centered("ARROWS AND ENTER", 222);
    gfx_SetTextFGColor(COLOR_WHITE);
    gfx_SwapDraw();
    gfx_Wait();
}

uint8_t menu_choose(const char *title, const char *const *items, uint8_t count)
{
    uint8_t chosen = 0;
    int8_t last = 0;

    draw_menu(title, items, count, chosen);
    while (true) {
        controls_t controls = input_poll();
        if (controls.menu) {
            return count - 1;
        }
        if (controls.use) {
            return chosen;
        }
        if (controls.dy != last) {
            last = controls.dy;
            if (last) {
                chosen = (chosen + count + last) % count;
                draw_menu(title, items, count, chosen);
            }
        }
    }
}

/* One pixel per tile, in the colour the tile has near its middle */
static void draw_city(void)
{
    static uint8_t tiles[CHUNK_BYTES];

    for (uint8_t chunk_y = 0; chunk_y < WORLD_CHUNKS; chunk_y++) {
        for (uint8_t chunk_x = 0; chunk_x < WORLD_CHUNKS; chunk_x++) {
            storage_read_chunk(chunk_x, chunk_y, tiles);
            const uint8_t *tile = tiles;
            for (uint8_t row = 0; row < CHUNK_TILES; row++) {
                int y = chunk_y * CHUNK_TILES + row - MAP_TOP;
                if (y < 0 || y >= GFX_LCD_HEIGHT) {
                    tile += CHUNK_TILES;
                    continue;
                }
                uint8_t *out = &gfx_vbuffer[y][MAP_X + chunk_x * CHUNK_TILES];
                for (uint8_t i = 0; i < CHUNK_TILES; i++) {
                    *out++ = tileset_data[*tile++ * TILE_SIZE * TILE_SIZE + 7 * TILE_SIZE + 6];
                }
            }
        }
    }
}

static void mark(uint8_t tile_x, uint8_t tile_y, uint8_t color)
{
    gfx_SetColor(COLOR_BLACK);
    gfx_FillRectangle(MAP_X + tile_x - 3, tile_y - MAP_TOP - 3, 7, 7);
    gfx_SetColor(color);
    gfx_FillRectangle(MAP_X + tile_x - 2, tile_y - MAP_TOP - 2, 5, 5);
}

static void mark_all(uint8_t first, uint8_t count, uint8_t color)
{
    for (uint8_t i = first; i < first + count; i++) {
        mark(places[i].x, places[i].y, color);
    }
}

static void legend(uint8_t y, const char *text, uint8_t color)
{
    gfx_SetColor(color);
    gfx_FillRectangle(264, y + 1, 5, 5);
    gfx_PrintStringXY(text, 272, y);
}

void menu_map(void)
{
    const player_t *player = player_get();
    int x, y;

    gfx_FillScreen(COLOR_BLACK);
    draw_city();
    mark_all(FIRST_SPRAY, SPRAYS, COLOR_GREEN);
    mark_all(FIRST_BOMB, BOMBS, COLOR_ORANGE);
    mark_all(FIRST_SELL, SELLS, COLOR_YELLOW);
    for (uint8_t i = 0; i < PHONES; i++) {
        if (!(mission_done() & 1u << i)) {
            mark(places[FIRST_PHONE + i].x, places[FIRST_PHONE + i].y, COLOR_BLUE);
        }
    }
    if (mission_running() && mission_goal(&x, &y)) {
        mark(x / TILE_UNITS, y / TILE_UNITS, COLOR_RED);
    }
    mark(player->x / TILE_UNITS, player->y / TILE_UNITS, COLOR_WHITE);

    legend(20, "YOU", COLOR_WHITE);
    legend(36, "GOAL", COLOR_RED);
    legend(52, "PHONE", COLOR_BLUE);
    legend(68, "SPRAY", COLOR_GREEN);
    legend(84, "BOMB", COLOR_ORANGE);
    legend(100, "SELL", COLOR_YELLOW);
    gfx_SwapDraw();
    gfx_Wait();

    controls_t controls;
    do {
        controls = input_poll();
    } while (!controls.use && !controls.menu);
}
