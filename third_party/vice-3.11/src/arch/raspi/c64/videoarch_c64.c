/*
 * videoarch_c64.c
 *
 * Written by
 *  Randy Rossi <randy.rossi@gmail.com>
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

#include "videoarch_c64.h"

#include "emux_api.h"
#include "resources.h"
#include "c64/c64.h"
#include "c64/c64mem.h"
#include "circle.h"
#include "machine.h"
#include "vicii.h"

static unsigned int vice_color_palette[] = {
    0x00, 0x00, 0x00, 0xFD, 0xFE, 0xFC, 0xBE, 0x1A, 0x24, 0x30, 0xE6, 0xC6,
    0xB4, 0x1A, 0xE2, 0x1F, 0xD2, 0x1E, 0x21, 0x1B, 0xAE, 0xDF, 0xF6, 0x0A,
    0xB8, 0x41, 0x04, 0x6A, 0x33, 0x04, 0xFE, 0x4A, 0x57, 0x42, 0x45, 0x40,
    0x70, 0x74, 0x6F, 0x59, 0xFE, 0x59, 0x5F, 0x53, 0xFE, 0xA4, 0xA7, 0xA2,
};

static unsigned int pepto_pal_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x68, 0x37, 0x2B, 0x70, 0xA4, 0xB2,
    0x6F, 0x3D, 0x86, 0x58, 0x8D, 0x43, 0x35, 0x28, 0x79, 0xB8, 0xC7, 0x6F,
    0x6F, 0x4F, 0x25, 0x43, 0x39, 0x00, 0x9A, 0x67, 0x59, 0x44, 0x44, 0x44,
    0x6C, 0x6C, 0x6C, 0x9A, 0xD2, 0x84, 0x6C, 0x5E, 0xB5, 0x95, 0x95, 0x95,
};

static unsigned int pepto_palold_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x58, 0x29, 0x1D, 0x91, 0xC6, 0xD5,
    0x91, 0x5C, 0xA8, 0x58, 0x8D, 0x43, 0x35, 0x28, 0x79, 0xB8, 0xC7, 0x6F,
    0x91, 0x6F, 0x43, 0x43, 0x39, 0x00, 0x9A, 0x67, 0x59, 0x35, 0x35, 0x35,
    0x74, 0x74, 0x74, 0x9A, 0xD2, 0x84, 0x74, 0x66, 0xBE, 0xB8, 0xB8, 0xB8,
};

static unsigned int pepto_ntsc_sony_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x7C, 0x35, 0x2B, 0x5A, 0xA6, 0xB1,
    0x69, 0x41, 0x85, 0x5D, 0x86, 0x43, 0x21, 0x2E, 0x78, 0xCF, 0xBE, 0x6F,
    0x89, 0x4A, 0x26, 0x5B, 0x33, 0x00, 0xAF, 0x64, 0x59, 0x43, 0x43, 0x43,
    0x6B, 0x6B, 0x6B, 0xA0, 0xCB, 0x84, 0x56, 0x65, 0xB3, 0x95, 0x95, 0x95,
};

static unsigned int pepto_ntsc_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x67, 0x37, 0x2B, 0x70, 0xA3, 0xB1,
    0x6F, 0x3D, 0x86, 0x58, 0x8C, 0x42, 0x34, 0x28, 0x79, 0xB7, 0xC6, 0x6E,
    0x6F, 0x4E, 0x25, 0x42, 0x38, 0x00, 0x99, 0x66, 0x59, 0x43, 0x43, 0x43,
    0x6B, 0x6B, 0x6B, 0x9A, 0xD1, 0x83, 0x6B, 0x5E, 0xB5, 0x95, 0x95, 0x95,
};

static unsigned int colodore_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x96, 0x28, 0x2E, 0x5B, 0xD6, 0xCE,
    0x9F, 0x2D, 0xAD, 0x41, 0xB9, 0x36, 0x27, 0x24, 0xC4, 0xEF, 0xF3, 0x47,
    0x9F, 0x48, 0x15, 0x5E, 0x35, 0x00, 0xDA, 0x5F, 0x66, 0x47, 0x47, 0x47,
    0x78, 0x78, 0x78, 0x91, 0xFF, 0x84, 0x68, 0x64, 0xFF, 0xAE, 0xAE, 0xAE,
};

static unsigned int cjam_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x7D, 0x20, 0x2C, 0x4F, 0xB3, 0xA5,
    0x84, 0x25, 0x8C, 0x33, 0x98, 0x40, 0x2A, 0x1B, 0x9D, 0xBF, 0xD0, 0x4A,
    0x7F, 0x41, 0x0D, 0x4C, 0x2E, 0x00, 0xB4, 0x4F, 0x5C, 0x3C, 0x3C, 0x3C,
    0x64, 0x64, 0x64, 0x7C, 0xE5, 0x87, 0x63, 0x51, 0xDB, 0x93, 0x93, 0x93,
};

static unsigned int c64hq_color_palette[] = {
    0x0A, 0x0A, 0x0A, 0xFF, 0xF8, 0xFF, 0x85, 0x1F, 0x02, 0x65, 0xCD, 0xA8,
    0xA7, 0x3B, 0x9F, 0x4D, 0xAB, 0x19, 0x1A, 0x0C, 0x92, 0xEB, 0xE3, 0x53,
    0xA9, 0x4B, 0x02, 0x44, 0x1E, 0x00, 0xD2, 0x80, 0x74, 0x46, 0x46, 0x46,
    0x8B, 0x8B, 0x8B, 0x8E, 0xF6, 0x8E, 0x4D, 0x91, 0xD1, 0xBA, 0xBA, 0xBA,
};

static unsigned int c64s_color_palette[] = {
    0x00, 0x00, 0x00, 0xFC, 0xFC, 0xFC, 0xA8, 0x00, 0x00, 0x54, 0xFC, 0xFC,
    0xA8, 0x00, 0xA8, 0x00, 0xA8, 0x00, 0x00, 0x00, 0xA8, 0xFC, 0xFC, 0x00,
    0xA8, 0x54, 0x00, 0x80, 0x2C, 0x00, 0xFC, 0x54, 0x54, 0x54, 0x54, 0x54,
    0x80, 0x80, 0x80, 0x54, 0xFC, 0x54, 0x54, 0x54, 0xFC, 0xA8, 0xA8, 0xA8,
};

static unsigned int ccs64_color_palette[] = {
    0x10, 0x10, 0x10, 0xFF, 0xFF, 0xFF, 0xE0, 0x40, 0x40, 0x60, 0xFF, 0xFF,
    0xE0, 0x60, 0xE0, 0x40, 0xE0, 0x40, 0x40, 0x40, 0xE0, 0xFF, 0xFF, 0x40,
    0xE0, 0xA0, 0x40, 0x9C, 0x74, 0x48, 0xFF, 0xA0, 0xA0, 0x54, 0x54, 0x54,
    0x88, 0x88, 0x88, 0xA0, 0xFF, 0xA0, 0xA0, 0xA0, 0xFF, 0xC0, 0xC0, 0xC0,
};

static unsigned int frodo_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xCC, 0x00, 0x00, 0x00, 0xFF, 0xCC,
    0xFF, 0x00, 0xFF, 0x00, 0xCC, 0x00, 0x00, 0x00, 0xCC, 0xFF, 0xFF, 0x00,
    0xFF, 0x88, 0x00, 0x88, 0x44, 0x00, 0xFF, 0x88, 0x88, 0x44, 0x44, 0x44,
    0x88, 0x88, 0x88, 0x88, 0xFF, 0x88, 0x88, 0x88, 0xFF, 0xCC, 0xCC, 0xCC,
};

static unsigned int godot_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x88, 0x00, 0x00, 0xAA, 0xFF, 0xEE,
    0xCC, 0x44, 0xCC, 0x00, 0xCC, 0x55, 0x00, 0x00, 0xAA, 0xEE, 0xEE, 0x77,
    0xDD, 0x88, 0x55, 0x66, 0x44, 0x00, 0xFE, 0x77, 0x77, 0x33, 0x33, 0x33,
    0x77, 0x77, 0x77, 0xAA, 0xFF, 0x66, 0x00, 0x88, 0xFF, 0xBB, 0xBB, 0xBB,
};

static unsigned int pc64_color_palette[] = {
    0x21, 0x21, 0x21, 0xFF, 0xFF, 0xFF, 0xB5, 0x21, 0x21, 0x73, 0xFF, 0xFF,
    0xB5, 0x21, 0xB5, 0x21, 0xB5, 0x21, 0x21, 0x21, 0xB5, 0xFF, 0xFF, 0x21,
    0xB5, 0x73, 0x21, 0x94, 0x42, 0x21, 0xFF, 0x73, 0x73, 0x73, 0x73, 0x73,
    0x94, 0x94, 0x94, 0x73, 0xFF, 0x73, 0x73, 0x73, 0xFF, 0xB5, 0xB5, 0xB5,
};

static unsigned int rgb_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0xFF, 0xFF,
    0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00,
    0xFF, 0x80, 0x00, 0x80, 0x40, 0x00, 0xFF, 0x80, 0x80, 0x40, 0x40, 0x40,
    0x80, 0x80, 0x80, 0x80, 0xFF, 0x80, 0x80, 0x80, 0xFF, 0xC0, 0xC0, 0xC0,
};

static unsigned int deekay_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x88, 0x20, 0x00, 0x68, 0xD0, 0xA8,
    0xA8, 0x38, 0xA0, 0x50, 0xB8, 0x18, 0x18, 0x10, 0x90, 0xF0, 0xE8, 0x58,
    0xA0, 0x48, 0x00, 0x47, 0x2B, 0x1B, 0xC8, 0x78, 0x70, 0x48, 0x48, 0x48,
    0x80, 0x80, 0x80, 0x98, 0xFF, 0x98, 0x50, 0x90, 0xD0, 0xB8, 0xB8, 0xB8,
};

static unsigned int ptoing_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x8C, 0x3E, 0x34, 0x7A, 0xBF, 0xC7,
    0x8D, 0x47, 0xB3, 0x68, 0xA9, 0x41, 0x3E, 0x31, 0xA2, 0xD0, 0xDC, 0x71,
    0x90, 0x5F, 0x25, 0x57, 0x42, 0x00, 0xBB, 0x77, 0x6D, 0x54, 0x54, 0x54,
    0x80, 0x80, 0x80, 0xAC, 0xEA, 0x88, 0x7C, 0x70, 0xDA, 0xAB, 0xAB, 0xAB,
};

static unsigned int community_colors_color_palette[] = {
    0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xAF, 0x2A, 0x29, 0x62, 0xD8, 0xCC,
    0xB0, 0x3F, 0xB6, 0x4A, 0xC6, 0x4A, 0x37, 0x39, 0xC4, 0xE4, 0xED, 0x4E,
    0xB6, 0x59, 0x1C, 0x68, 0x38, 0x08, 0xEA, 0x74, 0x6C, 0x4D, 0x4D, 0x4D,
    0x84, 0x84, 0x84, 0xA6, 0xFA, 0x9E, 0x70, 0x7C, 0xE6, 0xB6, 0xB6, 0xB5,
};





static unsigned int c64u_color_palette[] = {
    0x00, 0x00, 0x00, 0xF7, 0xF7, 0xF7, 0x8D, 0x2F, 0x34, 0x6A, 0xD4, 0xCD,
    0x98, 0x35, 0xA4, 0x4C, 0xB4, 0x42, 0x2C, 0x29, 0xB1, 0xEF, 0xEF, 0x5D,
    0x98, 0x4E, 0x20, 0x5B, 0x38, 0x00, 0xD1, 0x67, 0x6D, 0x4A, 0x4A, 0x4A,
    0x7B, 0x7B, 0x7B, 0x9F, 0xEF, 0x93, 0x6D, 0x6A, 0xEF, 0xB2, 0xB2, 0xB2,
};
unsigned int c64u_vpl_palette[48];


extern int c64_passo_del_brano;

void set_refresh_rate(struct video_canvas_s *canvas) {
  if (c64_passo_del_brano) {
    int sync = -1;

    if (resources_get_int("MachineVideoStandard", &sync) == 0) {
      if ((sync == MACHINE_SYNC_NTSC || sync == MACHINE_SYNC_NTSCOLD) && !is_ntsc()) {
        canvas->refreshrate = C64_NTSC_RFSH_PER_SEC;
        return;
      }
      if ((sync == MACHINE_SYNC_PAL || sync == MACHINE_SYNC_PALN) && is_ntsc()) {
        canvas->refreshrate = C64_PAL_RFSH_PER_SEC;
        return;
      }
    }
  }
  if (is_ntsc()) {
    canvas->refreshrate = C64_NTSC_RFSH_PER_SEC;
  } else {
    canvas->refreshrate = C64_PAL_RFSH_PER_SEC;
  }
}


void c64_tela_al_passo(void) {
  extern struct video_canvas_s *vic_canvas;
  extern const unsigned long video_tick_inc;
  extern unsigned long video_freq;

  if (vic_canvas != NULL) {
    set_refresh_rate(vic_canvas);
    video_freq = vic_canvas->refreshrate * video_tick_inc;
  }
}











extern void (*vicii_gancio_inizio_quadro)(void) __attribute__((weak));
extern int c64_cambio_senza_reset __attribute__((weak));
extern void circle_set_machine_timing_al_volo(int timing, int cicli);
extern int circle_machine_timing_avvio(void);
extern int circle_cycles_per_sec_avvio(void);
extern struct video_canvas_s *vic_canvas;
extern const unsigned long video_tick_inc;
extern unsigned long video_freq;
extern int bmc_standard_evento;

static int std_ntsc_voluto = 0;
static int std_hz_quadro = 0;
static int std_schermo = 0;








extern int circle_hz_schermo(int *e_avvio) __attribute__((weak));
extern void drive_set_machine_parameter(long cycles_per_sec);
static int std_dopo_reset = -1;
static int std_hz_dopo = 0;
static int std_intero = 0;


static int std_ntsc_macchina(void) {
  int video = MACHINE_SYNC_PAL;
  resources_get_int("MachineVideoStandard", &video);
  return video == MACHINE_SYNC_NTSC || video == MACHINE_SYNC_NTSCOLD;
}


static int std_schermo_avvio(void) {
  int avvio = 1;
  if (circle_hz_schermo != NULL) {
    circle_hz_schermo(&avvio);
  }
  return std_schermo ? !avvio : avvio;
}

static int std_timing_ntsc(int t) {
  return t == MACHINE_TIMING_NTSC_HDMI || t == MACHINE_TIMING_NTSC_COMPOSITE || t == MACHINE_TIMING_NTSC_CUSTOM_HDMI ||
         t == MACHINE_TIMING_NTSC_DPI || t == MACHINE_TIMING_NTSC_CUSTOM_DPI;
}


static int std_timing_gemello(int t, int ntsc) {
  switch (t) {
  case MACHINE_TIMING_NTSC_HDMI:
  case MACHINE_TIMING_PAL_HDMI:
    return ntsc ? MACHINE_TIMING_NTSC_HDMI : MACHINE_TIMING_PAL_HDMI;
  case MACHINE_TIMING_NTSC_COMPOSITE:
  case MACHINE_TIMING_PAL_COMPOSITE:
    return ntsc ? MACHINE_TIMING_NTSC_COMPOSITE : MACHINE_TIMING_PAL_COMPOSITE;
  case MACHINE_TIMING_NTSC_CUSTOM_HDMI:
  case MACHINE_TIMING_PAL_CUSTOM_HDMI:
    return ntsc ? MACHINE_TIMING_NTSC_CUSTOM_HDMI : MACHINE_TIMING_PAL_CUSTOM_HDMI;
  case MACHINE_TIMING_NTSC_DPI:
  case MACHINE_TIMING_PAL_DPI:
    return ntsc ? MACHINE_TIMING_NTSC_DPI : MACHINE_TIMING_PAL_DPI;
  default:
    return ntsc ? MACHINE_TIMING_NTSC_CUSTOM_DPI : MACHINE_TIMING_PAL_CUSTOM_DPI;
  }
}


static int std_modello(int modello, int ntsc) {
  if (modello == VICII_MODEL_8565 || modello == VICII_MODEL_8562) {
    return ntsc ? VICII_MODEL_8562 : VICII_MODEL_8565;
  }
  return ntsc ? VICII_MODEL_6567 : VICII_MODEL_6569;
}








static void std_rete(int ntsc) {
  const int voluta = ntsc ? 60 : 50;
  int potenza = 0;

  if (resources_get_int("MachinePowerFrequency", &potenza) == 0 && potenza != voluta) {
    resources_set_int("MachinePowerFrequency", voluta);
  }
}




extern long circle_cicli_quadro_hz(int hz, long quadro) __attribute__((weak));
extern int bmc_standard_composito_vero(int t_avvio);



extern void emux_sid_utente_standard(int sync, int (*modello)(int modello, int ntsc)) __attribute__((weak));
extern int psid_standard_video(void) __attribute__((weak));
static void std_gancio(void) {
  const int t_avvio = circle_machine_timing_avvio();
  const int ntsc_avvio = std_timing_ntsc(t_avvio);
  const long quadro_avvio = ntsc_avvio ? C64_NTSC_CYCLES_PER_RFSH : C64_PAL_CYCLES_PER_RFSH;

  const int brano = psid_standard_video != NULL ? psid_standard_video() : -1;
  const int tiene = emux_c64u && !std_intero && brano != 1 && brano != 2 && std_ntsc_macchina() != std_ntsc_voluto;
  const int ntsc = tiene ? !std_ntsc_voluto : std_ntsc_voluto;
  const long quadro = ntsc ? C64_NTSC_CYCLES_PER_RFSH : C64_PAL_CYCLES_PER_RFSH;
  const int sync = ntsc ? MACHINE_SYNC_NTSC : MACHINE_SYNC_PAL;
  long cicli;
  int modello = -1;
  int video = -1;
  int potenza = 50;
  int bordi = 0;

  if (std_intero && bmc_standard_evento != 0) {
    vicii_gancio_inizio_quadro = std_gancio;
    return;
  }
  std_intero = 0;
  std_dopo_reset = tiene ? std_ntsc_voluto : -1;
  std_hz_dopo = std_hz_quadro;

  if (tiene ? (std_schermo_avvio() && ntsc == ntsc_avvio) : (std_hz_quadro < 0 && std_ntsc_voluto == ntsc_avvio)) {
    circle_set_machine_timing_al_volo(-1, 0);
    cicli = circle_cycles_per_sec_avvio();
  } else {
    if (std_hz_quadro == -2 || (std_hz_quadro > 0 && bmc_standard_composito_vero(t_avvio))) {
      cicli = std_ntsc_voluto ? 1022730L : 985248L;
      if (tiene) {
        cicli = (long)((long long)cicli * quadro / (std_ntsc_voluto ? C64_NTSC_CYCLES_PER_RFSH : C64_PAL_CYCLES_PER_RFSH));
      }
    } else if (std_hz_quadro > 0) {
      cicli = circle_cicli_quadro_hz != NULL ? circle_cicli_quadro_hz(std_hz_quadro, quadro) : (long)std_hz_quadro * quadro;
    } else {
      cicli = (long)((long long)circle_cycles_per_sec_avvio() * quadro / quadro_avvio);
    }
    circle_set_machine_timing_al_volo(std_timing_gemello(t_avvio, ntsc), (int)cicli);
  }

  c64_cambio_senza_reset = 1;
  if (resources_get_int("VICIIModel", &modello) == 0 && std_modello(modello, ntsc) != modello) {
    resources_set_int("VICIIModel", std_modello(modello, ntsc));
  }
  if (resources_get_int("MachineVideoStandard", &video) == 0 && video != sync) {
    resources_set_int("MachineVideoStandard", sync);
  }
  std_rete(ntsc);
  if (machine_get_cycles_per_second() != cicli) {

    resources_get_int("MachinePowerFrequency", &potenza);
    resources_get_int("VICIIBorderMode", &bordi);
    machine_change_timing(sync, potenza, bordi);
  }
  if (!tiene && emux_sid_utente_standard != NULL) {
    emux_sid_utente_standard(sync, std_modello);
  }
  if (brano == (ntsc ? 1 : 2)) {
    resources_set_int("MachineVideoStandard", ntsc ? MACHINE_SYNC_PAL : MACHINE_SYNC_NTSC);
  }
  c64_cambio_senza_reset = 0;
  if (emux_c64u) {
    drive_set_machine_parameter(ntsc ? 1022730L : 985248L);
  }

  if (vic_canvas != NULL) {
    set_refresh_rate(vic_canvas);
    video_freq = vic_canvas->refreshrate * video_tick_inc;
  }
  printf("[403] la macchina e' %s: timing %d, %ld cicli al secondo, %ld per quadro, schermo a %d Hz%s%s\n",
         ntsc ? "NTSC" : "PAL", circle_get_machine_timing(), machine_get_cycles_per_second(), quadro,
         std_hz_quadro, std_schermo ? " (lo schermo cambia)" : "",
         tiene ? (std_ntsc_voluto ? "; il programma tiene il suo quadro, NTSC al reset" : "; il programma tiene il suo quadro, PAL al reset") : "");
  bmc_standard_evento = std_schermo ? (std_ntsc_voluto ? 60 : 50) : -1;
}




extern int bmc_standard_col_reset(int ntsc, int hz_quadro, int cambia_schermo, long quadro_pal, long quadro_ntsc,
                                  void (*applica)(int sync, long cicli));


static int std_senza_reset(void) {
  return &vicii_gancio_inizio_quadro != NULL && &c64_cambio_senza_reset != NULL;
}




static void std_applica_c64(int sync, long cicli) {
  const int ntsc = sync == MACHINE_SYNC_NTSC;
  int modello = -1;
  int video = -1;
  int potenza = 50;
  int bordi = 0;


  if (&vicii_gancio_inizio_quadro != NULL && resources_get_int("VICIIModel", &modello) == 0 &&
      std_modello(modello, ntsc) != modello) {
    resources_set_int("VICIIModel", std_modello(modello, ntsc));
  }
  if (resources_get_int("MachineVideoStandard", &video) == 0 && video != sync) {
    resources_set_int("MachineVideoStandard", sync);
  }
  std_rete(ntsc);
  if (emux_sid_utente_standard != NULL) {
    emux_sid_utente_standard(sync, std_modello);
  }
  if (machine_get_cycles_per_second() != cicli) {
    resources_get_int("MachinePowerFrequency", &potenza);
    resources_get_int("VICIIBorderMode", &bordi);
    machine_change_timing(sync, potenza, bordi);
  }
}


int emux_standard_al_volo(void) {
  return 1;
}



void emux_standard_reset_c64(void);
void emux_standard_reset_c64(void) {
  if (!std_senza_reset() || !emux_c64u) {
    return;
  }
  if (vicii_gancio_inizio_quadro == std_gancio) {
    std_intero = 1;
  } else if (std_dopo_reset >= 0 && vicii_gancio_inizio_quadro == NULL) {
    std_ntsc_voluto = std_dopo_reset;
    std_hz_quadro = std_hz_dopo;
    std_schermo = 0;
    std_intero = 1;
    vicii_gancio_inizio_quadro = std_gancio;
  }
  if (vicii_gancio_inizio_quadro == std_gancio && emux_sid_quanti_brani() > 0) {


    vicii_gancio_inizio_quadro = NULL;
    std_gancio();
  }
}


int emux_standard_dopo_reset(void);
int emux_standard_dopo_reset(void) {
  return std_dopo_reset;
}



extern void bmc_standard_cicli_veri(long pal, long ntsc);
int emux_cambia_standard(int ntsc, int hz_quadro, int cambia_schermo) {
  bmc_standard_cicli_veri(985248L, 1022730L);
  if (!std_senza_reset()) {
    return bmc_standard_col_reset(ntsc, hz_quadro, cambia_schermo, C64_PAL_CYCLES_PER_RFSH, C64_NTSC_CYCLES_PER_RFSH,
                                  std_applica_c64);
  }
  if (vicii_gancio_inizio_quadro != NULL || bmc_standard_evento != 0) {
    return -1;
  }
  std_ntsc_voluto = ntsc ? 1 : 0;
  std_hz_quadro = hz_quadro;
  std_schermo = cambia_schermo ? 1 : 0;
  vicii_gancio_inizio_quadro = std_gancio;
  return 0;
}

































void set_video_font(void) {
  int i;
  video_font = mem_chargen_rom + 0x800;
  raw_video_font = mem_chargen_rom;
  for (i = 0; i < 256; ++i) {
    video_font_translate[i] = 8 * ascii_to_petscii[i];
  }
}

unsigned int *raspi_get_palette(int display, int index) {
  switch (index) {
  case 0:
    return vice_color_palette;
    break;
  case 1:
    return pepto_pal_color_palette;
    break;
  case 2:
    return pepto_palold_color_palette;
    break;
  case 3:
    return pepto_ntsc_sony_color_palette;
    break;
  case 4:
    return pepto_ntsc_color_palette;
    break;
  case 5:
    return colodore_color_palette;
    break;
  case 6:
    return cjam_color_palette;
    break;
  case 7:
    return c64hq_color_palette;
    break;
  case 8:
    return c64s_color_palette;
    break;
  case 9:
    return ccs64_color_palette;
    break;
  case 10:
    return frodo_color_palette;
    break;
  case 11:
    return godot_color_palette;
    break;
  case 12:
    return pc64_color_palette;
    break;
  case 13:
    return rgb_color_palette;
    break;
  case 14:
    return deekay_color_palette;
    break;
  case 15:
    return ptoing_color_palette;
    break;
  case 16:
    return community_colors_color_palette;
    break;
  case 17:
    return c64u_color_palette;
    break;
  case 18:
    return c64u_vpl_palette;
    break;
  default:
    return NULL;
  }
}

void set_canvas_size(int index, int* w, int *h, int *gw, int *gh) {
  *w = 384;
  *h = 272;
  *gw = 40*8;
  *gh = 25*8;
}




void set_canvas_borders(int index, int *w, int *h) {
  if (c64_passo_del_brano ? std_ntsc_macchina() : is_ntsc()) {
     *w = 32;
     *h = 23;
  } else {
     *w = 32;
     *h = 36;
  }
}

void set_filter(int display, int value) {
  resources_set_int("VICIIFilter", value);
}

int get_filter(int display) {
  int value;
  resources_get_int("VICIIFilter", &value);
  return value;
}
