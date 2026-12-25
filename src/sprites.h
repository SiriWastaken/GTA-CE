#ifndef SPRITES_H
#define SPRITES_H

#include <graphx.h>
#include <stdint.h>

#define PERSON_SIZE 16
#define CAR_SIZE 26

/* Makes all turned and recoloured copies. Call once before the others. */
void sprites_init(void);

/* kind is a vehicle_kind_t, heading 0 to 15 clockwise from up. */
const gfx_rletsprite_t *sprite_car(uint8_t kind, uint8_t heading);

/* look is a LOOK from npc.h. heading is 0 to 7 clockwise from up and frame 0 to 2. */
const gfx_rletsprite_t *sprite_person(uint8_t look, uint8_t heading, uint8_t frame);
const gfx_rletsprite_t *sprite_person_down(uint8_t look);

#endif
