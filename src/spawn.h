#ifndef SPAWN_H
#define SPAWN_H

#include <stdbool.h>
#include <stdint.h>

/* Decides where people and cars may appear and when they are too far away. All
 * of it is relative to the middle of the screen, set once per step. */

void spawn_init(void);
void spawn_set_center(int x, int y);

/* A random number from 0 to 255 */
uint8_t spawn_random(void);

/* Picks a random tile centre near the screen but out of sight. False if this
 * try landed on screen. While on_screen_allowed is true it never fails. */
bool spawn_pick(int *x, int *y);
void spawn_allow_on_screen(bool allowed);

/* True once something should be removed. */
bool spawn_too_far(int x, int y);
bool spawn_on_screen(int x, int y);

#endif
