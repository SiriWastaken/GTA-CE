/* Host test that the map fills the view at every camera position. With a file
 * name as argument it also saves the first frame there as a PPM picture. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/render.c"

static uint8_t screen[VIEW_HEIGHT][VIEW_WIDTH];
static uint8_t drawn[VIEW_HEIGHT][VIEW_WIDTH];
static int player_pixels;

static void sprite(const gfx_sprite_t *s, int x, int y, int transparent)
{
    for (int i = 0; i < s->width * s->height; i++) {
        int sx = x + i % s->width, sy = y + i / s->width;
        if (sx < 0 || sy < 0 || sx >= VIEW_WIDTH || sy >= VIEW_HEIGHT ||
            (transparent && s->data[i] == COLOR_CLEAR)) {
            continue;
        }
        screen[sy][sx] = s->data[i];
        drawn[sy][sx] = 1;
        player_pixels += transparent;
    }
}

void gfx_TransparentSprite(const gfx_sprite_t *s, int x, int y)
{
    sprite(s, x, y, 1);
}

/* Draws exactly draw_width x draw_height tiles, like the real library. */
void gfx_Tilemap(const gfx_tilemap_t *map, unsigned x, unsigned y)
{
    for (int row = 0; row < map->draw_height; row++) {
        for (int col = 0; col < map->draw_width; col++) {
            unsigned tx = x / TILE_SIZE + col, ty = y / TILE_SIZE + row;
            assert(tx < map->width && ty < map->height);
            sprite(map->tiles[map->map[ty * map->width + tx]],
                   col * TILE_SIZE - (int)(x % TILE_SIZE),
                   row * TILE_SIZE - (int)(y % TILE_SIZE), 0);
        }
    }
}

static void check_view(int x, int y)
{
    memset(drawn, 0, sizeof drawn);
    draw_tiles(x, y);
    assert(!memchr(drawn, 0, sizeof drawn));
}

int main(int argc, char **argv)
{
    player_init();
    render_init();
    render_frame();
    assert(player_pixels > 40);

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

    /* Rows and columns are independent, so every x is tried with a few y
     * and every y with a few x, instead of all 55,000 pairs. */
    int max_x = MAP_WIDTH_PIXELS - VIEW_WIDTH, max_y = MAP_HEIGHT_PIXELS - VIEW_HEIGHT;
    for (int x = 0; x <= max_x; x++) {
        check_view(x, 0);
        check_view(x, 7);
        check_view(x, max_y);
    }
    for (int y = 0; y <= max_y; y++) {
        check_view(0, y);
        check_view(7, y);
        check_view(max_x, y);
    }

    /* The camera stops at the edges and never leaves the map. */
    assert(camera_axis(0, 320, 512) == 0);
    assert(camera_axis(256 * UNITS_PER_PIXEL, 320, 512) == 96);
    assert(camera_axis(511 * UNITS_PER_PIXEL, 320, 512) == 192);
    puts("render ok");
    return 0;
}
