/*
 * scpucart_cpu_std.c - the 65816 of the SuperCPU 64 as a cartridge (x64).
 *
 * From scpu64cpu.c and main65816cpu.c of VICE, written by
 *  Kajtar Zsolt <soci@c64.rulez.org>
 *  Marco van den Heuvel <blackystardust68@yahoo.com>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 */















#include "vice.h"

#include "scpucart_rename.h"

#include <stdio.h>
#include <stdlib.h>

#include "6510core.h"
#include "alarm.h"
#include "archdep.h"
#include "autostart.h"
#include "debug.h"
#include "interrupt.h"
#include "log.h"
#include "machine.h"
#include "main65816cpu.h"
#include "mem.h"
#include "monitor.h"
#include "scpu64mem.h"
#include "snapshot.h"
#include "traps.h"
#include "types.h"
#include "vicii.h"

#include "reu.h"
#include "wdc65816.h"

#include "scpu64cpu.h"
#include "scpucart.h"

#ifndef EXIT_FAILURE
#define EXIT_FAILURE 1
#endif

/* ------------------------------------------------------------------------- */


#define CYCLE_EXACT_ALARM






#ifndef SCPU_PROVA_MHZ
#define SCPU_PROVA_MHZ 20
#endif
#define SCPU_SOGLIA ((CLOCK)SCPU_PROVA_MHZ * 1000000)
#define SCPU_FASE(x) ((CLOCK)((x) / 20) * SCPU_PROVA_MHZ)

uint8_t scpu64_fastmode = 1;
static CLOCK buffer_finish, buffer_finish_half;
static CLOCK maincpu_diff, maincpu_accu;
int scpu64_emulation_mode;



extern alarm_context_t *maincpu_alarm_context;
int maincpu_ba_low_flags = 0;
static CLOCK maincpu_ba_low_start = CLOCK_MAX;




static CLOCK vicii_bus_da = CLOCK_MAX;
static CLOCK vicii_bus_fino_a = 0;

CLOCK scpu64_get_half_cycle(void)
{
    if (scpu64_fastmode) {
        return maincpu_accu / (SCPU_SOGLIA / 20);
    }
    return -1;
}

void maincpu_steal_cycles(void)
{


    if (maincpu_ba_low_flags & MAINCPU_BA_LOW_REU) {
        reu_dma_start();
        maincpu_ba_low_flags &= ~MAINCPU_BA_LOW_REU;
    }

    while (maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context)) {
        alarm_context_dispatch(maincpu_alarm_context, maincpu_clk);
    }
}

inline static void check_ba(void)
{
    if (!scpu64_fastmode && maincpu_ba_low_flags) {
        maincpu_steal_cycles();
    }
}

static inline void scpu64_maincpu_inc(void)
{
    while (maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context)) {
        alarm_context_dispatch(maincpu_alarm_context, maincpu_clk);
    }
    maincpu_clk++;

}




static inline void aspetta_vicii(int scrittura)
{
    while (maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context)) {
        alarm_context_dispatch(maincpu_alarm_context, maincpu_clk);
    }
    if (maincpu_clk < vicii_bus_fino_a && maincpu_clk >= vicii_bus_da
        && maincpu_clk - vicii_bus_da >= (CLOCK)(scrittura ? 3 : 0)) {
        while (maincpu_clk < vicii_bus_fino_a) {
            scpu64_maincpu_inc();
        }
    }
}

static inline void scpu64_clock_inc(int write)
{
    if (scpu64_fastmode) {
        maincpu_accu += maincpu_diff;
        if (maincpu_accu > SCPU_SOGLIA) {
            maincpu_accu -= SCPU_SOGLIA;
            scpu64_maincpu_inc();
        }
    } else {
        scpu64_maincpu_inc();
    }
}

static inline void wait_buffer(void)
{
    if (buffer_finish > maincpu_clk || (buffer_finish == maincpu_clk && buffer_finish_half > maincpu_accu)) {
        maincpu_accu = buffer_finish_half;
        while (maincpu_clk < buffer_finish) {
            if (maincpu_clk >= maincpu_ba_low_start) {
                maincpu_steal_cycles();
            }
            aspetta_vicii(1);
            scpu64_maincpu_inc();
        }
    }
}

void scpu64_clock_read_stretch_eprom(void)
{
    if (scpu64_fastmode) {
        maincpu_accu += maincpu_diff * 3;
        if (maincpu_accu > SCPU_SOGLIA) {
            maincpu_accu -= SCPU_SOGLIA;
            scpu64_maincpu_inc();
        }
    } else {
        if (maincpu_ba_low_flags) {
            maincpu_steal_cycles();
        }
    }
}

