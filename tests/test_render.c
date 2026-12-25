/* Host test that the map fills the view at every camera position. With a file
 * name as argument it also saves the first frame there as a PPM picture. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/render.c"
#include "../src/hud.c"
#include "../src/game.h"
#include "../src/storage.h"

uint8_t screen[GFX_LCD_HEIGHT][GFX_LCD_WIDTH];
static int sprite_pixels;

/* What src/tile_row.S does, in C. The real one is tested by tools/emu. */
static void tile_part(uint8_t *dst, uint8_t tile, int skip, int first, int lines)
{
    for (int y = 0; y < lines; y++) {
        for (int x = skip; x < TILE_SIZE; x++) {
            int at = (first + y) * TILE_SIZE + x;
            dst[y * GFX_LCD_WIDTH + x - skip] = tileset_data[tile * 256 + at];
        }
    }
}

void tile_row(uint8_t *dst, const uint8_t *map, uint8_t count, uint8_t first, uint8_t lines)
{
    for (int i = 0; i < count; i++) {
        tile_part(dst + i * TILE_SIZE, map[i], 0, first, lines);
    }
}

void tile_right_part(uint8_t *dst, uint8_t tile, uint8_t width, uint8_t first, uint8_t lines)
{
    tile_part(dst, tile, TILE_SIZE - width, first, lines);
}

void gfx_RLETSprite(const gfx_rletsprite_t *s, int x, int y)
{
    const uint8_t *in = s->data;

    for (int row = 0; row < s->height; row++) {
        int col = 0;
        while (true) {
            col += *in++;
            if (col == s->width) {
                break;
            }
            for (int run = *in++; run; run--, col++, in++) {
                if (y + row >= 0 && y + row < VIEW_HEIGHT && x + col >= 0 && x + col < VIEW_WIDTH) {
                    screen[y + row][x + col] = *in;
                    sprite_pixels++;
                }
            }
            assert(col <= s->width);
            if (col == s->width) {
                break;
            }
        }
    }
}

/* Checks the picture for a camera position, with the player in the middle. */
static void check_view(int left, int top)
{
    camera_x = left;
    camera_y = top;
    world_center((camera_x + VIEW_WIDTH / 2) * UNITS_PER_PIXEL,
                 (camera_y + VIEW_HEIGHT / 2) * UNITS_PER_PIXEL);
    draw_tiles();
    for (int y = 0; y < VIEW_HEIGHT; y++) {
        for (int x = 0; x < VIEW_WIDTH; x++) {
            int mx = camera_x + x, my = camera_y + y;
            assert(screen[y][x] ==
                   tileset_data[world_tile_at(mx, my) * 256 + my % TILE_SIZE * TILE_SIZE + mx % TILE_SIZE]);
        }
    }
    for (int x = 0; x < TILE_SIZE; x++) {
        assert(screen[VIEW_HEIGHT][x] == COLOR_BLACK);
    }
}

int main(int argc, char **argv)
{
    assert(storage_open());
    game_init();
    render_init();
    for (int i = 0; i < 300; i++) {
        game_step(&(controls_t){ 0 });
    }
    render_frame(0);
    assert(sprite_pixels > 40);

    if (argc > 1) {
        FILE *f = fopen(argv[1], "wb");
        assert(f);
        fprintf(f, "P6 %d %d 255\n", VIEW_WIDTH, VIEW_HEIGHT);
        for (int i = 0; i < VIEW_WIDTH * VIEW_HEIGHT; i++) {
            int index = screen[i / VIEW_WIDTH][i % VIEW_WIDTH];
            int c = palette[index * 2] | palette[index * 2 + 1] << 8;
            fputc((c >> 10 & 31) << 3, f);
            fputc((c >> 5 & 31) << 3, f);
            fputc((c & 31) << 3, f);
        }
        fclose(f);
    }

    /* Along both axes over a chunk border, then diagonally over the world. */
    int max_x = WORLD_PIXELS - VIEW_WIDTH, max_y = WORLD_PIXELS - VIEW_HEIGHT;
    for (int i = 0; i < 300; i++) {
        check_view(1500 + i, 1007);
        check_view(1507, 1000 + i);
    }
    for (int i = 0; i < 1000; i++) {
        check_view(max_x * i / 999, max_y * i / 999);
        check_view(max_x * i / 999, max_y - max_y * i / 999);
    }

    /* The camera stops at the edges and never leaves the map. */
    assert(camera_axis(0, 320) == 0);
    assert(camera_axis(2000 * UNITS_PER_PIXEL, 320) == 1840);
    assert(camera_axis(4095 * UNITS_PER_PIXEL, 320) == 4096 - 320);
    puts("render ok");
    return 0;
}
