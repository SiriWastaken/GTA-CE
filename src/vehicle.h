#ifndef VEHICLE_H
#define VEHICLE_H

#include <stdbool.h>
#include <stdint.h>

#define VEHICLE_COUNT 16
#define VEHICLE_SPARE 5 /* slots that ordinary traffic leaves for police and missions */
#define VEHICLE_NONE 255

#define LANE_FREE 4 /* not following a lane but driving with vehicle_drive */
#define BROKEN 100  /* damage at which a car catches fire */

typedef enum { SEDAN, SPORTS, TAXI, POLICE, VAN, VEHICLE_KINDS } vehicle_kind_t;

typedef enum {
    DRIVER_FREE, /* slot not in use */
    DRIVER_NONE, /* parked, or rolling after a crash */
    DRIVER_PLAYER,
    DRIVER_TRAFFIC,
    DRIVER_POLICE,
} driver_t;

typedef struct {
    int x, y;      /* centre, in 1/256 pixel */
    int vx, vy;    /* 1/256 pixel per step */
    int speed;     /* wanted speed along the angle, negative in reverse */
    uint8_t angle; /* see angle.h */
    uint8_t kind;
    uint8_t driver;
    uint8_t lane;     /* traffic: 0 to 3, clockwise from up, or LANE_FREE */
    uint8_t junction; /* traffic: tiles driven inside the current junction */
    uint8_t waiting;  /* traffic: steps spent behind something */
    uint8_t damage;   /* on fire from BROKEN */
    uint8_t burning;  /* steps on fire */
    uint8_t fuse;     /* steps until its bomb goes off, or 0 */
    bool bomb;        /* has one from the bomb shop */
    bool bailed;      /* its driver still has to be put on the street */
    bool special;     /* belongs to a mission: never removed for being far away */
} vehicle_t;

void vehicle_init(void);

/* Pointers stay valid, but the slot may be reused once its driver is FREE. */
vehicle_t *vehicle_get(uint8_t index);
const char *vehicle_name(uint8_t kind);
uint8_t vehicle_free_slots(void);

/* Returns the slot, or VEHICLE_NONE if all are taken. */
uint8_t vehicle_spawn(int x, int y, uint8_t angle, vehicle_kind_t kind, driver_t driver);

void vehicle_hurt(uint8_t index, uint8_t amount);

/* Nearest vehicle whose centre is within range pixels, or VEHICLE_NONE. Pass
 * a slot in skip to leave it out. */
uint8_t vehicle_near(int x, int y, uint8_t range, uint8_t skip);

/* One 1/30 second step for a vehicle that is not traffic. throttle and steer
 * are -1, 0 or 1. */
void vehicle_drive(uint8_t index, int throttle, int steer);

/* Lets every vehicle without a driver roll to a stop. */
void vehicle_step_empty(void);

#endif
