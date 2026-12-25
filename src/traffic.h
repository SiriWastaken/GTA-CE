#ifndef TRAFFIC_H
#define TRAFFIC_H

/* Adds and removes the city's own cars, and drives the ones on the road. */

/* Fills the streets around the start, on screen too. */
void traffic_init(void);
void traffic_step(void);

#endif
