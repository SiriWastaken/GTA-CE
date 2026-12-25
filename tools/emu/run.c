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
 * how long frames took), poke HEX_ADDRESS=BYTE,
 * peek HEX_ADDRESS (three bytes), profile MS (writes addresses to profile.txt). Exit status is 0 only if the program ended by itself
 * with its stack intact. The saved game is written to GTASAVE.8xv, which can be
 * given to the next run. */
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

/* Where new variables and the OS's list of variables go in RAM */
#define NEW_VARS 0xD30000
#define NEW_VAR_SIZE 1024
#define VAR_LIST 0xD3E000

/* A deleted one has an empty name. */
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

static uint32_t read24(uint32_t address)
{
    return mem_peek_byte(address) | mem_peek_byte(address + 1) << 8 | mem_peek_byte(address + 2) << 16;
}

static void write24(uint32_t address, uint32_t value)
{
    for (int i = 0; i < 3; i++) {
        mem_poke_byte(address + i, value >> 8 * i);
    }
}

static uint32_t argument(int n) { return read24(REG.SPL + 3 + 3 * n); }

static void read_name(uint32_t address, char name[9])
{
    memset(name, 0, 9);
    for (int i = 0; i < 8 && (name[i] = mem_peek_byte(address + i)); i++) {
    }
}

static int find_var(const char *name, uint8_t type)
{
    for (int i = 0; i < var_count; i++) {
        if (vars[i].type == type && !strcmp(vars[i].name, name)) {
            return i;
        }
    }
    return -1;
}

/* Lists a variable the way the OS does, growing down from the address returned:
 * type, two unused bytes, address, name length, name. */
static uint32_t list_var(int i)
{
    uint32_t entry = VAR_LIST + 32 * i + 24;
    int length = strlen(vars[i].name);

    mem_poke_byte(entry, vars[i].type);
    for (int byte = 0; byte < 3; byte++) {
        mem_poke_byte(entry - 3 - byte, vars[i].address >> 8 * byte);
    }
    mem_poke_byte(entry - 6, length);
    for (int c = 0; c < length; c++) {
        mem_poke_byte(entry - 7 - c, vars[i].name[c]);
    }
    return entry;
}

static void to_archive(int i, const uint8_t *data, int size);

static void fail(const char *why, uint32_t address)
{
    printf("FAIL %s %06x\n", why, address);
    state = FAILED;
    cpu_set_signal(CPU_SIGNAL_EXIT);
}

static void copy(uint32_t to, uint32_t from, uint32_t size)
{
    uint8_t *data = malloc(size);
    for (uint32_t i = 0; i < size; i++) data[i] = mem_peek_byte(from + i);
    for (uint32_t i = 0; i < size; i++) mem_poke_byte(to + i, data[i]);
    free(data);
    cpu.cycles += 60 + size * (from < 0xD00000 ? 12 : 7);
}

static void fill(uint32_t to, uint8_t value, uint32_t size)
{
    for (uint32_t i = 0; i < size; i++) mem_poke_byte(to + i, value);
    cpu.cycles += 60 + size * 7;
}

/* Called whenever the CPU is about to run an address in the ROM area. Every byte
 * there is a RET, so doing the work here is all that is needed. The cycle counts
 * are rough. */
