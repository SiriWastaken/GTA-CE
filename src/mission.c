#include "mission.h"

#include <stdlib.h>

#include "config.h"
#include "gfx/places.h"
#include "message.h"
#include "npc.h"
#include "player.h"
#include "traffic.h"
#include "vehicle.h"
#include "wanted.h"

#define STEPS_PER_SECOND 30
#define PHONE_RANGE 12 /* pixels */
#define GOAL_RANGE 44  /* pixels; a road next to the goal is close enough */
#define PARKED_SPEED 60

typedef enum {
    GO,       /* reach the place */
    GET,      /* get into a car of kind arg that waits at the place */
    DELIVER,  /* stop that car at the place */
    KILL,     /* find and kill somebody who is at the place */
    DESTROY,  /* blow up a car of kind arg at the place */
    RAMPAGE,  /* kill arg people */
    LOSE,     /* get rid of the police, who start at level arg */
    END,      /* arg is the reward in thousands */
} task_t;

typedef struct {
    uint8_t task;
    uint8_t place;
    uint8_t arg;
    uint8_t seconds; /* 0 for no limit */
    const char *text;
} step_t;

#define SPOT(n) (FIRST_SPOT + (n))
#define FRENZY MISSION_COUNT
#define NONE 255

/* Missions one after the other, in the order of the phones, then the frenzy. */
static const step_t script[] = {
    { GO, SPOT(0), 0, 0, "MO: MEET MY COUSIN. FOLLOW THE ARROW" },
    { GET, SPOT(1), TAXI, 0, "COUSIN: FETCH MY CAB FOR ME" },
    { DELIVER, SPOT(0), 0, 0, "BRING IT BACK IN ONE PIECE" },
    { END, 0, 3, 0, "THANKS! COUSIN PAYS UP" },

    { GET, SPOT(2), VAN, 0, "RITA: MY BAKERY VAN IS LATE. GET IT" },
    { DELIVER, SPOT(3), 0, 120, "THE BREAD GETS COLD! HURRY" },
    { END, 0, 4, 0, "STILL WARM. WELL DONE" },

    { KILL, SPOT(4), 0, 0, "MO: A GUY OWES ME. MAKE HIM PAY" },
    { LOSE, 0, 1, 0, "SOMEBODY CALLED THE COPS. LOSE THEM" },
    { END, 0, 5, 0, "DEBT SETTLED" },

    { GET, SPOT(5), SPORTS, 0, "LENNY: STEAL THE MAYOR'S SPORTS CAR" },
    { LOSE, 0, 2, 0, "ALARM! SHAKE OFF THE COPS" },
    { DELIVER, SPOT(6), 0, 0, "NOW BRING IT TO LENNY" },
    { END, 0, 8, 0, "WHAT A RIDE! LENNY IS HAPPY" },

    { DESTROY, SPOT(7), VAN, 0, "RITA: BLOW UP MY RIVAL'S VAN" },
    { END, 0, 7, 0, "NO MORE STALE BREAD IN TOWN" },

    { GO, SPOT(8), 0, 120, "COURIER JOB: FIRST STOP, BE QUICK" },
    { GO, SPOT(9), 0, 150, "SECOND STOP" },
    { GO, SPOT(10), 0, 150, "LAST STOP" },
    { END, 0, 8, 0, "ALL PARCELS DELIVERED" },

    { KILL, SPOT(11), 0, 0, "MO: THREE RATS TALKED. FIND THE FIRST" },
    { KILL, SPOT(12), 0, 0, "ONE DOWN" },
    { KILL, SPOT(13), 0, 0, "TWO DOWN" },
    { END, 0, 12, 0, "SILENCE AT LAST" },

    { GET, SPOT(14), POLICE, 0, "LENNY: I NEED A POLICE CAR" },
    { LOSE, 0, 3, 0, "THEY WANT IT BACK. LOSE THEM" },
    { DELIVER, SPOT(6), 0, 0, "BRING IT TO LENNY" },
    { END, 0, 15, 0, "THAT SIREN IS A BEAUTY" },

    { RAMPAGE, 0, 15, 90, "THE CREW WANTS CHAOS: 15 IN 90 SECONDS" },
    { LOSE, 0, 3, 0, "ENOUGH! NOW DISAPPEAR" },
    { END, 0, 15, 0, "THE CREW IS IMPRESSED" },

    { GET, SPOT(15), SPORTS, 0, "MO: LAST JOB. TAKE THE FAST CAR" },
    { DESTROY, SPOT(1), POLICE, 0, "BLOW UP THE CHIEF'S CAR" },
    { LOSE, 0, 4, 0, "EVERY COP IN TOWN IS AFTER YOU" },
    { GO, SPOT(0), 0, 0, "GET TO THE COUSIN'S PLACE" },
    { END, 0, 25, 0, "YOU ARE A LEGEND, SAYS MO" },

    { RAMPAGE, 0, 12, 45, "FRENZY! 12 IN 45 SECONDS" },
    { END, 0, 5, 0, "FRENZY PASSED!" },
};

