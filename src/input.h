#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int8_t dx, dy; /* arrows: -1 is left or up */
    bool use;      /* went down since the last poll: get in or out */
    bool fire;     /* held: shoot, punch, or arm the bomb in a car */
    bool swap;     /* went down since the last poll: next weapon */
    bool menu;     /* same */
    bool stats;    /* same: show or hide the frame times */
} controls_t;

controls_t input_poll(void);

#endif
