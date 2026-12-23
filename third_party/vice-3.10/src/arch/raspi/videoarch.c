/*
 * videoarch.c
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

#include "videoarch.h"



static int alza_i_tasti = 0;



static int quanto_aspetto = 0;

void raspi_alza_i_tasti(int fotogrammi)
{
  if (fotogrammi > alza_i_tasti) {
    alza_i_tasti = fotogrammi;
  }
}
#ifdef HAVE_REALDEVICE
#include "opencbm_xum1541.h"
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/time.h>
#include <unistd.h>

// VICE includes
#include "joyport/joystick.h"
#include "util.h"
#include "kbdbuf.h"
#include "keyboard.h"
#include "machine.h"
#include "maincpu.h"
#include "mem.h"
#include "monitor.h"
#include "resources.h"
#include "vsync.h"
#include "sid.h"
#include "video.h"
#include "viewport.h"
#include "attach.h"
#include "diskimage.h"
#include "drive.h"
#include "drivetypes.h"
#include "fsimage.h"
#include "iec/wd1770.h"
#include "log.h"

// RASPI includes
#include "emux_api.h"
#include "demo.h"
#include "joy.h"
#include "kbd.h"
#include "menu.h"
#include "menu_usb.h"
#include "menu_tape_osd.h"
#include "overlay.h"
#include "ui.h"
#include "raspi_machine.h"
#include "bmc64_ui.h"

























struct video_canvas_s *vdc_canvas;
struct video_canvas_s *vic_canvas;
struct video_canvas_s *canvases[2];
struct video_draw_buffer_callback_s draw_buffer_callback[2];

// NOTE: For Plus/4, the vic_* variables are actually ted.
// Maybe rename to pri_?

static int vic_first_refresh;
static int vdc_first_refresh;

// We tell vice our clock resolution is the actual vertical
// refresh rate of the machine * some factor. We report our
// tick count when asked for the current time which is incremented
// by that factor after each vertical blank.  Not sure if this
// is really needed anymore since we turned off auto refresh.
// Seems to work fine though.
unsigned long video_ticks = 0;

// So...due to math stuff, whatever value we put for our video tick
// increment here will be how many frames we show before vice decides
// to skip.  Can't really figure out why.  Needs more investigation.
const unsigned long video_tick_inc = 10000;
unsigned long video_freq;
unsigned long video_frame_count;


int bmc_standard_evento = 0;
extern int circle_cambia_hz(int hz) __attribute__((weak));
extern void menu_standard_fatto(int hz, int esito) __attribute__((weak));











extern void circle_set_machine_timing_al_volo(int timing, int cicli);
extern int circle_machine_timing_avvio(void);
extern int circle_cycles_per_sec_avvio(void);

static int std_r_armato = 0;
static int std_r_ntsc = 0;
static int std_r_hz_quadro = 0;
static int std_r_schermo = 0;
static long std_r_quadro_pal = 0;
static long std_r_quadro_ntsc = 0;
static void (*std_r_applica)(int sync, long cicli) = NULL;

static int std_r_timing_ntsc(int t) {
  return t == MACHINE_TIMING_NTSC_HDMI || t == MACHINE_TIMING_NTSC_COMPOSITE || t == MACHINE_TIMING_NTSC_CUSTOM_HDMI ||
         t == MACHINE_TIMING_NTSC_DPI || t == MACHINE_TIMING_NTSC_CUSTOM_DPI;
}


static int std_r_timing_gemello(int t, int ntsc) {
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




long bmc_standard_tempi_al_volo(int ntsc, int hz_quadro, long quadro_pal, long quadro_ntsc);

long bmc_standard_tempi_al_volo(int ntsc, int hz_quadro, long quadro_pal, long quadro_ntsc) {
  const int t_avvio = circle_machine_timing_avvio();
  const int ntsc_avvio = std_r_timing_ntsc(t_avvio);
  const long quadro_avvio = ntsc_avvio ? quadro_ntsc : quadro_pal;
  const long quadro = ntsc ? quadro_ntsc : quadro_pal;
  long cicli;

  if (hz_quadro < 0 && (ntsc ? 1 : 0) == ntsc_avvio) {
    circle_set_machine_timing_al_volo(-1, 0);
    return circle_cycles_per_sec_avvio();
  }
  if (hz_quadro > 0) {
    cicli = (long)hz_quadro * quadro;
  } else {
    cicli = (long)((long long)circle_cycles_per_sec_avvio() * quadro / quadro_avvio);
  }
  circle_set_machine_timing_al_volo(std_r_timing_gemello(t_avvio, ntsc), (int)cicli);
  return cicli;
}


static void std_r_fatto(void *param) {
  const int ntsc = std_r_ntsc;
  const int sync = ntsc ? MACHINE_SYNC_NTSC : MACHINE_SYNC_PAL;
  long cicli;

  (void)param;
  cicli = bmc_standard_tempi_al_volo(ntsc, std_r_hz_quadro, std_r_quadro_pal, std_r_quadro_ntsc);
  std_r_applica(sync, cicli);
  if (vic_canvas != NULL) {
    set_refresh_rate(vic_canvas);
    video_freq = vic_canvas->refreshrate * video_tick_inc;
  }
  printf("[403] la macchina e' %s col reset: timing %d, %ld cicli al secondo, %ld per quadro, schermo a %d Hz%s\n",
         ntsc ? "NTSC" : "PAL", circle_get_machine_timing(), (long)machine_get_cycles_per_second(),
         ntsc ? std_r_quadro_ntsc : std_r_quadro_pal, std_r_hz_quadro, std_r_schermo ? " (lo schermo cambia)" : "");
  std_r_armato = 0;
  bmc_standard_evento = std_r_schermo ? (ntsc ? 60 : 50) : -1;
}




int bmc_standard_col_reset(int ntsc, int hz_quadro, int cambia_schermo, long quadro_pal, long quadro_ntsc,
                           void (*applica)(int sync, long cicli));

int bmc_standard_col_reset(int ntsc, int hz_quadro, int cambia_schermo, long quadro_pal, long quadro_ntsc,
                           void (*applica)(int sync, long cicli)) {
  if (std_r_armato || bmc_standard_evento != 0 || applica == NULL) {
    return -1;
  }
  std_r_armato = 1;
  std_r_ntsc = ntsc ? 1 : 0;
  std_r_hz_quadro = hz_quadro;
  std_r_schermo = cambia_schermo ? 1 : 0;
  std_r_quadro_pal = quadro_pal;
  std_r_quadro_ntsc = quadro_ntsc;
  std_r_applica = applica;
  vsync_on_vsync_do(std_r_fatto, NULL);
  return 0;
}

static int raspi_boot_warp = 1;




static int tela_ridisegnata = 1;

// Should be set only when raster_skip=true is present
// in the kernel args.
int raster_lines;
int raster2_lines;

#define COLOR16(r,g,b) (((r)>>3)<<11 | ((g)>>2)<<5 | (b)>>3)

int is_vic(struct video_canvas_s *canvas) {
  return canvas == vic_canvas;
}

int is_vdc(struct video_canvas_s *canvas) {
  return canvas == vdc_canvas;
}

// Called by menu when palette changes
void emux_change_palette(int display_num, int palette_index) {
  canvas_state[display_num].palette_index = palette_index;
  // This will call set_palette below to get called after color controls
  // have been applied to the palette.

  // Unless we set the filter to something other than NONE, it looks we
  // don't get any updates for color settings changed. Bug in VICE?
  // We will temporarily switch to CRT, then switch back just to get
  // the updates working.
  int current_filter = get_filter(display_num);
  set_filter(display_num, VIDEO_FILTER_CRT);
  video_color_update_palette(canvases[display_num]);
  set_filter(display_num, current_filter);
}

// Called when a color setting has changed
void emux_video_color_setting_changed(int display_num) {
  // This will call set_palette below to get called after color controls
  // have been applied to the palette.
  // See above for temp filter change here.
  int current_filter = get_filter(display_num);
  set_filter(display_num, VIDEO_FILTER_CRT);
  video_color_update_palette(canvases[display_num]);
  set_filter(display_num, current_filter);
}









































































int video_canvas_set_palette(struct video_canvas_s *canvas, palette_t *p) {
  canvas->palette = p;
  int layer;













  if (is_vic(canvas)) {
    const unsigned int *cruda = NULL;

    layer = FB_LAYER_VIC;










    {
      extern int emux_c64u;
      extern unsigned int *raspi_get_palette(int display, int index);
      const int ix = canvas_state[VIC_INDEX].palette_index;

      if (emux_c64u && (ix == 17 || ix == 18)) {
        cruda = raspi_get_palette(0, ix);
      }
    }








    for (int i = 0; i < p->num_entries; i++) {
      if (cruda != NULL && i < 16) {
        circle_set_palette_fbl(layer, i,
                       COLOR16(cruda[i * 3] & 0xff, cruda[i * 3 + 1] & 0xff, cruda[i * 3 + 2] & 0xff));
      } else {
        circle_set_palette_fbl(layer, i,
                       COLOR16(p->entries[i].red, p->entries[i].green,
                               p->entries[i].blue));
      }
    }
  } else {
    layer = FB_LAYER_VDC;
    for (int i = 0; i < 16; i++) {
      circle_set_palette_fbl(layer, i,
                     COLOR16(p->entries[i].red, p->entries[i].green,
                             p->entries[i].blue));
    }
  }

  circle_update_palette_fbl(layer);




  return 0;
}

static void check_dimensions(struct video_canvas_s* canvas,
                             int canvas_index,
                             int fb_width, int fb_height,
                             int rlines) {
   if (canvas_state[canvas_index].fb_width != fb_width ||
       canvas_state[canvas_index].fb_height != fb_height) {
      // width/height has changed
      int tx, ty;
      set_canvas_size(canvas_index, &tx, &ty,
         &canvas_state[canvas_index].gfx_w,
         &canvas_state[canvas_index].gfx_h);

      ty *= canvas->raster_skip;
      canvas_state[canvas_index].gfx_h *= canvas->raster_skip;

      canvas->draw_buffer->canvas_physical_width = tx;
      canvas->draw_buffer->canvas_physical_height = ty;

      set_canvas_borders(canvas_index,
                         &canvas_state[canvas_index].max_border_w,
                         &canvas_state[canvas_index].max_border_h);

      canvas_state[canvas_index].max_border_h *= canvas->raster_skip;
   }
   canvas_state[canvas_index].fb_width = fb_width;
   canvas_state[canvas_index].fb_height = fb_height;

   canvas_state[canvas_index].extra_offscreen_border_left =
     canvas->geometry->extra_offscreen_border_left;
   canvas_state[canvas_index].extra_offscreen_border_right =
     canvas->geometry->extra_offscreen_border_right;
   canvas_state[canvas_index].first_displayed_line =
     canvas->geometry->first_displayed_line;
   canvas_state[canvas_index].last_displayed_line =
     canvas->geometry->last_displayed_line;

   int max_padding_w = MIN(
        canvas_state[canvas_index].extra_offscreen_border_left,
        canvas_state[canvas_index].extra_offscreen_border_right);
   int max_padding_h = canvas_state[canvas_index].first_displayed_line;

   canvas_state[canvas_index].max_padding_w = max_padding_w;
   canvas_state[canvas_index].max_padding_h = max_padding_h;

   // If config says raster lines, do it here.
   canvas->raster_lines |= rlines;
}

// Draw buffer bridge functions back to kernel















static unsigned int altezza_strato_vic(struct video_canvas_s *canvas,
                                       unsigned int alto_vice) {
   int tx, ty, gw, gh;
   if (machine_class != VICE_MACHINE_PET) {
      return alto_vice;
   }
   set_canvas_size(VIC_INDEX, &tx, &ty, &gw, &gh);
   ty *= canvas->raster_skip;
   if (ty > 0 && (unsigned int)ty > alto_vice) {
      return (unsigned int)ty;
   }
   return alto_vice;
}

static int draw_buffer_alloc(struct video_canvas_s *canvas,
                             uint8_t **draw_buffer,
                             unsigned int fb_width, unsigned int fb_height,
                             unsigned int *fb_pitch) {
   int status;
   if (is_vdc(canvas)) {
      check_dimensions(canvas, VDC_INDEX, fb_width,
                          fb_height * canvas->raster_skip, raster2_lines);
      status = circle_alloc_fbl(FB_LAYER_VDC, 0 /* indexed */, draw_buffer,
                              fb_width, fb_height * canvas->raster_skip,
                              fb_pitch);
      emux_frame_buffer_changed(FB_LAYER_VDC);
   } else {


      unsigned int alto_vice = fb_height * canvas->raster_skip;
      unsigned int alto;
      check_dimensions(canvas, VIC_INDEX, fb_width,
                          alto_vice, raster_lines);
      alto = altezza_strato_vic(canvas, alto_vice);
      status = circle_alloc_fbl(FB_LAYER_VIC, 0 /* indexed */, draw_buffer,
                              fb_width, alto,
                              fb_pitch);
      if (status == 0 && alto > alto_vice) {

         memset(*draw_buffer + (size_t)alto_vice * (*fb_pitch), 0,
                (size_t)(alto - alto_vice) * (*fb_pitch));
         log_message(LOG_DEFAULT,
                     "Video: strato del PET alto %u righe, la tela del VICE %u: sotto, nero",
                     alto, alto_vice);
      }
      emux_frame_buffer_changed(FB_LAYER_VIC);
   }









   if (status == 0) {
      canvas->draw_buffer->draw_buffer_non_padded[0] = *draw_buffer;
      canvas->draw_buffer->draw_buffer_non_padded[1] = *draw_buffer;
   }

   return status;
}