void rom_call(void)
{
    char name[9];
    int found;

    switch (REG.PC) {
    case EXIT_ADDRESS:
        state = ENDED;
        cpu_set_signal(CPU_SIGNAL_EXIT);
        break;
    case EXIT_ADDRESS + 1: case EXIT_ADDRESS + 2:
        break;

    /* C library and compiler helpers */
    case 0xA0: { /* memcmp */
        int difference = 0;
        for (uint32_t i = 0; i < argument(2) && !difference; i++) {
            difference = mem_peek_byte(argument(0) + i) - mem_peek_byte(argument(1) + i);
        }
        REG.HL = difference & 0xFFFFFF;
        break;
    }
    case 0xA4: case 0xA8: copy(argument(0), argument(1), argument(2)); REG.HL = argument(0); break;
    case 0xAC: fill(argument(0), argument(1), argument(2)); REG.HL = argument(0); break;
    case 0xB0: fill(argument(0), 0, argument(1)); REG.HL = argument(0); break;
    case 0xD4: /* strlen */
        REG.HL = 0;
        while (mem_peek_byte(argument(0) + REG.HL)) REG.HL++;
        break;
    case 0x12C: { /* _frameset: opens a stack frame of -HL bytes */
        uint32_t back = read24(REG.SPL);
        write24(REG.SPL, REG.IX);
        REG.IX = REG.SPL;
        REG.SPL = (REG.SPL + REG.HL - 3) & 0xFFFFFF;
        write24(REG.SPL, back);
        cpu.cycles += 60;
        break;
    }
    case 0x140: REG.HL = (REG.HL & 0xFFFFFF) / (REG.BC & 0xFFFFFF); cpu.cycles += 700; break;
    case 0x144: {
        uint32_t a = REG.HL & 0xFFFFFF, b = REG.BC & 0xFFFFFF;
        REG.DE = a / b;
        REG.HL = a % b;
        cpu.cycles += 700;
        break;
    }
    case 0x15C: case 0x15D: break; /* _indcall, a real JP (IY) in ROM */
    case 0x168: REG.HL |= REG.BC; break;
    case 0x374: fill(0xD40000, 0xFF, 153600); break;

    /* Finding variables */
    case 0x20320: copy(OP1, REG.HL, 9); REG.HL += 9; break;                 /* Mov9ToOP1 */
    case 0x20304: copy(REG.DE, REG.HL, 8); REG.HL += 8; REG.DE += 8; break; /* Mov8b */
    case 0x20614: case 0x20628:                                             /* push OP1 */
        for (int i = 0; i < 11; i++) op_stack[op_depth][i] = mem_peek_byte(OP1 + i);
        op_depth++;
        break;
    case 0x205DC: case 0x205C4:                                             /* pop OP1 */
        op_depth--;
        for (int i = 0; i < 11; i++) mem_poke_byte(OP1 + i, op_stack[op_depth][i]);
        break;
    case 0x2050C: /* ChkFindSym */
        read_name(OP1 + 1, name);
        found = find_var(name, mem_peek_byte(OP1));
        REG.flags.C = found < 0;
        if (found >= 0) {
            REG.DE = vars[found].address;
            REG.HL = list_var(found);
        }
        break;
    case 0x21F98: REG.flags.Z = REG.DE >= 0xD00000; break; /* ChkInRam */
    case 0x22180: /* os_GetAppVarData */
        read_name(argument(0), name);
        found = find_var(name, APPVAR);
        REG.HL = found < 0 ? 0 : vars[found].address + 10 + strlen(name);
        break;
    case 0x21D9C: REG.DE = read24(REG.HL) & 0xFFFF; REG.HL += 2; break;
    case 0x210DC: fill(REG.HL, 0, REG.BC); break;
    case 0x2051C: REG.flags.C = 0; REG.DE = REG.HL; break; /* EnoughMem */
    case 0x20514: break; /* InsertMem: every variable has room after it here */

    /* Changing variables */
    case 0x21338: /* CreateVar */
        read_name(OP1 + 1, vars[var_count].name);
        vars[var_count].type = REG.A;
        vars[var_count].address = NEW_VARS + NEW_VAR_SIZE * var_count;
        mem_poke_byte(vars[var_count].address, REG.HL);
        mem_poke_byte(vars[var_count].address + 1, REG.HL >> 8);
        REG.DE = vars[var_count].address;
        REG.HL = list_var(var_count);
        if (++var_count == sizeof vars / sizeof *vars) {
            fail("too many variables", 0);
        }
        break;
    case 0x21434: case 0x21448: /* DelVarArc, Arc_Unarc */
        read_name(OP1 + 1, name);
        found = find_var(name, mem_peek_byte(OP1));
        if (found < 0) {
            fail("no such variable", REG.PC);
        } else if (REG.PC == 0x21434) {
            vars[found].name[0] = 0;
        } else if (vars[found].address >= 0xD00000) {
            uint8_t data[NEW_VAR_SIZE];
            for (int i = 0; i < NEW_VAR_SIZE; i++) {
                data[i] = mem_peek_byte(vars[found].address + i);
            }
            to_archive(found, data, 2 + (data[0] | data[1] << 8));
        } else {
            fail("unarchiving is not imitated", REG.PC);
        }
        break;
    case 0x22078: REG.flags.Z = 0; break; /* FindFreeArcSpot */
    case 0x21D48: REG.flags.Z = !(REG.BC & 0xFFFFFF); break; /* ChkBCIs0 */
    case 0x228: REG.HL = (REG.HL & 0xFFFF) * (REG.BC & 0xFFFF) & 0xFFFF; break; /* _smulu */
    case 0x20C: REG.HL = (REG.HL & 0xFFFF) / (REG.BC & 0xFFFF); break;          /* _sdivu */

    /* Home screen */
    case 0x207C0: case 0x21D2C: {
        uint32_t text = REG.PC == 0x207C0 ? REG.HL : argument(0);
        printf("on screen: ");
        for (int c; (c = mem_peek_byte(text++));) putchar(c);
        putchar('\n');
        REG.HL = REG.PC == 0x207C0 ? text : 1;
        break;
    }
    case 0x20D8C: case 0x21D38: REG.A = 5; REG.HL = 5; break; /* wait for a key */
    case 0x4F0: case 0x4F4: case 0x20808: case 0x2080C: case 0x20814: case 0x20828:
    case 0x207F0: case 0x20848: case 0x21A3C:
        break; /* clearing and status bar */

    default:
        fail("no imitation of ROM routine", REG.PC);
    }
}

