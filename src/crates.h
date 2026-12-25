#ifndef CRATES_H
#define CRATES_H

#include <stdbool.h>
#include <stdint.h>

/* Crates with weapons and other things, at the places make_city.py picked. */

void crates_init(void);
void crates_step(void);

/* False while a crate has been taken and is not back yet. */
bool crate_present(uint8_t index);

#endif
