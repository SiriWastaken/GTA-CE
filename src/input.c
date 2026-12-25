#include "input.h"

#include <keypadc.h>

controls_t input_poll(void)
{
    static bool use_held, punch_held;

    kb_Scan();
    bool use = kb_IsDown(kb_Key2nd);
    bool punch = kb_IsDown(kb_KeyAlpha);
    controls_t controls = {
        .dx = !!kb_IsDown(kb_KeyRight) - !!kb_IsDown(kb_KeyLeft),
        .dy = !!kb_IsDown(kb_KeyDown) - !!kb_IsDown(kb_KeyUp),
        .use = use && !use_held,
        .punch = punch && !punch_held,
        .quit = kb_IsDown(kb_KeyClear),
    };
    use_held = use;
    punch_held = punch;
    return controls;
}
