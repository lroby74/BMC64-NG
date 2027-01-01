/*
 * z80.c
 *
 * Written by
 *  Andreas Boose <viceteam@t-online.de>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
 *  02111-1307  USA.
 *
 */

#include "vice.h"

#include <stdlib.h>

#include "6510core.h"
#include "alarm.h"
#include "daa.h"
#include "debug.h"
#include "interrupt.h"
#include "log.h"
#include "maincpu.h"
#include "monitor.h"
#include "snapshot.h"
#include "types.h"
#include "z80.h"
#include "z80mem.h"
#include "z80regs.h"

/*#define DEBUG_Z80*/

#define CLK maincpu_clk

/* FIXME: Is this correct at all? */
#define ORIGIN_MEMSPACE (e_comp_space)

static int dma_request = 0;

#if USE_MMU_TRANSLATE
static uint8_t *z80_bank_base;
static int z80_bank_limit;
#endif

static void z80core_reset(void);

void z80_trigger_dma(void)
{
    dma_request = 1;
}

void z80_reset(void)
{
    z80core_reset();
}

#if USE_MMU_TRANSLATE
inline static uint8_t *z80mem_read_base(int addr)
{
    uint8_t *p = _z80mem_read_base_tab_ptr[addr >> 8];

    if (p == 0) {
        return p;
    }

    return p - (addr & 0xff00);
}

inline static int z80mem_read_limit(int addr)
{
    return z80mem_read_limit_tab_ptr[addr >> 8];
}
#endif

#if USE_MMU_TRANSLATE
#define JUMP(addr)                                      \
    do {                                                \
        z80_reg_pc = (addr);                            \
        z80_bank_base = z80mem_read_base(z80_reg_pc);   \
        z80_bank_limit = z80mem_read_limit(z80_reg_pc); \
        reg_wz = addr;                                  \
    } while (0)
#else
#define JUMP(addr)                                      \
    do {                                                \
        z80_reg_pc = (addr);                            \
        reg_wz = addr;                                  \
    } while (0)
#endif

#define LOAD(addr) ((uint32_t)(*_z80mem_read_tab_ptr[(addr) >> 8])((uint16_t)(addr)))

#define STORE(addr, value) (*_z80mem_write_tab_ptr[(addr) >> 8])((uint16_t)(addr), (uint8_t)(value))

/* undefine IN and OUT first for platforms that have them already defined as something else */
#undef IN
#define IN(addr) (io_read_tab[(addr) >> 8])((uint16_t)(addr))

#undef OUT
#define OUT(addr, value) (io_write_tab[(addr) >> 8])((uint16_t)(addr), (uint8_t)(value))

#ifdef Z80_4MHZ
static int z80_half_cycle = 0;

inline static CLOCK z80cpu_clock_add(CLOCK clock, int amount)
{
/*
    CLOCK tmp_clock = clock;
    int left = amount;

    while (left > 0) {
        if (left >= (2 - z80_half_cycle)) {
            left -= (2 - z80_half_cycle);
            z80_half_cycle = 0;
            tmp_clock++;
        } else {
            z80_half_cycle += left;
        }
    }
*/
    CLOCK tmp_clock = z80_half_cycle + amount;
    z80_half_cycle = tmp_clock & 1;
    tmp_clock = clock + (tmp_clock >> 1);

    return tmp_clock;
}

/* There doesn't seem to be any clock stretching in Z80 mode as each memory
   or IO transaction operates at 1MHz. */
void z80_clock_stretch(void)
{
/*
    CLK++;
*/
}
#endif

/* ------------------------------------------------------------------------- */

#define Z80_SET_DMA_REQUEST(x) dma_request = x;
#define Z80_LOOP_COND !dma_request

#include "z80core.c"

#if USE_MMU_TRANSLATE
void z80_resync_limits(void)
{
    z80_bank_base = z80mem_read_base(z80_reg_pc);
    z80_bank_limit = z80mem_read_limit(z80_reg_pc);
}
#endif

/* ------------------------------------------------------------------------- */



#define Z80_SNAP_NAME "Z80"
#define Z80_SNAP_MAJOR 1
#define Z80_SNAP_MINOR 0

