#include <time.h>

#include "input.h"
#include "player.h"
#include "render.h"

#define STEP_TICKS (CLOCKS_PER_SEC / 30)
#define MAX_STEPS 2 /* per frame; a slow frame then slows the game down */

int main(void)
{
    player_init();
    render_init();

    clock_t last = clock(), pending = 0;
    while (input_poll(), !input_quit()) {
        clock_t now = clock();
        pending += now - last;
        last = now;
        if (pending < STEP_TICKS) {
            continue;
        }
        for (int i = 0; i < MAX_STEPS && pending >= STEP_TICKS; i++) {
            player_step(input_dx(), input_dy());
            pending -= STEP_TICKS;
        }
        if (pending >= STEP_TICKS) {
            pending = 0;
        }
        render_frame();
    }

    render_shutdown();
    return 0;
}