static void draw_buffer_free(struct video_canvas_s *canvas, uint8_t *draw_buffer) {
   if (is_vdc(canvas)) {
      circle_free_fbl(FB_LAYER_VDC);
      vdc_showing = 0;
   } else {
      circle_free_fbl(FB_LAYER_VIC);
      vic_showing = 0;
   }
}

static void draw_buffer_clear(struct video_canvas_s *canvas, uint8_t *draw_buffer,
                              uint8_t value, unsigned int fb_width,
                              unsigned int fb_height, unsigned int fb_pitch) {
   if (is_vdc(canvas)) {
      circle_clear_fbl(FB_LAYER_VDC);
   } else {
      circle_clear_fbl(FB_LAYER_VIC);
   }
}

// Called for each canvas VICE wants to create.
// For C128, first will be the VDC, followed by VIC.
// For other machines, only one canvas is initialized.
void video_arch_canvas_init(struct video_canvas_s *canvas) {
  static int canvas_num = 0;
  int canvas_index;
  if (machine_class == VICE_MACHINE_C128 && canvas_num == 1) {
     vdc_canvas = canvas;
     vdc_first_refresh = 1;
     vdc_enabled = 0;
     vdc_showing = 0;
     canvas_index = 1;
  } else {
     set_refresh_rate(canvas);
     vic_first_refresh = 1;
     vic_canvas = canvas;
     video_freq = canvas->refreshrate * video_tick_inc;
     vic_enabled = 1;
     vic_showing = 0;
     canvas_index = 0;
  }
  canvas_num++;

  canvas->raster_skip = canvas_state[canvas_index].raster_skip;

  // Have our fb class allocate draw buffers
  draw_buffer_callback[canvas_index].draw_buffer_alloc =
     draw_buffer_alloc;
  draw_buffer_callback[canvas_index].draw_buffer_free =
     draw_buffer_free;
  draw_buffer_callback[canvas_index].draw_buffer_clear =
     draw_buffer_clear;
  canvas->video_draw_buffer_callback =
     &draw_buffer_callback[canvas_index];
}