/* Reads a .8xp or .8xv. Returns the data, starting with its size bytes. */
static uint8_t *read_file(const char *path, char name[9], uint8_t *type, int *size)
{
    static uint8_t bytes[70000];
    FILE *file = fopen(path, "rb");
    if (!file || fread(bytes, 1, sizeof bytes, file) < 72) {
        fprintf(stderr, "cannot read %s\n", path);
        exit(2);
    }
    fclose(file);
    *size = bytes[57] | bytes[58] << 8;
    *type = bytes[59];
    memcpy(name, bytes + 60, 8);
    name[8] = 0;
    return bytes + 57 + bytes[55] + 2;
}

static void to_archive(int i, const uint8_t *data, int size)
{
    int name_size = strlen(vars[i].name);

    /* Variables never cross a 64 KB flash sector. */
    if ((flash_next & 0xFFFF) + size + 20 > 0x10000) {
        flash_next = (flash_next + 0xFFFF) & ~0xFFFF;
    }
    uint8_t *flash = mem.flash.block + flash_next;
    flash[9] = name_size;
    memcpy(flash + 10, vars[i].name, name_size);
    memcpy(flash + 10 + name_size, data, size);
    vars[i].address = flash_next;
    flash_next += 10 + name_size + size;
}

static void archive(const char *path)
{
    int size;
    uint8_t *data = read_file(path, vars[var_count].name, &vars[var_count].type, &size);
    to_archive(var_count++, data, size);
}

/* Writes a variable to a file that read_file understands. */
static void keep(const char *name)
{
    char path[32];
    uint8_t header[74] = { 0 };
    int i = find_var(name, APPVAR);

    if (i < 0 || vars[i].address >= 0xD00000) {
        return;
    }
    const uint8_t *data = mem.flash.block + vars[i].address + 10 + strlen(name);
    int size = 2 + (data[0] | data[1] << 8);
    header[55] = 15;
    header[57] = size;
    header[58] = size >> 8;
    header[59] = APPVAR;
    memcpy(header + 60, name, strlen(name));
    snprintf(path, sizeof path, "%s.8xv", name);
    FILE *file = fopen(path, "wb");
    if (!file) {
        perror(path);
        exit(2);
    }
    fwrite(header, 1, sizeof header, file);
    fwrite(data, 1, size, file);
    fclose(file);
}

static void power_on(void)
{
    asic_init();
    mem.flash.size = 0x400000;
    mem.flash.block = malloc(mem.flash.size);
    memset(mem.flash.block, 0xFF, mem.flash.size);
    memset(mem.flash.block, 0xC9, 0x40000);            /* RET */
    memcpy(mem.flash.block + 0x15C, "\xFD\xE9", 2);    /* JP (IY) */
    memcpy(mem.flash.block + EXIT_ADDRESS, "\0\x18\xFE", 3); /* loop forever */
    set_device_type(TI84PCE);
    asic_reset();
    emu_set_run_rate(1000);

    /* What the boot code and OS would have set up */
    static const struct { uint32_t address; uint8_t size; uint32_t value; } setup[] = {
        { 0xE00000, 1, 1 }, { 0xE00002, 1, 6 }, { 0xE00005, 1, 4 },
        { 0xE30000, 4, 0x1F0A0338 }, { 0xE30004, 4, 0x0402093F }, { 0xE30008, 4, 0x00EF7802 },
        { 0xE30010, 4, 0xD40000 }, { 0xE30018, 4, 0x92D },
        { 0xF50000, 4, 0x0F000F00 }, { 0xF50004, 4, 0xFF0808 },
    };
    port_poke_byte(1, 3); /* 48 MHz */
    for (size_t i = 0; i < sizeof setup / sizeof *setup; i++) {
        for (int byte = 0; byte < setup[i].size; byte++) {
            mem_poke_byte(setup[i].address + byte, setup[i].value >> 8 * byte);
        }
    }
}

