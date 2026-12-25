/* Host test for saving. The real AppVar routines are not tested by this. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/game.h"
#include "../src/mission.h"
#include "../src/player.h"
#include "../src/save.h"
#include "../src/storage.h"
#include "fake/files.h"

int main(void)
{
    assert(storage_open());
    assert(!save_load());

    game_init();
    player_get()->money = 123456;
    player_get()->lives = 3;
    player_get()->multiplier = 5;
    mission_init(0x15);
    assert(save_write());
    assert(file_find("GTASAVE") && !file_find("GTASAVEN"));

    game_init();
    assert(player_get()->money == 0 && mission_done() == 0);
    assert(save_load());
    save_apply();
    assert(player_get()->money == 123456 && player_get()->lives == 3);
    assert(player_get()->multiplier == 5 && mission_done() == 0x15);

    /* Writing over an old save, and running out of room */
    player_get()->money = 7;
    assert(save_write() && save_load());
    save_apply();
    assert(player_get()->money == 7);
    files_full = true;
    player_get()->money = 8;
    assert(!save_write() && save_load());
    save_apply();
    assert(player_get()->money == 7);
    files_full = false;

    /* Stopped between deleting the old one and renaming the new one */
    fake_file_t *f = file_find("GTASAVE");
    strcpy(f->name, "GTASAVEN");
    assert(save_load());
    assert(save_write() && file_find("GTASAVE"));

    /* Any changed byte is noticed, and so is a short file. */
    f = file_find("GTASAVE");
    for (size_t i = 0; i < f->size - 3; i++) { /* the host pads the end */
        f->data[i] ^= 0x10;
        assert(!save_load());
        f->data[i] ^= 0x10;
    }
    f->size--;
    assert(!save_load());
    puts("save ok");
    return 0;
}
