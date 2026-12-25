#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

/* Reads the keypad. The functions below describe the last poll. */
void input_poll(void);

int input_dx(void); /* -1 left, 1 right */
int input_dy(void); /* -1 up, 1 down */
bool input_quit(void);

#endif
