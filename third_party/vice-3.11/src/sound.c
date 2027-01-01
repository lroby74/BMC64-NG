/*
 * sound.c - General code for the sound interface.
 *
 * Written by
 *  Teemu Rantanen <tvr@cs.hut.fi>
 *  Marco van den Heuvel <blackystardust68@yahoo.com>
 *
 * Resource and cmdline code by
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
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>

#ifdef HAVE_STRINGS_H
#include <strings.h>
#endif

#include "archdep.h"
#include "cmdline.h"
#include "debug.h"
#include "fixpoint.h"
#include "lib.h"
#include "log.h"
#include "machine.h"
#include "maincpu.h"
#include "mainlock.h"
#include "monitor.h"
#include "resources.h"
#include "sound.h"
#include "types.h"
#include "uiapi.h"
#include "util.h"
#include "vsync.h"
#include "math.h"
#include "ui.h"

#ifdef RASPI_COMPILE



#include "circle.h"
#endif

/* #define DEBUG_SOUND */

#ifdef DEBUG_SOUND
#define DBG(x) log_printf x
#else
#define DBG(x)
#endif


log_t sound_log = LOG_DEFAULT;

static void sounddev_close(const sound_device_t **dev);

/* ------------------------------------------------------------------------- */

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

/* ------------------------------------------------------------------------- */

/* This table is used to specify the order of inits of the playback and recording devices */
static const sound_register_devices_t sound_register_devices[] = {

    /* the "native" platform specific drivers should come first, sorted by
       priority (most wanted first) */

#ifdef USE_PULSE
    { "pulse", "Pulseaudio sound output", sound_init_pulse_device, SOUND_PLAYBACK_DEVICE },
#endif
#ifdef USE_ALSA
    { "alsa", "ALSA sound output", sound_init_alsa_device, SOUND_PLAYBACK_DEVICE },
#endif
#ifdef USE_COREAUDIO
    { "coreaudio", "Mac OS X Audio output", sound_init_coreaudio_device, SOUND_PLAYBACK_DEVICE },
#endif
#ifdef RASPI_COMPILE
    { "raspi", "BMC64 bare metal sound output", sound_init_raspi_device, SOUND_PLAYBACK_DEVICE },
#endif

/* Don't use the NetBSD/SUN sound driver for OpenBSD */
#if defined(HAVE_SYS_AUDIOIO_H) && !defined(OPENBSD_COMPILE)
#if defined(NETBSD_COMPILE)
    { "netbsd", "NetBSD sound output", sound_init_sun_device, SOUND_PLAYBACK_DEVICE },
#else
    { "sun", "Solaris sound output", sound_init_sun_device, SOUND_PLAYBACK_DEVICE },
#endif /* NETBSD_COMPILE */
#endif /* HAVE_SYS_AUDIOIO_H */

#ifdef WINDOWS_COMPILE
#ifdef USE_DXSOUND
    { "dx", "DirectSound sound output", sound_init_dx_device, SOUND_PLAYBACK_DEVICE },
#endif
    { "wmm", "Windows Waveout sound output", sound_init_wmm_device, SOUND_PLAYBACK_DEVICE },
#endif

#ifdef BEOS_COMPILE
    { "beos", "BeOS sound output", sound_init_beos_device, SOUND_PLAYBACK_DEVICE },
    { "bsp", "BeOS Media Kit sound output", sound_init_bsp_device, SOUND_PLAYBACK_DEVICE },
#endif

    /* SDL driver last, after all platform specific ones */
#ifdef USE_SDL_AUDIO
    { "sdl", "SDL sound output", sound_init_sdl_device, SOUND_PLAYBACK_DEVICE },
#endif

    /* the dummy device acts as a "guard" against the drivers that create files,
       since the list will be searched top-down, and the dummy driver always
       works, no files will be created accidently */
    { "dummy", "Dummy sound output (no sound)", sound_init_dummy_device, SOUND_PLAYBACK_DEVICE },

    /* FIXME: the dump device (and part of the sound system) needs to be
       rewritten somehow, so it can be used while actually playing sound, ie as
       a record device */
    { "dump", "Sound chip write recording", sound_init_dump_device, SOUND_PLAYBACK_DEVICE },

    { "fs", "Raw sound recording", sound_init_fs_device, SOUND_RECORD_DEVICE },
    { "wav", "RIFF/WAV sound recording", sound_init_wav_device, SOUND_RECORD_DEVICE },
    { "voc", "Creative Voice VOC sound recording", sound_init_voc_device, SOUND_RECORD_DEVICE },
    { "iff", "AmigaOS IFF/8SVX sound recording", sound_init_iff_device, SOUND_RECORD_DEVICE },
    { "aiff", "Apple AIFF sound recording", sound_init_aiff_device, SOUND_RECORD_DEVICE },

#ifdef USE_LAMEMP3
    { "mp3", "MP3 sound recording", sound_init_mp3_device, SOUND_RECORD_DEVICE },
#endif

#ifdef USE_FLAC
    { "flac", "FLAC sound recording", sound_init_flac_device, SOUND_RECORD_DEVICE },
#endif

#ifdef USE_VORBIS
    { "ogg", "OGG sound recording", sound_init_vorbis_device, SOUND_RECORD_DEVICE },
#endif
    /* the driver used for recording sound when actually recording video+sound */
    { "soundmovie", "Movie sound recording", sound_init_movie_device, SOUND_MOVIE_RECORD_DEVICE },
    { NULL, NULL, NULL, 0 }
};

/* ------------------------------------------------------------------------- */

static uint16_t offset = 0;

static sound_chip_t *sound_calls[SOUND_CHIPS_MAX];

uint16_t sound_chip_register(sound_chip_t *chip)
{
    assert(chip != NULL);

    sound_calls[offset >> 5] = chip;
    offset += 0x20;

    assert((offset >> 5) < SOUND_CHIPS_MAX);

    return offset - 0x20;
}

/* ------------------------------------------------------------------------- */

typedef struct {
    /* Number of sound output channels */
    int sound_output_channels;

    /* Number of sound chip channels (for multiple SIDs) */
    int sound_chip_channels;

    /* sid itself */
    sound_t *psid[SOUND_SIDS_MAX];

    /* number of clocks between each sample. used value */
    soundclk_t clkstep;

    /* number of clocks between each sample. original value */
    soundclk_t origclkstep;

    /* factor between those two clksteps */
    soundclk_t clkfactor;

    /* time of last sample generated */
    soundclk_t fclk;

    /* time of last write to sid. used for pdev->dump() */
    CLOCK wclk;

    /* time of last call to sound_run_sound() */
    CLOCK lastclk;

    /* sample buffer */
    int16_t *buffer;

    /* sample buffer pointer */
    int bufptr;

    /* pointer to playback device structure in use */
    const sound_device_t *playdev;

    /* pointer to playback device structure in use */
    const sound_device_t *recdev;

    /* number of samples in a fragment */
    int fragsize;

    /* number of fragments in kernel buffer */
    int fragnr;

    /* number of samples in kernel buffer */
    int bufsize;

    /* is the device suspended? */
    int issuspended;
    int16_t lastsample[SOUND_OUTPUT_CHANNELS_MAX];
} snddata_t;

static snddata_t snddata;

static sound_t *sound_machine_open(int chipno)
{
    sound_t *retval = NULL;
    int i;

    for (i = 0; i < (offset >> 5); i++) {
        if (sound_calls[i]->open) {
            retval = sound_calls[i]->open(chipno);
        }
    }
    return retval;
}

static int sound_machine_init(sound_t *psid, int speed, int cycles_per_sec)
{
    int retval = 1;
    int i;

    for (i = 0; i < (offset >> 5); i++) {
        if (sound_calls[i]->init) {
            retval &= sound_calls[i]->init(psid, speed, cycles_per_sec);
        }
    }
    return retval;
}

static void sound_machine_close(sound_t *psid)
{
    int i;

    for (i = 0; i < (offset >> 5); i++) {
        if (sound_calls[i]->close) {
            sound_calls[i]->close(psid);
        }
    }
}

#ifdef SOUND_SYSTEM_FLOAT
static float *sound_buffer[SOUND_CHIPS_MAX][SOUND_CHIP_CHANNELS_MAX];

static void free_sound_buffers(void)
{
    int i, j;

    /* free buffers */
    for (i = 0; i < SOUND_CHIPS_MAX; i++) {
        for (j = 0; j < SOUND_CHIP_CHANNELS_MAX; j++) {
            if (sound_buffer[i][j]) {
                lib_free(sound_buffer[i][j]);
                sound_buffer[i][j] = NULL;
            }
        }
    }
}

static void malloc_sound_buffers(int size)
{
    int i, j;

    /* allocate all possibly needed buffers */
    for (i = 0; i < SOUND_CHIPS_MAX; i++) {
        for (j = 0; j < SOUND_CHIP_CHANNELS_MAX; j++) {
            sound_buffer[i][j] = lib_malloc(size);
        }
    }
}
#endif

/*
    There is some inconsistency about when the buffer should be overwritten and
    when mixed. Usually it's overwritten by SID and other cycle based engines,
    and mixed by non-cycle based engines. On pet unfortunately it is always
    mixed (unless SID is enabled) resulting in looping and distorted sound. As
    a quick bandaid the memset was added below. This should be really cleaned
    up someday.
*/
#ifdef RASPI_COMPILE





extern int sid_sound_machine_calculate_samples(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t);
static int16_t *sound_sid_buf = NULL;
static int sound_sid_buf_n = 0;

static int16_t *sound_sid_spazio(int n)
{
    if (n < 1) {
        n = 1;
    }
    if (n > sound_sid_buf_n) {
        lib_free(sound_sid_buf);
        sound_sid_buf = lib_malloc((size_t)n * sizeof(int16_t));
        sound_sid_buf_n = n;
    }
    return sound_sid_buf;
}





int sound_chip_separati = 0;
static int16_t *sound_destra_buf = NULL;
static int sound_destra_n = 0;



static void sound_chip_a_sinistra(sound_chip_t *chip, sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t)
{
    int k;

    if (nr > sound_destra_n) {
        lib_free(sound_destra_buf);
        sound_destra_buf = lib_malloc((size_t)nr * sizeof(int16_t));
        sound_destra_n = nr;
    }
    for (k = 0; k < nr; k++) {
        sound_destra_buf[k] = pbuf[k * 2 + 1];
        pbuf[k * 2] = 0;
    }
    chip->calculate_samples(psid, pbuf, nr, soc, scc, delta_t);
    for (k = 0; k < nr; k++) {
        pbuf[k * 2 + 1] = sound_destra_buf[k];
    }
}

