#ifndef HUD_H
#define HUD_H

#include <stdbool.h>
#include <time.h>

/* The bar below the view. Everything here draws with graphx. */

/* Forces a redraw, for example after a menu. */
void hud_init(void);

/* The time one frame took to simulate and to draw */
void hud_count_frame(clock_t simulation, clock_t draw);

void hud_toggle_stats(void);
void hud_draw(void);

/* Things over the view: messages, WASTED and the like */
void hud_draw_messages(void);

#endif
