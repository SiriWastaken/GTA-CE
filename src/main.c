#include <ti/getkey.h>
#include <ti/screen.h>
#include <time.h>

#include "game.h"
#include "input.h"
#include "render.h"
#include "storage.h"

#define STEP_TICKS (CLOCKS_PER_SEC / 30)
#define MAX_STEPS 2 /* per frame; a slow frame then slows the game down */

static void show_missing_map(void)
{
    os_ClrHome();
    os_PutStrFull("Send GTAMAP0, 1, 2 and 3 from the same build.");
    os_GetKey();
    os_ClrHome();
}

int main(void)
{
    if (!storage_open()) {
        show_missing_map();
        return 1;
    }
    game_init();
    render_init();

    clock_t last = clock(), pending = 0;
    bool use = false, punch = false; /* kept until a step has seen them */
    while (true) {
        controls_t controls = input_poll();
        if (controls.quit) {
            break;
        }
        use |= controls.use;
        punch |= controls.punch;

        clock_t now = clock();
        pending += now - last;
        last = now;
        if (pending < STEP_TICKS) {
            continue;
        }
        for (uint8_t i = 0; i < MAX_STEPS && pending >= STEP_TICKS; i++) {
            controls.use = use;
            controls.punch = punch;
            use = punch = false;
            game_step(&controls);
            pending -= STEP_TICKS;
        }
        if (pending >= STEP_TICKS) {
            pending = 0;
        }
        render_frame(clock() - now);
    }

    render_shutdown();
    return 0;
}