static void start(const char *path)
{
    char name[9];
    uint8_t type;
    int size;
    uint8_t *data = read_file(path, name, &type, &size);

    for (int i = 2; i < size; i++) {
        mem_poke_byte(PROGRAM_START - 4 + i, data[i]);
    }
    write24(PROGRAM_SIZE, size - 4);
    REG.MBASE = 0xD0;
    REG.IY = 0xD00080;
    REG.SPL = STACK_TOP - 3;
    write24(REG.SPL, EXIT_ADDRESS);
    cpu.IEF1 = cpu.IEF2 = 0;
    cpu_flush(PROGRAM_START, true);
}

static void run(int ms, int *frames)
{
    uint32_t shown = lcd.upbase;
    int last = -1;

    for (int i = 0; i < ms && state == RUNNING; i++) {
        emu_run(1);
        if (frames && lcd.upbase != shown) {
            shown = lcd.upbase;
            if (last >= 0) frames[i - last < 99 ? i - last : 99]++;
            last = i;
        }
    }
}

static void screenshot(const char *path)
{
    FILE *file = fopen(path, "wb");
    if (!file) {
        perror(path);
        exit(2);
    }
    fprintf(file, "P6 320 240 255\n");
    for (int i = 0; i < 320 * 240; i++) {
        int index = mem_peek_byte(lcd.upbase + i) * 2;
        int color = lcd.paletteBytes[index] | lcd.paletteBytes[index + 1] << 8;
        fputc((color >> 10 & 31) << 3, file);
        fputc((color >> 5 & 31) << 3, file);
        fputc((color & 31) << 3, file);
    }
    fclose(file);
}

static void key(const char *name, bool down)
{
    static const struct { const char *name; int row, column; } keys[] = {
        { "down", 7, 0 }, { "left", 7, 1 }, { "right", 7, 2 }, { "up", 7, 3 },
        { "clear", 6, 6 }, { "2nd", 1, 5 }, { "alpha", 2, 7 },
        { "mode", 1, 6 }, { "graph", 1, 0 }, { "enter", 6, 0 },
    };
    for (size_t i = 0; i < sizeof keys / sizeof *keys; i++) {
        if (!strcmp(keys[i].name, name)) {
            emu_keypad_event(keys[i].row, keys[i].column, down);
            return;
        }
    }
    fprintf(stderr, "unknown key %s\n", name);
    exit(2);
}

int main(int argc, char **argv)
{
    char line[256], command[32], value[200], path[512];

    if (argc < 3) {
        fprintf(stderr, "usage: run CLIBS_DIR program.8xp [file.8xv ...] < script\n");
        return 2;
    }
    power_on();
    static const char *const libraries[] = { "libload", "graphx", "keypadc", "fileioc" };
    for (int i = 0; i < 4; i++) {
        snprintf(path, sizeof path, "%s/%s.8xv", argv[1], libraries[i]);
        archive(path);
    }
    for (int i = 3; i < argc; i++) {
        archive(argv[i]);
    }
    start(argv[2]);

    while (state == RUNNING && fgets(line, sizeof line, stdin)) {
        if (sscanf(line, "%31s %199s", command, value) != 2) {
            continue;
        }
        if (!strcmp(command, "run")) {
            run(atoi(value), NULL);
        } else if (!strcmp(command, "frames")) {
            int frames[100] = { 0 };
            run(atoi(value), frames);
            printf("frame times:");
            for (int i = 0; i < 100; i++) {
                if (frames[i]) printf(" %dms x%d", i, frames[i]);
            }
            putchar('\n');
        } else if (!strcmp(command, "profile")) {
            /* Where the program is, 20 times per millisecond */
            FILE *file = fopen("profile.txt", "w");
            emu_set_run_rate(20000);
            for (int i = 0; i < atoi(value) * 20 && state == RUNNING; i++) {
                emu_run(1);
                fprintf(file, "%06x\n", REG.PC);
            }
            emu_set_run_rate(1000);
            fclose(file);
        } else if (!strcmp(command, "poke")) {
            unsigned address, byte;
            if (sscanf(value, "%x=%u", &address, &byte) == 2) {
                mem_poke_byte(address, byte);
            }
        } else if (!strcmp(command, "peek")) {
            unsigned address = strtoul(value, NULL, 16);
            printf("%06x: %u\n", address, read24(address));
        } else if (!strcmp(command, "shot")) {
            screenshot(value);
        } else {
            key(value, !strcmp(command, "press"));
        }
    }
    if (state == ENDED && REG.SPL == STACK_TOP) {
        keep("GTASAVE");
        puts("exited cleanly");
        return 0;
    }
    printf("FAIL %s, pc %06x, sp %06x\n", state == RUNNING ? "still running" : "bad exit", REG.PC, REG.SPL);
    return 1;
}
