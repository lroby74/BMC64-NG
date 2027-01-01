/*
 * vicii-cycle.c - Cycle based VIC-II emulation.
 *
 * Written by
 *  Hannu Nuotio <hannu.nuotio@tut.fi>
 *  Daniel Kahlin <daniel@kahlin.net>
 *
 * Based on code by
 *  Ettore Perazzoli <ettore@comm2000.it>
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

#include <stdio.h>
#include <string.h>

#include "debug.h"
#include "lib.h"
#include "log.h"
#include "maincpu.h"
#include "types.h"
#include "vicii-chip-model.h"
#include "vicii-cycle.h"
#include "vicii-draw-cycle.h"
#include "vicii-irq.h"
#include "vicii-lightpen.h"
#include "vicii-resources.h"
#include "vicii.h"
#include "viciitypes.h"


#define VICII_TUTTO_INSIEME
#include "vicii-fetch.c"
#include "vicii-draw-cycle.c"

static inline void check_badline(void)
{
    /* Check badline condition (line range and "allow bad lines" handled outside */
    if ((vicii.raster_line & 7) == vicii.ysmooth) {
        vicii.bad_line = 1;
        vicii.idle_state = 0;
    } else {
        vicii.bad_line = 0;
    }
}

static inline void check_sprite_display(void)
{
    int i, b;
    int enable = vicii.regs[0x15];

    for (i = 0, b = 1; i < VICII_NUM_SPRITES; i++, b <<= 1) {
        unsigned int y = vicii.regs[i * 2 + 1];
        vicii.sprite[i].mc = vicii.sprite[i].mcbase;

        if (vicii.sprite_dma & b) {
            if ((enable & b) && (y == (vicii.raster_line & 0xff))) {
                vicii.sprite_display_bits |= b;
            }
        } else {
            vicii.sprite_display_bits &= ~b;
        }
    }
}

static inline void sprite_mcbase_update(void)
{
    int i;

    for (i = 0; i < VICII_NUM_SPRITES; i++) {
        if (vicii.sprite[i].exp_flop) {
            vicii.sprite[i].mcbase = vicii.sprite[i].mc;
            if (vicii.sprite[i].mcbase == 63) {
                vicii.sprite_dma &= ~(1 << i);
            }
        }
    }
}

static inline void check_exp(void)
{
    int i, b;
    int y_exp = vicii.regs[0x17];

    for (i = 0, b = 1; i < VICII_NUM_SPRITES; i++, b <<= 1) {
        if ((vicii.sprite_dma & b) && (y_exp & b)) {
            vicii.sprite[i].exp_flop ^= 1;
        }
    }
}

/* Enable DMA for sprite i.  */
static inline void turn_sprite_dma_on(unsigned int i, int y_exp)
{
    vicii.sprite_dma |= 1 << i;
    vicii.sprite[i].mcbase = 0;
    vicii.sprite[i].exp_flop = 1;
}

static inline void check_sprite_dma(void)
{
    int i, b;
    int enable = vicii.regs[0x15];
    int y_exp = vicii.regs[0x17];

    for (i = 0, b = 1; i < VICII_NUM_SPRITES; i++, b <<= 1) {
        unsigned int y = vicii.regs[i * 2 + 1];

        if ((enable & b) && (y == (vicii.raster_line & 0xff)) && !(vicii.sprite_dma & b)) {
            turn_sprite_dma_on(i, y_exp & b);
        }
    }
}

static inline uint8_t cycle_phi1_fetch(unsigned int cycle_flags)
{
    uint8_t data;
    int s;

    if (cycle_is_fetch_g(cycle_flags)) {
        if (!vicii.idle_state) {
            data = vicii_fetch_graphics();
        } else {
            data = vicii_fetch_idle_gfx();
        }
        return data;
    }

    if (cycle_is_sprite_ptr_dma0(cycle_flags)) {
        s = cycle_get_sprite_num(cycle_flags);
        data = vicii_fetch_sprite_pointer(s);
        return data;
    }
    if (cycle_is_sprite_dma1_dma2(cycle_flags)) {
        s = cycle_get_sprite_num(cycle_flags);
        data = vicii_fetch_sprite_dma_1(s);
        return data;
    }

    if (cycle_is_refresh(cycle_flags)) {
        data = vicii_fetch_refresh();
        return data;
    }

    data = vicii_fetch_idle();

    return data;
}

