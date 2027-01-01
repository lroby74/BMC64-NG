/*
 * c64cpusc.c - Emulation of the C64 6510 processor for x64sc.
 *
 * Written by
 *  Hannu Nuotio <hannu.nuotio@tut.fi>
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

#include <stdio.h>

#include "cpmcart.h"
#include "monitor.h"
#include "vicii-cycle.h"
#include "viciitypes.h"
#include "autostart.h"

/* ------------------------------------------------------------------------- */

/* Global clock counter.  */
CLOCK maincpu_clk = 0L;
/* if != 0, exit when this many cycles have been executed */
CLOCK maincpu_clk_limit = 0L;

#define REWIND_FETCH_OPCODE(clock) /*clock-=2*/

/* Mask: BA low */
int maincpu_ba_low_flags = 0;







int c64u_turbo_div = 1;








int c64u_turbo_resto = 0;
int c64u_turbo_uno = 0;










int c64u_turbo_carica = 0;
int c64u_turbo_dopo = 0;






CLOCK c64u_ba_tardo_clk = ~(CLOCK)0;
int c64u_ba_tardo_k = 0;



int c64u_turbo_scelto = 1;
static int c64u_turbo_conto = 0;

void c64u_turbo_imposta(int mhz)
{
    c64u_turbo_scelto = (mhz >= 1 && mhz <= 77) ? mhz : 1;
    c64u_turbo_div = autostart_in_progress() ? 1 : c64u_turbo_scelto;
    c64u_turbo_resto = c64u_turbo_scelto > 1 ? c64u_turbo_div : 0;
    c64u_turbo_carica = c64u_turbo_dopo = c64u_turbo_resto;
    c64u_turbo_uno = 0;
    c64u_turbo_conto = 0;
}

static void c64u_turbo_controlla(void)
{
    const int vuole = autostart_in_progress() ? 1 : c64u_turbo_scelto;

    c64u_turbo_conto = 0;

    if (c64u_turbo_scelto > 1 && vuole != c64u_turbo_dopo && (vuole == 1 || c64u_turbo_dopo == 1)) {
        c64u_turbo_carica = c64u_turbo_dopo = vuole;
    }
}






#define C64U_TURBO_IRQ_CICLO()                                                    \
    do {                                                                          \
        if (maincpu_int_status->global_pending_int & (IK_IRQ | IK_NMI)) {         \
            if (maincpu_int_status->irq_clk <= maincpu_clk) {                     \
                maincpu_int_status->irq_delay_cycles++;                           \
            }                                                                     \
            if (maincpu_int_status->nmi_clk <= maincpu_clk) {                     \
                maincpu_int_status->nmi_delay_cycles++;                           \
            }                                                                     \
        }                                                                         \
    } while (0)



#define C64U_TURBO_IRQ_CICLI(quanti)                                              \
    do {                                                                          \
        if (maincpu_int_status->global_pending_int & (IK_IRQ | IK_NMI)) {         \
            if (maincpu_int_status->irq_clk <= maincpu_clk) {                     \
                maincpu_int_status->irq_delay_cycles += (quanti);                 \
            }                                                                     \
            if (maincpu_int_status->nmi_clk <= maincpu_clk) {                     \
                maincpu_int_status->nmi_delay_cycles += (quanti);                 \
            }                                                                     \
        }                                                                         \
    } while (0)

#define CLK_INC()                                                  \
    do {                                                           \
        if (c64u_turbo_resto) { \
            if (--c64u_turbo_resto) {                              \
                C64U_TURBO_IRQ_CICLO(); \
                break;                                             \
            }                                                      \
            c64u_turbo_uno = 0;                                    \
            if (++c64u_turbo_conto >= 20000) {                     \
                c64u_turbo_controlla();                            \
            }                                                      \
            c64u_turbo_resto = c64u_turbo_carica; \
            c64u_turbo_div = c64u_turbo_carica ? c64u_turbo_carica : 1; \
            c64u_turbo_carica = c64u_turbo_dopo;                   \
        }                                                          \
        interrupt_delay();                                         \
        maincpu_clk++;                                             \
        maincpu_ba_low_flags &= ~MAINCPU_BA_LOW_VICII;             \
        maincpu_ba_low_flags |= vicii_cycle();                     \
    } while (0)


