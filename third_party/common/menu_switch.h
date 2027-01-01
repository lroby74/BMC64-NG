/*
 * menu_switch.h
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

#ifndef RASPI_MENU_SWITCH_H
#define RASPI_MENU_SWITCH_H

#include "emux_api.h"

#define CONFIG_TXT_LINE_LEN 512





#define CMDLINE_LINE_LEN 1024




int audio_out_apply(int scelta);




int cmdline_opzione(const char *chiave, const char *valore);

int tvout_applica(int acceso);


int uscita_avvio_scegli(int board, int qemu, int n_display, int edid, int vga,
                        int blocco, int blocco_pi3, int composito, int cambi);
int uscita_avvio(int board, int qemu, int n_display, int edid);
const char *uscita_avvio_perche(void);


int porta_vga_leggi(void);
int porta_vga_scrivi(int porta);


int cmdline_cifra(const char *chiave);




int risoluzione_hdmi_leggi(void);
int switch_voce_risoluzione(int voglio_1080);
int switch_voce_attuale(void);


struct machine_entry;
int switch_custom_visibile(const struct machine_entry *e);
#define KEY_LEN 32
#define VALUE_LEN 96
#define DESC_LEN 64

typedef enum {
  BMC64_VIDEO_STANDARD_UNKNOWN,
  BMC64_VIDEO_STANDARD_NTSC,
  BMC64_VIDEO_STANDARD_PAL,
} BMC64VideoStandard;

typedef enum {
  BMC64_VIDEO_OUT_UNKNOWN,
  BMC64_VIDEO_OUT_HDMI,
  BMC64_VIDEO_OUT_COMPOSITE,
  BMC64_VIDEO_OUT_DPI,
} BMC64VideoOut;

struct machine_option {
   char key[KEY_LEN];
   char value[VALUE_LEN];
   struct machine_option *next;
};

struct machine_entry {
   int id;
   BMC64MachineClass class;
   BMC64VideoStandard video_standard;   
   BMC64VideoOut video_out;
   char desc[DESC_LEN];
   struct machine_option *options;
   struct machine_entry *next;





   int variante;



   int custom;



   int vero;
};

int load_machines(struct machine_entry** head);
void free_machines(struct machine_entry* head);
int switch_apply_files(struct machine_entry* ptr);


int switch_porta_principale(const struct machine_entry *e, int porta_vga);
int overclock_apply(int level, int pi_model);
int overclock_current(void);
int overclock_stock_mhz(void);


int gpuclock_apply(int level, int pi_model);
int gpuclock_current(void);
void gpuclock_di_serie(int pi_model, unsigned *core, unsigned *v3d);


int oc_livello_pct(int level);
int oc_livello_max(int pi_model);



int sdramclock_apply(int level, int pi_model);
int sdramclock_current(void);
int sdramclock_di_serie(void);



#define OCX_AUTO (-32768)
struct ocx_valori {
   int volt;
   int temp;
   int core;
   int v3d;
};
void ocx_limiti(int pi_model, int *core_min, int *core_max, int *v3d_min,
                int *v3d_max);
void ocx_current(struct ocx_valori *v);
int ocx_valido(const struct ocx_valori *v, int pi_model, int cpu_livello);
int ocx_apply(const struct ocx_valori *v, int pi_model);


int vidtrial_pending(void);
int vidtrial_accept(void);
int vidtrial_revert(void);

int vidtrial_timer_on(void);
int vidtrial_timer_set(int on);

// Apply a safe HDMI video mode
void switch_safe();
#endif
