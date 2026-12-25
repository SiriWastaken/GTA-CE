#ifndef GAME_H
#define GAME_H

#include "input.h"

typedef enum { GAME_PLAY, GAME_WASTED, GAME_BUSTED, GAME_OVER } game_state_t;

/* Starts a new game. The map files must be open already. */
void game_init(void);

/* One 1/30 second step of the whole simulation. */
void game_step(const controls_t *controls);

/* GAME_OVER is final. The others go back to GAME_PLAY by themselves. */
game_state_t game_state(void);

#endif