static struct video_canvas_s *video_canvas_create_vic(
       struct video_canvas_s *canvas,
       unsigned int *width,
       unsigned int *height, int mapped) {

  *height = *height * canvas_state[VIC_INDEX].raster_skip;

  canvas->draw_buffer->canvas_physical_width = *width;
  canvas->draw_buffer->canvas_physical_height = *height;
  canvas->videoconfig->external_palette = 1;


  util_string_set(&canvas->videoconfig->external_palette_name, "RASPI");

  return canvas;
}

static struct video_canvas_s *video_canvas_create_vdc(
       struct video_canvas_s *canvas,
       unsigned int *width,
       unsigned int *height, int mapped) {
  assert(machine_class == VICE_MACHINE_C128);

  *height = *height * canvas_state[VDC_INDEX].raster_skip;

  canvas->draw_buffer->canvas_physical_width = *width;
  canvas->draw_buffer->canvas_physical_height = *height;
  canvas->videoconfig->external_palette = 1;
  util_string_set(&canvas->videoconfig->external_palette_name, "RASPI2");

  return canvas;
}

struct video_canvas_s *video_canvas_create(struct video_canvas_s *canvas,
                                           unsigned int *width,
                                           unsigned int *height, int mapped) {
  if (is_vic(canvas)) {
     canvases[0] = canvas;
     return video_canvas_create_vic(canvas, width, height, mapped);
  }
  canvases[1] = canvas;
  return video_canvas_create_vdc(canvas, width, height, mapped);
}

void video_canvas_refresh(struct video_canvas_s *canvas, unsigned int xs,
                          unsigned int ys, unsigned int xi, unsigned int yi,
                          unsigned int w, unsigned int h) {
  // We draw full frames each time so there's little to do here. Just turn on
  // boot warp on first refresh.
  tela_ridisegnata = 1;
  if (is_vic(canvas)) {
     if (vic_first_refresh == 1) {
        vsync_set_warp_mode(1);
        raspi_boot_warp = 1;
        vic_first_refresh = 0;
        set_video_font();
     }
  } else {
     if (vdc_first_refresh == 1) {
        vdc_first_refresh = 0;
     }
  }
}

unsigned long vsyncarch_frequency(void) { return video_freq; }

unsigned long vsyncarch_gettime(void) { return video_ticks; }

// ---------------------------------------------------------------------------

//




//





//

// ---------------------------------------------------------------------------




#define METER_WINDOW 50



static unsigned long pace_next_us = 0;




static unsigned long pace_period_us = 20000UL;


extern volatile unsigned long fbl_periodo_macchina_us;

static unsigned long meter_emu_start = 0;
static unsigned long meter_frame_start = 0;
static unsigned long meter_emu_sum = 0;
static unsigned long meter_frame_sum = 0;
static unsigned long meter_emu_max = 0;
static unsigned meter_frames = 0;
static unsigned meter_late = 0;






static unsigned long carico_n = 0, carico_lunghi = 0;
static unsigned long long carico_emu = 0, carico_cedi = 0, carico_pres = 0, carico_pav = 0, carico_quadro = 0;
static unsigned long carico_emu_max = 0, carico_cedi_max = 0, carico_pres_max = 0, carico_quadro_max = 0;
static unsigned long carico_q_emu = 0, carico_q_cedi = 0, carico_q_pres = 0, carico_q_pav = 0;




static unsigned long carico_distanti = 0, carico_pres_fine = 0, carico_pres_fine_prima = 0;
static int carico_q_presentato = 0;

static void carico_quadro_fatto(unsigned long quadro_us) {
  const unsigned long periodo = pace_period_us ? pace_period_us : 20000UL;
  if (carico_q_presentato) {
    if (carico_pres_fine_prima != 0) {
      const unsigned long fra = carico_pres_fine - carico_pres_fine_prima;
      if (fra > periodo + periodo / 2 && fra < periodo * 10) {
        carico_distanti++;
      }
    }
    carico_pres_fine_prima = carico_pres_fine;
  }
  carico_n++;
  carico_emu += carico_q_emu;
  carico_cedi += carico_q_cedi;
  carico_pres += carico_q_pres;
  carico_pav += carico_q_pav;
  carico_quadro += quadro_us;
  if (carico_q_emu > carico_emu_max) {
    carico_emu_max = carico_q_emu;
  }
  if (carico_q_cedi > carico_cedi_max) {
    carico_cedi_max = carico_q_cedi;
  }
  if (carico_q_pres > carico_pres_max) {
    carico_pres_max = carico_q_pres;
  }
  if (quadro_us > carico_quadro_max) {
    carico_quadro_max = quadro_us;
  }
  if (quadro_us > periodo + periodo / 10) {
    carico_lunghi++;
  }
}







volatile int bmc_misura_sospesa = 0;

static CLOCK meter_clk_prima = 0;








