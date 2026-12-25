#ifndef NPC_H
#define NPC_H

#include <stdbool.h>
#include <stdint.h>

#define NPC_COUNT 24

/* Shirt colours. Everyone else gets one of the ones in between. */
enum { LOOK_PLAYER, LOOK_CIVILIAN, LOOK_POLICE = 4, LOOKS };

typedef enum {
    NPC_FREE, /* slot not in use */
    NPC_WALK, /* follows pavements and crossings */
    NPC_WAIT, /* stands still for a moment */
    NPC_FLEE, /* runs, over anything that is not solid */
    NPC_DOWN, /* knocked over; gets up again and runs */
} npc_state_t;

typedef struct {
    int x, y; /* centre, in 1/256 pixel */
    uint8_t state;
    uint8_t direction; /* 0 to 3, clockwise from up */
    uint8_t timer;     /* steps left in WAIT, FLEE and DOWN */
    uint8_t stride;    /* walk cycle, 0 when standing */
    uint8_t look;      /* a LOOK */
} npc_t;

/* Fills the pavements around the start, on screen too. */
void npc_init(void);
void npc_step(void);
const npc_t *npc_get(uint8_t index);

/* True if someone is standing within range pixels. */
bool npc_near(int x, int y, uint8_t range);

/* Makes everybody within range pixels run away from a point. */
void npc_scare(int x, int y, uint8_t range);

/* Knocks over everybody within range pixels. Returns how many. */
uint8_t npc_knock(int x, int y, uint8_t range);

/* A driver thrown out of a car. Does nothing if there is no room. */
void npc_eject(int x, int y);

#endif
