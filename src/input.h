#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int8_t dx, dy; /* arrows: -1 is left or up */
    bool use;      /* went down since the last poll: get in or out */
    bool punch;    /* went down since the last poll */
    bool quit;
} controls_t;

controls_t input_poll(void);

#endif
