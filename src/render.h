#ifndef RENDER_H
#define RENDER_H

#include <time.h>

void render_init(void);

/* simulation is the time spent since the last frame, for the numbers on screen. */
void render_frame(clock_t simulation);

void render_shutdown(void);

#endif