/* Skip cycle implementation */

#define SKIP_CYCLE 0

/* Opcode info updated in FETCH_OPCODE.
   Needed for CLI/SEI detection in vicii_steal_cycles. */
#define OPCODE_UPDATE_IN_FETCH


/* opcode_t etc */

#if !defined WORDS_BIGENDIAN && defined ALLOW_UNALIGNED_ACCESS

#define opcode_t uint32_t

#define p0 (opcode & 0xff)
#define p1 ((opcode >> 8) & 0xff)
#define p2 (opcode >> 8)

#define SET_OPCODE(o) (opcode) = o;

#else /* WORDS_BIGENDIAN || !ALLOW_UNALIGNED_ACCESS */

#define opcode_t         \
    struct {             \
        uint8_t ins;        \
        union {          \
            uint8_t op8[2]; \
            uint16_t op16;   \
        } op;            \
    }

#define p0 (opcode.ins)
#define p2 (opcode.op.op16)

#ifdef WORDS_BIGENDIAN

#define p1 (opcode.op.op8[1])

#define SET_OPCODE(o)                          \
    do {                                       \
        opcode.ins = (o) & 0xff;               \
        opcode.op.op8[1] = ((o) >> 8) & 0xff;  \
        opcode.op.op8[0] = ((o) >> 16) & 0xff; \
    } while (0)

#else /* !WORDS_BIGENDIAN */

#define p1 (opcode.op.op8[0])

#define SET_OPCODE(o)                          \
    do {                                       \
        opcode.ins = (o) & 0xff;               \
        opcode.op.op8[0] = ((o) >> 8) & 0xff;  \
        opcode.op.op8[1] = ((o) >> 16) & 0xff; \
    } while (0)

#endif

#endif /* WORDS_BIGENDIAN || !ALLOW_UNALIGNED_ACCESS */

/* HACK: memmap updates for the reg_pc < bank_limit case */
#ifdef FEATURE_CPUMEMHISTORY
#define MEMMAP_UPDATE(addr) memmap_mem_update(addr, 0, 0) /* FIXME: is this a dummy access or not? */
#else
#define MEMMAP_UPDATE(addr)
#endif

/* FETCH_OPCODE implementation(s) */
#if USE_MMU_TRANSLATE
#if !defined WORDS_BIGENDIAN && defined ALLOW_UNALIGNED_ACCESS
#define FETCH_OPCODE(o)                                        \
    do {                                                       \
        if (((int)reg_pc) < bank_limit) {                      \
            check_ba();                                        \
            o = (*((uint32_t *)(bank_base + reg_pc)) & 0xffffff); \
            MEMMAP_UPDATE(reg_pc);                             \
            SET_LAST_OPCODE(p0);                               \
            CLK_INC();                                         \
            check_ba();                                        \
            CLK_INC();                                         \
            if (fetch_tab[o & 0xff]) {                         \
                check_ba();                                    \
                CLK_INC();                                     \
            }                                                  \
        } else {                                               \
            PC_WRAP();                                         \
            o = LOAD(reg_pc);                                  \
            SET_LAST_OPCODE(p0);                               \
            CLK_INC();                                         \
            o |= LOAD(reg_pc + 1) << 8;                        \
            CLK_INC();                                         \
            if (fetch_tab[o & 0xff]) {                         \
                o |= (LOAD(reg_pc + 2) << 16);                 \
                CLK_INC();                                     \
            }                                                  \
        }                                                      \
    } while (0)

#else /* WORDS_BIGENDIAN || !ALLOW_UNALIGNED_ACCESS */








