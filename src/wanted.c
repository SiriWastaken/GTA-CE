#include "wanted.h"

#define FORGET_STEPS 450 /* 15 seconds out of sight per level */

/* Heat at which each level starts */
static const uint8_t limits[WANTED_MAX + 1] = { 0, 20, 60, 120, 200 };

static uint8_t heat;
static uint16_t calm; /* steps out of sight since the last crime */

void wanted_clear(void)
{
    heat = 0;
    calm = 0;
}

void wanted_crime(uint8_t amount)
{
    heat = amount > 255 - heat ? 255 : heat + amount;
    calm = 0;
}

void wanted_raise(uint8_t level)
{
    if (heat < limits[level]) {
        heat = limits[level];
    }
    calm = 0;
}

uint8_t wanted_level(void)
{
    uint8_t level = WANTED_MAX;
    while (heat < limits[level]) {
        level--;
    }
    return level;
}

void wanted_step(bool seen)
{
    if (!heat || seen || ++calm < FORGET_STEPS) {
        return;
    }
    calm = 0;
    uint8_t level = wanted_level();
    heat = level ? limits[level - 1] : 0;
}