void scpu64_clock_write_stretch_eprom(void)
{
    if (scpu64_fastmode) {
        maincpu_accu += maincpu_diff * 3;
        if (maincpu_accu > SCPU_SOGLIA) {
            maincpu_accu -= SCPU_SOGLIA;
            scpu64_maincpu_inc();
        }
    }
}

#define SHIFT -2000000
void scpu64_clock_read_stretch_io(void)
{
    if (maincpu_ba_low_flags) {
        maincpu_steal_cycles();
    }
    if (scpu64_fastmode) {
        aspetta_vicii(0);
    }
    if (scpu64_fastmode) {
        wait_buffer();
        if (maincpu_accu >= SCPU_FASE(0 + SHIFT + 20000000)) {
            scpu64_maincpu_inc();
        }
        scpu64_maincpu_inc();
        maincpu_accu = SCPU_FASE(11500000 + SHIFT); /* measured */
    }
}

void scpu64_clock_write_stretch_io_start(void) /* before write! */
{
    if (scpu64_fastmode) {
        wait_buffer();
        if (maincpu_accu >= SCPU_FASE(0 + SHIFT + 20000000)) {
            scpu64_maincpu_inc();
        }
    }
    if (maincpu_clk >= maincpu_ba_low_start) {
        maincpu_steal_cycles();
    }
    if (scpu64_fastmode) {
        aspetta_vicii(1);
    }
}

void scpu64_clock_write_stretch_io_start_cia(void) /* before write! */
{
    if (scpu64_fastmode) {
        wait_buffer();
        if (maincpu_accu >= SCPU_FASE(0 + SHIFT + 20000000)) {
            scpu64_maincpu_inc();
        }
        scpu64_maincpu_inc();
        if (maincpu_ba_low_flags) { /* yes it's not an ordinary write, can't be performed in the BA delay */
            maincpu_steal_cycles();
        }
        aspetta_vicii(0);
    }
}

void scpu64_clock_write_stretch_io_cia(void) /* after write! */
{
    if (scpu64_fastmode) {
        maincpu_accu = SCPU_FASE(16800000 + SHIFT); /* measured */
        scpu64_maincpu_inc();
    }
}

void scpu64_clock_write_stretch_io(void) /* before write! */
{
    if (scpu64_fastmode) {
        maincpu_accu = SCPU_FASE(11500000 + SHIFT); /* measured */
        scpu64_maincpu_inc();
    }
}

void scpu64_clock_write_stretch_io_long(void) /* before write! */
{
    if (scpu64_fastmode) {
        maincpu_accu = SCPU_FASE(17600000 + SHIFT); /* measured */
        scpu64_maincpu_inc();
    }
}

void scpu64_clock_write_stretch(void)
{
    if (scpu64_fastmode) {
        wait_buffer();
        buffer_finish = maincpu_clk + 1;
        if (maincpu_accu >= SCPU_FASE(0 + SHIFT + 20000000)) {
            buffer_finish++;
        }
        buffer_finish_half = SCPU_FASE(11500000 + SHIFT);
    }
}

void scpu64_set_fastmode(int mode)
{
    if (scpu64_fastmode != mode) {
        if (!mode) {
            scpu64_maincpu_inc();
            maincpu_accu = SCPU_FASE(17700000 + SHIFT); /* measured */
        }
        scpu64_fastmode = mode;
        maincpu_resync_limits();
    }
}

void scpu64_set_fastmode_nosync(int mode)
{
    if (scpu64_fastmode != mode) {
        scpu64_fastmode = mode;
        maincpu_resync_limits();
    }
}

/* TODO: refresh */
static uint32_t simm_cell;
static uint32_t simm_row_mask = ~(2048 * 4 - 1);

void scpu64_set_simm_row_size(int value)
{
    simm_row_mask = ~((1 << value) - 1);
}

void scpu64_clock_read_stretch_simm(uint32_t addr)
{
    if (scpu64_fastmode) {
        if (!((simm_cell ^ addr) & ~3)) {
            return; /* same cell, no delay */
        } else if ((simm_cell ^ addr) & simm_row_mask) {
            /* different row, two and half delay */
            maincpu_accu += maincpu_diff * 2 + (maincpu_diff >> 1);
        } else if (!(((simm_cell + 4) ^ addr) & ~3)) {
            simm_cell = addr;
            return; /* next cell, no delay */
        } else {
            maincpu_accu += maincpu_diff;/* same row, one delay */
        }
        simm_cell = addr;
        if (maincpu_accu > SCPU_SOGLIA) {
            maincpu_accu -= SCPU_SOGLIA;
            scpu64_maincpu_inc();
        }
    } else {
        if (maincpu_ba_low_flags) {
            maincpu_steal_cycles();
        }
    }
}

