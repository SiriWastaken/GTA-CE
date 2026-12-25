#include "input.h"

#include <keypadc.h>

void input_poll(void)
{
    kb_Scan();
}

int input_dx(void)
{
    return !!kb_IsDown(kb_KeyRight) - !!kb_IsDown(kb_KeyLeft);
}

int input_dy(void)
{
    return !!kb_IsDown(kb_KeyDown) - !!kb_IsDown(kb_KeyUp);
}

bool input_quit(void)
{
    return kb_IsDown(kb_KeyClear);
}