static int sound_sid_mescolato(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t)
{
    int16_t *t = sound_sid_spazio(nr * soc);
    int n = sid_sound_machine_calculate_samples(psid, t, nr, soc, scc, delta_t);
    int i;

    if (sound_chip_separati && soc == 2) {




        for (i = 0; i < nr; i++) {
            pbuf[i * 2 + 1] = 0;
        }
        for (i = 0; i < n; i++) {
            pbuf[i * 2 + 1] = t[i * 2 + 1];
        }
        return n;
    }
    for (i = 0; i < n * soc; i++) {
        pbuf[i] = sound_audio_mix(pbuf[i], t[i]);
    }
    return n;
}

#endif

static int sound_machine_calculate_samples(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t)
{
/* FIXME: fix mono stream to stereo mixing next */
#ifdef SOUND_SYSTEM_FLOAT
    int i, j, k;
    int temp;
    int primary_sound_rendered = 0;
    int sound_channels[SOUND_CHIPS_MAX];
    float *addition_buffer = NULL;
    CLOCK initial_delta_t = *delta_t;
    CLOCK delta_t_for_other_chips;

    /* get the sound channels of the enabled sound devices */
    for (i = 0; i < (offset >> 5); i++) {
        if (sound_calls[i]->chip_enabled) {
            sound_channels[i] = sound_calls[i]->channels();
        } else {
            sound_channels[i] = 0;
        }
    }

    /* do special treatment of first sound device in case it is cycle based */
    if (sound_calls[0]->cycle_based() || (!sound_calls[0]->cycle_based() && sound_calls[0]->chip_enabled)) {
        temp = sound_calls[0]->calculate_samples(psid, sound_buffer[0][0], nr, 0, delta_t);
        primary_sound_rendered = 1;
    } else {
        temp = nr;
    }

    /* check if the first sound device has multiple channels, and render them if needed */
    if (primary_sound_rendered) {
        if (sound_channels[0] > 1) {
            for (k = 1; k < sound_channels[0]; k++) {
                delta_t_for_other_chips = initial_delta_t;
                sound_calls[0]->calculate_samples(psid, sound_buffer[0][k], nr, k, &delta_t_for_other_chips);
            }
        }
    }

    /* have remaining enabled devices calculate their samples */
    for (i = 1; i < (offset >> 5); i++) {
        if (sound_calls[i]->chip_enabled) {
            delta_t_for_other_chips = initial_delta_t;
            sound_calls[i]->calculate_samples(psid, sound_buffer[i][0], temp, 0, &delta_t_for_other_chips);
        }
    }

    /* allocate buffer to hold added samples */
    addition_buffer = lib_malloc(snddata.bufsize * soc * sizeof(float));

    if (soc == SOUND_OUTPUT_MONO) {

        /* Add all samples together for enabled sound devices and output in mono */
        for (j = 0; j < temp; j++) {
            addition_buffer[j] = 0.0;
            for (i = 0; i < (offset >> 5); i++) {
                if (sound_calls[i]->chip_enabled) {
                    addition_buffer[j] += sound_buffer[i][0][j];
                    if (sound_channels[i] > 1) {
                        for (k = 1; k < sound_channels[i]; k++) {
                            addition_buffer[j] += sound_buffer[i][k][j];
                        }
                    }
                }
            }
        }
    } else {

        /* Add all samples together for enabled sound devices and output in stereo */
        for (j = 0; j < temp; j++) {

            /* left first */
            addition_buffer[j * soc] = 0.0;
            for (i = 0; i < (offset >> 5); i++) {
                if (sound_calls[i]->chip_enabled) {
                    if (sound_calls[i]->sound_chip_channel_mixing[0].left_channel_volume) {
                        if (sound_calls[i]->sound_chip_channel_mixing[0].left_channel_volume == 100) {
                            addition_buffer[j * soc] += sound_buffer[i][0][j];
                        } else {
                            addition_buffer[j * soc] += (sound_buffer[i][0][j] * sound_calls[i]->sound_chip_channel_mixing[0].left_channel_volume / 100.0);
                        }
                    }
                    if (sound_channels[i] > 1) {
                        for (k = 1; k < sound_channels[i]; k++) {
                            if (sound_calls[i]->sound_chip_channel_mixing[k].left_channel_volume == 100) {
                                addition_buffer[j * soc] += sound_buffer[i][k][j];
                            } else {
                                addition_buffer[j * soc] += (sound_buffer[i][k][j] * sound_calls[i]->sound_chip_channel_mixing[k].left_channel_volume / 100.0);
                            }
                        }
                    }
                }
            }

            /* now right */
            addition_buffer[(j * soc) + 1] = 0.0;
            for (i = 0; i < (offset >> 5); i++) {
                if (sound_calls[i]->chip_enabled) {
                    if (sound_calls[i]->sound_chip_channel_mixing[0].right_channel_volume) {
                        if (sound_calls[i]->sound_chip_channel_mixing[0].right_channel_volume == 100) {
                            addition_buffer[(j * soc) + 1] += sound_buffer[i][0][j];
                        } else {
                            addition_buffer[(j * soc) + 1] += (sound_buffer[i][0][j] * sound_calls[i]->sound_chip_channel_mixing[0].right_channel_volume / 100.0);
                        }
                    }
                    if (sound_channels[i] > 1) {
                        for (k = 1; k < sound_channels[i]; k++) {
                            if (sound_calls[i]->sound_chip_channel_mixing[k].right_channel_volume == 100) {
                                addition_buffer[(j * soc) + 1] += sound_buffer[i][k][j];
                            } else {
                                addition_buffer[(j * soc) + 1] += (sound_buffer[i][k][j] * sound_calls[i]->sound_chip_channel_mixing[k].right_channel_volume / 100.0);
                            }
                        }
                    }
                }
            }

        }
    }

    /* clip the addition buffer if needed */
    for (j = 0; j < (temp * soc); j++) {
        if (addition_buffer[j] < -1.0) {
            addition_buffer[j] = -1.0;
        } else if (addition_buffer[j] > 1.0) {
            addition_buffer[j] = 1.0;
        }
    }

    /* convert floats to int16_t for output */
    for (j = 0; j < (temp * soc); j++) {
        pbuf[j] = (int16_t)(addition_buffer[j] * 32767.0);
    }

    /* free addition buffer */
    lib_free(addition_buffer);

    return temp;
#else
    int i;
    int temp;
    CLOCK initial_delta_t = *delta_t;
    CLOCK delta_t_for_other_chips;












    if (sound_calls[0]->cycle_based() || (!sound_calls[0]->cycle_based() && sound_calls[0]->chip_enabled)) {
        temp = sound_calls[0]->calculate_samples(psid, pbuf, nr, soc, scc, delta_t);
        if (!sound_calls[0]->chip_enabled) {
            memset(pbuf, 0, temp * sizeof(int16_t) * soc);
        }
    } else {
        memset(pbuf, 0, nr * sizeof(int16_t) * soc); /* FIXME: see above */
        temp = nr;
    }

    for (i = 1; i < (offset >> 5); i++) {
        if (sound_calls[i]->chip_enabled) {
            delta_t_for_other_chips = initial_delta_t;
#ifdef RASPI_COMPILE
            if (sound_calls[i]->calculate_samples == sid_sound_machine_calculate_samples) {

                sound_sid_mescolato(psid, pbuf, temp, soc, scc, &delta_t_for_other_chips);
                continue;
            }
#endif
#ifdef RASPI_COMPILE
            if (sound_chip_separati && soc == 2 && i == 1
                && sound_calls[0]->calculate_samples == sid_sound_machine_calculate_samples) {

                sound_chip_a_sinistra(sound_calls[i], psid, pbuf, temp, soc, scc, &delta_t_for_other_chips);
                continue;
            }
#endif
            sound_calls[i]->calculate_samples(psid, pbuf, temp, soc, scc, &delta_t_for_other_chips);
        }
    }
    return temp;
#endif
}

/* perform the actual write to the sound chip */
static void sound_machine_store(sound_t *psid, uint16_t addr, uint8_t val)
{
    if (sound_calls[addr >> 5]->store) {
        sound_calls[addr >> 5]->store(psid, (uint16_t)(addr & 0x1f), val);
    }
}

static uint8_t sound_machine_read(sound_t *psid, uint16_t addr)
{
    if (sound_calls[addr >> 5]->read) {
        return sound_calls[addr >> 5]->read(psid, (uint16_t)(addr & 0x1f));
    }
    return 0;
}

static void sound_machine_reset(sound_t *psid, CLOCK cpu_clk)
{
    int i;

    for (i = 0; i < (offset >> 5); i++) {
        if (sound_calls[i]->reset) {
            sound_calls[i]->reset(psid, cpu_clk);
        }
    }
}

static int sound_machine_cycle_based(void)
{
    int i;
    int retval = 0;

    for (i = 0; i < (offset >> 5); i++) {
        retval |= sound_calls[i]->cycle_based();
    }
    return retval;
}

static int sound_machine_channels(void)
{
    int i;
    int retval = 0;
    int temp;

    for (i = 0; i < (offset >> 5); i++) {
        if (sound_calls[i]->chip_enabled) {
            temp = sound_calls[i]->channels();
            if (temp > retval) {
                retval = temp;
            }
        }
    }
    return retval;
}

/* ------------------------------------------------------------------------- */

/* Resource handling -- Added by Ettore 98-04-26.  */

/* FIXME: We need sanity checks!  And do we really need all of these
   `sound_close()' calls?  */

static int playback_enabled = 0;       /* app_resources.sound */
static int sample_rate;                /* app_resources.soundSampleRate */
static char *device_name = NULL;       /* app_resources.soundDeviceName */
static char *device_arg = NULL;        /* app_resources.soundDeviceArg */
static char *recorddevice_name = NULL; /* app_resources.soundDeviceName */
static char *recorddevice_arg = NULL;  /* app_resources.soundDeviceArg */
static int buffer_size;                /* app_resources.soundBufferSize */
static int volume = 0;
static int amp = 0;
static int fragment_size;
static int output_option;
static int sound_emulation_enabled_on_warp;

/* divisors for fragment size calculation */
static const int fragment_divisor[] = {
    32, /* 100ms / 32 = 0.625ms */
    16, /* 100ms / 16 = 1.25ms */
     8, /* 100ms / 8 = 2.5ms */
     4, /* 100ms / 4 = 5ms */
     2, /* 100ms / 2 = 10 ms */
     1  /* 100ms / 1 = 20 ms, actually unused (since it is not practical) */
};

static char *playback_devices_cmdline = NULL;
static char *record_devices_cmdline = NULL;

/* I need this to serialize close_sound and enablesound/sound_open in
   the OS/2 Multithreaded environment                              */
static int sdev_open = FALSE;

int sound_state_changed;
int sound_playdev_reopen;
int sid_state_changed;

/* Sample based or cycle based sound engine. */
static int cycle_based = 0;

/* If a current playback device is used to control emulator timing */
static int sound_is_timing_source = FALSE;

static int set_output_option(int val, void *param)
{
    switch (val) {
        case SOUND_OUTPUT_SYSTEM:
        case SOUND_OUTPUT_MONO:
        case SOUND_OUTPUT_STEREO:
            break;
        default:
            return -1;
    }

    if (output_option != val) {
        output_option = val;
        sound_state_changed = TRUE;
    }
    return 0;
}