int z80_snapshot_write_module(snapshot_t *s)
{
    snapshot_module_t *m = snapshot_module_create(s, Z80_SNAP_NAME, Z80_SNAP_MAJOR, Z80_SNAP_MINOR);

    if (m == NULL) {
        return -1;
    }
    if (0
        || SMW_W(m, z80_regs.reg_af) < 0
        || SMW_W(m, z80_regs.reg_bc) < 0
        || SMW_W(m, z80_regs.reg_de) < 0
        || SMW_W(m, z80_regs.reg_hl) < 0
        || SMW_W(m, z80_regs.reg_ix) < 0
        || SMW_W(m, z80_regs.reg_iy) < 0
        || SMW_W(m, z80_regs.reg_sp) < 0
        || SMW_W(m, z80_regs.reg_pc) < 0
        || SMW_B(m, z80_regs.reg_i) < 0
        || SMW_B(m, z80_regs.reg_r) < 0
        || SMW_W(m, z80_regs.reg_af2) < 0
        || SMW_W(m, z80_regs.reg_bc2) < 0
        || SMW_W(m, z80_regs.reg_de2) < 0
        || SMW_W(m, z80_regs.reg_hl2) < 0
        || SMW_B(m, iff1) < 0
        || SMW_B(m, iff2) < 0
        || SMW_B(m, im_mode) < 0
        || SMW_B(m, halt) < 0
        || SMW_B(m, ei_wait) < 0
        || SMW_B(m, (uint8_t)inst_mode) < 0
        || SMW_W(m, reg_wz) < 0
        || SMW_B(m, (uint8_t)z80_half_cycle) < 0
        || SMW_DW(m, (uint32_t)z80_last_opcode_info) < 0
        || SMW_DW(m, (uint32_t)z80_last_opcode_addr) < 0) {
        snapshot_module_close(m);
        return -1;
    }
    return snapshot_module_close(m);
}

int z80_snapshot_read_module(snapshot_t *s)
{
    uint8_t major, minor, half = 0, mode = 0;
    snapshot_module_t *m = snapshot_module_open(s, Z80_SNAP_NAME, &major, &minor);

    if (m == NULL) {
        return 0;
    }
    if (snapshot_version_is_bigger(major, minor, Z80_SNAP_MAJOR, Z80_SNAP_MINOR)) {
        snapshot_set_error(SNAPSHOT_MODULE_HIGHER_VERSION);
        snapshot_module_close(m);
        return -1;
    }
    if (0
        || SMR_W(m, &z80_regs.reg_af) < 0
        || SMR_W(m, &z80_regs.reg_bc) < 0
        || SMR_W(m, &z80_regs.reg_de) < 0
        || SMR_W(m, &z80_regs.reg_hl) < 0
        || SMR_W(m, &z80_regs.reg_ix) < 0
        || SMR_W(m, &z80_regs.reg_iy) < 0
        || SMR_W(m, &z80_regs.reg_sp) < 0
        || SMR_W(m, &z80_regs.reg_pc) < 0
        || SMR_B(m, &z80_regs.reg_i) < 0
        || SMR_B(m, &z80_regs.reg_r) < 0
        || SMR_W(m, &z80_regs.reg_af2) < 0
        || SMR_W(m, &z80_regs.reg_bc2) < 0
        || SMR_W(m, &z80_regs.reg_de2) < 0
        || SMR_W(m, &z80_regs.reg_hl2) < 0
        || SMR_B(m, &iff1) < 0
        || SMR_B(m, &iff2) < 0
        || SMR_B(m, &im_mode) < 0
        || SMR_B(m, &halt) < 0
        || SMR_B(m, &ei_wait) < 0
        || SMR_B(m, &mode) < 0
        || SMR_W(m, &reg_wz) < 0
        || SMR_B(m, &half) < 0
        || SMR_DW_UINT(m, &z80_last_opcode_info) < 0
        || SMR_DW_UINT(m, &z80_last_opcode_addr) < 0) {
        snapshot_module_close(m);
        return -1;
    }
    inst_mode = mode == INST_IX ? INST_IX : mode == INST_IY ? INST_IY : INST_NONE;
    z80_half_cycle = half & 1;
    z80_reg_pc = z80_regs.reg_pc;
    z80_resync_limits();
    return snapshot_module_close(m);
}

void z80_mainloop(interrupt_cpu_status_t *cpu_int_status, alarm_context_t *cpu_alarm_context)
{
    /* Ensure Z80 starts on a full 1MHz cycle */
    if (z80_half_cycle) {
        CLK++;
        z80_half_cycle = 0;
    }
    z80_maincpu_loop(cpu_int_status, cpu_alarm_context);
    /* Ensure Z80 ends on a full 1MHz cycle */
    if (z80_half_cycle) {
        CLK++;
        z80_half_cycle = 0;
    }
}
