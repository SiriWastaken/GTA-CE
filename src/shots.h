#ifndef SHOTS_H
#define SHOTS_H

#include <stdbool.h>
#include <stdint.h>

#define SHOT_COUNT 16
#define BLAST_COUNT 4
#define BLAST_STEPS 14
#define BLAST_RANGE 30 /* pixels */

typedef struct {
    int x, y, vx, vy; /* 1/256 pixel, per step */
    uint8_t life;     /* steps left, 0 is a free slot */
    uint8_t weapon;
    bool police; /* can only hit the player */
} shot_t;

typedef struct {
    int x, y;
    uint8_t life; /* steps left, 0 is a free slot */
} blast_t;

void shots_init(void);

/* Fires one shot and returns how many steps reloading takes. The shot is lost if
 * all slots are taken. */
uint8_t shots_fire(uint8_t weapon, int x, int y, uint8_t angle, bool police);

void shots_explode(int x, int y);

/* Moves shots, and burns and blows up damaged cars. */
void shots_step(void);

const shot_t *shot_get(uint8_t index);
const blast_t *blast_get(uint8_t index);

#endif
