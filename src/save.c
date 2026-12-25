#include "save.h"

#include <fileioc.h>
#include <stdint.h>
#include <string.h>

#include "mission.h"
#include "player.h"

#define NAME "GTASAVE"
#define NEW_NAME "GTASAVEN" /* a save that is not finished yet */
#define VERSION 1

typedef struct {
    char magic[4];
    uint8_t version;
    uint8_t lives;
    uint8_t multiplier;
    unsigned money;
    unsigned missions;
    uint8_t sum; /* of all bytes before it */
} save_t;

static save_t saved;

static uint8_t sum(void)
{
    const uint8_t *bytes = (const uint8_t *)&saved;
    uint8_t total = 0x5A;

    for (uint8_t i = 0; i < offsetof(save_t, sum); i++) {
        total = total * 3 + bytes[i];
    }
    return total;
}

static bool load(const char *name)
{
    uint8_t file = ti_Open(name, "r");
    if (!file) {
        return false;
    }
    bool ok = ti_Read(&saved, sizeof saved, 1, file) == 1;
    ti_Close(file);
    return ok && memcmp(saved.magic, "GTSV", 4) == 0 && saved.version == VERSION &&
           saved.sum == sum() && saved.lives >= 1 && saved.lives <= LIVES_MAX &&
           saved.multiplier >= 1 && saved.multiplier <= MULTIPLIER_MAX &&
           saved.money <= MONEY_MAX && saved.missions < CITY_WON * 2;
}

bool save_load(void)
{
    /* The second one only exists if the last save was cut short. */
    return load(NAME) || load(NEW_NAME);
}

void save_apply(void)
{
    player_t *player = player_get();

    player->lives = saved.lives;
    player->multiplier = saved.multiplier;
    player->money = saved.money;
    mission_init(saved.missions);
}

bool save_write(void)
{
    const player_t *player = player_get();

    memset(&saved, 0, sizeof saved); /* also the gaps between fields */
    memcpy(saved.magic, "GTSV", 4);
    saved.version = VERSION;
    saved.lives = player->lives;
    saved.multiplier = player->multiplier;
    saved.money = player->money;
    saved.missions = mission_done();
    saved.sum = sum();

    /* The old save stays until the new one is complete. */
    uint8_t file = ti_Open(NEW_NAME, "w");
    if (!file) {
        return false;
    }
    bool ok = ti_Write(&saved, sizeof saved, 1, file) == 1;
    /* RAM is lost in a reset, so archive it unless that needs a clean-up first. */
    if (ok && ti_ArchiveHasRoom(sizeof saved + 32)) {
        ti_SetArchiveStatus(true, file);
    }
    ti_Close(file);
    if (!ok) {
        ti_Delete(NEW_NAME);
        return false;
    }
    ti_Delete(NAME);
    return ti_Rename(NEW_NAME, NAME) == 0;
}
