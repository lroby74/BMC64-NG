/*
 * ted-snapshot.c - Snapshot functionality for the TED emulation.
 *
 * Written by
 *  Andreas Boose <viceteam@t-online.de>
 *  Ettore Perazzoli <ettore@comm2000.it>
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

#include "alarm.h"
#include "interrupt.h"
#include "log.h"
#include "mem.h"
#include "snapshot.h"
#include "raster-snapshot.h"
#include "raster-sprite-status.h"
#include "raster-sprite.h"
#include "ted-irq.h"
#include "ted-snapshot.h"
#include "ted-sound.h"
#include "ted-timer.h"
#include "ted.h"
#include "tedtypes.h"
#include "types.h"

/* #define DEBUGTED */

#ifdef DEBUGTED
#define DBG(x) log_printf x
#else
#define DBG(x)
#endif

/* Make sure all the TED alarms are removed.  This just makes it easier to
   write functions for loading snapshot modules in other video chips without
   caring that the TED alarms are dispatched when they really shouldn't
   be.  */

void ted_snapshot_prepare(void)
{
    ted.fetch_clk = CLOCK_MAX;
    alarm_unset(ted.raster_fetch_alarm);
    ted.draw_clk = CLOCK_MAX;
    alarm_unset(ted.raster_draw_alarm);
    ted.raster_irq_clk = CLOCK_MAX;
    alarm_unset(ted.raster_irq_alarm);
}

/*

    FIXME: this snapshot module is severely broken:
    - video stuff is incomplete/buggy
    - sound stuff is completely missing
    - timer are completely missing

    NOTE: if you run into problems when testing, try running with a clean config and sound disabled

    FIXME: the following also doesn't match the code

    TED snapshot module format:

    Type    | Name                       |  Description
    ---------------------------------------------------
    DWORD   | last_emulate_line_clk      |
    BYTE    | AllowBadLines              |  flag: if true, bad lines can happen
    BYTE    | BadLine                    |  flag: this is a bad line
    BYTE    | Blank                      |  flag: draw lines in border color
    40*BYTE | ColorBuf                   |  character memory buffer (loaded at bad line)
    BYTE    | IdleState                  |  flag: idle state enabled
    40*BYTE | MatrixBuf                  |  video matrix buffer (loaded at bad line)
    DWORD   | RamBase                    |  pointer to the start of RAM seen by the TED
    BYTE    | RasterCycle                |  current ted.raster cycle
    WORD    | RasterLine                 |  current ted.raster line
    64*BYTE | Registers                  |  TED registers
    DWORD   | ted_raster_counter         |
    WORD    | Vc                         |  internal TED counter
    BYTE    | mem_counter_inc            |  (VcInc) value to add to Vc at the end of this line
    WORD    | VcBase                     |  internal TED memory pointer
    BYTE    | VideoInt                   |  status of TED IRQ (ted.irq_status)
            |
    [Alarm section]
    DWORD   | FetchEventTick             |  ticks for the next "fetch" (DMA) event
*/

static char snap_module_name[] = "TED";
#define SNAP_MAJOR 1
#define SNAP_MINOR 5

