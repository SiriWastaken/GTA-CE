#include "hud.h"

#include <graphx.h>
#include <stdint.h>
#include <string.h>

#include "colors.h"
#include "game.h"
#include "message.h"
#include "mission.h"
#include "player.h"
#include "render.h"
#include "wanted.h"

#define TOP VIEW_HEIGHT
#define TEXT_Y (TOP + 4)
#define HUD_HEIGHT (GFX_LCD_HEIGHT - TOP)
#define STAT_FRAMES 16

/* Everything the bar shows. It changes rarely, so the bar is only redrawn when
 * this does. */
typedef struct {
    unsigned money;
    uint8_t multiplier, lives, health, armour, weapon, ammo, wanted, seconds;
} shown_t;

static shown_t shown;
static uint8_t dirty; /* buffers whose bar is out of date */

static bool stats_on;
static struct {
    uint8_t frames;
    clock_t since, simulation, draw; /* totals over the last frames, in ticks */
} stats;

void hud_init(void)
{
    dirty = 2;
    stats.frames = 0;
    stats.simulation = stats.draw = 0;
    stats.since = clock();
}

void hud_toggle_stats(void)
{
    stats_on = !stats_on;
    dirty = 2;
}

/* Prints ticks / STAT_FRAMES as milliseconds with one decimal. */
static void print_ms(clock_t ticks)
{
    unsigned tenths = ticks * 10000 / CLOCKS_PER_SEC / STAT_FRAMES;
    gfx_PrintUInt(tenths / 10, 1);
    gfx_PrintChar('.');
    gfx_PrintUInt(tenths % 10, 1);
}

static clock_t shown_simulation, shown_draw;
static unsigned shown_fps;

void hud_count_frame(clock_t simulation, clock_t draw)
{
    stats.simulation += simulation;
    stats.draw += draw;
    if (++stats.frames < STAT_FRAMES) {
        return;
    }
    clock_t now = clock();
    shown_fps = STAT_FRAMES * CLOCKS_PER_SEC / (now - stats.since);
    shown_simulation = stats.simulation;
    shown_draw = stats.draw;
    stats.frames = 0;
    stats.simulation = stats.draw = 0;
    stats.since = now;
    if (stats_on) {
        dirty = 2;
    }
}

static void draw_stats(void)
{
    gfx_PrintStringXY("SIM ", 4, TEXT_Y);
    print_ms(shown_simulation);
    gfx_PrintString("  DRAW ");
    print_ms(shown_draw);
    gfx_PrintString("  FPS ");
    gfx_PrintUInt(shown_fps, 1);
}

static void draw_bar(uint8_t y, uint8_t height, uint8_t value, uint8_t color)
{
    gfx_SetColor(COLOR_GREY);
    gfx_FillRectangle_NoClip(136, y, 50, height);
    gfx_SetColor(color);
    if (value) {
        gfx_FillRectangle_NoClip(136, y, (value + 1) / 2, height);
    }
}

static void draw_values(void)
{
    gfx_PrintStringXY("$", 4, TEXT_Y);
    gfx_PrintUInt(shown.money, 1);
    gfx_PrintStringXY("x", 76, TEXT_Y);
    gfx_PrintUInt(shown.multiplier, 1);
    gfx_PrintStringXY("L", 108, TEXT_Y);
    gfx_PrintUInt(shown.lives, 1);
    draw_bar(TOP + 3, 6, shown.health, shown.health > 30 ? COLOR_GREEN : COLOR_RED);
    draw_bar(TOP + 11, 3, shown.armour, COLOR_BLUE);

    if (shown.seconds) {
        gfx_SetTextFGColor(COLOR_YELLOW);
        gfx_PrintStringXY("TIME ", 192, TEXT_Y);
        gfx_PrintUInt(shown.seconds, 1);
        gfx_SetTextFGColor(COLOR_WHITE);
    } else {
        gfx_PrintStringXY(weapon_name(shown.weapon), 192, TEXT_Y);
        if (shown.weapon != FIST) {
            gfx_PrintChar(' ');
            gfx_PrintUInt(shown.ammo, 1);
        }
    }

    for (uint8_t i = 0; i < WANTED_MAX; i++) {
        int x = GFX_LCD_WIDTH - 12 * (WANTED_MAX - i);
        gfx_SetColor(i < shown.wanted ? COLOR_BLUE : COLOR_GREY);
        gfx_FillRectangle_NoClip(x, TOP + 7, 9, 6);
        gfx_FillRectangle_NoClip(x + 2, TOP + 3, 5, 3); /* a cap */
    }
}

void hud_draw(void)
{
    const player_t *player = player_get();
    shown_t now;

    memset(&now, 0, sizeof now); /* the gaps between fields count in memcmp */
    now.money = player->money;
    now.multiplier = player->multiplier;
    now.lives = player->lives;
    now.health = player->health;
    now.armour = player->armour;
    now.weapon = player->weapon;
    now.ammo = player->ammo[player->weapon];
    now.wanted = wanted_level();
    now.seconds = mission_seconds();
    if (memcmp(&now, &shown, sizeof now) != 0) {
        shown = now;
        dirty = 2;
    }
    if (!dirty) {
        return;
    }
    dirty--;

    gfx_SetColor(COLOR_BLACK);
    gfx_FillRectangle_NoClip(0, TOP, GFX_LCD_WIDTH, HUD_HEIGHT);
    if (stats_on) {
        draw_stats();
    } else {
        draw_values();
    }
}

static void draw_title(const char *text, uint8_t color)
{
    gfx_SetTextScale(4, 4);
    int x = (GFX_LCD_WIDTH - (int)gfx_GetStringWidth(text)) / 2;
    /* Large text is slow, so a black band makes it readable and not a shadow. */
    gfx_SetColor(COLOR_BLACK);
    gfx_FillRectangle_NoClip(0, 84, GFX_LCD_WIDTH, 42);
    gfx_SetTextFGColor(color);
    gfx_PrintStringXY(text, x, 90);
    gfx_SetTextFGColor(COLOR_WHITE);
    gfx_SetTextScale(1, 1);
}

void hud_draw_messages(void)
{
    const char *text = message_get();
    if (text) {
        gfx_SetColor(COLOR_BLACK);
        gfx_FillRectangle_NoClip(0, 0, GFX_LCD_WIDTH, 13);
        gfx_PrintStringXY(text, (GFX_LCD_WIDTH - (int)gfx_GetStringWidth(text)) / 2, 3);
    }
    switch (game_state()) {
        case GAME_WASTED: draw_title("WASTED", COLOR_RED); break;
        case GAME_BUSTED: draw_title("BUSTED", COLOR_BLUE); break;
        case GAME_OVER: draw_title("GAME OVER", COLOR_WHITE); break;
        default: break;
    }
}