#define FETCH_OPCODE(o)                                          \
    do {                                                         \
        if (((int)reg_pc) < bank_limit) {                        \
            check_ba();                                          \
            (o).ins = *(bank_base + reg_pc);                     \
            MEMMAP_UPDATE(reg_pc);                               \
            SET_LAST_OPCODE(p0);                                 \
            if (c64u_turbo_resto > 3                             \
                && maincpu_ba_low_flags == 0) {                  \
                (o).op.op16 = *(bank_base + reg_pc + 1);         \
                if (fetch_tab[(o).ins]) {                        \
                    (o).op.op16 |=                               \
                        (*(bank_base + reg_pc + 2) << 8);        \
                    c64u_turbo_resto -= 3;                       \
                    C64U_TURBO_IRQ_CICLI(3); \
                } else {                                         \
                    c64u_turbo_resto -= 2;                       \
                    C64U_TURBO_IRQ_CICLI(2);                     \
                }                                                \
            } else {                                             \
                CLK_INC();                                       \
                check_ba();                                      \
                (o).op.op16 = *(bank_base + reg_pc + 1);         \
                CLK_INC();                                       \
                if (fetch_tab[(o).ins]) {                        \
                    check_ba();                                  \
                    (o).op.op16 |=                               \
                        (*(bank_base + reg_pc + 2) << 8);        \
                    CLK_INC();                                   \
                }                                                \
            }                                                    \
        } else {                                                 \
            PC_WRAP();                                           \
            (o).ins = LOAD(reg_pc);                              \
            SET_LAST_OPCODE(p0);                                 \
            CLK_INC();                                           \
            (o).op.op16 = LOAD(reg_pc + 1);                      \
            CLK_INC();                                           \
            if (fetch_tab[(o).ins]) {                            \
                (o).op.op16 |= (LOAD(reg_pc + 2) << 8);          \
                CLK_INC();                                       \
            }                                                    \
        }                                                        \
    } while (0)

#endif /* WORDS_BIGENDIAN || !ALLOW_UNALIGNED_ACCESS */
#else
#if !defined WORDS_BIGENDIAN && defined ALLOW_UNALIGNED_ACCESS
#define FETCH_OPCODE(o)                                        \
    do {                                                       \
            o = LOAD_OPCODE(reg_pc);                           \
            SET_LAST_OPCODE(p0);                               \
            CLK_INC();                                         \
            o |= LOAD(reg_pc + 1) << 8;                        \
            CLK_INC();                                         \
            if (fetch_tab[o & 0xff]) {                         \
                o |= (LOAD(reg_pc + 2) << 16);                 \
                CLK_INC();                                     \
            }                                                  \
    } while (0)

#else /* WORDS_BIGENDIAN || !ALLOW_UNALIGNED_ACCESS */
#define FETCH_OPCODE(o)                                          \
    do {                                                         \
            (o).ins = LOAD_OPCODE(reg_pc);                       \
            SET_LAST_OPCODE(p0);                                 \
            CLK_INC();                                           \
            (o).op.op16 = LOAD(reg_pc + 1);                      \
            CLK_INC();                                           \
            if (fetch_tab[(o).ins]) {                            \
                (o).op.op16 |= (LOAD(reg_pc + 2) << 8);          \
                CLK_INC();                                       \
            }                                                    \
    } while (0)

#endif /* WORDS_BIGENDIAN || !ALLOW_UNALIGNED_ACCESS */

#endif



extern int cpmcart_z80_started;

static void check_and_run_alternate_cpu(void)
{
    if (cpmcart_z80_started) {
        cpmcart_check_and_run_z80();
    }
}

#define CHECK_AND_RUN_ALTERNATE_CPU check_and_run_alternate_cpu();





#include "scpucart.h"
#define DMA_ON_RESET scpucart_run_on_reset()


#define SCPUCART_REGISTRI
#define MAINCPU_RESYNC_LIMITS_EXTRA       \
    if (scpucart_running) {               \
        scpucart_maincpu_resync_limits(); \
        return;                           \
    }

#define HAVE_Z80_REGS





#undef DMA_ON_RESET
#define DMA_ON_RESET                                           \
    do {                                                       \
        if (scpucart_active) {                                 \
            scpucart_run_on_reset();                           \
            addr = LOAD(0xfffc);                               \
            addr |= (LOAD(0xfffd) << 8);                       \
            bank_start = bank_limit = 0; \
            LOCAL_SET_INTERRUPT(1);                            \
            CPU_IS_JAMMED = 0;                                 \
            JUMP(addr);                                        \
        }                                                      \
    } while (0)


#define C64U_CORSA

#include "../mainc64cpu.c"
