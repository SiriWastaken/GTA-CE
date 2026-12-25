#include "crates.h"

#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "gfx/places.h"
#include "message.h"
#include "mission.h"
#include "player.h"
#include "wanted.h"

#define RANGE 14   /* pixels */
#define RETURN 120 /* seconds until a taken crate is back */
#define STEPS_PER_SECOND 30

static uint8_t away[CRATES]; /* seconds until it is back */
static uint8_t tick;

void crates_init(void)
{
    memset(away, 0, sizeof away);
    tick = 0;
}

bool crate_present(uint8_t index)
{
    return !away[index];
}

/* False if it is of no use now. It stays there then. */
static bool take(uint8_t kind)
{
    player_t *player = player_get();

    switch (kind) {
        case CRATE_PISTOL:
            player_give(PISTOL, 40);
            message_show("PISTOL");
            break;
        case CRATE_UZI:
            player_give(UZI, 90);
            message_show("UZI");
            break;
        case CRATE_ROCKET:
            player_give(ROCKET, 8);
            message_show("ROCKET LAUNCHER");
            break;
        case CRATE_FLAME:
            player_give(FLAME, 120);
            message_show("FLAME THROWER");
            break;
        case CRATE_ARMOUR:
            player->armour = ARMOUR_MAX;
            message_show("ARMOUR");
            break;
        case CRATE_HEALTH:
            if (player->health == HEALTH_MAX) {
                return false;
            }
            player->health = HEALTH_MAX;
            message_show("GOOD AS NEW");
            break;
        case CRATE_BRIBE:
            if (!wanted_level()) {
                return false;
            }
            wanted_clear();
            message_show("THE COPS LOOK THE OTHER WAY");
            break;
        case CRATE_LIFE:
            if (player->lives == LIVES_MAX) {
                return false;
            }
            player->lives++;
            message_show("EXTRA LIFE");
            break;
        case CRATE_FRENZY:
            return mission_start_frenzy();
    }
    return true;
}

void crates_step(void)
{
    const player_t *player = player_get();
    uint8_t tile_x = (unsigned)player->x / TILE_UNITS, tile_y = (unsigned)player->y / TILE_UNITS;

    if (++tick == STEPS_PER_SECOND) {
        tick = 0;
    }
    for (uint8_t i = 0; i < CRATES; i++) {
        if (away[i]) {
            away[i] -= !tick;
            continue;
        }
        const crate_place_t *place = &crate_places[i];
        if ((uint8_t)(place->x - tile_x + 1) < 3 && (uint8_t)(place->y - tile_y + 1) < 3 &&
            abs(TILE_CENTER(place->x) - player->x) < RANGE * UNITS_PER_PIXEL &&
            abs(TILE_CENTER(place->y) - player->y) < RANGE * UNITS_PER_PIXEL && take(place->kind)) {
            away[i] = RETURN;
        }
    }
}