static inline void check_vborder_top(int line)
{
    int rsel = vicii.regs[0x11] & 0x08;

    if ((line == (rsel ? VICII_25ROW_START_LINE : VICII_24ROW_START_LINE)) && (vicii.regs[0x11] & 0x10)) {
        vicii.vborder = 0;
        vicii.set_vborder = 0;
    }
}

static inline void check_vborder_bottom(int line)
{
    int rsel = vicii.regs[0x11] & 0x08;

    if (line == (rsel ? VICII_25ROW_STOP_LINE : VICII_24ROW_STOP_LINE)) {
        vicii.set_vborder = 1;
    }
}

static inline void check_hborder(unsigned int cycle_flags)
{
    int csel = vicii.regs[0x16] & 0x08;

    /* Left border ends at cycles 17 (csel=1) or 18 (csel=0) on PAL. */
    if (cycle_is_check_border_l(cycle_flags, csel)) {
        check_vborder_bottom(vicii.raster_line);
        vicii.vborder = vicii.set_vborder;
        if (vicii.vborder == 0) {
            vicii.main_border = 0;
        }
    }
    /* Right border starts at cycles 56 (csel=0) or 57 (csel=1) on PAL. */
    if (cycle_is_check_border_r(cycle_flags, csel)) {
        vicii.main_border = 1;
    }
}



void (*vicii_gancio_inizio_quadro)(void) = NULL;

static inline void vicii_cycle_start_of_frame(void)
{
    vicii.start_of_frame = 0;
    vicii.raster_line = 0;
    vicii.refresh_counter = 0xff;
    vicii.allow_bad_lines = 0;
    vicii.vcbase = 0;
    vicii.vc = 0;
    vicii.light_pen.triggered = 0;

    /* Retrigger light pen if line is still held low */
    if (vicii.light_pen.state) {
        /* add offset depending on chip model (FIXME use proper variable) */
        vicii.light_pen.x_extra_bits = (vicii.color_latency ? 2 : 1);
        vicii_trigger_light_pen_internal(1);
    }


    if (vicii_gancio_inizio_quadro != NULL) {
        void (*gancio)(void) = vicii_gancio_inizio_quadro;
        vicii_gancio_inizio_quadro = NULL;
        gancio();
    }
}

#ifdef RASPI_COMPILE

extern void sound_coda_riga(void);
#endif

static inline void vicii_cycle_end_of_line(void)
{
#ifdef RASPI_COMPILE
    sound_coda_riga();
#endif
    vicii_raster_draw_handler();
    if (vicii.raster_line == vicii.screen_height - 1) {
        vicii.start_of_frame = 1;
    }
}

static inline void vicii_cycle_start_of_line(void)
{
    /* Check DEN bit on first cycle of the line following the first DMA line  */
    if ((vicii.raster_line == VICII_FIRST_DMA_LINE) && !vicii.allow_bad_lines && (vicii.regs[0x11] & 0x10)) {
        vicii.allow_bad_lines = 1;
    }

    /* Disallow bad lines after the last possible one has passed */
    if (vicii.raster_line == VICII_LAST_DMA_LINE) {
        vicii.allow_bad_lines = 0;
    }

    vicii.bad_line = 0;
}



/* on "powercycle" re-init masks and counters */
#define VSP_PROB_MAX 4
#define VSP_PROB_MIN 0
#define VSP_PROB_THRESH 3

static unsigned int vsp_ysmoothold = 0;
static unsigned int vsp_buglines[8];
static unsigned int vsp_bugchannels[8];
static unsigned int vsp_bugwarn = 0;
static unsigned int vsp_buginitialized = 0;