static int set_sound_emulation_enabled_on_warp(int value, void *param)
{
    int val = value ? 1 : 0;

    sound_emulation_enabled_on_warp = val;
    return 0;
}

static int set_playback_enabled(int value, void *param)
{
    int val = value ? 1 : 0;

    playback_enabled = val;
    sound_machine_enable(playback_enabled);
    return 0;
}

static int set_sample_rate(int val, void *param)
{
    if (val <= 0) {
        return -1;
    }

    sample_rate = val;
    sound_state_changed = TRUE;
    return 0;
}

static int set_device_name(const char *val, void *param)
{
    if (!val || val[0] == '\0') {
        /* Use the default sound device */
        if (archdep_is_haiku() == 0) {
            util_string_set(&device_name, "bsp");
        } else {
            util_string_set(&device_name, sound_register_devices[0].name);
        }
    } else {
        util_string_set(&device_name, val);
    }
    DBG(("set_device_name device_name:'%s'", device_name));
    sound_state_changed = TRUE;
    return 0;
}

static int set_device_arg(const char *val, void *param)
{
    util_string_set(&device_arg, val);
    sound_playdev_reopen = TRUE;
    return 0;
}

static int set_recorddevice_name(const char *val, void *param)
{
    util_string_set(&recorddevice_name, val);
    sound_state_changed = TRUE;
    return 0;
}

static int set_recorddevice_arg(const char *val, void *param)
{
    util_string_set(&recorddevice_arg, val);
    sound_state_changed = TRUE;
    return 0;
}

static int set_buffer_size(int val, void *param)
{
    if (val > 0) {
        buffer_size = val;
    } else {
        if (machine_class == VICE_MACHINE_VSID) {
            buffer_size = SOUND_SAMPLE_MAX_BUFFER_SIZE;
        } else {
            buffer_size = SOUND_SAMPLE_BUFFER_SIZE;
        }
    }

    sound_playdev_reopen = TRUE;
    return 0;
}

static int set_fragment_size(int val, void *param)
{
    if (val < SOUND_FRAGMENT_VERY_SMALL) {
        val = SOUND_FRAGMENT_VERY_SMALL;
    } else if (val > SOUND_FRAGMENT_VERY_LARGE) {
        val = SOUND_FRAGMENT_VERY_LARGE;
    }
    fragment_size = val;
    sound_playdev_reopen = TRUE;
    return 0;
}

static int set_volume(int val, void *param)
{
    volume = val;

    if (volume < 0) {
        volume = 0;
    }

    if (volume > MASTER_VOLUME_MAX) {
        volume = MASTER_VOLUME_MAX;
    }

    amp = (int)((exp((double)volume / ((double)MASTER_VOLUME_ONE) * log(2.0)) - 1.0) * 4096.0);

    ui_display_volume(volume);

    return 0;
}

static resource_string_t resources_string[] = {
    /* CAUTION: position is hardcoded below */
    { "SoundDeviceName", "", RES_EVENT_NO, NULL,
      &device_name, set_device_name, NULL },
    { "SoundDeviceArg", "", RES_EVENT_NO, NULL,
      &device_arg, set_device_arg, NULL },
    { "SoundRecordDeviceName", "", RES_EVENT_STRICT, (resource_value_t)"",
      &recorddevice_name, set_recorddevice_name, NULL },
    { "SoundRecordDeviceArg", "", RES_EVENT_NO, NULL,
      &recorddevice_arg, set_recorddevice_arg, NULL },
    RESOURCE_STRING_LIST_END
};

static const resource_int_t resources_int[] = {
    { "Sound", 1, RES_EVENT_SAME, NULL,
      (void *)&playback_enabled, set_playback_enabled, NULL },
    { "SoundSampleRate", SOUND_SAMPLE_RATE, RES_EVENT_NO, NULL,
      (void *)&sample_rate, set_sample_rate, NULL },
    { "SoundBufferSize", SOUND_SAMPLE_BUFFER_SIZE, RES_EVENT_NO, NULL,
      (void *)&buffer_size, set_buffer_size, NULL },
    { "SoundFragmentSize", SOUND_FRAGMENT_SIZE, RES_EVENT_NO, NULL,
      (void *)&fragment_size, set_fragment_size, NULL },
    { "SoundVolume", MASTER_VOLUME_DEFAULT, RES_EVENT_NO, NULL,
      (void *)&volume, set_volume, NULL },
    { "SoundOutput", ARCHDEP_SOUND_OUTPUT_MODE, RES_EVENT_NO, NULL,
      (void *)&output_option, set_output_option, NULL },
    { "SoundEmulateOnWarp", 1, RES_EVENT_NO, NULL,
      (void *)&sound_emulation_enabled_on_warp, set_sound_emulation_enabled_on_warp, NULL },
    RESOURCE_INT_LIST_END
};

int sound_resources_init(void)
{
    DBG(("sound_resources_init"));
    /* Set the first device in the list as default factory value. We do this
       here so the default value will not end up in the config file. */
    if (archdep_is_haiku() == 0) {
        resources_string[0].factory_value = "bsp";
    } else {
        resources_string[0].factory_value = sound_register_devices[0].name;
    }

    if (resources_register_string(resources_string) < 0) {
        return -1;
    }
    DBG(("sound_resources_init resources_string[0].factory_value:'%s'", resources_string[0].factory_value));

    return resources_register_int(resources_int);
}

void sound_resources_shutdown(void)
{
    lib_free(device_name);
    lib_free(device_arg);
    lib_free(recorddevice_name);
    lib_free(recorddevice_arg);
    lib_free(playback_devices_cmdline);
    lib_free(record_devices_cmdline);
}

/* ------------------------------------------------------------------------- */

static const cmdline_option_t cmdline_options[] =
{
    { "-sound", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "Sound", (resource_value_t)1,
      NULL, "Enable sound playback" },
    { "+sound", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "Sound", (resource_value_t)0,
      NULL, "Disable sound playback" },
    { "-soundrate", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundSampleRate", NULL,
      "<value>", "Set sound sample rate to <value> Hz" },
    { "-soundbufsize", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundBufferSize", NULL,
      "<value>", "Set sound buffer size to <value> msec" },
    { "-soundfragsize", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundFragmentSize", NULL,
      "<value>", "Set sound fragment size (0: very small, 1: small, 2: medium, 3: large, 4: very large)" },
    { "-soundoutput", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundOutput", NULL,
      "<output mode>", "Sound output mode: (0: system decides mono/stereo, 1: always mono, 2: always stereo)" },
    { "-soundvolume", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundVolume", NULL,
      "<Volume>", "Specify the sound volume (0..100)" },
    { "-soundwarpmode", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundEmulateOnWarp", NULL,
      "<mode>", "Specify how to handle sound emulation in warp mode: (0: do not emulate the sound chips, 1: keep emulating the sound chips)" },
    CMDLINE_LIST_END
};

static cmdline_option_t devs_cmdline_options[] =
{
    { "-sounddev", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundDeviceName", NULL,
      "<Name>", NULL },
    { "-soundarg", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundDeviceArg", NULL,
      "<args>", "Specify initialization parameters for sound driver" },
    { "-soundrecdev", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundRecordDeviceName", NULL,
      "<Name>", NULL },
    { "-soundrecarg", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SoundRecordDeviceArg", NULL,
      "<args>", "Specify initialization parameters for recording sound driver" },
    CMDLINE_LIST_END
};

int sound_cmdline_options_init(void)
{
    int i;
    int started_playback = 0;
    int started_record = 0;
    char *temp = NULL;

    if (cmdline_register_options(cmdline_options) < 0) {
        return -1;
    }

    playback_devices_cmdline = lib_strdup("Specify sound driver. (");
    record_devices_cmdline = lib_strdup("Specify recording sound driver. (");

    for (i = 0; sound_register_devices[i].name; i++) {
        if (sound_register_devices[i].device_type == SOUND_PLAYBACK_DEVICE) {
            if (started_playback) {
                temp = util_concat(playback_devices_cmdline, "/", sound_register_devices[i].name, NULL);
            } else {
                temp = util_concat(playback_devices_cmdline, sound_register_devices[i].name, NULL);
                started_playback = 1;
            }
            lib_free(playback_devices_cmdline);
            playback_devices_cmdline = temp;
        } else {
            if (started_record) {
                temp = util_concat(record_devices_cmdline, "/", sound_register_devices[i].name, NULL);
            } else {
                temp = util_concat(record_devices_cmdline, sound_register_devices[i].name, NULL);
                started_record = 1;
            }
            lib_free(record_devices_cmdline);
            record_devices_cmdline = temp;
        }
    }
    temp = util_concat(playback_devices_cmdline, ")", NULL);
    lib_free(playback_devices_cmdline);
    playback_devices_cmdline = temp;

    temp = util_concat(record_devices_cmdline, ")", NULL);
    lib_free(record_devices_cmdline);
    record_devices_cmdline = temp;

    devs_cmdline_options[0].description = playback_devices_cmdline;
    devs_cmdline_options[2].description = record_devices_cmdline;

    return cmdline_register_options(devs_cmdline_options);
}

/* ------------------------------------------------------------------------- */

static int sound_valid_devices_compare_names(const void* a, const void* b)
{
    const sound_desc_t *arg1 = (const sound_desc_t*)a;
    const sound_desc_t *arg2 = (const sound_desc_t*)b;

    return strcmp(arg1->name, arg2->name);
}

sound_desc_t *sound_get_valid_devices(int type, int sort)
{
    sound_desc_t *retval = NULL;
    int i;
    int valid = 0;
    int j = 0;

    for (i = 0; sound_register_devices[i].name; ++i) {
        if (sound_register_devices[i].device_type == type) {
            ++valid;
        }
    }


    retval = lib_malloc(((size_t)valid + 1) * sizeof(sound_desc_t));
    for (i = 0; sound_register_devices[i].name; ++i) {
        if (sound_register_devices[i].device_type == type) {
            retval[j].name = sound_register_devices[i].name;
            retval[j].description = sound_register_devices[i].ui_display_name;
            retval[j].device_type = sound_register_devices[i].device_type;
            ++j;
        }
    }
    retval[j].name = NULL;

    if (sort) {
        qsort(retval, valid, sizeof(sound_desc_t), sound_valid_devices_compare_names);
    }

    return retval;
}

/* ------------------------------------------------------------------------- */

/* timing constants */
static unsigned int cycles_per_sec;
static unsigned int cycles_per_rfsh;
static double rfsh_per_sec;

/* Speed in percent, tracks relative_speed from vsync.c */
static double speed_percent;

/* Flag: Is warp mode enabled?  */
static int warp_mode_enabled;

/* device registration code */
#define MAX_SOUND_DEVICES 24

static const sound_device_t *sound_devices[MAX_SOUND_DEVICES];

