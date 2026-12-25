#ifndef MENU_H
#define MENU_H

#include <stdint.h>

/* Shows a list and waits. Returns the number of the chosen item, or the last
 * one for Clear. */
uint8_t menu_choose(const char *title, const char *const *items, uint8_t count);

/* Shows the whole city until a key is pressed. */
void menu_map(void);

#endif