/* FIXME: reset on "powercycle */
void vicii_init_vsp_bug(void)
{
    static int enabled_last = -1;
    unsigned int val, i;

    if (enabled_last != vicii_resources.vsp_bug_enabled) {
        enabled_last = vicii_resources.vsp_bug_enabled;
        if (enabled_last) {
            log_warning(vicii.log, "VSP Bug: Emulation of memory corruption is enabled.");
        } else {
            log_message(vicii.log, "VSP Bug: Emulation of memory corruption is disabled.");
        }
    }

    vsp_ysmoothold = vicii.ysmooth;
    vsp_bugwarn = 100;  /* max 100 lines of warnings before we give up */

    for (i = 0; i < 8; i++) {
        vsp_buglines[i] =  VSP_PROB_MAX / 2;
        vsp_bugchannels[i] =  VSP_PROB_MAX / 2;
    }
    /* FIXME: we might want to make this a user setting */
    /* get a random mask for channels that we want to make immune */
    val = lib_unsigned_rand(0, 0xff);
    log_message(vicii.log,
            "VSP Bug: safe channels are: %s%s%s%s%s%s%s%s.",
            (val & 1) ? "0" : "",
            (val & 2) ? "1" : "",
            (val & 4) ? "2" : "",
            (val & 8) ? "3" : "",
            (val & 0x10) ? "4" : "",
            (val & 0x20) ? "5" : "",
            (val & 0x40) ? "6" : "",
            (val & 0x80) ? "7" : ""
               );
    for (i = 0; i < 8; i++) {
        if (val & 1) {
            vsp_bugchannels[i] = VSP_PROB_MIN;
        }
        val >>= 1;
    }
    /* get a random mask for lines that we want to make weaker */
    val = lib_unsigned_rand(0, 0xff);
    for (i = 0; i < 8; i++) {
        if (val & 1) {
            vsp_buglines[i] >>= 1;
        }
        val >>= 1;
    }

    vsp_buginitialized = 1;
}

/* see VSP Lab (http://csdb.dk/release/?id=120810) */
static inline void vicii_handle_vsp_bug(void)
{
    unsigned int page, row, channel = 0, line = 0;

    /* FIXME: we should instead init at "powercycle" */
    if (!vsp_buginitialized) {
        vicii_init_vsp_bug();
    }

    if (vsp_bugwarn || vicii_resources.vsp_bug_enabled) {
        channel = (vicii.ysmooth ^ vsp_ysmoothold) & 7;
        line = vicii.raster_line & 7;
    }

    /* if emulation is disabled, warn only */
    if (vsp_bugwarn) {
        log_message(vicii.log,
                "VSP Bug: Line: %u/%2u  Cycle: %2u  Channel: %u %s",
                line, vicii.raster_line, vicii.raster_cycle, channel,
                ((vsp_buglines[line] + vsp_bugchannels[channel] + 1) > VSP_PROB_THRESH) ? "*" :""
                   );
        vsp_bugwarn--;
        if (vsp_bugwarn == 0) {
            log_message(vicii.log, "VSP Bug: further warnings supressed");
        }
    }

    /* simulate the "VSP bug" problem */
    if(vicii_resources.vsp_bug_enabled) {
        if((vsp_buglines[line] + vsp_bugchannels[channel] + lib_unsigned_rand(0, 1)) > VSP_PROB_THRESH) {
            for(page = 0x00; page <= 0xff; page++) {
                /* keep 98,5% of all pages untouched. this is hand tweaked to result in
                 * somewhat convincing long term plots in vsp-lab */
                if (lib_unsigned_rand(0, 1000) > 985) {
                    int seen0 = 0, seen1 = 0, fragile, result;
                    int firstrow = 7;
                    /* in each page, all addresses ending with 7 or F are affected */
                    for(row = firstrow; row <= 0xff; row += 0x08) {
                        seen0 |= vicii.ram_base_phi1[((page << 8) | row) & 0xffff] ^ 255;
                        seen1 |= vicii.ram_base_phi1[((page << 8) | row) & 0xffff];
                    }
                    fragile = (seen0 & seen1);
                    result = fragile & lib_unsigned_rand(0, 0xff);

                    for(row = firstrow; row <= 0xff; row += 0x08) {
                        vicii.ram_base_phi1[((page << 8) | row) & 0xffff] &= ~fragile;
                        vicii.ram_base_phi1[((page << 8) | row) & 0xffff] |= result;
#if 0
                        if (vsp_bugwarn) {
                            log_message(vicii.log,
                                "VSP Bug: Corrupting %04x, fragile %02x, new bits %02x",
                                (unsigned int)(page << 8) | row,
                                (unsigned int)fragile, (unsigned int)result);
                        }
#endif
                    }
                }
            }
        }
    }
}