int ted_snapshot_write_module(snapshot_t *s)
{
    int i;
    snapshot_module_t *m;

    /* FIXME: Dispatch all events?  */

    m = snapshot_module_create (s, snap_module_name, SNAP_MAJOR, SNAP_MINOR);
    if (m == NULL) {
        return -1;
    }

    DBG(("TED write snapshot at clock: %d cycle: %d tedline: %d rasterline: %d", maincpu_clk, TED_RASTER_CYCLE(maincpu_clk), TED_RASTER_Y(maincpu_clk), ted.raster.current_line));

    if (0
        || SMW_CLOCK(m, ted.last_emulate_line_clk) < 0
        /* AllowBadLines */
        || SMW_B(m, (uint8_t)ted.allow_bad_lines) < 0
        /* BadLine */
        || SMW_B(m, (uint8_t)ted.bad_line) < 0
        /* Blank */
        || SMW_B(m, (uint8_t)ted.raster.blank_enabled) < 0
        /* ColorBuf */
        || SMW_BA(m, ted.cbuf, 40) < 0
        /* IdleState */
        || SMW_B(m, (uint8_t)ted.idle_state) < 0
        /* MatrixBuf */
        || SMW_BA(m, ted.vbuf, 40) < 0
        /* RasterCycle */
        || SMW_B(m, (uint8_t)TED_RASTER_CYCLE(maincpu_clk)) < 0
        /* RasterLine */
        || SMW_W(m, (uint16_t)(TED_RASTER_Y(maincpu_clk))) < 0
        ) {
        goto fail;
    }

    for (i = 0; i < 0x40; i++) {
        /* Registers */
        if (SMW_B(m, ted.regs[i]) < 0) {
            goto fail;
        }
    }

    if (0
        || SMW_DW(m, ted.tv_current_line) < 0
        || SMW_DW(m, ted.screen_height) < 0
        || SMW_DW(m, ted.first_displayed_line) < 0
        || SMW_DW(m, ted.last_displayed_line) < 0
        || SMW_DW(m, (uint32_t)ted.ted_raster_counter) < 0
        /* Vc */
        || SMW_W(m, (uint16_t)ted.mem_counter) < 0
        /* VcInc */
        || SMW_B(m, (uint8_t)ted.mem_counter_inc) < 0
        /* VcBase */
        || SMW_W(m, (uint16_t)ted.memptr) < 0
        /* VideoInt */
        || SMW_B(m, (uint8_t)ted.irq_status) < 0
        ) {
        goto fail;
    }

    if (0
        /* FetchEventTick */
        || SMW_CLOCK(m, ted.fetch_clk - maincpu_clk) < 0
        ) {
        goto fail;
    }

    if (raster_snapshot_write(m, &ted.raster)) {
        goto fail;
    }

    DBG(("TED snapshot written."));
    return snapshot_module_close(m);

fail:
    if (m != NULL) {
        snapshot_module_close(m);
    }
    DBG(("error writing TED snapshot."));
    return -1;
}

