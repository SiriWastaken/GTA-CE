#ifndef TRAFFIC_H
#define TRAFFIC_H

#include <stdbool.h>
#include <stdint.h>

#include "vehicle.h"

/* Adds and removes the city's own cars, and drives the ones on the road. */

/* Fills the streets around the start, on screen too. */
void traffic_init(void);
void traffic_step(void);

/* One step along the road for a car that has not left its lane. A police car
 * turns towards the player. False if something is in the way. */
bool traffic_follow_lane(uint8_t index, bool fast);

/* Tries one random spot. Returns the slot, or VEHICLE_NONE as it mostly does. */
uint8_t traffic_spawn_on_lane(vehicle_kind_t kind, driver_t driver);

/* Frees the slot of some ordinary car that is off screen. */
void traffic_make_room(void);

#endif