int vicii_c64u_senza_blocchi = 0;
int vicii_c64u_perde = 0;
extern int c64u_turbo_div __attribute__((weak));
extern int c64u_turbo_resto __attribute__((weak));
extern int c64u_turbo_uno __attribute__((weak));
extern int c64u_turbo_carica __attribute__((weak));
extern int c64u_turbo_dopo __attribute__((weak));
extern CLOCK c64u_ba_tardo_clk __attribute__((weak));
extern int c64u_ba_tardo_k __attribute__((weak));










#define VIC_RARO(x) __builtin_expect(!!(x), 0)
#define COSE_DI_UN_CICLO (CHECK_SPR_M | CHECK_SPR_EXP_M | UPDATE_VC_M | UPDATE_RC_M)
static uint64_t registri_visti;

static inline __attribute__((always_inline)) uint64_t registri_adesso(void)
{
    uint64_t r;

    __builtin_memcpy(&r, vicii.regs + 0x10, 8);
    return r;
}


void vicii_cycle_da_capo(void)
{
    registri_visti = ~registri_adesso();
    disegno_da_capo();
}

static __attribute__((noinline)) void verticale(void)
{
    int vsp_may_crash;

    /*
     * Trigger a raster IRQ if the raster comparison goes from
     * non-match to match.
     */
    if (vicii.raster_line == vicii.raster_irq_line) {
        if (!vicii.raster_irq_triggered) {
            vicii_irq_raster_trigger();
            vicii.raster_irq_triggered = 1;
        }
    } else {
        vicii.raster_irq_triggered = 0;
    }

    /* Check vertical border flag */
    check_vborder_top(vicii.raster_line);
    /* Check vertical border flag */
    check_vborder_bottom(vicii.raster_line);
    if (vicii.raster_cycle == VICII_PAL_CYCLE(1)) {
        vicii.vborder = vicii.set_vborder;
    }

    vsp_may_crash = !vicii.bad_line && vicii.idle_state; /* flag for "VSP bug" simulation */

    /* Check DEN bit on first DMA line */
    if ((vicii.raster_line == VICII_FIRST_DMA_LINE) && !vicii.allow_bad_lines) {
        vicii.allow_bad_lines = (vicii.regs[0x11] & 0x10) ? 1 : 0;
    }

    /* Check badline condition, trigger fetches */
    if (vicii.allow_bad_lines) {
        check_badline();
    }

    /* VSP-bug condition */
    if (vicii.bad_line && vsp_may_crash &&
        (vicii.raster_cycle >= VICII_PAL_CYCLE(16)) &&
        (vicii.raster_cycle < VICII_PAL_CYCLE(55))) {
            vicii_handle_vsp_bug();
    }
    vsp_ysmoothold = vicii.ysmooth;
}