static int sound_device_count = 0;

int sound_register_device(const sound_device_t *pdevice)
{
    if (sound_device_count < MAX_SOUND_DEVICES) {
        sound_devices[sound_device_count] = pdevice;
        sound_device_count++;
    } else {
        log_error(sound_log, "available sound devices exceed VICEs storage");
    }

    return 0;
}

unsigned int sound_device_num(void)
{
    return sound_device_count;
}

const char *sound_device_name(unsigned int num)
{
    return sound_devices[num]->name;
}

/* close sid device and show error dialog */
static int sound_error(const char *msg)
{
    sound_close();

    log_message(sound_log, "%s", msg);

    if (!console_mode && !video_disabled_mode) {
        ui_error("Sound: %s", msg);
    }

    playback_enabled = 0;

    return 1;
}

#if 0
/* close sid device and show error dialog */
static int sound_error_log_only(const char *msg)
{
    sound_close();
    log_message(sound_log, "%s", msg);
    playback_enabled = 0;

    return 1;
}
#endif

static int16_t *temp_buffer = NULL;
static int temp_buffer_size = 0;

static int16_t *realloc_buffer(int size)
{
    if (temp_buffer_size < size) {
        temp_buffer = lib_realloc(temp_buffer, size);
        if (temp_buffer) {
            temp_buffer_size = size;
            memset(temp_buffer, 0, size);
        } else {
            temp_buffer_size = 0;
        }
    }
    return temp_buffer;
}

/* Fill buffer with last sample.
 rise  < 0 : attenuation
 rise == 0 : constant value
 rise  > 0 : gain
*/
static void fill_buffer(int size, int rise)
{
    int c, i;
    int16_t *p;
    double factor;

    p = realloc_buffer(size * sizeof(int16_t) * snddata.sound_output_channels);
    if (!p) {
        return;
    }

    for (c = 0; c < snddata.sound_output_channels; c++) {
        for (i = 0; i < size; i++) {
            if (rise < 0) {
                factor = (double)(size - i) / size;
            } else {
                if (rise > 0) {
                    factor = (double)i / size;
                } else {
                    factor = 1.0;
                }
            }

            p[i * snddata.sound_output_channels + c] = (int16_t)(snddata.lastsample[c] * factor);
        }
    }

    i = snddata.playdev->write(p, size * snddata.sound_output_channels);
    if (i) {
        sound_error("write to sound device failed.");
    }
}


/* open SID engine */
static int sid_open(void)
{
    int c;

    for (c = 0; c < snddata.sound_chip_channels; c++) {
        if (snddata.psid[c]) {
            /* already open */
            continue;
        }

        if (!(snddata.psid[c] = sound_machine_open(c))) {
            return sound_error("Cannot open SID engine");
        }
    }

    return 0;
}

bool sound_not_sensible_speed_to_play(void)
{
    /*
     * Residfp resampling crashes at low SID speed,
     * so the decision was made to disable the analog emulation at low
     * emu speeds, and disable audible playback as well.
     */

    return speed_percent < 50;
}

/* initialize SID engine */
static int sid_init(void)
{
    double speed_factor;
    int c, speed;

    /* Special handling for cycle based as opposed to sample based sound
       engines. reSID is cycle based. */
    cycle_based = sound_machine_cycle_based();

    /* "No limit" doesn't make sense for cycle based sound engines,
       which have a fixed sampling rate. */
    speed_factor = speed_percent ? speed_percent : 100;

    /* Keep sample generation at a safe rate while low-speed playback is muted. */
    if (sound_not_sensible_speed_to_play()) {
        speed_factor = 100;
    }

    speed = sample_rate * 100 / speed_factor;

    /* Sample based sound engines rely on clkstep for timing */
    snddata.clkstep = SOUNDCLK_CONSTANT(speed_factor / 100 * cycles_per_sec) / sample_rate;

    snddata.origclkstep = snddata.clkstep;
    snddata.clkfactor = SOUNDCLK_CONSTANT(1.0);
    snddata.fclk = SOUNDCLK_CONSTANT(maincpu_clk);
    snddata.wclk = maincpu_clk;
    snddata.lastclk = maincpu_clk;

    for (c = 0; c < snddata.sound_chip_channels; c++) {
        if (!sound_machine_init(snddata.psid[c], speed, cycles_per_sec) || !playback_enabled) {
            return sound_error("Cannot initialize SID engine");
        }
    }

    return 0;
}

/* close SID engine */
static void sid_close(void)
{
    int c;
    for (c = 0; c < snddata.sound_chip_channels; c++) {
        if (snddata.psid[c]) {
            sound_machine_close(snddata.psid[c]);
            snddata.psid[c] = NULL;
        }
    }
}

sound_t *sound_get_psid(unsigned int channel)
{
    return snddata.psid[channel];
}

static int overflow_warning_count = 0;

/* open sound device */
int sound_open(void)
{
    int c, i, j;
    int channels_cap;
    int channels;
    const sound_device_t *pdev, *rdev;
    char *playname, *recname;
    char *playparam, *recparam;
    char *err;
    int speed;
    int fragsize;
    int fragnr;
    double bufsize;

    overflow_warning_count = 0;

    if (snddata.playdev) {
        /*
         * This can happen when loading a snapshot with multiple sids. Whilst fixing that is a good idea,
         * this should be safe and simpler.
         */
        log_warning(sound_log, "ignoring sound_open when snddata.playdev is not NULL.");
        return 0;
    }

    /* Opening the sound device and initializing the sound engine
       might take some time. */
    vsync_suspend_speed_eval();

    /* Second SID. */
    snddata.sound_chip_channels = sound_machine_channels();

    playname = device_name;
    if (playname && playname[0] == '\0') {
        playname = NULL;
    }

    playparam = device_arg;
    if (playparam && playparam[0] == '\0') {
        playparam = NULL;
    }

    recname = recorddevice_name;
    if (recname && recname[0] == '\0') {
        recname = NULL;
    }

    recparam = recorddevice_arg;
    if (recparam && recparam[0] == '\0') {
        recparam = NULL;
    }

    /* Calculate buffer size in seconds. */
    bufsize = ((buffer_size < 1 || buffer_size > 1000)
               ? SOUND_SAMPLE_BUFFER_SIZE : buffer_size) / 1000.0;
    speed = (sample_rate < 8000 || sample_rate > 96000)
            ? SOUND_SAMPLE_RATE : sample_rate;

    switch (output_option) {
        case SOUND_OUTPUT_SYSTEM:
        default:
            channels = (snddata.sound_chip_channels >= 2) ? 2 : 1;
            break;
        case SOUND_OUTPUT_MONO:
            channels = 1;
            break;
        case SOUND_OUTPUT_STEREO:
            channels = 2;
            break;
    }

    /* find pdev */
    for (i = 0; (pdev = sound_devices[i]); i++) {
        if (!playname || (pdev->name && !util_strcasecmp(playname, pdev->name))) {
            break;
        }
    }

    /* Calculate reasonable fragments. Target is 2 fragments per frame,
     * which gives a reasonable number of fillable audio chunks to avoid
     * ugly situation where a full frame refresh needs to occur before more
     * audio is generated. It also improves the estimate of optimal frame
     * length for vsync, which is closely tied to audio and uses the fragment
     * information to calculate it. */
    /* note: in practise it is actually better to use fragments that are as
     *       small as possible, as that will allow the whole system to catch up
     *       faster and compensate errors better. */
    fragsize = speed / ((rfsh_per_sec < 1.0) ? 1 : ((int)rfsh_per_sec))
               / fragment_divisor[fragment_size];
    if (pdev) {
        if (channels <= pdev->max_channels) {
            fragsize *= channels;
        }
    }

    for (i = 1; 1 << i < fragsize; i++) {
    }
    fragsize = 1 << i;
    fragnr = (int)((speed * bufsize + fragsize - 1) / fragsize);

    if (pdev) {

        snddata.playdev = pdev;
        snddata.fragsize = fragsize;
        snddata.fragnr = fragnr;
        snddata.bufsize = fragsize * fragnr;
        snddata.bufptr = 0;

        if (pdev->init) {
            channels_cap = channels;
            if (pdev->init(playparam, &speed, &fragsize, &fragnr, &channels_cap)) {
                err = lib_msprintf("initialization failed for device `%s'.", pdev->name);
                sound_error(err);
                lib_free(err);
                return 1;
            }
            if (channels_cap != channels) {
                if (output_option != SOUND_OUTPUT_MONO) {
                    log_warning(sound_log, "sound device lacks stereo capability, switching to mono output");
                }
                snddata.sound_output_channels = 1;
            } else {
                snddata.sound_output_channels = channels;
            }
        } else {
            /* ensure channel count is valid if device has no init (e.g. dummy) */
            snddata.sound_output_channels = channels;
        }
        if (snddata.buffer) {
            lib_free(snddata.buffer);
            snddata.buffer = NULL;
#ifdef SOUND_SYSTEM_FLOAT
            free_sound_buffers();
#endif
        }
        snddata.buffer = lib_malloc(snddata.bufsize * snddata.sound_output_channels * sizeof(int16_t));
#ifdef SOUND_SYSTEM_FLOAT
        malloc_sound_buffers(snddata.bufsize * snddata.sound_output_channels * sizeof(float));
#endif
        snddata.issuspended = 0;

        for (c = 0; c < snddata.sound_output_channels; c++) {
            snddata.lastsample[c] = 0;
        }

        log_message(sound_log,
                    "Opened device `%s', speed %dHz, fragment size %.2fms, buffer size %.2fms%s",
                    pdev->name,
                    speed,
                    (1000.0 * fragsize / speed),
                    (1000.0 * snddata.bufsize / speed),
                    snddata.sound_output_channels > 1 ? ", stereo" : "");
        sample_rate = speed;

        if (sid_open() != 0 || sid_init() != 0) {
            return 1;
        }

        sound_is_timing_source = pdev->is_timing_source ? TRUE : FALSE;
        sid_state_changed = FALSE;

        /* Fill up the sound hardware buffer. */
        if (pdev->bufferspace) {
            /* Fill to bufsize - fragsize. */
            j = pdev->bufferspace() - snddata.fragsize;
            if (j > 0) {
                /* Whole fragments. */
                j -= j % snddata.fragsize;

                fill_buffer(j, 0);
            }
        }
    } else {
        err = lib_msprintf("device '%s' not found or not supported.", playname);
        sound_error(err);
        lib_free(err);
        return 1;
    }

    /* now the playback sound device is open */
    sdev_open = TRUE;
    sound_state_changed = FALSE;

    for (i = 0; (rdev = sound_devices[i]); i++) {
        if (recname && rdev->name && !util_strcasecmp(recname, rdev->name)) {
            break;
        }
    }

    if (recname && rdev == NULL) {
        ui_error("Recording device %s doesn't exist!", recname);
    }

    if (rdev) {
        if (rdev == pdev) {
            ui_error("Recording device must be different from playback device");
            resources_set_string("SoundRecordDeviceName", "");
            return 0;
        }

        if (rdev->bufferspace != NULL) {
            ui_error("Warning! Recording device %s seems to be a realtime device!", recname);
        }

        if (rdev->init) {
            channels_cap = snddata.sound_output_channels;
            if (rdev->init(recparam, &speed, &fragsize, &fragnr, &channels_cap)) {
                ui_error("initialization failed for device `%s'.", rdev->name);
                resources_set_string("SoundRecordDeviceName", "");
                return 0;
            }

            if (sample_rate != speed
                || snddata.fragsize != fragsize
                || snddata.fragnr != fragnr
                || snddata.sound_output_channels != channels_cap) {
                ui_error("The recording device doesn't support current sound parameters");
                rdev->close();
                resources_set_string("SoundRecordDeviceName", "");
            } else {
                snddata.recdev = rdev;
                log_message(sound_log, "Opened recording device device `%s'", rdev->name);
            }
        }
    }
    return 0;
}

