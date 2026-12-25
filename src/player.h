#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include <stdint.h>

#include "input.h"
#include "npc.h"

#define HEALTH_MAX 100
#define ARMOUR_MAX 100
#define MONEY_MAX 9999999
#define MULTIPLIER_MAX 20
#define LIVES_START 4
#define LIVES_MAX 9

typedef enum { FIST, PISTOL, UZI, ROCKET, FLAME, WEAPONS } weapon_t;

typedef struct {
    int x, y;        /* centre, in 1/256 pixel; follows the vehicle when driving */
    uint8_t heading; /* on foot: 0 is up, clockwise in 45 degree steps */
    uint8_t stride;  /* walk cycle position, 0 when standing */
    uint8_t punch;   /* steps left of the punch being thrown */
    uint8_t reload;  /* steps until the next shot */
    uint8_t vehicle; /* slot being driven, or VEHICLE_NONE */
    uint8_t health;  /* 0 is wasted */
    uint8_t armour;
    uint8_t weapon;
    uint8_t ammo[WEAPONS];
    uint8_t lives;
    uint8_t multiplier; /* of all rewards */
    unsigned money;
    unsigned kills; /* since the start of the program; frenzies look at it */
} player_t;

player_t *player_get(void);

/* A new game */
void player_init(void);

/* Puts the player on foot in the middle of a tile, healthy and unarmed. */
void player_place(uint8_t tile_x, uint8_t tile_y);

/* One 1/30 second step. */
void player_step(const controls_t *controls);

void player_hurt(uint8_t amount);
void player_reward(unsigned points);

/* Rewards and punishes killing people. */
void player_killed(npc_hits_t hits);

void player_give(weapon_t weapon, uint8_t ammo);
const char *weapon_name(uint8_t weapon);

/* Animation frame 0, 1 or 2 for a stride. */
uint8_t walk_frame(uint8_t stride);

#endif
