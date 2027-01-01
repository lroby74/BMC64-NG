/** \file   sid.c
 * \brief   MOS6581 (SID) emulation, hooks to actual implementation
 *
 * \author  Teemu Rantanen <tvr@cs.hut.fi>
 * \author  Michael Schwendt <sidplay@geocities.com>
 * \author  Ettore Perazzoli <ettore@comm2000.it>
 * \author  Dag Lem <resid@nimrod.no>
 * \author  Marco van den Heuvel <blackystardust68@yahoo.com>
 */

/*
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
/* #define DEBUG_SID */

#include "vice.h"

#include <stdio.h>
#include <string.h>

#include "alarm.h"
#include "catweaselmkiii.h"
#include "fastsid.h"
#include "hardsid.h"
#include "usbsid.h"
#include "joyport.h"
#include "lib.h"
#include "machine.h"
#include "maincpu.h"
#include "parsid.h"
#include "resources.h"
#include "sid-resources.h"
#include "sid-snapshot.h"
#include "sid.h"
#include "sound.h"
#include "types.h"
#include "log.h"

#ifdef DEBUG_SID
#define DBG(_x_)  log_debug _x_
#else
#define DBG(_x_)
#endif

#ifdef RASPI_COMPILE






typedef int (*bmc_sid_calcola_t)(struct sound_s *psid, short *pbuf, int nr,
                                 int interleave, CLOCK *delta_t);
extern int bmx_sid_worker_available(void);
extern int bmx_sid_worker_submit(bmc_sid_calcola_t calculate,
                                 struct sound_s *sid, short *buffer,
                                 int frames, int interleave, CLOCK delta_t);
extern int bmx_sid_worker_wait(int *result, CLOCK *delta_t, CLOCK *worker_us);





extern int bmx_sid_worker3_available(void);
extern int bmx_sid_worker3_submit(bmc_sid_calcola_t calculate,
                                  struct sound_s *sid, short *buffer,
                                  int frames, int interleave, CLOCK delta_t);
extern int bmx_sid_worker3_wait(int *result, CLOCK *delta_t, CLOCK *worker_us);


static int sid_worker_factor_compatible = 1;









int sid_lettore_attivo = 0;






int sid_lettore_lati[SOUND_SIDS_MAX][SOUND_SIDS_MAX] = {
    { 1, 1, 1, 1 },
    { 0, 2, 1, 1 },
    { 0, 1, 2, 1 },
    { 0, 0, 2, 2 },
    { 0, 2, 0, 2, 1 },
    { 0, 2, 0, 2, 0, 2 },
    { 0, 2, 0, 2, 0, 2, 1 },
    { 0, 2, 0, 2, 0, 2, 0, 2 },
    { 0, 2, 0, 2, 0, 2, 0, 2, 1 },
    { 0, 2, 0, 2, 0, 2, 0, 2, 0, 2 },
};



int sid_c64u_lati_attivo = 0;
int sid_c64u_lati[SOUND_SIDS_MAX] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

void sid_c64u_lati_imposta(const int *lati)
{
    int s;

    if (lati == NULL) {
        sid_c64u_lati_attivo = 0;
        return;
    }
    for (s = 0; s < 8; s++) {
        sid_c64u_lati[s] = (lati[s] >= 0 && lati[s] <= 2) ? lati[s] : 1;
    }
    sid_c64u_lati_attivo = 1;
}

#define C64U_LIVELLO_RESIDFP_6581 495
#define C64U_LIVELLO_RESIDFP_8580 622
#define C64U_LIVELLO_RESID_6581 515
#define C64U_LIVELLO_RESID_8580 671







static int sid_c64u_mixer_attivo = 0;
static int sid_c64u_mixer_serie = 180;
static int sid_c64u_g[8][2];
static int sid_c64u_livello_acceso = 0;
static int sid_c64u_in_mono = 0;

void sid_c64u_mixer_imposta(const int *g, int serie)
{
    int s;

    sid_c64u_mixer_serie = serie > 0 ? serie : 180;
    for (s = 0; s < 8; s++) {
        sid_c64u_g[s][0] = g != NULL ? g[s * 2] : sid_c64u_mixer_serie;
        sid_c64u_g[s][1] = g != NULL ? g[s * 2 + 1] : sid_c64u_mixer_serie;
    }
    sid_c64u_mixer_attivo = g != NULL;
}

int sid_c64u_mixer_guarda(int chip, int lato)
{
    return sid_c64u_g[chip & 7][lato & 1];
}

void sid_c64u_livello_accendi(int si)
{
    sid_c64u_livello_acceso = si;
}