static void sounddev_close(const sound_device_t **dev)
{
    if (*dev) {
        log_verbose(sound_log, "Closing device `%s'", (*dev)->name);
        if ((*dev)->close) {
            (*dev)->close();
        }
        *dev = NULL;
    }
}

/* close sid */
void sound_close(void)
{
#ifdef RASPI_COMPILE
    sound_coda_ferma();
#endif
    sounddev_close(&snddata.playdev);
    sounddev_close(&snddata.recdev);
    sid_close();

    sdev_open = FALSE;
    sound_state_changed = FALSE;
    sound_playdev_reopen = FALSE;
    sound_is_timing_source = FALSE;

#ifdef SOUND_SYSTEM_FLOAT
    free_sound_buffers();
#endif
    lib_free(snddata.buffer);
    snddata.buffer = NULL;
    snddata.bufsize = 0;

    if (temp_buffer) {
        lib_free(temp_buffer);
        temp_buffer = NULL;
        temp_buffer_size = 0;
    }

    /* Closing the sound device might take some time, and displaying
       UI dialogs certainly does. */
    vsync_suspend_speed_eval();
}

/* run sid */
#ifdef RASPI_COMPILE









extern int sid_coda_accesa;
extern int sid_coda_possibile(sound_t **psid, int scc);
extern void sid_coda_avvia(sound_t **psid, int scc);
extern void sid_coda_chiudi(void);
extern void sid_coda_spegni(void);
extern void sid_coda_tratto(CLOCK delta);
extern void sid_coda_scrivi(int chip, uint8_t addr, uint8_t val);
extern void sid_coda_in_pari(int chip);
extern void sid_coda_lascia_chip(int chip);
extern void sid_coda_controlla_ritardo(void);
extern int sid_coda_mescola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc);















extern void sid_coda_modo_nativo(int si);
extern void sid_coda_tratto2(CLOCK delta, int tetto, int nr, CLOCK clk, int zero);
extern void sid_coda_nativo_scrivi(uint8_t addr, uint8_t val);
extern int sid_coda_rigioco_evento(int *tipo, CLOCK *delta, CLOCK *clk, int *nr, int *n, int *zero, uint8_t *addr, uint8_t *val);
extern void sid_coda_rigioco_avanti(void);
extern int sid_coda_rigioco_resta(void);
extern void sid_coda_rigioco_core1(void);
extern volatile unsigned long sid_coda_errori;

static int coda_sid_indice = 0;
static int coda_nativo = -1;
static int coda_modo_sid = 0, coda_modo_nativo = -1;
static int coda_tratto_fatti = 0;
int sound_coda_differita = 0;
int sound_coda_rigioco = 0;
CLOCK sound_coda_orologio = 0;
void (*sound_coda_pet)(int tipo, int val, CLOCK clk) = NULL;
const char *sound_coda_chip = "";
volatile unsigned long sound_coda_rigiocati = 0;

static int16_t *coda_vic = NULL;
static int16_t *coda_vic_lavoro = NULL;
static int coda_vic_cap = 0, coda_vic_soc = 0;
static int coda_vic_leggi = 0, coda_vic_attesa = 0;
static int16_t *coda_scarto = NULL;
static int coda_scarto_n = 0;







static uint8_t accanto_si[SOUND_CHIPS_MAX];
static void (*accanto_rigioca[SOUND_CHIPS_MAX])(uint8_t addr, uint8_t val);
static double accanto_resto = 0.0;
static CLOCK accanto_ora = 0;
static int accanto_dentro = 0;

void sound_coda_accanto_registra(uint16_t chip, void (*rigioca)(uint8_t addr, uint8_t val), int letture_subito)
{
    accanto_si[chip >> 5] = letture_subito ? 2 : 1;
    accanto_rigioca[chip >> 5] = rigioca;
}

static void sound_accanto_fatto(int chip, uint8_t addr, uint8_t val)
{
    if (accanto_rigioca[chip] != NULL) {
        accanto_rigioca[chip](addr, val);
    } else {
        sound_machine_store(snddata.psid[0], (uint16_t)((chip << 5) | addr), val);
    }
}


CLOCK sound_coda_accanto_ora(void)
{
    return accanto_dentro ? accanto_ora : maincpu_clk;
}



static unsigned int velocita_resto = 0;

static CLOCK cicli_ai_sid(CLOCK cicli)
{
    uint64_t t;

    if (bmc_velocita_sid == 100) {
        velocita_resto = 0;
        return cicli;
    }
    t = (uint64_t)cicli * 100u + velocita_resto;
    velocita_resto = (unsigned int)(t % (unsigned int)bmc_velocita_sid);
    return (CLOCK)(t / (unsigned int)bmc_velocita_sid);
}



static void sound_accanto_calcola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc)
{
    const double c = accanto_resto + nr * (double)snddata.clkstep * bmc_velocita_sid / 100.0;
    CLOCK cicli = (CLOCK)c;
    int i;

    accanto_resto = c - (double)cicli;
    if (accanto_ora + cicli > snddata.lastclk) {
        cicli = accanto_ora < snddata.lastclk ? snddata.lastclk - accanto_ora : 0;
    }
    accanto_ora += cicli;
    accanto_dentro = 1;
    for (i = 0; i < (offset >> 5); i++) {
        if (accanto_si[i] && sound_calls[i]->chip_enabled) {
            CLOCK d = cicli;
            sound_calls[i]->calculate_samples(psid, pbuf, nr, soc, scc, &d);
        }
    }
    accanto_dentro = 0;
}


static int sound_coda_trova_modo(int *sid, int *nativo)
{
    int n = (int)(offset >> 5), i, s = 0, k = -1;

    if (n < 1 || sound_calls[0] == NULL) {
        return 0;
    }
    if (machine_class == VICE_MACHINE_PLUS4 || machine_class == VICE_MACHINE_PET) {
        s = 0;
        k = 1;
    } else if (machine_class == VICE_MACHINE_VIC20) {
        s = 1;
        k = 0;
    }
    if (k < 0) {

        if (!sound_calls[0]->chip_enabled) {
            return 0;
        }
        for (i = 1; i < n; i++) {
            if (sound_calls[i] != NULL && sound_calls[i]->chip_enabled && !accanto_si[i]) {
                return 0;
            }
        }
        *sid = 0;
        *nativo = -1;
        return 1;
    }
    if (n < 2 || snddata.sound_chip_channels != 1 || sound_calls[s] == NULL || sound_calls[k] == NULL) {
        return 0;
    }
    if (sound_calls[s]->calculate_samples != sid_sound_machine_calculate_samples
        || !sound_calls[s]->cycle_based() || !sound_calls[k]->chip_enabled) {
        return 0;
    }
    if (k == 0 && (!sound_calls[s]->chip_enabled || !sound_calls[0]->cycle_based())) {
        return 0;
    }
    if (k == 1 && sound_calls[k]->cycle_based()) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (i != s && i != k && sound_calls[i] != NULL && sound_calls[i]->chip_enabled && !accanto_si[i]) {
            return 0;
        }
    }
    *sid = s;
    *nativo = k;
    return 1;
}


static int sound_coda_vic_pronto(void)
{
    int soc = snddata.sound_output_channels, cap = snddata.bufsize;

    if (cap <= 0 || soc <= 0) {
        return 0;
    }
    if (coda_vic != NULL && coda_vic_cap == cap && coda_vic_soc == soc) {
        return 1;
    }
    if (sid_coda_accesa) {
        return 0;
    }
    lib_free(coda_vic);
    lib_free(coda_vic_lavoro);
    coda_vic = lib_malloc((size_t)cap * soc * sizeof(int16_t));
    coda_vic_lavoro = lib_malloc((size_t)cap * soc * sizeof(int16_t));
    coda_vic_cap = cap;
    coda_vic_soc = soc;
    return 1;
}


static void sound_coda_tratto_nativo(CLOCK delta_t)
{
    if (coda_nativo == 0) {

        int soc = snddata.sound_output_channels, scc = snddata.sound_chip_channels;
        int spazio = snddata.bufsize - snddata.bufptr - coda_vic_attesa;
        int libero = coda_vic_cap - coda_vic_attesa;
        int temp, scrivi, k;
        CLOCK d = delta_t;

        if (spazio > libero) {
            spazio = libero;
            sid_coda_errori++;
        }
        if (spazio < 0) {
            spazio = 0;
        }
        temp = sound_calls[0]->calculate_samples(snddata.psid, coda_vic_lavoro, spazio, soc, scc, &d);
        scrivi = (coda_vic_leggi + coda_vic_attesa) % coda_vic_cap;
        for (k = 0; k < temp; k++) {
            memcpy(coda_vic + (size_t)((scrivi + k) % coda_vic_cap) * soc,
                   coda_vic_lavoro + (size_t)k * soc, (size_t)soc * sizeof(int16_t));
        }
        coda_vic_attesa += temp;

        sid_coda_tratto2(delta_t, 1, temp, maincpu_clk, !sound_calls[coda_sid_indice]->chip_enabled);
        return;
    }

    sid_coda_tratto2(delta_t, 0, 0, maincpu_clk, !sound_calls[coda_sid_indice]->chip_enabled);
}



