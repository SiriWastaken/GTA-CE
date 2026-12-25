/* Plays the game with made-up keys and prints checksums of everything in it. The
 * same file is built for this computer and for the calculator. Different output
 * means a 24-bit overflow, something uninitialised or a compiler bug. */
#include <stdlib.h>
#ifdef __ez80__
#include <ti/screen.h>
#else
#include <stdio.h>
#endif

#include "../../../src/game.h"
#include "../../../src/mission.h"
#include "../../../src/npc.h"
#include "../../../src/player.h"
#include "../../../src/shots.h"
#include "../../../src/storage.h"
#include "../../../src/vehicle.h"
#include "../../../src/wanted.h"

int test_missions(void); /* in missions.c */

#define ROUNDS 24
#define ROUND_STEPS 150

static uint16_t seed = 1, sum;

static uint8_t dice(void)
{
    seed = seed * 25173u + 13849u;
    return seed >> 8;
}

static void add(unsigned value)
{
    for (uint8_t i = 0; i < 3; i++) {
        sum = (uint16_t)(sum * 31u) + (uint8_t)(value >> 8 * i);
    }
}

static void add_everything(void)
{
    const player_t *p = player_get();
    add(p->x); add(p->y); add(p->heading); add(p->health); add(p->armour); add(p->weapon);
    add(p->vehicle); add(p->lives); add(p->multiplier); add(p->money); add(p->kills);
    add(wanted_level()); add(game_state()); add(mission_done()); add(mission_seconds());
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        const vehicle_t *v = vehicle_get(i);
        add(v->driver);
        if (v->driver != DRIVER_FREE) {
            add(v->x); add(v->y); add(v->vx); add(v->vy); add(v->speed); add(v->angle);
            add(v->damage); add(v->lane); add(v->waiting);
        }
    }
    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        const npc_t *n = npc_get(i);
        add(n->state);
        if (n->state != NPC_FREE) {
            add(n->x); add(n->y); add(n->direction); add(n->timer); add(n->look);
        }
    }
    for (uint8_t i = 0; i < SHOT_COUNT; i++) {
        const shot_t *s = shot_get(i);
        add(s->life);
        if (s->life) {
            add(s->x); add(s->y);
        }
    }
}

void say(const char *line)
{
#ifdef __ez80__
    os_PutStrFull(line);
#else
    printf("on screen: %s\n", line);
#endif
}

static void print(uint8_t round)
{
    char line[] = "00 0000 ";
    line[0] += round / 10;
    line[1] += round % 10;
    for (uint8_t i = 0; i < 4; i++) {
        line[3 + i] = "0123456789ABCDEF"[sum >> (12 - 4 * i) & 15];
    }
    say(line);
}

void failed(int line)
{
    char text[] = "failed in line 000";
    text[15] += line / 100;
    text[16] += line / 10 % 10;
    text[17] += line % 10;
    say(text);
    exit(1);
}

int main(void)
{
    if (!storage_open()) {
        return 1;
    }
    game_init();
    controls_t controls = { 0 };
    for (uint8_t round = 0; round < ROUNDS; round++) {
        player_give(1 + round % (WEAPONS - 1), 100);
        if (round % 3 == 2) {
            wanted_raise(1 + round % WANTED_MAX);
        }
        for (uint8_t i = 0; i < ROUND_STEPS; i++) {
            if (!(dice() & 15)) {
                controls.dx = dice() % 3 - 1;
                controls.dy = dice() & 3 ? -1 : 1;
                controls.fire = dice() & 1;
            }
            controls.use = !(dice() & 31);
            game_step(&controls);
            if (game_state() == GAME_OVER) {
                game_init();
            }
            if (!(i & 7)) {
                add_everything();
            }
        }
        print(round);
    }
    test_missions();
    add_everything();
    print(ROUNDS);
    return 0;
}
