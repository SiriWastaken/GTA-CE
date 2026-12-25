/* Just enough of graphx to run render.c and hud.c on the host. Sprites are drawn
 * by test_render.c and the rest does nothing. This says nothing about speed or
 * real hardware. */
#pragma once
#include <stdint.h>

#define GFX_LCD_WIDTH 320
#define GFX_LCD_HEIGHT 240

typedef struct { uint8_t width, height, data[]; } gfx_rletsprite_t;
extern uint8_t screen[GFX_LCD_HEIGHT][GFX_LCD_WIDTH];
#define gfx_vbuffer screen

#define FAKE(name, ...) static inline void name(__VA_ARGS__) {}
#pragma clang diagnostic ignored "-Wunused-parameter"
FAKE(gfx_Begin, void)
FAKE(gfx_End, void)
FAKE(gfx_Wait, void)
FAKE(gfx_SwapDraw, void)
FAKE(gfx_SetDrawBuffer, void)
FAKE(gfx_SetPalette, const void *palette, int size, int offset)
FAKE(gfx_SetTextFGColor, int color)
FAKE(gfx_SetTextScale, int width, int height)
FAKE(gfx_SetClipRegion, int x0, int y0, int x1, int y1)
FAKE(gfx_SetColor, int color)
FAKE(gfx_PrintStringXY, const char *string, int x, int y)
FAKE(gfx_PrintString, const char *string)
FAKE(gfx_PrintChar, char c)
FAKE(gfx_PrintUInt, unsigned n, int length)
FAKE(gfx_FillRectangle_NoClip, int x, int y, int width, int height)
FAKE(gfx_FillRectangle, int x, int y, int width, int height)
FAKE(gfx_Rectangle, int x, int y, int width, int height)
FAKE(gfx_FillCircle, int x, int y, int radius)
FAKE(gfx_FillTriangle, int x0, int y0, int x1, int y1, int x2, int y2)
static inline unsigned gfx_GetStringWidth(const char *string) { return 0; }

void gfx_RLETSprite(const gfx_rletsprite_t *sprite, int x, int y);
