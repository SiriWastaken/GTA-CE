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

typedef enum { PLAY_ON, QUIT_ONLY, SAVE_AND_QUIT } choice_t;

static choice_t pause(void)
{
    /* The last one is also what Clear does, so it has to be the safe one. */
    static const char *const items[] = { "RESUME", "MAP", "QUIT WITHOUT SAVING", "SAVE AND QUIT" };

    while (true) {
        switch (menu_choose("PAUSED", items, 4)) {
            case 0: return PLAY_ON;
            case 1: menu_map(); break;
            case 2: return QUIT_ONLY;
            default: return SAVE_AND_QUIT;
        }
    }
}

/* Runs until the player quits, or until the game is over (PLAY_ON). */
static choice_t play(void)
{
    render_reset();
    clock_t last = clock(), pending = 0;
    bool use = false, fire = false, swap = false; /* kept until a step has seen them */

    while (game_state() != GAME_OVER) {
        controls_t controls = input_poll();
        /* Not while WASTED is shown: the last life may be gone by then, and a save
         * without lives would replace the good one. */
        if (controls.menu && game_state() == GAME_PLAY) {
            choice_t choice = pause();
            if (choice != PLAY_ON) {
                return choice;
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
    return PLAY_ON;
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
    choice_t how = PLAY_ON;
    while (how == PLAY_ON) {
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
        how = play();
    }
    render_shutdown();
    if (how == SAVE_AND_QUIT && !save_write()) {
        tell("No room to save.");
    }
    return 0;
}
