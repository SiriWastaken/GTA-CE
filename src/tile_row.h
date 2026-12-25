#ifndef TILE_ROW_H
#define TILE_ROW_H

#include <stdint.h>

/* Both draw lines first_line to first_line + lines - 1 of 16x16 tiles from
 * tileset_data. dst is the VRAM address of the first pixel drawn. */

/* Draws count whole-width tiles side by side. */
void tile_row(uint8_t *dst, const uint8_t *map, uint8_t count,
              uint8_t first_line, uint8_t lines);

/* Draws only the rightmost width pixels of one tile. */
void tile_right_part(uint8_t *dst, uint8_t tile, uint8_t width,
                     uint8_t first_line, uint8_t lines);

#endif