static void meter_frame_done(unsigned long emu_us, unsigned long frame_us) {




  unsigned long budget = pace_period_us ? pace_period_us : 20000UL;

  meter_emu_sum += emu_us;
  meter_frame_sum += frame_us;
  if (emu_us > meter_emu_max) {
    meter_emu_max = emu_us;
  }
  if (emu_us > budget) {
    meter_late++;
  }
  meter_frames++;

  if (meter_frames >= METER_WINDOW) {
    raspi_meter_emu_avg_us = meter_emu_sum / meter_frames;
    raspi_meter_frame_avg_us = meter_frame_sum / meter_frames;
    raspi_meter_emu_max_us = meter_emu_max;
    raspi_meter_late_pct = (meter_late * 100) / meter_frames;



    raspi_meter_speed_pct = raspi_meter_frame_avg_us
                                ? (unsigned)((budget * 100) /
                                             raspi_meter_frame_avg_us)
                                : 0;
    raspi_meter_speed_periodo_pct = raspi_meter_speed_pct;







    {

      const CLOCK clk_ora = maincpu_clk;
      const long cps = machine_get_cycles_per_second();
      if (meter_clk_prima != 0 && clk_ora > meter_clk_prima && cps > 0 &&
          meter_frame_sum > 0) {
        raspi_meter_speed_pct =
            (unsigned)(((double)(clk_ora - meter_clk_prima) * 100000000.0) /
                       ((double)cps * (double)meter_frame_sum));
      }
      meter_clk_prima = clk_ora;
    }
    raspi_meter_fps_x10 = raspi_meter_frame_avg_us
                              ? (unsigned)(10000000UL /
                                           raspi_meter_frame_avg_us)
                              : 0;

    meter_emu_sum = 0;
    meter_frame_sum = 0;
    meter_emu_max = 0;
    meter_late = 0;
    meter_frames = 0;
  }
}



static void meter_sospeso(void) {
  meter_emu_sum = 0;
  meter_frame_sum = 0;
  meter_emu_max = 0;
  meter_late = 0;
  meter_frames = 0;
  meter_clk_prima = maincpu_clk;
  raspi_meter_speed_pct = 100;
  raspi_meter_speed_periodo_pct = 100;
  raspi_meter_late_pct = 0;
  raspi_meter_fps_x10 = pace_period_us ? (unsigned)(10000000UL / pace_period_us) : 500;
}







extern volatile unsigned long sid_coda_tratti[4];
extern volatile unsigned long sid_coda_core1;
extern volatile unsigned long sid_coda_fermate;
extern int sid_coda_accesa;
extern unsigned bmc_arm_misurata_mhz_ultima(void) __attribute__((weak));
extern unsigned bmc_alimentazione_ultima(void) __attribute__((weak));

void raspi_carico_diag(void) {
  static int righe = 0;
  static unsigned long tratti_prima[4] = {0, 0, 0, 0};
  static unsigned long core1_prima = 0, fermate_prima = 0;
  static char riga[960];
  const unsigned long n = carico_n;
  unsigned long t[4], c1, fe;
  unsigned arm_mis = 0, alim = 0xFFFFFFFFu;
  int i;
  FILE *fp;

  if (n < 250) {
    return;
  }
  for (i = 0; i < 4; i++) {
    const unsigned long ora = sid_coda_tratti[i];
    t[i] = ora - tratti_prima[i];
    tratti_prima[i] = ora;
  }
  c1 = sid_coda_core1 - core1_prima;
  core1_prima = sid_coda_core1;
  fe = sid_coda_fermate - fermate_prima;
  fermate_prima = sid_coda_fermate;
  if (bmc_arm_misurata_mhz_ultima != NULL) {
    arm_mis = bmc_arm_misurata_mhz_ultima();
  }
  if (bmc_alimentazione_ultima != NULL) {
    alim = bmc_alimentazione_ultima();
  }
  snprintf(riga, sizeof(riga),
           "%lu quadri (%lu lunghi), velocita' %u%%; per quadro: emulazione %lu us (max %lu), compiti di Circle %lu us (max %lu), "
           "presentazione %lu us (max %lu), pavimento %lu us, quadro %lu us (max %lu), presentazioni distanti %lu; SID in coda %s, "
           "tratti dei core 2/0/3/1 %lu/%lu/%lu/%lu, il core 1 ha calcolato %lu volte, fermate %lu; CPU %u MHz (misurata %u), "
           "GPU %u MHz, %u C, alimentazione 0x%x",
           n, carico_lunghi, raspi_meter_speed_pct,
           (unsigned long)(carico_emu / n), carico_emu_max,
           (unsigned long)(carico_cedi / n), carico_cedi_max,
           (unsigned long)(carico_pres / n), carico_pres_max,
           (unsigned long)(carico_pav / n),
           (unsigned long)(carico_quadro / n), carico_quadro_max, carico_distanti,
           sid_coda_accesa ? "accesa" : "spenta", t[2], t[0], t[3], t[1], c1, fe,
           circle_get_arm_clock() / 1000000U, arm_mis, circle_get_gpu_mhz(), circle_get_temperature(), alim);
  printf("[CARICO] %s\n", riga);
  if (righe < 12) {
    fp = fopen("/BMC64-DIAG.TXT", "a");
    if (fp != NULL) {
      fprintf(fp, "\n-- il carico dei core (voce 429), apertura del menu %d --\n   %s\n", righe + 1, riga);
      fclose(fp);
      righe++;
    }
  }
  carico_n = 0;
  carico_lunghi = 0;
  carico_distanti = 0;
  carico_pres_fine_prima = 0;
  carico_emu = 0;
  carico_cedi = 0;
  carico_pres = 0;
  carico_pav = 0;
  carico_quadro = 0;
  carico_emu_max = 0;
  carico_cedi_max = 0;
  carico_pres_max = 0;
  carico_quadro_max = 0;
}

void vsyncarch_init(void) {
}




int video_arch_get_active_chip(void) {
  if (machine_class == VICE_MACHINE_C128 && menu_active_display_is_vdc()) {
    return VIDEO_CHIP_VDC;
  }
  return VIDEO_CHIP_VICII;
}





#define JOYPAD_FIRE2_BIT 0x20
#define JOYPAD_FIRE3_BIT 0x40

static int valore_digitale(int v) {
  int d = v & 0x1f;

  if (v & FIRE2_BIT_MASK) {
    d |= JOYPAD_FIRE2_BIT;
  }
  if (v & FIRE3_BIT_MASK) {
    d |= JOYPAD_FIRE3_BIT;
  }

  return d;
}


void vic20_sys_dal_nome_tick(void);
void kbd_tyn215_battito(void);

void vsyncarch_presync(void) {
  bmc_giri[1]++;
  bmc_dove = DOVE_SINCRONIA;


  if (bmc_blocco_scritto) {
    bmc_blocco_scritto = 0;
    passo_nota("ripartito: BLOCCO.TXT era un'attesa lunga");
  }
  kbdbuf_flush();
  vic20_sys_dal_nome_tick();
  kbd_tyn215_battito();


  emux_real_drive_tick();
}



























































































































#define DISCHETTI_OGNI_FOTOGRAMMI 30

extern int circle_file_da_sincronizzare(int fildes);



static int stdio_in_sospeso(FILE *fd) {
  return (fd->_flags & __SWR) != 0 && fd->_bf._base != NULL &&
         fd->_p > fd->_bf._base;
}