static inline int16_t sid_c64u_taglia(int32_t v)
{
    return (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
}





static int sid_lettore_g_attivo = 0;
static int sid_lettore_g[SOUND_SIDS_MAX];
static int sid_lettore_in_mono = 0;
static const int sid_lettore_centro[SOUND_SIDS_MAX] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
static int sid_c64u_livello_di(const char *modello_del_sid);

void sid_lettore_guadagni(const int *g)
{
    int s;

    for (s = 0; s < SOUND_SIDS_MAX; s++) {
        sid_lettore_g[s] = g != NULL ? g[s] : 256;
    }
    sid_lettore_g_attivo = g != NULL;
}

static void sid_lettore_volumi(int16_t **lb, int scc, int n)
{
    static const char *const modello[SOUND_SIDS_MAX] = { "SidModel", "Sid2Model", "Sid3Model", "Sid4Model", "Sid5Model", "Sid6Model", "Sid7Model", "Sid8Model",
                                                         "Sid9Model", "Sid10Model" };
    int i, s;

    if (!sid_lettore_attivo || !sid_lettore_g_attivo) {
        return;
    }
    for (s = 0; s < scc; s++) {
        const int32_t g = (sid_lettore_g[s] * sid_c64u_livello_di(modello[s])) >> 1;

        for (i = 0; i < n; i++) {
            lb[s][i] = sid_c64u_taglia((int32_t)(((int64_t)lb[s][i] * g) >> 16));
        }
    }
}


static void sid_c64u_miscela(int16_t *pbuf, int16_t **lb, int scc, int n)
{
    int i, s;

    for (i = 0; i < n; i++) {
        int32_t sx = 0, dx = 0;

        for (s = 0; s < scc; s++) {
            sx += (int32_t)lb[s][i] * sid_c64u_g[s][0];
            dx += (int32_t)lb[s][i] * sid_c64u_g[s][1];
        }
        pbuf[i * 2] = sid_c64u_taglia(sx / sid_c64u_mixer_serie);
        pbuf[i * 2 + 1] = sid_c64u_taglia(dx / sid_c64u_mixer_serie);
    }
}
#endif

#ifdef HAVE_MOUSE
#include "mouse.h"
#include "lightpen.h"
#endif

#ifdef HAVE_RESID
#include "resid.h"
#endif

#ifdef HAVE_RESIDFP
#include "residfp.h"
#endif

/*#define DEBUG_SID*/

#ifdef DEBUG_SID
#define DBG(x)  log_printf x
#else
#define DBG(x)
#endif

/* SID engine hooks. */
static sid_engine_t sid_engine;

/* read register value from sid */
static uint8_t lastsidread;

/* register data */
static uint8_t siddata[SOUND_SIDS_MAX][32];

static int (*sid_read_func)(uint16_t addr, int chipno);
static void (*sid_store_func)(uint16_t addr, uint8_t val, int chipno);
static int (*sid_dump_func)(int chipno);
#ifdef RASPI_COMPILE





uint16_t sid_suono_offset = 0;

static void sid_store_suono(uint16_t addr, uint8_t val, int chipno)
{
    sound_store((uint16_t)(sid_suono_offset | addr), val, chipno);
}

static int sid_read_suono(uint16_t addr, int chipno)
{
    return sound_read((uint16_t)(sid_suono_offset | addr), chipno);
}
#endif

static int sid_enable, sid_engine_type = -1;

#ifdef HAVE_MOUSE
static CLOCK pot_cycle = 0;  /* pot sampling cycle */
static uint8_t val_pot_x = 0xff, val_pot_y = 0xff; /* last sampling value */
#endif

/* ------------------------------------------------------------------------- */

struct sound_s *fakesid_open(uint8_t *sidstate, int chipno);
int fakesid_init(struct sound_s *psid, int speed, int cycles_per_sec, int factor);
void fakesid_close(struct sound_s *psid);
uint8_t fakesid_read(struct sound_s *psid, uint16_t addr);
void fakesid_store(struct sound_s *psid, uint16_t addr, uint8_t val);



int sid_lettura_a_cicli = 0;
void fakesid_reset(struct sound_s *psid, CLOCK cpu_clk);
int fakesid_calculate_samples(struct sound_s *psid, short *pbuf, int nr,
                            int interleave, CLOCK *delta_t);
char *fakesid_dump_state(struct sound_s *psid);
void fakesid_resid_state_read(struct sound_s *psid,
                    struct sid_snapshot_state_s *sid_state);
void fakesid_resid_state_write(struct sound_s *psid,
                    struct sid_snapshot_state_s *sid_state);

sid_engine_t fakesid_hooks =
{
    fakesid_open,
    fakesid_init,
    fakesid_close,
    fakesid_read,
    fakesid_store,
    fakesid_reset,
    fakesid_calculate_samples,
    fakesid_dump_state,
    fakesid_resid_state_read,
    fakesid_resid_state_write
};

struct sound_s {
/* empty struct is a GNU extension, so add a dummy for non GNU compilers */
#ifndef __GNUC__
    uint8_t dummy;
#endif
};

#if defined(RASPI_COMPILE) && !defined(SOUND_SYSTEM_FLOAT)

#include "ultisid_vice.c"
#endif

/* ------------------------------------------------------------------------- */

/* Log descriptor.  */
#ifdef DEBUG_SID
static log_t sid_log = LOG_ERR;
#endif

uint8_t *sid_get_siddata(unsigned int channel)
{
    return siddata[channel];
}

/* ------------------------------------------------------------------------- */

static int sid_read_off(uint16_t addr, int chipno)
{
    uint8_t val;

    if (addr == 0x19 || addr == 0x1a) {
        val = 0xff;
    } else {
        if (addr == 0x1b || addr == 0x1c) {
            val = (uint8_t)(maincpu_clk % 256);
        } else {
            val = 0;
        }
    }

    /* FIXME: Change API, return BYTE! */
    return (int)val;
}

static void sid_write_off(uint16_t addr, uint8_t val, int chipno)
{
}

/* ------------------------------------------------------------------------- */

/* FIXME: we should really use an alarm to update the POT values every 512
          cycles. unfortunately the current mouse code will not work with
          this approach
*/
#if 0
struct alarm_s *sid_pot_alarm = NULL;

static void sid_pot_alarm_handler(CLOCK offset, void *data)
{
    if (_mouse_enabled) {
        mouse_poll();
    }
    val_pot_x = read_joyport_potx();
    val_pot_y = read_joyport_poty();

    alarm_set(sid_pot_alarm, maincpu_clk + 512);
}

static void sid_alarm_init(void)
{
    if (sid_pot_alarm == NULL) {
        sid_pot_alarm = alarm_new(maincpu_alarm_context, "SIDPotAlarm", sid_pot_alarm_handler, NULL);
        alarm_set(sid_pot_alarm, maincpu_clk + 512);
    }
}
#endif
/* ------------------------------------------------------------------------- */

/* Add some randomness to the pot value(s). Note that _with paddles_ the error
   gets gradually worse depending on the sampled value (the larger the value,
   the bigger error. This does _not_ happen with the 1351 mouse */
static inline uint8_t makepotval(int value)
{
    unsigned int fuzz;

    if (get_joyport_pot_type() == JOYPORT_POT_TYPE_ANALOG) {
        fuzz = lib_unsigned_rand(0, (value * 5) / 255);
    } else {
        fuzz = lib_unsigned_rand(0, 1);
    }

    value += fuzz;
    if (value > 255) {
        return 255;
    }
    return value;
}

/* this creates a "glitched" value that might be read in the first incomplete
   sample period after switching the control port */
static inline uint8_t makebadpotval(int value, int clkdiff)
{
    unsigned int fuzz;

    if (get_joyport_pot_type() == JOYPORT_POT_TYPE_ANALOG) {
        fuzz = lib_unsigned_rand(0, (clkdiff * 32) / 255);
    } else {
        fuzz = lib_unsigned_rand(0, 255);
    }

    value += fuzz;
    if (value > 255) {
        return 255;
    }
    return value;
}

static uint8_t sid_read_chip(uint16_t addr, int chipno)
{
    int val = -1;

    addr &= 0x1f;

    machine_handle_pending_alarms(0);

#ifdef HAVE_MOUSE
    if (chipno == 0 && (addr == 0x19 || addr == 0x1a)) {
#if 1
        CLOCK port_changed_clk = get_joyport_pot_mask_clk();
        CLOCK port_changed_diff_clk = maincpu_clk - port_changed_clk;
        if (port_changed_diff_clk > 511) {
            /* produce a regular value */
            if ((maincpu_clk ^ pot_cycle) & ~511) {
                pot_cycle = maincpu_clk & ~511; /* simplistic 512 cycle sampling */

                if (_mouse_enabled) {
                    mouse_poll();
                }

                val_pot_x = makepotval(read_joyport_potx());
                val_pot_y = makepotval(read_joyport_poty());
            }
        } else {
            /* produce a "bad" value in case the POT register was read within
               the first sample period after switching the port */
            pot_cycle = port_changed_clk & ~511;
            val_pot_x = makebadpotval(read_joyport_potx(), 512 - (int)port_changed_diff_clk);
            val_pot_y = makebadpotval(read_joyport_poty(), 512 - (int)port_changed_diff_clk);
        }
#endif
        val = (addr == 0x19) ? val_pot_x : val_pot_y;

    } else {
#endif
        if (machine_class == VICE_MACHINE_C64SC
            || machine_class == VICE_MACHINE_SCPU64
            || sid_lettura_a_cicli) {
            /* On x64sc, the read/write calls both happen before incrementing
               the clock, so don't mess with maincpu_clk here.  */
            val = sid_read_func(addr, chipno);
        } else {
            /* Account for that read functions in VICE are called _before_
               incrementing the clock. */
            maincpu_clk++;
            val = sid_read_func(addr, chipno);
            maincpu_clk--;
        }
#ifdef HAVE_MOUSE
    }
#endif

    /* Fallback when sound is switched off. */
    if (val < 0) {
        if (addr == 0x19 || addr == 0x1a) {
            val = 0xff;
        } else {
            if (addr == 0x1b || addr == 0x1c) {
                val = maincpu_clk % 256;
            } else {
                val = 0;
            }
        }
    }

    lastsidread = val;
    return val;
}

static uint8_t sid_peek_chip(uint16_t addr, int chipno)
{
    addr &= 0x1f;

    /* FIXME: get 0x1b and 0x1c from engine */
    return siddata[chipno][addr];
}

/* write register value to sid */
static void sid_store_chip(uint16_t addr, uint8_t byte, int chipno)
{
    addr &= 0x1f;

    siddata[chipno][addr] = byte;

    /* WARNING: assumes `maincpu_rmw_flag' is 0 or 1.  */
    machine_handle_pending_alarms(maincpu_rmw_flag + 1);

    if (maincpu_rmw_flag) {
        maincpu_clk--;
        sid_store_func(addr, lastsidread, chipno);
        maincpu_clk++;
    }

    sid_store_func(addr, byte, chipno);
}

static int sid_dump_chip(int chipno)
{
    if (sid_dump_func) {
        return sid_dump_func(chipno);
    }

    return -1;
}

/* ------------------------------------------------------------------------- */

uint8_t sid_read(uint16_t addr)
{
    if (sid_stereo >= 1
        && addr >= sid2_address_start
        && addr < sid2_address_end) {
        return sid_read_chip(addr, 1);
    }

    if (sid_stereo >= 2
        && addr >= sid3_address_start
        && addr < sid3_address_end) {
        return sid_read_chip(addr, 2);
    }

    if (sid_stereo >= 3
        && addr >= sid4_address_start
        && addr < sid4_address_end) {
        return sid_read_chip(addr, 3);
    }

    if (sid_stereo >= 4
        && addr >= sid5_address_start
        && addr < sid5_address_end) {
        return sid_read_chip(addr, 4);
    }

    if (sid_stereo >= 5
        && addr >= sid6_address_start
        && addr < sid6_address_end) {
        return sid_read_chip(addr, 5);
    }

    if (sid_stereo >= 6
        && addr >= sid7_address_start
        && addr < sid7_address_end) {
        return sid_read_chip(addr, 6);
    }

    if (sid_stereo >= 7
        && addr >= sid8_address_start
        && addr < sid8_address_end) {
        return sid_read_chip(addr, 7);
    }

    if (sid_stereo >= 8
        && addr >= sid9_address_start
        && addr < sid9_address_end) {
        return sid_read_chip(addr, 8);
    }

    if (sid_stereo >= 9
        && addr >= sid10_address_start
        && addr < sid10_address_end) {
        return sid_read_chip(addr, 9);
    }

    return sid_read_chip(addr, 0);
}

#define SIDx_READ(sid_nr)                       \
    uint8_t sid##sid_nr##_read(uint16_t addr)   \
    {                                           \
        return sid_read_chip(addr, sid_nr - 1); \
    }

SIDx_READ(2)
SIDx_READ(3)
SIDx_READ(4)
SIDx_READ(5)
SIDx_READ(6)
SIDx_READ(7)
SIDx_READ(8)
SIDx_READ(9)
SIDx_READ(10)

uint8_t sid_peek(uint16_t addr)
{
    if (sid_stereo >= 1
        && addr >= sid2_address_start
        && addr < sid2_address_end) {
        return sid_peek_chip(addr, 1);
    }

    if (sid_stereo >= 2
        && addr >= sid3_address_start
        && addr < sid3_address_end) {
        return sid_peek_chip(addr, 2);
    }

    if (sid_stereo >= 3
        && addr >= sid4_address_start
        && addr < sid4_address_end) {
        return sid_peek_chip(addr, 3);
    }

    if (sid_stereo >= 4
        && addr >= sid5_address_start
        && addr < sid5_address_end) {
        return sid_peek_chip(addr, 4);
    }

    if (sid_stereo >= 5
        && addr >= sid6_address_start
        && addr < sid6_address_end) {
        return sid_peek_chip(addr, 5);
    }

    if (sid_stereo >= 6
        && addr >= sid7_address_start
        && addr < sid7_address_end) {
        return sid_peek_chip(addr, 6);
    }

    if (sid_stereo >= 7
        && addr >= sid8_address_start
        && addr < sid8_address_end) {
        return sid_peek_chip(addr, 7);
    }

    if (sid_stereo >= 8
        && addr >= sid9_address_start
        && addr < sid9_address_end) {
        return sid_peek_chip(addr, 8);
    }

    if (sid_stereo >= 9
        && addr >= sid10_address_start
        && addr < sid10_address_end) {
        return sid_peek_chip(addr, 9);
    }
    return sid_peek_chip(addr, 0);
}

#define SIDx_PEEK(sid_nr)                       \
    uint8_t sid##sid_nr##_peek(uint16_t addr)   \
    {                                           \
        return sid_peek_chip(addr, sid_nr - 1); \
    }

SIDx_PEEK(2)
SIDx_PEEK(3)
SIDx_PEEK(4)
SIDx_PEEK(5)
SIDx_PEEK(6)
SIDx_PEEK(7)
SIDx_PEEK(8)
SIDx_PEEK(9)
SIDx_PEEK(10)

void sid_store(uint16_t addr, uint8_t byte)
{
    if (sid_stereo >= 1
        && addr >= sid2_address_start
        && addr < sid2_address_end) {
        sid_store_chip(addr, byte, 1);
        return;
    }
    if (sid_stereo >= 2
        && addr >= sid3_address_start
        && addr < sid3_address_end) {
        sid_store_chip(addr, byte, 2);
        return;
    }
    if (sid_stereo >= 3
        && addr >= sid4_address_start
        && addr < sid4_address_end) {
        sid_store_chip(addr, byte, 3);
        return;
    }

    if (sid_stereo >= 4
        && addr >= sid5_address_start
        && addr < sid5_address_end) {
        sid_store_chip(addr, byte, 4);
        return;
    }

    if (sid_stereo >= 5
        && addr >= sid6_address_start
        && addr < sid6_address_end) {
        sid_store_chip(addr, byte, 5);
        return;
    }

    if (sid_stereo >= 6
        && addr >= sid7_address_start
        && addr < sid7_address_end) {
        sid_store_chip(addr, byte, 6);
        return;
    }

    if (sid_stereo >= 7
        && addr >= sid8_address_start
        && addr < sid8_address_end) {
        sid_store_chip(addr, byte, 7);
        return;
    }

    if (sid_stereo >= 8
        && addr >= sid9_address_start
        && addr < sid9_address_end) {
        sid_store_chip(addr, byte, 8);
        return;
    }

    if (sid_stereo >= 9
        && addr >= sid10_address_start
        && addr < sid10_address_end) {
        sid_store_chip(addr, byte, 9);
        return;
    }
    sid_store_chip(addr, byte, 0);
}

#define SIDx_STORE(sid_nr)                                \
    void sid##sid_nr##_store(uint16_t addr, uint8_t byte) \
    {                                                     \
        sid_store_chip(addr, byte, sid_nr - 1);           \
    }

SIDx_STORE(2)
SIDx_STORE(3)
SIDx_STORE(4)
SIDx_STORE(5)
SIDx_STORE(6)
SIDx_STORE(7)
SIDx_STORE(8)
SIDx_STORE(9)
SIDx_STORE(10)

int sid_dump(void)
{
    return sid_dump_chip(0);
}

#define SIDx_DUMP(sid_nr)                 \
    int sid##sid_nr##_dump(void)          \
    {                                     \
        return sid_dump_chip(sid_nr - 1); \
    }

SIDx_DUMP(2)
SIDx_DUMP(3)
SIDx_DUMP(4)
SIDx_DUMP(5)
SIDx_DUMP(6)
SIDx_DUMP(7)
SIDx_DUMP(8)
SIDx_DUMP(9)
SIDx_DUMP(10)

/* ------------------------------------------------------------------------- */

void sid_reset(void)
{
    sound_reset();

    memset(siddata, 0, sizeof(siddata));

/* FIXME: we should really use an alarm to update the POT values every 512
          cycles. unfortunately the current mouse code will not work with
          this approach
*/
    /* sid_alarm_init(); */
}

static int sidengine;

bool sid_sound_machine_set_engine_hooks(void)
{
    sidengine = -1;
    sid_engine = fakesid_hooks;

    if (resources_get_int("SidEngine", &sidengine) < 0) {
        return false;
    }

#ifdef HAVE_FASTSID
    if (sidengine == SID_ENGINE_FASTSID) {
        sid_engine = fastsid_hooks;
    }
#endif

#ifdef HAVE_RESID
    if (sidengine == SID_ENGINE_RESID) {
        sid_engine = resid_hooks;
    }
#endif

#ifdef HAVE_RESIDFP
    if (sidengine == SID_ENGINE_RESIDFP) {
        sid_engine = residfp_hooks;
    }
#endif
#if defined(RASPI_COMPILE) && !defined(SOUND_SYSTEM_FLOAT)
    if (sid_ultisid_e_acceso()) {
        sid_engine = ultisid_hooks;
    }
#endif
    if (sidengine >= 0) {
        return true;
    }
    return false;
}

#ifdef RASPI_COMPILE


int sid_motore_aperto(void)
{
#if !defined(SOUND_SYSTEM_FLOAT)
    if (sid_ultisid_in_uso()) {
        return -1;
    }
#endif
    return sidengine;
}
#endif

sound_t *sid_sound_machine_open(int chipno)
{
    if (!sid_sound_machine_set_engine_hooks()) {
        return NULL;
    }
    return sid_engine.open(siddata[chipno], chipno);
}

/* manage temporary buffers. if the requested size is smaller or equal to the
 * size of the already allocated buffer, reuse it.  */
#ifndef SOUND_SYSTEM_FLOAT
static int16_t *buf1 = NULL;
static int16_t *buf2 = NULL;
static int16_t *buf3 = NULL;
static int16_t *buf4 = NULL;
static int16_t *buf5 = NULL;
static int16_t *buf6 = NULL;
static int16_t *buf7 = NULL;
static int16_t *buf8 = NULL;
static int16_t *buf9 = NULL;
#ifdef RASPI_COMPILE
static int16_t *buf10 = NULL;
#endif

static int blen1 = 0;
static int blen2 = 0;
static int blen3 = 0;
static int blen4 = 0;
static int blen5 = 0;
static int blen6 = 0;
static int blen7 = 0;
static int blen8 = 0;
static int blen9 = 0;
#ifdef RASPI_COMPILE
static int blen10 = 0;
#endif

#define GETBUFx(nr)                                 \
    static int16_t *getbuf##nr(int len)             \
    {                                               \
        if (buf##nr != NULL) {                      \
            if (blen##nr >= len) {                  \
                /* large enough */                  \
                return buf##nr;                     \
            }                                       \
            lib_free(buf##nr);                      \
        }                                           \
        buf##nr = lib_calloc(len, sizeof(int16_t)); \
        blen##nr = len;                             \
        return buf##nr;                             \
    }

GETBUFx(1)
GETBUFx(2)
GETBUFx(3)
GETBUFx(4)
GETBUFx(5)
GETBUFx(6)
GETBUFx(7)
GETBUFx(8)
GETBUFx(9)
#ifdef RASPI_COMPILE
GETBUFx(10)
#endif

#endif

int sid_sound_machine_init_vbr(sound_t *psid, int speed, int cycles_per_sec, int factor)
{
#ifdef RASPI_COMPILE
    sid_worker_factor_compatible = factor == 1000;
#endif
    return sid_engine.init(psid, speed * factor / 1000, cycles_per_sec, factor);
}

int sid_sound_machine_init(sound_t *psid, int speed, int cycles_per_sec)
{
#ifdef RASPI_COMPILE
    sid_worker_factor_compatible = 1;
#endif
    #ifdef HAVE_USBSID
    usbsid_open();
    #endif
    return sid_engine.init(psid, speed, cycles_per_sec, 1000);
}

void sid_sound_machine_close(sound_t *psid)
{
    sid_engine.close(psid);
#ifndef SOUND_SYSTEM_FLOAT
    /* free the temp. buffers */
    if (buf1) {
        lib_free(buf1);
        blen1 = 0;
        buf1 = NULL;
    }
    if (buf2) {
        lib_free(buf2);
        blen2 = 0;
        buf2 = NULL;
    }
    if (buf3) {
        lib_free(buf3);
        blen3 = 0;
        buf3 = NULL;
    }
    if (buf4) {
        lib_free(buf4);
        blen4 = 0;
        buf4 = NULL;
    }
    if (buf5) {
        lib_free(buf5);
        blen5 = 0;
        buf5 = NULL;
    }
    if (buf6) {
        lib_free(buf6);
        blen6 = 0;
        buf6 = NULL;
    }
    if (buf7) {
        lib_free(buf7);
        blen7 = 0;
        buf7 = NULL;
    }
    if (buf8) {
        lib_free(buf8);
        blen8 = 0;
        buf8 = NULL;
    }
    if (buf9) {
        lib_free(buf9);
        blen9 = 0;
        buf9 = NULL;
    }
#ifdef RASPI_COMPILE
    if (buf10) {
        lib_free(buf10);
        blen10 = 0;
        buf10 = NULL;
    }
#endif
#endif
#ifdef HAVE_USBSID
    usbsid_close();
#endif
}

uint8_t sid_sound_machine_read(sound_t *psid, uint16_t addr)
{
    return sid_engine.read(psid, addr);
}

void sid_sound_machine_store(sound_t *psid, uint16_t addr, uint8_t byte)
{
    sid_engine.store(psid, addr, byte);
}

void sid_sound_machine_reset(sound_t *psid, CLOCK cpu_clk)
{
    sid_engine.reset(psid, cpu_clk);
    #ifdef HAVE_USBSID
    usbsid_reset(true); /* This is called when the STOP button is pressed */
    #endif
}

#ifdef RASPI_COMPILE

























#define CODA_EVENTI 8192u
#define CODA_CAMPIONI 16384u
#define CODA_TRATTO_MAX 4096

#define CODA_RITARDO_MAX 20000u

#if defined(__aarch64__) || defined(__arm__)
#define CODA_PAUSA() __asm__ volatile("yield" ::: "memory")
#define CODA_SVEGLIA() __asm__ volatile("dsb ishst\n\tsev" ::: "memory")
#else
#include <sched.h>
#define CODA_PAUSA() sched_yield()
#define CODA_SVEGLIA() do { } while (0)
#endif

typedef struct {
    CLOCK delta;
    CLOCK clk;
    int32_t nr;
    int32_t n;
    uint8_t scrittura;
    uint8_t chip;
    uint8_t addr;
    uint8_t val;
    uint8_t tetto;
    uint8_t zero;

} coda_evento_t;

typedef struct {
    uint32_t lucchetto;
    uint32_t attivo;
    uint32_t cursore;
    uint32_t prodotti;
    uint32_t consumati;
    uint64_t cicli_fatti;
    sound_t *psid;
} __attribute__((aligned(64))) coda_chip_t;

static coda_evento_t coda_ev[CODA_EVENTI];
static int16_t coda_anello[SOUND_SIDS_MAX][CODA_CAMPIONI + CODA_TRATTO_MAX];
static coda_chip_t coda_chip[SOUND_SIDS_MAX];
static uint32_t coda_testa = 0;
static uint32_t coda_aperta = 0;
static uint32_t coda_minimo = 0;
static uint64_t coda_cicli_spinti = 0;
static int coda_chip_n = 0;
static int coda_preleva = 0;
static int coda_nativo_attivo = 0;
static uint32_t coda_rigioco = 0;
static int coda_accanto_n = 0;
static uint32_t coda_accanto_cur = 0;
void sound_coda_rigioca_urgente(void);
int sid_coda_accesa = 0;
int sid_coda_permessa = 1;
volatile unsigned long sid_coda_tratti[4];
volatile unsigned long sid_coda_fermate = 0;
volatile unsigned long sid_coda_core1 = 0;
volatile unsigned long sid_coda_letture = 0;
volatile unsigned long sid_coda_errori = 0;



volatile uint64_t sid_coda_tempo[4];
unsigned long sid_coda_tempo_hz(void);
const char *sid_coda_motore(int *quanti);
#if defined(__aarch64__)
static inline uint64_t coda_orologio(void)
{
    uint64_t t;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(t));
    return t;
}

unsigned long sid_coda_tempo_hz(void)
{
    uint64_t f;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(f));
    return (unsigned long)f;
}
#else
#include <time.h>
static inline uint64_t coda_orologio(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + (uint64_t)t.tv_nsec;
}

