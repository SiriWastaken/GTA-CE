#ifndef WANTED_H
#define WANTED_H

#include <stdbool.h>
#include <stdint.h>

#define WANTED_MAX 4

/* How bad each crime is, in heat. See the level limits in wanted.c. */
enum {
    HEAT_SHOT = 1,
    HEAT_PUNCH = 4,
    HEAT_THEFT = 6,
    HEAT_KILL = 12,
    HEAT_BLAST = 15,
    HEAT_COP_CAR = 10,
    HEAT_COP_KILL = 30,
};

void wanted_clear(void);
void wanted_crime(uint8_t heat);

/* Makes the level at least this high. */
void wanted_raise(uint8_t level);

/* 0 to WANTED_MAX */
uint8_t wanted_level(void);

/* One step. The level only drops while no police can see the player. */
void wanted_step(bool seen);

#endif