static void dischetti_sulla_scheda(void) {
  int modo = menu_get_drive_flush();
  unsigned int u, d;

  if (modo == DRIVE_FLUSH_ON_DETACH) {
    return;
  }
  for (u = 0; u < NUM_DISK_UNITS; u++) {
    diskunit_context_t *unita = diskunit_context[u];
    if (unita == NULL) {
      continue;
    }
    for (d = 0; d < NUM_DRIVES; d++) {
      drive_t *drive = unita->drives[d];
      disk_image_t *image;
      FILE *fd;
      unsigned long da;
      int fatto = 0;

      if (drive == NULL) {
        continue;
      }


      image = file_system_get_image(u + 8, d);
      if (image == NULL || image->device != DISK_IMAGE_DEVICE_FS ||
          image->read_only) {
        continue;
      }

      if (drive->read_write_mode == 0 || (drive->led_status & 1)) {
        continue;
      }
      da = circle_get_ticks();
      if (drive->image != NULL && drive->GCR_dirty_track) {
        drive_gcr_data_writeback(drive);
        fatto = 1;
      }



      if (d == 0 && unita->wd1770 != NULL) {
        wd1770_flush(unita->wd1770);
      }
      fd = (FILE *)fsimage_fd_get(image);
      if (fd == NULL) {
        continue;
      }
      if (stdio_in_sospeso(fd)) {
        fflush(fd);
        fatto = 1;
      }
      if (circle_file_da_sincronizzare(fileno(fd))) {
        fsync(fileno(fd));
        fatto = 1;
      }
      if (!fatto) {
        continue;
      }




      if (modo == DRIVE_FLUSH_ON_WRITE_LOGGED) {
        log_message(LOG_DEFAULT, "BMC64: disk unit %u drive %u flushed in %lu us",
                    u + 8, d, circle_get_ticks() - da);
      }
    }
  }
}












static unsigned long bmc_pet_quadro_us = 0;
static unsigned long bmc_pet_credito_us = 0;
static unsigned long bmc_pet_saltati = 0;
static uint32_t bmc_maschera_rimandata = 0;

static unsigned long bmc_periodo_modo_us(void) {
  unsigned long period = 20000UL;
  if (vic_canvas != NULL && vic_canvas->refreshrate > 1.0) {
    period = (unsigned long)(1000000.0 / vic_canvas->refreshrate + 0.5);
  }
  return period;
}






extern int bmc_pet_righe_testo(void) __attribute__((weak));
extern int bmc_pet_righe_usate;
extern void emux_pet_rifai_ritaglio(void);

static void bmc_pet_guarda_righe(void) {
  static int chiesto = -1;
  int righe;
  if (machine_class != VICE_MACHINE_PET || bmc_pet_righe_testo == NULL) {
    return;
  }
  righe = bmc_pet_righe_testo();
  if (righe <= 200 || righe > 256) {
    righe = 200;
  }
  if (righe == bmc_pet_righe_usate) {
    chiesto = -1;
  } else if (righe != chiesto) {
    chiesto = righe;
    emux_pet_rifai_ritaglio();
  }
}

static void bmc_pet_misura_quadro(void) {
  static CLOCK clk_prima = 0;
  const CLOCK clk_ora = maincpu_clk;
  const unsigned long modo = bmc_periodo_modo_us();
  unsigned long quadro = 0;

  if (machine_class != VICE_MACHINE_PET) {
    clk_prima = 0;
    bmc_pet_quadro_us = 0;
    return;
  }

  if (clk_prima != 0 && clk_ora > clk_prima) {
    const long cps = machine_get_cycles_per_second();
    if (cps > 0) {
      const double us = (double)(clk_ora - clk_prima) * 1000000.0 / (double)cps;
      if (us >= (double)modo / 2.0 && us <= (double)modo * 2.0) {
        quadro = (unsigned long)(us + 0.5);
      }
    }
  }
  clk_prima = clk_ora;
  bmc_pet_quadro_us = quadro;
}


static int bmc_pet_salta_presentazione(int warp) {
  const unsigned long modo = bmc_periodo_modo_us();
  const unsigned long quadro = bmc_pet_quadro_us;

  {

    static int stato_prima = -1;
    static int dette = 0;
    if (quadro != 0 && !warp && !raspi_boot_warp) {
      const int veloce = quadro * 100UL < modo * 99UL;
      if (veloce != stato_prima && dette < 16) {
        dette++;
        printf("boot: pet ritmo quadro=%lu us modo=%lu us: %s\r\n", quadro, modo,
               veloce ? "il PET va piu' veloce dello schermo, una presentazione ogni tanto si salta"
                      : "ogni quadro a schermo");
      }
      stato_prima = veloce;
    }
  }
  if (warp || raspi_boot_warp || quadro == 0 || quadro * 100UL >= modo * 99UL) {
    bmc_pet_credito_us = modo;
    return 0;
  }
  bmc_pet_credito_us += quadro;
  if (bmc_pet_credito_us >= modo) {
    bmc_pet_credito_us -= modo;
    if (bmc_pet_credito_us >= modo) {
      bmc_pet_credito_us = 0;
    }
    return 0;
  }
  bmc_pet_saltati++;
  return 1;
}

