/* Runs the game on CEmu's core without a calculator ROM.
 *
 *   run CLIBS_DIR GTACE.8xp GTAMAP0.8xv ... < script
 *
 * The program, the CE libraries, the CPU timing, the screen and the keypad are
 * real. The calculator's own ROM is not there: the few routines the game and
 * libraries call in it are imitated by rom_call() below, and anything else stops
 * the run with an error. So this shows bugs and speed in our code, but not how
 * the game gets along with the OS.
 *
 * Script lines: run MS, press KEY, release KEY, shot FILE.ppm, frames MS (prints
 * how long frames took). Exit status is 0 only if the program ended by itself
 * with its stack intact. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "asic.h"
#include "control.h"
#include "cpu.h"
#include "emu.h"
#include "flash.h"
#include "keypad.h"
#include "lcd.h"
#include "mem.h"
#include "port.h"
#include "schedule.h"

#define REG cpu.registers
#define OP1 0xD005F8
#define PROGRAM_SIZE 0xD0118C
#define PROGRAM_START 0xD1A881
#define STACK_TOP 0xD1A860
#define EXIT_ADDRESS 0x3F000
#define APPVAR 0x15

static struct { char name[9]; uint8_t type; uint32_t address; } vars[32];
static int var_count;
static uint32_t flash_next = 0x100000;
static uint8_t op_stack[16][11];
static int op_depth;
static enum { RUNNING, ENDED, FAILED } state;

/* Callbacks the core expects from a user interface */
void gui_console_clear(void) {}
void gui_console_printf(const char *format, ...) { (void)format; }
void gui_console_err_printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}
void gui_debug_open(int reason, uint32_t data) { (void)reason; (void)data; }
void gui_debug_close(void) {}
asic_rev_t gui_handle_reset(const boot_ver_t *boot, asic_rev_t loaded, asic_rev_t fallback,
                            emu_device_t device, bool *python)
{
    (void)boot; (void)loaded; (void)fallback; (void)device; (void)python;
    /* Old calculators have slower flash. */
    return getenv("OLD_FLASH") ? ASIC_REV_PRE_A : ASIC_REV_M;
}
