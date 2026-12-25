#ifndef SPRITES_H
#define SPRITES_H

#include <graphx.h>
#include <stdint.h>

#define PERSON_SIZE 16
#define CAR_SIZE 26

/* Makes the recoloured copies. Call once before the others. */
void sprites_init(void);

/* color is a vehicle_kind_t, heading 0 to 15 clockwise from up. */
const gfx_rletsprite_t *sprite_car(uint8_t color, uint8_t heading);

#endif
