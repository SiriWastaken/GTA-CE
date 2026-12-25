#include "message.h"

#include <stddef.h>
#include <stdint.h>

#define MESSAGE_STEPS 150

static const char *shown;
static uint8_t left;

void message_show(const char *text)
{
    shown = text;
    left = MESSAGE_STEPS;
}

void message_step(void)
{
    if (left && !--left) {
        shown = NULL;
    }
}

const char *message_get(void)
{
    return shown;
}