void vsyncarch_postsync(void) {




  uint32_t ready_mask = 0;
  bmc_dove = DOVE_DOPO;

  carico_q_emu = meter_emu_start != 0 ? circle_get_ticks() - meter_emu_start : 0;
  carico_q_cedi = 0;
  carico_q_pres = 0;
  carico_q_pav = 0;
  carico_q_presentato = 0;





#ifdef HAVE_REALDEVICE


  raspi_opencbm_tick();
#endif


  if (ui_lettore_sid_tick()) {
    ready_mask |= FB_LAYER_MASK(FB_LAYER_UI);
  }
  emux_ensure_video();

  // This render will handle any OSDs we have. ODSs don't pause emulation.
  if (ui_enabled) {
    // The only way we can be here and have ui_enabled=1
    // is for an osd to be enabled.
    ui_render_now(-1); // only render top most menu
    ready_mask |= FB_LAYER_MASK(FB_LAYER_UI);
    ui_check_key();
  }

  if (statusbar_showing || vkbd_showing) {
    overlay_check();
    if (overlay_dirty) {
       ready_mask |= FB_LAYER_MASK(FB_LAYER_STATUS);
       overlay_dirty = 0;
    }
  }

  video_ticks += video_tick_inc;

  // This yield is important to let the fake kernel 'threads' run.
  {
    const unsigned long carico_t = circle_get_ticks();
    circle_yield();
    carico_q_cedi = circle_get_ticks() - carico_t;
  }

  video_frame_count++;
  if (video_frame_count == 1) {
    passo_nota("primo fotogramma");
  }
  if (raspi_boot_warp && video_frame_count > 120) {
    raspi_boot_warp = 0;
    circle_boot_complete();
    vsync_set_warp_mode(0);
  }




  if (!raspi_boot_warp && video_frame_count == 140) {
    menu_vidtrial_start();
  }
  menu_vidtrial_tick();
  menu_poweroff_tick();


  if (video_frame_count % DISCHETTI_OGNI_FOTOGRAMMI == 0) {
    dischetti_sulla_scheda();
  }

  // Hold for vsync unless warping or in boot warp.
  int raspi_warp;
  raspi_warp = vsync_get_warp_mode();



  unsigned long meter_emu_end = circle_get_ticks();






  {


    int mostra = (!raspi_boot_warp && !raspi_warp) || tela_ridisegnata;
    tela_ridisegnata = 0;
    if (mostra) {
      ready_mask |= FB_LAYER_MASK(FB_LAYER_VIC);
      if (machine_class == VICE_MACHINE_C128) {
        ready_mask |= FB_LAYER_MASK(FB_LAYER_VDC);
      }



    }




    bmc_pet_guarda_righe();
    bmc_pet_misura_quadro();
    if (bmc_pet_salta_presentazione(raspi_warp)) {
      bmc_maschera_rimandata |= ready_mask;
      ready_mask = 0;
    } else if (bmc_maschera_rimandata != 0) {
      ready_mask |= bmc_maschera_rimandata;
      bmc_maschera_rimandata = 0;
    }


    if (bmc_standard_evento != 0) {
      int hz = bmc_standard_evento;
      int esito = 1;
      bmc_standard_evento = 0;
      if (hz > 0 && circle_cambia_hz != NULL) {
        esito = circle_cambia_hz(hz);
      }
      if (menu_standard_fatto != NULL) {
        menu_standard_fatto(hz, esito);
      }
    }
    if (ready_mask != 0) {
      int sync = !raspi_boot_warp && !raspi_warp;
      if (ready_mask & (FB_LAYER_MASK(FB_LAYER_UI) |
                        FB_LAYER_MASK(FB_LAYER_STATUS))) {
        sync = 1;
      }
      {
        const unsigned long carico_t = circle_get_ticks();
        circle_present_fbl(ready_mask, sync);
        carico_pres_fine = circle_get_ticks();
        carico_q_pres = carico_pres_fine - carico_t;
        carico_q_presentato = 1;
      }
    }
  }



  //





  //

  //









  //



  {
    unsigned long period = 20000UL;
    if (vic_canvas != NULL && vic_canvas->refreshrate > 1.0) {
      period = (unsigned long)(1000000.0 / vic_canvas->refreshrate + 0.5);
    }




    pace_period_us = bmc_pet_quadro_us != 0 ? bmc_pet_quadro_us : period;


    fbl_periodo_macchina_us = period;










  }














  if (bmc_misura_sospesa) {
    pace_next_us = 0;
  }
  if (!raspi_boot_warp && !raspi_warp) {
    unsigned long period = pace_period_us;

    if (pace_next_us == 0) {
      pace_next_us = circle_get_ticks() + period;
    } else {
      const unsigned long carico_t = circle_get_ticks();
      while ((long)(pace_next_us - circle_get_ticks()) > 0) {

        circle_yield();
      }
      carico_q_pav = circle_get_ticks() - carico_t;
      pace_next_us += period;




      if ((long)(circle_get_ticks() - pace_next_us) > (long)(period * 4)) {
        pace_next_us = circle_get_ticks() + period;
      }
    }
  } else {
    pace_next_us = 0;
  }

  {
    unsigned long now = circle_get_ticks();







    if (bmc_misura_sospesa) {
      bmc_misura_sospesa = 0;
      meter_sospeso();
    } else if (meter_emu_start != 0 && !raspi_boot_warp) {
      meter_frame_done(meter_emu_end - meter_emu_start, now - meter_frame_start);
      if (!raspi_warp) {
        carico_quadro_fatto(now - meter_frame_start);
      }
    }
    meter_emu_start = now;
    meter_frame_start = now;
  }

  circle_check_gpio();

  int reset_demo = 0;

  // Do key press/releases and joy latches on the main loop.
  circle_lock_acquire();
  while (pending_emu_key.head != pending_emu_key.tail) {
    int i = pending_emu_key.head & PENDING_EMU_KEY_MASK;
    reset_demo = 1;
    if (vkbd_enabled) {
      // Kind of nice to have virtual keyboard's state
      // stay in sync with changes happening from USB
      // key events.
      vkbd_sync_event(pending_emu_key.key[i], pending_emu_key.pressed[i]);
    }
    if (pending_emu_key.pressed[i]) {




      keyboard_key_pressed(pending_emu_key.key[i], pending_emu_key.riga_shift[i] ? KBD_MOD_LSHIFT : 0);
    } else {
      keyboard_key_released(pending_emu_key.key[i], pending_emu_key.riga_shift[i] ? KBD_MOD_LSHIFT : 0);
    }
    pending_emu_key.head++;
  }



















  if (kbd_aspetta_ancora()) {
    if (alza_i_tasti < 3) {
      alza_i_tasti = 3;
    }
    if (++quanto_aspetto == 600) {
      log_message(LOG_DEFAULT,
                  "reset: un modificatore risulta premuto da 10 secondi, "
                  "smetto di tenere pulita la matrice");
    }
    if (quanto_aspetto >= 600) {
      alza_i_tasti = 0;
    }
  } else {
    quanto_aspetto = 0;
  }

  if (alza_i_tasti > 0) {
    alza_i_tasti--;
    keyboard_clear_keymatrix();
  }




  if (pending_emu_key.lost) {
    pending_emu_key.lost = 0;
    keyboard_clear_keymatrix();
    log_message(LOG_DEFAULT,
                "key queue overflowed, all keys lifted");
  }

  while (pending_emu_joy.head != pending_emu_joy.tail) {
    int i = pending_emu_joy.head & 0x7f;
    reset_demo = 1;


    {
      extern int ui_lettore_sid_joy(int porta, int tipo, int valore);
      if (!vkbd_enabled && ui_lettore_sid_joy(pending_emu_joy.port[i], pending_emu_joy.type[i], pending_emu_joy.value[i])) {
        pending_emu_joy.head++;
        continue;
      }
    }
    if (vkbd_enabled) {
      int value = pending_emu_joy.value[i];
      int devd = pending_emu_joy.device[i];


      if (devd < 0 || devd >= JOYDEV_NUM_JOYDEVS) {
        pending_emu_joy.head++;
        continue;
      }
      switch (pending_emu_joy.type[i]) {
      case PENDING_EMU_JOY_TYPE_ABSOLUTE:
        if (!vkbd_press[devd]) {
           if (value & 0x1 && !vkbd_up[devd]) {
             vkbd_up[devd] = 1;
             vkbd_nav_up();
           } else if (!(value & 0x1) && vkbd_up[devd]) {
             vkbd_up[devd] = 0;
           }
           if (value & 0x2 && !vkbd_down[devd]) {
             vkbd_down[devd] = 1;
             vkbd_nav_down();
           } else if (!(value & 0x2) && vkbd_down[devd]) {
             vkbd_down[devd] = 0;
           }
           if (value & 0x4 && !vkbd_left[devd]) {
             vkbd_left[devd] = 1;
             vkbd_nav_left();
           } else if (!(value & 0x4) && vkbd_left[devd]) {
             vkbd_left[devd] = 0;
           }
           if (value & 0x8 && !vkbd_right[devd]) {
             vkbd_right[devd] = 1;
             vkbd_nav_right();
           } else if (!(value & 0x8) && vkbd_right[devd]) {
             vkbd_right[devd] = 0;
           }
        }
        if (value & 0x10 && !vkbd_press[devd]) vkbd_nav_press(1, devd);
        else if (!(value & 0x10) && vkbd_press[devd]) vkbd_nav_press(0, devd);
        break;
      }
    } else {






      int jport = pending_emu_joy.port[i] - 1;
      if (jport < 0) {


        pending_emu_joy.head++;
        continue;
      }
      switch (pending_emu_joy.type[i]) {
      case PENDING_EMU_JOY_TYPE_ABSOLUTE:
        joystick_set_value_absolute(jport,
                                  valore_digitale(pending_emu_joy.value[i]));
        joystick_set_potx(jport,
			  (pending_emu_joy.value[i] & POTX_BIT_MASK) >> 5);
        joystick_set_poty(jport,
			  (pending_emu_joy.value[i] & POTY_BIT_MASK) >> 13);
        if (pending_emu_joy.device[i] == JOYDEV_SPINNER) {






          int paddle = (pending_emu_joy.value[i] & POTX_BIT_MASK) >> 5;
          joystick_set_paddle_value(jport, (uint8_t)paddle);
        }
        break;
      case PENDING_EMU_JOY_TYPE_AND:
        joystick_set_value_and(jport,
                             valore_digitale(pending_emu_joy.value[i]));
        joystick_set_potx_and(jport,
			  (pending_emu_joy.value[i] & POTX_BIT_MASK) >> 5);
        joystick_set_poty_and(jport,
			  (pending_emu_joy.value[i] & POTY_BIT_MASK) >> 13);
        break;
      case PENDING_EMU_JOY_TYPE_OR:
        joystick_set_value_or(jport,
                            valore_digitale(pending_emu_joy.value[i]));
        joystick_set_potx_or(jport,
			  (pending_emu_joy.value[i] & POTX_BIT_MASK) >> 5);
        joystick_set_poty_or(jport,
			  (pending_emu_joy.value[i] & POTY_BIT_MASK) >> 13);
        break;
      default:
        break;
      }
    }
    pending_emu_joy.head++;
  }
  circle_lock_release();

  ui_handle_toggle_or_quick_func();

  if (reset_demo) {
    demo_reset_timeout();
  }

  if (raspi_demo_mode) {
    demo_check();
  }
  bmc_dove = DOVE_EMULA;
}

