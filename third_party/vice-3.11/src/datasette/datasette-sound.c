/*
 * datasette-sound.c - Sound of a cassette being played by the Datasette
 *
 * Written by
 *  Fabrizio Gennari <fabrizio.ge@tiscali.it>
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

#include "sound.h"
#include "datasette.h"
#include "datasette-sound.h"
#include "maincpu.h"
#include "log.h"

static sound_chip_t datasette_sound;

static CLOCK gap_circular_buffer[512];
static const int gap_circular_buffer_size =
    sizeof(gap_circular_buffer) / sizeof(gap_circular_buffer[0]);
static int gap_circular_buffer_start = 0;
static int gap_circular_buffer_end = 0;
static CLOCK sound_start_maincpu_clk;
static char datasette_halfwaves;

static signed char datasette_square_sign = 1;
static char last_was_split_in_two = 0;




#define NASTRO_MIXER_INTERO 90
static int guadagno[2][2] = {{-1, -1}, {-1, -1}};
static int verso = 0;
#define NASTRO_ATTESA_CAMPIONI 3

void datasette_sound_c64u_mixer(int scrive, int sx, int dx)
{
    guadagno[scrive & 1][0] = sx;
    guadagno[scrive & 1][1] = dx;
}

int datasette_sound_c64u_guarda(int scrive, int lato)
{
    return guadagno[scrive & 1][lato & 1];
}

static void impulso_in_coda(CLOCK gap);


void datasette_sound_c64u_scritto(CLOCK gap)
{
    if (guadagno[1][0] >= 0) {
        verso = 1;
        impulso_in_coda(gap);
    }
}

/* resources */
static void datasette_sound_flush_circular_buffer(void)
{
    datasette_sound.chip_enabled = 0;
    gap_circular_buffer_end = gap_circular_buffer_start;
}

void datasette_sound_set_halfwaves(char halfwaves)
{
    datasette_halfwaves = halfwaves;
}

void datasette_sound_add_to_circular_buffer(CLOCK gap)
{
    if (!datasette_sound_emulation && guadagno[0][0] < 0) {
        datasette_sound_flush_circular_buffer();
        return;
    }
    verso = 0;
    impulso_in_coda(gap);
}

static void impulso_in_coda(CLOCK gap)
{
    gap_circular_buffer[gap_circular_buffer_end] = gap;
    if (datasette_sound.chip_enabled == 0) {
        sound_start_maincpu_clk = maincpu_clk;
        datasette_sound.chip_enabled = 1;
    }
    gap_circular_buffer_end =
        (gap_circular_buffer_end + 1) % gap_circular_buffer_size;
    if (gap_circular_buffer_end == gap_circular_buffer_start) {
        gap_circular_buffer_start =
            (gap_circular_buffer_start + 1) % gap_circular_buffer_size;
    }
}

static CLOCK datasette_sound_remove_from_circular_buffer(
    CLOCK max_amount_to_remove, char divide_by_two, char *must_flip)
{
    CLOCK gap = 0;
    *must_flip = 0;
    if (gap_circular_buffer_end != gap_circular_buffer_start) {
        char try_again;
        do {
            try_again = 0;
            gap = gap_circular_buffer[gap_circular_buffer_start];
            if (divide_by_two && !last_was_split_in_two) {
                gap /= 2;
            }
            if (gap > max_amount_to_remove) {
                if (divide_by_two && !last_was_split_in_two) {
                    if (gap_circular_buffer_start == ((gap_circular_buffer_end + 1)
                        % gap_circular_buffer_size)) {
                        gap_circular_buffer_start = (gap_circular_buffer_start + 1)
                            % gap_circular_buffer_size;
                        try_again = 1;
                        continue;
                    }
                    gap_circular_buffer[gap_circular_buffer_start] -= gap;
                    gap_circular_buffer_start = gap_circular_buffer_start
                        ? gap_circular_buffer_start - 1
                        : gap_circular_buffer_size - 1;
                    gap_circular_buffer[gap_circular_buffer_start] = gap;
                    last_was_split_in_two = 1;
                }
                gap = max_amount_to_remove;
            } else {
                *must_flip = 1;
                last_was_split_in_two = 0;
            }
        } while (try_again);
        gap_circular_buffer[gap_circular_buffer_start] -= gap;
        if (!gap_circular_buffer[gap_circular_buffer_start]) {
            gap_circular_buffer_start = (gap_circular_buffer_start + 1)
                % gap_circular_buffer_size;
            if (gap_circular_buffer_end == gap_circular_buffer_start) {
                datasette_sound.chip_enabled = 0;
            }
        }
    }
    return gap;
}



