unsigned long sid_coda_tempo_hz(void)
{
    return 1000000000UL;
}
#endif








#define CODA_UNITO_MAX 2048
static int coda_unisci = 0;

int sid_coda_aiuta(int core, int limite);
int sid_coda_aperta_ora(void);
void sid_coda_imposta(int si);
int sid_coda_possibile(sound_t **psid, int scc);
void sid_coda_avvia(sound_t **psid, int scc);
void sid_coda_chiudi(void);
void sid_coda_spegni(void);
void sid_coda_tratto(CLOCK delta);
void sid_coda_scrivi(int chip, uint8_t addr, uint8_t val);
void sid_coda_in_pari(int chip);
void sid_coda_lascia_chip(int chip);
void sid_coda_controlla_ritardo(void);
int sid_coda_mescola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc);

void sid_coda_modo_nativo(int si);
void sid_coda_tratto2(CLOCK delta, int tetto, int nr, CLOCK clk, int zero);
void sid_coda_nativo_scrivi(uint8_t addr, uint8_t val);
void sid_coda_evento_pet(int tipo, int val, CLOCK clk);
int sid_coda_rigioco_evento(int *tipo, CLOCK *delta, CLOCK *clk, int *nr, int *n, int *zero, uint8_t *addr, uint8_t *val);
void sid_coda_rigioco_avanti(void);
int sid_coda_rigioco_resta(void);
void sid_coda_rigioco_core1(void);

