/* Just enough of graphx to run render.c on the host. The drawing functions are
 * in test_render.c. This says nothing about speed or real hardware. */
#include <stdint.h>

#define GFX_LCD_WIDTH 320
#define GFX_LCD_HEIGHT 240

typedef struct { uint8_t width, height, data[]; } gfx_sprite_t;
typedef struct {
    uint8_t *map;
    gfx_sprite_t **tiles;
    uint8_t tile_height, tile_width, draw_height, draw_width;
    uint8_t type_width, type_height, height, width, y_loc;
    unsigned x_loc;
} gfx_tilemap_t;
enum { gfx_tile_16_pixel = 4 };

#define gfx_Begin()
#define gfx_End()
#define gfx_Wait()
#define gfx_SwapDraw()
#define gfx_SetDrawBuffer()
#define gfx_SetPalette(palette, size, offset)
#define gfx_SetTransparentColor(color)
#define gfx_SetTextFGColor(color)
#define gfx_SetClipRegion(x0, y0, x1, y1)
#define gfx_SetColor(color)
#define gfx_PrintStringXY(string, x, y)
#define gfx_PrintString(string)
#define gfx_PrintChar(c)
#define gfx_PrintUInt(n, length) ((void)(n))
#define gfx_FillRectangle_NoClip(x, y, w, h)

void gfx_Tilemap(const gfx_tilemap_t *map, unsigned x, unsigned y);
void gfx_TransparentSprite(const gfx_sprite_t *sprite, int x, int y);