static uint8_t current = NONE; /* mission, FRENZY or NONE */
static const step_t *step;
static unsigned done;
static uint16_t time_left; /* steps */
static unsigned kills_needed; /* value of player.kills that is enough */
static uint8_t car = VEHICLE_NONE, person = NONE; /* slots, both special */

static void release_car(void)
{
    if (car != VEHICLE_NONE) {
        vehicle_get(car)->special = false;
        car = VEHICLE_NONE;
    }
}

static void release_person(void)
{
    if (person != NONE) {
        npc_get(person)->special = false;
        person = NONE;
    }
}

static void stop(void)
{
    release_car();
    release_person();
    current = NONE;
}

void mission_init(unsigned missions_done)
{
    car = VEHICLE_NONE;
    person = NONE;
    current = NONE;
    done = missions_done;
}

unsigned mission_done(void)
{
    return done;
}

void mission_fail(void)
{
    if (current != NONE) {
        stop();
        message_show("FAILED!");
    }
}

static void enter_step(void)
{
    time_left = step->seconds * STEPS_PER_SECOND;
    message_show(step->text);
    switch (step->task) {
        case DESTROY:
            release_car(); /* the one from an earlier step */
            break;
        case RAMPAGE:
            kills_needed = player_get()->kills + step->arg;
            break;
        case LOSE:
            wanted_raise(step->arg);
            break;
        case END:
            player_reward(step->arg * 1000u);
            if (player_get()->multiplier < MULTIPLIER_MAX) {
                player_get()->multiplier++;
            }
            if (current != FRENZY) {
                done |= 1u << current;
            }
            stop();
            break;
    }
}

static void next_step(void)
{
    step++;
    enter_step();
}

static void start(uint8_t mission)
{
    current = mission;
    step = script;
    while (mission) {
        mission -= step->task == END;
        step++;
    }
    enter_step();
}

bool mission_start_frenzy(void)
{
    if (current != NONE) {
        return false;
    }
    player_give(UZI, 200);
    start(FRENZY);
    return true;
}

bool mission_running(void)
{
    return current != NONE;
}

static bool player_near(uint8_t place, uint8_t range)
{
    const player_t *player = player_get();
    return abs(TILE_CENTER(places[place].x) - player->x) < range * UNITS_PER_PIXEL &&
           abs(TILE_CENTER(places[place].y) - player->y) < range * UNITS_PER_PIXEL;
}

static void answer_phones(void)
{
    if (player_get()->vehicle != VEHICLE_NONE) {
        return;
    }
    for (uint8_t i = 0; i < MISSION_COUNT; i++) {
        if (!(done & 1u << i) && player_near(FIRST_PHONE + i, PHONE_RANGE)) {
            start(i);
            return;
        }
    }
}

