/*
 * c64u_ponte_vice.c - a DMA window on the bus of the C64: reads and writes
 * with the current memory map, the rows of the keyboard, the reset.
 *
 * The rules of the window follow UE2-C64U-Emulator by Jondalar
 * (GPL-3.0-or-later), docs/hw/10-c64-machine.md.
 */








#include "vice.h"

#include <stdint.h>

#include "c64cia.h"
#include "c64mem.h"
#include "cartio.h"
#include "keyboard.h"
#include "machine.h"
#include "maincpu.h"
#include "mem.h"
#include "vicii.h"

uint8_t c64u_vice_leggi(uint16_t a, int ultimax, int solo_ram);
void c64u_vice_scrivi(uint16_t a, uint8_t v, int ultimax, int solo_ram);
int c64u_vice_riga(int r);
void c64u_vice_reset(void);
uint64_t c64u_vice_clk(void);
long c64u_vice_hz(void);









static uint8_t io_leggi(uint16_t a)
{
    switch (a & 0xff00) {
        case 0xd000: return c64io_d000_read(a);
        case 0xd100: return c64io_d100_read(a);
        case 0xd200: return c64io_d200_read(a);
        case 0xd300: return c64io_d300_read(a);
        case 0xd400: return c64io_d400_read(a);
        case 0xd500: return c64io_d500_read(a);
        case 0xd600: return c64io_d600_read(a);
        case 0xd700: return c64io_d700_read(a);
        case 0xd800: case 0xd900: case 0xda00: case 0xdb00: return colorram_read(a);
        case 0xdc00: return cia1_read(a);
        case 0xdd00: return c64io_dd00_read(a);
        case 0xde00: return c64io_de00_read(a);
        default: return c64io_df00_read(a);
    }
}

static void io_scrivi(uint16_t a, uint8_t v)
{
    switch (a & 0xff00) {
        case 0xd000: c64io_d000_store(a, v); break;
        case 0xd100: c64io_d100_store(a, v); break;
        case 0xd200: c64io_d200_store(a, v); break;
        case 0xd300: c64io_d300_store(a, v); break;
        case 0xd400: c64io_d400_store(a, v); break;
        case 0xd500: c64io_d500_store(a, v); break;
        case 0xd600: c64io_d600_store(a, v); break;
        case 0xd700: c64io_d700_store(a, v); break;
        case 0xd800: case 0xd900: case 0xda00: case 0xdb00: colorram_store(a, v); break;
        case 0xdc00: cia1_store(a, v); break;
        case 0xdd00: c64io_dd00_store(a, v); break;
        case 0xde00: c64io_de00_store(a, v); break;
        default: c64io_df00_store(a, v); break;
    }
}

uint8_t c64u_vice_leggi(uint16_t a, int ultimax, int solo_ram)
{
    if (solo_ram) {
        return mem_ram[a];
    }
    if (ultimax) {
        if (a < 2) {
            return mem_read(a);
        }
        if (a < 0x1000) {
            return mem_ram[a];
        }
        if (a >= 0xd000 && a < 0xe000) {
            return io_leggi(a);
        }
        return 0xff;
    }
    return mem_read(a);
}

void c64u_vice_scrivi(uint16_t a, uint8_t v, int ultimax, int solo_ram)
{
    if (solo_ram) {
        mem_ram[a] = v;
        return;
    }
    if (ultimax) {
        if (a < 2) {
            mem_store(a, v);
        } else if (a < 0x1000) {
            mem_ram[a] = v;
        } else if (a >= 0xd000 && a < 0xe000) {
            io_scrivi(a, v);
        }
        return;
    }
    mem_store(a, v);
}

int c64u_vice_riga(int r)
{
    return (r >= 0 && r < KBD_ROWS) ? (keyarr[r] & 0xff) : 0;
}

void c64u_vice_reset(void)
{
    machine_trigger_reset(MACHINE_RESET_MODE_RESET_CPU);
}

uint64_t c64u_vice_clk(void)
{
    return (uint64_t)maincpu_clk;
}

long c64u_vice_hz(void)
{
    return machine_get_cycles_per_second();
}


















