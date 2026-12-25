#ifndef ANGLE_H
#define ANGLE_H

#include <stdint.h>

/* Angles have 256 steps in a full turn. 0 is up and they go clockwise, so 64 is
 * right and 128 is down. A step along an angle is (angle_x, angle_y) / 128. */
int8_t angle_x(uint8_t angle);
int8_t angle_y(uint8_t angle);

/* Angle of a direction in pixels, within about 1 step. (0, 0) gives 0. */
uint8_t angle_to(int dx, int dy);

#endif