int ted_snapshot_read_module(snapshot_t *s)
{
    uint8_t major_version, minor_version;
    int i;
    uint16_t RasterLine;
    uint8_t RasterCycle;
    snapshot_module_t *m;



    const unsigned int machine_height = ted.screen_height;
    const int machine_first_line = ted.first_displayed_line;
    const int machine_last_line = ted.last_displayed_line;

    m = snapshot_module_open(s, snap_module_name,
                             &major_version, &minor_version);
    if (m == NULL) {
        return -1;
    }

    if (snapshot_version_is_bigger(major_version, minor_version, SNAP_MAJOR, SNAP_MINOR)) {
        log_error(ted.log,
                  "Snapshot module version (%d.%d) newer than %d.%d.",
                  major_version, minor_version,
                  SNAP_MAJOR, SNAP_MINOR);
        goto fail;
    }

    /* FIXME: initialize changes?  */

    if (0
        || SMR_CLOCK(m, &ted.last_emulate_line_clk) < 0
        /* AllowBadLines */
        || SMR_B_INT(m, &ted.allow_bad_lines) < 0
        /* BadLine */
        || SMR_B_INT(m, &ted.bad_line) < 0
        /* Blank */
        || SMR_B_INT(m, &ted.raster.blank_enabled) < 0
        /* ColorBuf */
        || SMR_BA(m, ted.cbuf, 40) < 0
        /* IdleState */
        || SMR_B_INT(m, &ted.idle_state) < 0
        /* MatrixBuf */
        || SMR_BA(m, ted.vbuf, 40) < 0
        || SMR_B(m, &RasterCycle) < 0
        || SMR_W(m, &RasterLine) < 0
        ) {
        goto fail;
    }

    for (i = 0; i < 0x40; i++) {
        if (SMR_B(m, &ted.regs[i]) < 0 /* Registers */) {
            goto fail;
        }
    }

    if (0
        || SMR_DW(m, &ted.tv_current_line) < 0
        || SMR_DW(m, &ted.screen_height) < 0
        || SMR_DW_INT(m, &ted.first_displayed_line) < 0
        || SMR_DW_INT(m, &ted.last_displayed_line) < 0
        || SMR_DW_INT(m, (int*)&ted.ted_raster_counter) < 0
        /* Vc */
        || SMR_W_INT(m, &ted.mem_counter) < 0
        /* VcInc */
        || SMR_B_INT(m, &ted.mem_counter_inc) < 0
        /* VcBase */
        || SMR_W_INT(m, &ted.memptr) < 0
        /* VideoInt */
        || SMR_B_INT(m, &ted.irq_status) < 0) {
        goto fail;
    }

    /* Sanity check the current raster line and the current raster cycle */
    DBG(("TED read snapshot at clock: %d cycle: %d (%d) tedline: %d (%d) rasterline: %d",
         maincpu_clk, TED_RASTER_CYCLE(maincpu_clk), RasterCycle, TED_RASTER_Y(maincpu_clk),
         RasterLine, ted.raster.current_line));

    if (RasterCycle != (uint8_t)TED_RASTER_CYCLE(maincpu_clk)) {
        log_error(ted.log,
                  "Not matching raster cycle (%d) in snapshot; should be %u.",
                  RasterCycle, TED_RASTER_CYCLE(maincpu_clk));
        goto fail;
    }

    if (RasterLine != (uint16_t)TED_RASTER_Y(maincpu_clk)) {
        log_error(ted.log,
                  "Not matching raster line (%d) in snapshot; should be %u.",
                  RasterLine, TED_RASTER_Y(maincpu_clk));
        goto fail;
    }

    ted.screen_height = machine_height;
    ted.first_displayed_line = machine_first_line;
    ted.last_displayed_line = machine_last_line;

    /* FIXME: Recalculate alarms and derived values.  */

    ted_irq_set_raster_line(ted.regs[0x0b] | ((ted.regs[0x0a] & 1) << 8));

    ted_update_memory_ptrs(TED_RASTER_CYCLE(maincpu_clk));

    ted.raster.xsmooth = ted.regs[0x07] & 0x7;
    ted.raster.ysmooth = ted.regs[0x06] & 0x7;
    ted.raster.current_line = TED_RASTER_Y(maincpu_clk); /* FIXME? */
    if (ted.raster.current_line >= ted.screen_height) {
        ted.raster.current_line = 0;
    }

    /* Update colors.  */
    ted.raster.border_color = ted.regs[0x19];
    ted.raster.background_color = ted.regs[0x15];
    ted.ext_background_color[0] = ted.regs[0x16];
    ted.ext_background_color[1] = ted.regs[0x17];
    ted.ext_background_color[2] = ted.regs[0x18];

    ted.raster.blank = !(ted.regs[0x06] & 0x10);

    if (TED_IS_ILLEGAL_MODE (ted.raster.video_mode)) {
        ted.raster.idle_background_color = 0;
        ted.force_black_overscan_background_color = 1;
    } else {
        ted.raster.idle_background_color = ted.raster.background_color;
        ted.force_black_overscan_background_color = 0;
    }

    /* The TED code drives the vertical border flip-flop itself in
       ted_raster_draw_alarm_handler(), comparing ted_raster_counter against
       row_2x_start/stop_line; the raster core's own flip-flop is kept
       disabled (see ted_init()).  row_2x_start/stop_line are TED raster
       counter values, offset from raster canvas lines by vsync_line, so
       arming the core flip-flop with them here would blank the bottom part
       of the display window.  */
    ted.raster.display_ystart = ted.raster.display_ystop = -1;

    if (ted.regs[0x07] & 0x8) {
        ted.raster.display_xstart = TED_40COL_START_PIXEL;
        ted.raster.display_xstop = TED_40COL_STOP_PIXEL;
    } else {
        ted.raster.display_xstart = TED_38COL_START_PIXEL;
        ted.raster.display_xstop = TED_38COL_STOP_PIXEL;
    }

    /* `ted.raster.draw_idle_state', `ted.raster.open_right_border' and
       `ted.raster.open_left_border' should be needed, but they would only
       affect the current ted.raster line, and would not cause any
       difference in timing.  So who cares.  */

    /* FIXME: `ted.ycounter_reset_checked'?  */
    /* FIXME: `ted.force_display_state'?  */

    ted.memory_fetch_done = 0; /* FIXME? */

    ted_update_video_mode(TED_RASTER_CYCLE(maincpu_clk));

    ted.draw_clk = maincpu_clk + (ted.draw_cycle - TED_RASTER_CYCLE(maincpu_clk));
    ted.last_emulate_line_clk = ted.draw_clk - ted.cycles_per_line;
    alarm_set(ted.raster_draw_alarm, ted.draw_clk);

    {
        CLOCK qw;

        if (SMR_CLOCK(m, &qw) < 0) {  /* FetchEventTick */
            goto fail;
        }

        ted.fetch_clk = maincpu_clk + qw;

        alarm_set(ted.raster_fetch_alarm, ted.fetch_clk);
    }

    if (ted.irq_status & 0x80) {
        interrupt_restore_irq(maincpu_int_status, ted.int_num, 1);
    }


    if (raster_snapshot_read(m, &ted.raster)) {
        goto fail;
    }

    raster_force_repaint(&ted.raster);
    DBG(("TED: snapshot loaded."));
    return 0;

fail:
    if (m != NULL) {
        snapshot_module_close(m);
    }
    ted.screen_height = machine_height;
    ted.first_displayed_line = machine_first_line;
    ted.last_displayed_line = machine_last_line;
    log_error(ted.log, "could not load TED snapshot.");
    return -1;
}