static __attribute__((noinline)) int momenti_rari(unsigned int flags, unsigned int ciclo, uint64_t registri)
{
    int spr0_primo = 0, guarda = registri != registri_visti;

    /* Handle end of line/start of new line */
    if (ciclo <= VICII_PAL_CYCLE(2)) {
        if (ciclo == VICII_PAL_CYCLE(1)) {
            vicii_cycle_end_of_line();
            vicii_cycle_start_of_line();
            vicii.dbuf_offset = 0;
        }

        if (vicii.start_of_frame) {
            if (ciclo == VICII_PAL_CYCLE(2)) {
                vicii_cycle_start_of_frame();
            }
        } else {
            if (ciclo == VICII_PAL_CYCLE(1)) {
                vicii.raster_line++;
            }
        }
        guarda = 1;
    }

    if (guarda) {
        verticale();
        registri_visti = registri;
        /* delay video mode for fetches by one cycle */
        vicii.reg11_delay = vicii.regs[0x11];
    }

    if (flags & COSE_DI_UN_CICLO) {
        /* Update sprite mcbase (Cycle 16 on PAL) */
        if (cycle_is_update_mcbase(flags)) {
            sprite_mcbase_update();
        }

        /* Check sprite DMA (Cycles 55 & 56 on PAL) */
        if (cycle_is_check_spr_dma(flags)) {


            spr0_primo = ciclo == VICII_PAL_CYCLE(55) && (vicii.regs[0x15] & 1)
                         && (vicii.regs[1] == (vicii.raster_line & 0xff)) && !(vicii.sprite_dma & 1);
            check_sprite_dma();
        }

        /* Check sprite expansion flags (Cycle 56 on PAL) */
        if (cycle_is_check_spr_exp(flags)) {
            check_exp();
        }

        /* Check sprite display (Cycle 58 on PAL) */
        if (cycle_is_check_spr_disp(flags)) {
            check_sprite_display();
        }

        if (vicii.sprite_dma | vicii.sprite_display_bits) {
            bordo_fermo = 0;
        }

        /* Update VC (Cycle 14 on PAL) */
        if (cycle_is_update_vc(flags)) {
            vicii.vc = vicii.vcbase;
            vicii.vmli = 0;
            if (vicii.bad_line) {
                vicii.rc = 0;
            }
        }

        /* Update RC (Cycle 58 on PAL) */
        if (cycle_is_update_rc(flags)) {
            /* `rc' makes the chip go to idle state when it reaches the
               maximum value.  */
            if (vicii.rc == 7) {
                vicii.idle_state = 1;
                vicii.vcbase = vicii.vc;
            }
            if (!vicii.idle_state || vicii.bad_line) {
                vicii.rc = (vicii.rc + 1) & 0x7;
                vicii.idle_state = 0;
            }
        }
    }
    return spr0_primo;
}


static __attribute__((noinline)) int bus_occupato(unsigned int flags, int spr0_primo)
{
    int ba_low = 0;

    /* Check BA for matrix fetch */
    if (vicii.bad_line && cycle_is_fetch_ba(flags)) {
        ba_low = 1;
    }

    /* Check BA for Sprite Phi2 fetch */
    if (vicii.sprite_dma & cycle_get_sprite_ba_mask(flags)) {
        ba_low = 1;
    }





    if (spr0_primo && ba_low && &c64u_ba_tardo_clk != NULL && &c64u_ba_tardo_k != NULL && &c64u_turbo_div != NULL
        && c64u_turbo_div >= 4) {
        static uint64_t dette = 0;
        c64u_ba_tardo_clk = maincpu_clk;
        c64u_ba_tardo_k = (c64u_turbo_div == 47 || c64u_turbo_div == 63 || c64u_turbo_div == 76 ? c64u_turbo_div + 1 : c64u_turbo_div) / 4;
        if (!(dette & ((uint64_t)1 << (c64u_turbo_div & 63)))) {
            dette |= (uint64_t)1 << (c64u_turbo_div & 63);
            printf("[505] il BA tardo dello sprite 0: %d cicli per PHI2, %d fasi avanti\n", c64u_turbo_div, c64u_ba_tardo_k);
        }
    }

    /* if ba_low transitioning from non-active to active, always count
       3 cycles before allowing any Phi2 accesses. */
    if (ba_low) {
        /* count down prefetch cycles */
        if (vicii.prefetch_cycles) {
            vicii.prefetch_cycles--;
        }
    } else {
        /* this needs to be +1 because it gets decremented already in the
           first ba cycle */
        vicii.prefetch_cycles = 3 + 1;
    }

    /* Matrix fetch */
    if (vicii.bad_line && cycle_may_fetch_c(flags)) {
#ifdef DEBUG
        if (debug.maincpu_traceflg) {
            log_debug(LOG_DEFAULT, "DMA at cycle %u   %"PRIu64"", vicii.raster_cycle, maincpu_clk);
        }
#endif
        vicii_fetch_matrix();
    }
    return ba_low;
}