static int nastro_continua = 0;

static int datasette_sound_zeri_iniziali(CLOCK *cycles_to_be_consumed,
                                         double factor, int nr)
{
    static int detto = 0;
    int zeri = 0;
#ifdef RASPI_COMPILE
    const CLOCK ora = sound_coda_accanto_ora();

    if (sound_start_maincpu_clk > ora && sound_start_maincpu_clk - ora < 200000) {
        *cycles_to_be_consumed = 0;
        return nr;
    }
#else
    const CLOCK ora = maincpu_clk;
#endif

    if (sound_start_maincpu_clk <= ora) {
        CLOCK dall_accensione = ora - sound_start_maincpu_clk;
        if (dall_accensione < *cycles_to_be_consumed) {
            double quanti =
                (double)(*cycles_to_be_consumed - dall_accensione) / factor;
            zeri = quanti >= (double)nr ? nr : (int)quanti;
            *cycles_to_be_consumed = dall_accensione;
            if (nastro_continua && zeri <= NASTRO_ATTESA_CAMPIONI) {
                zeri = 0;
            }
        } else if (dall_accensione > *cycles_to_be_consumed && !detto) {


            detto = 1;
            log_message(LOG_DEFAULT, "Datasette sound: the tape started while "
                        "the sound was not computed (warp): the old start "
                        "cycle is not used (BMC64-NG)");
        }
    }
    sound_start_maincpu_clk = 0;
    return zeri;
}

#ifdef SOUND_SYSTEM_FLOAT
/* FIXME */
static int datasette_sound_machine_calculate_samples(sound_t **psid, float *pbuf, int nr, int scc, CLOCK *delta_t)
{
    int i = 0, j, num_samples;
    CLOCK cycles_to_be_consumed = *delta_t;
    double factor = (double)cycles_to_be_consumed / nr;
    char must_flip;

    if (sound_start_maincpu_clk) {
        int initial_zero_samples =
            datasette_sound_zeri_iniziali(&cycles_to_be_consumed, factor, nr);
        while (i < initial_zero_samples) {
            pbuf[i++] = 0.0;
        }
    }
    while (cycles_to_be_consumed) {
        CLOCK max_amount_to_consume = cycles_to_be_consumed;
        CLOCK cycles_to_consume_now =
            datasette_sound_remove_from_circular_buffer(max_amount_to_consume,
                (datasette_square_sign == 1) && !datasette_halfwaves, &must_flip);
        if (!cycles_to_consume_now) {
            break;
        }
        cycles_to_be_consumed -= cycles_to_consume_now;
        if (i < nr) {
            if (cycles_to_be_consumed == 0) {
                num_samples = nr - i;
            } else {
                num_samples = cycles_to_consume_now / factor;
                if (((i + num_samples) < (nr - 1))
                    && ((cycles_to_be_consumed * 1.0) / ((nr - i) - num_samples)) < factor) {
                    num_samples++;
                }
            }

            if (num_samples > nr - i) {
                num_samples = nr - i;
            }
            for (j = 0; j < num_samples; j++) {
                pbuf[i++] = (datasette_sound_emulation_volume * datasette_square_sign) / 32767.0;
            }
        }
        if (must_flip) {
            datasette_square_sign = -datasette_square_sign;
        }
    }
    while (i < nr) {
        pbuf[i++] = 0.0;
    }
    return nr;
}
#else










static inline void nastro_somma(int16_t *pbuf, int i, int soc)
{
    int campione = datasette_sound_emulation_volume * datasette_square_sign;

    if (guadagno[verso][0] >= 0) {
        const int sx = campione * guadagno[verso][0] / NASTRO_MIXER_INTERO, dx = campione * guadagno[verso][1] / NASTRO_MIXER_INTERO;

        if (soc == SOUND_OUTPUT_STEREO) {
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], sx);
            pbuf[i * 2 + 1] = sound_audio_mix(pbuf[i * 2 + 1], dx);
        } else {
            pbuf[i] = sound_audio_mix(pbuf[i], (sx + dx) / 2);
        }
        return;
    }
    switch (soc) {
        default:
        case SOUND_OUTPUT_MONO:
            pbuf[i] = sound_audio_mix(pbuf[i], campione);
            break;
        case SOUND_OUTPUT_STEREO:
            pbuf[i * 2] = sound_audio_mix(pbuf[i * 2], campione);
            pbuf[i * 2 + 1] = sound_audio_mix(pbuf[i * 2 + 1], campione);
            break;
    }
}