int sid_coda_campioni_pronti(void);
int sid_coda_accanto_prossimo(int *manca, int *chip, uint8_t *addr, uint8_t *val);
void sid_coda_accanto_avanti(void);
void sid_coda_accanto_metti(int chip, uint8_t addr, uint8_t val);
#ifndef SOUND_SYSTEM_FLOAT
int sid_sound_machine_calculate_samples(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t);
#endif

static inline int coda_prendi(coda_chip_t *k)
{
    uint32_t zero = 0;
    return __atomic_compare_exchange_n(&k->lucchetto, &zero, 1u, 0,
                                       __ATOMIC_ACQUIRE, __ATOMIC_RELAXED);
}

static inline void coda_lascia(coda_chip_t *k)
{
    __atomic_store_n(&k->lucchetto, 0u, __ATOMIC_RELEASE);
}

static void coda_prendi_per_forza(coda_chip_t *k)
{
    while (!coda_prendi(k)) {
        CODA_PAUSA();
    }
}


static void coda_lavora(int c, uint32_t fino, int core)
{
    coda_chip_t *k = &coda_chip[c];
    uint32_t cur = k->cursore;
    unsigned long tratti = 0;
    const uint64_t inizio = cur != fino ? coda_orologio() : 0;
    const int unisci = coda_unisci == 1 || (coda_unisci == 2 && sid_lettore_attivo);

    while (cur != fino) {
        CLOCK somma = 0;
        uint32_t dopo = cur + 1;
        const coda_evento_t *e = &coda_ev[cur & (CODA_EVENTI - 1u)];
        if (e->scrittura) {
            if (e->scrittura == 1 && e->chip == (uint8_t)c) {
                sid_sound_machine_store(k->psid, e->addr, e->val);
            } else if (e->scrittura == 5 && c == 0) {
                coda_ev[cur & (CODA_EVENTI - 1u)].n = (int32_t)k->prodotti;
            }
        } else {
            CLOCK dt = e->delta;
            uint32_t p = k->prodotti;
            if (unisci && !coda_nativo_attivo && !e->tetto && !e->zero) {

                while (dopo != fino && dt < CODA_UNITO_MAX) {
                    const coda_evento_t *f = &coda_ev[dopo & (CODA_EVENTI - 1u)];
                    if (f->scrittura == 0) {
                        if (f->tetto || f->zero) {
                            break;
                        }
                        dt += f->delta;
                    } else if (f->scrittura == 5 ? c == 0 : (f->scrittura != 1 || f->chip == (uint8_t)c)) {
                        break;
                    }
                    dopo++;
                }
            }
            somma = dt;
            uint32_t libero = CODA_CAMPIONI - (p - __atomic_load_n(&k->consumati, __ATOMIC_ACQUIRE));
            uint32_t pos = p & (CODA_CAMPIONI - 1u);
            int nr = libero < (uint32_t)CODA_TRATTO_MAX ? (int)libero : CODA_TRATTO_MAX;
            int n;
            if (e->tetto) {

                if (e->nr > nr) {
                    sid_coda_errori++;
                } else {
                    nr = e->nr;
                }
            }
            if (e->tetto && e->zero) {
                n = 0;
            } else {
                n = sid_engine.calculate_samples(k->psid, coda_anello[c] + pos, nr,
                                                 SOUND_OUTPUT_MONO, &dt);
            }
            if (coda_nativo_attivo && c == 0) {
                coda_ev[cur & (CODA_EVENTI - 1u)].n = n;
            }
            if (n > 0) {
                if (pos + (uint32_t)n > CODA_CAMPIONI) {
                    memcpy(coda_anello[c], coda_anello[c] + CODA_CAMPIONI,
                           (size_t)(pos + (uint32_t)n - CODA_CAMPIONI) * sizeof(int16_t));
                }
                __atomic_store_n(&k->prodotti, p + (uint32_t)n, __ATOMIC_RELEASE);
            }
            __atomic_store_n(&k->cicli_fatti, k->cicli_fatti + somma, __ATOMIC_RELEASE);
            tratti++;
        }
        cur = dopo;
        __atomic_store_n(&k->cursore, cur, __ATOMIC_RELEASE);
    }


    if (tratti && core >= 0 && core < 4) {
        sid_coda_tratti[core] += tratti;
        sid_coda_tempo[core] += coda_orologio() - inizio;
    }
}






int sid_coda_aiuta(int core, int limite)
{
    int i, n, fatto = 0;

    if (!__atomic_load_n(&coda_aperta, __ATOMIC_ACQUIRE)) {
        return 0;
    }
    n = coda_chip_n;
    for (i = 0; i < n; i++) {
        int c = (i + core) % n;
        coda_chip_t *k = &coda_chip[c];
        uint32_t testa = __atomic_load_n(&coda_testa, __ATOMIC_ACQUIRE);
        uint32_t fino;
        if (__atomic_load_n(&k->cursore, __ATOMIC_ACQUIRE) == testa) {
            continue;
        }
        if (!coda_prendi(k)) {
            continue;
        }
        if (!__atomic_load_n(&coda_aperta, __ATOMIC_ACQUIRE) || !k->attivo) {
            coda_lascia(k);
            return fatto;
        }
        testa = __atomic_load_n(&coda_testa, __ATOMIC_ACQUIRE);
        fino = testa;
        if (limite > 0 && testa - k->cursore > (uint32_t)limite) {
            fino = k->cursore + (uint32_t)limite;
        }
        coda_lavora(c, fino, core);
        coda_lascia(k);
        fatto = 1;
        if (limite > 0) {
            break;
        }
    }
    return fatto;
}

int sid_coda_aperta_ora(void)
{
    return __atomic_load_n(&coda_aperta, __ATOMIC_ACQUIRE) != 0;
}

void sid_coda_imposta(int si)
{
    sid_coda_permessa = si ? 1 : 0;
}


static void coda_fai_chip_core1(int c)
{
    coda_chip_t *k = &coda_chip[c];
    coda_prendi_per_forza(k);
    coda_lavora(c, coda_testa, 1);
    coda_lascia(k);
}


static uint32_t coda_cursore_minimo(void)
{
    uint32_t t = coda_testa, peggio = 0;
    int c;
    for (c = 0; c < coda_chip_n; c++) {
        uint32_t d = t - __atomic_load_n(&coda_chip[c].cursore, __ATOMIC_ACQUIRE);
        if (d > peggio) {
            peggio = d;
        }
    }
    if (coda_nativo_attivo && t - coda_rigioco > peggio) {
        peggio = t - coda_rigioco;
    }
    if (coda_accanto_n && t - coda_accanto_cur > peggio) {
        peggio = t - coda_accanto_cur;
    }
    return t - peggio;
}

static void coda_spingi(const coda_evento_t *ev)
{
    uint32_t t = coda_testa;
    if (t - coda_minimo >= CODA_EVENTI) {
        coda_minimo = coda_cursore_minimo();
        while (t - coda_minimo >= CODA_EVENTI) {
            int c;
            sid_coda_core1++;
            for (c = 0; c < coda_chip_n; c++) {
                if (__atomic_load_n(&coda_chip[c].cursore, __ATOMIC_ACQUIRE) != t) {
                    coda_fai_chip_core1(c);
                }
            }
            if ((coda_nativo_attivo && coda_rigioco != t) || coda_accanto_n) {
                sound_coda_rigioca_urgente();
            }
            coda_minimo = coda_cursore_minimo();
        }
    }
    coda_ev[t & (CODA_EVENTI - 1u)] = *ev;
    __atomic_store_n(&coda_testa, t + 1u, __ATOMIC_RELEASE);
}

void sid_coda_tratto(CLOCK delta)
{
    coda_evento_t e;
    memset(&e, 0, sizeof(e));
    e.delta = delta;
    e.scrittura = 0;
    e.chip = 0;
    e.addr = 0;
    e.val = 0;
    coda_spingi(&e);
    coda_cicli_spinti += delta;
    CODA_SVEGLIA();
}

void sid_coda_scrivi(int chip, uint8_t addr, uint8_t val)
{
    coda_evento_t e;
    memset(&e, 0, sizeof(e));
    e.delta = 0;
    e.scrittura = 1;
    e.chip = (uint8_t)chip;
    e.addr = addr;
    e.val = val;
    coda_spingi(&e);
}




void sid_coda_modo_nativo(int si)
{
    coda_nativo_attivo = si ? 1 : 0;
}

void sid_coda_tratto2(CLOCK delta, int tetto, int nr, CLOCK clk, int zero)
{
    coda_evento_t e;
    memset(&e, 0, sizeof(e));
    e.delta = delta;
    e.clk = clk;
    e.tetto = (uint8_t)(tetto ? 1 : 0);
    e.nr = nr;
    e.zero = (uint8_t)(zero ? 1 : 0);
    coda_spingi(&e);
    coda_cicli_spinti += delta;
    CODA_SVEGLIA();
}

void sid_coda_nativo_scrivi(uint8_t addr, uint8_t val)
{
    coda_evento_t e;
    memset(&e, 0, sizeof(e));
    e.scrittura = 2;
    e.addr = addr;
    e.val = val;
    coda_spingi(&e);
}