static int sound_coda_rigioca(int16_t *dove, int cap, int forza)
{
    int soc = snddata.sound_output_channels, scc = snddata.sound_chip_channels;
    int scritti = 0;

    for (;;) {
        int tipo = 0, nr = 0, n = 0, zero = 0, pronto;
        CLOCK delta = 0, clk = 0;
        uint8_t addr = 0, val = 0;

        pronto = sid_coda_rigioco_evento(&tipo, &delta, &clk, &nr, &n, &zero, &addr, &val);
        if (pronto < 0) {
            break;
        }
        if (tipo == 0) {
            int totale, m, i;
            int16_t *p;

            if (!pronto) {
                if (!forza) {
                    break;
                }
                sid_coda_rigioco_core1();
                continue;
            }
            totale = coda_nativo == 0 ? nr : n;
            m = totale - coda_tratto_fatti;
            if (m > cap - scritti) {
                m = cap - scritti;
            }
            if (m < 0) {
                m = 0;
            }
            p = dove + (size_t)scritti * soc;
            if (coda_nativo == 1 && m == 0) {



                CLOCK d = delta;
                sound_coda_orologio = clk;
                sound_coda_rigioco = 1;
                sound_calls[coda_nativo]->calculate_samples(snddata.psid, p, 0, soc, scc, &d);
                sound_coda_rigioco = 0;
            }
            if (m > 0) {
                if (coda_nativo == 0) {

                    int s = n - coda_tratto_fatti;
                    for (i = 0; i < m; i++) {
                        memcpy(p + (size_t)i * soc, coda_vic + (size_t)((coda_vic_leggi + i) % coda_vic_cap) * soc,
                               (size_t)soc * sizeof(int16_t));
                    }
                    coda_vic_leggi = (coda_vic_leggi + m) % coda_vic_cap;
                    coda_vic_attesa -= m;
                    if (sound_chip_separati && soc == 2) {


                        for (i = 0; i < m; i++) {
                            p[i * 2 + 1] = 0;
                        }
                    }
                    if (s > m) {
                        s = m;
                    }
                    if (s > 0) {
                        int16_t *t = sound_sid_spazio(s * soc);
                        int r = sid_coda_mescola(snddata.psid, t, s, soc, scc);
                        if (r != s) {
                            sid_coda_errori++;
                        }
                        if (sound_chip_separati && soc == 2) {

                            for (i = 0; i < r; i++) {
                                p[i * 2 + 1] = t[i * 2 + 1];
                            }
                        } else {
                        for (i = 0; i < r * soc; i++) {
                            p[i] = sound_audio_mix(p[i], t[i]);
                        }
                        }
                    }
                } else {

                    CLOCK d = delta;
                    if (sid_coda_mescola(snddata.psid, p, m, soc, scc) != m) {
                        sid_coda_errori++;
                    }
                    if (zero) {
                        memset(p, 0, (size_t)m * soc * sizeof(int16_t));
                    }
                    sound_coda_orologio = clk;
                    sound_coda_rigioco = 1;
                    if (sound_chip_separati && soc == 2) {

                        sound_chip_a_sinistra(sound_calls[coda_nativo], snddata.psid, p, m, soc, scc, &d);
                    } else {
                    sound_calls[coda_nativo]->calculate_samples(snddata.psid, p, m, soc, scc, &d);
                    }
                    sound_coda_rigioco = 0;
                }
                sound_accanto_calcola(snddata.psid, p, m, soc, scc);
                if (amp < 4096) {
                    if (amp) {
                        for (i = 0; i < m * soc; i++) {
                            p[i] = p[i] * amp / 4096;
                        }
                    } else {
                        memset(p, 0, (size_t)m * soc * sizeof(int16_t));
                    }
                }
                scritti += m;
                coda_tratto_fatti += m;
            }
            if (coda_tratto_fatti >= totale) {
                coda_tratto_fatti = 0;
                sound_coda_rigiocati++;
                sid_coda_rigioco_avanti();
                continue;
            }
            break;
        }
        if (tipo == 2) {
            sound_machine_store(snddata.psid[0], (uint16_t)(((unsigned int)coda_nativo << 5) | addr), val);
        } else if (tipo == 3 || tipo == 4) {
            if (sound_coda_pet != NULL) {
                sound_coda_pet(tipo, val, clk);
            }
        } else if (tipo == 5) {
            sound_accanto_fatto(nr, addr, val);
        }
        sid_coda_rigioco_avanti();
    }
    return scritti;
}


static void sound_coda_rigioca_buffer(int forza)
{
    if (snddata.buffer != NULL && snddata.bufptr < snddata.bufsize) {
        snddata.bufptr += sound_coda_rigioca(snddata.buffer + snddata.bufptr * snddata.sound_output_channels,
                                             snddata.bufsize - snddata.bufptr, forza);
    }
}



static void sound_coda_a_perdere(void)
{
    int cap = snddata.bufsize > 0 ? snddata.bufsize : 4096;
    int soc = snddata.sound_output_channels > 0 ? snddata.sound_output_channels : 2;

    if (!sid_coda_rigioco_resta()) {
        return;
    }
    if (coda_scarto == NULL || coda_scarto_n < cap * soc) {
        lib_free(coda_scarto);
        coda_scarto = lib_malloc((size_t)cap * soc * sizeof(int16_t));
        coda_scarto_n = cap * soc;
    }
    while (sid_coda_rigioco_resta()) {
        sid_coda_errori++;
        sound_coda_rigioca(coda_scarto, cap, 1);
    }
}


extern int sid_coda_campioni_pronti(void);
extern int sid_coda_accanto_prossimo(int *manca, int *chip, uint8_t *addr, uint8_t *val);
extern void sid_coda_accanto_avanti(void);
extern void sid_coda_accanto_metti(int chip, uint8_t addr, uint8_t val);
static void sound_coda_raccogli(void);

static int sound_accanto_mescola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc)
{
    int fatti = 0;

    for (;;) {
        int manca = 0, chip = 0, n = 0, vuoi;
        uint8_t addr = 0, val = 0;

        const int pronti = sid_coda_campioni_pronti();
        const int stato = sid_coda_accanto_prossimo(&manca, &chip, &addr, &val);

        vuoi = pronti < nr - fatti ? pronti : nr - fatti;
        if (stato == 1 && manca < vuoi) {
            vuoi = manca;
        }
        if (vuoi > 0) {
            n = sid_coda_mescola(psid, pbuf + (size_t)fatti * soc, vuoi, soc, scc);
            if (n > 0) {
                sound_accanto_calcola(psid, pbuf + (size_t)fatti * soc, n, soc, scc);
                fatti += n;
            }
        }
        if (stato != 1 || n < manca) {
            return fatti;
        }
        sound_accanto_fatto(chip, addr, val);
        sid_coda_accanto_avanti();
    }
}


static void sound_accanto_svuota(void)
{
    int manca, chip;
    uint8_t addr, val;

    while (sid_coda_accanto_prossimo(&manca, &chip, &addr, &val) == 1) {
        sound_accanto_fatto(chip, addr, val);
        sid_coda_accanto_avanti();
    }
}


void sound_coda_rigioca_urgente(void);
void sound_coda_rigioca_urgente(void)
{
    if (coda_nativo < 0) {
        sound_coda_raccogli();
        sound_accanto_svuota();
        return;
    }
    sound_coda_rigioca_buffer(1);
    sound_coda_a_perdere();
}


static void sound_coda_avvia(void)
{
    coda_sid_indice = coda_modo_sid;
    coda_nativo = coda_modo_nativo;
    coda_tratto_fatti = 0;
    coda_vic_leggi = 0;
    coda_vic_attesa = 0;
    if (coda_nativo >= 0) {
        sound_coda_chip = machine_class == VICE_MACHINE_PET ? "PET"
                          : machine_class == VICE_MACHINE_PLUS4 ? "TED" : "VIC";
    }
    sid_coda_modo_nativo(coda_nativo >= 0);
    sid_coda_avvia(snddata.psid, snddata.sound_chip_channels);
    sound_coda_differita = coda_nativo == 1;
}




static int sound_coda_si_puo(void)
{
    if (!cycle_based || !snddata.playdev || !snddata.buffer) {
        return 0;
    }
    if (warp_mode_enabled) {
        return 0;
    }

    if (!sound_coda_trova_modo(&coda_modo_sid, &coda_modo_nativo)) {
        return 0;
    }
    if (sid_coda_accesa && (coda_modo_sid != coda_sid_indice || coda_modo_nativo != coda_nativo)) {
        return 0;
    }
    if (coda_modo_nativo == 0 && !sound_coda_vic_pronto()) {
        return 0;
    }
    return sid_coda_possibile(snddata.psid, snddata.sound_chip_channels);
}









static sound_chip_t *coda_fianco_chip = NULL;
static int (*coda_fianco_mescola)(int16_t *pbuf, int nr, int soc) = NULL;
static void (*coda_fianco_avviso)(int accesa) = NULL;

void sound_coda_fianco_registra(sound_chip_t *chip, int (*mescola)(int16_t *pbuf, int nr, int soc), void (*avviso)(int accesa))
{
    coda_fianco_chip = chip;
    coda_fianco_mescola = mescola;
    coda_fianco_avviso = avviso;
}

static int sound_354_mescola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc)
{
    int n = sound_accanto_mescola(psid, pbuf, nr, soc, scc);

    if (n > 0 && coda_nativo < 0 && coda_fianco_mescola != NULL) {
        coda_fianco_mescola(pbuf, n, soc);
    }
    return n;
}

static void sound_354_spegni(void)
{
    sid_coda_spegni();
    if (coda_fianco_avviso != NULL) {
        coda_fianco_avviso(0);
    }
}

static void sound_354_avvia(void)
{
    sound_coda_avvia();
    accanto_ora = snddata.lastclk;
    accanto_resto = 0.0;
    if (coda_fianco_avviso != NULL && coda_nativo < 0) {
        coda_fianco_avviso(1);
    }
}

static int sound_354_si_puo(void)
{
    int r = sound_coda_si_puo();

    if (!r && !sid_coda_accesa && coda_fianco_chip != NULL && coda_fianco_chip->chip_enabled && coda_fianco_avviso != NULL) {
        coda_fianco_chip->chip_enabled = 0;
        r = sound_coda_si_puo();
        coda_fianco_chip->chip_enabled = 1;
    }
    return r;
}

#define sid_coda_mescola(psid, pbuf, nr, soc, scc) sound_354_mescola(psid, pbuf, nr, soc, scc)
#define sid_coda_spegni() sound_354_spegni()
#define sound_coda_avvia() sound_354_avvia()
#define sound_coda_si_puo() sound_354_si_puo()



static void sound_coda_raccogli(void)
{
    int i, nr;
    int16_t *bufferptr;

    if (coda_nativo >= 0) {
        sound_coda_rigioca_buffer(0);
        return;
    }
    if (snddata.bufptr >= snddata.bufsize) {
        return;
    }
    bufferptr = snddata.buffer + snddata.bufptr * snddata.sound_output_channels;
    nr = sid_coda_mescola(snddata.psid, bufferptr, snddata.bufsize - snddata.bufptr,
                          snddata.sound_output_channels, snddata.sound_chip_channels);
    if (nr <= 0) {
        return;
    }
    if (amp < 4096) {
        if (amp) {
            for (i = 0; i < (nr * snddata.sound_output_channels); i++) {
                bufferptr[i] = bufferptr[i] * amp / 4096;
            }
        } else {
            memset(bufferptr, 0, nr * snddata.sound_output_channels * sizeof(int16_t));
        }
    }
    snddata.bufptr += nr;
}

