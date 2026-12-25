#include <ti/getkey.h>
#include <ti/screen.h>
#include <time.h>

#include "input.h"
#include "player.h"
#include "render.h"
#include "storage.h"
#include "world.h"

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
    world_init();
    player_init();
    world_center(player_get()->x, player_get()->y);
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
            world_center(player_get()->x, player_get()->y);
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