void sid_coda_evento_pet(int tipo, int val, CLOCK clk)
{
    coda_evento_t e;
    memset(&e, 0, sizeof(e));
    e.scrittura = (uint8_t)tipo;
    e.val = (uint8_t)val;
    e.clk = clk;
    coda_spingi(&e);
}


int sid_coda_rigioco_evento(int *tipo, CLOCK *delta, CLOCK *clk, int *nr, int *n, int *zero, uint8_t *addr, uint8_t *val)
{
    const coda_evento_t *e;

    if (coda_rigioco == coda_testa) {
        return -1;
    }
    e = &coda_ev[coda_rigioco & (CODA_EVENTI - 1u)];
    *tipo = e->scrittura;
    *delta = e->delta;
    *clk = e->clk;
    *nr = e->nr;
    *zero = e->zero;
    *addr = e->addr;
    *val = e->val;
    *n = 0;
    if (e->scrittura == 0) {
        uint32_t cur = __atomic_load_n(&coda_chip[0].cursore, __ATOMIC_ACQUIRE);
        if ((int32_t)(cur - coda_rigioco) <= 0) {
            return 0;
        }
        *n = e->n;
    }
    return 1;
}

void sid_coda_rigioco_avanti(void)
{
    coda_rigioco++;
}

int sid_coda_rigioco_resta(void)
{
    return coda_rigioco != coda_testa;
}


void sid_coda_rigioco_core1(void)
{
    sid_coda_core1++;
    coda_fai_chip_core1(0);
}




void sid_coda_accanto_metti(int chip, uint8_t addr, uint8_t val)
{
    coda_evento_t e;
    memset(&e, 0, sizeof(e));
    e.scrittura = 5;
    e.chip = (uint8_t)chip;
    e.nr = chip;
    e.addr = addr;
    e.val = val;
    coda_spingi(&e);
    if (coda_nativo_attivo) {
        return;
    }
    if (!coda_accanto_n) {
        coda_accanto_cur = coda_testa - 1u;
    }
    coda_accanto_n++;
}


int sid_coda_accanto_prossimo(int *manca, int *chip, uint8_t *addr, uint8_t *val)
{
    const coda_evento_t *e;

    if (!coda_accanto_n) {
        return -1;
    }
    while ((e = &coda_ev[coda_accanto_cur & (CODA_EVENTI - 1u)])->scrittura != 5) {
        coda_accanto_cur++;
    }
    if ((int32_t)(__atomic_load_n(&coda_chip[0].cursore, __ATOMIC_ACQUIRE) - coda_accanto_cur) <= 0) {
        return 0;
    }
    *manca = (int32_t)((uint32_t)e->n - coda_chip[0].consumati);
    *chip = e->chip;
    *addr = e->addr;
    *val = e->val;
    return 1;
}

void sid_coda_accanto_avanti(void)
{
    coda_accanto_cur++;
    coda_accanto_n--;
}




void sid_coda_in_pari(int chip)
{
    coda_chip_t *k = &coda_chip[chip];
    coda_prendi_per_forza(k);
    coda_lavora(chip, coda_testa, 1);
    sid_coda_letture++;
}

void sid_coda_lascia_chip(int chip)
{
    coda_lascia(&coda_chip[chip]);
}


void sid_coda_controlla_ritardo(void)
{
    int c;
    for (c = 0; c < coda_chip_n; c++) {
        uint64_t fatti = __atomic_load_n(&coda_chip[c].cicli_fatti, __ATOMIC_ACQUIRE);
        if (coda_cicli_spinti - fatti > CODA_RITARDO_MAX) {
            sid_coda_core1++;
            coda_fai_chip_core1(c);
        }
    }
}

int sid_coda_possibile(sound_t **psid, int scc)
{
    int c;
    if (!sid_coda_permessa || !sid_worker_factor_compatible) {
        return 0;
    }
    if (scc < 1 || scc > SOUND_SIDS_MAX) {
        return 0;
    }
    if (!bmx_sid_worker_available()) {
        return 0;
    }
    for (c = 0; c < scc; c++) {
        if (psid[c] == NULL) {
            return 0;
        }
    }
    return 1;
}

void sid_coda_avvia(sound_t **psid, int scc)
{
    int c;
    for (c = 0; c < SOUND_SIDS_MAX; c++) {
        coda_chip_t *k = &coda_chip[c];
        coda_prendi_per_forza(k);
        k->attivo = c < scc;
        k->psid = c < scc ? psid[c] : NULL;
        k->cursore = coda_testa;
        k->consumati = k->prodotti;
        k->cicli_fatti = coda_cicli_spinti;
        coda_lascia(k);
    }
    coda_chip_n = scc;
    coda_minimo = coda_testa;
    coda_rigioco = coda_testa;
    coda_accanto_n = 0;
    {
        int modo = SID_RESID_SAMPLING_FAST;
        resources_get_int("SidResidSampling", &modo);
        coda_unisci = sid_engine.calculate_samples == ultisid_calcola || sid_engine_type == SID_ENGINE_RESIDFP ? 1
                      : sid_engine_type == SID_ENGINE_RESID ? (modo == SID_RESID_SAMPLING_FAST ? 2 : 1) : 0;
    }
    sid_coda_accesa = 1;
    __atomic_store_n(&coda_aperta, 1u, __ATOMIC_RELEASE);
    CODA_SVEGLIA();
}


const char *sid_coda_motore(int *quanti)
{
    *quanti = coda_chip_n;
    return sid_engine.calculate_samples == ultisid_calcola ? "l'UltiSID"
           : sid_engine_type == SID_ENGINE_RESIDFP ? "reSIDfp"
           : sid_engine_type == SID_ENGINE_RESID ? "reSID" : "FastSID";
}



void sid_coda_chiudi(void)
{
    int c;
    if (!sid_coda_accesa) {
        return;
    }
    __atomic_store_n(&coda_aperta, 0u, __ATOMIC_RELEASE);
    for (c = 0; c < coda_chip_n; c++) {
        coda_fai_chip_core1(c);
    }
    sid_coda_fermate++;
}

void sid_coda_spegni(void)
{
    int c;
    for (c = 0; c < SOUND_SIDS_MAX; c++) {
        coda_chip_t *k = &coda_chip[c];
        coda_prendi_per_forza(k);
        k->attivo = 0;
        coda_lascia(k);
    }
    sid_coda_accesa = 0;
}


static uint32_t coda_pronti(void)
{
    uint32_t n = 0xffffffffu;
    int c;
    for (c = 0; c < coda_chip_n; c++) {
        uint32_t a = __atomic_load_n(&coda_chip[c].prodotti, __ATOMIC_ACQUIRE) - coda_chip[c].consumati;
        if (a < n) {
            n = a;
        }
    }
    return coda_chip_n > 0 ? n : 0;
}

int sid_coda_campioni_pronti(void)
{
    const uint32_t n = coda_pronti();
    return n < CODA_CAMPIONI ? (int)n : (int)CODA_CAMPIONI;
}


int sid_coda_mescola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc)
{
    uint32_t n = coda_pronti();
    int r, salva;
    CLOCK finto = 0;

    if (scc != coda_chip_n) {
        sid_coda_errori++;
        return 0;
    }
    if (nr <= 0) {
        return 0;
    }
    if (n > (uint32_t)nr) {
        n = (uint32_t)nr;
    }
    if (n == 0) {
        return 0;
    }
    salva = sid_worker_factor_compatible;
    sid_worker_factor_compatible = 0;
    coda_preleva = 1;
    r = sid_sound_machine_calculate_samples(psid, pbuf, (int)n, soc, scc, &finto);
    coda_preleva = 0;
    sid_worker_factor_compatible = salva;
    return r;
}



static int sid_calcola(sound_t *psid, int16_t *pbuf, int nr, int interleave, CLOCK *delta_t)
{
    if (coda_preleva) {
        int c, i;
        for (c = 0; c < coda_chip_n; c++) {
            if (coda_chip[c].psid == psid) {
                break;
            }
        }
        if (c < coda_chip_n) {
            coda_chip_t *k = &coda_chip[c];
            uint32_t q = k->consumati;
            for (i = 0; i < nr; i++) {
                pbuf[i * interleave] = coda_anello[c][(q + (uint32_t)i) & (CODA_CAMPIONI - 1u)];
            }
            __atomic_store_n(&k->consumati, q + (uint32_t)nr, __ATOMIC_RELEASE);
        } else {
            for (i = 0; i < nr; i++) {
                pbuf[i * interleave] = 0;
            }
            sid_coda_errori++;
        }
        *delta_t = 0;
        return nr;
    }
    return sid_engine.calculate_samples(psid, pbuf, nr, interleave, delta_t);
}

#endif

#ifdef SOUND_SYSTEM_FLOAT
/* FIXME: the sound placement feature is not made yet, so placement is hard coded */
int sid_sound_machine_calculate_samples(sound_t **psid, float *pbuf, int nr, int scc, CLOCK *delta_t)
{
    return sid_calcola(psid[scc], pbuf, nr, delta_t);
}
#else
#ifdef RASPI_COMPILE
static int sid_macchina_calcola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t);


static int sid_c64u_livello_di(const char *modello_del_sid)
{
    int modello = 0;


    if (sid_engine.calculate_samples == ultisid_calcola) {
        return 360;
    }
    resources_get_int(modello_del_sid, &modello);
    if (sid_engine_type == SID_ENGINE_RESIDFP) {
        return modello == SID_MODEL_6581 ? C64U_LIVELLO_RESIDFP_6581 : C64U_LIVELLO_RESIDFP_8580;
    }
    return modello == SID_MODEL_6581 ? C64U_LIVELLO_RESID_6581 : C64U_LIVELLO_RESID_8580;
}

static int sid_c64u_livello(void)
{
    return !sid_c64u_livello_acceso || sid_lettore_attivo ? 256 : sid_c64u_livello_di("SidModel");
}

int sid_sound_machine_calculate_samples(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t)
{
    const int n = sid_macchina_calcola(psid, pbuf, nr, soc, scc, delta_t);
    const int liv = n > 0 && pbuf != NULL ? sid_c64u_livello() : 256;
    int i;

    if (liv != 256) {
        for (i = 0; i < n * soc; i++) {
            pbuf[i] = sid_c64u_taglia(((int32_t)pbuf[i] * liv) >> 8);
        }
    }
    return n;
}

