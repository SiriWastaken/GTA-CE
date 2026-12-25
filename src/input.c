#include "input.h"

#include <keypadc.h>

/* The keys that count once per press */
enum { USE = 1, SWAP = 2, MENU = 4, STATS = 8 };

controls_t input_poll(void)
{
    static uint8_t held;

    kb_Scan();
    uint8_t down = (kb_IsDown(kb_Key2nd) || kb_IsDown(kb_KeyEnter) ? USE : 0) | (kb_IsDown(kb_KeyMode) ? SWAP : 0) |
                   (kb_IsDown(kb_KeyClear) ? MENU : 0) | (kb_IsDown(kb_KeyGraph) ? STATS : 0);
    uint8_t pressed = down & ~held;
    held = down;
    return (controls_t){
        .dx = !!kb_IsDown(kb_KeyRight) - !!kb_IsDown(kb_KeyLeft),
        .dy = !!kb_IsDown(kb_KeyDown) - !!kb_IsDown(kb_KeyUp),
        .use = pressed & USE,
        .fire = kb_IsDown(kb_KeyAlpha),
        .swap = pressed & SWAP,
        .menu = pressed & MENU,
        .stats = pressed & STATS,
    };
}
