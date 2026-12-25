#ifndef GAME_H
#define GAME_H

#include "input.h"

/* Resets everything. The map files must be open already. */
void game_init(void);

/* One 1/30 second step of the whole simulation. */
void game_step(const controls_t *controls);

#endif
