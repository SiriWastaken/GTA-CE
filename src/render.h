#ifndef RENDER_H
#define RENDER_H

#include <time.h>

#define VIEW_HEIGHT 224 /* the rest of the screen is the bar in hud.c */

void render_init(void);

/* Call after something else has drawn on the screen or the world was reset. */
void render_reset(void);

/* simulation is the time spent since the last frame, for the numbers on screen. */
void render_frame(clock_t simulation);

void render_shutdown(void);

#endif