void sound_coda_ferma(void)
{
    if (!sid_coda_accesa) {
        return;
    }
    sound_coda_differita = 0;
    sid_coda_chiudi();
    if (snddata.buffer != NULL) {
        sound_coda_raccogli();
    }
    if (coda_nativo >= 0) {
        sound_coda_a_perdere();
    } else {
        sound_accanto_svuota();
    }
    sid_coda_spegni();
}

#endif

#ifdef RASPI_COMPILE









#define SOUND_CODA_PASSO 2048
void sound_coda_riga(void)
{
    CLOCK fino, delta_t;

    if (!sid_coda_accesa || coda_nativo >= 0 || !playback_enabled || !snddata.playdev || !cycle_based) {
        return;
    }
    if ((sound_emulation_enabled_on_warp == 0) && warp_mode_enabled) {
        return;
    }
    if (maincpu_clk < 2) {
        return;
    }
    fino = maincpu_clk - 2;
    if (fino <= snddata.lastclk) {
        return;
    }
    delta_t = fino - snddata.lastclk;
    if (delta_t < SOUND_CODA_PASSO || delta_t > (CLOCK)0x7fffffff) {
        return;
    }
    sid_coda_tratto(cicli_ai_sid(delta_t));
    snddata.lastclk = fino;
}
#endif

static int sound_run_sound(void)
{
    int nr = 0;
    int i;
    CLOCK delta_t = 0;
    int16_t *bufferptr;

    if (!playback_enabled) {
        return 1;
    }

    if (!snddata.playdev) {
        i = sound_open();
        if (i) {
            return i;
        }
    }

    /* if "disable sound emulation on warp" is enabled, exit */
    if ((sound_emulation_enabled_on_warp == 0) && warp_mode_enabled) {
        snddata.lastclk = maincpu_clk;
        return 0;
    }

    /* Handling of cycle based sound engines. */
    if (cycle_based) {
        delta_t = maincpu_clk - snddata.lastclk;
#ifdef RASPI_COMPILE
        if (delta_t <= (CLOCK)0x7fffffff) {
            delta_t = cicli_ai_sid(delta_t);
        }
        if (sid_coda_accesa) {


            if (delta_t <= (CLOCK)0x7fffffff) {
                if (coda_nativo >= 0) {
                    sound_coda_tratto_nativo(delta_t);
                } else {
                    sid_coda_tratto(delta_t);
                }
                snddata.lastclk = maincpu_clk;
                return 0;
            }





            sound_coda_ferma();
        }
#endif
        bufferptr = snddata.buffer + snddata.bufptr * snddata.sound_output_channels;
        nr = sound_machine_calculate_samples(snddata.psid,
                                             bufferptr,
                                             snddata.bufsize - snddata.bufptr,
                                             snddata.sound_output_channels,
                                             snddata.sound_chip_channels,
                                             &delta_t);
        if (delta_t && !archdep_is_exiting()) {
#if 0
            sound_error_log_only("Sound buffer overflow (cycle based)");
            return -1;
#else
            if (overflow_warning_count < 25) {
                log_warning(sound_log, "%s", "Sound buffer overflow (cycle based)");
                overflow_warning_count++;
            } else {
                if (overflow_warning_count == 25) {
                    log_warning(sound_log, "Buffer overflow warning repeated 25 times, will now be ignored");
                    overflow_warning_count++;
                }
            }
#endif
        }
     } else {
         /* Handling of sample based sound engines. */
         nr = (int)((SOUNDCLK_CONSTANT(maincpu_clk) - snddata.fclk)
                    / snddata.clkstep);
         if (!nr) {
             return 0;
         }
         if (nr > snddata.bufsize - snddata.bufptr) {
             nr = snddata.bufsize - snddata.bufptr;
         }
         bufferptr = snddata.buffer + snddata.bufptr * snddata.sound_output_channels;
         sound_machine_calculate_samples(snddata.psid,
                                         bufferptr,
                                         nr,
                                         snddata.sound_output_channels,
                                         snddata.sound_chip_channels,
                                         &delta_t);
         snddata.fclk += nr * snddata.clkstep;
     }

     if (amp < 4096) {
         if (amp) {
             for (i = 0; i < (nr * snddata.sound_output_channels); i++) {
                 bufferptr[i] = bufferptr[i] * amp / 4096;
             }
         } else {
             memset(bufferptr, 0, nr * snddata.sound_output_channels * sizeof(int16_t));
         }
     }

    snddata.bufptr += nr;
    snddata.lastclk = maincpu_clk;

    return 0;
}

/* reset sid */
void sound_reset(void)
{
    int c;

#ifdef RASPI_COMPILE
    sound_coda_ferma();
#endif
    snddata.fclk = SOUNDCLK_CONSTANT(maincpu_clk);
    snddata.wclk = maincpu_clk;
    snddata.lastclk = maincpu_clk;
    snddata.bufptr = 0;         /* ugly hack! */
    for (c = 0; c < snddata.sound_chip_channels; c++) {
        if (snddata.psid[c]) {
            sound_machine_reset(snddata.psid[c], maincpu_clk);
        }
    }
}

/* flush all generated samples from buffer to sounddevice. */
bool sound_flush(void)
{
    int c, i, nr, space;

    /*
     * It's possible when changing settings via UI to end up
     * flushing sound on the ui thread, which is a problem
     * because it will 'yield' the mainlock during the flush.
     *
     * The 'yield' mechanism is build to only work when the
     * the vice thread is yielding to the ui thread, so the
     * result is that the ui thread hangs forever.
     */

    /* clang 15 warns the goto is never executed when compiling the headless
     * or SDL UIs */
#if defined(USE_GTK3UI)
    if (!mainlock_is_vice_thread()) {
        goto done;
    }
#endif

    if (!playback_enabled) {
        if (sdev_open) {
            sound_close();
        }
        goto done;
    }

    if (sound_state_changed) {
        if (sdev_open) {
            sound_close();
        }
        sound_state_changed = FALSE;
    }

    if (sound_playdev_reopen) {
        if (sdev_open) {
            sounddev_close(&snddata.playdev);
        }
        sound_playdev_reopen = FALSE;
    }

    if (sound_run_sound()) {
        goto done;
    }

#ifdef RASPI_COMPILE


    if (sid_coda_accesa) {
        if (sid_state_changed || !sound_coda_si_puo()) {
            sound_coda_ferma();
        } else {
            sid_coda_controlla_ritardo();
            sound_coda_raccogli();
        }
    }
#endif

    if (sid_state_changed) {
        if (sid_init() != 0) {
            goto done;
        }
        sid_state_changed = FALSE;
    }

    if (warp_mode_enabled && snddata.recdev == NULL) {
        snddata.bufptr = 0;
        goto done;
    }

    /* Discard audio while low-speed playback is suspended. */
    if (sound_not_sensible_speed_to_play()) {
        sound_suspend();
        snddata.bufptr = 0;
        goto done;
    }

#ifdef RASPI_COMPILE
    if (!sid_coda_accesa && sound_coda_si_puo()) {
        sound_coda_avvia();
    }
#endif
    sound_resume();

#if 0
    /* FIXME: This code does not make sense - whatever it is trying to do does
              not work at all:
       - ONLY the "dump" device even has a "flush" method registered
       - this is called every frame, which makes the "dump" device flood the log
         with useless data
       - even if other drivers had a "flush" method, calling this complex string
         constructing function every frame seems like a really bad idea.
    */
    if (snddata.playdev->flush) {
        char *state;
        /* dumps the state of the sound emulator - this seems to be ReSID always -
           into a string(!). This function usually is used for the monitor
           io command */
        state = sound_machine_dump_state(snddata.psid[0]);
        /* calls the "flush" method of the sound output driver with said string
           as argument. the "dump" device would now output this string to the
           sound log (vicesound.sid) */
        i = snddata.playdev->flush(state);
        lib_free(state);
        if (i) {
            sound_error("cannot flush.");
            goto done;
        }
    }
#endif

    /* Calculate the number of samples to flush - whole fragments. */
    nr = snddata.bufptr - snddata.bufptr % snddata.fragsize;
    if (!nr) {
        goto done;
    }

    /*
     * At this point we have to block until we have written at least one fragment.
     *
     * The 'push against the audio device' sync method depends on this.
     */

#ifdef RASPI_COMPILE


    tick_t attesa_inizio = tick_now();
    static int attesa_gia_detta = 0;




    static int audio_fermo = 0;
#endif

    while (!warp_mode_enabled) {

        if (snddata.playdev->bufferspace) {
            space = snddata.playdev->bufferspace();
        } else {
            /* We are using a blocking driver like simple pulse - write everything we have. */
            space = nr;
        }

        space -= space % snddata.fragsize;

        if (space) {
            if (nr > space) {
                /* Write as much as we can */
                nr = space;
            }

            mainlock_yield_begin();

            /* Flush buffer, all channels are already mixed into it. */
            if (snddata.playdev->write(snddata.buffer, nr * snddata.sound_output_channels)) {
                sound_error("write to sound device failed.");

                mainlock_yield_end();
                goto done;
            }

            if (snddata.recdev) {
                if (snddata.recdev->write(snddata.buffer, nr * snddata.sound_output_channels)) {
                    sound_error("write to sound device failed.");

                    mainlock_yield_end();
                    goto done;
                }
            }

            /* Successful write to audio device, exit loop. */
            mainlock_yield_end();
#ifdef RASPI_COMPILE

            audio_fermo = 0;
#endif
            break;
        }

        /* We can't write yet, try again after a minimal sleep. */
        mainlock_yield_and_sleep(tick_per_second() / 1000);

#ifdef RASPI_COMPILE











        circle_yield();













        if (audio_fermo) {
            break;
        }
        if (tick_now_delta(attesa_inizio) > tick_per_second() / 10) {
            audio_fermo = 1;
            if (!attesa_gia_detta) {


                attesa_gia_detta = 1;
                log_warning(sound_log,
                            "sound device not draining: dropping audio "
                            "instead of blocking the machine");
            }
            break;
        }
#endif
    }

    snddata.bufptr -= nr;

    /*
     * Move any incomplete fragments back to the start of the sample buffer
     */

    for (c = 0; c < snddata.sound_output_channels; c++) {
        snddata.lastsample[c] = snddata.buffer[(nr - 1) * snddata.sound_output_channels + c];
        for (i = 0; i < snddata.bufptr; i++) {
            snddata.buffer[i * snddata.sound_output_channels + c] =
                snddata.buffer[(i + nr) * snddata.sound_output_channels + c];
        }
    }

done:

    /* Use the host clock to pace emulation while low-speed playback is muted. */
    if (sound_not_sensible_speed_to_play()) {
        return true;
    }

    /*
     * If the sound device is not a timing source, then we need
     * the host to sleep to sync time with the emulator.
     */

    return !sound_is_timing_source;
}

