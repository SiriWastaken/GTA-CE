#ifndef PLAYER_H
#define PLAYER_H

#include <stdint.h>

typedef struct {
    int x, y;        /* centre, in 1/256 pixel */
    uint8_t heading; /* 0 is up, clockwise in 45 degree steps */
    uint8_t stride;  /* walk cycle position, 0 when standing */
} player_t;

const player_t *player_get(void);
void player_init(void);

/* One 1/30 second step. dx and dy are -1, 0 or 1. */
void player_step(int dx, int dy);

/* Animation frame 0, 1 or 2 for the current stride. */
uint8_t player_frame(void);

#endif