void scpu64_clock_write_stretch_simm(uint32_t addr)
{
    if (scpu64_fastmode) {
        if ((simm_cell ^ addr) & simm_row_mask) {
            maincpu_accu += maincpu_diff * 2;/* different row, two delay */
        } else {
            maincpu_accu += maincpu_diff;/* same row, one delay */
        }
        simm_cell = addr;
        if (maincpu_accu > SCPU_SOGLIA) {
            maincpu_accu -= SCPU_SOGLIA;
            scpu64_maincpu_inc();
        }
    }
}

void scpu64_clock_read_ioram(void) /* scpu64 v1 $d200-$d3ff one extra 20 Mhz cycle */
{
    if (scpu64_fastmode) {
        maincpu_accu += maincpu_diff; /* one delay */
    }
}




void __real_dma_maincpu_steal_cycles(CLOCK start_clk, CLOCK num, CLOCK sub);
void __wrap_dma_maincpu_steal_cycles(CLOCK start_clk, CLOCK num, CLOCK sub);
void __wrap_dma_maincpu_steal_cycles(CLOCK start_clk, CLOCK num, CLOCK sub)
{
    if (scpucart_running && scpu64_fastmode) {

        CLOCK fine = start_clk + sub + num;
        if (num != 0 && fine > vicii_bus_fino_a) {
            if (start_clk >= vicii_bus_fino_a) {
                vicii_bus_da = start_clk;
            }
            vicii_bus_fino_a = fine;
        }
        return;
    }
    __real_dma_maincpu_steal_cycles(start_clk, num, sub);
}






static const unsigned int scpucart_opinfo_num[0x103] = {
      0x000, 0x001, 0x002, 0x0ea, 0x00e, 0x005, 0x006, 0x0ea, 0x008, 0x009, 0x00a, 0x00e, 0x00e, 0x00d, 0x00e, 0x0ea,
      0x010, 0x011, 0x012, 0x0ea, 0x00e, 0x015, 0x016, 0x0ea, 0x018, 0x019, 0x01a, 0x0ea, 0x00e, 0x01d, 0x01e, 0x0ea,
      0x020, 0x021, 0x00e, 0x0ea, 0x024, 0x025, 0x026, 0x0ea, 0x028, 0x029, 0x02a, 0x02b, 0x02c, 0x02d, 0x02e, 0x0ea,
      0x030, 0x031, 0x032, 0x0ea, 0x034, 0x035, 0x036, 0x0ea, 0x038, 0x039, 0x03a, 0x0ea, 0x03c, 0x03d, 0x03e, 0x0ea,
      0x040, 0x041, 0x042, 0x0ea, 0x044, 0x045, 0x046, 0x0ea, 0x048, 0x049, 0x04a, 0x08d, 0x04c, 0x04d, 0x04e, 0x0ea,
      0x050, 0x051, 0x052, 0x0ea, 0x054, 0x055, 0x056, 0x0ea, 0x058, 0x059, 0x08d, 0x0ea, 0x05c, 0x05d, 0x05e, 0x0ea,
      0x060, 0x061, 0x00e, 0x0ea, 0x08d, 0x065, 0x066, 0x0ea, 0x068, 0x069, 0x06a, 0x06b, 0x06c, 0x06d, 0x06e, 0x0ea,
      0x070, 0x071, 0x072, 0x0ea, 0x08d, 0x075, 0x076, 0x0ea, 0x078, 0x079, 0x07a, 0x0ea, 0x07c, 0x07d, 0x07e, 0x0ea,
      0x080, 0x081, 0x082, 0x083, 0x084, 0x085, 0x086, 0x087, 0x088, 0x089, 0x08a, 0x08d, 0x08c, 0x08d, 0x08e, 0x08f,
      0x090, 0x091, 0x08d, 0x093, 0x094, 0x095, 0x096, 0x097, 0x098, 0x099, 0x09a, 0x0ea, 0x09c, 0x09d, 0x09e, 0x09f,
      0x0a0, 0x0a1, 0x0a2, 0x0a3, 0x0a4, 0x0a5, 0x0a6, 0x0a7, 0x0a8, 0x0a9, 0x0aa, 0x0ab, 0x0ac, 0x0ad, 0x0ae, 0x0af,
      0x0b0, 0x0b1, 0x0b2, 0x0b3, 0x0b4, 0x0b5, 0x0b6, 0x0b7, 0x0b8, 0x0b9, 0x0ba, 0x0bb, 0x0bc, 0x0bd, 0x0be, 0x0bf,
      0x0c0, 0x0c1, 0x0c2, 0x0ea, 0x0c4, 0x0c5, 0x0c6, 0x0ea, 0x0c8, 0x0c9, 0x0ca, 0x0cb, 0x0cc, 0x0cd, 0x0ce, 0x0ea,
      0x0d0, 0x0d1, 0x0d2, 0x0ea, 0x00e, 0x0d5, 0x0d6, 0x0ea, 0x0d8, 0x0d9, 0x08d, 0x0ea, 0x0dc, 0x0dd, 0x0de, 0x0ea,
      0x0e0, 0x0e1, 0x0e2, 0x0ea, 0x0e4, 0x0e5, 0x0e6, 0x0ea, 0x0e8, 0x0e9, 0x0ea, 0x0eb, 0x0ec, 0x0ed, 0x0ee, 0x0ea,
      0x0f0, 0x0f1, 0x0f2, 0x0ea, 0x00e, 0x0f5, 0x0f6, 0x0ea, 0x0f8, 0x0f9, 0x0fa, 0x0ea, 0x00e, 0x0fd, 0x0fe, 0x0ea,
    0x100, 0x101, 0x102
};


