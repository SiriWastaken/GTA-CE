#include <ti/getkey.h>
#include <ti/screen.h>
#include <time.h>

#include "game.h"
#include "hud.h"
#include "input.h"
#include "menu.h"
#include "render.h"
#include "save.h"
#include "storage.h"

#define STEP_TICKS (CLOCKS_PER_SEC / 30)
#define MAX_STEPS 2 /* per frame; a slow frame then slows the game down */

/* On the home screen, so not while graphx is on */
static void tell(const char *text)
{
    os_ClrHome();
    os_PutStrFull(text);
    os_GetKey();
    os_ClrHome();
}

/* Returns true to go on playing. */
static bool pause(void)
{
    static const char *const items[] = { "RESUME", "MAP", "SAVE AND QUIT" };

    while (true) {
        switch (menu_choose("PAUSED", items, 3)) {
            case 0: return true;
            case 1: menu_map(); break;
            default: return false;
        }
    }
}

/* Runs until the player quits or the game is over. True if they quit. */
static bool play(void)
{
    render_reset();
    clock_t last = clock(), pending = 0;
    bool use = false, fire = false, swap = false; /* kept until a step has seen them */

    while (game_state() != GAME_OVER) {
        controls_t controls = input_poll();
        if (controls.menu) {
            if (!pause()) {
                return true;
            }
            render_reset();
            last = clock();
        }
        if (controls.stats) {
            hud_toggle_stats();
        }
        use |= controls.use;
        fire |= controls.fire;
        swap |= controls.swap;

        clock_t now = clock();
        pending += now - last;
        last = now;
        if (pending < STEP_TICKS) {
            continue;
        }
        for (uint8_t i = 0; i < MAX_STEPS && pending >= STEP_TICKS; i++) {
            controls.use = use;
            controls.fire |= fire;
            controls.swap = swap;
            use = fire = swap = false;
            game_step(&controls);
            pending -= STEP_TICKS;
        }
        if (pending >= STEP_TICKS) {
            pending = 0;
        }
        render_frame(clock() - now);
    }
    static const char *const items[] = { "BACK TO THE TITLE" };
    menu_choose("GAME OVER", items, 1);
    return false;
}

int main(void)
{
    enum { CONTINUE, NEW_GAME, QUIT };
    static const char *const items[] = { "CONTINUE", "NEW GAME", "QUIT" };
    bool have_save = save_load();

    if (!storage_open()) {
        tell("Send GTAMAP0, 1, 2 and 3 from the same build.");
        return 1;
    }
    render_init();
    bool save = false;
    while (!save) {
        /* Without a save the list starts at the second item. */
        uint8_t choice = have_save ? menu_choose("GTA-CE", items, 3)
                                   : 1 + menu_choose("GTA-CE", items + 1, 2);
        if (choice == QUIT) {
            break;
        }
        game_init();
        if (choice == CONTINUE) {
            save_apply();
        }
        save = play();
    }
    render_shutdown();
    if (save && !save_write()) {
        tell("No room to save.");
    }
    return 0;
}
