/* Just enough of graphx to run render.c on the host. The drawing functions are
 * in test_render.c. This says nothing about speed or real hardware. */
#pragma once
#include <stdint.h>

#define GFX_LCD_WIDTH 320
#define GFX_LCD_HEIGHT 240

typedef struct { uint8_t width, height, data[]; } gfx_rletsprite_t;
extern uint8_t screen[GFX_LCD_HEIGHT][GFX_LCD_WIDTH];
#define gfx_vbuffer screen

#define gfx_Begin()
#define gfx_End()
#define gfx_Wait()
#define gfx_SwapDraw()
#define gfx_SetDrawBuffer()
#define gfx_SetPalette(palette, size, offset)
#define gfx_SetTextFGColor(color)
#define gfx_SetClipRegion(x0, y0, x1, y1)
#define gfx_SetColor(color)
#define gfx_PrintStringXY(string, x, y) ((void)(string))
#define gfx_GetStringWidth(string) 0
#define gfx_PrintString(string)
#define gfx_PrintChar(c)
#define gfx_PrintUInt(n, length) ((void)(n))
#define gfx_FillRectangle_NoClip(x, y, w, h)

void gfx_RLETSprite(const gfx_rletsprite_t *sprite, int x, int y);
