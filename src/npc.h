#ifndef NPC_H
#define NPC_H

#include <stdbool.h>
#include <stdint.h>

#define NPC_COUNT 30

/* Shirt colours. Everyone else gets one of the ones in between. */
enum { LOOK_PLAYER, LOOK_CIVILIAN, LOOK_POLICE = 4, LOOKS };

typedef enum {
    NPC_FREE, /* slot not in use */
    NPC_WALK, /* follows pavements and crossings */
    NPC_WAIT, /* stands still for a moment */
    NPC_FLEE, /* runs, over anything that is not solid */
    NPC_CHASE, /* police running to the goal */
    NPC_DOWN,  /* knocked over; gets up again */
    NPC_DEAD,  /* lies there for a while */
} npc_state_t;

typedef struct {
    int x, y; /* centre, in 1/256 pixel */
    uint8_t state;
    uint8_t direction; /* 0 to 3, clockwise from up */
    uint8_t timer;     /* steps left in WAIT, FLEE, DOWN and DEAD */
    uint8_t stride;    /* walk cycle, 0 when standing */
    uint8_t look;      /* a LOOK */
    uint8_t reload;    /* police: steps until the next shot */
    bool special;      /* belongs to a mission: never removed for being far away */
} npc_t;

typedef struct {
    uint8_t people, police;
    bool special; /* one of them belonged to a mission */
} npc_hits_t;

/* Fills the pavements around the start, on screen too. */
void npc_init(void);
void npc_step(void);
npc_t *npc_get(uint8_t index);

/* True if someone alive is within range pixels. */
bool npc_near(int x, int y, uint8_t range);

/* Makes everybody within range pixels run away from a point. */
void npc_scare(int x, int y, uint8_t range);

/* Knocks over or kills everybody within range pixels and says how many. */
npc_hits_t npc_hit(int x, int y, uint8_t range, bool kill);

/* Puts somebody in the middle of the tile at a position, which must not be
 * solid. NULL if all slots are taken. */
npc_t *npc_spawn(int x, int y, uint8_t look);

/* A driver thrown out of a car, or fleeing from one. */
void npc_eject(int x, int y);

/* Where everyone in NPC_CHASE runs to. */
void npc_set_goal(int x, int y);

#endif
