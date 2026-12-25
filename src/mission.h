#ifndef MISSION_H
#define MISSION_H

#include <stdbool.h>
#include <stdint.h>

#define MISSION_COUNT 10 /* one for each phone */
#define CITY_GOAL 500000 /* money that wins the game */

/* Progress that is saved: bit n is mission n, and one bit for the city goal. */
#define CITY_WON (1u << MISSION_COUNT)

/* Forgets the running mission and sets which ones are done. */
void mission_init(unsigned done);
unsigned mission_done(void);

void mission_step(void);

/* Ends the running mission or frenzy, if any, without a reward. */
void mission_fail(void);

/* Kill enough people in time. False if something else is going on. */
bool mission_start_frenzy(void);

/* True while a mission or frenzy is running. */
bool mission_running(void);

/* Where the player has to go now, or the nearest phone with a job when no mission
 * is running. False if nowhere in particular. */
bool mission_goal(int *x, int *y);

/* Seconds left, or 0 if there is no time limit. */
uint8_t mission_seconds(void);

#endif