/* ------------------------------------------------------------------------- */





static const char bmc_module_name[] = "BMCTED";
#define BMC_MAJOR 1
#define BMC_MINOR 0

static uint8_t bmc_suono[5];
static int bmc_suono_letto = 0;


static const struct { int *p; int max; } bmc_interi[] = {
    { &ted.reverse_mode, 0x80 }, { &ted.force_display_state, 1 }, { &ted.memory_fetch_done, 2 }, { &ted.memptr_col, 0x3ff },
    { &ted.chr_pos_reload, 0x3ff }, { &ted.chr_pos_count, 0x3ff }, { &ted.chr_pos_inc_enable, 1 }, { &ted.cursor_visible, 0x10 },
    { &ted.cursor_phase, 0x1f }, { &ted.crsrpos, 0x3ff }, { &ted.ycounter_reset_checked, 1 }, { &ted.idle_data, 0xff },
    { &ted.character_fetch_on, 1 }, { &ted.raster.blank, 1 }, { &ted.raster.blank_off, 1 }, { &ted.raster.draw_idle_state, 1 },
    { &ted.raster.open_left_border, 1 }, { &ted.raster.open_right_border, 1 }
};
#define BMC_INTERI ((int)(sizeof(bmc_interi) / sizeof(bmc_interi[0])))

int ted_snapshot_bmc_write_module(snapshot_t *s)
{
    snapshot_module_t *m = snapshot_module_create(s, bmc_module_name, BMC_MAJOR, BMC_MINOR);
    uint8_t suono[5];
    CLOCK indietro, ciclo;
    int i;

    if (m == NULL) {
        return -1;
    }
    ted_sound_bmc_prendi(suono);
    ted_bmc_orologio_prendi(&indietro, &ciclo);

    if (0
        || SMW_CLOCK(m, maincpu_clk - ted.last_emulate_line_clk) < 0
        || SMW_CLOCK(m, ted.draw_clk - maincpu_clk) < 0
        || SMW_CLOCK(m, ted.fetch_clk - maincpu_clk) < 0
        || SMW_B(m, (uint8_t)(ted.raster_irq_clk != CLOCK_MAX)) < 0
        || SMW_CLOCK(m, ted.raster_irq_clk - maincpu_clk) < 0
        || SMW_CLOCK(m, indietro) < 0
        || SMW_CLOCK(m, ciclo) < 0
        || SMW_B(m, (uint8_t)(ted.fastmode != 0)) < 0
        || SMW_B(m, (uint8_t)ted.idle_data_location) < 0
        || SMW_B(m, (uint8_t)ted.raster.ycounter) < 0
        || SMW_B(m, ted.kbdval) < 0
        || SMW_B(m, ted.last_read) < 0
        || SMW_B(m, ted.last_cpu_val) < 0
        || SMW_BA(m, ted.cbuf_tmp, TED_SCREEN_TEXTCOLS) < 0
        || SMW_BA(m, suono, 5) < 0) {
        goto fail;
    }
    for (i = 0; i < BMC_INTERI; i++) {
        if (SMW_DW(m, (uint32_t)*bmc_interi[i].p) < 0) {
            goto fail;
        }
    }
    if (ted_timer_bmc_scrivi(m) < 0) {
        goto fail;
    }
    return snapshot_module_close(m);

fail:
    snapshot_module_close(m);
    return -1;
}

