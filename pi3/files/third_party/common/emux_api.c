/*
 * emu_api.c - emulator specific API functions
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

#include "emux_api.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "circle.h"
#include "overlay.h"
#include "menu.h"
#include "menu_switch.h"
#include "menu_timing.h"
#include "menu_usb.h"







struct menu_item *voce_tde[4];
struct menu_item *voce_iec[4];

// This maps an ascii char to the charset's index in chargen rom
const uint8_t ascii_to_petscii[256] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
    0x00, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x64,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x5f,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x5e};
int emux_machine_class = BMC64_MACHINE_CLASS_UNKNOWN;

int emux_mega65 = 0;



#ifdef BMC64_C64U
int emux_c64u = 1;
const char emux_c64u_firma[] = "[C64U] il kernel del C64 Ultimate (kernel*.img.c64u): le impostazioni in /settings-c64u.txt";
#else
int emux_c64u = 0;
const char emux_c64u_firma[] = "";
#endif
int emux_classe_voci(void) {
  if (emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64) {
    return BMC64_MACHINE_CLASS_C64U;
  }
  return emux_mega65 ? BMC64_MACHINE_CLASS_MEGA65 : emux_machine_class;
}

int emux_max_machine(void) {
  static int v = -1;

  if (v < 0 && emux_machine_class != BMC64_MACHINE_CLASS_UNKNOWN) {
    v = emux_machine_class == BMC64_MACHINE_CLASS_C64 && !emux_c64u && cmdline_cifra("max_machine") == 1 && cmdline_cifra("lettore_sid") != 1;
    if (v) {
      printf("[MAX] la macchina e' la MAX Machine: /settings-max.txt, /vicerc-max, la cartella /MAX\n");
    }
  }
  return v > 0;
}
int vic_showing;
int vdc_showing;
int vic_enabled = 1;
int vdc_enabled;

// Ring buffer for key latch events
struct pending_emu_key_s pending_emu_key;


volatile int emu_tasto_riga_shift = 0;
int emux_mega65_riga_shift = 0;
int emux_tasti_con_riga_shift(void) {
  return emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU || emux_mega65_riga_shift;
}

// Ring buffer for joy latch events
struct pending_emu_joy_s pending_emu_joy;

struct CanvasState canvas_state[2];

// queue a key for press/release for the main loop
void emux_key_interrupt(long key, int pressed) {
  circle_lock_acquire();
  emux_key_interrupt_locked(key, pressed);
  circle_lock_release();
}

// Same as above except can call while already holding the lock
void emux_key_interrupt_locked(long key, int pressed) {
  int i;




  if (pending_emu_key.tail - pending_emu_key.head >= PENDING_EMU_KEY_SIZE) {
    pending_emu_key.lost = 1;
    return;
  }
  i = pending_emu_key.tail & PENDING_EMU_KEY_MASK;
  pending_emu_key.key[i] = key;
  pending_emu_key.pressed[i] = pressed;
  pending_emu_key.riga_shift[i] = emu_tasto_riga_shift;
  pending_emu_key.tail++;
}

// Queue a joy latch change for the main loop
void emux_joy_interrupt(int type, int port, int device, int value) {
  circle_lock_acquire();
  if (pending_emu_joy.tail - pending_emu_joy.head < 128) {
    int i = pending_emu_joy.tail & 0x7f;
    pending_emu_joy.type[i] = type;
    pending_emu_joy.port[i] = port;
    pending_emu_joy.device[i] = device;
    pending_emu_joy.value[i] = value;
    pending_emu_joy.tail++;
  }
  circle_lock_release();
}

// This makes sure we are showing what the enable flags say we should
// be showing.
void emux_ensure_video(void) {
  if (vic_enabled && !vic_showing) {
     circle_show_fbl(FB_LAYER_VIC);
     vic_showing = 1;
  } else if (!vic_enabled && vic_showing) {
     circle_hide_fbl(FB_LAYER_VIC);
     vic_showing = 0;
  }

  if (vdc_enabled && !vdc_showing) {
     circle_show_fbl(FB_LAYER_VDC);
     vdc_showing = 1;
  } else if (!vdc_enabled && vdc_showing) {
     circle_hide_fbl(FB_LAYER_VDC);
     vdc_showing = 0;
  }

  if ((statusbar_enabled && !statusbar_showing) ||
         (vkbd_enabled && !vkbd_showing)) {
     if (statusbar_enabled && !statusbar_showing) {
        statusbar_showing = 1;
     }
     if (vkbd_enabled && !vkbd_showing) {
        vkbd_showing = 1;
     }
     if (statusbar_showing || vkbd_showing) {
        circle_show_fbl(FB_LAYER_STATUS);
     }
  } else if ((!statusbar_enabled && statusbar_showing) ||
                 (!vkbd_enabled && vkbd_showing)) {
     if (!statusbar_enabled && statusbar_showing) {
        statusbar_showing = 0;
     }
     if (!vkbd_enabled && vkbd_showing) {
        vkbd_showing = 0;
     }
     if (!statusbar_showing && !vkbd_showing) {
        circle_hide_fbl(FB_LAYER_STATUS);
     }
  }

  if (ui_enabled && !ui_showing) {
     circle_show_fbl(FB_LAYER_UI);
     ui_showing = 1;
  }
}








extern int bmc_pet_righe_testo(void) __attribute__((weak));
int bmc_pet_righe_usate = 200;
static struct {
  int valido, hcenter, vcenter, hborder, vborder, hintstr, vintstr, use_hintstr, use_vintstr, zlayer;
  double h_stretch, v_stretch, lpad, rpad, tpad, bpad;
} bmc_ritaglio_vic;



void emux_pet_rifai_ritaglio(void) {
  if (bmc_ritaglio_vic.valido) {
    emux_apply_video_adjustments(FB_LAYER_VIC, bmc_ritaglio_vic.hcenter, bmc_ritaglio_vic.vcenter,
        bmc_ritaglio_vic.hborder, bmc_ritaglio_vic.vborder, bmc_ritaglio_vic.h_stretch, bmc_ritaglio_vic.v_stretch,
        bmc_ritaglio_vic.hintstr, bmc_ritaglio_vic.vintstr, bmc_ritaglio_vic.use_hintstr, bmc_ritaglio_vic.use_vintstr,
        bmc_ritaglio_vic.lpad, bmc_ritaglio_vic.rpad, bmc_ritaglio_vic.tpad, bmc_ritaglio_vic.bpad,
        bmc_ritaglio_vic.zlayer);
  }
}

void emux_apply_video_adjustments(int layer,
      int hcenter, int vcenter,
      int hborder, int vborder, double h_stretch, double v_stretch,
      int hintstr, int vintstr,
      int use_hintstr, int use_vintstr,
      double lpad, double rpad, double tpad, double bpad,
      int zlayer) {
  if (layer == FB_LAYER_VIC) {
    bmc_ritaglio_vic.valido = 1;
    bmc_ritaglio_vic.hcenter = hcenter; bmc_ritaglio_vic.vcenter = vcenter;
    bmc_ritaglio_vic.hborder = hborder; bmc_ritaglio_vic.vborder = vborder;
    bmc_ritaglio_vic.h_stretch = h_stretch; bmc_ritaglio_vic.v_stretch = v_stretch;
    bmc_ritaglio_vic.hintstr = hintstr; bmc_ritaglio_vic.vintstr = vintstr;
    bmc_ritaglio_vic.use_hintstr = use_hintstr; bmc_ritaglio_vic.use_vintstr = use_vintstr;
    bmc_ritaglio_vic.lpad = lpad; bmc_ritaglio_vic.rpad = rpad; bmc_ritaglio_vic.tpad = tpad; bmc_ritaglio_vic.bpad = bpad;
    bmc_ritaglio_vic.zlayer = zlayer;
  }
  // Hide the layer. Can't show it here on the same loop so we have to
  // allow emux_ensure_video() to do it for us.  If the canvas is enabled, it
  // will be shown again and our new settings will take effect.
  int index;

  circle_hide_fbl(layer);
  if (layer == FB_LAYER_VIC) {
     vic_showing = 0;
     index = VIC_INDEX;
  } else if (layer == FB_LAYER_VDC) {
     vdc_showing = 0;
     index = VDC_INDEX;
  } else if (layer == FB_LAYER_UI) {
     index = -1;
     ui_showing = 0;
  } else {
     assert(0);
  }

  circle_set_zlayer_fbl(layer, zlayer);
  circle_set_padding_fbl(layer, lpad, rpad, tpad, bpad);
  circle_set_stretch_fbl(layer, h_stretch, v_stretch,
                         hintstr, vintstr, use_hintstr,
                         use_vintstr);

  if (index >= 0) {








    int bmc_larghezza = 1000;
    int bmc_pet80_voluto = -1;
    if (index == VIC_INDEX && emux_machine_class == BMC64_MACHINE_CLASS_PET &&
        canvas_state[index].gfx_w == 640 && hborder > 0) {
      bmc_pet80_voluto = 2 * hborder;
      hborder = bmc_pet80_voluto;
    }








    if (canvas_state[index].max_border_w > 0 &&
        hborder > canvas_state[index].max_border_w) {
      hborder = canvas_state[index].max_border_w;
    }
    if (canvas_state[index].max_border_h > 0 &&
        vborder > canvas_state[index].max_border_h) {
      vborder = canvas_state[index].max_border_h;
    }
    if (hborder < 0) {
      hborder = 0;
    }
    if (vborder < 0) {
      vborder = 0;
    }
    canvas_state[index].border_w = hborder;
    canvas_state[index].border_h = vborder;

    if (bmc_pet80_voluto > hborder) {
      bmc_larghezza = (int)((640L + 2L * hborder) * 1000L / (640L + 2L * bmc_pet80_voluto));
    }
    if (bmc_pet80_voluto >= 0) {
      static int dette229 = 0;
      if (dette229 < 16) {
        dette229++;
        printf("boot: pet 80 colonne bordo=%d (voluto %d) larghezza=%d/1000\r\n", hborder, bmc_pet80_voluto,
               bmc_larghezza);
      }
    }


    int bmc_altezza = 1000;
    if (index == VIC_INDEX && emux_machine_class == BMC64_MACHINE_CLASS_PET) {
      int righe = bmc_pet_righe_testo ? bmc_pet_righe_testo() : 200;
      if (righe <= 200 || righe > 256) {
        righe = 200;
      }
      int margine = (canvas_state[index].gfx_h + 2 * canvas_state[index].border_h - 200) / 2;
      const int finestra = canvas_state[index].gfx_h + 2 * canvas_state[index].max_border_h;
      if (margine < 0) {
        margine = 0;
      }
      const int voluta = righe + 2 * margine;
      if (righe > 200 && canvas_state[index].max_border_h > 0) {
        canvas_state[index].border_h = canvas_state[index].max_border_h;
        if (voluta > finestra) {
          bmc_altezza = (int)((long)finestra * 1000L / (long)voluta);
        }
      }
      bmc_pet_righe_usate = righe;
      static int dette232 = 0;
      if (dette232 < 16) {
        dette232++;
        printf("boot: pet righe del testo=%d margine=%d finestra=%d voluta=%d altezza=%d/1000\r\n", righe, margine,
               finestra, voluta, bmc_altezza);
      }
    }

    canvas_state[index].vis_w =
       canvas_state[index].gfx_w +
          canvas_state[index].border_w*2;
    canvas_state[index].vis_h =
       canvas_state[index].gfx_h +
          canvas_state[index].border_h*2;

    canvas_state[index].src_off_x =
       canvas_state[index].max_border_w -
           canvas_state[index].border_w;

    canvas_state[index].src_off_y =
       canvas_state[index].max_border_h -
           canvas_state[index].border_h;

    canvas_state[index].left =
       canvas_state[index].extra_offscreen_border_left +
           canvas_state[index].src_off_x;

    canvas_state[index].top =
       canvas_state[index].first_displayed_line *
           canvas_state[index].raster_skip +
              canvas_state[index].src_off_y;

    // Cut out is defined by top,left,vis_w,vis_h

    canvas_state[index].overlay_y =
       canvas_state[index].top +
            canvas_state[index].max_border_h +
                canvas_state[index].gfx_h + 2;

    canvas_state[index].overlay_x = canvas_state[index].left;

    circle_set_src_rect_fbl(layer,
           canvas_state[index].left,
           canvas_state[index].top,
           canvas_state[index].vis_w,
           canvas_state[index].vis_h);
    circle_set_larghezza_fbl(layer, bmc_larghezza);
    circle_set_altezza_fbl(layer, bmc_altezza);
  }

  if (layer == FB_LAYER_UI) {
    // Due to raster skip, we won't use top, recalculate it
    // as though raster skip was 1.
    int raster_skip = canvas_state[VIC_INDEX].raster_skip;
    int ui_top = canvas_state[VIC_INDEX].first_displayed_line +
       canvas_state[VIC_INDEX].max_border_h / raster_skip -
           canvas_state[VIC_INDEX].border_h / raster_skip;

    // For the UI, we inherit the same cutout as the VIC (but take
    // in account raster_skip)


    const int m65_f = emux_mega65 ? 2 : 1;
    circle_set_src_rect_fbl(layer,
           canvas_state[VIC_INDEX].left / m65_f,
           ui_top / m65_f,
           canvas_state[VIC_INDEX].vis_w / m65_f,
           canvas_state[VIC_INDEX].vis_h / raster_skip / m65_f);
  }

  circle_set_center_offset(layer,
           hcenter, vcenter);

  emux_geometry_changed(layer);
}

void emu_joy_interrupt_abs(int port, int device,
                           int js_up,
                           int js_down,
                           int js_left,
                           int js_right,
                           int js_fire,
                           int pot_x, int pot_y) {
  int val = 0;
  if (js_up) val |= 0x01;
  if (js_down) val |= 0x02;
  if (js_left) val |= 0x04;
  if (js_right) val |= 0x08;
  if (js_fire) val |= 0x10;
  add_pot_values(&val, pot_x, pot_y);
  emux_joy_interrupt(PENDING_EMU_JOY_TYPE_ABSOLUTE, port, device, val);
}


















static int spinner_soglia = 100;

void emu_spinner_set_sensitivity(int percento) {
  if (percento < 10) {
    percento = 10;
  }
  if (percento > 1000) {
    percento = 1000;
  }
  spinner_soglia = 10000 / percento;
}

static int spinner_acc[MAX_JOY_PORTS];
static int spinner_paddle[MAX_JOY_PORTS];
static int spinner_tasto[MAX_JOY_PORTS];

void emu_spinner_mouse(unsigned buttons, int wheel) {
  int tasto = buttons != 0 ? 1 : 0;
  int j;
  for (j = 0; j < MAX_JOY_PORTS; j++) {
    int passo = 0;
    if (joydevs[j].device != JOYDEV_SPINNER) {
      continue;
    }
    spinner_acc[j] += wheel * 100;
    if (spinner_acc[j] <= -spinner_soglia ||
        spinner_acc[j] >= spinner_soglia) {
      passo = spinner_acc[j] / spinner_soglia;
    }
    spinner_acc[j] -= passo * spinner_soglia;
    if (passo == 0 && tasto == spinner_tasto[j]) {
      continue;
    }
    spinner_paddle[j] += passo;
    if (spinner_paddle[j] < 0) {
      spinner_paddle[j] = 0;
    }
    if (spinner_paddle[j] > 255) {
      spinner_paddle[j] = 255;
    }
    spinner_tasto[j] = tasto;
    emux_joy_interrupt(PENDING_EMU_JOY_TYPE_ABSOLUTE, joydevs[j].port,
                       JOYDEV_SPINNER,
                       (tasto ? 0x10 : 0) | (spinner_paddle[j] << 5));
  }
}





void emu_spinner_alza(int j) {
  if (j < 0 || j >= MAX_JOY_PORTS) {
    return;
  }
  spinner_tasto[j] = 0;
  emux_joy_interrupt(PENDING_EMU_JOY_TYPE_ABSOLUTE, joydevs[j].port,
                     JOYDEV_SPINNER, spinner_paddle[j] << 5);
}









static unsigned long menu_vel_giri, menu_vel_ms, menu_vel_lenti, menu_vel_max_us, menu_vel_quadro_tot_us,
    menu_vel_quadro_max_us, menu_vel_ascolti, menu_vel_ascolto_max_us, menu_vel_ascolti_ora, menu_vel_ascolto_max_ora;
int menu_vel_lento = 0;




void menu_vel_ascolto(unsigned long us) {
  menu_vel_ascolti_ora++;
  if (us > menu_vel_ascolto_max_ora) {
    menu_vel_ascolto_max_ora = us;
  }
}

void menu_velocita_diag(char *buf, unsigned n) {
  if (buf == NULL || n == 0) {
    return;
  }
  if (menu_vel_giri == 0) {
    snprintf(buf, n, "non ancora aperto");
    return;
  }
  snprintf(buf, n, "l'ultima volta %lu giri in %lu ms (%lu al secondo), %lu oltre 30 ms, il piu' lungo %lu us; "
           "disegno e presentazione: media %lu us, il piu' lungo %lu us; ascoltatore del cursore: %lu volte, il piu' "
           "lungo %lu us",
           menu_vel_giri, menu_vel_ms, menu_vel_ms ? menu_vel_giri * 1000UL / menu_vel_ms : 0UL, menu_vel_lenti,
           menu_vel_max_us, menu_vel_quadro_tot_us / menu_vel_giri, menu_vel_quadro_max_us, menu_vel_ascolti,
           menu_vel_ascolto_max_us);
}

void menu_web_azioni(void);

void emu_pause_trap(uint16_t addr, void *data) {
  unsigned long vel_da, vel_prima, vel_giri = 0, vel_lenti = 0, vel_max = 0, vel_q_tot = 0, vel_q_max = 0;
  menu_about_to_activate();
  circle_usb_nota_menu();
  circle_show_fbl(FB_LAYER_UI);
  menu_vel_ascolti_ora = 0;
  menu_vel_ascolto_max_ora = 0;
  vel_da = vel_prima = circle_get_ticks();
  while (ui_enabled) {
    bmc_giri[1]++;
    bmc_dove = DOVE_MENU;



    circle_check_gpio();
    ui_check_key();

    ui_handle_toggle_or_quick_func();









    menu_poweroff_tick();

    {
      unsigned long q = circle_get_ticks();
      ui_render_single_frame();
      q = circle_get_ticks() - q;
      vel_q_tot += q;
      if (q > vel_q_max) {
        vel_q_max = q;
      }
    }


    if (bmc_condivisione_attiva) {
      circle_smb_giro(200000);


      menu_web_azioni();
    }
    menu_c64u_rete();
    hdmi_timing_hook();
    emux_ensure_video();







    {
      unsigned long ora = circle_get_ticks(), us = ora - vel_prima;
      vel_prima = ora;
      if (!bmc_condivisione_attiva) {
        vel_giri++;
        if (us > 30000UL) {
          vel_lenti++;
        }
        if (us > vel_max) {
          vel_max = us;
        }
      }
    }
  }

  if (vel_giri > 0) {
    menu_vel_giri = vel_giri;
    menu_vel_ms = (circle_get_ticks() - vel_da) / 1000UL;
    menu_vel_lenti = vel_lenti;
    menu_vel_max_us = vel_max;
    menu_vel_quadro_tot_us = vel_q_tot;
    menu_vel_quadro_max_us = vel_q_max;
    menu_vel_ascolti = menu_vel_ascolti_ora;
    menu_vel_ascolto_max_us = menu_vel_ascolto_max_ora;
    if (vel_giri >= 100 && vel_lenti * 10 >= vel_giri) {
      menu_vel_lento = 1;
    }








  }
  menu_about_to_deactivate();
  circle_hide_fbl(FB_LAYER_UI);
  bmc_dove = DOVE_EMULA;
}










volatile int emu_sid_in_pausa = 0;





extern int ui_lettore_sid_joy(int porta, int tipo, int valore);
extern void ui_lettore_sid_joy_attese(void);
static void lettore_joy_in_pausa(void) {
  while (pending_emu_joy.head != pending_emu_joy.tail) {
    int i = pending_emu_joy.head & 0x7f;
    if (!ui_lettore_sid_joy(pending_emu_joy.port[i], pending_emu_joy.type[i], pending_emu_joy.value[i])) {
      break;
    }
    pending_emu_joy.head++;
  }
  ui_lettore_sid_joy_attese();
}

void emu_sid_pausa_trap(uint16_t addr, void *data) {
  (void)addr;
  (void)data;
  while (emu_sid_in_pausa && !ui_enabled) {
    bmc_giri[1]++;
    bmc_dove = DOVE_PAUSA_SID;



    circle_check_gpio();
    lettore_joy_in_pausa();
    ui_handle_toggle_or_quick_func();




    menu_poweroff_tick();
    int strati = FB_LAYER_MASK(FB_LAYER_STATUS);
    if (ui_lettore_sid_pausa_tick()) {
      strati |= FB_LAYER_MASK(FB_LAYER_UI);
    }


    overlay_dirty = 0;
    circle_present_fbl(strati, 1);











    circle_yield();
  }
  emu_sid_in_pausa = 0;
  bmc_dove = DOVE_EMULA;
}



volatile int emu_c64u_in_pausa = 0;

void emu_c64u_pausa_trap(uint16_t addr, void *data) {
  (void)addr;
  (void)data;
  while (emu_c64u_in_pausa && !ui_enabled) {
    bmc_giri[1]++;
    bmc_dove = DOVE_PAUSA_SID;



    circle_check_gpio();
    ui_handle_toggle_or_quick_func();
    menu_poweroff_tick();
    menu_c64u_rete();
    overlay_dirty = 0;
    circle_present_fbl(FB_LAYER_MASK(FB_LAYER_STATUS), 1);
    circle_yield();
  }
  emu_c64u_in_pausa = 0;
  bmc_dove = DOVE_EMULA;
}

int is_ntsc() {
  int timing = circle_get_machine_timing();
  return
      timing == MACHINE_TIMING_NTSC_COMPOSITE ||
      timing == MACHINE_TIMING_NTSC_HDMI ||
      timing == MACHINE_TIMING_NTSC_CUSTOM_HDMI ||
      timing == MACHINE_TIMING_NTSC_DPI ||
      timing == MACHINE_TIMING_NTSC_CUSTOM_DPI;
}

int is_composite() {
  int timing = circle_get_machine_timing();


  return
      circle_composito_chiesto() ||
      timing == MACHINE_TIMING_NTSC_COMPOSITE ||
      timing == MACHINE_TIMING_PAL_COMPOSITE;
}






int emux_shader_escluso(void) {
  return emux_machine_class == BMC64_MACHINE_CLASS_PET;
}



int allow_shader() {
  if (is_composite()) {
    return 0;
  }

  if (emux_shader_escluso()) {
    return 0;
  }


#if !defined(__aarch64__) && RASPPI != 3
  if (circle_get_model() <= 3) {
    return 1;
  }
#endif



  return circle_shader_backend_available();
}






unsigned long raspi_meter_emu_avg_us = 0;




#define RIV_LINEE 8
#define RIV_LUNGO 12288
#define RIV_PRIMA 8192
#define RIV_DIFF 2048

int bmc_riverbero_livello = 0;
static const float riv_scelte[4][2] = {{1.8f, 0.0f}, {1.2f, 0.14f}, {1.8f, 0.24f}, {2.6f, 0.38f}};
static float riv_durata = 1.8f;

static float riv_linea[RIV_LINEE][RIV_LUNGO], riv_prima[2][RIV_PRIMA], riv_diff[2][2][RIV_DIFF];
static float riv_scuro[RIV_LINEE], riv_giro[RIV_LINEE], riv_basso[2];
static int riv_lunga[RIV_LINEE], riv_dove[RIV_LINEE], riv_diff_l[2], riv_primi[4], riv_ora, riv_ritardo;
static unsigned riv_hz = 0;
static float riv_durata_messa = 0.0f, riv_k_basso;

static void riv_vuota(void) {
  memset(riv_linea, 0, sizeof(riv_linea));
  memset(riv_prima, 0, sizeof(riv_prima));
  memset(riv_diff, 0, sizeof(riv_diff));
  memset(riv_scuro, 0, sizeof(riv_scuro));
  riv_basso[0] = riv_basso[1] = 0.0f;
}


static float riv_dieci_alla_meno(float x) {
  const float y = x * -2.302585f / 64.0f;
  float z = 1.0f + y * (1.0f + y * (0.5f + y * (0.1666667f + y * 0.0416667f)));
  int i;

  for (i = 0; i < 6; i++) {
    z *= z;
  }
  return z;
}


static int riv_campioni(int a_44100, unsigned hz, int posto) {
  const int l = (int)((float)a_44100 * (float)hz / 44100.0f + 0.5f);

  return l > posto ? posto : l < 1 ? 1 : l;
}

static void riv_prepara(unsigned hz) {
  static const short linee[RIV_LINEE] = {1187, 1361, 1553, 1733, 1949, 2129, 2371, 2609};
  static const short primi[4] = {331, 617, 887, 1361};
  int i;

  for (i = 0; i < RIV_LINEE; i++) {
    const int l = riv_campioni(linee[i], hz, RIV_LUNGO);

    if (l != riv_lunga[i]) {
      riv_lunga[i] = l;
      riv_dove[i] = 0;
    }
    riv_giro[i] = riv_dieci_alla_meno(3.0f * (float)l / (riv_durata * (float)hz));
  }
  for (i = 0; i < 4; i++) {
    riv_primi[i] = riv_campioni(primi[i], hz, RIV_PRIMA - 1);
  }
  riv_diff_l[0] = riv_campioni(142, hz, RIV_DIFF);
  riv_diff_l[1] = riv_campioni(379, hz, RIV_DIFF);
  riv_ritardo = riv_campioni(529, hz, RIV_PRIMA - 1);
  riv_k_basso = 1.0f - riv_dieci_alla_meno(2.7288f * 160.0f / (float)hz);
  riv_hz = hz;
  riv_durata_messa = riv_durata;
  riv_ora = 0;
  riv_vuota();
}

static inline float riv_diffondi(float x, float *linea, int *dove, int lunga, float g) {
  const float vecchio = linea[*dove], v = x - g * vecchio;

  linea[*dove] = v;
  if (++*dove >= lunga) {
    *dove = 0;
  }
  return vecchio + g * v;
}


static void riv_suona(int16_t *p, unsigned n, int canali, unsigned hz) {
  const float forza = riv_scelte[bmc_riverbero_livello & 3][1];
  static int diff_dove[2][2];
  unsigned i;

  riv_durata = riv_scelte[bmc_riverbero_livello & 3][0];
  if (hz != riv_hz || riv_durata != riv_durata_messa) {
    memset(diff_dove, 0, sizeof(diff_dove));
    riv_prepara(hz);
  }
  for (i = 0; i + (unsigned)canali <= n; i += (unsigned)canali) {
    float asciutto[2], x[2], v[RIV_LINEE], sala[2], somma = 0.0f, u;
    int c, k;

    asciutto[0] = (float)p[i];
    asciutto[1] = canali == 2 ? (float)p[i + 1] : asciutto[0];
    for (c = 0; c < 2; c++) {
      riv_basso[c] += riv_k_basso * (asciutto[c] - riv_basso[c]);
      riv_prima[c][riv_ora] = asciutto[c] - riv_basso[c] + 1e-3f;
      u = riv_prima[c][(riv_ora - riv_ritardo) & (RIV_PRIMA - 1)];
      sala[c] = 0.45f * riv_prima[c][(riv_ora - riv_primi[c]) & (RIV_PRIMA - 1)] + 0.33f * riv_prima[1 - c][(riv_ora - riv_primi[c + 2]) & (RIV_PRIMA - 1)];
      u = riv_diffondi(u, riv_diff[c][0], &diff_dove[c][0], riv_diff_l[0], 0.62f);
      x[c] = riv_diffondi(u, riv_diff[c][1], &diff_dove[c][1], riv_diff_l[1], 0.55f);
    }
    riv_ora = (riv_ora + 1) & (RIV_PRIMA - 1);
    for (k = 0; k < RIV_LINEE; k++) {
      riv_scuro[k] += 0.62f * (riv_linea[k][riv_dove[k]] - riv_scuro[k]);
      v[k] = riv_scuro[k] * riv_giro[k];
      somma += v[k];
    }
    somma *= 2.0f / RIV_LINEE;
    for (k = 0; k < RIV_LINEE; k++) {
      riv_linea[k][riv_dove[k]] = v[k] - somma + 0.5f * x[k & 1];
      if (++riv_dove[k] >= riv_lunga[k]) {
        riv_dove[k] = 0;
      }
    }
    sala[0] += v[0] - v[2] + v[4] - v[6];
    sala[1] += v[1] - v[3] + v[5] - v[7];
    if (canali == 1) {
      sala[0] = 0.7f * (sala[0] + sala[1]);
    }
    for (c = 0; c < canali; c++) {
      float y = asciutto[c] + forza * sala[c];

      p[i + c] = (int16_t)(y > 32767.0f ? 32767.0f : y < -32768.0f ? -32768.0f : y);
    }
  }
}


int bmc_riverbero_qui(void) {
  return bmc_riverbero_livello > 0 && emux_machine_class == BMC64_MACHINE_CLASS_C64 && emux_sid_quanti_brani() > 0;
}


void bmc_riverbero_suono(int16_t *p, unsigned n, int canali, unsigned hz) {
  static unsigned long ultimo = 0;
  static int era = 0;
  unsigned long ora;

  if (!bmc_riverbero_qui()) {
    era = 0;
    return;
  }
  ora = circle_get_ticks();
  if (era == 0 || ora - ultimo > 150000UL) {
    riv_vuota();
  }
  era = 1;
  ultimo = ora;
  riv_suona(p, n, canali == 2 ? 2 : 1, hz);
}

unsigned long raspi_meter_emu_max_us = 0;
unsigned long raspi_meter_frame_avg_us = 0;
unsigned raspi_meter_late_pct = 0;


unsigned raspi_meter_speed_pct = 0;


unsigned raspi_meter_speed_periodo_pct = 0;


unsigned raspi_meter_fps_x10 = 0;