static int sid_macchina_calcola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t)
#else
int sid_sound_machine_calculate_samples(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t)
#endif
{
    int i;
    int16_t *tmp_buf1;
    int16_t *tmp_buf2;
    int16_t *tmp_buf3;
    int16_t *tmp_buf4;
    int16_t *tmp_buf5;
    int16_t *tmp_buf6;
    int16_t *tmp_buf7;
    int16_t *tmp_buf8;
    int16_t *tmp_buf9;
    int tmp_nr = 0;
    CLOCK tmp_delta_t = *delta_t;

#ifdef RASPI_COMPILE


    if (soc == SOUND_OUTPUT_MONO && sid_c64u_mixer_attivo && !sid_lettore_attivo && scc >= SOUND_1_DEVICE && scc <= SOUND_8_DEVICES) {
        static int16_t *due = NULL;
        static int due_n = 0;
        int n;

        if (due_n < nr * 2) {
            due = lib_realloc(due, (size_t)(nr * 2) * sizeof(int16_t));
            due_n = nr * 2;
        }
        sid_c64u_in_mono = 1;
        n = sid_macchina_calcola(psid, due, nr, SOUND_OUTPUT_STEREO, scc, delta_t);
        sid_c64u_in_mono = 0;
        for (i = 0; i < n; i++) {
            pbuf[i] = (int16_t)(((int)due[i * 2] + due[i * 2 + 1]) / 2);
        }
        return n;
    }

    if (soc == SOUND_OUTPUT_MONO && sid_lettore_attivo && sid_lettore_g_attivo && scc >= SOUND_1_DEVICE && scc <= SOUND_10_DEVICES) {
        static int16_t *coppia = NULL;
        static int coppia_n = 0;
        int n;

        if (coppia_n < nr * 2) {
            coppia = lib_realloc(coppia, (size_t)(nr * 2) * sizeof(int16_t));
            coppia_n = nr * 2;
        }
        sid_lettore_in_mono = 1;
        n = sid_macchina_calcola(psid, coppia, nr, SOUND_OUTPUT_STEREO, scc, delta_t);
        sid_lettore_in_mono = 0;
        for (i = 0; i < n; i++) {
            pbuf[i] = coppia[i * 2];
        }
        return n;
    }
#endif
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_1_DEVICE) {
        return sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_2_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
#ifdef RASPI_COMPILE






        if (sid_worker_factor_compatible && bmx_sid_worker_available()) {
            int worker_nr = 0;
            CLOCK worker_delta_t = *delta_t;

            if (bmx_sid_worker_submit(sid_engine.calculate_samples, psid[1],
                                      pbuf, nr, SOUND_OUTPUT_MONO,
                                      worker_delta_t)) {
                sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
                bmx_sid_worker_wait(&worker_nr, &worker_delta_t, NULL);
                for (i = 0; i < worker_nr; i++) {
                    pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
                }
                *delta_t = worker_delta_t;
                return worker_nr;
            }
        }
#endif
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_3_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
#ifdef RASPI_COMPILE




        if (sid_worker_factor_compatible && bmx_sid_worker_available()) {
            int worker_nr = 0;
            CLOCK worker_delta_t = *delta_t;

            if (bmx_sid_worker_submit(sid_engine.calculate_samples, psid[1],
                                      pbuf, nr, SOUND_OUTPUT_MONO,
                                      worker_delta_t)) {



                const int sul_core3 = bmx_sid_worker3_available() &&
                    bmx_sid_worker3_submit(sid_engine.calculate_samples, psid[2],
                                           tmp_buf2, nr, SOUND_OUTPUT_MONO,
                                           *delta_t);

                sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
                tmp_delta_t = *delta_t;
                if (sul_core3) {
                    bmx_sid_worker3_wait(NULL, &tmp_delta_t, NULL);
                } else {
                    sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
                }
                bmx_sid_worker_wait(&worker_nr, &worker_delta_t, NULL);
                for (i = 0; i < worker_nr; i++) {
                    pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
                    pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
                }
                *delta_t = worker_delta_t;
                return worker_nr;
            }
        }
#endif
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_4_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf3, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf3[i]);
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_5_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_buf4 = getbuf4(2 * nr);
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf3, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf4, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf3[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf4[i]);
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_6_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_buf4 = getbuf4(2 * nr);
        tmp_buf5 = getbuf5(2 * nr);
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf3, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf4, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf5, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf3[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf4[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf5[i]);
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_7_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_buf4 = getbuf4(2 * nr);
        tmp_buf5 = getbuf5(2 * nr);
        tmp_buf6 = getbuf6(2 * nr);
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf3, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf4, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf5, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[6], tmp_buf6, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf3[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf4[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf5[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf6[i]);
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_8_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_buf4 = getbuf4(2 * nr);
        tmp_buf5 = getbuf5(2 * nr);
        tmp_buf6 = getbuf6(2 * nr);
        tmp_buf7 = getbuf7(2 * nr);
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf3, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf4, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf5, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[6], tmp_buf6, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[7], tmp_buf7, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf3[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf4[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf5[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf6[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf7[i]);
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_9_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_buf4 = getbuf4(2 * nr);
        tmp_buf5 = getbuf5(2 * nr);
        tmp_buf6 = getbuf6(2 * nr);
        tmp_buf7 = getbuf7(2 * nr);
        tmp_buf8 = getbuf8(2 * nr);
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf3, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf4, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf5, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[6], tmp_buf6, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[7], tmp_buf7, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[8], tmp_buf8, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf3[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf4[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf5[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf6[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf7[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf8[i]);
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_MONO && scc == SOUND_10_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_buf4 = getbuf4(2 * nr);
        tmp_buf5 = getbuf5(2 * nr);
        tmp_buf6 = getbuf6(2 * nr);
        tmp_buf7 = getbuf7(2 * nr);
        tmp_buf8 = getbuf8(2 * nr);
        tmp_buf9 = getbuf9(2 * nr);
        tmp_nr = sid_calcola(psid[0], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[2], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf3, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf4, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf5, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[6], tmp_buf6, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[7], tmp_buf7, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[8], tmp_buf8, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[9], tmp_buf9, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf, nr, SOUND_OUTPUT_MONO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf1[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf2[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf3[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf4[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf5[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf6[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf7[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf8[i]);
            pbuf[i] = sound_audio_mix(pbuf[i], tmp_buf9[i]);
        }
        return tmp_nr;
    }
#ifdef RASPI_COMPILE



















    if (soc == SOUND_OUTPUT_STEREO && (sid_lettore_attivo || sid_c64u_lati_attivo || sid_c64u_in_mono) &&
        scc >= SOUND_1_DEVICE && scc <= SOUND_3_DEVICES) {
        int16_t *lb[4];
        const int *lati = sid_lettore_in_mono ? sid_lettore_centro : sid_lettore_attivo ? sid_lettore_lati[scc - 1] : sid_c64u_lati;
        int n = nr;
        int s;
        int sul_core2 = 0;
        int sul_core3 = 0;
        int worker_nr = 0;
        int worker3_nr = 0;
        CLOCK worker_delta_t = *delta_t;
        CLOCK worker3_delta_t = *delta_t;
        CLOCK resto = *delta_t;

        lb[0] = getbuf1(nr);
        lb[1] = getbuf2(nr);
        lb[2] = getbuf3(nr);
        lb[3] = getbuf4(nr);
        if (scc >= SOUND_2_DEVICES && sid_worker_factor_compatible &&
            bmx_sid_worker_available() &&
            bmx_sid_worker_submit(sid_engine.calculate_samples, psid[1],
                                  lb[1], nr, SOUND_OUTPUT_MONO,
                                  worker_delta_t)) {
            sul_core2 = 1;
        }


        if (scc == SOUND_3_DEVICES && sid_worker_factor_compatible &&
            bmx_sid_worker3_available() &&
            bmx_sid_worker3_submit(sid_engine.calculate_samples, psid[2],
                                   lb[2], nr, SOUND_OUTPUT_MONO,
                                   worker3_delta_t)) {
            sul_core3 = 1;
        }
        for (s = 0; s < scc; s++) {
            CLOCK d = *delta_t;
            int m;

            if ((s == 1 && sul_core2) || (s == 2 && sul_core3)) {
                continue;
            }
            m = sid_calcola(psid[s], lb[s], nr, SOUND_OUTPUT_MONO, &d);
            if (m < n) {
                n = m;
            }
            if (s == scc - 1) {
                resto = d;
            }
        }
        if (sul_core2) {
            bmx_sid_worker_wait(&worker_nr, &worker_delta_t, NULL);
            if (worker_nr < n) {
                n = worker_nr;
            }
            if (scc == SOUND_2_DEVICES) {
                resto = worker_delta_t;
            }
        }
        if (sul_core3) {
            bmx_sid_worker3_wait(&worker3_nr, &worker3_delta_t, NULL);
            if (worker3_nr < n) {
                n = worker3_nr;
            }
            resto = worker3_delta_t;
        }
        sid_lettore_volumi(lb, scc, n);
        if (sid_c64u_mixer_attivo && !sid_lettore_attivo) {
            sid_c64u_miscela(pbuf, lb, scc, n);
            *delta_t = resto;
            return n;
        }
        for (i = 0; i < n; i++) {
            int sx = 0;
            int dx = 0;
            int ha_sx = 0;
            int ha_dx = 0;

            for (s = 0; s < scc; s++) {
                const int v = lb[s][i];

                if (lati[s] != 2) {
                    sx = ha_sx ? sound_audio_mix(sx, v) : v;
                    ha_sx = 1;
                }
                if (lati[s] != 0) {
                    dx = ha_dx ? sound_audio_mix(dx, v) : v;
                    ha_dx = 1;
                }
            }
            pbuf[i * 2] = (int16_t)sx;
            pbuf[(i * 2) + 1] = (int16_t)dx;
        }
        *delta_t = resto;
        return n;
    }













    if (soc == SOUND_OUTPUT_STEREO && (sid_lettore_attivo || sid_c64u_lati_attivo || sid_c64u_in_mono) &&
        scc >= SOUND_4_DEVICES && scc <= SOUND_10_DEVICES) {
        int16_t *lb[SOUND_SIDS_MAX];
        const int *lati = sid_lettore_in_mono ? sid_lettore_centro : sid_lettore_attivo ? sid_lettore_lati[scc - 1] : sid_c64u_lati;
        int n = nr;
        int s;
        int con_core3;
        CLOCK resto = *delta_t;

        lb[0] = getbuf1(nr);
        lb[1] = getbuf2(nr);
        lb[2] = getbuf3(nr);
        lb[3] = getbuf4(nr);
        lb[4] = getbuf5(nr);
        lb[5] = getbuf6(nr);
        lb[6] = getbuf7(nr);
        lb[7] = getbuf8(nr);
        lb[8] = getbuf9(nr);
        lb[9] = getbuf10(nr);



        con_core3 = sid_worker_factor_compatible && bmx_sid_worker3_available();
        for (s = 0; s < scc; s += con_core3 ? 3 : 2) {
            const int pari = s + 1;
            const int terzo = s + 2;
            int pari_sul_core2 = 0;
            int terzo_sul_core3 = 0;
            CLOCK d = *delta_t;
            CLOCK dp = *delta_t;
            CLOCK d3 = *delta_t;
            int m;

            if (pari < scc && sid_worker_factor_compatible &&
                bmx_sid_worker_available() &&
                bmx_sid_worker_submit(sid_engine.calculate_samples, psid[pari],
                                      lb[pari], nr, SOUND_OUTPUT_MONO, dp)) {
                pari_sul_core2 = 1;
            }
            if (con_core3 && terzo < scc &&
                bmx_sid_worker3_submit(sid_engine.calculate_samples, psid[terzo],
                                       lb[terzo], nr, SOUND_OUTPUT_MONO, d3)) {
                terzo_sul_core3 = 1;
            }
            m = sid_calcola(psid[s], lb[s], nr, SOUND_OUTPUT_MONO, &d);
            if (m < n) {
                n = m;
            }
            if (s == scc - 1) {
                resto = d;
            }
            if (pari >= scc) {
                continue;
            }
            if (pari_sul_core2) {
                m = 0;
                bmx_sid_worker_wait(&m, &dp, NULL);
            } else {
                m = sid_calcola(psid[pari], lb[pari], nr,
                                                 SOUND_OUTPUT_MONO, &dp);
            }
            if (m < n) {
                n = m;
            }
            if (pari == scc - 1) {
                resto = dp;
            }
            if (!con_core3 || terzo >= scc) {
                continue;
            }
            if (terzo_sul_core3) {
                m = 0;
                bmx_sid_worker3_wait(&m, &d3, NULL);
            } else {
                m = sid_calcola(psid[terzo], lb[terzo], nr,
                                                 SOUND_OUTPUT_MONO, &d3);
            }
            if (m < n) {
                n = m;
            }
            if (terzo == scc - 1) {
                resto = d3;
            }
        }
        sid_lettore_volumi(lb, scc, n);
        if (sid_c64u_mixer_attivo && !sid_lettore_attivo) {
            sid_c64u_miscela(pbuf, lb, scc, n);
            *delta_t = resto;
            return n;
        }
        for (i = 0; i < n; i++) {
            int sx = 0;
            int dx = 0;
            int ha_sx = 0;
            int ha_dx = 0;

            for (s = 0; s < scc; s++) {
                const int v = lb[s][i];

                if (lati[s] != 2) {
                    sx = ha_sx ? sound_audio_mix(sx, v) : v;
                    ha_sx = 1;
                }
                if (lati[s] != 0) {
                    dx = ha_dx ? sound_audio_mix(dx, v) : v;
                    ha_dx = 1;
                }
            }
            pbuf[i * 2] = (int16_t)sx;
            pbuf[(i * 2) + 1] = (int16_t)dx;
        }
        *delta_t = resto;
        return n;
    }
#endif
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_1_DEVICE) {
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[(i * 2) + 1] = pbuf[i * 2];
        }
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_2_DEVICES) {
#ifdef RASPI_COMPILE






        if (sid_worker_factor_compatible && bmx_sid_worker_available()) {
            int worker_nr = 0;
            CLOCK worker_delta_t = *delta_t;

            tmp_buf1 = getbuf1(nr);
            if (bmx_sid_worker_submit(sid_engine.calculate_samples, psid[1],
                                      tmp_buf1, nr, SOUND_OUTPUT_MONO,
                                      worker_delta_t)) {
                sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
                bmx_sid_worker_wait(&worker_nr, &worker_delta_t, NULL);
                for (i = 0; i < worker_nr; i++) {
                    pbuf[(i * 2) + 1] = tmp_buf1[i];
                }
                *delta_t = worker_delta_t;
                return worker_nr;
            }
        }
#endif
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        return tmp_nr;
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_3_DEVICES) {







        tmp_buf1 = getbuf1(2 * nr);
#ifdef RASPI_COMPILE




        if (sid_worker_factor_compatible && bmx_sid_worker_available() &&
            bmx_sid_worker_submit(sid_engine.calculate_samples, psid[1],
                                  tmp_buf1, nr, SOUND_OUTPUT_MONO,
                                  tmp_delta_t)) {
            int worker_nr = 0;
            CLOCK worker_delta_t = tmp_delta_t;



            int16_t *buf_sid3 = getbuf2(nr);
            const int sul_core3 = bmx_sid_worker3_available() &&
                bmx_sid_worker3_submit(sid_engine.calculate_samples, psid[2],
                                       buf_sid3, nr, SOUND_OUTPUT_MONO, *delta_t);

            tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
            if (sul_core3) {
                bmx_sid_worker3_wait(&tmp_nr, delta_t, NULL);
                for (i = 0; i < tmp_nr; i++) {
                    pbuf[(i * 2) + 1] = buf_sid3[i];
                }
            } else {
                tmp_nr = sid_calcola(psid[2], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
            }
            bmx_sid_worker_wait(&worker_nr, &worker_delta_t, NULL);
        } else
#endif
        {
        tmp_nr = sid_calcola(psid[1], tmp_buf1, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[2], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        }
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf1[i]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf1[i]);
        }
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_4_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_nr = sid_calcola(psid[2], tmp_buf1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf1 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf1[i * 2]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf1[(i * 2) + 1]);
        }
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_5_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_nr = sid_calcola(psid[2], tmp_buf1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf1 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf2, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf1[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf2[i]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf1[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf2[i]);
        }
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_6_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_nr = sid_calcola(psid[2], tmp_buf1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf1 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf2, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf2 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf1[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf2[i * 2]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf1[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf2[(i * 2) + 1]);
        }
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_7_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_nr = sid_calcola(psid[2], tmp_buf1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf1 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf2, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf2 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[6], tmp_buf3, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf1[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf2[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf3[i]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf1[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf2[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf3[i]);
        }
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_8_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_nr = sid_calcola(psid[2], tmp_buf1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf1 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf2, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf2 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[6], tmp_buf3, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[7], tmp_buf3 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf1[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf2[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf3[i * 2]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf1[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf2[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf3[(i * 2) + 1]);
        }
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_9_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_buf4 = getbuf4(2 * nr);
        tmp_nr = sid_calcola(psid[2], tmp_buf1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf1 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf2, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf2 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[6], tmp_buf3, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[7], tmp_buf3 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[8], tmp_buf4, nr, SOUND_OUTPUT_MONO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf1[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf2[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf3[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf4[i]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf1[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf2[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf3[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf4[i]);
        }
    }
    if (soc == SOUND_OUTPUT_STEREO && scc == SOUND_10_DEVICES) {
        tmp_buf1 = getbuf1(2 * nr);
        tmp_buf2 = getbuf2(2 * nr);
        tmp_buf3 = getbuf3(2 * nr);
        tmp_buf4 = getbuf4(2 * nr);
        tmp_nr = sid_calcola(psid[2], tmp_buf1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[3], tmp_buf1 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[4], tmp_buf2, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[5], tmp_buf2 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[6], tmp_buf3, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[7], tmp_buf3 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[8], tmp_buf4, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[9], tmp_buf4 + 1, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_delta_t = *delta_t;
        tmp_nr = sid_calcola(psid[0], pbuf, nr, SOUND_OUTPUT_STEREO, &tmp_delta_t);
        tmp_nr = sid_calcola(psid[1], pbuf + 1, nr, SOUND_OUTPUT_STEREO, delta_t);
        for (i = 0; i < tmp_nr; i++) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf1[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf2[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf3[i * 2]);
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], tmp_buf4[i * 2]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf1[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf2[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf3[(i * 2) + 1]);
            pbuf[(i * 2) + 1] = sound_audio_mix(pbuf[(i * 2) + 1], tmp_buf4[(i * 2) + 1]);
        }
    }
    return tmp_nr;
}
#endif

char *sid_sound_machine_dump_state(sound_t *psid)
{
    return sid_engine.dump_state(psid);
}

int sid_sound_machine_cycle_based(void)
{
    switch (sidengine) {
#ifdef HAVE_FASTSID
        case SID_ENGINE_FASTSID:
            return 0;
#endif
#ifdef HAVE_RESID
        case SID_ENGINE_RESID:
            return 1;
#endif
#ifdef HAVE_RESIDFP
        case SID_ENGINE_RESIDFP:
            return 1;
#endif
#ifdef HAVE_CATWEASELMKIII
        case SID_ENGINE_CATWEASELMKIII:
            return 0;
#endif
#ifdef HAVE_HARDSID
        case SID_ENGINE_HARDSID:
            return 0;
#endif
#ifdef HAVE_PARSID
#if !defined(WINDOWS_COMPILE) || (defined(WINDOWS_COMPILE) && defined(HAVE_LIBIEEE1284))
        case SID_ENGINE_PARSID:
            return 0;
#endif
#endif
#ifdef HAVE_USBSID
        case SID_ENGINE_USBSID:
            return 0;
#endif
    }

    return 0;
}

int sid_sound_machine_channels(void)
{
    int channels = 0;

    resources_get_int("SidStereo", &channels);

    return channels + 1;
}

static void set_sound_func(void)
{
    sid_read_func = sid_read_off;
    sid_store_func = sid_write_off;
    sid_dump_func = NULL;
    DBG(("set_sound_func enable:%d engine:%d\n", sid_enable, sid_engine_type));
    if (sid_enable) {
#ifdef HAVE_FASTSID
        if (sid_engine_type == SID_ENGINE_FASTSID) {
#ifdef RASPI_COMPILE
            sid_read_func = sid_read_suono;
            sid_store_func = sid_store_suono;
#else
            sid_read_func = sound_read;
            sid_store_func = sound_store;
#endif
            sid_dump_func = sound_dump;
        }
#endif
#ifdef HAVE_RESID
        if (sid_engine_type == SID_ENGINE_RESID) {
#ifdef RASPI_COMPILE
            sid_read_func = sid_read_suono;
            sid_store_func = sid_store_suono;
#else
            sid_read_func = sound_read;
            sid_store_func = sound_store;
#endif
            sid_dump_func = sound_dump;
        }
#endif
#ifdef HAVE_RESIDFP
        if (sid_engine_type == SID_ENGINE_RESIDFP) {
#ifdef RASPI_COMPILE
            sid_read_func = sid_read_suono;
            sid_store_func = sid_store_suono;
#else
            sid_read_func = sound_read;
            sid_store_func = sound_store;
#endif
            sid_dump_func = sound_dump;
        }
#endif
#ifdef HAVE_CATWEASELMKIII
        if (sid_engine_type == SID_ENGINE_CATWEASELMKIII) {
            sid_read_func = catweaselmkiii_read;
            sid_store_func = catweaselmkiii_store;
            sid_dump_func = NULL; /* TODO: catweasel dump */
        }
#endif
#ifdef HAVE_HARDSID
        if (sid_engine_type == SID_ENGINE_HARDSID) {
            sid_read_func = hardsid_read;
            sid_store_func = hardsid_store;
            sid_dump_func = NULL; /* TODO: hardsid dump */
        }
#endif
#ifdef HAVE_PARSID
#if !defined(WINDOWS_COMPILE) || (defined(WINDOWS_COMPILE) && defined(HAVE_LIBIEEE1284))
        if (sid_engine_type == SID_ENGINE_PARSID) {
            sid_read_func = parsid_read;
            sid_store_func = parsid_store;
            sid_dump_func = NULL; /* TODO: parsid dump */
        }
#endif
#endif
#ifdef HAVE_USBSID
        if (sid_engine_type == SID_ENGINE_USBSID) {
            sid_read_func = usbsid_read;
            sid_store_func = usbsid_store;
            sid_dump_func = NULL; /* TODO: usbsid dump */
        }
#endif
    }
}

void sid_sound_machine_enable(int enable)
{
    sid_enable = enable;
    DBG(("sid_sound_machine_enable %d\n", enable));
    set_sound_func();
}

int sid_engine_set(int engine)
{
    DBG(("sid_engine_set %d\n", engine));
#ifdef HAVE_CATWEASELMKIII
    if (engine == SID_ENGINE_CATWEASELMKIII
        && sid_engine_type != SID_ENGINE_CATWEASELMKIII) {
        if (catweaselmkiii_open() < 0) {
            return -1;
        }
    }
    if (engine != SID_ENGINE_CATWEASELMKIII
        && sid_engine_type == SID_ENGINE_CATWEASELMKIII) {
        catweaselmkiii_close();
    }
#endif
#ifdef HAVE_HARDSID
    if (engine == SID_ENGINE_HARDSID
        && sid_engine_type != SID_ENGINE_HARDSID) {
        if (hardsid_open() < 0) {
            return -1;
        }
    }
    if (engine != SID_ENGINE_HARDSID
        && sid_engine_type == SID_ENGINE_HARDSID) {
        hardsid_close();
    }
#endif
#ifdef HAVE_PARSID
#if !defined(WINDOWS_COMPILE) || (defined(WINDOWS_COMPILE) && defined(HAVE_LIBIEEE1284))
    if ((engine == SID_ENGINE_PARSID)
        && sid_engine_type != engine) {
        if (parsid_open() < 0) {
            return -1;
        }
    }
    if (engine != SID_ENGINE_PARSID
        && sid_engine_type == SID_ENGINE_PARSID) {
        parsid_close();
    }
#endif
#endif
#ifdef HAVE_USBSID
    if (engine == SID_ENGINE_USBSID
        && sid_engine_type != SID_ENGINE_USBSID) {
        if (usbsid_open() < 0) {
            return -1;
        }
    }
    if (engine != SID_ENGINE_USBSID
        && sid_engine_type == SID_ENGINE_USBSID) {
        usbsid_close();
    }
#endif
    sid_engine_type = engine;

    set_sound_func();

    return 0;
}

void sid_state_read(unsigned int channel, sid_snapshot_state_t *sid_state)
{
#ifdef RASPI_COMPILE



    if (sid_coda_accesa && channel < (unsigned int)coda_chip_n) {
        coda_chip_t *k = &coda_chip[channel];
        coda_prendi_per_forza(k);
        sid_engine.state_read(sound_get_psid(channel), sid_state);
        coda_lascia(k);
        return;
    }
#endif
    sid_engine.state_read(sound_get_psid(channel), sid_state);
}

void sid_state_write(unsigned int channel, sid_snapshot_state_t *sid_state)
{
#ifdef RASPI_COMPILE
    sound_coda_ferma();
#endif
    if (sid_engine.state_write == NULL) {
        fprintf(stderr, "%s:%d:%s(): sidengine.state_write is NULL\n",
                __FILE__, __LINE__, __func__);
    } else {
        sound_t *psid = sound_get_psid(channel);
        if (psid == NULL) {
            fprintf(stderr, "%s:%d:%s(): sound_get_psid() returned NULL\n",
                    __FILE__, __LINE__, __func__);
        } else {
            sid_engine.state_write(psid, sid_state);
        }
    }
}

void sid_set_machine_parameter(long clock_rate)
{
#ifdef HAVE_CATWEASELMKIII
    catweaselmkiii_set_machine_parameter(clock_rate);
#endif
#ifdef HAVE_HARDSID
    hardsid_set_machine_parameter(clock_rate);
#endif
#ifdef HAVE_USBSID
    usbsid_set_machine_parameter(clock_rate);
#endif
}


/** \brief  Get maximum number of support SIDs for \a engine
 *
 * Helper function for UIs: determine number of supported SIDs to allow UIs
 * to not display impossible settings.
 *
 * \param[in]   engine  engine ID
 *
 * \see sid.h for engine IDs
 */
int sid_engine_get_max_sids(int engine)
{
    switch (engine) {
#ifdef HAVE_FASTSID
        case SID_ENGINE_FASTSID:
            return SID_ENGINE_FASTSID_NUM_SIDS;
#endif
#if defined(HAVE_RESID) || defined(HAVE_RESID_DTV)
        case SID_ENGINE_RESID:
            return SID_ENGINE_RESID_NUM_SIDS;
#endif
#ifdef HAVE_RESIDFP
        case SID_ENGINE_RESIDFP:
            return SID_ENGINE_RESIDFP_NUM_SIDS;
#endif
        case SID_ENGINE_CATWEASELMKIII:
            return SID_ENGINE_CATWEASELMKIII_NUM_SIDS;
        case SID_ENGINE_HARDSID:
            return SID_ENGINE_HARDSID_NUM_SIDS;
#if !defined(WINDOWS_COMPILE) || (defined(WINDOWS_COMPILE) && defined(HAVE_LIBIEEE1284))
        case SID_ENGINE_PARSID:
            return SID_ENGINE_PARSID_NUM_SIDS;
#endif
        case SID_ENGINE_USBSID:
            return SID_ENGINE_USBSID_NUM_SIDS;
        default:
            /* unknow engine */
            return -1;
    }
}


/** \brief  Get maximum number of SIDs for the current machine, using actual HW
 *
 * \return  number of SIDs
 */
int sid_machine_get_max_sids(void)
{
    switch (machine_class) {
        case VICE_MACHINE_C64:      /* fall through */
        case VICE_MACHINE_C64SC:    /* fall through */
        case VICE_MACHINE_SCPU64:
            return SID_MACHINE_MAX_SID_C64;
        case VICE_MACHINE_C64DTV:
            return SID_MACHINE_MAX_SID_C64DTV;
        case VICE_MACHINE_C128:
            return SID_MACHINE_MAX_SID_C128;
        case VICE_MACHINE_VIC20:
            return SID_MACHINE_MAX_SID_VIC20;
        case VICE_MACHINE_PLUS4:
            return SID_MACHINE_MAX_SID_PLUS4;
        case VICE_MACHINE_PET:
            return SID_MACHINE_MAX_SID_PET;
        case VICE_MACHINE_CBM5x0:
            return SID_MACHINE_MAX_SID_CBM5x0;
        case VICE_MACHINE_CBM6x0:
            return SID_MACHINE_MAX_SID_CBM6x0;
        case VICE_MACHINE_VSID:
            return SID_MACHINE_MAX_SID_VSID;
        default:
            return 0;
    }
}


/** \brief  Determine maximum number of SIDs for current machine and a \engine
 *
 * Only assumes actually available HW expansion and actual old HW, so no
 * Ultimate64 etc.
 *
 * \param[in]   engine  SID engine
 *
 * \return  maximum number of SIDs
 */
int sid_machine_engine_get_max_sids(int engine)
{
    int emax = sid_engine_get_max_sids(engine);
    int mmax = sid_machine_get_max_sids();

    return emax < mmax ? emax : mmax;
}


/** \brief  Determine if the current machine can support multiple SIDs
 *
 * This ignores any expansions and the SID engine, just gives the theoretical
 * maximum that can be done with the current HW available.
 *
 * \return  boolean
 */
int sid_machine_can_have_multiple_sids(void)
{
    return sid_machine_get_max_sids() > 1;
}

/* ------------------------------------------------------------------------- */

struct sound_s *fakesid_open(uint8_t *sidstate, int chipno) {
    sound_t *psid;

    psid = lib_calloc(1, sizeof(sound_t));

    return psid;
}

int fakesid_init(struct sound_s *psid, int speed, int cycles_per_sec, int factor) {
    return 1;
}

void fakesid_close(struct sound_s *psid) {
    lib_free(psid);
}

uint8_t fakesid_read(struct sound_s *psid, uint16_t addr) {
    return 0;
}

void fakesid_store(struct sound_s *psid, uint16_t addr, uint8_t val) {
}

void fakesid_reset(struct sound_s *psid, CLOCK cpu_clk) {
}

int fakesid_calculate_samples(struct sound_s *psid, short *pbuf, int nr,
                            int interleave, CLOCK *delta_t) {
    memset(pbuf, 0, 2 * nr);
    return nr;
}
char *fakesid_dump_state(struct sound_s *psid) {
    return NULL;
}

void fakesid_resid_state_read(struct sound_s *psid,
                    struct sid_snapshot_state_s *sid_state) {
}

void fakesid_resid_state_write(struct sound_s *psid,
                    struct sid_snapshot_state_s *sid_state) {
}
