#include "vehicle.h"

#include <stdlib.h>
#include <string.h>

#include "angle.h"
#include "config.h"
#include "world.h"

/* Three ways of handling from one model. The car wants to move along its angle
 * at speed. Every step its real velocity closes grip / 8 of the gap, so a low
 * grip makes it slide in corners. */
typedef struct {
    const char *name;
    int top_speed;
    int acceleration;
    int brake;
    uint8_t turn; /* angle per step at full steering */
    uint8_t grip; /* 1 to 8 */
} handling_t;

static const handling_t handling[VEHICLE_KINDS] = {
    [SEDAN] = { "SEDAN", 1000, 20, 60, 6, 6 },
    [SPORTS] = { "SPORTS", 1500, 36, 70, 7, 2 },
    [TAXI] = { "TAXI", 850, 28, 80, 7, 8 },
};

static vehicle_t vehicles[VEHICLE_COUNT];

void vehicle_init(void)
{
    memset(vehicles, 0, sizeof vehicles);
}

vehicle_t *vehicle_get(uint8_t index)
{
    return &vehicles[index];
}

const char *vehicle_name(uint8_t kind)
{
    return handling[kind].name;
}
