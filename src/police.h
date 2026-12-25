#ifndef POLICE_H
#define POLICE_H

#include <stdbool.h>

/* Police on foot and in cars. Their number and temper follow the wanted level. */

void police_init(void);
void police_step(void);

/* True once an officer has held on to the player for long enough. */
bool police_arrested(void);

#endif