void vsyncarch_sleep(unsigned long delay) {
  bmc_dove = DOVE_ATTESA;
  // We don't sleep here. Instead, our pace is governed by the
  // wait for vertical blank in vsyncarch_postsync above. This
  // times our machine properly.
}

// Called by our special hook in vice to load palettes from
// memory.
palette_t *raspi_video_load_palette(int num_entries, char *name) {



  if (machine_class == VICE_MACHINE_C64DTV) {
    return NULL;
  }
  palette_t *palette = palette_create(num_entries, NULL);
  unsigned int *pal;
  // RASPI2 is for VDC
  if (strcmp(name, "RASPI2") == 0) {
     pal = raspi_get_palette(1, canvas_state[1].palette_index);
  } else {
     pal = raspi_get_palette(0, canvas_state[0].palette_index);
  }
  for (int i = 0; i < num_entries; i++) {
    palette->entries[i].red = pal[i * 3];
    palette->entries[i].green = pal[i * 3 + 1];
    palette->entries[i].blue = pal[i * 3 + 2];

  }
  return palette;
}

void set_raster_lines(int v, int v2) {
  raster_lines = v;
  raster2_lines = v2;
}





























#include "alarm.h"
#include "interrupt.h"

extern int c64u_turbo_scelto __attribute__((weak));
extern int c64u_turbo_div __attribute__((weak));
extern int c64u_turbo_resto __attribute__((weak));
extern int c64u_turbo_uno __attribute__((weak));
extern int maincpu_ba_low_flags __attribute__((weak));
extern int vicii_cycle(void) __attribute__((weak));
extern void vicii_steal_cycles(void) __attribute__((weak));
extern int vicii_c64u_senza_blocchi __attribute__((weak));
extern int vicii_c64u_perde __attribute__((weak));
extern int autostart_in_progress(void);
static const int c64u_turbo_tabella[16] = {1, 2, 3, 4, 6, 8, 10, 12, 14, 16, 20, 24, 32, 40, 48, 64};
static int c64u_turbo_menu = 1;
static int c64u_turbo_modo = 0;
static int c64u_turbo_bt = 1;
static int c64u_turbo_d031 = 0;
static int c64u_turbo_d030 = 0;
static int c64u_turbo_lento = 0;
static alarm_t *c64u_turbo_allarme = NULL;
static CLOCK c64u_turbo_reset_clk = 0;
static int c64u_turbo_vic_costo = 0;
static int c64u_turbo_vic_conto = 0;
int c64u_turbo_io = 0;
static CLOCK c64u_turbo_cia_clk[2] = { 0, 0 };
static int c64u_turbo_cia_dopo[2] = { 0, 0 };

static int c64u_turbo_c_e(void)
{
    static int c_e = -1;

    if (c_e < 0) {
        c_e = &c64u_turbo_scelto != NULL && &c64u_turbo_div != NULL && &c64u_turbo_resto != NULL && &c64u_turbo_uno != NULL;
    }
    return c_e;
}




static int c64u_turbo_fase_ora(void)
{
    return c64u_turbo_uno ? 1 : (c64u_turbo_resto > 0 ? c64u_turbo_div - c64u_turbo_resto : 0);
}



static int c64u_turbo_sottocicli(int mhz)
{
    return mhz == 64 ? 63 : (mhz == 48 ? 47 : mhz);
}

static int c64u_turbo_indice(int mhz)
{
    int i = 15;

    while (i > 0 && c64u_turbo_tabella[i] > mhz) {
        i--;
    }
    return i;
}


static int c64u_turbo_preferito(void)
{
    return c64u_turbo_indice(c64u_turbo_menu) | (c64u_turbo_bt ? 0x00 : 0x80);
}