int ted_snapshot_bmc_read_module(snapshot_t *s)
{
    uint8_t major_version, minor_version;
    uint8_t irq_acceso, veloce, vuoto, riga;
    CLOCK riga_fa, disegno, lettura, irq, indietro, ciclo;
    int i;
    snapshot_module_t *m = snapshot_module_open(s, bmc_module_name, &major_version, &minor_version);

    bmc_suono_letto = 0;

    if (m == NULL) {
        CLOCK prima, scarto;

        ted_bmc_orologio_prendi(&scarto, &prima);
        ted_timer_bmc_sposta(scarto);
        ted_bmc_orologio_rimetti(0, TED_RASTER_CYCLE(maincpu_clk) % 114);
        ted.fastmode = (ted.regs[0x13] & 2) ? 0 : 1;
        ted.reverse_mode = ted.regs[0x07] & 0x80;
        ted.crsrpos = ((ted.regs[0x0c] & 3) << 8) | ted.regs[0x0d];
        ted.memptr_col = ted.memptr;
        ted.chr_pos_count = ted.memptr;
        ted.character_fetch_on = ted.ted_raster_counter < 0xcc && !ted.raster.blank;
        return 0;
    }
    if (major_version != BMC_MAJOR) {
        snapshot_set_error(SNAPSHOT_MODULE_INCOMPATIBLE);
        goto fail;
    }

    if (0
        || SMR_CLOCK(m, &riga_fa) < 0
        || SMR_CLOCK(m, &disegno) < 0
        || SMR_CLOCK(m, &lettura) < 0
        || SMR_B(m, &irq_acceso) < 0
        || SMR_CLOCK(m, &irq) < 0
        || SMR_CLOCK(m, &indietro) < 0
        || SMR_CLOCK(m, &ciclo) < 0
        || SMR_B(m, &veloce) < 0
        || SMR_B(m, &vuoto) < 0
        || SMR_B(m, &riga) < 0
        || SMR_B(m, &ted.kbdval) < 0
        || SMR_B(m, &ted.last_read) < 0
        || SMR_B(m, &ted.last_cpu_val) < 0
        || SMR_BA(m, ted.cbuf_tmp, TED_SCREEN_TEXTCOLS) < 0
        || SMR_BA(m, bmc_suono, 5) < 0) {
        goto fail;
    }
    for (i = 0; i < BMC_INTERI; i++) {
        uint32_t v;

        if (SMR_DW(m, &v) < 0) {
            goto fail;
        }
        *bmc_interi[i].p = (int)(v & (uint32_t)bmc_interi[i].max);
    }
    if (ted_timer_bmc_leggi(m) < 0) {
        goto fail;
    }

    ted.last_emulate_line_clk = maincpu_clk - riga_fa;
    ted.draw_clk = maincpu_clk + disegno;
    alarm_set(ted.raster_draw_alarm, ted.draw_clk);
    ted.fetch_clk = maincpu_clk + lettura;
    alarm_set(ted.raster_fetch_alarm, ted.fetch_clk);
    if (irq_acceso) {
        ted.raster_irq_clk = maincpu_clk + irq;
        alarm_set(ted.raster_irq_alarm, ted.raster_irq_clk);
    } else {
        ted.raster_irq_clk = CLOCK_MAX;
        alarm_unset(ted.raster_irq_alarm);
    }
    ted_bmc_orologio_rimetti(indietro, ciclo);
    ted.fastmode = veloce != 0;
    ted.idle_data_location = vuoto <= IDLE_39FF ? (ted_idle_data_location_t)vuoto : IDLE_NONE;
    ted.raster.ycounter = riga & 7;
    bmc_suono_letto = 1;
    return snapshot_module_close(m);

fail:
    snapshot_module_close(m);
    log_error(ted.log, "could not load BMCTED snapshot.");
    return -1;
}

void ted_snapshot_bmc_suono(void)
{
    if (bmc_suono_letto) {
        ted_sound_bmc_rimetti(bmc_suono);
        bmc_suono_letto = 0;
    }
}
