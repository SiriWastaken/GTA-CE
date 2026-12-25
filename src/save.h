#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>

/* Progress in the AppVar GTASAVE: money, lives, multiplier and missions. Both
 * functions may move variables, so storage_open has to be called after them. */

/* Reads the save. False if there is none or it is damaged. */
bool save_load(void);

/* Puts what was loaded into a game that has just been started. */
void save_apply(void);

/* Writes the running game. Not while graphx is on, because the OS may want to
 * use the screen. False if there is no room. */
bool save_write(void);

#endif