static void c64u_turbo_ricalcola(void)
{
    int mhz = 1;
    int senza = 0;
    int fase;

    if (!c64u_turbo_c_e()) {
        return;
    }
    switch (c64u_turbo_modo) {
        case 1:
            mhz = c64u_turbo_menu;
            senza = !c64u_turbo_bt;
            break;
        case 2:
            mhz = c64u_turbo_tabella[c64u_turbo_d031 & 0x0f];
            senza = (c64u_turbo_d031 & 0x80) != 0;
            break;
        case 3:
            mhz = (c64u_turbo_d030 & 1) ? c64u_turbo_tabella[c64u_turbo_d031 & 0x0f] : 1;
            senza = (c64u_turbo_d031 & 0x80) != 0;
            break;
        default:
            break;
    }
    if (c64u_turbo_lento) {
        mhz = 1;
    }
    fase = c64u_turbo_fase_ora();
    c64u_turbo_scelto = c64u_turbo_sottocicli(mhz);
    c64u_turbo_div = autostart_in_progress() ? 1 : c64u_turbo_scelto;
    if (fase >= c64u_turbo_div) {
        fase = 0;
    }
    c64u_turbo_resto = c64u_turbo_scelto > 1 ? c64u_turbo_div - fase : 0;
    c64u_turbo_uno = 0;
    c64u_turbo_io = c64u_turbo_scelto > 1;
    c64u_turbo_vic_costo = mhz == 64 ? 1010 : (mhz == 48 ? 957 : (mhz == 40 ? 498 : (mhz == 32 ? 54 : 0)));
    if (&vicii_c64u_senza_blocchi != NULL && &vicii_c64u_perde != NULL) {
        vicii_c64u_senza_blocchi = senza;
        vicii_c64u_perde = senza && (mhz == 48 || mhz == 64);
    }
}


static void c64u_turbo_fine_lento(CLOCK offset, void *data)
{
    alarm_unset(c64u_turbo_allarme);
    c64u_turbo_lento = 0;
    c64u_turbo_ricalcola();
    printf("[C64U] turbo: 1 MHz per %lu cicli dopo il reset, poi %d sottocicli per ciclo\n",
           (unsigned long)(maincpu_clk - c64u_turbo_reset_clk), c64u_turbo_scelto);
}


void c64u_turbo_menu_scelto(int mhz)
{
    c64u_turbo_menu = (mhz >= 1 && mhz <= 64) ? mhz : 1;
    c64u_turbo_d031 = c64u_turbo_preferito();
    c64u_turbo_ricalcola();
}


void c64u_turbo_controllo(int modo)
{
    c64u_turbo_modo = (modo >= 0 && modo <= 3) ? modo : 0;
    c64u_turbo_ricalcola();
}


void c64u_turbo_badline(int on)
{
    c64u_turbo_bt = on ? 1 : 0;
    c64u_turbo_d031 = c64u_turbo_preferito();
    c64u_turbo_ricalcola();
}


int c64u_turbo_leggi_d031(void)
{
    return c64u_turbo_c_e() && c64u_turbo_modo >= 2 ? c64u_turbo_d031 : -1;
}

void c64u_turbo_scrivi_d031(uint8_t value)
{
    if (c64u_turbo_modo >= 2) {
        c64u_turbo_d031 = value;
        c64u_turbo_ricalcola();
    }
}

int c64u_turbo_leggi_d030(void)
{
    return c64u_turbo_c_e() && c64u_turbo_modo == 3 ? (0xfe | (c64u_turbo_d030 & 1)) : -1;
}

void c64u_turbo_scrivi_d030(uint8_t value)
{
    if (c64u_turbo_modo == 3) {
        c64u_turbo_d030 = value & 1;
        c64u_turbo_ricalcola();
    }
}


void c64u_turbo_d07x(int b)
{
    if (c64u_turbo_modo >= 2) {
        c64u_turbo_d031 = b ? c64u_turbo_preferito() : 0x00;
        c64u_turbo_ricalcola();
    }
}



void c64u_turbo_reset(void)
{
    if (!c64u_turbo_c_e()) {
        return;
    }
    if (c64u_turbo_modo >= 2) {
        c64u_turbo_d031 = 0x00;
        c64u_turbo_d030 = 0;
    }
    c64u_turbo_cia_dopo[0] = c64u_turbo_cia_dopo[1] = 0;
    if (maincpu_alarm_context != NULL) {
        if (c64u_turbo_allarme == NULL) {
            c64u_turbo_allarme = alarm_new(maincpu_alarm_context, "C64UTurbo", c64u_turbo_fine_lento, NULL);
        }
        if (c64u_turbo_allarme != NULL) {
            c64u_turbo_lento = 1;
            c64u_turbo_reset_clk = maincpu_clk;
            alarm_set(c64u_turbo_allarme, maincpu_clk + (CLOCK)(machine_get_cycles_per_second() * 417 / 100));
        }
    }
    c64u_turbo_ricalcola();
}


int c64u_turbo_posto(void)
{
    if (!c64u_turbo_c_e() || c64u_turbo_div < 1) {
        return 0;
    }
    return (c64u_turbo_fase_ora() * 8) / c64u_turbo_div;
}



static void c64u_turbo_phi2(void)
{
    while (maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context)) {
        alarm_context_dispatch(maincpu_alarm_context, maincpu_clk);
    }
    if (maincpu_int_status->irq_clk <= maincpu_clk) {
        maincpu_int_status->irq_delay_cycles++;
    }
    if (maincpu_int_status->nmi_clk <= maincpu_clk) {
        maincpu_int_status->nmi_delay_cycles++;
    }
    maincpu_clk++;
    maincpu_ba_low_flags &= ~1;
    maincpu_ba_low_flags |= vicii_cycle();
    if (maincpu_ba_low_flags & 1) {
        vicii_steal_cycles();
        maincpu_ba_low_flags &= ~1;
        while (maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context)) {
            alarm_context_dispatch(maincpu_alarm_context, maincpu_clk);
        }
    }
}


void c64u_turbo_aspetta_cia(void)
{
    if (c64u_turbo_c_e() && c64u_turbo_div > 1 && c64u_turbo_resto != c64u_turbo_div) {
        c64u_turbo_resto = c64u_turbo_div;
        c64u_turbo_phi2();
    }
}


void c64u_turbo_lettura_vic(void)
{
    if (c64u_turbo_c_e() && c64u_turbo_div > 1 && c64u_turbo_vic_costo > 0) {
        c64u_turbo_vic_conto += c64u_turbo_vic_costo;
        while (c64u_turbo_vic_conto >= 1000) {
            c64u_turbo_vic_conto -= 1000;
            if (--c64u_turbo_resto <= 0) {
                c64u_turbo_resto = c64u_turbo_div;
                c64u_turbo_phi2();
            }
        }
    }
}










void c64u_turbo_cia_scritta(int chip, int reg)
{
    if (c64u_turbo_c_e() && c64u_turbo_div > 1 && (reg & 0x0e) == 0x0e) {
        c64u_turbo_cia_clk[chip & 1] = maincpu_clk;
        c64u_turbo_cia_dopo[chip & 1] = 1;
    }
}

void c64u_turbo_cia_letta(int chip)
{
    if (c64u_turbo_cia_dopo[chip & 1]) {
        c64u_turbo_cia_dopo[chip & 1] = 0;
        if (c64u_turbo_c_e() && c64u_turbo_div > 1 && maincpu_clk >= c64u_turbo_cia_clk[chip & 1]
            && maincpu_clk < c64u_turbo_cia_clk[chip & 1] + 2) {
            c64u_turbo_resto = c64u_turbo_div;
            c64u_turbo_phi2();
        }
    }
}
