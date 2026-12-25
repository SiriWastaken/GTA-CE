#ifndef VEHICLE_H
#define VEHICLE_H

#include <stdbool.h>
#include <stdint.h>

#define VEHICLE_COUNT 12
#define VEHICLE_NONE 255

typedef enum { SEDAN, SPORTS, TAXI, POLICE, VAN, VEHICLE_KINDS } vehicle_kind_t;

typedef enum {
    DRIVER_FREE, /* slot not in use */
    DRIVER_NONE, /* parked, or rolling after a crash */
    DRIVER_PLAYER,
    DRIVER_TRAFFIC,
} driver_t;

typedef struct {
    int x, y;      /* centre, in 1/256 pixel */
    int vx, vy;    /* 1/256 pixel per step */
    int speed;     /* wanted speed along the angle, negative in reverse */
    uint8_t angle; /* see angle.h */
    uint8_t kind;
    uint8_t driver;
    uint8_t lane;     /* traffic: direction 0 to 3, clockwise from up */
    uint8_t junction; /* traffic: tiles driven inside the current junction */
    uint8_t waiting;  /* traffic: steps spent behind something */
} vehicle_t;

void vehicle_init(void);

/* Pointers stay valid, but the slot may be reused once its driver is FREE. */
vehicle_t *vehicle_get(uint8_t index);
const char *vehicle_name(uint8_t kind);

/* Returns the slot, or VEHICLE_NONE if all are taken. */
uint8_t vehicle_spawn(int x, int y, uint8_t angle, vehicle_kind_t kind, driver_t driver);

/* Nearest vehicle whose centre is within range pixels, or VEHICLE_NONE. Pass
 * a slot in skip to leave it out. */
uint8_t vehicle_near(int x, int y, uint8_t range, uint8_t skip);

/* One 1/30 second step for a vehicle that is not traffic. throttle and steer
 * are -1, 0 or 1. */
void vehicle_drive(uint8_t index, int throttle, int steer);

/* Lets every vehicle without a driver roll to a stop. */
void vehicle_step_empty(void);

#endif