/* Puts the car or person of this step at its place. */
static void place_target(void)
{
    int x = TILE_CENTER(places[step->place].x), y = TILE_CENTER(places[step->place].y);

    if ((step->task == GET || step->task == DESTROY) && car == VEHICLE_NONE) {
        if (!vehicle_free_slots()) {
            traffic_make_room();
        }
        car = vehicle_spawn(x, y, 0, step->arg, DRIVER_NONE);
        if (car != VEHICLE_NONE) {
            vehicle_get(car)->special = true;
        }
    } else if (step->task == KILL && person == NONE) {
        npc_t *n = npc_spawn(x, y, LOOK_CIVILIAN + 1);
        if (n) {
            n->special = true;
            person = n - npc_get(0);
        }
    }
}

static bool car_gone(void)
{
    if (car == VEHICLE_NONE) {
        return false;
    }
    const vehicle_t *v = vehicle_get(car);
    return v->driver == DRIVER_FREE || !v->special; /* maybe somebody else's by now */
}

static bool person_gone(void)
{
    if (person == NONE) {
        return false;
    }
    const npc_t *n = npc_get(person);
    return n->state == NPC_FREE || n->state == NPC_DEAD || !n->special;
}

static bool step_finished(void)
{
    const player_t *player = player_get();

    switch (step->task) {
        case GO: return player_near(step->place, GOAL_RANGE);
        case GET: return car != VEHICLE_NONE && player->vehicle == car;
        case DELIVER:
            return player->vehicle == car && player_near(step->place, GOAL_RANGE) &&
                   abs(vehicle_get(car)->speed) < PARKED_SPEED;
        case KILL: return person_gone();
        case DESTROY: return car_gone();
        case RAMPAGE: return player->kills >= kills_needed;
        case LOSE: return !wanted_level();
        default: return false;
    }
}

void mission_step(void)
{
    if (player_get()->money >= CITY_GOAL && !(done & CITY_WON)) {
        done |= CITY_WON;
        message_show("YOU OWN THIS CITY! THE GAME IS WON");
    }
    if (current == NONE) {
        answer_phones();
        return;
    }
    place_target();
    if (step_finished()) {
        if (step->task == KILL) {
            release_person();
        } else if (step->task == DESTROY) {
            car = VEHICLE_NONE;
        } else if (step->task == DELIVER) {
            release_car();
        }
        next_step();
    } else if (car_gone()) {
        car = VEHICLE_NONE;
        mission_fail();
    } else if (time_left && !--time_left) {
        mission_fail();
    }
}

/* The closest phone that still has a job. */
static bool nearest_phone(int *x, int *y)
{
    const player_t *player = player_get();
    int best = WORLD_PIXELS * 2;

    for (uint8_t i = 0; i < MISSION_COUNT; i++) {
        int phone_x = TILE_CENTER(places[FIRST_PHONE + i].x);
        int phone_y = TILE_CENTER(places[FIRST_PHONE + i].y);
        int distance = (abs(phone_x - player->x) + abs(phone_y - player->y)) / UNITS_PER_PIXEL;
        if (!(done & 1u << i) && distance < best) {
            best = distance;
            *x = phone_x;
            *y = phone_y;
        }
    }
    return best < WORLD_PIXELS * 2;
}

bool mission_goal(int *x, int *y)
{
    if (current == NONE) {
        return nearest_phone(x, y);
    }
    switch (step->task) {
        case GO:
            break;
        case GET:
        case DESTROY:
            if (car == VEHICLE_NONE) {
                break;
            }
            *x = vehicle_get(car)->x;
            *y = vehicle_get(car)->y;
            return true;
        case DELIVER:
            if (player_get()->vehicle == car) {
                break;
            }
            *x = vehicle_get(car)->x; /* go back to the car first */
            *y = vehicle_get(car)->y;
            return true;
        case KILL:
            if (person == NONE) {
                break;
            }
            *x = npc_get(person)->x;
            *y = npc_get(person)->y;
            return true;
        default:
            return false;
    }
    *x = TILE_CENTER(places[step->place].x);
    *y = TILE_CENTER(places[step->place].y);
    return true;
}

uint8_t mission_seconds(void)
{
    return current == NONE ? 0 : (time_left + STEPS_PER_SECOND - 1) / STEPS_PER_SECOND;
}
