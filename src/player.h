#ifndef PLAYER_H
#define PLAYER_H

#include <stdint.h>

#include "input.h"

typedef struct {
    int x, y;        /* centre, in 1/256 pixel; follows the vehicle when driving */
    uint8_t heading; /* on foot: 0 is up, clockwise in 45 degree steps */
    uint8_t stride;  /* walk cycle position, 0 when standing */
    uint8_t punch;   /* steps left of the punch being thrown */
    uint8_t vehicle; /* slot being driven, or VEHICLE_NONE */
} player_t;

const player_t *player_get(void);
void player_init(void);

/* One 1/30 second step. */
void player_step(const controls_t *controls);

/* Animation frame 0, 1 or 2 for a stride. */
uint8_t walk_frame(uint8_t stride);

#endif