_Static_assert(offsetof(vicii_t, clear_collisions) == offsetof(vicii_t, sprite_sprite_collisions) + 2
               && offsetof(vicii_t, idle_state) == offsetof(vicii_t, sprite_sprite_collisions) + 4, "le collisioni");
static inline __attribute__((always_inline)) uint32_t collisioni(void)
{
    uint32_t c;

    __builtin_memcpy(&c, (const uint8_t *)&vicii + offsetof(vicii_t, sprite_sprite_collisions), 4);
    return c;
}

static __attribute__((noinline)) void collisioni_e_letture(int sprite_prima, int sfondo_prima)
{
    /* clear any collision registers as initiated by $d01e or $d01f reads */
    switch (vicii.clear_collisions) {
        case 0x1e:
            vicii.sprite_sprite_collisions = 0;
            vicii.clear_collisions = 0;
            break;
        case 0x1f:
            vicii.sprite_background_collisions = 0;
            vicii.clear_collisions = 0;
            break;
        case 0x3f:
            vicii.sprite_sprite_collisions = 0;
            vicii.sprite_background_collisions = 0;
            vicii.clear_collisions = 0;
            break;
        default:
            break;
    }

    /* Trigger collision IRQs */
    if (sprite_prima == 0 && vicii.sprite_sprite_collisions) {
        vicii_irq_sscoll_set();
    }
    if (sfondo_prima == 0 && vicii.sprite_background_collisions) {
        vicii_irq_sbcoll_set();
    }
}