#define NEED_REG_PC

#define STORE(addr, value) \
    do { \
        uint32_t tmpx1 = (addr); \
        uint8_t tmpx2 = (value); \
        if (tmpx1 & ~0xffff) { \
            mem_store2(tmpx1, tmpx2); \
        } else { \
            (*_mem_write_tab_ptr[tmpx1 >> 8])((uint16_t)tmpx1, tmpx2); \
        } \
    } while (0)

#define LOAD(addr) \
    (((addr) & ~0xffff)?mem_read2(addr):(*_mem_read_tab_ptr[(addr) >> 8])((uint16_t)(addr)))

#define STORE_LONG(addr, value) store_long((uint32_t)(addr), (uint8_t)(value))

static inline void store_long(uint32_t addr, uint8_t value)
{
    if (addr & ~0xffff) {
        mem_store2(addr, value);
    } else {
        (*_mem_write_tab_ptr[addr >> 8])((uint16_t)addr, value);
    }
    scpu64_clock_inc(1);
}

#define LOAD_LONG(addr) load_long(addr)

static inline uint8_t load_long(uint32_t addr)
{
    uint8_t tmp;

    if ((addr) & ~0xffff) {
        tmp = mem_read2(addr);
    } else {
        tmp = (*_mem_read_tab_ptr[(addr) >> 8])((uint16_t)addr);
    }
    scpu64_clock_inc(0);
    return tmp;
}

int scpu64_snapshot_write_cpu_state(snapshot_module_t *m)
{
    return SMW_B(m, scpu64_fastmode) < 0
        || SMW_CLOCK(m, buffer_finish) < 0
        || SMW_CLOCK(m, buffer_finish_half) < 0
        || SMW_CLOCK(m, maincpu_accu) < 0
        || SMW_DW(m, maincpu_ba_low_flags) < 0
        || SMW_CLOCK(m, maincpu_ba_low_start) < 0;
}

/* XXX: Assumes `CLOCK' is the same size as a `DWORD'.  */
int scpu64_snapshot_read_cpu_state(snapshot_module_t *m)
{
    return SMR_B(m, &scpu64_fastmode) < 0
        || SMR_CLOCK(m, &buffer_finish) < 0
        || SMR_CLOCK(m, &buffer_finish_half) < 0
        || SMR_CLOCK(m, &maincpu_accu) < 0
        || SMR_DW_INT(m, &maincpu_ba_low_flags) < 0
        || SMR_CLOCK(m, &maincpu_ba_low_start) < 0;
}

#define EMULATION_MODE_CHANGED scpu64_emulation_mode = reg_emul

#define CLK_INC(clock) scpu64_clock_inc(0)

#define CPU_ADDITIONAL_RESET() (buffer_finish = maincpu_clk, buffer_finish_half = 0, maincpu_accu = 0, maincpu_diff = (CLOCK)machine_get_cycles_per_second(), \
                                vicii_bus_da = CLOCK_MAX, vicii_bus_fino_a = 0)