static int datasette_sound_machine_calculate_samples(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t)
{
    int i = 0, j, num_samples;
    CLOCK cycles_to_be_consumed = *delta_t;
    double factor = (double)cycles_to_be_consumed / nr;
    char must_flip;

    if (sound_start_maincpu_clk) {


        i = datasette_sound_zeri_iniziali(&cycles_to_be_consumed, factor, nr);
    }
    nastro_continua = 0;
    while (cycles_to_be_consumed) {
        CLOCK max_amount_to_consume = cycles_to_be_consumed;
        CLOCK cycles_to_consume_now =
            datasette_sound_remove_from_circular_buffer(max_amount_to_consume,
                (datasette_square_sign == 1) && !datasette_halfwaves, &must_flip);
        if (!cycles_to_consume_now) {
            break;
        }
        cycles_to_be_consumed -= cycles_to_consume_now;
        if (i < nr) {
            if (cycles_to_be_consumed == 0) {
                num_samples = nr - i;
            } else {
                num_samples = cycles_to_consume_now / factor;
                if (((i + num_samples) < (nr - 1))
                    && ((cycles_to_be_consumed * 1.0) / ((nr - i) - num_samples)) < factor) {
                    num_samples++;
                }
            }

            if (num_samples > nr - i) {
                num_samples = nr - i;
            }
            for (j = 0; j < num_samples; j++, i++) {
                nastro_somma(pbuf, i, soc);
            }
        }
        if (must_flip) {
            datasette_square_sign = -datasette_square_sign;
        }
    }



    if (cycles_to_be_consumed && i < nr && nr - i <= NASTRO_ATTESA_CAMPIONI && !datasette_sound.chip_enabled) {
        for (; i < nr; i++) {
            nastro_somma(pbuf, i, soc);
        }
        nastro_continua = 1;
    } else if (i >= nr && !datasette_sound.chip_enabled) {
        nastro_continua = 1;
    }

    return nr;
}
#endif

static int datasette_sound_machine_cycle_based(void)
{
    return 0;
}

static int datasette_sound_machine_channels(void)
{
    return 1;
}

#ifdef SOUND_SYSTEM_FLOAT
/* stereo mixing placement of the Datasette sound */
static sound_chip_mixing_spec_t datasette_sound_mixing_spec[SOUND_CHIP_CHANNELS_MAX] = {
    {
        100, /* left channel volume % in case of stereo output, default output to both */
        100  /* right channel volume % in case of stereo output, default output to both */
    }
};
#endif

/* Datasette sound 'chip', emulates the sound of a tape in the datasette */
static sound_chip_t datasette_sound = {
    NULL,                                      /* NO sound chip open function */
    NULL,                                      /* NO sound chip init function */
    NULL,                                      /* NO sound chip close function */
    datasette_sound_machine_calculate_samples, /* sound chip calculate samples function */
    NULL,                                      /* NO sound chip store function */
    NULL,                                      /* NO sound chip read function */
    NULL,                                      /* NO sound chip reset function */
    datasette_sound_machine_cycle_based,       /* sound chip 'is_cycle_based()' function, chip is NOT cycle based */
    datasette_sound_machine_channels,          /* sound chip 'get_amount_of_channels()' function, sound chip has 1 channel */
#ifdef SOUND_SYSTEM_FLOAT
    datasette_sound_mixing_spec,               /* stereo mixing placement specs */
#endif
    0                                          /* sound chip enabled flag, toggled upon device (de-)activation */
};

void datasette_sound_init(void)
{
    uint16_t chip = sound_chip_register(&datasette_sound);

#ifdef RASPI_COMPILE


    sound_coda_accanto_registra(chip, NULL, 0);
#else
    (void)chip;
#endif
}