/* suspend sid (eg. before pause) */
void sound_suspend(void)
{
    if (!snddata.playdev) {
        return;
    }

    if (snddata.playdev->write && !snddata.issuspended
        && snddata.playdev->need_attenuation) {
        /* fill buffer, but avoid overwriting */
        if (!snddata.playdev->bufferspace
            || snddata.playdev->bufferspace() >= snddata.fragsize) {
            fill_buffer(snddata.fragsize, -1);
        } else {
            log_warning(sound_log, "Buffer full during suspend");
        }
        /* fill_buffer() can call sound_close() */
        if (!snddata.playdev) {
            return;
        }
    }

    if (snddata.playdev->suspend && !snddata.issuspended) {
        if (snddata.playdev->suspend()) {
            return;
        }
    }
    snddata.issuspended = 1;
}

/* resume sid */
void sound_resume(void)
{
    if (!snddata.playdev) {
        return;
    }

    /* Keep playback suspended if emu speed is too slow or too fast. */
    if (sound_not_sensible_speed_to_play()) {
        return;
    }

    if (snddata.issuspended) {
        if (snddata.playdev->resume) {
            snddata.issuspended = snddata.playdev->resume();
        } else {
            snddata.issuspended = 0;
        }

        if (snddata.playdev->write && !snddata.issuspended
            && snddata.playdev->need_attenuation) {
            fill_buffer(snddata.fragsize, 1);
        }
    }
}

#ifdef RASPI_COMPILE


extern long bmc_cicli_del_suono(long cicli, long quadro) __attribute__((weak));
#define CICLI_DEL_SUONO(c, q) (bmc_cicli_del_suono != NULL ? bmc_cicli_del_suono((long)(c), (long)(q)) : (long)(c))
#else
#define CICLI_DEL_SUONO(c, q) (c)
#endif

/* set PAL/NTSC clock speed */
void sound_set_machine_parameter(long clock_rate, long ticks_per_frame)
{
    sid_state_changed = TRUE;

    cycles_per_sec = (unsigned int)CICLI_DEL_SUONO(clock_rate, ticks_per_frame);
    cycles_per_rfsh = (unsigned int)ticks_per_frame;
    rfsh_per_sec = (1.0 / ((double)cycles_per_rfsh / (double)cycles_per_sec));
}

/* initialize sid at program start -time */
void sound_init(unsigned int clock_rate, unsigned int ticks_per_frame)
{
    char *devlist, *tmplist;
    int i;

    sound_log = log_open("Sound");

    sound_state_changed = FALSE;
    sid_state_changed = FALSE;

    cycles_per_sec = (unsigned int)CICLI_DEL_SUONO(clock_rate, ticks_per_frame);
    cycles_per_rfsh = ticks_per_frame;
    rfsh_per_sec = (1.0 / ((double)cycles_per_rfsh / (double)cycles_per_sec));

    devlist = lib_strdup("");

    for (i = 0; sound_register_devices[i].name; i++) {
        sound_register_devices[i].init();
        tmplist = lib_msprintf("%s %s", devlist, sound_register_devices[i].name);
        lib_free(devlist);
        devlist = tmplist;
    }

    log_message(sound_log, "Available sound devices:%s", devlist);

    lib_free(devlist);

    archdep_sound_enable_default_device_tracking();
}

long sound_sample_position(void)
{
    return (snddata.clkstep == 0)
           ? 0 : (long)((SOUNDCLK_CONSTANT(maincpu_clk) - snddata.fclk)
                        / snddata.clkstep);
}

/* dump the state of the sound chip to the monitor

   NOTE: for some reason this function is only used for SID?
 */
int sound_dump(int chipno)
{
    DBG(("sound_dump chipno:%d", chipno));
#ifdef RASPI_COMPILE
    sound_coda_ferma();
#endif
    if (chipno >= snddata.sound_chip_channels) {
        return -1;
    }
    mon_out("%s\n", sound_machine_dump_state(snddata.psid[chipno]));
    return 0;
}

#ifdef RASPI_COMPILE

int sound_coda_accanto_scrivi(uint16_t chip, int tratto, uint8_t addr, uint8_t val)
{
    if (tratto ? !sound_coda_accanto_tratto(chip) : (!sid_coda_accesa || !accanto_si[chip >> 5])) {
        return 0;
    }
    sid_coda_accanto_metti(chip >> 5, addr, val);
    return 1;
}


int sound_coda_accanto_tratto(uint16_t chip)
{
    return sid_coda_accesa && accanto_si[chip >> 5] && !sound_run_sound() && sid_coda_accesa;
}
#endif

int sound_read(uint16_t addr, int chipno)
{
    if (sound_run_sound()) {
        return -1;
    }

    if (chipno >= snddata.sound_chip_channels) {
        return -1;
    }

#ifdef RASPI_COMPILE
    if (sid_coda_accesa) {
        if (coda_nativo == 0 && (addr >> 5) == 0) {

            return sound_machine_read(snddata.psid[chipno], addr);
        }
        if ((int)(addr >> 5) == coda_sid_indice) {

            int letto;
            sid_coda_in_pari(chipno);
            letto = sound_machine_read(snddata.psid[chipno], addr);
            sid_coda_lascia_chip(chipno);
            return letto;
        }
        if (accanto_si[addr >> 5] == 2) {
            return sound_machine_read(snddata.psid[chipno], addr);
        }
        sound_coda_ferma();
    }
#endif

    return sound_machine_read(snddata.psid[chipno], addr);
}

void sound_store(uint16_t addr, uint8_t val, int chipno)
{
    int i;

    if (sound_run_sound()) {
        return;
    }

    if (chipno >= snddata.sound_chip_channels) {
        return;
    }

#ifdef RASPI_COMPILE
    if (sid_coda_accesa) {
        if ((int)(addr >> 5) == coda_sid_indice) {

            sid_coda_scrivi(chipno, (uint8_t)(addr & 0x1f), val);
            goto scritto;
        }
        if ((int)(addr >> 5) == coda_nativo) {
            if (coda_nativo == 0) {
                goto diretta;
            }

            sid_coda_nativo_scrivi((uint8_t)(addr & 0x1f), val);
            goto scritto;
        }
        if (accanto_si[addr >> 5] && accanto_rigioca[addr >> 5] == NULL) {
            sid_coda_accanto_metti(addr >> 5, (uint8_t)(addr & 0x1f), val);
            goto scritto;
        }
        sound_coda_ferma();
    }
diretta:
#endif
    /* perform the actual write to the sound chip */
    sound_machine_store(snddata.psid[chipno], addr, val);
#ifdef RASPI_COMPILE
scritto:
#endif

    /* now check if we have a "dump" method (which dumps the details of the
       write access to a file), and if so, call it */
    if (!snddata.playdev->dump) {
        return;
    }

    i = snddata.playdev->dump(addr, val, maincpu_clk - snddata.wclk);

    snddata.wclk = maincpu_clk;

    if (i) {
        sound_error("store to sounddevice failed.");
    }
}


void sound_set_relative_speed(int value)
{
    double natural_fps;
    double new_percent;

    if (value < 0) {
        natural_fps = (double)machine_get_cycles_per_second() / machine_get_cycles_per_frame();
        new_percent = 100.0 * (double)(0 - value) / natural_fps;
    } else {
        new_percent = value;
    }

    /* printf("sound new percent: %f\n", new_percent); */

    if (new_percent != speed_percent) {
        sid_state_changed = TRUE;
        speed_percent = new_percent;
    }
}

void sound_set_warp_mode(int value)
{
    warp_mode_enabled = value;

    if (value) {
        sound_suspend();
    } else {
        sound_resume();
    }
}

void sound_snapshot_prepare(void)
{
#ifdef RASPI_COMPILE
    sound_coda_ferma();
#endif
    /* Update lastclk.  */
    sound_run_sound();
}

void sound_snapshot_finish(void)
{
    snddata.lastclk = maincpu_clk;
}

void sound_dac_init(sound_dac_t *dac, int speed)
{
    /* 20 dB/Decade high pass filter, cutoff at 5 Hz. For DC offset filtering. */
    dac->alpha = (float)(0.0318309886 / (0.0318309886 + 1.0 / (float)speed));
    dac->value = 0;
    dac->output = 0.0;
}

/* FIXME: this should use bandlimited step synthesis. Sadly, VICE does not
 * have an easy-to-use infrastructure for blep generation. We should write
 * this code. */
#ifdef SOUND_SYSTEM_FLOAT
/* FIXME */
int sound_dac_calculate_samples(sound_dac_t *dac, float *pbuf, int value, int nr)
{
    int i;
    int off = 0;
    float sample;

    /* A simple high pass digital filter is employed here to get rid of the DC offset,
       which would cause distortion when mixed with other signal. This filter is formed
       on the actual hardware by the combination of output decoupling capacitor and load
       resistance.
    */
    if (nr) {
        dac->output = dac->alpha * (dac->output + (float)(value - dac->value));
        dac->value = value;

        if (!(int)dac->output) {
            return nr;
        }

        sample = (int)dac->output / 32767.0;

        pbuf[off] = sample;
        off ++;
    }

    for (i = 1; i < nr; i++) {
        dac->output *= dac->alpha;
        sample = (int)dac->output / 32767.0;
        pbuf[off] = sample;
        off ++;
    }
    return nr;
}
#else
int sound_dac_calculate_samples(sound_dac_t *dac, int16_t *pbuf, int value, int nr, int soc, int cs)
{
    int i, sample;
    int off = 0;
    /* A simple high pass digital filter is employed here to get rid of the DC offset,
       which would cause distortion when mixed with other signal. This filter is formed
       on the actual hardware by the combination of output decoupling capacitor and load
       resistance.
    */
    if (nr) {
        dac->output = dac->alpha * (dac->output + (float)(value - dac->value));
        dac->value = value;
        sample = (int)dac->output;
        if (!sample) {
            return nr;
        }
        if (cs == SOUND_CHANNEL_1 || cs == SOUND_CHANNELS_1_AND_2) {
            pbuf[off] = sound_audio_mix(pbuf[off], sample);
        }
        if (cs == SOUND_CHANNEL_2 || cs == SOUND_CHANNELS_1_AND_2) {
            pbuf[off + 1] = sound_audio_mix(pbuf[off + 1], sample);
        }
        off += soc;
    }

    for (i = 1; i < nr; i++) {
        dac->output *= dac->alpha;
        sample = (int)dac->output;
        if (cs == SOUND_CHANNEL_1 || cs == SOUND_CHANNELS_1_AND_2) {
            pbuf[off] = sound_audio_mix(pbuf[off], sample);
        }
        if (cs == SOUND_CHANNEL_2 || cs == SOUND_CHANNELS_1_AND_2) {
            pbuf[off + 1] = sound_audio_mix(pbuf[off + 1], sample);
        }
        off += soc;
    }
    return nr;
}
#endif

/* recording related functions, equivalent to screenshot_... */
void sound_stop_recording(void)
{
    resources_set_string("SoundRecordDeviceName", "");
}

int sound_is_recording(void)
{
    return (strlen(recorddevice_name) > 0);
}