#define FETCH_PARAM(addr) ((((int)(addr)) < bank_limit) ? (check_ba(), scpu64_clock_inc(0), bank_base[addr]) : LOAD_PBR(addr))
#define FETCH_PARAM_DUMMY(addr) scpu64_clock_inc(0)
#define LOAD_LONG_DUMMY(addr) scpu64_clock_inc(0)

#define LOAD_INT_ADDR(addr)                        \
    if (scpu64_interrupt_reroute()) {              \
        reg_pc = LOAD_LONG(addr + 0xf80000);       \
        reg_pc |= LOAD_LONG(addr + 0xf80001) << 8; \
    } else {                                       \
        reg_pc = LOAD_LONG(addr);                  \
        reg_pc |= LOAD_LONG(addr + 1) << 8;        \
    }

/* ------------------------------------------------------------------------- */


/* Implement the hack to make opcode fetches faster.  */
#define JUMP(addr)                            \
    do {                                      \
        reg_pc = (unsigned int)(addr);        \
        if (reg_pbr != bank_bank || reg_pc >= (unsigned int)bank_limit || reg_pc < (unsigned int)bank_start) { \
            mem_mmu_translate((unsigned int)(addr) | (reg_pbr << 16), &bank_base, &bank_start, &bank_limit); \
            bank_bank = reg_pbr;              \
        }                                     \
    } while (0)

static void scpucart_generic_dma(void)
{
}
#define DMA_FUNC scpucart_generic_dma()



#define DMA_ON_RESET                          \
    do {                                      \
        if (!scpucart_active) {               \
            EXPORT_REGISTERS();               \
            scpucart_running = 0;             \
            return;                           \
        }                                     \
    } while (0)


extern log_t maincpu_log;
extern int maincpu_rmw_flag;
extern CLOCK maincpu_clk_limit;
extern unsigned int last_opcode_info;
extern unsigned int last_opcode_addr;
extern unsigned int reg_pc;


WDC65816_regs_t maincpu_regs;

int scpucart_running = 0;


static int reset_gia_fatto = 0;

static void cpu_reset(void)
{
    int preserve_monitor;

    if (reset_gia_fatto) {
        reset_gia_fatto = 0;
        CPU_ADDITIONAL_RESET();
        return;
    }

    preserve_monitor = maincpu_int_status->global_pending_int & IK_MONITOR;

    interrupt_cpu_status_reset(maincpu_int_status);

    if (preserve_monitor) {
        interrupt_monitor_trap_on(maincpu_int_status);
    }

    maincpu_clk = 6; /* # of clock cycles needed for RESET.  */

    CPU_ADDITIONAL_RESET();

    /* Do machine-specific initialization.  */
    machine_reset();
}

static bool bank_base_ready = false;
static uint8_t *bank_base = NULL;
static int bank_start = 0;
static int bank_limit = 0;
static uint8_t bank_bank = 0;

void maincpu_resync_limits(void)
{
    if (bank_base_ready) {
        mem_mmu_translate(reg_pc | (bank_bank << 16), &bank_base, &bank_start, &bank_limit);
    }
}