int vicii_cycle(void)
{
    const unsigned int flags_prima = vicii.cycle_flags;
    unsigned int flags, ciclo;
    const uint64_t registri = registri_adesso();
    uint32_t prima;
    int ba_low = 0, spr0_primo = 0;

    /*VICII_DEBUG_CYCLE(("cycle: line %i, clk %i", vicii.raster_line, vicii.raster_cycle));*/


    if ((flags_prima & PHI1_TYPE_M) > PHI1_FETCH_G) {
        vicii_fetch_sprites(flags_prima);
    }

    /*
     *
     * End of Phi2
     *
     ******/

    /* Next cycle */
    ciclo = vicii.raster_cycle + 1;
    if (ciclo == (unsigned int)vicii.cycles_per_line) {
        ciclo = 0;
    }
    vicii.raster_cycle = ciclo;
    flags = vicii.cycle_table[ciclo];
    vicii.cycle_flags = flags;

    /******
     *
     * Start of Phi1
     *
     */

    /* Phi1 fetch */
    vicii.last_read_phi1 = cycle_phi1_fetch(flags);

    /* Check horizontal border flag */
    if (VIC_RARO(flags & (CHECK_BRD_L | CHECK_BRD_R))) {
        check_hborder(flags);
    }

    /* Draw one cycle of pixels */
    prima = collisioni();
    if (bordo_fermo && registri == registri_visti && ((vicii.last_color_reg ^ 0xff) | vicii_c64u_quanti) == 0
        && (!(flags_prima & VISIBLE_M) || vicii.vborder)) {
        const int offs = vicii.dbuf_offset;

        if (offs <= VICII_DRAW_BUFFER_SIZE - 8) {
            __builtin_memcpy(vicii.dbuf + offs, &bordo_otto, 8);
            vicii.dbuf_offset = offs + 8;
        }
    } else {
        bordo_fermo = 0;
        disegna_tutto(flags_prima);
    }
    if (VIC_RARO(collisioni() & 0xffffff)) {
        collisioni_e_letture(prima & 0xff, (prima >> 8) & 0xff);
    }

    /*
     *
     * End of Phi1
     *
     ******/

    /******
     *
     * Start of Phi2
     *
     */

    if (VIC_RARO((flags & COSE_DI_UN_CICLO) || ciclo <= VICII_PAL_CYCLE(2) || registri != registri_visti)) {
        spr0_primo = momenti_rari(flags, ciclo, registri);
    }

    /******
     *
     * BA logic
     *
     */

    if (VIC_RARO(vicii.bad_line | (int)(vicii.sprite_dma & flags & SPRITE_BA_MASK_M))) {
        ba_low = bus_occupato(flags, spr0_primo);
    } else {
        vicii.prefetch_cycles = 3 + 1;
    }

    /* clear internal bus (may get set by a VIC-II read or write) */
    vicii.last_bus_phi2 = 0xff;

    /* trigger light pen if scheduled */
    if (VIC_RARO(vicii.light_pen.trigger_cycle == maincpu_clk)) {
        vicii_trigger_light_pen_internal(0);
    }


    if (vicii_c64u_senza_blocchi) {
        if (vicii_c64u_perde
            && ((vicii.bad_line && cycle_may_fetch_c(vicii.cycle_flags))
                || ((cycle_is_sprite_ptr_dma0(vicii.cycle_flags) || cycle_is_sprite_dma1_dma2(vicii.cycle_flags))
                    && (vicii.sprite_dma & (1 << cycle_get_sprite_num(vicii.cycle_flags)))))) {
            if (c64u_turbo_div > 1) {
                c64u_turbo_resto = c64u_turbo_div - 1;
            } else {
                c64u_turbo_uno = 1;
            }





            if ((cycle_is_sprite_ptr_dma0(vicii.cycle_flags) || cycle_is_sprite_dma1_dma2(vicii.cycle_flags))
                && c64u_turbo_div > 2) {
                c64u_turbo_resto--;
            }
        }
        return 0;
    }
    return ba_low;
}

/* The REU can use an additional cycle at the point where the dma of sprite 0 is turned on */
/* this is because of late setting of BA due to internal delays */
/* The CPU can't use this cycle as it checks the state later */
int vicii_cycle_reu(void)
{
    int check = vicii.raster_cycle == VICII_PAL_CYCLE(54) && (vicii.regs[0x15] & 1) && (vicii.regs[1] == (vicii.raster_line & 0xff)) && !(vicii.sprite_dma & 1);
    int senza = vicii_c64u_senza_blocchi;
    int ba;

    vicii_c64u_senza_blocchi = 0;
    ba = vicii_cycle();
    vicii_c64u_senza_blocchi = senza;
    return ba && !check;
}

/* Steal cycles from CPU  */
void vicii_steal_cycles(void)
{
    int ba_low;
    int senza = vicii_c64u_senza_blocchi;

    vicii_c64u_senza_blocchi = 0;
    do {
        maincpu_clk++;
        ba_low = vicii_cycle();
    } while (ba_low);
    vicii_c64u_senza_blocchi = senza;




    if (&c64u_turbo_resto != NULL && &c64u_turbo_div != NULL && &c64u_turbo_carica != NULL && &c64u_turbo_dopo != NULL && c64u_turbo_resto > 0 && c64u_turbo_div > 1) {
        c64u_turbo_resto = c64u_turbo_carica;
        c64u_turbo_div = c64u_turbo_carica > 0 ? c64u_turbo_carica : 1;
        c64u_turbo_carica = c64u_turbo_dopo;
    }
}