static void scpucart_mainloop(void)
{
 union regs {
     uint16_t reg_s;
     uint8_t reg_q[2];
 } regs65802;

#define reg_c regs65802.reg_s
#ifndef WORDS_BIGENDIAN
#define reg_a regs65802.reg_q[0]
#define reg_b regs65802.reg_q[1]
#else
#define reg_a regs65802.reg_q[1]
#define reg_b regs65802.reg_q[0]
#endif

    uint16_t reg_x = 0;
    uint16_t reg_y = 0;
    uint8_t reg_pbr = 0;
    uint8_t reg_dbr = 0;
    uint16_t reg_dpr = 0;
    uint8_t reg_p = 0;
    uint16_t reg_sp = 0x100;
    uint8_t flag_n = 0;
    uint8_t flag_z = 0;
    uint8_t reg_emul = 1;
    int interrupt65816 = IK_RESET;

    bank_base_ready = true;
    bank_base = NULL;
    bank_start = bank_limit = 0;
    bank_bank = 0;

    reg_c = 0;

    while (1) {

#define CLK maincpu_clk
#define LAST_OPCODE_INFO last_opcode_info
#define LAST_OPCODE_ADDR last_opcode_addr
#define TRACEFLG debug.maincpu_traceflg

#define CPU_INT_STATUS maincpu_int_status

#define ALARM_CONTEXT maincpu_alarm_context

#define CHECK_PENDING_ALARM() \
   (clk >= next_alarm_clk(maincpu_int_status))

#define CHECK_PENDING_INTERRUPT() \
   check_pending_interrupt(maincpu_int_status)

#define TRAP(addr) \
   maincpu_int_status->trap_func(addr);

#define ROM_TRAP_HANDLER() \
   traps_handler()

#define JAM()                                                         \
    do {                                                              \
        unsigned int tmp;                                             \
                                                                      \
        EXPORT_REGISTERS();                                           \
        tmp = machine_jam("   " CPU_STR ": JAM at $%02x%04X   ", reg_pbr, reg_pc); \
        switch (tmp) {                                                \
            case JAM_RESET_CPU:                                       \
                DO_INTERRUPT(IK_RESET);                               \
                break;                                                \
            case JAM_POWER_CYCLE:                                     \
                machine_powerup();                                    \
                DO_INTERRUPT(IK_RESET);                               \
                break;                                                \
            case JAM_MONITOR:                                         \
                monitor_startup(e_comp_space);                        \
                IMPORT_REGISTERS();                                   \
                break;                                                \
            default:                                                  \
                STP();                                                \
        }                                                             \
    } while (0)

#define STP_65816() JAM()
#define WAI_65816() WAI()
#define COP_65816(value) COP()

#define ORIGIN_MEMSPACE (e_comp_space)
#define CALLER e_comp_space

#define ROM_TRAP_ALLOWED() mem_rom_trap_allowed((uint16_t)reg_pc)

#define GLOBAL_REGS maincpu_regs

#undef OPINFO_SET
#define OPINFO_SET(opinfo, number, delays_interrupt, disables_irq, enables_irq) \
    ((opinfo) = (scpucart_opinfo_num[(number)]                                      \
                 | ((delays_interrupt) ? OPINFO_DELAYS_INTERRUPT_MSK : 0)         \
                 | ((disables_irq) ? OPINFO_DISABLES_IRQ_MSK : 0)                 \
                 | ((enables_irq) ? OPINFO_ENABLES_IRQ_MSK : 0)))

#include "../65816core.c"

        maincpu_int_status->num_dma_per_opcode = 0;

        if (maincpu_clk_limit && (maincpu_clk > maincpu_clk_limit)) {
            log_error(LOG_DEFAULT, "cycle limit reached.");
            archdep_vice_exit(EXIT_FAILURE);
        }

        autostart_advance();
    }
}



void scpucart_run_on_reset(void)
{
    if (!scpucart_active) {
        return;
    }
    reset_gia_fatto = 1;
    scpucart_running = 1;
    scpucart_ospite_a_cicli(1);
    scpucart_mainloop();
    scpucart_ospite_a_cicli(0);
    scpucart_running = 0;
}





void maincpu_set_pc(int pc) {
    WDC65816_REGS_SET_PC(&maincpu_regs, pc);
}

void maincpu_set_a(int a) {
    WDC65816_REGS_SET_A(&maincpu_regs, a);
}

void maincpu_set_x(int x) {
    WDC65816_REGS_SET_X(&maincpu_regs, x);
}

void maincpu_set_y(int y) {
    WDC65816_REGS_SET_Y(&maincpu_regs, y);
}

void maincpu_set_sign(int n) {
    WDC65816_REGS_SET_SIGN(&maincpu_regs, n);
}

void maincpu_set_zero(int z) {
    WDC65816_REGS_SET_ZERO(&maincpu_regs, z);
}

void maincpu_set_carry(int c) {
    WDC65816_REGS_SET_CARRY(&maincpu_regs, c);
}

void maincpu_set_interrupt(int i) {
    WDC65816_REGS_SET_INTERRUPT(&maincpu_regs, i);
}

unsigned int maincpu_get_pc(void) {
    return WDC65816_REGS_GET_PC(&maincpu_regs);
}

unsigned int maincpu_get_a(void) {
    return WDC65816_REGS_GET_A(&maincpu_regs);
}

unsigned int maincpu_get_x(void) {
    return WDC65816_REGS_GET_X(&maincpu_regs);
}

unsigned int maincpu_get_y(void) {
    return WDC65816_REGS_GET_Y(&maincpu_regs);
}

unsigned int maincpu_get_sp(void) {
    return WDC65816_REGS_GET_SP(&maincpu_regs);
}
