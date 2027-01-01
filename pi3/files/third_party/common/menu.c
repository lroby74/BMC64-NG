/*
 * menu.c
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

#include "menu.h"

#include <math.h>
#include <stdarg.h>
#include <assert.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// RASPI Includes
#include "emux_api.h"
#include "../smb/src/bmc_nas.h"
#include "../smb/src/bmc_web_ponte.h"
#include "crt_preset.h"
#include "zipsd.h"
#include "c64u_cfg.h"


static char *zip_etichetta(const char *nome) {
  size_t l = strlen(nome);
  return (l > 3 && strcasecmp(nome + l - 3, ".7z") == 0) ? "(7z)" : "(zip)";
}
#include "demo.h"
#include "joy.h"
#include "kbd.h"
#include "text.h"
#include "menu_confirm_osd.h"
#include "menu_reset_osd.h"
#include "menu_tape_osd.h"
#include "menu_timing.h"
#include "menu_usb.h"
#include "menu_wifi.h"
#include "menu_keyset.h"
#include "menu_switch.h"
#include "menu_gpio.h"
#include "ui_geometry.h"
#include "menu_quick_access.h"
#include "keymap_editor.h"
#include "menu_text_layout.h"
#include "overlay.h"
#include "sid_durata.h"
#include "e8b.h"
#include "csdb.h"
#include "p4w.h"
#include "modland.h"
#include "archivi.h"
#include "macchine.h"
#include "hvsc.h"
#include "radio_sid.h"
#include "radio_mp3.h"
#include "raspi_util.h"
#include "ui.h"
#include "usb_gamepad_defaults.h"
#include "wic64/config.h"

extern void reboot(void);














static int uscita_avvisata = 0;

static int salva_prima_di_uscire(void) {


  if (emux_prepare_shutdown() == 0) {
    uscita_avvisata = 0;
    return 0;
  }
  if (uscita_avvisata) {
    return 0;
  }
  uscita_avvisata = 1;
  if (ui_enabled) {


    ui_error("Cartridge file NOT saved. Choose again to quit anyway.");
  } else {
    overlay_avviso("NOT SAVED - AGAIN TO QUIT");
  }
  return -1;
}








static void prima_del_reset(const char *cosa) {


  emux_dischetti_prima_di_uscire();
  fflush(NULL);
  passo_nota(cosa);
  circle_sleep(500000);
}

static void riavvia(void) {
  if (salva_prima_di_uscire() == 0) {
    prima_del_reset("riavvio: mezzo secondo alla scheda, poi il reset");
    circle_usb_spegni_per_riavvio();
    reboot();
  }
}

static void spegni(void) {
  if (salva_prima_di_uscire() == 0) {
    prima_del_reset("spegnimento: mezzo secondo alla scheda, poi il reset");
    circle_poweroff();
  }
}











void menu_modo_sicuro_senza_macchina(void) {
  switch_safe();
  fflush(NULL);
  passo_nota("modo video sicuro (C= + F7) dalla pagina della macchina non partita: mezzo secondo alla scheda, poi il reset");
  circle_sleep(500000);
  circle_usb_spegni_per_riavvio();
  reboot();
}

void menu_modo_sicuro(void) {
  switch_safe();
  emux_prepare_shutdown();
  prima_del_reset("modo video sicuro (C= + F7): mezzo secondo alla scheda, poi il reset");
  circle_usb_spegni_per_riavvio();
  reboot();
}





#define NOME_PROGETTO "BMC64-NG"





















#define VERSIONE_BMC64_NG "2.0"

#ifdef RASPI_LITE
#define VARIANT_STRING "-Lite"
#else
#define VARIANT_STRING ""
#endif







const char *bmc64_version_string(void) {
  return NOME_PROGETTO VARIANT_STRING " (" __DATE__ " " __TIME__ ")";
}

#define DEFAULT_VICII_H_STRETCH 1200
#define DEFAULT_VICII_V_STRETCH 1000

#define DEFAULT_VIC_H_STRETCH 1450
#define DEFAULT_VIC_V_STRETCH 1000

#define DEFAULT_VDC_H_STRETCH 1450
#define DEFAULT_VDC_V_STRETCH 1000



#define OC_MSG "The new CPU clock only takes effect after a restart. " \
               "config.txt will be rewritten. Reboot now?"
#define GPU_MSG "The new GPU clock only takes effect after a restart. " \
                "config.txt will be rewritten. Reboot now?"


#define SDRAM_MSG "The new SDRAM clock only takes effect after a " \
                  "restart. Unstable SDRAM can corrupt data without " \
                  "freezing. If the Pi no longer starts, delete the " \
                  "BMC64-SDRAMCLOCK block in config.txt. Reboot now?"

#define OCX_MSG "Takes effect after a restart. If the Pi no longer " \
                "starts, delete the BMC64-OCEXTRA block in config.txt. " \
                "Reboot now?"





#define SWITCH_MSG "The Pi restarts with the new machine. " \
                   "The card will start it on any Pi 3, 4, 400, " \
                   "5 or 500. Reboot now?"



#define AUDIO_OUT_MSG "The sound device is chosen at boot. cmdline.txt " \
                      "is rewritten and the Pi reboots. Auto means: try " \
                      "HDMI first, fall back to the headphone jack if " \
                      "the display takes no audio. Jack needs a Pi that " \
                      "has one (not the 400, the CM4 or any Pi 5)."


#define AUDIO_OUT_SENZA_JACK_MSG "The sound device is chosen at boot. " \
                                 "cmdline.txt is rewritten and the Pi " \
                                 "reboots. This Pi has no headphone " \
                                 "jack: Auto means HDMI."

#define POWEROFF_MSG "Cuts the power. Press the keyboard power key " \
                     "(Fn+F10) to switch it back on." 

#define REBOOTPI_MSG "Restarts the Raspberry from scratch. Anything not " \
                     "saved is lost."





#define DUE_HDMI_MSG "Dual HDMI needs a restart here: the screen goes " \
                     "back to the firmware, the VDC to the other HDMI, " \
                     "no CRT shaders. Reboot now?"


#define HDMI_PRINCIPALE_MSG "The main screen and the HDMI sound go to the " \
                            "chosen port after a restart. HDMI 1: no CRT " \
                            "shader. C128 with Dual HDMI: the VIC-II goes " \
                            "there, the VDC to the other one. Reboot now?"


#define USB_SPEGNI_MSG "At every restart the USB ports are switched off " \
                       "for this long, so the devices start again from " \
                       "scratch. Reboot now?"
#define USB_SPEGNI_OFF_MSG "At every restart the USB ports stay " \
                           "powered, as by default. Reboot now?"

#define COMP50_MSG "The composite picture runs at " \
                   "50.125 Hz, like a real PAL C64. If the " \
                   "colors flicker on your TV, turn it Off. " \
                   "Reboot now?"
#define COMP50_OFF_MSG "The composite picture keeps the " \
                       "frame rate of the Raspberry firmware. " \
                       "Reboot now?"

#define PI5KMS_MSG "The Pi 5 scaler is off (pi5kms " \
                   "is not 1 in cmdline.txt): no CRT " \
                   "shader, and the CPU draws the " \
                   "picture, so Scaling Interpolation " \
                   "slows everything. Turn it on?"



#define SWITCH_TIMER_MSG "Without the timer, a machine whose video mode " \
                         "your display cannot show stays BLACK and does " \
                         "NOT come back by itself: config.txt must then " \
                         "be fixed on a PC. Turn the timer off?"

#define SWITCH_FAIL_MSG "The change was not saved: config.txt and " \
                        "cmdline.txt stay as they were. If the microSD " \
                        "is full, free some space on it and try again."

// For filename filters
typedef enum {
   FILTER_NONE,
   FILTER_DISK,
   FILTER_CART,
   FILTER_TAPE,
   FILTER_SNAP,
   FILTER_DIRS,
   FILTER_PRGS,
   FILTER_IDE64,





   FILTER_D81,


   FILTER_SID,


   FILTER_REU,



   FILTER_D64,
} FileFilter;

// These can be saved




static struct menu_item *sid_titolo_item;
static struct menu_item *sid_autore_item;
static struct menu_item *sid_diritti_item;
static struct menu_item *sid_brano_item;



static void sid_aggiorna_righe(void);


static void menu_attesa_brano(int passo);
static void menu_attesa_subito(void);
static struct menu_item *lettore_fuori(struct menu_item *root);
static void preferiti_fuori_dal_lettore(struct menu_item *root, struct menu_item *voce);

static void favm_mostra(void);
static void favm_aggiungi_adesso(void);
static void favm_mostra_switch(void);
static void favm_aggiungi_id(int id);
static void favm_mostra_azioni(int i);
static void favm_cambia(void);
static void favm_mostra_rinomina(void);
static void favm_su(void);
static void favm_togli(void);
static void favm_rinomina_applica(void);

struct menu_item *port_1_menu_item;
struct menu_item *port_2_menu_item;
struct menu_item *port_3_menu_item;
struct menu_item *port_4_menu_item;

struct menu_item *port_v8_menu_item[MAX_JOY_PORTS - 4];
int usb_pref[MAX_USB_DEVICES];
int usb_x_axis[MAX_USB_DEVICES];
int usb_y_axis[MAX_USB_DEVICES];
float usb_x_thresh[MAX_USB_DEVICES];
float usb_y_thresh[MAX_USB_DEVICES];
int usb_button_assignments[MAX_USB_DEVICES][MAX_USB_BUTTONS];
int usb_button_bits[MAX_USB_BUTTONS]; // never change



static int real_drive_wanted[4];




static struct menu_item *realdrive_log_item = NULL;
static struct menu_item *caps_led_item = NULL;
static struct menu_item *realdrive_respiro_item = NULL;
static struct menu_item *realdrive_veloce_item = NULL;

static struct menu_item *realdrive_commodore_item = NULL;



static int drive_commodore_cmdline = -1;
static int drive_commodore_da_settings = 0;


static int memoria_salvata = -1;
static void memoria_salvata_ora(void);




static const int realdrive_respiri[] = { 0, 1000, 2000, 5000 };
#define REALDRIVE_RESPIRI_NUM ((int)(sizeof(realdrive_respiri) / sizeof(realdrive_respiri[0])))
long keyset_codes[2][7];
long key_bindings[6];




#define DRIVE_MOD_1541II 1542
#define DRIVE_MOD_1551   1551
#define DRIVE_MOD_1571   1571
#define DRIVE_MOD_1571CR 1573
#define DRIVE_MOD_1581   1581


#define DRIVE_MOD_2000   2000
#define DRIVE_MOD_4000   4000
#define DRIVE_MOD_CMDHD  4844
#define DRIVE_MOD_2031   2031
#define DRIVE_MOD_2040   2040
#define DRIVE_MOD_3040   3040
#define DRIVE_MOD_4040   4040
#define DRIVE_MOD_1001   1001
#define DRIVE_MOD_8050   8050
#define DRIVE_MOD_8250   8250
#define DRIVE_MOD_9000   9000



extern int emux_attach_disk_image_drive(int unit, int drive, char *filename) __attribute__((weak));
extern void emux_detach_disk_drive(int unit, int drive) __attribute__((weak));
extern int emux_unit_is_dual(int unit) __attribute__((weak));

static int estensione_e(const char *nome, const char *est) {
  const char *p = strrchr(nome, '.');
  if (p == NULL) {
    return 0;
  }
  p++;
  while (*p && *est) {
    if ((*p | 32) != (*est | 32)) {
      return 0;
    }
    p++;
    est++;
  }
  return *p == '\0' && *est == '\0';
}




static int modello_per_immagine(const char *nome, int adesso);

static void modello_secondo_immagine(const char *nome, int unita) {












  emux_leave_real_drive(unita);
  emux_use_emulated_drive(unita);







  int ora = -1;
  int serve;
  emux_get_int_1(Setting_DriveNType, &ora, unita);
  if (ora < 0) {
    return;
  }
  serve = modello_per_immagine(nome, ora);
  if (serve != ora) {
    emux_set_int_1(Setting_DriveNType, serve, unita);
    emux_refresh_drive_items(unita);
  }
}









































static int modello_per_immagine(const char *nome, int adesso) {
  int pet = (emux_machine_class == BMC64_MACHINE_CLASS_PET);






  if (estensione_e(nome, "d1m") || estensione_e(nome, "d2m") || estensione_e(nome, "d4m")) {
    if (pet || adesso == DRIVE_MOD_2000 || adesso == DRIVE_MOD_4000) {
      return adesso;
    }
    return estensione_e(nome, "d4m") ? DRIVE_MOD_4000 : DRIVE_MOD_2000;
  }
  if (estensione_e(nome, "dhd")) {
    return pet ? adesso : DRIVE_MOD_CMDHD;
  }
  if (estensione_e(nome, "d81")) {
    if (pet || adesso == DRIVE_MOD_1581 || adesso == DRIVE_MOD_2000 ||
        adesso == DRIVE_MOD_4000) {
      return adesso;
    }
    return DRIVE_MOD_1581;
  }
  if (estensione_e(nome, "d71") || estensione_e(nome, "g71")) {
    return (pet || adesso == DRIVE_MOD_1571 || adesso == DRIVE_MOD_1571CR)
             ? adesso : DRIVE_MOD_1571;
  }
  if (estensione_e(nome, "d80") || estensione_e(nome, "d82")) {
    if (!pet || adesso == DRIVE_MOD_1001 || adesso == DRIVE_MOD_8050 ||
        adesso == DRIVE_MOD_8250) {
      return adesso;
    }
    return estensione_e(nome, "d82") ? DRIVE_MOD_8250 : DRIVE_MOD_8050;
  }
  if (estensione_e(nome, "d90")) {
    return pet ? DRIVE_MOD_9000 : adesso;
  }
  if (estensione_e(nome, "d64") || estensione_e(nome, "g64") || estensione_e(nome, "g41") ||
      estensione_e(nome, "d67") || estensione_e(nome, "p64") ||
      estensione_e(nome, "x64") || estensione_e(nome, "nib")) {
    switch (adesso) {
      case 1540:
      case 1541:
      case DRIVE_MOD_1541II:
      case DRIVE_MOD_1551:
      case 1570:
      case DRIVE_MOD_1571:
      case DRIVE_MOD_1571CR:
      case DRIVE_MOD_2031:
      case DRIVE_MOD_2040:
      case DRIVE_MOD_3040:
      case DRIVE_MOD_4040:
        return adesso;
      default:
        if (pet) {
          return estensione_e(nome, "d67") ? DRIVE_MOD_2040 : DRIVE_MOD_2031;
        }
        return DRIVE_MOD_1541II;
    }
  }
  return adesso;
}


char attached_disk_name[4][MAX_STR_VAL_LEN];






struct menu_item *voce_disco1[4][2];

void voci_disco1_aggiorna(int unita);
void voci_disco1_aggiorna(int unita) {
  int doppio;
  if (unita < 8 || unita > 11 || voce_disco1[unita - 8][0] == NULL) {
    return;
  }
  doppio = (emux_unit_is_dual != NULL) ? emux_unit_is_dual(unita) : 0;
  voce_disco1[unita - 8][0]->disabled = doppio ? 0 : 1;
  voce_disco1[unita - 8][1]->disabled = doppio ? 0 : 1;
}

void voci_disco1_aggiorna_tutte(void);
void voci_disco1_aggiorna_tutte(void) {
  int u;
  for (u = 8; u <= 11; u++) {
    voci_disco1_aggiorna(u);
  }
}





static int attacca_dal_menu(int unita, int meccanica, const char *nome, char *percorso) {
  if (meccanica == 0) {
    modello_secondo_immagine(nome, unita);
    if (emux_attach_disk_image(unita, percorso) < 0) {
      attached_disk_name[unita - 8][0] = '\0';
      return -1;
    }
    strcpy(attached_disk_name[unita - 8], nome);
    return 0;
  }
  if (emux_attach_disk_image_drive == NULL || emux_unit_is_dual == NULL) {
    return -3;
  }
  if (!emux_unit_is_dual(unita)) {
    return -2;
  }
  emux_leave_real_drive(unita);
  emux_use_emulated_drive(unita);
  return (emux_attach_disk_image_drive(unita, 1, percorso) < 0) ? -1 : 0;
}






















































































// Lower byte is BTN_ASSIGN_ constant. Upper byte is port or other arg.
unsigned int gpio_bindings[NUM_GPIO_PINS];

struct menu_item *drive_sounds_item;
struct menu_item *drive_sounds_vol_item;
struct menu_item *audio_out_item;
#if RASPPI >= 3
static struct menu_item *ventola_item;
static struct menu_item *pi3_scanline_item;
#endif


static struct menu_item *usb_spegni_item;

static struct menu_item *comp50_item;
static const int usb_spegni_scelte_ms[] = { 0, 1000, 1500, 2000, 3000, 5000 };
#define USB_SPEGNI_SCELTE \
  ((int)(sizeof(usb_spegni_scelte_ms) / sizeof(usb_spegni_scelte_ms[0])))
struct menu_item *tape_sounds_item;
struct menu_item *tape_sounds_vol_item;





static struct menu_item *menu_radice = NULL;











#define TASTI_RAPIDI 24
static const struct {
  int menu_id;
  long tasto;
  const char *chiave;
  const char *voce;
} tasti_rapidi[TASTI_RAPIDI] = {
  { MENU_HOTKEY_CF1,  KEYCODE_F1,  "hotkey_cf1",  "C= + F1 Hotkey" },
  { MENU_HOTKEY_CF2,  KEYCODE_F2,  "hotkey_cf2",  "C= + F2 Hotkey" },
  { MENU_HOTKEY_CF3,  KEYCODE_F3,  "hotkey_cf3",  "C= + F3 Hotkey" },
  { MENU_HOTKEY_CF4,  KEYCODE_F4,  "hotkey_cf4",  "C= + F4 Hotkey" },
  { MENU_HOTKEY_CF5,  KEYCODE_F5,  "hotkey_cf5",  "C= + F5 Hotkey" },
  { MENU_HOTKEY_CF6,  KEYCODE_F6,  "hotkey_cf6",  "C= + F6 Hotkey" },
  { MENU_HOTKEY_CF7,  KEYCODE_F7,  "hotkey_cf7",  "C= + F7 Hotkey" },
  { MENU_HOTKEY_CF8,  KEYCODE_F8,  "hotkey_cf8",  "C= + F8 Hotkey" },
  { MENU_HOTKEY_CF9,  KEYCODE_F9,  "hotkey_cf9",  "C= + F9 Hotkey" },
  { MENU_HOTKEY_CF10, KEYCODE_F10, "hotkey_cf10", "C= + F10 Hotkey" },
  { MENU_HOTKEY_CF11, KEYCODE_F11, "hotkey_cf11", "C= + F11 Hotkey" },
  { MENU_HOTKEY_CF12, KEYCODE_F12, "hotkey_cf12", "C= + F12 Hotkey" },
  { MENU_HOTKEY_TF1,  KEYCODE_F1,  "hotkey_tf1",  "CTRL + F1 Hotkey" },
  { MENU_HOTKEY_TF2,  KEYCODE_F2,  "hotkey_tf2",  "CTRL + F2 Hotkey" },
  { MENU_HOTKEY_TF3,  KEYCODE_F3,  "hotkey_tf3",  "CTRL + F3 Hotkey" },
  { MENU_HOTKEY_TF4,  KEYCODE_F4,  "hotkey_tf4",  "CTRL + F4 Hotkey" },
  { MENU_HOTKEY_TF5,  KEYCODE_F5,  "hotkey_tf5",  "CTRL + F5 Hotkey" },
  { MENU_HOTKEY_TF6,  KEYCODE_F6,  "hotkey_tf6",  "CTRL + F6 Hotkey" },
  { MENU_HOTKEY_TF7,  KEYCODE_F7,  "hotkey_tf7",  "CTRL + F7 Hotkey" },
  { MENU_HOTKEY_TF8,  KEYCODE_F8,  "hotkey_tf8",  "CTRL + F8 Hotkey" },
  { MENU_HOTKEY_TF9,  KEYCODE_F9,  "hotkey_tf9",  "CTRL + F9 Hotkey" },
  { MENU_HOTKEY_TF10, KEYCODE_F10, "hotkey_tf10", "CTRL + F10 Hotkey" },
  { MENU_HOTKEY_TF11, KEYCODE_F11, "hotkey_tf11", "CTRL + F11 Hotkey" },
  { MENU_HOTKEY_TF12, KEYCODE_F12, "hotkey_tf12", "CTRL + F12 Hotkey" },
};
static struct menu_item *hotkey_item[TASTI_RAPIDI];

static int tasto_rapido_indice(int menu_id) {
  int i;
  for (i = 0; i < TASTI_RAPIDI; i++) {
    if (tasti_rapidi[i].menu_id == menu_id) {
      return i;
    }
  }
  return -1;
}

static int tasto_rapido_da_chiave(const char *chiave) {
  int i;
  for (i = 0; i < TASTI_RAPIDI; i++) {
    if (strcmp(tasti_rapidi[i].chiave, chiave) == 0) {
      return i;
    }
  }
  return -1;
}





static void tasto_rapido_applica(int i) {
  struct menu_item *it = hotkey_item[i];
  if (it == NULL || it->value <= 0 || it->value >= it->num_choices) {
    kbd_set_hotkey_function(i, 0, BTN_ASSIGN_UNDEF);
  } else {
    kbd_set_hotkey_function(i, tasti_rapidi[i].tasto,
                            it->choice_ints[it->value]);
  }
}
struct menu_item *volume_item;
struct menu_item *statusbar_item;
struct menu_item *statusbar_padding_item;
struct menu_item *statusbar_info_item;

static unsigned long vidtrial_deadline = 0;
static int vidtrial_armed = 0;
#define VIDTRIAL_SECONDS 15


static const char *overclock_label(int level);
void show_overclock_menu(void);
void show_gpuclock_menu(void);
void show_sdramclock_menu(void);
void show_ocx_menu(void);


static struct menu_item *ocx_volt_item, *ocx_temp_item;
static struct menu_item *ocx_core_item, *ocx_v3d_item;
static struct ocx_valori ocx_scelti;
struct menu_item *tape_reset_with_machine_item;
struct menu_item *vkbd_transparency_item;

struct menu_item *palette_item[2];
struct menu_item *brightness_item[2];
struct menu_item *contrast_item[2];
struct menu_item *gamma_item[2];
struct menu_item *tint_item[2];
struct menu_item *saturation_item[2];

struct menu_item *warp_item;
struct menu_item *reset_confirm_item;




static struct menu_item *screenshot_stage_item, *screenshot_size_item;
static struct menu_item *screenshot_format_item;

static void screenshot_refresh_sizes(void) {
  if (!screenshot_size_item) return;
  int saved = screenshot_size_item->choice_ints[screenshot_size_item->value];
  int dw, dh, fw, fh, sw, sh, tw, th;
  circle_get_fbl_dimensions(FB_LAYER_UI, &dw, &dh, &fw, &fh, &sw, &sh, &tw, &th);
  const int widths[] = {320, 640, 800, 1024, 1280, 1600, 1920, 2560, 3840};
  screenshot_size_item->num_choices = 1;
  strcpy(screenshot_size_item->choices[0], "Original (HDMI limit)");
  screenshot_size_item->choice_ints[0] = 0;
  screenshot_size_item->value = 0;
  if (saved > dw) saved = dw;
  for (unsigned i = 0; i < sizeof(widths) / sizeof(widths[0]); ++i) {
    if (widths[i] > dw) continue;
    int n = screenshot_size_item->num_choices++;
    snprintf(screenshot_size_item->choices[n], MAX_MENU_STR, "%d px wide", widths[i]);
    screenshot_size_item->choice_ints[n] = widths[i];
    if (saved && widths[i] <= saved) screenshot_size_item->value = n;
  }
}

static int crt_shader_preview_layer(void);



extern void vsync_suspend_speed_eval(void) __attribute__((weak));






#define MENU_C64U_MHZ 25861
extern void c64u_turbo_imposta(int mhz) __attribute__((weak));
extern void c64u_turbo_menu_scelto(int mhz) __attribute__((weak));

static const int c64u_velocita[] = {1, 2, 3, 4, 6, 8, 10, 12, 14, 16, 20, 24, 32, 40, 48, 64,
                                    77};
#define C64U_VELOCITA ((int)(sizeof(c64u_velocita) / sizeof(c64u_velocita[0])))
static struct menu_item *c64u_mhz_item = NULL;
static int c64u_mhz = 1;






#define MENU_C64U_REGISTRI 25862
#define MENU_C64U_BADLINE 25864






#define MENU_C64U_FIRMWARE 25863
int c64u_ponte_accendi(int on) __attribute__((weak));
static int c64u_firmware = 0;
static struct menu_item *c64u_fw_item = NULL;



#define MENU_C64U_FW_FILE 25866
extern void c64u_ponte_scegli(const char *nome) __attribute__((weak));
extern int c64u_ponte_elenco(char (*nomi)[64], int max) __attribute__((weak));
static char c64u_fw_file[64];
static char c64u_fw_nomi[16][64];
static int c64u_fw_quanti;
static struct menu_item *c64u_fwf_item = NULL;
extern void c64u_turbo_controllo(int modo) __attribute__((weak));
extern void c64u_turbo_badline(int on) __attribute__((weak));
static struct menu_item *c64u_reg_item = NULL;
static struct menu_item *c64u_bt_item = NULL;
static int c64u_controllo = 0;
static int c64u_controllo_letto = 0;
static int c64u_badline = 1;
static const char *c64u_controlli[4] = {"Off", "Manual", "C64U Turbo Registers", "TurboEnable Bit"};
static const char *c64u_avvisi_controllo[4] = {"TURBO OFF", "TURBO MANUAL", "TURBO REGS $D031", "TURBO ENABLE $D030"};
static void c64u_controllo_applica(int modo);

static void c64u_applica(int mhz) {
  int i;

  for (i = 0; i < C64U_VELOCITA && c64u_velocita[i] != mhz; i++) {
  }
  if (i == C64U_VELOCITA) {
    i = 0;
    mhz = 1;
  }
  c64u_mhz = mhz;
  if (c64u_turbo_imposta != NULL) {
    c64u_turbo_imposta(mhz);
  }
  if (c64u_turbo_menu_scelto != NULL) {
    c64u_turbo_menu_scelto(mhz);
  }
  if (c64u_mhz_item != NULL) {
    c64u_mhz_item->value = i;
  }
  printf("[C64U] la CPU a %d MHz\n", mhz);
}

static void c64u_cambiata(struct menu_item *item) {
  char avviso[24];

  c64u_applica(item->choice_ints[item->value]);
  if (c64u_controllo == 0 && c64u_mhz > 1 && c64u_turbo_controllo != NULL) {

    c64u_controllo_applica(1);
    snprintf(avviso, sizeof(avviso), "CPU %d MHZ (MANUAL)", c64u_mhz);
  } else if (c64u_controllo == 2 && c64u_mhz > 64) {
    snprintf(avviso, sizeof(avviso), "CPU 64 MHZ (REGISTERS)");
  } else {
    snprintf(avviso, sizeof(avviso), "CPU %d MHZ", c64u_mhz);
  }
  overlay_avviso(avviso);
}








#define MENU_C64U_SCPU 25868
extern void c64u_turbo_scpu(int on) __attribute__((weak));
static struct menu_item *c64u_scpu_item = NULL;
static int c64u_scpu = 0;

static void c64u_353_grigie(void) {
  if (c64u_mhz_item != NULL) {
    c64u_mhz_item->disabled = c64u_controllo == 0;
  }
  if (c64u_scpu_item != NULL) {
    c64u_scpu_item->disabled = c64u_controllo == 0;
  }
}

static void c64u_353_scpu_manda(void) {
  if (c64u_turbo_scpu != NULL) {
    c64u_turbo_scpu(c64u_scpu && c64u_controllo != 0);
  }
}

static void c64u_353_turbo_controllo(int modo) {
  (c64u_turbo_controllo)(modo);
  c64u_353_grigie();
  c64u_353_scpu_manda();
}
#define c64u_turbo_controllo(m) c64u_353_turbo_controllo(m)

static void c64u_scpu_applica(int on) {
  c64u_scpu = on ? 1 : 0;
  if (c64u_scpu_item != NULL) {
    c64u_scpu_item->value = c64u_scpu;
  }
  c64u_353_scpu_manda();
  printf("[C64U] SuperCPU Detect (D0BC): %s%s\n", c64u_scpu ? "Enabled" : "Disabled",
         c64u_controllo == 0 ? " (Turbo Control Off: $D0BC come il VIC)" : "");
}

static void c64u_scpu_cambiato(struct menu_item *item) {
  c64u_scpu_applica(item->value);
  overlay_avviso(c64u_scpu ? "SUPERCPU DETECT ON" : "SUPERCPU DETECT OFF");
}

static void c64u_controllo_applica(int modo) {
  c64u_controllo = (modo >= 0 && modo <= 3) ? modo : 0;
  if (c64u_turbo_controllo != NULL) {
    c64u_turbo_controllo(c64u_controllo);
  }
  if (c64u_reg_item != NULL) {
    c64u_reg_item->value = c64u_controllo;
  }
  if (c64u_bt_item != NULL) {
    c64u_bt_item->disabled = c64u_controllo == 0;
  }
  printf("[C64U] Turbo Control: %s\n", c64u_controlli[c64u_controllo]);
}

static void c64u_controllo_cambiato(struct menu_item *item) {
  c64u_controllo_applica(item->value);
  overlay_avviso(c64u_avvisi_controllo[c64u_controllo]);
}

static void c64u_badline_applica(int on) {
  c64u_badline = on ? 1 : 0;
  if (c64u_turbo_badline != NULL) {
    c64u_turbo_badline(c64u_badline);
  }
  if (c64u_bt_item != NULL) {
    c64u_bt_item->value = c64u_badline;
  }
  printf("[C64U] Badline Timing: %s\n", c64u_badline ? "Enabled" : "Disabled");
}

static void c64u_badline_cambiato(struct menu_item *item) {
  c64u_badline_applica(item->value);
  overlay_avviso(c64u_badline ? "BADLINE TIMING ON" : "BADLINE TIMING OFF");
}



static void c64u_312f_grigie(void);
static void c64u_firmware_applica(int on) {
  int r;
  if (c64u_ponte_accendi == NULL) {
    return;
  }
  r = c64u_ponte_accendi(on ? 1 : 0);
  c64u_firmware = (on && r == 0) ? 1 : 0;
  c64u_312f_grigie();
  if (c64u_fw_item != NULL) {
    c64u_fw_item->value = c64u_firmware;
  }
  printf("[C64U] C64U Firmware: %s\n", c64u_firmware ? "On" : (on ? "Off (no firmware in /C64U)" : "Off"));
}

static void c64u_firmware_cambiato(struct menu_item *item) {
  const int voluto = item->value;
  c64u_firmware_applica(voluto);


  overlay_avviso(c64u_firmware ? "C64U FIRMWARE ON: EXPERIMENTAL"
                              : (voluto ? (c64u_fw_quanti > 0 ? "FIRMWARE NOT LOADED" : "NO FIRMWARE IN /C64U") : "C64U FIRMWARE OFF"));
}


static void c64u_fw_file_voce(void) {
  int i;
  if (c64u_fwf_item == NULL || c64u_fw_quanti <= 0) {
    return;
  }
  for (i = 0; i < c64u_fw_quanti; i++) {
    if (c64u_fw_file[0] != '\0' && strcasecmp(c64u_fw_nomi[i], c64u_fw_file) == 0) {
      c64u_fwf_item->value = i;
    }
  }
}

static void c64u_fw_file_cambiato(struct menu_item *item) {
  char avv[80];
  if (item->value < 0 || item->value >= c64u_fw_quanti) {
    return;
  }
  snprintf(c64u_fw_file, sizeof(c64u_fw_file), "%s", c64u_fw_nomi[item->value]);
  if (c64u_ponte_scegli != NULL) {
    c64u_ponte_scegli(c64u_fw_file);
  }
  printf("[C64U] Firmware file: %s%s\n", c64u_fw_file, c64u_firmware ? " (il firmware riparte)" : "");
  if (c64u_firmware) {
    c64u_firmware_applica(0);
    c64u_firmware_applica(1);
    if (!c64u_firmware) {
      overlay_avviso("FIRMWARE NOT LOADED");
      return;
    }
  }
  snprintf(avv, sizeof(avv), "FIRMWARE %s", c64u_fw_file);
  overlay_avviso(avv);
}

static void menu_c64u_voci(struct menu_item *root) {
  struct menu_item *c64u;
  int i;

  c64u_mhz_item = NULL;
  c64u_reg_item = NULL;
  c64u_bt_item = NULL;
  if (emux_machine_class != BMC64_MACHINE_CLASS_C64 || c64u_turbo_imposta == NULL) {
    return;
  }
  if (!emux_c64u) {


    printf("[C64U] C64U Turbo: solo nel kernel del C64 Ultimate (kernel*.img.c64u)\n");
    return;
  }
  c64u = ui_menu_add_folder(root, "C64U Turbo");
  c64u_mhz_item = ui_menu_add_multiple_choice(MENU_C64U_MHZ, c64u, "CPU Speed");
  c64u_mhz_item->num_choices = C64U_VELOCITA;
  c64u_mhz_item->value = 0;
  for (i = 0; i < C64U_VELOCITA; i++) {
    if (i == 0) {
      snprintf(c64u_mhz_item->choices[i], sizeof(c64u_mhz_item->choices[i]), "1 MHz (standard)");
    } else {
      snprintf(c64u_mhz_item->choices[i], sizeof(c64u_mhz_item->choices[i]), c64u_velocita[i] == 77 ? "%d MHz (Commodore 77)" : "%d MHz", c64u_velocita[i]);
    }
    c64u_mhz_item->choice_ints[i] = c64u_velocita[i];
    if (c64u_velocita[i] == c64u_mhz) {
      c64u_mhz_item->value = i;
    }
  }
  c64u_mhz_item->on_value_changed = c64u_cambiata;
  if (c64u_turbo_controllo != NULL) {
    c64u_reg_item = ui_menu_add_multiple_choice(MENU_C64U_REGISTRI, c64u, "Turbo Control");
    c64u_reg_item->num_choices = 4;
    for (i = 0; i < 4; i++) {
      snprintf(c64u_reg_item->choices[i], sizeof(c64u_reg_item->choices[i]), "%s", c64u_controlli[i]);
      c64u_reg_item->choice_ints[i] = i;
    }
    c64u_reg_item->value = c64u_controllo;
    c64u_reg_item->on_value_changed = c64u_controllo_cambiato;
    c64u_bt_item = ui_menu_add_multiple_choice(MENU_C64U_BADLINE, c64u, "Badline Timing");
    c64u_bt_item->num_choices = 2;
    snprintf(c64u_bt_item->choices[0], sizeof(c64u_bt_item->choices[0]), "Disabled");
    snprintf(c64u_bt_item->choices[1], sizeof(c64u_bt_item->choices[1]), "Enabled");
    c64u_bt_item->choice_ints[0] = 0;
    c64u_bt_item->choice_ints[1] = 1;
    c64u_bt_item->value = c64u_badline;
    c64u_bt_item->disabled = c64u_controllo == 0;
    c64u_bt_item->on_value_changed = c64u_badline_cambiato;
  }


  c64u_scpu_item = NULL;
  if (c64u_turbo_scpu != NULL && c64u_reg_item != NULL) {
    c64u_scpu_item = ui_menu_add_multiple_choice(MENU_C64U_SCPU, c64u, "SuperCPU Detect (D0BC)");
    c64u_scpu_item->num_choices = 2;
    snprintf(c64u_scpu_item->choices[0], sizeof(c64u_scpu_item->choices[0]), "Disabled");
    snprintf(c64u_scpu_item->choices[1], sizeof(c64u_scpu_item->choices[1]), "Enabled");
    c64u_scpu_item->choice_ints[0] = 0;
    c64u_scpu_item->choice_ints[1] = 1;
    c64u_scpu_item->value = c64u_scpu;
    c64u_scpu_item->on_value_changed = c64u_scpu_cambiato;
  }
  c64u_353_grigie();
  c64u_fw_item = NULL;
  if (c64u_ponte_accendi != NULL) {
    c64u_fw_item = ui_menu_add_multiple_choice(MENU_C64U_FIRMWARE, c64u, "C64U Firmware");
    c64u_fw_item->num_choices = 2;
    snprintf(c64u_fw_item->choices[0], sizeof(c64u_fw_item->choices[0]), "Off");
    snprintf(c64u_fw_item->choices[1], sizeof(c64u_fw_item->choices[1]), "On");
    c64u_fw_item->choice_ints[0] = 0;
    c64u_fw_item->choice_ints[1] = 1;
    c64u_fw_item->value = c64u_firmware;
    c64u_fw_item->on_value_changed = c64u_firmware_cambiato;
  }
  c64u_fwf_item = NULL;
  if (c64u_ponte_accendi != NULL && c64u_ponte_elenco != NULL) {
    c64u_fw_quanti = c64u_ponte_elenco(c64u_fw_nomi, 16);
    c64u_fwf_item = ui_menu_add_multiple_choice(MENU_C64U_FW_FILE, c64u, "Firmware file");
    if (c64u_fw_quanti <= 0) {
      c64u_fwf_item->num_choices = 1;
      snprintf(c64u_fwf_item->choices[0], sizeof(c64u_fwf_item->choices[0]), "(none in /C64U)");
      c64u_fwf_item->choice_ints[0] = 0;
      c64u_fwf_item->value = 0;
      c64u_fwf_item->disabled = 1;
    } else {
      c64u_fwf_item->num_choices = c64u_fw_quanti;
      c64u_fwf_item->value = 0;
      for (i = 0; i < c64u_fw_quanti; i++) {
        snprintf(c64u_fwf_item->choices[i], sizeof(c64u_fwf_item->choices[i]), "%s", c64u_fw_nomi[i]);
        c64u_fwf_item->choice_ints[i] = i;
      }
      c64u_fw_file_voce();
      c64u_fwf_item->on_value_changed = c64u_fw_file_cambiato;
    }
  }
}







#define MENU_C64U_AUDIO 25890
extern int c64u_audio_accendi(int on) __attribute__((weak));
extern void reu_c64u_senza_specchi(int si) __attribute__((weak));
static int c64u_audio = 0;
static struct menu_item *c64u_audio_voce = NULL;
static const char *c64u_audio_nomi[2] = {"Disabled", "Enabled"};

static void c64u_sid_applica(void);

static void c64u_audio_applica(int on) {
  c64u_audio = on ? 1 : 0;
  if (emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_audio_accendi != NULL) {
    if (!c64u_audio_accendi(c64u_audio) && c64u_audio) {
      c64u_audio = 0;
    }
  }
  if (c64u_audio_voce != NULL) {
    c64u_audio_voce->value = c64u_audio;
  }
  printf("[C64U] Ultimate Audio: %s\n", c64u_audio ? "Enabled ($DF20-$DFFF)" : "Disabled");
  c64u_sid_applica();
}

static void c64u_audio_cambiato(struct menu_item *item) {
  c64u_audio_applica(item->value);
}


static void c64u_audio_voci(struct menu_item *root) {
  struct menu_item *f;
  int i;

  c64u_audio_voce = NULL;
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || c64u_audio_accendi == NULL) {
    return;
  }
  if (reu_c64u_senza_specchi != NULL) {
    reu_c64u_senza_specchi(1);
  }
  for (f = root->first_child; f != NULL; f = f->next) {
    if (f->type == FOLDER && strcmp(f->name, "C64 and Cartridge Settings") == 0) {
      break;
    }
  }
  if (f == NULL) {
    f = ui_menu_add_folder(root, "C64 and Cartridge Settings");
  }
  c64u_audio_voce = ui_menu_add_multiple_choice(MENU_C64U_AUDIO, f, "Ultimate Audio");
  c64u_audio_voce->num_choices = 2;
  for (i = 0; i < 2; i++) {
    snprintf(c64u_audio_voce->choices[i], sizeof(c64u_audio_voce->choices[i]), "%s", c64u_audio_nomi[i]);
    c64u_audio_voce->choice_ints[i] = i;
  }
  c64u_audio_voce->value = c64u_audio;
  c64u_audio_voce->on_value_changed = c64u_audio_cambiato;
  c64u_audio_voce->disabled = c64u_firmware;
}







#define MENU_C64U_UCI 25887
extern int c64u_uci_accendi(int on) __attribute__((weak));
static int c64u_uci = 0;
static struct menu_item *c64u_uci_voce = NULL;
static int c64_uci = 1;
static struct menu_item *c64_uci_voce = NULL;
static int uci_768_mia = 0;
static int uci_768_prima = 0;
static const char *c64u_uci_nomi[2] = {"Disabled", "Enabled"};

static void c64u_uci_applica(int on) {
  c64u_uci = on ? 1 : 0;
  if (emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_uci_accendi != NULL) {
    if (!c64u_uci_accendi(c64u_uci) && c64u_uci) {
      c64u_uci = 0;
    }
  }
  if (c64u_uci_voce != NULL) {
    c64u_uci_voce->value = c64u_uci;
  }
  printf("[C64U] Command Interface: %s\n", c64u_uci ? "Enabled ($DF1C-$DF1F)" : "Disabled");
}

static void c64u_uci_cambiato(struct menu_item *item) {
  uci_768_mia = 0;
  c64u_uci_applica(item->value);
}




#define MENU_C64U_UCI_NOME 26020
extern int c64u_uci_elite __attribute__((weak));
static int c64u_uci_nome = 0;
static struct menu_item *c64u_uci_nome_voce = NULL;

static void c64u_uci_nome_applica(int elite) {
  c64u_uci_nome = elite ? 1 : 0;
  if (&c64u_uci_elite != NULL) {
    c64u_uci_elite = emux_c64u ? c64u_uci_nome : 0;
  }
  if (c64u_uci_nome_voce != NULL) {
    c64u_uci_nome_voce->value = c64u_uci_nome;
  }
}

static void c64u_uci_nome_cambiato(struct menu_item *item) {
  c64u_uci_nome_applica(item->value);
  printf("[C64U] Command Interface Name: %s\n", c64u_uci_nome ? "Ultimate 64-II" : "C64 Ultimate");
}









extern int emux_c64u_reu_modo(void) __attribute__((weak));
extern int emux_c64u_reu_cambia(int modo) __attribute__((weak));
extern int emux_c64u_reu_misura(int kb) __attribute__((weak));
extern void emux_c64u_reu_grigie(int si) __attribute__((weak));

static void c64u_312f_grigie(void) {
  if (c64u_audio_voce != NULL) {
    c64u_audio_voce->disabled = c64u_firmware;
  }
  if (c64u_uci_nome_voce != NULL) {
    c64u_uci_nome_voce->disabled = c64u_firmware;
  }
  if (c64u_uci_voce != NULL) {
    c64u_uci_voce->disabled = c64u_firmware;
  }
  if (emux_c64u_reu_grigie != NULL) {
    emux_c64u_reu_grigie(c64u_firmware);
  }
}


int menu_c64u_firmware_acceso(void) {
  return c64u_firmware;
}

void c64u_fw_impostazioni(int reu_modo, int reu_kb, int audio, int uci) {
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64) {
    return;
  }
  if (reu_kb > 0 && emux_c64u_reu_misura != NULL) {
    emux_c64u_reu_misura(reu_kb);
  }
  if (reu_modo >= 0 && emux_c64u_reu_modo != NULL && emux_c64u_reu_cambia != NULL && emux_c64u_reu_modo() >= 0 &&
      emux_c64u_reu_modo() != reu_modo) {
    emux_c64u_reu_cambia(reu_modo);
  }
  if (audio >= 0 && audio != c64u_audio) {
    c64u_audio_applica(audio);
  }
  if (uci >= 0 && uci != c64u_uci) {
    c64u_uci_applica(uci);
  }
}






























#define MENU_C64U_VOL_SD 25891
#define MENU_C64U_VOL_DEFAULT 25895
#define MENU_C64U_VOL_DIR 25896
extern void c64u_dos_volume_metti(int n, const char *dove) __attribute__((weak));
extern const char *c64u_dos_volume_dove(int n) __attribute__((weak));
static const char *const c64u_vol_nomi[4] = {"SD", "USB0", "USB1", "USB2"};
static const char *const c64u_vol_chiavi[4] = {"c64u_vol_sd", "c64u_vol_usb0", "c64u_vol_usb1", "c64u_vol_usb2"};
static char c64u_vol[4][256];
static struct menu_item *c64u_vol_voce[4] = {NULL, NULL, NULL, NULL};
static int c64u_vol_scelto = 0;
static void c64u_vol_premuto(struct menu_item *item);


static void c64u_vol_etichetta(int n) {
  const char *dove;
  size_t l, posto;

  if (c64u_vol_voce[n] == NULL) {
    return;
  }
  dove = c64u_dos_volume_dove != NULL ? c64u_dos_volume_dove(n) : c64u_vol[n];
  snprintf(c64u_vol_voce[n]->str_value, sizeof(c64u_vol_voce[n]->str_value), "%s", dove);
  l = strlen(dove);
  posto = sizeof(c64u_vol_voce[n]->displayed_value);
  if (l < posto) {
    snprintf(c64u_vol_voce[n]->displayed_value, posto, "%s", dove);
  } else {
    snprintf(c64u_vol_voce[n]->displayed_value, posto, "...%s", dove + l - (posto - 4));
  }
}

static void c64u_vol_applica(int n) {
  if (emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_dos_volume_metti != NULL) {
    c64u_dos_volume_metti(n, c64u_vol[n]);
  }
  c64u_vol_etichetta(n);
}

static void c64u_vol_applica_tutti(void) {
  int n;

  for (n = 0; n < 4; n++) {
    c64u_vol_applica(n);
  }
}


static void c64u_vol_voci(struct menu_item *f) {
  struct menu_item *v, *b;
  int n;

  v = ui_menu_add_folder(f, "Volumes");
  for (n = 0; n < 4; n++) {
    c64u_vol_voce[n] = ui_menu_add_button(MENU_C64U_VOL_SD + n, v, c64u_vol_nomi[n]);
    c64u_vol_voce[n]->on_value_changed = c64u_vol_premuto;
    c64u_vol_etichetta(n);
  }
  ui_menu_add_divider(v);
  b = ui_menu_add_button(MENU_C64U_VOL_DEFAULT, v, "Default volumes");
  b->on_value_changed = c64u_vol_premuto;
}


static void c64u_uci_voci(struct menu_item *root) {
  struct menu_item *f;
  int i;

  c64u_uci_voce = NULL;
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || c64u_uci_accendi == NULL) {
    return;
  }
  f = ui_menu_add_folder(root, "C64 and Cartridge Settings");
  c64u_uci_voce = ui_menu_add_multiple_choice(MENU_C64U_UCI, f, "Command Interface");
  c64u_uci_voce->num_choices = 2;
  for (i = 0; i < 2; i++) {
    snprintf(c64u_uci_voce->choices[i], sizeof(c64u_uci_voce->choices[i]), "%s", c64u_uci_nomi[i]);
    c64u_uci_voce->choice_ints[i] = i;
  }
  c64u_uci_voce->value = c64u_uci;
  c64u_uci_voce->on_value_changed = c64u_uci_cambiato;
  c64u_uci_voce->disabled = c64u_firmware;
  c64u_uci_nome_voce = NULL;
  if (&c64u_uci_elite != NULL) {
    c64u_uci_nome_voce = ui_menu_add_multiple_choice(MENU_C64U_UCI_NOME, f, "Command Interface Name");
    c64u_uci_nome_voce->num_choices = 2;
    snprintf(c64u_uci_nome_voce->choices[0], sizeof(c64u_uci_nome_voce->choices[0]), "C64 Ultimate");
    snprintf(c64u_uci_nome_voce->choices[1], sizeof(c64u_uci_nome_voce->choices[1]), "Ultimate 64-II");

    c64u_uci_nome_voce->choice_ints[0] = 0;
    c64u_uci_nome_voce->choice_ints[1] = 1;
    c64u_uci_nome_voce->value = c64u_uci_nome;
    c64u_uci_nome_voce->on_value_changed = c64u_uci_nome_cambiato;
    c64u_uci_nome_voce->disabled = c64u_firmware;
  }
  c64u_vol_voci(f);
}

















#define MENU_C64U_SID1 25881
#define MENU_C64U_SID2 25882
#define MENU_C64U_SID_SPLIT 25883
#define MENU_C64U_SID_MIRROR 25884
#define MENU_C64U_PAN1 25885
#define MENU_C64U_PAN2 25886
extern void c64u_sid_mappa_imposta(const signed char *mappa) __attribute__((weak));
extern void sid_c64u_lati_imposta(const int *lati) __attribute__((weak));
extern void c64u_sid_risorse(int quanti, const int *indirizzi) __attribute__((weak));
static int c64u_sid_indirizzo[2] = {1, 1};
static int c64u_sid_split = 0;
static int c64u_sid_specchi = 1;
static int c64u_sid_pan[2] = {5, 5};

static int c64u_sid_ulti_base[2] = {0x40, 0x40};
static int c64u_sid_ulti_maschera[2] = {0xfe, 0xfe};
static int c64u_sid_nel_lettore = 0;
static struct menu_item *c64u_sid_voce[13];
static struct menu_item *c64u_us_voce[9];
static const char *c64u_sid_split_nomi[8] = {"Off", "1/2 (A5)", "1/2 (A6)", "1/2 (A7)", "1/2 (A8)", "1/4 (A5,A6)", "1/4 (A5,A8)",
                                             "1/4 (A7,A8)"};
static const unsigned char c64u_sid_split_bit[8] = {0x00, 0x02, 0x04, 0x08, 0x10, 0x06, 0x12, 0x18};
static const char *c64u_sid_pan_nomi[11] = {"Left 5", "Left 4", "Left 3", "Left 2", "Left 1", "Center", "Right 1", "Right 2",
                                            "Right 3", "Right 4", "Right 5"};
static const char *c64u_sid_specchi_nomi[2] = {"Disabled", "Enabled"};






#define MENU_C64U_VOL_MASTER 25904
#define MENU_C64U_PAN_SL 25909
#define C64U_MIX_SERIE 180
static int c64u_mix_vol[5] = {24, 24, 24, 24, 24};
static int c64u_mix_pan[2] = {2, 8};



#define MENU_C64U_VOL_DT 25931
#define MENU_C64U_PAN_DT 25935
static int c64u_dt_vol[4] = {0, 0, 0, 0};
static int c64u_dt_pan[4] = {3, 7, 5, 5};
static struct menu_item *c64u_dt_voce[8];
extern void drive_sound_c64u_mixer(int unita, int sx, int dx) __attribute__((weak));
extern int drive_sound_c64u_guarda(int unita, int lato) __attribute__((weak));
extern void datasette_sound_c64u_mixer(int scrive, int sx, int dx) __attribute__((weak));
extern int datasette_sound_c64u_guarda(int scrive, int lato) __attribute__((weak));
static const char *c64u_mix_nomi[31] = {"OFF", "-42 dB", "-36 dB", "-30 dB", "-27 dB", "-24 dB", "-18 dB", "-17 dB", "-16 dB", "-15 dB", "-14 dB", "-13 dB", "-12 dB",
                                        "-11 dB", "-10 dB", "-9 dB", "-8 dB", "-7 dB", "-6 dB", "-5 dB", "-4 dB", "-3 dB", "-2 dB", "-1 dB", "0 dB", "+1 dB", "+2 dB",
                                        "+3 dB", "+4 dB", "+5 dB", "+6 dB"};
static const unsigned char c64u_mix_vol_val[31] = {0x00, 0x01, 0x02, 0x04, 0x06, 0x08, 0x10, 0x12, 0x14, 0x17, 0x1a, 0x1d, 0x20, 0x24, 0x28, 0x2d,
                                                   0x33, 0x39, 0x40, 0x48, 0x51, 0x5b, 0x66, 0x72, 0x80, 0x90, 0xa1, 0xb5, 0xcb, 0xe4, 0xff};
static const unsigned short c64u_mix_pan_val[11] = {0, 40, 79, 116, 150, 181, 207, 228, 243, 253, 256};
static int c64u_sid_g[8][2] = {{180, 180}, {180, 180}, {180, 180}, {180, 180}, {180, 180}, {180, 180}, {180, 180}, {180, 180}};
static int c64u_mix_due = 0;
extern void sid_c64u_mixer_imposta(const int *g, int serie) __attribute__((weak));
extern void sid_c64u_livello_accendi(int si) __attribute__((weak));
extern int sid_c64u_mixer_guarda(int chip, int lato) __attribute__((weak));
extern void c64u_audio_mixer_imposta(int lsx, int ldx, int rsx, int rdx) __attribute__((weak));
extern int c64u_audio_mixer_guarda(int quale) __attribute__((weak));




#define MENU_C64U_US 25911
#define MENU_C64U_US_MOTORE 25919
static int c64u_us[2][4] = {{0, 0, 0, 2}, {0, 0, 0, 2}};
static int c64u_us_motore = 1;
static int c64u_sid_di[8];
static const char *c64u_us_curve[7] = {"8580 Lo", "8580 Hi", "6581", "6581 Alt", "U2 Low", "U2 Mid", "U2 High"};
static const char *c64u_us_ris[2] = {"Low", "High"};
static const char *c64u_us_comb[2] = {"6581", "8580"};
static const char *c64u_us_digi[4] = {"Off", "Low", "Medium", "High"};
static const char *c64u_us_motori[2] = {"SID chips (VICE)", "UltiSID"};
static const int c64u_us_quante[4] = {7, 2, 2, 4};
static const char **const c64u_us_nomi[4] = {c64u_us_curve, c64u_us_ris, c64u_us_comb, c64u_us_digi};
extern void sid_ultisid_accendi(int si) __attribute__((weak));
extern int sid_ultisid_in_uso(void) __attribute__((weak));
extern void sid_ultisid_opzioni(int quale, int curva, int risonanza, int combinate, int digi) __attribute__((weak));
extern int sid_ultisid_guarda(int quale, int voce) __attribute__((weak));
extern void sid_ultisid_mappa(const int *di, int quanti) __attribute__((weak));


static int c64u_mix_guadagno(int vol, int pan, int lato) {
  const unsigned v = c64u_mix_vol_val[vol % 31], m = c64u_mix_vol_val[c64u_mix_vol[0] % 31];
  unsigned c = v == 0 || m == 0 ? 0 : (v * m + 0x40) >> 7;
  if (c > 0xff) {
    c = 0xff;
  }
  return (int)((c64u_mix_pan_val[(lato ? pan : 10 - pan) % 11] * c) >> 8);
}


static int c64u_dt_guadagno(int quale, int lato) {
  return c64u_dt_vol[quale] > 0 ? c64u_mix_guadagno(c64u_dt_vol[quale], c64u_dt_pan[quale], lato) : -1;
}


static int c64u_sid_quanti = 1;
static int c64u_sid_ind[8] = {0xd400, 0xd400, 0xd400, 0xd400, 0xd400, 0xd400, 0xd400, 0xd400};
static int c64u_sid_lato[8] = {1, 1, 1, 1, 1, 1, 1, 1};
static signed char c64u_sid_mappa[32];
static int c64u_sid_mappa_accesa = 0;


static unsigned char c64u_sid_offset(int i) {
  if (i <= 0 || i > 48) {
    return 0x01;
  }
  return (unsigned char)(i <= 32 ? 0x40 + 2 * (i - 1) : 0xE0 + 2 * (i - 33));
}


static unsigned char c64u_sid_finestra(int w) {
  return (unsigned char)(w < 32 ? 0x40 + 2 * w : 0xE0 + 2 * (w - 32));
}

static int c64u_sid_finestra_ind(int w) {
  return w < 32 ? 0xd400 + 0x20 * w : 0xde00 + 0x20 * (w - 32);
}


static int c64u_sid_lettera(unsigned char a, unsigned char s) {
  switch (s) {
    case 0x00:
      return 0;
    case 0x06:
      return (a & s) >> 1;
    case 0x18:
      return (a & s) >> 3;
    case 0x12:
      return ((a & s & 0x02) >> 1) + ((a & s & 0x10) >> 3);
    default:
      return (a & s) ? 1 : 0;
  }
}


void menu_c64u_ultisid(int k, int *base, int *maschera) {
  *base = c64u_sid_ulti_base[k & 1];
  *maschera = c64u_sid_ulti_maschera[k & 1];
}

static void c64u_sid_calcola(void) {
  unsigned char base[4], mask[4], split[4];
  unsigned long long fin[8];
  int lato[8];
  int gu[8][2];
  int ordine[8];
  int di[8];
  int i, a, k, w, u, d;
  int m = 0;
  int q = 0;
  int zero = -1;


  base[0] = base[1] = 0x40;
  split[0] = split[1] = 0x00;
  base[2] = c64u_sid_offset(c64u_sid_indirizzo[0]);
  base[3] = c64u_sid_offset(c64u_sid_indirizzo[1]);
  split[2] = split[3] = c64u_sid_split_bit[c64u_sid_split & 7];
  for (i = 0; i < 4; i++) {
    mask[i] = 0xFE;
    base[i] &= (unsigned char)~split[i];
    mask[i] &= (unsigned char)~split[i];
  }

  if (c64u_sid_specchi) {
    for (a = 5; a <= 9; a++) {
      int uguali = 1;
      int visto = 0;
      int bit = 0;
      int b;
      for (i = 0; i < 4; i++) {
        if (base[i] < 0x40 || base[i] >= 0x80) {
          continue;
        }
        b = (((base[i] >> (a - 4)) & 1) << 1) | ((mask[i] >> (a - 4)) & 1);
        if (!visto) {
          bit = b;
          visto = 1;
        } else if (b != bit) {
          uguali = 0;
        }
      }
      if (uguali) {
        for (i = 0; i < 4; i++) {
          if (base[i] < 0x40 || base[i] >= 0x80) {
            continue;
          }
          mask[i] &= (unsigned char)~(1 << (a - 4));
          base[i] &= (unsigned char)~(1 << (a - 4));
        }
      }
    }
  }
  for (u = 0; u < 2; u++) {
    c64u_sid_ulti_base[u] = base[2 + u];
    c64u_sid_ulti_maschera[u] = mask[2 + u];
  }


  for (u = 0; u < 2; u++) {
    unsigned char s = split[2 + u];
    int motori = s == 0 ? 1 : ((s == 0x06 || s == 0x12 || s == 0x18) ? 4 : 2);
    int l = c64u_sid_pan[u] < 5 ? 0 : (c64u_sid_pan[u] > 5 ? 2 : 1);
    const int sx = c64u_mix_guadagno(c64u_mix_vol[1 + u], c64u_sid_pan[u], 0);
    const int dx = c64u_mix_guadagno(c64u_mix_vol[1 + u], c64u_sid_pan[u], 1);
    if (c64u_sid_indirizzo[u] <= 0) {
      continue;
    }
    for (k = 0; k < motori; k++) {
      unsigned long long f = 0;
      for (w = 0; w < 48; w++) {
        unsigned char x = c64u_sid_finestra(w);
        if ((x & mask[2 + u]) == base[2 + u] && c64u_sid_lettera(x, s) == k) {
          f |= 1ULL << w;
        }
      }
      if (f == 0) {
        continue;
      }
      for (d = 0; d < m && fin[d] != f; d++) {
      }
      if (d < m) {
        if (lato[d] != l) {
          lato[d] = 1;
        }
        gu[d][0] += sx;
        gu[d][1] += dx;
        continue;
      }
      if (m < 8) {
        fin[m] = f;
        lato[m] = l;
        gu[m][0] = sx;
        gu[m][1] = dx;
        di[m] = u;
        m++;
      }
    }
  }

  for (d = 0; d < m; d++) {
    if (fin[d] & 1ULL) {
      zero = d;
      break;
    }
  }
  ordine[q++] = zero;
  for (d = 0; d < m && q < 8; d++) {
    if (d != zero) {
      ordine[q++] = d;
    }
  }
  if (m - (zero >= 0 ? 1 : 0) > q - 1) {
    printf("[C64U] UltiSID: piu' di 8 SID (il chip 0 muto e 8 sotto-SID): l'ultimo resta fuori\n");
  }
  c64u_sid_quanti = q;
  for (w = 0; w < 32; w++) {
    c64u_sid_mappa[w] = -1;
  }
  for (k = 0; k < 8; k++) {
    c64u_sid_ind[k] = 0xd400;
    c64u_sid_lato[k] = 1;
    c64u_sid_g[k][0] = c64u_sid_g[k][1] = C64U_MIX_SERIE;
    c64u_sid_di[k] = 0;
  }
  for (k = 0; k < q; k++) {
    d = ordine[k];
    if (d < 0) {
      continue;
    }
    c64u_sid_lato[k] = lato[d];
    c64u_sid_g[k][0] = gu[d][0];
    c64u_sid_g[k][1] = gu[d][1];
    c64u_sid_di[k] = di[d];
    for (w = 0; w < 48 && !(fin[d] & (1ULL << w)); w++) {
    }
    c64u_sid_ind[k] = c64u_sid_finestra_ind(w);
    for (w = 0; w < 32; w++) {
      if ((fin[d] & (1ULL << w)) && c64u_sid_mappa[w] < 0) {
        c64u_sid_mappa[w] = (signed char)k;
      }
    }
  }

  c64u_sid_mappa_accesa = 0;
  for (w = 0; w < 32; w++) {
    if (c64u_sid_mappa[w] != 0) {
      c64u_sid_mappa_accesa = 1;
    }
  }
}











#define MENU_C64U_PLAYER 25944
static int c64u_player_auto = 1;
static int c64u_player_us = 1;
static struct menu_item *c64u_player_voce[2];
static const char *c64u_player_nomi[2][2] = {{"Disabled", "Enabled"}, {"No", "Yes"}};
static int c64u_lettore_quanti = 1;
static int c64u_lettore_us = -1;
static int c64u_lettore_curva = -1;
extern void sid_lettore_guadagni(const int *g) __attribute__((weak));
extern void emux_sid_autoconfig_cambiata(void) __attribute__((weak));


static int c64u_lettore_di(int k) {
  static const unsigned char pochi[4][4] = {{0}, {0, 1}, {0, 0, 1}, {0, 0, 1, 1}};

  if (k < 0 || k >= c64u_lettore_quanti) {
    return 0;
  }
  return c64u_lettore_quanti <= 4 ? pochi[c64u_lettore_quanti - 1][k] : k & 1;
}


static int c64u_motore_ora(void) {
  if (c64u_sid_nel_lettore && c64u_lettore_us >= 0) {
    return c64u_lettore_us;
  }
  return c64u_us_motore && (c64u_sid_nel_lettore != 1 || c64u_player_us);
}

static void c64u_us_metti(const int *di, int quanti) {
  int u;

  for (u = 0; u < 2; u++) {
    sid_ultisid_opzioni(u, c64u_sid_nel_lettore && c64u_lettore_curva >= 0 ? c64u_lettore_curva : c64u_us[u][0], c64u_us[u][1], c64u_us[u][2], c64u_us[u][3]);
  }
  sid_ultisid_mappa(di, quanti);
  sid_ultisid_accendi(c64u_motore_ora());
}


static void c64u_sid_lettore_applica(void) {
  int di[EMUX_SID_MAX], g[EMUX_SID_MAX], k;

  for (k = 0; k < EMUX_SID_MAX; k++) {
    int vol, v;

    di[k] = c64u_lettore_di(k);
    vol = c64u_mix_vol[1 + di[k]] % 31;
    v = (c64u_mix_vol_val[vol] * c64u_mix_vol_val[c64u_mix_vol[0] % 31] + 0x40) >> 7;
    if (v > 0xff) {
      v = 0xff;
    }
    if (vol == 0 && c64u_mix_vol[0] != 0) {
      v = 0x80;
    }
    g[k] = 2 * v;
  }
  if (sid_lettore_guadagni != NULL) {
    sid_lettore_guadagni(g);
  }
  if (sid_ultisid_accendi != NULL) {
    c64u_us_metti(di, EMUX_SID_MAX);
  }
  printf("[C64U] SID Player: %d SID, Autoconfig, motore %s, volumi %d %d (256 = 0 dB), filtro %s\n", c64u_lettore_quanti, c64u_us_motori[c64u_motore_ora()], g[0], g[c64u_lettore_quanti - 1],
         c64u_lettore_curva >= 0 ? c64u_us_curve[c64u_lettore_curva] : "del menu");
}



static void c64u_rumori_solo_dal_mixer(void) {
  emux_set_int(Setting_DriveSoundEmulation, 0);
  emux_set_int(Setting_DriveSoundEmulationVolume, 1000);
  emux_set_int(Setting_TapeSoundEmulation, 0);
  emux_set_int(Setting_TapeSoundEmulationVolume, 1024);
}

static void c64u_sid_applica(void) {
  int k;
  int n = 0;
  int serie = 1;
  int mix[4];
  char sid[8 * 17 + 1];
  char mappa[33];

  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64) {
    return;
  }
  c64u_rumori_solo_dal_mixer();
  c64u_sid_calcola();
  sid[0] = '\0';
  for (k = 0; k < c64u_sid_quanti; k++) {
    if (c64u_sid_g[k][0] != C64U_MIX_SERIE || c64u_sid_g[k][1] != C64U_MIX_SERIE) {
      serie = 0;
    }
    n += snprintf(sid + n, sizeof(sid) - n, " $%04X %c %d/%d", (unsigned)c64u_sid_ind[k], "LCR"[c64u_sid_lato[k] % 3], c64u_sid_g[k][0], c64u_sid_g[k][1]);
  }

  for (k = 0; k < 4; k++) {
    mix[k] = c64u_mix_guadagno(c64u_mix_vol[3 + k / 2], c64u_mix_pan[k / 2], k % 2);
  }
  c64u_mix_due = !serie || (c64u_audio && (mix[0] != mix[1] || mix[2] != mix[3]));
  if (c64u_audio_mixer_imposta != NULL) {
    c64u_audio_mixer_imposta(mix[0], mix[1], mix[2], mix[3]);
  }
  for (k = 0; k < 4; k++) {
    const int sx = c64u_dt_guadagno(k, 0), dx = c64u_dt_guadagno(k, 1);
    c64u_mix_due |= sx != dx;
    if (k < 2 && drive_sound_c64u_mixer != NULL) {
      drive_sound_c64u_mixer(k, sx, dx);
    } else if (k >= 2 && datasette_sound_c64u_mixer != NULL) {
      datasette_sound_c64u_mixer(k - 2, sx, dx);
    }
  }
  printf("[C64U] Audio Mixer: Master %s, UltiSid %s %s, Sampler %s %s, pan del campionatore %d/%d %d/%d, %d canali\n", c64u_mix_nomi[c64u_mix_vol[0] % 31],
         c64u_mix_nomi[c64u_mix_vol[1] % 31], c64u_mix_nomi[c64u_mix_vol[2] % 31], c64u_mix_nomi[c64u_mix_vol[3] % 31], c64u_mix_nomi[c64u_mix_vol[4] % 31], mix[0],
         mix[1], mix[2], mix[3], c64u_mix_due ? 2 : 1);
  for (k = 0; k < 32; k++) {
    mappa[k] = c64u_sid_mappa[k] < 0 ? '-' : (char)('0' + c64u_sid_mappa[k]);
  }
  mappa[32] = '\0';
  printf("[C64U] UltiSID: 1 %d, 2 %d, split %d, mirroring %d, pan %d %d: %d SID nel VICE:%s, mappa %s (%s)\n",
         c64u_sid_indirizzo[0], c64u_sid_indirizzo[1], c64u_sid_split, c64u_sid_specchi, c64u_sid_pan[0], c64u_sid_pan[1],
         c64u_sid_quanti, sid, mappa, c64u_sid_mappa_accesa ? "accesa" : "quella di sempre");
  if (c64u_sid_nel_lettore == 1) {
    c64u_sid_lettore_applica();
    return;
  }
  if (c64u_sid_mappa_imposta != NULL) {
    c64u_sid_mappa_imposta(c64u_sid_mappa_accesa ? c64u_sid_mappa : NULL);
  }
  if (sid_c64u_lati_imposta != NULL) {
    sid_c64u_lati_imposta(c64u_mix_due ? c64u_sid_lato : NULL);
  }
  if (sid_c64u_mixer_imposta != NULL) {
    sid_c64u_mixer_imposta(c64u_mix_due ? &c64u_sid_g[0][0] : NULL, C64U_MIX_SERIE);
  }
  if (sid_c64u_livello_accendi != NULL) {
    sid_c64u_livello_accendi(1);
  }
  if (sid_ultisid_accendi != NULL) {
    c64u_us_metti(c64u_sid_di, 8);
    printf("[C64U] UltiSID Configuration: motore %s; UltiSID 1 %s, %s, %s, %s; UltiSID 2 %s, %s, %s, %s\n", c64u_us_motori[c64u_us_motore & 1], c64u_us_curve[c64u_us[0][0]],
           c64u_us_ris[c64u_us[0][1]], c64u_us_comb[c64u_us[0][2]], c64u_us_digi[c64u_us[0][3]], c64u_us_curve[c64u_us[1][0]], c64u_us_ris[c64u_us[1][1]],
           c64u_us_comb[c64u_us[1][2]], c64u_us_digi[c64u_us[1][3]]);
  }
  if (c64u_sid_risorse != NULL) {
    c64u_sid_risorse(c64u_sid_quanti, c64u_sid_ind);
  }
}


int c64u_sid_uscita(void) {
  int k;
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || c64u_sid_nel_lettore == 1 || c64u_sid_voce[0] == NULL) {
    return -1;
  }
  return c64u_mix_due ? 2 : 1;
}


void c64u_sid_riapplica(void) {
  if (c64u_sid_voce[0] != NULL) {
    c64u_sid_applica();
  }
}



int c64u_sid_lettore(int quanti) {
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64) {
    return quanti > 0;
  }
  if (quanti > 0) {
    c64u_lettore_quanti = quanti > EMUX_SID_MAX ? EMUX_SID_MAX : quanti;
    c64u_sid_nel_lettore = c64u_player_auto ? 1 : 2;
  } else {
    c64u_sid_nel_lettore = 0;
    c64u_lettore_us = c64u_lettore_curva = -1;
  }
  if (c64u_sid_nel_lettore != 1) {
    if (sid_lettore_guadagni != NULL) {
      sid_lettore_guadagni(NULL);
    }
    c64u_sid_applica();
    return 0;
  }
  if (c64u_sid_mappa_imposta != NULL) {
    c64u_sid_mappa_imposta(NULL);
  }
  if (sid_c64u_lati_imposta != NULL) {
    sid_c64u_lati_imposta(NULL);
  }
  if (sid_c64u_mixer_imposta != NULL) {
    sid_c64u_mixer_imposta(NULL, C64U_MIX_SERIE);
  }
  if (sid_c64u_livello_accendi != NULL) {
    sid_c64u_livello_accendi(0);
  }
  c64u_sid_lettore_applica();
  return 1;
}


void c64u_sid_dopo_il_brano(void) {
  if (c64u_sid_nel_lettore == 2 && c64u_sid_risorse != NULL) {
    c64u_sid_risorse(c64u_sid_quanti, c64u_sid_ind);
  }
}


int c64u_sid_lettore_us(int cosa) {
  if (!c64u_sid_nel_lettore || sid_ultisid_accendi == NULL) {
    return -1;
  }
  if (cosa >= 0) {
    c64u_lettore_us = cosa ? 1 : 0;
    c64u_sid_applica();
  }
  return c64u_motore_ora();
}


const char *c64u_sid_lettore_nome(int chip) {
  static const char *const nomi[3][2] = {{"UltiSID 1", "UltiSID 2"}, {"Ulti 1", "Ulti 2"}, {"U1", "U2"}};
  int q, di;

  if (c64u_sid_lettore_us(-1) <= 0 || chip < 0 || chip >= (c64u_sid_nel_lettore == 1 ? EMUX_SID_MAX : 8)) {
    return NULL;
  }
  q = c64u_sid_nel_lettore == 1 ? c64u_lettore_quanti : c64u_sid_quanti;
  di = c64u_sid_nel_lettore == 1 ? c64u_lettore_di(chip) : c64u_sid_di[chip];
  return nomi[q <= 2 ? 0 : (q <= 4 ? 1 : 2)][di & 1];
}

static void c64u_sid_voci_valori(void) {
  int i;
  if (c64u_sid_voce[0] == NULL) {
    return;
  }
  c64u_sid_voce[0]->value = c64u_sid_indirizzo[0];
  c64u_sid_voce[1]->value = c64u_sid_indirizzo[1];
  c64u_sid_voce[2]->value = c64u_sid_split;
  c64u_sid_voce[3]->value = c64u_sid_specchi;
  c64u_sid_voce[4]->value = c64u_sid_pan[0];
  c64u_sid_voce[5]->value = c64u_sid_pan[1];
  for (i = 0; i < 7; i++) {
    c64u_sid_voce[6 + i]->value = i < 5 ? c64u_mix_vol[i] : c64u_mix_pan[i - 5];
  }
  for (i = 0; i < 8; i++) {
    c64u_dt_voce[i]->value = i < 4 ? c64u_dt_vol[i] : c64u_dt_pan[i - 4];
  }
  for (i = 0; i < 9 && c64u_us_voce[8] != NULL; i++) {
    c64u_us_voce[i]->value = i < 8 ? c64u_us[i / 4][i % 4] : c64u_us_motore;
  }
  if (c64u_player_voce[0] != NULL) {
    c64u_player_voce[0]->value = c64u_player_auto;
    c64u_player_voce[1]->value = c64u_player_us;
  }
}

static void c64u_sid_cambiato(struct menu_item *item) {
  switch (item->id) {
    case MENU_C64U_SID1:
      c64u_sid_indirizzo[0] = item->value;
      break;
    case MENU_C64U_SID2:
      c64u_sid_indirizzo[1] = item->value;
      break;
    case MENU_C64U_SID_SPLIT:
      c64u_sid_split = item->value;
      break;
    case MENU_C64U_SID_MIRROR:
      c64u_sid_specchi = item->value ? 1 : 0;
      break;
    case MENU_C64U_PAN1:
      c64u_sid_pan[0] = item->value;
      break;
    case MENU_C64U_PAN2:
      c64u_sid_pan[1] = item->value;
      break;
    default:
      if (item->id >= MENU_C64U_VOL_MASTER && item->id < MENU_C64U_VOL_MASTER + 5) {
        c64u_mix_vol[item->id - MENU_C64U_VOL_MASTER] = item->value;
        break;
      }
      if (item->id == MENU_C64U_PAN_SL || item->id == MENU_C64U_PAN_SL + 1) {
        c64u_mix_pan[item->id - MENU_C64U_PAN_SL] = item->value;
        break;
      }
      if (item->id >= MENU_C64U_VOL_DT && item->id < MENU_C64U_VOL_DT + 4) {
        c64u_dt_vol[item->id - MENU_C64U_VOL_DT] = item->value;
        break;
      }
      if (item->id >= MENU_C64U_PAN_DT && item->id < MENU_C64U_PAN_DT + 4) {
        c64u_dt_pan[item->id - MENU_C64U_PAN_DT] = item->value;
        break;
      }
      if (item->id >= MENU_C64U_US && item->id < MENU_C64U_US + 8) {
        c64u_us[(item->id - MENU_C64U_US) / 4][(item->id - MENU_C64U_US) % 4] = item->value;
        if ((item->id - MENU_C64U_US) % 4 == 0) {
          c64u_lettore_curva = -1;
        }
        break;
      }
      if (item->id == MENU_C64U_US_MOTORE) {
        c64u_us_motore = item->value ? 1 : 0;
        c64u_lettore_us = -1;
        break;
      }
      if (item->id == MENU_C64U_PLAYER + 1) {
        c64u_player_us = item->value ? 1 : 0;
        c64u_lettore_us = -1;
        break;
      }
      if (item->id == MENU_C64U_PLAYER) {
        c64u_player_auto = item->value ? 1 : 0;
        if (c64u_sid_nel_lettore && emux_sid_autoconfig_cambiata != NULL) {
          emux_sid_autoconfig_cambiata();
        }
        return;
      }
      return;
  }
  c64u_sid_applica();
}


static struct menu_item *c64u_sid_scelta(struct menu_item *f, int id, char *nome, int quante, const char **nomi,
                                         int valore) {
  struct menu_item *it = ui_menu_add_multiple_choice(id, f, nome);
  int i;
  it->num_choices = quante;
  for (i = 0; i < quante; i++) {
    if (nomi != NULL) {
      snprintf(it->choices[i], sizeof(it->choices[i]), "%s", nomi[i]);
    } else if (i == 0) {
      snprintf(it->choices[i], sizeof(it->choices[i]), "Unmapped");
    } else {
      snprintf(it->choices[i], sizeof(it->choices[i]), "$%04X", (unsigned)c64u_sid_finestra_ind(i - 1));
    }
    it->choice_ints[i] = i;
  }
  it->value = (valore >= 0 && valore < quante) ? valore : 0;
  it->on_value_changed = c64u_sid_cambiato;
  return it;
}


static void c64u_sid_voci(struct menu_item *root) {
  static char *const nomi[5] = {"Vol Master", "Vol UltiSid 1", "Vol UltiSid 2", "Vol Sampler L", "Vol Sampler R"};
  static char *const nomi_dt[8] = {"Vol Drive 1", "Vol Drive 2", "Vol Tape Read", "Vol Tape Write", "Pan Drive 1", "Pan Drive 2", "Pan Tape Read", "Pan Tape Write"};
  struct menu_item *f;
  int i;

  for (i = 0; i < 13; i++) {
    c64u_sid_voce[i] = NULL;
  }
  for (i = 0; i < 9; i++) {
    c64u_us_voce[i] = NULL;
  }
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64) {
    return;
  }
  f = ui_menu_add_folder(root, "SID Addressing");
  c64u_sid_voce[0] = c64u_sid_scelta(f, MENU_C64U_SID1, "UltiSID 1 Address", 49, NULL, c64u_sid_indirizzo[0]);
  c64u_sid_voce[1] = c64u_sid_scelta(f, MENU_C64U_SID2, "UltiSID 2 Address", 49, NULL, c64u_sid_indirizzo[1]);
  c64u_sid_voce[2] = c64u_sid_scelta(f, MENU_C64U_SID_SPLIT, "UltiSID Range Split", 8, c64u_sid_split_nomi, c64u_sid_split);
  c64u_sid_voce[3] = c64u_sid_scelta(f, MENU_C64U_SID_MIRROR, "Auto Address Mirroring", 2, c64u_sid_specchi_nomi,
                                     c64u_sid_specchi);
  f = ui_menu_add_folder(root, "Audio Mixer");
  for (i = 0; i < 5; i++) {
    c64u_sid_voce[6 + i] = c64u_sid_scelta(f, MENU_C64U_VOL_MASTER + i, nomi[i], 31, c64u_mix_nomi, c64u_mix_vol[i]);
  }
  for (i = 0; i < 4; i++) {
    c64u_dt_voce[i] = c64u_sid_scelta(f, MENU_C64U_VOL_DT + i, nomi_dt[i], 31, c64u_mix_nomi, c64u_dt_vol[i]);
  }
  c64u_sid_voce[4] = c64u_sid_scelta(f, MENU_C64U_PAN1, "Pan UltiSID 1", 11, c64u_sid_pan_nomi, c64u_sid_pan[0]);
  c64u_sid_voce[5] = c64u_sid_scelta(f, MENU_C64U_PAN2, "Pan UltiSID 2", 11, c64u_sid_pan_nomi, c64u_sid_pan[1]);
  c64u_sid_voce[11] = c64u_sid_scelta(f, MENU_C64U_PAN_SL, "Pan Sampler L", 11, c64u_sid_pan_nomi, c64u_mix_pan[0]);
  c64u_sid_voce[12] = c64u_sid_scelta(f, MENU_C64U_PAN_SL + 1, "Pan Sampler R", 11, c64u_sid_pan_nomi, c64u_mix_pan[1]);
  for (i = 0; i < 4; i++) {
    c64u_dt_voce[4 + i] = c64u_sid_scelta(f, MENU_C64U_PAN_DT + i, nomi_dt[4 + i], 11, c64u_sid_pan_nomi, c64u_dt_pan[i]);
  }
  if (sid_ultisid_accendi != NULL) {
    static char *const us[8] = {"UltiSID 1 Filter Curve", "UltiSID 1 Filter Resonance", "UltiSID 1 Combined Waveforms", "UltiSID 1 Digis Level",
                                "UltiSID 2 Filter Curve", "UltiSID 2 Filter Resonance", "UltiSID 2 Combined Waveforms", "UltiSID 2 Digis Level"};
    f = ui_menu_add_folder(root, "UltiSID Configuration");
    for (i = 0; i < 8; i++) {
      const int n = (i % 2) * 4 + i / 2;
      c64u_us_voce[n] = c64u_sid_scelta(f, MENU_C64U_US + n, us[n], c64u_us_quante[n % 4], c64u_us_nomi[n % 4], c64u_us[n / 4][n % 4]);
    }
    c64u_us_voce[8] = c64u_sid_scelta(f, MENU_C64U_US_MOTORE, "SID Emulation", 2, c64u_us_motori, c64u_us_motore);
  }
  c64u_player_voce[0] = c64u_player_voce[1] = NULL;
  if (sid_ultisid_accendi != NULL && sid_lettore_guadagni != NULL) {
    f = ui_menu_add_folder(root, "SID Player Behavior");
    c64u_player_voce[0] = c64u_sid_scelta(f, MENU_C64U_PLAYER, "SID Player Autoconfig", 2, c64u_player_nomi[0], c64u_player_auto);
    c64u_player_voce[1] = c64u_sid_scelta(f, MENU_C64U_PLAYER + 1, "Allow Autoconfig uses UltiSid", 2, c64u_player_nomi[1], c64u_player_us);
  }
  c64u_sid_applica();
}


static void c64u_net_voci(struct menu_item *root);
static void c64u_net_applica(void);
static void c64u_net_parola_metti(const char *p);
static void c64u_net_salva(FILE *fp);
static int c64u_net_chiave(const char *name, const char *value_str, int value);
static void c64u_net_da_cfg(const int *v);
static void c64u_net_rileggi(int *v);
static void c64u_595_fotografa(void);
static void c64u_595_quadro(void);
#define MENU_C64U_RESET_FLASH 26010
static void c64u_678_dal_flash(struct menu_item *item);
static int c64u_595_foto;


static void c64u_596_voci(struct menu_item *root);
static void c64u_596_salva(FILE *fp);
static int c64u_596_chiave(const char *name, const char *value_str, int value);
static void c64u_596_da_cfg(const int *v);
static void c64u_596_rileggi(int *v);
static void c64u_596_testi(const struct c64u_cfg *c);
static void c64u_596_dopo_il_cfg(const char *percorso, const int *v);
static void c64u_596_quadro(void);
static void c64u_596_fotografa(void);
static void c64u_596_questo(struct menu_item *item);
static void c64u_pre_img_metti(int quale, const char *percorso);


static int c64u_sid_chiave(const char *name, int value) {
  if (strcmp(name, "c64u_ultisid1") == 0 || strcmp(name, "c64u_ultisid2") == 0) {
    c64u_sid_indirizzo[name[12] == '2' ? 1 : 0] = (value >= 0 && value <= 48) ? value : 1;
  } else if (strcmp(name, "c64u_sid_split") == 0) {
    c64u_sid_split = (value >= 0 && value <= 7) ? value : 0;
  } else if (strcmp(name, "c64u_sid_mirror") == 0) {
    c64u_sid_specchi = value ? 1 : 0;
  } else if (strcmp(name, "c64u_pan1") == 0 || strcmp(name, "c64u_pan2") == 0) {
    c64u_sid_pan[name[8] == '2' ? 1 : 0] = (value >= 0 && value <= 10) ? value : 5;
  } else if (strncmp(name, "c64u_mix_vol", 12) == 0 && name[12] >= '0' && name[12] <= '4' && name[13] == '\0') {
    c64u_mix_vol[name[12] - '0'] = (value >= 0 && value <= 30) ? value : 24;
  } else if (strncmp(name, "c64u_mix_pan", 12) == 0 && name[12] >= '0' && name[12] <= '1' && name[13] == '\0') {
    c64u_mix_pan[name[12] - '0'] = (value >= 0 && value <= 10) ? value : (name[12] == '0' ? 2 : 8);
  } else if (strncmp(name, "c64u_dt_vol", 11) == 0 && name[11] >= '0' && name[11] <= '3' && name[12] == '\0') {
    c64u_dt_vol[name[11] - '0'] = (value >= 0 && value <= 30) ? value : 0;
  } else if (strncmp(name, "c64u_dt_pan", 11) == 0 && name[11] >= '0' && name[11] <= '3' && name[12] == '\0') {
    static const unsigned char di_serie[4] = {3, 7, 5, 5};
    c64u_dt_pan[name[11] - '0'] = (value >= 0 && value <= 10) ? value : di_serie[name[11] - '0'];
  } else if (strcmp(name, "c64u_player_auto") == 0) {
    c64u_player_auto = value ? 1 : 0;
  } else if (strcmp(name, "c64u_player_ultisid") == 0) {
    c64u_player_us = value ? 1 : 0;
  } else if (strcmp(name, "c64u_us_motore") == 0) {
    c64u_us_motore = value ? 1 : 0;
  } else if (strncmp(name, "c64u_us", 7) == 0 && name[7] >= '0' && name[7] <= '1' && name[8] >= '0' && name[8] <= '3' && name[9] == '\0') {
    c64u_us[name[7] - '0'][name[8] - '0'] = (value >= 0 && value < c64u_us_quante[name[8] - '0']) ? value : (name[8] == '3' ? 2 : 0);
  } else {
    return 0;
  }
  c64u_sid_voci_valori();
  return 1;
}











#define MENU_C64U_PALETTE 25867
extern unsigned int c64u_vpl_palette[] __attribute__((weak));
static char c64u_vpl_file[64];
static char c64u_vpl_nomi[15][64];
static int c64u_vpl_quanti;
static struct menu_item *c64u_vpl_item = NULL;


static int c64u_vpl_applicata = 0;

static int c64u_vpl_confronta(const void *a, const void *b) {
  return strcasecmp((const char *)a, (const char *)b);
}


static int c64u_vpl_elenco(void) {
  DIR *d = opendir("/C64U");
  struct dirent *e;
  int n = 0;
  if (d == NULL) {
    return 0;
  }
  while ((e = readdir(d)) != NULL && n < 15) {
    const size_t l = strlen(e->d_name);
    if (l > 4 && l < sizeof(c64u_vpl_nomi[0]) && strcasecmp(e->d_name + l - 4, ".vpl") == 0) {
      snprintf(c64u_vpl_nomi[n], sizeof(c64u_vpl_nomi[n]), "%s", e->d_name);
      n++;
    }
  }
  closedir(d);
  qsort(c64u_vpl_nomi, n, sizeof(c64u_vpl_nomi[0]), c64u_vpl_confronta);
  return n;
}



static int c64u_vpl_leggi_da(const char *percorso, unsigned int rgb[48]) {
  static char buf[8193];
  char riga[80];
  FILE *f;
  size_t n, i = 0;
  int idx = 0;
  f = fopen(percorso, "rb");
  if (f == NULL) {
    return 0;
  }
  n = fread(buf, 1, sizeof(buf), f);
  fclose(f);
  if (n > 8192 || n < 8) {
    return 0;
  }
  buf[n] = 0;
  while (i < n && idx < 16) {
    size_t k = 0;
    int j;
    unsigned int r, g, b;
    while (i < n && buf[i] != '\n' && buf[i] != '\r') {
      if (k < sizeof(riga) - 1) {
        riga[k++] = buf[i];
      }
      i++;
    }
    if (i < n && buf[i] == '\r') {
      i++;
    }
    if (i < n && buf[i] == '\n') {
      i++;
    }
    riga[k] = 0;
    for (j = 0; riga[j] != 0; j++) {
      if (riga[j] == '#') {
        riga[j] = 0;
        break;
      }
    }
    for (j = (int)strlen(riga) - 1; j >= 0 && (riga[j] == ' ' || riga[j] == '\t'); j--) {
      riga[j] = 0;
    }
    if (riga[0] == 0) {
      continue;
    }
    if (sscanf(riga, "%x %x %x", &r, &g, &b) != 3) {
      break;
    }
    rgb[idx * 3] = r & 0xff;
    rgb[idx * 3 + 1] = g & 0xff;
    rgb[idx * 3 + 2] = b & 0xff;
    idx++;
  }
  return idx == 16;
}


static int c64u_vpl_leggi(const char *nome, unsigned int rgb[48]) {
  char percorso[96];
  snprintf(percorso, sizeof(percorso), "/C64U/%s", nome);
  return c64u_vpl_leggi_da(percorso, rgb);
}


static void c64u_vpl_voce_valore(void) {
  int i;
  if (c64u_vpl_item == NULL) {
    return;
  }
  c64u_vpl_item->value = 0;
  for (i = 0; i < c64u_vpl_quanti && c64u_vpl_file[0] != '\0'; i++) {
    if (strcasecmp(c64u_vpl_nomi[i], c64u_vpl_file) == 0) {
      c64u_vpl_item->value = i + 1;
    }
  }
}


static void c64u_uci_tav_dimentica(void);

static int c64u_vpl_applica(const char *nome, int avvisa) {
  c64u_uci_tav_dimentica();
  unsigned int rgb[48];
  int i;
  char avv[80];
  if (nome == NULL || nome[0] == '\0') {
    c64u_vpl_file[0] = '\0';
    c64u_vpl_applicata = 0;
    if (palette_item[0] != NULL) {
      emux_change_palette(0, palette_item[0]->value);
    }
    c64u_vpl_voce_valore();
    printf("[C64U] Palette Definition: Off (Color Palette %d)\n", palette_item[0] != NULL ? palette_item[0]->value : -1);
    if (avvisa) {
      overlay_avviso("PALETTE DEFINITION OFF");
    }
    return 1;
  }
  if (c64u_vpl_palette == NULL || !c64u_vpl_leggi(nome, rgb)) {
    printf("[C64U] Palette Definition: '%s' non e' una tavolozza valida, resta quella di prima\n", nome);
    c64u_vpl_voce_valore();
    if (avvisa) {
      overlay_avviso("INVALID PALETTE FILE");
    }
    return 0;
  }
  for (i = 0; i < 48; i++) {
    c64u_vpl_palette[i] = rgb[i];
  }
  snprintf(c64u_vpl_file, sizeof(c64u_vpl_file), "%s", nome);
  c64u_vpl_applicata = 0;
  emux_change_palette(0, 18);
  c64u_vpl_voce_valore();
  printf("[C64U] Palette Definition: '%s' (0 %02x%02x%02x, 1 %02x%02x%02x, 15 %02x%02x%02x)\n", nome, rgb[0], rgb[1], rgb[2],
         rgb[3], rgb[4], rgb[5], rgb[45], rgb[46], rgb[47]);
  if (avvisa) {
    snprintf(avv, sizeof(avv), "PALETTE %s", nome);
    overlay_avviso(avv);
  }
  return 1;
}

static void c64u_vpl_cambiato(struct menu_item *item) {
  if (item->value <= 0 || item->value > c64u_vpl_quanti) {
    c64u_vpl_applica("", 1);
  } else {
    c64u_vpl_applica(c64u_vpl_nomi[item->value - 1], 1);
  }
}



static void c64u_vpl_scelte(void) {
  int i;
  c64u_vpl_quanti = c64u_vpl_elenco();
  c64u_vpl_item->num_choices = 1 + c64u_vpl_quanti;
  snprintf(c64u_vpl_item->choices[0], sizeof(c64u_vpl_item->choices[0]), "Off");
  c64u_vpl_item->choice_ints[0] = 0;
  for (i = 0; i < c64u_vpl_quanti; i++) {
    snprintf(c64u_vpl_item->choices[i + 1], sizeof(c64u_vpl_item->choices[i + 1]), "%s", c64u_vpl_nomi[i]);
    c64u_vpl_item->choice_ints[i + 1] = i + 1;
  }
  c64u_vpl_voce_valore();
}


static void c64u_vpl_voce(struct menu_item *parent) {
  c64u_vpl_item = NULL;
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || c64u_vpl_palette == NULL) {
    return;
  }
  c64u_vpl_item = ui_menu_add_multiple_choice(MENU_C64U_PALETTE, parent, "Palette Definition");
  c64u_vpl_scelte();
  c64u_vpl_item->on_value_changed = c64u_vpl_cambiato;
  printf("[C64U] Palette Definition: %d .vpl in /C64U\n", c64u_vpl_quanti);
}

static void take_local_screenshot(void) {
  char nome[64];
  screenshot_refresh_sizes();

  int index = crt_shader_preview_layer() == FB_LAYER_VDC ? 1 : 0;
  const struct CanvasState *c = &canvas_state[index];
  int result = circle_take_screenshot(screenshot_stage_item->value,
      screenshot_size_item->choice_ints[screenshot_size_item->value],
      index == 0 ? FB_LAYER_VIC : FB_LAYER_VDC,
      c->extra_offscreen_border_left, c->first_displayed_line * c->raster_skip,
      c->gfx_w + 2 * c->max_border_w, c->gfx_h + 2 * c->max_border_h,
      screenshot_format_item->value, nome, sizeof(nome));
  overlay_avviso(result > 0 ? "SCREENSHOT TAKEN" : "SCREENSHOT FAILED");
  if (vsync_suspend_speed_eval) vsync_suspend_speed_eval();
}

static void screenshot_from_menu(struct menu_item *item) {
  (void)item;
  ui_pop_all_and_toggle();



  circle_hide_fbl(FB_LAYER_UI);
  emu_quick_func_interrupt(BTN_ASSIGN_SCREENSHOT);
}
struct menu_item *menu_mouse_item;
struct menu_item *drive_flush_item;

static struct menu_item *switch_timer_item;
struct menu_item *gpio_config_item;
struct menu_item *active_display_item;
struct menu_item *secondo_hdmi_item;
struct menu_item *hdmi_principale_item;
static struct menu_item *porta_vga_item;

static struct menu_item *risoluzione_item;



static int display_all_avvio = 0;
static int doppio_in_cmdline = -1;


static int due_hdmi_attesa = 0;
static void doppio_hdmi_riavvia(int salva);
static void doppio_hdmi_cmdline(int voglio);
static void due_hdmi_nel_giro(void);



static struct menu_item *network_device_item;
static struct menu_item *network_status_item;
static struct menu_item *network_ip_address_item;
static struct menu_item *network_modem_address_item;
static struct menu_item *timezone_offset_item;
static struct menu_item *wifi_settings_item;
static struct menu_item *wifi_ssid_item;
static struct menu_item *wifi_security_item;
static struct menu_item *wifi_country_item;
static struct menu_item *wifi_connect_item;
static struct menu_item *wifi_psk_item;

static struct menu_item *spinner_sens_item;

static struct menu_item *autofire_item[2];
extern void emu_spinner_set_sensitivity(int percento);


static char wifi_country_saved[3] = "US";
static struct menu_item *network_address_mode_item;
static struct menu_item *network_static_item[4];
static struct menu_item *timezone_dst_item;

static struct menu_item *ntp_enabled_item, *ntp_server_item;
static struct menu_item *ntp_fallback_item, *ntp_interval_item;


static struct menu_item *radio_citta_item = NULL;
static char radio_citta[64];
static struct menu_item *meteo_citta_item = NULL;

static void radio_finestra_stazioni(void);
static void radio_finestra_citta(void);
static struct menu_item *ntp_status_item, *ntp_time_item, *ntp_synced_item;


static struct menu_item *wic64_enable_item, *wic64_server_item;
static struct menu_item *wic64_timezone_item, *wic64_timeout_item, *wic64_log_item;
static struct menu_item *wic64_reporting_item, *wic64_ssid_item, *wic64_rssi_item;
static bmx_wic64_config wic64_config = BMX_WIC64_CONFIG_DEFAULT;
static struct menu_item *smb_password_item;
static struct menu_item *network_modem_item;
static struct menu_item *network_modem_baud_item;
static const char *const network_static_keys[4] = {
    "network_ip", "network_netmask", "network_gateway", "network_dns"};
static void update_network_address_items(void);
static char *fullpath(DirType dir_type, char *name);
static char wifi_psk[MAX_STR_VAL_LEN];


static char wifi_psk_letta[MAX_STR_VAL_LEN];
static int saved_network_device;
static int network_device_was_selected;
static int network_reboot_prompted;

static const int acia_network_addresses[] = CIRCLE_ACIA_NETWORK_ADDRESS_VALUES;
static const char *const acia_network_address_labels[] =
  CIRCLE_ACIA_NETWORK_ADDRESS_LABELS;

static void configure_timezone_offsets(struct menu_item *item) {
  int index = 0;

  for (int offset = -12 * 60; offset <= 14 * 60; offset += 30) {
    int absolute_offset = offset < 0 ? -offset : offset;
    snprintf(item->choices[index], MAX_MENU_STR, "UTC%c%02d:%02d",
             offset < 0 ? '-' : '+', absolute_offset / 60,
             absolute_offset % 60);
    item->choice_ints[index++] = offset;

    if (offset == 330 || offset == 510 || offset == 750) {
      int quarter_hour_offset = offset + 15;
      snprintf(item->choices[index], MAX_MENU_STR, "UTC+%02d:%02d",
               quarter_hour_offset / 60, quarter_hour_offset % 60);
      item->choice_ints[index++] = quarter_hour_offset;
    }
  }

  item->num_choices = index;
}

static int timezone_offset_index(int offset) {
  for (int index = 0; index < timezone_offset_item->num_choices; index++) {
    if (timezone_offset_item->choice_ints[index] == offset) {
      return index;
    }
  }
  return 24;
}

static int acia_network_address_index(int address) {
  int index;
  for (index = 0;
       index < (int)(sizeof(acia_network_addresses) /
                     sizeof(acia_network_addresses[0])); index++) {
    if (acia_network_addresses[index] == address) {
      return index;
    }
  }
  return CIRCLE_ACIA_NETWORK_ADDRESS_DEFAULT;
}



static const int network_modem_bauds[] = { 300, 1200, 2400 };

static int network_modem_baud_index(int baud) {
  int index;
  for (index = 0;
       index < (int)(sizeof(network_modem_bauds) /
                     sizeof(network_modem_bauds[0])); index++) {
    if (network_modem_bauds[index] == baud) {
      return index;
    }
  }
  return 0;
}



void menu_modem_aggiorna(void) {
  if (network_modem_item != NULL &&
      emux_machine_class == BMC64_MACHINE_CLASS_VIC20) {
    network_modem_item->value = circle_get_acia_network_enabled() ? 1 : 0;
  }
}

static const char *const network_status_labels[CIRCLE_NETWORK_STATUS_COUNT] = {
    "Disabled",
    "Starting Ethernet",
    "Check Ethernet cable",
    "Ethernet connected",
    "Ethernet unavailable",
    "Ethernet init failed",
    "Wi-Fi config missing",
    "Starting Wi-Fi",
    "Wi-Fi device failed",
    "Wi-Fi network failed",
    "Starting Wi-Fi WPA",
    "Wi-Fi WPA failed",
    "Wi-Fi connecting",
    "Wi-Fi connected",
    "Wi-Fi timeout",
    "Wi-Fi unavailable",
    "Wi-Fi device missing",
    "Wi-Fi unsupported",
    "Missing Wi-Fi firmware"
};

static const char *network_status_label(int status) {
  if (status < 0 || status >= CIRCLE_NETWORK_STATUS_COUNT) {
    return "Unknown";
  }
  return network_status_labels[status];
}


static struct menu_item *temperatura_item;


static struct menu_item *riga_macchina_item;
static int riga_macchina_altezza = -1;
static int riga_macchina_timing = -1;
static void aggiorna_riga_macchina(void);


static int lettore_sid_impostazioni(void);









static void riga_cpu(char *riga, size_t n, unsigned gpu) {
  if (gpu != 0) {
    snprintf(riga, n, "CPU %u C  %u MHz  GPU %u MHz", circle_get_temperature(),
             menu_arm_hz_pieno() / 1000000, gpu);
  } else {
    snprintf(riga, n, "CPU %u C   %u MHz", circle_get_temperature(),
             menu_arm_hz_pieno() / 1000000);
  }
}










static struct menu_item *ora_item;


static void civile_da_giorni(long z, int *anno, unsigned *mese,
                             unsigned *giorno) {
  z += 719468;
  const long era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  *giorno = doy - (153 * mp + 2) / 5 + 1;
  *mese = mp < 10 ? mp + 3 : mp - 9;
  *anno = (int)((long)yoe + era * 400 + (*mese <= 2));
}

static void riga_ora(char *riga, size_t n, int valida, unsigned locale) {
  static const char *const giorni[7] = {"Thu", "Fri", "Sat", "Sun",
                                        "Mon", "Tue", "Wed"};
  static const char *const mesi[12] = {"Jan", "Feb", "Mar", "Apr",
                                       "May", "Jun", "Jul", "Aug",
                                       "Sep", "Oct", "Nov", "Dec"};
  int anno;
  unsigned mese, giorno, sec;
  if (!valida) {
    snprintf(riga, n, "Clock: waiting for network time");
    return;
  }
  civile_da_giorni((long)(locale / 86400U), &anno, &mese, &giorno);
  sec = locale % 86400U;
  snprintf(riga, n, "%s %02u %s %04d  %02u:%02u:%02u",
           giorni[(locale / 86400U) % 7], giorno, mesi[mese - 1], anno,
           sec / 3600, (sec / 60) % 60, sec % 60);
}






#define RIGA_ORA_MAX 35
static void riga_ora_gradi(char *riga, size_t n, int valida) {
  char g[16];
  size_t k;

  if (!valida) {
    return;
  }
  radio_sid_gradi(g, sizeof(g));
  k = strlen(riga);
  if (g[0] == '\0' || k + 2 + strlen(g) > RIGA_ORA_MAX || k + 3 + strlen(g) > n) {
    return;
  }
  snprintf(riga + k, n - k, "  %s", g);
}

static void aggiorna_ora(void) {
  unsigned locale = 0;
  int valida = circle_get_local_time(&locale);
  riga_ora(ora_item->name, MAX_MENU_STR, valida, locale);
  riga_ora_gradi(ora_item->name, MAX_MENU_STR, valida);
}
































































static void ntp_metti(struct menu_item *item, const char *testo) {
  if (item == NULL) return;
  snprintf(item->str_value, sizeof(item->str_value), "%s", testo);
  snprintf(item->displayed_value, sizeof(item->displayed_value), "%s", testo);
}

static void ntp_riga_ora(char *riga, size_t n, int valida, unsigned locale) {
  int anno;
  unsigned mese, giorno, sec;
  if (!valida) {
    snprintf(riga, n, "Not set");
    return;
  }
  civile_da_giorni((long)(locale / 86400U), &anno, &mese, &giorno);
  sec = locale % 86400U;
  snprintf(riga, n, "%04d-%02u-%02u %02u:%02u:%02u", anno, mese, giorno,
           sec / 3600, (sec / 60) % 60, sec % 60);
}

static const char *ntp_nome_stato(int stato) {
  static const char *const nomi[5] = {"Off", "Waiting for network",
                                      "Synchronizing", "Synchronized",
                                      "Last sync failed"};
  return stato >= 0 && stato < 5 ? nomi[stato] : "?";
}

static void aggiorna_ntp(void) {
  char riga[MAX_MENU_STR];
  unsigned ultimo = 0, locale = 0;
  int stato;
  if (ntp_status_item == NULL) return;
  stato = circle_ntp_stato(NULL, 0, &ultimo);
  ntp_metti(ntp_status_item, ntp_nome_stato(stato));
  ntp_riga_ora(riga, sizeof(riga), circle_get_local_time(&locale), locale);
  ntp_metti(ntp_time_item, riga);
  if (ultimo == 0) {
    ntp_metti(ntp_synced_item, "Never");
  } else {
    ntp_riga_ora(riga, sizeof(riga), 1, ultimo);
    ntp_metti(ntp_synced_item, riga);
  }
}

static void ntp_copia_testo(struct menu_item *item, const char *valore) {
  int n = 0;
  while (valore[n] != '\0' && valore[n] != '\n' && valore[n] != '\r' &&
         n < item->max_length && n < (int)sizeof(item->str_value) - 1) {
    item->str_value[n] = valore[n];
    n++;
  }
  item->str_value[n] = '\0';
  item->value = n;
}






extern void bmc_wic64_ssid(const char *ssid) __attribute__((weak));
static int save_settings();
static void wic64_ssid_vero(void) {
  if (bmc_wic64_ssid != NULL && wifi_ssid_item != NULL) {
    bmc_wic64_ssid(wifi_ssid_item->str_value);
  }
}

static void set_wic64_timezone_choices(void) {
  wic64_timezone_item->num_choices = 32;
  wic64_timezone_item->value = wic64_config.timezone;
  for (unsigned i = 0; i < 32; ++i) {
    snprintf(wic64_timezone_item->choices[i], sizeof wic64_timezone_item->choices[i],
             "%s", emux_wic64_timezone_name(i));
    wic64_timezone_item->choice_disabled[i] = 0;


    for (unsigned j = 0; j < i; ++j) {
      if (!strcmp(wic64_timezone_item->choices[i], wic64_timezone_item->choices[j])) {
        wic64_timezone_item->choice_disabled[i] = 1;
        if (wic64_config.timezone == (int)i)
          wic64_timezone_item->value = j;
        break;
      }
    }
  }
}

static void wic64_voci_dal_config(void) {
  if (wic64_enable_item == NULL) return;
  wic64_enable_item->value = wic64_config.enabled;
  ntp_copia_testo(wic64_server_item, wic64_config.server);
  set_wic64_timezone_choices();
  wic64_timeout_item->value = wic64_config.timeout;
  wic64_log_item->value = wic64_config.loglevel;
  wic64_reporting_item->value = wic64_config.reporting.real;
  ntp_copia_testo(wic64_ssid_item, wic64_config.reporting.ssid);
  wic64_rssi_item->value = wic64_config.reporting.rssi;
}

static int apply_wic64_config(int persist) {
  bmx_wic64_config previous, desired = wic64_config;
  int result;
  desired.enabled = wic64_enable_item->value;
  snprintf(desired.server, sizeof desired.server, "%s", wic64_server_item->str_value);
  desired.timezone = wic64_timezone_item->value;
  desired.timeout = wic64_timeout_item->value;
  desired.loglevel = wic64_log_item->value;
  desired.reporting.real = wic64_reporting_item->value;
  desired.reporting.rssi = wic64_rssi_item->value;
  snprintf(desired.reporting.ssid, sizeof desired.reporting.ssid, "%s", wic64_ssid_item->str_value);
  if (!bmx_wic64_config_valid(&desired)) {
    ui_error("Invalid WiC64 settings"); return 2;
  }
  if (emux_get_wic64_config(&previous) != 0) {
    ui_error("WiC64 unavailable"); return 1;
  }
  wic64_ssid_vero();
  result = emux_apply_wic64(&desired);
  if (result != 0) {
    ui_error(result == 5 ? "Userport already in use" : "WiC64 apply failed");
    return result;
  }
  bmx_wic64_config saved = wic64_config;
  wic64_config = desired;
  if (persist && save_settings()) {
    wic64_config = saved;
    if (emux_apply_wic64(&previous) != 0)
      ui_error("Save and WiC64 restore failed");
    else ui_error("Problem saving WiC64 config");
    return 6;
  }
  ui_info("WiC64 settings applied");
  return 0;
}



static void wic64_leggi(const char *name, const char *value) {
  char valore[BMX_WIC64_SERVER_SIZE];
  snprintf(valore, sizeof valore, "%s", value);
  valore[strcspn(valore, "\r\n")] = '\0';
  bmx_wic64_config_parse(&wic64_config, name, valore);
}


static void wic64_dopo_il_caricamento(void) {
  int result;
  if (!emux_wic64_supported()) return;
  wic64_voci_dal_config();
  wic64_ssid_vero();
  result = emux_apply_wic64(&wic64_config);
  if (result != 0) {
    printf("[WIC] le impostazioni di settings.txt non si applicano: %d\n", result);
  }
}

void menu_update_network_status(void);

static void network_status_changed(void) {
  menu_update_network_status();
}





void menu_update_temperatura(void) {





  static unsigned long ultimo;
  static int mai = 1;
  unsigned long adesso;

  if (temperatura_item == NULL) {
    return;
  }
  adesso = circle_get_ticks();
  if (!mai && adesso - ultimo < 1000000UL) {
    return;
  }
  mai = 0;
  ultimo = adesso;
  riga_cpu(temperatura_item->name, MAX_MENU_STR, circle_get_gpu_mhz());
  aggiorna_riga_macchina();
  if (ora_item != NULL) {
    aggiorna_ora();
  }
  aggiorna_ntp();
}























void menu_update_network_status(void) {
  if (network_status_item == NULL) {
    return;
  }

  char status[MAX_STR_VAL_LEN];
  int status_code = circle_get_network_status();
    strncpy(status, network_status_label(status_code), sizeof(status) - 1);
    status[sizeof(status) - 1] = '\0';
    strncpy(network_status_item->displayed_value, status,
      sizeof(network_status_item->displayed_value) - 1);
    network_status_item->displayed_value[
        sizeof(network_status_item->displayed_value) - 1] = '\0';

    if (network_ip_address_item != NULL) {
      char address[MAX_STR_VAL_LEN];
      const char *ip_address = " ";
      if (circle_get_network_ip_address(address, sizeof(address))) {
        ip_address = address;
      }
      strncpy(network_ip_address_item->str_value, ip_address,
        sizeof(network_ip_address_item->str_value) - 1);
      network_ip_address_item->str_value[
    sizeof(network_ip_address_item->str_value) - 1] = '\0';
      strncpy(network_ip_address_item->displayed_value, ip_address,
        sizeof(network_ip_address_item->displayed_value) - 1);
      network_ip_address_item->displayed_value[
    sizeof(network_ip_address_item->displayed_value) - 1] = '\0';
    }
    update_network_address_items();
}



static void update_network_address_items(void) {
  if (network_address_mode_item == NULL) {
    return;
  }
  int statico = network_address_mode_item->value == 1;
  for (int i = 0; i < 4; i++) {
    struct menu_item *campo = network_static_item[i];
    if (campo == NULL) {
      continue;
    }
    campo->disabled = !statico;
    if (!statico) {
      char valore[MAX_STR_VAL_LEN];
      if (circle_get_network_config(i, valore, sizeof(valore))) {
        strncpy(campo->str_value, valore, campo->max_length);
        campo->str_value[campo->max_length] = '\0';
        campo->value = strlen(campo->str_value);
      }
    }
  }
}







static struct menu_item *condivisione_aperta = NULL;
static void liste_da_rileggere(void);
static void condivisione_chiusa(struct menu_item *old_root,
                                struct menu_item *new_root) {
  circle_smb_stop();
  condivisione_aperta = NULL;
  liste_da_rileggere();
}

int circle_ftp_in_ascolto(void);
int circle_web_in_ascolto(void);
static void condividi_scheda(void) {
  char ip[MAX_STR_VAL_LEN];
  if (condivisione_aperta != NULL) {
    return;
  }
  if (!circle_get_network_ip_address(ip, sizeof(ip))) {
    ui_error("No network: set it in Network");
    return;
  }
  emux_flush_disks_now(fullpath);
  const char *password = "bmc64";
  if (smb_password_item != NULL && smb_password_item->str_value[0] != '\0') {
    password = smb_password_item->str_value;
  }
  if (!circle_smb_start("bmc64", password)) {
    ui_error("Cannot start SD Card Sharing");
    return;
  }









  ui_info("Starting SD Card Sharing...\nIt can take up to 20 s.");
  int pronto = 0;
  for (int i = 0; i < 1000 && (pronto = circle_smb_pronto()) == 0; i++) {
    circle_smb_giro(20000);
  }
  ui_pop_menu();
  if (pronto != 1) {
    char perche[MAX_MENU_STR];
    snprintf(perche, sizeof(perche), "Sharing failed: %s", circle_smb_perche());
    circle_smb_stop();
    ui_error("%s", perche);
    return;
  }
  char riga[MAX_MENU_STR];





  const int lunga = strlen(password) > 14;
  struct menu_item *root = ui_push_menu(36, lunga ? 15 : 14);
  condivisione_aperta = root;
  root->on_popped_off = condivisione_chiusa;
  ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                     "SD Card Sharing is ON")->disabled = 1;
  ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                     "KEEP THIS WINDOW OPEN!")->disabled = 1;
  ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                     "CLOSING IT STOPS THE SHARING")->disabled = 1;



  ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                     "IF A COPY FAILS, RETRY IT")->disabled = 1;
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                     "On the PC open:")->disabled = 1;

  snprintf(riga, sizeof(riga), "\\\\%s\\sdcard", circle_nome_in_rete());
  ui_menu_add_button(MENU_ID_DO_NOTHING, root, riga)->disabled = 1;
  snprintf(riga, sizeof(riga), "\\\\%s\\sdcard", ip);
  ui_menu_add_button(MENU_ID_DO_NOTHING, root, riga)->disabled = 1;
  snprintf(riga, sizeof(riga), "User bmc64  Password%s%s", lunga ? ":" : " ", lunga ? "" : password);
  ui_menu_add_button(MENU_ID_DO_NOTHING, root, riga)->disabled = 1;
  if (lunga) {
    ui_menu_add_button(MENU_ID_DO_NOTHING, root, (char *)password)->disabled = 1;
  }


  if (circle_ftp_in_ascolto()) {
    snprintf(riga, sizeof(riga), "Also FTP: ftp://%s", ip);
    ui_menu_add_button(MENU_ID_DO_NOTHING, root, riga)->disabled = 1;
  }

  if (circle_web_in_ascolto()) {
    snprintf(riga, sizeof(riga), "Also WEB: http://%s", ip);
    ui_menu_add_button(MENU_ID_DO_NOTHING, root, riga)->disabled = 1;
  }
  ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                     "Emulation is paused")->disabled = 1;
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_SD_SHARING_STOP, root, "Stop Sharing");
  ui_select_first_interactive_item();
}









static void tasto_condivisione(void) {
  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    if (ui_enabled) {
      condividi_scheda();
    }
    return;
  }
  ui_pop_all_and_toggle();
  condividi_scheda();
  ui_esc_chiude_tutto = 1;
}








static void switch_riempi(struct menu_item* holder, int col_timer);
static void cambio_macchina_pagina(void) {
  struct menu_item *root = ui_push_menu(-1, -1);
  if (root == NULL) {
    return;
  }
  switch_riempi(root, 0);
  ui_select_first_interactive_item();



}

static void tasto_cambio_macchina(void) {
  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    if (ui_enabled) {
      cambio_macchina_pagina();
    }
    return;
  }
  ui_pop_all_and_toggle();
  cambio_macchina_pagina();
  ui_esc_chiude_tutto = 1;
}

static void update_wifi_menu_enabled(void) {
  if (network_device_item != NULL &&
      ((network_device_item->value == 1 && !circle_has_onboard_ethernet()) ||
       (network_device_item->value == 2 && !circle_has_onboard_wifi()))) {
    network_device_item->value = 0;
    saved_network_device = 0;
  }


  int enabled = circle_has_onboard_wifi();
  update_network_address_items();
  if (wifi_settings_item) wifi_settings_item->disabled = !enabled;
  if (wifi_ssid_item) wifi_ssid_item->disabled = !enabled;
  if (wifi_security_item) wifi_security_item->disabled = !enabled;
  if (wifi_country_item) wifi_country_item->disabled = !enabled;
  if (wifi_connect_item) wifi_connect_item->disabled = !enabled;
}

struct menu_item *use_scaling_params_item[2];

struct menu_item *h_center_item[2];
struct menu_item *v_center_item[2];
struct menu_item *h_border_item[2];
struct menu_item *v_border_item[2];
struct menu_item *h_stretch_item[2];
static struct menu_item *meter_snd_item;
static struct menu_item *meter_snd2_item;
static struct menu_item *meter_geo_item;
static struct menu_item *meter_geo2_item;
static struct menu_item *meter_geo3_item;
struct menu_item *v_stretch_item[2];
int h_integer_stretch[2];
int v_integer_stretch[2];
int use_h_integer_stretch[2];
int use_v_integer_stretch[2];









static int switch_voce_visibile(const struct machine_entry *e) {


  if (e->custom && !switch_custom_visibile(e)) {
    return 0;
  }


  if (e->video_out == BMC64_VIDEO_OUT_COMPOSITE &&
      circle_board_type() != 0x11 && circle_board_type() != 0x08 &&
      circle_board_type() != 0x0d && circle_board_type() != 0x0e) {
    return 0;
  }



  if (circle_get_model() == 3 &&
      e->class == BMC64_MACHINE_CLASS_C64 && e->variante == 0) {
    return 0;
  }
  return 1;
}










struct geo_schermo {
  int presente;
  int hc, vc, hb, vb, hs, vs;
};
static struct geo_schermo geo_comp[2];
static struct geo_schermo geo_hdmi;



static int geo_m65 = 0;


static int geo_m65_320 = 0;

static int geo_504 = 0;



extern int emux_standard_dopo_reset(void) __attribute__((weak));
static int geo_std(void) {
  const int in_sospeso = emux_standard_dopo_reset != NULL ? emux_standard_dopo_reset() : -1;
  return in_sospeso >= 0 ? in_sospeso : (is_ntsc() ? 1 : 0);
}







extern int circle_hz_schermo(int *e_avvio) __attribute__((weak));
extern int circle_machine_timing_avvio(void) __attribute__((weak));
extern int switch_standard_scala(int ntsc, int display, int *fbw, int *fbh, int *sx, int *sy);
static int std_timing_ntsc(int t);
static void do_video_settings(int layer);

struct geo_strato {
  struct geo_schermo v;
  int uh, uv, ih, iv;
};
static struct geo_strato geo_viva[2];
static struct geo_schermo geo_messa[2];


static int geo_std_avvio(void) {
  return circle_machine_timing_avvio != NULL ? std_timing_ntsc(circle_machine_timing_avvio()) : geo_std();
}



static int geo_std_schermo(void) {
  const int hz = circle_hz_schermo != NULL ? circle_hz_schermo(NULL) : 0;
  return hz > 0 ? (hz == 60 ? 1 : 0) : geo_std_avvio();
}


static int geo_in_passo(void) {
  return is_composite() && geo_hdmi.presente == 0x3F && geo_std_schermo() == geo_std();
}

static int geo_uguale(const struct geo_schermo *a, const struct geo_schermo *b) {
  return a->presente == b->presente && a->hc == b->hc && a->vc == b->vc && a->hb == b->hb && a->vb == b->vb && a->hs == b->hs &&
         a->vs == b->vs;
}


static int geo_comp_legge(const char *name, int value) {
  static const char *chiavi[6] = {"h_center_c", "v_center_c", "h_border_c",
                                  "v_border_c", "h_stretch_c", "v_stretch_c"};

  if (strcmp(name, "geo_m65") == 0) {
    geo_m65 = value;
    return 1;
  }

  if (strcmp(name, "geo_m65_320") == 0) {
    geo_m65_320 = value;
    return 1;
  }

  if (strcmp(name, "geo_504") == 0) {
    geo_504 = value;
    return 1;
  }
  const size_t n = strlen(name);
  int std, i;
  if (n < 2) {
    return 0;
  }
  std = name[n - 1] == 'p' ? 0 : (name[n - 1] == 'n' ? 1 : -1);
  if (std < 0) {
    return 0;
  }
  for (i = 0; i < 6; i++) {
    if (strlen(chiavi[i]) == n - 1 && strncmp(name, chiavi[i], n - 1) == 0) {
      if (emux_mega65 && geo_m65 < 309) {
        return 1;
      }
      if (emux_mega65 && !geo_m65_320) {
        return 1;
      }
      int *campo[6] = {&geo_comp[std].hc, &geo_comp[std].vc, &geo_comp[std].hb,
                       &geo_comp[std].vb, &geo_comp[std].hs, &geo_comp[std].vs};
      *campo[i] = value;
      geo_comp[std].presente |= 1 << i;
      return 1;
    }
  }
  return 0;
}

static void geo_scrivi(FILE *fp, const char *suf, const struct geo_schermo *g) {
  fprintf(fp, "h_center_%s=%d\n", suf, g->hc);
  fprintf(fp, "v_center_%s=%d\n", suf, g->vc);
  fprintf(fp, "h_border_%s=%d\n", suf, g->hb);
  fprintf(fp, "v_border_%s=%d\n", suf, g->vb);
  fprintf(fp, "h_stretch_%s=%d\n", suf, g->hs);
  fprintf(fp, "v_stretch_%s=%d\n", suf, g->vs);
}

static void geo_dalle_voci(struct geo_schermo *g) {
  g->presente = 0x3F;
  g->hc = h_center_item[0]->value;
  g->vc = v_center_item[0]->value;
  g->hb = h_border_item[0]->value;
  g->vb = v_border_item[0]->value;
  g->hs = h_stretch_item[0]->value;
  g->vs = v_stretch_item[0]->value;
}



static void geo_salva(FILE *fp) {
  struct geo_schermo adesso;
  int s;


  if (emux_mega65) {
    fprintf(fp, "geo_m65=309\n");
  }
  if (emux_mega65) {
    fprintf(fp, "geo_m65_320=1\n");
  }


  if (!emux_mega65 && (geo_504 || (geo_comp[0].presente != 0x3F && geo_comp[1].presente != 0x3F))) {
    fprintf(fp, "geo_504=1\n");
  }
  geo_dalle_voci(&adesso);
  if (is_composite() && geo_hdmi.presente == 0x3F) {
    geo_scrivi(fp, "0", &geo_hdmi);



    const int in_passo = geo_in_passo() || geo_std() == geo_std_avvio();
    if (in_passo) {
      geo_comp[geo_std()] = adesso;
    }
    for (s = 0; s < 2; s++) {
      if (!(in_passo && s == geo_std()) && geo_viva[s].v.presente == 0x3F && !geo_uguale(&geo_viva[s].v, &geo_messa[s])) {
        geo_comp[s] = geo_viva[s].v;
      }
    }
  } else {
    geo_scrivi(fp, "0", &adesso);
  }
  for (s = 0; s < 2; s++) {
    if (geo_comp[s].presente == 0x3F) {
      geo_scrivi(fp, s ? "cn" : "cp", &geo_comp[s]);
    }
  }
}

struct menu_item *pip_location_item;
struct menu_item *pip_swapped_item;

struct menu_item *c40_80_column_item;
struct menu_item *dir_convention_item;

struct menu_item *scaling_interp_item;
struct menu_item *pixel_filter_item;


static int scaling_interp_mode(void) {


  if (lettore_sid_impostazioni()) {
    return 0;
  }
  return scaling_interp_item->choice_ints[scaling_interp_item->value];
}



struct menu_item* s_enable_shader_item;
struct menu_item* s_crt_preset_item;
struct menu_item* s_curvature_item;
struct menu_item* s_curvature_x_item;
struct menu_item* s_curvature_y_item;
struct menu_item* s_skew_x_item;
struct menu_item* s_skew_y_item;
struct menu_item* s_trapezoid_item;
struct menu_item* s_rotation_item;
struct menu_item* s_overscan_item;
struct menu_item* s_convergence_item;
struct menu_item* s_red_offset_x_item;
struct menu_item* s_red_offset_y_item;
struct menu_item* s_blue_offset_x_item;
struct menu_item* s_blue_offset_y_item;
struct menu_item* s_convergence_radial_strength_item;
struct menu_item* s_horizontal_filtering_item;
struct menu_item* s_sigma_x_item;
struct menu_item* s_edge_blur_item;
struct menu_item* s_edge_blur_strength_item;
struct menu_item* s_edge_blur_radius_item;
struct menu_item* s_mask_enable_item;
struct menu_item* s_mask_item;
struct menu_item* s_mask_brightness_item;
struct menu_item* s_bloom_item;
struct menu_item* s_output_response_item;
struct menu_item* s_response_mode_item;
struct menu_item* s_level_mapping_item;
struct menu_item* s_scanlines_item;
struct menu_item* s_multisample_item;
struct menu_item* s_scanline_weight_item;
struct menu_item* s_scanline_gap_brightness_item;
struct menu_item* s_bloom_factor_item;
struct menu_item* s_vignette_item;
struct menu_item* s_vignette_strength_item;
struct menu_item* s_vignette_scale_item;
struct menu_item* s_vignette_softness_item;
struct menu_item* s_uneven_illumination_item;
struct menu_item* s_uneven_illumination_strength_item;
struct menu_item* s_uneven_illumination_scale_item;
struct menu_item* s_horizontal_jitter_item;
struct menu_item* s_horizontal_jitter_strength_item;
struct menu_item* s_horizontal_jitter_frequency_item;
struct menu_item* s_horizontal_jitter_speed_item;
struct menu_item* s_composite_artifacts_item;
struct menu_item* s_composite_chroma_blur_item;
struct menu_item* s_composite_luma_sharpen_item;
struct menu_item* s_composite_color_bleed_item;
struct menu_item* s_glass_reflection_item;
struct menu_item* s_glass_reflection_angle_item;
struct menu_item* s_glass_reflection_width_item;
struct menu_item* s_glass_reflection_position_item;
struct menu_item* s_rounded_screen_mask_item;
struct menu_item* s_rounded_corner_radius_item;
struct menu_item* s_rounded_border_softness_item;
struct menu_item* s_edge_glow_item;
struct menu_item* s_edge_glow_strength_item;
struct menu_item* s_edge_glow_width_item;
struct menu_item* s_noise_item;
struct menu_item* s_luminance_noise_item;
struct menu_item* s_chroma_noise_item;
struct menu_item* s_noise_speed_item;
struct menu_item* s_input_gamma_item;
struct menu_item* s_output_gamma_item;
struct menu_item* s_response_saturation_item;
struct menu_item* s_black_level_item;
struct menu_item* s_white_clip_item;

static void refresh_crt_shader_runtime(void);

struct crt_preset_binding {
  const char *key;
  struct menu_item **item;
};

#define CRT_PRESET_BIND(key, item) {key, &item},
static const struct crt_preset_binding s_crt_preset_bindings[] = {
#include "crt_preset_fields.inc"
};
#undef CRT_PRESET_BIND

#define CRT_PRESET_FIELD_COUNT \
  (sizeof(s_crt_preset_bindings) / sizeof(s_crt_preset_bindings[0]))
#define CRT_PRESET_DIR "/crt"
#define CRT_PRESET_EXTENSION ".crt"
#define CRT_PRESET_CURRENT_CHOICE 0

static char s_crt_preset_paths[MAX_CHOICES][MAX_STR_VAL_LEN];
static int s_crt_preset_applied_choice = CRT_PRESET_CURRENT_CHOICE;





#define CRT_PRESET_SALVATO_CORRENTE "*"
static int s_crt_modified;
static int s_crt_baseline[CRT_PRESET_FIELD_COUNT];
static struct menu_item *s_crt_save_name;
static char s_crt_prompt_name[MAX_MENU_STR];
static char s_crt_pending_name[MAX_MENU_STR];
static char s_crt_saved_name[MAX_STR_VAL_LEN];
static int s_crt_saved_name_letto;

static int unit;
static int joyswap;
static int statusbar_forced;

// Held here, exported for menu_usb to read
int pot_x_high_value;
int pot_x_low_value;
int pot_y_high_value;
int pot_y_low_value;

// Property names for load/save files
static char usb_btn_name[MAX_USB_DEVICES][16];
static char usb_pref_name[MAX_USB_DEVICES][16];
static char usb_x_name[MAX_USB_DEVICES][16];
static char usb_y_name[MAX_USB_DEVICES][16];
static char usb_x_t_name[MAX_USB_DEVICES][16];
static char usb_y_t_name[MAX_USB_DEVICES][16];
static char usb_mapping_name[MAX_USB_DEVICES][16];


const int num_d81_ext = 1;
static char d81_filt_ext[1][5] = {".d81"};

const int num_d64_ext = 1;
static char d64_filt_ext[1][5] = {".d64"};

const int num_sid_ext = 1;
static char sid_filt_ext[1][5] = {".sid"};

const int num_reu_ext = 1;
static char reu_filt_ext[1][5] = {".reu"};


const int num_disk_ext = 16;
static char disk_filt_ext[16][5] = {".d64", ".d67", ".d71", ".d80", ".d81",
                                    ".d82", ".d1m", ".d2m", ".d4m", ".g64",
                                    ".g71", ".g41", ".p64", ".x64", ".dhd", ".nib"};

const int num_tape_ext = 2;
static char tape_filt_ext[2][5] = {".t64", ".tap"};

const int num_cart_ext = 2;
static char cart_filt_ext[2][5] = {".crt", ".bin"};

const int num_snap_ext = 1;
char snap_filt_ext[1][5];

const int num_prg_ext = 1;
const char prg_filt_ext[1][5] = {".prg"};

const int num_ide64_ext = 2;
const char ide64_filt_ext[2][5] = {".cfa", ".hdd"};

#define TEST_FILTER_MACRO(funcname, numvar, filtarray)                         \
  static int funcname(char *name) {                                            \
    int include = 0;                                                           \
    int len = strlen(name);                                                    \
    int i;                                                                     \
    for (i = 0; i < numvar; i++) {                                             \
      if (len > 4 && !strcasecmp(name + len - 4, filtarray[i])) {              \
        include = 1;                                                           \
        break;                                                                 \
      }                                                                        \
    }                                                                          \
    return include;                                                            \
  }

// What directories to initialize file search dialogs with for
// each type of file.
// TODO: Make these start dirs configurable.
static const char default_volume_name[8] = "SD:";
static const char default_dir_names[NUM_DIR_TYPES][16] = {
    "/", "/disks", "/tapes", "/carts", "/snapshots", "/roms", "/", "/sids",
    "/REU", "/prg", "/C64U",
    "/"};





#define MENU_FILE_MANAGER 26000
#define MENU_FM_FILE 26001
#define MENU_FM_NUOVA 26002
#define MENU_FM_INCOLLA 26003
#define MENU_FM_AZIONE 26004
#define MENU_FM_CREA 26005
static void fm_righe(struct menu_item *lista);
static void fm_azioni(struct menu_item *voce);
static int fm_evento(struct menu_item *item);
static int fm_dal_riquadro = 0;

// Keep track of the current volume
static char current_volume_name[8] = "";
// Keep track of current directory for each type of file.
static char current_dir_names[NUM_DIR_TYPES][256];
// Set to the sub dir name for this type.
static char machine_sub_dir[16];


static char files_sub_dir[16];
// Keep track of last iec dirs for each drive
static char last_iec_dir[4][256];

static int usb1_mounted;
static int usb2_mounted;
static int usb3_mounted;






static struct menu_item *default_disk_image_item;
static struct menu_item *default_disk_drive_item;
static char default_disk_image[MAX_STR_VAL_LEN];
static int default_disk_drive = 8;

static const char *menu_basename(const char *path) {
  const char *slash;
  if (path == NULL || path[0] == '\0') {
    return "None";
  }
  slash = strrchr(path, '/');
  return slash == NULL ? path : slash + 1;
}

static void set_button_display(struct menu_item *item, const char *value) {
  if (item == NULL) {
    return;
  }
  strncpy(item->displayed_value, value, MAX_DSP_VAL_LEN - 1);
  item->displayed_value[MAX_DSP_VAL_LEN - 1] = '\0';
  item->prefer_str = 1;
}

static void default_disk_set_image(const char *path) {
  snprintf(default_disk_image, sizeof default_disk_image, "%s",
           path == NULL ? "" : path);
  if (default_disk_image_item != NULL) {
    snprintf(default_disk_image_item->str_value,
             sizeof default_disk_image_item->str_value, "%s",
             default_disk_image);
    set_button_display(default_disk_image_item,
                       menu_basename(default_disk_image));
  }
}

static void default_disk_set_drive(int drive) {
  int i;
  if (drive != DEFAULT_DISK_DRIVE_NONE && (drive < 8 || drive > 11)) {
    return;
  }
  default_disk_drive = drive;
  if (default_disk_drive_item == NULL) {
    return;
  }
  for (i = 0; i < default_disk_drive_item->num_choices; i++) {
    if (default_disk_drive_item->choice_ints[i] == drive) {
      default_disk_drive_item->value = i;
      return;
    }
  }
}


static void default_disk_reset(void) {
  default_disk_set_drive(8);
  default_disk_set_image("");
}

const char *menu_default_disk_image(void) { return default_disk_image; }

int menu_default_disk_drive(void) { return default_disk_drive; }








static int disco_tenuto_si[4];
static char disco_tenuto[4][MAX_STR_VAL_LEN];
static struct menu_item *disco_tenuto_item[4];


static int monta_volume_di(const char *path) {
  int usb = -1;
  int *mounted = NULL;
  if (strncmp(path, "USB:", 4) == 0) {
    usb = 0;
    mounted = &usb1_mounted;
  } else if (strncmp(path, "USB2:", 5) == 0) {
    usb = 1;
    mounted = &usb2_mounted;
  } else if (strncmp(path, "USB3:", 5) == 0) {
    usb = 2;
    mounted = &usb3_mounted;
  }
  if (mounted == NULL || *mounted) {
    return 1;
  }
  if (!circle_mount_usb(usb)) {
    return 0;
  }
  *mounted = 1;
  return 1;
}


const char *menu_disco_tenuto(int unit) {


  if (emux_mega65) {
    return NULL;
  }
  if (unit < 8 || unit > 11 || !disco_tenuto_si[unit - 8] || disco_tenuto[unit - 8][0] == '\0') {
    return NULL;
  }
  return disco_tenuto[unit - 8];
}


int menu_disco_tenuto_volume(int unit) {
  const char *p = menu_disco_tenuto(unit);
  return p == NULL ? 0 : monta_volume_di(p);
}



int menu_default_disk_prepare_volume(void) {
  int usb = -1;
  int *mounted = NULL;
  if (strncmp(default_disk_image, "USB:", 4) == 0) {
    usb = 0;
    mounted = &usb1_mounted;
  } else if (strncmp(default_disk_image, "USB2:", 5) == 0) {
    usb = 1;
    mounted = &usb2_mounted;
  } else if (strncmp(default_disk_image, "USB3:", 5) == 0) {
    usb = 2;
    mounted = &usb3_mounted;
  }
  if (mounted == NULL || *mounted) {
    return 1;
  }
  if (!circle_mount_usb(usb)) {
    return 0;
  }
  *mounted = 1;
  return 1;
}

// Temp storage for full path name concatenations.


static char full_path_str[MAX_STR_VAL_LEN * 3];

// Keep track of last known position in the file list.
static int current_dir_pos[NUM_DIR_TYPES];

TEST_FILTER_MACRO(test_disk_name, num_disk_ext, disk_filt_ext);
TEST_FILTER_MACRO(test_tape_name, num_tape_ext, tape_filt_ext);
TEST_FILTER_MACRO(test_cart_name, num_cart_ext, cart_filt_ext);
TEST_FILTER_MACRO(test_snap_name, num_snap_ext, snap_filt_ext);
TEST_FILTER_MACRO(test_prg_name, num_prg_ext, prg_filt_ext);
TEST_FILTER_MACRO(test_ide64_name, num_ide64_ext, ide64_filt_ext);
TEST_FILTER_MACRO(test_d81_name, num_d81_ext, d81_filt_ext);
TEST_FILTER_MACRO(test_d64_name, num_d64_ext, d64_filt_ext);
TEST_FILTER_MACRO(test_sid_name, num_sid_ext, sid_filt_ext);
TEST_FILTER_MACRO(test_reu_name, num_reu_ext, reu_filt_ext);

static void rtrim(char *txt) {
  if (!txt) return;
  int p=strlen(txt)-1;
  while (p >= 0 && isspace((unsigned char)txt[p])) { txt[p] = '\0'; p--; }
}

static char* ltrim(char *txt) {
  if (!txt) return NULL;
  int p=0;
  while (isspace(txt[p])) { p++; }
  return txt+p;
}

static void get_key_and_value(char *line, char **key, char **value) {
   for (int i=0;i<strlen(line);i++) {
      if (line[i] == '=') {
         line[i] = '\0';
         *key = ltrim(&line[0]);
         rtrim(*key);
         *value = ltrim(&line[i+1]);
         rtrim(*value);
         return;
      }
   }
   *key = 0;
   *value = 0;
}

static void unquote_wifi_value(char *value) {
  size_t length = strlen(value);
  if (length >= 2 && value[0] == '"' && value[length - 1] == '"') {
    memmove(value, value + 1, length - 2);
    value[length - 2] = '\0';
  }
}


static int wifi_paese_valido(const char *c) {
  return strlen(c) == 2 && c[0] >= 'A' && c[0] <= 'Z' &&
         c[1] >= 'A' && c[1] <= 'Z';
}






static int wifi_psk_esadecimale(const char *p) {
  int i;
  if (strlen(p) != 64) {
    return 0;
  }
  for (i = 0; i < 64; i++) {
    if (!((p[i] >= '0' && p[i] <= '9') || (p[i] >= 'a' && p[i] <= 'f') ||
          (p[i] >= 'A' && p[i] <= 'F'))) {
      return 0;
    }
  }
  return 1;
}





static char wifi_ssid_letto[MAX_STR_VAL_LEN];
static int wifi_sicurezza_letta = 0;
static int wifi_file_letto = 0;



static char wifi_psk_rete[MAX_STR_VAL_LEN];
static int wifi_psk_di_questa_rete(void) {
  return wifi_psk_rete[0] == '\0' || strcmp(wifi_psk_rete, wifi_ssid_item->str_value) == 0;
}



static int wifi_psk_valida(const char *p) {
  const size_t n = strlen(p);
  return (n >= 8 && n <= 63) || wifi_psk_esadecimale(p);
}

static void load_wifi_settings(void) {
  FILE *fp = fopen("/wpa_supplicant.conf", "r");
  if (fp == NULL) {
    return;
  }
  wifi_file_letto = 1;

  char line[MAX_STR_VAL_LEN];
  while (fgets(line, sizeof(line), fp) != NULL) {
    char *name;
    char *value;
    get_key_and_value(line, &name, &value);
    if (name == NULL || value == NULL) {
      continue;
    }
    unquote_wifi_value(value);
    if (strcmp(name, "network") == 0) {
      wifi_psk[0] = '\0';
      wifi_psk_letta[0] = '\0';
    } else if (strcmp(name, "ssid") == 0) {
      strncpy(wifi_ssid_item->str_value, value, wifi_ssid_item->max_length);
      wifi_ssid_item->str_value[wifi_ssid_item->max_length] = '\0';
    } else if (strcmp(name, "psk") == 0) {
      strncpy(wifi_psk, value, sizeof(wifi_psk) - 1);
      wifi_psk[sizeof(wifi_psk) - 1] = '\0';
      strcpy(wifi_psk_letta, wifi_psk);
    } else if (strcmp(name, "key_mgmt") == 0) {
      wifi_security_item->value = strcmp(value, "NONE") == 0 ? 1 : 0;
    } else if (strcmp(name, "country") == 0) {
      strncpy(wifi_country_item->str_value, value,
              wifi_country_item->max_length);
      wifi_country_item->str_value[wifi_country_item->max_length] = '\0';
      if (wifi_paese_valido(wifi_country_item->str_value)) {
        strcpy(wifi_country_saved, wifi_country_item->str_value);
      }
    }
  }
  fclose(fp);

  wifi_ssid_item->value = strlen(wifi_ssid_item->str_value);
  wifi_country_item->value = strlen(wifi_country_item->str_value);
  snprintf(wifi_ssid_letto, sizeof(wifi_ssid_letto), "%s", wifi_ssid_item->str_value);
  wifi_sicurezza_letta = wifi_security_item->value;
  snprintf(wifi_psk_rete, sizeof(wifi_psk_rete), "%s", wifi_ssid_item->str_value);
}


static int wifi_da_scrivere(void) {
  const int stesso = strcmp(wifi_ssid_item->str_value, wifi_ssid_letto) == 0;

  if (wifi_ssid_item->str_value[0] == '\0') {
    return 0;
  }

  if (wifi_security_item->value == 0 && (!wifi_psk_valida(wifi_psk) || !wifi_psk_di_questa_rete())) {
    return 0;
  }
  if (!wifi_file_letto) {
    return wifi_security_item->value != 0 || wifi_psk[0] != '\0';
  }
  if (stesso && wifi_security_item->value == wifi_sicurezza_letta && strcmp(wifi_psk, wifi_psk_letta) == 0) {
    return 0;
  }

  return wifi_security_item->value != 0 || (wifi_psk[0] != '\0' && (stesso || strcmp(wifi_psk, wifi_psk_letta) != 0));
}


static int wifi_password_scartata(void) {
  return network_device_item != NULL && network_device_item->value == 2 && wifi_ssid_item->str_value[0] != '\0' &&
         wifi_security_item->value == 0 && wifi_psk[0] != '\0' && !wifi_psk_valida(wifi_psk) && wifi_psk_di_questa_rete() &&
         (strcmp(wifi_psk, wifi_psk_letta) != 0 || strcmp(wifi_ssid_item->str_value, wifi_ssid_letto) != 0);
}



static int wifi_le_altre(const char *file, const char *ssid, char *nuovo, size_t misura, int *priorita, int *reti) {
  const char *r = file;
  size_t k = 0, inizio = 0;
  int dentro = 0, e_lei = 0, sua = 0, guasta = 0;

  *priorita = 0;
  *reti = 0;
  while (*r) {
    const char *fine = strchr(r, '\n');
    const size_t lungo = fine ? (size_t)(fine - r) + 1 : strlen(r);
    const char *p = r + strspn(r, " \t");
    const size_t resto = lungo - (size_t)(p - r);

    if (k + lungo + 2 > misura) {
      return -1;
    }
    if (!dentro && strncmp(p, "country=", 8) == 0) {
      r += lungo;
      continue;
    }
    if (!dentro && strncmp(p, "network={", 9) == 0) {
      dentro = 1;
      e_lei = 0;
      sua = 0;
      guasta = 0;
      inizio = k;
    } else if (dentro && strncmp(p, "ssid=", 5) == 0) {
      const size_t n = strlen(ssid);
      e_lei = resto >= n + 7 && p[5] == '"' && strncmp(p + 6, ssid, n) == 0 && p[6 + n] == '"';
    } else if (dentro && strncmp(p, "priority=", 9) == 0) {
      sua = atoi(p + 9);
    } else if (dentro && strncmp(p, "psk=\"", 5) == 0) {


      const char *q = r + lungo;
      while (q > p + 5 && q[-1] != '"') {
        q--;
      }
      if (q > p + 5) {
        const size_t n = (size_t)(q - 1 - (p + 5));
        guasta = n < 8 || n > 63;
      }
    }
    memcpy(nuovo + k, r, lungo);
    k += lungo;
    if (dentro && *p == '}') {
      dentro = 0;
      if (nuovo[k - 1] != '\n') {
        nuovo[k++] = '\n';
      }
      if (e_lei || guasta) {
        k = inizio;
      } else {
        (*reti)++;
        if (sua > *priorita) {
          *priorita = sua;
        }
      }
    }
    r += lungo;
  }
  if (dentro) {
    return -1;
  }
  if (k > 0 && nuovo[k - 1] != '\n') {
    nuovo[k++] = '\n';
  }
  while (k > 1 && nuovo[k - 1] == '\n' && nuovo[k - 2] == '\n') {
    k--;
  }
  nuovo[k] = '\0';
  return (int)k;
}

static int save_wifi_settings(void) {
  static char prima[8192], altre[8192];
  int quante = 0, priorita = 0, reti = 0;
  FILE *fp;

  if (wifi_security_item->value == 0 && !wifi_psk_valida(wifi_psk)) {
    return 1;
  }
  fp = fopen("/wpa_supplicant.conf", "r");
  if (fp != NULL) {
    const size_t n = fread(prima, 1, sizeof(prima) - 1, fp);
    const int intero = n < sizeof(prima) - 1;
    fclose(fp);
    prima[n] = '\0';
    quante = intero && strlen(prima) == n ? wifi_le_altre(prima, wifi_ssid_item->str_value, altre, sizeof(altre), &priorita, &reti) : -1;
  }
  fp = fopen("/wpa_supplicant.conf", "w");
  if (fp == NULL) {
    return 1;
  }

  fprintf(fp, "country=%s\n\n",
          wifi_paese_valido(wifi_country_item->str_value)
              ? wifi_country_item->str_value : wifi_country_saved);
  if (quante > 0) {
    fwrite(altre + strspn(altre, "\r\n"), 1, strlen(altre + strspn(altre, "\r\n")), fp);
  }
  fprintf(fp, "network={\n");
  fprintf(fp, "\tssid=\"%s\"\n", wifi_ssid_item->str_value);
  if (quante > 0 && reti > 0) {
    fprintf(fp, "\tpriority=%d\n", priorita + 1);
  }
  if (wifi_security_item->value == 0) {
    if (wifi_psk_esadecimale(wifi_psk)) {
      fprintf(fp, "\tpsk=%s\n", wifi_psk);
    } else {
      fprintf(fp, "\tpsk=\"%s\"\n", wifi_psk);
    }
    fprintf(fp, "\tkey_mgmt=WPA-PSK\n");
  } else {
    fprintf(fp, "\tkey_mgmt=NONE\n");
  }
  fprintf(fp, "}\n");
  if (fclose(fp) != 0) {
    return 1;
  }
  wifi_file_letto = 1;
  snprintf(wifi_ssid_letto, sizeof(wifi_ssid_letto), "%s", wifi_ssid_item->str_value);
  snprintf(wifi_psk_letta, sizeof(wifi_psk_letta), "%s", wifi_psk);
  wifi_sicurezza_letta = wifi_security_item->value;
  return 0;
}








static void wifi_paese_cambiato(void) {

  static char vecchio[8192];
  static char nuovo[8192 + 32];
  size_t n, k = 0;
  int scritto = 0;
  const char *c = wifi_country_item->str_value;
  FILE *fp;

  if (!wifi_paese_valido(c) || strcmp(c, wifi_country_saved) == 0) {
    return;
  }
  fp = fopen("/wpa_supplicant.conf", "r");
  if (fp == NULL) {
    return;
  }
  n = fread(vecchio, 1, sizeof(vecchio) - 1, fp);
  if (!feof(fp)) {
    fclose(fp);
    ui_error("wpa_supplicant.conf too big");
    return;
  }
  fclose(fp);
  vecchio[n] = '\0';
  for (const char *r = vecchio; *r; ) {
    const char *fine = strchr(r, '\n');
    size_t lung = fine ? (size_t)(fine - r) + 1 : strlen(r);
    if (k + lung + 16 > sizeof(nuovo)) {
      ui_error("wpa_supplicant.conf too big");
      return;
    }
    if (strncmp(r, "country=", 8) == 0) {
      k += sprintf(nuovo + k, "country=%s\n", c);
      scritto = 1;
    } else {
      memcpy(nuovo + k, r, lung);
      k += lung;
    }
    r += lung;
  }
  if (!scritto) {
    memmove(nuovo + 11, nuovo, k);
    memcpy(nuovo, "country=", 8);
    nuovo[8] = c[0];
    nuovo[9] = c[1];
    nuovo[10] = '\n';
    k += 11;
  }
  fp = fopen("/wpa_supplicant.conf", "w");
  if (fp == NULL || fwrite(nuovo, 1, k, fp) != k) {
    if (fp != NULL) {
      fclose(fp);
    }
    ui_error("Cannot save WiFi country");
    return;
  }
  if (fclose(fp) != 0) {
    ui_error("Cannot save WiFi country");
    return;
  }
  strcpy(wifi_country_saved, c);
  ui_info("WiFi country saved, reboot to apply");
}

static void show_wifi_connect_dialog(void) {
  struct menu_item *root = ui_push_menu(42, 6);
  struct menu_item *prompt = ui_menu_add_button(
      MENU_ID_DO_NOTHING, root, "Enter WiFi PSK");
  prompt->disabled = 1;
  ui_menu_add_divider(root);

  if (!wifi_psk_di_questa_rete()) {
    snprintf(wifi_psk, sizeof(wifi_psk), "%s",
             strcmp(wifi_ssid_item->str_value, wifi_ssid_letto) == 0 ? wifi_psk_letta : "");
    snprintf(wifi_psk_rete, sizeof(wifi_psk_rete), "%s", wifi_ssid_item->str_value);
  }




  wifi_psk_item = ui_menu_add_text_field_limit(
      MENU_WIFI_PSK, root, "WiFi PSK", wifi_psk, 64);


  if (wifi_psk_item != NULL) {
    wifi_psk_item->textfield_gap = 3;





    wifi_psk_item->textfield_masked =
        wifi_psk[0] != '\0' && strcmp(wifi_psk, wifi_psk_letta) == 0;
  }
  ui_menu_add_button(MENU_WIFI_CONNECT_NOW, root, "Save & Reboot");
  ui_select_first_interactive_item();
  ui_render_single_frame();
}





static void accoda(char *dst, size_t max, const char *src) {
  size_t n = strlen(dst);
  if (src == NULL || n + 1 >= max) {
    return;
  }
  strncpy(dst + n, src, max - n - 1);
  dst[max - 1] = '\0';
}



static int finisce_con_slash(const char *dir) {
  size_t n = strlen(dir);
  return n > 0 && dir[n - 1] == '/';
}




static const char *const volumi_corti[2] = {"E8B:", "P4W:"};
static const char *const volumi_lunghi[2] = {"Edicola8bit:", "Plus4World:"};


static void volume_bottone_lungo(struct menu_item *it, const char *lungo, int colonne) {
  if (it != NULL && (int)strlen(lungo) <= colonne - 1 && strlen(lungo) < sizeof(it->name)) {
    strcpy(it->name, lungo);
  }
}


static void volume_riga_lunga(struct menu_item *it) {
  int i;
  if (it == NULL) {
    return;
  }
  for (i = 0; i < 2; i++) {
    size_t n = strlen(volumi_corti[i]);
    if (strncmp(it->name, volumi_corti[i], n) == 0) {
      char b[sizeof(it->name)];
      int k = snprintf(b, sizeof(b), "%s%s", volumi_lunghi[i], it->name + n);
      if (k > 0 && (size_t)k < sizeof(b)) {
        strcpy(it->name, b);
      }
      return;
    }
  }
}

static char *fullpath(DirType dir_type, char *name) {
  full_path_str[0] = '\0';
  accoda(full_path_str, sizeof(full_path_str), current_volume_name);
  accoda(full_path_str, sizeof(full_path_str), current_dir_names[dir_type]);
  // Put a trailing slash unless we are at the root
  if (!finisce_con_slash(current_dir_names[dir_type])) {
    accoda(full_path_str, sizeof(full_path_str), "/");
  }
  accoda(full_path_str, sizeof(full_path_str), name);
  return full_path_str;
}

// Remove one directory from the end of path
static void remove_dir(char *path) {
  int i;
  // Remove last directory from current_dir_names
  i = strlen(path) - 1;
  while (path[i] != '/' && i > 0)
    i--;
  path[i] = '\0';
  if (strlen(path) == 0) {
    strcpy(path, "/");
  }
}













static void nas_torna_alla_scheda(void);
static void e8b_torna_alla_scheda(void);
static void csdb_torna_alla_scheda(void);
static void p4w_torna_alla_scheda(void);
static void modland_torna_alla_scheda(void);
static void modland_riga_lunga(struct menu_item *it);
static void archivi_torna_alla_scheda(void);
static void archivi_riga_lunga(struct menu_item *it);
static void hvsc_torna_alla_scheda(void);

static DIR *apri_la_cartella(DirType dir_type) {
  char ricordata[sizeof(current_dir_names[0])];
  DIR *dp;

  strcpy(ricordata, current_dir_names[dir_type]);
  dp = opendir(fullpath(dir_type, ""));
  while (dp == NULL && current_dir_names[dir_type][0] != '\0' &&
         strcmp(current_dir_names[dir_type], "/") != 0) {
    remove_dir(current_dir_names[dir_type]);
    dp = opendir(fullpath(dir_type, ""));
  }
  if (dp == NULL) {
    strcpy(current_dir_names[dir_type], ricordata);
  }
  return dp;
}


static int numero_usb(const char *volume) {
  if (strcmp(volume, "USB:") == 0) return 0;
  if (strcmp(volume, "USB2:") == 0) return 1;
  if (strcmp(volume, "USB3:") == 0) return 2;
  return -1;
}


static int numero_floppy(const char *volume) {
  if (strcmp(volume, "FLP1:") == 0) return 0;
  if (strcmp(volume, "FLP2:") == 0) return 1;
  return -1;
}

static void usb_segna_montata(int usb, int montata) {
  if (usb == 0) usb1_mounted = montata;
  if (usb == 1) usb2_mounted = montata;
  if (usb == 2) usb3_mounted = montata;
}
























#define RICERCA_MAX 30
static char ricerca_testo[RICERCA_MAX + 1];
static char ricerca_bozza[RICERCA_MAX + 1];
static int ricerca_riga;





static int ricerca_dentro;
static int ricerca_da_se;
static int ricerca_sul_primo;
static struct menu_item *ricerca_root;
static struct menu_item *ricerca_item_riga;
static struct menu_item *ricerca_item_primo;


static char ricerca_scelto[MAX_STR_VAL_LEN];
static int ricerca_scelto_dir = -1;




static int ricerca_da_rifare;
static int ricerca_pos = -1;

static void ricerca_spegni(void) {
  ricerca_dentro = 0;
  ricerca_testo[0] = '\0';
  ricerca_bozza[0] = '\0';
  ricerca_riga = 0;
  ricerca_sul_primo = 0;
  ricerca_da_rifare = 0;
  ricerca_pos = -1;
}



static void ricerca_testo_da(const char *s) {
  size_t n;

  strncpy(ricerca_testo, s, RICERCA_MAX);
  ricerca_testo[RICERCA_MAX] = '\0';
  n = strlen(ricerca_testo);
  while (n > 0 && ricerca_testo[n - 1] == ' ') {
    ricerca_testo[--n] = '\0';
  }
}




static int ricerca_combacia(const char *pat, const char *nome) {
  for (;;) {
    if (*pat == '*') {
      while (*pat == '*') {
        pat++;
      }
      if (*pat == '\0') {
        return 1;
      }
      for (; *nome != '\0'; nome++) {
        if (ricerca_combacia(pat, nome)) {
          return 1;
        }
      }
      return 0;
    }
    if (*pat == '\0') {
      return *nome == '\0';
    }
    if (*nome == '\0') {
      return 0;
    }
    if (*pat != '?' &&
        toupper((unsigned char)*pat) != toupper((unsigned char)*nome)) {
      return 0;
    }
    pat++;
    nome++;
  }
}





static int max_rom_per_nome(const char *nome);
static int nome_passa_il_filtro(const char *nome, int filter) {
  if (filter == FILTER_DISK) {
    return test_disk_name(nome);
  } else if (filter == FILTER_TAPE) {
    return test_tape_name(nome);
  } else if (filter == FILTER_CART) {
    return test_cart_name(nome) || max_rom_per_nome(nome);
  } else if (filter == FILTER_SNAP) {
    return test_snap_name(nome);
  } else if (filter == FILTER_PRGS) {
    return test_prg_name(nome);
  } else if (filter == FILTER_IDE64) {
    return test_ide64_name(nome);
  } else if (filter == FILTER_D81) {
    return test_d81_name(nome);
  } else if (filter == FILTER_D64) {
    return test_d64_name(nome);
  } else if (filter == FILTER_SID) {
    return test_sid_name(nome);
  } else if (filter == FILTER_REU) {
    return test_reu_name(nome);
  } else if (filter == FILTER_DIRS) {
    return 0;
  } else if (filter == FILTER_NONE) {
    return 1;
  }
  return 0;
}



static int ricerca_passa(const char *nome) {
  char pat[RICERCA_MAX + 3];
  size_t n;

  if (ricerca_testo[0] == '\0') {
    return 1;
  }
  if (ricerca_dentro) {
    pat[0] = '*';
    strcpy(pat + 1, ricerca_testo);
  } else {
    strcpy(pat, ricerca_testo);
  }
  n = strlen(pat);
  if (pat[n - 1] != '*') {
    pat[n] = '*';
    pat[n + 1] = '\0';
  }
  return ricerca_combacia(pat, nome);
}






static void ricerca_scegli_il_modo(DIR *dp, int filter) {
  struct dirent *ep;
  int trovato = 0;

  ricerca_dentro = 0;
  if (ricerca_testo[0] == '\0' || dp == NULL) {
    return;
  }
  while ((ep = readdir(dp)) != NULL) {
    if (ep->d_name[0] == '.' && ep->d_name[1] == '_') {
      continue;
    }
    if (ep->d_type == DT_DIR) {
      if (ricerca_passa(ep->d_name)) {
        trovato = 1;
        break;
      }
    } else if (nome_passa_il_filtro(ep->d_name, filter) &&
               ricerca_passa(ep->d_name)) {
      trovato = 1;
      break;
    }
  }
  rewinddir(dp);
  ricerca_dentro = !trovato;
}



static int lista_col_nome_nuovo(int menu_id) {
  return menu_id == MENU_SAVE_SNAP_FILE ||
         menu_id == MENU_REU_SAVE_IMAGE_AS_FILE ||
         (menu_id >= MENU_CREATE_D64_FILE && menu_id <= MENU_CREATE_TAP_FILE);
}


static int ricerca_indice(struct menu_item *root, struct menu_item *voce) {
  struct menu_item *p;
  int i = 0;

  for (p = root->first_child; p != NULL; p = p->next, i++) {
    if (p == voce) {
      return i;
    }
  }
  return -1;
}


static int ricerca_ritrova_scelto(struct menu_item *root, int dir_type) {
  struct menu_item *p;
  int i = 0;

  if (ricerca_scelto_dir != dir_type || ricerca_scelto[0] == '\0') {
    return -1;
  }
  ricerca_scelto_dir = -1;
  for (p = root->first_child; p != NULL; p = p->next, i++) {
    if (p->sub_id == MENU_SUB_PICK_FILE && p->type != TEXTFIELD &&
        strcmp(p->str_value, ricerca_scelto) == 0) {
      return i;
    }
  }
  return -1;
}

// Clears the file menu and populates it with files.






#define PREFERITI_FILE "/favourites.txt"





#undef PREFERITI_FILE
#define PREFERITI_VECCHIO "/favourites.txt"
#define PREFERITI_FILE preferiti_file()
static int preferiti_copia = 0;
static int preferiti_scrivi(void);

static const char *preferiti_file(void) {
  if (emux_mega65) {
    return "/MEGA65/favourites.txt";
  }
  switch (emux_machine_class) {
    case BMC64_MACHINE_CLASS_C128:
      return "/C128/favourites.txt";
    case BMC64_MACHINE_CLASS_VIC20:
      return "/VIC20/favourites.txt";
    case BMC64_MACHINE_CLASS_PLUS4:
    case BMC64_MACHINE_CLASS_PLUS4EMU:
      return "/PLUS4/favourites.txt";
    case BMC64_MACHINE_CLASS_PET:
      return "/PET/favourites.txt";
    default:
      return "/C64/favourites.txt";
  }
}


static const char *preferiti_file_c64u(void) {
  if (emux_c64u) {
    return "/C64U/favourites.txt";
  }
  return preferiti_file();
}
#undef PREFERITI_FILE
#define PREFERITI_FILE preferiti_file_c64u()
#define PREFERITI_MAX 200
#define PREFERITI_LUNGO (MAX_STR_VAL_LEN * 2)
static char preferiti[PREFERITI_MAX][PREFERITI_LUNGO];
static int preferiti_n = -1;
static int preferiti_troppi = 0;

static void preferiti_leggi(void) {
  char riga[PREFERITI_LUNGO];
  FILE *fp;

  preferiti_n = 0;
  preferiti_troppi = 0;
  fp = fopen(PREFERITI_FILE, "r");


  if (fp == NULL && emux_c64u && (fp = fopen("/C64/favourites.txt", "r")) != NULL) {
    preferiti_copia = 1;
    printf("[PREF] il C64 Ultimate la prima volta: la lista del C64 (/C64/favourites.txt) copiata in /C64U/favourites.txt\n");
  }
  if (fp == NULL && (fp = fopen(PREFERITI_VECCHIO, "r")) != NULL) {
    preferiti_copia = 1;
  }
  if (fp == NULL) {
    return;
  }
  while (fgets(riga, sizeof(riga), fp) != NULL) {
    size_t n = strlen(riga);
    while (n > 0 && (riga[n - 1] == '\n' || riga[n - 1] == '\r' || riga[n - 1] == ' ')) {
      riga[--n] = '\0';
    }
    if (n == 0 || riga[0] == '#') {
      continue;
    }
    if (preferiti_n >= PREFERITI_MAX) {
      preferiti_troppi = 1;
      break;
    }
    snprintf(preferiti[preferiti_n], PREFERITI_LUNGO, "%s", riga);
    preferiti_n++;
  }
  fclose(fp);
  printf("[PREF] %d preferiti da %s\n", preferiti_n, PREFERITI_FILE);
  if (preferiti_copia) {
    preferiti_copia = 0;
    printf("[PREF] la prima volta di questa macchina: la lista di prima (%s) copiata in %s, %d preferiti\n", PREFERITI_VECCHIO,
           PREFERITI_FILE, preferiti_n);
    preferiti_scrivi();
  }
}

static int preferiti_scrivi(void) {
  FILE *fp;
  int i;

  if (preferiti_troppi) {
    printf("[PREF] %s ha piu' di %d voci: non si riscrive\n", PREFERITI_FILE, PREFERITI_MAX);
    return -1;
  }
  fp = fopen(PREFERITI_FILE, "w");
  if (fp == NULL) {
    printf("[PREF] %s non si scrive\n", PREFERITI_FILE);
    return -1;
  }
  fprintf(fp, "# BMC64-NG favourites: one file per line. F4 in a file list adds or removes one.\n");
  for (i = 0; i < preferiti_n; i++) {
    fprintf(fp, "%s\n", preferiti[i]);
  }
  if (fclose(fp) != 0) {
    printf("[PREF] %s non si scrive\n", PREFERITI_FILE);
    return -1;
  }
  return 0;
}

static int preferito_indice(const char *percorso) {
  int i;

  if (preferiti_n < 0) {
    preferiti_leggi();
  }
  for (i = 0; i < preferiti_n; i++) {
    if (strcasecmp(preferiti[i], percorso) == 0) {
      return i;
    }
  }
  return -1;
}


static int preferito_cambia(const char *percorso) {
  char quale[PREFERITI_LUNGO];
  int i;

  snprintf(quale, sizeof(quale), "%s", percorso);
  i = preferito_indice(quale);
  if (preferiti_troppi) {
    return -3;
  }
  if (i >= 0) {
    for (; i + 1 < preferiti_n; i++) {
      memcpy(preferiti[i], preferiti[i + 1], PREFERITI_LUNGO);
    }
    preferiti_n--;
    printf("[PREF] tolto '%s'\n", quale);
    return preferiti_scrivi() == 0 ? 0 : -2;
  }
  if (preferiti_n >= PREFERITI_MAX) {
    return -1;
  }
  snprintf(preferiti[preferiti_n], PREFERITI_LUNGO, "%s", quale);
  preferiti_n++;
  printf("[PREF] aggiunto '%s'\n", quale);
  return preferiti_scrivi() == 0 ? 1 : -2;
}








#define LISTA_SORT_AZ (-1)
#define LISTA_SORT_ZA (-2)

static const char *lista_solo_nome(const char *p) {
  const char *n = strrchr(p, '/');
  return n != NULL ? n + 1 : p;
}

static int lista_ordine_az(const void *a, const void *b) {
  const char *x = (const char *)a;
  const char *y = (const char *)b;
  int c = strcasecmp(lista_solo_nome(x), lista_solo_nome(y));
  return c != 0 ? c : strcasecmp(x, y);
}

static int lista_ordine_za(const void *a, const void *b) {
  return lista_ordine_az(b, a);
}


static void righe_ordina(char (*righe)[PREFERITI_LUNGO], int n, int za) {
  if (n > 1) {
    qsort(righe, (size_t)n, PREFERITI_LUNGO, za ? lista_ordine_za : lista_ordine_az);
  }
}


static int righe_sposta(char (*righe)[PREFERITI_LUNGO], int n, int i, int verso) {
  char t[PREFERITI_LUNGO];
  int j = i + verso;

  if (i < 0 || i >= n || j < 0 || j >= n) {
    return i;
  }
  memcpy(t, righe[i], PREFERITI_LUNGO);
  memcpy(righe[i], righe[j], PREFERITI_LUNGO);
  memcpy(righe[j], t, PREFERITI_LUNGO);
  return j;
}


static void righe_sort_in_cima(struct menu_item *root, int id) {
  struct menu_item *s = ui_menu_add_button(id, root, "Sort A-Z");

  if (s != NULL) {
    s->value = LISTA_SORT_AZ;
  }
  s = ui_menu_add_button(id, root, "Sort Z-A");
  if (s != NULL) {
    s->value = LISTA_SORT_ZA;
  }
  ui_menu_add_divider(root);
}


static void righe_cursore_su(struct menu_item *root, int id, int v) {
  struct menu_item *c;

  if (root == NULL) {
    return;
  }
  for (c = root->first_child; c != NULL; c = c->next) {
    if (c->id == id && c->value == v) {
      ui_focus_item(c);
      return;
    }
  }
}

static int pref_sposta = -1;
static int pref_rimostra = 0;
static struct menu_item *pref_radice = NULL;
static void mostra_preferiti(void);

static void pref_chiusa(struct menu_item *vecchia, struct menu_item *nuova) {
  (void) vecchia;
  (void) nuova;
  pref_radice = NULL;
}


static void pref_di_nuovo(int v) {
  ui_pop_menu();
  pref_rimostra = 1;
  mostra_preferiti();
  righe_cursore_su(pref_radice, MENU_FAVOURITE_PICK, v);
}


static int pref_tasto_sposta(struct menu_item *current, long key) {
  int i = current->value;

  if (key == KEYCODE_Space) {
    if (i >= 0 && i < preferiti_n) {
      pref_sposta = pref_sposta == i ? -1 : i;
      printf("[PREF] %s la voce %d\n", pref_sposta >= 0 ? "presa" : "lasciata", i);
      pref_di_nuovo(i);
    }
    return 1;
  }
  if (pref_sposta >= 0 && (key == KEYCODE_Up || key == KEYCODE_Down)) {
    int j = righe_sposta(preferiti, preferiti_n, pref_sposta, key == KEYCODE_Up ? -1 : 1);

    if (j != pref_sposta) {
      pref_sposta = j;
      if (preferiti_scrivi() != 0) {
        overlay_avviso(preferiti_troppi ? "FAVOURITES.TXT TOO LONG: NOT SAVED" : "CANNOT WRITE FAVOURITES");
      }
    }
    pref_di_nuovo(pref_sposta);
    return 1;
  }
  return 0;
}



static int pref_invio(int v) {
  if (v == LISTA_SORT_AZ || v == LISTA_SORT_ZA) {
    int male;
    righe_ordina(preferiti, preferiti_n, v == LISTA_SORT_ZA);
    male = preferiti_scrivi() != 0;
    pref_sposta = -1;
    printf("[PREF] ordinati %s\n", v == LISTA_SORT_AZ ? "A-Z" : "Z-A");
    pref_di_nuovo(v);
    overlay_avviso(male ? (preferiti_troppi ? "FAVOURITES.TXT TOO LONG: NOT SAVED" : "CANNOT WRITE FAVOURITES")
                        : (v == LISTA_SORT_AZ ? "SORTED A-Z" : "SORTED Z-A"));
    return 1;
  }
  if (pref_sposta >= 0) {
    int i = pref_sposta;

    pref_sposta = -1;
    printf("[PREF] lasciata la voce %d (INVIO)\n", i);
    pref_di_nuovo(i);
    return 1;
  }
  return 0;
}










#define LISTA_FILE "/playlist.txt"
#define LISTA_MAX 500
static char lista[LISTA_MAX][PREFERITI_LUNGO];
static int lista_n = -1;
static int lista_troppi = 0;
static int lista_ora = -1;
static char sid_percorso_ora[PREFERITI_LUNGO];
static int sid_durate[SID_DURATA_MAX_BRANI];
static int sid_durate_n = 0;
static int sid_partenza = 1;
static struct menu_item *sid_durata_item = NULL;
static struct menu_item *sid_preload_item = NULL;



#define MENU_SID_PRELOAD_TUTTA 25871
static struct menu_item *sid_preload_tutta_item = NULL;


#define MENU_SID_MOSTRA 26021
#define SID_MOSTRA 4
static struct menu_item *sid_mostra_item[SID_MOSTRA];
static const struct {
  const char *voce, *salvata;
  int prima;
} sid_mostra_voci[SID_MOSTRA] = {
  {"Show VU meters", "sid_show_vu", 1},
  {"Show tune time", "sid_show_time", 1},
  {"Show tune info", "sid_show_info", 1},
  {"Show instrument names", "sid_show_instruments", 0},
};

static void sid_mostra_cambiata(struct menu_item *item) {
  ui_lettore_sid_mostra_metti(item->id - MENU_SID_MOSTRA, item->value);
}
static const int sid_durata_minuti[5] = { 1, 2, 3, 5, 10 };
static void menu_attesa_file(const char *percorso, const char *avviso);

static void lista_leggi(void) {
  char riga[PREFERITI_LUNGO];
  FILE *fp;

  lista_n = 0;
  lista_troppi = 0;
  fp = fopen(LISTA_FILE, "r");
  if (fp == NULL) {
    return;
  }
  while (fgets(riga, sizeof(riga), fp) != NULL) {
    size_t n = strlen(riga);
    while (n > 0 && (riga[n - 1] == '\n' || riga[n - 1] == '\r' || riga[n - 1] == ' ')) {
      riga[--n] = '\0';
    }
    if (n == 0 || riga[0] == '#') {
      continue;
    }
    if (lista_n >= LISTA_MAX) {
      lista_troppi = 1;
      break;
    }
    snprintf(lista[lista_n], PREFERITI_LUNGO, "%s", riga);
    lista_n++;
  }
  fclose(fp);
  printf("[LISTA] %d file da %s\n", lista_n, LISTA_FILE);
}

static int lista_scrivi(void) {
  FILE *fp;
  int i;

  if (lista_troppi) {
    printf("[LISTA] %s ha piu' di %d voci: non si riscrive\n", LISTA_FILE, LISTA_MAX);
    return -1;
  }
  fp = fopen(LISTA_FILE, "w");
  if (fp == NULL) {
    printf("[LISTA] %s non si scrive\n", LISTA_FILE);
    return -1;
  }
  fprintf(fp, "# BMC64-NG play list: one .sid per line. F4 in the .SID file list adds or removes one.\n");
  for (i = 0; i < lista_n; i++) {
    fprintf(fp, "%s\n", lista[i]);
  }
  if (fclose(fp) != 0) {
    printf("[LISTA] %s non si scrive\n", LISTA_FILE);
    return -1;
  }
  return 0;
}

static int lista_indice(const char *percorso) {
  int i;

  if (lista_n < 0) {
    lista_leggi();
  }
  for (i = 0; i < lista_n; i++) {
    if (strcasecmp(lista[i], percorso) == 0) {
      return i;
    }
  }
  return -1;
}


static int lista_cambia(const char *percorso) {
  char quale[PREFERITI_LUNGO];
  int i;

  snprintf(quale, sizeof(quale), "%s", percorso);
  i = lista_indice(quale);
  if (lista_troppi) {
    return -3;
  }
  if (i >= 0) {
    const int tolto = i;
    for (; i + 1 < lista_n; i++) {
      memcpy(lista[i], lista[i + 1], PREFERITI_LUNGO);
    }
    lista_n--;


    if (lista_n <= 0) {
      lista_ora = -1;
    } else if (lista_ora >= 0 && tolto <= lista_ora) {
      lista_ora = lista_ora > 0 ? lista_ora - 1 : (tolto == 0 ? lista_n - 1 : 0);
    }
    printf("[LISTA] tolto '%s'\n", quale);
    return lista_scrivi() == 0 ? 0 : -2;
  }
  if (lista_n >= LISTA_MAX) {
    return -1;
  }
  snprintf(lista[lista_n], PREFERITI_LUNGO, "%s", quale);
  lista_n++;
  printf("[LISTA] aggiunto '%s'\n", quale);
  return lista_scrivi() == 0 ? 1 : -2;
}



static int lista_sposta = -1;
static int lista_rimostra = 0;
static struct menu_item *lista_radice = NULL;
static void mostra_lista(void);

static void lista_chiusa(struct menu_item *vecchia, struct menu_item *nuova) {
  (void) vecchia;
  (void) nuova;
  lista_radice = NULL;
}

static void lista_di_nuovo(int v) {
  ui_pop_menu();
  lista_rimostra = 1;
  mostra_lista();
  righe_cursore_su(lista_radice, MENU_SID_PLAYLIST_PICK, v);
}


static void lista_chi_suona(char *suona, size_t n) {
  snprintf(suona, n, "%s", lista_ora >= 0 && lista_ora < lista_n ? lista[lista_ora] : "");
}

static void lista_ora_segue(const char *suona) {
  if (suona[0] != '\0') {
    lista_ora = lista_indice(suona);
  }
}

static int lista_tasto_sposta(struct menu_item *current, long key) {
  char suona[PREFERITI_LUNGO];
  int i = current->value;

  if (key == KEYCODE_Space) {
    if (i >= 0 && i < lista_n) {
      lista_sposta = lista_sposta == i ? -1 : i;
      printf("[LISTA] %s la voce %d\n", lista_sposta >= 0 ? "presa" : "lasciata", i);
      lista_di_nuovo(i);
    }
    return 1;
  }
  if (lista_sposta >= 0 && (key == KEYCODE_Up || key == KEYCODE_Down)) {
    int j;

    lista_chi_suona(suona, sizeof(suona));
    j = righe_sposta(lista, lista_n, lista_sposta, key == KEYCODE_Up ? -1 : 1);
    if (j != lista_sposta) {
      lista_sposta = j;
      lista_ora_segue(suona);
      if (lista_scrivi() != 0) {
        overlay_avviso(lista_troppi ? "PLAYLIST.TXT TOO LONG: NOT SAVED" : "CANNOT WRITE PLAY LIST");
      }
    }
    lista_di_nuovo(lista_sposta);
    return 1;
  }
  return 0;
}


static int lista_invio(int v) {
  char suona[PREFERITI_LUNGO];
  int i;

  if (v == LISTA_SORT_AZ || v == LISTA_SORT_ZA) {
    lista_chi_suona(suona, sizeof(suona));
    righe_ordina(lista, lista_n, v == LISTA_SORT_ZA);
    lista_ora_segue(suona);
    i = lista_scrivi();
    lista_sposta = -1;
    printf("[LISTA] ordinata %s, suona il posto %d\n", v == LISTA_SORT_AZ ? "A-Z" : "Z-A", lista_ora);
    lista_di_nuovo(v);
    overlay_avviso(i != 0 ? (lista_troppi ? "PLAYLIST.TXT TOO LONG: NOT SAVED" : "CANNOT WRITE PLAY LIST")
                          : (v == LISTA_SORT_AZ ? "SORTED A-Z" : "SORTED Z-A"));
    return 1;
  }
  if (lista_sposta >= 0) {
    int i = lista_sposta;

    lista_sposta = -1;
    printf("[LISTA] lasciata la voce %d (INVIO)\n", i);
    lista_di_nuovo(i);
    return 1;
  }
  return 0;
}

static void sid_precarica_vicini(void);


static void sid_ora_e_durate(const char *percorso) {
  int nel_db = 0;

  snprintf(sid_percorso_ora, sizeof(sid_percorso_ora), "%s", percorso);
  sid_durate_n = sid_durata_leggi(sid_percorso_ora, sid_durate, SID_DURATA_MAX_BRANI, &sid_partenza, &nel_db);
  printf("[LISTA] suona '%s': %d brani, partenza %d, %s\n", sid_percorso_ora, sid_durate_n, sid_partenza,
         nel_db ? "durate dal Songlengths.md5" : "non nel Songlengths.md5");
  sid_precarica_vicini();
}


static int sid_durata_ora(void) {
  int b = emux_sid_quale_brano();
  int m = sid_durata_minuti[2];

  if (b < 1) {
    b = sid_partenza;
  }
  if (b >= 1 && b <= sid_durate_n && sid_durate[b - 1] > 0) {
    return sid_durate[b - 1];
  }
  if (sid_durata_item != NULL && sid_durata_item->value >= 0 && sid_durata_item->value < 5) {
    m = sid_durata_minuti[sid_durata_item->value];
  }
  return m * 60;
}


static void sid_lista_ferma(void) {
  lista_ora = -1;
  sid_percorso_ora[0] = '\0';
  sid_durate_n = 0;
}


static void liste_da_rileggere(void) {
  char suona[PREFERITI_LUNGO];

  preferiti_n = -1;
  lista_chi_suona(suona, sizeof(suona));
  lista_n = -1;
  lista_ora = -1;
  lista_ora_segue(suona);
}

static int lista_verso = 1;


static int sid_carica_ora(const char *percorso) {
  char p[PREFERITI_LUNGO];
  int tentativi = (lista_ora >= 0 && lista_n > 0) ? lista_n : 1;

  snprintf(p, sizeof(p), "%s", percorso);
  while (tentativi-- > 0) {
    if (emux_sid_carica(p) >= 0) {
      sid_ora_e_durate(p);
      sid_aggiorna_righe();
      overlay_avviso(emux_sid_chi_suona(0));
      return 0;
    }
    printf("[LISTA] '%s' non suona\n", p);
    if (lista_ora < 0 || lista_n <= 0) {
      break;
    }
    lista_ora = (lista_ora + lista_verso + lista_n) % lista_n;
    snprintf(p, sizeof(p), "%s", lista[lista_ora]);
  }
  lista_ora = -1;
  overlay_avviso("NOT A VALID SID FILE");
  return -1;
}


static void lista_vai(int i, const char *avviso) {
  if (lista_n < 0) {
    lista_leggi();
  }
  if (lista_n <= 0) {
    lista_ora = -1;
    overlay_avviso("PLAY LIST EMPTY");
    return;
  }
  lista_verso = lista_ora >= 0 && i == lista_ora - 1 ? -1 : 1;
  i = ((i % lista_n) + lista_n) % lista_n;
  lista_ora = i;
  menu_attesa_file(lista[i], avviso);
}

static int sid_nome_ordine(const void *a, const void *b) {
  return strcasecmp(*(char *const *)a, *(char *const *)b);
}





static unsigned caso_stato;

static int altro_a_caso(int n, int ora) {
  unsigned x;
  int dentro = ora >= 0 && ora < n;

  if (n <= 1) {
    return 0;
  }
  caso_stato ^= (unsigned)circle_get_ticks();
  if (caso_stato == 0) {
    caso_stato = 0x9e3779b9u;
  }
  caso_stato ^= caso_stato << 13;
  caso_stato ^= caso_stato >> 17;
  caso_stato ^= caso_stato << 5;
  x = caso_stato % (unsigned)(dentro ? n - 1 : n);
  if (dentro && (int)x >= ora) {
    x++;
  }
  return (int)x;
}

static void sid_cartella_vai(int passo, const char *avviso) {
  char dir[PREFERITI_LUNGO];
  char nome[PREFERITI_LUNGO];
  char nuovo[PREFERITI_LUNGO];
  char **nomi = NULL;
  int n = 0, cap = 0, qui = -1, i;
  char *s;
  DIR *dp;
  struct dirent *ep;

  if (sid_percorso_ora[0] == '\0') {
    overlay_avviso("LOAD A .SID FROM THE LIST FIRST");
    return;
  }
  snprintf(dir, sizeof(dir), "%s", sid_percorso_ora);
  s = strrchr(dir, '/');
  if (s == NULL) {
    return;
  }
  snprintf(nome, sizeof(nome), "%s", s + 1);
  s[1] = '\0';
  dp = opendir(dir);
  if (dp == NULL) {
    overlay_avviso("CANNOT READ THIS FOLDER");
    return;
  }
  while ((ep = readdir(dp)) != NULL) {
    size_t l = strlen(ep->d_name);

    if (ep->d_type == DT_DIR || l < 5 || strcasecmp(ep->d_name + l - 4, ".sid") != 0 || (ep->d_name[0] == '.' && ep->d_name[1] == '_')) {
      continue;
    }
    if (n == cap) {
      char **nn = (char **)realloc(nomi, (size_t)(cap + 64) * sizeof(char *));
      if (nn == NULL) {
        break;
      }
      nomi = nn;
      cap += 64;
    }
    nomi[n] = (char *)malloc(l + 1);
    if (nomi[n] == NULL) {
      break;
    }
    memcpy(nomi[n], ep->d_name, l + 1);
    n++;
  }
  closedir(dp);
  if (n > 1) {
    qsort(nomi, (size_t)n, sizeof(char *), sid_nome_ordine);
  }
  for (i = 0; i < n; i++) {
    if (strcasecmp(nomi[i], nome) == 0) {
      qui = i;
      break;
    }
  }
  if (qui >= 0 && n > 1) {
    if (passo == 0) {
      i = altro_a_caso(n, qui);
    } else {
      i = ((qui + passo) % n + n) % n;
    }
    snprintf(nuovo, sizeof(nuovo), "%s%s", dir, nomi[i]);
    printf("[LISTA] cartella: '%s' -> '%s' (%d di %d)\n", nome, nomi[i], i + 1, n);
    menu_attesa_file(nuovo, avviso);
  } else {
    overlay_avviso("NO OTHER .SID IN THIS FOLDER");
  }
  for (i = 0; i < n; i++) {
    free(nomi[i]);
  }
  free(nomi);
}





int sid_vicini_cartella(const char *percorso, char *prima, char *dopo, int max) {
  char dir[PREFERITI_LUNGO];
  char nome[PREFERITI_LUNGO];
  char **nomi = NULL;
  int n = 0, cap = 0, qui = -1, i, r = -1;
  char *s;
  DIR *dp;
  struct dirent *ep;

  prima[0] = '\0';
  dopo[0] = '\0';
  if (percorso == NULL || percorso[0] == '\0') {
    return -1;
  }
  snprintf(dir, sizeof(dir), "%s", percorso);
  s = strrchr(dir, '/');
  if (s == NULL) {
    return -1;
  }
  snprintf(nome, sizeof(nome), "%s", s + 1);
  s[1] = '\0';
  dp = opendir(dir);
  if (dp == NULL) {
    return -1;
  }
  while ((ep = readdir(dp)) != NULL) {
    size_t l = strlen(ep->d_name);
    if (ep->d_type == DT_DIR || l < 5 || strcasecmp(ep->d_name + l - 4, ".sid") != 0 || (ep->d_name[0] == '.' && ep->d_name[1] == '_')) {
      continue;
    }
    if (n == cap) {
      char **nn = (char **)realloc(nomi, (size_t)(cap + 64) * sizeof(char *));
      if (nn == NULL) {
        break;
      }
      nomi = nn;
      cap += 64;
    }
    nomi[n] = (char *)malloc(l + 1);
    if (nomi[n] == NULL) {
      break;
    }
    memcpy(nomi[n], ep->d_name, l + 1);
    n++;
  }
  closedir(dp);
  if (n > 1) {
    qsort(nomi, (size_t)n, sizeof(char *), sid_nome_ordine);
  }
  for (i = 0; i < n; i++) {
    if (strcasecmp(nomi[i], nome) == 0) {
      qui = i;
      break;
    }
  }
  if (qui >= 0 && n > 1) {
    snprintf(prima, (size_t)max, "%s%s", dir, nomi[(qui - 1 + n) % n]);
    snprintf(dopo, (size_t)max, "%s%s", dir, nomi[(qui + 1) % n]);
    r = 0;
  }
  for (i = 0; i < n; i++) {
    free(nomi[i]);
  }
  free(nomi);
  return r;
}

void sid_cartella_libera(char **v, int n);






char **sid_cartella_tutti(const char *percorso, int *n_out, int *qui) {
  char dir[PREFERITI_LUNGO];
  char nome[PREFERITI_LUNGO];
  char **nomi = NULL;
  int n = 0, cap = 0, i;
  size_t ld;
  char *s;
  DIR *dp;
  struct dirent *ep;

  *n_out = 0;
  *qui = -1;
  if (percorso == NULL || percorso[0] == '\0') {
    return NULL;
  }
  snprintf(dir, sizeof(dir), "%s", percorso);
  s = strrchr(dir, '/');
  if (s == NULL) {
    return NULL;
  }
  snprintf(nome, sizeof(nome), "%s", s + 1);
  s[1] = '\0';
  ld = strlen(dir);
  dp = opendir(dir);
  if (dp == NULL) {
    return NULL;
  }
  while ((ep = readdir(dp)) != NULL) {
    size_t l = strlen(ep->d_name);
    if (ep->d_type == DT_DIR || l < 5 || strcasecmp(ep->d_name + l - 4, ".sid") != 0 || ld + l >= PREFERITI_LUNGO ||
        (ep->d_name[0] == '.' && ep->d_name[1] == '_')) {
      continue;
    }
    if (n == cap) {
      char **nn = (char **)realloc(nomi, (size_t)(cap + 64) * sizeof(char *));
      if (nn == NULL) {
        break;
      }
      nomi = nn;
      cap += 64;
    }
    nomi[n] = (char *)malloc(l + 1);
    if (nomi[n] == NULL) {
      break;
    }
    memcpy(nomi[n], ep->d_name, l + 1);
    n++;
  }
  closedir(dp);
  if (n == 0) {
    free(nomi);
    return NULL;
  }
  if (n > 1) {
    qsort(nomi, (size_t)n, sizeof(char *), sid_nome_ordine);
  }
  for (i = 0; i < n; i++) {
    size_t l = strlen(nomi[i]);
    char *p = (char *)malloc(ld + l + 1);
    if (*qui < 0 && strcasecmp(nomi[i], nome) == 0) {
      *qui = i;
    }
    if (p == NULL) {
      sid_cartella_libera(nomi, n);
      *qui = -1;
      return NULL;
    }
    memcpy(p, dir, ld);
    memcpy(p + ld, nomi[i], l + 1);
    free(nomi[i]);
    nomi[i] = p;
  }
  *n_out = n;
  return nomi;
}

void sid_cartella_libera(char **v, int n) {
  int i;

  if (v == NULL) {
    return;
  }
  for (i = 0; i < n; i++) {
    free(v[i]);
  }
  free(v);
}





extern void sid_preload_chiedi(int acceso, const char *corrente, const char *prima, const char *dopo, int cartella)
    __attribute__((weak));


extern void sid_preload_tutta(int on) __attribute__((weak));
extern void sid_preload_lista(const char *base, int passo, int n, int ora) __attribute__((weak));

static void sid_precarica_vicini(void) {
  int acceso = sid_preload_item != NULL ? sid_preload_item->value : 1;

  if (sid_preload_chiedi == NULL) {
    return;
  }
  if (sid_preload_tutta != NULL) {
    sid_preload_tutta(sid_preload_tutta_item != NULL ? sid_preload_tutta_item->value : 1);
  }
  if (radio_sid_attiva() || sid_percorso_ora[0] == '\0') {
    acceso = 0;
  }
  if (acceso && lista_ora >= 0 && lista_n > 0) {
    sid_preload_chiedi(1, sid_percorso_ora, lista[(lista_ora - 1 + lista_n) % lista_n], lista[(lista_ora + 1) % lista_n], 0);
    if (sid_preload_lista != NULL) {
      sid_preload_lista(&lista[0][0], (int)sizeof(lista[0]), lista_n, lista_ora);
    }
  } else {
    sid_preload_chiedi(acceso, sid_percorso_ora, NULL, NULL, acceso);
  }
}

static void fop_proprieta_apri(const char *percorso);


static void mostra_lista(void);

static int lista_key_listener(struct menu_item *parent,
                              struct menu_item *current, long key) {
  char quale[PREFERITI_LUNGO];
  int i;

  (void) parent;
  if (current == NULL || current->id != MENU_SID_PLAYLIST_PICK) {
    return 0;
  }
  if (key == KEYCODE_p && ui_keyboard_ctrl_active()) {
    if (current->value >= 0 && current->value < lista_n) {
      fop_proprieta_apri(lista[current->value]);
    }
    return 1;
  }

  if (lista_tasto_sposta(current, key)) {
    return 1;
  }
  if (key == KEYCODE_F4 || key == KEYCODE_F8 || key == KEYCODE_Delete) {

  } else if (ui_keyboard_shift_active() && (key == KEYCODE_F3 || key == KEYCODE_F7)) {
    ui_tasto_f_mangiato = 1;
  } else {
    return 0;
  }
  i = current->value;
  if (i < 0 || i >= lista_n) {
    return 1;
  }
  snprintf(quale, sizeof(quale), "%s", lista[i]);
  i = lista_cambia(quale);
  ui_pop_menu();
  mostra_lista();
  overlay_avviso(i == -3 ? "PLAYLIST.TXT TOO LONG: NOT SAVED"
                         : i == -2 ? "CANNOT WRITE PLAY LIST" : "REMOVED FROM PLAY LIST");
  return 1;
}

static void mostra_lista(void) {
  struct menu_item *root = ui_push_menu(-1, -1);
  int i;

  if (lista_n < 0) {
    lista_leggi();
  }
  root->key_listener_func = lista_key_listener;

  lista_radice = root;
  root->on_popped_off = lista_chiusa;
  if (lista_rimostra) {
    lista_rimostra = 0;
  } else {
    lista_sposta = -1;
  }
  if (lista_n == 0) {
    struct menu_item *v = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "The play list is empty.");
    if (v != NULL) {
      v->disabled = 1;
    }
    v = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "F4 in the .SID list adds one.");
    if (v != NULL) {
      v->disabled = 1;
    }
    return;
  }
  if (lista_n > 1) {
    righe_sort_in_cima(root, MENU_SID_PLAYLIST_PICK);
  }
  for (i = 0; i < lista_n; i++) {
    const char *nome = strrchr(lista[i], '/');
    struct menu_item *b = ui_menu_add_button(MENU_SID_PLAYLIST_PICK, root,
                                             nome != NULL ? nome + 1 : lista[i]);
    if (b != NULL) {
      b->value = i;
      snprintf(b->str_value, MAX_STR_VAL_LEN, "%s", lista[i]);
      if (i == lista_ora) {
        strcpy(b->displayed_value, ">");
      }
      if (i == lista_sposta) {
        strcpy(b->displayed_value, "MOVE");
      }
    }
  }
}


static void lista_dal_menu(int i) {

  if (lista_invio(i)) {
    return;
  }
  if (lista_n < 0) {
    lista_leggi();
  }
  if (i < 0 || i >= lista_n) {
    return;
  }
  lista_ora = i;
  ui_info("Loading SID (up to 15 s)...");
  if (sid_carica_ora(lista[i]) < 0) {
    ui_pop_menu();
    ui_error("Not a valid SID file");
  } else {
    ui_pop_all_and_toggle();
  }
}



static void macchine_del_menu(void) {
  int m;

  if (emux_mega65) {
    m = MAC_C65;
  } else {
    switch (emux_machine_class) {
    case BMC64_MACHINE_CLASS_C128:
      m = MAC_C128;
      break;
    case BMC64_MACHINE_CLASS_VIC20:
      m = MAC_VIC20;
      break;
    case BMC64_MACHINE_CLASS_PLUS4:
    case BMC64_MACHINE_CLASS_PLUS4EMU:
      m = MAC_PLUS4;
      break;
    case BMC64_MACHINE_CLASS_PET:
      m = MAC_PET;
      break;
    case BMC64_MACHINE_CLASS_C64DTV:
      m = MAC_DTV;
      break;
    default:
      m = MAC_C64;
      break;
    }
  }
  mac_imposta(m, !lettore_sid_impostazioni());
  csdb_con_sid(emux_machine_class == BMC64_MACHINE_CLASS_C64);
}



static int radice_delle_macchine(DirType dir_type) {
  static const char *const volumi[] = {"ZIM:", "ARC:", "C64COM:", "SCENE:", "POUET:", "CSDB:", "E8B:", "P4W:"};
  size_t k;

  if (!mac_attive()) {
    return 0;
  }
  for (k = 0; k < sizeof(volumi) / sizeof(volumi[0]); k++) {
    if (strcmp(current_volume_name, volumi[k]) == 0) {
      const char *p = fullpath(dir_type, "");
      size_t n = strlen(volumi[k]);
      return strncmp(p, volumi[k], n) == 0 && strcmp(p + n, "/") == 0;
    }
  }
  return 0;
}


static int fop_rilista = 0;
static void fop_segni_lista(const char *cartella);
static void fop_segno_riga(struct menu_item *riga);
static void fop_segno_rinomina(const char *vecchio, const char *nuovo);

static void list_files(struct menu_item *parent,
                       DirType dir_type, FileFilter filter,
                       int menu_id) {
  DIR *dp;
  struct dirent *ep;
  int i;
  int include;
  char volume_perso[48];
  const char *avviso_perso = "CANNOT READ THIS DRIVE";









  volume_perso[0] = '\0';
  macchine_del_menu();
  dp = apri_la_cartella(dir_type);
  if (dp == NULL && strcmp(current_volume_name, default_volume_name) != 0) {
    int usb = numero_usb(current_volume_name);
    int flp = numero_floppy(current_volume_name);

    if (usb >= 0 && circle_mount_usb(usb)) {
      usb_segna_montata(usb, 1);
      dp = apri_la_cartella(dir_type);
    }


    if (dp == NULL && flp >= 0 && circle_floppy_stato(flp) == -1) {

      snprintf(volume_perso, sizeof(volume_perso),
               "*** %s NO DISK ***", current_volume_name);
      avviso_perso = "NO DISK IN THE DRIVE";
      printf("[VOL] %s senza dischetto: si torna su %s\n", current_volume_name,
             default_volume_name);
      strcpy(current_volume_name, default_volume_name);
      dp = apri_la_cartella(dir_type);
    } else if (dp == NULL) {
      snprintf(volume_perso, sizeof(volume_perso),
               "*** %s NON SI LEGGE ***", current_volume_name);
      printf("[VOL] %s non si legge: si torna su %s\n", current_volume_name,
             default_volume_name);
      if (usb >= 0) {
        usb_segna_montata(usb, 0);
      }
      nas_torna_alla_scheda();
      strcpy(current_volume_name, default_volume_name);
      dp = apri_la_cartella(dir_type);
    }
  }

  // Current directory item, also action to change disk drive
  struct menu_item* cur_dir = ui_menu_add_button(
     menu_id, parent, fullpath(dir_type,""));
  cur_dir->sub_id = MENU_SUB_SELECT_VOLUME;
  volume_riga_lunga(cur_dir);
  modland_riga_lunga(cur_dir);
  archivi_riga_lunga(cur_dir);
  cur_dir->symbol = 31;  // left arrow
  ui_menu_add_divider(parent);
  fop_segni_lista(fullpath(dir_type, ""));
  if (volume_perso[0] != '\0') {
    struct menu_item *avviso =
        ui_menu_add_button(MENU_ID_DO_NOTHING, parent, volume_perso);
    if (avviso != NULL) {
      avviso->disabled = 1;
    }
    overlay_avviso(avviso_perso);
  }
  if (dp == NULL) {


    struct menu_item *avviso =
        ui_menu_add_button(MENU_ID_DO_NOTHING, parent, "*** NON SI LEGGE ***");
    if (avviso != NULL) {
      avviso->disabled = 1;
    }
    printf("[VOL] %s non si legge nemmeno lui\n", current_volume_name);
    return;
  }


  if (ricerca_riga) {
    struct menu_item *riga = ui_menu_add_text_field_limit(
        menu_id, parent, "Search:", ricerca_bozza, RICERCA_MAX);
    if (riga != NULL) {
      riga->sub_id = MENU_SUB_SEARCH;
      ricerca_item_riga = riga;
      if (ricerca_pos >= 0 && ricerca_pos <= riga->value) {
        riga->value = ricerca_pos;
      }
    }
    ricerca_pos = -1;
  }

  if (menu_id == MENU_FM_FILE) {
    fm_righe(parent);
  }

  // When we are picking dirs, include a button to select the current dir.
  if (filter == FILTER_DIRS) {
    struct menu_item *new_button =
         ui_menu_add_button(menu_id, parent, "(Use this dir)");
    new_button->sub_id = MENU_SUB_PICK_DIR;
    ui_menu_add_divider(parent);
  }

  // Put together a string that represents the root of this volume
  char current_root[16];
  current_root[0] = '\0';
  accoda(current_root, sizeof(current_root), current_volume_name);
  accoda(current_root, sizeof(current_root), "/");

  if (strcmp(fullpath(dir_type,""), current_root) != 0) {
    ui_menu_add_button(menu_id, parent, "..")->sub_id = MENU_SUB_UP_DIR;
  }

  // Make two buckets
  struct menu_item dirs_root;
  memset(&dirs_root, 0, sizeof(struct menu_item));
  dirs_root.type = FOLDER;
  dirs_root.is_expanded = 1;
  dirs_root.name[0] = '\0';

  struct menu_item files_root;
  memset(&files_root, 0, sizeof(struct menu_item));
  files_root.type = FOLDER;
  files_root.is_expanded = 1;
  files_root.name[0] = '\0';





  int quante_voci = 0;
  int trovati = 0;
  ricerca_scegli_il_modo(dp, filter);


  const char *zip_qui = fullpath(dir_type, "");
  int zip_cartelle = filter != FILTER_DIRS && zipsd_volume_locale(zip_qui) && zipsd_di(zip_qui) == 0;
  unsigned long memoria_prima = circle_memoria_libera();
  ui_memoria_finita = 0;

  if (dp != NULL) {
    while (ep = readdir(dp)) {
      if (ui_memoria_finita) {
        break;
      }




      if (ep->d_name[0] == '.' && ep->d_name[1] == '_') {
        continue;
      }
      quante_voci++;
      if (ep->d_type == DT_DIR || (zip_cartelle && zipsd_e_contenitore(ep->d_name))) {
        if (ricerca_passa(ep->d_name)) {
          struct menu_item *cartella = ui_menu_add_button_with_value(
              menu_id, &dirs_root, ep->d_name, 0, ep->d_name, ep->d_type == DT_DIR ? "(dir)" : zip_etichetta(ep->d_name));
          if (cartella != NULL) {
            cartella->sub_id = MENU_SUB_ENTER_DIR;
            fop_segno_riga(cartella);
            trovati++;
          }
        }
      } else {
        include = nome_passa_il_filtro(ep->d_name, filter);
        if (include && !ricerca_passa(ep->d_name)) {
          include = 0;
        }
        if (include) {
          // Button name will be filename but it will be truncated
          // due to menu width.  Actual filename will be stored in
          // str_value which is never displayed except for text fields.
          struct menu_item *new_button =
              ui_menu_add_button(menu_id, &files_root, ep->d_name);

          if (new_button != NULL) {
            new_button->sub_id = MENU_SUB_PICK_FILE;
            strncpy(new_button->str_value, ep->d_name, MAX_STR_VAL_LEN - 1);
            fop_segno_riga(new_button);
            trovati++;
            if (dir_type == DIR_SIDS) {

              if (lista_n != 0 && lista_indice(fullpath(dir_type, ep->d_name)) >= 0) {
                strcpy(new_button->displayed_value, "*");
              }
            } else if (preferiti_n != 0 &&
                preferito_indice(fullpath(dir_type, ep->d_name)) >= 0) {
              strcpy(new_button->displayed_value, "*");
            }
          }
        }
      }
    }

    (void)closedir(dp);
  }



  {
    unsigned long memoria_dopo = circle_memoria_libera();
    printf("[DIR] %s: %d voci, %lu KB usati, %lu KB liberi%s\n",
           fullpath(dir_type, ""), quante_voci,
           (memoria_prima - memoria_dopo) / 1024, memoria_dopo / 1024,
           ui_memoria_finita ? "  >>> MEMORIA FINITA <<<" : "");
  }
  if (ui_memoria_finita) {


    struct menu_item *avviso =
        ui_menu_add_button(MENU_ID_DO_NOTHING, parent,
                           "*** TOO MANY FILES: LIST CUT ***");
    if (avviso != NULL) {
      avviso->disabled = 1;
    }
    overlay_avviso("TOO MANY FILES IN FOLDER");
  }



  if (ricerca_testo[0] != '\0' && trovati == 0) {
    struct menu_item *niente =
        ui_menu_add_button(MENU_ID_DO_NOTHING, parent, "NO FILES FOUND");
    if (niente != NULL) {
      niente->disabled = 1;
    }
  }

  struct menu_item *dfc = dirs_root.first_child;
  if (!radice_delle_macchine(dir_type)) {
    merge_sort(&dfc);
  }
  dirs_root.first_child = dfc;

  struct menu_item *ffc = files_root.first_child;
  merge_sort(&ffc);
  files_root.first_child = ffc;


  ricerca_item_primo = dirs_root.first_child != NULL ? dirs_root.first_child
                                                     : files_root.first_child;

  // Transfer ownership of dirs children first, then files. Childless
  // parents are on the stack.
  ui_add_all(&dirs_root, parent);
  ui_add_all(&files_root, parent);

  assert(dirs_root.first_child == NULL);
  assert(files_root.first_child == NULL);
}

static int files_left_right_listener(struct menu_item* parent,
                                     struct menu_item* current, int right);
static int files_key_listener(struct menu_item* parent,
                              struct menu_item* current, long key);

static void files_cursor_listener(struct menu_item* parent,
                                  int new_pos) {


  if (ricerca_riga) {
    return;
  }
  // dir type is in value field
  current_dir_pos[parent->value] = new_pos;
}











static int hdmi_principale_adesso(void) {
  return circle_fb_display_chiesto() == 1 ? 1 : 0;
}



static int usb_spegni_indice(int ms) {
  int migliore = 1;
  if (ms <= 0) {
    return 0;
  }
  for (int i = 2; i < USB_SPEGNI_SCELTE; i++) {
    if (abs(usb_spegni_scelte_ms[i] - ms) <
        abs(usb_spegni_scelte_ms[migliore] - ms)) {
      migliore = i;
    }
  }
  return migliore;
}






static void audio_out_scelte(struct menu_item *voce, int jack) {
  int n = 0;
  strcpy(voce->choices[n], "Auto");
  voce->choice_ints[n++] = 0;
  if (jack) {
    strcpy(voce->choices[n], "Jack");
    voce->choice_ints[n++] = 1;
  }
  strcpy(voce->choices[n], "HDMI");
  voce->choice_ints[n++] = 2;
  strcpy(voce->choices[n], "USB DAC");
  voce->choice_ints[n++] = 3;
  voce->num_choices = n;
}


static int audio_out_indice(int valore) {
  int i;
  for (i = 0; audio_out_item != NULL && i < audio_out_item->num_choices; i++) {
    if (audio_out_item->choice_ints[i] == valore) {
      return i;
    }
  }
  return 0;
}


static int audio_out_valore(int indice) {
  if (audio_out_item == NULL || indice < 0 || indice >= audio_out_item->num_choices) {
    return 0;
  }
  return audio_out_item->choice_ints[indice];
}


#define RISOLUZIONE_DA_LEGGERE (-2)
static int risoluzione_dal_file = RISOLUZIONE_DA_LEGGERE;






static void rimetti_voci_riavvio(int pos) {
  if (audio_out_item != NULL && pos != audio_out_item->render_index) {
    audio_out_item->value = audio_out_indice(circle_uscita_audio());
  }
  if (hdmi_principale_item != NULL &&
      pos != hdmi_principale_item->render_index) {
    hdmi_principale_item->value = hdmi_principale_adesso();
  }







  if (risoluzione_item != NULL &&
      pos != risoluzione_item->render_index) {





    if (pos < 0 || risoluzione_dal_file == RISOLUZIONE_DA_LEGGERE) {
      risoluzione_dal_file = risoluzione_hdmi_leggi();



    }
    if (risoluzione_dal_file >= 0) {
      risoluzione_item->value = risoluzione_dal_file;
    }
  }

  if (usb_spegni_item != NULL && pos != usb_spegni_item->render_index) {
    usb_spegni_item->value = usb_spegni_indice(circle_usb_spegni_ms());
  }

  if (comp50_item != NULL && pos != comp50_item->render_index) {
    comp50_item->value = circle_composito_50125() > 0 ? 1 : 0;
  }


  if (due_hdmi_attesa && active_display_item != NULL &&
      pos != active_display_item->render_index) {
    due_hdmi_attesa = 0;
    active_display_item->value = MENU_ACTIVE_DISPLAY_VICII;
    refresh_crt_shader_runtime();
  }
}


















static void chiedi_riavvio_voce(struct menu_item *item) {
  char titolo[MAX_MENU_STR];

  snprintf(titolo, sizeof(titolo), "Reboot for %s?",
           item->choices[item->value]);
  ui_confirm_wrapped(titolo,
                     item->id != MENU_AUDIO_OUT ? HDMI_PRINCIPALE_MSG
                     : circle_ha_il_jack()      ? AUDIO_OUT_MSG
                                                : AUDIO_OUT_SENZA_JACK_MSG,
                     item->value, item->id);
}






static void usb_spegni_chiedi(struct menu_item *item) {
  char titolo[MAX_MENU_STR];

  if (item->value == 0) {
    snprintf(titolo, sizeof(titolo), "Reboot, USB always on?");
  } else {
    snprintf(titolo, sizeof(titolo), "Reboot, USB off %s?",
             item->choices[item->value]);
  }
  ui_confirm_wrapped(titolo, item->value == 0 ? USB_SPEGNI_OFF_MSG
                                              : USB_SPEGNI_MSG,
                     item->value, MENU_USB_SPEGNI);
}

static void usb_spegni_applica(int indice) {
  char numero[8];
  int ms;

  if (indice < 0 || indice >= USB_SPEGNI_SCELTE) {
    indice = 0;
  }
  ms = usb_spegni_scelte_ms[indice];
  snprintf(numero, sizeof(numero), "%d", ms);
  if (cmdline_opzione("usb_spegni_riavvio", ms ? numero : NULL) != 0) {
    rimetti_voci_riavvio(-1);
    ui_error("Cannot write the card");
    return;
  }
  circle_usb_spegni_imposta(ms);
  printf("[USB] USB Off at Restart: %d ms, riavvio\n", ms);
  riavvia();
}




static void comp50_chiedi(struct menu_item *item) {
  char titolo[MAX_MENU_STR];

  snprintf(titolo, sizeof(titolo), "Reboot, 50.125 Hz %s?",
           item->value ? "On" : "Off");
  ui_confirm_wrapped(titolo, item->value ? COMP50_MSG : COMP50_OFF_MSG,
                     item->value, MENU_COMPOSITO_50125);
}

static void comp50_applica(int acceso) {
  if (cmdline_opzione("composito_50125", acceso ? "1" : NULL) != 0) {
    rimetti_voci_riavvio(-1);
    ui_error("Cannot write the card");
    return;
  }
  printf("[VID] Composite 50.125 Hz: %s, riavvio\n", acceso ? "On" : "Off");
  riavvia();
}




static void pi5kms_chiedi(void) {
  ui_confirm_wrapped("Reboot, Pi 5 scaler On?", PI5KMS_MSG, 1, MENU_PI5KMS_ACCENDI);
}

static void pi5kms_applica(int acceso) {
  if (!acceso) {
    return;
  }
  if (cmdline_opzione("pi5kms", "1") != 0) {
    ui_error("Cannot write the card");
    return;
  }
  printf("[KMS287] pi5kms=1 in cmdline.txt, riavvio\n");
  riavvia();
}

#if RASPPI == 5
static struct menu_item *s_pi5kms_voce = NULL;
#endif

























static void risoluzione_chiedi(struct menu_item *item) {
  char titolo[MAX_MENU_STR];
  const int adesso = risoluzione_hdmi_leggi();
  int id;
  if (item->value == adesso) {
    return;
  }
  id = switch_voce_risoluzione(item->value);
  if (id < 0) {
    item->value = adesso;
    ui_error("No such profile for this machine");
    return;
  }
  snprintf(titolo, sizeof(titolo), "Reboot for %s?",
           item->choices[item->value]);
  ui_confirm_wrapped(titolo, SWITCH_MSG, id, MENU_SWITCH_MACHINE);
}

static void main_menu_cursor_listener(struct menu_item* parent, int new_pos) {
  (void) parent;

  rimetti_voci_riavvio(new_pos);


  int network_device_is_selected =
      network_device_item != NULL &&
      new_pos == network_device_item->render_index;

  if (network_device_was_selected && !network_device_is_selected &&
      network_device_item->value != saved_network_device &&
      !network_reboot_prompted) {
    network_reboot_prompted = 1;
    ui_confirm_wrapped_labels("Network settings changed",
        "Network settings have changed. You need to reboot for them to take effect. Reboot now?",
      0, MENU_NETWORK_ENABLED, "Yes", "No");
  }

  network_device_was_selected = network_device_is_selected;
}



static FileFilter lista_filtro;

static struct menu_item *show_files(DirType dir_type, FileFilter filter,
                                   int menu_id, int reset_cur_pos) {



  const int da_se = ricerca_da_se;
  ricerca_da_se = 0;
  ricerca_da_rifare = 0;
  if (!da_se) {
    ricerca_spegni();
  }
  ricerca_item_riga = NULL;
  ricerca_item_primo = NULL;

  // Show files
  lista_filtro = filter;
  struct menu_item *file_root = ui_push_menu(-1, -1);
  ricerca_root = file_root;

  // Keep the type of files this list is for in value field.
  file_root->value = dir_type;

  file_root->cursor_listener_func = files_cursor_listener;
  file_root->left_right_listener_func = files_left_right_listener;

  file_root->key_listener_func = files_key_listener;

  if (lista_col_nome_nuovo(menu_id)) {
    struct menu_item *file_name_item = ui_menu_add_text_field(
       menu_id, file_root, "Enter name:", "");
    file_name_item->sub_id = MENU_SUB_PICK_FILE;
  }
  list_files(file_root, dir_type, filter, menu_id);

  if (da_se) {


    struct menu_item *dove = ricerca_item_riga;
    if (ricerca_sul_primo && ricerca_item_primo != NULL) {
      dove = ricerca_item_primo;
    }
    if (dove != NULL) {
      int i = ricerca_indice(file_root, dove);
      if (i > 0) {
        ui_set_cur_pos(i);
      }
    } else {
      ui_set_cur_pos(current_dir_pos[dir_type]);
    }
  } else if (reset_cur_pos) {
     current_dir_pos[dir_type] = 0;
  } else {
     int scelto = ricerca_ritrova_scelto(file_root, dir_type);
     if (scelto >= 0) {
       current_dir_pos[dir_type] = scelto;
     }
     // Position cursor to last known location for this dir type.
     ui_set_cur_pos(current_dir_pos[dir_type]);
  }
  return file_root;
}






static void tasto_apre_i_file(DirType dir_type, FileFilter filter,
                              int menu_id) {
  struct menu_item *root;



  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    return;
  }
  root = show_files(dir_type, filter, menu_id, 0);
  if (root != NULL) {
    root->on_popped_off = glob_osd_popped;
  }
  ui_enable_osd();
}






















static int m65_unita_dal_freezer(int unita) {
  if (!emux_mega65 || (unita != 8 && unita != 9)) {
    return 0;
  }
  overlay_avviso("8/9: FREEZE MENU (HOLD RESTORE)");
  return 1;
}

static int plus4emu_due_modelli(int unita, int tasto) {
  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
    return 0;
  }
  if (m65_unita_dal_freezer(unita)) {
    return 1;
  }
  if ((unita == 8 || unita == 9) && tasto >= 1 && tasto <= 3) {






    char avviso[32];
    int modello = (tasto == 1) ? 0 : (tasto == 2 ? 1541 : 1551);
    emux_set_int_1(Setting_DriveNType, modello, unita);
    emux_refresh_drive_items(unita);
    if (tasto == 1) {
      snprintf(avviso, sizeof(avviso), "DRIVE %d: NONE", unita);
      overlay_avviso(avviso);
    } else {







      snprintf(avviso, sizeof(avviso), "%s: ATTACH A .D64 %s",
               tasto == 2 ? "1541" : "1551", unita == 9 ? "ON 9" : "DISK");
      overlay_avviso(avviso);
      unit = unita;
      tasto_apre_i_file(DIR_DISKS, FILTER_D64, MENU_DISK_FILE);
    }
  } else if ((unita == 8 || unita == 9) && tasto == 4) {









    overlay_avviso(unita == 9 ? "1581: ATTACH A .D81 ON 9"
                              : "1581: ATTACH A .D81 DISK");
    unit = unita;




    tasto_apre_i_file(DIR_DISKS, FILTER_D81, MENU_DISK_FILE);
  } else {








    overlay_avviso("1=NONE 2=1541 3=1551 4=D81/1581");
  }
  return 1;
}




static const char *nome_del_modello(int modello) {
  switch (modello) {
    case 0:                return "NONE";
    case 1541:             return "1541";
    case DRIVE_MOD_1541II: return "1541-II";
    case DRIVE_MOD_1551:   return "1551";
    case 1570:             return "1570";
    case DRIVE_MOD_1571:   return "1571";
    case DRIVE_MOD_1571CR: return "1571CR";
    case DRIVE_MOD_1581:   return "1581";
    default:               return "?";
  }
}






static void avviso_del_modello(int unita, const char *nome) {
  char riga[32];
  snprintf(riga, sizeof(riga), "DRIVE %d: %s", unita, nome);
  overlay_avviso(riga);
}

static void tasto_mette_il_modello(int unita, int tasto, int modello) {
  if (plus4emu_due_modelli(unita, tasto)) {
    return;
  }


  if (emux_machine_class == BMC64_MACHINE_CLASS_PET && modello != 0) {
    overlay_avviso("NOT A DRIVE OF THE PET");
    return;
  }







  if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4 && tasto == 4) {
    modello = DRIVE_MOD_1551;
  }




  passo_prima("lasciare il drive vero");
  emux_leave_real_drive(unita);
  passo_fatto("lasciare il drive vero");
  emux_use_emulated_drive(unita);
  if (emux_tde_scelta != NULL) {
    emux_tde_scelta(unita);
  }
  passo_prima("mettere il modello (legge la ROM dalla scheda)");
  emux_set_int_1(Setting_DriveNType, modello, unita);
  passo_fatto("mettere il modello (legge la ROM dalla scheda)");
  emux_refresh_drive_items(unita);
  avviso_del_modello(unita, nome_del_modello(modello));
}




static void tasto_apre_la_cartuccia(void) {
  switch (emux_machine_class) {
    case BMC64_MACHINE_CLASS_C64:
    case BMC64_MACHINE_CLASS_SCPU64:
    case BMC64_MACHINE_CLASS_C128:
      tasto_apre_i_file(DIR_CARTS, FILTER_CART, MENU_C64_CART_FILE);
      break;
    case BMC64_MACHINE_CLASS_VIC20:
      tasto_apre_i_file(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_DETECT_FILE);
      break;
    case BMC64_MACHINE_CLASS_PLUS4:
      tasto_apre_i_file(DIR_CARTS, FILTER_CART, MENU_PLUS4_CART_FILE);
      break;
    case BMC64_MACHINE_CLASS_PLUS4EMU:
      if (emux_mega65) {


        tasto_apre_i_file(DIR_CARTS, FILTER_CART, MENU_PLUS4_CART_FILE);
        break;
      }







      tasto_apre_i_file(DIR_CARTS, FILTER_NONE, MENU_PLUS4_CART_C1_LO_FILE);
      break;
    default:



      overlay_avviso("NO CARTRIDGE SLOT");
      break;
  }
}




static void automatici_finiti(int cartuccia, const char *perche);

static void tasto_stacca_la_cartuccia(void) {

  if (emux_machine_class == BMC64_MACHINE_CLASS_PET ||
      emux_machine_class == BMC64_MACHINE_CLASS_C64DTV) {
    overlay_avviso("NO CARTRIDGE SLOT");
    return;
  }
  automatici_finiti(1, "cartuccia staccata");


  emux_sid_lascia_la_porta();
  emux_detach_cart(0);
}















void menu_supercpu_stacca_la_cartuccia(int c_e, int tipo) {








  emux_sid_lascia_la_porta();
  automatici_finiti(1, "SuperCPU 64 accesa");
  if (!c_e) {
    printf("[SCPU381] SuperCPU 64 accesa: nessuna cartuccia da staccare\n");
    return;
  }
  emux_detach_cart(0);
  printf("[SCPU381] SuperCPU 64 accesa: la cartuccia (tipo %d) si stacca, come Detach cartridge\n", tipo);
}


static void show_about() {




  struct menu_item *about_root = ui_push_menu(-1, -1);
  char title[32];
  char desc[32];

  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C64:
    snprintf (title, 31, "%s",
              NOME_PROGETTO VARIANT_STRING " Ver. " VERSIONE_BMC64_NG);

    strncpy (desc, lettore_sid_impostazioni() ? "A Bare Metal SID Player" : "A Bare Metal C64 Emulator", 31);
    if (emux_max_machine()) {
      strncpy(desc, "A Bare Metal MAX Machine", 31);
    }
    break;
  case BMC64_MACHINE_CLASS_SCPU64:
    snprintf (title, 31, "%s",
              NOME_PROGETTO VARIANT_STRING " Ver. " VERSIONE_BMC64_NG);
    strncpy (desc, "A Bare Metal SCPU64 Emulator", 31);
    break;
  case BMC64_MACHINE_CLASS_C64DTV:
    snprintf (title, 31, "%s",
              NOME_PROGETTO VARIANT_STRING " Ver. " VERSIONE_BMC64_NG);
    strncpy (desc, "A Bare Metal C64DTV Emulator", 31);
    break;
  case BMC64_MACHINE_CLASS_C128:
    snprintf (title, 31, "%s",
              NOME_PROGETTO VARIANT_STRING " Ver. " VERSIONE_BMC64_NG);
    strncpy (desc, "A Bare Metal C128 Emulator", 31);
    break;
  case BMC64_MACHINE_CLASS_VIC20:
    snprintf (title, 31, "%s",
              NOME_PROGETTO VARIANT_STRING " Ver. " VERSIONE_BMC64_NG);
    strncpy (desc, "A Bare Metal VIC20 Emulator", 31);
    break;
  case BMC64_MACHINE_CLASS_PLUS4:
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    snprintf (title, 31, "%s",
              NOME_PROGETTO VARIANT_STRING " Ver. " VERSIONE_BMC64_NG);
    strncpy (desc, "A Bare Metal PLUS/4 Emulator", 31);
    break;
  case BMC64_MACHINE_CLASS_PET:
    snprintf (title, 31, "%s",
              NOME_PROGETTO VARIANT_STRING " Ver. " VERSIONE_BMC64_NG);
    strncpy (desc, "A Bare Metal PET Emulator", 31);
    break;
  default:
    strncpy (title, "ERROR", 31);
    strncpy (desc, "Unknown Emulator", 31);
    break;
  }
  if (emux_mega65) {
    strncpy (desc, "A Bare Metal MEGA65 Emulator", 31);
  }

  ui_menu_add_button(MENU_TEXT, about_root, title);
  ui_menu_add_button(MENU_TEXT, about_root, desc);




  ui_menu_add_button(MENU_TEXT, about_root, "For Raspberry Pi");
  ui_menu_add_button(MENU_TEXT, about_root, "4 / 5 / 400 / 500 & 500+");






  char engine[32];
  snprintf(engine, 31, "Engine: %s", emux_get_engine_version());
  ui_menu_add_button(MENU_TEXT, about_root, engine);

  ui_menu_add_divider(about_root);




  ui_menu_add_button(MENU_TEXT, about_root, "By Cla-Bob Systems");
  ui_menu_add_button(MENU_TEXT, about_root, "  Bob  Roberto");
  ui_menu_add_button(MENU_TEXT, about_root, "       the hardware, the tests");
  ui_menu_add_button(MENU_TEXT, about_root, "       and the decisions");
  ui_menu_add_button(MENU_TEXT, about_root, "  Cla  Claude Code");
  ui_menu_add_button(MENU_TEXT, about_root, "       the code, written from");
  ui_menu_add_button(MENU_TEXT, about_root, "       what Bob measures");

  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "Forked from BMC64 by R. Rossi:");



  ui_menu_add_button(MENU_FONT_TEST, about_root,
                     "https://github.com/randyrossi/bmc64");



  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "With code from BMX by kdre76:");
  ui_menu_add_button(MENU_TEXT, about_root, "  KMS video, V3D, CRT shaders,");
  ui_menu_add_button(MENU_TEXT, about_root, "  audio, SuperCPU, WiFi fixes,");
  ui_menu_add_button(MENU_TEXT, about_root, "  keymap editor, mouse, menu");
  ui_menu_add_button(MENU_TEXT, about_root, "  features, Quick Access,");
  ui_menu_add_button(MENU_TEXT, about_root, "  screenshots, WiC64, gamepad");
  ui_menu_add_button(MENU_TEXT, about_root, "  mapping, overclocking");
  ui_menu_add_button(MENU_TEXT, about_root, "https://baremetalx.de");


  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "E8B: Edicola 8-Bit by Sovox:");
  ui_menu_add_button(MENU_TEXT, about_root, "https://www.edicola8bit.com");

  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "CSDB: The C64 Scene Database:");
  ui_menu_add_button(MENU_TEXT, about_root, "https://csdb.dk");

  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "P4W: Plus/4 World:");
  ui_menu_add_button(MENU_TEXT, about_root, "https://plus4world.com");

  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "MOD: Modland:");
  ui_menu_add_button(MENU_TEXT, about_root, "http://modland.com");

  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "ZIM: Zimmers:");
  ui_menu_add_button(MENU_TEXT, about_root, "www.zimmers.net/anonftp/pub/cbm/");
  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "ARC: Archive.org:");
  ui_menu_add_button(MENU_TEXT, about_root, "C64 Rom Collection By Ghostware");
  ui_menu_add_button(MENU_TEXT, about_root, "http://archive.org");
  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "C64COM: C64.COM:");
  ui_menu_add_button(MENU_TEXT, about_root, "http://www.c64.com");

  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "Pouet: the demoscene portal");
  ui_menu_add_button(MENU_TEXT, about_root, "https://www.pouet.net");
  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "scene.org: files.scene.org");
  ui_menu_add_button(MENU_TEXT, about_root, "https://scene.org");

  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "HVSC: High Voltage SID Collection");
  ui_menu_add_button(MENU_TEXT, about_root, "https://www.hvsc.c64.org");


  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "C64U firmware machine based on");
  ui_menu_add_button(MENU_TEXT, about_root, "UE2-C64U-Emulator by Jondalar");
  ui_menu_add_button(MENU_TEXT, about_root, "(GPL-3.0-or-later)");

  ui_menu_add_divider(about_root);
  ui_menu_add_button(MENU_TEXT, about_root, "Thanks to Francesco for lending");
  ui_menu_add_button(MENU_TEXT, about_root, "the C64 Ultimate for our tests");
}







static void font_test_append(char *dst, int *len, unsigned int cp) {
  if (cp < 0x80) {
    dst[(*len)++] = (char)cp;
  } else {
    dst[(*len)++] = (char)(0xC0 | (cp >> 6));
    dst[(*len)++] = (char)(0x80 | (cp & 0x3F));
  }
}




static void font_test_row(struct menu_item *root, unsigned int base) {
  char line[MAX_MENU_STR];
  int len = snprintf(line, sizeof(line), "%02X ", base);
  unsigned int c;
  for (c = base; c < base + 16; c++) {
    font_test_append(line, &len, c);
  }
  line[len] = '\0';
  ui_menu_add_button(MENU_TEXT, root, line);
}






static void show_font_test() {
  struct menu_item *root = ui_push_menu(-1, -1);
  unsigned int base;

  ui_menu_add_button(MENU_TEXT, root, "MENU FONT TEST");
  ui_menu_add_button(MENU_TEXT, root, "Bescii Mono  U+0000 - U+00FF");

  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_TEXT, root, "ASCII 0x20 - 0x7F");
  for (base = 0x20; base < 0x80; base += 16) {
    font_test_row(root, base);
  }

  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_TEXT, root, "C1 controls 0x80 - 0x9F (box)");
  for (base = 0x80; base < 0xA0; base += 16) {
    font_test_row(root, base);
  }

  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_TEXT, root, "Latin-1 0xA0 - 0xFF");
  for (base = 0xA0; base < 0x100; base += 16) {
    font_test_row(root, base);
  }

  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_TEXT, root,
                     "Sample: " "caf\xC3\xA9" " " "\xC2\xA3" "5 "
                     "\xC2\xB1" " " "\xC2\xBD");
  ui_menu_add_button(MENU_TEXT, root,
                     "> U+00FF: " "\xCE\x94" " " "\xE2\x82\xAC" " box");
  ui_menu_add_button(MENU_TEXT, root, "bad utf-8: \xFF\xFE box");






  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_TEXT, root, "Type here:");
  ui_menu_add_text_field_limit(MENU_TEXT, root, ">", "", 32);
}

static void show_license() {
  int i;
  struct menu_item *license_root = ui_push_menu(-1, -1);

  license_root->scroll_text_first_row = 0;
  license_root->scroll_text_end_row = 100000;
  for (i = 0; i < 510; i++) {
    ui_menu_add_button(MENU_TEXT, license_root, license[i]);
  }
}

static void configure_usb(int dev) {
  struct menu_item *usb_root = ui_push_menu(-1, -1);
  build_usb_menu(dev, usb_root);
}

static void configure_keyset(int num) {
  struct menu_item *keyset_root = ui_push_menu(-1, -1);
  build_keyset_menu(num, keyset_root);
}

static void configure_timing() {
  struct menu_item *timing_root = ui_push_menu(-1, -1);
  build_timing_menu(timing_root);
}

static void configure_gpio() {
  struct menu_item *gpio_root = ui_push_menu(-1, -1);
  build_gpio_menu(gpio_root);
}










static struct menu_item *nas_ip_item;
static struct menu_item *nas_user_item;
static struct menu_item *nas_password_item;
static struct menu_item *nas_protocol_item;
static struct menu_item *nas_path_item;

static char nas_dir_prima[NUM_DIR_TYPES][256];












static const struct {
  const char *chiave;
  int prima;
} nas_macchine[] = {
  {"c64", 0}, {"c128", 1}, {"vic20", 2}, {"pet", 3}, {"plus4", 4},
  {"c64u", 0}, {"scpu64", 0}, {"c64dtv", 0}, {"sidplayer", 0},
  {"plus4emu", 4}, {"mega65", 4}, {"max", 0}};
#define NAS_MACCHINE ((int)(sizeof(nas_macchine) / sizeof(nas_macchine[0])))
static char nas_path_letti[NAS_MACCHINE][MAX_STR_VAL_LEN];

static int nas_macchina(void) {
  if (emux_c64u) {
    return 5;
  }
  if (emux_mega65) {
    return 10;
  }
  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C128:
    return 1;
  case BMC64_MACHINE_CLASS_VIC20:
    return 2;
  case BMC64_MACHINE_CLASS_PET:
    return 3;
  case BMC64_MACHINE_CLASS_PLUS4:
    return 4;
  case BMC64_MACHINE_CLASS_SCPU64:
    return 6;
  case BMC64_MACHINE_CLASS_C64DTV:
    return 7;
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    return 9;
  default:
    return lettore_sid_impostazioni() ? 8 : (emux_max_machine() ? 11 : 0);
  }
}



static const char *nas_percorso(void) {
  const char *p = nas_path_item != NULL ? nas_path_item->str_value : "";
  while (*p == '\\' || *p == '/' || *p == ' ') {
    p++;
  }
  return p;
}


static const char *nas_condivisione(void) {
  static char c[MAX_STR_VAL_LEN];
  const char *p = nas_percorso();
  size_t n = strcspn(p, "\\/");
  if (n >= sizeof(c)) {
    n = sizeof(c) - 1;
  }
  memcpy(c, p, n);
  c[n] = '\0';
  return c;
}



static const char *nas_cartella_macchina(void) {
  static char c[MAX_STR_VAL_LEN];
  const char *p = nas_percorso();
  size_t i = 0;
  p += strcspn(p, "\\/");
  while (*p != '\0' && i + 2 < sizeof(c)) {
    if (*p == '\\' || *p == '/') {
      while (*p == '\\' || *p == '/') {
        p++;
      }
      if (*p != '\0') {
        c[i++] = '/';
      }
    } else {
      c[i++] = *p++;
    }
  }
  c[i] = '\0';
  if (i == 0) {
    strcpy(c, "/");
  }
  return c;
}

static void nas_applica(void) {
  if (nas_ip_item == NULL) {
    return;
  }
  bmc_nas_imposta(nas_ip_item->str_value, nas_user_item->str_value,
                  nas_password_item->str_value, nas_protocol_item->value);
  bmc_nas_imposta_condivisione(nas_condivisione());
}

static void nas_carica(void) {
  char riga[256];
  char nel_file[NAS_MACCHINE];
  FILE *fp;

  if (nas_ip_item == NULL) {
    return;
  }
  memset(nas_path_letti, 0, sizeof(nas_path_letti));
  memset(nel_file, 0, sizeof(nel_file));
  fp = fopen("/nas.txt", "r");
  while (fp != NULL && fgets(riga, sizeof(riga), fp) != NULL) {
    char *v = strchr(riga, '=');
    struct menu_item *campo = NULL;

    if (v == NULL) {
      continue;
    }
    *v++ = '\0';
    v[strcspn(v, "\r\n")] = '\0';
    if (strcmp(riga, "nas_ip") == 0) {
      campo = nas_ip_item;
    } else if (strcmp(riga, "nas_user") == 0) {
      campo = nas_user_item;
    } else if (strcmp(riga, "nas_password") == 0) {
      campo = nas_password_item;
    } else if (strcmp(riga, "nas_smb") == 0) {
      int n = atoi(v);
      if (n >= 0 && n < nas_protocol_item->num_choices) {
        nas_protocol_item->value = n;
      }
    } else if (strncmp(riga, "nas_path_", 9) == 0) {
      for (int i = 0; i < NAS_MACCHINE; i++) {
        if (strcmp(riga + 9, nas_macchine[i].chiave) == 0) {
          snprintf(nas_path_letti[i], sizeof(nas_path_letti[i]), "%s", v);
          nel_file[i] = 1;
        }
      }
    }
    if (campo != NULL) {
      strncpy(campo->str_value, v, campo->max_length);
      campo->str_value[campo->max_length] = '\0';
      campo->value = strlen(campo->str_value);
    }
  }
  if (fp != NULL) {
    fclose(fp);
  }


  for (int i = 0; i < NAS_MACCHINE; i++) {
    if (!nel_file[i] && nas_macchine[i].prima != i) {
      strcpy(nas_path_letti[i], nas_path_letti[nas_macchine[i].prima]);
    }
  }


  snprintf(nas_path_item->str_value, sizeof(nas_path_item->str_value), "%s",
           nas_path_letti[nas_macchina()]);
  nas_path_item->str_value[nas_path_item->max_length] = '\0';
  nas_path_item->value = strlen(nas_path_item->str_value);


  nas_password_item->textfield_masked =
      nas_password_item->str_value[0] != '\0';
  nas_applica();
}

static int nas_salva(void) {
  FILE *fp;

  if (nas_ip_item == NULL) {
    return 0;
  }
  fp = fopen("/nas.txt", "w");
  if (fp == NULL) {
    return 1;
  }
  fprintf(fp, "nas_ip=%s\n", nas_ip_item->str_value);
  fprintf(fp, "nas_user=%s\n", nas_user_item->str_value);
  fprintf(fp, "nas_password=%s\n", nas_password_item->str_value);
  fprintf(fp, "nas_smb=%d\n", nas_protocol_item->value);


  snprintf(nas_path_letti[nas_macchina()], sizeof(nas_path_letti[0]), "%s",
           nas_path_item->str_value);


  for (int i = 0; i < NAS_MACCHINE; i++) {
    fprintf(fp, "nas_path_%s=%s\n", nas_macchine[i].chiave, nas_path_letti[i]);
  }
  return fclose(fp) != 0;
}



static int nas_collega_dal_menu(void) {
  int ok;

  nas_applica();
  if (bmc_nas_collegato()) {
    return 1;
  }
  ui_info("Connecting to the NAS...");
  ok = bmc_nas_collega() == 0;
  ui_pop_menu();
  if (!ok) {
    ui_error("NAS: %s", bmc_nas_errore());
  }
  return ok;
}

static void nas_prova(void) {
  unsigned long long dim = 0;
  int cartella = 0;
  char p[MAX_STR_VAL_LEN + 8], vista[MAX_STR_VAL_LEN];
  int i;

  nas_applica();
  bmc_nas_scollega();
  if (!nas_collega_dal_menu()) {
    return;
  }
  snprintf(p, sizeof(p), "NAS:%s", nas_cartella_macchina());
  snprintf(vista, sizeof(vista), "%s", nas_percorso());
  for (i = 0; vista[i] != '\0'; i++) {
    if (vista[i] == '/') {
      vista[i] = '\\';
    }
  }
  if (bmc_nas_stat(p, &dim, &cartella) == 0 && cartella) {
    ui_info("NAS connected (%s).\n%s is there.", bmc_nas_versione_usata(),
            vista);
  } else {
    ui_error("NAS connected, but %s is missing.", vista);
  }
}




static int nas_entra_nel_volume(void) {
  if (!nas_collega_dal_menu()) {
    return 0;
  }
  if (strcmp(current_volume_name, "NAS:") != 0) {
    nas_torna_alla_scheda();
    memcpy(nas_dir_prima, current_dir_names, sizeof(nas_dir_prima));
    for (int t = 0; t < NUM_DIR_TYPES; t++) {
      strcpy(current_dir_names[t], nas_cartella_macchina());
    }
  }
  strcpy(current_volume_name, "NAS:");
  return 1;
}


static void nas_torna_alla_scheda(void) {
  e8b_torna_alla_scheda();
  csdb_torna_alla_scheda();
  p4w_torna_alla_scheda();
  modland_torna_alla_scheda();
  archivi_torna_alla_scheda();
  hvsc_torna_alla_scheda();
  if (strcmp(current_volume_name, "NAS:") == 0) {
    memcpy(current_dir_names, nas_dir_prima, sizeof(nas_dir_prima));
  }
}







static char hvsc_dir_prima[NUM_DIR_TYPES][256];
static int hvsc_sito_ok;

#define MENU_VOLUME_HVSC (MENU_VOLUME_NAS + 8)

static int hvsc_della_macchina(void) {
  return emux_machine_class == BMC64_MACHINE_CLASS_C64 && hvsc_disponibile();
}



static void sito_errore(const char *format, ...);
static int hvsc_entra_nel_volume(void) {
  if (!hvsc_sito_ok) {
    int ok;
    ui_info("HVSC: loading the list of the SIDs...");
    ok = hvsc_pronto() == 0;
    ui_pop_menu();
    if (!ok) {
      sito_errore("%s", hvsc_errore());
      return 0;
    }
    hvsc_sito_ok = 1;
  }
  if (strcmp(current_volume_name, "HVSC:") != 0) {
    nas_torna_alla_scheda();
    memcpy(hvsc_dir_prima, current_dir_names, sizeof(hvsc_dir_prima));
    for (int t = 0; t < NUM_DIR_TYPES; t++) {
      strcpy(current_dir_names[t], "/");
    }
  }
  strcpy(current_volume_name, "HVSC:");
  return 1;
}


static void hvsc_torna_alla_scheda(void) {
  if (strcmp(current_volume_name, "HVSC:") == 0) {
    memcpy(current_dir_names, hvsc_dir_prima, sizeof(hvsc_dir_prima));
  }
}
























































































































static char archivi_dir_prima[NUM_DIR_TYPES][256];
static int archivi_sito_ok[6];

#define MENU_VOLUME_ZIM (MENU_VOLUME_NAS + 5)
#define MENU_VOLUME_ARC (MENU_VOLUME_NAS + 6)
#define MENU_VOLUME_C64COM (MENU_VOLUME_NAS + 7)

#define MENU_VOLUME_SCENE (MENU_VOLUME_NAS + 9)
#define MENU_VOLUME_POUET (MENU_VOLUME_NAS + 10)

static int archivi_sito_del_bottone(int valore) {
  if (valore == MENU_VOLUME_ZIM) {
    return ARCHIVI_ZIM;
  }
  if (valore == MENU_VOLUME_ARC) {
    return ARCHIVI_ARC;
  }
  if (valore == MENU_VOLUME_C64COM) {
    return ARCHIVI_C64COM;
  }
  if (valore == MENU_VOLUME_SCENE) {
    return ARCHIVI_SCENE;
  }
  if (valore == MENU_VOLUME_POUET) {
    return ARCHIVI_POUET;
  }
  return 0;
}


static const char *archivi_cartella_zimmers(void) {
  if (emux_mega65) {
    return "c65";
  }
  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C128:
    return "c128";
  case BMC64_MACHINE_CLASS_VIC20:
    return "vic20";
  case BMC64_MACHINE_CLASS_PLUS4:
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    return "plus4";
  case BMC64_MACHINE_CLASS_PET:
    return "pet";
  default:
    return "c64";
  }
}





static int archivi_della_macchina(int sito) {
  int c64 = emux_machine_class == BMC64_MACHINE_CLASS_C64 || emux_machine_class == BMC64_MACHINE_CLASS_SCPU64;
  return !lettore_sid_impostazioni() && (sito == ARCHIVI_ZIM || sito == ARCHIVI_SCENE || sito == ARCHIVI_POUET || c64);
}




static void sito_errore(const char *format, ...) {
  char b[256];
  va_list a;

  if (ui_attesa_fermata()) {
    return;
  }
  va_start(a, format);
  vsnprintf(b, sizeof(b), format, a);
  va_end(a);
  ui_error("%s", b);
}

static int archivi_entra_nel_volume(int sito) {
  const char *pref = archivi_prefisso(sito);

  archivi_macchina(archivi_cartella_zimmers());
  if (!archivi_sito_ok[sito]) {
    int ok;
    ui_info("%s: connecting...", archivi_nome(sito));
    ok = archivi_pronto(sito) == 0;
    ui_pop_menu();
    if (!ok) {
      sito_errore("%s: %s", archivi_nome(sito), archivi_errore());
      return 0;
    }
    archivi_sito_ok[sito] = 1;
  }
  if (strcmp(current_volume_name, pref) != 0) {
    if (!archivi_di(current_volume_name)) {
      nas_torna_alla_scheda();
      memcpy(archivi_dir_prima, current_dir_names, sizeof(archivi_dir_prima));
    }
    for (int t = 0; t < NUM_DIR_TYPES; t++) {
      strcpy(current_dir_names[t], "/");
    }
  }
  strcpy(current_volume_name, pref);
  return 1;
}


static void archivi_torna_alla_scheda(void) {
  if (archivi_di(current_volume_name)) {
    memcpy(current_dir_names, archivi_dir_prima, sizeof(archivi_dir_prima));
  }
}



static void archivi_riga_lunga(struct menu_item *it) {
  int s = it != NULL ? archivi_di(it->name) : 0;

  if (s != 0) {
    char b[sizeof(it->name)];
    int k = snprintf(b, sizeof(b), "%s:%s", archivi_nome(s), it->name + strlen(archivi_prefisso(s)));
    if (k > 0 && (size_t)k < sizeof(b)) {
      strcpy(it->name, b);
    }
  }
}


































































































































































































































static char modland_dir_prima[NUM_DIR_TYPES][256];
static int modland_sito_ok;

#define MENU_VOLUME_MOD (MENU_VOLUME_NAS + 4)

static int modland_della_macchina(void) {
  return emux_machine_class == BMC64_MACHINE_CLASS_C64;
}



static int modland_entra_nel_volume(void) {
  if (!modland_sito_ok) {
    int ok;
    ui_info("Modland: connecting...");
    ok = modland_pronto() == 0;
    ui_pop_menu();
    if (!ok) {
      sito_errore("Modland: %s", modland_errore());
      return 0;
    }
    modland_sito_ok = 1;
  }
  if (strcmp(current_volume_name, "MOD:") != 0) {
    nas_torna_alla_scheda();
    memcpy(modland_dir_prima, current_dir_names, sizeof(modland_dir_prima));
    for (int t = 0; t < NUM_DIR_TYPES; t++) {
      strcpy(current_dir_names[t], "/");
    }
  }
  strcpy(current_volume_name, "MOD:");
  return 1;
}


static void modland_torna_alla_scheda(void) {
  if (strcmp(current_volume_name, "MOD:") == 0) {
    memcpy(current_dir_names, modland_dir_prima, sizeof(modland_dir_prima));
  }
}


static void modland_riga_lunga(struct menu_item *it) {
  if (it != NULL && strncmp(it->name, "MOD:", 4) == 0) {
    char b[sizeof(it->name)];
    int k = snprintf(b, sizeof(b), "Modland:%s", it->name + 4);
    if (k > 0 && (size_t)k < sizeof(b)) {
      strcpy(it->name, b);
    }
  }
}


































































































static char p4w_dir_prima[NUM_DIR_TYPES][256];
static int p4w_sito_ok;

#define MENU_VOLUME_P4W (MENU_VOLUME_NAS + 3)





static struct menu_item *m65_figlia(struct menu_item *padre, const char *nome) {
  struct menu_item *p;
  if (padre == NULL) {
    return NULL;
  }
  for (p = padre->first_child; p != NULL; p = p->next) {
    if (strcmp(p->name, nome) == 0) {
      return p;
    }
  }
  return NULL;
}

static void m65_togli(struct menu_item *padre, const char *nome) {
  struct menu_item *voce = m65_figlia(padre, nome);
  struct menu_item *p;
  if (voce == NULL) {
    return;
  }
  if (padre->first_child == voce) {
    padre->first_child = voce->next;
  } else {
    for (p = padre->first_child; p != NULL && p->next != voce; p = p->next) {
    }
    if (p == NULL) {
      return;
    }
    p->next = voce->next;
  }
  voce->next = NULL;
  if (emux_mega65) {
    printf("[M65] menu: '%s' fuori dal menu del MEGA65\n", nome);
  }
}




static const char *scritta_autostart(void);
static void max_menu(struct menu_item *root) {
  static const char *const via[] = {"Autostart Warp", "PRG loading", "Favourites...", "Drives", "SuperCPU 64", "Ram Expansion Unit (REU)", "Printer", "SID Player"};
  static const char *const cart[] = {"Attach 8k raw...", "Attach 16 raw...", "Save EasyFlash Now", "EasyFlash Write CRT", "EasyFlash Optimize CRT", "Save Magic Desk Plus Now",
                                     "Auto-save Magic Desk Plus", "Cartridge Freeze", "IDE64"};
  static const char *const rete[] = {"Modem (SwiftLink)", "Modem Address", "WiC64"};
  static const char *const suono[] = {"Channels", "Number of SIDs", "SID2 Address", "SID2 Model", "SID 3 to SID 10", "SFX Sound Expander", "SFX FM Chip"};
  struct menu_item *c;
  unsigned k;

  if (!emux_max_machine()) {
    return;
  }
  m65_togli(root, scritta_autostart());
  for (k = 0; k < sizeof(via) / sizeof(via[0]); k++) {
    m65_togli(root, via[k]);
  }
  c = m65_figlia(root, "Cartridge");
  for (k = 0; k < sizeof(cart) / sizeof(cart[0]); k++) {
    m65_togli(c, cart[k]);
  }
  c = c != NULL ? m65_figlia(c, "Attach Ultimax raw...") : NULL;
  if (c != NULL) {
    snprintf(c->name, sizeof(c->name), "Attach raw 4K/8K/16K...");
  }
  c = m65_figlia(root, "Network");
  for (k = 0; k < sizeof(rete) / sizeof(rete[0]); k++) {
    m65_togli(c, rete[k]);
  }
  c = m65_figlia(root, "Sound");
  for (k = 0; k < sizeof(suono) / sizeof(suono[0]); k++) {
    m65_togli(c, suono[k]);
  }
  m65_togli(m65_figlia(root, "Video"), "System Mode");
}

static int p4w_della_macchina(void) {
  if (emux_mega65) {
    return 0;
  }
  return emux_machine_class == BMC64_MACHINE_CLASS_PLUS4 || emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU;
}



static int p4w_entra_nel_volume(void) {
  if (!p4w_sito_ok) {
    int ok;
    ui_info("Plus/4 World: connecting...");
    ok = p4w_pronto() == 0;
    ui_pop_menu();
    if (!ok) {
      sito_errore("P4W: %s", p4w_errore());
      return 0;
    }
    p4w_sito_ok = 1;
  }
  if (strcmp(current_volume_name, "P4W:") != 0) {
    nas_torna_alla_scheda();
    memcpy(p4w_dir_prima, current_dir_names, sizeof(p4w_dir_prima));
    for (int t = 0; t < NUM_DIR_TYPES; t++) {
      strcpy(current_dir_names[t], "/");
    }
  }
  strcpy(current_volume_name, "P4W:");
  return 1;
}


static void p4w_torna_alla_scheda(void) {
  if (strcmp(current_volume_name, "P4W:") == 0) {
    memcpy(current_dir_names, p4w_dir_prima, sizeof(p4w_dir_prima));
  }
}





































































































static char csdb_dir_prima[NUM_DIR_TYPES][256];

#define MENU_VOLUME_CSDB (MENU_VOLUME_NAS + 2)

static int csdb_della_macchina(void) {
  return emux_machine_class != BMC64_MACHINE_CLASS_VIC20 && emux_machine_class != BMC64_MACHINE_CLASS_PLUS4 &&
         emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU && emux_machine_class != BMC64_MACHINE_CLASS_PET;
}



#define MENU_CSDB_EMAIL 25900
static struct menu_item *csdb_email_item;
static struct menu_item *csdb_email_campo;
static void csdb_email_applica(void);
static void csdb_dal_bottone(struct menu_item *item);

static struct menu_item *csdb_cerca_campo;
static void csdb_cerca_mostra(struct menu_item *item, int dir_index);
static void csdb_cerca_applica(void);

static struct menu_item *csdb_cerca_categoria;






static int csdb_entra_nel_volume(void) {
  if (csdb_liste() == 0) {
    int ok;
    ui_info("CSDb: loading the lists...");
    ok = csdb_pronto() == 0;
    ui_pop_menu();
    if (!ok) {
      sito_errore("CSDB: %s", csdb_errore());
      return 0;
    }
  }
  if (strcmp(current_volume_name, "CSDB:") != 0) {
    nas_torna_alla_scheda();
    memcpy(csdb_dir_prima, current_dir_names, sizeof(csdb_dir_prima));
    for (int t = 0; t < NUM_DIR_TYPES; t++) {
      strcpy(current_dir_names[t], "/");
    }
  }
  strcpy(current_volume_name, "CSDB:");
  return 1;
}


static void csdb_torna_alla_scheda(void) {
  if (strcmp(current_volume_name, "CSDB:") == 0) {
    memcpy(current_dir_names, csdb_dir_prima, sizeof(csdb_dir_prima));
  }
}




























































































































































































































































































































































static char e8b_dir_prima[NUM_DIR_TYPES][256];

#define MENU_VOLUME_E8B (MENU_VOLUME_NAS + 1)

static const char *e8b_cartella_macchina(void) {
  if (emux_mega65) {
    return "/C64";
  }
  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_VIC20:
    return "/VIC20";
  case BMC64_MACHINE_CLASS_PLUS4:
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    return "/C16";
  case BMC64_MACHINE_CLASS_PET:
    return "/";
  default:
    return "/C64";
  }
}



static int e8b_entra_nel_volume(void) {
  if (e8b_giochi() == 0) {
    int ok;
    ui_info("Edicola 8-Bit: loading the catalog...");
    ok = e8b_pronto() == 0;
    ui_pop_menu();
    if (!ok) {
      sito_errore("E8B: %s", e8b_errore());
      return 0;
    }
  }
  if (strcmp(current_volume_name, "E8B:") != 0) {
    nas_torna_alla_scheda();
    memcpy(e8b_dir_prima, current_dir_names, sizeof(e8b_dir_prima));
    for (int t = 0; t < NUM_DIR_TYPES; t++) {
      strcpy(current_dir_names[t], e8b_cartella_macchina());
    }
  }
  strcpy(current_volume_name, "E8B:");
  return 1;
}


static void e8b_torna_alla_scheda(void) {
  if (strcmp(current_volume_name, "E8B:") == 0) {
    memcpy(current_dir_names, e8b_dir_prima, sizeof(e8b_dir_prima));
  }
}




































































































void ui_menu_fit_height_centrato(int max_rows);

// Show a pop up menu with the available drive volumes.
// The item's id will be passed along to every item created
// here. The action to perform is dicatated by sub_id.
static void filesystem_change_volume(struct menu_item *item) {
  struct menu_item *vol_root = ui_push_menu(13, 8);
  struct menu_item *item2;

  // SD card is always available
  item2 = ui_menu_add_button(item->id, vol_root, "SD");
  item2->sub_id = MENU_SUB_CHANGE_VOLUME;
  item2->value = MENU_VOLUME_SD;

  int available[3];
  circle_find_usb(&available);

  if (available[0]) {
    item2 = ui_menu_add_button(item->id, vol_root, "USB1");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_USB1;
  }
  if (available[1]) {
    item2 = ui_menu_add_button(item->id, vol_root, "USB2");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_USB2;
  }
  if (available[2]) {
    item2 = ui_menu_add_button(item->id, vol_root, "USB3");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_USB3;
  }


  int floppy[2];
  circle_find_floppy(&floppy);
  if (floppy[0]) {
    item2 = ui_menu_add_button(item->id, vol_root, "FLP1");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_FLP1;
  }
  if (floppy[1]) {
    item2 = ui_menu_add_button(item->id, vol_root, "FLP2");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_FLP2;
  }


  if (bmc_nas_configurato()) {
    item2 = ui_menu_add_button(item->id, vol_root, "NAS");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_NAS;
  }


  item2 = ui_menu_add_button(item->id, vol_root, "E8B");
  item2->sub_id = MENU_SUB_CHANGE_VOLUME;
  item2->value = MENU_VOLUME_E8B;
  volume_bottone_lungo(item2, "Edicola8bit", 13);



  if (csdb_della_macchina()) {
    item2 = ui_menu_add_button(item->id, vol_root, "CSDB");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_CSDB;
  }



  if (p4w_della_macchina()) {
    item2 = ui_menu_add_button(item->id, vol_root, "P4W");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_P4W;
    volume_bottone_lungo(item2, "Plus4World", 13);
  }



  if (modland_della_macchina()) {
    item2 = ui_menu_add_button(item->id, vol_root, "Modland");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_MOD;
  }



  archivi_macchina(archivi_cartella_zimmers());
  if (archivi_della_macchina(ARCHIVI_ZIM)) {
    item2 = ui_menu_add_button(item->id, vol_root, "Zimmers");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_ZIM;
  }
  if (archivi_della_macchina(ARCHIVI_ARC)) {
    item2 = ui_menu_add_button(item->id, vol_root, "Archive.org");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_ARC;
  }
  if (archivi_della_macchina(ARCHIVI_C64COM)) {
    item2 = ui_menu_add_button(item->id, vol_root, "C64.COM");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_C64COM;
  }

  if (archivi_della_macchina(ARCHIVI_POUET)) {
    item2 = ui_menu_add_button(item->id, vol_root, "Pouet");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_POUET;
  }
  if (archivi_della_macchina(ARCHIVI_SCENE)) {
    item2 = ui_menu_add_button(item->id, vol_root, "scene.org");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_SCENE;
  }



  if (hvsc_della_macchina()) {
    item2 = ui_menu_add_button(item->id, vol_root, "HVSC");
    item2->sub_id = MENU_SUB_CHANGE_VOLUME;
    item2->value = MENU_VOLUME_HVSC;
  }



  ui_menu_fit_height_centrato(17);
}

static void drive_change_rom() {
  struct menu_item *root = ui_push_menu(12, 8);







  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_PET:
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_2031, root, "2031...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_2040, root, "2040...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_3040, root, "3040...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_4040, root, "4040...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1001, root, "1001...");
    break;
  case BMC64_MACHINE_CLASS_PLUS4:
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1541, root, "1541...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1541II, root, "1541II...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1551, root, "1551...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1571, root, "1571...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1581, root, "1581...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_CMDHD, root, "CMDHD...");
    break;
  default:

    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1541, root, "1541...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1541II, root, "1541II...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1571, root, "1571...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_1581, root, "1581...");
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM_CMDHD, root, "CMDHD...");
    break;
  }
}

static void ui_set_hotkeys() {
  int i;
  // Apply hotkey selections to keyboard handler

  for (i = 0; i < TASTI_RAPIDI; i++) {
    tasto_rapido_applica(i);
  }
}



static int machine_supports_mouse_type(void) {
  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C64:
  case BMC64_MACHINE_CLASS_SCPU64:
  case BMC64_MACHINE_CLASS_C128:
  case BMC64_MACHINE_CLASS_VIC20:
  case BMC64_MACHINE_CLASS_PLUS4:
    return 1;
  default:
    return 0;
  }
}



static int is_mouse_device(int device) {
   return device == JOYDEV_MOUSE || device == JOYDEV_MOUSE_MICROMYS;
}





static int is_vice_mouse_type(int device) {
   return is_mouse_device(device) || device == JOYDEV_SPINNER;
}

// If any joystick is set to mouse, enable it in the emulator.
// FCIII apparently doesn't like the mouse enabled unless necessary
static void set_need_mouse() {
   int need_mouse = 0;
   int index;
   // Only ports 1 and 2 can be assigned a mouse.
   if (port_1_menu_item) {
      index = port_1_menu_item->value;
      if (is_mouse_device(port_1_menu_item->choice_ints[index])) {
         need_mouse = 1;
      }
   }
   if (port_2_menu_item) {
      index = port_2_menu_item->value;



      if (is_mouse_device(port_2_menu_item->choice_ints[index])) {
         need_mouse = 1;
      }
   }
   emux_set_int(Setting_Mouse, need_mouse);
}


static struct menu_item *voce_della_porta(int indice) {
   switch (indice) {
      case 0:
         return port_1_menu_item;
      case 1:
         return port_2_menu_item;
      case 2:
         return port_3_menu_item;
      case 3:
         return port_4_menu_item;
      default:
         return port_v8_menu_item[indice - 4];
   }
}


// all other ports get the mouse turned off if this port got a mouse.
static void set_joy_item_to_value(int p, int value) {
    joydevs[p-1].device = value;
    if (is_vice_mouse_type(value)) {
      // If any other port has mouse, set it to none.
      for (int l = 0; l < MAX_JOY_PORTS; l++) {
         if (l == (p-1)) continue;

         struct menu_item* other = voce_della_porta(l);
         if (other && is_vice_mouse_type(other->choice_ints[other->value])) {
           emux_set_joy_port_device(l+1, JOYDEV_NONE);
           joydevs[l].device = JOYDEV_NONE;
           other->value = 0;
         }
      }
    }
    emux_set_joy_port_device(p, value);
}





static int joyport_da_parte[2] = {-1, -1};


static int joyport_da_salvare(const struct menu_item *it, int porta) {
  int i;
  for (i = 0; joyport_da_parte[porta] >= 0 && i < it->num_choices; i++) {
    if (it->choice_ints[i] == joyport_da_parte[porta]) {
      return i;
    }
  }
  return it->value;
}











static int validated_port_choice(struct menu_item* it) {
  if (it == NULL) {
    return JOYDEV_NONE;
  }
  if (it->value < 0 || it->value >= it->num_choices ||
      it->choice_disabled[it->value]) {
    it->value = 0;
  }
  return it->choice_ints[it->value];
}

void ui_set_joy_items() {
  int joydev;
  int i;
  for (joydev = 0; joydev < MAX_JOY_PORTS; joydev++) {
    struct menu_item *dst;

    if (joydevs[joydev].port == 1) {
      dst = port_1_menu_item;
    } else if (joydevs[joydev].port == 2) {
      dst = port_2_menu_item;
    } else if (joydevs[joydev].port == 3) {
      dst = port_3_menu_item;
    } else if (joydevs[joydev].port == 4) {
      dst = port_4_menu_item;
    } else if (joydevs[joydev].port >= 5 &&
               joydevs[joydev].port <= MAX_JOY_PORTS) {
      dst = port_v8_menu_item[joydevs[joydev].port - 5];
    } else {
      continue;
    }

    if (!dst)
      continue;

    // Find which choice matches the device selected and
    // make sure the menu item matches
    for (i = 0; i < dst->num_choices; i++) {
      if (dst->choice_ints[i] == joydevs[joydev].device) {
        dst->value = i;
        break;
      }
    }
  }

  if (port_1_menu_item) {
     set_joy_item_to_value(1, validated_port_choice(port_1_menu_item));
  }
  if (port_2_menu_item) {
     set_joy_item_to_value(2, validated_port_choice(port_2_menu_item));
  }
  if (port_3_menu_item) {
     set_joy_item_to_value(3, validated_port_choice(port_3_menu_item));
  }
  if (port_4_menu_item) {
     set_joy_item_to_value(4, validated_port_choice(port_4_menu_item));
  }
  for (i = 5; i <= MAX_JOY_PORTS; i++) {
     if (port_v8_menu_item[i - 5]) {
        set_joy_item_to_value(i, validated_port_choice(port_v8_menu_item[i - 5]));
     }
  }
  set_need_mouse();
}




static int schermo_da_tv(int layer, int *righe) {
  int dpw = 0, dph = 0, t;
  circle_get_fbl_dimensions(layer, &dpw, &dph, &t, &t, &t, &t, &t, &t);
  *righe = dph;
  return dpw == 720 && (dph == 576 || dph == 480);
}



static void scala_non_applicata(int layer, int canvas_index) {
  int righe;
  if (!schermo_da_tv(layer, &righe)) {
    use_scaling_params_item[canvas_index]->value = 0;
  }
}

static int do_use_int_scaling(int layer, int silent) {
  int canvas_index;
  if (layer == FB_LAYER_VIC) {
    canvas_index = VIC_INDEX;
  } else if (layer == FB_LAYER_VDC) {
    canvas_index = VDC_INDEX;
  } else {
    if (!silent)
       ui_error("Bad display num");
    return 0;
  }




  if (h_border_item[canvas_index] == NULL ||
      v_border_item[canvas_index] == NULL ||
      h_stretch_item[canvas_index] == NULL ||
      v_stretch_item[canvas_index] == NULL) {
    return 0;
  }

  int fbw, fbh, sx, sy;
  int display_num = canvas_index;
  // For the PET, 1st display is 40 column models, 2nd is 80 column models
  if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
     int cols;
     emux_get_int(Setting_VideoSize, &cols);
     display_num = cols == 40 ? 0 : 1;
  }
  circle_get_scaling_params(display_num, &fbw, &fbh, &sx, &sy);



  if (is_composite() && geo_std_schermo() != geo_std_avvio()) {
     if (!switch_standard_scala(geo_std_schermo(), display_num, &fbw, &fbh, &sx, &sy)) {
        fbw = fbh = sx = sy = 0;
     }
  }





  {
     int tv_righe = 0, tv[4];
     if (schermo_da_tv(layer, &tv_righe) && (fbw <= 0 || fbh <= 0 || sx <= 0 || sy <= 0 || sx > 720 || sy > tv_righe) &&
         switch_standard_scala(tv_righe == 480, display_num, &tv[0], &tv[1], &tv[2], &tv[3])) {
        fbw = tv[0];
        fbh = tv[1];
        sx = tv[2];
        sy = tv[3];
     }
  }






  if (emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64 && canvas_index == VIC_INDEX && !is_composite() &&
      fbw == 384 && (fbh == 240 || fbh == 270) &&
      ((sy == 1080 && (sx == 1728 || sx == 1440)) || (sy == 720 && (sx == 1152 || sx == 960)))) {
     static int dette402 = 0;
     fbh = is_ntsc() ? 240 : 270;
     sx = sy == 1080 ? 1440 : 960;
     if (dette402 < 4) {
        dette402++;
        printf("boot: c64u come il C64U vero (voce 402): %d,%d dentro %d,%d\r\n", fbw, fbh, sx, sy);
     }
  }












  if (emux_mega65 && canvas_index == VIC_INDEX && fbw > 0 && fbh > 0 && sx > 0 && sy > 0) {
     const int m65_tela_w = canvas_state[VIC_INDEX].gfx_w + 2 * canvas_state[VIC_INDEX].max_border_w;
     const int m65_tela_h = canvas_state[VIC_INDEX].gfx_h + 2 * canvas_state[VIC_INDEX].max_border_h;
     int m65_dpw = 0, m65_dph = 0, m65_x;
     circle_get_fbl_dimensions(layer, &m65_dpw, &m65_dph, &m65_x, &m65_x, &m65_x, &m65_x, &m65_x, &m65_x);
     fbw = fbw * 2;
     fbh = fbh * 2;
     if (m65_tela_w > 0 && fbw > m65_tela_w) {
        sx = (int)((long)sx * m65_tela_w / fbw);
        fbw = m65_tela_w;
     }
     if (m65_tela_h > 0 && fbh > m65_tela_h) {
        sy = (int)((long)sy * m65_tela_h / fbh);
        fbh = m65_tela_h;
     }









     if (sx < fbw && is_composite()) {
        static int dette320 = 0;
        if (dette320 < 8) {
           dette320++;
           printf("boot: m65 composito alla scala del C64 (voce 320): %d punti dello schermo per %d del MEGA65\r\n", sx, fbw);
        }
     } else if (sx < fbw) {
        sx = fbw;
     }
     if (sy < fbh) {
        sy = fbh;
     }
     if (m65_dpw > 0 && sx > m65_dpw) {
        sx = m65_dpw;
     }
     if (m65_dph > 0 && sy > m65_dph) {
        sy = m65_dph;
     }
     static int dette309 = 0;
     if (dette309 < 8) {
        dette309++;
        printf("boot: m65 scaling_params in punti del MEGA65: %d,%d dentro %d,%d (tela %dx%d, schermo %dx%d)\r\n", fbw, fbh,
               sx, sy, m65_tela_w, m65_tela_h, m65_dpw, m65_dph);
     }
  }

  int dpw, dph, tmp;
  circle_get_fbl_dimensions(layer,
                            &dpw, &dph,
                            &tmp, &tmp,
                            &tmp, &tmp,
                            &tmp, &tmp);


  if (fbw <= 0 || fbh <= 0 || sx <= 0 || sy <= 0) {
     if (!silent)
        ui_error("Bad or missing params");
     return 0;
  }

  if (fbw % 2 != 0) {
     if (!silent)
        ui_error("fbw must be even");
     return 0;
  }

  if (fbh % 2 != 0) {
     if (!silent)
        ui_error("fbh must be even");
     return 0;
  }

  if (sx > dpw) {
     if (!silent)
        ui_error("sx too large for display");
     return 0;
  }

  if (sy > dph) {
     if (!silent)
        ui_error("sy too large for display");
     return 0;
  }

  h_integer_stretch[canvas_index] = sx;
  v_integer_stretch[canvas_index] = sy;

  h_border_item[canvas_index]->value =
     (fbw - canvas_state[canvas_index].gfx_w) / 2;
  if (h_border_item[canvas_index]->value >
         h_border_item[canvas_index]->max) {
     if (!silent)
        ui_error("fbw too large");
     h_border_item[canvas_index]->value =
        h_border_item[canvas_index]->max;
     return 0;
  } else if (h_border_item[canvas_index]->value <
                h_border_item[canvas_index]->min) {
     if (!silent)
        ui_error("fbw too small");
     h_border_item[canvas_index]->value =
        h_border_item[canvas_index]->min;
     return 0;
  }

  v_border_item[canvas_index]->value =
     (fbh - canvas_state[canvas_index].gfx_h) / 2;
  if (v_border_item[canvas_index]->value >
     v_border_item[canvas_index]->max) {
     if (!silent)
        ui_error("fbh too large");
     v_border_item[canvas_index]->value =
        v_border_item[canvas_index]->max;
     return 0;
  } else if (v_border_item[canvas_index]->value <
                v_border_item[canvas_index]->min) {
     if (!silent)
        ui_error("fbh too small");
     v_border_item[canvas_index]->value =
        v_border_item[canvas_index]->min;
     return 0;
  }

  h_stretch_item[canvas_index]->value =
     ceil((double)h_integer_stretch[canvas_index] * 1000.0 / (double)dph);
  v_stretch_item[canvas_index]->value =
     ceil((double)v_integer_stretch[canvas_index] * 1000.0 / (double)dph);

  use_h_integer_stretch[canvas_index] = 1;
  use_v_integer_stretch[canvas_index] = 1;


  if (canvas_index == VDC_INDEX && dpw == 720 && (dph == 576 || dph == 480)) {
     use_h_integer_stretch[canvas_index] = 0;
     use_v_integer_stretch[canvas_index] = 0;
  }
  return 1;
}







static int c64u_righe_a_mano = 0;
static int aspetto_conto(int idx, int largo, int *hs_out, int *vs_out);

static void c64u_righe_vere(void) {
  const int meta = canvas_state[VIC_INDEX].gfx_h / 2;
  const int giuste = (is_ntsc() ? 120 : 135) - meta;
  const int altre = (is_ntsc() ? 135 : 120) - meta;
  int largo, hs, vs, righe;

  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || is_composite() || c64u_righe_a_mano || v_border_item[VIC_INDEX] == NULL || h_stretch_item[VIC_INDEX] == NULL ||
      v_stretch_item[VIC_INDEX] == NULL || use_scaling_params_item[VIC_INDEX] == NULL || use_scaling_params_item[VIC_INDEX]->value || v_border_item[VIC_INDEX]->value != altre ||
      schermo_da_tv(FB_LAYER_VIC, &righe)) {
    return;
  }
  for (largo = 0; largo < 2; largo++) {
    if (aspetto_conto(VIC_INDEX, largo, &hs, &vs) && h_stretch_item[VIC_INDEX]->value == hs && v_stretch_item[VIC_INDEX]->value == vs) {
      v_border_item[VIC_INDEX]->value = giuste;
      printf("boot: c64u, %s scelto a mano: %d righe come il C64U vero, prima %d (voce 746)\r\n", largo ? "16:9" : "4:3", 2 * (meta + giuste), 2 * (meta + altre));
      return;
    }
  }
}

extern int switch_standard_gemello(int ntsc);





static void geo_uso_controlla(int canvas_index, int fabbrica_h, int fabbrica_v) {
  const int hs = h_stretch_item[canvas_index]->value;
  const int vs = v_stretch_item[canvas_index]->value;
  if (geo_504 || emux_mega65 || use_scaling_params_item[canvas_index]->value || h_center_item[canvas_index]->value != 0 ||
      v_center_item[canvas_index]->value != 0 || h_border_item[canvas_index]->value != canvas_state[canvas_index].max_border_w) {
    return;
  }
  if ((hs == fabbrica_h && vs == fabbrica_v) || (canvas_index == VDC_INDEX && hs == 1778 && vs == 950)) {
    use_scaling_params_item[canvas_index]->value = 1;
    printf("boot: Apply scaling params at boot (schermo %d) l'aveva spento il composito, coi tratti %d,%d: di nuovo acceso (voce 507)\r\n",
           canvas_index, hs, vs);
  }
}













extern int switch_standard_gemello(int ntsc);




static int geo_comp_fatta_da(const struct geo_schermo *g, int fbw, int sx, int sy, double righe) {
  return fbw > 0 && sx > 0 && sy > 0 && g->hb <= (fbw - canvas_state[VIC_INDEX].gfx_w) / 2 && g->hs == (int)ceil(sx * 1000.0 / righe) &&
         g->vs == (int)ceil(sy * 1000.0 / righe);
}

static void geo_comp_controlla(void) {
  const int qui = geo_std();
  int schermo = VIC_INDEX;
  int certo = 1;
  int s;
  if (geo_504 || emux_mega65) {
    return;
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
    int cols = 40;
    emux_get_int(Setting_VideoSize, &cols);
    schermo = cols == 40 ? 0 : 1;
  }
  for (s = 0; s < 2; s++) {
    const struct geo_schermo *g = &geo_comp[s];
    const double righe = s ? 576.0 : 480.0;
    const char *chi = NULL;
    int n[2][4];
    int i, quanti = 0;
    if (g->presente != 0x3F) {
      continue;
    }
    memset(n, 0, sizeof(n));
    if (s != qui) {
      circle_get_scaling_params(schermo, &n[0][0], &n[0][1], &n[0][2], &n[0][3]);
    }
    switch_standard_gemello(!s);
    switch_standard_scala(!s, schermo, &n[1][0], &n[1][1], &n[1][2], &n[1][3]);
    for (i = 0; i < 2; i++) {
      quanti += n[i][0] > 0 && n[i][2] > 0 && n[i][3] > 0;
      if (chi == NULL && geo_comp_fatta_da(g, n[i][0], n[i][2], n[i][3], righe)) {
        chi = s ? "del PAL" : "del NTSC";
      }
    }
    if (quanti == 0) {
      certo = 0;
      continue;
    }


    for (i = 0; chi == NULL && emux_machine_class == BMC64_MACHINE_CLASS_VIC20 && i < 2; i++) {
      if ((i != s || (g->hc == 0 && g->vc == 0)) && geo_comp_fatta_da(g, 422, i ? 720 : 668, i ? 456 : 480, i ? 480.0 : 576.0)) {
        chi = i ? "di serie del NTSC, prima della voce 483" : "di serie del PAL, prima della voce 483";
      }
    }


    if (chi == NULL && g->hb == h_border_item[VIC_INDEX]->value && g->vb == v_border_item[VIC_INDEX]->value &&
        g->hs == h_stretch_item[VIC_INDEX]->value && g->vs == v_stretch_item[VIC_INDEX]->value) {
      chi = "dell'HDMI";
    }
    if (chi != NULL) {
      printf("boot: composito: la misura salvata per il %s era quella %s (bordi %d,%d tratti %d,%d), si rifa' (voce 441)\r\n",
             s ? "NTSC" : "PAL", chi, g->hb, g->vb, g->hs, g->vs);
      geo_comp[s].presente = 0;
    }
  }
  geo_504 = certo;
}




static void geo_composito_misura(const int std);

static void geo_composito_all_avvio(void) {
  const int std = geo_std();
  if (!is_composite()) {
    return;
  }
  geo_dalle_voci(&geo_hdmi);
  geo_composito_misura(std);
  geo_dalle_voci(&geo_messa[std]);
}



static void geo_composito_misura(const int std) {
  if (geo_comp[std].presente == 0x3F) {
    h_center_item[0]->value = geo_comp[std].hc;
    v_center_item[0]->value = geo_comp[std].vc;
    h_border_item[0]->value = geo_comp[std].hb;
    v_border_item[0]->value = geo_comp[std].vb;
    h_stretch_item[0]->value = geo_comp[std].hs;
    v_stretch_item[0]->value = geo_comp[std].vs;
    use_h_integer_stretch[VIC_INDEX] = 0;
    use_v_integer_stretch[VIC_INDEX] = 0;
  } else {






    h_center_item[0]->value = 0;
    if (!do_use_int_scaling(FB_LAYER_VIC, 1 /* silent */)) {
      printf("[VID] composito: i bordi dagli scaling_params non si possono "
             "applicare, restano quelli di settings\n");
    } else {







      use_h_integer_stretch[VIC_INDEX] = 0;
      use_v_integer_stretch[VIC_INDEX] = 0;
    }
  }
}


static void geo_composito_ricorda(void) {
  struct geo_strato *g = &geo_viva[geo_std()];
  if (!geo_in_passo()) {
    return;
  }
  geo_dalle_voci(&g->v);
  g->uh = use_h_integer_stretch[VIC_INDEX];
  g->uv = use_v_integer_stretch[VIC_INDEX];
  g->ih = h_integer_stretch[VIC_INDEX];
  g->iv = v_integer_stretch[VIC_INDEX];
}







static void geo_composito_dal_vivo(void) {
  const int std = geo_std();
  const int ripresa = geo_viva[std].v.presente == 0x3F;
  const struct geo_schermo *g = ripresa ? &geo_viva[std].v : &geo_hdmi;
  if (!geo_in_passo()) {
    return;
  }






  h_center_item[0]->value = g->hc;
  v_center_item[0]->value = g->vc;
  h_border_item[0]->value = g->hb;
  v_border_item[0]->value = g->vb;
  h_stretch_item[0]->value = g->hs;
  v_stretch_item[0]->value = g->vs;
  use_h_integer_stretch[VIC_INDEX] = ripresa ? geo_viva[std].uh : 0;
  use_v_integer_stretch[VIC_INDEX] = ripresa ? geo_viva[std].uv : 0;
  if (ripresa) {
    h_integer_stretch[VIC_INDEX] = geo_viva[std].ih;
    v_integer_stretch[VIC_INDEX] = geo_viva[std].iv;
  } else {

    geo_composito_misura(std);
    geo_dalle_voci(&geo_messa[std]);
  }
  do_video_settings(FB_LAYER_VIC);
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {

    if (use_scaling_params_item[VDC_INDEX]->value) {
      do_use_int_scaling(FB_LAYER_VDC, 1 /* silent */);
    }
    do_video_settings(FB_LAYER_VDC);
  }
  printf("[504] la misura del composito %s%s: centro %d,%d bordi %d,%d tratti %d,%d\n", std ? "NTSC" : "PAL",
         ripresa ? ", quella lasciata" : ", come all'avvio", h_center_item[0]->value, v_center_item[0]->value,
         h_border_item[0]->value, v_border_item[0]->value, h_stretch_item[0]->value, v_stretch_item[0]->value);
}






static void schermo_sd_come_composito(void) {
  int dpw = 0, dph = 0, tmp;
  circle_get_fbl_dimensions(FB_LAYER_VIC, &dpw, &dph, &tmp, &tmp, &tmp, &tmp, &tmp, &tmp);
  if (dpw == 720 && (dph == 576 || dph == 480)) {
    use_h_integer_stretch[VIC_INDEX] = 0;
    use_v_integer_stretch[VIC_INDEX] = 0;
  }
}

static void next_integer_scaling(int layer,
                                 int canvas_index,
                                 int dimension) {
  int dpw, dph, fbw, fbh, sw, sh, dw, dh;
  circle_get_fbl_dimensions(layer,
                            &dpw, &dph,
                            &fbw, &fbh,
                            &sw, &sh,
                            &dw, &dh);

  int dim = dimension == 0 ? sw : sh;
  int scaled_dim = dimension == 0 ? dw : dh;
  int max = dimension == 0 ? dpw : dph;

  int scale = scaled_dim / dim;
  scale = scale + 1;

  scaled_dim = dim * scale;
  if (scaled_dim > max) {
     // Start back at 1.
     if (dimension == 0)
        scaled_dim = sw;
     else
        scaled_dim = sh;
  }

  // Now express the scale as a ratio of the display height for the menu
  // This won't be the actual value that determines the final dimension
  // due to rounding errors.  'scaled dim' is what will be sent to
  // fbl.
  int menu_stretch_value = ceil((double)scaled_dim * 1000.0 / (double)dph);

  if (dimension == 0) {
     h_stretch_item[canvas_index]->value = menu_stretch_value;
     h_integer_stretch[canvas_index] = scaled_dim;
     use_h_integer_stretch[canvas_index] = 1;
  } else {
     v_stretch_item[canvas_index]->value = menu_stretch_value;
     v_integer_stretch[canvas_index] = scaled_dim;
     use_v_integer_stretch[canvas_index] = 1;
  }
}













static struct menu_quick_access_state quick_access_state;
static struct menu_item *quick_access_folder_item;
static struct menu_item *quick_access_slot_items[MENU_QUICK_ACCESS_SLOT_COUNT];
static struct menu_quick_access_slot quick_access_pending_target;

static void quick_access_set_slot_display(struct menu_item *item, int slot,
                                          int disable_when_empty) {
  const struct menu_quick_access_slot *assignment;
  struct menu_item *root = ui_menu_root();
  struct menu_item *target = NULL;
  char fitted[MAX_DSP_VAL_LEN];
  char path[MAX_STR_VAL_LEN];

  if (item == NULL) return;
  assignment = menu_quick_access_get(&quick_access_state, slot);
  if (assignment != NULL && assignment->id != MENU_ID_DO_NOTHING) {
    target = menu_quick_access_find(root, assignment->id,
                                    assignment->sub_id, 0);
  }

  if (target != NULL &&
      menu_quick_access_format_path(root, target, path, sizeof path)) {
    menu_quick_access_fit_path(path, fitted, sizeof fitted);
    snprintf(item->str_value, sizeof item->str_value, "%s", path);
    snprintf(item->displayed_value, sizeof item->displayed_value, "%s",
             fitted);
    item->disabled = disable_when_empty && target->disabled;
  } else {
    snprintf(item->str_value, sizeof item->str_value, "%s",
             "<Not assigned>");
    snprintf(item->displayed_value, sizeof item->displayed_value, "%s",
             "<Not assigned>");
    item->disabled = disable_when_empty;
  }
  item->prefer_str = 1;
}

static void quick_access_refresh_slot_items(void) {
  int slot;
  for (slot = 0; slot < MENU_QUICK_ACCESS_SLOT_COUNT; ++slot) {
    quick_access_set_slot_display(quick_access_slot_items[slot], slot, 1);
  }
}

static void build_quick_access_menu(struct menu_item *root) {
  int slot;

  menu_quick_access_init(&quick_access_state);
  quick_access_pending_target.id = MENU_ID_DO_NOTHING;
  quick_access_pending_target.sub_id = MENU_SUB_NONE;
  quick_access_folder_item = ui_menu_add_folder(root, "Quick Access...");
  quick_access_folder_item->id = MENU_QUICK_ACCESS_FOLDER;
  for (slot = 0; slot < MENU_QUICK_ACCESS_SLOT_COUNT; ++slot) {
    char label[16];
    snprintf(label, sizeof label, "Slot %d", slot);
    quick_access_slot_items[slot] = ui_menu_add_button(
        menu_quick_access_menu_id_for_slot(slot), quick_access_folder_item,
        label);
    quick_access_set_slot_display(quick_access_slot_items[slot], slot, 1);
  }
}

void menu_quick_access_try_assign(struct menu_item *item) {
  struct menu_item *picker;
  struct menu_item *picker_item;
  struct menu_item *root = ui_menu_root();
  char path[MAX_STR_VAL_LEN];
  int slot;


  if (item != NULL && (item->id == MENU_FAVOURITE_PICK || item->id == MENU_SID_PLAYLIST_PICK)) {
    return;
  }

  if (item == NULL || item->disabled ||
      !menu_quick_access_item_supported(item) ||
      !menu_quick_access_format_path(root, item, path, sizeof path)) {
    return;
  }

  quick_access_pending_target.id = item->id;
  quick_access_pending_target.sub_id = item->sub_id;

  picker = ui_push_menu(32, 2 + MENU_QUICK_ACCESS_SLOT_COUNT);
  if (picker == NULL) {
    quick_access_pending_target.id = MENU_ID_DO_NOTHING;
    quick_access_pending_target.sub_id = MENU_SUB_NONE;
    return;
  }

  picker_item = ui_menu_add_button(MENU_TEXT, picker,
                                   "Assign to Quick Access");
  picker_item->disabled = 1;
  ui_menu_add_divider(picker);
  for (slot = 0; slot < MENU_QUICK_ACCESS_SLOT_COUNT; ++slot) {
    char label[16];
    snprintf(label, sizeof label, "Slot %d", slot);
    picker_item = ui_menu_add_button(
        menu_quick_access_menu_id_for_slot(slot), picker, label);
    picker_item->sub_id = MENU_SUB_QUICK_ACCESS_ASSIGN;
    quick_access_set_slot_display(picker_item, slot, 0);
  }
  ui_set_cur_pos(2);
}

static int quick_access_setting_slot(const char *name) {
  int slot;
  char expected[24];
  if (name == NULL) return -1;
  for (slot = 0; slot < MENU_QUICK_ACCESS_SLOT_COUNT; ++slot) {


    snprintf(expected, sizeof expected, "quick_slot_%d", slot);
    if (strcmp(name, expected) == 0) return slot;
  }
  return -1;
}


































static int lettore_sid_impostazioni(void) {
  static int v = -1;
  if (v < 0) {
    v = emux_machine_class == BMC64_MACHINE_CLASS_C64 && cmdline_cifra("lettore_sid") == 1;
    if (v) {
      printf("[SID] il lettore di SID ha le sue impostazioni: /settings-sidplayer.txt\n");
    }
  }
  return v;
}


static const char *impostazioni_c64(void) {
  return lettore_sid_impostazioni() ? "/settings-sidplayer.txt" : (emux_max_machine() ? "/settings-max.txt" : "/settings.txt");
}

static int save_settings() {
  FILE *fp;
  int i;
  const char *settings_filename;
  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C64:

    settings_filename = impostazioni_c64();
    break;
  case BMC64_MACHINE_CLASS_SCPU64:
    settings_filename = "/settings-scpu64.txt";
    break;
  case BMC64_MACHINE_CLASS_C64DTV:
    settings_filename = "/settings-c64dtv.txt";
    break;
  case BMC64_MACHINE_CLASS_C128:
    settings_filename = "/settings-c128.txt";
    break;
  case BMC64_MACHINE_CLASS_VIC20:
    settings_filename = "/settings-vic20.txt";
    break;
  case BMC64_MACHINE_CLASS_PLUS4:
    settings_filename = "/settings-plus4.txt";
    break;
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    settings_filename = "/settings-plus4emu.txt";
    break;
  case BMC64_MACHINE_CLASS_PET:
    settings_filename = "/settings-pet.txt";
    break;
  default:
    printf("ERROR: Unhandled machine\n");
    return 1;
  }
  if (emux_mega65) {
    settings_filename = "/settings-mega65.txt";
  }
  if (emux_c64u) {
    settings_filename = "/settings-c64u.txt";
  }

  int r = emux_save_settings();
  if (r >= 0) {
    memoria_salvata_ora();
  }
  if (r < 0) {
    printf("resource_save failed with %d\n", r);
    return 1;
  }



  fp = fopen(settings_filename, "w");
  if (fp == NULL)
    return 1;


  if (c64u_audio_voce != NULL) {
    fprintf(fp, "c64u_audio=%d\n", c64u_audio);
  }

  if (c64u_uci_voce != NULL) {
    fprintf(fp, "c64u_uci=%d\n", uci_768_mia ? uci_768_prima : c64u_uci);
  }
  if (c64_uci_voce != NULL) {
    fprintf(fp, "c64_uci=%d\n", c64_uci);
  }
  if (c64u_uci_nome_voce != NULL) {
    fprintf(fp, "c64u_uci_name=%d\n", c64u_uci_nome);
  }

  if (c64u_vol_voce[0] != NULL) {
    int n;
    for (n = 0; n < 4; n++) {
      if (c64u_vol[n][0] != '\0') {
        fprintf(fp, "%s=%s\n", c64u_vol_chiavi[n], c64u_vol[n]);
      }
    }
  }

  if (c64u_sid_voce[0] != NULL) {
    fprintf(fp, "c64u_ultisid1=%d\n", c64u_sid_indirizzo[0]);
    fprintf(fp, "c64u_ultisid2=%d\n", c64u_sid_indirizzo[1]);
    fprintf(fp, "c64u_sid_split=%d\n", c64u_sid_split);
    fprintf(fp, "c64u_sid_mirror=%d\n", c64u_sid_specchi);
    fprintf(fp, "c64u_pan1=%d\n", c64u_sid_pan[0]);
    fprintf(fp, "c64u_pan2=%d\n", c64u_sid_pan[1]);
    int n;
    for (n = 0; n < 5; n++) {
      fprintf(fp, "c64u_mix_vol%d=%d\n", n, c64u_mix_vol[n]);
    }
    fprintf(fp, "c64u_mix_pan0=%d\nc64u_mix_pan1=%d\n", c64u_mix_pan[0], c64u_mix_pan[1]);
    for (n = 0; n < 4; n++) {
      fprintf(fp, "c64u_dt_vol%d=%d\nc64u_dt_pan%d=%d\n", n, c64u_dt_vol[n], n, c64u_dt_pan[n]);
    }
    if (c64u_us_voce[8] != NULL) {
      for (n = 0; n < 8; n++) {
        fprintf(fp, "c64u_us%d%d=%d\n", n / 4, n % 4, c64u_us[n / 4][n % 4]);
      }
      fprintf(fp, "c64u_us_motore=%d\n", c64u_us_motore);
    }
    if (c64u_player_voce[0] != NULL) {
      fprintf(fp, "c64u_player_auto=%d\nc64u_player_ultisid=%d\n", c64u_player_auto, c64u_player_us);
    }
  }

  if (c64u_mhz_item != NULL) {
    fprintf(fp, "c64u_mhz=%d\n", c64u_mhz);
  }
  c64u_net_salva(fp);
  c64u_596_salva(fp);

  if (c64u_reg_item != NULL) {
    fprintf(fp, "c64u_turbo_control=%d\n", c64u_controllo);
    fprintf(fp, "c64u_badline=%d\n", c64u_badline);
  }

  if (c64u_scpu_item != NULL) {
    fprintf(fp, "c64u_supercpu_detect=%d\n", c64u_scpu);
  }

  if (c64u_fwf_item != NULL && c64u_fw_file[0] != '\0') {
    fprintf(fp, "c64u_fw_file=%s\n", c64u_fw_file);
  }

  if (c64u_fw_item != NULL) {
    fprintf(fp, "c64u_firmware=%d\n", c64u_firmware);
  }

  if (emux_machine_class == BMC64_MACHINE_CLASS_VIC20 && menu_radice != NULL) {
    struct menu_item *m = ui_find_item_by_id(menu_radice->first_child, MENU_VIC20_MEMORY_FROM_NAME);
    if (m != NULL) {
      fprintf(fp, "vic20_mem_from_name=%d\n", m->value);
    }
  }
  if (port_1_menu_item) {
    fprintf(fp, "port_1=%d\n", joyport_da_salvare(port_1_menu_item, 0));
  }
  if (port_2_menu_item) {
    fprintf(fp, "port_2=%d\n", joyport_da_salvare(port_2_menu_item, 1));
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU && !emux_mega65) {
    fprintf(fp, "p4e_ports=1\n");
  }
  if (port_3_menu_item) {
    fprintf(fp, "port_3=%d\n", port_3_menu_item->value);
  }
  if (port_4_menu_item) {
    fprintf(fp, "port_4=%d\n", port_4_menu_item->value);
  }
  for (i = 5; i <= MAX_JOY_PORTS; i++) {

    if (port_v8_menu_item[i - 5] && port_v8_menu_item[i - 5]->value != 0) {
      fprintf(fp, "port_%d=%d\n", i, port_v8_menu_item[i - 5]->value);
    }
  }
  if (spinner_sens_item) {
    fprintf(fp, "spinner_sensitivity=%d\n", spinner_sens_item->value);
  }

  for (i = 0; i < 2; i++) {
    if (autofire_item[i]) {
      fprintf(fp, "autofire_%d=%d\n", i + 1, autofire_item[i]->value);
    }
  }

  for (int k = 0;k < MAX_USB_DEVICES; k++) {
    fprintf(fp, "usb_%d=%d\n", k, usb_pref[k]);
    fprintf(fp, "usb_x_%d=%d\n", k, usb_x_axis[k]);
    fprintf(fp, "usb_y_%d=%d\n", k, usb_y_axis[k]);
    fprintf(fp, "usb_x_t_%d=%d\n", k, (int)(usb_x_thresh[k] * 100.0f + 0.5f));
    fprintf(fp, "usb_y_t_%d=%d\n", k, (int)(usb_y_thresh[k] * 100.0f + 0.5f));
  }





  if (palette_item[0] != NULL) {
    fprintf(fp, "palette=%d\n", palette_item[0]->value);
  }

  if (c64u_vpl_item != NULL && c64u_vpl_file[0] != '\0') {
    fprintf(fp, "c64u_palette=%s\n", c64u_vpl_file);
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128 &&
      palette_item[1] != NULL) {
    fprintf(fp, "palette2=%d\n", palette_item[1]->value);
  }

  for (int k = 0; k < MAX_USB_DEVICES; k++) {
    for (int i = 0; i < MAX_USB_BUTTONS; i++) {
      fprintf(fp, "usb_btn_%d=%d\n", k, usb_button_assignments[k][i]);
    }
    fprintf(fp, "usb_mapping_%d=%d\n", k, menu_usb_mapping_mode(k));
  }

  for (int i = 0; i < TASTI_RAPIDI; i++) {
    fprintf(fp, "%s=%d\n", tasti_rapidi[i].chiave, hotkey_item[i]->value);
  }

  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
    int prg_modo = BMX_AUTOSTART_PRG_DISK;
    emux_get_int(Setting_AutostartPrgMode, &prg_modo);
    fprintf(fp, "%s=%d\n", emux_c64u ? "c64u_prg_loading" : "autostart_prg_mode", prg_modo);
  }
  // Can't change the 'overlay_*' names, legacy.
  fprintf(fp, "overlay=%d\n", statusbar_item->value);
  fprintf(fp, "overlay_padding=%d\n", statusbar_padding_item->value);
  fprintf(fp, "overlay_info=%d\n", statusbar_info_item->value);
  fprintf(fp, "vkbd_trans=%d\n", vkbd_transparency_item->value);
  if (tape_reset_with_machine_item != NULL) {
    fprintf(fp, "tapereset=%d\n", tape_reset_with_machine_item->value);
  }
  fprintf(fp, "reset_confirm=%d\n", reset_confirm_item->value);
  fprintf(fp, "screenshot_stage=%d\n", screenshot_stage_item->value);
  fprintf(fp, "screenshot_width=%d\n",
          screenshot_size_item->choice_ints[screenshot_size_item->value]);
  fprintf(fp, "screenshot_format=%d\n", screenshot_format_item->value);
  fprintf(fp, "menu_scale=%d\n", ui_get_menu_scale_percent());
  fprintf(fp, "menu_row_gap=%d\n", ui_get_menu_row_gap());
  fprintf(fp, "menu_mouse=%d\n", menu_mouse_item->value);
  fprintf(fp, "browser_tail_delay=%d\n", ui_get_browser_tail_delay());

  for (int slot = 0; slot < MENU_QUICK_ACCESS_SLOT_COUNT; ++slot) {
    const struct menu_quick_access_slot *assignment =
        menu_quick_access_get(&quick_access_state, slot);
    const char *id_name = assignment != NULL
                              ? menu_quick_access_id_name(assignment->id)
                              : NULL;
    fprintf(fp, "quick_slot_%d=%s\n", slot,
            id_name != NULL ? id_name : "");
  }
  if (drive_flush_item != NULL) {
    fprintf(fp, "drive_flush=%d\n", drive_flush_item->value);
  }
  fprintf(fp, "scaling_interp=%d\n", scaling_interp_mode());
  if (pixel_filter_item != NULL) {
    fprintf(fp, "pixel_filter=%d\n", pixel_filter_item->value);
  }
  fprintf(fp, "gpio_config=%d\n", gpio_config_item->choice_ints[gpio_config_item->value]);
  if (network_device_item != NULL) {
    fprintf(fp, "network_device=%d\n", network_device_item->value);
    if (emux_c64u) {
      fprintf(fp, "network_own=1\n");
    }
    saved_network_device = network_device_item->value;
    network_reboot_prompted = 0;
  }
  if (timezone_offset_item != NULL) {
    fprintf(fp, "timezone_offset_minutes=%d\n",
            timezone_offset_item->choice_ints[timezone_offset_item->value]);
  }
  if (timezone_dst_item != NULL) {
    fprintf(fp, "timezone_dst=%d\n", timezone_dst_item->value);
  }
  if (ntp_enabled_item != NULL) {
    fprintf(fp, "ntp_enabled=%d\n", ntp_enabled_item->value);
    fprintf(fp, "ntp_server=%s\n", ntp_server_item->str_value);
    fprintf(fp, "ntp_fallback=%s\n", ntp_fallback_item->str_value);
    fprintf(fp, "ntp_interval_min=%d\n",
            ntp_interval_item->choice_ints[ntp_interval_item->value]);
  }

  if (radio_citta[0] != '\0') {
    fprintf(fp, "radio_city=%s\n", radio_citta);
  }
  if (emux_wic64_supported()) {
    fprintf(fp, "wic64=%d\n", wic64_config.enabled);
    fprintf(fp, "wic64_server=%s\n", wic64_config.server);
    fprintf(fp, "wic64_timezone=%d\n", wic64_config.timezone);
    fprintf(fp, "wic64_timeout=%d\n", wic64_config.timeout);
    fprintf(fp, "wic64_log=%d\n", wic64_config.loglevel);
    fprintf(fp, "wic64_reporting=%d\n", wic64_config.reporting.real);
    fprintf(fp, "wic64_ssid=%s\n", wic64_config.reporting.ssid);
    fprintf(fp, "wic64_rssi=%d\n", wic64_config.reporting.rssi);
  }
  if (smb_password_item != NULL && smb_password_item->str_value[0] != '\0') {
    fprintf(fp, "smb_password=%s\n", smb_password_item->str_value);
  }
  if (network_address_mode_item != NULL) {
    fprintf(fp, "network_address_mode=%d\n", network_address_mode_item->value);
    for (int i = 0; i < 4; i++) {
      if (network_static_item[i] != NULL &&
          network_static_item[i]->str_value[0] != '\0') {
        fprintf(fp, "%s=%s\n", network_static_keys[i],
                network_static_item[i]->str_value);
      }
    }
  }
  if (network_modem_address_item != NULL) {
    fprintf(fp, "network_modem_address=%d\n",
            network_modem_address_item->value);
  }
  if (network_modem_item != NULL) {
    fprintf(fp, "network_modem=%d\n", network_modem_item->value);
  }
  if (network_modem_baud_item != NULL) {
    fprintf(fp, "network_modem_baud=%d\n",
            network_modem_bauds[network_modem_baud_item->value]);
  }

  const int nas_male = nas_salva();

  geo_salva(fp);
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
     fprintf(fp, "h_center_1=%d\n", h_center_item[1]->value);
     fprintf(fp, "v_center_1=%d\n", v_center_item[1]->value);
     fprintf(fp, "h_border_1=%d\n", h_border_item[1]->value);
     fprintf(fp, "v_border_1=%d\n", v_border_item[1]->value);
     fprintf(fp, "h_stretch_1=%d\n", h_stretch_item[1]->value);
     fprintf(fp, "v_stretch_1=%d\n", v_stretch_item[1]->value);
  }


  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
    fprintf(fp, "default_disk_image=%s\n", default_disk_image);
    fprintf(fp, "default_disk_drive=%d\n", default_disk_drive);
  }

  for (int i = 0; i < 4; i++) {
    const char *attaccato = disco_tenuto_si[i] ? emux_disk_image_name(8 + i) : NULL;
    snprintf(disco_tenuto[i], sizeof disco_tenuto[i], "%s", attaccato != NULL ? attaccato : "");
    fprintf(fp, "keep_disk_%d=%d\n", 8 + i, disco_tenuto_si[i]);
    fprintf(fp, "kept_disk_%d=%s\n", 8 + i, disco_tenuto[i]);
  }



  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
    for (int u = 8; u <= 11; u++) {
      int drive_type = 0;
      emux_get_int_1(Setting_DriveNType, &drive_type, u);
      fprintf(fp, "drive_type_%d=%d\n", u, drive_type);
    }
  }




  for (int u = 8; u <= 11; u++) {





    fprintf(fp, "real_drive_%d=%d\n", u, emux_is_real_drive(u));
  }

  if (realdrive_veloce_item != NULL) {
    fprintf(fp, "real_drive_fast=%d\n", realdrive_veloce_item->value);
  }


  if (realdrive_respiro_item != NULL) {
    fprintf(fp, "real_drive_pause=%d\n",
            realdrive_respiro_item->choice_ints[realdrive_respiro_item->value]);
  }
  if (realdrive_log_item != NULL) {
    fprintf(fp, "real_drive_log=%d\n", realdrive_log_item->value);
  }

  if (caps_led_item != NULL) {
    fprintf(fp, "caps_led=%d\n", caps_led_item->value);
  }

  if (sid_durata_item != NULL) {
    fprintf(fp, "sid_tune_length=%d\n", sid_durata_item->value);
  }

  if (sid_preload_item != NULL) {
    fprintf(fp, "sid_preload=%d\n", sid_preload_item->value);
  }

  if (sid_preload_tutta_item != NULL) {
    fprintf(fp, "sid_preload_folder=%d\n", sid_preload_tutta_item->value);
  }
  {
    int i;

    for (i = 0; i < SID_MOSTRA; i++) {
      if (sid_mostra_item[i] != NULL) {
        fprintf(fp, "%s=%d\n", sid_mostra_voci[i].salvata, sid_mostra_item[i]->value);
      }
    }
  }

  fprintf(fp, "pot_x_high=%d\n", pot_x_high_value);
  fprintf(fp, "pot_x_low=%d\n", pot_x_low_value);
  fprintf(fp, "pot_y_high=%d\n", pot_y_high_value);
  fprintf(fp, "pot_y_low=%d\n", pot_y_low_value);

  fprintf(fp, "keyset_1_up=%d\n", keyset_codes[0][KEYSET_UP]);
  fprintf(fp, "keyset_1_down=%d\n", keyset_codes[0][KEYSET_DOWN]);
  fprintf(fp, "keyset_1_left=%d\n", keyset_codes[0][KEYSET_LEFT]);
  fprintf(fp, "keyset_1_right=%d\n", keyset_codes[0][KEYSET_RIGHT]);
  fprintf(fp, "keyset_1_fire=%d\n", keyset_codes[0][KEYSET_FIRE]);
  fprintf(fp, "keyset_1_potx=%d\n", keyset_codes[0][KEYSET_POTX]);
  fprintf(fp, "keyset_1_poty=%d\n", keyset_codes[0][KEYSET_POTY]);

  fprintf(fp, "keyset_2_up=%d\n", keyset_codes[1][KEYSET_UP]);
  fprintf(fp, "keyset_2_down=%d\n", keyset_codes[1][KEYSET_DOWN]);
  fprintf(fp, "keyset_2_left=%d\n", keyset_codes[1][KEYSET_LEFT]);
  fprintf(fp, "keyset_2_right=%d\n", keyset_codes[1][KEYSET_RIGHT]);
  fprintf(fp, "keyset_2_fire=%d\n", keyset_codes[1][KEYSET_FIRE]);
  fprintf(fp, "keyset_2_potx=%d\n", keyset_codes[1][KEYSET_POTX]);
  fprintf(fp, "keyset_2_poty=%d\n", keyset_codes[1][KEYSET_POTY]);

  fprintf(fp, "key_binding_1=%d\n", key_bindings[0]);
  fprintf(fp, "key_binding_2=%d\n", key_bindings[1]);
  fprintf(fp, "key_binding_3=%d\n", key_bindings[2]);
  fprintf(fp, "key_binding_4=%d\n", key_bindings[3]);
  fprintf(fp, "key_binding_5=%d\n", key_bindings[4]);
  fprintf(fp, "key_binding_6=%d\n", key_bindings[5]);

  fprintf(fp, "volume=%d\n", volume_item->value);



  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
     fprintf(fp, "active_display=%d\n", active_display_item->value);
     fprintf(fp, "pip_location=%d\n", pip_location_item->value);
     fprintf(fp, "pip_swapped=%d\n", pip_swapped_item->value);
     if (secondo_hdmi_item != NULL) {
        fprintf(fp, "second_hdmi=%d\n", secondo_hdmi_item->value);
     }
  }
  fprintf(fp, "dir_convention=%d\n", dir_convention_item->value);
  fprintf(fp, "use_int_scaling_0=%d\n", use_scaling_params_item[0]->value);
  if (c64u_righe_a_mano) {
    fprintf(fp, "v_border_manual=1\n");
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
     fprintf(fp, "use_int_scaling_1=%d\n", use_scaling_params_item[1]->value);
  }

  for (int i = 0 ; i < NUM_GPIO_PINS; i++) {
     fprintf (fp, "custom_gpio=%d,%d\n", i, gpio_bindings[i]);
  }



  if (s_crt_preset_item != NULL) {
    fprintf(fp, "crt_preset=%s\n",
            s_crt_preset_applied_choice > CRT_PRESET_CURRENT_CHOICE &&
                    s_crt_preset_applied_choice < s_crt_preset_item->num_choices
                ? s_crt_preset_item->choices[s_crt_preset_applied_choice]
                : CRT_PRESET_SALVATO_CORRENTE);
  }
  fprintf(fp,"s_curvature=%d\n", s_curvature_item->value);
  fprintf(fp,"s_curvature_x=%d\n", s_curvature_x_item->value);
  fprintf(fp,"s_curvature_y=%d\n", s_curvature_y_item->value);
  fprintf(fp,"s_skew_x=%d\n", s_skew_x_item->value);
  fprintf(fp,"s_skew_y=%d\n", s_skew_y_item->value);
  fprintf(fp,"s_trapezoid=%d\n", s_trapezoid_item->value);
  fprintf(fp,"s_rotation=%d\n", s_rotation_item->value);
  fprintf(fp,"s_overscan=%d\n", s_overscan_item->value);
  fprintf(fp,"s_convergence=%d\n", s_convergence_item->value);
  fprintf(fp,"s_red_offset_x=%d\n", s_red_offset_x_item->value);
  fprintf(fp,"s_red_offset_y=%d\n", s_red_offset_y_item->value);
  fprintf(fp,"s_blue_offset_x=%d\n", s_blue_offset_x_item->value);
  fprintf(fp,"s_blue_offset_y=%d\n", s_blue_offset_y_item->value);
  fprintf(fp,"s_convergence_radial_strength=%d\n",
          s_convergence_radial_strength_item->value);
  fprintf(fp,"s_horizontal_filtering=%d\n", s_horizontal_filtering_item->value);
  fprintf(fp,"s_sigma_x=%d\n", s_sigma_x_item->value);
  fprintf(fp,"s_edge_blur=%d\n", s_edge_blur_item->value);
  fprintf(fp,"s_edge_blur_strength=%d\n", s_edge_blur_strength_item->value);
  fprintf(fp,"s_edge_blur_radius=%d\n", s_edge_blur_radius_item->value);
  fprintf(fp,"s_sharper=%d\n",
          (!s_horizontal_filtering_item->value || s_sigma_x_item->value < 50) ? 1 : 0);
  fprintf(fp,"s_mask=%d\n",
          s_mask_enable_item->value ? s_mask_item->value + 1 : 0);
  fprintf(fp,"s_mask_enable=%d\n", s_mask_enable_item->value);
  fprintf(fp,"s_mask_type=%d\n", s_mask_item->value);
  fprintf(fp,"s_mask_brightness=%d\n", s_mask_brightness_item->value);
  fprintf(fp,"s_scanlines=%d\n", s_scanlines_item->value);
  fprintf(fp,"s_multisample=%d\n", s_multisample_item->value);
  fprintf(fp,"s_scanline_weight=%d\n", s_scanline_weight_item->value);
  fprintf(fp,"s_scanline_gap_brightness=%d\n", s_scanline_gap_brightness_item->value);
  fprintf(fp,"s_bloom=%d\n", s_bloom_item->value);
  fprintf(fp,"s_bloom_factor=%d\n", s_bloom_factor_item->value);
  fprintf(fp,"s_vignette=%d\n", s_vignette_item->value);
  fprintf(fp,"s_vignette_strength=%d\n", s_vignette_strength_item->value);
  fprintf(fp,"s_vignette_scale=%d\n", s_vignette_scale_item->value);
  fprintf(fp,"s_vignette_softness=%d\n", s_vignette_softness_item->value);
  fprintf(fp,"s_uneven_illumination=%d\n", s_uneven_illumination_item->value);
  fprintf(fp,"s_uneven_illumination_strength=%d\n",
          s_uneven_illumination_strength_item->value);
  fprintf(fp,"s_uneven_illumination_scale=%d\n",
          s_uneven_illumination_scale_item->value);
  fprintf(fp,"s_horizontal_jitter=%d\n", s_horizontal_jitter_item->value);
  fprintf(fp,"s_horizontal_jitter_strength=%d\n",
          s_horizontal_jitter_strength_item->value);
  fprintf(fp,"s_horizontal_jitter_frequency=%d\n",
          s_horizontal_jitter_frequency_item->value);
  fprintf(fp,"s_horizontal_jitter_speed=%d\n",
          s_horizontal_jitter_speed_item->value);
  fprintf(fp,"s_composite_artifacts=%d\n", s_composite_artifacts_item->value);
  fprintf(fp,"s_composite_chroma_blur=%d\n",
          s_composite_chroma_blur_item->value);
  fprintf(fp,"s_composite_luma_sharpen=%d\n",
          s_composite_luma_sharpen_item->value);
  fprintf(fp,"s_composite_color_bleed=%d\n",
          s_composite_color_bleed_item->value);
  fprintf(fp,"s_glass_reflection=%d\n", s_glass_reflection_item->value);
  fprintf(fp,"s_glass_reflection_angle=%d\n",
          s_glass_reflection_angle_item->value);
  fprintf(fp,"s_glass_reflection_width=%d\n",
          s_glass_reflection_width_item->value);
  fprintf(fp,"s_glass_reflection_position=%d\n",
          s_glass_reflection_position_item->value);
  fprintf(fp,"s_rounded_screen_mask=%d\n", s_rounded_screen_mask_item->value);
  fprintf(fp,"s_rounded_corner_radius=%d\n",
          s_rounded_corner_radius_item->value);
  fprintf(fp,"s_rounded_border_softness=%d\n",
          s_rounded_border_softness_item->value);
  fprintf(fp,"s_edge_glow=%d\n", s_edge_glow_item->value);
  fprintf(fp,"s_edge_glow_strength=%d\n", s_edge_glow_strength_item->value);
  fprintf(fp,"s_edge_glow_width=%d\n", s_edge_glow_width_item->value);
  fprintf(fp,"s_noise=%d\n", s_noise_item->value);
  fprintf(fp,"s_luminance_noise=%d\n", s_luminance_noise_item->value);
  fprintf(fp,"s_chroma_noise=%d\n", s_chroma_noise_item->value);
  fprintf(fp,"s_noise_speed=%d\n", s_noise_speed_item->value);
  fprintf(fp,"s_gamma=%d\n",
          s_output_response_item->value ? s_response_mode_item->value + 1 : 0);
  fprintf(fp,"s_output_response=%d\n", s_output_response_item->value);
  fprintf(fp,"s_response_mode=%d\n", s_response_mode_item->value);
  fprintf(fp,"s_level_mapping=%d\n", s_level_mapping_item->value);
  fprintf(fp,"s_input_gamma=%d\n", s_input_gamma_item->value);
  fprintf(fp,"s_output_gamma=%d\n", s_output_gamma_item->value);
  fprintf(fp,"s_response_saturation=%d\n", s_response_saturation_item->value);
  fprintf(fp,"s_black_level=%d\n", s_black_level_item->value);
  fprintf(fp,"s_white_clip=%d\n", s_white_clip_item->value);

  emux_save_additional_settings(fp);

  if (fclose(fp) != 0) {
    printf("[IMPOST] %s non si scrive (la scheda e' piena?): resta quello di prima\n", settings_filename);
    return 1;
  }
  if (network_device_item != NULL && network_device_item->value == 2 &&
      wifi_da_scrivere() && save_wifi_settings()) {
    return 1;
  }
  if (nas_male) {
    printf("[IMPOST] /nas.txt non si scrive (la scheda e' piena?)\n");
    return 1;
  }
  emux_log_settings_file(settings_filename);
  c64u_595_fotografa();

  return 0;
}

// Make joydev reflect menu choice
static void ui_set_joy_devs() {
  if (port_1_menu_item) {
    joydevs[0].device = validated_port_choice(port_1_menu_item);
  }

  if (port_2_menu_item) {
    joydevs[1].device = validated_port_choice(port_2_menu_item);
  }

  if (port_3_menu_item) {
    joydevs[2].device = validated_port_choice(port_3_menu_item);
  }

  if (port_4_menu_item) {
    joydevs[3].device = validated_port_choice(port_4_menu_item);
  }

  for (int i = 5; i <= MAX_JOY_PORTS; i++) {
    if (port_v8_menu_item[i - 5]) {
      joydevs[i - 1].device = validated_port_choice(port_v8_menu_item[i - 5]);
    }
  }
}





static struct menu_item *menu_scala_item;
static struct menu_item *menu_righe_item;

static void menu_scala_cambiata(struct menu_item *item) {
  if (!ui_set_menu_scale_percent(item->value)) {
    item->value = ui_get_menu_scale_percent();
  }
}

static void menu_righe_cambiate(struct menu_item *item) {
  if (!ui_set_menu_row_gap(item->value)) {
    item->value = ui_get_menu_row_gap();
  }
}



































































static struct menu_item *invio_coda_item;

static void invio_coda_allinea(void) {
  int i;
  if (invio_coda_item == NULL) {
    return;
  }
  for (i = 0; i < invio_coda_item->num_choices; i++) {
    if (invio_coda_item->choice_ints[i] == ui_get_browser_tail_delay()) {
      invio_coda_item->value = i;
    }
  }
}

static void invio_coda_cambiato(struct menu_item *item) {
  if (item->value >= 0 && item->value < item->num_choices) {
    ui_set_browser_tail_delay(item->choice_ints[item->value]);
  }
}




struct scelta_di_fabbrica {
  struct menu_item *voce;
  int valore;
};
static struct scelta_di_fabbrica *scelte_fab;
static int scelte_fab_n, scelte_fab_max;

static void scelte_segna(struct menu_item *v) {
  for (; v != NULL; v = v->next) {
    if (v->type == MULTIPLE_CHOICE || v->type == TOGGLE || v->type == CHECKBOX) {
      if (scelte_fab_n == scelte_fab_max) {
        struct scelta_di_fabbrica *p = realloc(scelte_fab, (scelte_fab_max + 256) * sizeof(*p));
        if (p == NULL) {
          return;
        }
        scelte_fab = p;
        scelte_fab_max += 256;
      }
      scelte_fab[scelte_fab_n].voce = v;
      scelte_fab[scelte_fab_n].valore = v->value;
      scelte_fab_n++;
    }
    if (v->first_child != NULL) {
      scelte_segna(v->first_child);
    }
  }
}

static void scelte_controlla(void) {
  int i;
  for (i = 0; i < scelte_fab_n; i++) {
    struct menu_item *v = scelte_fab[i].voce;
    const int letto = v->value;
    if (v->type != MULTIPLE_CHOICE) {
      v->value = v->value ? 1 : 0;
    } else if (v->num_choices > 0 && (v->value < 0 || v->value >= v->num_choices)) {
      v->value = scelte_fab[i].valore >= 0 && scelte_fab[i].valore < v->num_choices ? scelte_fab[i].valore : 0;
    }
    if (v->value != letto) {
      printf("[IMPOST] %s: %d non c'e', resta %d\n", v->name, letto, v->value);
    }
  }
  free(scelte_fab);
  scelte_fab = NULL;
  scelte_fab_n = scelte_fab_max = 0;
}




static int c64u_rete_sua = 0;
static void c64u_rete_dal_c64(void) {
  char riga[256], *nome, *valore;
  FILE *fp;

  if ((!emux_c64u && !emux_max_machine()) || c64u_rete_sua || network_device_item == NULL || (fp = fopen("/settings.txt", "r")) == NULL) {
    return;
  }
  while (fgets(riga, sizeof(riga), fp) != NULL) {
    get_key_and_value(riga, &nome, &valore);
    if (nome == NULL || valore == NULL || valore[0] == '\0') {
      continue;
    }
    if (strcmp(nome, "network_device") == 0) {
      const int v = atoi(valore);
      if (v >= 0 && v < network_device_item->num_choices) {
        network_device_item->value = v;
        saved_network_device = v;
      }
    } else if (strcmp(nome, "network_address_mode") == 0 && network_address_mode_item != NULL) {
      network_address_mode_item->value = atoi(valore) == 1 ? 1 : 0;
    } else {
      for (int i = 0; i < 4; i++) {
        struct menu_item *campo = network_static_item[i];
        if (campo != NULL && strcmp(nome, network_static_keys[i]) == 0) {
          snprintf(campo->str_value, campo->max_length + 1, "%s", valore);
          campo->value = strlen(campo->str_value);
        }
      }
    }
  }
  fclose(fp);
  printf("[C64U] la rete e' quella del C64 (/settings.txt): %d\n", network_device_item->value);
}

static int load_settings() {

  int tmp_value;


  int porte_lette = 0;
  int porte_vere = 0;


  int s_filtri_letti = 0;
  const bmx_wic64_config wic64_di_serie = BMX_WIC64_CONFIG_DEFAULT;
  wic64_config = wic64_di_serie;




  if (drive_sounds_item != NULL) {
    emux_get_int(Setting_DriveSoundEmulation, &drive_sounds_item->value);
    emux_get_int(Setting_DriveSoundEmulationVolume, &drive_sounds_vol_item->value);
  }
  if (tape_sounds_item != NULL) {
    emux_get_int(Setting_TapeSoundEmulation, &tape_sounds_item->value);
    emux_get_int(Setting_TapeSoundEmulationVolume,
                 &tape_sounds_vol_item->value);
  }

  brightness_item[0]->value = emux_get_color_brightness(0);
  contrast_item[0]->value = emux_get_color_contrast(0);
  gamma_item[0]->value = emux_get_color_gamma(0);
  tint_item[0]->value = emux_get_color_tint(0);
  saturation_item[0]->value = emux_get_color_saturation(0);

  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
    brightness_item[1]->value = emux_get_color_brightness(1);
    contrast_item[1]->value = emux_get_color_contrast(1);
    gamma_item[1]->value = emux_get_color_gamma(1);
    tint_item[1]->value = emux_get_color_tint(1);
    saturation_item[1]->value = emux_get_color_saturation(1);
    emux_get_int(Setting_C128ColumnKey, &c40_80_column_item->value);
  }

  // Default pot values for buttons


  pot_x_high_value = 255;
  pot_x_low_value = 0;
  pot_y_high_value = 255;
  pot_y_low_value = 0;

  FILE *fp;
  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C64:

    fp = fopen(impostazioni_c64(), "r");
    break;
  case BMC64_MACHINE_CLASS_SCPU64:
    fp = fopen("/settings-scpu64.txt", "r");
    break;
  case BMC64_MACHINE_CLASS_C64DTV:
    fp = fopen("/settings-c64dtv.txt", "r");
    break;
  case BMC64_MACHINE_CLASS_C128:
    fp = fopen("/settings-c128.txt", "r");
    break;
  case BMC64_MACHINE_CLASS_VIC20:
    fp = fopen("/settings-vic20.txt", "r");
    break;
  case BMC64_MACHINE_CLASS_PLUS4:
    fp = fopen("/settings-plus4.txt", "r");
    break;
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    fp = fopen("/settings-plus4emu.txt", "r");
    break;
  case BMC64_MACHINE_CLASS_PET:
    fp = fopen("/settings-pet.txt", "r");
    break;
  default:
    printf("ERROR: Unhandled machine\n");
    return 0;
  }
  if (emux_mega65) {
    if (fp != NULL) {
      fclose(fp);
    }
    fp = fopen("/settings-mega65.txt", "r");
  }
  if (emux_c64u) {
    if (fp != NULL) {
      fclose(fp);
    }
    fp = fopen("/settings-c64u.txt", "r");
    printf("%s (%s)\n", emux_c64u_firma, fp != NULL ? "lette" : "non c'e' ancora");
  }

  if (wifi_ssid_item != NULL) {
    load_wifi_settings();
  }

  if (fp == NULL) {

    int zeri[MAX_USB_DEVICES] = {0};
    menu_usb_mapping_finish_load(zeri, zeri, zeri);
    return 0;
  }

  char name_value[640];
  size_t len;
  int value;
  int usb_btn_i[MAX_USB_DEVICES];
  memset(usb_btn_i, 0, sizeof(usb_btn_i));


  int usb_modo_letto[MAX_USB_DEVICES] = {0};
  int usb_modo[MAX_USB_DEVICES] = {0};
  int usb_mappa_letta[MAX_USB_DEVICES] = {0};

  scelte_segna(menu_radice != NULL ? menu_radice->first_child : NULL);
  while (1) {

    if (fgets(name_value, sizeof(name_value), fp) == NULL) break;

    char *name;
    char *value_str;
    get_key_and_value(name_value, &name, &value_str);
    if (name && value_str && value_str[0] == '\0' && strcmp(name, "ntp_server") == 0 && ntp_server_item != NULL) {
       ntp_server_item->str_value[0] = '\0';
       ntp_server_item->value = 0;
       continue;
    }
    if (name && value_str && value_str[0] == '\0' && strcmp(name, "c64u_reu_image") == 0) {
       c64u_596_chiave(name, value_str, 0);
       continue;
    }
    if (!name || !value_str ||
       strlen(name) == 0 ||
          strlen(value_str) == 0) {
       continue;
    }

    value = atoi(value_str);

    if (emux_handle_loaded_setting(name, value_str, value)) {
       continue;
    }



    if (!emux_c64u && strncmp(name, "c64u_", 5) == 0) {
      printf("[C64U] '%s' ignorata: e' del kernel del C64 Ultimate\n", name);
      continue;
    }

    if (strcmp(name, "c64u_audio") == 0) {
      c64u_audio = value ? 1 : 0;
      if (c64u_audio_voce != NULL) {
        c64u_audio_voce->value = c64u_audio;
      }
      continue;
    }

    if (strcmp(name, "c64u_uci_name") == 0) {
      c64u_uci_nome_applica(value == 1);
      continue;
    }
    if (strcmp(name, "c64_uci") == 0) {
      c64_uci = value ? 1 : 0;
      continue;
    }
    if (strcmp(name, "c64u_uci") == 0) {
      c64u_uci = value ? 1 : 0;
      if (c64u_uci_voce != NULL) {
        c64u_uci_voce->value = c64u_uci;
      }
      continue;
    }

    if (strncmp(name, "c64u_vol_", 9) == 0) {
      int n;
      for (n = 0; n < 4; n++) {
        if (strcmp(name, c64u_vol_chiavi[n]) == 0) {
          snprintf(c64u_vol[n], sizeof(c64u_vol[n]), "%s", value_str);
        }
      }
      continue;
    }

    if (c64u_sid_chiave(name, value)) {
      continue;
    }
    if (c64u_net_chiave(name, value_str, value)) {
      continue;
    }
    if (c64u_596_chiave(name, value_str, value)) {
      continue;
    }

    if (strcmp(name, "c64u_mhz") == 0) {
      if (emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_turbo_imposta != NULL) {
        c64u_applica(value);
      }
      continue;
    }

    if (strcmp(name, "c64u_supercpu_detect") == 0) {
      if (emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_turbo_scpu != NULL) {
        c64u_scpu_applica(value);
      }
      continue;
    }


    if (strcmp(name, "c64u_turbo_control") == 0) {
      if (emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_turbo_controllo != NULL) {
        c64u_controllo_letto = 1;
        c64u_controllo_applica(value);
      }
      continue;
    }
    if (strcmp(name, "c64u_registri") == 0) {
      if (emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_turbo_controllo != NULL && !c64u_controllo_letto) {
        c64u_controllo_applica(value ? 2 : 1);
      }
      continue;
    }
    if (strcmp(name, "c64u_badline") == 0) {
      if (emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_turbo_badline != NULL) {
        c64u_badline_applica(value);
      }
      continue;
    }

    if (strcmp(name, "c64u_fw_file") == 0) {
      if (emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_ponte_scegli != NULL) {
        snprintf(c64u_fw_file, sizeof(c64u_fw_file), "%s", value_str);
        c64u_ponte_scegli(c64u_fw_file);
        c64u_fw_file_voce();
      }
      continue;
    }

    if (strcmp(name, "c64u_firmware") == 0) {
      if (emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_ponte_accendi != NULL) {
        c64u_firmware_applica(value);
      }
      continue;
    }

    if (strcmp(name, "c64u_palette") == 0) {
      snprintf(c64u_vpl_file, sizeof(c64u_vpl_file), "%s", value_str);
      c64u_vpl_voce_valore();
      continue;
    }

    if (strcmp(name, "vic20_mem_from_name") == 0) {
      struct menu_item *m = menu_radice != NULL ?
          ui_find_item_by_id(menu_radice->first_child, MENU_VIC20_MEMORY_FROM_NAME) : NULL;
      if (m != NULL) {
        m->value = value ? 1 : 0;
      }
      continue;
    }

    if (strcmp(name, "p4e_ports") == 0) {
      porte_vere = value;
      continue;
    }
    if (port_1_menu_item && strcmp(name, "port_1") == 0) {
      port_1_menu_item->value = value;
      porte_lette = 1;
    } else if (port_2_menu_item && strcmp(name, "port_2") == 0) {
      port_2_menu_item->value = value;
      porte_lette = 1;
    } else if (port_3_menu_item && strcmp(name, "port_3") == 0) {
      port_3_menu_item->value = value;
    } else if (port_4_menu_item && strcmp(name, "port_4") == 0) {
      port_4_menu_item->value = value;
    } else if (strncmp(name, "port_", 5) == 0 && atoi(name + 5) >= 5 &&
               atoi(name + 5) <= MAX_JOY_PORTS) {
      if (port_v8_menu_item[atoi(name + 5) - 5]) {
        port_v8_menu_item[atoi(name + 5) - 5]->value = value;
      }
    } else if (strcmp(name, "default_disk_image") == 0) {

      default_disk_set_image(value_str);
    } else if (strcmp(name, "default_disk_drive") == 0) {
      default_disk_set_drive(value);
    } else if (strncmp(name, "keep_disk_", 10) == 0 && atoi(name + 10) >= 8 && atoi(name + 10) <= 11) {

      disco_tenuto_si[atoi(name + 10) - 8] = value ? 1 : 0;
      if (disco_tenuto_item[atoi(name + 10) - 8] != NULL) {
        disco_tenuto_item[atoi(name + 10) - 8]->value = value ? 1 : 0;
      }
    } else if (strncmp(name, "kept_disk_", 10) == 0 && atoi(name + 10) >= 8 && atoi(name + 10) <= 11) {

      snprintf(disco_tenuto[atoi(name + 10) - 8], MAX_STR_VAL_LEN, "%s", value_str);
    } else if (spinner_sens_item && strcmp(name, "spinner_sensitivity") == 0) {
      if (value >= 0 && value < spinner_sens_item->num_choices) {
        spinner_sens_item->value = value;
        emu_spinner_set_sensitivity(spinner_sens_item->choice_ints[value]);
      }
    } else if (strcmp(name, "autofire_1") == 0 ||
               strcmp(name, "autofire_2") == 0) {

      int p = name[9] - '1';
      if (autofire_item[p] != NULL && value >= 0 && value <= 2) {
        autofire_item[p]->value = value;
        emux_set_autofire(p + 1, value);
      }
    } else if (palette_item[0] != NULL && strcmp(name, "palette") == 0) {





      palette_item[0]->value = value;
      if (value >= palette_item[0]->num_choices) {
         palette_item[0]->value = palette_item[0]->num_choices - 1;
      }
    } else if (palette_item[1] != NULL && strcmp(name, "palette2") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      palette_item[1]->value = value;
      if (value >= palette_item[1]->num_choices) {
         palette_item[1]->value = palette_item[1]->num_choices - 1;
      }
    } else if (strcmp(name, "alt_f12") == 0) {
      // Old. Equivalent to cf7 = Menu
      hotkey_item[tasto_rapido_indice(MENU_HOTKEY_CF7)]->value =
          HOTKEY_CHOICE_MENU;
    } else if (strcmp(name, "overlay") == 0) { // legacy name
      statusbar_item->value = value;
    } else if (strcmp(name, "overlay_padding") == 0) { // legacy name
      statusbar_padding_item->value = value;
    } else if (strcmp(name, "overlay_info") == 0) {
      statusbar_info_item->value = value;
    } else if (strcmp(name, "overclock") == 0) {



    } else if (strcmp(name, "vkbd_trans") == 0) {
      vkbd_transparency_item->value = value;
    } else if (strcmp(name, "tapereset") == 0) {
      if (tape_reset_with_machine_item != NULL) {
        tape_reset_with_machine_item->value = value;
      }
    } else if (strcmp(name, "pot_x_high") == 0) {
      pot_x_high_value = value;
    } else if (strcmp(name, "pot_x_low") == 0) {
      pot_x_low_value = value;
    } else if (strcmp(name, "pot_y_high") == 0) {
      pot_y_high_value = value;
    } else if (strcmp(name, "pot_y_low") == 0) {
      pot_y_low_value = value;
    } else if (tasto_rapido_da_chiave(name) >= 0) {


      struct menu_item *t_r = hotkey_item[tasto_rapido_da_chiave(name)];
      t_r->value = (value >= 0 && value < t_r->num_choices) ? value
                                                          : HOTKEY_CHOICE_NONE;
    } else if (strcmp(name, "menu_scale") == 0) {

      if (ui_set_menu_scale_percent(value)) {
        menu_scala_item->value = value;
      }
    } else if (strcmp(name, "menu_row_gap") == 0) {
      if (ui_set_menu_row_gap(value)) {
        menu_righe_item->value = value;
      }
    } else if (strcmp(name, "browser_tail_delay") == 0) {
      ui_set_browser_tail_delay(value);
      invio_coda_allinea();
    } else if (strcmp(name, "menu_mouse") == 0) {
      menu_mouse_item->value = value ? 1 : 0;
      ui_set_menu_mouse_enabled(menu_mouse_item->value);
    } else if (quick_access_setting_slot(name) >= 0) {

      int quick_slot = quick_access_setting_slot(name);
      int quick_id;
      struct menu_item *target = NULL;
      if (menu_quick_access_id_from_name(value_str, &quick_id)) {
        target = menu_quick_access_find(ui_menu_root(), quick_id,
                                        MENU_SUB_NONE, 0);
      }
      if (target != NULL) {
        menu_quick_access_set(&quick_access_state, quick_slot, quick_id,
                              MENU_SUB_NONE);
      }
    } else if (strcmp(name, "reset_confirm") == 0) {
      reset_confirm_item->value = value;
    } else if (strcmp(name, "screenshot_stage") == 0) {

      screenshot_stage_item->value =
          value >= SCREENSHOT_EMULATOR && value <= SCREENSHOT_SCREEN
              ? value : SCREENSHOT_CRT;
    } else if (strcmp(name, "screenshot_width") == 0) {
      screenshot_size_item->choice_ints[0] = value > 0 ? value : 0;
      screenshot_size_item->value = 0;
      screenshot_refresh_sizes();
    } else if (strcmp(name, "screenshot_format") == 0) {
      screenshot_format_item->value = value == SCREENSHOT_FORMAT_PPM
                                          ? SCREENSHOT_FORMAT_PPM
                                          : SCREENSHOT_FORMAT_PNG;
    } else if (strcmp(name, "drive_flush") == 0) {
      if (drive_flush_item != NULL && value >= 0 &&
          value < drive_flush_item->num_choices) {
        drive_flush_item->value = value;
      }
    } else if (strcmp(name, "scaling_interp") == 0) {

      for (int k = 0; k < scaling_interp_item->num_choices; k++) {
        if (scaling_interp_item->choice_ints[k] == value) {
          scaling_interp_item->value = k;
        }
      }
    } else if (strcmp(name, "pixel_filter") == 0) {

      if (pixel_filter_item != NULL && value >= 0 &&
          value < pixel_filter_item->num_choices) {
        pixel_filter_item->value = value;
      }
    } else if (strcmp(name, "gpio_config") == 0) {
      // We save/restore the choice int and map back to
      // the value as index into the choices for this
      // param.
      switch(value) {
        case GPIO_CONFIG_NAV_JOY:
           gpio_config_item->value = 1;
           break;
        case GPIO_CONFIG_KYB_JOY:
           gpio_config_item->value = 2;
           break;
        case GPIO_CONFIG_WAVESHARE:
           gpio_config_item->value = 3;
           break;
        case GPIO_CONFIG_USERPORT:
           gpio_config_item->value = 4;
           break;
        case GPIO_CONFIG_CUSTOM:
           gpio_config_item->value = 5;
           break;
        default:
           // Disabled
           gpio_config_item->value = 0;
           break;
      }

      // Force disabled if kernel options says so.
      if (!circle_gpio_enabled()) {
         gpio_config_item->value = 0;
      }

      // Make sure pins are configured properly after load
      circle_reset_gpio(emu_get_gpio_config());
    } else if (network_device_item != NULL &&
               strcmp(name, "network_device") == 0) {
      if (value >= 0 && value < network_device_item->num_choices) {
        network_device_item->value = value;
        saved_network_device = value;
        if (value > 0) {
          c64u_rete_sua = 1;
        }
      }
    } else if (strcmp(name, "network_own") == 0) {
      c64u_rete_sua = value ? 1 : c64u_rete_sua;
    } else if (network_modem_address_item != NULL &&
               strcmp(name, "network_modem_address") == 0) {
      if (value >= 0 && value < network_modem_address_item->num_choices &&
          circle_set_acia_network_address(acia_network_addresses[value])) {
        network_modem_address_item->value = value;
      }
    } else if (network_modem_item != NULL &&
               strcmp(name, "network_modem") == 0) {
      network_modem_item->value = value == 1 ? 1 : 0;
      circle_set_acia_network_enabled(network_modem_item->value);
    } else if (network_modem_baud_item != NULL &&
               strcmp(name, "network_modem_baud") == 0) {
      if (circle_set_network_modem_baud(
              network_modem_bauds[network_modem_baud_index(value)])) {
        network_modem_baud_item->value = network_modem_baud_index(value);
      }
    } else if (timezone_offset_item != NULL &&
               strcmp(name, "timezone_offset_minutes") == 0) {
      timezone_offset_item->value = timezone_offset_index(value);
    } else if (timezone_dst_item != NULL &&
               strcmp(name, "timezone_dst") == 0) {
      if (value >= 0 && value <= 2) {
        timezone_dst_item->value = value;
      }
    } else if (strcmp(name, "radio_city") == 0) {

      snprintf(radio_citta, sizeof(radio_citta), "%s", value_str);
      if (radio_citta_item != NULL) {
        ntp_copia_testo(radio_citta_item, radio_citta);
      }
      if (meteo_citta_item != NULL) {
        ntp_copia_testo(meteo_citta_item, radio_citta);
      }
      radio_sid_metti_citta(radio_citta);
    } else if (ntp_enabled_item != NULL && strcmp(name, "ntp_enabled") == 0) {

      ntp_enabled_item->value = value ? 1 : 0;
    } else if (ntp_server_item != NULL && strcmp(name, "ntp_server") == 0) {
      ntp_copia_testo(ntp_server_item, value_str);
    } else if (ntp_fallback_item != NULL &&
               strcmp(name, "ntp_fallback") == 0) {
      ntp_copia_testo(ntp_fallback_item, value_str);
    } else if (ntp_interval_item != NULL &&
               strcmp(name, "ntp_interval_min") == 0) {
      for (int k = 0; k < ntp_interval_item->num_choices; k++) {
        if (ntp_interval_item->choice_ints[k] == value) {
          ntp_interval_item->value = k;
        }
      }
    } else if (strncmp(name, "wic64", 5) == 0) {
      wic64_leggi(name, value_str);
    } else if (smb_password_item != NULL &&
               strcmp(name, "smb_password") == 0) {
      int n = 0;
      while (value_str[n] != '\0' && value_str[n] != '\n' &&
             value_str[n] != '\r' && n < smb_password_item->max_length) {
        smb_password_item->str_value[n] = value_str[n];
        n++;
      }
      smb_password_item->str_value[n] = '\0';
      smb_password_item->value = n;
    } else if (network_address_mode_item != NULL &&
               strcmp(name, "network_address_mode") == 0) {
      network_address_mode_item->value = value == 1 ? 1 : 0;
    } else if (network_address_mode_item != NULL &&
               strncmp(name, "network_", 8) == 0 &&
               (strcmp(name, "network_ip") == 0 ||
                strcmp(name, "network_netmask") == 0 ||
                strcmp(name, "network_gateway") == 0 ||
                strcmp(name, "network_dns") == 0)) {
      for (int i = 0; i < 4; i++) {
        struct menu_item *campo = network_static_item[i];
        if (campo != NULL && strcmp(name, network_static_keys[i]) == 0) {
          int n = 0;
          while (value_str[n] != '\0' && value_str[n] != '\n' &&
                 value_str[n] != '\r' && value_str[n] != ' ' &&
                 n < campo->max_length) {
            campo->str_value[n] = value_str[n];
            n++;
          }
          campo->str_value[n] = '\0';
          campo->value = n;
        }
      }
    } else if (strcmp(name, "autostart_prg_mode") == 0) {



      if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU && !emux_c64u &&
          (value == BMX_AUTOSTART_PRG_RAM || value == BMX_AUTOSTART_PRG_DISK)) {
        emux_set_int(Setting_AutostartPrgMode, value);
      }
    } else if (emux_c64u && strcmp(name, "c64u_prg_loading") == 0) {
      if (value == BMX_AUTOSTART_PRG_RAM || value == BMX_AUTOSTART_PRG_DISK) {
        emux_set_int(Setting_AutostartPrgMode, value);
      }
    } else if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU && strncmp(name, "drive_type_", 11) == 0) {

    } else if (strcmp(name, "drive_type_8") == 0) {
      emux_set_int_1(Setting_DriveNType, value, 8);
    } else if (strcmp(name, "drive_type_9") == 0) {
      emux_set_int_1(Setting_DriveNType, value, 9);
    } else if (strcmp(name, "drive_type_10") == 0) {
      emux_set_int_1(Setting_DriveNType, value, 10);
    } else if (strcmp(name, "drive_type_11") == 0) {
      emux_set_int_1(Setting_DriveNType, value, 11);
    } else if (strcmp(name, "real_drive_fast") == 0) {


      if (realdrive_veloce_item != NULL) {
        realdrive_veloce_item->value = value ? 1 : 0;
        emux_set_real_drive_veloce(realdrive_veloce_item->value);
      }
    } else if (strcmp(name, "real_drive_pause") == 0) {
      if (realdrive_respiro_item != NULL) {
        int b;
        for (b = 0; b < REALDRIVE_RESPIRI_NUM; b++) {
          if (realdrive_respiri[b] == value) {
            realdrive_respiro_item->value = b;
            emux_set_real_drive_respiro(value);
            break;
          }
        }
      }
    } else if (strcmp(name, "sid_tune_length") == 0) {

      if (sid_durata_item != NULL && value >= 0 && value <= 4) {
        sid_durata_item->value = value;
      }
    } else if (strcmp(name, "sid_preload") == 0) {

      if (sid_preload_item != NULL && (value == 0 || value == 1)) {
        sid_preload_item->value = value;
      }
    } else if (strcmp(name, "sid_preload_folder") == 0) {

      if (sid_preload_tutta_item != NULL && (value == 0 || value == 1)) {
        sid_preload_tutta_item->value = value;
      }
    } else if (strncmp(name, "sid_show_", 9) == 0) {

      int i;

      for (i = 0; i < SID_MOSTRA; i++) {
        if (strcmp(name, sid_mostra_voci[i].salvata) == 0 && sid_mostra_item[i] != NULL && (value == 0 || value == 1)) {
          sid_mostra_item[i]->value = value;
          sid_mostra_cambiata(sid_mostra_item[i]);
        }
      }
    } else if (strcmp(name, "caps_led") == 0) {

      if (caps_led_item != NULL && value >= 0 && value <= 2) {
        caps_led_item->value = value;
      }
    } else if (strcmp(name, "real_drive_log") == 0) {
      if (realdrive_log_item != NULL) {
        realdrive_log_item->value = value ? 1 : 0;
      }
    } else if (strcmp(name, "real_drive_commodore") == 0) {






      if (realdrive_commodore_item != NULL && value &&
          drive_commodore_cmdline < 0) {
        drive_commodore_da_settings = 1;
      }
    } else if (strncmp(name, "real_drive_", 11) == 0) {
      int u = atoi(name + 11);


      if (u >= 8 && u <= 11 && !emux_mega65) {
        real_drive_wanted[u - 8] = value;
      }
    } else if (strcmp(name, "keyset_1_up") == 0) {
      keyset_codes[0][KEYSET_UP] = value;
    } else if (strcmp(name, "keyset_1_down") == 0) {
      keyset_codes[0][KEYSET_DOWN] = value;
    } else if (strcmp(name, "keyset_1_left") == 0) {
      keyset_codes[0][KEYSET_LEFT] = value;
    } else if (strcmp(name, "keyset_1_right") == 0) {
      keyset_codes[0][KEYSET_RIGHT] = value;
    } else if (strcmp(name, "keyset_1_fire") == 0) {
      keyset_codes[0][KEYSET_FIRE] = value;
    } else if (strcmp(name, "keyset_1_potx") == 0) {
      keyset_codes[0][KEYSET_POTX] = value;
    } else if (strcmp(name, "keyset_1_poty") == 0) {
      keyset_codes[0][KEYSET_POTY] = value;
    } else if (strcmp(name, "keyset_2_up") == 0) {
      keyset_codes[1][KEYSET_UP] = value;
    } else if (strcmp(name, "keyset_2_down") == 0) {
      keyset_codes[1][KEYSET_DOWN] = value;
    } else if (strcmp(name, "keyset_2_left") == 0) {
      keyset_codes[1][KEYSET_LEFT] = value;
    } else if (strcmp(name, "keyset_2_right") == 0) {
      keyset_codes[1][KEYSET_RIGHT] = value;
    } else if (strcmp(name, "keyset_2_fire") == 0) {
      keyset_codes[1][KEYSET_FIRE] = value;
    } else if (strcmp(name, "keyset_2_potx") == 0) {
      keyset_codes[1][KEYSET_POTX] = value;
    } else if (strcmp(name, "keyset_2_poty") == 0) {
      keyset_codes[1][KEYSET_POTY] = value;
    } else if (strcmp(name, "key_binding_1") == 0) {
      key_bindings[0] = value;
    } else if (strcmp(name, "key_binding_2") == 0) {
      key_bindings[1] = value;
    } else if (strcmp(name, "key_binding_3") == 0) {
      key_bindings[2] = value;
    } else if (strcmp(name, "key_binding_4") == 0) {
      key_bindings[3] = value;
    } else if (strcmp(name, "key_binding_5") == 0) {
      key_bindings[4] = value;
    } else if (strcmp(name, "key_binding_6") == 0) {
      key_bindings[5] = value;
    } else if (strcmp(name, "h_center_0") == 0) {
      h_center_item[0]->value = value;
    } else if (strcmp(name, "v_center_0") == 0) {
      v_center_item[0]->value = value;
    } else if (strcmp(name, "h_border_trim_0") == 0) {
      // LEGACY NAME : menu value = max_border_w * value / 100.
      h_border_item[0]->value =
         h_border_item[0]->max * (1.0d - (value / 100.0d));
      // If this exists, we're going to default use_scaling_params to
      // 0 so we don't clobber user settings. This will never happen
      // again after the user saves at least once.
      use_scaling_params_item[0]->value = 0;
    } else if (strcmp(name, "v_border_trim_0") == 0) {
      // LEGACY NAME : menu value = max_border_h * value / 100.
      v_border_item[0]->value =
         v_border_item[0]->max * (1.0d - (value / 100.0d));
      // If this exists, we're going to default use_scaling_params to
      // 0 so we don't clobber user settings. This will never happen
      // again after the user saves at least once.
      use_scaling_params_item[0]->value = 0;
    } else if (strcmp(name, "aspect_0") == 0) {
      // LEGACY NAME : aspect * 10 = h_stretch
      h_stretch_item[0]->value = value * 10;
    } else if (strcmp(name, "h_border_0") == 0) {
      h_border_item[0]->value = value;
    } else if (strcmp(name, "v_border_0") == 0) {
      v_border_item[0]->value = value;
    } else if (strcmp(name, "h_stretch_0") == 0) {
      h_stretch_item[0]->value = value;
    } else if (strcmp(name, "v_stretch_0") == 0) {
      v_stretch_item[0]->value = value;
    } else if (geo_comp_legge(name, value)) {

    } else if (strcmp(name, "h_center_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      h_center_item[1]->value = value;
    } else if (strcmp(name, "v_center_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      v_center_item[1]->value = value;
    } else if (strcmp(name, "h_border_trim_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      // LEGACY NAME : menu value = max_border_w * value / 100.
      h_border_item[1]->value = h_border_item[1]->max * (1.0d - (value / 100.0d));
      // If this exists, we're going to default use_scaling_params to
      // 0 so we don't clobber user settings. This will never happen
      // again after the user saves at least once.
      use_scaling_params_item[1]->value = 0;
    } else if (strcmp(name, "v_border_trim_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      // LEGACY NAME : menu value = max_border_h * value / 100.
      v_border_item[1]->value = v_border_item[1]->max * (1.0d - (value / 100.0d));
      // If this exists, we're going to default use_scaling_params to
      // 0 so we don't clobber user settings. This will never happen
      // again after the user saves at least once.
      use_scaling_params_item[1]->value = 0;
    } else if (strcmp(name, "aspect_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      // LEGACY NAME : aspect * 10 = h_stretch
      h_stretch_item[1]->value = value * 10;
    } else if (strcmp(name, "h_border_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      h_border_item[1]->value = value;
    } else if (strcmp(name, "v_border_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      v_border_item[1]->value = value;
    } else if (strcmp(name, "h_stretch_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      h_stretch_item[1]->value = value;
    } else if (strcmp(name, "v_stretch_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      v_stretch_item[1]->value = value;
    } else if (strcmp(name, "second_hdmi") == 0 &&
               emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      if (secondo_hdmi_item != NULL) {
         secondo_hdmi_item->value = value ? 1 : 0;
         due_hdmi_nel_giro();
      }
    } else if (strcmp(name, "active_display") == 0 &&
               emux_machine_class == BMC64_MACHINE_CLASS_C128) {



      if (value >= 0 && value < active_display_item->num_choices) {
         active_display_item->value = value;
      }
    } else if (strcmp(name, "pip_location") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      if (value >= 0 && value < pip_location_item->num_choices) {
         pip_location_item->value = value;
      }
    } else if (strcmp(name, "pip_swapped") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      pip_swapped_item->value = value ? 1 : 0;
    } else if (strcmp(name, "volume") == 0) {
      volume_item->value = value;
    } else if (strcmp(name, "dir_convention") == 0) {
      dir_convention_item->value = value;
    } else if (strcmp(name, "use_int_scaling_0") == 0) {
      use_scaling_params_item[0]->value = value;
    } else if (strcmp(name, "v_border_manual") == 0) {
      c64u_righe_a_mano = emux_c64u && value != 0;
    } else if (strcmp(name, "use_int_scaling_1") == 0 && emux_machine_class == BMC64_MACHINE_CLASS_C128) {
      use_scaling_params_item[1]->value = value;
    } else if (strcmp(name, "crt_preset") == 0) {

      snprintf(s_crt_saved_name, sizeof(s_crt_saved_name), "%s", value_str);
      s_crt_saved_name_letto = 1;
    } else if (strcmp(name, "s_curvature") == 0) {
      s_curvature_item->value = value;
    } else if (strcmp(name, "s_curvature_x") == 0) {
      s_curvature_x_item->value = value;
    } else if (strcmp(name, "s_curvature_y") == 0) {
      s_curvature_y_item->value = value;
    } else if (strcmp(name, "s_skew_x") == 0) {
      s_skew_x_item->value = value;
    } else if (strcmp(name, "s_skew_y") == 0) {
      s_skew_y_item->value = value;
    } else if (strcmp(name, "s_trapezoid") == 0) {
      s_trapezoid_item->value = value;
    } else if (strcmp(name, "s_rotation") == 0) {
      s_rotation_item->value = value;
    } else if (strcmp(name, "s_overscan") == 0) {
      s_overscan_item->value = value;
    } else if (strcmp(name, "s_convergence") == 0) {
      s_convergence_item->value = value;
    } else if (strcmp(name, "s_red_offset_x") == 0) {
      s_red_offset_x_item->value = value;
    } else if (strcmp(name, "s_red_offset_y") == 0) {
      s_red_offset_y_item->value = value;
    } else if (strcmp(name, "s_blue_offset_x") == 0) {
      s_blue_offset_x_item->value = value;
    } else if (strcmp(name, "s_blue_offset_y") == 0) {
      s_blue_offset_y_item->value = value;
    } else if (strcmp(name, "s_convergence_radial_strength") == 0) {
      s_convergence_radial_strength_item->value = value;
    } else if (strcmp(name, "s_horizontal_filtering") == 0) {
      s_horizontal_filtering_item->value = value;
      s_filtri_letti = 1;
    } else if (strcmp(name, "s_sigma_x") == 0) {
      s_sigma_x_item->value = value;
      s_filtri_letti = 1;
    } else if (strcmp(name, "s_edge_blur") == 0) {
      s_edge_blur_item->value = value;
    } else if (strcmp(name, "s_edge_blur_strength") == 0) {
      s_edge_blur_strength_item->value = value;
    } else if (strcmp(name, "s_edge_blur_radius") == 0) {
      s_edge_blur_radius_item->value = value;
    } else if (strcmp(name, "s_sharper") == 0) {


      if (!s_filtri_letti) {
        s_horizontal_filtering_item->value = 1;
        s_sigma_x_item->value = value ? 20 : 50;
      }
    } else if (strcmp(name, "s_mask") == 0) {
      s_mask_enable_item->value = value != 0;
      if (value > 0) {
        s_mask_item->value = value - 1;
      }
    } else if (strcmp(name, "s_mask_enable") == 0) {
      s_mask_enable_item->value = value;
    } else if (strcmp(name, "s_mask_type") == 0) {
      s_mask_item->value = value;
    } else if (strcmp(name, "s_mask_brightness") == 0) {
      s_mask_brightness_item->value = value;
    } else if (strcmp(name, "s_scanlines") == 0) {
      s_scanlines_item->value = value;
    } else if (strcmp(name, "s_multisample") == 0) {
      s_multisample_item->value = value;
    } else if (strcmp(name, "s_scanline_weight") == 0) {
      s_scanline_weight_item->value = value;
    } else if (strcmp(name, "s_scanline_gap_brightness") == 0) {
      s_scanline_gap_brightness_item->value = value;
    } else if (strcmp(name, "s_bloom") == 0) {
      s_bloom_item->value = value;
    } else if (strcmp(name, "s_bloom_factor") == 0) {
      s_bloom_factor_item->value = value;
    } else if (strcmp(name, "s_vignette") == 0) {
      s_vignette_item->value = value;
    } else if (strcmp(name, "s_vignette_strength") == 0) {
      s_vignette_strength_item->value = value;
    } else if (strcmp(name, "s_vignette_scale") == 0) {
      s_vignette_scale_item->value = value;
    } else if (strcmp(name, "s_vignette_softness") == 0) {
      s_vignette_softness_item->value = value;
    } else if (strcmp(name, "s_uneven_illumination") == 0) {
      s_uneven_illumination_item->value = value;
    } else if (strcmp(name, "s_uneven_illumination_strength") == 0) {
      s_uneven_illumination_strength_item->value = value;
    } else if (strcmp(name, "s_uneven_illumination_scale") == 0) {
      s_uneven_illumination_scale_item->value = value;
    } else if (strcmp(name, "s_horizontal_jitter") == 0) {
      s_horizontal_jitter_item->value = value;
    } else if (strcmp(name, "s_horizontal_jitter_strength") == 0) {
      s_horizontal_jitter_strength_item->value = value;
    } else if (strcmp(name, "s_horizontal_jitter_frequency") == 0) {
      s_horizontal_jitter_frequency_item->value = value;
    } else if (strcmp(name, "s_horizontal_jitter_speed") == 0) {
      s_horizontal_jitter_speed_item->value = value;
    } else if (strcmp(name, "s_composite_artifacts") == 0) {
      s_composite_artifacts_item->value = value;
    } else if (strcmp(name, "s_composite_chroma_blur") == 0) {
      s_composite_chroma_blur_item->value = value;
    } else if (strcmp(name, "s_composite_luma_sharpen") == 0) {
      s_composite_luma_sharpen_item->value = value;
    } else if (strcmp(name, "s_composite_color_bleed") == 0) {
      s_composite_color_bleed_item->value = value;
    } else if (strcmp(name, "s_glass_reflection") == 0) {
      s_glass_reflection_item->value = value;
    } else if (strcmp(name, "s_glass_reflection_angle") == 0) {
      s_glass_reflection_angle_item->value = value;
    } else if (strcmp(name, "s_glass_reflection_width") == 0) {
      s_glass_reflection_width_item->value = value;
    } else if (strcmp(name, "s_glass_reflection_position") == 0) {
      s_glass_reflection_position_item->value = value;
    } else if (strcmp(name, "s_rounded_screen_mask") == 0) {
      s_rounded_screen_mask_item->value = value;
    } else if (strcmp(name, "s_rounded_corner_radius") == 0) {
      s_rounded_corner_radius_item->value = value;
    } else if (strcmp(name, "s_rounded_border_softness") == 0) {
      s_rounded_border_softness_item->value = value;
    } else if (strcmp(name, "s_edge_glow") == 0) {
      s_edge_glow_item->value = value;
    } else if (strcmp(name, "s_edge_glow_strength") == 0) {
      s_edge_glow_strength_item->value = value;
    } else if (strcmp(name, "s_edge_glow_width") == 0) {
      s_edge_glow_width_item->value = value;
    } else if (strcmp(name, "s_noise") == 0) {
      s_noise_item->value = value;
    } else if (strcmp(name, "s_luminance_noise") == 0) {
      s_luminance_noise_item->value = value;
    } else if (strcmp(name, "s_chroma_noise") == 0) {
      s_chroma_noise_item->value = value;
    } else if (strcmp(name, "s_noise_speed") == 0) {
      s_noise_speed_item->value = value;
    } else if (strcmp(name, "s_gamma") == 0) {
      s_output_response_item->value = value != 0;
      if (value > 0) {
        s_response_mode_item->value = value == 2 ? 1 : 0;
      }
    } else if (strcmp(name, "s_output_response") == 0) {
      s_output_response_item->value = value;
    } else if (strcmp(name, "s_response_mode") == 0) {
      s_response_mode_item->value = value;
    } else if (strcmp(name, "s_level_mapping") == 0) {
      s_level_mapping_item->value = value;
    } else if (strcmp(name, "s_input_gamma") == 0) {
      s_input_gamma_item->value = value;
    } else if (strcmp(name, "s_output_gamma") == 0) {
      s_output_gamma_item->value = value;
    } else if (strcmp(name, "s_response_saturation") == 0) {
      s_response_saturation_item->value = value;
    } else if (strcmp(name, "s_black_level") == 0) {
      s_black_level_item->value = value;
    } else if (strcmp(name, "s_white_clip") == 0) {
      s_white_clip_item->value = value;
    } else if (strcmp(name, "custom_gpio") == 0) {
      char* token = strtok (value_str, ",");
      if (token != NULL) {
         int pin_index = atoi(token);
         if (pin_index >=0 && pin_index < NUM_GPIO_PINS) {
            token = strtok (NULL, ",");
            unsigned int binding_value = token ? atoi(token) : 0;
            gpio_bindings[pin_index] = binding_value;
         }
      }
    } else {
      for (int k=0; k < MAX_USB_DEVICES; k++) {
       if (strcmp(name, usb_mapping_name[k]) == 0) {
         usb_modo_letto[k] = 1;
         usb_modo[k] = value;
       } else if (strcmp(name, usb_btn_name[k]) == 0) {
         usb_mappa_letta[k] = 1;
         if (value >= NUM_BUTTON_ASSIGNMENTS) {
            value = NUM_BUTTON_ASSIGNMENTS - 1;
         } else if (value < 0) {
            value = 0;
         }
         usb_button_assignments[k][usb_btn_i[k]] = value;
         usb_btn_i[k]++;
         if (usb_btn_i[k] >= MAX_USB_BUTTONS) {
           usb_btn_i[k] = 0;
         }
       } else if (strcmp(name, usb_pref_name[k]) == 0) {
         usb_pref[k] = value;
         usb_mappa_letta[k] = 1;
       } else if (strcmp(name, usb_x_name[k]) == 0) {
         usb_x_axis[k] = value >= 0 && value <= 12 ? value : 0;
         usb_mappa_letta[k] = 1;
       } else if (strcmp(name, usb_y_name[k]) == 0) {
         usb_y_axis[k] = value >= 0 && value <= 12 ? value : 1;
         usb_mappa_letta[k] = 1;
       } else if (strcmp(name, usb_x_t_name[k]) == 0) {
         usb_x_thresh[k] = ((float)value) / 100.0f;
         usb_mappa_letta[k] = 1;
       } else if (strcmp(name, usb_y_t_name[k]) == 0) {
         usb_y_thresh[k] = ((float)value) / 100.0f;
         usb_mappa_letta[k] = 1;
       }
      }
    }
  }
  fclose(fp);
  if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU && !emux_mega65 && porte_lette && !porte_vere && port_1_menu_item != NULL && port_2_menu_item != NULL) {
    const int era_la_1 = port_1_menu_item->value;

    port_1_menu_item->value = port_2_menu_item->value;
    port_2_menu_item->value = era_la_1;
    printf("[JOY] Plus4Emu: le porte di un file di prima, scambiate: %d e %d\n", port_1_menu_item->value, port_2_menu_item->value);
  }
  scelte_controlla();
  quick_access_refresh_slot_items();
  menu_usb_mapping_finish_load(usb_modo_letto, usb_modo, usb_mappa_letta);
  wic64_dopo_il_caricamento();



  if (pot_x_high_value == 192 && pot_x_low_value == 64) {
    pot_x_high_value = 255;
    pot_x_low_value = 0;
  }
  if (pot_y_high_value == 192 && pot_y_low_value == 64) {
    pot_y_high_value = 255;
    pot_y_low_value = 0;
  }







  {
    struct menu_item* allarga[] = {
      h_stretch_item[0], v_stretch_item[0],
      emux_machine_class == BMC64_MACHINE_CLASS_C128 ? h_stretch_item[1] : NULL,
      emux_machine_class == BMC64_MACHINE_CLASS_C128 ? v_stretch_item[1] : NULL,
    };
    int si;
    for (si = 0; si < 4; si++) {
      struct menu_item* it = allarga[si];
      if (it == NULL) continue;
      int lo = it->min > 0 ? it->min : 1;
      if (it->value < lo) it->value = lo;
      if (it->max > lo && it->value > it->max) it->value = it->max;
    }
  }





  {
    struct menu_item* bordi[] = {
      h_border_item[0], v_border_item[0],
      emux_machine_class == BMC64_MACHINE_CLASS_C128 ? h_border_item[1] : NULL,
      emux_machine_class == BMC64_MACHINE_CLASS_C128 ? v_border_item[1] : NULL,
    };
    int bi;
    for (bi = 0; bi < 4; bi++) {
      struct menu_item* it = bordi[bi];
      if (it == NULL) continue;
      if (it->value < it->min) it->value = it->min;
      if (it->value > it->max) it->value = it->max;
    }
  }

  update_wifi_menu_enabled();
  emux_load_settings_done();
  memoria_salvata_ora();

  emux_video_color_setting_changed(0);
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
    emux_video_color_setting_changed(1);
  }
  return 1;
}



static int porte_della_macchina = 0;

void menu_porte_della_macchina(int scambiate) {
  if (scambiate != porte_della_macchina) {
    porte_della_macchina = scambiate;
    overlay_joyswap_changed(joyswap ^ scambiate);
  }
}

// Swap ports 1 & 2
void menu_swap_joysticks() {
  if (port_1_menu_item &&
      is_mouse_device(port_1_menu_item->choice_ints[port_1_menu_item->value])) {
     emux_set_joy_port_device(1, JOYDEV_NONE);
  }

  if (port_2_menu_item &&
      is_mouse_device(port_2_menu_item->choice_ints[port_2_menu_item->value])) {
     emux_set_joy_port_device(2, JOYDEV_NONE);
  }

  joy_alza_tutto();
  int tmp = joydevs[0].device;
  joydevs[0].device = joydevs[1].device;
  joydevs[1].device = tmp;
  tmp = joyport_da_parte[0];
  joyport_da_parte[0] = joyport_da_parte[1];
  joyport_da_parte[1] = tmp;
  joyswap = 1 - joyswap;
  overlay_joyswap_changed(joyswap ^ porte_della_macchina);
  ui_set_joy_items();
}


static void tasto_joyport_via(void) {
  const int rimetti = joyport_da_parte[0] >= 0 || joyport_da_parte[1] >= 0;
  const int una_sola = port_1_menu_item == NULL || port_2_menu_item == NULL;
  int p, via = 0;

  if (port_1_menu_item == NULL && port_2_menu_item == NULL) {
    overlay_avviso("NO JOYPORT ON THIS MACHINE");
    return;
  }
  joy_alza_tutto();
  for (p = 0; p < 2; p++) {
    if (rimetti) {
      if (joyport_da_parte[p] >= 0) {
        joydevs[p].device = joyport_da_parte[p];
        joyport_da_parte[p] = -1;
      }
    } else if ((p ? port_2_menu_item : port_1_menu_item) != NULL && joydevs[p].device != JOYDEV_NONE) {
      joyport_da_parte[p] = joydevs[p].device;
      joydevs[p].device = JOYDEV_NONE;
      via = 1;
    }
  }
  if (!rimetti && !via) {
    overlay_avviso(una_sola ? "JOYPORT IS ALREADY ON NONE" : "JOYPORTS ARE ALREADY ON NONE");
    return;
  }
  ui_set_joy_items();
  printf("[JOY] ALT + SHIFT + J: porta 1 %d, porta 2 %d (%s)\n", joydevs[0].device, joydevs[1].device, rimetti ? "rimesse" : "messe da parte");
  overlay_avviso(una_sola ? (rimetti ? "JOYPORT ON" : "JOYPORT OFF") : (rimetti ? "JOYPORTS ON" : "JOYPORTS OFF"));
}

static struct menu_item *menu_trova_reu(void);










static const unsigned char crt_io2[] = {1, 2, 8, 9, 10, 11, 12, 13, 14, 16, 23, 27, 28, 29, 30, 31, 33, 35, 37, 38, 40, 41, 42,
                                        43, 45, 46, 47, 48, 49, 50, 51, 56, 63, 64, 65, 66, 67, 72, 73, 74, 77, 83, 84, 87};
static int crt_ultimo_tipo = -1;
static int crt_ultimo_sottotipo = 0;


int menu_cartuccia_usa_io2(int tipo, int sottotipo) {
  unsigned int i;

  if (tipo == 3 || tipo == 32) {
    return sottotipo != 1;
  }
  for (i = 0; i < sizeof(crt_io2); i++) {
    if (crt_io2[i] == tipo) {
      return 1;
    }
  }
  return 0;
}


int menu_cartuccia_attaccata_usa_io2(int id) {
  return menu_cartuccia_usa_io2(id, id == crt_ultimo_tipo ? crt_ultimo_sottotipo : 0);
}

static int file_e_una_crt(const char *percorso);



static int crt_spegne_la_reu(const char *percorso) {
  unsigned char testa[32];
  FILE *f;
  size_t n;
  int tipo;

  crt_ultimo_tipo = -1;
  f = fopen(percorso, "rb");
  if (f == NULL) {
    return 1;
  }
  n = fread(testa, 1, sizeof(testa), f);
  fclose(f);
  if (n < sizeof(testa)) {
    return 1;
  }
  tipo = (testa[0x16] << 8) | testa[0x17];
  if (memcmp(testa, "C128 CARTRIDGE  ", 16) == 0) {
    return tipo != 0;
  }
  crt_ultimo_tipo = tipo;
  crt_ultimo_sottotipo = testa[0x1A];
  return menu_cartuccia_usa_io2(tipo, crt_ultimo_sottotipo);
}








static void cartuccia_prende_la_porta(int spegni_reu) {
  struct menu_item *reu = menu_trova_reu();






  if (emux_sid_quanti_brani() > 0) {
    emux_sid_lascia_la_porta();
    emux_sid_ferma();
    sid_aggiorna_righe();
    overlay_avviso("SID PLAYER OFF");
  }





  if (reu != NULL && emux_c64u && reu->value == 2) {
    spegni_reu = 1;
  }
  printf("[CRT285] la cartuccia %s la REU (tipo %d, sottotipo %d)\n", spegni_reu ? "spegne" : "lascia",
         crt_ultimo_tipo, crt_ultimo_sottotipo);
  if (reu != NULL && reu->value && spegni_reu) {
    const int era_geo = emux_c64u && reu->value == 2;
    reu->value = 0;
    if (reu->on_value_changed) {
      reu->on_value_changed(reu);
    }
    overlay_avviso(era_geo ? "GEORAM OFF" : "REU OFF");
  }
}

int menu_attacca_cartuccia(int menu_id, char *percorso) {
  automatici_finiti(1, "cartuccia nuova");
  crt_ultimo_tipo = -1;


  cartuccia_prende_la_porta(file_e_una_crt(percorso) ? crt_spegne_la_reu(percorso) : 0);
  return emux_attach_cart(menu_id, percorso);
}



static int file_e_una_crt(const char *percorso) {
  unsigned char testa[16];
  FILE *f;
  size_t n;

  if (percorso == NULL) {
    return 0;
  }
  f = fopen(percorso, "rb");
  if (f == NULL) {
    return 0;
  }
  n = fread(testa, 1, sizeof(testa), f);
  fclose(f);
  return n == sizeof(testa) &&
         (memcmp(testa, "C64 CARTRIDGE   ", 16) == 0 || memcmp(testa, "C128 CARTRIDGE  ", 16) == 0);
}



























































































static void c64u_449_avvio(const char *percorso);
static void uci_768_via(void);
static void c64u_684_reu_accanto(const char *percorso);









#define MAX_NON_VA "Not for MAX Machine / Ultimax"
static int max_rifiutata = 0;

static int max_rom_del_c64(const unsigned char *d, size_t n) {
  static const unsigned char kernal[5] = {0x85, 0x56, 0x20, 0x0F, 0xBC};

  static const unsigned char basic[16] = {0x94, 0xE3, 0x7B, 0xE3, 'C', 'B', 'M', 'B', 'A', 'S', 'I', 'C', 0x30, 0xA8, 0x41, 0xA7};
  static const unsigned char segni[8] = {0x3C, 0x66, 0x6E, 0x6E, 0x60, 0x62, 0x3C, 0x00}, segni_fine[8] = {0x0F, 0x0F, 0x0F, 0x0F, 0xF0, 0xF0, 0xF0, 0xF0};
  size_t k;

  for (k = 0; k + 0x1000 <= n; k += 0x1000) {
    if (memcmp(d + k, kernal, sizeof(kernal)) == 0 || memcmp(d + k, basic, sizeof(basic)) == 0) {
      return 1;
    }
  }

  return n >= 0x1000 && memcmp(d + n - 0x1000, segni, sizeof(segni)) == 0 && memcmp(d + n - 8, segni_fine, sizeof(segni_fine)) == 0;
}

int menu_max_cartuccia(int tipo, const char *percorso);
int menu_max_cartuccia(int tipo, const char *percorso) {
  static const unsigned char firma[16] = {'C', '6', '4', ' ', 'C', 'A', 'R', 'T', 'R', 'I', 'D', 'G', 'E', ' ', ' ', ' '};
  static const unsigned char cbm80[5] = {0xC3, 0xC2, 0xCD, 0x38, 0x30};
  static const unsigned char max_basic[16] = {0x94, 0xE3, 0x7B, 0xE3, 'C', 'B', 'M', 'B', 'A', 'S', 'I', 'C', 0x30, 0x88, 0x41, 0x87};
  const size_t limite = 0x12000;
  unsigned char *d;
  size_t n = 0, k;
  FILE *f;
  int va = 1;

  if (!emux_max_machine() || percorso == NULL || (f = fopen(percorso, "rb")) == NULL) {
    return 1;
  }
  d = (unsigned char *)malloc(limite);
  if (d != NULL) {
    n = fread(d, 1, limite, f);
  }
  fclose(f);
  if (n >= 0x40 && memcmp(d, firma, sizeof(firma)) == 0) {
    const int hardware = d[0x16] << 8 | d[0x17];
    va = (hardware == 0 && d[0x18] == 1 && d[0x19] == 0) || hardware == 61 || hardware == 70;
    for (k = (size_t)d[0x10] << 24 | (size_t)d[0x11] << 16 | (size_t)d[0x12] << 8 | d[0x13]; va && hardware == 0 && k + 0x10 <= n && memcmp(d + k, "CHIP", 4) == 0;) {
      const size_t lungo = (size_t)d[k + 14] << 8 | d[k + 15];
      if (k + 0x10 + lungo > n) {
        break;
      }
      va = !max_rom_del_c64(d + k + 0x10, lungo);
      k += 0x10 + lungo;
    }
  } else if (tipo == 0) {
    va = 1;
  } else {
    const unsigned char *rom = d;
    unsigned reset = 0;
    if ((n & 0xfff) == 2) {
      rom += 2;
      n -= 2;
    }

    va = (tipo == -1 || tipo == -6 || tipo == 61) && (n == 0x1000 || n == 0x2000 || n == 0x3000 || n == 0x4000);
    if (va) {
      reset = rom[n - 4] | (unsigned)rom[n - 3] << 8;
      va = ((reset >= 0xe000 && reset <= 0xfff9) || (n >= 0x3000 && reset >= 0x8000 && reset < 0xa000)) && !max_rom_del_c64(rom, n) &&
           !(n >= 0x2000 && memcmp(rom + 4, cbm80, sizeof(cbm80)) == 0);
    }
    if (va && n == 0x4000 && memcmp(rom, max_basic, sizeof(max_basic)) == 0) {
      va = 2;
    } else if (tipo == 61) {
      va = 0;
    }
  }
  free(d);
  if (!va) {
    printf("[MAX] %s non e' una cartuccia della MAX Machine (tipo %d)\n", percorso, tipo);
    max_rifiutata |= tipo != -1;
  }
  return va;
}


static int max_non_va(const char *percorso) {
  if (menu_max_cartuccia(-1, percorso)) {
    return 0;
  }
  ui_error(MAX_NON_VA);
  return 1;
}



static int max_rom_per_nome(const char *nome) {
  static const char *const est[] = {"e0", "f0", "bin", "rom"};
  unsigned k;

  if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4) {
    return estensione_e(nome, "rom");
  }
  for (k = 0; emux_max_machine() && k < sizeof(est) / sizeof(est[0]); k++) {
    if (estensione_e(nome, est[k])) {
      return 1;
    }
  }
  return 0;
}

static void attach_cart(int menu_id, struct menu_item *item) {
  if (max_non_va(fullpath(DIR_CARTS, item->str_value))) {
    return;
  }
  uci_768_via();
  if (menu_id == MENU_C64_CART_FILE && emux_max_machine() && !file_e_una_crt(fullpath(DIR_CARTS, item->str_value))) {
    menu_id = MENU_C64_CART_ULTIMAX_FILE;
  }
  if (menu_id == MENU_C64_CART_FILE) {
    c64u_449_avvio(fullpath(DIR_CARTS, item->str_value));
  }
  menu_attacca_cartuccia(menu_id, fullpath(DIR_CARTS, item->str_value));
}

// Reset current_dir_names according to preference.
static void set_current_dir_names() {
  int i;

  switch (dir_convention_item->value) {
     case MENU_DIR_CONVENTION_FOLDER_EMU:
        for (i = 0; i < NUM_DIR_TYPES; i++) {
          strcpy(current_dir_names[i], default_dir_names[i]);
          strcat(current_dir_names[i], files_sub_dir);
        }
        strcpy(current_dir_names[DIR_ROOT], "/");


        strcpy(current_dir_names[DIR_SNAPS], default_dir_names[DIR_SNAPS]);
        strcat(current_dir_names[DIR_SNAPS], machine_sub_dir);
        break;
     case MENU_DIR_CONVENTION_EMU_FOLDER:
        for (i = 0; i < NUM_DIR_TYPES; i++) {
          strcpy(current_dir_names[i], files_sub_dir);
          strcat(current_dir_names[i], default_dir_names[i]);
        }
        strcpy(current_dir_names[DIR_ROOT], files_sub_dir);
        strcpy(current_dir_names[DIR_SNAPS], machine_sub_dir);
        strcat(current_dir_names[DIR_SNAPS], default_dir_names[DIR_SNAPS]);
        break;
     default:
        assert(0);
        break;
  }

  // These don't change
  strcpy(current_dir_names[DIR_ROMS], machine_sub_dir);
  strcpy(current_dir_names[DIR_IEC], "/");
  strcpy(current_dir_names[DIR_C64U], "/C64U");
  strcpy(current_dir_names[DIR_FILES], "/");


  strcpy(current_dir_names[DIR_REU], "/REU");






  if (emux_mega65) {
    strcpy(current_dir_names[DIR_PRGS], "/MEGA65/SD");
    strcpy(current_dir_names[DIR_DISKS], "/MEGA65/SD");
  }




  if (emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64) {
    const char *sd = c64u_vol[0][0] != '\0' ? c64u_vol[0] : "SD:/C64U/SD";
    const char *qui = strncmp(sd, "SD:", 3) == 0 ? (sd[3] != '\0' ? sd + 3 : "/") : "/C64U/SD";
    snprintf(current_dir_names[DIR_PRGS], sizeof(current_dir_names[DIR_PRGS]), "%s", qui);
    snprintf(current_dir_names[DIR_DISKS], sizeof(current_dir_names[DIR_DISKS]), "%s", qui);
  }
}










static const char *scritta_autostart(void) {
  switch (emux_machine_class) {
    case BMC64_MACHINE_CLASS_C64DTV:
      return "Autostart Prg/Disk...";
    case BMC64_MACHINE_CLASS_SCPU64:
      return "Autostart Prg/Disk/Crt...";
    case BMC64_MACHINE_CLASS_C64:
      return "Autostart Prg/Disk/Crt/Tape/Sid...";
    default:
      return "Autostart Prg/Disk/Crt/Tape...";
  }
}

static FileFilter filtro_autostart(void) {
  return emux_machine_class == BMC64_MACHINE_CLASS_PET ? FILTER_PRGS
                                                        : FILTER_NONE;
}







static int joyswap_automatico = 0;
static int joyswap_prima_dell_automatico = 0;
static int joyswap_da_cartuccia = 0;

static int nome_con_etichetta(const char *nome, const char *etichetta) {
  size_t n = strlen(etichetta);
  const char *p;

  for (p = nome; *p; p++) {
    if (strncasecmp(p, etichetta, n) == 0) {
      return 1;
    }
  }
  return 0;
}

static void porta_dal_nome(const char *percorso) {
  const char *nome;
  int porta = 0;
  int voglio, principale_sulla_2;

  uci_768_via();
  if (percorso == NULL || emux_machine_class == BMC64_MACHINE_CLASS_VIC20 ||
      emux_machine_class == BMC64_MACHINE_CLASS_PET) {
    return;
  }
  nome = strrchr(percorso, '/');
  nome = (nome != NULL) ? nome + 1 : percorso;
  if (nome_con_etichetta(nome, "(J1)")) {
    porta = 1;
  } else if (nome_con_etichetta(nome, "(J2)")) {
    porta = 2;
  }
  if (porta == 0) {
    if (joyswap_automatico) {
      if (joyswap != joyswap_prima_dell_automatico) {
        menu_swap_joysticks();
      }
      joyswap_automatico = 0;
      printf("[JOY] %s senza (J1)/(J2): le porte tornano come prima\n", nome);
    }
    return;
  }
  joyswap_da_cartuccia = file_e_una_crt(percorso);
  {


    struct menu_item *due = joyswap ? port_1_menu_item : port_2_menu_item;
    principale_sulla_2 = due != NULL && (validated_port_choice(due) != JOYDEV_NONE || joyport_da_parte[joyswap ? 0 : 1] >= 0);
  }
  voglio = (porta == 1) ? (principale_sulla_2 ? 1 : 0)
                        : (principale_sulla_2 ? 0 : 1);
  if (joyswap != voglio) {
    if (!joyswap_automatico) {
      joyswap_prima_dell_automatico = joyswap;
      joyswap_automatico = 1;
    }
    menu_swap_joysticks();
  }
  printf("[JOY] %s: (J%d) -> joystick sulla porta %d (scambio %d)\n", nome, porta, porta, joyswap);
  overlay_avviso(porta == 1 ? "JOYSTICK PORT 1" : "JOYSTICK PORT 2");
}










static int memoria_automatica = 0;
static int memoria_prima_dell_automatico = 0;
static int memoria_da_cartuccia = 0;
static const int memoria_voce[5] = {MENU_VIC20_MEMORY_3K, MENU_VIC20_MEMORY_8K_2000, MENU_VIC20_MEMORY_8K_4000,
                                    MENU_VIC20_MEMORY_8K_6000, MENU_VIC20_MEMORY_8K_A000};
static const IntSetting memoria_impostazione[5] = {Setting_RAMBlock0, Setting_RAMBlock1, Setting_RAMBlock2,
                                                   Setting_RAMBlock3, Setting_RAMBlock5};
static const int memoria_blocco[5] = {VIC20_BLOCK_0, VIC20_BLOCK_1, VIC20_BLOCK_2, VIC20_BLOCK_3, VIC20_BLOCK_5};







static int memoria_sigle(const char *nome_intero, int cartuccia) {
  static const struct {
    const char *sigla;
    int blocchi;
  } totali[] = {
    {"UNEXPANDED", 0},
    {"UNEXP", 0},
    {"35K", VIC20_BLOCK_0 | VIC20_BLOCK_1 | VIC20_BLOCK_2 | VIC20_BLOCK_3 | VIC20_BLOCK_5},
    {"32K", VIC20_BLOCK_1 | VIC20_BLOCK_2 | VIC20_BLOCK_3 | VIC20_BLOCK_5},
    {"24K", VIC20_BLOCK_1 | VIC20_BLOCK_2 | VIC20_BLOCK_3},
    {"16K", VIC20_BLOCK_1 | VIC20_BLOCK_2},
    {"8K", VIC20_BLOCK_1},
    {"3K", VIC20_BLOCK_0},
    {"5K", 0},

  };
  static const struct {
    const char *sigla;
    int blocchi;
  } indirizzi[] = {
    {"2000", VIC20_BLOCK_1}, {"4000", VIC20_BLOCK_2}, {"6000", VIC20_BLOCK_3}, {"A000", VIC20_BLOCK_5},
    {"A0000", VIC20_BLOCK_5}, {"B000", VIC20_BLOCK_5}, {"B0000", VIC20_BLOCK_5},
  };
  char nome[256];
  char *punto;
  const char *p;
  const char *q;
  int bits = 0;
  int trovato = 0;
  size_t i;
  size_t n;

  snprintf(nome, sizeof nome, "%s", nome_intero);
  punto = strrchr(nome, '.');
  if (punto != NULL && punto != nome && strlen(punto + 1) >= 1 && strlen(punto + 1) <= 4) {
    *punto = '\0';
  }
  for (p = nome; *p; p++) {
    int prefisso;

    if (p != nome && isalnum((unsigned char)p[-1])) {
      continue;
    }

    prefisso = (strncasecmp(p, "BLK", 3) == 0 && isdigit((unsigned char)p[3])) ? 3
             : (strncasecmp(p, "BK", 2) == 0 && isdigit((unsigned char)p[2])) ? 2 : 0;
    if (prefisso) {
      int b = 0;

      for (q = p + prefisso; isdigit((unsigned char)*q) || *q == '+' || *q == ',' || *q == '/' || *q == '&'; q++) {
        if (!isdigit((unsigned char)*q) && strncasecmp(q + 1, "BLK", 3) == 0 && isdigit((unsigned char)q[4])) {
          q += 3;
          continue;
        }
        if (!isdigit((unsigned char)*q) && strncasecmp(q + 1, "BK", 2) == 0 && isdigit((unsigned char)q[3])) {
          q += 2;
          continue;
        }
        if (*q == '0') {
          b |= VIC20_BLOCK_0;
        } else if (*q == '1') {
          b |= VIC20_BLOCK_1;
        } else if (*q == '2') {
          b |= VIC20_BLOCK_2;
        } else if (*q == '3') {
          b |= VIC20_BLOCK_3;
        } else if (*q == '5') {
          b |= VIC20_BLOCK_5;
        }
      }
      if (!isalnum((unsigned char)*q)) {
        bits |= b;
        trovato = 1;
      }
      continue;
    }

    if ((*p == 'b' || *p == 'B') && p[1] != '\0' && strchr("01235", p[1]) != NULL) {
      int b = 0;

      for (q = p; (*q == 'b' || *q == 'B') && q[1] != '\0' && strchr("01235", q[1]) != NULL; q += 2) {
        b |= q[1] == '0' ? VIC20_BLOCK_0 : q[1] == '1' ? VIC20_BLOCK_1 : q[1] == '2' ? VIC20_BLOCK_2 :
             q[1] == '3' ? VIC20_BLOCK_3 : VIC20_BLOCK_5;
      }
      if (!isalnum((unsigned char)*q)) {
        bits |= b;
        trovato = 1;
        continue;
      }
    }

    if (!cartuccia && (p == nome || p[-1] != '(')) {
      for (i = 0; i < sizeof indirizzi / sizeof indirizzi[0]; i++) {
        n = strlen(indirizzi[i].sigla);
        if (strncasecmp(p, indirizzi[i].sigla, n) == 0 && !isalnum((unsigned char)p[n])) {
          break;
        }
      }
      if (i < sizeof indirizzi / sizeof indirizzi[0]) {
        bits |= indirizzi[i].blocchi;
        trovato = 1;
        continue;
      }
    }

    if (strncasecmp(p, "RAM", 3) == 0 && p[3] >= '1' && p[3] <= '3') {
      for (q = p + 3; (*q >= '1' && *q <= '3') || *q == '-' || *q == '+' || *q == ','; q++) {
      }
      if (!isalnum((unsigned char)*q)) {
        bits |= VIC20_BLOCK_0;
        trovato = 1;
      }
      continue;
    }
    for (i = 0; i < sizeof totali / sizeof totali[0]; i++) {
      n = strlen(totali[i].sigla);
      if (strncasecmp(p, totali[i].sigla, n) != 0) {
        continue;
      }
      q = p + n;
      if (totali[i].sigla[n - 1] == 'K' && (*q == 'B' || *q == 'b')) {
        q++;
      }
      if (!isalnum((unsigned char)*q)) {
        bits |= totali[i].blocchi;
        trovato = 1;
        break;
      }
    }
  }
  return trovato ? bits : -1;
}

static int memoria_blocchi_ora(void) {
  int i;
  int v;
  int bits = 0;

  for (i = 0; i < 5; i++) {
    v = 0;
    emux_get_int(memoria_impostazione[i], &v);
    if (v) {
      bits |= memoria_blocco[i];
    }
  }
  return bits;
}

static void memoria_metti(int bits) {
  int i;

  for (i = 0; i < 5; i++) {
    int v = (bits & memoria_blocco[i]) ? 1 : 0;
    struct menu_item *m = ui_find_item_by_id(menu_radice->first_child, memoria_voce[i]);

    emux_set_int(memoria_impostazione[i], v);
    if (m != NULL) {
      m->value = v;
    }
  }
}


static const char *memoria_avviso(int bits) {
  static char testo[32];
  int k = ((bits & VIC20_BLOCK_0) ? 3 : 0) +
          8 * (((bits & VIC20_BLOCK_1) ? 1 : 0) + ((bits & VIC20_BLOCK_2) ? 1 : 0) +
               ((bits & VIC20_BLOCK_3) ? 1 : 0) + ((bits & VIC20_BLOCK_5) ? 1 : 0));

  if (k == 0) {
    snprintf(testo, sizeof testo, "MEMORY UNEXPANDED");
  } else {
    snprintf(testo, sizeof testo, "MEMORY +%dK", k);
  }
  return testo;
}



extern int vic20_chip_dal_nome(const char *filename) __attribute__((weak));

static int memoria_cartuccia(const char *percorso, const char *nome) {
  static const char *const estensioni[] = {"crt", "bin", "rom", "20", "30", "40", "50", "60", "70", "a0", "b0"};
  const char *punto = strrchr(nome, '.');
  size_t i;

  if (punto != NULL) {
    for (i = 0; i < sizeof estensioni / sizeof estensioni[0]; i++) {
      if (strcasecmp(punto + 1, estensioni[i]) == 0) {
        return 1;
      }
    }
  }
  return vic20_chip_dal_nome != NULL && vic20_chip_dal_nome(percorso) >= 0;
}

static void memoria_salvata_ora(void) {
  if (emux_machine_class == BMC64_MACHINE_CLASS_VIC20) {
    memoria_salvata = memoria_blocchi_ora();
    printf("[VIC20MEM] la memoria salvata: blocchi 0x%02x\n", memoria_salvata);
  }
}


extern int vic20_basic_pronto(void) __attribute__((weak));










struct programma_cercato {
  unsigned int numero;
  char *nome;
  size_t n;
  int trovato;
};



static void riga_programma_cercato(int tipo, unsigned int numero, const char *testo, void *ctx) {
  struct programma_cercato *c = (struct programma_cercato *)ctx;
  const unsigned char *p;
  size_t k = 0;

  if (tipo != 1 || numero != c->numero || c->trovato || testo == NULL) {
    return;
  }
  p = (const unsigned char *)strchr(testo, '"');
  if (p == NULL) {
    return;
  }
  for (p++; *p != '\0' && *p != '"' && k < 16 && k + 1 < c->n; p++) {
    unsigned char ch = *p;

    if (ch >= 0x41 && ch <= 0x5A) {
      c->nome[k++] = (char)ch;
    } else if (ch >= 0x61 && ch <= 0x7A) {
      c->nome[k++] = (char)(ch - 0x20);
    } else if (ch >= 0xC1 && ch <= 0xDA) {
      c->nome[k++] = (char)(ch - 0x80);
    } else if ((ch >= 0x20 && ch <= 0x3F) || ch == 0x5B || ch == 0x5D) {
      c->nome[k++] = (char)ch;
    } else {
      c->nome[k++] = ' ';
    }
  }
  c->nome[k] = '\0';
  c->trovato = 1;
}


static int programma_dentro(const char *percorso, unsigned int numero, char *nome, size_t n) {
  struct programma_cercato c;

  if (nome == NULL || n == 0) {
    return -1;
  }
  nome[0] = '\0';
  c.numero = numero;
  c.nome = nome;
  c.n = n;
  c.trovato = 0;
  if (emux_image_contents(percorso, riga_programma_cercato, &c) < 0 || !c.trovato) {
    return -1;
  }
  return 0;
}





#define DENTRO_COME_PRIMA() 0


static void memoria_dal_nome_n(const char *percorso, unsigned int numero);

static void memoria_dal_nome(const char *percorso) {
  memoria_dal_nome_n(percorso, 0);
}


static void memoria_dal_nome_n(const char *percorso, unsigned int numero) {
  const char *nome;
  struct menu_item *voce;
  int bits;
  char dentro[24];

  if (percorso == NULL || emux_machine_class != BMC64_MACHINE_CLASS_VIC20 || menu_radice == NULL) {
    return;
  }
  voce = ui_find_item_by_id(menu_radice->first_child, MENU_VIC20_MEMORY_FROM_NAME);
  if (voce == NULL || !voce->value) {
    return;
  }
  nome = strrchr(percorso, '/');
  nome = (nome != NULL) ? nome + 1 : percorso;
  bits = memoria_sigle(nome, memoria_cartuccia(percorso, nome));
  if (bits < 0 && numero > 0 && !DENTRO_COME_PRIMA() && programma_dentro(percorso, numero, dentro, sizeof dentro) == 0) {
    char con_punto[32];
    int sue;


    snprintf(con_punto, sizeof con_punto, "%s.prg", dentro);
    sue = memoria_sigle(con_punto, 0);
    printf("[VIC20MEM] %s senza sigle: il programma %u dentro, \"%s\", %s\n", nome, numero, dentro,
           sue >= 0 ? "con le sigle" : "senza sigle");
    if (sue >= 0) {
      bits = sue;
      nome = dentro;
    }
  }
  if (bits < 0) {







    if (vic20_basic_pronto != NULL && vic20_basic_pronto()) {
      printf("[VIC20MEM] %s senza sigle, dal BASIC: resta la memoria di adesso (blocchi 0x%02x)\n", nome,
             memoria_blocchi_ora());
      return;
    }
    {
      int voluta = memoria_salvata >= 0 ? memoria_salvata
                 : memoria_automatica ? memoria_prima_dell_automatico : memoria_blocchi_ora();
      memoria_automatica = 0;
      if (voluta != memoria_blocchi_ora()) {
        memoria_metti(voluta);
        overlay_avviso(memoria_avviso(voluta));
      }
      printf("[VIC20MEM] %s senza sigle, da un programma: la memoria salvata (blocchi 0x%02x)\n", nome, voluta);
    }
    return;
  }
  if (!memoria_automatica) {
    memoria_prima_dell_automatico = memoria_blocchi_ora();
    memoria_automatica = 1;
  }
  memoria_da_cartuccia = memoria_cartuccia(percorso, nome);
  memoria_metti(bits);
  printf("[VIC20MEM] %s: blocchi 0x%02x (%s, prima 0x%02x)\n", nome, bits, memoria_avviso(bits),
         memoria_prima_dell_automatico);
  overlay_avviso(memoria_avviso(bits));
}














static void automatici_finiti(int cartuccia, const char *perche) {








  if (joyswap_automatico && joyswap_da_cartuccia == cartuccia) {
    if (joyswap != joyswap_prima_dell_automatico) {
      menu_swap_joysticks();
    }
    joyswap_automatico = 0;
    printf("[JOY] %s: le porte tornano come prima (scambio %d)\n", perche, joyswap);
  } else if (joyswap_automatico) {
    printf("[JOY] %s: le porte restano quelle dell'autostart (scambio %d)\n", perche, joyswap);
  }
  if (memoria_automatica && memoria_da_cartuccia == cartuccia) {
    memoria_metti(memoria_prima_dell_automatico);
    memoria_automatica = 0;
    printf("[VIC20MEM] %s: la memoria torna com'era (blocchi 0x%02x)\n", perche, memoria_prima_dell_automatico);
    overlay_avviso(memoria_avviso(memoria_prima_dell_automatico));
  } else if (memoria_automatica) {
    printf("[VIC20MEM] %s: la memoria resta quella dell'autostart\n", perche);
  }
}




















static void mostra_preferiti(void);

static int preferiti_key_listener(struct menu_item *parent,
                                  struct menu_item *current, long key) {
  char quale[PREFERITI_LUNGO];
  int i;

  (void) parent;
  if (current == NULL || current->id != MENU_FAVOURITE_PICK) {
    return 0;
  }
  if (key == KEYCODE_p && ui_keyboard_ctrl_active()) {
    if (current->value >= 0 && current->value < preferiti_n) {
      fop_proprieta_apri(preferiti[current->value]);
    }
    return 1;
  }

  if (pref_tasto_sposta(current, key)) {
    return 1;
  }
  if (key == KEYCODE_F4 || key == KEYCODE_F8 || key == KEYCODE_Delete) {

  } else if (ui_keyboard_shift_active() && (key == KEYCODE_F3 || key == KEYCODE_F7)) {
    ui_tasto_f_mangiato = 1;
  } else {
    return 0;
  }
  i = current->value;
  if (i < 0 || i >= preferiti_n) {
    return 1;
  }
  snprintf(quale, sizeof(quale), "%s", preferiti[i]);
  i = preferito_cambia(quale);
  ui_pop_menu();
  mostra_preferiti();
  overlay_avviso(i == -3 ? "FAVOURITES.TXT TOO LONG: NOT SAVED"
                         : i == -2 ? "CANNOT WRITE FAVOURITES" : "REMOVED FROM FAVOURITES");
  return 1;
}

static void mostra_preferiti(void) {
  struct menu_item *root = ui_push_menu(-1, -1);
  int i;

  if (preferiti_n < 0) {
    preferiti_leggi();
  }
  root->key_listener_func = preferiti_key_listener;

  pref_radice = root;
  root->on_popped_off = pref_chiusa;
  if (pref_rimostra) {
    pref_rimostra = 0;
  } else {
    pref_sposta = -1;
  }
  if (preferiti_n == 0) {
    struct menu_item *v = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "No favourites yet.");
    if (v != NULL) {
      v->disabled = 1;
    }
    v = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "F4 in a file list adds one.");
    if (v != NULL) {
      v->disabled = 1;
    }
    return;
  }
  if (preferiti_n > 1) {
    righe_sort_in_cima(root, MENU_FAVOURITE_PICK);
  }
  for (i = 0; i < preferiti_n; i++) {
    const char *nome = strrchr(preferiti[i], '/');
    struct menu_item *b = ui_menu_add_button(MENU_FAVOURITE_PICK, root,
                                             nome != NULL ? nome + 1 : preferiti[i]);
    if (b != NULL) {
      b->value = i;
      snprintf(b->str_value, MAX_STR_VAL_LEN, "%s", preferiti[i]);
      if (i == pref_sposta) {
        strcpy(b->displayed_value, "MOVE");
      }
    }
  }
}





static void tasto_apre_i_preferiti(void) {
  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    if (ui_enabled) {
      mostra_preferiti();
    }
    return;
  }
  ui_pop_all_and_toggle();
  mostra_preferiti();
  ui_esc_chiude_tutto = 1;



}








static void lettore_sid_via_per_l_avvio(void) {
  if (emux_sid_quanti_brani() > 0) {
    sid_lista_ferma();
    emux_sid_ferma();
    sid_aggiorna_righe();
  }
}


static void avvia_prepara(char *percorso, int col_cfg) {
  modello_secondo_immagine(percorso, 8);
  porta_dal_nome(percorso);
  memoria_dal_nome(percorso);
  if (col_cfg) {
    c64u_449_avvio(percorso);
  }
  if (file_e_una_crt(percorso)) {
    cartuccia_prende_la_porta(crt_spegne_la_reu(percorso));
  }
  lettore_sid_via_per_l_avvio();
}




static int avvia_un_sid(const char *percorso) {
  static char p[MAX_STR_VAL_LEN];

  if (!estensione_e(percorso, "sid") || emux_machine_class != BMC64_MACHINE_CLASS_C64 || emux_max_machine()) {
    return 0;
  }
  snprintf(p, sizeof(p), "%s", percorso);
  ui_info("Loading SID (up to 15 s)...");
  if (emux_sid_carica(p) < 0) {
    ui_pop_menu();
    ui_error("Not a valid SID file");
  } else {
    sid_lista_ferma();
    sid_ora_e_durate(p);
    sid_aggiorna_righe();
    overlay_avviso(emux_sid_chi_suona(0));
    ui_pop_all_and_toggle();
  }
  return 1;
}

static int avvia_istantanea(const char *percorso);

static void avvia_percorso(char *percorso) {
  if (avvia_istantanea(percorso) || avvia_un_sid(percorso) || max_non_va(percorso)) {
    return;
  }
  avvia_prepara(percorso, 1);
  c64u_684_reu_accanto(percorso);
  ui_info("Starting...");
  if (emux_autostart_file(percorso) < 0) {
    ui_pop_menu();
    ui_error("Failed to autostart:\n%s", percorso);
  } else {
    ui_pop_all_and_toggle();
  }
}

static void preferito_avvia(int i) {
  static char percorso[PREFERITI_LUNGO];


  if (pref_invio(i)) {
    return;
  }

  if (preferiti_n < 0 || i < 0 || i >= preferiti_n) {
    return;
  }
  snprintf(percorso, sizeof(percorso), "%s", preferiti[i]);
  avvia_percorso(percorso);
}


//




extern const char *emux_autostart_perche(void) __attribute__((weak));

void menu_autostart_nome(char *nome) {
  char *dove;

  if (avvia_istantanea(fullpath(DIR_PRGS, nome))) {
    return;
  }
  if (avvia_un_sid(fullpath(DIR_PRGS, nome)) || max_non_va(fullpath(DIR_PRGS, nome))) {
    return;
  }




  modello_secondo_immagine(nome, 8);

  dove = fullpath(DIR_PRGS, nome);
  porta_dal_nome(dove);
  memoria_dal_nome(dove);
  c64u_449_avvio(dove);
  c64u_684_reu_accanto(dove);
  dove = fullpath(DIR_PRGS, nome);
  if (file_e_una_crt(dove)) {
    cartuccia_prende_la_porta(crt_spegne_la_reu(dove));
  }
  lettore_sid_via_per_l_avvio();
  ui_info("Starting...");
  if (emux_autostart_file(dove) < 0) {
    const char *perche = emux_autostart_perche != NULL ? emux_autostart_perche() : NULL;
    ui_pop_menu();



    if (perche != NULL) {
      ui_error("%s", perche);
    } else {
      ui_error("Failed to autostart:\n%s", dove);
    }
  } else {
    ui_pop_all_and_toggle();
  }
}













extern int cartridge_get_id(int slot) __attribute__((weak));
extern char *cartridge_get_filename_by_slot(int slot) __attribute__((weak));
extern unsigned bmc_alimentazione_ultima(void) __attribute__((weak));
extern const char *bmc_web_modello_pi(void) __attribute__((weak));
static void menu_machine_reset(int type, int pop);


#define WEB_AVVIO_C64 "d64,d71,d81,d82,g64,x64,t64,tap,prg,p00,crt"
#define WEB_AVVIO_C64_SID WEB_AVVIO_C64 ",sid"
#define WEB_AVVIO_VIC "d64,d71,d81,g64,x64,t64,tap,prg,p00"
#define WEB_AVVIO_PLUS4 WEB_AVVIO_VIC ",crt,bin,rom"

void menu_web_stato(struct bmc_web_stato *s) {
  const char *n;
  int i;

  s->versione = VERSIONE_BMC64_NG;
  s->nome_rete = circle_nome_in_rete();
  s->modello = bmc_web_modello_pi != NULL ? bmc_web_modello_pi() : "Raspberry Pi";
#if RASPPI >= 4
  s->sezione_c64 = "C64SC";
#else
  s->sezione_c64 = "C64";
#endif
  s->macchina = "?";
  s->impostazioni = "";
  s->avvio = "";
  s->basic = "";
  s->stacca_cart = 0;

  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C64:
    s->macchina = "C64";
    s->impostazioni = impostazioni_c64();
    s->avvio = WEB_AVVIO_C64_SID;
    s->basic = "v2";
    s->stacca_cart = 1;
    if (emux_max_machine()) {
      s->macchina = "MAX";
      s->avvio = "crt";
      s->basic = "";
    }
    break;
  case BMC64_MACHINE_CLASS_SCPU64:
    s->macchina = "SCPU64";
    s->impostazioni = "/settings-scpu64.txt";
    s->avvio = "d64,d71,d81,d82,g64,x64,t64,prg,p00,crt";
    s->basic = "v2";
    s->stacca_cart = 1;
    break;
  case BMC64_MACHINE_CLASS_C64DTV:
    s->macchina = "C64DTV";
    s->impostazioni = "/settings-c64dtv.txt";
    s->avvio = "d64,d71,d81,g64,x64,t64,prg,p00";
    s->basic = "v2";
    break;
  case BMC64_MACHINE_CLASS_C128:
    s->macchina = "C128";
    s->impostazioni = "/settings-c128.txt";
    s->avvio = WEB_AVVIO_C64;
    s->stacca_cart = 1;
    break;
  case BMC64_MACHINE_CLASS_VIC20:
    s->macchina = "VIC20";
    s->impostazioni = "/settings-vic20.txt";
    s->avvio = WEB_AVVIO_VIC;
    s->stacca_cart = 1;
    break;
  case BMC64_MACHINE_CLASS_PLUS4:
    s->macchina = "Plus4";
    s->impostazioni = "/settings-plus4.txt";
    s->avvio = WEB_AVVIO_PLUS4;
    s->stacca_cart = 1;
    break;
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    s->macchina = "Plus4Emu";
    s->impostazioni = "/settings-plus4emu.txt";
    s->avvio = "d64,d81,prg,p00,crt,bin,rom";
    s->stacca_cart = 1;
    break;
  case BMC64_MACHINE_CLASS_PET:
    s->macchina = "Pet";
    s->impostazioni = "/settings-pet.txt";
    s->avvio = "prg";
    break;
  default:
    break;
  }
  if (emux_mega65) {
    s->macchina = "MEGA65";
    s->impostazioni = "/settings-mega65.txt";
    s->avvio = "";
    s->basic = "";
    s->stacca_cart = 0;
  }
  if (emux_c64u) {
    s->macchina = "C64U";
    s->impostazioni = "/settings-c64u.txt";
  }
  s->rete = circle_get_network_status();
  s->ip[0] = '\0';
  if (!circle_get_network_ip_address(s->ip, sizeof(s->ip))) {
    s->ip[0] = '\0';
  }
  s->temperatura = (int)circle_get_temperature();
  s->alimentazione = bmc_alimentazione_ultima != NULL ? bmc_alimentazione_ultima() : 0xFFFFFFFFu;
  for (i = 0; i < 4; i++) {
    n = emux_disk_image_name(8 + i);
    snprintf(s->disco[i], sizeof(s->disco[i]), "%s", n != NULL ? n : "");
  }
  s->cart[0] = '\0';
  if (s->stacca_cart && cartridge_get_id != NULL && cartridge_get_filename_by_slot != NULL &&
      cartridge_get_id(0) != -1  ) {
    n = cartridge_get_filename_by_slot(0);
    snprintf(s->cart, sizeof(s->cart), "%s", n != NULL ? n : "");
  }
}

void menu_web_azioni(void) {
  static struct bmc_web_azione a;
  static char nome[MAX_STR_VAL_LEN];
  int e;

  while (bmc_web_prendi_azione(&a)) {
    a.percorso[sizeof(a.percorso) - 1] = '\0';
    switch (a.tipo) {
    case BMC_WEB_AZ_AVVIA:
      printf("[WEB] Autostart dal browser: %s\n", a.percorso);
      avvia_percorso(a.percorso);
      return;
    case BMC_WEB_AZ_ATTACCA: {
      const char *barra = strrchr(a.percorso, '/');
      if (a.unita < 8 || a.unita > 11) {
        break;
      }
      snprintf(nome, sizeof(nome), "%s", barra != NULL ? barra + 1 : a.percorso);
      e = attacca_dal_menu(a.unita, 0, nome, a.percorso);
      printf("[WEB] Attach dal browser: %s nell'unita' %d, %s\n", a.percorso, a.unita, e < 0 ? "NON RIUSCITO" : "fatto");
      break;
    }
    case BMC_WEB_AZ_STACCA:
      if (a.unita < 8 || a.unita > 11) {
        break;
      }
      emux_detach_disk(a.unita);
      attached_disk_name[a.unita - 8][0] = '\0';
      printf("[WEB] Detach dal browser: unita' %d\n", a.unita);
      break;
    case BMC_WEB_AZ_STACCA_CART:
      printf("[WEB] Detach cartridge dal browser\n");
      tasto_stacca_la_cartuccia();
      break;
    case BMC_WEB_AZ_RESET:
      printf("[WEB] Hard Reset dal browser\n");
      menu_machine_reset(0 /* hard */, 0 /* no pop */);
      break;
    case BMC_WEB_AZ_RIAVVIA:
    case BMC_WEB_AZ_SPEGNI:
      printf("[WEB] %s dal browser\n", a.tipo == BMC_WEB_AZ_RIAVVIA ? "Reboot" : "Shut Down");

      if (salva_prima_di_uscire() != 0) {
        break;
      }


      circle_smb_stop();
      if (a.tipo == BMC_WEB_AZ_RIAVVIA) {
        prima_del_reset("riavvio dalla WebUI: mezzo secondo alla scheda, poi il reset");
        circle_usb_spegni_per_riavvio();
        reboot();
      } else {
        prima_del_reset("spegnimento dalla WebUI: mezzo secondo alla scheda, poi il reset");
        circle_poweroff();
      }
      return;
    default:
      break;
    }
  }
}








#define TEXT_FILE_VIEW_MAX_BYTES 8192U
#define TEXT_FILE_VIEW_MAX_ROWS 256U
#define TEXT_FILE_VIEW_TRUNCATION_MARKER "[File truncated]"

static int menu_file_item_to_dir_index(struct menu_item *item);

static int add_text_viewer_row(struct menu_item *root, const char *text,
                               unsigned *row_count, unsigned max_rows) {
  if (row_count != NULL && *row_count >= max_rows) {
    return 0;
  }
  if (ui_menu_add_button(MENU_TEXT, root, text) == NULL) {
    return 0;
  }
  if (row_count != NULL) {
    (*row_count)++;
  }
  return 1;
}



static int byte_in_una_riga(const char *p) {
  int n = strlen(p);
  if (n <= MAX_MENU_STR - 1) {
    return n;
  }
  n = MAX_MENU_STR - 1;
  while (n > 0 && ((unsigned char)p[n] & 0xC0) == 0x80) {
    n--;
  }
  return n;
}

static int add_text_viewer_segment(struct menu_item *root, const char *start,
                                   int len, unsigned *row_count,
                                   unsigned max_rows) {
  char segment[MAX_MENU_STR];
  if (len >= MAX_MENU_STR) {
    len = MAX_MENU_STR - 1;
  }
  memcpy(segment, start, len);
  segment[len] = 0;
  return add_text_viewer_row(root, segment, row_count, max_rows);
}

static int add_text_viewer_line(struct menu_item *root, char *line,
                                unsigned *row_count, unsigned max_rows) {
  int len;
  char *p;

  len = strlen(line);
  while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
    line[--len] = 0;
  }
  for (p = line; *p; p++) {
    if (*p == '\t') {
      *p = ' ';
    }
  }

  p = line;
  while (*p && isspace((unsigned char)*p)) {
    p++;
  }
  if (!*p) {
    return add_text_viewer_row(root, "", row_count, max_rows);
  }

  while (*p) {
    int take;
    int break_at;

    while (*p && isspace((unsigned char)*p)) {
      p++;
    }
    if (!*p) {
      break;
    }
    take = byte_in_una_riga(p);
    if (p[take] == '\0') {
      return add_text_viewer_row(root, p, row_count, max_rows);
    }
    break_at = take;
    while (break_at > 0 && !isspace((unsigned char)p[break_at])) {
      break_at--;
    }
    if (break_at > 0) {
      take = break_at;
    }
    if (!add_text_viewer_segment(root, p, take, row_count, max_rows)) {
      return 0;
    }
    p += take;
  }
  return 1;
}

static int text_file_extension_supported(const char *name) {
  static const char *const extensions[] = {
    ".txt", ".md", ".nfo", ".log", ".ini", ".cfg", ".conf", ".csv",
    ".json", ".xml", ".html", ".htm", ".css", ".js", ".mjs", ".vkm",
  };
  const char *extension;
  unsigned i;

  if (name == NULL) {
    return 0;
  }
  extension = strrchr(name, '.');
  if (extension == NULL || extension == name) {
    return 0;
  }
  for (i = 0; i < sizeof extensions / sizeof extensions[0]; i++) {
    if (strcasecmp(extension, extensions[i]) == 0) {
      return 1;
    }
  }
  return 0;
}

static void sanitize_text_file_contents(char *text, size_t length) {
  size_t i;

  for (i = 0; i < length; i++) {
    unsigned char character = (unsigned char)text[i];
    if (character < 0x20 && character != '\n' && character != '\r' &&
        character != '\t') {
      text[i] = '?';
    } else if (character == 0x7f) {
      text[i] = '?';
    }
  }
}


static int testo_utf8_valido(const unsigned char *t, size_t n) {
  size_t i = 0;
  while (i < n) {
    unsigned char c = t[i];
    size_t seguono;
    size_t k;
    if (c < 0x80) {
      i++;
      continue;
    } else if (c >= 0xC2 && c <= 0xDF) {
      seguono = 1;
    } else if (c >= 0xE0 && c <= 0xEF) {
      seguono = 2;
    } else if (c >= 0xF0 && c <= 0xF4) {
      seguono = 3;
    } else {
      return 0;
    }
    for (k = 1; k <= seguono; k++) {
      if (i + k >= n || (t[i + k] & 0xC0) != 0x80) {
        return 0;
      }
    }
    i += seguono + 1;
  }
  return 1;
}



static char *latin1_in_utf8(const char *t, size_t n) {
  char *u = (char *)malloc(n * 2 + 1);
  size_t i;
  size_t j = 0;
  if (u == NULL) {
    return NULL;
  }
  for (i = 0; i < n; i++) {
    unsigned char c = (unsigned char)t[i];
    if (c < 0x80) {
      u[j++] = (char)c;
    } else if (c < 0xA0) {
      u[j++] = '?';
    } else {
      u[j++] = (char)(0xC0 | (c >> 6));
      u[j++] = (char)(0x80 | (c & 0x3F));
    }
  }
  u[j] = '\0';
  return u;
}

static int show_text_file_if_supported(struct menu_item *item) {
  static const char empty_file_message[] = "[Empty file]";
  unsigned row_count = 0;
  int dir_index;
  int truncated;
  char path[300];
  char *line;
  char *text;
  FILE *fp;
  size_t i;
  size_t length;
  struct menu_item *viewer_root;

  if (item == NULL || item->type != BUTTON ||
      item->sub_id != MENU_SUB_PICK_FILE ||
      !text_file_extension_supported(item->str_value)) {
    return 0;
  }

  dir_index = menu_file_item_to_dir_index(item);
  if (dir_index < 0) {
    ui_error("Cannot open text file");
    return 1;
  }
  snprintf(path, sizeof path, "%s",
           fullpath((DirType)dir_index, item->str_value));

  fp = fopen(path, "rb");
  if (fp == NULL) {
    ui_error("Cannot open text file");
    return 1;
  }

  text = (char *)malloc(TEXT_FILE_VIEW_MAX_BYTES + 1U);
  if (text == NULL) {
    fclose(fp);
    ui_error("Out of memory");
    return 1;
  }

  length = fread(text, 1, TEXT_FILE_VIEW_MAX_BYTES, fp);
  if (ferror(fp)) {
    fclose(fp);
    free(text);
    ui_error("Cannot read text file");
    return 1;
  }
  truncated = fgetc(fp) != EOF;
  if (ferror(fp)) {
    fclose(fp);
    free(text);
    ui_error("Cannot read text file");
    return 1;
  }
  fclose(fp);

  if (truncated) {

    size_t k = length, code = 0;
    while (k > 0 && code < 3 && ((unsigned char)text[k - 1] & 0xC0) == 0x80) {
      k--;
      code++;
    }
    if (k > 0 && (unsigned char)text[k - 1] >= 0xC0) {
      const unsigned char c = (unsigned char)text[k - 1];
      if (code < (size_t)(c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1)) {
        length = k - 1;
      }
    }
  }
  sanitize_text_file_contents(text, length);
  text[length] = '\0';
  if (!testo_utf8_valido((const unsigned char *)text, length)) {
    char *u = latin1_in_utf8(text, length);
    if (u != NULL) {
      free(text);
      text = u;
      length = strlen(text);
    }
  }

  viewer_root = ui_push_menu(-1, -1);
  if (viewer_root == NULL) {
    free(text);
    return 1;
  }
  viewer_root->sub_id = MENU_SUB_TEXT_CONTENTS;
  viewer_root->left_right_listener_func = files_left_right_listener;
  ui_menu_add_button(MENU_TEXT, viewer_root, item->str_value);
  ui_menu_add_divider(viewer_root);

  if (length == 0U) {
    add_text_viewer_row(viewer_root, empty_file_message, &row_count,
                        TEXT_FILE_VIEW_MAX_ROWS);
  } else {
    line = text;
    for (i = 0; i < length; i++) {
      if (text[i] != '\n') {
        continue;
      }
      text[i] = '\0';
      if (!add_text_viewer_line(viewer_root, line, &row_count,
                                TEXT_FILE_VIEW_MAX_ROWS - 1U)) {
        truncated = 1;
        break;
      }
      line = text + i + 1U;
    }
    if (i == length && line < text + length &&
        !add_text_viewer_line(viewer_root, line, &row_count,
                              TEXT_FILE_VIEW_MAX_ROWS - 1U)) {
      truncated = 1;
    }
  }

  if (truncated) {
    add_text_viewer_row(viewer_root, TEXT_FILE_VIEW_TRUNCATION_MARKER,
                        &row_count, TEXT_FILE_VIEW_MAX_ROWS);
  }




  free(text);
  return 1;
}



static void menu_machine_reset(int type, int pop);



static void c64u_vol_premuto(struct menu_item *item) {
  const char *dove;
  const char *due;
  char p[260];
  DIR *d;
  int n;

  if (item->id == MENU_C64U_VOL_DEFAULT) {
    for (n = 0; n < 4; n++) {
      c64u_vol[n][0] = '\0';
      c64u_vol_applica(n);
    }
    printf("[C64U] Volumes: quelli di serie\n");
    return;
  }
  n = item->id - MENU_C64U_VOL_SD;
  if (n < 0 || n > 3) {
    return;
  }
  c64u_vol_scelto = n;
  dove = c64u_dos_volume_dove != NULL ? c64u_dos_volume_dove(n) : "SD:/C64U";
  due = strchr(dove, ':');
  snprintf(p, sizeof(p), "%s/", dove);
  d = (due != NULL && (size_t)(due - dove) < sizeof(current_volume_name) - 1) ? opendir(p) : NULL;
  if (d != NULL) {
    closedir(d);
    snprintf(current_volume_name, sizeof(current_volume_name), "%.*s", (int)(due - dove + 1), dove);
    snprintf(current_dir_names[DIR_C64U], sizeof(current_dir_names[DIR_C64U]), "%s", due[1] == '/' ? due + 1 : "/");
  } else {
    strcpy(current_volume_name, default_volume_name);
    strcpy(current_dir_names[DIR_C64U], "/C64U");
  }
  show_files(DIR_C64U, FILTER_DIRS, MENU_C64U_VOL_DIR, 0);
}






static int c64u_vol_usa_la_cartella(void) {
  char *qui = fullpath(DIR_C64U, "");
  int n = c64u_vol_scelto;
  size_t l;

  if (strncmp(qui, "SD:", 3) != 0 && strncmp(qui, "USB", 3) != 0 && strncmp(qui, "NAS:", 4) != 0 && qui[0] != '/') {
    ui_error("Only the SD card, a USB stick or the NAS");
    return -1;
  }
  snprintf(c64u_vol[n], sizeof(c64u_vol[n]), "%s%s", qui[0] == '/' ? "SD:" : "", qui);
  l = strlen(c64u_vol[n]);
  while (l > 1 && c64u_vol[n][l - 1] == '/') {
    c64u_vol[n][--l] = '\0';
  }
  c64u_vol_applica(n);
  printf("[C64U] Volumes: %s = %s\n", c64u_vol_nomi[n], c64u_vol[n]);
  return 0;
}










#define MENU_C64U_VPL_APPLY 25897
#define MENU_C64U_VPL_DEFAULT 25898
static char c64u_vpl_scelto[MAX_STR_VAL_LEN + 64];
static char c64u_vpl_scelto_nome[MAX_STR_VAL_LEN];
static void c64u_uci_tav_dimentica(void);



static void c64u_vpl_tronca(const char *orig, char *buf) {
  char ext[4];
  const char *punto = strrchr(orig, '.');
  char *p;
  size_t l;
  int j = 0;
  if (punto != NULL) {
    for (j = 0; j < 3 && punto[1 + j] != '\0'; j++) {
      ext[j] = punto[1 + j];
    }
  }
  ext[j] = '\0';
  snprintf(buf, 26, "%s", orig);
  p = strrchr(buf, '.');
  if (p != NULL) {
    *p = '\0';
  }
  if (ext[0] != '\0') {
    l = strlen(buf);
    buf[l++] = '.';
    for (j = 0; ext[j] != '\0'; j++) {
      buf[l++] = (char)tolower((unsigned char)ext[j]);
    }
    buf[l] = '\0';
  }
}


static int c64u_vpl_copia(const char *da, const char *a) {
  static char buf[4096];
  FILE *in, *out;
  size_t n;
  int r = 0;
  in = fopen(da, "rb");
  if (in == NULL) {
    return -1;
  }
  out = fopen(a, "wb");
  if (out == NULL) {
    fclose(in);
    return -2;
  }
  while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
    if (fwrite(buf, 1, n, out) != n) {
      r = -3;
      break;
    }
  }
  if (r == 0 && ferror(in)) {
    r = -4;
  }
  fclose(in);
  if (fclose(out) != 0 && r == 0) {
    r = -5;
  }
  return r;
}


static void c64u_vpl_azione(struct menu_item *item) {
  const int id = item->id;
  unsigned int rgb[48];
  char nome[32];
  char a[48];
  char avv[80];
  const char *da;
  int i, r;

  ui_pop_menu();
  if (id == MENU_C64U_VPL_APPLY) {
    if (c64u_vpl_palette == NULL || !c64u_vpl_leggi_da(c64u_vpl_scelto, rgb)) {
      printf("[C64U] Apply Palette: '%s' non e' una tavolozza valida, resta quella di prima\n", c64u_vpl_scelto);
      ui_error("Invalid palette file.");
      return;
    }
    for (i = 0; i < 48; i++) {
      c64u_vpl_palette[i] = rgb[i];
    }
    c64u_uci_tav_dimentica();
    c64u_vpl_applicata = 1;
    emux_change_palette(0, 18);
    printf("[C64U] Apply Palette: '%s' (0 %02x%02x%02x, 1 %02x%02x%02x, 15 %02x%02x%02x), Palette Definition resta '%s'\n",
           c64u_vpl_scelto, rgb[0], rgb[1], rgb[2], rgb[3], rgb[4], rgb[5], rgb[45], rgb[46], rgb[47],
           c64u_vpl_file[0] != '\0' ? c64u_vpl_file : "Off");
    snprintf(avv, sizeof(avv), "PALETTE %s", c64u_vpl_scelto_nome);
    overlay_avviso(avv);
    return;
  }

  mkdir("/C64U", 0777);
  c64u_vpl_tronca(c64u_vpl_scelto_nome, nome);
  snprintf(a, sizeof(a), "/C64U/%s", nome);
  da = strncmp(c64u_vpl_scelto, "SD:", 3) == 0 ? c64u_vpl_scelto + 3 : c64u_vpl_scelto;
  if (strcasecmp(da, a) != 0) {
    r = c64u_vpl_copia(c64u_vpl_scelto, a);
    if (r != 0) {
      printf("[C64U] Set as Default: '%s' -> '%s' non si copia (%d)\n", c64u_vpl_scelto, a, r);
      ui_error("Cannot copy the file");
      return;
    }
  }
  printf("[C64U] Set as Default: '%s' -> '%s'\n", c64u_vpl_scelto, a);
  if (c64u_vpl_item != NULL) {
    c64u_vpl_scelte();
  }
  c64u_uci_tav_dimentica();
  if (!c64u_vpl_applica(nome, 1)) {
    return;
  }
  if (save_settings()) {
    ui_error("Problem saving");
  }
}


static int c64u_vpl_dal_navigatore(struct menu_item *item) {
  struct menu_item *root, *b;
  int dir_index;
  size_t l;

  if (item == NULL || item->type != BUTTON || item->sub_id != MENU_SUB_PICK_FILE || c64u_vpl_item == NULL) {
    return 0;
  }
  l = strlen(item->str_value);
  if (l < 5 || strcasecmp(item->str_value + l - 4, ".vpl") != 0) {
    return 0;
  }
  dir_index = menu_file_item_to_dir_index(item);
  if (dir_index < 0) {
    return 0;
  }
  snprintf(c64u_vpl_scelto, sizeof(c64u_vpl_scelto), "%s", fullpath((DirType)dir_index, item->str_value));
  snprintf(c64u_vpl_scelto_nome, sizeof(c64u_vpl_scelto_nome), "%s", item->str_value);
  root = ui_push_menu(16, 2);
  if (root == NULL) {
    return 1;
  }
  b = ui_menu_add_button(MENU_C64U_VPL_APPLY, root, "Apply Palette");
  b->on_value_changed = c64u_vpl_azione;
  b = ui_menu_add_button(MENU_C64U_VPL_DEFAULT, root, "Set as Default");
  b->on_value_changed = c64u_vpl_azione;
  printf("[C64U] navigatore: '%s', le due azioni (Apply Palette, Set as Default)\n", c64u_vpl_scelto);
  return 1;
}











#define MENU_C64U_CFG_LOAD 25902
#define MENU_C64U_CFG_VIEW 25903
extern int emux_c64u_cartuccia_via(void) __attribute__((weak));
extern int emux_c64u_kernal_serie(void) __attribute__((weak));
extern struct menu_item *sid_model_item[2] __attribute__((weak));
static int c64u_449_standard(int ntsc);
static char c64u_449_file[MAX_STR_VAL_LEN + 64];
static struct menu_item c64u_449_scelta;
extern int c64u_turbo_stato(int quale) __attribute__((weak));
extern int emux_c64u_cartuccia_c_e(void) __attribute__((weak));
extern int emux_c64u_kernal_e_di_serie(void) __attribute__((weak));

static int c64u_449_qui(void) {
  return emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64 && c64u_turbo_imposta != NULL;
}


static int c64u_449_applica(const int *v) {
  int sid = 0;
  int r = 0;

  if (!c64u_595_foto) {
    c64u_595_fotografa();
  }
  c64u_net_da_cfg(v);
  c64u_596_da_cfg(v);

  if (v[C64U_CFG_CARTUCCIA] == 0 && emux_c64u_cartuccia_via != NULL) {
    emux_sid_lascia_la_porta();
    if (emux_c64u_cartuccia_via()) {
      automatici_finiti(1, "cartuccia staccata da un .cfg");
      printf("[C64U] .cfg: la cartuccia si stacca\n");
    }
  }
  if (v[C64U_CFG_KERNAL] == 0 && emux_c64u_kernal_serie != NULL && emux_c64u_kernal_serie()) {
    printf("[C64U] .cfg: il kernal di serie\n");
  }
  c64u_fw_impostazioni(v[C64U_CFG_REU], v[C64U_CFG_REU_MISURA] >= 0 ? 128 << v[C64U_CFG_REU_MISURA] : -1, v[C64U_CFG_AUDIO], v[C64U_CFG_UCI]);
  if (v[C64U_CFG_BADLINE] >= 0 && v[C64U_CFG_BADLINE] != c64u_badline) {
    c64u_badline_applica(v[C64U_CFG_BADLINE]);
  }
  if (v[C64U_CFG_SCPU] >= 0 && v[C64U_CFG_SCPU] != c64u_scpu) {
    c64u_scpu_applica(v[C64U_CFG_SCPU]);
  }
  if (v[C64U_CFG_VELOCITA] >= 0 && v[C64U_CFG_VELOCITA] < C64U_VELOCITA && c64u_velocita[v[C64U_CFG_VELOCITA]] != c64u_mhz) {
    c64u_applica(c64u_velocita[v[C64U_CFG_VELOCITA]]);
  }
  if (v[C64U_CFG_TURBO] >= 0 && v[C64U_CFG_TURBO] != c64u_controllo) {
    c64u_controllo_applica(v[C64U_CFG_TURBO]);
  }
#define C64U_449_SID(quale, dove)        \
  if (v[quale] >= 0 && v[quale] != (dove)) { \
    (dove) = v[quale];                     \
    sid = 1;                               \
  }
  C64U_449_SID(C64U_CFG_SID1, c64u_sid_indirizzo[0])
  C64U_449_SID(C64U_CFG_SID2, c64u_sid_indirizzo[1])
  C64U_449_SID(C64U_CFG_SPLIT, c64u_sid_split)
  C64U_449_SID(C64U_CFG_SPECCHI, c64u_sid_specchi)
  C64U_449_SID(C64U_CFG_PAN1, c64u_sid_pan[0])
  C64U_449_SID(C64U_CFG_PAN2, c64u_sid_pan[1])
  C64U_449_SID(C64U_CFG_VOL_MASTER, c64u_mix_vol[0])
  C64U_449_SID(C64U_CFG_VOL1, c64u_mix_vol[1])
  C64U_449_SID(C64U_CFG_VOL2, c64u_mix_vol[2])
  C64U_449_SID(C64U_CFG_VOL_SL, c64u_mix_vol[3])
  C64U_449_SID(C64U_CFG_VOL_SR, c64u_mix_vol[4])
  C64U_449_SID(C64U_CFG_PAN_SL, c64u_mix_pan[0])
  C64U_449_SID(C64U_CFG_PAN_SR, c64u_mix_pan[1])
  C64U_449_SID(C64U_CFG_VOL_D1, c64u_dt_vol[0])
  C64U_449_SID(C64U_CFG_VOL_D2, c64u_dt_vol[1])
  C64U_449_SID(C64U_CFG_VOL_TR, c64u_dt_vol[2])
  C64U_449_SID(C64U_CFG_VOL_TW, c64u_dt_vol[3])
  C64U_449_SID(C64U_CFG_PAN_D1, c64u_dt_pan[0])
  C64U_449_SID(C64U_CFG_PAN_D2, c64u_dt_pan[1])
  C64U_449_SID(C64U_CFG_PAN_TR, c64u_dt_pan[2])
  C64U_449_SID(C64U_CFG_PAN_TW, c64u_dt_pan[3])
  C64U_449_SID(C64U_CFG_FILTRO, c64u_us[0][0])
  C64U_449_SID(C64U_CFG_FILTRO2, c64u_us[1][0])
  C64U_449_SID(C64U_CFG_RISONANZA1, c64u_us[0][1])
  C64U_449_SID(C64U_CFG_RISONANZA2, c64u_us[1][1])
  C64U_449_SID(C64U_CFG_COMBINATE1, c64u_us[0][2])
  C64U_449_SID(C64U_CFG_COMBINATE2, c64u_us[1][2])
  C64U_449_SID(C64U_CFG_DIGI1, c64u_us[0][3])
  C64U_449_SID(C64U_CFG_DIGI2, c64u_us[1][3])
  C64U_449_SID(C64U_CFG_PLAYER_AUTO, c64u_player_auto)
  C64U_449_SID(C64U_CFG_PLAYER_US, c64u_player_us)
#undef C64U_449_SID
  if (sid) {
    c64u_sid_voci_valori();
    c64u_sid_applica();
  }


  if (v[C64U_CFG_FILTRO] >= 0 && sid_model_item != NULL && sid_model_item[0] != NULL && !sid_model_item[0]->disabled) {
    const int vecchio = sid_model_item[0]->value == MENU_SID_MODEL_6581;
    const int voluto = v[C64U_CFG_FILTRO] >= 2;
    if (vecchio != voluto) {
      sid_model_item[0]->value = voluto ? MENU_SID_MODEL_6581 : MENU_SID_MODEL_8580;
      emux_handle_menu_change(sid_model_item[0]);
    }
  }


  if (v[C64U_CFG_STANDARD] >= 0) {
    static const unsigned char sessanta[6] = {0, 1, 1, 0, 1, 0};
    r = c64u_449_standard(sessanta[v[C64U_CFG_STANDARD] % 6]) < 0 ? -1 : 0;
  }
  return r;
}






#define C64U_519_REGISTRO "/CFG-LOG.TXT"
#define C64U_519_SECONDI 5
static int c64u_519_ntsc(void);
static int c64u_519_chiesti[C64U_CFG_QUANTE];
static int c64u_519_riletti[C64U_CFG_QUANTE];
static char c64u_519_file[MAX_STR_VAL_LEN + 64];
static int c64u_519_passati = -1;
static int c64u_519_da_dire = 0;

static void c64u_519_rileggi(int *v) {
  char nome[24];
  int k, n = 0, reu = 0, geo = 0, misura = 0, bene;

  for (k = 0; k < C64U_CFG_QUANTE; k++) {
    v[k] = C64U_CFG_NON_SI_SA;
  }
  v[C64U_CFG_STANDARD] = c64u_519_ntsc();
  if (c64u_turbo_stato != NULL) {
    v[C64U_CFG_TURBO] = c64u_turbo_stato(0);
    v[C64U_CFG_VELOCITA] = C64U_CFG_NON_PRESA;
    n = c64u_turbo_stato(1);
    for (k = 0; k < C64U_VELOCITA; k++) {
      if (c64u_velocita[k] == n) {
        v[C64U_CFG_VELOCITA] = k;
      }
    }
    v[C64U_CFG_BADLINE] = c64u_turbo_stato(2);
  }
  v[C64U_CFG_SCPU] = c64u_scpu;
  v[C64U_CFG_AUDIO] = c64u_audio;
  v[C64U_CFG_UCI] = c64u_uci;
  v[C64U_CFG_PLAYER_AUTO] = c64u_player_auto;
  v[C64U_CFG_PLAYER_US] = c64u_player_us;
  c64u_net_rileggi(v);
  c64u_596_rileggi(v);
  if (emux_c64u_cartuccia_c_e != NULL) {
    v[C64U_CFG_CARTUCCIA] = emux_c64u_cartuccia_c_e() ? 1 : 0;
  }
  if (emux_c64u_kernal_e_di_serie != NULL) {
    v[C64U_CFG_KERNAL] = emux_c64u_kernal_e_di_serie() ? 0 : 1;
  }
  extern int resources_get_int(const char *name, int *value_return) __attribute__((weak));
  if (resources_get_int == NULL) {
    return;
  }
  if (resources_get_int("REU", &reu) == 0 && resources_get_int("GEORAM", &geo) == 0) {
    v[C64U_CFG_REU] = reu ? 1 : (geo ? 2 : 0);
  }
  if (resources_get_int("REUsize", &misura) == 0) {
    v[C64U_CFG_REU_MISURA] = C64U_CFG_NON_PRESA;
    for (k = 0; k < 8; k++) {
      if (128 << k == misura) {
        v[C64U_CFG_REU_MISURA] = k;
      }
    }
  }
  if (sid_ultisid_guarda != NULL && c64u_us_motore) {
    static const unsigned char quali[2][4] = {{C64U_CFG_FILTRO, C64U_CFG_RISONANZA1, C64U_CFG_COMBINATE1, C64U_CFG_DIGI1}, {C64U_CFG_FILTRO2, C64U_CFG_RISONANZA2, C64U_CFG_COMBINATE2, C64U_CFG_DIGI2}};
    for (k = 0; k < 8; k++) {
      v[quali[k / 4][k % 4]] = sid_ultisid_guarda(k / 4, k % 4);
    }
  } else if (resources_get_int("SidModel", &n) == 0) {
    v[C64U_CFG_FILTRO] = n == 0 ? 2 : 0;
  }

  if (c64u_sid_nel_lettore != 1 && resources_get_int("SidStereo", &n) == 0) {
    bene = n + 1 == c64u_sid_quanti;
    for (k = 1; bene && k < c64u_sid_quanti; k++) {
      snprintf(nome, sizeof(nome), "Sid%dAddressStart", k + 1);
      bene = resources_get_int(nome, &n) == 0 && n == c64u_sid_ind[k];
    }
    v[C64U_CFG_SID1] = bene ? c64u_sid_indirizzo[0] : C64U_CFG_NON_PRESA;
    v[C64U_CFG_SID2] = bene ? c64u_sid_indirizzo[1] : C64U_CFG_NON_PRESA;
    v[C64U_CFG_SPLIT] = bene ? c64u_sid_split : C64U_CFG_NON_PRESA;
    v[C64U_CFG_SPECCHI] = bene ? c64u_sid_specchi : C64U_CFG_NON_PRESA;
    v[C64U_CFG_PAN1] = bene ? c64u_sid_pan[0] : C64U_CFG_NON_PRESA;
    v[C64U_CFG_PAN2] = bene ? c64u_sid_pan[1] : C64U_CFG_NON_PRESA;

    if (sid_c64u_mixer_guarda != NULL && c64u_audio_mixer_guarda != NULL) {
      int sid_ok = 1, au_ok = 1;
      for (k = 0; k < c64u_sid_quanti; k++) {
        sid_ok &= sid_c64u_mixer_guarda(k, 0) == (c64u_mix_due ? c64u_sid_g[k][0] : C64U_MIX_SERIE) && sid_c64u_mixer_guarda(k, 1) == (c64u_mix_due ? c64u_sid_g[k][1] : C64U_MIX_SERIE);
      }
      for (k = 0; k < 4; k++) {
        au_ok &= c64u_audio_mixer_guarda(k) == c64u_mix_guadagno(c64u_mix_vol[3 + k / 2], c64u_mix_pan[k / 2], k % 2);
      }
      v[C64U_CFG_VOL_MASTER] = sid_ok && au_ok ? c64u_mix_vol[0] : C64U_CFG_NON_PRESA;
      v[C64U_CFG_VOL1] = sid_ok ? c64u_mix_vol[1] : C64U_CFG_NON_PRESA;
      v[C64U_CFG_VOL2] = sid_ok ? c64u_mix_vol[2] : C64U_CFG_NON_PRESA;
      v[C64U_CFG_VOL_SL] = au_ok ? c64u_mix_vol[3] : C64U_CFG_NON_PRESA;
      v[C64U_CFG_VOL_SR] = au_ok ? c64u_mix_vol[4] : C64U_CFG_NON_PRESA;
      v[C64U_CFG_PAN_SL] = au_ok ? c64u_mix_pan[0] : C64U_CFG_NON_PRESA;
      v[C64U_CFG_PAN_SR] = au_ok ? c64u_mix_pan[1] : C64U_CFG_NON_PRESA;
    }
    if (drive_sound_c64u_guarda != NULL && datasette_sound_c64u_guarda != NULL) {
      for (k = 0; k < 4; k++) {
        const int uguali = k < 2 ? drive_sound_c64u_guarda(k, 0) == c64u_dt_guadagno(k, 0) && drive_sound_c64u_guarda(k, 1) == c64u_dt_guadagno(k, 1)
                                 : datasette_sound_c64u_guarda(k - 2, 0) == c64u_dt_guadagno(k, 0) && datasette_sound_c64u_guarda(k - 2, 1) == c64u_dt_guadagno(k, 1);
        v[C64U_CFG_VOL_D1 + k] = uguali ? c64u_dt_vol[k] : C64U_CFG_NON_PRESA;
        v[C64U_CFG_PAN_D1 + k] = uguali ? c64u_dt_pan[k] : C64U_CFG_NON_PRESA;
      }
    }
  }
}



static int c64u_519_registra(const char *cfg, const char *programma, const int *chiesti, int standard) {
  const char *nome = programma != NULL ? strrchr(programma, '/') : NULL;
  char come[MAX_STR_VAL_LEN + 32];
  int v[C64U_CFG_QUANTE];
  int k, male, qualcuna = 0;

  c64u_519_rileggi(v);
  if (standard < 0) {
    v[C64U_CFG_STANDARD] = geo_std();
  }
  if (programma != NULL) {
    snprintf(come, sizeof(come), "da solo, con %s", nome != NULL ? nome + 1 : programma);
  } else {
    snprintf(come, sizeof(come), "con Load Settings");
  }
  male = c64u_cfg_registro(C64U_519_REGISTRO, cfg, come, chiesti, v);
  printf("[C64U] CFG-LOG.TXT: %s: %d non andate\n", cfg, male);
  for (k = 0; k < C64U_CFG_QUANTE; k++) {
    c64u_519_chiesti[k] = chiesti[k];
    qualcuna |= chiesti[k] >= 0;
  }
  snprintf(c64u_519_file, sizeof(c64u_519_file), "%s", cfg);
  c64u_519_passati = qualcuna ? 0 : -1;
  c64u_519_da_dire = 0;
  return male;
}


static void c64u_519_riguarda(int menu) {
  const int hz = is_ntsc() ? 60 : 50;
  int v[C64U_CFG_QUANTE];
  int k, male = 0, secondi;

  if (c64u_519_passati < 0 || (!menu && ++c64u_519_passati < C64U_519_SECONDI * hz)) {
    return;
  }
  c64u_519_rileggi(v);
  if (!menu && c64u_519_chiesti[C64U_CFG_STANDARD] >= 0 && v[C64U_CFG_STANDARD] == C64U_CFG_NON_SI_SA && c64u_519_passati < 20 * hz) {
    return;
  }
  v[C64U_CFG_CARTUCCIA] = C64U_CFG_NON_SI_SA;
  secondi = c64u_519_passati / hz;
  c64u_519_passati = -1;
  for (k = 0; k < C64U_CFG_QUANTE; k++) {
    c64u_519_riletti[k] = v[k];
    male += c64u_cfg_a_posto(k, c64u_519_chiesti[k], v[k]) == 0;
  }
  printf("[C64U] CFG-LOG.TXT: %s: dopo %d secondi, %d diverse\n", c64u_519_file, secondi, male);
  if (menu || male > 0) {
    c64u_cfg_registro_dopo(C64U_519_REGISTRO, c64u_519_file, secondi, c64u_519_chiesti, v);
  } else {
    c64u_519_da_dire = secondi;
  }
}

static void c64u_519_menu_aperto(void) {
  if (c64u_519_da_dire > 0) {
    c64u_cfg_registro_dopo(C64U_519_REGISTRO, c64u_519_file, c64u_519_da_dire, c64u_519_chiesti, c64u_519_riletti);
    c64u_519_da_dire = 0;
  }
  c64u_519_riguarda(1);
}

#include "menu_c64u_rete.inc"


static void c64u_449_avvio(const char *percorso) {
  char cfg[MAX_STR_VAL_LEN + 64];
  char avviso[32];
  const char *nome;
  struct c64u_cfg c;
  int r, male;

  if (!c64u_449_qui() || !c64u_cfg_associato(percorso, cfg, sizeof(cfg))) {
    return;
  }
  if (c64u_firmware) {
    printf("[C64U] .cfg: %s c'e', ma comanda il C64U Firmware\n", cfg);
    c64u_cfg_registro(C64U_519_REGISTRO, cfg, "NON letto: col C64U Firmware acceso i .cfg li fa valere lui, dal suo menu", NULL, NULL);
    return;
  }
  if (c64u_cfg_leggi(cfg, &c, NULL, NULL) != 0) {
    c64u_cfg_registro(C64U_519_REGISTRO, cfg, "NON letto: il file non si apre", NULL, NULL);
    return;
  }
  printf("[C64U] .cfg: %s: %d voci, %d saltate, %d sbagliate\n", cfg, c.messe, c.altrove, c.errori);
  if (c.messe == 0) {
    c64u_519_registra(cfg, percorso, c.valore, 0);
    return;
  }
  r = c64u_449_applica(c.valore);
  c64u_596_testi(&c);
  male = c64u_519_registra(cfg, percorso, c.valore, r);
  c64u_596_dopo_il_cfg(percorso, c.valore);
  nome = strrchr(cfg, '/');
  if (male > 0) {
    snprintf(avviso, sizeof(avviso), "C64U SETTINGS: %d NOT SET", male);
  } else {
    snprintf(avviso, sizeof(avviso), "C64U SETTINGS: %.16s", nome != NULL ? nome + 1 : cfg);
  }
  overlay_avviso(avviso);
}

struct c64u_449_finestra {
  struct menu_item *root;
  unsigned int righe;
  const struct c64u_cfg *c;
  int finali[C64U_CFG_QUANTE];
  const char *sezione;
};



static void c64u_449_sezione(struct c64u_449_finestra *f) {
  char riga[80];
  const char *che;

  if (f->c->sezione == NULL || f->c->sezione == f->sezione) {
    return;
  }
  f->sezione = f->c->sezione;
  if (c64u_cfg_sezione_nostra(f->sezione)) {
    snprintf(riga, sizeof(riga), "[%s]", f->sezione);
    add_text_viewer_row(f->root, riga, &f->righe, TEXT_FILE_VIEW_MAX_ROWS);
    return;
  }
  snprintf(riga, sizeof(riga), "[%s]%s", f->sezione, "  (no effect here)");
  add_text_viewer_line(f->root, riga, &f->righe, TEXT_FILE_VIEW_MAX_ROWS);
  che = c64u_cfg_che_cosa_e(f->sezione, 0);
  if (che[0] != '\0') {
    add_text_viewer_row(f->root, che, &f->righe, TEXT_FILE_VIEW_MAX_ROWS);
  }
}

static void c64u_449_riga(int tipo, const char *testo, void *ctx) {
  struct c64u_449_finestra *f = (struct c64u_449_finestra *)ctx;
  char riga[420];
  char valore[40];

  c64u_449_sezione(f);

  snprintf(riga, sizeof(riga), "%s%s%s", tipo == 1 ? "(skipped) " : "", testo, tipo == 3 && c64u_cfg_sezione_nostra(f->c->sezione) ? "  (no effect here)" : "");
  add_text_viewer_line(f->root, riga, &f->righe, TEXT_FILE_VIEW_MAX_ROWS);
  if (tipo == 2 && f->c->voce >= 0 && f->finali[f->c->voce] >= 0) {

    c64u_cfg_scelta(f->c->voce, f->finali[f->c->voce], valore, sizeof(valore));
    snprintf(riga, sizeof(riga), "  (another line sets it: %s)", valore);
    add_text_viewer_line(f->root, riga, &f->righe, TEXT_FILE_VIEW_MAX_ROWS);
  }
}


static void c64u_449_carica(void) {
  struct c64u_449_finestra f;
  struct c64u_cfg c;
  char conto[60];
  int r = 0;

  if (c64u_cfg_leggi(c64u_449_file, &c, NULL, NULL) != 0) {
    ui_error("Cannot open the file");
    return;
  }
  if (c.messe > 0) {
    r = c64u_449_applica(c.valore);
  }
  c64u_596_testi(&c);
  c64u_519_registra(c64u_449_file, NULL, c.valore, r);
  f.c = &c;
  memcpy(f.finali, c.valore, sizeof(f.finali));
  printf("[C64U] Load Settings: %s: %d voci, %d saltate, %d sbagliate\n", c64u_449_file, c.messe, c.altrove, c.errori);
  printf("[522] %d voci del C64U che qui non cambiano niente\n", c.ignorate);
  f.righe = 0;
  f.root = ui_push_menu(-1, -1);
  if (f.root == NULL) {
    return;
  }
  ui_menu_add_button(MENU_TEXT, f.root, c64u_449_scelta.str_value);
  ui_menu_add_divider(f.root);
  add_text_viewer_row(f.root, c.errori > 0 ? "There were errors." : (c.messe + c.ignorate > 0 ? "Loading configuration successful!" : "No settings for this machine."),
                      &f.righe, TEXT_FILE_VIEW_MAX_ROWS);
  f.sezione = NULL;
  snprintf(conto, sizeof(conto), "%d set, %d not here, %d wrong", c.messe, c.ignorate + c.altrove, c.errori);
  add_text_viewer_row(f.root, conto, &f.righe, TEXT_FILE_VIEW_MAX_ROWS);
  if (r < 0) {
    add_text_viewer_row(f.root, "System Mode cannot change now.", &f.righe, TEXT_FILE_VIEW_MAX_ROWS);
  }
  add_text_viewer_row(f.root, "Details in CFG-LOG.TXT", &f.righe, TEXT_FILE_VIEW_MAX_ROWS);
  add_text_viewer_row(f.root, "", &f.righe, TEXT_FILE_VIEW_MAX_ROWS);
  c64u_cfg_leggi(c64u_449_file, &c, c64u_449_riga, &f);
}


static void c64u_449_azione(struct menu_item *item) {
  const int id = item->id;

  ui_pop_menu();
  if (id == MENU_C64U_CFG_VIEW) {
    show_text_file_if_supported(&c64u_449_scelta);
  } else {
    c64u_449_carica();
  }
}


static int c64u_449_dal_navigatore(struct menu_item *item) {
  struct menu_item *root, *b;
  int dir_index;

  if (item == NULL || item->type != BUTTON || item->sub_id != MENU_SUB_PICK_FILE || !c64u_449_qui() || c64u_firmware || !c64u_cfg_e_cfg(item->str_value)) {
    return 0;
  }
  dir_index = menu_file_item_to_dir_index(item);
  if (dir_index < 0) {
    return 0;
  }
  snprintf(c64u_449_file, sizeof(c64u_449_file), "%s", fullpath((DirType)dir_index, item->str_value));
  c64u_449_scelta = *item;
  root = ui_push_menu(16, 2);
  if (root == NULL) {
    return 1;
  }
  b = ui_menu_add_button(MENU_C64U_CFG_LOAD, root, "Load Settings");
  b->on_value_changed = c64u_449_azione;
  b = ui_menu_add_button(MENU_C64U_CFG_VIEW, root, "View");
  b->on_value_changed = c64u_449_azione;
  printf("[C64U] navigatore: '%s', le due azioni (Load Settings, View)\n", c64u_449_file);
  return 1;
}























#define MENU_C64U_REU_LOAD 25920
#define MENU_C64U_REU_OK 25921
static char c64u_reu_file[MAX_STR_VAL_LEN + 64];


static void c64u_reu_letto(struct menu_item *item) {
  ui_pop_menu();
}

extern void emux_reu_dimentica_file(void) __attribute__((weak));





static long reu_carica(const char *percorso) {
  char dove[MAX_STR_VAL_LEN + 128];
  struct stat info;
  long byte;
  int esito;

  if (snprintf(dove, sizeof(dove), "%s", percorso) >= (int)sizeof(dove) || stat(dove, &info) != 0 || S_ISDIR(info.st_mode) || info.st_size <= 0) {
    return -1;
  }
  byte = info.st_size > 0x1000000 ? 0x1000000 : (long)info.st_size;
  ui_avanza_apri("Loading REU file..", (unsigned long)byte);
  esito = emux_handle_reu_image_change(dove);
  ui_avanza_chiudi();
  return esito == 0 ? byte : -1;
}


static void reu_resoconto(long byte, void (*fatto)(struct menu_item *)) {
  struct menu_item *root = ui_push_menu(36, 3), *b;
  char riga[48];

  if (root == NULL) {
    return;
  }
  snprintf(riga, sizeof(riga), "Bytes loaded: %ld ($%08lx)", byte, byte);
  ui_menu_add_read_only_heading(root, riga);
  ui_menu_add_divider(root);
  b = ui_menu_add_button(MENU_C64U_REU_OK, root, "OK");
  b->on_value_changed = fatto;
  ui_focus_item(b);
}


static void reu_letto_e_via(struct menu_item *item) {
  ui_pop_all_and_toggle();
}

static void c64u_reu_azione(struct menu_item *item) {
  long byte;

  ui_pop_menu();
  byte = reu_carica(c64u_reu_file);
  if (byte < 0) {
    ui_error("Failed to attach REU image");
    return;
  }
  if (emux_reu_dimentica_file != NULL) {
    emux_reu_dimentica_file();
  }
  printf("[C64U] Load into REU: '%s', %ld byte\n", c64u_reu_file, byte);
  reu_resoconto(byte, c64u_reu_letto);
}








static int c64u_690_coppia(const char *programma, char *reu, size_t max) {
  const char *barra = strrchr(programma, '/');
  char cartella[MAX_STR_VAL_LEN + 128];
  struct dirent *ep;
  DIR *dp;
  size_t l;
  int prg = 0, quanti = 0;

  l = barra != NULL ? (size_t)(barra - programma) + 1 : 0;
  if (l == 0 || l >= sizeof(cartella)) {
    return 0;
  }
  memcpy(cartella, programma, l);
  cartella[l] = '\0';
  dp = opendir(cartella);
  if (dp == NULL) {
    return 0;
  }
  while (prg < 2 && quanti < 2 && (ep = readdir(dp)) != NULL) {
    const size_t n = strlen(ep->d_name);

    if (ep->d_type == DT_DIR || ep->d_name[0] == '.' || n < 5) {
      continue;
    }
    if (strcasecmp(ep->d_name + n - 4, ".prg") == 0) {
      prg++;
    } else if (strcasecmp(ep->d_name + n - 4, ".reu") == 0) {
      quanti += snprintf(reu, max, "%s%s", cartella, ep->d_name) < (int)max ? 1 : 2;
    }
  }
  closedir(dp);
  return prg == 1 && quanti == 1;
}







#define MENU_C64_UCI 26040
extern int c64u_uci_u2 __attribute__((weak));
extern int c64u_dos_parti_da(const char *percorso) __attribute__((weak));
static struct menu_item *menu_trova_reu(void);
int menu_lettore_sid_attivo(void);

static void uci_768_via(void) {
  if (!uci_768_mia) {
    return;
  }
  uci_768_mia = 0;
  if (!emux_c64u) {
    c64u_uci_accendi(0);
  } else if (c64u_uci != uci_768_prima) {
    c64u_uci_applica(uci_768_prima);
  }
  c64u_dos_parti_da(NULL);
}

static void voce_768_metti(struct menu_item *v, int valore) {
  if (v->value != valore) {
    v->value = valore;
    if (v->on_value_changed) {
      v->on_value_changed(v);
    }
  }
}


static int reu_768_accendi(unsigned long byte) {
  struct menu_item *r = menu_trova_reu();
  struct menu_item *m = r != NULL ? ui_find_item_by_id(menu_radice->first_child, emux_c64u ? 25889   : MENU_REU_SIZE) : NULL;
  int n = 0;

  if (r == NULL || m == NULL || r->disabled || m->disabled) {
    return 0;
  }
  while (n < 7 && (0x20000ul << n) < byte) {
    n++;
  }
  if (m->value < n) {
    voce_768_metti(m, n);
  }
  voce_768_metti(r, 1);
  return r->value == 1 && m->value >= n;
}


static int reu_768_conta(const char *programma, unsigned long *grande) {
  const char *barra = strrchr(programma, '/');
  char via[MAX_STR_VAL_LEN + 384];
  struct dirent *ep;
  struct stat info;
  DIR *dp;
  size_t l, n;
  int quanti = 0;

  *grande = 0;
  l = barra != NULL ? (size_t)(barra - programma) + 1 : 0;
  if (l == 0 || l >= MAX_STR_VAL_LEN) {
    return 0;
  }
  memcpy(via, programma, l);
  via[l] = '\0';
  dp = opendir(via);
  if (dp == NULL) {
    return 0;
  }
  while ((ep = readdir(dp)) != NULL && (quanti < 2 || *grande < 0x1000000ul)) {
    n = strlen(ep->d_name);
    if (ep->d_type == DT_DIR || ep->d_name[0] == '.' || n < 5 || strcasecmp(ep->d_name + n - 4, ".reu") != 0 || l + n >= sizeof(via)) {
      continue;
    }
    strcpy(via + l, ep->d_name);
    if (stat(via, &info) == 0 && info.st_size > 0) {
      quanti++;
      if ((unsigned long)info.st_size > *grande) {
        *grande = (unsigned long)info.st_size;
      }
    }
  }
  closedir(dp);
  return quanti;
}

static void uci_768_serie(const char *percorso) {
  unsigned long grande;

  if ((!emux_c64u && !c64_uci) || c64u_uci_accendi == NULL || c64u_dos_parti_da == NULL || reu_768_conta(percorso, &grande) < 2 || !reu_768_accendi(grande)) {
    return;
  }
  uci_768_mia = 1;
  uci_768_prima = c64u_uci;
  if (!emux_c64u) {
    c64u_uci_accendi(1);
  } else if (!c64u_uci) {
    c64u_uci_applica(1);
  }
  c64u_dos_parti_da(percorso);
  overlay_avviso("COMMAND INTERFACE ON");
  printf("[REU] piu' file .reu accanto a '%s': REU accesa, Command Interface accesa\n", percorso);
}

static void c64u_684_reu_accanto(const char *percorso) {
  char reu[MAX_STR_VAL_LEN + 128];
  struct stat info;
  size_t l;
  long byte;

  uci_768_via();
  if (percorso == NULL || emux_machine_class != BMC64_MACHINE_CLASS_C64 || emux_max_machine() || (emux_c64u && (!c64u_449_qui() || c64u_firmware))) {
    return;
  }
  l = strlen(percorso);
  if (l < 5 || l >= sizeof(reu) || strcasecmp(percorso + l - 4, ".prg") != 0) {
    return;
  }
  memcpy(reu, percorso, l - 4);
  strcpy(reu + l - 4, ".reu");
  if (stat(reu, &info) != 0 && !c64u_690_coppia(percorso, reu, sizeof(reu))) {
    uci_768_serie(percorso);
    return;
  }
  byte = reu_carica(reu);
  if (byte < 0) {
    overlay_avviso("REU FILE NOT LOADED");
    return;
  }
  if (emux_reu_dimentica_file != NULL) {
    emux_reu_dimentica_file();
  }
  printf("[C64U] il .reu accanto al programma: '%s', %ld byte\n", reu, byte);
}

#include "menu_c64u_voci.inc"


static void c64_uci_cambiato(struct menu_item *item) {
  c64_uci = item->value ? 1 : 0;
  if (!c64_uci) {
    uci_768_via();
  }
}

static void c64_uci_voci(struct menu_item *root) {
  struct menu_item *f, *dopo;

  c64_uci_voce = NULL;
  if (emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || emux_max_machine() || menu_lettore_sid_attivo() || c64u_uci_accendi == NULL || c64u_dos_parti_da == NULL ||
      (f = c64u_324_cartella(root, "Ram Expansion Unit (REU)")) == NULL) {
    return;
  }
  dopo = c64u_324_cartella(f, "Ram Image (optional)");
  c64_uci_voce = ui_menu_add_multiple_choice(MENU_C64_UCI, f, "Command Interface");
  c64_uci_voce->num_choices = 2;
  strcpy(c64_uci_voce->choices[0], "Off");
  strcpy(c64_uci_voce->choices[1], "Auto");
  c64_uci_voce->choice_ints[1] = 1;
  c64_uci_voce->value = c64_uci;
  c64_uci_voce->on_value_changed = c64_uci_cambiato;
  if (dopo != NULL && c64u_324_stacca(f, c64_uci_voce)) {
    c64u_324_metti(f, c64_uci_voce, dopo);
  }
}


static void c64_uci_avvio(void) {
  static const char *const dove[4] = {"SD:", "USB:", "USB2:", "USB3:"};
  int n;

  if (c64_uci_voce == NULL) {
    return;
  }
  c64_uci_voce->value = c64_uci;
  if (&c64u_uci_u2 != NULL) {
    c64u_uci_u2 = 1;
  }
  for (n = 0; n < 4 && c64u_dos_volume_metti != NULL; n++) {
    c64u_dos_volume_metti(n, dove[n]);
  }
}


static int c64u_reu_dal_navigatore(struct menu_item *item) {
  struct menu_item *root, *b;
  int dir_index;
  size_t l;

  if (item == NULL || item->type != BUTTON || item->sub_id != MENU_SUB_PICK_FILE || !c64u_449_qui() || c64u_firmware || item->id == MENU_REU_ATTACH_IMAGE_FILE ||
      item->id == MENU_REU_SAVE_IMAGE_AS_FILE) {
    return 0;
  }
  l = strlen(item->str_value);
  if (l < 5 || strcasecmp(item->str_value + l - 4, ".reu") != 0) {
    return 0;
  }
  dir_index = menu_file_item_to_dir_index(item);
  if (dir_index < 0) {
    return 0;
  }
  snprintf(c64u_reu_file, sizeof(c64u_reu_file), "%s", fullpath((DirType)dir_index, item->str_value));
  root = ui_push_menu(20, 2);
  if (root == NULL) {
    return 1;
  }
  b = ui_menu_add_button(MENU_C64U_REU_LOAD, root, "Load into REU");
  b->on_value_changed = c64u_reu_azione;
  b = ui_menu_add_button(MENU_C64U_PRELOAD_QUESTO, root, "Preload on Startup");
  b->on_value_changed = c64u_596_questo;
  printf("[C64U] navigatore: '%s', Load into REU\n", c64u_reu_file);
  return 1;
}



extern int bmc_istantanea_schermo __attribute__((weak));
int bmc_c128_schermo_scelto(void);
static void menu_value_changed(struct menu_item *item);

int bmc_c128_schermo_scelto(void) {
  return active_display_item != NULL ? active_display_item->value : 0;
}

static void istantanea_schermo_del_c128(void) {
  int v;
  if (&bmc_istantanea_schermo == NULL || active_display_item == NULL) {
    return;
  }
  v = bmc_istantanea_schermo;
  bmc_istantanea_schermo = -1;
  if ((v == MENU_ACTIVE_DISPLAY_VICII || v == MENU_ACTIVE_DISPLAY_VDC) && v != active_display_item->value &&
      (active_display_item->value == MENU_ACTIVE_DISPLAY_VICII || active_display_item->value == MENU_ACTIVE_DISPLAY_VDC)) {
    active_display_item->value = v;
    menu_value_changed(active_display_item);
  }
}





#define ISTANTANEA_ACCANTO "bmc64-ng.sn~"
int bmc_istantanea_non_ci_sta = 0;
int bmc_istantanea_altro = 0;
int bmc_istantanea_macchina = 0;
extern int _link(const char *da, const char *a);

extern int zipsd_di(const char *p);
extern int zipsd_volume_locale(const char *p);



static int copia_nella_voce(const char *da, const char *a) {
  FILE *f = fopen(da, "rb"), *g = f != NULL ? fopen(a, "wb") : NULL;
  char *pezzo = malloc(32768);
  size_t n;
  int bene = f != NULL && g != NULL && pezzo != NULL;

  while (bene && (n = fread(pezzo, 1, 32768, f)) > 0) {
    bene = fwrite(pezzo, 1, n, g) == n;
  }
  if (f != NULL) {
    fclose(f);
  }
  if (g != NULL && fclose(g) != 0) {
    bene = 0;
  }
  free(pezzo);
  return bene ? 0 : -1;
}

static int salva_istantanea(const char *percorso) {
  static char vero[1024], accanto[1024];
  const char *barra = strrchr(percorso, '/');
  size_t cartella = barra != NULL ? (size_t)(barra - percorso) + 1 : 0;
  struct stat st;
  int r;

  snprintf(vero, sizeof(vero), "%s", percorso);
  if (stat(vero, &st) != 0 || cartella + sizeof(ISTANTANEA_ACCANTO) > sizeof(accanto)) {
    return emux_save_state(vero);
  }
  if (zipsd_volume_locale(vero) && zipsd_di(vero) == 1) {
    r = emux_save_state("/" ISTANTANEA_ACCANTO);
    if (r >= 0 && copia_nella_voce("/" ISTANTANEA_ACCANTO, vero) != 0) {
      r = -1;
    }
    remove("/" ISTANTANEA_ACCANTO);
    return r;
  }
  memcpy(accanto, vero, cartella);
  strcpy(accanto + cartella, ISTANTANEA_ACCANTO);
  r = emux_save_state(accanto);
  if (r >= 0) {
    if (_link(accanto, vero) == 0) {
      return r;
    }
    remove(vero);
    if (_link(accanto, vero) == 0) {
      return r;
    }
  }
  remove(accanto);
  if (r >= 0 || bmc_istantanea_non_ci_sta) {
    r = emux_save_state(vero);
  }
  return r;
}



static void carica_istantanea(const char *percorso) {
  static char p[MAX_STR_VAL_LEN];

  snprintf(p, sizeof(p), "%s", percorso);
  ui_info("Loading...");
  sid_lista_ferma();
  bmc_istantanea_altro = 0;
  bmc_istantanea_macchina = 0;
  if (emux_load_state(p) < 0) {
    ui_pop_menu();
    if (bmc_istantanea_altro && !emux_max_machine()) {
      ui_error(bmc_istantanea_altro > 2 ? "This snapshot was saved in %s: reset the machine, then load it again." : "This snapshot was saved in %s: press ALT + H, then load it again.",
               bmc_istantanea_altro & 1 ? "PAL" : "NTSC");
    } else {

      ui_error(emux_max_machine() && (bmc_istantanea_macchina || bmc_istantanea_altro) ? "Not a MAX Machine snapshot:\nC64, or saved by an older version" : "Load snapshot failed");
    }
  } else {
    istantanea_schermo_del_c128();
    ui_pop_all_and_toggle();
  }
  sid_aggiorna_righe();
}


static int avvia_istantanea(const char *percorso) {
  if (!estensione_e(percorso, snap_filt_ext[0] + 1)) {
    return 0;
  }
  carica_istantanea(percorso);
  return 1;
}

static void select_file(struct menu_item *item) {
  if (item->id == MENU_FM_FILE) {
    fm_azioni(item);
    return;
  }

  if (c64u_449_dal_navigatore(item)) {
    return;
  }

  if (c64u_reu_dal_navigatore(item)) {
    return;
  }

  if (show_text_file_if_supported(item)) {
    return;
  }

  if (c64u_vpl_dal_navigatore(item)) {
    return;
  }
  switch (item->id) {

     case MENU_REU_ATTACH_IMAGE_FILE: {
       const long byte = reu_carica(fullpath(DIR_REU, item->str_value));

       if (byte >= 0) {
         reu_resoconto(byte, reu_letto_e_via);
       } else {
         ui_error("Failed to attach REU image");
       }
       return;
     }
     case MENU_REU_SAVE_IMAGE_AS_FILE: {
       char *path;
       int esito;
       if (item->type == TEXTFIELD && strlen(item->str_value) == 0) {
         ui_error("Empty filename");
         return;
       }


       if (item->type == TEXTFIELD && !menu_nome_nuovo(item->str_value, ".reu")) {
         return;
       }
       path = fullpath(DIR_REU, item->str_value);
       esito = emux_save_reu_image(path);
       if (esito == 0) {
         ui_pop_all_and_toggle();
       } else if (esito == -2) {
         ui_error("RAM Expansion is not enabled");
       } else if (esito == -3) {
         ui_error("RAM Expansion memory is unavailable");
       } else {
         printf("REU image save failed (%d): %s\n", esito, path);
         ui_error("Unable to create REU image\n%s", path);
       }
       return;
     }
     case MENU_C64U_VOL_DIR:
       if (c64u_vol_usa_la_cartella() == 0) {
         ui_pop_menu();
       }
       return;
     case MENU_IEC_DIR:
       emux_set_iec_dir(unit, fullpath(DIR_IEC, ""));


       last_iec_dir[unit-8][0] = '\0';
       accoda(last_iec_dir[unit-8], sizeof(last_iec_dir[unit-8]),
              fullpath(DIR_IEC, ""));
       if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU) {


         for (int k = 0; k < 4; k++) {
           if (k != unit - 8) {
             strcpy(last_iec_dir[k], last_iec_dir[unit - 8]);
           }
         }
       }
       ui_pop_menu();
       return;
     case MENU_LOAD_SNAP_FILE:
       carica_istantanea(fullpath(DIR_SNAPS, item->str_value));
       return;
     case MENU_DEFAULT_DISK_FILE:

       default_disk_set_image(fullpath(DIR_DISKS, item->str_value));
       ui_pop_menu();
       return;
     case MENU_DISK_FILE: {





       // Perform the attach
       ui_info("Attaching...");
       if (attacca_dal_menu(unit, 0, item->str_value,
                            fullpath(DIR_DISKS, item->str_value)) < 0) {
         ui_pop_menu();
         ui_error("Failed to attach disk image");
       } else {
         ui_pop_all_and_toggle();
       }
       return;
     }
     case MENU_DISK_FILE_1: {


       int esito;
       ui_info("Attaching...");
       esito = attacca_dal_menu(unit, 1, item->str_value,
                                fullpath(DIR_DISKS, item->str_value));
       if (esito < 0) {
         ui_pop_menu();
         ui_error(esito == -2 ? "Not a dual drive"
                              : "Failed to attach disk image");
       } else {
         ui_pop_all_and_toggle();
       }
       return;
     }
     case MENU_DRIVE_ROM_FILE_1541:
     case MENU_DRIVE_ROM_FILE_1541II:
     case MENU_DRIVE_ROM_FILE_1551:
     case MENU_DRIVE_ROM_FILE_1571:
     case MENU_DRIVE_ROM_FILE_1581:
     case MENU_DRIVE_ROM_FILE_CMDHD:
     case MENU_DRIVE_ROM_FILE_2031:
     case MENU_DRIVE_ROM_FILE_2040:
     case MENU_DRIVE_ROM_FILE_3040:
     case MENU_DRIVE_ROM_FILE_4040:
     case MENU_DRIVE_ROM_FILE_1001:
       {

         int esito = emux_handle_rom_change(item, fullpath);
         // Two pops necessary here.
         ui_pop_menu();
         ui_pop_menu();
         if (esito < 0) {
           ui_error(esito == -2 ? "Copy the ROM to the SD card first" : "ROM not loaded - kept the old one");
         }
       }
       return;
     case MENU_TAPE_FILE:
       ui_info("Attaching...");
       if (emux_attach_tape_image(fullpath(DIR_TAPES, item->str_value)) < 0) {
         ui_pop_menu();
         ui_error("Failed to attach tape image");
       } else {
         ui_pop_all_and_toggle();
       }
       return;
     // NOTE: ROMs can't be fullpath or VICE complains.
     case MENU_SCPU_ROM_FILE:
     case MENU_KERNAL_FILE:
     case MENU_BASIC_FILE:
     case MENU_CHARGEN_FILE:
     case MENU_C128_LOAD_KERNAL_FILE:
     case MENU_C128_LOAD_BASIC_HI_FILE:
     case MENU_C128_LOAD_BASIC_LO_FILE:
     case MENU_C128_LOAD_CHARGEN_FILE:
     case MENU_C128_LOAD_64_KERNAL_FILE:
     case MENU_C128_LOAD_64_BASIC_FILE:
     case MENU_C128_INTFUNC_FILE:
     case MENU_DTV_FLASH_FILE:
       {
         const int id_rom = item->id;
         char nome_rom[MAX_STR_VAL_LEN];
         snprintf(nome_rom, sizeof(nome_rom), "%s", item->str_value);
         int esito = emux_handle_rom_change(item, fullpath);
         ui_pop_all_and_toggle();
         if (esito < 0) {
           ui_error(esito == -3 ? "The DTV flash image has its own ROMs" :
                    esito == -2 ? "Copy the ROM to the SD card first" : "ROM not loaded - kept the old one");
         } else if (id_rom == MENU_SCPU_ROM_FILE ||
                    (id_rom == MENU_KERNAL_FILE &&
                     emux_machine_class == BMC64_MACHINE_CLASS_SCPU64)) {






           printf("[SCPU] ROM della SuperCPU nuova (%s): reset duro\n", nome_rom);
           menu_machine_reset(0 /* hard */, 0 /* pop */);
         }
       }
       return;
     case MENU_SID_FILE:



       ui_info("Loading SID (up to 15 s)...");
       if (emux_sid_carica(fullpath(DIR_SIDS, item->str_value)) < 0) {
         ui_pop_menu();
         ui_error("Not a valid SID file");
       } else {
         sid_lista_ferma();
         sid_ora_e_durate(fullpath(DIR_SIDS, item->str_value));
         sid_aggiorna_righe();
         overlay_avviso(emux_sid_chi_suona(0));
         ui_pop_all_and_toggle();
       }
       return;
     case MENU_AUTOSTART_FILE:
       menu_autostart_nome(item->str_value);
       return;
     case MENU_LOADPRG_FILE:
       {
         char *dove;



         modello_secondo_immagine(item->str_value, 8);
         dove = fullpath(DIR_PRGS, item->str_value);
         lettore_sid_via_per_l_avvio();
         ui_info("Loading...");
         porta_dal_nome(dove);
         memoria_dal_nome(dove);
         c64u_449_avvio(dove);
         c64u_684_reu_accanto(dove);
         dove = fullpath(DIR_PRGS, item->str_value);
         if (emux_load_prg_file(dove) < 0) {
           ui_pop_menu();
           ui_error("Failed to load:\n%s", dove);
         } else {
           ui_pop_all_and_toggle();
         }
       }
       return;
     case MENU_C64_CART_FILE:
     case MENU_C64_CART_8K_FILE:
     case MENU_C64_CART_16K_FILE:
     case MENU_C64_CART_ULTIMAX_FILE:
     case MENU_C128_CART_FROM_FILE:
     case MENU_VIC20_CART_DETECT_FILE:
     case MENU_VIC20_CART_GENERIC_FILE:
     case MENU_VIC20_CART_16K_2000_FILE:
     case MENU_VIC20_CART_16K_4000_FILE:
     case MENU_VIC20_CART_16K_6000_FILE:
     case MENU_VIC20_CART_8K_A000_FILE:
     case MENU_VIC20_CART_4K_B000_FILE:
     case MENU_VIC20_CART_BEHRBONZ_FILE:
     case MENU_VIC20_CART_UM_FILE:
     case MENU_VIC20_CART_FP_FILE:
     case MENU_VIC20_CART_MEGACART_FILE:
     case MENU_VIC20_CART_FINAL_EXPANSION_FILE:
     case MENU_PLUS4_CART_FILE:
     case MENU_PLUS4_CART_C0_LO_FILE:
     case MENU_PLUS4_CART_C0_HI_FILE:
     case MENU_PLUS4_CART_C1_LO_FILE:
     case MENU_PLUS4_CART_C1_HI_FILE:
     case MENU_PLUS4_CART_C2_LO_FILE:
     case MENU_PLUS4_CART_C2_HI_FILE:
       attach_cart(item->id, item);
       return;
    case MENU_IDE64_IMAGE_1_FILE:
    case MENU_IDE64_IMAGE_2_FILE:
    case MENU_IDE64_IMAGE_3_FILE:
    case MENU_IDE64_IMAGE_4_FILE:


      if (emux_machine_class == BMC64_MACHINE_CLASS_C64 ||
          emux_machine_class == BMC64_MACHINE_CLASS_SCPU64) {
        if (emux_handle_ide64_image_change(
                item->id - MENU_IDE64_IMAGE_1_FILE + 1,
                fullpath(DIR_DISKS, item->str_value)) == 0) {
          ui_pop_all_and_toggle();
        } else {
          ui_error("Failed to set IDE64 image");
        }
      }
      return;
     default:
       break;
  }

  // Handle saving snapshots.
  if (item->id == MENU_SAVE_SNAP_FILE) {
    char *fname = item->str_value;
    if (item->type == TEXTFIELD) {
      // Scrub the filename before passing it along
      fname = item->str_value;
      if (strlen(fname) == 0) {
        ui_error("Empty filename");
        return;
      } else if (strlen(fname) > MAX_FN_NAME) {
        ui_error("Too long");
        return;
      }
      char *dot = strrchr(fname, '.');
      if (dot == NULL || strcasecmp(dot, snap_filt_ext[0]) != 0) {
        if (strlen(fname) + 4 <= MAX_FN_NAME) {
          strcat(fname, snap_filt_ext[0]);
        } else {
          ui_error("Too long");
          return;
        }
      }
    }
    ui_info("Saving...");
    if (salva_istantanea(fullpath(DIR_SNAPS, fname)) < 0) {
      ui_pop_menu();
      ui_error(bmc_istantanea_non_ci_sta ? "Not saved: no free space"
                                         : "Save snapshot failed");
    } else {





      ricerca_scelto_dir = DIR_SNAPS;
      strncpy(ricerca_scelto, fname, sizeof(ricerca_scelto) - 1);
      ricerca_scelto[sizeof(ricerca_scelto) - 1] = '\0';
      ui_pop_all_and_toggle();
    }
  }

  // Handle creating empty disk
  else if (item->id >= MENU_CREATE_D64_FILE &&
           item->id <= MENU_CREATE_DHD_FILE) {
    emux_create_disk(item, fullpath);
  }

  // Handle creating empty tape
  else if (item->id == MENU_CREATE_TAP_FILE) {
    emux_create_tape(item, fullpath);
  }
}

// Utility to determine current dir index from a menu file item
static int menu_file_item_to_dir_index(struct menu_item *item) {
  int index;
  switch (item->id) {
  case MENU_LOAD_SNAP_FILE:
  case MENU_SAVE_SNAP_FILE:
    return DIR_SNAPS;
  case MENU_DEFAULT_DISK_FILE:
  case MENU_DISK_FILE:
  case MENU_DISK_FILE_1:
  case MENU_IDE64_IMAGE_1_FILE:
  case MENU_IDE64_IMAGE_2_FILE:
  case MENU_IDE64_IMAGE_3_FILE:
  case MENU_IDE64_IMAGE_4_FILE:
  case MENU_CREATE_D64_FILE:
  case MENU_CREATE_D67_FILE:
  case MENU_CREATE_D71_FILE:
  case MENU_CREATE_D80_FILE:
  case MENU_CREATE_D81_FILE:
  case MENU_CREATE_D82_FILE:
  case MENU_CREATE_D1M_FILE:
  case MENU_CREATE_D2M_FILE:
  case MENU_CREATE_D4M_FILE:
  case MENU_CREATE_G64_FILE:
  case MENU_CREATE_G71_FILE:
  case MENU_CREATE_P64_FILE:
  case MENU_CREATE_X64_FILE:
  case MENU_CREATE_DHD_FILE:
    return DIR_DISKS;
  case MENU_TAPE_FILE:
  case MENU_CREATE_TAP_FILE:
    return DIR_TAPES;
  case MENU_C64_CART_FILE:
  case MENU_C64_CART_8K_FILE:
  case MENU_C64_CART_16K_FILE:
  case MENU_C64_CART_ULTIMAX_FILE:
  case MENU_C128_CART_FROM_FILE:
  case MENU_VIC20_CART_DETECT_FILE:
  case MENU_VIC20_CART_GENERIC_FILE:
  case MENU_VIC20_CART_16K_2000_FILE:
  case MENU_VIC20_CART_16K_4000_FILE:
  case MENU_VIC20_CART_16K_6000_FILE:
  case MENU_VIC20_CART_8K_A000_FILE:
  case MENU_VIC20_CART_4K_B000_FILE:
  case MENU_VIC20_CART_BEHRBONZ_FILE:
  case MENU_VIC20_CART_UM_FILE:
  case MENU_VIC20_CART_FP_FILE:
  case MENU_VIC20_CART_MEGACART_FILE:
  case MENU_VIC20_CART_FINAL_EXPANSION_FILE:
  case MENU_PLUS4_CART_FILE:
  case MENU_PLUS4_CART_C0_LO_FILE:
  case MENU_PLUS4_CART_C0_HI_FILE:
  case MENU_PLUS4_CART_C1_LO_FILE:
  case MENU_PLUS4_CART_C1_HI_FILE:
  case MENU_PLUS4_CART_C2_LO_FILE:
  case MENU_PLUS4_CART_C2_HI_FILE:
    return DIR_CARTS;


  case MENU_REU_ATTACH_IMAGE_FILE:
  case MENU_REU_SAVE_IMAGE_AS_FILE:
    return DIR_REU;
  case MENU_SCPU_ROM_FILE:
  case MENU_KERNAL_FILE:
  case MENU_BASIC_FILE:
  case MENU_CHARGEN_FILE:
  case MENU_DRIVE_ROM_FILE_1541:
  case MENU_DRIVE_ROM_FILE_1541II:
  case MENU_DRIVE_ROM_FILE_1551:
  case MENU_DRIVE_ROM_FILE_1571:
  case MENU_DRIVE_ROM_FILE_1581:
  case MENU_DRIVE_ROM_FILE_CMDHD:
  case MENU_DRIVE_ROM_FILE_2031:
  case MENU_DRIVE_ROM_FILE_2040:
  case MENU_DRIVE_ROM_FILE_3040:
  case MENU_DRIVE_ROM_FILE_4040:
  case MENU_DRIVE_ROM_FILE_1001:
  case MENU_C128_LOAD_KERNAL_FILE:
  case MENU_C128_LOAD_BASIC_HI_FILE:
  case MENU_C128_LOAD_BASIC_LO_FILE:
  case MENU_C128_LOAD_CHARGEN_FILE:
  case MENU_C128_LOAD_64_KERNAL_FILE:
  case MENU_C128_LOAD_64_BASIC_FILE:
  case MENU_C128_INTFUNC_FILE:
  case MENU_DTV_FLASH_FILE:
    return DIR_ROMS;



  case MENU_SID_FILE:
    return DIR_SIDS;
  case MENU_FM_FILE:
    return DIR_FILES;
  case MENU_AUTOSTART_FILE:
  case MENU_LOADPRG_FILE:
    return DIR_PRGS;
  case MENU_IEC_DIR:
    return DIR_IEC;
  case MENU_C64U_VOL_DIR:
    return DIR_C64U;
  default:
    return -1;
  }
}

// Utility function to re-list same type of files given
// a file item.




static struct menu_item *relist_files_after_dir_change(const int id) {
  struct menu_item *root = NULL;

  switch (id) {
  case MENU_LOAD_SNAP_FILE:
    root = show_files(DIR_SNAPS, FILTER_SNAP, id, 1);
    break;
  case MENU_SAVE_SNAP_FILE:
    root = show_files(DIR_SNAPS, FILTER_SNAP, id, 1);
    break;
  case MENU_DEFAULT_DISK_FILE:
  case MENU_DISK_FILE:
  case MENU_DISK_FILE_1:
  case MENU_IDE64_IMAGE_1_FILE:
  case MENU_IDE64_IMAGE_2_FILE:
  case MENU_IDE64_IMAGE_3_FILE:
  case MENU_IDE64_IMAGE_4_FILE:
  case MENU_CREATE_D64_FILE:
  case MENU_CREATE_D67_FILE:
  case MENU_CREATE_D71_FILE:
  case MENU_CREATE_D80_FILE:
  case MENU_CREATE_D81_FILE:
  case MENU_CREATE_D82_FILE:
  case MENU_CREATE_D1M_FILE:
  case MENU_CREATE_D2M_FILE:
  case MENU_CREATE_D4M_FILE:
  case MENU_CREATE_G64_FILE:
  case MENU_CREATE_G71_FILE:
  case MENU_CREATE_P64_FILE:
  case MENU_CREATE_X64_FILE:
  case MENU_CREATE_DHD_FILE:
    root = show_files(DIR_DISKS, lista_filtro, id, 1);
    break;
  case MENU_TAPE_FILE:
  case MENU_CREATE_TAP_FILE:
    root = show_files(DIR_TAPES, FILTER_TAPE, id, 1);
    break;
  case MENU_C64_CART_FILE:
    root = show_files(DIR_CARTS, FILTER_CART, id, 1);
    break;
  case MENU_REU_ATTACH_IMAGE_FILE:

    root = show_files(DIR_REU, FILTER_REU, id, 1);
    break;
  case MENU_REU_SAVE_IMAGE_AS_FILE:
    root = show_files(DIR_REU, FILTER_NONE, id, 1);
    break;
  case MENU_C64_CART_8K_FILE:
  case MENU_C64_CART_16K_FILE:
  case MENU_C64_CART_ULTIMAX_FILE:
  case MENU_C128_CART_FROM_FILE:
  case MENU_VIC20_CART_DETECT_FILE:
  case MENU_VIC20_CART_GENERIC_FILE:
  case MENU_VIC20_CART_16K_2000_FILE:
  case MENU_VIC20_CART_16K_4000_FILE:
  case MENU_VIC20_CART_16K_6000_FILE:
  case MENU_VIC20_CART_8K_A000_FILE:
  case MENU_VIC20_CART_4K_B000_FILE:
  case MENU_VIC20_CART_BEHRBONZ_FILE:
  case MENU_VIC20_CART_UM_FILE:
  case MENU_VIC20_CART_FP_FILE:
  case MENU_VIC20_CART_MEGACART_FILE:
  case MENU_VIC20_CART_FINAL_EXPANSION_FILE:
  case MENU_PLUS4_CART_FILE:
  case MENU_PLUS4_CART_C0_LO_FILE:
  case MENU_PLUS4_CART_C0_HI_FILE:
  case MENU_PLUS4_CART_C1_LO_FILE:
  case MENU_PLUS4_CART_C1_HI_FILE:
  case MENU_PLUS4_CART_C2_LO_FILE:
  case MENU_PLUS4_CART_C2_HI_FILE:
    root = show_files(DIR_CARTS, lista_filtro, id, 1);
    break;
  case MENU_SCPU_ROM_FILE:
  case MENU_KERNAL_FILE:
  case MENU_BASIC_FILE:
  case MENU_CHARGEN_FILE:
  case MENU_C128_LOAD_KERNAL_FILE:
  case MENU_C128_LOAD_BASIC_HI_FILE:
  case MENU_C128_LOAD_BASIC_LO_FILE:
  case MENU_C128_LOAD_CHARGEN_FILE:
  case MENU_C128_LOAD_64_KERNAL_FILE:
  case MENU_C128_LOAD_64_BASIC_FILE:
  case MENU_C128_INTFUNC_FILE:
  case MENU_DTV_FLASH_FILE:
  case MENU_DRIVE_ROM_FILE_1541:
  case MENU_DRIVE_ROM_FILE_1541II:
  case MENU_DRIVE_ROM_FILE_1551:
  case MENU_DRIVE_ROM_FILE_1571:
  case MENU_DRIVE_ROM_FILE_1581:
  case MENU_DRIVE_ROM_FILE_CMDHD:
  case MENU_DRIVE_ROM_FILE_2031:
  case MENU_DRIVE_ROM_FILE_2040:
  case MENU_DRIVE_ROM_FILE_3040:
  case MENU_DRIVE_ROM_FILE_4040:
  case MENU_DRIVE_ROM_FILE_1001:
    root = show_files(DIR_ROMS, FILTER_NONE, id, 1);
    break;
  case MENU_AUTOSTART_FILE:
    root = show_files(DIR_PRGS, filtro_autostart(), id, 1);
    break;
  case MENU_LOADPRG_FILE:
    root = show_files(DIR_PRGS, FILTER_PRGS, id, 1);
    break;
  case MENU_IEC_DIR:
    root = show_files(DIR_IEC, FILTER_DIRS, id, 1);
    break;
  case MENU_C64U_VOL_DIR:
    root = show_files(DIR_C64U, FILTER_DIRS, id, 1);
    break;
  case MENU_SID_FILE:
    root = show_files(DIR_SIDS, FILTER_SID, id, 1);
    break;
  case MENU_FM_FILE:
    root = show_files(DIR_FILES, FILTER_NONE, id, 1);
    break;
  default:
    break;
  }
  return root;
}












static void rilista_stessa_finestra(struct menu_item *item, int quanti_pop) {
  int era_osd = ui_osd_attivo();
  struct menu_item *nuovo;
  const int id = item->id;
  int i;

  for (i = 0; i < quanti_pop; i++) {
    ui_pop_menu();
  }
  fop_rilista = 1;
  nuovo = relist_files_after_dir_change(id);
  fop_rilista = 0;
  if (era_osd && nuovo != NULL) {
    nuovo->on_popped_off = glob_osd_popped;
    ui_enable_osd();
  }
}

static void up_dir(struct menu_item *item) {
  int i;
  int dir_index = menu_file_item_to_dir_index(item);
  if (dir_index < 0)
    return;
  // Remove last directory from current_dir_names
  i = strlen(current_dir_names[dir_index]) - 1;
  while (current_dir_names[dir_index][i] != '/' && i > 0)
    i--;
  current_dir_names[dir_index][i] = '\0';
  if (strlen(current_dir_names[dir_index]) == 0) {
    strcpy(current_dir_names[dir_index], "/");
  }
  rilista_stessa_finestra(item, 1);
}






static struct menu_item *csdb_cerca_campo;
static int csdb_cerca_lista_id;
static int csdb_cerca_dir;
static struct menu_item *csdb_cerca_categoria;
static int csdb_cerca_cat_scelta;








static const char *const categorie_ricerca[4] = {"All", "Demos", "Games", "Other"};

static void categoria_cambiata(struct menu_item *item) {
  (void)item;
}

static struct menu_item *categoria_aggiungi(struct menu_item *root, int scelta) {
  struct menu_item *c = ui_menu_add_multiple_choice(MENU_ID_DO_NOTHING, root, "Category");
  int i;

  if (c == NULL) {
    return NULL;
  }
  c->num_choices = 4;
  for (i = 0; i < 4; i++) {
    snprintf(c->choices[i], sizeof(c->choices[i]), "%s", categorie_ricerca[i]);
    c->choice_ints[i] = i;
  }
  c->value = scelta >= 0 && scelta < 4 ? scelta : 0;
  c->on_value_changed = categoria_cambiata;
  return c;
}

static void csdb_cerca_chiuso(struct menu_item *vecchia, struct menu_item *nuova) {
  (void)vecchia;
  (void)nuova;
  csdb_cerca_campo = NULL;
  csdb_cerca_categoria = NULL;
}

static void csdb_cerca_mostra(struct menu_item *item, int dir_index) {


  char qui[600];
  int con_categoria;
  struct menu_item *root;
  struct menu_item *riga;

  snprintf(qui, sizeof(qui), "CSDB:%s", current_dir_names[dir_index]);
  con_categoria = csdb_categorie_qui(qui);
  root = ui_push_menu(36, con_categoria ? 8 : 7);
  if (root == NULL) {
    return;
  }
  csdb_cerca_lista_id = item->id;
  csdb_cerca_dir = dir_index;
  root->on_popped_off = csdb_cerca_chiuso;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "Search CSDb releases");
  riga->disabled = 1;
  ui_menu_add_divider(root);
  csdb_cerca_campo = ui_menu_add_text_field_limit(MENU_FILE_RENAME_NAME, root, "Find", "", 32);
  if (csdb_cerca_campo != NULL) {
    csdb_cerca_campo->textfield_gap = 3;
  }
  csdb_cerca_categoria = con_categoria ? categoria_aggiungi(root, csdb_cerca_cat_scelta) : NULL;
  ui_menu_add_button(MENU_FILE_RENAME_OK, root, "Search");
  ui_menu_add_button(MENU_FILE_RENAME_CANCEL, root, "Cancel");
  ui_select_first_interactive_item();
}


static void csdb_cerca_applica(void) {
  char parola[MAX_STR_VAL_LEN];
  char cartella[160] = "";
  struct menu_item finta;
  int r, cat;

  if (csdb_cerca_campo == NULL) {
    return;
  }
  snprintf(parola, sizeof(parola), "%s", csdb_cerca_campo->str_value);
  cat = csdb_cerca_categoria != NULL ? csdb_cerca_categoria->value : 0;
  if (cat < 0 || cat > 3) {
    cat = 0;
  }
  if (csdb_cerca_categoria != NULL) {
    csdb_cerca_cat_scelta = cat;
  }
  printf("[CSDB] categoria della ricerca: %s\n", categorie_ricerca[cat]);
  ui_info("CSDb: searching...");
  {
    char dove[600];
    snprintf(dove, sizeof(dove), "CSDB:%s", current_dir_names[csdb_cerca_dir]);
    r = csdb_cerca_cat(dove, parola, cat, cartella, sizeof(cartella));
  }
  ui_pop_menu();
  printf("[CSDB] ricerca '%s': %d '%s' %s\n", parola, r, cartella, csdb_errore());
  if (r != 0) {
    sito_errore("CSDB: %s", csdb_errore());
    return;
  }
  ui_pop_menu();
  snprintf(current_dir_names[csdb_cerca_dir], sizeof(current_dir_names[csdb_cerca_dir]), "/%s", cartella);
  memset(&finta, 0, sizeof(finta));
  finta.id = csdb_cerca_lista_id;
  rilista_stessa_finestra(&finta, 1);

  if (csdb_avviso()[0] != '\0') {
    printf("[CSDB] avviso: %s\n", csdb_avviso());
    ui_info("%s", csdb_avviso());
  }
}


static int csdb_cerca_evento(struct menu_item *item) {
  if (csdb_cerca_campo == NULL) {
    return 0;
  }
  if (item->id == MENU_FILE_RENAME_NAME) {
    if (ui_value_changed_by_return()) {
      csdb_cerca_applica();
    }
    return 1;
  }
  if (item->id == MENU_FILE_RENAME_OK) {
    csdb_cerca_applica();
    return 1;
  }
  if (item->id == MENU_FILE_RENAME_CANCEL) {
    ui_pop_menu();
    return 1;
  }
  return 0;
}






static int csdb_email_lista_id;

static void csdb_email_chiuso(struct menu_item *vecchia, struct menu_item *nuova) {
  (void)vecchia;
  (void)nuova;
  csdb_email_campo = NULL;
}

static void csdb_email_mostra(struct menu_item *item) {
  struct menu_item *root = ui_push_menu(36, 8);
  struct menu_item *riga;

  if (root == NULL) {
    return;
  }
  csdb_email_lista_id = item->id;
  root->on_popped_off = csdb_email_chiuso;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "CSDb asks for your e-mail");
  riga->disabled = 1;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "(sent with each request)");
  riga->disabled = 1;
  ui_menu_add_divider(root);
  csdb_email_campo = ui_menu_add_text_field_limit(MENU_FILE_RENAME_NAME, root, "E-mail", "", 63);
  if (csdb_email_campo != NULL) {
    csdb_email_campo->textfield_gap = 3;
  }
  ui_menu_add_button(MENU_FILE_RENAME_OK, root, "OK");
  ui_menu_add_button(MENU_FILE_RENAME_CANCEL, root, "Cancel");
  ui_select_first_interactive_item();
  printf("[CSDB] il riquadro dell'e-mail\n");
}


static void csdb_email_nel_campo(struct menu_item *campo) {
  if (campo != NULL) {
    snprintf(campo->str_value, MAX_STR_VAL_LEN, "%s", csdb_email());
    campo->value = (int)strlen(campo->str_value);
  }
}


static void csdb_email_applica(void) {
  struct menu_item finta;
  int r;

  if (csdb_email_campo == NULL) {
    return;
  }
  r = csdb_email_imposta(csdb_email_campo->str_value);
  if (r != 0 || !csdb_email_c_e()) {
    ui_error("CSDB: %s", r == -2 ? "the card can't be written" : "not an e-mail address");
    return;
  }
  csdb_email_nel_campo(csdb_email_item);
  ui_pop_menu();
  if (csdb_entra_nel_volume()) {
    memset(&finta, 0, sizeof(finta));
    finta.id = csdb_email_lista_id;
    rilista_stessa_finestra(&finta, 2);
  }
}


static int csdb_email_evento(struct menu_item *item) {
  if (csdb_email_campo == NULL) {
    return 0;
  }
  if (item->id == MENU_FILE_RENAME_NAME) {
    if (ui_value_changed_by_return()) {
      csdb_email_applica();
    }
    return 1;
  }
  if (item->id == MENU_FILE_RENAME_OK) {
    csdb_email_applica();
    return 1;
  }
  if (item->id == MENU_FILE_RENAME_CANCEL) {
    ui_pop_menu();
    return 1;
  }
  return 0;
}


static void csdb_email_dal_campo(struct menu_item *item) {
  const int r = csdb_email_imposta(item->str_value);

  if (r == -1) {
    ui_error("CSDB: not an e-mail address");
  } else if (r != 0) {
    ui_error("CSDB: the card can't be written");
  }
  csdb_email_nel_campo(item);
}


static void csdb_dal_bottone(struct menu_item *item) {
  if (!csdb_email_c_e()) {
    csdb_email_mostra(item);
    return;
  }
  if (csdb_entra_nel_volume()) {
    rilista_stessa_finestra(item, 2);
  }
}


static int nella_radice_o_macchina(const char *dir) {
  if (strcmp(dir, "/") == 0) {
    return 1;
  }
  return dir[0] == '/' && strchr(dir + 1, '/') == NULL && mac_di(dir + 1) >= 0;
}





static int csdb_cartella_di_macchina(const char *dir) {
  return dir[0] == '/' && dir[1] != '\0' && strchr(dir + 1, '/') == NULL && csdb_e_cartella_macchina(dir + 1);
}


static int csdb_entra_in(struct menu_item *item, int dir_index) {
  char p[600];

  if (strcmp(current_volume_name, "CSDB:") != 0) {
    return 0;
  }

  if ((nella_radice_o_macchina(current_dir_names[dir_index]) || csdb_cartella_di_macchina(current_dir_names[dir_index])) &&
      strcmp(item->str_value, CSDB_VOCE_CERCA) == 0) {
    csdb_cerca_mostra(item, dir_index);
    return 1;
  }
  snprintf(p, sizeof(p), "CSDB:%s%s%s", current_dir_names[dir_index], finisce_con_slash(current_dir_names[dir_index]) ? "" : "/",
           item->str_value);
  if (csdb_serve_rete(p)) {
    int r;
    ui_info("CSDb: loading...");
    r = csdb_prepara(p);
    ui_pop_menu();
    if (r != 0) {
      sito_errore("CSDB: %s", csdb_errore());
      return 1;
    }
  }
  return 0;
}






struct altra_ricerca {
  const char *volume;
  const char *voce;
  const char *titolo;
  const char *sito;

  int (*cerca)(const char *dove, const char *termine, char *cartella, int max);
  const char *(*errore)(void);

  int (*cerca_cat)(const char *dove, const char *termine, int cat, char *cartella, int max);
};

static int hvsc_cerca_da(const char *dove, const char *termine, char *cartella, int max) {
  (void)dove;
  return hvsc_cerca(termine, cartella, max);
}
static int p4w_cerca_da(const char *dove, const char *termine, char *cartella, int max) {
  (void)dove;
  return p4w_cerca(termine, cartella, max);
}
static int p4w_cerca_cat_da(const char *dove, const char *termine, int cat, char *cartella, int max) {
  (void)dove;
  return p4w_cerca_cat(termine, cat, cartella, max);
}

static const struct altra_ricerca altre_ricerche[] = {
  {"E8B:", E8B_VOCE_CERCA, "Search Edicola8bit games", "Edicola8bit", e8b_cerca_in, e8b_errore, NULL},
  {"HVSC:", HVSC_VOCE_CERCA, "Search HVSC tunes", "HVSC", hvsc_cerca_da, hvsc_errore, NULL},

  {"P4W:", P4W_VOCE_CERCA, "Search Plus/4 World", "Plus4World", p4w_cerca_da, p4w_errore, p4w_cerca_cat_da},
  {"ZIM:", ARCHIVI_VOCE_ZIM, "Search Zimmers files", "Zimmers", archivi_cerca, archivi_errore, NULL},
  {"ARC:", ARCHIVI_VOCE_ARC, "Search the collection", "Archive.org", archivi_cerca, archivi_errore, NULL},
  {"C64COM:", ARCHIVI_VOCE_C64COM, "Search C64.COM", "C64.COM", archivi_cerca, archivi_errore, archivi_cerca_cat},
  {"SCENE:", ARCHIVI_VOCE_SCENE, "Search scene.org files", "scene.org", archivi_cerca, archivi_errore, NULL},
  {"POUET:", ARCHIVI_VOCE_POUET, "Search Pouet productions", "Pouet", archivi_cerca, archivi_errore, archivi_cerca_cat},
};

static const struct altra_ricerca *altra_cerca;
static struct menu_item *altra_cerca_campo;
static int altra_cerca_lista_id;
static int altra_cerca_dir;
static struct menu_item *altra_cerca_categoria;
static int altra_cerca_cat_scelta;

static void altra_cerca_chiuso(struct menu_item *vecchia, struct menu_item *nuova) {
  (void)vecchia;
  (void)nuova;
  altra_cerca_campo = NULL;
  altra_cerca = NULL;
  altra_cerca_categoria = NULL;
}

static void altra_cerca_mostra(const struct altra_ricerca *a, struct menu_item *item, int dir_index) {
  struct menu_item *root = ui_push_menu(36, a->cerca_cat != NULL ? 8 : 7);
  struct menu_item *riga;

  if (root == NULL) {
    return;
  }
  altra_cerca = a;
  altra_cerca_lista_id = item->id;
  altra_cerca_dir = dir_index;
  root->on_popped_off = altra_cerca_chiuso;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, a->titolo);
  riga->disabled = 1;
  ui_menu_add_divider(root);
  altra_cerca_campo = ui_menu_add_text_field_limit(MENU_FILE_RENAME_NAME, root, "Find", "", 32);
  if (altra_cerca_campo != NULL) {
    altra_cerca_campo->textfield_gap = 3;
  }
  altra_cerca_categoria = a->cerca_cat != NULL ? categoria_aggiungi(root, altra_cerca_cat_scelta) : NULL;
  ui_menu_add_button(MENU_FILE_RENAME_OK, root, "Search");
  ui_menu_add_button(MENU_FILE_RENAME_CANCEL, root, "Cancel");
  ui_select_first_interactive_item();
}





















static void altra_cerca_applica(void) {
  char parola[MAX_STR_VAL_LEN];
  char cartella[160] = "";
  const struct altra_ricerca *a = altra_cerca;
  struct menu_item finta;
  int r;

  if (altra_cerca_campo == NULL || a == NULL) {
    return;
  }
  snprintf(parola, sizeof(parola), "%s", altra_cerca_campo->str_value);
  {
    int cat = altra_cerca_categoria != NULL ? altra_cerca_categoria->value : 0;
    char dove[600];
    if (cat < 0 || cat > 3) {
      cat = 0;
    }
    if (altra_cerca_categoria != NULL) {
      altra_cerca_cat_scelta = cat;
      printf("[CERCA] %s, categoria della ricerca: %s\n", a->sito, categorie_ricerca[cat]);
    }
    ui_info("%s: searching...", a->sito);
    snprintf(dove, sizeof(dove), "%s%s", a->volume, current_dir_names[altra_cerca_dir]);
    r = cat > 0 && a->cerca_cat != NULL ? a->cerca_cat(dove, parola, cat, cartella, sizeof(cartella))
                                        : a->cerca(dove, parola, cartella, sizeof(cartella));
  }
  ui_pop_menu();
  printf("[CERCA] %s '%s': %d '%s' %s\n", a->sito, parola, r, cartella, a->errore());
  if (r != 0) {
    sito_errore("%s: %s", a->sito, a->errore());
    return;
  }
  ui_pop_menu();
  snprintf(current_dir_names[altra_cerca_dir], sizeof(current_dir_names[altra_cerca_dir]), "/%s", cartella);
  memset(&finta, 0, sizeof(finta));
  finta.id = altra_cerca_lista_id;
  rilista_stessa_finestra(&finta, 1);
}


static int altra_cerca_evento(struct menu_item *item) {
  if (altra_cerca_campo == NULL) {
    return 0;
  }
  if (item->id == MENU_FILE_RENAME_NAME) {
    if (ui_value_changed_by_return()) {
      altra_cerca_applica();
    }
    return 1;
  }
  if (item->id == MENU_FILE_RENAME_OK) {
    altra_cerca_applica();
    return 1;
  }
  if (item->id == MENU_FILE_RENAME_CANCEL) {
    ui_pop_menu();
    return 1;
  }
  return 0;
}


static int altra_cerca_entra_in(struct menu_item *item, int dir_index) {
  size_t i;

  if (!nella_radice_o_macchina(current_dir_names[dir_index])) {
    return 0;
  }
  for (i = 0; i < sizeof(altre_ricerche) / sizeof(altre_ricerche[0]); i++) {
    if (strcmp(current_volume_name, altre_ricerche[i].volume) == 0 && strcmp(item->str_value, altre_ricerche[i].voce) == 0) {
      altra_cerca_mostra(&altre_ricerche[i], item, dir_index);
      return 1;
    }
  }
  return 0;
}



static int archivi_entra_in(struct menu_item *item, int dir_index) {
  char p[600];
  int s = archivi_di(current_volume_name), r;

  if (s == 0) {
    return 0;
  }
  snprintf(p, sizeof(p), "%s%s%s%s", current_volume_name, current_dir_names[dir_index],
           finisce_con_slash(current_dir_names[dir_index]) ? "" : "/", item->str_value);
  if (!archivi_serve_rete(p)) {
    return 0;
  }
  ui_info("%s: loading...", archivi_nome(s));
  r = archivi_prepara(p);
  ui_pop_menu();
  if (r != 0) {
    sito_errore("%s: %s", archivi_nome(s), archivi_errore());
    return 1;
  }
  return 0;
}


static int modland_entra_in(struct menu_item *item, int dir_index) {
  char p[600];
  int r;

  if (strcmp(current_volume_name, "MOD:") != 0) {
    return 0;
  }
  snprintf(p, sizeof(p), "MOD:%s%s%s", current_dir_names[dir_index], finisce_con_slash(current_dir_names[dir_index]) ? "" : "/",
           item->str_value);
  if (!modland_serve_rete(p)) {
    return 0;
  }
  ui_info("Modland: loading...");
  r = modland_prepara(p);
  ui_pop_menu();
  if (r != 0) {
    sito_errore("Modland: %s", modland_errore());
    return 1;
  }
  return 0;
}

static void enter_dir(struct menu_item *item) {
  int dir_index = menu_file_item_to_dir_index(item);
  if (dir_index < 0)
    return;

  if (strlen(current_dir_names[dir_index]) + (finisce_con_slash(current_dir_names[dir_index]) ? 0 : 1) + strlen(item->str_value) >=
      sizeof(current_dir_names[dir_index])) {
    ui_error("Path too long");
    return;
  }
  if (csdb_entra_in(item, dir_index)) {
    return;
  }
  if (altra_cerca_entra_in(item, dir_index)) {
    return;
  }
  if (archivi_entra_in(item, dir_index)) {
    return;
  }
  if (modland_entra_in(item, dir_index)) {
    return;
  }


  if (!finisce_con_slash(current_dir_names[dir_index])) {
    accoda(current_dir_names[dir_index],
           sizeof(current_dir_names[dir_index]), "/");
  }
  accoda(current_dir_names[dir_index],
         sizeof(current_dir_names[dir_index]), item->str_value);
  rilista_stessa_finestra(item, 1);
}









static void menu_autostart_numero(DirType dir_type, char *nome,
                                  unsigned int numero) {
  char *dove;

  if (max_non_va(fullpath(dir_type, nome))) {
    return;
  }
  modello_secondo_immagine(nome, 8);
  dove = fullpath(dir_type, nome);
  lettore_sid_via_per_l_avvio();
  ui_info("Starting...");
  porta_dal_nome(dove);
  memoria_dal_nome_n(dove, numero);
  c64u_449_avvio(dove);
  dove = fullpath(dir_type, nome);
  if (emux_autostart_file_n(dove, numero) < 0) {
    ui_pop_menu();
    ui_error("Failed to autostart:\n%s", dove);
  } else {
    ui_pop_all_and_toggle();
  }
}

static void autostart_image_content_entry(struct menu_item *item) {
  menu_autostart_numero((DirType)item->sub_id, item->str_value,
                        (unsigned int)item->value);
}

static struct menu_item *add_image_content_line(struct menu_item *root,
                                                const char *line,
                                                int petscii) {
  struct menu_item *item =
      ui_menu_add_button(MENU_ID_DO_NOTHING, root, line != NULL ? line : "");
  if (item != NULL) {
    item->name_petscii = petscii;
  }
  return item;
}

struct contenuti_immagine {
  struct menu_item *root;
  DirType dir_type;
  const char *nome;
};



static void riga_contenuti_immagine(int tipo, unsigned int numero,
                                    const char *testo, void *ctx) {
  struct contenuti_immagine *c = (struct contenuti_immagine *)ctx;
  struct menu_item *item = add_image_content_line(c->root, testo, tipo != 2);
  if (item == NULL || tipo != 1) {
    return;
  }
  item->sub_id = c->dir_type;
  item->value = (int)numero;
  item->on_value_changed = autostart_image_content_entry;
  snprintf(item->str_value, sizeof item->str_value, "%s", c->nome);
}

static void show_image_contents(DirType dir_type, const char *name) {
  char percorso[sizeof(full_path_str)];
  char titolo[300];
  struct menu_item *root;
  struct contenuti_immagine c;

  snprintf(percorso, sizeof percorso, "%s", fullpath(dir_type, (char *)name));
  root = ui_push_menu(-1, -1);
  if (root == NULL) {
    return;
  }
  root->sub_id = MENU_SUB_IMAGE_CONTENTS;
  root->left_right_listener_func = files_left_right_listener;
  snprintf(titolo, sizeof titolo, "Contents: %s", name);
  add_image_content_line(root, titolo, 0);
  ui_menu_add_divider(root);
  c.root = root;
  c.dir_type = dir_type;
  c.nome = name;
  if (emux_image_contents(percorso, riga_contenuti_immagine, &c) < 0) {
    add_image_content_line(root, "(Cannot read image contents)", 0);
  }








}













static int prima_unita_vera(void) {
  int u;
  for (u = 8; u <= 11; u++) {
    if (emux_is_real_drive(u)) {
      return u;
    }
  }
  return 8;
}

struct righe_dir_xum {
  struct menu_item *root;
  int righe;
};

static void riga_dir_xum(int tipo, unsigned int numero, const char *testo,
                         void *ctx) {
  struct righe_dir_xum *c = (struct righe_dir_xum *)ctx;
  (void)numero;
  add_image_content_line(c->root, testo, tipo != 2);
  c->righe++;










}

static void show_xum_directory(void) {
  struct menu_item *root;
  struct righe_dir_xum c;
  char titolo[48];
  char perche[64];
  int unita[4];
  int quante = 0;
  int u, k, esito, fermato;




  for (u = 8; u <= 11; u++) {
    if (emux_is_real_drive(u)) {
      unita[quante++] = u;
    }
  }
  if (quante == 0) {
    unita[quante++] = 8;
  }
  root = ui_push_menu(-1, -1);
  if (root == NULL) {
    return;
  }
  root->sub_id = MENU_SUB_IMAGE_CONTENTS;
  root->left_right_listener_func = files_left_right_listener;
  for (k = 0; k < quante; k++) {
    if (k > 0) {
      ui_menu_add_divider(root);
    }
    snprintf(titolo, sizeof titolo, "Directory of drive %d on XUM1541",
             unita[k]);
    add_image_content_line(root, titolo, 0);
    ui_menu_add_divider(root);
    c.root = root;
    c.righe = 0;
    perche[0] = '\0';
    fermato = 0;
    esito = emux_real_drive_directory(unita[k], riga_dir_xum, &c, perche,
                                      (int)sizeof perche, &fermato);
    if (esito == -1) {
      add_image_content_line(root, "No adapter plugged in.", 0);
    } else if (esito == -2) {
      add_image_content_line(root, "The bus is busy: try again, or", 0);
      add_image_content_line(root, "use Reset Drive on XUM1541.", 0);
    } else if (esito == -3) {
      add_image_content_line(root, "The drive does not answer.", 0);
      if (perche[0] != '\0') {
        add_image_content_line(root, perche, 0);
      }
    } else if (esito < 0) {
      add_image_content_line(root, "Cannot read the directory:", 0);
      add_image_content_line(root, perche[0] != '\0' ? perche : "no answer",
                             0);
    } else if (fermato) {
      add_image_content_line(root, "Stopped by the drive:", 0);
      add_image_content_line(root, perche, 0);
    }




  }
}










static int files_left_right_listener(struct menu_item* parent,
                                     struct menu_item* current, int right) {
  if (parent->sub_id == MENU_SUB_IMAGE_CONTENTS ||
      parent->sub_id == MENU_SUB_TEXT_CONTENTS) {
    if (!right) {
      ui_pop_menu();
    }
    return 1;
  }

  if (current == NULL || current->disabled || current->type != BUTTON) {
    return 0;
  }

  if (!right) {
    if (strcmp(current_dir_names[parent->value], "/") != 0) {
      up_dir(current);
    }
    return 1;
  }

  if (current->sub_id == MENU_SUB_ENTER_DIR) {
    enter_dir(current);
    return 1;
  }

  if (current->sub_id == MENU_SUB_PICK_FILE &&
      current->str_value[0] != '\0') {
    if (show_text_file_if_supported(current)) {
      return 1;
    }
    show_image_contents((DirType)parent->value, current->str_value);
    return 1;
  }

  return 0;
}











extern int bmc_fop_verifica(const char *percorso, int e_cartella);
extern int bmc_fop_rinomina(const char *percorso, const char *nuovo_nome);
extern int bmc_fop_cancella(const char *percorso, unsigned *tolti);
extern const char *bmc_fop_errore(int codice);

static char fop_percorso[MAX_STR_VAL_LEN * 3];
static char fop_nome[MAX_STR_VAL_LEN];
static char fop_vicino[MAX_STR_VAL_LEN];
static int fop_cartella;
static int fop_menu_id;
static struct menu_item *fop_campo;


static int fop_riga_vera(struct menu_item *p) {
  return p->type == BUTTON && !p->disabled &&
         (p->sub_id == MENU_SUB_PICK_FILE || p->sub_id == MENU_SUB_ENTER_DIR);
}



static void fop_rifai_la_lista(const char *vai_a) {
  struct menu_item finta;
  struct menu_item *cima;
  struct menu_item *p;

  memset(&finta, 0, sizeof(finta));
  finta.id = fop_menu_id;
  rilista_stessa_finestra(&finta, 1);
  cima = ui_menu_in_cima();
  if (cima == NULL || vai_a == NULL || vai_a[0] == '\0') {
    return;
  }
  for (p = cima->first_child; p != NULL; p = p->next) {
    if (fop_riga_vera(p) && strcmp(p->str_value, vai_a) == 0) {
      ui_focus_item(p);
      break;
    }
  }
}



static void fop_errore_di(const char *nome, int codice) {
  char testo[MAX_STR_VAL_LEN + 256];
  char *riga;
  char *dopo;
  int righe = 1;
  struct menu_item *root;
  struct menu_item *voce;

  snprintf(testo, sizeof(testo), "%s%s%s", nome != NULL ? nome : "", nome != NULL ? "\n" : "", bmc_fop_errore(codice));
  for (riga = testo; (riga = strchr(riga, '\n')) != NULL; riga++) {
    righe++;
  }
  root = ui_push_menu(36, righe + 6);
  if (root == NULL) {
    return;
  }
  voce = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "Error");
  if (voce != NULL) {
    voce->disabled = 1;
  }
  ui_menu_add_divider(root);
  for (riga = testo; riga != NULL; riga = dopo) {
    dopo = strchr(riga, '\n');
    if (dopo != NULL) {
      *dopo++ = '\0';
    }
    voce = ui_menu_add_button(MENU_ID_DO_NOTHING, root, riga);
    if (voce != NULL) {
      voce->disabled = 1;
    }
  }
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_FILE_RENAME_CANCEL, root, "OK");
  ui_select_first_interactive_item();
}

static void fop_errore(int codice) {
  fop_errore_di(NULL, codice);
}




extern int bmc_fop_proprieta(const char *percorso, unsigned long long *dim, int *cartella, unsigned *creata, unsigned *modificata, int *in_rete);

static void proprieta_riga(struct menu_item *root, const char *testo) {
  struct menu_item *voce = ui_menu_add_button(MENU_ID_DO_NOTHING, root, testo);

  if (voce != NULL) {
    voce->disabled = 1;
  }
}


static void proprieta_migliaia(unsigned long long n, char *out, size_t max) {
  char cifre[24];
  size_t l, i, o = 0;

  snprintf(cifre, sizeof(cifre), "%llu", n);
  l = strlen(cifre);
  for (i = 0; i < l && o + 2 < max; i++) {
    if (i != 0 && (l - i) % 3 == 0) {
      out[o++] = ',';
    }
    out[o++] = cifre[i];
  }
  out[o] = '\0';
}

static void proprieta_giorno(const char *che, unsigned d, char *out, size_t max) {
  static const char *const mesi[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  const unsigned mese = d >> 21 & 15;

  snprintf(out, max, "%s: %u %s %u, %02u:%02u", che, d >> 16 & 31, mesi[mese >= 1 && mese <= 12 ? mese - 1 : 0], 1980 + (d >> 25), d >> 11 & 31, d >> 5 & 63);
}


static void proprieta_misura(const char *che, unsigned long long dim, char *out, size_t max) {
  char conto[32];

  proprieta_migliaia(dim, conto, sizeof(conto));
  if (dim < 1024) {
    snprintf(out, max, "%s: %s bytes", che, conto);
  } else if (dim < 1024 * 1024) {
    snprintf(out, max, "%s: %.1f KB (%s bytes)", che, (double)dim / 1024.0, conto);
  } else if (dim < 1000000000ull) {
    snprintf(out, max, "%s: %.1f MB (%s bytes)", che, (double)dim / 1048576.0, conto);
  } else if (dim < 1024ull * 1024 * 1024) {
    snprintf(out, max, "%s: %.1f MB (%s)", che, (double)dim / 1048576.0, conto);
  } else {
    snprintf(out, max, "%s: %.1f GB (%s)", che, (double)dim / 1073741824.0, conto);
  }
}

static void fop_proprieta_apri(const char *percorso) {
  char righe[4][40];
  char nome[MAX_STR_VAL_LEN];
  const char *p = strrchr(percorso, '/');
  unsigned long long dim = 0;
  unsigned creata = 0, modificata = 0;
  int cartella = 0, in_rete = 0, n = 0, pezzi = 0, quale, r;
  size_t da, l, k;
  struct menu_item *root;

  snprintf(nome, sizeof(nome), "%s", p != NULL ? p + 1 : percorso);
  r = bmc_fop_proprieta(percorso, &dim, &cartella, &creata, &modificata, &in_rete);
  if (r != 0) {
    fop_errore(r);
    return;
  }
  if (in_rete) {
    snprintf(righe[n++], sizeof(righe[0]), "On the Internet: size and date are");
    snprintf(righe[n++], sizeof(righe[0]), "known only after a copy.");
  } else {
    if (!cartella) {
      proprieta_misura("Size", dim, righe[n++], sizeof(righe[0]));
    }
    if (creata != 0) {
      proprieta_giorno("Created", creata, righe[n++], sizeof(righe[0]));
    }
    if (modificata != 0) {
      proprieta_giorno("Modified", modificata, righe[n++], sizeof(righe[0]));
    }
    if (n == 0) {
      snprintf(righe[n++], sizeof(righe[0]), "No date recorded.");
    }
  }

  for (quale = 0; quale < 2; quale++) {
    root = NULL;
    if (quale == 1) {
      root = ui_push_menu(36, pezzi + n + 7);
      if (root == NULL) {
        return;
      }
      proprieta_riga(root, cartella ? "Folder properties" : "File properties");
      ui_menu_add_divider(root);
    }
    pezzi = 0;
    for (da = 0; nome[da] != '\0' && pezzi < 8; da += l) {
      char riga[40];

      l = strlen(nome + da);
      if (l > 34) {
        for (l = 34; l > 1 && ((unsigned char)nome[da + l] & 0xC0) == 0x80; l--) {
        }
      }
      if (root != NULL) {
        for (k = 0; k < l; k++) {
          riga[k] = nome[da + k];
        }
        riga[l] = '\0';
        proprieta_riga(root, riga);
      }
      pezzi++;
    }
  }
  ui_menu_add_divider(root);
  for (quale = 0; quale < n; quale++) {
    proprieta_riga(root, righe[quale]);
  }
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_FILE_RENAME_CANCEL, root, "OK");
  ui_select_first_interactive_item();
}

static void fop_rinomina_chiuso(struct menu_item *vecchia,
                                struct menu_item *nuova) {
  (void)vecchia;
  (void)nuova;
  fop_campo = NULL;
}



static void fop_mostra_rinomina(void) {
  struct menu_item *root = ui_push_menu(36, 7);
  struct menu_item *riga;

  if (root == NULL) {
    return;
  }
  root->on_popped_off = fop_rinomina_chiuso;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                            fop_cartella ? "Rename folder" : "Rename file");
  riga->disabled = 1;
  ui_menu_add_divider(root);
  fop_campo = ui_menu_add_text_field_limit(MENU_FILE_RENAME_NAME, root, "Name",
                                           fop_nome, MAX_STR_VAL_LEN - 1);
  if (fop_campo != NULL) {
    fop_campo->textfield_gap = 3;
  }
  ui_menu_add_button(MENU_FILE_RENAME_OK, root, "Rename");
  ui_menu_add_button(MENU_FILE_RENAME_CANCEL, root, "Cancel");
  ui_select_first_interactive_item();
}

static void fop_rinomina_applica(void) {
  char nuovo[MAX_STR_VAL_LEN];
  char *a;
  char *z;
  int r;

  if (fop_campo == NULL) {
    return;
  }
  snprintf(nuovo, sizeof(nuovo), "%s", fop_campo->str_value);
  a = nuovo;
  while (*a == ' ') {
    a++;
  }
  z = a + strlen(a);
  while (z > a && z[-1] == ' ') {
    *--z = '\0';
  }
  if (strcmp(a, fop_nome) == 0) {
    ui_pop_menu();
    return;
  }
  r = bmc_fop_rinomina(fop_percorso, a);
  printf("[FOP] rinomina '%s' in '%s': %d\n", fop_percorso, a, r);
  if (r != 0) {

    fop_errore(r);
    return;
  }
  ui_pop_menu();
  fop_segno_rinomina(fop_nome, a);
  fop_rifai_la_lista(a);
}


static int fop_dei_segnati = 0;
static void fop_cancella_i_segnati(void);
static void fop_cancella_una(void);

static void fop_mostra_cancella(void) {
  char testo[MAX_STR_VAL_LEN + 80];

  fop_dei_segnati = 0;
  if (fop_cartella) {
    snprintf(testo, sizeof(testo),
             "Delete the folder \"%s\" and everything inside it?", fop_nome);
  } else {
    snprintf(testo, sizeof(testo), "Delete \"%s\"?", fop_nome);
  }
  ui_confirm_wrapped_labels_cancel_default("Delete", testo, 0,
                                           MENU_CONFIRM_FILE_DELETE, "Delete",
                                           "Cancel");
}



static void fop_cancella_applica(void) {
  if (fop_dei_segnati) {
    fop_cancella_i_segnati();
  } else {
    fop_cancella_una();
  }
}



















extern int bmc_fop_verifica_copia(const char *percorso);
extern int bmc_fop_incolla(const char *sorgente, const char *cartella, int taglia);
extern int bmc_fop_incolla_avanti(int scelta);
extern void bmc_fop_incolla_fine(void);
extern void bmc_fop_incolla_sempre(int salta, int riscrivi);
extern const char *bmc_fop_incolla_quale(void);
extern void bmc_fop_incolla_conto(unsigned *fatti, unsigned *saltate);
int bmc_fop_avanti(const char *percorso, unsigned long long fatti, unsigned long long tutti);
#define FOP_ESISTE 2
#define FOP_VOLUME 6
#define FOP_ERRORE 7
#define FOP_NEGATO 9
#define FOP_PIENA 13
#define FOP_FERMATA 14
#define FOP_STESSO 16
#define FOP_TROPPI 18
#define FOP_MUTO 21

extern int bmc_fop_incolla_nome_libero(char *nome, size_t max);
extern int bmc_fop_incolla_nome(const char *nome);


struct fop_nomi {
  char *testo;
  unsigned lunga;
  unsigned posto;
  int n;
};
static struct fop_nomi fop_segni;
static char fop_segni_dove[MAX_STR_VAL_LEN * 3];
static struct fop_nomi fop_appunti;
static char fop_appunti_dove[MAX_STR_VAL_LEN * 3];
static int fop_appunti_taglia = 0;

static void fop_nomi_svuota(struct fop_nomi *l) {
  free(l->testo);
  memset(l, 0, sizeof(*l));
}


static int fop_nomi_aggiungi(struct fop_nomi *l, const char *nome, int cartella) {
  const unsigned k = strlen(nome);
  const unsigned serve = l->lunga + k + 3;

  if (k > 255) {
    return -1;
  }
  if (serve > l->posto) {
    const unsigned posto = serve + serve / 2 + 1024;
    char *t = realloc(l->testo, posto);
    if (t == NULL) {
      return -1;
    }
    l->testo = t;
    l->posto = posto;
  }
  l->testo[l->lunga] = (char)k;
  l->testo[l->lunga + 1] = cartella ? 'c' : 'f';
  memcpy(l->testo + l->lunga + 2, nome, k + 1);
  l->lunga = serve;
  l->n++;
  return 0;
}


static unsigned fop_nomi_viva(const struct fop_nomi *l, unsigned p) {
  while (p < l->lunga && l->testo[p + 1] == 0) {
    p += (unsigned char)l->testo[p] + 3;
  }
  return p;
}

static unsigned fop_nomi_dopo(const struct fop_nomi *l, unsigned p) {
  return fop_nomi_viva(l, p + (unsigned char)l->testo[p] + 3);
}


static unsigned fop_nomi_cerca(const struct fop_nomi *l, const char *nome) {
  const unsigned k = strlen(nome);
  unsigned p;

  for (p = fop_nomi_viva(l, 0); p < l->lunga; p = fop_nomi_dopo(l, p)) {
    if ((unsigned char)l->testo[p] == k && memcmp(l->testo + p + 2, nome, k) == 0) {
      break;
    }
  }
  return p;
}

static void fop_nomi_togli(struct fop_nomi *l, unsigned p) {
  if (p < l->lunga && l->testo[p + 1] != 0) {
    l->testo[p + 1] = 0;
    l->n--;
  }
}


static void fop_segni_lista(const char *cartella) {
  if (fop_segni.n != 0 && (!fop_rilista || strcmp(cartella, fop_segni_dove) != 0)) {
    fop_nomi_svuota(&fop_segni);
  }
}


static void fop_segno_riga(struct menu_item *riga) {
  if (fop_segni.n != 0 && fop_nomi_cerca(&fop_segni, riga->str_value) < fop_segni.lunga) {
    riga->symbol = UI_SIMBOLO_SPUNTA;
  }
}


static void fop_segno_rinomina(const char *vecchio, const char *nuovo) {
  const unsigned p = fop_nomi_cerca(&fop_segni, vecchio);

  if (fop_segni.n != 0 && p < fop_segni.lunga) {
    const int cartella = fop_segni.testo[p + 1] == 'c';
    fop_nomi_togli(&fop_segni, p);
    fop_nomi_aggiungi(&fop_segni, nuovo, cartella);
  }
}

static int fop_riga_cartella(const struct menu_item *p) {
  return p->sub_id == MENU_SUB_ENTER_DIR && strcmp(p->displayed_value, "(dir)") == 0;
}

static void fop_segni_via(struct menu_item *lista) {
  struct menu_item *p;

  fop_nomi_svuota(&fop_segni);
  for (p = lista->first_child; p != NULL; p = p->next) {
    if (p->symbol == UI_SIMBOLO_SPUNTA) {
      p->symbol = 0;
    }
  }
}

static int fop_segna(struct menu_item *riga) {
  if (fop_nomi_aggiungi(&fop_segni, riga->str_value, fop_riga_cartella(riga)) != 0) {
    return -1;
  }
  riga->symbol = UI_SIMBOLO_SPUNTA;
  return 0;
}


static int fop_tasto_segni(struct menu_item *parent, struct menu_item *current, long key) {
  char conto[32];
  struct menu_item *p;
  int dir_index;
  int r = 0;

  if (current == NULL || (!ui_keyboard_ctrl_active() && !fm_dal_riquadro) ||
      (key != KEYCODE_Space && key != KEYCODE_a && key != KEYCODE_n)) {
    return 0;
  }
  dir_index = menu_file_item_to_dir_index(current);
  if (dir_index < 0) {
    return 0;
  }
  if (key == KEYCODE_n) {
    if (fop_segni.n != 0) {
      overlay_avviso("SELECTION CLEARED");
    }
    fop_segni_via(parent);
    return 1;
  }
  if (fop_segni.n == 0) {
    fop_nomi_svuota(&fop_segni);
    snprintf(fop_segni_dove, sizeof(fop_segni_dove), "%s", fullpath((DirType)dir_index, ""));
  }
  if (key == KEYCODE_a) {
    for (p = parent->first_child; p != NULL && r == 0; p = p->next) {
      if (fop_riga_vera(p) && p->symbol != UI_SIMBOLO_SPUNTA) {
        r = fop_segna(p);
      }
    }
  } else if (!fop_riga_vera(current)) {
    return 1;
  } else if (current->symbol == UI_SIMBOLO_SPUNTA) {
    fop_nomi_togli(&fop_segni, fop_nomi_cerca(&fop_segni, current->str_value));
    current->symbol = 0;
  } else {
    r = fop_segna(current);
  }
  snprintf(conto, sizeof(conto), "%d SELECTED", fop_segni.n);
  printf("[FOP] segnate %d in '%s'\n", fop_segni.n, fop_segni_dove);
  overlay_avviso(r != 0 ? "OUT OF MEMORY" : conto);
  return 1;
}



static struct {
  int gira;
  int incolla;
  int una;
  unsigned p;
  int tutte;
  int viste;
  int fatte;
  unsigned saltate;
  int salta_sempre;
  int riscrivi_sempre;
  int risposto;
  int nomi_sempre;
  char nuovo[MAX_STR_VAL_LEN];
  char dove[MAX_STR_VAL_LEN * 3];
  char prima[MAX_STR_VAL_LEN];
  char testo[40];
} fop_lavoro;
static struct fop_nomi fop_una;

static struct fop_nomi *fop_lavoro_nomi(void) {
  return fop_lavoro.incolla ? &fop_appunti : fop_lavoro.una ? &fop_una : &fop_segni;
}


int bmc_fop_avanti(const char *percorso, unsigned long long fatti, unsigned long long tutti) {
  const char *nome = strrchr(percorso, '/');

  if (!fop_lavoro.gira) {
    return 0;
  }
  ui_lavoro_mostra(fop_lavoro.testo, nome != NULL ? nome + 1 : percorso, fatti, tutti);
  return ui_ferma_chiesto();
}


static void fop_lavoro_fine(int fermato) {
  const char *verbo = !fop_lavoro.incolla ? "DELETED" : fop_appunti_taglia ? "MOVED" : "PASTED";
  char testo[60];

  bmc_fop_incolla_fine();
  if (fop_lavoro_nomi()->n == 0) {
    fop_nomi_svuota(fop_lavoro_nomi());
  }
  printf("[FOP] fine%s: %d %s, %u saltate\n", fermato ? " (fermato)" : "", fop_lavoro.fatte, verbo, fop_lavoro.saltate);
  fop_rifai_la_lista(fop_lavoro.incolla ? fop_lavoro.prima : fop_lavoro.una && fop_lavoro.fatte == 0 ? fop_nome : fop_vicino);
  if (fermato) {
    snprintf(testo, sizeof(testo), "STOPPED: %d %s", fop_lavoro.fatte, verbo);
  } else if (fop_lavoro.saltate != 0) {
    snprintf(testo, sizeof(testo), "%d %s, %u SKIPPED", fop_lavoro.fatte, verbo, fop_lavoro.saltate);
  } else if (fop_lavoro.tutte > 1) {
    snprintf(testo, sizeof(testo), "%d %s", fop_lavoro.fatte, verbo);
  } else if (fop_lavoro.incolla) {
    snprintf(testo, sizeof(testo), "%s", verbo);
  } else {
    return;
  }
  testo[31] = '\0';
  overlay_avviso(testo);
}

static void fop_lavoro_avanti(int scelta);


static void fop_risposta(struct menu_item *item) {
  const int v = item->value;

  fop_lavoro.risposto = 1;
  ui_pop_menu();
  if (v == 0) {
    fop_lavoro_fine(1);
    return;
  }
  fop_lavoro.salta_sempre |= v == 11;
  fop_lavoro.riscrivi_sempre |= v == 12;
  bmc_fop_incolla_sempre(fop_lavoro.salta_sempre, fop_lavoro.riscrivi_sempre);
  fop_lavoro_avanti(v % 10);
}


static void fop_riquadro_tolto(struct menu_item *vecchia, struct menu_item *nuova) {
  (void)vecchia;
  (void)nuova;
  if (!fop_lavoro.risposto) {
    fop_lavoro_fine(1);
  }
}

static void fop_chiedi(const char *quale, int r) {
  static const char *const voci[] = {"Skip", "Skip All", "Rewrite", "Rewrite All", "Stop"};
  static const char *const senza[] = {"Skip", "Skip All", "Stop"};
  static const int valori[] = {1, 11, 2, 12, 0}, valori_senza[] = {1, 11, 0};
  char testo[MAX_STR_VAL_LEN + 200];
  struct menu_item *root;
  char *a;

  snprintf(testo, sizeof(testo), "\"%s\" %s", quale, r == FOP_ESISTE ? "is already there." : bmc_fop_errore(r));
  for (a = testo; *a != '\0'; a++) {
    if (*a == '\n') {
      *a = ' ';
    }
  }
  if (r == FOP_ESISTE) {
    root = ui_scelte_wrapped("Already there", testo, voci, valori, 5, fop_risposta);
  } else {
    root = ui_scelte_wrapped(!fop_lavoro.incolla ? "Not deleted" : fop_appunti_taglia ? "Not moved" : "Not copied", testo, senza, valori_senza, 3, fop_risposta);
  }
  fop_lavoro.risposto = 0;
  if (root != NULL) {
    root->on_popped_off = fop_riquadro_tolto;
  }
}




extern void ui_menu_fit_height(int max_rows);
static struct menu_item *fop_copia_campo;

static void fop_copia_fai(int tutte) {
  char nome[MAX_STR_VAL_LEN];
  char *a = nome;
  int n, r;

  if (fop_copia_campo == NULL) {
    return;
  }
  snprintf(nome, sizeof(nome), "%s", fop_copia_campo->str_value);
  while (*a == ' ') {
    a++;
  }
  for (n = (int)strlen(a); n > 0 && a[n - 1] == ' '; n--) {
    a[n - 1] = '\0';
  }
  r = bmc_fop_incolla_nome(a);
  printf("[FOP] una copia col nome '%s': %d\n", a, r);
  if (r != 0) {
    fop_errore(r);
    return;
  }
  snprintf(fop_lavoro.nuovo, sizeof(fop_lavoro.nuovo), "%s", a);
  fop_lavoro.nomi_sempre = tutte;
  fop_lavoro.risposto = 1;
  ui_pop_menu();
  fop_lavoro_avanti(3);
}


static void fop_copia_invio(struct menu_item *item) {
  (void)item;
  if (ui_value_changed_by_return()) {
    fop_copia_fai(0);
  }
}


static void fop_copia_scelta(struct menu_item *item) {
  const int v = item->value;

  if (v == 3 || v == 13) {
    fop_copia_fai(v == 13);
    return;
  }
  fop_lavoro.risposto = v == 1;
  ui_pop_menu();
  if (v == 1) {
    fop_lavoro_avanti(1);
  }
}


static void fop_copia_chiuso(struct menu_item *vecchia, struct menu_item *nuova) {
  (void)vecchia;
  (void)nuova;
  fop_copia_campo = NULL;
  if (fop_lavoro.risposto) {
    return;
  }
  if (fop_lavoro.tutte == 1) {
    bmc_fop_incolla_fine();
  } else {
    fop_lavoro_fine(1);
  }
}

static void fop_copia_pulsante(struct menu_item *root, const char *testo, int v) {
  struct menu_item *b = ui_menu_add_button(MENU_ID_DO_NOTHING, root, testo);

  if (b != NULL) {
    b->value = v;
    b->on_value_changed = fop_copia_scelta;
  }
}

static void fop_chiedi_copia(const char *quale) {
  char testo[MAX_STR_VAL_LEN + 80];
  char libero[MAX_STR_VAL_LEN];
  struct menu_item *root;

  if (bmc_fop_incolla_nome_libero(libero, sizeof(libero)) != 0) {
    snprintf(libero, sizeof(libero), "%s", quale);
  }
  snprintf(testo, sizeof(testo), "\"%s\" is already in this folder. Make a copy of it?", quale);
  root = ui_scelte_wrapped("Make a copy", testo, NULL, NULL, 0, NULL);
  if (root == NULL) {
    fop_lavoro_fine(1);
    return;
  }
  fop_lavoro.risposto = 0;
  root->on_popped_off = fop_copia_chiuso;
  fop_copia_campo = ui_menu_add_text_field_limit(MENU_ID_DO_NOTHING, root, "Name", libero, MAX_STR_VAL_LEN - 1);
  if (fop_copia_campo != NULL) {
    fop_copia_campo->textfield_gap = 3;
    fop_copia_campo->on_value_changed = fop_copia_invio;
  }
  fop_copia_pulsante(root, "Make a copy", 3);
  if (fop_lavoro.tutte > 1) {
    fop_copia_pulsante(root, "Make all the copies", 13);
    fop_copia_pulsante(root, "Skip", 1);
  }
  fop_copia_pulsante(root, fop_lavoro.tutte > 1 ? "Stop" : "Cancel", 0);
  ui_menu_fit_height(20);
  ui_select_first_interactive_item();
}


static void fop_lavoro_avanti(int scelta) {
  const int incolla = fop_lavoro.incolla;
  const int sposta = incolla && fop_appunti_taglia;
  struct fop_nomi *l = fop_lavoro_nomi();
  const char *da = incolla ? fop_appunti_dove : fop_segni_dove;
  const char *verbo = !incolla ? "Deleting" : sposta ? "Moving" : "Copying";
  char percorso[MAX_STR_VAL_LEN * 4];
  char nome[MAX_STR_VAL_LEN];
  int fermato = 0;

  fop_lavoro.gira = 1;
  while ((fop_lavoro.p = fop_nomi_viva(l, fop_lavoro.p)) < l->lunga) {
    const unsigned p = fop_lavoro.p;
    unsigned fatti = 0;
    unsigned saltate = 0;
    int r;

    snprintf(nome, sizeof(nome), "%s", l->testo + p + 2);
    if (fop_lavoro.tutte > 1) {
      snprintf(fop_lavoro.testo, sizeof(fop_lavoro.testo), "%s %d of %d", verbo, fop_lavoro.viste + 1, fop_lavoro.tutte);
    } else {
      snprintf(fop_lavoro.testo, sizeof(fop_lavoro.testo), "%s...", verbo);
    }
    ui_lavoro_mostra(fop_lavoro.testo, nome, 0, 0);
    snprintf(percorso, sizeof(percorso), "%s%s", da, nome);
    if (incolla) {
      r = scelta == 0 ? bmc_fop_incolla(percorso, fop_lavoro.dove, sposta) : bmc_fop_incolla_avanti(scelta);
      bmc_fop_incolla_conto(&fatti, &saltate);
      if (r != 0 && r != FOP_FERMATA && r != FOP_ERRORE && r != FOP_PIENA && r != FOP_TROPPI && r != FOP_MUTO && fop_lavoro.salta_sempre) {
        r = bmc_fop_incolla_avanti(1);
        bmc_fop_incolla_conto(&fatti, &saltate);
      }
      printf("[FOP] incolla '%s' in '%s'%s: %d (%u voci, %u saltate)\n", percorso, fop_lavoro.dove, sposta ? " (taglia)" : "", r, fatti, saltate);
    } else if (scelta != 0) {
      r = 0;
      saltate = 1;
    } else {
      r = bmc_fop_cancella(percorso, &fatti);
      printf("[FOP] cancella '%s': %d (%u voci tolte)\n", percorso, r, fatti);
      if (r != 0 && r != FOP_FERMATA && r != FOP_ERRORE && r != FOP_MUTO && fop_lavoro.salta_sempre) {
        r = 0;
        saltate = 1;
      }
    }
    if (r == FOP_FERMATA) {
      fermato = 1;
      break;
    }
    if (r == FOP_STESSO && incolla && !sposta) {
      if (fop_lavoro.nomi_sempre && bmc_fop_incolla_nome_libero(fop_lavoro.nuovo, sizeof(fop_lavoro.nuovo)) == 0 &&
          bmc_fop_incolla_nome(fop_lavoro.nuovo) == 0) {
        scelta = 3;
        continue;
      }
      fop_lavoro.gira = 0;
      ui_lavoro_chiudi();
      fop_chiedi_copia(nome);
      return;
    }
    if (r != 0) {
      fop_lavoro.gira = 0;
      ui_lavoro_chiudi();
      if (fop_lavoro.tutte == 1 && r != FOP_ESISTE && (!incolla || strchr(bmc_fop_incolla_quale(), '/') == NULL)) {

        bmc_fop_incolla_fine();
        fop_rifai_la_lista(incolla ? "" : fop_nome);
        fop_errore(r);
        return;
      }
      fop_chiedi(incolla ? bmc_fop_incolla_quale() : nome, r);
      return;
    }
    scelta = 0;
    fop_lavoro.viste++;
    fop_lavoro.saltate += saltate;
    if (saltate == 0 || (incolla && fatti != 0)) {
      fop_lavoro.fatte++;
      if (fop_lavoro.prima[0] == '\0') {
        snprintf(fop_lavoro.prima, sizeof(fop_lavoro.prima), "%s", fop_lavoro.nuovo[0] != '\0' ? fop_lavoro.nuovo : nome);
      }
    }
    fop_lavoro.nuovo[0] = '\0';
    fop_lavoro.p = fop_nomi_dopo(l, p);
    if (saltate == 0 && (!incolla || sposta)) {
      fop_nomi_togli(l, p);
    }
  }
  fop_lavoro.gira = 0;
  ui_lavoro_chiudi();
  fop_lavoro_fine(fermato);
}


static void fop_cancella_i_segnati(void) {
  memset(&fop_lavoro, 0, sizeof(fop_lavoro));
  fop_lavoro.tutte = fop_segni.n;
  fop_lavoro_avanti(0);
}


static void fop_cancella_una(void) {
  const char *u = strrchr(fop_percorso, '/');

  memset(&fop_lavoro, 0, sizeof(fop_lavoro));
  fop_lavoro.una = 1;
  fop_lavoro.tutte = 1;
  fop_nomi_svuota(&fop_una);
  snprintf(fop_segni_dove, sizeof(fop_segni_dove), "%.*s", u != NULL ? (int)(u - fop_percorso) + 1 : 0, fop_percorso);
  if (fop_nomi_aggiungi(&fop_una, fop_nome, fop_cartella) != 0) {
    overlay_avviso("OUT OF MEMORY");
    return;
  }
  fop_lavoro_avanti(0);
}


static int fop_chiedi_i_segnati(struct menu_item *parent, struct menu_item *current, int shift_f) {
  char testo[MAX_STR_VAL_LEN * 4];
  struct menu_item *p;
  unsigned k;
  int cartelle = 0;
  int r;

  if (current == NULL || menu_file_item_to_dir_index(current) < 0) {
    return 0;
  }
  if (shift_f) {
    ui_tasto_f_mangiato = 1;
  }
  fop_menu_id = current->id;
  k = fop_nomi_viva(&fop_segni, 0);
  snprintf(testo, sizeof(testo), "%s%s", fop_segni_dove, fop_segni.testo + k + 2);
  r = bmc_fop_verifica(testo, 1);
  if (r != 0 && (fop_segni.n == 1 || r == FOP_VOLUME || r == FOP_NEGATO)) {
    fop_errore(r);
    return 1;
  }

  fop_vicino[0] = '\0';
  for (p = current; p != NULL; p = p->next) {
    if (fop_riga_vera(p) && p->symbol != UI_SIMBOLO_SPUNTA) {
      snprintf(fop_vicino, sizeof(fop_vicino), "%s", p->str_value);
      break;
    }
  }
  if (fop_vicino[0] == '\0') {
    for (p = parent->first_child; p != NULL && p != current; p = p->next) {
      if (fop_riga_vera(p) && p->symbol != UI_SIMBOLO_SPUNTA) {
        snprintf(fop_vicino, sizeof(fop_vicino), "%s", p->str_value);
      }
    }
  }
  for (k = fop_nomi_viva(&fop_segni, 0); k < fop_segni.lunga; k = fop_nomi_dopo(&fop_segni, k)) {
    cartelle += fop_segni.testo[k + 1] == 'c';
  }
  if (fop_segni.n == 1) {
    k = fop_nomi_viva(&fop_segni, 0);
    snprintf(testo, sizeof(testo), cartelle ? "Delete the folder \"%s\" and everything inside it?" : "Delete \"%s\"?", fop_segni.testo + k + 2);
  } else if (cartelle != 0) {
    snprintf(testo, sizeof(testo), "Delete the %d selected items, with everything inside the folders?", fop_segni.n);
  } else {
    snprintf(testo, sizeof(testo), "Delete the %d selected files?", fop_segni.n);
  }
  fop_dei_segnati = 1;
  ui_confirm_wrapped_labels_cancel_default("Delete", testo, 0, MENU_CONFIRM_FILE_DELETE, "Delete", "Cancel");
  return 1;
}


static int fop_tasto_appunti(struct menu_item *parent, struct menu_item *current, long key) {
  char percorso[MAX_STR_VAL_LEN * 4];
  char avviso[40];
  struct fop_nomi una;
  const struct fop_nomi *l = &fop_segni;
  int dir_index;
  int r;

  if (current == NULL) {
    return 0;
  }
  dir_index = menu_file_item_to_dir_index(current);
  if (dir_index < 0) {
    return 0;
  }
  if (key == KEYCODE_c || key == KEYCODE_x) {
    memset(&una, 0, sizeof(una));
    if (fop_segni.n == 0) {
      if (!fop_riga_vera(current)) {
        return 1;
      }
      if (fop_nomi_aggiungi(&una, current->str_value, fop_riga_cartella(current)) != 0) {
        overlay_avviso("OUT OF MEMORY");
        return 1;
      }
      l = &una;
    }
    fop_nomi_svuota(&fop_appunti);
    snprintf(fop_appunti_dove, sizeof(fop_appunti_dove), "%s", fullpath((DirType)dir_index, ""));

    snprintf(percorso, sizeof(percorso), "%s%s", fop_appunti_dove, l->testo + fop_nomi_viva(l, 0) + 2);
    r = key == KEYCODE_c ? bmc_fop_verifica_copia(percorso) : bmc_fop_verifica(percorso, 1);
    if (r != 0 && (l->n == 1 || r == FOP_VOLUME || r == FOP_NEGATO)) {
      printf("[FOP] appunti '%s': %d\n", percorso, r);
      fop_nomi_svuota(&una);
      fop_errore(r);
      return 1;
    }
    fop_appunti = *l;
    if (l == &fop_segni) {
      memset(&fop_segni, 0, sizeof(fop_segni));
      fop_segni_via(parent);
    }
    fop_appunti_taglia = key == KEYCODE_x;
    printf("[FOP] %s: '%s' (%d voci)\n", fop_appunti_taglia ? "taglia" : "copia", percorso, fop_appunti.n);
    if (fop_appunti.n == 1) {
      overlay_avviso(fop_appunti_taglia ? "CUT: CTRL+V MOVES IT" : "COPIED: CTRL+V PASTES IT");
    } else {
      snprintf(avviso, 32, fop_appunti_taglia ? "%d CUT: CTRL+V MOVES THEM" : "%d COPIED: CTRL+V PASTES THEM", fop_appunti.n);
      overlay_avviso(avviso);
    }
    return 1;
  }

  if (fop_appunti.n == 0) {
    overlay_avviso("NOTHING TO PASTE (CTRL+C FIRST)");
    return 1;
  }
  memset(&fop_lavoro, 0, sizeof(fop_lavoro));
  fop_lavoro.incolla = 1;
  fop_lavoro.tutte = fop_appunti.n;
  snprintf(fop_lavoro.dove, sizeof(fop_lavoro.dove), "%s", fullpath((DirType)dir_index, ""));
  fop_menu_id = current->id;
  bmc_fop_incolla_sempre(0, 0);
  fop_lavoro_avanti(0);
  return 1;
}




extern int bmc_fop_somma(const char *cartella, int (*preso)(const char *nome), unsigned long long *somma, int *in_rete);

static int proprieta_presa(const char *nome) {
  const unsigned p = fop_nomi_cerca(&fop_segni, nome);

  return p < fop_segni.lunga && fop_segni.testo[p + 1] == 'f';
}

static void fop_proprieta_segnati(void) {
  char righe[4][40];
  char titolo[40];
  unsigned long long somma = 0;
  int cartelle = 0, in_rete = 0, n = 0, i, file;
  struct menu_item *root;
  unsigned k = fop_nomi_viva(&fop_segni, 0);

  if (fop_segni.n == 1) {
    char percorso[MAX_STR_VAL_LEN * 4];

    snprintf(percorso, sizeof(percorso), "%s%s", fop_segni_dove, fop_segni.testo + k + 2);
    fop_proprieta_apri(percorso);
    return;
  }
  for (; k < fop_segni.lunga; k = fop_nomi_dopo(&fop_segni, k)) {
    cartelle += fop_segni.testo[k + 1] == 'c';
  }
  file = fop_segni.n - cartelle;
  if (file > 0) {
    const int r = bmc_fop_somma(fop_segni_dove, proprieta_presa, &somma, &in_rete);

    if (r != 0) {
      fop_errore(r);
      return;
    }
  }
  if (cartelle == 0) {
    snprintf(righe[n++], sizeof(righe[0]), "%d files", file);
  } else if (file == 0) {
    snprintf(righe[n++], sizeof(righe[0]), "%d folders", cartelle);
  } else {
    snprintf(righe[n++], sizeof(righe[0]), "%d %s, %d %s", file, file == 1 ? "file" : "files", cartelle, cartelle == 1 ? "folder" : "folders");
  }
  if (in_rete) {
    snprintf(righe[n++], sizeof(righe[0]), "On the Internet: the size is known");
    snprintf(righe[n++], sizeof(righe[0]), "only after a copy.");
  } else {
    if (file > 0) {
      proprieta_misura("Total", somma, righe[n++], sizeof(righe[0]));
    }
    if (cartelle > 0) {
      snprintf(righe[n++], sizeof(righe[0]), "(files inside folders not counted)");
    }
  }
  root = ui_push_menu(36, n + 7);
  if (root == NULL) {
    return;
  }
  snprintf(titolo, sizeof(titolo), "%d selected items", fop_segni.n);
  proprieta_riga(root, titolo);
  ui_menu_add_divider(root);
  for (i = 0; i < n; i++) {
    proprieta_riga(root, righe[i]);
  }
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_FILE_RENAME_CANCEL, root, "OK");
  ui_select_first_interactive_item();
  printf("[FOP] proprieta' di %d segnate in '%s': file %d, cartelle %d, %llu byte\n", fop_segni.n, fop_segni_dove, file, cartelle, somma);
}

static int files_key_listener(struct menu_item* parent,
                              struct menu_item* current, long key) {
  int azione;
  int shift_f = 0;
  int dir_index;
  int r;
  struct menu_item *p;


  if (key == KEYCODE_p && ui_keyboard_ctrl_active()) {
    if (fop_segni.n != 0) {
      fop_proprieta_segnati();
    } else if (current != NULL && fop_riga_vera(current) && (dir_index = menu_file_item_to_dir_index(current)) >= 0) {
      fop_proprieta_apri(fullpath((DirType)dir_index, current->str_value));
    }
    return 1;
  }


  if ((key == KEYCODE_c || key == KEYCODE_x || key == KEYCODE_v) && ui_keyboard_ctrl_active()) {
    return fop_tasto_appunti(parent, current, key);
  }

  if (fop_tasto_segni(parent, current, key)) {
    return 1;
  }

  if (current != NULL && current->id == MENU_FM_FILE && fop_riga_vera(current) &&
      (key == KEYCODE_F6 || (key == KEYCODE_F5 && ui_keyboard_shift_active()))) {
    if (key == KEYCODE_F5) {
      ui_tasto_f_mangiato = 1;
    }
    fm_azioni(current);
    return 1;
  }
  if (fop_segni.n != 0 &&
      (key == KEYCODE_F8 || key == KEYCODE_Delete || (ui_keyboard_shift_active() && key == KEYCODE_F7))) {
    return fop_chiedi_i_segnati(parent, current, key == KEYCODE_F7);
  }
  if (current == NULL || !fop_riga_vera(current)) {
    return 0;
  }

  if (key == KEYCODE_F4 || (ui_keyboard_shift_active() && key == KEYCODE_F3)) {
    int d = menu_file_item_to_dir_index(current);
    if (current->sub_id != MENU_SUB_PICK_FILE || d < 0) {
      return 0;
    }
    if (key == KEYCODE_F3) {
      ui_tasto_f_mangiato = 1;
    }
    if (d == DIR_SIDS) {

      r = lista_cambia(fullpath((DirType)d, current->str_value));
      if (r == 1) {
        strcpy(current->displayed_value, "*");
        overlay_avviso("ADDED TO PLAY LIST");
      } else if (r == 0) {
        strcpy(current->displayed_value, " ");
        overlay_avviso("REMOVED FROM PLAY LIST");
      } else {
        overlay_avviso(r == -3 ? "PLAYLIST.TXT TOO LONG: NOT SAVED"
                               : r == -1 ? "PLAY LIST FULL (500)" : "CANNOT WRITE PLAY LIST");
      }
      return 1;
    }
    r = preferito_cambia(fullpath((DirType)d, current->str_value));
    if (r == 1) {
      strcpy(current->displayed_value, "*");
      overlay_avviso("ADDED TO FAVOURITES");
    } else if (r == 0) {
      strcpy(current->displayed_value, " ");
      overlay_avviso("REMOVED FROM FAVOURITES");
    } else {
      overlay_avviso(r == -3 ? "FAVOURITES.TXT TOO LONG: NOT SAVED"
                             : r == -1 ? "FAVOURITES FULL (200)" : "CANNOT WRITE FAVOURITES");
    }
    return 1;
  }
  if (key == KEYCODE_F2) {
    azione = 1;
  } else if (key == KEYCODE_F8 || key == KEYCODE_Delete) {
    azione = 2;
  } else if (ui_keyboard_shift_active() && key == KEYCODE_F1) {
    azione = 1;
    shift_f = 1;
  } else if (ui_keyboard_shift_active() && key == KEYCODE_F7) {
    azione = 2;
    shift_f = 1;
  } else {
    return 0;
  }
  dir_index = menu_file_item_to_dir_index(current);
  if (dir_index < 0) {
    return 0;
  }
  if (shift_f) {
    ui_tasto_f_mangiato = 1;
  }
  snprintf(fop_nome, sizeof(fop_nome), "%s", current->str_value);
  snprintf(fop_percorso, sizeof(fop_percorso), "%s",
           fullpath((DirType)dir_index, current->str_value));
  fop_cartella = current->sub_id == MENU_SUB_ENTER_DIR;
  fop_menu_id = current->id;
  r = bmc_fop_verifica(fop_percorso, fop_cartella);
  if (r != 0) {
    printf("[FOP] verifica '%s': %d\n", fop_percorso, r);
    fop_errore(r);
    return 1;
  }
  if (azione == 1) {
    fop_mostra_rinomina();
    return 1;
  }

  fop_vicino[0] = '\0';
  for (p = current->next; p != NULL; p = p->next) {
    if (fop_riga_vera(p)) {
      snprintf(fop_vicino, sizeof(fop_vicino), "%s", p->str_value);
      break;
    }
  }
  if (fop_vicino[0] == '\0') {
    for (p = parent->first_child; p != NULL && p != current; p = p->next) {
      if (fop_riga_vera(p)) {
        snprintf(fop_vicino, sizeof(fop_vicino), "%s", p->str_value);
      }
    }
  }
  fop_mostra_cancella();
  return 1;
}



extern int bmc_fop_cartella_nuova(const char *percorso);
enum { FM_VEDI, FM_COPIA, FM_TAGLIA, FM_INCOLLA, FM_RINOMINA, FM_CANCELLA, FM_SEGNA, FM_PROPRIETA, FM_NIENTE };
static struct menu_item *fm_voce;
static struct menu_item *fm_campo;

static void fm_righe(struct menu_item *lista) {
  char riga[40];

  ui_menu_add_button(MENU_FM_NUOVA, lista, "New folder...");
  if (fop_appunti.n != 0) {
    snprintf(riga, sizeof(riga), "Paste here (%d %s)", fop_appunti.n, fop_appunti_taglia ? "cut" : "copied");
    ui_menu_add_button(MENU_FM_INCOLLA, lista, riga);
  }
  ui_menu_add_divider(lista);
}

static void fm_bottone(struct menu_item *root, int azione, const char *nome) {
  struct menu_item *voce = ui_menu_add_button(MENU_FM_AZIONE, root, nome);

  if (voce != NULL) {
    voce->value = azione;
  }
}

static void fm_azioni(struct menu_item *voce) {
  const int cartella = voce->sub_id == MENU_SUB_ENTER_DIR;
  const int segnati = fop_segni.n;
  char riga[40];
  struct menu_item *root = ui_push_menu(36, 12 + (fop_appunti.n != 0) - (segnati != 0) + (!cartella && segnati == 0));
  struct menu_item *testa;

  if (root == NULL) {
    return;
  }
  fm_voce = voce;
  if (segnati != 0) {
    snprintf(riga, sizeof(riga), "%d SELECTED", segnati);
  } else {
    snprintf(riga, sizeof(riga), "%.34s", voce->str_value);
  }
  testa = ui_menu_add_button(MENU_ID_DO_NOTHING, root, riga);
  if (testa != NULL) {
    testa->disabled = 1;
  }
  ui_menu_add_divider(root);
  if (!cartella && segnati == 0) {
    fm_bottone(root, FM_VEDI, "View");
  }
  fm_bottone(root, FM_COPIA, "Copy");
  fm_bottone(root, FM_TAGLIA, "Cut");
  if (fop_appunti.n != 0) {
    fm_bottone(root, FM_INCOLLA, "Paste here");
  }
  if (segnati == 0) {
    fm_bottone(root, FM_RINOMINA, "Rename...");
  }
  fm_bottone(root, FM_CANCELLA, "Delete...");
  fm_bottone(root, FM_SEGNA, voce->symbol == UI_SIMBOLO_SPUNTA ? "Unmark" : "Mark");
  fm_bottone(root, FM_PROPRIETA, "Properties");
  ui_menu_add_divider(root);
  fm_bottone(root, FM_NIENTE, "Cancel");
  ui_select_first_interactive_item();
}

static void fm_azione(int azione) {
  struct menu_item *voce = fm_voce;
  struct menu_item *lista;

  ui_pop_menu();
  fm_voce = NULL;
  lista = ui_menu_in_cima();
  if (voce == NULL || lista == NULL || lista->value != DIR_FILES) {
    return;
  }
  printf("[FM] azione %d su '%s'\n", azione, voce->str_value);
  switch (azione) {
  case FM_VEDI:
    files_left_right_listener(lista, voce, 1);
    break;
  case FM_COPIA:
    fop_tasto_appunti(lista, voce, KEYCODE_c);
    break;
  case FM_TAGLIA:
    fop_tasto_appunti(lista, voce, KEYCODE_x);
    break;
  case FM_INCOLLA:
    fop_tasto_appunti(lista, voce, KEYCODE_v);
    break;
  case FM_RINOMINA:
    files_key_listener(lista, voce, KEYCODE_F2);
    break;
  case FM_CANCELLA:
    files_key_listener(lista, voce, KEYCODE_F8);
    break;
  case FM_SEGNA:
    fm_dal_riquadro = 1;
    fop_tasto_segni(lista, voce, KEYCODE_Space);
    fm_dal_riquadro = 0;
    break;
  case FM_PROPRIETA:
    if (fop_segni.n != 0) {
      fop_proprieta_segnati();
    } else if (menu_file_item_to_dir_index(voce) >= 0) {
      fop_proprieta_apri(fullpath((DirType)menu_file_item_to_dir_index(voce), voce->str_value));
    }
    break;
  default:
    break;
  }
}

static void fm_nuova_chiuso(struct menu_item *vecchia, struct menu_item *nuova) {
  (void)vecchia;
  (void)nuova;
  fm_campo = NULL;
}

static void fm_nuova_apri(void) {
  struct menu_item *root = ui_push_menu(36, 7);
  struct menu_item *riga;

  if (root == NULL) {
    return;
  }
  root->on_popped_off = fm_nuova_chiuso;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "New folder");
  if (riga != NULL) {
    riga->disabled = 1;
  }
  ui_menu_add_divider(root);
  fm_campo = ui_menu_add_text_field_limit(MENU_FM_CREA, root, "Name", "", MAX_STR_VAL_LEN - 1);
  if (fm_campo != NULL) {
    fm_campo->textfield_gap = 3;
  }
  ui_menu_add_button(MENU_FM_CREA, root, "Create");
  ui_menu_add_button(MENU_FILE_RENAME_CANCEL, root, "Cancel");
  ui_select_first_interactive_item();
}

static void fm_nuova_applica(void) {
  char percorso[MAX_STR_VAL_LEN * 4];
  char nome[MAX_STR_VAL_LEN];
  char *a = nome;
  int r;

  if (fm_campo == NULL) {
    return;
  }
  snprintf(nome, sizeof(nome), "%s", fm_campo->str_value);
  while (*a == ' ') {
    a++;
  }
  for (r = (int)strlen(a); r > 0 && a[r - 1] == ' '; r--) {
    a[r - 1] = '\0';
  }
  snprintf(percorso, sizeof(percorso), "%s%s", fullpath(DIR_FILES, ""), a);
  r = bmc_fop_cartella_nuova(percorso);
  printf("[FM] cartella nuova '%s': %d\n", percorso, r);
  if (r != 0) {
    fop_errore(r);
    return;
  }
  ui_pop_menu();
  fop_menu_id = MENU_FM_FILE;
  fop_rifai_la_lista(a);
  overlay_avviso("FOLDER CREATED");
}


static int fm_evento(struct menu_item *item) {
  struct menu_item finta;

  switch (item->id) {
  case MENU_FILE_MANAGER:
    show_files(DIR_FILES, FILTER_NONE, MENU_FM_FILE, 0);
    overlay_avviso("ENTER OR F6: COPY, RENAME...");
    return 1;
  case MENU_FM_NUOVA:
    fm_nuova_apri();
    return 1;
  case MENU_FM_INCOLLA:
    memset(&finta, 0, sizeof(finta));
    finta.id = MENU_FM_FILE;
    fop_tasto_appunti(ui_menu_in_cima(), &finta, KEYCODE_v);
    return 1;
  case MENU_FM_AZIONE:
    fm_azione(item->value);
    return 1;
  case MENU_FM_CREA:
    if (item->type != TEXTFIELD || ui_value_changed_by_return()) {
      fm_nuova_applica();
    }
    return 1;
  default:
    return 0;
  }
}




static void ricerca_campo_scritto(struct menu_item *cur) {
  if (cur == NULL || cur->sub_id != MENU_SUB_SEARCH || !ricerca_riga ||
      cur != ricerca_item_riga) {
    return;
  }
  strncpy(ricerca_bozza, cur->str_value, RICERCA_MAX);
  ricerca_bozza[RICERCA_MAX] = '\0';
  ricerca_pos = cur->value;
  ricerca_da_rifare = 1;
}





static void ricerca_dopo_i_tasti(void) {
  struct menu_item *riga = ricerca_item_riga;

  if (!ricerca_da_rifare) {
    return;
  }
  ricerca_da_rifare = 0;
  if (!ui_enabled || riga == NULL || ricerca_root == NULL ||
      ui_menu_in_cima() != ricerca_root ||
      ricerca_indice(ricerca_root, riga) < 0) {
    ricerca_pos = -1;
    return;
  }
  ricerca_testo_da(ricerca_bozza);
  ricerca_riga = 1;
  ricerca_sul_primo = 0;
  ricerca_da_se = 1;
  rilista_stessa_finestra(riga, 1);
}




static int ricerca_tasto(struct menu_item *cur, char ch) {
  struct menu_item *riga = NULL;
  size_t n;

  if (cur == NULL || lista_col_nome_nuovo(cur->id) ||
      menu_file_item_to_dir_index(cur) < 0) {
    return 0;
  }
  if (cur->sub_id != MENU_SUB_PICK_FILE && cur->sub_id != MENU_SUB_PICK_DIR &&
      cur->sub_id != MENU_SUB_UP_DIR && cur->sub_id != MENU_SUB_ENTER_DIR &&
      cur->sub_id != MENU_SUB_SELECT_VOLUME &&
      cur->sub_id != MENU_SUB_SEARCH) {
    return 0;
  }

  if (ch != '\b' && ((unsigned char)ch < 0x20 || (unsigned char)ch > 0x7e)) {
    return 0;
  }


  if (ricerca_riga && ricerca_root != NULL && ricerca_item_riga != NULL &&
      ricerca_indice(ricerca_root, cur) >= 0 &&
      ricerca_indice(ricerca_root, ricerca_item_riga) >= 0) {
    riga = ricerca_item_riga;
  }

  if (cur->sub_id == MENU_SUB_SEARCH) {

    if (ch != '\b' || riga == NULL || cur->str_value[0] != '\0') {
      return 0;
    }
    ricerca_spegni();
    ricerca_da_se = 1;
    rilista_stessa_finestra(cur, 1);
    return 1;
  }

  if (riga != NULL) {


    n = strlen(riga->str_value);
    if (ch == '\b') {
      if (n > 0) {
        riga->str_value[n - 1] = '\0';
      }
    } else if (n < RICERCA_MAX) {
      riga->str_value[n] = ch;
      riga->str_value[n + 1] = '\0';
    }
    riga->value = strlen(riga->str_value);
    ricerca_campo_scritto(riga);
    ui_to_top();
    ui_set_cur_pos(ricerca_indice(ricerca_root, riga));
    return 1;
  }

  if (ch == '\b') {
    return 0;
  }

  ricerca_bozza[0] = ch;
  ricerca_bozza[1] = '\0';
  ricerca_testo_da(ricerca_bozza);
  ricerca_riga = 1;
  ricerca_sul_primo = 0;
  ricerca_da_se = 1;
  rilista_stessa_finestra(cur, 1);
  return 1;
}



static void ricerca_applica(struct menu_item *riga) {
  char testo[RICERCA_MAX + 1];
  size_t n;

  strncpy(testo, riga->str_value, RICERCA_MAX);
  testo[RICERCA_MAX] = '\0';
  n = strlen(testo);
  while (n > 0 && testo[n - 1] == ' ') {
    testo[--n] = '\0';
  }
  if (n == 0) {
    ricerca_spegni();
  } else {
    strcpy(ricerca_testo, testo);
    strcpy(ricerca_bozza, testo);
    ricerca_riga = 1;
    ricerca_sul_primo = 1;
  }
  ricerca_da_se = 1;
  rilista_stessa_finestra(riga, 1);
}


static void ricerca_ricorda_scelto(struct menu_item *item) {
  if (ricerca_testo[0] == '\0' || item->type == TEXTFIELD ||
      item->sub_id != MENU_SUB_PICK_FILE) {
    return;
  }
  ricerca_scelto_dir = menu_file_item_to_dir_index(item);
  strncpy(ricerca_scelto, item->str_value, sizeof(ricerca_scelto) - 1);
  ricerca_scelto[sizeof(ricerca_scelto) - 1] = '\0';
}

static void toggle_warp(int value) {
  emux_set_warp(value);
  overlay_warp_changed(value);
  warp_item->value = value;
}

// Tell videoarch the new settings made from the menu.
static void do_video_settings(int layer) {





  double lpad = 0;
  double rpad = 0;
  double tpad = 0;
  double bpad = 0;
  int zlayer = 0;

  struct menu_item* hcenter_item;
  struct menu_item* vcenter_item;
  struct menu_item* hborder_item;
  struct menu_item* vborder_item;
  struct menu_item* h_str_item;
  struct menu_item* v_str_item;
  int h_int_stretch;
  int v_int_stretch;
  int use_h_int_stretch;
  int use_v_int_stretch;

  int canvas_index;
  if (layer == FB_LAYER_VIC) {
     canvas_index = VIC_INDEX;
  } else if (layer == FB_LAYER_VDC) {
     canvas_index = VDC_INDEX;
  } else {
     return;
  }

  hcenter_item = h_center_item[canvas_index];
  vcenter_item = v_center_item[canvas_index];
  hborder_item = h_border_item[canvas_index];
  vborder_item = v_border_item[canvas_index];
  h_str_item = h_stretch_item[canvas_index];
  v_str_item = v_stretch_item[canvas_index];
  h_int_stretch = h_integer_stretch[canvas_index];
  v_int_stretch = v_integer_stretch[canvas_index];
  use_h_int_stretch = use_h_integer_stretch[canvas_index];
  use_v_int_stretch = use_v_integer_stretch[canvas_index];







  const int menu_ready = hcenter_item != NULL && vcenter_item != NULL &&
                         hborder_item != NULL && vborder_item != NULL &&
                         h_str_item != NULL && v_str_item != NULL;
  const int default_h_stretch =
      emux_machine_class == BMC64_MACHINE_CLASS_VIC20 ? DEFAULT_VIC_H_STRETCH
                                                     : DEFAULT_VICII_H_STRETCH;

  int hc = menu_ready ? hcenter_item->value : 0;
  int vc = menu_ready ? vcenter_item->value : 0;
  int vid_hc = hc;
  int vid_vc = vc;

  if (menu_ready && active_display_item != NULL &&
      emux_machine_class == BMC64_MACHINE_CLASS_C128) {


     if ((active_display_item->value == MENU_ACTIVE_DISPLAY_VICII && layer == FB_LAYER_VIC) ||
         (active_display_item->value == MENU_ACTIVE_DISPLAY_VDC && layer == FB_LAYER_VDC) ||
         active_display_item->value == MENU_ACTIVE_DISPLAY_DUE_HDMI) {
        lpad = 0; rpad = 0; tpad = 0; bpad = 0; zlayer = layer == FB_LAYER_VIC ? 0 : 1;
     } else if (active_display_item->value == MENU_ACTIVE_DISPLAY_SIDE_BY_SIDE) {
        // VIC on the left, VDC on the right, always, no swapping
        use_h_int_stretch = 0;
        use_v_int_stretch = 0;
        if (layer == FB_LAYER_VIC) {
            lpad = 0; rpad = .50d; tpad = 0; bpad = 0; zlayer = 0;
        } else {
            lpad = .50d; rpad = 0; tpad = 0; bpad = 0; zlayer = 1;
        }
        // Always ignore centering in this mode
        vid_hc = 0;
        vid_vc = 0;
     } else if (active_display_item->value == MENU_ACTIVE_DISPLAY_PIP) {
        if ((layer == FB_LAYER_VIC && pip_swapped_item->value == 0) ||
            (layer == FB_LAYER_VDC && pip_swapped_item->value == 1)) {
            // full screen for this layer
            lpad = 0; rpad = 0; tpad = 0; bpad = 0; zlayer = 0;
        } else {
            use_h_int_stretch = 0;
            use_v_int_stretch = 0;
            zlayer = 1;
            if (pip_location_item->value == MENU_PIP_TOP_LEFT) {
              // top left quad
              lpad = .05d; rpad = .65d; tpad = .05d; bpad = .65d;
            } else if (pip_location_item->value == MENU_PIP_TOP_RIGHT) {
              // top right quad
              lpad = .65d; rpad = .05d; tpad = .05d; bpad = .65d;
            } else if (pip_location_item->value == MENU_PIP_BOTTOM_RIGHT) {
              // bottom right quad
              lpad = .65d; rpad = .05d; tpad = .65d; bpad = .05d;
            } else if (pip_location_item->value == MENU_PIP_BOTTOM_LEFT) {
              // bottom left quad
              lpad = .05d; rpad = .65d; tpad = .65d; bpad = .05d;
            }
            // Always ignore centering in this mode
            vid_hc = 0;
            vid_vc = 0;
        }
    } else if (active_display_item->value == MENU_ACTIVE_DISPLAY_VDC && layer == FB_LAYER_VIC) {






        lpad = 0; rpad = 0; tpad = 0; bpad = 0; zlayer = 0;
    } else {
        return;
    }
  } else {
     // Only 1 display for this machine. Full screen.
     lpad = 0; rpad = 0; tpad = 0; bpad = 0; zlayer = 0;
  }

  int h = menu_ready ? hborder_item->value : 0;
  int v = menu_ready ? vborder_item->value : 0;
  double hs = (double)(menu_ready ? h_str_item->value : default_h_stretch)
              / 1000.0d;
  double vs = (double)(menu_ready ? v_str_item->value : DEFAULT_VICII_V_STRETCH)
              / 1000.0d;

  double vid_hstretch = hs;
  if (menu_ready && active_display_item != NULL &&
      emux_machine_class == BMC64_MACHINE_CLASS_C128 &&
          active_display_item->value == MENU_ACTIVE_DISPLAY_SIDE_BY_SIDE) {
     // For side-by-side, it makes more sense to fill horizontal then scale
     // vertical since we just cut horizontal in half. So pass in negative
     // hstretch.
     vid_hstretch = -hs;
  }

  // Tell videoarch about these changes
  emux_apply_video_adjustments(layer, vid_hc, vid_vc,
     h, v,
     vid_hstretch, vs,
     h_int_stretch, v_int_stretch,
     use_h_int_stretch, use_v_int_stretch,
     lpad, rpad, tpad, bpad, zlayer);

  if (layer == FB_LAYER_VIC) {
     // Make UI match VIC settings except for padding.
     emux_apply_video_adjustments(
        FB_LAYER_UI, hc, vc,
        h, v,
        hs, vs,
        h_integer_stretch[0], v_integer_stretch[0],
        use_h_integer_stretch[0], use_v_integer_stretch[0],
        0, 0, 0, 0, 3);
  }
}




static void sid_aggiorna_righe(void) {
  int quanti = emux_sid_quanti_brani();
  int ora;

  if (sid_titolo_item == NULL) {
    return;
  }
  if (quanti <= 0) {



    snprintf(sid_titolo_item->name, MAX_MENU_STR, "(no SID loaded)");
    sid_autore_item->name[0] = '\0';
    sid_diritti_item->name[0] = '\0';
    sid_brano_item->name[0] = '\0';
    return;
  }
  snprintf(sid_titolo_item->name, MAX_MENU_STR, "%s", emux_sid_chi_suona(0));
  snprintf(sid_autore_item->name, MAX_MENU_STR, "by %s",
           emux_sid_chi_suona(1));
  snprintf(sid_diritti_item->name, MAX_MENU_STR, "%s", emux_sid_chi_suona(2));
  ora = emux_sid_quale_brano();
  if (ora < 1) {
    ora = 1;
  }
  snprintf(sid_brano_item->name, MAX_MENU_STR, "Tune %d of %d", ora, quanti);
}




static void tasto_sid(void) {
  if (emux_machine_class != BMC64_MACHINE_CLASS_C64) {
    overlay_avviso("NO SID PLAYER ON THIS MACHINE");
    return;
  }







  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    return;
  }
  ui_pop_all_and_toggle();
  show_files(DIR_SIDS, FILTER_SID, MENU_SID_FILE, 0);



  ui_esc_chiude_tutto = 1;
}












static int sid_macchina = 0;
static int sid_macchina_chiesto = 0;

static void sid_macchina_apre_elenco(void) {
  sid_macchina_chiesto = 0;
  if (!sid_macchina || ui_enabled || emux_sid_quanti_brani() > 0) {
    return;
  }
  ui_pop_all_and_toggle();
  show_files(DIR_SIDS, FILTER_SID, MENU_SID_FILE, 0);






}





static void max_elenco_cartucce(void) {
  static int quadri = 0;

  if (quadri < 0 || !emux_max_machine() || ui_enabled || ++quadri < 100) {
    return;
  }
  quadri = -1;
  if (max_rifiutata) {
    overlay_avviso("NOT FOR MAX MACHINE / ULTIMAX");
  }
  if (cartridge_get_id != NULL && cartridge_get_id(0) == -1) {
    emu_quick_func_interrupt(BTN_ASSIGN_ATTACH_CART_2);
  }
}

void menu_sid_macchina_tick(void) {
  max_elenco_cartucce();
  if (sid_macchina && !sid_macchina_chiesto && !ui_enabled &&
      emux_sid_quanti_brani() <= 0) {
    sid_macchina_chiesto = 1;
    emu_quick_func_interrupt(BTN_ASSIGN_SID_MACCHINA);
  }
}














#define rom_222_di_prima 0



static int rom_dir_dentro(const char *d, const char *base) {
  const size_t n = strlen(base);
  if (n == 1 && base[0] == '/') {
    return 1;
  }
  return strncasecmp(d, base, n) == 0 && (d[n] == '\0' || d[n] == '/');
}

static void rom_dir_della_macchina(void) {
  const char *d = current_dir_names[DIR_ROMS];
  if (rom_222_di_prima) {
    if (emux_machine_class != BMC64_MACHINE_CLASS_SCPU64 && strncmp(d, "/SCPU64", 7) == 0 &&
        (d[7] == '\0' || d[7] == '/')) {
      strcpy(current_dir_names[DIR_ROMS], machine_sub_dir);
    }
    return;
  }
  if (!rom_dir_dentro(d, machine_sub_dir)) {
    strcpy(current_dir_names[DIR_ROMS], machine_sub_dir);
  }
}


static void rom_dir_dei_drive(void) {
  if (rom_222_di_prima) {
    rom_dir_della_macchina();
    return;
  }
  if (!rom_dir_dentro(current_dir_names[DIR_ROMS], "/DRIVES")) {
    strcpy(current_dir_names[DIR_ROMS], "/DRIVES");
  }
}































static void menu_machine_reset(int type, int pop) {
  // The IEC dir may have been changed by the emulated machine. On reset,
  // we reset back to the last dir set by the user.
  emux_set_iec_dir(8, last_iec_dir[0]);
  emux_set_iec_dir(9, last_iec_dir[1]);
  emux_set_iec_dir(10, last_iec_dir[2]);
  emux_set_iec_dir(11, last_iec_dir[3]);
  if (type == 0) {
    automatici_finiti(0, "hard reset");
  }




  emux_real_drive_molla();
  emux_reset(type);
  if (bmc_velocita_sid_riparte != NULL) {
    bmc_velocita_sid_riparte();
  }
  vkbd_tasti_alzati();
  emu_sid_in_pausa = 0;
  if (pop) {
     ui_pop_all_and_toggle();
  }
}



static void reset_shader_params() {
  s_curvature_item->value = 0;
  s_curvature_x_item->value = 10;
  s_curvature_y_item->value = 15;
  s_skew_x_item->value = 0;
  s_skew_y_item->value = 0;
  s_trapezoid_item->value = 0;
  s_rotation_item->value = 0;
  s_overscan_item->value = 0;
  s_convergence_item->value = 0;
  s_red_offset_x_item->value = 25;
  s_red_offset_y_item->value = 0;
  s_blue_offset_x_item->value = -25;
  s_blue_offset_y_item->value = 0;
  s_convergence_radial_strength_item->value = 25;
  s_horizontal_filtering_item->value = 1;
  s_sigma_x_item->value = 50;
  s_edge_blur_item->value = 0;
  s_edge_blur_strength_item->value = 30;
  s_edge_blur_radius_item->value = 70;
  s_mask_enable_item->value = 0;
  s_mask_item->value = 0;
  s_mask_brightness_item->value = 70;
  s_scanlines_item->value = 1;
  s_multisample_item->value = 1;
  s_scanline_weight_item->value = 60;
  s_scanline_gap_brightness_item->value = 12;
  s_bloom_item->value = 1;
  s_bloom_factor_item->value = 150;
  s_vignette_item->value = 0;
  s_vignette_strength_item->value = 25;
  s_vignette_scale_item->value = 75;
  s_vignette_softness_item->value = 45;
  s_uneven_illumination_item->value = 0;
  s_uneven_illumination_strength_item->value = 15;
  s_uneven_illumination_scale_item->value = 25;
  s_horizontal_jitter_item->value = 0;
  s_horizontal_jitter_strength_item->value = 10;
  s_horizontal_jitter_frequency_item->value = 18;
  s_horizontal_jitter_speed_item->value = 0;
  s_composite_artifacts_item->value = 0;
  s_composite_chroma_blur_item->value = 25;
  s_composite_luma_sharpen_item->value = 10;
  s_composite_color_bleed_item->value = 15;
  s_glass_reflection_item->value = 0;
  s_glass_reflection_angle_item->value = -20;
  s_glass_reflection_width_item->value = 25;
  s_glass_reflection_position_item->value = 35;
  s_rounded_screen_mask_item->value = 0;
  s_rounded_corner_radius_item->value = 20;
  s_rounded_border_softness_item->value = 15;
  s_edge_glow_item->value = 0;
  s_edge_glow_strength_item->value = 15;
  s_edge_glow_width_item->value = 20;
  s_noise_item->value = 0;
  s_luminance_noise_item->value = 10;
  s_chroma_noise_item->value = 8;
  s_noise_speed_item->value = 0;
  s_output_response_item->value = 1;
  s_response_mode_item->value = 1;
  s_level_mapping_item->value = BMX_OUTPUT_LEVEL_MAPPING_CUBIC;
  s_input_gamma_item->value = 240;
  s_output_gamma_item->value = 220;
  s_response_saturation_item->value = 100;
  s_black_level_item->value = 0;
  s_white_clip_item->value = 100;
}

static void set_shader_items_disabled(struct menu_item **items,
                                      unsigned int count,
                                      int disabled) {
  for (unsigned int i = 0; i < count; ++i) {
    items[i]->disabled = disabled;
  }
}

static int crt_shader_preview_layer(void) {
  if (emux_machine_class != BMC64_MACHINE_CLASS_C128 ||
      active_display_item == NULL) {
    return FB_LAYER_VIC;
  }

  if (active_display_item->value == MENU_ACTIVE_DISPLAY_VDC ||
      (active_display_item->value == MENU_ACTIVE_DISPLAY_PIP &&
       pip_swapped_item != NULL && pip_swapped_item->value != 0)) {
    return FB_LAYER_VDC;
  }
  return FB_LAYER_VIC;
}

static int crt_shader_display_mode_supported(void) {
  if (emux_machine_class != BMC64_MACHINE_CLASS_C128 ||
      active_display_item == NULL ||
      active_display_item->value == MENU_ACTIVE_DISPLAY_VICII) {
    return 1;
  }

  if (active_display_item->value == MENU_ACTIVE_DISPLAY_VDC) {
    // Legacy EGL applies shader state only to the VIC layer. Board-specific
    // backends advertise support for this specific C128 base layer.
    return circle_shader_backend_available_for_layer(FB_LAYER_VDC);
  }
  return 0;
}

static void reveal_crt_shader_preview(void) {
  ui_canvas_reveal_temp(crt_shader_preview_layer());
}

static void mark_crt_shader_preview_hidden(void) {
  if (crt_shader_preview_layer() == FB_LAYER_VDC) {
    vdc_showing = 0;
  } else {
    vic_showing = 0;
  }
}

static void sanity_check_shader_params(void) {
  if (s_response_saturation_item->value < 0) {
    s_response_saturation_item->value = 0;
  } else if (s_response_saturation_item->value > 100) {
    s_response_saturation_item->value = 100;
  }
  if (s_level_mapping_item->value < BMX_OUTPUT_LEVEL_MAPPING_LINEAR ||
      s_level_mapping_item->value > BMX_OUTPUT_LEVEL_MAPPING_TOE_SHOULDER) {
    s_level_mapping_item->value = BMX_OUTPUT_LEVEL_MAPPING_CUBIC;
  }

  struct menu_item *all_items[] = {
    s_curvature_item, s_curvature_x_item, s_curvature_y_item,
    s_skew_x_item, s_skew_y_item, s_trapezoid_item, s_rotation_item,
    s_overscan_item, s_convergence_item, s_red_offset_x_item,
    s_red_offset_y_item, s_blue_offset_x_item, s_blue_offset_y_item,
    s_convergence_radial_strength_item, s_horizontal_filtering_item,
    s_sigma_x_item, s_edge_blur_item, s_edge_blur_strength_item,
    s_edge_blur_radius_item, s_scanlines_item, s_multisample_item,
    s_scanline_weight_item, s_scanline_gap_brightness_item,
    s_mask_enable_item, s_mask_item, s_mask_brightness_item,
    s_bloom_item, s_bloom_factor_item, s_vignette_item,
    s_vignette_strength_item, s_vignette_scale_item,
    s_vignette_softness_item, s_uneven_illumination_item,
    s_uneven_illumination_strength_item, s_uneven_illumination_scale_item,
    s_horizontal_jitter_item, s_horizontal_jitter_strength_item,
    s_horizontal_jitter_frequency_item, s_horizontal_jitter_speed_item,
    s_composite_artifacts_item,
    s_composite_chroma_blur_item, s_composite_luma_sharpen_item,
    s_composite_color_bleed_item, s_glass_reflection_item,
    s_glass_reflection_angle_item, s_glass_reflection_width_item,
    s_glass_reflection_position_item, s_rounded_screen_mask_item,
    s_rounded_corner_radius_item, s_rounded_border_softness_item,
    s_edge_glow_item, s_edge_glow_strength_item, s_edge_glow_width_item,
    s_noise_item, s_luminance_noise_item, s_chroma_noise_item,
    s_noise_speed_item,
    s_output_response_item, s_response_mode_item, s_level_mapping_item,
    s_input_gamma_item,
    s_output_gamma_item, s_response_saturation_item, s_black_level_item,
    s_white_clip_item
  };
  set_shader_items_disabled(all_items,
      sizeof all_items / sizeof all_items[0], 0);

  if (!s_enable_shader_item->value ||
      !crt_shader_display_mode_supported()) {
    set_shader_items_disabled(all_items,
        sizeof all_items / sizeof all_items[0], 1);
    return;
  }

#define DISABLE_GROUP_IF_OFF(toggle, ...) do { \
  struct menu_item *group_items[] = {__VA_ARGS__}; \
  if (!(toggle)->value) { \
    set_shader_items_disabled(group_items, \
        sizeof group_items / sizeof group_items[0], 1); \
  } \
} while (0)

  DISABLE_GROUP_IF_OFF(s_curvature_item,
      s_curvature_x_item, s_curvature_y_item, s_skew_x_item, s_skew_y_item,
      s_trapezoid_item, s_rotation_item, s_overscan_item);
  DISABLE_GROUP_IF_OFF(s_convergence_item,
      s_red_offset_x_item, s_red_offset_y_item, s_blue_offset_x_item,
      s_blue_offset_y_item, s_convergence_radial_strength_item);
  DISABLE_GROUP_IF_OFF(s_horizontal_filtering_item, s_sigma_x_item);
  DISABLE_GROUP_IF_OFF(s_edge_blur_item,
      s_edge_blur_strength_item, s_edge_blur_radius_item);
  DISABLE_GROUP_IF_OFF(s_scanlines_item,
      s_multisample_item, s_scanline_weight_item,
      s_scanline_gap_brightness_item);
  DISABLE_GROUP_IF_OFF(s_mask_enable_item,
      s_mask_item, s_mask_brightness_item);
  DISABLE_GROUP_IF_OFF(s_bloom_item, s_bloom_factor_item);
  DISABLE_GROUP_IF_OFF(s_vignette_item,
      s_vignette_strength_item, s_vignette_scale_item,
      s_vignette_softness_item);
  DISABLE_GROUP_IF_OFF(s_uneven_illumination_item,
      s_uneven_illumination_strength_item, s_uneven_illumination_scale_item);
  DISABLE_GROUP_IF_OFF(s_horizontal_jitter_item,
      s_horizontal_jitter_strength_item, s_horizontal_jitter_frequency_item,
      s_horizontal_jitter_speed_item);
  DISABLE_GROUP_IF_OFF(s_composite_artifacts_item,
      s_composite_chroma_blur_item, s_composite_luma_sharpen_item,
      s_composite_color_bleed_item);
  DISABLE_GROUP_IF_OFF(s_glass_reflection_item,
      s_glass_reflection_angle_item, s_glass_reflection_width_item,
      s_glass_reflection_position_item);
  DISABLE_GROUP_IF_OFF(s_rounded_screen_mask_item,
      s_rounded_corner_radius_item, s_rounded_border_softness_item);
  DISABLE_GROUP_IF_OFF(s_edge_glow_item,
      s_edge_glow_strength_item, s_edge_glow_width_item);
  DISABLE_GROUP_IF_OFF(s_noise_item,
      s_luminance_noise_item, s_chroma_noise_item, s_noise_speed_item);
  DISABLE_GROUP_IF_OFF(s_output_response_item,
      s_response_mode_item, s_level_mapping_item, s_input_gamma_item,
      s_output_gamma_item,
      s_response_saturation_item, s_black_level_item, s_white_clip_item);

#undef DISABLE_GROUP_IF_OFF

  if (s_response_mode_item->disabled || s_response_mode_item->value == 1) {
    s_input_gamma_item->disabled = 1;
    s_output_gamma_item->disabled = 1;
  }
}







static int s_shader_fermo_nel_lettore = 0;

static void update_crt_shader_availability(void) {
  int available = allow_shader() && crt_shader_display_mode_supported() &&
                  !s_shader_fermo_nel_lettore;
  s_enable_shader_item->disabled = !available;
  strcpy(s_enable_shader_item->custom_toggle_label[0],
         available ? "No" : "Disabled");
  strcpy(s_enable_shader_item->custom_toggle_label[1],
         available ? "Yes" : "Disabled");
  s_crt_preset_item->disabled =
      !available || s_crt_preset_item->num_choices == 1;
}

static int apply_crt_shader_runtime(void) {
  int enabled = allow_shader() && crt_shader_display_mode_supported() &&
                s_enable_shader_item->value && !s_shader_fermo_nel_lettore;
  return circle_realloc_fbl(crt_shader_preview_layer(), enabled);
}

static void refresh_crt_shader_runtime(void) {
  update_crt_shader_availability();
  sanity_check_shader_params();
  int status = apply_crt_shader_runtime();
  if (status == 0) {
    return;
  }

  printf("menu: shader enable failed with %d; disabling\r\n", status);
  s_enable_shader_item->value = 0;
  emux_set_int(Setting_VideoFilter, MENU_VIDEO_FILTER_NONE);
  circle_realloc_fbl(crt_shader_preview_layer(), 0);
  update_crt_shader_availability();
  sanity_check_shader_params();
}

void menu_shader_lettore(int attivo) {
  attivo = attivo ? 1 : 0;
  if (attivo == s_shader_fermo_nel_lettore) {
    return;
  }
  s_shader_fermo_nel_lettore = attivo;


  passo_prima(attivo ? "shader fermo per il lettore SID"
                     : "shader di nuovo come nel menu");
  refresh_crt_shader_runtime();
  passo_fatto(attivo ? "shader fermo per il lettore SID"
                     : "shader di nuovo come nel menu");
}

static void handle_shader_param_change() {
  struct bmx_crt_effect_params params = {0};

  params.geometry_enabled = s_curvature_item->value;
  params.curvature_x = (float)s_curvature_x_item->value / 600.0f;
  params.curvature_y = (float)s_curvature_y_item->value / 600.0f;
  params.skew_x = (float)s_skew_x_item->value * 0.0008f;
  params.skew_y = (float)s_skew_y_item->value * 0.0008f;
  params.trapezoid = (float)s_trapezoid_item->value * 0.0015f;
  params.rotation_degrees = (float)s_rotation_item->value * 0.03f;
  params.overscan_scale = 1.0f + (float)s_overscan_item->value * 0.002f;

  params.convergence_enabled = s_convergence_item->value;
  params.red_offset_x = (float)s_red_offset_x_item->value / 100.0f;
  params.red_offset_y = (float)s_red_offset_y_item->value / 100.0f;
  params.blue_offset_x = (float)s_blue_offset_x_item->value / 100.0f;
  params.blue_offset_y = (float)s_blue_offset_y_item->value / 100.0f;
  params.convergence_radial_strength =
      (float)s_convergence_radial_strength_item->value * 0.02f;

  params.horizontal_filtering_enabled = s_horizontal_filtering_item->value;
  params.horizontal_sigma_x = (float)s_sigma_x_item->value / 100.0f;

  params.edge_blur_enabled = s_edge_blur_item->value;
  params.edge_blur_strength =
      (float)s_edge_blur_strength_item->value / 100.0f;
  params.edge_blur_radius =
      0.2f + (float)s_edge_blur_radius_item->value * 0.008f;

  params.scanlines_enabled = s_scanlines_item->value;
  params.scanline_multisample = s_multisample_item->value;
  params.scanline_weight = (float)s_scanline_weight_item->value / 10.0f;
  params.scanline_gap_brightness =
      (float)s_scanline_gap_brightness_item->value / 100.0f;

  params.phosphor_mask_enabled = s_mask_enable_item->value;
  params.phosphor_mask_type = s_mask_item->value + 1;
  params.phosphor_mask_brightness =
      (float)s_mask_brightness_item->value / 100.0f;

  params.bloom_enabled = s_bloom_item->value;
  params.bloom_factor = (float)s_bloom_factor_item->value / 100.0f;

  params.vignette_enabled = s_vignette_item->value;
  params.vignette_strength = (float)s_vignette_strength_item->value / 100.0f;
  params.vignette_scale = 0.2f + (float)s_vignette_scale_item->value * 0.008f;
  params.vignette_softness =
      0.02f + (float)s_vignette_softness_item->value * 0.0098f;

  params.uneven_illumination_enabled = s_uneven_illumination_item->value;
  params.uneven_illumination_strength =
      (float)s_uneven_illumination_strength_item->value * 0.0035f;
  params.uneven_illumination_scale =
      0.02f + (float)s_uneven_illumination_scale_item->value * 0.0023f;

  params.horizontal_jitter_enabled = s_horizontal_jitter_item->value;
  params.horizontal_jitter_strength =
      (float)s_horizontal_jitter_strength_item->value * 0.06f;
  params.horizontal_jitter_frequency =
      0.01f + (float)s_horizontal_jitter_frequency_item->value * 0.0039f;
  params.horizontal_jitter_speed =
      (float)s_horizontal_jitter_speed_item->value / 100.0f;

  params.composite_artifacts_enabled = s_composite_artifacts_item->value;
  params.composite_chroma_blur =
      (float)s_composite_chroma_blur_item->value * 0.02f;
  params.composite_luma_sharpen =
      (float)s_composite_luma_sharpen_item->value / 100.0f;
  params.composite_color_bleed =
      (float)s_composite_color_bleed_item->value * 0.006f;

  params.glass_reflection_enabled = s_glass_reflection_item->value;
  params.glass_reflection_angle =
      (float)s_glass_reflection_angle_item->value;
  params.glass_reflection_width =
      0.02f + (float)s_glass_reflection_width_item->value * 0.0058f;
  params.glass_reflection_position =
      (float)s_glass_reflection_position_item->value / 100.0f;

  params.rounded_screen_mask_enabled = s_rounded_screen_mask_item->value;
  params.rounded_corner_radius =
      (float)s_rounded_corner_radius_item->value * 0.002f;
  params.rounded_border_softness =
      (float)s_rounded_border_softness_item->value * 0.0008f;

  params.edge_glow_enabled = s_edge_glow_item->value;
  params.edge_glow_strength =
      (float)s_edge_glow_strength_item->value * 0.0035f;
  params.edge_glow_width =
      0.01f + (float)s_edge_glow_width_item->value * 0.0034f;

  params.noise_enabled = s_noise_item->value;
  params.luminance_noise = (float)s_luminance_noise_item->value * 0.001f;
  params.chroma_noise = (float)s_chroma_noise_item->value * 0.0008f;
  params.noise_speed = (float)s_noise_speed_item->value / 100.0f;

  params.output_response_enabled = s_output_response_item->value;
  params.output_response_fast =
      s_output_response_item->value && s_response_mode_item->value == 1;
  params.output_level_mapping = s_level_mapping_item->value;
  params.input_gamma = (float)s_input_gamma_item->value / 100.0f;
  params.output_gamma = (float)s_output_gamma_item->value / 100.0f;
  params.output_saturation =
      (float)s_response_saturation_item->value / 100.0f;
  params.black_level = (float)s_black_level_item->value / 100.0f;
  params.white_clip = (float)s_white_clip_item->value / 100.0f;
  params.bilinear_interpolation = scaling_interp_mode() != 0;

  circle_set_shader_params(&params);

  // Setting shader params hides the layer.
  mark_crt_shader_preview_hidden();
}

static int crt_preset_ascii_compare(const char *left, const char *right) {
  while (*left != '\0' && *right != '\0') {
    int left_char = tolower((unsigned char)*left);
    int right_char = tolower((unsigned char)*right);
    if (left_char != right_char) {
      return left_char - right_char;
    }
    ++left;
    ++right;
  }
  return (unsigned char)*left - (unsigned char)*right;
}

static int crt_preset_name_compare(const char *left, const char *right) {
  int left_default = crt_preset_ascii_compare(left, "Default") == 0;
  int right_default = crt_preset_ascii_compare(right, "Default") == 0;
  if (left_default != right_default) {
    return left_default ? -1 : 1;
  }
  return crt_preset_ascii_compare(left, right);
}

static int crt_preset_has_extension(const char *name) {
  size_t name_length = strlen(name);
  size_t extension_length = strlen(CRT_PRESET_EXTENSION);
  return name_length > extension_length &&
         crt_preset_ascii_compare(name + name_length - extension_length,
                                  CRT_PRESET_EXTENSION) == 0;
}

static int find_crt_preset_choice(const char *name) {
  if (s_crt_preset_item == NULL) {
    return -1;
  }
  for (int i = 1; i < s_crt_preset_item->num_choices; ++i) {
    if (crt_preset_ascii_compare(s_crt_preset_item->choices[i], name) == 0) {
      return i;
    }
  }
  return -1;
}

static void swap_crt_preset_choices(int left, int right) {
  char name[MAX_MENU_STR];
  char path[MAX_STR_VAL_LEN];

  strcpy(name, s_crt_preset_item->choices[left]);
  strcpy(s_crt_preset_item->choices[left],
         s_crt_preset_item->choices[right]);
  strcpy(s_crt_preset_item->choices[right], name);

  strcpy(path, s_crt_preset_paths[left]);
  strcpy(s_crt_preset_paths[left], s_crt_preset_paths[right]);
  strcpy(s_crt_preset_paths[right], path);
}

static void populate_crt_preset_menu(void) {
  memset(s_crt_preset_paths, 0, sizeof(s_crt_preset_paths));
  s_crt_preset_item->num_choices = 1;
  s_crt_preset_item->value = CRT_PRESET_CURRENT_CHOICE;
  strcpy(s_crt_preset_item->choices[CRT_PRESET_CURRENT_CHOICE],
         "Current Settings");
  s_crt_preset_applied_choice = CRT_PRESET_CURRENT_CHOICE;

  DIR *directory = opendir(CRT_PRESET_DIR);
  if (directory == NULL) {
    s_crt_preset_item->disabled = 1;
    printf("boot: crt preset directory missing path=%s\n", CRT_PRESET_DIR);
    return;
  }

  struct dirent *entry;
  while ((entry = readdir(directory)) != NULL) {
    if (!crt_preset_has_extension(entry->d_name)) {
      continue;
    }
    if (s_crt_preset_item->num_choices >= MAX_CHOICES) {
      printf("boot: crt preset limit reached max=%u\n",
             (unsigned int)(MAX_CHOICES - 1));
      break;
    }

    size_t name_length = strlen(entry->d_name) - strlen(CRT_PRESET_EXTENSION);
    if (name_length == 0 || name_length >= MAX_MENU_STR) {
      printf("boot: crt preset filename skipped name=%s\n", entry->d_name);
      continue;
    }

    char display_name[MAX_MENU_STR];
    memcpy(display_name, entry->d_name, name_length);
    display_name[name_length] = '\0';
    if (find_crt_preset_choice(display_name) >= 0) {
      printf("boot: crt preset duplicate name skipped name=%s\n",
             display_name);
      continue;
    }

    char path[MAX_STR_VAL_LEN];
    int path_length = snprintf(path, sizeof(path), "%s/%s",
                               CRT_PRESET_DIR, entry->d_name);
    if (path_length < 0 || (size_t)path_length >= sizeof(path)) {
      printf("boot: crt preset path skipped name=%s\n", entry->d_name);
      continue;
    }
    struct stat file_info;
    if (stat(path, &file_info) != 0 || S_ISDIR(file_info.st_mode)) {
      continue;
    }

    int choice = s_crt_preset_item->num_choices++;
    strcpy(s_crt_preset_item->choices[choice], display_name);
    strcpy(s_crt_preset_paths[choice], path);
  }
  closedir(directory);

  for (int i = 2; i < s_crt_preset_item->num_choices; ++i) {
    int current = i;
    while (current > 1 &&
           crt_preset_name_compare(s_crt_preset_item->choices[current],
                                   s_crt_preset_item->choices[current - 1]) < 0) {
      swap_crt_preset_choices(current, current - 1);
      --current;
    }
  }

  s_crt_preset_item->disabled = s_crt_preset_item->num_choices == 1;
  printf("boot: crt presets found=%u default=%s\n",
         (unsigned int)(s_crt_preset_item->num_choices - 1),
         find_crt_preset_choice("Default") > 0 ? "yes" : "no");
}

static int crt_preset_item_bounds(const struct menu_item *item,
                                  int *min_value,
                                  int *max_value) {
  switch (item->type) {
    case TOGGLE:
    case CHECKBOX:
      *min_value = 0;
      *max_value = 1;
      return 1;
    case RANGE:
      *min_value = item->min;
      *max_value = item->max;
      return 1;
    case MULTIPLE_CHOICE:
      if (item->num_choices <= 0) {
        return 0;
      }
      *min_value = 0;
      *max_value = item->num_choices - 1;
      return 1;
    default:
      return 0;
  }
}



static void remember_crt_parameters(void) {
  for (size_t i = 0; i < CRT_PRESET_FIELD_COUNT; ++i) {
    struct menu_item *bound_item = *s_crt_preset_bindings[i].item;
    s_crt_baseline[i] = bound_item != NULL ? bound_item->value : 0;
  }
  s_crt_modified = 0;
}

static int crt_parameters_changed(void) {
  for (size_t i = 0; i < CRT_PRESET_FIELD_COUNT; ++i) {
    struct menu_item *bound_item = *s_crt_preset_bindings[i].item;
    if (bound_item != NULL && bound_item->value != s_crt_baseline[i]) {
      return 1;
    }
  }
  return 0;
}

static int load_crt_preset_choice(int choice) {
  if (choice == CRT_PRESET_CURRENT_CHOICE) {
    s_crt_preset_applied_choice = CRT_PRESET_CURRENT_CHOICE;
    return 1;
  }
  if (s_crt_preset_item == NULL || choice < 1 ||
      choice >= s_crt_preset_item->num_choices) {
    return 0;
  }

  struct crt_preset_field fields[CRT_PRESET_FIELD_COUNT];
  int values[CRT_PRESET_FIELD_COUNT];
  for (size_t i = 0; i < CRT_PRESET_FIELD_COUNT; ++i) {
    struct menu_item *bound_item = *s_crt_preset_bindings[i].item;
    fields[i].key = s_crt_preset_bindings[i].key;
    if (bound_item == NULL ||
        !crt_preset_item_bounds(bound_item, &fields[i].min, &fields[i].max)) {
      printf("boot: crt preset schema error key=%s\n", fields[i].key);
      return 0;
    }
  }

  FILE *fp = fopen(s_crt_preset_paths[choice], "r");
  if (fp == NULL) {
    printf("boot: crt preset invalid name=%s status=io-error path=%s\n",
           s_crt_preset_item->choices[choice], s_crt_preset_paths[choice]);
    return 0;
  }

  struct crt_preset_result result;
  enum crt_preset_status status =
      crt_preset_parse(fp, fields, CRT_PRESET_FIELD_COUNT, values, &result);
  fclose(fp);
  if (status != CRT_PRESET_OK) {
    printf("boot: crt preset invalid name=%s status=%s line=%u key=%s\n",
           s_crt_preset_item->choices[choice],
           crt_preset_status_name(status), result.line,
           result.key[0] != '\0' ? result.key : "-");
    return 0;
  }

  for (size_t i = 0; i < CRT_PRESET_FIELD_COUNT; ++i) {
    (*s_crt_preset_bindings[i].item)->value = values[i];
  }
  sanity_check_shader_params();
  s_crt_preset_item->value = choice;
  s_crt_preset_applied_choice = choice;
  remember_crt_parameters();

  printf("boot: crt preset loaded name=%s clamped=%u unknown=%u",
         s_crt_preset_item->choices[choice], result.clamped_count,
         result.unknown_count);
  if (result.clamped_count > 0) {
    printf(" first_clamped=%s", result.first_clamped_key);
  }
  printf("\n");
  return 1;
}

static void mark_crt_preset_modified(void) {
  if (s_crt_preset_item != NULL) {
    s_crt_preset_item->value = CRT_PRESET_CURRENT_CHOICE;
  }
  s_crt_preset_applied_choice = CRT_PRESET_CURRENT_CHOICE;
  s_crt_modified = crt_parameters_changed();
}

static void disable_all_crt_effects(void) {
  static const char suffix[] = ".enabled";
  for (size_t i = 0; i < CRT_PRESET_FIELD_COUNT; ++i) {
    const char *key = s_crt_preset_bindings[i].key;
    size_t key_length = strlen(key);
    size_t suffix_length = sizeof(suffix) - 1;
    if (key_length >= suffix_length &&
        strcmp(key + key_length - suffix_length, suffix) == 0) {
      (*s_crt_preset_bindings[i].item)->value = 0;
    }
  }
  mark_crt_preset_modified();
}

static void apply_startup_crt_preset(int settings_loaded) {



  if (settings_loaded && s_crt_saved_name_letto) {
    if (strcmp(s_crt_saved_name, CRT_PRESET_SALVATO_CORRENTE) == 0) {
      mark_crt_preset_modified();
      printf("boot: crt preset saved=current-settings\n");
      return;
    }
    int saved_choice = find_crt_preset_choice(s_crt_saved_name);
    if (saved_choice > CRT_PRESET_CURRENT_CHOICE &&
        load_crt_preset_choice(saved_choice)) {
      return;
    }
    printf("boot: crt preset saved name=%s not available\n",
           s_crt_saved_name);
  }
  int default_choice = find_crt_preset_choice("Default");
  if (default_choice > 0 && load_crt_preset_choice(default_choice)) {
    return;
  }

  if (!settings_loaded) {
    disable_all_crt_effects();
    printf("boot: crt preset fallback=effects-off\n");
  } else {
    mark_crt_preset_modified();
    printf("boot: crt preset fallback=saved-settings\n");
  }
}


static void crt_save_dialog_popped(struct menu_item *old_root,
                                   struct menu_item *new_root) {
  (void)old_root;
  (void)new_root;
  s_crt_save_name = NULL;
  s_crt_pending_name[0] = '\0';
}

static void show_crt_save_dialog(void) {
  char name[MAX_MENU_STR] = "";
  struct menu_item *root = ui_push_menu(36, 8);
  struct menu_item *riga;
  root->on_popped_off = crt_save_dialog_popped;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "Save as preset");
  riga->disabled = 1;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "Folder: " CRT_PRESET_DIR);
  riga->disabled = 1;
  ui_menu_add_divider(root);
  if (s_crt_preset_applied_choice > CRT_PRESET_CURRENT_CHOICE &&
      s_crt_preset_applied_choice < s_crt_preset_item->num_choices) {
    snprintf(name, sizeof(name), "%s",
             s_crt_preset_item->choices[s_crt_preset_applied_choice]);
  }
  s_crt_save_name = ui_menu_add_text_field_limit(
      MENU_SHADER_SAVE_NAME, root, "Name", name, MAX_MENU_STR - 1);
  if (s_crt_save_name != NULL) {
    s_crt_save_name->textfield_gap = 3;
  }
  ui_menu_add_button(MENU_SHADER_SAVE_CONFIRM, root, "Save");
  ui_menu_add_button(MENU_SHADER_SAVE_CANCEL, root, "Cancel");
  ui_select_first_interactive_item();
}

static void show_crt_overwrite_dialog(const char *filename) {
  struct menu_item *root = ui_push_menu(36, 6);
  struct menu_item *riga;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                            "Overwrite existing preset?");
  riga->disabled = 1;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, filename);
  riga->disabled = 1;
  ui_menu_add_button(MENU_SHADER_OVERWRITE, root, "Overwrite");
  ui_menu_add_button(MENU_SHADER_SAVE_CANCEL, root, "Cancel");
  ui_set_cur_pos(3);
}

static void show_crt_unsaved_dialog(void) {
  struct menu_item *root = ui_push_menu(36, 6);
  struct menu_item *riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root,
                                              "Unsaved CRT changes");
  riga->disabled = 1;
  ui_menu_add_button(MENU_SHADER_UNSAVED_SAVE, root, "Save as preset...");
  ui_menu_add_button(MENU_SHADER_DISCARD, root, "Discard changes");
  ui_menu_add_button(MENU_SHADER_SAVE_CANCEL, root, "Cancel");
  ui_set_cur_pos(3);
}

static void crt_select_by_name(const char *name) {
  int choice = find_crt_preset_choice(name);
  if (choice <= CRT_PRESET_CURRENT_CHOICE) {
    ui_error("Invalid CRT preset");
    return;
  }
  reveal_crt_shader_preview();
  if (load_crt_preset_choice(choice)) {
    handle_shader_param_change();
  } else {
    s_crt_preset_item->value = s_crt_preset_applied_choice;
    ui_error("Invalid CRT preset");
  }
}

static void crt_save_preset(int overwrite) {
  char filename[MAX_MENU_STR + 8];
  char display[MAX_MENU_STR];
  char path[MAX_STR_VAL_LEN];
  char pending[MAX_MENU_STR];
  struct crt_preset_field fields[CRT_PRESET_FIELD_COUNT];
  int values[CRT_PRESET_FIELD_COUNT];
  struct stat info;
  size_t length;
  int result;
  int choice;

  if (s_crt_save_name == NULL) {
    return;
  }
  if (!crt_preset_filename(s_crt_save_name->str_value, filename,
                           sizeof(filename))) {
    ui_error("Invalid preset name. Use a filename without path separators "
             "or special characters.");
    return;
  }
  length = strlen(filename) - strlen(CRT_PRESET_EXTENSION);
  if (length == 0 || length >= sizeof(display)) {
    ui_error("Invalid preset name");
    return;
  }
  memcpy(display, filename, length);
  display[length] = '\0';
  if (find_crt_preset_choice(display) < 0 &&
      s_crt_preset_item->num_choices >= MAX_CHOICES) {
    ui_error("Preset list is full. Remove an unused preset file first.");
    return;
  }
  if (stat(CRT_PRESET_DIR, &info) != 0 && !crt_preset_folder()) {
    ui_error("Could not create preset folder " CRT_PRESET_DIR);
    return;
  }
  snprintf(path, sizeof(path), "%s/%s", CRT_PRESET_DIR, filename);
  for (size_t i = 0; i < CRT_PRESET_FIELD_COUNT; ++i) {
    struct menu_item *bound_item = *s_crt_preset_bindings[i].item;
    fields[i].key = s_crt_preset_bindings[i].key;
    if (bound_item == NULL ||
        !crt_preset_item_bounds(bound_item, &fields[i].min, &fields[i].max)) {
      ui_error("Invalid CRT parameter schema");
      return;
    }
    values[i] = bound_item->value;
  }
  result = crt_preset_save_file(path, overwrite, fields,
                                CRT_PRESET_FIELD_COUNT, values);
  if (result == 1) {
    show_crt_overwrite_dialog(filename);
    return;
  }
  if (result != 0) {
    printf("crt: preset NON salvato '%s'\n", path);
    ui_error("Could not save preset %s", path);
    return;
  }
  printf("crt: preset salvato '%s'\n", path);
  snprintf(pending, sizeof(pending), "%s", s_crt_pending_name);
  ui_pop_menu();
  populate_crt_preset_menu();
  update_crt_shader_availability();
  choice = find_crt_preset_choice(display);
  if (choice > CRT_PRESET_CURRENT_CHOICE) {
    s_crt_preset_item->value = choice;
    s_crt_preset_applied_choice = choice;
  }
  remember_crt_parameters();
  if (pending[0] != '\0') {
    crt_select_by_name(pending);
  } else {
    ui_info("Preset saved. Use Save settings to remember this selection "
            "at startup.");
  }
}






































































static void menu_value_changed(struct menu_item *item);









static void tasto_scanline(int passo) {
  char riga[24];
  int intensita;



  if (pi3_scanline_item != NULL) {
    int scelta = pi3_scanline_item->value + passo / 10;
    if (scelta < 0) {
      scelta = 0;
    } else if (scelta > 10) {
      scelta = 10;
    }
    pi3_scanline_item->value = scelta;
    menu_value_changed(pi3_scanline_item);
    if (scelta == 0) {
      overlay_avviso("SCANLINES OFF");
    } else {
      snprintf(riga, sizeof(riga), "SCANLINES %d%%", scelta * 10);
      overlay_avviso(riga);
    }
    return;
  }

  if (!allow_shader() || !crt_shader_display_mode_supported() ||
      s_shader_fermo_nel_lettore) {
    overlay_avviso("CRT SHADER NOT AVAILABLE");
    return;
  }
  if (!s_enable_shader_item->value || !s_scanlines_item->value) {
    if (passo < 0) {
      overlay_avviso("SCANLINES OFF");
      return;
    }
    if (!s_enable_shader_item->value) {
      s_enable_shader_item->value = 1;
      refresh_crt_shader_runtime();
      emux_set_int(Setting_VideoFilter, s_enable_shader_item->value ?
                   MENU_VIDEO_FILTER_CRT : MENU_VIDEO_FILTER_NONE);
      if (!s_enable_shader_item->value) {
        overlay_avviso("CRT SHADER NOT AVAILABLE");
        return;
      }
    }
    s_scanlines_item->value = 1;
  } else {
    intensita = 100 - s_scanline_gap_brightness_item->value;
    if (passo > 0) {
      intensita = (intensita / 10 + 1) * 10;
    } else {
      intensita = ((intensita + 9) / 10 - 1) * 10;
    }
    if (intensita < 0) {
      s_scanlines_item->value = 0;
      mark_crt_preset_modified();
      sanity_check_shader_params();
      handle_shader_param_change();
      overlay_avviso("SCANLINES OFF");
      return;
    }
    if (intensita > 100) {
      intensita = 100;
    }
    s_scanline_gap_brightness_item->value = 100 - intensita;
  }
  mark_crt_preset_modified();
  sanity_check_shader_params();
  handle_shader_param_change();
  snprintf(riga, sizeof(riga), "SCANLINES %d%%",
           100 - s_scanline_gap_brightness_item->value);
  overlay_avviso(riga);
}




#define MENU_NUOVO_FILE 25943
static char nuovo_file_nome[MAX_STR_VAL_LEN];
static char nuovo_file_percorso[MAX_STR_VAL_LEN + 64];

static void nuovo_file_scelto(struct menu_item *item) {
  int dove = item->value;
  int r;

  ui_pop_menu();
  if (dove == 0) {
    return;
  }
  ui_info("Attaching...");
  if (dove == 1) {
    r = emux_attach_tape_image(nuovo_file_percorso);
  } else {
    r = attacca_dal_menu(dove, 0, nuovo_file_nome, nuovo_file_percorso);
  }
  if (r < 0) {
    ui_pop_menu();
    ui_error(dove == 1 ? "Failed to attach tape image" : "Failed to attach disk image");
  } else {
    ui_pop_all_and_toggle();
  }
}


void menu_file_nuovo(int nastro, const char *nome, const char *percorso) {
  struct menu_item *root;
  struct menu_item *voce;
  char testo[MAX_MENU_STR];
  int unita;


  snprintf(nuovo_file_nome, sizeof(nuovo_file_nome), "%s", nome);
  snprintf(nuovo_file_percorso, sizeof(nuovo_file_percorso), "%s", percorso);
  printf("[MENU] nuovo %s: %s\n", nastro ? "nastro" : "dischetto", nuovo_file_percorso);
  ui_pop_menu();
  ui_pop_menu();
  root = ui_push_menu(22, nastro ? 5 : 8);
  if (root == NULL) {
    ui_info(nastro ? "Tape Created" : "Disk Created");
    return;
  }
  voce = ui_menu_add_button(MENU_ID_DO_NOTHING, root, nastro ? "Tape Created" : "Disk Created");
  if (voce != NULL) {
    voce->disabled = 1;
  }
  ui_menu_add_divider(root);
  for (unita = nastro ? 1 : 8; unita <= (nastro ? 1 : 11); unita++) {
    if (nastro) {
      snprintf(testo, sizeof(testo), "Attach");
    } else {
      snprintf(testo, sizeof(testo), "Attach to Drive %d", unita);
    }
    voce = ui_menu_add_button(MENU_NUOVO_FILE, root, testo);
    if (voce != NULL) {
      voce->value = unita;
      voce->on_value_changed = nuovo_file_scelto;
    }
  }
  ui_menu_add_divider(root);
  voce = ui_menu_add_button(MENU_NUOVO_FILE, root, "Not now");
  if (voce != NULL) {
    voce->value = 0;
    voce->on_value_changed = nuovo_file_scelto;
  }
  ui_select_first_interactive_item();
}



int menu_nome_nuovo(char *nome, const char *estensione) {
  const char *punto = strrchr(nome, '.');

  if (nome[0] == '\0' || (punto == nome && strcasecmp(punto, estensione) == 0)) {
    ui_error("Empty filename");
    return 0;
  }
  if (strlen(nome) > MAX_FN_NAME) {
    ui_error("Too long");
    return 0;
  }
  if (punto != NULL && strcasecmp(punto, estensione) == 0) {
    return 1;
  }
  if (test_disk_name(nome) || test_tape_name(nome)) {
    ui_error("Wrong extension");
    return 0;
  }
  if (strlen(nome) + strlen(estensione) > MAX_FN_NAME) {
    ui_error("Too long");
    return 0;
  }
  strcat(nome, estensione);
  return 1;
}

// Interpret what menu item changed and make the change to vice
static void menu_value_changed(struct menu_item *item);





#define MENU_C64U_REU_426 25888
#define MENU_C64U_REU_SIZE_426 25889
static struct menu_item *menu_trova_reu(void) {
  struct menu_item *r;
  if (menu_radice == NULL) {
    return NULL;
  }
  r = ui_find_item_by_id(menu_radice->first_child, MENU_REU);
  if (r == NULL && emux_c64u) {
    r = ui_find_item_by_id(menu_radice->first_child, MENU_C64U_REU_426);
  }
  return r;
}















static int forma_di_serie(double forma) {
  static const double serie[] = {4.0 / 3.0, 5.0 / 4.0, 16.0 / 9.0, 16.0 / 10.0};
  unsigned i;

  for (i = 0; i < sizeof(serie) / sizeof(serie[0]); i++) {
    double d = forma / serie[i] - 1.0;
    if (d < 0.01 && d > -0.01) {
      return 1;
    }
  }
  return 0;
}

static int aspetto_conto(int idx, int largo, int *hs_out, int *vs_out) {
  int layer = (idx == VDC_INDEX) ? FB_LAYER_VDC : FB_LAYER_VIC;
  int dpx, dpy, fbw, fbh, sw, sh, dw, dh;
  double schermo, voluto, hvoluto, vvoluto, pixel;
  int hs, vs;

  if (!h_stretch_item[idx] || !v_stretch_item[idx]) {
    return 0;
  }
  circle_get_fbl_dimensions(layer, &dpx, &dpy, &fbw, &fbh,
                            &sw, &sh, &dw, &dh);


























  schermo = (raspi_disp_w > 0 && raspi_disp_h > 0)
                ? (double)raspi_disp_w / (double)raspi_disp_h
                : ((dpx > 0 && dpy > 0) ? (double)dpx / (double)dpy
                                        : 4.0 / 3.0);









  pixel = 1.0;
  if (!forma_di_serie(schermo)) {
    double pannello = raspi_disp_fisico_milli > 0
                          ? (double)raspi_disp_fisico_milli / 1000.0
                          : 16.0 / 9.0;
    pixel = pannello / schermo;
    schermo = pannello;
  }
  voluto = largo ? (16.0 / 9.0) : (4.0 / 3.0);
  vvoluto = 1.0;
  hvoluto = voluto;
  if (voluto > schermo) {
    vvoluto = schermo / voluto;
    hvoluto = schermo;
  }



  if (pixel != 1.0) {
    hs = (int)(hvoluto / pixel * 1000.0 + 0.999);
  } else {
    hs = (int)(hvoluto * 1000.0 + 0.5);
  }
  vs = (int)(vvoluto * 1000.0 + 0.5);
  if (hs > h_stretch_item[idx]->max) hs = h_stretch_item[idx]->max;
  if (hs < h_stretch_item[idx]->min) hs = h_stretch_item[idx]->min;
  if (vs > v_stretch_item[idx]->max) vs = v_stretch_item[idx]->max;
  if (vs < v_stretch_item[idx]->min) vs = v_stretch_item[idx]->min;
  *hs_out = hs;
  *vs_out = vs;
  return 1;
}














static void traccia_geometria(int layer, const char *quando) {
  int idx = (layer == FB_LAYER_VDC) ? VDC_INDEX : VIC_INDEX;
  int dpx, dpy, fbw, fbh, sw, sh, dw, dh;
  char riga[160];

  circle_get_fbl_dimensions(layer, &dpx, &dpy, &fbw, &fbh,
                            &sw, &sh, &dw, &dh);
  snprintf(riga, sizeof(riga),
           "[GEO] %s strato=%d tela=%dx%d schermo=%dx%d"
           " hs=%d vs=%d rettangolo=%dx%d",
           quando, layer, fbw, fbh, dpx, dpy,
           h_stretch_item[idx] ? h_stretch_item[idx]->value : -1,
           v_stretch_item[idx] ? v_stretch_item[idx]->value : -1,
           dw, dh);
  emux_log_riga(riga);
}




static void metti_aspetto(int idx, int largo) {
  int layer = (idx == VDC_INDEX) ? FB_LAYER_VDC : FB_LAYER_VIC;
  int hs, vs;

  if (!aspetto_conto(idx, largo, &hs, &vs)) {
    return;
  }
  h_stretch_item[idx]->value = hs;
  v_stretch_item[idx]->value = vs;



  use_h_integer_stretch[idx] = 0;
  use_v_integer_stretch[idx] = 0;
  if (use_scaling_params_item[idx]) {
    use_scaling_params_item[idx]->value = 0;
  }
  ui_canvas_reveal_temp(layer);
  do_video_settings(layer);
  traccia_geometria(layer, largo ? "16:9" : "4:3");
}












static int aspetto_quale_schermo(int altro) {
  int qua;

  if (emux_machine_class != BMC64_MACHINE_CLASS_C128 ||
      h_stretch_item[VDC_INDEX] == NULL ||
      v_stretch_item[VDC_INDEX] == NULL) {
    return VIC_INDEX;
  }
  if (active_display_item != NULL &&
      active_display_item->value == MENU_ACTIVE_DISPLAY_DUE_HDMI) {
    qua = VIC_INDEX;
  } else {
    qua = menu_active_display_is_vdc() ? VDC_INDEX : VIC_INDEX;
  }
  if (altro) {
    qua = (qua == VIC_INDEX) ? VDC_INDEX : VIC_INDEX;
  }
  return qua;
}


















static void tasto_commuta_aspetto(int altro) {
  int hs43, vs43, hs169, vs169, ch, cv, largo, idx;








  if (is_composite()) {
    overlay_avviso("NOT ON COMPOSITE");
    if (ui_lettore_sid_a_schermo()) {
      ui_lettore_sid_avviso("NOT ON COMPOSITE");
    }
    return;
  }
  idx = aspetto_quale_schermo(altro);
  if (!aspetto_conto(idx, 0, &hs43, &vs43) ||
      !aspetto_conto(idx, 1, &hs169, &vs169)) {
    return;
  }
  ch = h_stretch_item[idx]->value;
  cv = v_stretch_item[idx]->value;
  largo = (abs(ch - hs169) + abs(cv - vs169)) <
          (abs(ch - hs43) + abs(cv - vs43));

  metti_aspetto(idx, !largo);



  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
    if (idx == VDC_INDEX) {
      overlay_avviso(largo ? "VDC 4:3" : "VDC 16:9");
    } else {
      overlay_avviso(largo ? "VIC-II 4:3" : "VIC-II 16:9");
    }
  } else {
    overlay_avviso(largo ? "ASPECT 4:3" : "ASPECT 16:9");
  }
}















static void tasto_colonne(void) {
  if (emux_machine_class != BMC64_MACHINE_CLASS_C128 ||
      c40_80_column_item == NULL) {
    overlay_avviso("C128 ONLY");
    return;
  }
  c40_80_column_item->value = c40_80_column_item->value ? 0 : 1;
  menu_value_changed(c40_80_column_item);
}




static void tasto_colonne_a(int valore) {
  if (emux_machine_class != BMC64_MACHINE_CLASS_C128 || c40_80_column_item == NULL) {
    return;
  }
  if (c40_80_column_item->value != valore) {
    c40_80_column_item->value = valore;
    menu_value_changed(c40_80_column_item);
  }



}










static void doppio_hdmi_riavvia(int salva) {



  int esito = cmdline_opzione("doppio_hdmi", "2");
  if (esito == 0 && salva) {
    active_display_item->value = MENU_ACTIVE_DISPLAY_DUE_HDMI;
    esito = save_settings();
  }
  if (esito != 0) {
    printf("[VID] due HDMI: la scheda non si scrive (%d)\n", esito);
    active_display_item->value = MENU_ACTIVE_DISPLAY_VICII;
    overlay_avviso("DUAL HDMI: CARD NOT WRITABLE");
    return;
  }
  printf("[VID] due HDMI: doppio_hdmi=2 in cmdline.txt, riavvio\n");
  riavvia();
}




static void doppio_hdmi_cmdline(int voglio) {
  if (doppio_in_cmdline < 0) {
    doppio_in_cmdline = circle_doppio_hdmi_all_avvio();
  }
  if (voglio == doppio_in_cmdline) {
    return;
  }
  if (cmdline_opzione("doppio_hdmi", voglio ? "2" : NULL) == 0) {
    doppio_in_cmdline = voglio;
  }
}












static void due_hdmi_nel_giro(void) {
  if (active_display_item == NULL || secondo_hdmi_item == NULL) {
    return;
  }
  active_display_item->choice_disabled[MENU_ACTIVE_DISPLAY_DUE_HDMI] =
      secondo_hdmi_item->value ? 0 : 1;
}

static void tasto_commuta_schermo(void) {
  if (active_display_item == NULL) {
    overlay_avviso("C128 ONLY");
    return;
  }






  if (active_display_item->value == MENU_ACTIVE_DISPLAY_DUE_HDMI &&
      circle_secondo_schermo_info(NULL, NULL, NULL) >= 0) {
    overlay_avviso("BOTH SCREENS ARE ON");
    return;
  }
  if (active_display_item->value == MENU_ACTIVE_DISPLAY_VDC) {
    active_display_item->value = MENU_ACTIVE_DISPLAY_VICII;
  } else {
    active_display_item->value = MENU_ACTIVE_DISPLAY_VDC;
  }
  menu_value_changed(active_display_item);
  overlay_avviso(active_display_item->value == MENU_ACTIVE_DISPLAY_VDC
                     ? "VDC 80 COLUMNS" : "VIC-II 40 COLUMNS");
}







static int volume_udibile = 100;






volatile unsigned menu_tasti_volume = 0;

static void menu_volume_ricorda(int v) {
  if (v > 0) {
    volume_udibile = v;
  }
}







#define VOL_TRACCIA(dove) do { } while (0)







static void tasto_muto(void) {
  static int muto = 0;
  char riga[24];

  if (volume_item == NULL) {
    return;
  }
  menu_tasti_volume++;
  if (volume_item->value > 0) {
    menu_volume_ricorda(volume_item->value);
    volume_item->value = 0;
    muto = 1;
  } else {
    volume_item->value = volume_udibile > 0 ? volume_udibile : 100;
    muto = 0;
  }
  menu_value_changed(volume_item);
  VOL_TRACCIA(muto ? "ALT+M muto" : "ALT+M riacceso");
  if (volume_item->value == 0) {
    overlay_avviso("MUTE");
  } else {
    snprintf(riga, sizeof(riga), "VOLUME %d%%", volume_item->value);
    overlay_avviso(riga);
  }
}



static void tasto_volume(int passo) {
  char riga[24];
  int v;

  if (volume_item == NULL) {
    return;
  }
  menu_tasti_volume++;
  v = volume_item->value + passo;
  if (v < volume_item->min) v = volume_item->min;
  if (v > volume_item->max) v = volume_item->max;








  if (v == volume_item->value) {
    if (v == 0) {
      overlay_avviso("MUTE");
    } else {
      snprintf(riga, sizeof(riga), "VOLUME %d%% MAX", v);
      overlay_avviso(riga);
    }
    return;
  }
  volume_item->value = v;
  menu_volume_ricorda(v);
  menu_value_changed(volume_item);
  VOL_TRACCIA("ALT+/-");
  snprintf(riga, sizeof(riga), "VOLUME %d%%", v);
  overlay_avviso(riga);
}


















static void tasto_reu_misura(void) {
  struct menu_item *item =
      ui_find_item_by_id(menu_radice->first_child, MENU_REU_SIZE);

  if (item == NULL && emux_c64u) {
    item = ui_find_item_by_id(menu_radice->first_child, MENU_C64U_REU_SIZE_426);
  }
  if (item == NULL) {
    overlay_avviso("NO REU ON THIS MACHINE");
    return;
  }
  if (item->disabled) {
    overlay_avviso("SET BY C64U FIRMWARE");
    return;
  }
  item->value = (item->value == 2) ? 7 : 2;
  if (item->on_value_changed) {
    item->on_value_changed(item);
  }
  overlay_avviso(item->value == 7 ? "REU 16 MB - RESET TO USE"
                                  : "REU 512 KB - RESET TO USE");
}







static void tasto_reu_monta(void) {
  if (menu_trova_reu() == NULL) {
    overlay_avviso("NO REU ON THIS MACHINE");
    return;
  }
  tasto_apre_i_file(DIR_REU, FILTER_REU, MENU_REU_ATTACH_IMAGE_FILE);
}






static void tasto_reu_smonta(void) {
  struct menu_item *voce;
  if (menu_trova_reu() == NULL) {
    overlay_avviso("NO REU ON THIS MACHINE");
    return;
  }
  voce = ui_find_item_by_id(menu_radice->first_child, MENU_REU_DETACH_IMAGE);
  if (voce == NULL || voce->disabled) {
    overlay_avviso("NO REU IMAGE");
    return;
  }
  if (emux_handle_menu_change(voce)) {
    overlay_avviso("REU IMAGE REMOVED");
  }
}










int menu_nastro_pronto(void) {
  int p = emux_mega65 ? -1 : emux_tape_presente();

  if (p > 0) {
    return 1;
  }
  overlay_avviso(p < 0 ? "NO TAPE ON THIS MACHINE" : "NO TAPE");
  return 0;
}

static void tasto_reu(void) {
  struct menu_item *item = menu_trova_reu();

  if (item == NULL) {
    overlay_avviso("NO REU ON THIS MACHINE");
    return;
  }
  if (item->disabled) {
    overlay_avviso("SET BY C64U FIRMWARE");
    return;
  }
  item->value = !item->value;




  if (item->on_value_changed) {
    item->on_value_changed(item);
  }
  overlay_avviso(item->value ? "REU ON" : "REU OFF");
}
























#define TASTI_RIGHE_MAX 25














#define TASTI_COLONNE_MAX 35












static const char *const tasti_disposizione[5] = {
    "Keys for: US keyboard", "Keys for: Italian keyboard",
    "Keys for: British keyboard", "Keys for: German keyboard",
    "Keys for: Spanish keyboard"};
static const char *const tasti_canc[5] = {
    "Del          tape counter to 000", "Canc         tape counter to 000",
    "Del          tape counter to 000", "Entf         tape counter to 000",
    "Supr         tape counter to 000"};
static const char *const tasti_barra[5] = {
    "Backslash    16:9 <-> 4:3", "< >          16:9 <-> 4:3",
    "Backslash    16:9 <-> 4:3", "< >          16:9 <-> 4:3",
    "< >          16:9 <-> 4:3"};
static const char *const tasti_barra_shift[5] = {
    "SHIFT Bksl   same, second screen", "SHIFT < >    same, second screen",
    "SHIFT Bksl   same, second screen", "SHIFT < >    same, second screen",
    "SHIFT < >    same, second screen"};




static const char *const tasti_barra_lettore[5] = {
    "\\      16:9 <-> 4:3", "\\ or < >  16:9 <-> 4:3",
    "\\      16:9 <-> 4:3", "< >    16:9 <-> 4:3",
    "\\ or < >  16:9 <-> 4:3"};
static const char *const tasti_stamp[5] = {
    "PrtScn       VIC-II <-> VDC", "Stamp        VIC-II <-> VDC",
    "PrtScn       VIC-II <-> VDC", "Druck        VIC-II <-> VDC",
    "Impr Pant    VIC-II <-> VDC"};
static const char *const tasti_stamp_shift[5] = {
    "SHIFT PrtScn 40/80 column key", "SHIFT Stamp  40/80 column key",
    "SHIFT PrtScn 40/80 column key", "SHIFT Druck  40/80 column key",
    "SHIFT Impr Pant 40/80 column key"};
static const char *const tasti_restore[5] = {
    "Without ALT, PrtScn is RESTORE.", "Without ALT, Stamp is RESTORE.",
    "Without ALT, PrtScn is RESTORE.", "Without ALT, Druck is RESTORE.",
    "Without ALT, Impr Pant is RESTORE."};




static const char *const tasti_spegni[2] = {
    "ALT+SHIFT+ESC twice: shut down", "Hold Power, or ALT+SHIFT+ESC x2"};




static int disposizione_della_pagina(void) {
  int d = ui_get_keyboard_layout();
  return (d >= 0 && d < 5) ? d : 0;
}








static int standard_c_e(void);

void menu_pagina_tasti_rapidi(void) {
  struct menu_item *pagina = ui_push_menu(-1, -1);
  const int d = disposizione_della_pagina();

  ui_menu_add_button(MENU_TEXT, pagina, tasti_disposizione[d]);
  ui_menu_add_button(MENU_TEXT, pagina, "Hold ALT and press:");
  ui_menu_add_button(MENU_TEXT, pagina, "");
  ui_menu_add_button(MENU_TEXT, pagina, "Arrows       tape PLAY STOP REW FF");
  ui_menu_add_button(MENU_TEXT, pagina, tasti_canc[d]);
  ui_menu_add_button(MENU_TEXT, pagina, "T  SHIFT T   tape attach / detach");
  ui_menu_add_button(MENU_TEXT, pagina, "8  SHIFT 8   drive 8 attach/detach");
  ui_menu_add_button(MENU_TEXT, pagina, "9  SHIFT 9   drive 9 attach/detach");
  ui_menu_add_button(MENU_TEXT, pagina, "C  SHIFT C   cartridge attach/det.");


  ui_menu_add_button(MENU_TEXT, pagina, "A  F         autostart, favourites");
  ui_menu_add_button(MENU_TEXT, pagina, "R  SHIFT R   hard / soft reset");


  ui_menu_add_button(MENU_TEXT, pagina, standard_c_e() ? "W  H         warp, 50/60 Hz mode"
                                                       : "W            warp mode on / off");
  ui_menu_add_button(MENU_TEXT, pagina, "O  SHIFT O   status bar / 2nd line");



  if (menu_trova_reu() != NULL) {
    ui_menu_add_button(MENU_TEXT, pagina, "E  SHIFT E   REU on/off, 512K/16M");
    ui_menu_add_button(MENU_TEXT, pagina, "0  SHIFT 0   REU image load/clear");
  }

  if (emux_machine_class == BMC64_MACHINE_CLASS_C64) {
    ui_menu_add_button(MENU_TEXT, pagina, "S  SHIFT S   SID player / stop");

    ui_menu_add_button(MENU_TEXT, pagina, ",  .  P      prev/next tune, pause");
  }
  if (emux_machine_class != BMC64_MACHINE_CLASS_VIC20) {
    ui_menu_add_button(MENU_TEXT, pagina, "J            swap joystick ports");
  }
  ui_menu_add_button(MENU_TEXT, pagina, "+  -  M      volume up, down, mute");
  ui_menu_add_button(MENU_TEXT, pagina, "SHIFT +  -   scanlines up, down");


  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
    if (!is_composite()) {
      ui_menu_add_button(MENU_TEXT, pagina, tasti_barra[d]);
      ui_menu_add_button(MENU_TEXT, pagina, tasti_barra_shift[d]);
    }
    ui_menu_add_button(MENU_TEXT, pagina, tasti_stamp[d]);
    ui_menu_add_button(MENU_TEXT, pagina, tasti_stamp_shift[d]);
  } else if (!is_composite()) {
    ui_menu_add_button(MENU_TEXT, pagina, tasti_barra[d]);
  }









  if (!(emux_machine_class == BMC64_MACHINE_CLASS_C128 &&
        menu_trova_reu() != NULL)) {
    ui_menu_add_button(MENU_TEXT, pagina, "");
  }
  ui_menu_add_button(MENU_TEXT, pagina, tasti_restore[d]);

  ui_menu_add_divider(pagina);
  ui_menu_add_button(MENU_TASTI_PAGINA_2, pagina, "NEXT PAGE >");
}



#define MENU_TASTI_PAGINA_3 25946
void menu_pagina_tasti_file(void);
void menu_pagina_tasti_file(void) {
  static const char *const cancella[5] = {
      "F8 or Del    delete", "F8 or Canc   delete", "F8 or Del    delete", "F8 or Entf   delete", "F8 or Supr   delete"};
  struct menu_item *pagina = ui_push_menu(-1, -1);

  ui_menu_add_button(MENU_TASTI_PAGINA_1, pagina, "< PREVIOUS PAGE");
  ui_menu_add_divider(pagina);
  ui_menu_add_button(MENU_TEXT, pagina, "In the lists of files:");
  ui_menu_add_button(MENU_TEXT, pagina, "");
  ui_menu_add_button(MENU_TEXT, pagina, "Letters      search by name");
  ui_menu_add_button(MENU_TEXT, pagina, "ENTER        choose the file");
  ui_menu_add_button(MENU_TEXT, pagina, "->  <-       open a folder, go back");
  ui_menu_add_button(MENU_TEXT, pagina, "");
  ui_menu_add_button(MENU_TEXT, pagina, "CTRL + C     copy");
  ui_menu_add_button(MENU_TEXT, pagina, "CTRL + X     cut");
  ui_menu_add_button(MENU_TEXT, pagina, "CTRL + V     paste in this folder");
  ui_menu_add_button(MENU_TEXT, pagina, "CTRL + SPACE mark / unmark the file");
  ui_menu_add_button(MENU_TEXT, pagina, "CTRL + A     mark all the files");
  ui_menu_add_button(MENU_TEXT, pagina, "CTRL + N     unmark all");
  ui_menu_add_button(MENU_TEXT, pagina, "F2           rename");
  ui_menu_add_button(MENU_TEXT, pagina, cancella[disposizione_della_pagina()]);
  ui_menu_add_button(MENU_TEXT, pagina, "F4           favourite or play list");
  ui_menu_add_button(MENU_TEXT, pagina, "File Manager: ENTER or F6 for all");
  ui_menu_add_button(MENU_TEXT, pagina, "On the C64 keyboard: C= for CTRL,");
  ui_menu_add_button(MENU_TEXT, pagina, "SHIFT + F1, F3, F7 for F2, F4, F8.");
  ui_menu_add_divider(pagina);
  ui_menu_add_button(MENU_TASTI_PAGINA_3, pagina, "NEXT PAGE >");
}




#define MENU_TASTI_LETTORE_FINE 26061

static struct menu_item *pagina_tasti_lettore(void) {
  static const char *const barra[5] = {
      "\\        16:9 <-> 4:3", "\\ or < > 16:9 <-> 4:3", "\\        16:9 <-> 4:3", "< >      16:9 <-> 4:3", "\\ or < > 16:9 <-> 4:3"};
  static const char *const lettore[] = {
      "<- ->    previous, next file",      "Z  X     previous, next tune",      ",  .     10 seconds back, forward",
      "Up Down  volume",                   "P  M     pause, mute",              "J  K     speed -10%, +10%",
      "B        reverb: OFF MIN MID MAX",  "R        a random file",            "S        the list of the files",
      "E",                                 "H        50 / 60 Hz",               "C        stereo / mono",
      "V  T  N  bars, time, title",        "I        names of the instruments", "1-9 0    SID 1 to 10 on / off",
      "L        1-9 0: on/off, side, voice", "CTRL C=  and a number: its side", "SHIFT    and a number: the voice",
      "F1-F10   side of SID 1 to 10: L C R", "\\", "Q"};
  static const char *const radio[] = {
      "<- ->    previous, next station",   "Up Down  volume",                   "P  M     pause, mute",
      "R        a random station",         "S  L     the list of the stations", "ALT + C  the city of the weather",
      "V  N     bars, title",              "\\",                              "",
      "With the MP3 stations:",            "1  2     left, right channel on/off", "",
      "With the SID stations:",            "1-9 0 - + voice 1 to 12 on / off",  "ALT+1-0  SID 1 to 10 on / off",
      "E        SID engine",               "B        reverb: OFF MIN MID MAX",  "T        time of the tune",
      "I        names of the instruments"};
  const int e_radio = radio_sid_attiva();
  const char *const *righe = e_radio ? radio : lettore;
  const int n = e_radio ? (int)(sizeof(radio) / sizeof(radio[0])) : (int)(sizeof(lettore) / sizeof(lettore[0]));
  struct menu_item *pagina = ui_push_menu(-1, -1);
  int i;

  if (pagina == NULL) {
    return NULL;
  }
  ui_menu_add_button(MENU_TEXT, pagina, e_radio ? "RADIO: ALL THE KEYS" : "SID PLAYER: ALL THE KEYS");
  ui_menu_add_divider(pagina);
  for (i = 0; i < n; i++) {
    const char *r = righe[i];

    if (r[0] == '\\') {
      if (is_composite()) {
        continue;
      }
      r = barra[disposizione_della_pagina()];
    } else if (!e_radio && strcmp(r, "E") == 0) {
      r = emux_c64u ? "E  F     SID engine, filter" : "E        SID engine";
    } else if (!e_radio && strcmp(r, "Q") == 0) {
      r = menu_lettore_sid_attivo() ? "Q  Q     stop, back to the list" : "Q  Q     stop and leave the player";
    }
    ui_menu_add_button(MENU_TEXT, pagina, r);
  }
  ui_menu_add_divider(pagina);
  ui_focus_item(ui_menu_add_button(MENU_TASTI_LETTORE_FINE, pagina, "A or ESC: back to the music"));
  return pagina;
}




void menu_pagina_tasti_rapidi_2(void) {
  struct menu_item *pagina = ui_push_menu(-1, -1);

  ui_menu_add_button(MENU_TASTI_PAGINA_1, pagina, "< PREVIOUS PAGE");
  ui_menu_add_divider(pagina);

  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {


    ui_menu_add_button(MENU_TEXT, pagina, "The C128 keys a C64 has not.");
    ui_menu_add_button(MENU_TEXT, pagina, "Hold ALT and press:");
    ui_menu_add_button(MENU_TEXT, pagina, "");
    ui_menu_add_button(MENU_TEXT, pagina, "F1  ESC          F5  HELP");
    ui_menu_add_button(MENU_TEXT, pagina, "F2  TAB          F6  LINE FEED");
    ui_menu_add_button(MENU_TEXT, pagina, "F3  ALT          F7  40/80 DISPLAY");
    ui_menu_add_button(MENU_TEXT, pagina, "F4  CAPS LOCK    F8  NO SCROLL");
    ui_menu_add_button(MENU_TEXT, pagina, "");
    ui_menu_add_button(MENU_TEXT, pagina, "They stay down while you hold the");
    ui_menu_add_button(MENU_TEXT, pagina, "function key.");





    ui_menu_add_button(MENU_TEXT, pagina, "The numeric keypad is the C128 one.");
    ui_menu_add_divider(pagina);
  }




  ui_menu_add_button(MENU_TEXT, pagina, "Drive model, hold ALT and press:");




  if (emux_machine_class != BMC64_MACHINE_CLASS_C64) {
    ui_menu_add_button(MENU_TEXT, pagina, "");
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU) {
    ui_menu_add_button(MENU_TEXT, pagina, "1 none    2 1541    3 1551");
    ui_menu_add_button(MENU_TEXT, pagina, "4 1581: pick a .D81 disk");
    ui_menu_add_button(MENU_TEXT, pagina, "");
    ui_menu_add_button(MENU_TEXT, pagina, "The disk picks the drive here: a");
    ui_menu_add_button(MENU_TEXT, pagina, ".D81 is always a 1581, a .D64 is");
    ui_menu_add_button(MENU_TEXT, pagina, "never one.");
    ui_menu_add_button(MENU_TEXT, pagina, "");
    ui_menu_add_button(MENU_TEXT, pagina, "Same 1-4 with SHIFT: drive 9.");
  } else if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
    ui_menu_add_button(MENU_TEXT, pagina, "1 none, with SHIFT: drive 9");
    ui_menu_add_button(MENU_TEXT, pagina, "");
    ui_menu_add_button(MENU_TEXT, pagina, "The drives of the PET are in:");
    ui_menu_add_button(MENU_TEXT, pagina, "Drives > Drive 8 > Change Model");
  } else if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4) {
    ui_menu_add_button(MENU_TEXT, pagina, "1 none    2 1541    3 1541-II");
    ui_menu_add_button(MENU_TEXT, pagina, "4 1551    5 1571    6 1581");
    ui_menu_add_button(MENU_TEXT, pagina, "7 real drive on the XUM1541");
    ui_menu_add_button(MENU_TEXT, pagina, "");
    ui_menu_add_button(MENU_TEXT, pagina, "Same 1-7 with SHIFT: drive 9.");
  } else {
    ui_menu_add_button(MENU_TEXT, pagina, "1 none    2 1541    3 1541-II");
    ui_menu_add_button(MENU_TEXT, pagina, "4 1570    5 1571    6 1581");
    ui_menu_add_button(MENU_TEXT, pagina, "7 real drive on the XUM1541");
    if (emux_machine_class != BMC64_MACHINE_CLASS_C64) {
      ui_menu_add_button(MENU_TEXT, pagina, "");
    }
    ui_menu_add_button(MENU_TEXT, pagina, "Same 1-7 with SHIFT: drive 9.");
  }





  if (emux_machine_class == BMC64_MACHINE_CLASS_C64) {
    ui_menu_add_divider(pagina);
    ui_menu_add_button(MENU_TEXT, pagina, "SID player, no ALT (A: this list)");

    ui_menu_add_button(MENU_TEXT, pagina, "1-9 0  SID 1 to 10 on/off");
    ui_menu_add_button(MENU_TEXT, pagina, "L      1-9 0: side, voice, on/off");
    ui_menu_add_button(MENU_TEXT, pagina, "CTRL C= + 1-9 0 side, SHIFT voice");



    ui_menu_add_button(MENU_TEXT, pagina, "V T N R I VU,time,info,random,names");




    ui_menu_add_button(MENU_TEXT, pagina, ", . P M  -10 s, +10 s, pause, mute");
    ui_menu_add_button(MENU_TEXT, pagina, "<- ->  file -/+   Z X  tune -/+");
    ui_menu_add_button(MENU_TEXT, pagina, "F1-F10 side of SID 1 to 10: L C R");


    ui_menu_add_button(MENU_TEXT, pagina, emux_c64u ? "E F H  SID engine, filter, 50/60 Hz" : "E  H   SID engine, 50/60 Hz");
    ui_menu_add_button(MENU_TEXT, pagina, "J K B  -10%, +10% speed, reverb");
    ui_menu_add_button(MENU_TEXT, pagina, "S C Q  list, stereo/mono, exit (QQ)");
    if (!is_composite()) {
      ui_menu_add_button(MENU_TEXT, pagina,
                         tasti_barra_lettore[disposizione_della_pagina()]);
    }

    ui_menu_add_button(MENU_TEXT, pagina, "Up Down, ALT + -  volume");


  }





  if (emux_machine_class != BMC64_MACHINE_CLASS_C64 || is_composite()) {
    ui_menu_add_divider(pagina);
  }



  ui_menu_add_button(MENU_TEXT, pagina,
                     tasti_spegni[circle_ha_il_tasto_power() ? 1 : 0]);
  ui_menu_add_button(MENU_TEXT, pagina, "ALT+ESC twice: reboot. ESC: cancel");
  ui_menu_add_button(MENU_TEXT, pagina, "Menu key and F-key hotkeys: Prefs.");
}














#define KEYMAP_EDITOR_REPORT_KEYS 6
static unsigned keymap_editor_capture_enabled;
static unsigned keymap_editor_capture_ready;
static unsigned keymap_editor_capture_wait_neutral;
static unsigned keymap_editor_capture_wait_release;
static long keymap_editor_capture_keycode;
static unsigned char keymap_editor_capture_modifiers;
static unsigned char keymap_editor_held_modifiers[MAX_USB_DEVICES];
static unsigned char keymap_editor_held_keys[MAX_USB_DEVICES]
                                            [KEYMAP_EDITOR_REPORT_KEYS];
static struct keymap_editor_model keymap_editor_model;
static struct menu_item *keymap_editor_target_items[KEYMAP_EDITOR_MAX_TARGETS];
static size_t keymap_editor_binding_cursor[KEYMAP_EDITOR_MAX_TARGETS];
static int keymap_editor_active;
static int keymap_editor_editable;
static int keymap_editor_waiting_target = -1;
static size_t keymap_editor_waiting_binding;
static int keymap_editor_waiting_add;
static int keymap_editor_pending_target = -1;
static size_t keymap_editor_pending_binding;
static int keymap_editor_pending_add;
static long keymap_editor_pending_keycode;
static int keymap_editor_pending_flags;
static int keymap_editor_return_add;




static int keymap_editor_contains(
    const unsigned char keys[KEYMAP_EDITOR_REPORT_KEYS], unsigned char usage) {
  int i;
  for (i = 0; i < KEYMAP_EDITOR_REPORT_KEYS; i++) {
    if (keys[i] == usage) {
      return 1;
    }
  }
  return 0;
}

static long keymap_editor_modifier_keycode(int bit) {
  static const long keycodes[8] = {
      KEYCODE_LeftControl, KEYCODE_LeftShift, KEYCODE_LeftAlt,
      KEYCODE_LeftSuper, KEYCODE_RightControl, KEYCODE_RightShift,
      KEYCODE_RightAlt, KEYCODE_RightSuper};
  return bit >= 0 && bit < 8 ? keycodes[bit] : KEYCODE_NONE;
}


static int keymap_editor_all_released(void) {
  int d, i;
  for (d = 0; d < MAX_USB_DEVICES; d++) {
    if (keymap_editor_held_modifiers[d] != 0) {
      return 0;
    }
    for (i = 0; i < KEYMAP_EDITOR_REPORT_KEYS; i++) {
      if (keymap_editor_held_keys[d][i] != 0) {
        return 0;
      }
    }
  }
  return 1;
}

int emu_wants_raw_keyboard(void) {
  return emu_is_ui_activated() &&
         (__atomic_load_n(&keymap_editor_capture_enabled,
                          __ATOMIC_ACQUIRE) != 0 ||
          __atomic_load_n(&keymap_editor_capture_wait_release,
                          __ATOMIC_ACQUIRE) != 0);
}


void emu_set_raw_keyboard(unsigned device, unsigned char modifiers,
                          const unsigned char raw_keys[6]) {
  unsigned char previous_keys[KEYMAP_EDITOR_REPORT_KEYS];
  unsigned char previous_modifiers;
  int i;
  int event_published = 0;
  int event_usage = 0;
  long event_keycode = KEYCODE_NONE;
  int event_pressed = 0;
  int capture_active = __atomic_load_n(&keymap_editor_capture_enabled,
                                       __ATOMIC_ACQUIRE) != 0;
  int capture_wait_neutral = __atomic_load_n(
      &keymap_editor_capture_wait_neutral, __ATOMIC_ACQUIRE) != 0;

  if (device >= MAX_USB_DEVICES || raw_keys == NULL) {
    return;
  }

  for (i = 0; i < KEYMAP_EDITOR_REPORT_KEYS; i++) {
    if (raw_keys[i] >= 1 && raw_keys[i] <= 3) {
      return;
    }
  }

  previous_modifiers = keymap_editor_held_modifiers[device];
  memcpy(previous_keys, keymap_editor_held_keys[device], sizeof previous_keys);



  for (i = 0; i < KEYMAP_EDITOR_REPORT_KEYS; i++) {
    unsigned char usage = raw_keys[i];
    if (usage != 0 && !keymap_editor_contains(previous_keys, usage)) {
      event_usage = usage;
      event_keycode = usage;
      event_pressed = 1;
      event_published = 1;
      break;
    }
  }
  if (!event_published) {
    for (i = 0; i < 8; i++) {
      unsigned char mask = (unsigned char)(1U << i);
      if ((modifiers & mask) != (previous_modifiers & mask)) {
        event_usage = 0xe0 + i;
        event_keycode = keymap_editor_modifier_keycode(i);
        event_pressed = (modifiers & mask) != 0;
        event_published = 1;
        break;
      }
    }
  }
  if (!event_published) {
    for (i = 0; i < KEYMAP_EDITOR_REPORT_KEYS; i++) {
      unsigned char usage = previous_keys[i];
      if (usage != 0 && !keymap_editor_contains(raw_keys, usage)) {
        event_usage = usage;
        event_keycode = usage;
        event_pressed = 0;
        event_published = 1;
        break;
      }
    }
  }

  keymap_editor_held_modifiers[device] = modifiers;
  memcpy(keymap_editor_held_keys[device], raw_keys, KEYMAP_EDITOR_REPORT_KEYS);

  if (capture_active && capture_wait_neutral && keymap_editor_all_released()) {
    __atomic_store_n(&keymap_editor_capture_wait_neutral, 0U, __ATOMIC_RELEASE);
  }

  if (event_published && capture_active && !capture_wait_neutral &&
      ((event_usage < 0xe0 && event_pressed) ||
       (event_usage >= 0xe0 && !event_pressed))) {
    __atomic_store_n(&keymap_editor_capture_keycode, event_keycode,
                     __ATOMIC_RELAXED);
    __atomic_store_n(&keymap_editor_capture_modifiers, modifiers,
                     __ATOMIC_RELAXED);
    __atomic_store_n(&keymap_editor_capture_wait_release,
                     keymap_editor_all_released() ? 0U : 1U,
                     __ATOMIC_RELEASE);
    __atomic_store_n(&keymap_editor_capture_ready, 1U, __ATOMIC_RELEASE);
    __atomic_store_n(&keymap_editor_capture_enabled, 0U, __ATOMIC_RELEASE);
    return;
  }


  if (!capture_active && keymap_editor_all_released()) {
    __atomic_store_n(&keymap_editor_capture_wait_release, 0U,
                     __ATOMIC_RELEASE);
  }
}

static void keymap_editor_logical_target_name(size_t target_index,
                                              char *buffer,
                                              size_t buffer_size) {
  const struct keymap_editor_target *target;
  char raw[64];
  const char *logical = NULL;
  if (target_index >= keymap_editor_model.target_count) {
    snprintf(buffer, buffer_size, "Unknown");
    return;
  }
  target = &keymap_editor_model.targets[target_index];
  if (!emux_keyboard_mapping_target_name(target->row, target->column,
                                         target->flags, raw, sizeof raw)) {
    snprintf(buffer, buffer_size, "Row %d, column %d",
             target->row, target->column);
    return;
  }
  if (strcmp(raw, "Shift+F1") == 0) logical = "F2";
  else if (strcmp(raw, "Shift+F3") == 0) logical = "F4";
  else if (strcmp(raw, "Shift+F5") == 0) logical = "F6";
  else if (strcmp(raw, "Shift+F7") == 0) logical = "F8";
  else if (strcmp(raw, "Shift+F9") == 0) logical = "F10";
  else if (strcmp(raw, "Shift+F11") == 0) logical = "F12";
  else if (strcmp(raw, "Shift+F13") == 0) logical = "F14";
  else if (strcmp(raw, "Shift+Cursor Right") == 0) logical = "Cursor Left";
  else if (strcmp(raw, "Shift+Cursor Down") == 0) logical = "Cursor Up";
  snprintf(buffer, buffer_size, "%s", logical != NULL ? logical : raw);
}

static void keymap_editor_refresh_target(size_t target_index) {
  const struct keymap_editor_binding *binding;
  struct menu_item *item;
  size_t binding_index;
  size_t count;
  char value[64];
  if (target_index >= keymap_editor_model.target_count) return;
  item = keymap_editor_target_items[target_index];
  if (item == NULL) return;
  count = keymap_editor_target_binding_count(&keymap_editor_model,
                                             target_index);
  if (count == 0) {
    keymap_editor_binding_cursor[target_index] = 0;
  } else if (keymap_editor_binding_cursor[target_index] >= count) {
    keymap_editor_binding_cursor[target_index] = count - 1;
  }
  binding_index = keymap_editor_binding_cursor[target_index];
  binding = keymap_editor_target_binding(&keymap_editor_model,
                                         target_index, binding_index);
  if (binding == NULL) {
    snprintf(value, sizeof value, "(unassigned)");
  } else {

    if (!keymap_editor_format_host_binding_for_layout(
            binding->keycode, binding->flags,
            ui_get_keyboard_layout() == MENU_TEXT_LAYOUT_DE,
            value, sizeof value)) {
      snprintf(value, sizeof value, "HID 0x%02lX", binding->keycode);
    }
    if (count > 1) {
      size_t used = strlen(value);
      snprintf(value + used, sizeof value - used, " [%u/%u]",
               (unsigned)(binding_index + 1), (unsigned)count);
    }
  }
  ui_menu_set_button_value_fitted(item, value, 1);
}

static int keymap_editor_usb_host_flags(long keycode,
                                        unsigned char modifiers) {
  int flags = 0;


  if (keycode != KEYCODE_LeftShift && keycode != KEYCODE_RightShift && keycode != KEYCODE_LeftControl && keycode != KEYCODE_RightControl &&
      keycode != KEYCODE_RightAlt && (modifiers & ((1U << 0) | (1U << 1) | (1U << 4) | (1U << 5) | (1U << 6)))) {
    return -1;
  }
  if (modifiers & ((1U << 2) | (1U << 3) | (1U << 7))) {
    return -1;
  }
  if (modifiers & ((1U << 1) | (1U << 5))) {
    flags |= KEYMAP_EDITOR_MAP_MOD_SHIFT;
  }
  if (modifiers & ((1U << 0) | (1U << 4))) {
    flags |= KEYMAP_EDITOR_MAP_MOD_CTRL;
  }
  if (modifiers & (1U << 6)) {
    flags |= KEYMAP_EDITOR_MAP_MOD_RIGHT_ALT;
  }
  if (keycode == KEYCODE_LeftShift || keycode == KEYCODE_RightShift) {
    flags &= ~KEYMAP_EDITOR_MAP_MOD_SHIFT;
  } else if (keycode == KEYCODE_LeftControl ||
             keycode == KEYCODE_RightControl) {
    flags &= ~KEYMAP_EDITOR_MAP_MOD_CTRL;
  } else if (keycode == KEYCODE_RightAlt) {
    flags &= ~KEYMAP_EDITOR_MAP_MOD_RIGHT_ALT;
  }
  return flags;
}

static void keymap_editor_capture_start(int target_index, int add,
                                        int wait_neutral) {
  size_t count;
  if (!keymap_editor_active || !keymap_editor_editable || target_index < 0 ||
      (size_t)target_index >= keymap_editor_model.target_count) return;
  count = keymap_editor_target_binding_count(
      &keymap_editor_model, (size_t)target_index);
  __atomic_store_n(&keymap_editor_capture_enabled, 0U, __ATOMIC_RELEASE);
  __atomic_store_n(&keymap_editor_capture_wait_release, 0U, __ATOMIC_RELEASE);
  memset(keymap_editor_held_modifiers, 0, sizeof keymap_editor_held_modifiers);
  memset(keymap_editor_held_keys, 0, sizeof keymap_editor_held_keys);
  __atomic_store_n(&keymap_editor_capture_ready, 0U, __ATOMIC_RELAXED);
  __atomic_store_n(&keymap_editor_capture_wait_neutral,
                   wait_neutral ? 1U : 0U, __ATOMIC_RELAXED);
  keymap_editor_waiting_target = target_index;
  keymap_editor_waiting_binding = keymap_editor_binding_cursor[target_index];
  keymap_editor_waiting_add = add || count == 0;
  /* Raw capture consumes the physical Shift release after Shift+Enter. */
  ui_keyboard_clear_shift();
  ui_menu_set_button_value_fitted(
      keymap_editor_target_items[target_index], "(waiting)", 1);
  __atomic_store_n(&keymap_editor_capture_enabled, 1U, __ATOMIC_RELEASE);
}

static void keymap_editor_apply_pending(void) {
  int conflict;
  int applied;
  int target = keymap_editor_pending_target;
  if (!keymap_editor_editable || target < 0 ||
      (size_t)target >= keymap_editor_model.target_count) return;
  conflict = keymap_editor_find_conflict(
      &keymap_editor_model, (size_t)target, keymap_editor_pending_keycode,
      keymap_editor_pending_flags);
  if (keymap_editor_pending_add) {
    applied = keymap_editor_add_binding(
        &keymap_editor_model, (size_t)target,
        keymap_editor_pending_keycode, keymap_editor_pending_flags);
  } else {
    applied = keymap_editor_replace_binding(
        &keymap_editor_model, (size_t)target,
        keymap_editor_pending_binding, keymap_editor_pending_keycode,
        keymap_editor_pending_flags);
  }
  if (applied) {
    size_t count = keymap_editor_target_binding_count(
        &keymap_editor_model, (size_t)target);
    if (keymap_editor_pending_add && count > 0) {
      keymap_editor_binding_cursor[target] = count - 1;
    }
    keymap_editor_refresh_target((size_t)target);
    if (conflict >= 0) keymap_editor_refresh_target((size_t)conflict);
  } else {
    keymap_editor_refresh_target((size_t)target);
    ui_error("Could not assign key");
  }
  keymap_editor_pending_target = -1;
  keymap_editor_pending_binding = 0;
  keymap_editor_pending_add = 0;
}

static void keymap_editor_refresh_capture(void) {
  int target;
  int flags;
  int conflict;
  long keycode;
  unsigned char modifiers;
  char current_target[64];
  char new_target[64];
  char message[256];

  if (!keymap_editor_active || !keymap_editor_editable ||
      !__atomic_exchange_n(&keymap_editor_capture_ready, 0U,
                           __ATOMIC_ACQ_REL)) return;
  target = keymap_editor_waiting_target;
  keymap_editor_waiting_target = -1;
  keycode = __atomic_load_n(&keymap_editor_capture_keycode, __ATOMIC_RELAXED);
  modifiers = __atomic_load_n(&keymap_editor_capture_modifiers,
                              __ATOMIC_RELAXED);
  if (target < 0 || (size_t)target >= keymap_editor_model.target_count) return;




  flags = keymap_editor_usb_host_flags(keycode, modifiers);
  if (flags < 0) {
    keymap_editor_refresh_target((size_t)target);
    ui_error_wrapped("Press one key at a time: combinations cannot be mapped. "
                     "Shift, Ctrl and Alt can be assigned as individual keys.");
    return;
  }
  conflict = keymap_editor_find_conflict(&keymap_editor_model,
                                         (size_t)target, keycode, flags);
  keymap_editor_pending_target = target;
  keymap_editor_pending_binding = keymap_editor_waiting_binding;
  keymap_editor_pending_add = keymap_editor_waiting_add;
  keymap_editor_pending_keycode = keycode;
  keymap_editor_pending_flags = flags;
  if (conflict >= 0) {
    keymap_editor_logical_target_name((size_t)conflict,
                                      current_target, sizeof current_target);
    keymap_editor_logical_target_name((size_t)target,
                                      new_target, sizeof new_target);
    snprintf(message, sizeof message,
             "This PC binding is assigned to %s. Move it to %s?",
             current_target, new_target);
    ui_confirm_wrapped_cancel_default(
        "Key already assigned", message, target,
        MENU_CONFIRM_KEYBOARD_EDITOR_CONFLICT);
    return;
  }
  keymap_editor_apply_pending();
}

static int keymap_editor_key_pressed(struct menu_item *root,
                                     struct menu_item *current, long key) {
  (void)root;
  if (!keymap_editor_active || !keymap_editor_editable || current == NULL ||
      current->id != MENU_KEYBOARD_EDITOR_TARGET) return 0;
  if (current->value < 0 ||
      (size_t)current->value >= keymap_editor_model.target_count) return 0;
  if (key == KEYCODE_Return) {
    keymap_editor_return_add = ui_keyboard_shift_active();
    return 0;
  }
  if (key != KEYCODE_Delete && key != KEYCODE_Backspace) return 0;
  if (ui_keyboard_shift_active()) {
    keymap_editor_clear(&keymap_editor_model, (size_t)current->value);
    keymap_editor_binding_cursor[current->value] = 0;
  } else {
    keymap_editor_remove_binding(
        &keymap_editor_model, (size_t)current->value,
        keymap_editor_binding_cursor[current->value]);
  }
  keymap_editor_refresh_target((size_t)current->value);
  return 1;
}

static int keymap_editor_left_right(struct menu_item *root,
                                    struct menu_item *current, int right) {
  size_t count;
  size_t target;
  (void)root;
  if (!keymap_editor_active || current == NULL ||
      current->id != MENU_KEYBOARD_EDITOR_TARGET) return 0;
  if (current->value < 0 ||
      (size_t)current->value >= keymap_editor_model.target_count) return 0;
  target = (size_t)current->value;
  count = keymap_editor_target_binding_count(&keymap_editor_model, target);
  if (count > 1) {
    if (right) {
      keymap_editor_binding_cursor[target] =
          (keymap_editor_binding_cursor[target] + 1) % count;
    } else if (keymap_editor_binding_cursor[target] == 0) {
      keymap_editor_binding_cursor[target] = count - 1;
    } else {
      --keymap_editor_binding_cursor[target];
    }
    keymap_editor_refresh_target(target);
  }
  return 1;
}

static void keymap_editor_popped(struct menu_item *old_root,
                                 struct menu_item *new_root) {
  (void)old_root;
  (void)new_root;
  __atomic_store_n(&keymap_editor_capture_enabled, 0U, __ATOMIC_RELEASE);
  __atomic_store_n(&keymap_editor_capture_ready, 0U, __ATOMIC_RELEASE);
  __atomic_store_n(&keymap_editor_capture_wait_neutral, 0U, __ATOMIC_RELEASE);
  __atomic_store_n(&keymap_editor_capture_wait_release, 0U, __ATOMIC_RELEASE);
  memset(keymap_editor_target_items, 0, sizeof keymap_editor_target_items);
  memset(keymap_editor_binding_cursor, 0, sizeof keymap_editor_binding_cursor);
  keymap_editor_waiting_target = -1;
  keymap_editor_waiting_binding = 0;
  keymap_editor_waiting_add = 0;
  keymap_editor_pending_target = -1;
  keymap_editor_pending_binding = 0;
  keymap_editor_pending_add = 0;
  keymap_editor_return_add = 0;
  keymap_editor_active = 0;
  keymap_editor_editable = 0;



}

static void show_keymap_editor(void) {
  struct menu_item *root;
  struct menu_item *item;
  char error[128];
  size_t i;

  if (!emux_keymap_editor_begin(&keymap_editor_model,
                                &keymap_editor_editable,
                                error, sizeof error)) {
    ui_error("%s", error);
    return;
  }
  root = ui_push_menu(-1, -1);
  if (root == NULL) {
    keymap_editor_editable = 0;
    return;
  }
  root->on_popped_off = keymap_editor_popped;
  root->key_listener_func = keymap_editor_key_pressed;
  root->left_right_listener_func = keymap_editor_left_right;



  keymap_editor_active = 1;
  keymap_editor_waiting_target = -1;
  keymap_editor_waiting_binding = 0;
  keymap_editor_waiting_add = 0;
  keymap_editor_pending_target = -1;
  keymap_editor_pending_binding = 0;
  keymap_editor_pending_add = 0;
  keymap_editor_return_add = 0;
  memset(keymap_editor_target_items, 0, sizeof keymap_editor_target_items);
  memset(keymap_editor_binding_cursor, 0, sizeof keymap_editor_binding_cursor);

  ui_menu_add_button(MENU_TEXT, root, "Mapping Editor");
  ui_menu_add_button_with_value(MENU_TEXT, root, "File", 0, "",
                                emux_keyboard_mapping_file());
  ui_menu_add_button_with_value(
      MENU_TEXT, root, "Mode", 0, "",
      keymap_editor_editable ? "Editable" : "Read only");
  ui_menu_add_button(MENU_TEXT, root, "Left/Right: select binding");
  if (keymap_editor_editable) {
    ui_menu_add_button(MENU_KEYBOARD_EDITOR_SAVE, root, "Save & Apply");
    ui_menu_add_button(MENU_KEYBOARD_EDITOR_RESTORE, root,
                       "Restore Defaults...");
    ui_menu_add_button(MENU_TEXT, root, "Enter: replace   Shift+Enter: add");
    ui_menu_add_button(MENU_TEXT, root, "Del: remove   Shift+Del: clear all");
  } else {
    ui_menu_add_button(MENU_TEXT, root, "Select Mapping: Custom to edit");
  }
  ui_menu_add_divider(root);

  for (i = 0; i < keymap_editor_model.target_count; ++i) {
    char name[MAX_MENU_STR];
    keymap_editor_logical_target_name(i, name, sizeof name);
    item = ui_menu_add_button_with_value(
        MENU_KEYBOARD_EDITOR_TARGET, root, name, (int)i, "", "");
    keymap_editor_target_items[i] = item;
    keymap_editor_refresh_target(i);
  }






}


void menu_before_render(void) {
  keymap_editor_refresh_capture();


  quick_access_refresh_slot_items();
}
















































































static int meteo_citta_cambiata;



#define MENU_PRINTER_ON 25947
#define MENU_PRINTER_MODEL 25948
#define MENU_PRINTER_FILE 25949
#define MENU_PRINTER_PAGE 25950
extern const char *emux_stampante_modello(int quale) __attribute__((weak));
extern int emux_stampante_quale(const char *drv) __attribute__((weak));
extern void emux_stampante_stato(int *accesa, int *modello, char *file, size_t quanto) __attribute__((weak));
extern int emux_stampante_imposta(int accesa, int modello, const char *file, char *manca, size_t quanto) __attribute__((weak));
extern int emux_stampante_foglio(char *file, size_t quanto) __attribute__((weak));
extern int emux_stampante_sulla_scheda(int subito) __attribute__((weak));
static struct menu_item *stampante_voce[3];

static void stampante_mostra(void) {
  int accesa, modello;
  if (stampante_voce[0] == NULL) {
    return;
  }
  emux_stampante_stato(&accesa, &modello, stampante_voce[2]->str_value, sizeof(stampante_voce[2]->str_value));
  stampante_voce[0]->value = accesa != 0;
  stampante_voce[1]->value = modello;
  stampante_voce[2]->str_value[stampante_voce[2]->max_length] = '\0';
  stampante_voce[2]->value = strlen(stampante_voce[2]->str_value);
}

static void stampante_voci(struct menu_item *root) {
  struct menu_item *f;
  int i;
  if (emux_stampante_modello == NULL || emux_stampante_modello(0) == NULL) {
    return;
  }
  f = ui_menu_add_folder(root, "Printer");
  stampante_voce[0] = ui_menu_add_toggle(MENU_PRINTER_ON, f, "Printer (device 4)", 0);
  stampante_voce[1] = ui_menu_add_multiple_choice(MENU_PRINTER_MODEL, f, "Model");
  for (i = 0; i < MAX_CHOICES && emux_stampante_modello(i) != NULL; i++) {
    snprintf(stampante_voce[1]->choices[i], sizeof(stampante_voce[1]->choices[i]), "%s", emux_stampante_modello(i));
  }
  stampante_voce[1]->num_choices = i;
  stampante_voce[2] = ui_menu_add_text_field_limit(MENU_PRINTER_FILE, f, "File name", "print", 60);
  stampante_voce[2]->textfield_right_aligned = 1;
  ui_menu_add_button(MENU_PRINTER_PAGE, f, "Finish the page");
  ui_menu_add_divider(f);
  ui_menu_add_button(MENU_TEXT, f, "The prints go to /prints");
  stampante_mostra();
}

static void stampante_cambiata(struct menu_item *item) {
  char manca[64], file[MAX_STR_VAL_LEN];
  int r;
  if (item->id == MENU_PRINTER_PAGE) {
    r = emux_stampante_foglio(file, sizeof(file));
    if (r == 0) {
      ui_info("The page is still blank.");
    } else if (r < 0) {
      ui_error("The page was not saved: is the card full?");
    } else {
      ui_info(r == 1 ? "Page saved: %s" : "The text is in %s", file);
    }
    return;
  }
  r = emux_stampante_imposta(stampante_voce[0]->value, stampante_voce[1]->value, stampante_voce[2]->str_value, manca, sizeof(manca));
  if (r == -2) {
    ui_error("This printer needs its characters: copy the PRINTER folder of VICE to the SD card. Missing: /PRINTER/%s", manca);
  } else if (r == -1) {
    ui_error("This file name cannot be used.");
  } else if (r < 0) {
    ui_error("The printer cannot be changed.");
  }
  stampante_mostra();
}



static void stampante_da_cfg(int accesa, int uscita) {
  static const char *const drv[] = {"raw", "ascii", "mps803", "mps803"};
  char manca[64];
  if (stampante_voce[0] == NULL || (accesa < 0 && uscita < 0)) {
    return;
  }
  stampante_mostra();
  if (uscita >= 0 && uscita < 4) {
    stampante_voce[1]->value = emux_stampante_quale(drv[uscita]);
  }
  if (accesa >= 0) {
    stampante_voce[0]->value = accesa != 0;
  }
  emux_stampante_imposta(stampante_voce[0]->value, stampante_voce[1]->value, stampante_voce[2]->str_value, manca, sizeof(manca));
  stampante_mostra();
}

static void stampante_per_cfg(int *accesa, int *uscita) {
  char file[MAX_STR_VAL_LEN];
  int modello;
  if (stampante_voce[0] == NULL) {
    return;
  }
  emux_stampante_stato(accesa, &modello, file, sizeof(file));
  *uscita = modello == emux_stampante_quale("raw") ? 0 : modello == emux_stampante_quale("ascii") ? 1 : 2;
}


extern void emux_colori_di_fabbrica(int display_num, int *brightness, int *contrast, int *gamma, int *tint, int *saturation) __attribute__((weak));
static void colori_di_fabbrica(int n) {
  if (&emux_colori_di_fabbrica != NULL) {
    emux_colori_di_fabbrica(n, &brightness_item[n]->value, &contrast_item[n]->value, &gamma_item[n]->value, &tint_item[n]->value, &saturation_item[n]->value);
  }
}

static void menu_value_changed(struct menu_item *item) {
  struct machine_entry* head;
  int status = 0;
  int p;


  const int sub_della_voce = item->sub_id;

  if (csdb_cerca_evento(item)) {
    return;
  }

  if (csdb_email_evento(item)) {
    return;
  }

  if (altra_cerca_evento(item)) {
    return;
  }
  if (fm_evento(item)) {
    return;
  }




  {
    int quick_slot = menu_quick_access_slot_from_menu_id(item->id);
    if (quick_slot >= 0) {
      if (item->sub_id == MENU_SUB_QUICK_ACCESS_ASSIGN) {
        struct menu_item *target = menu_quick_access_find(
            ui_menu_root(), quick_access_pending_target.id,
            quick_access_pending_target.sub_id, 0);
        if (target != NULL && !target->disabled) {
          menu_quick_access_set(&quick_access_state, quick_slot,
                                quick_access_pending_target.id,
                                quick_access_pending_target.sub_id);
          quick_access_refresh_slot_items();
        }
        quick_access_pending_target.id = MENU_ID_DO_NOTHING;
        quick_access_pending_target.sub_id = MENU_SUB_NONE;
        ui_pop_menu();
        return;
      }
      if (item == quick_access_slot_items[quick_slot]) {
        const struct menu_quick_access_slot *assignment =
            menu_quick_access_get(&quick_access_state, quick_slot);
        struct menu_item *target = assignment != NULL
            ? menu_quick_access_find(ui_menu_root(), assignment->id,
                                     assignment->sub_id, 1)
            : NULL;
        if (target != NULL && !target->disabled) {
          quick_access_folder_item->is_expanded = 0;
          ui_focus_item(target);
        }
        return;
      }
    }
  }

  switch (item->id) {
  case MENU_ATTACH_DISK_8:
  case MENU_IECDEVICE_8:
  case MENU_IECDIR_8:
  case MENU_DRIVE_CHANGE_MODEL_8:
  case MENU_PARALLEL_8:
  case MENU_CMDHD_MODE_8:
  case MENU_ATTACH_DISK_8_1:
    unit = 8;
    break;
  case MENU_ATTACH_DISK_9:
  case MENU_IECDEVICE_9:
  case MENU_IECDIR_9:
  case MENU_DRIVE_CHANGE_MODEL_9:
  case MENU_PARALLEL_9:
  case MENU_CMDHD_MODE_9:
  case MENU_ATTACH_DISK_9_1:
    unit = 9;
    break;
  case MENU_ATTACH_DISK_10:
  case MENU_IECDEVICE_10:
  case MENU_IECDIR_10:
  case MENU_DRIVE_CHANGE_MODEL_10:
  case MENU_PARALLEL_10:
  case MENU_CMDHD_MODE_10:
  case MENU_ATTACH_DISK_10_1:
    unit = 10;
    break;
  case MENU_ATTACH_DISK_11:
  case MENU_IECDEVICE_11:
  case MENU_IECDIR_11:
  case MENU_DRIVE_CHANGE_MODEL_11:
  case MENU_PARALLEL_11:
  case MENU_CMDHD_MODE_11:
  case MENU_ATTACH_DISK_11_1:
    unit = 11;
    break;
  }

  if (emux_handle_menu_change(item)) {
    return;
  }

  switch (item->id) {
  case MENU_SAVE_SETTINGS:
    menu_attesa_subito();
    if (save_settings()) {
      ui_error("Problem saving");
    } else if (wifi_password_scartata()) {
      ui_error("WiFi not saved: password 8-63");
    } else {
      ui_info("Settings saved");
    }
    return;
  case MENU_COLOR_PALETTE_0:
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    c64u_uci_tav_dimentica();
    c64u_vpl_applicata = 0;
    if (c64u_vpl_item != NULL && c64u_vpl_file[0] != '\0') {

      c64u_vpl_file[0] = '\0';
      c64u_vpl_item->value = 0;
      printf("[C64U] Palette Definition: Off (Color Palette cambiata)\n");
    }
    emux_change_palette(0, item->value);
    return;
  case MENU_COLOR_PALETTE_1:
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    emux_change_palette(1, item->value);
    return;
  case MENU_AUTOSTART_PRG_MODE:

    emux_set_int(Setting_AutostartPrgMode, item->choice_ints[item->value]);
    return;
  case MENU_AUTOSTART_WARP:
    emux_set_int(Setting_AutostartWarp, item->value);
    return;
  case MENU_MOUSE_SENSITIVITY:

    emux_set_int(Setting_MouseSensitivity, item->value);
    return;
  case MENU_MOUSE_TYPE:
    emux_set_int(Setting_MouseType, item->choice_ints[item->value]);
    return;
  case MENU_CAPS_LED:

    circle_caps_led_modo(item->value);
    return;
  case MENU_REALDRIVE_LOG:
    emux_set_real_drive_log(item->value);
    return;
  case MENU_REALDRIVE_RESPIRO:
    emux_set_real_drive_respiro(item->choice_ints[item->value]);
    return;
  case MENU_REALDRIVE_VELOCE:
    emux_set_real_drive_veloce(item->value);
    return;
  case MENU_REALDRIVE_COMMODORE:
    emux_set_real_drive_commodore(item->value);






    {
      static const char *cifra[3] = { "0", "1", "2" };
      int scelta = (item->value >= 0 && item->value <= 2) ? item->value : 0;

      if (cmdline_opzione("drive_commodore", cifra[scelta]) != 0) {
        ui_error("Cannot write the card");
        return;
      }
      drive_commodore_cmdline = scelta;
      printf("[XUM] Drive on XUM1541 in cmdline.txt: %s, per tutte le "
             "macchine\n", item->choices[scelta]);
    }
    return;
  case MENU_REALDRIVE_DIRECTORY:

    show_xum_directory();
    return;
  case MENU_REALDRIVE_RECOVER: {












    int v[12];
    int quanti = emux_real_drive_recover(prima_unita_vera(), v, 12);
    static const char *chi[6] = { "no answer", "1541", "1570", "1571",
                                  "1581", "other drive" };
    struct menu_item *pagina = ui_push_menu(-1, -1);
    char riga[48];
    int u, righe = 0, lunga = 0, uj_dopo_linea = 0, muti = 0, elenco = 0,
        fermi = 0;

    ui_menu_add_button(MENU_TEXT, pagina, "Reset drive on XUM1541");
    ui_menu_add_divider(pagina);

    if (quanti < 9 || !v[0]) {
      ui_menu_add_button(MENU_TEXT, pagina, "No adapter plugged in.");
      return;
    }

    snprintf(riga, 47, "Turbo session closed   %s", v[1] ? "yes" : "none");
    ui_menu_add_button(MENU_TEXT, pagina, riga);
    snprintf(riga, 47, "Flags cleared          %s", v[2] ? "yes" : "no");
    ui_menu_add_button(MENU_TEXT, pagina, riga);
    snprintf(riga, 47, "Adapter reopened       %s", v[3] ? "yes" : "NO");
    ui_menu_add_button(MENU_TEXT, pagina, riga);
    if (quanti >= 12 && v[11] == 0) {
      snprintf(riga, 47, "Bus reset              no (UJ)");
    } else if (quanti >= 12 && v[11] == 3) {


      snprintf(riga, 47, "Bus reset              taken, %d ms", v[9]);
    } else if (quanti >= 12 && v[11] == 4) {
      snprintf(riga, 47, "Bus reset              not taken, %d s",
               (v[9] + 500) / 1000);
    } else if (quanti >= 12 && v[11] == 5) {
      snprintf(riga, 47, "Bus reset              held %d ms", v[9]);
    } else if (quanti >= 12) {
      snprintf(riga, 47, "Bus reset              yes, %d ms", v[9]);
    } else {
      snprintf(riga, 47, "Bus reset              %s", v[4] ? "yes" : "NO");
    }
    ui_menu_add_button(MENU_TEXT, pagina, riga);
    if (quanti >= 12 && v[11] == 2) {

      ui_menu_add_button(MENU_TEXT, pagina, "Long bus reset         yes (0.5 s)");
    }
    snprintf(riga, 47, "Took                   %d ms", v[6]);
    ui_menu_add_button(MENU_TEXT, pagina, riga);
    ui_menu_add_divider(pagina);

    for (u = 8; u <= 11; u++) {
      int stato = 99, tipo = 0;
      int come = emux_real_drive_unit_result(u, &stato, &tipo);
      const char *come_testo;

      switch (come) {
      case 1:  come_testo = "restarted (bus reset)"; break;
      case 5:  come_testo = "restarted (long reset)"; lunga = 1; break;
      case 2:  come_testo = "restarted with UJ";
               if (quanti >= 12 && v[11] != 0) {
                 uj_dopo_linea = 1;
               }
               break;
      case 3:  come_testo = "answers, did not restart"; fermi = 1; break;
      case 4:  come_testo = "Pi1541, no image"; elenco = 1; break;
      case -1: come_testo = "does not answer"; muti = 1; break;
      case -2: come_testo = "not on the bus"; break;
      default: continue;
      }
      snprintf(riga, 47, "Drive %d  %s", u, come_testo);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
      if (come != -1 && come != -2) {
        snprintf(riga, 47, "         says %02d, a %s", stato,
                 chi[(tipo >= 0 && tipo <= 5) ? tipo : 5]);
        ui_menu_add_button(MENU_TEXT, pagina, riga);
      }
      righe++;
    }
    if (righe == 0) {
      snprintf(riga, 47, "Drive answers          %d", v[5]);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
    }

    ui_menu_add_divider(pagina);
    if (muti) {
      ui_menu_add_button(MENU_TEXT, pagina, "A drive that does not answer:");
      ui_menu_add_button(MENU_TEXT, pagina, "switch it off and on.");
    }
    if (uj_dopo_linea) {
      ui_menu_add_button(MENU_TEXT, pagina, "The bus reset did not reach it:");
      ui_menu_add_button(MENU_TEXT, pagina, "UJ restarted it, without the");
      ui_menu_add_button(MENU_TEXT, pagina, "LED, as on a real 1541.");
    }
    if (quanti >= 12 && v[11] == 4 && !uj_dopo_linea) {

      ui_menu_add_button(MENU_TEXT, pagina, "No drive took the bus reset");
      ui_menu_add_button(MENU_TEXT, pagina, "in 3 seconds: the RESET wire");
      ui_menu_add_button(MENU_TEXT, pagina, "does not reach it.");
    }
    if (lunga) {
      ui_menu_add_button(MENU_TEXT, pagina, "It needed the bus reset held");
      ui_menu_add_button(MENU_TEXT, pagina, "for half a second.");
    }
    if (fermi) {
      ui_menu_add_button(MENU_TEXT, pagina, "A drive did not restart:");
      ui_menu_add_button(MENU_TEXT, pagina, "switch it off and on.");
    }
    if (elenco) {
      ui_menu_add_button(MENU_TEXT, pagina, "The Pi1541 dropped its image");
      ui_menu_add_button(MENU_TEXT, pagina, "on the bus reset: mount it.");
    }
    if (!muti && !uj_dopo_linea && !lunga && !fermi && !elenco) {
      if (v[7]) {
        ui_menu_add_button(MENU_TEXT, pagina, "Back. 73 is what a drive says");
        ui_menu_add_button(MENU_TEXT, pagina, "after a reset.");
      } else {
        ui_menu_add_button(MENU_TEXT, pagina, "Still not answering. Check the");
        ui_menu_add_button(MENU_TEXT, pagina, "cable and that the drive is on.");
      }
    }
    return;
  }










  case MENU_REALDRIVE_TURBO: {











    char nome[24];
    char dove[40];



    int v[17] = {0};
    int quanti = emux_real_drive_turbo(prima_unita_vera(), nome,
                                       (int)sizeof(nome),
                                       dove, (int)sizeof(dove), v, 17);
    struct menu_item *pagina = ui_push_menu(-1, -1);
    char riga[48];

    ui_menu_add_button(MENU_TEXT, pagina, "Real drive - the fast loader");
    ui_menu_add_divider(pagina);

    if (quanti < 10) {
      ui_menu_add_button(MENU_TEXT, pagina, "No adapter answered.");
    } else if (v[0] == 9) {

      ui_menu_add_button(MENU_TEXT, pagina, "The drive is busy: a load or an");
      ui_menu_add_button(MENU_TEXT, pagina, "open file. Try again later.");
    } else if (v[0] == 5) {
      ui_menu_add_button(MENU_TEXT, pagina, "No adapter plugged in, or the");
      ui_menu_add_button(MENU_TEXT, pagina, "unit is not set to Real drive.");
    } else if (v[0] == 6) {



      ui_menu_add_button(MENU_TEXT, pagina, "The fast loader is only for a");
      ui_menu_add_button(MENU_TEXT, pagina, "1541. This drive is:");
      snprintf(riga, 47, "%s", dove);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
    } else if (v[0] == 7) {



      ui_menu_add_button(MENU_TEXT, pagina, "Another drive is on the bus:");
      snprintf(riga, 47, "%s.", dove);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
      ui_menu_add_button(MENU_TEXT, pagina, "The fast loader needs one drive");
      ui_menu_add_button(MENU_TEXT, pagina, "alone on the bus.");
    } else if (v[0] == 8) {



      snprintf(riga, 47, "%s", dove);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
      ui_menu_add_button(MENU_TEXT, pagina, "Try Reset Drive on XUM1541, or");
      ui_menu_add_button(MENU_TEXT, pagina, "switch the drive off and on.");
    } else if (v[0] == 1) {
      ui_menu_add_button(MENU_TEXT, pagina, "No directory - is there a");
      ui_menu_add_button(MENU_TEXT, pagina, "disk in the drive?");
      snprintf(riga, 47, "Stopped at: %s", dove);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
    } else {
      snprintf(riga, 47, "First file: %s", nome);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
      ui_menu_add_divider(pagina);

      snprintf(riga, 47, "Fast   %6d B  %5d ms  %5d B/s", v[1], v[2], v[3]);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
      snprintf(riga, 47, "Usual  %6d B  %5d ms  %5d B/s", v[4], v[5], v[6]);
      ui_menu_add_button(MENU_TEXT, pagina, riga);

      if (v[3] > 0 && v[6] > 0) {
        snprintf(riga, 47, "That is %d times faster", v[3] / v[6]);
        ui_menu_add_button(MENU_TEXT, pagina, riga);
      }
      snprintf(riga, 47, "Blocks read       %6d", v[8]);
      ui_menu_add_button(MENU_TEXT, pagina, riga);






      snprintf(riga, 47, "ms per block      %6d  (95 = at the", v[7]);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
      ui_menu_add_button(MENU_TEXT, pagina, "                          ceiling)");
      snprintf(riga, 47, "Pause used        %6d us", v[10]);
      ui_menu_add_button(MENU_TEXT, pagina, riga);





      if (quanti >= 17) {
        snprintf(riga, 47, "  waiting drive   %6d ms", v[13]);
        ui_menu_add_button(MENU_TEXT, pagina, riga);
        snprintf(riga, 47, "  count byte      %6d ms", v[14]);
        ui_menu_add_button(MENU_TEXT, pagina, riga);
        snprintf(riga, 47, "  the 254 bytes   %6d ms", v[15]);
        ui_menu_add_button(MENU_TEXT, pagina, riga);



        snprintf(riga, 47, "  our own turn    %6d ms", v[16]);
        ui_menu_add_button(MENU_TEXT, pagina, riga);
      }

      ui_menu_add_divider(pagina);
      if (v[0] == 0) {
        ui_menu_add_button(MENU_TEXT, pagina,
                           v[9] ? "Same bytes (first 4K checked)"
                                : "Same bytes both ways");
      } else if (v[0] == 2) {
        ui_menu_add_button(MENU_TEXT, pagina, "The fast loader did not run.");
        ui_menu_add_button(MENU_TEXT, pagina, "Nothing is left in the drive.");
      } else if (v[0] == 3) {
        ui_menu_add_button(MENU_TEXT, pagina, "The usual way failed instead.");
      } else {
        ui_menu_add_button(MENU_TEXT, pagina, "*** THE BYTES DIFFER ***");
      }



      snprintf(riga, 47, "Got as far as: %d", v[11]);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
      snprintf(riga, 47, "%s", dove);
      ui_menu_add_button(MENU_TEXT, pagina, riga);
    }

    return;
  }
  case MENU_DEFAULT_DISK_IMAGE:

    show_files(DIR_DISKS, FILTER_DISK, MENU_DEFAULT_DISK_FILE, 0);
    return;
  case MENU_DEFAULT_DISK_DRIVE:
    default_disk_set_drive(item->choice_ints[item->value]);
    return;
  case MENU_KEEP_DISK_8:
  case MENU_KEEP_DISK_9:
  case MENU_KEEP_DISK_10:
  case MENU_KEEP_DISK_11:

    disco_tenuto_si[item->id - MENU_KEEP_DISK_8] = item->value ? 1 : 0;
    return;
  case MENU_FAVOURITES:
    mostra_preferiti();
    return;
  case MENU_FAVOURITE_PICK:
    preferito_avvia(item->value);
    return;

  case MENU_FAVM_APRI:
    favm_mostra();
    return;
  case MENU_FAVM_ADESSO:
    favm_aggiungi_adesso();
    return;
  case MENU_FAVM_LISTA:
    favm_mostra_switch();
    return;
  case MENU_FAVM_DALLA_LISTA:
    favm_aggiungi_id(item->value);
    return;
  case MENU_FAVM_VOCE:
    favm_mostra_azioni(item->value);
    return;
  case MENU_FAVM_CAMBIA:
    favm_cambia();
    return;
  case MENU_FAVM_RINOMINA:
    favm_mostra_rinomina();
    return;
  case MENU_FAVM_SU:
    favm_su();
    return;
  case MENU_FAVM_TOGLI:
    favm_togli();
    return;
  case MENU_FAVM_NOME:

    if (ui_value_changed_by_return()) {
      favm_rinomina_applica();
      return;
    }
    break;
  case MENU_FAVM_NOME_OK:
    favm_rinomina_applica();
    return;
  case MENU_FAVM_NOME_ANNULLA:
    ui_pop_menu();
    return;
  case MENU_SID_PLAYLIST:
    mostra_lista();
    return;
  case MENU_SID_PLAYLIST_PICK:
    lista_dal_menu(item->value);
    return;
  case MENU_SID_TUNE_LENGTH:
    return;
  case MENU_PRINTER_ON:
  case MENU_PRINTER_MODEL:
  case MENU_PRINTER_FILE:
  case MENU_PRINTER_PAGE:
    stampante_cambiata(item);
    return;
  case MENU_SID_PRELOAD:
    sid_precarica_vicini();
    return;
  case MENU_SID_PRELOAD_TUTTA:
    sid_precarica_vicini();
    return;
  case MENU_AUTOSTART:



    show_files(DIR_PRGS, filtro_autostart(), MENU_AUTOSTART_FILE, 0);
    return;
  case MENU_LOADPRG:
    show_files(DIR_PRGS, FILTER_PRGS, MENU_LOADPRG_FILE, 0);
    return;
  case MENU_SAVE_SNAP:
    show_files(DIR_SNAPS, FILTER_SNAP, MENU_SAVE_SNAP_FILE, 0);
    return;
  case MENU_LOAD_SNAP:
    show_files(DIR_SNAPS, FILTER_SNAP, MENU_LOAD_SNAP_FILE, 0);
    return;
  case MENU_CREATE_D64:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D64_FILE, 0);
    return;
  case MENU_CREATE_D67:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D67_FILE, 0);
    return;
  case MENU_CREATE_D71:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D71_FILE, 0);
    return;
  case MENU_CREATE_D80:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D80_FILE, 0);
    return;
  case MENU_CREATE_D81:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D81_FILE, 0);
    return;
  case MENU_CREATE_D82:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D82_FILE, 0);
    return;
  case MENU_CREATE_D1M:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D1M_FILE, 0);
    return;
  case MENU_CREATE_D2M:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D2M_FILE, 0);
    return;
  case MENU_CREATE_D4M:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_D4M_FILE, 0);
    return;
  case MENU_CREATE_G64:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_G64_FILE, 0);
    return;
  case MENU_CREATE_G71:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_G71_FILE, 0);
    return;
  case MENU_CREATE_P64:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_P64_FILE, 0);
    return;
  case MENU_CREATE_X64:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_X64_FILE, 0);
    return;
  case MENU_CREATE_DHD:
    show_files(DIR_DISKS, FILTER_NONE, MENU_CREATE_DHD_FILE, 0);
    return;
  case MENU_CREATE_TAP:
    show_files(DIR_TAPES, FILTER_NONE, MENU_CREATE_TAP_FILE, 0);
    return;

  case MENU_IECDEVICE_8:
  case MENU_IECDEVICE_9:
  case MENU_IECDEVICE_10:
  case MENU_IECDEVICE_11:
    if (item->value) {
      emux_leave_real_drive(unit);
    }
    emux_set_int_1(Setting_IECDeviceN, item->value, unit);


    emux_refresh_drive_items(unit);
    return;
  case MENU_PARALLEL_8:
  case MENU_PARALLEL_9:
  case MENU_PARALLEL_10:
  case MENU_PARALLEL_11:
    emux_set_int_1(Setting_DriveNParallelCable,
       item->choice_ints[item->value], unit);
    return;
  case MENU_CMDHD_MODE_8:
  case MENU_CMDHD_MODE_9:
  case MENU_CMDHD_MODE_10:
  case MENU_CMDHD_MODE_11:
    emux_set_int_1(Setting_DriveNCMDHDMode,
       item->choice_ints[item->value], unit);
    return;
  case MENU_IECDIR_8:
  case MENU_IECDIR_9:
  case MENU_IECDIR_10:
  case MENU_IECDIR_11:
    show_files(DIR_IEC, FILTER_DIRS, MENU_IEC_DIR, 0);
    return;
  case MENU_ATTACH_DISK_8:
  case MENU_ATTACH_DISK_9:
  case MENU_ATTACH_DISK_10:
  case MENU_ATTACH_DISK_11:
    show_files(DIR_DISKS, FILTER_DISK, MENU_DISK_FILE, 0);
    return;
  case MENU_ATTACH_DISK_8_1:
  case MENU_ATTACH_DISK_9_1:
  case MENU_ATTACH_DISK_10_1:
  case MENU_ATTACH_DISK_11_1:
    if (emux_unit_is_dual == NULL || !emux_unit_is_dual(unit)) {
      ui_error("Not a dual drive");
      return;
    }
    show_files(DIR_DISKS, FILTER_DISK, MENU_DISK_FILE_1, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_1541:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_1541, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_1541II:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_1541II, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_1551:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_1551, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_1571:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_1571, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_1581:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_1581, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_CMDHD:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_CMDHD, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_2031:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_2031, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_2040:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_2040, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_3040:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_3040, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_4040:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_4040, 0);
    return;
  case MENU_DRIVE_CHANGE_ROM_1001:
    rom_dir_dei_drive();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DRIVE_ROM_FILE_1001, 0);
    return;
  case MENU_SID_PLAYER:
    show_files(DIR_SIDS, FILTER_SID, MENU_SID_FILE, 0);
    return;
  case MENU_SID_NEXT:
  case MENU_SID_PREV:
    if (emux_sid_quanti_brani() <= 0) {
      overlay_avviso("NO SID LOADED");
      return;
    }
    menu_attesa_brano(item->id == MENU_SID_NEXT ? 1 : -1);
    {
      char avviso[MAX_MENU_STR];


      snprintf(avviso, sizeof(avviso), "TUNE %d/%d: WAIT UP TO 15S",
               emux_sid_quale_brano(), emux_sid_quanti_brani());
      (void) avviso;
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_SID_STOP:
    sid_lista_ferma();
    emux_sid_ferma();
    sid_aggiorna_righe();
    overlay_avviso("SID PLAYER OFF");
    ui_pop_all_and_toggle();
    return;
  case MENU_ATTACH_TAPE:
    show_files(DIR_TAPES, FILTER_TAPE, MENU_TAPE_FILE, 0);
    return;
  case MENU_C64_ATTACH_CART:
    show_files(DIR_CARTS, FILTER_CART, MENU_C64_CART_FILE, 0);
    return;
  case MENU_C64_ATTACH_CART_8K:
    show_files(DIR_CARTS, FILTER_NONE, MENU_C64_CART_8K_FILE, 0);
    return;
  case MENU_C64_ATTACH_CART_16K:
    show_files(DIR_CARTS, FILTER_NONE, MENU_C64_CART_16K_FILE, 0);
    return;
  case MENU_C64_ATTACH_CART_ULTIMAX:
    show_files(DIR_CARTS, FILTER_NONE, MENU_C64_CART_ULTIMAX_FILE, 0);
    return;
  case MENU_REU_ATTACH_IMAGE:
    show_files(DIR_REU, FILTER_REU, MENU_REU_ATTACH_IMAGE_FILE, 0);
    return;
  case MENU_REU_SAVE_IMAGE_AS:
    show_files(DIR_REU, FILTER_NONE, MENU_REU_SAVE_IMAGE_AS_FILE, 0);
    return;
  case MENU_IDE64_IMAGE_1:
    show_files(DIR_DISKS, FILTER_IDE64, MENU_IDE64_IMAGE_1_FILE, 0);
    return;
  case MENU_IDE64_IMAGE_2:
    show_files(DIR_DISKS, FILTER_IDE64, MENU_IDE64_IMAGE_2_FILE, 0);
    return;
  case MENU_IDE64_IMAGE_3:
    show_files(DIR_DISKS, FILTER_IDE64, MENU_IDE64_IMAGE_3_FILE, 0);
    return;
  case MENU_IDE64_IMAGE_4:
    show_files(DIR_DISKS, FILTER_IDE64, MENU_IDE64_IMAGE_4_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_DETECT:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_DETECT_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_GENERIC:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_GENERIC_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_16K_2000:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_16K_2000_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_16K_4000:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_16K_4000_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_16K_6000:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_16K_6000_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_8K_A000:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_8K_A000_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_4K_B000:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_4K_B000_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_BEHRBONZ:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_BEHRBONZ_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_UM:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_UM_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_FP:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_FP_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_MEGACART:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_MEGACART_FILE, 0);
    return;
  case MENU_VIC20_ATTACH_CART_FINAL_EXPANSION:
    show_files(DIR_CARTS, FILTER_NONE, MENU_VIC20_CART_FINAL_EXPANSION_FILE, 0);
    return;
  case MENU_PLUS4_ATTACH_CART:
    show_files(DIR_CARTS, FILTER_CART, MENU_PLUS4_CART_FILE, 0);
    return;
  case MENU_PLUS4_ATTACH_CART_C0_LO:
    show_files(DIR_CARTS, FILTER_NONE, MENU_PLUS4_CART_C0_LO_FILE, 0);
    return;
  case MENU_PLUS4_ATTACH_CART_C0_HI:
    show_files(DIR_CARTS, FILTER_NONE, MENU_PLUS4_CART_C0_HI_FILE, 0);
    return;
  case MENU_PLUS4_ATTACH_CART_C1_LO:
    show_files(DIR_CARTS, FILTER_NONE, MENU_PLUS4_CART_C1_LO_FILE, 0);
    return;
  case MENU_PLUS4_ATTACH_CART_C1_HI:
    show_files(DIR_CARTS, FILTER_NONE, MENU_PLUS4_CART_C1_HI_FILE, 0);
    return;
  case MENU_PLUS4_ATTACH_CART_C2_LO:
    show_files(DIR_CARTS, FILTER_NONE, MENU_PLUS4_CART_C2_LO_FILE, 0);
    return;
  case MENU_PLUS4_ATTACH_CART_C2_HI:
    show_files(DIR_CARTS, FILTER_NONE, MENU_PLUS4_CART_C2_HI_FILE, 0);
    return;
  case MENU_LOAD_SCPU_ROM:

    strcpy(current_dir_names[DIR_ROMS], "/SCPU64");
    show_files(DIR_ROMS, FILTER_NONE, MENU_SCPU_ROM_FILE, 0);
    return;
  case MENU_LOAD_KERNAL:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_KERNAL_FILE, 0);
    return;
  case MENU_LOAD_BASIC:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_BASIC_FILE, 0);
    return;
  case MENU_LOAD_CHARGEN:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_CHARGEN_FILE, 0);
    return;
  case MENU_C128_LOAD_KERNAL:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_C128_LOAD_KERNAL_FILE, 0);
    return;
  case MENU_C128_LOAD_BASIC_HI:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_C128_LOAD_BASIC_HI_FILE, 0);
    return;
  case MENU_C128_LOAD_BASIC_LO:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_C128_LOAD_BASIC_LO_FILE, 0);
    return;
  case MENU_C128_LOAD_CHARGEN:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_C128_LOAD_CHARGEN_FILE, 0);
    return;
  case MENU_C128_LOAD_64_KERNAL:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_C128_LOAD_64_KERNAL_FILE, 0);
    return;
  case MENU_C128_LOAD_64_BASIC:
    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_C128_LOAD_64_BASIC_FILE, 0);
    return;
  case MENU_C128_LOAD_INTFUNC:

    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_C128_INTFUNC_FILE, 0);
    return;
  case MENU_DTV_LOAD_FLASH:


    rom_dir_della_macchina();
    show_files(DIR_ROMS, FILTER_NONE, MENU_DTV_FLASH_FILE, 0);
    return;
  case MENU_C128_ATTACH_CART_FROM:

    show_files(DIR_CARTS, FILTER_NONE, MENU_C128_CART_FROM_FILE, 0);
    return;
  case MENU_MAKE_CART_DEFAULT:


    emux_set_cart_default();
    if (save_settings()) {
      ui_error("Problem saving");
    }
    return;
  case MENU_DETACH_DISK_8:
    ui_info("Detaching...");
    emux_detach_disk(8);
    attached_disk_name[0][0] = '\0';
    ui_pop_all_and_toggle();
    return;
  case MENU_DETACH_DISK_9:
    ui_info("Detaching...");
    emux_detach_disk(9);
    attached_disk_name[1][0] = '\0';
    ui_pop_all_and_toggle();
    return;
  case MENU_DETACH_DISK_10:
    ui_info("Detaching...");
    emux_detach_disk(10);
    attached_disk_name[2][0] = '\0';
    ui_pop_all_and_toggle();
    return;
  case MENU_DETACH_DISK_11:
    ui_info("Detaching...");
    emux_detach_disk(11);
    attached_disk_name[3][0] = '\0';
    ui_pop_all_and_toggle();
    return;
  case MENU_DETACH_DISK_8_1:
  case MENU_DETACH_DISK_9_1:
  case MENU_DETACH_DISK_10_1:
  case MENU_DETACH_DISK_11_1:
    ui_info("Detaching...");
    if (emux_detach_disk_drive != NULL) {
      emux_detach_disk_drive(8 + (item->id - MENU_DETACH_DISK_8_1), 1);
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_DETACH_TAPE:
    ui_info("Detaching...");
    emux_detach_tape();
    ui_pop_all_and_toggle();
    return;
  case MENU_DETACH_CART:
    ui_info("Detaching...");
    automatici_finiti(1, "cartuccia staccata");
    emux_sid_lascia_la_porta();
    emux_detach_cart(0);
    ui_pop_all_and_toggle();
    return;
  case MENU_PLUS4_DETACH_CART_C0_LO:
    ui_info("Detaching...");
    emux_detach_cart(MENU_PLUS4_DETACH_CART_C0_LO);
    ui_pop_all_and_toggle();
    return;
  case MENU_PLUS4_DETACH_CART_C0_HI:
    ui_info("Detaching...");
    emux_detach_cart(MENU_PLUS4_DETACH_CART_C0_HI);
    ui_pop_all_and_toggle();
    return;
  case MENU_PLUS4_DETACH_CART_C1_LO:
    ui_info("Detaching...");
    emux_detach_cart(MENU_PLUS4_DETACH_CART_C1_LO);
    ui_pop_all_and_toggle();
    return;
  case MENU_PLUS4_DETACH_CART_C1_HI:
    ui_info("Detaching...");
    emux_detach_cart(MENU_PLUS4_DETACH_CART_C1_HI);
    ui_pop_all_and_toggle();
    return;
  case MENU_PLUS4_DETACH_CART_C2_LO:
    ui_info("Detaching...");
    emux_detach_cart(MENU_PLUS4_DETACH_CART_C2_LO);
    ui_pop_all_and_toggle();
    return;
  case MENU_PLUS4_DETACH_CART_C2_HI:
    ui_info("Detaching...");
    emux_detach_cart(MENU_PLUS4_DETACH_CART_C2_HI);
    ui_pop_all_and_toggle();
    return;
  case MENU_SOFT_RESET:
    menu_machine_reset(1 /* soft */, 1 /* pop */);
    return;
  case MENU_HARD_RESET:
    menu_machine_reset(0 /* hard */, 1 /* pop */);
    return;
  case MENU_SHORTCUTS: {
    menu_pagina_tasti_rapidi();
    return;
  }
  case MENU_TASTI_PAGINA_2:
    menu_pagina_tasti_file();
    return;
  case MENU_TASTI_PAGINA_3:
    menu_pagina_tasti_rapidi_2();
    return;
  case MENU_TASTI_LETTORE_FINE:
    ui_pop_all_and_toggle();
    return;
  case MENU_TASTI_PAGINA_1:


    ui_pop_menu();
    return;
  case MENU_ABOUT:
    show_about();
    return;
  case MENU_LICENSE:
    show_license();
    return;
  case MENU_FONT_TEST:
    show_font_test();
    return;
  case MENU_USB_0_CONFIGURE:
  case MENU_USB_1_CONFIGURE:
  case MENU_USB_2_CONFIGURE:
  case MENU_USB_3_CONFIGURE:
    configure_usb(item->id - MENU_USB_0_CONFIGURE);
    return;
  case MENU_CONFIGURE_KEYSET1:
    configure_keyset(0);
    return;
  case MENU_CONFIGURE_KEYSET2:
    configure_keyset(1);
    return;
  case MENU_CONFIGURE_GPIO:
    configure_gpio();
    return;
  case MENU_GPIO_CONFIG:
    // Ensure GPIO pins are correct for new mode.
    circle_reset_gpio(emu_get_gpio_config());
    return;
  case MENU_NETWORKING:
    menu_update_network_status();
    return;
  case MENU_RADIO_STAZIONI:
    radio_finestra_stazioni();
    return;
  case MENU_RADIO_CITTA_LISTA:
    radio_finestra_citta();
    return;
  case MENU_RADIO_STAZIONE_SCELTA:

    radio_sid_scegli(item->value);
    ui_pop_all_and_toggle();
    return;
  case MENU_RADIO_CITTA_SCELTA:


    snprintf(radio_citta, sizeof(radio_citta), "%s", radio_sid_capitale(item->value));
    if (radio_citta_item != NULL) {
      ntp_copia_testo(radio_citta_item, radio_citta);
    }
    if (meteo_citta_item != NULL) {
      ntp_copia_testo(meteo_citta_item, radio_citta);
    }
    radio_sid_metti_citta(radio_citta);
    if (save_settings()) {
      ui_error("Problem saving");
      return;
    }
    if (!radio_sid_attiva()) {

      ui_pop_menu();
      ui_info("Weather city saved");
      return;
    }
    ui_pop_all_and_toggle();
    ui_lettore_sid_avviso("WEATHER CITY SAVED");
    return;
  case MENU_RADIO_CITTA:



    meteo_citta_cambiata = strcmp(radio_citta, item->str_value) != 0;
    snprintf(radio_citta, sizeof(radio_citta), "%s", item->str_value);

    if (item != radio_citta_item && radio_citta_item != NULL) {
      ntp_copia_testo(radio_citta_item, radio_citta);
    }
    if (item != meteo_citta_item && meteo_citta_item != NULL) {
      ntp_copia_testo(meteo_citta_item, radio_citta);
    }
    if (ui_value_changed_by_return() || meteo_citta_cambiata) {
      radio_sid_metti_citta(radio_citta);
      if (save_settings()) {
        ui_error("Problem saving");
      } else {
        ui_info(radio_citta[0] != '\0' ? "Weather city saved" : "Weather off");
      }
    }
    return;
  case MENU_NTP_ENABLED:
  case MENU_NTP_APPLY:


    if (ntp_enabled_item->value && ntp_server_item->str_value[0] == '\0' &&
        ntp_fallback_item->str_value[0] == '\0') {
      ui_error("Server 1 is empty");
      return;
    }
    circle_ntp_imposta(ntp_enabled_item->value, ntp_server_item->str_value,
                       ntp_fallback_item->str_value,
                       ntp_interval_item->choice_ints[ntp_interval_item->value]);
    if (save_settings()) {
      ui_error("Problem saving");
    } else if (item->id == MENU_NTP_APPLY) {
      ui_info("NTP settings saved");
    }
    aggiorna_ntp();
    return;
  case MENU_WIC64_APPLY:

    apply_wic64_config(1);
    return;
  case MENU_WIC64_APPLY_RUNTIME:
    apply_wic64_config(0);
    return;
  case MENU_WIC64_ENABLE:
  case MENU_WIC64_SERVER:
  case MENU_WIC64_TIMEZONE:
  case MENU_WIC64_TIMEOUT:
  case MENU_WIC64_LOG:
  case MENU_WIC64_REPORTING:
  case MENU_WIC64_SSID:
  case MENU_WIC64_RSSI:
    return;
  case MENU_NTP_SYNC_NOW:
    if (!ntp_enabled_item->value) {
      ui_error("NTP is off");
      return;
    }
    circle_ntp_adesso();
    aggiorna_ntp();
    return;
  case MENU_NTP_STATUS: {
    char dettaglio[96];
    int stato = circle_ntp_stato(dettaglio, sizeof(dettaglio), NULL);
    if (dettaglio[0] != '\0') {
      ui_info("%s: %s", ntp_nome_stato(stato), dettaglio);
    } else {
      ui_info("%s", ntp_nome_stato(stato));
    }
    return;
  }
  case MENU_NETWORK_ENABLED:
    update_wifi_menu_enabled();
    network_reboot_prompted = 0;
    return;
  case MENU_NETWORK_MODEM_ADDRESS:
    if (!circle_set_acia_network_address(
            acia_network_addresses[item->value])) {
      item->value = acia_network_address_index(
          circle_get_acia_network_address());
      ui_error("Cannot set modem address");
    }
    return;
  case MENU_WIFI_SSID:
    if (!circle_has_onboard_wifi()) {
      ui_error("This Raspberry Pi has no WiFi");
      return;
    }
    ui_info("Scanning WiFi networks...");
    show_wifi_access_points(wifi_ssid_item, wifi_security_item);
    return;
  case MENU_WIFI_CONNECT:
    show_wifi_connect_dialog();
    return;
  case MENU_WIFI_COUNTRY:
    wifi_paese_cambiato();
    return;
  case MENU_WIFI_PSK:
    strncpy(wifi_psk, item->str_value, sizeof(wifi_psk) - 1);
    wifi_psk[sizeof(wifi_psk) - 1] = '\0';
    snprintf(wifi_psk_rete, sizeof(wifi_psk_rete), "%s", wifi_ssid_item->str_value);
    return;
  case MENU_WIFI_CONNECT_NOW:
    strncpy(wifi_psk, wifi_psk_item->str_value, sizeof(wifi_psk) - 1);
    wifi_psk[sizeof(wifi_psk) - 1] = '\0';
    snprintf(wifi_psk_rete, sizeof(wifi_psk_rete), "%s", wifi_ssid_item->str_value);
    if (wifi_security_item->value == 0 && !wifi_psk_valida(wifi_psk)) {
      ui_error("WiFi password: 8-63 characters");
      return;
    }
    if (save_wifi_settings() != 0) {
      ui_error("Cannot save WiFi settings");
    } else {
      if (network_device_item != NULL) {
        network_device_item->value = 2;
      }
      if (save_settings() != 0) {
        ui_error("Cannot save settings");
        return;
      }
      riavvia();
    }
    return;
  case MENU_NETWORK_ADDRESS_MODE:
    update_network_address_items();
    return;
  case MENU_SD_SHARING:
    condividi_scheda();
    return;
  case MENU_NAS_IP:
  case MENU_NAS_USER:
  case MENU_NAS_PASSWORD:
  case MENU_NAS_PROTOCOL:
    nas_applica();
    return;
  case MENU_NAS_PATH:


    nas_applica();
    if (strcmp(current_volume_name, "NAS:") == 0) {
      for (int t = 0; t < NUM_DIR_TYPES; t++) {
        strcpy(current_dir_names[t], nas_cartella_macchina());
      }
    }
    return;
  case MENU_NAS_TEST:
    nas_prova();
    return;
  case MENU_CSDB_EMAIL:
    csdb_email_dal_campo(item);
    return;
  case MENU_SD_SHARING_STOP:


    if (ui_esc_chiude_tutto) {
      ui_pop_all_and_toggle();
    } else {
      ui_pop_menu();
    }
    return;
  case MENU_NETWORK_MODEM:
    if (!circle_set_acia_network_enabled(item->value)) {
      item->value = circle_get_acia_network_enabled() ? 1 : 0;
      ui_error("Cannot switch the modem");
    }
    return;
  case MENU_NETWORK_MODEM_BAUD:
    if (!circle_set_network_modem_baud(network_modem_bauds[item->value])) {
      item->value = network_modem_baud_index(circle_get_network_modem_baud());
      ui_error("Cannot set modem baud rate");
    }
    return;
  case MENU_WARP_MODE:
    toggle_warp(item->value);
    return;
  case MENU_DEMO_MODE:
    raspi_demo_mode = item->value;
    demo_reset();
    return;
  case MENU_DRIVE_SOUND_EMULATION:
    emux_set_int(Setting_DriveSoundEmulation, item->value);
    return;
  case MENU_DRIVE_SOUND_EMULATION_VOLUME:
    emux_set_int(Setting_DriveSoundEmulationVolume, item->value);
    return;
  case MENU_TAPE_SOUND_EMULATION:
    emux_set_int(Setting_TapeSoundEmulation, item->value);
    return;
  case MENU_TAPE_SOUND_EMULATION_VOLUME:
    emux_set_int(Setting_TapeSoundEmulationVolume, item->value);
    return;
  case MENU_COLOR_BRIGHTNESS_0:
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    emux_set_color_brightness(0, item->value);
    emux_video_color_setting_changed(0);
    return;
  case MENU_COLOR_CONTRAST_0:
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    emux_set_color_contrast(0, item->value);
    emux_video_color_setting_changed(0);
    return;
  case MENU_COLOR_GAMMA_0:
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    emux_set_color_gamma(0, item->value);
    emux_video_color_setting_changed(0);
    return;
  case MENU_COLOR_TINT_0:
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    emux_set_color_tint(0, item->value);
    emux_video_color_setting_changed(0);
    return;
  case MENU_COLOR_SATURATION_0:
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    emux_set_color_saturation(0, item->value);
    emux_video_color_setting_changed(0);
    return;
  case MENU_COLOR_RESET_0:
    emux_get_default_color_setting(
      &brightness_item[0]->value,
      &contrast_item[0]->value,
      &gamma_item[0]->value,
      &tint_item[0]->value,
      &saturation_item[0]->value
    );
    colori_di_fabbrica(0);
    emux_set_color_brightness(0, brightness_item[0]->value);
    emux_set_color_contrast(0, contrast_item[0]->value);
    emux_set_color_gamma(0, gamma_item[0]->value);
    emux_set_color_tint(0, tint_item[0]->value);
    emux_set_color_saturation(0, saturation_item[0]->value);
    emux_video_color_setting_changed(0);
    return;
  case MENU_COLOR_BRIGHTNESS_1:
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    emux_set_color_brightness(1, item->value);
    emux_video_color_setting_changed(1);
    return;
  case MENU_COLOR_CONTRAST_1:
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    emux_set_color_contrast(1, item->value);
    emux_video_color_setting_changed(1);
    return;
  case MENU_COLOR_GAMMA_1:
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    emux_set_color_gamma(1, item->value);
    emux_video_color_setting_changed(1);
    return;
  case MENU_COLOR_TINT_1:
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    emux_set_color_tint(1, item->value);
    emux_video_color_setting_changed(1);
    return;
  case MENU_COLOR_SATURATION_1:
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    emux_set_color_saturation(1, item->value);
    emux_video_color_setting_changed(1);
    return;
  case MENU_COLOR_RESET_1:
    emux_get_default_color_setting(
      &brightness_item[1]->value,
      &contrast_item[1]->value,
      &gamma_item[1]->value,
      &tint_item[1]->value,
      &saturation_item[1]->value
    );
    colori_di_fabbrica(1);
    emux_set_color_brightness(1, brightness_item[1]->value);
    emux_set_color_contrast(1, contrast_item[1]->value);
    emux_set_color_gamma(1, gamma_item[1]->value);
    emux_set_color_tint(1, tint_item[1]->value);
    emux_set_color_saturation(1, saturation_item[1]->value);
    emux_video_color_setting_changed(1);
    return;
  case MENU_SWAP_JOYSTICKS:
    menu_swap_joysticks();
    return;
  case MENU_JOYSTICK_PORT_1:
  case MENU_JOYSTICK_PORT_2:
  case MENU_JOYSTICK_PORT_3:
  case MENU_JOYSTICK_PORT_4:
    p = item->id - MENU_JOYSTICK_PORT_1 + 1;
    if (p <= 2) {
      joyport_da_parte[p - 1] = -1;
      if (joyport_da_parte[2 - p] >= 0 && is_vice_mouse_type(joyport_da_parte[2 - p]) && is_vice_mouse_type(item->choice_ints[item->value])) {
        joyport_da_parte[2 - p] = -1;
      }
    }
    set_joy_item_to_value(p, item->choice_ints[item->value]);
    set_need_mouse();
    return;
  case MENU_JOYSTICK_PORT_5:
  case MENU_JOYSTICK_PORT_6:
  case MENU_JOYSTICK_PORT_7:
  case MENU_JOYSTICK_PORT_8:
  case MENU_JOYSTICK_PORT_9:
  case MENU_JOYSTICK_PORT_10:
    p = item->id - MENU_JOYSTICK_PORT_5 + 5;
    set_joy_item_to_value(p, item->choice_ints[item->value]);
    set_need_mouse();
    return;
  case MENU_SPINNER_SENSITIVITY:
    emu_spinner_set_sensitivity(item->choice_ints[item->value]);
    return;
  case MENU_AUTOFIRE_1:
  case MENU_AUTOFIRE_2:

    emux_set_autofire(item->id == MENU_AUTOFIRE_1 ? 1 : 2, item->value);
    return;
  case MENU_TAPE_START:
    if (menu_nastro_pronto()) {
      emux_tape_control(EMUX_TAPE_PLAY);
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_TAPE_STOP:
    if (menu_nastro_pronto()) {
      emux_tape_control(EMUX_TAPE_STOP);
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_TAPE_REWIND:
    if (menu_nastro_pronto()) {
      emux_tape_control(EMUX_TAPE_REWIND);
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_TAPE_FASTFWD:
    if (menu_nastro_pronto()) {
      emux_tape_control(EMUX_TAPE_FASTFORWARD);
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_TAPE_RECORD:
    if (menu_nastro_pronto()) {
      emux_tape_control(EMUX_TAPE_RECORD);
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_TAPE_RESET:
    if (menu_nastro_pronto()) {
      emux_tape_control(EMUX_TAPE_RESET);
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_TAPE_RESET_COUNTER:
    if (menu_nastro_pronto()) {
      emux_tape_control(EMUX_TAPE_ZERO);
    }
    ui_pop_all_and_toggle();
    return;
  case MENU_TAPE_RESET_WITH_MACHINE:
    emux_set_int(Setting_DatasetteResetWithCPU,
                      tape_reset_with_machine_item->value);
    return;
  case MENU_DRIVE_CHANGE_MODEL_8:
  case MENU_DRIVE_CHANGE_MODEL_9:
  case MENU_DRIVE_CHANGE_MODEL_10:
  case MENU_DRIVE_CHANGE_MODEL_11:
    emux_drive_change_model(unit);
    return;
  case MENU_DRIVE_CHANGE_ROM:
    drive_change_rom();
    return;
  case MENU_DRIVE_MODEL_SELECT:



    emux_leave_real_drive(unit);



    emux_use_emulated_drive(unit);
    if (emux_tde_scelta != NULL) {
      emux_tde_scelta(unit);
    }
    emux_set_int_1(Setting_DriveNType, item->value, unit);
    emux_refresh_drive_items(unit);
    ui_pop_all_and_toggle();
    return;
  case MENU_DRIVE_MODEL_REAL:


    if (!emux_real_drive_available()) {
      overlay_avviso("NO XUM FOUND");
      ui_pop_all_and_toggle();
      return;
    }
    emux_want_real_drive(unit);
    emux_refresh_drive_items(unit);
    ui_pop_all_and_toggle();
    return;
  case MENU_CALC_TIMING:
    configure_timing();
    return;

  case MENU_HOTKEY_CF1:
  case MENU_HOTKEY_CF2:
  case MENU_HOTKEY_CF3:
  case MENU_HOTKEY_CF4:
  case MENU_HOTKEY_CF5:
  case MENU_HOTKEY_CF6:
  case MENU_HOTKEY_CF7:
  case MENU_HOTKEY_CF8:
  case MENU_HOTKEY_CF9:
  case MENU_HOTKEY_CF10:
  case MENU_HOTKEY_CF11:
  case MENU_HOTKEY_CF12:
  case MENU_HOTKEY_TF1:
  case MENU_HOTKEY_TF2:
  case MENU_HOTKEY_TF3:
  case MENU_HOTKEY_TF4:
  case MENU_HOTKEY_TF5:
  case MENU_HOTKEY_TF6:
  case MENU_HOTKEY_TF7:
  case MENU_HOTKEY_TF8:
  case MENU_HOTKEY_TF9:
  case MENU_HOTKEY_TF10:
  case MENU_HOTKEY_TF11:
  case MENU_HOTKEY_TF12:
    if (tasto_rapido_indice(item->id) >= 0) {
      tasto_rapido_applica(tasto_rapido_indice(item->id));
    }
    return;
  case MENU_VIC20_MEMORY_3K:
    memoria_automatica = 0;
    emux_set_int(Setting_RAMBlock0, item->value);
    return;
  case MENU_VIC20_MEMORY_8K_2000:
    memoria_automatica = 0;
    emux_set_int(Setting_RAMBlock1, item->value);
    return;
  case MENU_VIC20_MEMORY_8K_4000:
    memoria_automatica = 0;
    emux_set_int(Setting_RAMBlock2, item->value);
    return;
  case MENU_VIC20_MEMORY_8K_6000:
    memoria_automatica = 0;
    emux_set_int(Setting_RAMBlock3, item->value);
    return;
  case MENU_VIC20_MEMORY_FROM_NAME:

    return;
  case MENU_VIC20_MEMORY_8K_A000:
    memoria_automatica = 0;
    emux_set_int(Setting_RAMBlock5, item->value);
    return;
  case MENU_SECONDO_HDMI:
    due_hdmi_nel_giro();


    if (active_display_item->value == MENU_ACTIVE_DISPLAY_DUE_HDMI) {
       circle_secondo_schermo(-1, 0);
    }
    // fallthrough
  case MENU_ACTIVE_DISPLAY:
  case MENU_PIP_LOCATION:
  case MENU_PIP_SWAPPED:








    if (due_hdmi_attesa && item->id == MENU_ACTIVE_DISPLAY &&
        ui_value_changed_by_return() &&
        ui_value_before_return() == MENU_ACTIVE_DISPLAY_DUE_HDMI) {
       active_display_item->value = MENU_ACTIVE_DISPLAY_DUE_HDMI;
       ui_confirm_wrapped("Reboot?", DUE_HDMI_MSG,
                          MENU_ACTIVE_DISPLAY_DUE_HDMI,
                          MENU_ACTIVE_DISPLAY);
       return;
    }
    due_hdmi_attesa = 0;

    if (active_display_item->value != MENU_ACTIVE_DISPLAY_DUE_HDMI) {
       circle_secondo_schermo(-1, 0);
       doppio_hdmi_cmdline(0);
    }
    if (active_display_item->value == MENU_ACTIVE_DISPLAY_VICII) {
       vic_enabled = 1;
       vdc_enabled = 0;
       do_video_settings(FB_LAYER_VIC);
    } else if (active_display_item->value == MENU_ACTIVE_DISPLAY_VDC) {
       vdc_enabled = 1;
       vic_enabled = 0;
       do_video_settings(FB_LAYER_VDC);
    } else if (active_display_item->value == MENU_ACTIVE_DISPLAY_SIDE_BY_SIDE ||
               active_display_item->value == MENU_ACTIVE_DISPLAY_PIP) {
       vdc_enabled = 1;
       vic_enabled = 1;
       do_video_settings(FB_LAYER_VIC);
       do_video_settings(FB_LAYER_VDC);
    } else if (active_display_item->value == MENU_ACTIVE_DISPLAY_DUE_HDMI &&
               secondo_hdmi_item != NULL && !secondo_hdmi_item->value) {






       printf("[VID] Two HDMI con Second Display Present spento: "
              "resto sul VIC-II\n");
       overlay_avviso("SECOND DISPLAY PRESENT: OFF");
       active_display_item->value = MENU_ACTIVE_DISPLAY_VICII;
       circle_secondo_schermo(-1, 0);
       doppio_hdmi_cmdline(0);
       vic_enabled = 1;
       vdc_enabled = 0;
       do_video_settings(FB_LAYER_VIC);
    } else if (active_display_item->value == MENU_ACTIVE_DISPLAY_DUE_HDMI) {



       int esito_due = circle_secondo_schermo(FB_LAYER_VDC,
               secondo_hdmi_item ? secondo_hdmi_item->value : 0);







       if (esito_due == -2) {





          printf("[VID] due HDMI: lo schermo e' dello scalatore, serve il "
                 "riavvio (%s)\n", display_all_avvio ? "all'avvio" : "dal menu");
          active_display_item->value = MENU_ACTIVE_DISPLAY_VICII;
          vic_enabled = 1;
          vdc_enabled = 0;
          do_video_settings(FB_LAYER_VIC);
          if (display_all_avvio) {
             doppio_hdmi_riavvia(0);
          } else {


             active_display_item->value = MENU_ACTIVE_DISPLAY_DUE_HDMI;
             due_hdmi_attesa = 1;
             overlay_avviso("DUAL HDMI: ENTER TO REBOOT");
          }
       } else if (esito_due != 1) {



          printf("[VID] la seconda HDMI non si e' aperta: torno sul VIC-II\n");
          overlay_avviso("ONLY ONE HDMI DISPLAY");
          active_display_item->value = MENU_ACTIVE_DISPLAY_VICII;
          vic_enabled = 1;
          vdc_enabled = 0;
          do_video_settings(FB_LAYER_VIC);
       } else {
          vdc_enabled = 1;
          vic_enabled = 1;
          do_video_settings(FB_LAYER_VIC);
          do_video_settings(FB_LAYER_VDC);



          doppio_hdmi_cmdline(circle_secondo_schermo_scalatore() ? 0 : 1);
       }
    }
    printf("[VID] Active Display: %d\n", active_display_item->value);
    refresh_crt_shader_runtime();
    break;
  case MENU_INTEGER_SCALE_W_0:
    next_integer_scaling(FB_LAYER_VIC, VIC_INDEX, 0);
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    do_video_settings(FB_LAYER_VIC);
    break;
  case MENU_INTEGER_SCALE_H_0:
    next_integer_scaling(FB_LAYER_VIC, VIC_INDEX, 1);
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    do_video_settings(FB_LAYER_VIC);
    break;
  case MENU_INTEGER_SCALE_W_1:
    next_integer_scaling(FB_LAYER_VDC, VDC_INDEX, 0);
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    do_video_settings(FB_LAYER_VDC);
    break;
  case MENU_INTEGER_SCALE_H_1:
    next_integer_scaling(FB_LAYER_VDC, VDC_INDEX, 1);
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    do_video_settings(FB_LAYER_VDC);
    break;
  case MENU_ASPECT_43_0:
  case MENU_ASPECT_169_0:
  case MENU_ASPECT_43_1:
  case MENU_ASPECT_169_1: {
    int vdc = (item->id == MENU_ASPECT_43_1 ||
               item->id == MENU_ASPECT_169_1);
    int largo = (item->id == MENU_ASPECT_169_0 ||
                 item->id == MENU_ASPECT_169_1);
    metti_aspetto(vdc ? VDC_INDEX : VIC_INDEX, largo);
    return;
  }
  case MENU_H_CENTER_0:
  case MENU_V_CENTER_0:
  case MENU_H_BORDER_0:
  case MENU_V_BORDER_0:
  case MENU_H_STRETCH_0:
  case MENU_V_STRETCH_0:
    // Any manual adjustment to stretch, go back
    // to scaled dimensions.
    if (item->id == MENU_H_STRETCH_0 || item->id == MENU_H_BORDER_0) {
       use_h_integer_stretch[0] = 0;
       use_scaling_params_item[0]->value = 0;
    } else if (item->id == MENU_V_STRETCH_0 || item->id == MENU_V_BORDER_0) {
       use_v_integer_stretch[0] = 0;
       use_scaling_params_item[0]->value = 0;
       if (item->id == MENU_V_BORDER_0 && emux_c64u && !is_composite()) {
          c64u_righe_a_mano = 1;
       }
    }
    ui_canvas_reveal_temp(FB_LAYER_VIC);
    do_video_settings(FB_LAYER_VIC);
    break;
  case MENU_H_CENTER_1:
  case MENU_V_CENTER_1:
  case MENU_H_BORDER_1:
  case MENU_V_BORDER_1:
  case MENU_H_STRETCH_1:
  case MENU_V_STRETCH_1:
    // Any manual adjustment to stretch, go back
    // to scaled dimensions.
    if (item->id == MENU_H_STRETCH_1 || item->id == MENU_H_BORDER_1) {
       use_h_integer_stretch[1] = 0;
       use_scaling_params_item[1]->value = 0;
    } else if (item->id == MENU_V_STRETCH_1 || item->id == MENU_V_BORDER_1) {
       use_v_integer_stretch[1] = 0;
       use_scaling_params_item[1]->value = 0;
    }
    ui_canvas_reveal_temp(FB_LAYER_VDC);
    do_video_settings(FB_LAYER_VDC);
    break;
  case MENU_OVERLAY:
    statusbar_forced = 0;
    if (item->value == OVERLAY_ALWAYS) {
      overlay_statusbar_enable();
    } else {
      overlay_statusbar_disable();
    }
    break;
  case MENU_OVERLAY_PADDING:
    overlay_change_padding(item->value);
    break;
  case MENU_OVERLAY_INFO:
    overlay_set_info_line(item->value);
    return;
  case MENU_SWITCH_TIMER:
    if (item->value) {

      if (vidtrial_timer_set(1) != 0) {
        item->value = 0;
        ui_error("Cannot write the card");
      }
    } else {

      item->value = 1;
      ui_confirm_wrapped("WARNING!", SWITCH_TIMER_MSG, 0, MENU_SWITCH_TIMER);
    }
    return;
  case MENU_SCANLINE_PI3:



    {
      const int pct = item->value * 10;
      char numero[8];
      if (pct == circle_scanline_scelta()) {
        return;
      }
      circle_scanline_scegli(pct);
      snprintf(numero, sizeof(numero), "%d", pct);
      if (cmdline_opzione("scanline", pct == 0 ? NULL : numero) != 0) {
        ui_error("Cannot write the card");
      } else {
        printf("[SCANLINE] Scanlines: %s\n", item->choices[item->value]);
      }
    }
    return;
#if RASPPI >= 3
  case MENU_VENTOLA:



    {
      const int scelta = item->value == 0 ? -1 : (item->value - 1) * 10;
      char numero[8];
      if (scelta == circle_ventola_scelta()) {
        return;
      }
      circle_ventola_scegli(scelta);
      snprintf(numero, sizeof(numero), "%d", scelta);
      if (cmdline_opzione("ventola", scelta < 0 ? NULL : numero) != 0) {
        ui_error("Cannot write the card");
      } else {
        printf("[VENTOLA] Fan: %s\n", item->choices[item->value]);
      }
    }
    return;
#endif
  case MENU_USB_SPEGNI:


    if (!ui_value_changed_by_return()) {
      return;
    }
    item->value = ui_value_before_return();
    usb_spegni_chiedi(item);
    return;
  case MENU_PI5KMS_ACCENDI:

    pi5kms_chiedi();
    return;
  case MENU_COMPOSITO_50125:


    if (!ui_value_changed_by_return()) {
      return;
    }
    item->value = ui_value_before_return();
    comp50_chiedi(item);
    return;
  case MENU_PORTA_VGA:



    if (item->value - 1 == porta_vga_leggi()) {
      return;
    }
    if (porta_vga_scrivi(item->value - 1) != 0) {
      item->value = porta_vga_leggi() + 1;
      ui_error("Cannot write the card");
    } else {
      printf("[VID] VGA Monitor On: %s\n", item->choices[item->value]);
    }
    return;
  case MENU_RISOLUZIONE_HDMI:



    if (!ui_value_changed_by_return()) {
      return;
    }
    item->value = ui_value_before_return();
    risoluzione_chiedi(item);
    return;
  case MENU_HDMI_PRINCIPALE:
  case MENU_AUDIO_OUT:




    if (!ui_value_changed_by_return()) {
      return;
    }
    item->value = ui_value_before_return();
    chiedi_riavvio_voce(item);
    return;
  case MENU_OVERCLOCK_MENU:
    show_overclock_menu();
    return;
  case MENU_OVERCLOCK:
    {
      int level = item->value;
      ui_pop_menu();


      ui_confirm_wrapped("Reboot?", OC_MSG, level, MENU_OVERCLOCK);
    }
    return;
  case MENU_GPUCLOCK_MENU:
    show_gpuclock_menu();
    return;


  case MENU_OCX_MENU:
    show_ocx_menu();
    return;
  case MENU_OCX_VOLT:
  case MENU_OCX_TEMP:
  case MENU_OCX_CORE:
  case MENU_OCX_V3D:
    return;
  case MENU_OCX_RESTORE:
    if (ocx_volt_item != NULL) {
      ocx_volt_item->value = 0;
      ocx_temp_item->value = 0;
      ocx_core_item->value = 0;
      ocx_v3d_item->value = 0;
    }
    return;
  case MENU_OCX_APPLY:
    if (ocx_volt_item != NULL) {
      int perche;
      ocx_scelti.volt = ocx_volt_item->choice_ints[ocx_volt_item->value];
      ocx_scelti.temp = ocx_temp_item->choice_ints[ocx_temp_item->value];
      ocx_scelti.core = ocx_core_item->choice_ints[ocx_core_item->value];
      ocx_scelti.v3d = ocx_v3d_item->choice_ints[ocx_v3d_item->value];
      perche = ocx_valido(&ocx_scelti, circle_get_model(), overclock_current());
      if (perche != 0) {
        ui_error(perche == 2 ? "The voltage is set by CPU Clock"
                 : perche == 3 ? "No voltage up with the CPU below Stock"
                 : "Value out of range");
        return;
      }
      ui_pop_menu();

      ui_confirm_wrapped("Reboot?", OCX_MSG, 0, MENU_OCX_APPLY);
    }
    return;
  case MENU_GPUCLOCK:
    {
      int level = item->value;
      ui_pop_menu();

      ui_confirm_wrapped("Reboot?", GPU_MSG, level, MENU_GPUCLOCK);
    }
    return;

  case MENU_SDRAMCLOCK_MENU:
    show_sdramclock_menu();
    return;
  case MENU_SDRAMCLOCK:
    {
      int level = item->value;
      ui_pop_menu();

      ui_confirm_wrapped("Reboot?", SDRAM_MSG, level, MENU_SDRAMCLOCK);
    }
    return;
  case MENU_VKBD_TRANSPARENCY:
    overlay_change_vkbd_transparency(item->value);
    break;
  case MENU_40_80_COLUMN:
    emux_set_int(Setting_C128ColumnKey, item->value);
    overlay_40_80_columns_changed(item->value);
    break;
  case MENU_VOLUME:
    menu_volume_ricorda(item->value);
    circle_set_volume(item->value);
    break;
  case MENU_SWITCH_MACHINE:
    ui_confirm_wrapped("Reboot?",SWITCH_MSG,item->value,MENU_SWITCH_MACHINE);
    break;
  case MENU_REBOOT_PI:


    ui_confirm_wrapped_cancel_default("Reboot?", REBOOTPI_MSG, 0,
                                      MENU_REBOOT_PI);
    break;
  case MENU_POWEROFF:
    ui_confirm_wrapped_cancel_default("Power Off?", POWEROFF_MSG, 0,
                                      MENU_POWEROFF);
    break;
  case MENU_KEYBOARD_EDITOR:
    show_keymap_editor();
    break;
  case MENU_KEYBOARD_EDITOR_TARGET:
    if (!keymap_editor_editable) break;
    keymap_editor_capture_start(item->value, keymap_editor_return_add,
                                ui_keyboard_shift_active());
    keymap_editor_return_add = 0;
    break;
  case MENU_KEYBOARD_EDITOR_SAVE: {
    char error[128];
    if (!keymap_editor_editable) {
      ui_info("Select Mapping: Custom to edit");
      break;
    }
    if (emux_keymap_editor_save(&keymap_editor_model,
                                error, sizeof error)) {
      ui_info("Custom keymap saved and applied");
    } else {
      ui_error("%s", error);
    }
    break;
  }
  case MENU_KEYBOARD_EDITOR_RESTORE:
    if (!keymap_editor_editable) {
      ui_info("Select Mapping: Custom to edit");
      break;
    }
    ui_confirm_wrapped_cancel_default(
        "Restore defaults",
        "Remove all assignments created by this editor and reload the "
        "default custom keymap? Manual entries outside the editor block "
        "are preserved.",
        0, MENU_CONFIRM_KEYBOARD_EDITOR_RESTORE);
    break;
  case MENU_CONFIRM_OK:
    int confirmation_id = item->sub_id;
    int confirmation_value = item->value;




    ui_pop_menu();
    if (confirmation_id == MENU_CONFIRM_KEYBOARD_EDITOR_CONFLICT) {
      if (keymap_editor_editable) keymap_editor_apply_pending();
    } else if (confirmation_id == MENU_CONFIRM_KEYBOARD_EDITOR_RESTORE) {
      char error[128];
      if (!keymap_editor_editable) {
        ui_info("Select Mapping: Custom to edit");
      } else if (emux_keymap_editor_restore_defaults(error, sizeof error)) {
        ui_pop_menu();
        ui_info("Custom keymap defaults restored");
      } else {
        ui_error("%s", error);
      }
    } else if (confirmation_id == MENU_SWITCH_MACHINE) {
      load_machines(&head);
      struct machine_entry* ptr = head;
      status = 0;
      int trovata = 0;
      while (ptr) {
          if (ptr->id == confirmation_value) {
            status = switch_apply_files(ptr);
            trovata = 1;
            break;
          }
          ptr = ptr->next;
      }
      free_machines(head);



      if (status) {
         char failcode[32];
         sprintf (failcode, "FAILURE (CODE %d)", status);
         ui_confirm_wrapped(failcode, SWITCH_FAIL_MSG,-1,-1);
      } else {
         riavvia();
      }
    } else if (confirmation_id == MENU_HDMI_PRINCIPALE) {



      if (cmdline_opzione("fb_display",
                          confirmation_value ? "1" : NULL) != 0) {
        rimetti_voci_riavvio(-1);
        ui_error("Cannot write the card");
      } else {
        printf("[VID] Main HDMI Output: %s, riavvio\n",
               confirmation_value ? "HDMI 1" : "HDMI 0");
        riavvia();
      }
    } else if (confirmation_id == MENU_USB_SPEGNI) {
      usb_spegni_applica(confirmation_value);
    } else if (confirmation_id == MENU_COMPOSITO_50125) {
      comp50_applica(confirmation_value);
    } else if (confirmation_id == MENU_PI5KMS_ACCENDI) {
      pi5kms_applica(confirmation_value);
    } else if (confirmation_id == MENU_AUDIO_OUT && sid_macchina) {



      static const char *const nomi_uscita[4] = {"auto", "analog", "hdmi", "usb"};
      const int v = audio_out_valore(confirmation_value);
      if (v < 0 || v > 3 || cmdline_opzione("audio_out_sid", nomi_uscita[v]) != 0) {
        rimetti_voci_riavvio(-1);
        ui_error("Cannot write cmdline.txt");
      } else {
        printf("[AUDIO] cmdline.txt: audio_out_sid=%s (il SID Player e la Radio SID)\n", nomi_uscita[v]);
        riavvia();
      }
    } else if (confirmation_id == MENU_AUDIO_OUT) {
      if (audio_out_apply(audio_out_valore(confirmation_value)) != 0) {
        rimetti_voci_riavvio(-1);
        ui_error("Cannot write cmdline.txt");
      } else {
        riavvia();
      }
    } else if (confirmation_id == MENU_OVERCLOCK) {
      if (overclock_apply(confirmation_value, circle_get_model()) != 0) {
        ui_error("Cannot write config.txt");
      } else {
        riavvia();
      }
    } else if (confirmation_id == MENU_GPUCLOCK) {
      if (gpuclock_apply(confirmation_value, circle_get_model()) != 0) {
        ui_error("Cannot write config.txt");
      } else {
        riavvia();
      }
    } else if (confirmation_id == MENU_SDRAMCLOCK) {


      if (confirmation_value > 0 && overclock_current() < 0) {
        ui_error("CPU below Stock: no SDRAM +10%%");
      } else if (sdramclock_apply(confirmation_value, circle_get_model()) != 0) {
        ui_error("Cannot write config.txt");
      } else {
        riavvia();
      }
    } else if (confirmation_id == MENU_OCX_APPLY) {
      if (ocx_apply(&ocx_scelti, circle_get_model()) != 0) {
        ui_error("Cannot write config.txt");
      } else {
        riavvia();
      }
    } else if (confirmation_id == MENU_REBOOT_PI) {
      riavvia();
    } else if (confirmation_id == MENU_POWEROFF) {
      spegni();
    } else if (confirmation_id == MENU_NETWORK_ENABLED) {
      if (save_settings() == 0) {
        riavvia();
      } else {
        ui_error("Cannot save settings");
      }
    } else if (confirmation_id == MENU_ACTIVE_DISPLAY) {

      doppio_hdmi_riavvia(1);
    } else if (confirmation_id == MENU_CONFIRM_FILE_DELETE) {
      fop_cancella_applica();
      return;
    } else if (confirmation_id == MENU_SWITCH_TIMER) {

      if (vidtrial_timer_set(0) != 0) {
        ui_error("Cannot write the card");
      } else if (switch_timer_item != NULL) {
        switch_timer_item->value = 0;
      }
    }
    break;
  case MENU_CONFIRM_CANCEL:

    if (item->sub_id == MENU_CONFIRM_KEYBOARD_EDITOR_CONFLICT) {
      if (keymap_editor_pending_target >= 0) {
        keymap_editor_refresh_target((size_t)keymap_editor_pending_target);
      }
      keymap_editor_pending_target = -1;
      keymap_editor_pending_binding = 0;
      keymap_editor_pending_add = 0;
    }
    ui_pop_menu();


    rimetti_voci_riavvio(-1);
    break;
  case MENU_DIR_CONVENTION:
    set_current_dir_names();
    break;
  case MENU_SHADER_ENABLE:
    reveal_crt_shader_preview();
    // Despite what the menu says, don't allow this to enable the shader
    // when conditions apply.



    passo_prima("shader: riallocazione");
    refresh_crt_shader_runtime();
    passo_fatto("shader: riallocazione");
    emux_set_int(Setting_VideoFilter, item->value ? MENU_VIDEO_FILTER_CRT : MENU_VIDEO_FILTER_NONE);
    passo_prima("shader: parametri");
    handle_shader_param_change();
    passo_fatto("shader: parametri");
    break;
  case MENU_FILE_RENAME_NAME:

    if (ui_value_changed_by_return()) {
      fop_rinomina_applica();
      return;
    }
    break;
  case MENU_FILE_RENAME_OK:
    fop_rinomina_applica();
    return;
  case MENU_FILE_RENAME_CANCEL:
    ui_pop_menu();
    return;
  case MENU_SHADER_SAVE_AS:

    show_crt_save_dialog();
    break;
  case MENU_SHADER_UNSAVED_SAVE:
    ui_pop_menu();
    show_crt_save_dialog();
    snprintf(s_crt_pending_name, sizeof(s_crt_pending_name), "%s",
             s_crt_prompt_name);
    break;
  case MENU_SHADER_SAVE_CONFIRM:
    crt_save_preset(0);
    break;
  case MENU_SHADER_OVERWRITE:
    ui_pop_menu();
    crt_save_preset(1);
    break;
  case MENU_SHADER_SAVE_CANCEL:
    ui_pop_menu();
    break;
  case MENU_SHADER_DISCARD:
    ui_pop_menu();
    crt_select_by_name(s_crt_prompt_name);
    break;
  case MENU_SHADER_PRESET:
    if (item->value == CRT_PRESET_CURRENT_CHOICE) {
      s_crt_preset_applied_choice = CRT_PRESET_CURRENT_CHOICE;
      break;
    }


    if (s_crt_modified && item->value != s_crt_preset_applied_choice) {
      snprintf(s_crt_prompt_name, sizeof(s_crt_prompt_name), "%s",
               item->choices[item->value]);
      item->value = s_crt_preset_applied_choice;
      show_crt_unsaved_dialog();
      break;
    }
    reveal_crt_shader_preview();
    if (load_crt_preset_choice(item->value)) {
      handle_shader_param_change();
    } else {
      item->value = s_crt_preset_applied_choice;
      ui_error("Invalid CRT preset");
    }
    break;
  case MENU_SHADER_CURVATURE:
  case MENU_SHADER_CURVATURE_X:
  case MENU_SHADER_CURVATURE_Y:
  case MENU_SHADER_SKEW_X:
  case MENU_SHADER_SKEW_Y:
  case MENU_SHADER_TRAPEZOID:
  case MENU_SHADER_ROTATION:
  case MENU_SHADER_OVERSCAN:
  case MENU_SHADER_CONVERGENCE_ENABLE:
  case MENU_SHADER_RED_OFFSET_X:
  case MENU_SHADER_RED_OFFSET_Y:
  case MENU_SHADER_BLUE_OFFSET_X:
  case MENU_SHADER_BLUE_OFFSET_Y:
  case MENU_SHADER_CONVERGENCE_RADIAL_STRENGTH:
  case MENU_SHADER_HORIZONTAL_FILTERING:
  case MENU_SHADER_SIGMA_X:
  case MENU_SHADER_EDGE_BLUR_ENABLE:
  case MENU_SHADER_EDGE_BLUR_STRENGTH:
  case MENU_SHADER_EDGE_BLUR_RADIUS:
  case MENU_SHADER_SCANLINES:
  case MENU_SHADER_MULTISAMPLE:
  case MENU_SHADER_SCANLINE_WEIGHT:
  case MENU_SHADER_SCANLINE_GAP_BRIGHTNESS:
  case MENU_SHADER_MASK_ENABLE:
  case MENU_SHADER_MASK:
  case MENU_SHADER_MASK_BRIGHTNESS:
  case MENU_SHADER_BLOOM_ENABLE:
  case MENU_SHADER_BLOOM:
  case MENU_SHADER_VIGNETTE_ENABLE:
  case MENU_SHADER_VIGNETTE_STRENGTH:
  case MENU_SHADER_VIGNETTE_SCALE:
  case MENU_SHADER_VIGNETTE_SOFTNESS:
  case MENU_SHADER_UNEVEN_ILLUMINATION_ENABLE:
  case MENU_SHADER_UNEVEN_ILLUMINATION_STRENGTH:
  case MENU_SHADER_UNEVEN_ILLUMINATION_SCALE:
  case MENU_SHADER_HORIZONTAL_JITTER_ENABLE:
  case MENU_SHADER_HORIZONTAL_JITTER_STRENGTH:
  case MENU_SHADER_HORIZONTAL_JITTER_FREQUENCY:
  case MENU_SHADER_HORIZONTAL_JITTER_SPEED:
  case MENU_SHADER_COMPOSITE_ARTIFACTS_ENABLE:
  case MENU_SHADER_COMPOSITE_CHROMA_BLUR:
  case MENU_SHADER_COMPOSITE_LUMA_SHARPEN:
  case MENU_SHADER_COMPOSITE_COLOR_BLEED:
  case MENU_SHADER_GLASS_REFLECTION_ENABLE:
  case MENU_SHADER_GLASS_REFLECTION_ANGLE:
  case MENU_SHADER_GLASS_REFLECTION_WIDTH:
  case MENU_SHADER_GLASS_REFLECTION_POSITION:
  case MENU_SHADER_ROUNDED_SCREEN_MASK_ENABLE:
  case MENU_SHADER_ROUNDED_CORNER_RADIUS:
  case MENU_SHADER_ROUNDED_BORDER_SOFTNESS:
  case MENU_SHADER_EDGE_GLOW_ENABLE:
  case MENU_SHADER_EDGE_GLOW_STRENGTH:
  case MENU_SHADER_EDGE_GLOW_WIDTH:
  case MENU_SHADER_NOISE_ENABLE:
  case MENU_SHADER_LUMINANCE_NOISE:
  case MENU_SHADER_CHROMA_NOISE:
  case MENU_SHADER_NOISE_SPEED:
  case MENU_SHADER_OUTPUT_RESPONSE:
  case MENU_SHADER_GAMMA:
  case MENU_SHADER_LEVEL_MAPPING:
  case MENU_SHADER_INPUT_GAMMA:
  case MENU_SHADER_OUTPUT_GAMMA:
  case MENU_SHADER_SATURATION:
  case MENU_SHADER_BLACK_LEVEL:
  case MENU_SHADER_WHITE_CLIP:
    mark_crt_preset_modified();
    sanity_check_shader_params();
    reveal_crt_shader_preview();
    handle_shader_param_change();
    break;
  case MENU_SHADER_RESET_ALL:
    reveal_crt_shader_preview();
    reset_shader_params();
    mark_crt_preset_modified();
    sanity_check_shader_params();
    handle_shader_param_change();
    break;
  case MENU_USE_SCALING_PARAMS_0:
    if (item->value) {
       c64u_righe_a_mano = 0;
       if (do_use_int_scaling(FB_LAYER_VIC, 0 /* not silent */)) {
          if (!is_composite()) {
             schermo_sd_come_composito();
          }
          ui_canvas_reveal_temp(FB_LAYER_VIC);
          do_video_settings(FB_LAYER_VIC);
       } else {
          use_scaling_params_item[VIC_INDEX]->value = 0;
       }
    }
    break;
  case MENU_USE_SCALING_PARAMS_1:
    if (item->value) {
       if (do_use_int_scaling(FB_LAYER_VDC, 0 /* not silent */)) {
          ui_canvas_reveal_temp(FB_LAYER_VDC);
          do_video_settings(FB_LAYER_VDC);
       } else {
          use_scaling_params_item[VDC_INDEX]->value = 0;
       }
    }
    break;
  case MENU_MOUSE_NEL_MENU:
    ui_set_menu_mouse_enabled(item->value);
    break;
  case MENU_PIXEL_FILTER:
    circle_set_pixel_filter(item->value);
    break;
  case MENU_SCALING_INTERPOLATION:
    reveal_crt_shader_preview();
    circle_set_interpolation(item->choice_ints[item->value]);
    if (s_enable_shader_item->value) {
       sanity_check_shader_params();
       handle_shader_param_change();
    }
    break;
  }

  // Only items that were for file selection/nav should have these set...
  if (sub_della_voce == MENU_SUB_PICK_FILE || sub_della_voce == MENU_SUB_PICK_DIR) {
    ricerca_ricorda_scelto(item);
    select_file(item);
    return;
  } else if (sub_della_voce == MENU_SUB_SEARCH) {
    ricerca_applica(item);
    return;
  } else if (sub_della_voce == MENU_SUB_UP_DIR) {
    up_dir(item);
    return;
  } else if (sub_della_voce == MENU_SUB_ENTER_DIR) {
    enter_dir(item);
    return;
  } else if (sub_della_voce == MENU_SUB_SELECT_VOLUME) {
    filesystem_change_volume(item);
    return;
  } else if (sub_della_voce == MENU_SUB_CHANGE_VOLUME) {





    if (item->value == MENU_VOLUME_E8B) {
      if (e8b_entra_nel_volume()) {
        rilista_stessa_finestra(item, 2);
      }
      return;
    }



    if (item->value == MENU_VOLUME_HVSC) {
      if (hvsc_entra_nel_volume()) {
        rilista_stessa_finestra(item, 2);
      }
      return;
    }




    if (archivi_sito_del_bottone(item->value)) {
      if (archivi_entra_nel_volume(archivi_sito_del_bottone(item->value))) {
        rilista_stessa_finestra(item, 2);
      }
      return;
    }



    if (item->value == MENU_VOLUME_MOD) {
      if (modland_entra_nel_volume()) {
        rilista_stessa_finestra(item, 2);
      }
      return;
    }



    if (item->value == MENU_VOLUME_P4W) {
      if (p4w_entra_nel_volume()) {
        rilista_stessa_finestra(item, 2);
      }
      return;
    }



    if (item->value == MENU_VOLUME_CSDB) {
      csdb_dal_bottone(item);
      return;
    }




    if (item->value == MENU_VOLUME_NAS) {
      if (!nas_entra_nel_volume()) {
        return;
      }
    } else {
      nas_torna_alla_scheda();
    }
    switch (item->value) {
       case MENU_VOLUME_NAS:
           strcpy (current_volume_name, "NAS:");
           break;
       case MENU_VOLUME_SD:
           strcpy (current_volume_name, "SD:");
           break;
       case MENU_VOLUME_USB1:
           strcpy (current_volume_name, "USB:");
           if (!usb1_mounted) { usb1_mounted = circle_mount_usb(0); }
           break;
       case MENU_VOLUME_USB2:
           strcpy (current_volume_name, "USB2:");
           if (!usb2_mounted) { usb2_mounted = circle_mount_usb(1); }
           break;
       case MENU_VOLUME_USB3:
           strcpy (current_volume_name, "USB3:");
           if (!usb3_mounted) { usb3_mounted = circle_mount_usb(2); }
           break;
       case MENU_VOLUME_FLP1:
           strcpy (current_volume_name, "FLP1:");
           break;
       case MENU_VOLUME_FLP2:
           strcpy (current_volume_name, "FLP2:");
           break;
       default:
           break;
    }
    // Need to pop both change volume popup and old file list
    rilista_stessa_finestra(item, 2);
    return;
  }
}

// Returns what input preference user has for this usb device
void emu_get_usb_pref(int device, int *usb_pref_dst, int *x_axis, int *y_axis,
                      float *x_thresh, float *y_thresh) {
  *usb_pref_dst = usb_pref[device];
  *x_axis = usb_x_axis[device];
  *y_axis = usb_y_axis[device];
  *x_thresh = usb_x_thresh[device];
  *y_thresh = usb_y_thresh[device];
}

// KEEP in sync with kernel.cpp, kbd.c, menu_usb.c
static void set_hotkey_choices(struct menu_item *item) {




  item->num_choices = 30;
  strcpy(item->choices[HOTKEY_CHOICE_NONE], function_to_string(BTN_ASSIGN_UNDEF));
  strcpy(item->choices[HOTKEY_CHOICE_MENU], function_to_string(BTN_ASSIGN_MENU));
  strcpy(item->choices[HOTKEY_CHOICE_WARP], function_to_string(BTN_ASSIGN_WARP));
  strcpy(item->choices[HOTKEY_CHOICE_STATUS_TOGGLE], function_to_string(BTN_ASSIGN_STATUS_TOGGLE));
  strcpy(item->choices[HOTKEY_CHOICE_SWAP_PORTS], function_to_string(BTN_ASSIGN_SWAP_PORTS));
  strcpy(item->choices[HOTKEY_CHOICE_TAPE_MENU], function_to_string(BTN_ASSIGN_TAPE_MENU));
  strcpy(item->choices[HOTKEY_CHOICE_CART_MENU], function_to_string(BTN_ASSIGN_CART_MENU));
  strcpy(item->choices[HOTKEY_CHOICE_CART_FREEZE], function_to_string(BTN_ASSIGN_CART_FREEZE));
  strcpy(item->choices[HOTKEY_CHOICE_RESET_MENU], function_to_string(BTN_ASSIGN_RESET_MENU));
  strcpy(item->choices[HOTKEY_CHOICE_RESET_HARD], function_to_string(BTN_ASSIGN_RESET_HARD));
  strcpy(item->choices[HOTKEY_CHOICE_RESET_SOFT], function_to_string(BTN_ASSIGN_RESET_SOFT));
  strcpy(item->choices[HOTKEY_CHOICE_ACTIVE_DISPLAY], function_to_string(BTN_ASSIGN_ACTIVE_DISPLAY));
  strcpy(item->choices[HOTKEY_CHOICE_PIP_LOCATION], function_to_string(BTN_ASSIGN_PIP_LOCATION));
  strcpy(item->choices[HOTKEY_CHOICE_PIP_SWAP], function_to_string(BTN_ASSIGN_PIP_SWAP));
  strcpy(item->choices[HOTKEY_CHOICE_40_80_COLUMN], function_to_string(BTN_ASSIGN_40_80_COLUMN));
  strcpy(item->choices[HOTKEY_CHOICE_FLUSH_DISK], function_to_string(BTN_ASSIGN_FLUSH_DISK));
  strcpy(item->choices[HOTKEY_CHOICE_RIAVVIA_PI], function_to_string(BTN_ASSIGN_RIAVVIA_PI));
  strcpy(item->choices[HOTKEY_CHOICE_SPEGNI_PI], function_to_string(BTN_ASSIGN_SPEGNI_PI));
  strcpy(item->choices[HOTKEY_CHOICE_ATTACH_TAPE], function_to_string(BTN_ASSIGN_ATTACH_TAPE_2));
  strcpy(item->choices[HOTKEY_CHOICE_ATTACH_CART], function_to_string(BTN_ASSIGN_ATTACH_CART_2));
  strcpy(item->choices[HOTKEY_CHOICE_ATTACH_DISK_8], function_to_string(BTN_ASSIGN_ATTACH_DISK_8_2));
  strcpy(item->choices[HOTKEY_CHOICE_ATTACH_DISK_9], function_to_string(BTN_ASSIGN_ATTACH_DISK_9_2));
  strcpy(item->choices[HOTKEY_CHOICE_ATTACH_DISK_10], function_to_string(BTN_ASSIGN_ATTACH_DISK_10_2));
  strcpy(item->choices[HOTKEY_CHOICE_ATTACH_DISK_11], function_to_string(BTN_ASSIGN_ATTACH_DISK_11_2));
  strcpy(item->choices[HOTKEY_CHOICE_SID_OSD], function_to_string(BTN_ASSIGN_SID_OSD));
  strcpy(item->choices[HOTKEY_CHOICE_SCREENSHOT], function_to_string(BTN_ASSIGN_SCREENSHOT));
  strcpy(item->choices[HOTKEY_CHOICE_SD_SHARING], function_to_string(BTN_ASSIGN_SD_SHARING));
  strcpy(item->choices[HOTKEY_CHOICE_MACHINE_SWITCH], function_to_string(BTN_ASSIGN_MACHINE_SWITCH));
  strcpy(item->choices[HOTKEY_CHOICE_SID_PLAYER], function_to_string(BTN_ASSIGN_SID_2));
  strcpy(item->choices[HOTKEY_CHOICE_FAV_MACHINES], function_to_string(BTN_ASSIGN_FAV_MACCHINE));
  item->choice_ints[HOTKEY_CHOICE_NONE] = BTN_ASSIGN_UNDEF;
  item->choice_ints[HOTKEY_CHOICE_MENU] = BTN_ASSIGN_MENU;
  item->choice_ints[HOTKEY_CHOICE_WARP] = BTN_ASSIGN_WARP;
  item->choice_ints[HOTKEY_CHOICE_STATUS_TOGGLE] = BTN_ASSIGN_STATUS_TOGGLE;
  item->choice_ints[HOTKEY_CHOICE_SWAP_PORTS] = BTN_ASSIGN_SWAP_PORTS;
  item->choice_ints[HOTKEY_CHOICE_TAPE_MENU] = BTN_ASSIGN_TAPE_MENU;
  item->choice_ints[HOTKEY_CHOICE_CART_MENU] = BTN_ASSIGN_CART_MENU;
  item->choice_ints[HOTKEY_CHOICE_CART_FREEZE] = BTN_ASSIGN_CART_FREEZE;
  item->choice_ints[HOTKEY_CHOICE_RESET_MENU] = BTN_ASSIGN_RESET_MENU;
  item->choice_ints[HOTKEY_CHOICE_RESET_HARD] = BTN_ASSIGN_RESET_HARD;
  item->choice_ints[HOTKEY_CHOICE_RESET_SOFT] = BTN_ASSIGN_RESET_SOFT;
  item->choice_ints[HOTKEY_CHOICE_ACTIVE_DISPLAY] = BTN_ASSIGN_ACTIVE_DISPLAY;
  item->choice_ints[HOTKEY_CHOICE_PIP_LOCATION] = BTN_ASSIGN_PIP_LOCATION;
  item->choice_ints[HOTKEY_CHOICE_PIP_SWAP] = BTN_ASSIGN_PIP_SWAP;
  item->choice_ints[HOTKEY_CHOICE_40_80_COLUMN] = BTN_ASSIGN_40_80_COLUMN;
  item->choice_ints[HOTKEY_CHOICE_FLUSH_DISK] = BTN_ASSIGN_FLUSH_DISK;
  item->choice_ints[HOTKEY_CHOICE_RIAVVIA_PI] = BTN_ASSIGN_RIAVVIA_PI;
  item->choice_ints[HOTKEY_CHOICE_SPEGNI_PI] = BTN_ASSIGN_SPEGNI_PI;
  item->choice_ints[HOTKEY_CHOICE_ATTACH_TAPE] = BTN_ASSIGN_ATTACH_TAPE_2;
  item->choice_ints[HOTKEY_CHOICE_ATTACH_CART] = BTN_ASSIGN_ATTACH_CART_2;
  item->choice_ints[HOTKEY_CHOICE_ATTACH_DISK_8] = BTN_ASSIGN_ATTACH_DISK_8_2;
  item->choice_ints[HOTKEY_CHOICE_ATTACH_DISK_9] = BTN_ASSIGN_ATTACH_DISK_9_2;
  item->choice_ints[HOTKEY_CHOICE_ATTACH_DISK_10] = BTN_ASSIGN_ATTACH_DISK_10_2;
  item->choice_ints[HOTKEY_CHOICE_ATTACH_DISK_11] = BTN_ASSIGN_ATTACH_DISK_11_2;
  item->choice_ints[HOTKEY_CHOICE_SID_OSD] = BTN_ASSIGN_SID_OSD;
  item->choice_ints[HOTKEY_CHOICE_SCREENSHOT] = BTN_ASSIGN_SCREENSHOT;
  item->choice_ints[HOTKEY_CHOICE_SD_SHARING] = BTN_ASSIGN_SD_SHARING;
  item->choice_ints[HOTKEY_CHOICE_MACHINE_SWITCH] = BTN_ASSIGN_MACHINE_SWITCH;
  item->choice_ints[HOTKEY_CHOICE_SID_PLAYER] = BTN_ASSIGN_SID_2;
  item->choice_ints[HOTKEY_CHOICE_FAV_MACHINES] = BTN_ASSIGN_FAV_MACCHINE;

  if (emu_get_num_joysticks() < 2) {
     item->choice_disabled[HOTKEY_CHOICE_SWAP_PORTS] = 1;
  }

  if (emux_machine_class != BMC64_MACHINE_CLASS_C64 &&
      emux_machine_class != BMC64_MACHINE_CLASS_SCPU64 &&
      emux_machine_class != BMC64_MACHINE_CLASS_C128) {
     item->choice_disabled[HOTKEY_CHOICE_CART_FREEZE] = 1;
  }

  if (emux_machine_class != BMC64_MACHINE_CLASS_C128) {
     item->choice_disabled[HOTKEY_CHOICE_ACTIVE_DISPLAY] = 1;
     item->choice_disabled[HOTKEY_CHOICE_PIP_LOCATION] = 1;
     item->choice_disabled[HOTKEY_CHOICE_PIP_SWAP] = 1;
     item->choice_disabled[HOTKEY_CHOICE_40_80_COLUMN] = 1;
  }






  if (emux_machine_class == BMC64_MACHINE_CLASS_SCPU64 ||
      emux_machine_class == BMC64_MACHINE_CLASS_C64DTV) {
     item->choice_disabled[HOTKEY_CHOICE_ATTACH_TAPE] = 1;
     item->choice_disabled[HOTKEY_CHOICE_TAPE_MENU] = 1;
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_PET ||
      emux_machine_class == BMC64_MACHINE_CLASS_C64DTV) {
     item->choice_disabled[HOTKEY_CHOICE_ATTACH_CART] = 1;
  }
  if (emux_mega65) {
     item->choice_disabled[HOTKEY_CHOICE_ATTACH_TAPE] = 1;
     item->choice_disabled[HOTKEY_CHOICE_TAPE_MENU] = 1;


     item->choice_disabled[HOTKEY_CHOICE_ATTACH_DISK_8] = 1;
     item->choice_disabled[HOTKEY_CHOICE_ATTACH_DISK_9] = 1;
     item->choice_disabled[HOTKEY_CHOICE_ATTACH_DISK_10] = 1;
     item->choice_disabled[HOTKEY_CHOICE_ATTACH_DISK_11] = 1;
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_VIC20 ||
      emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU) {
     item->choice_disabled[HOTKEY_CHOICE_SID_OSD] = 1;
  }


  if (emux_machine_class != BMC64_MACHINE_CLASS_C64) {
     item->choice_disabled[HOTKEY_CHOICE_SID_PLAYER] = 1;
  }
}

























enum { SW_VIC20, SW_MAX, SW_C64, SW_DTV, SW_SCPU64, SW_C128, SW_PLUS4, SW_PET, SW_M65, SW_C64U, SW_SID, SW_RADIO, SW_CARTELLE };








static int switch_kernel_c_e(int m65) {
  static int visto[2] = { -1, -1 };
  const int i = m65 ? 0 : 1;
  if (visto[i] < 0) {
    char nome[64];
    const char *base;
    FILE *f;
    if (circle_get_model() >= 5) {
      base = "kernel_2712.img";
    } else {
#if defined(__aarch64__)
      base = "kernel8.img";
#else
      base = "kernel7l.img";
#endif
    }
    snprintf(nome, sizeof(nome), "/%s%s", base, m65 ? ".mega65" : ".c64u");
    f = fopen(nome, "r");
    visto[i] = f != NULL;
    if (f != NULL) {
      fclose(f);
    }
    printf("[SWI] kernel %s: %s\n", nome, visto[i] ? "c'e'" : "non c'e', la cartella non si mostra");
  }
  return visto[i];
}

static int switch_cartella(const struct machine_entry *e) {
  switch (e->class) {
    case BMC64_MACHINE_CLASS_VIC20:
      return SW_VIC20;
    case BMC64_MACHINE_CLASS_C64:
      if (e->variante == 3) {
        return SW_RADIO;
      }
      if (e->variante == 4) {
        return SW_MAX;
      }
      return e->variante == 2 ? SW_SID : SW_C64;
    case BMC64_MACHINE_CLASS_SCPU64:


      return -1;
    case BMC64_MACHINE_CLASS_C64DTV:
      return SW_DTV;
    case BMC64_MACHINE_CLASS_C128:
      return SW_C128;
    case BMC64_MACHINE_CLASS_PLUS4:
      return SW_PLUS4;
    case BMC64_MACHINE_CLASS_PLUS4EMU:
      return circle_get_model() >= 3 ? SW_PLUS4 : -1;
    case BMC64_MACHINE_CLASS_MEGA65:




      return circle_get_model() >= 4 && switch_kernel_c_e(1) ? SW_M65 : -1;
    case BMC64_MACHINE_CLASS_C64U:


      return circle_get_model() >= 4 && switch_kernel_c_e(0) ? SW_C64U : -1;
    case BMC64_MACHINE_CLASS_PET:
      return SW_PET;
    default:
      return -1;
  }
}


static int switch_motore(const struct machine_entry *e) {
  if (e->class == BMC64_MACHINE_CLASS_C64 && e->variante == 0) {
    return 1;
  }
  if (e->class == BMC64_MACHINE_CLASS_PLUS4EMU) {
    return 1;
  }
  return 0;
}



static int switch_rango(const struct machine_entry *e) {
  if (e->video_out == BMC64_VIDEO_OUT_COMPOSITE) {
    return 3;
  }
  if (e->video_out != BMC64_VIDEO_OUT_HDMI) {
    return 4;
  }
  if (strstr(e->desc, "1080p") != NULL) {
    return 0;
  }
  if (strstr(e->desc, "720p") != NULL) {
    return 1;
  }
  if (strstr(e->desc, "VGA") != NULL) {
    return 2;
  }
  return e->vero ? 3 : 4;
}



static const char *switch_risoluzione(const struct machine_entry *e) {
  static const char *const motori[] = {"X64SC ", "Std ", "Plus4Emu "};
  const char *p = e->desc;
  const char *sp;
  size_t i;
  for (i = 0; i < 2; i++) {
    sp = strchr(p, ' ');
    if (sp == NULL) {
      return e->desc;
    }
    p = sp + 1;
  }
  for (i = 0; i < sizeof(motori) / sizeof(motori[0]); i++) {
    if (strncmp(p, motori[i], strlen(motori[i])) == 0) {
      return p + strlen(motori[i]);
    }
  }
  return p;
}






static void switch_nome_voce(const struct machine_entry *e, int intero, char *nome, size_t n) {
  const char *r = switch_risoluzione(e);
  const int rango = switch_rango(e);
  const int composita = e->video_out == BMC64_VIDEO_OUT_COMPOSITE;
  if (e->vero && rango == 3 && (composita || !intero)) {
    snprintf(nome, n, "%s %s", strstr(r, "576") != NULL ? "576p" : "480p", composita ? "Composite" : "HDMI");
  } else if (e->vero && rango == 2 && intero) {
    const char *hz = strrchr(r, '@');
    snprintf(nome, n, "VGA%s", hz != NULL ? hz : "");
  } else if (!intero && rango == 0) {
    snprintf(nome, n, "1080p");
  } else if (!intero && rango == 1) {
    snprintf(nome, n, "720p");
  } else if (!intero && rango == 2 && strstr(r, "768") != NULL) {
    snprintf(nome, n, "768p VGA");
  } else if (!intero && rango == 3 && strstr(r, "576") != NULL) {
    snprintf(nome, n, "576p Composite");
  } else if (!intero && rango == 3 && strstr(r, "480") != NULL) {
    snprintf(nome, n, "480p Composite");
  } else if (composita) {
    snprintf(nome, n, "Composite %s", r);
  } else {
    snprintf(nome, n, "%s", r);
  }
}







enum { SW_PAL_VERA, SW_PAL_50, SW_NTSC_VERA, SW_NTSC_60, SW_GRUPPI };

static int switch_gruppo(const struct machine_entry *e) {
  return (e->video_standard == BMC64_VIDEO_STANDARD_NTSC ? SW_NTSC_VERA : SW_PAL_VERA) + (e->custom ? 0 : 1);
}


static void switch_hz(const struct machine_entry *e, char *hz, size_t n) {
  const char *p = strrchr(e->desc, '@');
  size_t i = 0;
  if (p != NULL) {
    for (p++; i + 1 < n && ((*p >= '0' && *p <= '9') || *p == '.'); p++) {
      hz[i++] = *p;
    }
  }
  hz[i] = '\0';
}


static void switch_nome_gruppo(int gruppo, int sola, const char *hz, char *nome, size_t n) {
  const char *standard = gruppo >= SW_NTSC_VERA ? "NTSC" : "PAL";
  if (gruppo == SW_PAL_50 || gruppo == SW_NTSC_60) {
    snprintf(nome, n, "%s %s Hz%s", standard, gruppo == SW_PAL_50 ? "50" : "60", sola ? "" : " (Safety frequency)");
  } else {
    snprintf(nome, n, "%s %s%s(Real frequency)", standard, hz, hz[0] != '\0' ? " Hz " : "");
  }
}





static int switch_voce_elenco(const struct machine_entry *e, const struct machine_entry *head) {
  const int composita = e->video_out == BMC64_VIDEO_OUT_COMPOSITE;
  const char *r = switch_risoluzione(e);
  const struct machine_entry *p;
  if (!switch_voce_visibile(e)) {
    return 0;
  }
  if (e->vero || (!composita && !(e->custom && (strncmp(r, "768x545@", 8) == 0 || strncmp(r, "768x525@", 8) == 0)))) {
    return 1;
  }
  for (p = head; p != NULL; p = p->next) {
    if (p->vero && p->class == e->class && p->variante == e->variante && p->video_standard == e->video_standard &&
        (!composita || p->video_out == BMC64_VIDEO_OUT_COMPOSITE) && switch_voce_visibile(p)) {
      return 0;
    }
  }
  return 1;
}

static void switch_riempi(struct menu_item* holder, int col_timer) {


  static const char *const nomi[SW_CARTELLE] = {"VIC20", "MAX Machine", "C64", "C64DTV", "SCPU64", "C128", "Plus/4", "PET", "MEGA65",
                                                "C64 Ultimate",
                                                "SID Player",
                                                "Radio SID"};
  static const char *const nomi_motore[SW_CARTELLE][2] = {
      {"", ""}, {"", ""}, {"Standard", "Cycle Exact"},
      {"", ""},
      {"", ""}, {"", ""}, {"VICE", "Plus4Emu"}, {"", ""}, {"", ""},
      {"", ""},
      {"", ""},
      {"", ""}};
  struct menu_item *cartella[SW_CARTELLE];
  struct menu_item *dove_gruppo[SW_CARTELLE][2][SW_GRUPPI];
  int voci[SW_CARTELLE];
  int motori[SW_CARTELLE];
  int gruppi[SW_CARTELLE][2];
  char hz[SW_CARTELLE][2][SW_GRUPPI][12];
  int ranghi[SW_CARTELLE][2][SW_GRUPPI][5];
  struct machine_entry* head;
  struct machine_entry* ptr;
  struct menu_item* item;
  char nome[MAX_MENU_STR];
  int f, m, s, r;

  memset(cartella, 0, sizeof(cartella));
  memset(dove_gruppo, 0, sizeof(dove_gruppo));
  memset(voci, 0, sizeof(voci));
  memset(motori, 0, sizeof(motori));
  memset(gruppi, 0, sizeof(gruppi));
  memset(hz, 0, sizeof(hz));
  memset(ranghi, 0, sizeof(ranghi));

  load_machines(&head);


  for (ptr = head; ptr != NULL; ptr = ptr->next) {
    if (!switch_voce_elenco(ptr, head) || (f = switch_cartella(ptr)) < 0) {
      continue;
    }
    m = switch_motore(ptr);
    s = switch_gruppo(ptr);
    voci[f]++;
    motori[f] |= 1 << m;
    gruppi[f][m] |= 1 << s;
    ranghi[f][m][s][switch_rango(ptr)]++;
    if (ptr->vero || hz[f][m][s][0] == '\0') {
      switch_hz(ptr, hz[f][m][s], sizeof(hz[f][m][s]));
    }
  }

  printf("[SWI] %scartelle VIC20 %d, C64 %d, C64DTV %d, SCPU64 %d, C128 %d, Plus/4 %d, PET %d, SID Player %d, Radio SID %d "
         "(a 0 non si mostra)\n",
         circle_get_model() == 3 ? "Pi 3: " : "", voci[SW_VIC20], voci[SW_C64], voci[SW_DTV], voci[SW_SCPU64], voci[SW_C128],
         voci[SW_PLUS4], voci[SW_PET], voci[SW_SID], voci[SW_RADIO]);
  printf("[SWI] cartella MAX Machine %d (a 0 non si mostra)\n", voci[SW_MAX]);
  printf("[SWI] cartella MEGA65 %d (a 0 non si mostra)\n", voci[SW_M65]);
  printf("[SWI] cartella C64 Ultimate %d (a 0 non si mostra)\n", voci[SW_C64U]);


  for (f = 0; f < SW_CARTELLE; f++) {
    if (voci[f] == 0) {
      continue;
    }
    cartella[f] = ui_menu_add_folder(holder, nomi[f]);
    for (m = 0; m < 2; m++) {
      struct menu_item *dove = cartella[f];
      if (!(motori[f] & (1 << m))) {
        continue;
      }
      if (motori[f] == 3) {
        dove = ui_menu_add_folder(cartella[f], nomi_motore[f][m]);
      }
      for (s = 0; s < SW_GRUPPI; s++) {
        if (!(gruppi[f][m] & (1 << s))) {
          continue;
        }
        if (gruppi[f][m] == (1 << s)) {
          dove_gruppo[f][m][s] = dove;
          continue;
        }

        switch_nome_gruppo(s, !(gruppi[f][m] & (1 << (s ^ 1))), hz[f][m][s], nome, sizeof(nome));
        dove_gruppo[f][m][s] = ui_menu_add_folder(dove, nome);
      }
    }
  }


  for (r = 0; r < 5; r++) {
    for (ptr = head; ptr != NULL; ptr = ptr->next) {
      if (!switch_voce_elenco(ptr, head) || (f = switch_cartella(ptr)) < 0 || switch_rango(ptr) != r) {
        continue;
      }
      m = switch_motore(ptr);
      s = switch_gruppo(ptr);
      if (dove_gruppo[f][m][s] == NULL) {
        continue;
      }
      switch_nome_voce(ptr, ranghi[f][m][s][r] > 1, nome, sizeof(nome));
      item = ui_menu_add_button(MENU_SWITCH_MACHINE, dove_gruppo[f][m][s], nome);
      if (item) {
        item->value = ptr->id;
      }
    }
  }

  free_machines(head);

  if (!col_timer) {
    return;
  }





  ui_menu_add_divider(holder);
  switch_timer_item = ui_menu_add_toggle(MENU_SWITCH_TIMER, holder,
                                         "Safety timer (15s)",
                                         vidtrial_timer_on());
}














#define FAVM_FILE "/favmachines.txt"



#define FAVM_MAX 64
#define FAVM_SCRITTO2(x) #x
#define FAVM_SCRITTO(x) FAVM_SCRITTO2(x)
#define FAVM_NOME 33
#define FAVM_CHIAVE 96

static char favm_nomi[FAVM_MAX][FAVM_NOME];
static char favm_chiavi[FAVM_MAX][FAVM_CHIAVE];
static int favm_n = -1;
static int favm_scelta = -1;
static struct menu_item *favm_campo = NULL;

static void favm_chiave_di(const struct machine_entry *e, char *k, size_t n) {
  snprintf(k, n, "%d|%d|%s", (int)e->class, e->variante, e->desc);
}



static int favm_e_la_voce(const struct machine_entry *e, const char *chiave) {
  char k[FAVM_CHIAVE];
  struct machine_entry altra;
  const char *uscita;
  favm_chiave_di(e, k, sizeof(k));
  if (strcmp(k, chiave) == 0) {
    return 1;
  }
  uscita = strchr(e->desc, ' ');
  if (!e->vero || switch_rango(e) != 3 || uscita == NULL || strchr(uscita + 1, ' ') == NULL) {
    return 0;
  }
  altra = *e;
  snprintf(altra.desc, sizeof(altra.desc), "%.*s %s%s", (int)(uscita - e->desc), e->desc,
           e->video_out == BMC64_VIDEO_OUT_COMPOSITE ? "HDMI" : "Composite", strchr(uscita + 1, ' '));
  favm_chiave_di(&altra, k, sizeof(k));
  return strcmp(k, chiave) == 0;
}



static void favm_nome_di(const struct machine_entry *e, char *nome, size_t n) {


  static const char *const cartelle[SW_CARTELLE] = {"VIC20", "MAX Machine", "C64", "C64DTV", "SCPU64", "C128", "Plus/4", "PET", "MEGA65",
                                                   "C64 Ultimate",
                                                   "SID Player",
                                                   "Radio SID"};
  char voce[MAX_MENU_STR];
  const int f = switch_cartella(e);
  const char *motore = "";
  if (e->class == BMC64_MACHINE_CLASS_C64 && e->variante == 1) {
    motore = " Std";
  } else if (e->class == BMC64_MACHINE_CLASS_PLUS4EMU) {
    motore = " Plus4Emu";
  }
  switch_nome_voce(e, 1, voce, sizeof(voce));
  snprintf(nome, n, "%s%s %s %s", f >= 0 ? cartelle[f] : e->class == BMC64_MACHINE_CLASS_SCPU64 ? "SuperCPU 64" : "?", motore,
           e->video_standard == BMC64_VIDEO_STANDARD_NTSC ? "NTSC" : "PAL", voce);
}

static void favm_leggi(void) {
  char riga[FAVM_NOME + FAVM_CHIAVE + 8];
  FILE *fp;
  favm_n = 0;
  fp = fopen(FAVM_FILE, "r");
  if (fp == NULL) {
    return;
  }
  while (favm_n < FAVM_MAX && fgets(riga, sizeof(riga), fp) != NULL) {
    char *tab;
    riga[strcspn(riga, "\r\n")] = '\0';
    tab = strchr(riga, '\t');
    if (tab == NULL || tab == riga || tab[1] == '\0') {
      continue;
    }
    *tab = '\0';
    snprintf(favm_nomi[favm_n], FAVM_NOME, "%s", riga);
    snprintf(favm_chiavi[favm_n], FAVM_CHIAVE, "%s", tab + 1);
    favm_n++;
  }
  fclose(fp);
}

static int favm_scrivi(void) {
  FILE *fp = fopen(FAVM_FILE, "w");
  int i;
  if (fp == NULL) {
    return -1;
  }
  for (i = 0; i < favm_n; i++) {
    fprintf(fp, "%s\t%s\n", favm_nomi[i], favm_chiavi[i]);
  }
  return fclose(fp) == 0 ? 0 : -1;
}


static int favm_aggiungi_voce(const struct machine_entry *e) {
  char k[FAVM_CHIAVE];
  int i;
  if (favm_n < 0) {
    favm_leggi();
  }
  favm_chiave_di(e, k, sizeof(k));
  for (i = 0; i < favm_n; i++) {
    if (favm_e_la_voce(e, favm_chiavi[i])) {
      return 1;
    }
  }
  if (favm_n >= FAVM_MAX) {
    return -1;
  }
  favm_nome_di(e, favm_nomi[favm_n], FAVM_NOME);
  snprintf(favm_chiavi[favm_n], FAVM_CHIAVE, "%s", k);
  favm_n++;
  if (favm_scrivi() != 0) {
    favm_n--;
    return -2;
  }



  return 0;
}


static int favm_aggiungi_id_r(int id) {
  struct machine_entry *head = NULL;
  struct machine_entry *p;
  int r = -3;
  load_machines(&head);
  for (p = head; p != NULL; p = p->next) {
    if (p->id == id) {
      r = favm_aggiungi_voce(p);
      break;
    }
  }
  free_machines(head);
  return r;
}

static void favm_avviso(int r) {
  overlay_avviso(r == 0    ? "ADDED TO FAVOURITE MACHINES"
                 : r == 1  ? "ALREADY IN FAVOURITE MACHINES"
                 : r == -1 ? "FAVOURITE MACHINES FULL (" FAVM_SCRITTO(FAVM_MAX) ")"
                 : r == -2 ? "CANNOT WRITE FAVOURITE MACHINES"
                           : "MACHINE NOT IN THE SWITCH LIST");
}


static int favm_rinomina_i(int i, const char *nuovo) {
  char nome[FAVM_NOME];
  char *a;
  char *z;
  if (favm_n < 0 || i < 0 || i >= favm_n || nuovo == NULL) {
    return -1;
  }
  snprintf(nome, sizeof(nome), "%s", nuovo);
  a = nome;
  while (*a == ' ') {
    a++;
  }
  z = a + strlen(a);
  while (z > a && z[-1] == ' ') {
    *--z = '\0';
  }
  if (*a == '\0' || strchr(a, '\t') != NULL) {
    return -1;
  }
  snprintf(favm_nomi[i], FAVM_NOME, "%s", a);
  return favm_scrivi() == 0 ? 0 : -2;
}


static void favm_ridisegna(int livelli) {
  int i;
  for (i = 0; i < livelli; i++) {
    ui_pop_menu();
  }
  favm_mostra();
}

static void favm_mostra(void) {
  struct menu_item *root = ui_push_menu(-1, -1);
  struct menu_item *v;
  int i;
  if (root == NULL) {
    return;
  }
  if (favm_n < 0) {
    favm_leggi();
  }
  if (favm_n == 0) {
    v = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "No favourite machines yet.");
    if (v != NULL) {
      v->disabled = 1;
    }
  }
  for (i = 0; i < favm_n; i++) {
    v = ui_menu_add_button(MENU_FAVM_VOCE, root, favm_nomi[i]);
    if (v != NULL) {
      v->value = i;
    }
  }
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_FAVM_ADESSO, root, "Add current machine");
  ui_menu_add_button(MENU_FAVM_LISTA, root, "Add from Switch list...");
  ui_select_first_interactive_item();



}

static void favm_aggiungi_adesso(void) {
  const int id = switch_voce_attuale();
  const int r = id >= 0 ? favm_aggiungi_id_r(id) : -3;
  favm_ridisegna(1);
  favm_avviso(r);
}

static void favm_mostra_switch(void) {
  struct menu_item *root = ui_push_menu(-1, -1);
  struct machine_entry *head = NULL;
  struct machine_entry *p;
  char nome[MAX_MENU_STR];
  int f;
  int n = 0;
  if (root == NULL) {
    return;
  }
  load_machines(&head);

  for (f = 0; f < SW_CARTELLE; f++) {
    for (p = head; p != NULL; p = p->next) {
      struct menu_item *b;
      if (!switch_voce_elenco(p, head) || switch_cartella(p) != f) {
        continue;
      }
      favm_nome_di(p, nome, sizeof(nome));
      b = ui_menu_add_button(MENU_FAVM_DALLA_LISTA, root, nome);
      if (b != NULL) {
        b->value = p->id;
        n++;
      }
    }
  }
  free_machines(head);
  if (n == 0) {
    struct menu_item *v = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "The Switch list is empty.");
    if (v != NULL) {
      v->disabled = 1;
    }
  }
  ui_select_first_interactive_item();
}

static void favm_aggiungi_id(int id) {
  const int r = favm_aggiungi_id_r(id);
  favm_ridisegna(2);
  favm_avviso(r);
}

static void favm_mostra_azioni(int i) {
  struct menu_item *root;
  struct menu_item *v;
  if (favm_n < 0 || i < 0 || i >= favm_n) {
    return;
  }
  favm_scelta = i;
  root = ui_push_menu(36, 7);
  if (root == NULL) {
    return;
  }
  v = ui_menu_add_button(MENU_ID_DO_NOTHING, root, favm_nomi[i]);
  if (v != NULL) {
    v->disabled = 1;
  }
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_FAVM_CAMBIA, root, "Switch to this machine");
  ui_menu_add_button(MENU_FAVM_RINOMINA, root, "Rename");
  if (i > 0) {
    ui_menu_add_button(MENU_FAVM_SU, root, "Move up");
  }
  ui_menu_add_button(MENU_FAVM_TOGLI, root, "Remove");
  ui_select_first_interactive_item();
}

static void favm_cambia(void) {
  struct machine_entry *head = NULL;
  struct machine_entry *p;
  int id = -1;
  if (favm_n < 0 || favm_scelta < 0 || favm_scelta >= favm_n) {
    return;
  }
  load_machines(&head);
  for (p = head; p != NULL; p = p->next) {


    if (switch_voce_visibile(p) && favm_e_la_voce(p, favm_chiavi[favm_scelta]) &&
        (p->class == BMC64_MACHINE_CLASS_SCPU64 || switch_cartella(p) >= 0)) {
      id = p->id;
      break;
    }
  }
  free_machines(head);



  if (id < 0) {
    ui_error("This machine is not in the Switch list any more");
    return;
  }
  ui_confirm_wrapped("Reboot?", SWITCH_MSG, id, MENU_SWITCH_MACHINE);
}

static void favm_rinomina_chiuso(struct menu_item *vecchia, struct menu_item *nuova) {
  (void)vecchia;
  (void)nuova;
  favm_campo = NULL;
}

static void favm_mostra_rinomina(void) {
  struct menu_item *root;
  struct menu_item *riga;
  if (favm_n < 0 || favm_scelta < 0 || favm_scelta >= favm_n) {
    return;
  }
  root = ui_push_menu(36, 7);
  if (root == NULL) {
    return;
  }
  root->on_popped_off = favm_rinomina_chiuso;
  riga = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "Rename favourite machine");
  if (riga != NULL) {
    riga->disabled = 1;
  }
  ui_menu_add_divider(root);
  favm_campo = ui_menu_add_text_field_limit(MENU_FAVM_NOME, root, "Name", favm_nomi[favm_scelta], FAVM_NOME - 1);
  if (favm_campo != NULL) {
    favm_campo->textfield_gap = 3;
  }
  ui_menu_add_button(MENU_FAVM_NOME_OK, root, "Rename");
  ui_menu_add_button(MENU_FAVM_NOME_ANNULLA, root, "Cancel");
  ui_select_first_interactive_item();
}

static void favm_rinomina_applica(void) {
  int r;
  if (favm_campo == NULL) {
    return;
  }
  r = favm_rinomina_i(favm_scelta, favm_campo->str_value);
  if (r == -1) {
    ui_error("The name cannot be empty");
    return;
  }
  favm_ridisegna(3);
  overlay_avviso(r == 0 ? "FAVOURITE MACHINE RENAMED" : "CANNOT WRITE FAVOURITE MACHINES");
}

static void favm_su(void) {
  char nome[FAVM_NOME];
  char chiave[FAVM_CHIAVE];
  const int i = favm_scelta;
  if (favm_n < 0 || i <= 0 || i >= favm_n) {
    return;
  }
  memcpy(nome, favm_nomi[i - 1], FAVM_NOME);
  memcpy(chiave, favm_chiavi[i - 1], FAVM_CHIAVE);
  memcpy(favm_nomi[i - 1], favm_nomi[i], FAVM_NOME);
  memcpy(favm_chiavi[i - 1], favm_chiavi[i], FAVM_CHIAVE);
  memcpy(favm_nomi[i], nome, FAVM_NOME);
  memcpy(favm_chiavi[i], chiave, FAVM_CHIAVE);
  favm_scelta = i - 1;
  if (favm_scrivi() != 0) {
    overlay_avviso("CANNOT WRITE FAVOURITE MACHINES");
  }
  favm_ridisegna(2);
}

static void favm_togli(void) {
  const int i = favm_scelta;
  int j;
  if (favm_n < 0 || i < 0 || i >= favm_n) {
    return;
  }
  for (j = i; j + 1 < favm_n; j++) {
    memcpy(favm_nomi[j], favm_nomi[j + 1], FAVM_NOME);
    memcpy(favm_chiavi[j], favm_chiavi[j + 1], FAVM_CHIAVE);
  }
  favm_n--;
  favm_scelta = -1;
  favm_ridisegna(2);
  overlay_avviso(favm_scrivi() == 0 ? "REMOVED FROM FAVOURITE MACHINES" : "CANNOT WRITE FAVOURITE MACHINES");
}



static void tasto_apre_macchine_preferite(void) {
  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    if (ui_enabled) {
      favm_mostra();
    }
    return;
  }
  ui_pop_all_and_toggle();
  favm_mostra();
  ui_esc_chiude_tutto = 1;



}










































































static void menu_build_machine_switch(struct menu_item* parent) {
  struct menu_item* holder = ui_menu_add_folder(parent, "Switch");
  switch_riempi(holder, 1);
}

struct menu_item* add_joyport_options(struct menu_item* parent, int port) {
  int menu_id;
  switch (port) {
     case 1:
       menu_id = MENU_JOYSTICK_PORT_1;
       break;
     case 2:
       menu_id = MENU_JOYSTICK_PORT_2;
       break;
     case 3:
       menu_id = MENU_JOYSTICK_PORT_3;
       break;
     case 4:
       menu_id = MENU_JOYSTICK_PORT_4;
       break;
     default:
       assert(port >= 5 && port <= MAX_JOY_PORTS);
       menu_id = MENU_JOYSTICK_PORT_5 + port - 5;
       break;
  }

  struct menu_item* child = ui_menu_add_multiple_choice(
      menu_id, parent, "");
  snprintf(child->name, MAX_MENU_STR, "Port %d", port);
  child->num_choices = 16;
  child->value = 0;
  strcpy(child->choices[0], "None");
  child->choice_ints[0] = JOYDEV_NONE;
  strcpy(child->choices[1], "USB Gamepad 1");
  child->choice_ints[1] = JOYDEV_USB_0;
  strcpy(child->choices[2], "USB Gamepad 2");
  child->choice_ints[2] = JOYDEV_USB_1;
  strcpy(child->choices[3], "GPIO Bank 1");
  child->choice_ints[3] = JOYDEV_GPIO_0;
  strcpy(child->choices[4], "GPIO Bank 2");
  child->choice_ints[4] = JOYDEV_GPIO_1;
  strcpy(child->choices[5], "CURS + SPACE");
  child->choice_ints[5] = JOYDEV_CURS_SP;
  strcpy(child->choices[6], "NUMPAD 64825");
  child->choice_ints[6] = JOYDEV_NUMS_1;
  strcpy(child->choices[7], "NUMPAD 17930");
  child->choice_ints[7] = JOYDEV_NUMS_2;
  strcpy(child->choices[8], "CURS + LCTRL");
  child->choice_ints[8] = JOYDEV_CURS_LC;

  strcpy(child->choices[9], "USB Mouse");
  child->choice_ints[9] = JOYDEV_MOUSE;
  strcpy(child->choices[10], "Custom Keyset 1");
  child->choice_ints[10] = JOYDEV_KEYSET1;
  strcpy(child->choices[11], "Custom Keyset 2");
  child->choice_ints[11] = JOYDEV_KEYSET2;
  strcpy(child->choices[12], "USB Gamepad 3");
  child->choice_ints[12] = JOYDEV_USB_2;
  strcpy(child->choices[13], "USB Gamepad 4");
  child->choice_ints[13] = JOYDEV_USB_3;






  strcpy(child->choices[14], "USB Mouse (MicroMys)");
  child->choice_ints[14] = JOYDEV_MOUSE_MICROMYS;



  strcpy(child->choices[15], "USB Spinner (Paddle)");
  child->choice_ints[15] = JOYDEV_SPINNER;



  if ((emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU && !emux_mega65) ||
      emux_machine_class == BMC64_MACHINE_CLASS_C64DTV || port > 2) {
     child->choice_disabled[9] = 1;
     child->choice_disabled[14] = 1;
  }
  if ((emux_machine_class != BMC64_MACHINE_CLASS_C64 &&
       emux_machine_class != BMC64_MACHINE_CLASS_C128 &&
       emux_machine_class != BMC64_MACHINE_CLASS_VIC20 && !emux_mega65) || port > 2) {
     child->choice_disabled[15] = 1;
  }
  return child;
}



static void menu_update_geometry_lines(void) {
  if (meter_geo_item == NULL || meter_geo2_item == NULL ||
      meter_geo3_item == NULL) {
    return;
  }
  snprintf(meter_geo_item->name, MAX_MENU_STR, "disp %ux%u ask %ux%u",
           raspi_disp_w, raspi_disp_h, raspi_fb_ask_w, raspi_fb_ask_h);
  snprintf(meter_geo2_item->name, MAX_MENU_STR,
           "got %ux%u d%u pg%u b%u kms%d v3d%d",
           raspi_fb_got_w, raspi_fb_got_h, raspi_fb_displays,
           raspi_fb_pages, raspi_fb_bpp,
           fbl_stato_scalatore(), fbl_stato_v3d());




  int dpx, dpy, fbw, fbh, sw, sh, dw, dh;
  circle_get_fbl_dimensions(FB_LAYER_VIC, &dpx, &dpy, &fbw, &fbh,
                            &sw, &sh, &dw, &dh);
  snprintf(meter_geo3_item->name, MAX_MENU_STR,
           "src %dx%d dst %dx%d h%d v%d",
           sw, sh, dw, dh,
           h_stretch_item[VIC_INDEX] ? h_stretch_item[VIC_INDEX]->value : 0,
           v_stretch_item[VIC_INDEX] ? v_stretch_item[VIC_INDEX]->value : 0);
}

static void menu_update_sound_lines(void) {
  static const char *dev_name[] = { "none", "vchiq", "hdmi", "usb" };

  if (meter_snd_item == NULL || meter_snd2_item == NULL) {
    return;
  }
  snprintf(meter_snd_item->name, MAX_MENU_STR, "snd %s play %d re %d/%u",
           dev_name[raspi_snd_dev < 4 ? raspi_snd_dev : 0], raspi_snd_play,
           raspi_snd_restart, raspi_snd_restarts);
  snprintf(meter_snd2_item->name, MAX_MENU_STR, "snd wr %lu sp %d",
           raspi_snd_written, raspi_snd_space);
}






int menu_active_display_is_vdc(void) {
  if (active_display_item == NULL) {
    return 0;
  }



  if (active_display_item->value == MENU_ACTIVE_DISPLAY_DUE_HDMI) {
    return c40_80_column_item != NULL && c40_80_column_item->value == 0;
  }
  return active_display_item->value == MENU_ACTIVE_DISPLAY_VDC;
}

void menu_update_meter(void) {
  menu_update_sound_lines();
  menu_update_geometry_lines();
}



static const char *overclock_label(int level) {
  static char buf[MAX_MENU_STR];
  static char what[8];
  int stock = overclock_stock_mhz();
  int pct = oc_livello_pct(level);
  if (pct == 0) {
    strcpy(what, "Stock");
  } else {
    snprintf(what, sizeof(what), "%+d%%", pct);
  }
  snprintf(buf, sizeof(buf), "Now: %s (%d MHz)", what,
           stock + (stock * pct) / 100);
  return buf;
}


int oc_cpu_livello_max(int pi_model);




void show_overclock_menu(void) {





  const int piu = oc_cpu_livello_max(circle_get_model()) - 2;
  const int riga_sdram = circle_get_model() == 3 && sdramclock_current() > 0;
  struct menu_item *root = ui_push_menu(20, 10 + piu + riga_sdram);
  ui_menu_add_read_only_heading(root, "CPU Clock");
  ui_menu_add_read_only_heading(root, overclock_label(overclock_current()));
  if (riga_sdram) {
    ui_menu_add_read_only_heading(root, "UC: SDRAM to Stock");
  }
  ui_menu_add_divider(root);
  ui_menu_add_button_with_value(MENU_OVERCLOCK, root, "-20%", -2, " ", " ");
  ui_menu_add_button_with_value(MENU_OVERCLOCK, root, "-10%", -1, " ", " ");
  ui_menu_add_button_with_value(MENU_OVERCLOCK, root, "Stock", 0, " ", " ");
  ui_menu_add_button_with_value(MENU_OVERCLOCK, root, "+10%",  1, " ", " ");


  if (circle_get_model() != 3) {
    ui_menu_add_button_with_value(MENU_OVERCLOCK, root, "+20%",  2, " ", " ");
  }
  if (piu > 0) {
    ui_menu_add_button_with_value(MENU_OVERCLOCK, root, "+25%",  3, " ", " ");
  }
  if (piu > 1) {
    ui_menu_add_button_with_value(MENU_OVERCLOCK, root, "+30%",  4, " ", " ");
  }
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_CONFIRM_CANCEL, root, "Cancel");
}






void show_gpuclock_menu(void) {
  static char riga1[MAX_MENU_STR], riga2[MAX_MENU_STR], riga3[MAX_MENU_STR];
  const int level = gpuclock_current();
  const int pct = oc_livello_pct(level);
  const int piu = oc_livello_max(circle_get_model()) - 2;
  unsigned core, v3d, core_fw, v3d_fw;
  gpuclock_di_serie(circle_get_model(), &core, &v3d);
  core_fw = circle_gpu_mhz(0, 1);
  v3d_fw = circle_gpu_mhz(1, 1);
  if (core_fw == 0) core_fw = core + (core * pct) / 100;
  if (v3d_fw == 0) v3d_fw = v3d + (v3d * pct) / 100;
  if (pct == 0) {
    snprintf(riga1, sizeof(riga1), "Now: Stock");
  } else {
    snprintf(riga1, sizeof(riga1), "Now: %+d%%", pct);
  }
  snprintf(riga2, sizeof(riga2), "Core: %u MHz", core_fw);
  snprintf(riga3, sizeof(riga3), "V3D: %u MHz", v3d_fw);
  struct menu_item *root = ui_push_menu(20, 12 + piu);
  ui_menu_add_read_only_heading(root, "GPU Clock");
  ui_menu_add_read_only_heading(root, riga1);
  ui_menu_add_read_only_heading(root, riga2);
  ui_menu_add_read_only_heading(root, riga3);
  ui_menu_add_divider(root);








  ui_menu_add_button_with_value(MENU_GPUCLOCK, root, "Stock", 0, " ", " ");
  ui_menu_add_button_with_value(MENU_GPUCLOCK, root, "+10%",  1, " ", " ");
  ui_menu_add_button_with_value(MENU_GPUCLOCK, root, "+20%",  2, " ", " ");


  if (piu > 0) {
    ui_menu_add_button_with_value(MENU_GPUCLOCK, root, "+25%",  3, " ", " ");
    ui_menu_add_button_with_value(MENU_GPUCLOCK, root, "+30%",  4, " ", " ");
  }
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_CONFIRM_CANCEL, root, "Cancel");
}








void show_sdramclock_menu(void) {
  static char riga1[MAX_MENU_STR];
  const int level = sdramclock_current();
  const int stock = sdramclock_di_serie();
  const int pct = level * 10;
  const int cpu_sotto = overclock_current() < 0;
  if (pct == 0) {
    snprintf(riga1, sizeof(riga1), "Now: Stock (%d MHz)", stock);
  } else {
    snprintf(riga1, sizeof(riga1), "Now: %+d%% (%d MHz)", pct,
             stock + (stock * pct) / 100);
  }
  struct menu_item *root = ui_push_menu(20, 9 + cpu_sotto);
  ui_menu_add_read_only_heading(root, "SDRAM Clock");
  ui_menu_add_read_only_heading(root, riga1);
  if (cpu_sotto) {
    ui_menu_add_read_only_heading(root, "CPU UC: no +10%");
  }
  ui_menu_add_divider(root);
  ui_menu_add_button_with_value(MENU_SDRAMCLOCK, root, "-10%", -1, " ", " ");
  ui_menu_add_button_with_value(MENU_SDRAMCLOCK, root, "Stock", 0, " ", " ");
  struct menu_item *su =
      ui_menu_add_button_with_value(MENU_SDRAMCLOCK, root, "+10%",  1, " ", " ");
  if (cpu_sotto) {
    su->disabled = 1;
  }
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_CONFIRM_CANCEL, root, "Cancel");
}








static void ocx_scelte(struct menu_item *it, int da, int a, int passo,
                       int attuale, const char *formato) {
  int n = 0;
  it->value = 0;
  strcpy(it->choices[n], "Auto");
  it->choice_ints[n++] = OCX_AUTO;
  for (int x = da; x <= a && n < MAX_CHOICES; x += passo) {
    snprintf(it->choices[n], MAX_MENU_STR, formato, x);
    it->choice_ints[n] = x;
    if (x == attuale) {
      it->value = n;
    }
    n++;
  }
  it->num_choices = n;
}

void show_ocx_menu(void) {
  struct ocx_valori v;
  int cmin, cmax, vmin, vmax;
  const int modello = circle_get_model();
  const int cpu = overclock_current();
  ocx_current(&v);
  ocx_limiti(modello, &cmin, &cmax, &vmin, &vmax);
  struct menu_item *root = ui_push_menu(-1, -1);
  ui_menu_add_read_only_heading(root, "Overclocking");
  if (cpu > 0) {
    ui_menu_add_read_only_heading(root, "Voltage: set by CPU Clock");
  } else if (cpu < 0) {
    ui_menu_add_read_only_heading(root, "CPU below Stock: no voltage up");
  }
  ui_menu_add_divider(root);
  ocx_volt_item = ui_menu_add_multiple_choice(MENU_OCX_VOLT, root,
                                              "Voltage Offset");
  ocx_scelte(ocx_volt_item, -100, 100, 5, v.volt, "%+d mV");
  for (int i = 1; i < ocx_volt_item->num_choices; i++) {
    if (cpu > 0 || (cpu < 0 && ocx_volt_item->choice_ints[i] > 0)) {
      ocx_volt_item->choice_disabled[i] = 1;
    }
  }
  ocx_temp_item = ui_menu_add_multiple_choice(MENU_OCX_TEMP, root,
                                              "Temperature Limit");
  ocx_scelte(ocx_temp_item, 60, 85, 1, v.temp, "%d C");
  ocx_core_item = ui_menu_add_multiple_choice(MENU_OCX_CORE, root,
                                              "Core Clock");
  ocx_scelte(ocx_core_item, cmin, cmax, 10, v.core, "%d MHz");
  ocx_v3d_item = ui_menu_add_multiple_choice(MENU_OCX_V3D, root,
                                             "V3D Clock");
  ocx_scelte(ocx_v3d_item, vmin, vmax, 10, v.v3d, "%d MHz");
  ui_menu_add_divider(root);
  ui_menu_add_button(MENU_OCX_RESTORE, root, "Restore Defaults");
  ui_menu_add_button(MENU_OCX_APPLY, root, "Apply & Reboot");
  ui_menu_add_button(MENU_CONFIRM_CANCEL, root, "Cancel");
}




































































































































//





int menu_get_drive_flush(void) {
  return drive_flush_item != NULL ? drive_flush_item->value
                                  : DRIVE_FLUSH_ON_DETACH;
}

void menu_vidtrial_start(void) {
  if (vidtrial_armed || !vidtrial_pending()) {
    return;
  }






  if (sid_macchina) {
    vidtrial_accept();
    passo_nota("prova del modo video: nel lettore di SID non c'e', segno tolto");
    return;
  }
  vidtrial_armed = 1;
  vidtrial_deadline = circle_get_ticks() + VIDTRIAL_SECONDS * 1000000UL;
  overlay_statusbar_enable();
}











static volatile int vidtrial_tenuta = 0;
void menu_vidtrial_keep(void) {
  if (!vidtrial_armed) {
    return;
  }
  vidtrial_armed = 0;
  vidtrial_tenuta = 1;
}


int menu_vidtrial_left(void) {
  if (!vidtrial_armed) {
    return -1;
  }
  long us = (long)(vidtrial_deadline - circle_get_ticks());
  if (us < 0) {
    return 0;
  }
  return (int)(us / 1000000L);
}














#define MENU_STANDARD_AL_VOLO 25901
extern int emux_standard_al_volo(void) __attribute__((weak));
extern int emux_cambia_standard(int ntsc, int hz_quadro, int cambia_schermo) __attribute__((weak));
extern int circle_hz_schermo(int *e_avvio) __attribute__((weak));
extern int circle_hz_gemello(int hz) __attribute__((weak));
extern int circle_machine_timing_avvio(void) __attribute__((weak));
extern int switch_standard_gemello(int ntsc);
extern int switch_standard_scrivi(int id, int prova);


extern int emux_standard_su_questo_modello(void) __attribute__((weak));

static int standard_qui(void) {
  return emux_standard_su_questo_modello == NULL || emux_standard_su_questo_modello();
}

static struct menu_item *standard_item = NULL;
static int std_stato = 0;
static int std_ntsc_prima = 0;
static int std_schermo = 0;
static int std_vero = 0;
static int std_id_gemello = -1;
static int std_dal_lettore = 0;
static int vidtrial_dal_vivo = 0;

static int standard_ntsc_ora(void) {
  return geo_std();
}

static int std_timing_ntsc(int t) {
  return t == MACHINE_TIMING_NTSC_HDMI || t == MACHINE_TIMING_NTSC_COMPOSITE || t == MACHINE_TIMING_NTSC_CUSTOM_HDMI ||
         t == MACHINE_TIMING_NTSC_DPI || t == MACHINE_TIMING_NTSC_CUSTOM_DPI;
}





static int std_tempi_veri(void) {
  const int t = circle_machine_timing_avvio != NULL ? circle_machine_timing_avvio() : circle_get_machine_timing();
  return t == MACHINE_TIMING_PAL_CUSTOM_HDMI || t == MACHINE_TIMING_NTSC_CUSTOM_HDMI || t == MACHINE_TIMING_PAL_CUSTOM_DPI ||
         t == MACHINE_TIMING_NTSC_CUSTOM_DPI;
}


static int standard_hz_quadro(int ntsc, int schermo) {
  int avvio = 1;
  int hz = circle_hz_schermo != NULL ? circle_hz_schermo(&avvio) : 0;
  if (schermo) {
    hz = std_vero ? -2 : (ntsc ? 60 : 50);
    avvio = !avvio;
  }
  if (avvio && circle_machine_timing_avvio != NULL && ntsc == std_timing_ntsc(circle_machine_timing_avvio())) {
    hz = -1;
  }
  return hz;
}


static int standard_arma_dentro(int ntsc, int schermo) {
  if (emux_cambia_standard == NULL) {
    return -1;
  }
  return emux_cambia_standard(ntsc, standard_hz_quadro(ntsc, schermo), schermo);
}









static int std_traccia_n = 0;

static void std_traccia(const char *chi, const char *verso, const char *esito) {
  char r[160];
  int avvio = 1;
  const int hz = circle_hz_schermo != NULL ? circle_hz_schermo(&avvio) : 0;
  snprintf(r, sizeof(r), "System Mode, %lu s: %s%s%s%s%s; schermo %d Hz%s, macchina %s, stato %d, conto %d",
           (unsigned long)(circle_get_ticks() / 1000000UL), chi, verso[0] != '\0' ? " -> " : "", verso,
           esito[0] != '\0' ? ", " : "", esito, hz, avvio ? " (il modo dell'avvio)" : "", standard_ntsc_ora() ? "NTSC" : "PAL",
           std_stato, menu_vidtrial_left());
  std_traccia_n++;
  printf("[423] %s\n", r);
  passo_nota(r);
}


static int standard_arma(int ntsc, int schermo, const char *chi) {
  int e;
  geo_composito_ricorda();
  e = standard_arma_dentro(ntsc, schermo);
  std_traccia(chi, ntsc ? "NTSC" : "PAL", e == 0 ? "armato" : "rifiutato");
  return e;
}





int menu_standard_da_sola(int ntsc, int *hz);
int menu_standard_da_sola(int ntsc, int *hz) {
  int g;
  if (std_stato != 0 || vidtrial_armed || vidtrial_tenuta || ntsc == standard_ntsc_ora()) {
    return -1;
  }
  g = circle_hz_gemello != NULL ? circle_hz_gemello(ntsc ? 60 : 50) : 1;
  if (g != 0 && g != 3) {
    return 0;
  }
  std_vero = g == 3 && std_tempi_veri();
  geo_composito_ricorda();
  switch_standard_gemello(ntsc);
  *hz = standard_hz_quadro(ntsc, 1);
  std_traccia("dalla macchina", ntsc ? "NTSC" : "PAL", "");
  return 1;
}


void menu_standard_nel_menu(int aperto) {
  if (std_traccia_n == 0) {
    return;
  }
  std_traccia(aperto ? "menu aperto" : "menu chiuso", "", "");
}


static void standard_avviso(const char *testo) {
  overlay_avviso(testo);
  if (ui_lettore_sid_a_schermo()) {
    ui_lettore_sid_avviso_lungo(testo);
  }
}


static void standard_scrivi_file(int prova) {
  int esito;
  if (std_id_gemello < 0) {
    standard_avviso("SYSTEM MODE UNTIL RESTART");
    printf("[403] lo Switch non ha la voce del modo nuovo: lo standard resta fino al riavvio\n");
    return;
  }
  esito = switch_standard_scrivi(std_id_gemello, prova);
  standard_avviso(esito == 0 ? "SYSTEM MODE SAVED" : "SYSTEM MODE NOT SAVED");
  printf("[403] i file dello Switch della voce %d%s: esito %d\n", std_id_gemello, prova ? ", con la prova" : "", esito);
}



static int standard_chiedi(int ntsc, int dal_menu) {
  int g;
  if (std_stato != 0 || vidtrial_armed || emux_standard_al_volo == NULL || !emux_standard_al_volo()) {
    if (dal_menu) {
      ui_error("System Mode: a change is in progress");
    } else {
      standard_avviso("SYSTEM MODE: CHANGE IN PROGRESS");
    }
    return -1;
  }
  if (ntsc == standard_ntsc_ora()) {
    return 0;
  }
  g = circle_hz_gemello != NULL ? circle_hz_gemello(ntsc ? 60 : 50) : 1;
  std_ntsc_prima = standard_ntsc_ora();
  std_schermo = g == 0 || g == 3;
  std_vero = g == 3 && std_tempi_veri();
  std_id_gemello = switch_standard_gemello(ntsc);
  if (standard_arma(ntsc, std_schermo, dal_menu ? "dalla voce" : "da ALT+H") != 0) {
    if (dal_menu) {
      ui_error("System Mode cannot change now");
    } else {
      standard_avviso("SYSTEM MODE CANNOT CHANGE NOW");
    }
    return -1;
  }
  std_stato = 1;
  printf("[403] System Mode %s: schermo %s, voce dello Switch %d%s\n", ntsc ? "NTSC" : "PAL",
         std_schermo ? (std_vero ? "col gemello vero" : "col gemello") : (g == 2 ? "gia' a quegli Hz" : "che resta"), std_id_gemello, dal_menu ? "" : " (ALT+H)");
  return 1;
}

static void standard_cambiato(struct menu_item *item) {
  const int ntsc = item->value == 1 ? 1 : 0;
  const int r = standard_chiedi(ntsc, 1);
  if (r < 0) {
    item->value = standard_ntsc_ora();
    return;
  }
  if (r > 0) {
    ui_pop_all_and_toggle();
  }
}

static void standard_voce(struct menu_item *parent) {
  standard_item = NULL;
  if (parent == NULL || emux_standard_al_volo == NULL || !emux_standard_al_volo()) {
    return;
  }
  standard_item = ui_menu_add_multiple_choice(MENU_STANDARD_AL_VOLO, parent, "System Mode");
  standard_item->num_choices = 2;
  strcpy(standard_item->choices[0], "PAL 50 Hz");
  strcpy(standard_item->choices[1], "NTSC 60 Hz");
  standard_item->choice_ints[0] = 0;
  standard_item->choice_ints[1] = 1;
  standard_item->value = standard_ntsc_ora();
  standard_item->on_value_changed = standard_cambiato;
  standard_item->disabled = !standard_qui();
}


static int standard_c_e(void) {
  return standard_item != NULL;
}



void menu_standard_modello_cambiato(void);
void menu_standard_modello_cambiato(void) {
  if (standard_item != NULL) {
    standard_item->disabled = !standard_qui();
    standard_item->value = standard_ntsc_ora();
  }
}








static void standard_chiudi_tenuta(void) {
  if (vidtrial_tenuta) {
    vidtrial_tenuta = 0;
    if (vidtrial_dal_vivo) {
      vidtrial_dal_vivo = 0;
      std_stato = 0;
      standard_scrivi_file(0);
    } else {
      vidtrial_accept();
      passo_nota("prova del modo video: un tasto l'ha tenuta, i file di prima cancellati");
    }
  }
}




static int c64u_449_standard(int ntsc) {
  int g;
  if (standard_item == NULL || emux_standard_al_volo == NULL || !emux_standard_al_volo() || !standard_qui()) {
    return -1;
  }
  standard_chiudi_tenuta();
  if (std_stato != 0 || vidtrial_armed) {
    return -1;
  }
  if (ntsc == standard_ntsc_ora()) {
    return 0;
  }
  g = circle_hz_gemello != NULL ? circle_hz_gemello(ntsc ? 60 : 50) : 1;
  std_ntsc_prima = standard_ntsc_ora();
  std_schermo = g == 0 || g == 3;
  std_vero = g == 3 && std_tempi_veri();
  if (std_schermo) {
    switch_standard_gemello(ntsc);
  }
  if (standard_arma(ntsc, std_schermo, "da un .cfg") != 0) {
    return -1;
  }
  std_stato = 5;
  standard_item->value = ntsc;
  return 1;
}


static int c64u_519_ntsc(void) {
  return std_stato == 5 || std_stato == 4 ? C64U_CFG_NON_SI_SA : standard_ntsc_ora();
}







static int std_prossimo = -1;
static int std_id_prima = -1;
static int std_prima_ntsc = 0;

static void tasto_standard_lettore(int ntsc) {
  char avviso[32];
  int torna;
  const int g = circle_hz_gemello != NULL ? circle_hz_gemello(ntsc ? 60 : 50) : 1;

  if (emu_sid_in_pausa) {
    standard_avviso("TUNE PAUSED");
    return;
  }
  if (g == 0 || g == 2 || g == 3) {
    const int era = std_dal_lettore;

    std_dal_lettore = 1;
    if (standard_chiedi(ntsc, 0) > 0) {
      standard_item->value = ntsc;
      standard_avviso(ntsc ? "SYSTEM MODE: NTSC 60 HZ" : "SYSTEM MODE: PAL 50 HZ");
    } else {
      std_dal_lettore = era;
    }
    return;
  }
  if (std_prossimo >= 0) {
    ntsc = !std_prossimo;
  } else {
    std_id_prima = switch_voce_attuale();
    std_prima_ntsc = geo_std_schermo();
    ntsc = !std_prima_ntsc;
  }

  torna = std_id_prima >= 0 && ntsc == std_prima_ntsc;
  std_id_gemello = torna ? std_id_prima : switch_standard_gemello(ntsc);
  if (std_id_gemello < 0) {
    snprintf(avviso, sizeof(avviso), "NO %d HZ ON THIS SCREEN", ntsc ? 60 : 50);
  } else if (switch_standard_scrivi(std_id_gemello, !torna) != 0) {
    snprintf(avviso, sizeof(avviso), "SYSTEM MODE NOT SAVED");
  } else {
    if (torna) {
      vidtrial_accept();
    }
    std_prossimo = ntsc;
    snprintf(avviso, sizeof(avviso), "%s AT THE NEXT START", ntsc ? "60 HZ" : "50 HZ");
  }
  standard_avviso(avviso);
}

static void tasto_standard(void) {
  int ntsc;
  if (standard_item == NULL || emux_standard_al_volo == NULL || !emux_standard_al_volo() || !standard_qui()) {
    standard_avviso("NO SYSTEM MODE ON THIS MACHINE");
    return;
  }
  standard_chiudi_tenuta();
  ntsc = standard_ntsc_ora() ? 0 : 1;
  if (ui_lettore_sid_a_schermo()) {
    tasto_standard_lettore(ntsc);
    return;
  }
  if (standard_chiedi(ntsc, 0) > 0) {
    standard_item->value = ntsc;
    standard_avviso(ntsc ? "SYSTEM MODE: NTSC 60 HZ" : "SYSTEM MODE: PAL 50 HZ");
  }
}







extern void set_canvas_borders(int index, int *w, int *h) __attribute__((weak));

static void standard_bordi_vdc(void) {
  struct CanvasState *c = &canvas_state[VDC_INDEX];
  int w = 0, h = 0;
  if (emux_machine_class != BMC64_MACHINE_CLASS_C128 || set_canvas_borders == NULL) {
    return;
  }
  set_canvas_borders(VDC_INDEX, &w, &h);
  h *= c->raster_skip;
  if (w == c->max_border_w && h == c->max_border_h) {
    return;
  }
  printf("[507] le 80 colonne nello standard nuovo: bordi della tela %d,%d (prima %d,%d)\n", w, h, c->max_border_w, c->max_border_h);
  c->max_border_w = w;
  c->max_border_h = h;
  do_video_settings(FB_LAYER_VDC);
}




void menu_standard_fatto(int hz, int esito) {
  printf("[403] fatto: schermo %d Hz, esito %d, stato %d\n", hz, esito, std_stato);
  standard_bordi_vdc();
  if (esito == -2) {
    std_stato = 0;
    riavvia();
    return;
  }
  if (std_stato == 0 && hz < 0) {
    geo_composito_ricorda();
  }
  geo_composito_dal_vivo();
  if (std_stato == 3) {

    std_stato = (esito != 0 && standard_arma(std_ntsc_prima, 0, "riaggancio dopo il ritorno") == 0) ? 4 : 0;
  } else if (std_stato == 4) {
    std_stato = 0;
  } else if (std_stato == 5) {

    std_stato = ((esito == -1 || (esito == 1 && std_schermo)) && standard_arma(standard_ntsc_ora(), 0, "un .cfg: lo schermo resta") == 0) ? 4 : 0;
  } else if (std_stato == 1) {
    if (esito == -1 || (esito == 1 && std_schermo)) {

      standard_avviso("THIS SCREEN CANNOT CHANGE");
      std_stato = standard_arma(std_ntsc_prima, 0, "lo schermo non ha preso il gemello") == 0 ? 4 : 0;
    } else if (std_dal_lettore) {
      std_stato = 0;
    } else if (esito == 0 && vidtrial_timer_on()) {

      std_stato = 2;
      vidtrial_dal_vivo = 1;
      vidtrial_armed = 1;
      vidtrial_deadline = circle_get_ticks() + VIDTRIAL_SECONDS * 1000000UL;
      overlay_statusbar_enable();
    } else {
      std_stato = 0;
      standard_scrivi_file(esito != 0);
    }
    std_dal_lettore = 0;
  }
  if (standard_item != NULL) {
    standard_item->value = standard_ntsc_ora();
  }
}




void menu_vidtrial_tick(void) {
  c64u_519_riguarda(0);
  c64u_595_quadro();
  c64u_596_quadro();
  if (vidtrial_tenuta) {

    vidtrial_tenuta = 0;
    if (vidtrial_dal_vivo) {


      vidtrial_dal_vivo = 0;
      std_stato = 0;
      standard_scrivi_file(0);
      return;
    }
    vidtrial_accept();
    passo_nota("prova del modo video: un tasto l'ha tenuta, i file di prima cancellati");
    return;
  }
  if (!vidtrial_armed) {
    return;
  }
  if ((long)(circle_get_ticks() - vidtrial_deadline) < 0) {
    return;
  }
  vidtrial_armed = 0;
  if (vidtrial_dal_vivo) {

    vidtrial_dal_vivo = 0;
    std_stato = 3;
    if (standard_arma(std_ntsc_prima, std_schermo, "fine del conto dei 15 secondi") != 0) {
      std_stato = 0;
      riavvia();
    }
    return;
  }
  vidtrial_revert();
  riavvia();
}


//




#define POWEROFF_CONFIRM_SECONDS 5

static int poweroff_armed = 0;
static int poweroff_key_pending = 0;
static int poweroff_annulla_pending = 0;
static unsigned long poweroff_deadline = 0;
static int poweroff_bar_was_showing = 0;

static void poweroff_disarm(void) {
  poweroff_armed = 0;

  if (!poweroff_bar_was_showing && !statusbar_always()) {
    overlay_statusbar_disable();
  }
}


static int poweroff_e_riavvio = 0;














static int poweroff_dal_rapido = 0;

void menu_poweroff_key(void) {
  poweroff_key_pending = 1;
  if (!poweroff_armed) {
    poweroff_e_riavvio = 0;
  }
}




void menu_reboot_key(void) {
  poweroff_key_pending = 1;
  if (!poweroff_armed) {
    poweroff_e_riavvio = 1;
  }
}

int menu_poweroff_is_reboot(void) {
  return poweroff_e_riavvio;
}














static void domanda_dal_tasto_rapido(int riavvio) {
  poweroff_dal_rapido = 1;
  if (poweroff_armed && poweroff_e_riavvio != riavvio) {
    poweroff_e_riavvio = riavvio;
    poweroff_deadline = circle_get_ticks() +
                        POWEROFF_CONFIRM_SECONDS * 1000000UL;
    return;
  }
  if (riavvio) {
    menu_reboot_key();
  } else {
    menu_poweroff_key();
  }
}









int menu_poweroff_annulla(void) {
  if (!poweroff_armed) {
    return 0;
  }
  poweroff_annulla_pending = 1;
  return 1;
}










static void lettore_domanda(void) {
  static char scritta[40];
  char testo[40];
  const int left = menu_poweroff_left();
  const int prova = left < 0 ? menu_vidtrial_left() : -1;

  if ((left < 0 && prova < 0) || ui_enabled || !ui_lettore_sid_a_schermo()) {
    if (scritta[0] != 0) {
      scritta[0] = 0;
      ui_lettore_sid_domanda(NULL);
    }
    return;
  }
  if (left >= 0) {
    snprintf(testo, sizeof(testo), "%s? AGAIN=YES ESC=NO %2ds",
             poweroff_e_riavvio ? "REBOOT" : "POWER OFF", left);
  } else {
    snprintf(testo, sizeof(testo), "VIDEO OK? PRESS A KEY  %2ds", prova);
  }
  if (strcmp(testo, scritta) != 0) {
    if (scritta[0] == 0) {
      passo_nota(left < 0
                     ? "lettore di SID: la prova del modo video nella sua riga in basso"
                 : poweroff_e_riavvio
                     ? "lettore di SID: la domanda del riavvio nella sua riga in basso"
                     : "lettore di SID: la domanda dello spegnimento nella sua riga in basso");
    }
    snprintf(scritta, sizeof(scritta), "%s", testo);
    ui_lettore_sid_domanda(testo);
  }
}






void menu_poweroff_tick(void) {



  if (poweroff_annulla_pending) {
    poweroff_annulla_pending = 0;
    poweroff_key_pending = 0;
    if (poweroff_armed) {
      poweroff_disarm();
      overlay_avviso("CANCELLED");

      lettore_domanda();
      if (ui_lettore_sid_a_schermo() && !ui_enabled) {
        ui_lettore_sid_avviso("CANCELLED");
      }
    }
    return;
  }
  if (!poweroff_key_pending) {
    poweroff_dal_rapido = 0;
  }
  if (poweroff_key_pending) {
    poweroff_key_pending = 0;
    if (ui_enabled) {







      if (!poweroff_dal_rapido) {
        if (ui_cima_conferma(MENU_REBOOT_PI)) {
          poweroff_e_riavvio = 1;
        } else if (ui_cima_conferma(MENU_POWEROFF)) {
          poweroff_e_riavvio = 0;
        }
      }
      const int domanda_id = poweroff_e_riavvio ? MENU_REBOOT_PI
                                                : MENU_POWEROFF;
      if (ui_cima_conferma(domanda_id)) {
        passo_nota("tasto di accensione di nuovo col riquadro in cima: si'");
        ui_pop_menu();
        if (poweroff_e_riavvio) {
          riavvia();
        } else {
          spegni();
        }
        return;
      }
      passo_nota(poweroff_e_riavvio
                     ? "tasto di accensione col menu aperto: il riquadro Reboot?"
                     : "tasto di accensione col menu aperto: il riquadro Power Off?");





      if (poweroff_e_riavvio) {
        ui_confirm_wrapped_cancel_default("Reboot?", REBOOTPI_MSG, 0,
                                          MENU_REBOOT_PI);
      } else {
        ui_confirm_wrapped_cancel_default("Power Off?", POWEROFF_MSG, 0,
                                          MENU_POWEROFF);
      }
    } else if (poweroff_armed) {


      poweroff_disarm();
      if (poweroff_e_riavvio) {
        riavvia();
      } else {
        spegni();
      }
      return;
    } else {
      poweroff_armed = 1;
      poweroff_deadline = circle_get_ticks() +
                          POWEROFF_CONFIRM_SECONDS * 1000000UL;
      poweroff_bar_was_showing = statusbar_showing;
      overlay_statusbar_enable();
    }
  }
  if (poweroff_armed &&
      (long)(circle_get_ticks() - poweroff_deadline) >= 0) {
    poweroff_disarm();
  }
  lettore_domanda();
}




void menu_banco_domanda_spegni(void) {
  printf("[PWR] domanda %s, %s\n", poweroff_armed ? "aperta" : "chiusa",
         poweroff_e_riavvio ? "riavvio" : "spegnimento");
}


















void menu_banco_rom_a_caldo(void) {
  struct menu_item finta;
  int esito;

  memset(&finta, 0, sizeof(finta));
  finta.id = MENU_DRIVE_ROM_FILE_1541;
  strncpy(finta.str_value, "dos1541ii-251968-03.bin",
          sizeof(finta.str_value) - 1);
  esito = emux_handle_rom_change(&finta, fullpath);
  printf("[ROM] 1541 -> 1541-II a caldo, esito %d\n", esito);
}









































































void menu_banco_elenco_dischi(void) {
  show_files(DIR_DISKS, FILTER_DISK, MENU_DISK_FILE, 1);
}





void menu_banco_volume_finto(void) {
  strcpy(current_volume_name, "USB2:");
  usb2_mounted = 1;
  printf("[VOL] volume corrente: USB2: (finto, senza chiavetta)\n");
}



void menu_banco_volume_flp1(void) {
  int floppy[2];
  circle_find_floppy(&floppy);
  strcpy(current_volume_name, "FLP1:");
  printf("[VOL] volume corrente: FLP1: (drive %s, stato %d)\n",
         floppy[0] ? "presente" : "ASSENTE", circle_floppy_stato(0));
}










void menu_banco_player2(int porta) {
  joydevs[1].device = JOYDEV_CURS_LC;
  joydevs[1].port = porta;





  emux_set_joy_port_device(porta, JOYDEV_CURS_LC);
  printf("[JOY] player 2: cursori+CTRL sulla porta %d\n", porta);
}





























































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































void menu_banco_aspetto(int largo) {
  metti_aspetto(VIC_INDEX, largo);
}

void menu_banco_videostato(void) {
  int secondo_strato, quanti_display = 0;






  int colonne_vere = -1;
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
    emux_get_int(Setting_C128ColumnKey, &colonne_vere);
  }
  secondo_strato = circle_secondo_schermo_info(NULL, NULL, &quanti_display);
  printf("[VID] secondo=%d display=%d\n", secondo_strato, quanti_display);
  printf("[VID] volume=%d hstretch=%d vstretch=%d riavvio=%d attesa=%d"
         " schermo=%d porte=%d/%d scambio=%d colonne=%d colonnevere=%d\n",
         volume_item ? volume_item->value : -1,
         h_stretch_item[VIC_INDEX] ? h_stretch_item[VIC_INDEX]->value : -1,
         v_stretch_item[VIC_INDEX] ? v_stretch_item[VIC_INDEX]->value : -1,
         poweroff_e_riavvio, poweroff_armed,
         active_display_item ? active_display_item->value : -1,
         port_1_menu_item ? port_1_menu_item->value : -1,
         port_2_menu_item ? port_2_menu_item->value : -1, joyswap,
         c40_80_column_item ? c40_80_column_item->value : -1,
         colonne_vere);
}

int menu_poweroff_left(void) {
  if (!poweroff_armed) {
    return -1;
  }
  long us = (long)(poweroff_deadline - circle_get_ticks());
  if (us < 0) {
    return 0;
  }
  return (int)(us / 1000000L) + 1;
}

static void build_overclock_menu(struct menu_item *root) {
  ui_menu_add_button(MENU_OVERCLOCK_MENU, root, "CPU Clock...");
  ui_menu_add_button(MENU_GPUCLOCK_MENU, root, "GPU Clock...");


  if (circle_get_model() == 3) {
    ui_menu_add_button(MENU_SDRAMCLOCK_MENU, root, "SDRAM Clock...");
  }



#if RASPPI >= 3






  ventola_item = NULL;
  if (circle_ventola_presente()) {
    const int scelta = circle_ventola_scelta();
    ventola_item = ui_menu_add_multiple_choice(MENU_VENTOLA, root, "Fan");
    ventola_item->num_choices = 12;
    strcpy(ventola_item->choices[0], "Auto");
    for (int i = 1; i < 12; i++) {
      snprintf(ventola_item->choices[i], MAX_MENU_STR, "%d%%", (i - 1) * 10);
    }
    ventola_item->value = scelta < 0 ? 0 : scelta / 10 + 1;
  }


  passo_nota(ventola_item != NULL ? "menu: voce Fan" : "menu: niente voce Fan");
#endif




  usb_spegni_item = NULL;
  if (circle_usb_spegni_ms() >= 0) {
    usb_spegni_item = ui_menu_add_multiple_choice(MENU_USB_SPEGNI, root,
                                                  "USB Off at Restart");
    usb_spegni_item->num_choices = USB_SPEGNI_SCELTE;
    strcpy(usb_spegni_item->choices[0], "Off");
    for (int i = 1; i < USB_SPEGNI_SCELTE; i++) {
      snprintf(usb_spegni_item->choices[i], MAX_MENU_STR, "%d.%d s",
               usb_spegni_scelte_ms[i] / 1000,
               usb_spegni_scelte_ms[i] % 1000 / 100);
    }
    usb_spegni_item->value = usb_spegni_indice(circle_usb_spegni_ms());
  }
}









static struct menu_item *cart_only_autostart;
static struct menu_item *cart_only_preferiti;
static struct menu_item *cart_only_warp;




static struct menu_item *prg_loading_item;

static void prg_loading_allinea(void) {
  int modo = BMX_AUTOSTART_PRG_DISK;
  if (prg_loading_item == NULL) {
    return;
  }
  emux_get_int(Setting_AutostartPrgMode, &modo);
  prg_loading_item->value = modo == BMX_AUTOSTART_PRG_RAM ? 0 : 1;
}

static void aggiungi_prg_loading(struct menu_item *root) {


  if (emux_c64u) {
    emux_set_int(Setting_AutostartPrgMode, BMX_AUTOSTART_PRG_RAM);
  }
  prg_loading_item =
      ui_menu_add_multiple_choice(MENU_AUTOSTART_PRG_MODE, root, "PRG loading");
  prg_loading_item->num_choices = 2;
  strcpy(prg_loading_item->choices[0], "Direct to RAM");
  prg_loading_item->choice_ints[0] = BMX_AUTOSTART_PRG_RAM;
  strcpy(prg_loading_item->choices[1], "Via disk image");
  prg_loading_item->choice_ints[1] = BMX_AUTOSTART_PRG_DISK;
  prg_loading_allinea();
}




























































































































































































static struct menu_item *cart_only_loadprg;
static struct menu_item *cart_only_drives;
static struct menu_item *cart_only_tape;
static int cart_only;

static void apply_cartridge_only(void) {
  if (cart_only_autostart) cart_only_autostart->disabled = cart_only;
  if (cart_only_preferiti) cart_only_preferiti->disabled = cart_only;
  if (cart_only_warp)      cart_only_warp->disabled = cart_only;
  if (prg_loading_item)    prg_loading_item->disabled = cart_only;
  if (cart_only_loadprg)   cart_only_loadprg->disabled = cart_only;
  if (cart_only_drives)    cart_only_drives->disabled = cart_only;
  if (cart_only_tape)      cart_only_tape->disabled = cart_only && !emux_max_machine();
}

void menu_set_cartridge_only(int on) {
  cart_only = on;
  apply_cartridge_only();


  overlay_set_cartridge_only(on);
}



int menu_is_cartridge_only(void) {
  return cart_only;
}


static void build_default_disk_menu(struct menu_item *drive_parent) {
  struct menu_item *parent = ui_menu_add_folder(drive_parent, "Default disk");
  default_disk_image_item = ui_menu_add_button_with_value(
      MENU_DEFAULT_DISK_IMAGE, parent, "Disk image", 0,
      default_disk_image, menu_basename(default_disk_image));
  default_disk_image_item->str_value[MAX_STR_VAL_LEN - 1] = '\0';
  default_disk_image_item->displayed_value[MAX_DSP_VAL_LEN - 1] = '\0';
  default_disk_image_item->prefer_str = 1;
  default_disk_drive_item = ui_menu_add_multiple_choice(
      MENU_DEFAULT_DISK_DRIVE, parent, "Drive");
  default_disk_drive_item->num_choices = 5;
  strcpy(default_disk_drive_item->choices[0], "None");
  default_disk_drive_item->choice_ints[0] = DEFAULT_DISK_DRIVE_NONE;
  strcpy(default_disk_drive_item->choices[1], "8");
  default_disk_drive_item->choice_ints[1] = 8;
  strcpy(default_disk_drive_item->choices[2], "9");
  default_disk_drive_item->choice_ints[2] = 9;
  strcpy(default_disk_drive_item->choices[3], "10");
  default_disk_drive_item->choice_ints[3] = 10;
  strcpy(default_disk_drive_item->choices[4], "11");
  default_disk_drive_item->choice_ints[4] = 11;
  default_disk_set_drive(default_disk_drive);
}


static void build_dischi_tenuti_menu(struct menu_item *drive_parent) {
  static const char *nomi[4] = {"Drive 8", "Drive 9", "Drive 10", "Drive 11"};
  struct menu_item *parent = ui_menu_add_folder(drive_parent, "Keep disks at boot");
  for (int i = 0; i < 4; i++) {
    disco_tenuto_item[i] = ui_menu_add_multiple_choice(MENU_KEEP_DISK_8 + i, parent, (char *)nomi[i]);
    disco_tenuto_item[i]->num_choices = 2;
    strcpy(disco_tenuto_item[i]->choices[0], "No");
    strcpy(disco_tenuto_item[i]->choices[1], "Yes");
    disco_tenuto_item[i]->value = disco_tenuto_si[i] ? 1 : 0;
  }
}

























static char riga_macchina_testa[24];
static char riga_macchina_corta[24];








extern const char *emux_nome_modello(void) __attribute__((weak));
static char riga_macchina_parola[24];
static char riga_macchina_resto[24];
static char riga_macchina_modello[24];



static int riga_macchina_timing_ora(void) {
  static const int coppie[5][2] = {{MACHINE_TIMING_PAL_HDMI, MACHINE_TIMING_NTSC_HDMI},
                                   {MACHINE_TIMING_PAL_COMPOSITE, MACHINE_TIMING_NTSC_COMPOSITE},
                                   {MACHINE_TIMING_PAL_CUSTOM_HDMI, MACHINE_TIMING_NTSC_CUSTOM_HDMI},
                                   {MACHINE_TIMING_PAL_DPI, MACHINE_TIMING_NTSC_DPI},
                                   {MACHINE_TIMING_PAL_CUSTOM_DPI, MACHINE_TIMING_NTSC_CUSTOM_DPI}};
  const int t = circle_get_machine_timing();
  const int ntsc = geo_std();
  int i;
  for (i = 0; i < 5; i++) {
    if (t == coppie[i][ntsc ? 0 : 1]) {
      return coppie[i][ntsc ? 1 : 0];
    }
  }
  return t;
}


static void riga_macchina_tempi(char *riga, int decimali) {
  char scratch[16];
  const int timing = riga_macchina_timing_ora();
  switch (timing) {
  case MACHINE_TIMING_NTSC_HDMI:
    strcat(riga, "NTSC 60Hz HDMI");
    break;
  case MACHINE_TIMING_NTSC_DPI:
    strcat(riga, "NTSC 60Hz DPI");
    break;
  case MACHINE_TIMING_NTSC_COMPOSITE:
  case MACHINE_TIMING_NTSC_CUSTOM_HDMI:
  case MACHINE_TIMING_NTSC_CUSTOM_DPI:
    strcat(riga, "NTSC ");
    snprintf (scratch, sizeof(scratch), "%.*f", decimali, emux_calculate_fps());
    strcat (riga, scratch);
    strcat(riga, "Hz ");
    switch (timing) {
      case MACHINE_TIMING_NTSC_COMPOSITE:
        strcat(riga, "Composite");
        break;
      case MACHINE_TIMING_NTSC_CUSTOM_HDMI:
        strcat(riga, is_composite() ? "Composite" : "HDMI");
        break;
      case MACHINE_TIMING_NTSC_CUSTOM_DPI:
        strcat(riga, "Custom DPI");
        break;
      default:
        break;
    }
    break;
  case MACHINE_TIMING_PAL_HDMI:
    strcat(riga, "PAL 50Hz HDMI");
    break;
  case MACHINE_TIMING_PAL_DPI:
    strcat(riga, "PAL 50Hz DPI");
    break;
  case MACHINE_TIMING_PAL_COMPOSITE:
  case MACHINE_TIMING_PAL_CUSTOM_HDMI:
  case MACHINE_TIMING_PAL_CUSTOM_DPI:
    strcat(riga, "PAL ");
    snprintf (scratch, sizeof(scratch), "%.*f", decimali, emux_calculate_fps());
    strcat (riga, scratch);
    strcat(riga, "Hz ");
    switch (timing) {
      case MACHINE_TIMING_PAL_COMPOSITE:
        strcat(riga, "Composite");
        break;
      case MACHINE_TIMING_PAL_CUSTOM_HDMI:
        strcat(riga, is_composite() ? "Composite" : "HDMI");
        break;
      case MACHINE_TIMING_PAL_CUSTOM_DPI:
        strcat(riga, "Custom DPI");
        break;
      default:
        break;
    }
    break;
  default:
    strcat(riga, "Error");
    break;
  }
}






static void riga_macchina_motore(const char *macchina) {
  const char *e = emux_get_engine_version();
  size_t n = e != NULL ? strlen(e) : 0;
  size_t l;
  snprintf(riga_macchina_testa, sizeof(riga_macchina_testa), "%s", macchina);
  snprintf(riga_macchina_corta, sizeof(riga_macchina_corta), "%s", macchina);

  snprintf(riga_macchina_parola, sizeof(riga_macchina_parola), "%s", macchina);
  l = strlen(riga_macchina_parola);
  while (l > 0 && riga_macchina_parola[l - 1] == ' ') {
    riga_macchina_parola[--l] = '\0';
  }
  riga_macchina_resto[0] = '\0';
  if (emux_machine_class == BMC64_MACHINE_CLASS_C64 && !sid_macchina) {
    if (n >= 4 && strcmp(e + n - 4, " x64") == 0) {
      snprintf(riga_macchina_testa, sizeof(riga_macchina_testa), "C64 Standard ");
      snprintf(riga_macchina_corta, sizeof(riga_macchina_corta), "C64 Std ");
      snprintf(riga_macchina_resto, sizeof(riga_macchina_resto), "Standard ");
    } else {
      snprintf(riga_macchina_testa, sizeof(riga_macchina_testa), "C64 Cycle Exact ");
      snprintf(riga_macchina_corta, sizeof(riga_macchina_corta), "C64SC ");
      snprintf(riga_macchina_resto, sizeof(riga_macchina_resto), "Cycle Exact ");
    }
  } else if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4) {
    snprintf(riga_macchina_testa, sizeof(riga_macchina_testa), "PLUS/4 VICE ");
    snprintf(riga_macchina_corta, sizeof(riga_macchina_corta), "PLUS/4 VICE ");
    snprintf(riga_macchina_resto, sizeof(riga_macchina_resto), "VICE ");
  } else if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU) {
    snprintf(riga_macchina_testa, sizeof(riga_macchina_testa), "PLUS/4 Plus4Emu ");
    snprintf(riga_macchina_corta, sizeof(riga_macchina_corta), "Plus4Emu ");
    snprintf(riga_macchina_resto, sizeof(riga_macchina_resto), "Plus4Emu ");
  }
  if (emux_mega65) {
    snprintf(riga_macchina_testa, sizeof(riga_macchina_testa), "MEGA65 Xemu ");
    snprintf(riga_macchina_corta, sizeof(riga_macchina_corta), "MEGA65 ");
    snprintf(riga_macchina_parola, sizeof(riga_macchina_parola), "MEGA65");
    snprintf(riga_macchina_resto, sizeof(riga_macchina_resto), "Xemu ");
  }
  if (emux_max_machine()) {
    snprintf(riga_macchina_testa, sizeof(riga_macchina_testa), "MAX Machine ");
    snprintf(riga_macchina_corta, sizeof(riga_macchina_corta), "MAX ");
    snprintf(riga_macchina_parola, sizeof(riga_macchina_parola), "MAX");
    snprintf(riga_macchina_resto, sizeof(riga_macchina_resto), "Machine ");
  }
  if (emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64) {
    snprintf(riga_macchina_testa, sizeof(riga_macchina_testa), "C64 Ultimate ");
    snprintf(riga_macchina_corta, sizeof(riga_macchina_corta), "C64U ");
    snprintf(riga_macchina_parola, sizeof(riga_macchina_parola), "C64U");
    snprintf(riga_macchina_resto, sizeof(riga_macchina_resto), "Ultimate ");
  }
}


static const char *riga_macchina_nome_modello(void) {
  const char *m;
  if (emux_nome_modello == NULL || sid_macchina) {
    return "";
  }
  m = emux_nome_modello();
  return m != NULL ? m : "";
}



extern int bmc_pi3_schermo_vero(unsigned *w, unsigned *h) __attribute__((weak));

static int riga_macchina_altezza_schermo(void) {
  int dw = 0, dh = 0, fw = 0, fh = 0, sw = 0, sh = 0, ow = 0, oh = 0;



  if (bmc_pi3_schermo_vero != NULL) {
    unsigned vw = 0, vh = 0;
    if (bmc_pi3_schermo_vero(&vw, &vh) && vh > 0) {
      return (int)vh;
    }
  }






  if (raspi_disp_h > 0) {
    return (int)raspi_disp_h;
  }
  circle_get_fbl_dimensions(FB_LAYER_VIC, &dw, &dh, &fw, &fh, &sw, &sh, &ow, &oh);
  if (dh <= 0) {
    dh = 0;
    circle_get_fbl_dimensions(FB_LAYER_UI, &dw, &dh, &fw, &fh, &sw, &sh, &ow, &oh);
  }
  return dh > 0 ? dh : 0;
}


int menu_schermo_altezza(void);
int menu_schermo_altezza(void) {
  return riga_macchina_altezza_schermo();
}

static void aggiorna_riga_macchina(void) {
  char riga[64];
  char testa_modello[48];
  const char *modello;
  int altezza;
  int decimali;
  int forma;
  int fatta = 0;
  size_t l;
  if (riga_macchina_item == NULL) {
    return;
  }
  altezza = riga_macchina_altezza_schermo();
  modello = riga_macchina_nome_modello();


  if (altezza == riga_macchina_altezza && strcmp(modello, riga_macchina_modello) == 0 &&
      riga_macchina_timing_ora() == riga_macchina_timing) {
    return;
  }
  riga_macchina_altezza = altezza;
  riga_macchina_timing = riga_macchina_timing_ora();
  snprintf(riga_macchina_modello, sizeof(riga_macchina_modello), "%s", modello);

  testa_modello[0] = '\0';
  if (modello[0] != '\0' && strcmp(modello, riga_macchina_parola) != 0) {
    snprintf(testa_modello, sizeof(testa_modello), "%s %s", modello, riga_macchina_resto);
  }
  if (emux_c64u) {
    testa_modello[0] = '\0';
  }






  if (riga_macchina_timing != MACHINE_TIMING_PAL_HDMI && riga_macchina_timing != MACHINE_TIMING_NTSC_HDMI) {
    int giro;
    for (giro = 0; giro < 4 && !fatta; giro++) {
      for (forma = 0; forma < 3 && !fatta; forma++) {
        const char *testa = forma == 0 ? testa_modello : (forma == 1 ? riga_macchina_testa : riga_macchina_corta);
        if (testa[0] == '\0') {
          continue;
        }
        snprintf(riga, sizeof(riga), "%s", testa);
        riga_macchina_tempi(riga, (giro & 1) ? 2 : 3);
        l = strlen(riga);
        if (altezza > 0 && giro < 2) {
          snprintf(riga + l, sizeof(riga) - l, " %dp", altezza);
        }
        fatta = strlen(riga) <= MAX_MENU_STR - 1;
      }
    }
  }
  for (forma = 0; forma < 3 && !fatta; forma++) {
    const char *testa = forma == 0 ? testa_modello : (forma == 1 ? riga_macchina_testa : riga_macchina_corta);
    if (testa[0] == '\0') {
      continue;
    }
    for (decimali = 3; decimali >= 0 && !fatta; decimali--) {
      snprintf(riga, sizeof(riga), "%s", testa);
      riga_macchina_tempi(riga, decimali);
      l = strlen(riga);
      while (l > 0 && riga[l - 1] == ' ') {
        riga[--l] = '\0';
      }
      if (altezza > 0) {
        snprintf(riga + l, sizeof(riga) - l, " %dp", altezza);
      }
      fatta = strlen(riga) <= MAX_MENU_STR - 1;
    }


    if (!fatta) {
      snprintf(riga, sizeof(riga), "%s", testa);
      riga_macchina_tempi(riga, 0);
      l = strlen(riga);
      while (l > 0 && riga[l - 1] == ' ') {
        riga[--l] = '\0';
      }
      fatta = strlen(riga) <= MAX_MENU_STR - 1;
    }
  }
  strncpy(riga_macchina_item->name, riga, MAX_MENU_STR - 1);
  riga_macchina_item->name[MAX_MENU_STR - 1] = '\0';
}

void build_menu(struct menu_item *root) {
  struct menu_item *parent;
  struct menu_item *video_parent;
  struct menu_item *drive_parent;
  struct menu_item *machine_parent;
  struct menu_item *tape_parent;
  struct menu_item *child;
  int dev;
  int i;
  int j;

  root->cursor_listener_func = main_menu_cursor_listener;
  menu_radice = root;


  sid_macchina = emux_machine_class == BMC64_MACHINE_CLASS_C64 &&
                 cmdline_cifra("lettore_sid") == 1;
  if (sid_macchina) {
    passo_nota("menu: la macchina e' il lettore di SID");
  }
  macchine_del_menu();
  int k;
  int tmp;

  for (int k = 0; k < MAX_USB_DEVICES; k++) {
     sprintf (usb_btn_name[k], "usb_btn_%d", k);
     sprintf (usb_pref_name[k], "usb_%d", k);
     sprintf (usb_x_name[k], "usb_x_%d", k);
     sprintf (usb_y_name[k], "usb_y_%d", k);
     sprintf (usb_x_t_name[k], "usb_x_t_%d", k);
     sprintf (usb_y_t_name[k], "usb_y_t_%d", k);
     sprintf (usb_mapping_name[k], "usb_mapping_%d", k);
  }

  attached_disk_name[0][0] = '\0';
  attached_disk_name[1][0] = '\0';
  attached_disk_name[2][0] = '\0';
  attached_disk_name[3][0] = '\0';



  default_disk_image_item = NULL;
  default_disk_drive_item = NULL;
  default_disk_reset();

  for (int i = 0; i < 4; i++) {
    disco_tenuto_item[i] = NULL;
    disco_tenuto_si[i] = 0;
    disco_tenuto[i][0] = '\0';
  }

  emux_load_additional_settings();

  // TODO: This doesn't really belong here. Need to sort
  // out init order of structs.
  for (dev = 0; dev < MAX_JOY_PORTS; dev++) {
    memset(&joydevs[dev], 0, sizeof(struct joydev_config));
    joydevs[dev].port = dev + 1;
    joydevs[dev].device = JOYDEV_NONE;
  }

  strcpy(current_volume_name, default_volume_name);

  if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU) {
     strcpy(snap_filt_ext[0],".p4s");
  } else {
     strcpy(snap_filt_ext[0],".vsf");
  }

  char machine_info_txt[64];
  machine_info_txt[0] = '\0';

  switch (emux_machine_class) {
  case BMC64_MACHINE_CLASS_C64:


    strcat(machine_info_txt, sid_macchina ? "SID Player " : "C64 ");
    strcpy(machine_sub_dir, "/C64");

    if (sid_macchina && radio_sid_attiva()) {
      char *s = strstr(machine_info_txt, "SID Player ");
      if (s != NULL) {
        memmove(s + 10, s + 11, strlen(s + 11) + 1);
        memcpy(s, "Radio SID ", 10);
      }
    }
    if (emux_max_machine()) {
      strcpy(machine_info_txt, "MAX Machine ");
      strcpy(machine_sub_dir, "/MAX");
    }
    break;
  case BMC64_MACHINE_CLASS_SCPU64:
    strcat(machine_info_txt,"SCPU64 ");
    strcpy(machine_sub_dir, "/SCPU64");
    break;
  case BMC64_MACHINE_CLASS_C64DTV:
    strcat(machine_info_txt,"C64DTV ");
    strcpy(machine_sub_dir, "/C64DTV");
    break;
  case BMC64_MACHINE_CLASS_C128:
    strcat(machine_info_txt,"C128 ");
    strcpy(machine_sub_dir, "/C128");
    break;
  case BMC64_MACHINE_CLASS_VIC20:
    strcat(machine_info_txt,"VIC20 ");
    strcpy(machine_sub_dir, "/VIC20");
    break;
  case BMC64_MACHINE_CLASS_PLUS4:
  case BMC64_MACHINE_CLASS_PLUS4EMU:
    strcat(machine_info_txt,"PLUS/4 ");
    strcpy(machine_sub_dir, "/PLUS4");
    break;
  case BMC64_MACHINE_CLASS_PET:
    strcat(machine_info_txt,"PET ");
    strcpy(machine_sub_dir, "/PET");
    break;
  default:
    strcat(machine_info_txt,"??? ");
    strcpy(machine_sub_dir, "/");
    break;
  }
  if (emux_mega65) {
    char *s = strstr(machine_info_txt, "PLUS/4 ");
    if (s != NULL) {
      memcpy(s, "MEGA65 ", 7);
    }
    strcpy(machine_sub_dir, "/MEGA65");
  }
  if (emux_c64u) {

    strcpy(machine_sub_dir, "/C64U");
  }








  strcpy(files_sub_dir, (emux_machine_class == BMC64_MACHINE_CLASS_SCPU64 ||
                         emux_machine_class == BMC64_MACHINE_CLASS_C64DTV)
                            ? "/C64" : machine_sub_dir);




  strncpy(riga_macchina_testa, machine_info_txt, sizeof(riga_macchina_testa) - 1);
  riga_macchina_testa[sizeof(riga_macchina_testa) - 1] = '\0';
  riga_macchina_motore(machine_info_txt);
  riga_macchina_item = ui_menu_add_button(MENU_TEXT, root, machine_info_txt);
  riga_macchina_altezza = -1;
  aggiorna_riga_macchina();




  temperatura_item = ui_menu_add_button(MENU_TEXT, root, "CPU --");




  ora_item = ui_menu_add_button(MENU_TEXT, root, "Clock --");
  aggiorna_ora();

  ui_menu_add_button(MENU_SHORTCUTS, root, "Shortcut Keys...");
  ui_menu_add_button(MENU_ABOUT, root, "About...");
  ui_menu_add_button(MENU_LICENSE, root, "License...");

  ui_menu_add_divider(root);


  build_quick_access_menu(root);
  ui_menu_add_divider(root);


  {
    network_status_item = ui_menu_add_read_only_heading(
      root, "Network Status:");
    parent = ui_menu_add_folder(root, "Network");
    parent->id = MENU_NETWORKING;
    ui_menu_add_button(MENU_SD_SHARING, root, "SD Card Sharing...");

    child = network_device_item =
      ui_menu_add_multiple_choice(MENU_NETWORK_ENABLED, parent, "Network Device");
    child->num_choices = 3;
    child->value = 0;
    strcpy(child->choices[0], "Off");
    strcpy(child->choices[1], "Ethernet");
    strcpy(child->choices[2], "WiFi");
    child->choice_disabled[1] = !circle_has_onboard_ethernet();
    child->choice_disabled[2] = !circle_has_onboard_wifi();

    child = network_address_mode_item = ui_menu_add_multiple_choice(
      MENU_NETWORK_ADDRESS_MODE, parent, "IP Address Mode (reboot)");
    child->num_choices = 2;
    child->value = 0;
    strcpy(child->choices[0], "DHCP");
    strcpy(child->choices[1], "Static");
    {
      static const char *const etichette[4] = {
          "Static IP", "Netmask", "Gateway", "DNS"};
      for (int i = 0; i < 4; i++) {
        network_static_item[i] = ui_menu_add_text_field_limit(
          MENU_NETWORK_STATIC_IP + i, parent, etichette[i], "", 15);
        network_static_item[i]->textfield_right_aligned = 1;
      }
    }




    if (emux_machine_class == BMC64_MACHINE_CLASS_C64 ||
        emux_machine_class == BMC64_MACHINE_CLASS_C128) {

    child = network_modem_item = ui_menu_add_multiple_choice(
      MENU_NETWORK_MODEM, parent, "Modem (SwiftLink)");
    child->num_choices = 2;
    child->value = circle_get_acia_network_enabled() ? 1 : 0;
    strcpy(child->choices[0], "Off");
    strcpy(child->choices[1], "On");
    child = network_modem_address_item = ui_menu_add_multiple_choice(
      MENU_NETWORK_MODEM_ADDRESS, parent, "Modem Address");
    child->num_choices = sizeof(acia_network_addresses) /
               sizeof(acia_network_addresses[0]);
    child->value = acia_network_address_index(
        circle_get_acia_network_address());
    for (int address_index = 0; address_index < child->num_choices;
         address_index++) {
      strcpy(child->choices[address_index],
             acia_network_address_labels[address_index]);
    }
    } else if (emux_machine_class == BMC64_MACHINE_CLASS_VIC20) {


    child = network_modem_item = ui_menu_add_multiple_choice(
      MENU_NETWORK_MODEM, parent, "Modem (Userport)");
    child->num_choices = 2;
    child->value = circle_get_acia_network_enabled() ? 1 : 0;
    strcpy(child->choices[0], "Off");
    strcpy(child->choices[1], "On");



    circle_set_network_modem_baud(network_modem_bauds[0]);
    child = network_modem_baud_item = ui_menu_add_multiple_choice(
      MENU_NETWORK_MODEM_BAUD, parent, "Modem Baud");
    child->num_choices = sizeof(network_modem_bauds) /
               sizeof(network_modem_bauds[0]);
    for (int baud_index = 0; baud_index < child->num_choices;
         baud_index++) {
      child->choice_ints[baud_index] = network_modem_bauds[baud_index];
      sprintf(child->choices[baud_index], "%d",
              network_modem_bauds[baud_index]);
    }
    child->value = network_modem_baud_index(circle_get_network_modem_baud());
    }

    timezone_offset_item = ui_menu_add_multiple_choice(
      MENU_TIMEZONE_OFFSET, parent, "Timezone (reboot)");
    configure_timezone_offsets(timezone_offset_item);
    timezone_offset_item->value = timezone_offset_index(0);

    timezone_dst_item = ui_menu_add_multiple_choice(
      MENU_TIMEZONE_DST, parent, "Daylight Saving (reboot)");
    timezone_dst_item->num_choices = 3;
    timezone_dst_item->value = 0;
    strcpy(timezone_dst_item->choices[0], "Off");
    strcpy(timezone_dst_item->choices[1], "On");
    strcpy(timezone_dst_item->choices[2], "Auto (EU)");




    {
      struct menu_item *ntp = ui_menu_add_folder(parent, "NTP");
      ntp_enabled_item =
          ui_menu_add_toggle(MENU_NTP_ENABLED, ntp, "Enable NTP", 1);
      ntp_server_item = ui_menu_add_text_field_limit(
          MENU_NTP_SERVER, ntp, "Server 1", "pool.ntp.org", 127);
      ntp_server_item->textfield_right_aligned = 1;
      ntp_fallback_item = ui_menu_add_text_field_limit(
          MENU_NTP_FALLBACK, ntp, "Server 2", "", 127);
      ntp_fallback_item->textfield_right_aligned = 1;
      ntp_interval_item =
          ui_menu_add_multiple_choice(MENU_NTP_INTERVAL, ntp, "Sync interval");
      ntp_interval_item->num_choices = 5;
      strcpy(ntp_interval_item->choices[0], "15 min");
      ntp_interval_item->choice_ints[0] = 15;
      strcpy(ntp_interval_item->choices[1], "Boot only");
      ntp_interval_item->choice_ints[1] = 0;
      strcpy(ntp_interval_item->choices[2], "6 h");
      ntp_interval_item->choice_ints[2] = 360;
      strcpy(ntp_interval_item->choices[3], "12 h");
      ntp_interval_item->choice_ints[3] = 720;
      strcpy(ntp_interval_item->choices[4], "24 h");
      ntp_interval_item->choice_ints[4] = 1440;
      ntp_interval_item->value = 0;
      ui_menu_add_button(MENU_NTP_APPLY, ntp, "Save & Apply");
      ui_menu_add_button(MENU_NTP_SYNC_NOW, ntp, "Sync now");
      ntp_status_item = ui_menu_add_button_with_value(
          MENU_NTP_STATUS, ntp, "Status", 0, " ", " ");
      ntp_time_item = ui_menu_add_button_with_value(
          MENU_ID_DO_NOTHING, ntp, "Current time", 0, " ", " ");
      ntp_time_item->disabled = 1;
      ntp_synced_item = ui_menu_add_button_with_value(
          MENU_ID_DO_NOTHING, ntp, "Synced", 0, " ", " ");
      ntp_synced_item->disabled = 1;
      aggiorna_ntp();
    }








    {
      struct menu_item *meteo = ui_menu_add_folder(parent, "Weather");
      meteo_citta_item = ui_menu_add_text_field_limit(MENU_RADIO_CITTA, meteo, "Weather city", radio_citta, 40);
      meteo_citta_item->textfield_right_aligned = 1;
      meteo_citta_item->textfield_suggerimento = "Insert your city here";
      ui_menu_add_button(MENU_RADIO_CITTA_LISTA, meteo, "Weather city list...");
    }



    if (emux_wic64_supported()) {
      struct menu_item *wic = ui_menu_add_folder(parent, "WiC64");
      wic64_enable_item = ui_menu_add_toggle(MENU_WIC64_ENABLE, wic,
                                             "Enabled", wic64_config.enabled);
      wic64_server_item = ui_menu_add_text_field_limit(MENU_WIC64_SERVER, wic,
          "Default server", wic64_config.server, BMX_WIC64_SERVER_SIZE - 1);
      wic64_server_item->textfield_right_aligned = 1;
      wic64_timezone_item = ui_menu_add_multiple_choice(MENU_WIC64_TIMEZONE, wic,
                                                        "Time zone");
      set_wic64_timezone_choices();
      wic64_timeout_item = ui_menu_add_range(MENU_WIC64_TIMEOUT, wic,
          "Remote timeout (s)", 1, 255, 1, wic64_config.timeout);
      wic64_log_item = ui_menu_add_toggle(MENU_WIC64_LOG, wic,
                                          "Command logging", wic64_config.loglevel);
      wic64_reporting_item = ui_menu_add_multiple_choice(MENU_WIC64_REPORTING, wic,
                                                         "Network reporting");
      wic64_reporting_item->num_choices = 2;
      strcpy(wic64_reporting_item->choices[0], "Emulated SSID/RSSI");
      strcpy(wic64_reporting_item->choices[1], "Actual adapter");
      wic64_reporting_item->value = wic64_config.reporting.real;
      wic64_ssid_item = ui_menu_add_text_field_limit(MENU_WIC64_SSID, wic,
          "Emulated SSID", wic64_config.reporting.ssid, 32);
      wic64_ssid_item->textfield_right_aligned = 1;
      wic64_rssi_item = ui_menu_add_range(MENU_WIC64_RSSI, wic,
          "Emulated RSSI (dBm)", -127, 0, 1, wic64_config.reporting.rssi);
      ui_menu_add_button(MENU_WIC64_APPLY_RUNTIME, wic, "Apply");
      ui_menu_add_button(MENU_WIC64_APPLY, wic, "Save & Apply");
    }

    network_ip_address_item = ui_menu_add_button_with_value(
      MENU_ID_DO_NOTHING, parent, "IP Address", 0,
      " ", " ");
    network_ip_address_item->disabled = 1;

    smb_password_item = ui_menu_add_text_field_limit(
      MENU_SD_SHARING_PASSWORD, parent, "Sharing Password", "bmc64", 31);
    smb_password_item->textfield_right_aligned = 1;



    if (csdb_della_macchina()) {
      char e[64];
      snprintf(e, sizeof(e), "%s", csdb_email());
      csdb_email_item = ui_menu_add_text_field_limit(MENU_CSDB_EMAIL, parent, "CSDb E-mail", e, 63);
      csdb_email_item->textfield_right_aligned = 1;
      csdb_email_item->textfield_suggerimento = "Your e-mail for CSDb";
    }

    parent = wifi_settings_item = ui_menu_add_folder(parent, "WiFi Settings");
    wifi_ssid_item = ui_menu_add_text_field_limit(
      MENU_WIFI_SSID, parent, "WiFi SSID", "", 32);
    wifi_ssid_item->textfield_right_aligned = 1;
    wifi_security_item = ui_menu_add_multiple_choice(
      MENU_WIFI_SECURITY, parent, "WiFi Security");
    wifi_security_item->num_choices = 2;
    strcpy(wifi_security_item->choices[0], "WPA-PSK");
    strcpy(wifi_security_item->choices[1], "None");
    wifi_country_item = ui_menu_add_text_field_limit(
      MENU_WIFI_COUNTRY, parent, "WiFi Country Code", "US", 2);
    wifi_country_item->textfield_right_aligned = 1;
    wifi_country_item->textfield_code = 1;
    wifi_connect_item = ui_menu_add_button(MENU_WIFI_CONNECT, parent,
                         "Enter Password & Reboot");
    update_wifi_menu_enabled();

    circle_set_network_status_changed_handler(network_status_changed);
    menu_update_network_status();


    parent = ui_menu_add_folder(root, "NAS");
    nas_ip_item = ui_menu_add_text_field_limit(
      MENU_NAS_IP, parent, "NAS IP Address", "", 31);
    nas_ip_item->textfield_right_aligned = 1;
    nas_user_item = ui_menu_add_text_field_limit(
      MENU_NAS_USER, parent, "NAS User Name", "", 63);
    nas_user_item->textfield_right_aligned = 1;
    nas_password_item = ui_menu_add_text_field_limit(
      MENU_NAS_PASSWORD, parent, "NAS Password", "", 63);
    nas_password_item->textfield_right_aligned = 1;
    nas_protocol_item = ui_menu_add_multiple_choice(
      MENU_NAS_PROTOCOL, parent, "SMB Protocol");
    nas_protocol_item->num_choices = 6;
    nas_protocol_item->value = 0;
    strcpy(nas_protocol_item->choices[0], "Auto");
    strcpy(nas_protocol_item->choices[1], "SMB 2.0");
    strcpy(nas_protocol_item->choices[2], "SMB 2.1");
    strcpy(nas_protocol_item->choices[3], "SMB 3.0");
    strcpy(nas_protocol_item->choices[4], "SMB 3.0.2");
    strcpy(nas_protocol_item->choices[5], "SMB 3.1.1");


    nas_path_item = ui_menu_add_text_field_limit(
      MENU_NAS_PATH, parent, "NAS Path", "", 127);
    nas_path_item->textfield_right_aligned = 1;
    ui_menu_add_button(MENU_NAS_TEST, parent, "Test NAS Connection");
    ui_menu_add_button(MENU_FILE_MANAGER, root, "File Manager...");
    ui_menu_add_divider(root);
  }

  switch (emux_machine_class) {
    case BMC64_MACHINE_CLASS_PLUS4EMU:



     ui_menu_add_button(MENU_AUTOSTART, root, emux_mega65 ? "Autostart Prg/Disk..." : "Autostart Prg/Disk/Crt...");
     ui_menu_add_button(MENU_FAVOURITES, root, "Favourites...");
     ui_menu_add_button(MENU_LOADPRG, root, "Load .PRG File...");
     break;
    case BMC64_MACHINE_CLASS_PET:


     ui_menu_add_button(MENU_AUTOSTART, root, "Autostart Prg...");
     ui_menu_add_button(MENU_FAVOURITES, root, "Favourites...");
     aggiungi_prg_loading(root);
     break;
    default:
     cart_only_autostart =
         ui_menu_add_button(MENU_AUTOSTART, root, scritta_autostart());
     cart_only_preferiti =
         ui_menu_add_button(MENU_FAVOURITES, root, "Favourites...");
     preferiti_fuori_dal_lettore(root, cart_only_preferiti);
     emux_get_int(Setting_AutostartWarp, &tmp);
     cart_only_warp =
         ui_menu_add_toggle(MENU_AUTOSTART_WARP, root, "Autostart Warp", tmp);
     aggiungi_prg_loading(root);
     break;
  }

  machine_parent = ui_menu_add_folder(root, "Machine");
    emux_add_machine_options(machine_parent);
    ui_menu_add_button(MENU_FAVM_APRI, machine_parent, "Favourite Machines...");
    menu_build_machine_switch(machine_parent);

  drive_parent = ui_menu_add_folder(lettore_fuori(root), "Drives");
  cart_only_drives = drive_parent;
    // (-1) Options applicable to all drives
    emux_add_drive_option(drive_parent, -1);







    if (emux_machine_class != BMC64_MACHINE_CLASS_PET &&
        (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU || emux_mega65)) {
      int b;

      realdrive_log_item = ui_menu_add_toggle(
          MENU_REALDRIVE_LOG, drive_parent, "Real Drive Log", 0);














      realdrive_veloce_item = ui_menu_add_toggle(
          MENU_REALDRIVE_VELOCE, drive_parent, "Real Drive Fast Loading", 1);









      realdrive_commodore_item = ui_menu_add_multiple_choice(
          MENU_REALDRIVE_COMMODORE, drive_parent, "Drive on XUM1541");
      realdrive_commodore_item->num_choices = 3;
      strcpy(realdrive_commodore_item->choices[0], "Pi1541");
      strcpy(realdrive_commodore_item->choices[1], "Commodore");






      strcpy(realdrive_commodore_item->choices[2], "Pi1541 + Commodore");



      drive_commodore_cmdline = cmdline_cifra("drive_commodore");
      realdrive_commodore_item->value =
          (drive_commodore_cmdline == 1 || drive_commodore_cmdline == 2)
              ? drive_commodore_cmdline : 0;





      ui_menu_add_button(MENU_REALDRIVE_DIRECTORY, drive_parent,
                         "Directory of Drive on XUM1541");




      ui_menu_add_button(MENU_REALDRIVE_RECOVER, drive_parent,
                         "Reset Drive on XUM1541");




      ui_menu_add_button(MENU_REALDRIVE_TURBO, drive_parent,
                         "Real Drive: Try the fast loader");

      realdrive_respiro_item = ui_menu_add_multiple_choice(
          MENU_REALDRIVE_RESPIRO, drive_parent, "Fast Loader Pause");
      realdrive_respiro_item->num_choices = REALDRIVE_RESPIRI_NUM;
      for (b = 0; b < REALDRIVE_RESPIRI_NUM; b++) {
        if (realdrive_respiri[b] == 0) {
          snprintf(realdrive_respiro_item->choices[b], MAX_MENU_STR,
                   "0 (1541)");
        } else if (realdrive_respiri[b] == 1000) {
          snprintf(realdrive_respiro_item->choices[b], MAX_MENU_STR,
                   "1 ms (OpenCBM)");
        } else {
          snprintf(realdrive_respiro_item->choices[b], MAX_MENU_STR,
                   "%d ms", realdrive_respiri[b] / 1000);
        }
        realdrive_respiro_item->choice_ints[b] = realdrive_respiri[b];
      }
      realdrive_respiro_item->value = 0;
    }

    parent = ui_menu_add_folder(drive_parent, "Drive 8");
    ui_menu_add_button(MENU_ATTACH_DISK_8, parent, "Attach Disk...");
    ui_menu_add_button(MENU_DETACH_DISK_8, parent, "Detach Disk");
    if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
      voce_disco1[0][0] = ui_menu_add_button(MENU_ATTACH_DISK_8_1, parent, "Attach Disk 8:1...");
      voce_disco1[0][1] = ui_menu_add_button(MENU_DETACH_DISK_8_1, parent, "Detach Disk 8:1");
    }
    if (emux_machine_class != BMC64_MACHINE_CLASS_PET) {
     emux_get_int_1(Setting_IECDeviceN, &tmp, 8);
     voce_iec[0] = ui_menu_add_toggle(MENU_IECDEVICE_8, parent,
                                     "IEC FileSystem", tmp);
     ui_menu_add_button(MENU_IECDIR_8, parent, "Select IEC Dir...");
    }
    emux_add_drive_option(parent, 8);

    if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
      ui_menu_add_button(MENU_DRIVE_CHANGE_MODEL_8, parent, "Change Model...");
    }










  {
    parent = ui_menu_add_folder(drive_parent, "Drive 9");
    ui_menu_add_button(MENU_ATTACH_DISK_9, parent, "Attach Disk...");
    ui_menu_add_button(MENU_DETACH_DISK_9, parent, "Detach Disk");
    if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
      voce_disco1[1][0] = ui_menu_add_button(MENU_ATTACH_DISK_9_1, parent, "Attach Disk 9:1...");
      voce_disco1[1][1] = ui_menu_add_button(MENU_DETACH_DISK_9_1, parent, "Detach Disk 9:1");
    }
    if (emux_machine_class != BMC64_MACHINE_CLASS_PET) {
     emux_get_int_1(Setting_IECDeviceN, &tmp, 9);
     voce_iec[1] = ui_menu_add_toggle(MENU_IECDEVICE_9, parent,
                                     "IEC FileSystem", tmp);
     ui_menu_add_button(MENU_IECDIR_9, parent, "Select IEC Dir...");
    }
    emux_add_drive_option(parent, 9);

    if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
      ui_menu_add_button(MENU_DRIVE_CHANGE_MODEL_9, parent, "Change Model...");
    }

    parent = ui_menu_add_folder(drive_parent, "Drive 10");
    ui_menu_add_button(MENU_ATTACH_DISK_10, parent, "Attach Disk...");
    ui_menu_add_button(MENU_DETACH_DISK_10, parent, "Detach Disk");
    if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
      voce_disco1[2][0] = ui_menu_add_button(MENU_ATTACH_DISK_10_1, parent, "Attach Disk 10:1...");
      voce_disco1[2][1] = ui_menu_add_button(MENU_DETACH_DISK_10_1, parent, "Detach Disk 10:1");
    }

    if (emux_machine_class != BMC64_MACHINE_CLASS_PET && emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
     emux_get_int_1(Setting_IECDeviceN, &tmp, 10);
     voce_iec[2] = ui_menu_add_toggle(MENU_IECDEVICE_10, parent,
                                     "IEC FileSystem", tmp);
     ui_menu_add_button(MENU_IECDIR_10, parent, "Select IEC Dir...");
    }
    emux_add_drive_option(parent, 10);
    if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
      ui_menu_add_button(MENU_DRIVE_CHANGE_MODEL_10, parent, "Change Model...");
    }

    parent = ui_menu_add_folder(drive_parent, "Drive 11");
    ui_menu_add_button(MENU_ATTACH_DISK_11, parent, "Attach Disk...");
    ui_menu_add_button(MENU_DETACH_DISK_11, parent, "Detach Disk");
    if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
      voce_disco1[3][0] = ui_menu_add_button(MENU_ATTACH_DISK_11_1, parent, "Attach Disk 11:1...");
      voce_disco1[3][1] = ui_menu_add_button(MENU_DETACH_DISK_11_1, parent, "Detach Disk 11:1");
    }
    if (emux_machine_class != BMC64_MACHINE_CLASS_PET && emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
     emux_get_int_1(Setting_IECDeviceN, &tmp, 11);
     voce_iec[3] = ui_menu_add_toggle(MENU_IECDEVICE_11, parent,
                                     "IEC FileSystem", tmp);
     ui_menu_add_button(MENU_IECDIR_11, parent, "Select IEC Dir...");
    }
    emux_add_drive_option(parent, 11);
    if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
      ui_menu_add_button(MENU_DRIVE_CHANGE_MODEL_11, parent, "Change Model...");
    }
  }
  if (emux_mega65) {


    m65_togli(m65_figlia(drive_parent, "Drive 10"), "IEC FileSystem");
    m65_togli(m65_figlia(drive_parent, "Drive 10"), "Select IEC Dir...");
    m65_togli(m65_figlia(drive_parent, "Drive 11"), "IEC FileSystem");
    m65_togli(m65_figlia(drive_parent, "Drive 11"), "Select IEC Dir...");
    m65_togli(m65_figlia(drive_parent, "Drive 8"), "IEC FileSystem");
    m65_togli(m65_figlia(drive_parent, "Drive 8"), "Select IEC Dir...");
    m65_togli(m65_figlia(drive_parent, "Drive 9"), "IEC FileSystem");
    m65_togli(m65_figlia(drive_parent, "Drive 9"), "Select IEC Dir...");



    m65_togli(drive_parent, "Drive 8");
    m65_togli(drive_parent, "Drive 9");




    m65_togli(drive_parent, "Drive 10");
    m65_togli(drive_parent, "Drive 11");
  }


  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
    build_default_disk_menu(drive_parent);
  }

  build_dischi_tenuti_menu(drive_parent);
  if (emux_mega65) {
    m65_togli(m65_figlia(drive_parent, "Keep disks at boot"), "Drive 10");
    m65_togli(m65_figlia(drive_parent, "Keep disks at boot"), "Drive 11");


    m65_togli(drive_parent, "Keep disks at boot");
  }

  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
    ui_menu_add_button(MENU_DRIVE_CHANGE_ROM, drive_parent, "Change ROM...");
  }

  if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU) {
    if (!emux_mega65) {
      parent = ui_menu_add_folder(drive_parent, "Create empty Disk");
      ui_menu_add_button(MENU_CREATE_D64, parent, "D64...");
      ui_menu_add_button(MENU_CREATE_D81, parent, "D81...");
    }
  } else {
    parent = ui_menu_add_folder(drive_parent, "Create empty Disk");
      ui_menu_add_button(MENU_CREATE_D64, parent, "D64...");
      ui_menu_add_button(MENU_CREATE_D67, parent, "D67...");
      ui_menu_add_button(MENU_CREATE_D71, parent, "D71...");
      ui_menu_add_button(MENU_CREATE_D80, parent, "D80...");
      ui_menu_add_button(MENU_CREATE_D81, parent, "D81...");
      ui_menu_add_button(MENU_CREATE_D82, parent, "D82...");
      ui_menu_add_button(MENU_CREATE_D1M, parent, "D1M...");
      ui_menu_add_button(MENU_CREATE_D2M, parent, "D2M...");
      ui_menu_add_button(MENU_CREATE_D4M, parent, "D4M...");
      ui_menu_add_button(MENU_CREATE_G64, parent, "G64...");
      ui_menu_add_button(MENU_CREATE_G71, parent, "G71...");
      ui_menu_add_button(MENU_CREATE_P64, parent, "P64...");
      ui_menu_add_button(MENU_CREATE_X64, parent, "X64...");
      //ui_menu_add_button(MENU_CREATE_DHD, parent, "DHD..."); // VICE doesn't do this
  }

  parent = emux_add_cartridge_options(lettore_fuori(root));
  menu_c64u_voci(lettore_fuori(root));
  c64u_sid_voci(lettore_fuori(root));
  c64u_uci_voci(lettore_fuori(root));
  c64u_audio_voci(lettore_fuori(root));
  c64u_net_voci(lettore_fuori(root));
  c64u_596_voci(lettore_fuori(root));
  c64_uci_voci(lettore_fuori(root));



  if (emux_machine_class != BMC64_MACHINE_CLASS_C64DTV && emux_machine_class != BMC64_MACHINE_CLASS_SCPU64) {
  parent = ui_menu_add_folder(lettore_fuori(root), "Tape");
  cart_only_tape = parent;

    ui_menu_add_button(MENU_ATTACH_TAPE, parent, "Attach tape image...");
    ui_menu_add_button(MENU_DETACH_TAPE, parent, "Detach tape image");

    tape_parent = ui_menu_add_folder(parent, "Datasette controls (.tap)...");
    ui_menu_add_button(MENU_TAPE_START, tape_parent, "Play");
    ui_menu_add_button(MENU_TAPE_STOP, tape_parent, "Stop");
    ui_menu_add_button(MENU_TAPE_REWIND, tape_parent, "Rewind");
    ui_menu_add_button(MENU_TAPE_FASTFWD, tape_parent, "FastFwd");
    ui_menu_add_button(MENU_TAPE_RECORD, tape_parent, "Record");
    ui_menu_add_button(MENU_TAPE_RESET, tape_parent, "Reset");
    ui_menu_add_button(MENU_TAPE_RESET_COUNTER, tape_parent, "Reset Counter");
    emux_get_int(Setting_DatasetteResetWithCPU, &tmp);
    tape_reset_with_machine_item =
      ui_menu_add_toggle(MENU_TAPE_RESET_WITH_MACHINE, tape_parent,
                         "Reset Tape with Machine Reset", tmp);
    emux_add_tape_options(tape_parent);

    ui_menu_add_button(MENU_CREATE_TAP, parent, "Create empty Tape...");
  }
  if (emux_mega65) {
    m65_togli(lettore_fuori(root), "Tape");
  }
  stampante_voci(lettore_fuori(root));





  if (emux_machine_class == BMC64_MACHINE_CLASS_C64) {
    parent = ui_menu_add_folder(root, "SID Player");
    ui_menu_add_button(MENU_SID_PLAYER, parent, "Load .SID file...");
    ui_menu_add_button(MENU_SID_PLAYLIST, parent, "Play list...");
    ui_menu_add_button(MENU_SID_NEXT, parent, "Next tune");
    ui_menu_add_button(MENU_SID_PREV, parent, "Previous tune");
    ui_menu_add_button(MENU_SID_STOP, parent, "Stop and reset");

    sid_durata_item = ui_menu_add_multiple_choice(MENU_SID_TUNE_LENGTH, parent, "Default tune length");
    sid_durata_item->num_choices = 5;
    strcpy(sid_durata_item->choices[0], "1 min");
    strcpy(sid_durata_item->choices[1], "2 min");
    strcpy(sid_durata_item->choices[2], "3 min");
    strcpy(sid_durata_item->choices[3], "5 min");
    strcpy(sid_durata_item->choices[4], "10 min");
    sid_durata_item->value = 2;


    if (sid_preload_chiedi != NULL) {
      sid_preload_item = ui_menu_add_toggle(MENU_SID_PRELOAD, parent, "Preload next/prev file", 1);

      sid_preload_tutta_item = ui_menu_add_toggle(MENU_SID_PRELOAD_TUTTA, parent, "Preload whole folder", 1);
    }
    {
      int i;

      for (i = 0; i < SID_MOSTRA; i++) {
        sid_mostra_item[i] = ui_menu_add_toggle(MENU_SID_MOSTRA + i, parent, (char *)sid_mostra_voci[i].voce, sid_mostra_voci[i].prima);
        sid_mostra_item[i]->on_value_changed = sid_mostra_cambiata;
      }
    }
    ui_menu_add_divider(parent);
    sid_titolo_item = ui_menu_add_button(MENU_TEXT, parent, "");
    sid_autore_item = ui_menu_add_button(MENU_TEXT, parent, "");
    sid_diritti_item = ui_menu_add_button(MENU_TEXT, parent, "");
    sid_brano_item = ui_menu_add_button(MENU_TEXT, parent, "");
    sid_aggiorna_righe();
  }





  if (radio_sid_attiva()) {
    parent = ui_menu_add_folder(root, "Radio SID");
    radio_citta_item = ui_menu_add_text_field_limit(MENU_RADIO_CITTA, parent, "Weather city", radio_citta, 40);
    radio_citta_item->textfield_right_aligned = 1;
    radio_citta_item->textfield_suggerimento = "Insert your city here";
  }


  if (radio_sid_attiva()) {
    ui_menu_add_button(MENU_RADIO_CITTA_LISTA, parent, "Weather city list...");
    ui_menu_add_button(MENU_RADIO_STAZIONI, parent, "Station...");
  }

  ui_menu_add_divider(root);

  // TODO: Load/Save snapshot on PET is crashy. Figure out if upstream
  // has fixed this.
  if (emux_machine_class != BMC64_MACHINE_CLASS_PET) {
     parent = ui_menu_add_folder(root, "Snapshots");
     ui_menu_add_button(MENU_LOAD_SNAP, parent, "Load Snapshot...");
     ui_menu_add_button(MENU_SAVE_SNAP, parent, "Save Snapshot...");
  }
  if (emux_mega65) {
    m65_togli(root, "Snapshots");
  }

  video_parent = parent = ui_menu_add_folder(root, "Video");

  standard_voce(lettore_fuori(parent));





  scaling_interp_item = ui_menu_add_multiple_choice(
     MENU_SCALING_INTERPOLATION, lettore_fuori(parent), "Scaling Interpolation");
  scaling_interp_item->num_choices = 3;
  strcpy(scaling_interp_item->choices[0], "Off");
  strcpy(scaling_interp_item->choices[1], "Low");
  strcpy(scaling_interp_item->choices[2], "On");
  scaling_interp_item->choice_ints[0] = 0;
  scaling_interp_item->choice_ints[1] = 2;
  scaling_interp_item->choice_ints[2] = 1;
  scaling_interp_item->value = 2;





  pixel_filter_item = ui_menu_add_multiple_choice(
     MENU_PIXEL_FILTER, parent, "Pixel Filter");
  pixel_filter_item->num_choices = 3;
  strcpy(pixel_filter_item->choices[0], "Off");
  strcpy(pixel_filter_item->choices[1], "Scale2x");
  strcpy(pixel_filter_item->choices[2], "HQ2X");
  pixel_filter_item->value = 0;

  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
     // For C128, we split video options under video into VICII
     // and VDC submenus since there are two displays.  Otherwise,
     // when there is only one display, everything falls under
     // video directly.
     active_display_item = child =
        ui_menu_add_multiple_choice(MENU_ACTIVE_DISPLAY, parent,
           "Active Display");
     child->num_choices = 5;
     child->value = MENU_ACTIVE_DISPLAY_VICII;
     strcpy(child->choices[MENU_ACTIVE_DISPLAY_VICII], "VICII");
     strcpy(child->choices[MENU_ACTIVE_DISPLAY_VDC], "VDC");
     strcpy(child->choices[MENU_ACTIVE_DISPLAY_SIDE_BY_SIDE], "Side-By-Side");
     strcpy(child->choices[MENU_ACTIVE_DISPLAY_PIP], "PIP");







     strcpy(child->choices[MENU_ACTIVE_DISPLAY_DUE_HDMI], "Dual HDMI");











     if (circle_get_model() == 3) {
        active_display_item->num_choices = MENU_ACTIVE_DISPLAY_DUE_HDMI;
        secondo_hdmi_item = NULL;
     } else {
     secondo_hdmi_item = ui_menu_add_toggle(MENU_SECONDO_HDMI, parent,
         "Second Display Present", 0);
     due_hdmi_nel_giro();
     }

     pip_location_item = child =
        ui_menu_add_multiple_choice(MENU_PIP_LOCATION, parent,
           "PIP Location");
     child->num_choices = 4;
     child->value = MENU_PIP_TOP_RIGHT;
     strcpy(child->choices[MENU_PIP_TOP_LEFT], "Top Left");
     strcpy(child->choices[MENU_PIP_TOP_RIGHT], "Top Right");
     strcpy(child->choices[MENU_PIP_BOTTOM_RIGHT], "Bottom Right");
     strcpy(child->choices[MENU_PIP_BOTTOM_LEFT], "Bottom Left");

     pip_swapped_item =
        ui_menu_add_toggle(MENU_PIP_SWAPPED, parent, "Swap PIP", 0);
  }






  if (!is_composite() && risoluzione_hdmi_leggi() >= 0) {
    risoluzione_item = child =
       ui_menu_add_multiple_choice(MENU_RISOLUZIONE_HDMI, parent,
          "HDMI Resolution");
    child->num_choices = 2;
    strcpy(child->choices[0], "720p");
    strcpy(child->choices[1], "1080p");
    child->value = risoluzione_hdmi_leggi();
  }




  comp50_item = NULL;
  if (is_composite() && circle_composito_50125() >= 0) {
    comp50_item = child =
       ui_menu_add_multiple_choice(MENU_COMPOSITO_50125, parent,
          "Composite 50.125 Hz");
    child->num_choices = 2;
    strcpy(child->choices[0], "Off");
    strcpy(child->choices[1], "On");
    child->value = circle_composito_50125() > 0 ? 1 : 0;
  }





  if (comp50_item != NULL && circle_get_model() == 3) {
    struct menu_item **v = &parent->first_child;
    while (*v != NULL && *v != comp50_item) {
      v = &(*v)->next;
    }
    if (*v == comp50_item) {
      *v = comp50_item->next;
    }
    comp50_item = NULL;
  }















  if (!is_composite() && circle_get_model() != 3) {
    hdmi_principale_item = child =
       ui_menu_add_multiple_choice(MENU_HDMI_PRINCIPALE, parent,
          "Main HDMI Output");
    child->num_choices = 2;
    strcpy(child->choices[0], "HDMI 0");
    strcpy(child->choices[1], "HDMI 1");
    child->value = hdmi_principale_adesso();
  }









  if (!is_composite() && circle_get_model() != 3) {
    porta_vga_item = child =
       ui_menu_add_multiple_choice(MENU_PORTA_VGA, parent, "VGA Monitor On");
    child->num_choices = 3;
    strcpy(child->choices[0], "None");
    strcpy(child->choices[1], "HDMI 0");
    strcpy(child->choices[2], "HDMI 1");
    child->value = porta_vga_leggi() + 1;
  }

  if (emux_machine_class != BMC64_MACHINE_CLASS_C128) {
     use_scaling_params_item[0] = ui_menu_add_toggle_labels(
        MENU_USE_SCALING_PARAMS_0, parent, "Apply scaling params at boot", 1,
           "No","Yes");
  }







  static struct menu_item pi3_shader_nascosti;
  pi3_shader_nascosti.type = FOLDER;
  pi3_scanline_item = NULL;
  if (circle_get_model() == 3 && !is_composite() &&
      circle_scanline_possibile()) {
    pi3_scanline_item = ui_menu_add_multiple_choice(MENU_SCANLINE_PI3,
                                                    video_parent, "Scanlines");
    pi3_scanline_item->num_choices = 11;
    strcpy(pi3_scanline_item->choices[0], "Off");
    for (int i = 1; i < 11; i++) {
      snprintf(pi3_scanline_item->choices[i], MAX_MENU_STR, "%d%%", i * 10);
    }
    pi3_scanline_item->value = circle_scanline_scelta() / 10;
  }
  struct menu_item *shader = ui_menu_add_folder(
      circle_get_model() == 3 ? &pi3_shader_nascosti : video_parent,
      "CRT Shader");

     int crt_filter;
     emux_get_int(Setting_VideoFilter, &crt_filter);
     s_enable_shader_item =
        ui_menu_add_toggle_labels(MENU_SHADER_ENABLE, shader,
           "Enable CRT Shader?", crt_filter != MENU_VIDEO_FILTER_NONE, "No", "Yes");

     if (!allow_shader()) {
        s_enable_shader_item->value = 0;
        s_enable_shader_item->disabled = 1;
        strcpy (s_enable_shader_item->custom_toggle_label[0], "Disabled");
        strcpy (s_enable_shader_item->custom_toggle_label[1], "Disabled");
     }
#if RASPPI == 5




     s_pi5kms_voce = NULL;
     if (cmdline_cifra("pi5kms") != 1 && !fbl_stato_scalatore()) {
        ui_menu_add_button(MENU_TEXT, shader, "The Pi 5 scaler is off:");
        ui_menu_add_button(MENU_TEXT, shader, "no shader, slow Scaling Int.");
        s_pi5kms_voce = ui_menu_add_button(MENU_PI5KMS_ACCENDI, shader, "Turn the scaler on (reboot)");
        printf("[KMS287] lo scalatore e' spento (pi5kms %d in cmdline.txt): nel menu CRT Shader il perche' e la voce per "
               "riaccenderlo\n", cmdline_cifra("pi5kms"));
     }
#endif

     s_crt_preset_item = ui_menu_add_multiple_choice(
        MENU_SHADER_PRESET, shader, "Preset");
     populate_crt_preset_menu();
     if (!allow_shader()) {
        s_crt_preset_item->disabled = 1;
     }

     ui_menu_add_button(MENU_SHADER_SAVE_AS, shader, "Save as preset...");

     struct menu_item *geometry = ui_menu_add_folder(shader, "Geometry");
     struct menu_item *convergence = ui_menu_add_folder(shader, "Convergence");
     struct menu_item *scanlines = ui_menu_add_folder(shader, "Scanlines");
     struct menu_item *horizontal_filtering =
        ui_menu_add_folder(shader, "Horizontal Filtering");
     struct menu_item *edge_blur = ui_menu_add_folder(shader, "Edge Blur");
     struct menu_item *phosphor_mask = ui_menu_add_folder(shader, "Phosphor Mask");
     struct menu_item *bloom = ui_menu_add_folder(shader, "Bloom");
     struct menu_item *vignette = ui_menu_add_folder(shader, "Vignette");
     struct menu_item *uneven_illumination =
        ui_menu_add_folder(shader, "Uneven Illumination");
     struct menu_item *horizontal_jitter =
        ui_menu_add_folder(shader, "Horizontal Jitter");
     struct menu_item *composite_artifacts =
        ui_menu_add_folder(shader, "Composite Artifacts");
     struct menu_item *glass_reflection =
        ui_menu_add_folder(shader, "Glass Reflection");
     struct menu_item *rounded_screen_mask =
        ui_menu_add_folder(shader, "Rounded Screen Mask");
     struct menu_item *edge_glow = ui_menu_add_folder(shader, "Edge Glow");
     struct menu_item *noise = ui_menu_add_folder(shader, "Noise");
     struct menu_item *output_response =
        ui_menu_add_folder(shader, "Output Response");

     s_curvature_item =
       ui_menu_add_toggle(MENU_SHADER_CURVATURE, geometry, "Geometry", 0);

     s_curvature_x_item =
       ui_menu_add_range(MENU_SHADER_CURVATURE_X, geometry, "Horizontal Curvature",
          0, 100, 1, 10);

     s_curvature_y_item =
       ui_menu_add_range(MENU_SHADER_CURVATURE_Y, geometry, "Vertical Curvature",
          0, 100, 1, 15);

     s_skew_x_item = ui_menu_add_range(
        MENU_SHADER_SKEW_X, geometry, "Skew X", -100, 100, 1, 0);
     s_skew_y_item = ui_menu_add_range(
        MENU_SHADER_SKEW_Y, geometry, "Skew Y", -100, 100, 1, 0);
     s_trapezoid_item = ui_menu_add_range(
        MENU_SHADER_TRAPEZOID, geometry, "Trapezoid", -100, 100, 1, 0);
     s_rotation_item = ui_menu_add_range(
        MENU_SHADER_ROTATION, geometry, "Rotation", -100, 100, 1, 0);
     s_overscan_item = ui_menu_add_range(
        MENU_SHADER_OVERSCAN, geometry, "Overscan", 0, 100, 1, 0);

     s_convergence_item = ui_menu_add_toggle(
        MENU_SHADER_CONVERGENCE_ENABLE, convergence, "Convergence", 0);
     s_red_offset_x_item = ui_menu_add_range(
        MENU_SHADER_RED_OFFSET_X, convergence, "Red Offset X",
        -100, 100, 1, 25);
     s_red_offset_y_item = ui_menu_add_range(
        MENU_SHADER_RED_OFFSET_Y, convergence, "Red Offset Y",
        -100, 100, 1, 0);
     s_blue_offset_x_item = ui_menu_add_range(
        MENU_SHADER_BLUE_OFFSET_X, convergence, "Blue Offset X",
        -100, 100, 1, -25);
     s_blue_offset_y_item = ui_menu_add_range(
        MENU_SHADER_BLUE_OFFSET_Y, convergence, "Blue Offset Y",
        -100, 100, 1, 0);
     s_convergence_radial_strength_item = ui_menu_add_range(
        MENU_SHADER_CONVERGENCE_RADIAL_STRENGTH, convergence,
        "Radial Strength", 0, 100, 1, 25);

     s_scanlines_item =
        ui_menu_add_toggle(MENU_SHADER_SCANLINES, scanlines, "Scanlines", 1);

     s_scanline_weight_item =
        ui_menu_add_range(
           MENU_SHADER_SCANLINE_WEIGHT, scanlines, "Scanline Weight",
              0, 150, 1, 60);

     s_scanline_gap_brightness_item = ui_menu_add_range(
        MENU_SHADER_SCANLINE_GAP_BRIGHTNESS, scanlines, "Scanline Gap Brightness",
           0, 100, 1, 12);

     s_multisample_item =
        ui_menu_add_toggle(MENU_SHADER_MULTISAMPLE, scanlines, "Multisample", 1);

     s_horizontal_filtering_item = ui_menu_add_toggle(
        MENU_SHADER_HORIZONTAL_FILTERING, horizontal_filtering,
        "Horizontal Filtering", 1);

     s_sigma_x_item = ui_menu_add_range(
        MENU_SHADER_SIGMA_X, horizontal_filtering, "Sigma X",
           0, 100, 1, 50);

     s_edge_blur_item = ui_menu_add_toggle(
        MENU_SHADER_EDGE_BLUR_ENABLE, edge_blur, "Edge Blur", 0);
     s_edge_blur_strength_item = ui_menu_add_range(
        MENU_SHADER_EDGE_BLUR_STRENGTH, edge_blur, "Strength",
        0, 100, 1, 30);
     s_edge_blur_radius_item = ui_menu_add_range(
        MENU_SHADER_EDGE_BLUR_RADIUS, edge_blur, "Radius",
        0, 100, 1, 70);

     s_mask_enable_item =
        ui_menu_add_toggle(MENU_SHADER_MASK_ENABLE, phosphor_mask,
           "Phosphor Mask", 0);

     s_mask_item = ui_menu_add_multiple_choice(
        MENU_SHADER_MASK, phosphor_mask, "Mask Type");
     s_mask_item->num_choices = 2;
     s_mask_item->value = 0;
     strcpy(s_mask_item->choices[0], "Green/Magenta");
     strcpy(s_mask_item->choices[1], "Trinitron");

     s_mask_brightness_item = ui_menu_add_range(
        MENU_SHADER_MASK_BRIGHTNESS, phosphor_mask, "Mask Brightness",
           0, 100, 1, 70);

     s_bloom_item =
        ui_menu_add_toggle(MENU_SHADER_BLOOM_ENABLE, bloom, "Bloom", 1);

     s_bloom_factor_item = ui_menu_add_range(
        MENU_SHADER_BLOOM, bloom, "Bloom Factor",
           0, 500, 10, 150);

     s_vignette_item = ui_menu_add_toggle(
        MENU_SHADER_VIGNETTE_ENABLE, vignette, "Vignette", 0);
     s_vignette_strength_item = ui_menu_add_range(
        MENU_SHADER_VIGNETTE_STRENGTH, vignette, "Strength",
        0, 100, 1, 25);
     s_vignette_scale_item = ui_menu_add_range(
        MENU_SHADER_VIGNETTE_SCALE, vignette, "Scale", 0, 100, 1, 75);
     s_vignette_softness_item = ui_menu_add_range(
        MENU_SHADER_VIGNETTE_SOFTNESS, vignette, "Softness",
        0, 100, 1, 45);

     s_uneven_illumination_item = ui_menu_add_toggle(
        MENU_SHADER_UNEVEN_ILLUMINATION_ENABLE, uneven_illumination,
        "Uneven Illumination", 0);
     s_uneven_illumination_strength_item = ui_menu_add_range(
        MENU_SHADER_UNEVEN_ILLUMINATION_STRENGTH, uneven_illumination,
        "Strength", 0, 100, 1, 15);
     s_uneven_illumination_scale_item = ui_menu_add_range(
        MENU_SHADER_UNEVEN_ILLUMINATION_SCALE, uneven_illumination,
        "Scale", 0, 100, 1, 25);

     s_horizontal_jitter_item = ui_menu_add_toggle(
        MENU_SHADER_HORIZONTAL_JITTER_ENABLE, horizontal_jitter,
        "Horizontal Jitter", 0);
     s_horizontal_jitter_strength_item = ui_menu_add_range(
        MENU_SHADER_HORIZONTAL_JITTER_STRENGTH, horizontal_jitter,
        "Strength", 0, 100, 1, 10);
     s_horizontal_jitter_frequency_item = ui_menu_add_range(
        MENU_SHADER_HORIZONTAL_JITTER_FREQUENCY, horizontal_jitter,
        "Frequency", 0, 100, 1, 18);
     s_horizontal_jitter_speed_item = ui_menu_add_range(
        MENU_SHADER_HORIZONTAL_JITTER_SPEED, horizontal_jitter,
        "Speed", 0, 100, 1, 0);

     s_composite_artifacts_item = ui_menu_add_toggle(
        MENU_SHADER_COMPOSITE_ARTIFACTS_ENABLE, composite_artifacts,
        "Composite Artifacts", 0);
     s_composite_chroma_blur_item = ui_menu_add_range(
        MENU_SHADER_COMPOSITE_CHROMA_BLUR, composite_artifacts,
        "Chroma Blur", 0, 100, 1, 25);
     s_composite_luma_sharpen_item = ui_menu_add_range(
        MENU_SHADER_COMPOSITE_LUMA_SHARPEN, composite_artifacts,
        "Luma Sharpen", 0, 100, 1, 10);
     s_composite_color_bleed_item = ui_menu_add_range(
        MENU_SHADER_COMPOSITE_COLOR_BLEED, composite_artifacts,
        "Color Bleed", 0, 100, 1, 15);

     s_glass_reflection_item = ui_menu_add_toggle(
        MENU_SHADER_GLASS_REFLECTION_ENABLE, glass_reflection,
        "Glass Reflection", 0);
     s_glass_reflection_angle_item = ui_menu_add_range(
        MENU_SHADER_GLASS_REFLECTION_ANGLE, glass_reflection,
        "Angle", -60, 60, 1, -20);
     s_glass_reflection_width_item = ui_menu_add_range(
        MENU_SHADER_GLASS_REFLECTION_WIDTH, glass_reflection,
        "Width", 0, 100, 1, 25);
     s_glass_reflection_position_item = ui_menu_add_range(
        MENU_SHADER_GLASS_REFLECTION_POSITION, glass_reflection,
        "Position", 0, 100, 1, 35);

     s_rounded_screen_mask_item = ui_menu_add_toggle(
        MENU_SHADER_ROUNDED_SCREEN_MASK_ENABLE, rounded_screen_mask,
        "Rounded Screen Mask", 0);
     s_rounded_corner_radius_item = ui_menu_add_range(
        MENU_SHADER_ROUNDED_CORNER_RADIUS, rounded_screen_mask,
        "Corner Radius", 0, 100, 1, 20);
     s_rounded_border_softness_item = ui_menu_add_range(
        MENU_SHADER_ROUNDED_BORDER_SOFTNESS, rounded_screen_mask,
        "Border Softness", 0, 100, 1, 15);

     s_edge_glow_item = ui_menu_add_toggle(
        MENU_SHADER_EDGE_GLOW_ENABLE, edge_glow, "Edge Glow", 0);
     s_edge_glow_strength_item = ui_menu_add_range(
        MENU_SHADER_EDGE_GLOW_STRENGTH, edge_glow, "Strength",
        0, 100, 1, 15);
     s_edge_glow_width_item = ui_menu_add_range(
        MENU_SHADER_EDGE_GLOW_WIDTH, edge_glow, "Width",
        0, 100, 1, 20);

     s_noise_item = ui_menu_add_toggle(
        MENU_SHADER_NOISE_ENABLE, noise, "Noise", 0);
     s_luminance_noise_item = ui_menu_add_range(
        MENU_SHADER_LUMINANCE_NOISE, noise, "Luminance Noise",
        0, 100, 1, 10);
     s_chroma_noise_item = ui_menu_add_range(
        MENU_SHADER_CHROMA_NOISE, noise, "Chroma Noise",
        0, 100, 1, 8);
     s_noise_speed_item = ui_menu_add_range(
        MENU_SHADER_NOISE_SPEED, noise, "Speed", 0, 100, 1, 0);

     s_output_response_item =
        ui_menu_add_toggle(MENU_SHADER_OUTPUT_RESPONSE, output_response,
           "Output Response", 1);

     s_response_mode_item =
        ui_menu_add_multiple_choice(MENU_SHADER_GAMMA, output_response,
           "Response Mode");
     s_response_mode_item->num_choices = 2;
     s_response_mode_item->value = 1;
     strcpy(s_response_mode_item->choices[0], "Accurate");
     strcpy(s_response_mode_item->choices[1], "Fast");

     s_level_mapping_item =
        ui_menu_add_multiple_choice(MENU_SHADER_LEVEL_MAPPING, output_response,
           "Level Mapping");
     s_level_mapping_item->num_choices = 3;
     s_level_mapping_item->value = BMX_OUTPUT_LEVEL_MAPPING_CUBIC;
     strcpy(s_level_mapping_item->choices[0], "Linear");
     strcpy(s_level_mapping_item->choices[1], "Cubic");
     strcpy(s_level_mapping_item->choices[2], "Toe / Shoulder");

     s_input_gamma_item = ui_menu_add_range(
        MENU_SHADER_INPUT_GAMMA, output_response, "Input Gamma",
           0, 500, 10, 240);

     s_output_gamma_item = ui_menu_add_range(
        MENU_SHADER_OUTPUT_GAMMA, output_response, "Output Gamma",
           0, 500, 10, 220);

     s_response_saturation_item = ui_menu_add_range(
        MENU_SHADER_SATURATION, output_response, "Saturation",
           0, 100, 1, 100);

     s_black_level_item = ui_menu_add_range(
        MENU_SHADER_BLACK_LEVEL, output_response, "Black Level",
           0, 100, 1, 0);

     s_white_clip_item = ui_menu_add_range(
        MENU_SHADER_WHITE_CLIP, output_response, "White Clip",
           0, 100, 1, 100);

     ui_menu_add_button(MENU_SHADER_RESET_ALL, shader, "Reset");

  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
     parent = ui_menu_add_folder(video_parent, "VICII");
     use_scaling_params_item[0] = ui_menu_add_toggle_labels(
        MENU_USE_SCALING_PARAMS_0, parent, "Apply scaling params at boot", 1,
           "No","Yes");
  }

  palette_item[0] = emux_add_palette_options(MENU_COLOR_PALETTE_0, parent);
  c64u_vpl_voce(parent);

  child = ui_menu_add_folder(parent, "Color Adjustments...");

  brightness_item[0] =
      ui_menu_add_range(MENU_COLOR_BRIGHTNESS_0, child, "Brightness",
         0, 2000,
            10, emux_get_color_brightness(0));
  contrast_item[0] =
      ui_menu_add_range(MENU_COLOR_CONTRAST_0, child, "Contrast",
         0, 2000,
            10, emux_get_color_contrast(0));
  gamma_item[0] =
      ui_menu_add_range(MENU_COLOR_GAMMA_0, child, "Gamma",
         0, 4000,
            10, emux_get_color_gamma(0));
  tint_item[0] =
      ui_menu_add_range(MENU_COLOR_TINT_0, child, "Tint",
         0, 2000,
            10, emux_get_color_tint(0));
  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
     saturation_item[0] =
         ui_menu_add_range(MENU_COLOR_SATURATION_0, child, "Saturation",
            0, 2000,
               10, emux_get_color_saturation(0));
  } else {
     saturation_item[0] = (struct menu_item *)malloc(sizeof(struct menu_item));
     memset(saturation_item[0], 0, sizeof(struct menu_item));
  }

  ui_menu_add_button(MENU_COLOR_RESET_0, child, "Reset");
  if (emux_mega65) {
    m65_togli(parent, "Color Adjustments...");
  }

  int defaultHStretch;
  int defaultVStretch;
  if (emux_machine_class == BMC64_MACHINE_CLASS_VIC20) {
     defaultHStretch = DEFAULT_VIC_H_STRETCH;
     defaultVStretch = DEFAULT_VIC_V_STRETCH;
  } else {
     defaultHStretch = DEFAULT_VICII_H_STRETCH;
     defaultVStretch = DEFAULT_VICII_V_STRETCH;
  }

  h_center_item[0] =
      ui_menu_add_range(MENU_H_CENTER_0, parent, "H Center",
          -48, 48, 1, 0);
  v_center_item[0] =
      ui_menu_add_range(MENU_V_CENTER_0, parent, "V Center",
          -48, 48, 1, 0);
  h_border_item[0] =
      ui_menu_add_range(MENU_H_BORDER_0, parent, "H Border (px)",
          0, canvas_state[VIC_INDEX].max_border_w,
             1, canvas_state[VIC_INDEX].max_border_w);
  v_border_item[0] =
      ui_menu_add_range(MENU_V_BORDER_0, parent, "V Border (px)",
          0, canvas_state[VIC_INDEX].max_border_h,
             1, canvas_state[VIC_INDEX].max_border_h);
  child = h_stretch_item[0] =
      ui_menu_add_range(MENU_H_STRETCH_0, parent, "H Stretch Factor",
           500, canvas_state[VIC_INDEX].max_stretch_h ?
              canvas_state[VIC_INDEX].max_stretch_h : 1800,
                 5, defaultHStretch);
  child->divisor = 1000;
  child = v_stretch_item[0] =
      ui_menu_add_range(MENU_V_STRETCH_0, parent, "V Stretch Factor",
           500, 1000, 5, defaultVStretch);
  child->divisor = 1000;

  ui_menu_add_button(MENU_INTEGER_SCALE_W_0, parent, "Next H Integer Scale");
  ui_menu_add_button(MENU_INTEGER_SCALE_H_0, parent, "Next V Integer Scale");






  if (!is_composite()) {
    ui_menu_add_button(MENU_ASPECT_43_0, parent, "Aspect 4:3");
    ui_menu_add_button(MENU_ASPECT_169_0, parent, "Aspect 16:9");
  }

  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
     parent = ui_menu_add_folder(video_parent, "VDC");

     use_scaling_params_item[1] = ui_menu_add_toggle_labels(
        MENU_USE_SCALING_PARAMS_1, parent, "Apply scaling params at boot", 1,
           "No","Yes");

     palette_item[1] = emux_add_palette_options(MENU_COLOR_PALETTE_1, parent);

     child = ui_menu_add_folder(parent, "Color Adjustments...");

     brightness_item[1] =
         ui_menu_add_range(MENU_COLOR_BRIGHTNESS_1, child, "Brightness",
            0, 2000,
               10, emux_get_color_brightness(1));
     contrast_item[1] =
         ui_menu_add_range(MENU_COLOR_CONTRAST_1, child, "Contrast",
            0, 2000,
               10, emux_get_color_contrast(1));
     gamma_item[1] =
         ui_menu_add_range(MENU_COLOR_GAMMA_1, child, "Gamma",
            0, 4000,
               10, emux_get_color_gamma(1));
     tint_item[1] =
         ui_menu_add_range(MENU_COLOR_TINT_1, child, "Tint",
            0, 2000,
               10, emux_get_color_tint(1));

     if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
        saturation_item[1] =
            ui_menu_add_range(MENU_COLOR_SATURATION_1, child, "Saturation",
               0, 2000,
                  10, emux_get_color_saturation(1));
     } else {
        saturation_item[1] = (struct menu_item *)malloc(sizeof(struct menu_item));
        memset(saturation_item[1], 0, sizeof(struct menu_item));
     }

     ui_menu_add_button(MENU_COLOR_RESET_1, child, "Reset");

     h_center_item[1] =
         ui_menu_add_range(MENU_H_CENTER_1, parent, "H Center",
             -48, 48, 1, 0);
     v_center_item[1] =
         ui_menu_add_range(MENU_V_CENTER_1, parent, "V Center",
             -48, 48, 1, 0);
     h_border_item[1] =
         ui_menu_add_range(MENU_H_BORDER_1, parent, "H Border (px)",
             0, canvas_state[VDC_INDEX].max_border_w,
                1, canvas_state[VDC_INDEX].max_border_w);
     v_border_item[1] =
         ui_menu_add_range(MENU_V_BORDER_1, parent, "V Border (px)",
             0, canvas_state[VDC_INDEX].max_border_h,
                1, canvas_state[VDC_INDEX].max_border_h);
     child = h_stretch_item[1] =
         ui_menu_add_range(MENU_H_STRETCH_1, parent, "H Stretch Factor",
              500, canvas_state[VDC_INDEX].max_stretch_h ?
                 canvas_state[VDC_INDEX].max_stretch_h : 1800,
                    5, DEFAULT_VDC_H_STRETCH);
     child->divisor = 1000;
     child = v_stretch_item[1] =
         ui_menu_add_range(MENU_V_STRETCH_1, parent, "V Stretch Factor",
              500, 1000, 5, DEFAULT_VDC_V_STRETCH);
     child->divisor = 1000;

     ui_menu_add_button(MENU_INTEGER_SCALE_W_1, parent, "Next H Integer Scale");
     ui_menu_add_button(MENU_INTEGER_SCALE_H_1, parent, "Next V Integer Scale");

     if (!is_composite()) {
       ui_menu_add_button(MENU_ASPECT_43_1, parent, "Aspect 4:3");
       ui_menu_add_button(MENU_ASPECT_169_1, parent, "Aspect 16:9");
     }
  }

  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
     ui_menu_add_button(MENU_CALC_TIMING, video_parent,
                     "Custom HDMI/DPI mode timing calc...");
  }

  parent = ui_menu_add_folder(root, "Sound");

  volume_item = ui_menu_add_range(MENU_VOLUME, parent,
      "Volume ", 0, 100, 1, 100);






  audio_out_item = ui_menu_add_multiple_choice(MENU_AUDIO_OUT, parent,
                                               "Audio out");

  audio_out_scelte(audio_out_item, circle_ha_il_jack());
  audio_out_item->value = audio_out_indice(circle_uscita_audio());

  emux_add_sound_options(parent);

  parent = ui_menu_add_folder(root, "Keyboard");

  emux_add_keyboard_options(parent);

  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU || emux_mega65) {
    ui_menu_add_button(MENU_KEYBOARD_EDITOR, parent, "Mapping Editor...");
  }






  caps_led_item =
      ui_menu_add_multiple_choice(MENU_CAPS_LED, parent, "Caps Lock LED");
  caps_led_item->num_choices = 3;
  strcpy(caps_led_item->choices[0], "Shift Lock");
  strcpy(caps_led_item->choices[1], "Always On");
  strcpy(caps_led_item->choices[2], "Off");
  caps_led_item->value = 0;

  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
     c40_80_column_item = ui_menu_add_toggle_labels(
        MENU_40_80_COLUMN, parent, "40/80 Column", 1 /* default 40 col */,
        "Down","Up");
  }



  {
    int i;
    for (i = 0; i < TASTI_RAPIDI; i++) {
      child = hotkey_item[i] = ui_menu_add_multiple_choice(
          tasti_rapidi[i].menu_id, parent, tasti_rapidi[i].voce);
      child->value = tasti_rapidi[i].tasto == KEYCODE_F7 ? HOTKEY_CHOICE_MENU
                                                         : HOTKEY_CHOICE_NONE;
      set_hotkey_choices(child);
    }
  }




  if (emux_mega65 || machine_supports_mouse_type()) {


    static const struct { const char *nome; int tipo; } mouse[] = {
      {"1351", BMX_MOUSE_TYPE_1351}, {"NEOS", BMX_MOUSE_TYPE_NEOS}, {"Amiga", BMX_MOUSE_TYPE_AMIGA},
      {"Amiga to 1351", M65_MOUSE_TYPE_AMIGA_1351},
      {"Atari CX-22", BMX_MOUSE_TYPE_CX22}, {"Atari ST", BMX_MOUSE_TYPE_ST}, {"SmartMouse", BMX_MOUSE_TYPE_SMART},
      {"Micromys", BMX_MOUSE_TYPE_MICROMYS}, {"1350 (Joystick)", BMX_MOUSE_TYPE_DIGITAL}};
    int k;
    parent = ui_menu_add_folder(root, "Mouse");
    child = ui_menu_add_multiple_choice(MENU_MOUSE_TYPE, parent, "Type");
    child->num_choices = 0;
    for (k = 0; k < (int)(sizeof mouse / sizeof mouse[0]); ++k) {
      if (mouse[k].tipo == (emux_mega65 ? BMX_MOUSE_TYPE_SMART : M65_MOUSE_TYPE_AMIGA_1351)) {
        continue;
      }
      strcpy(child->choices[child->num_choices], mouse[k].nome);
      child->choice_ints[child->num_choices++] = mouse[k].tipo;
    }
    tmp = BMX_MOUSE_TYPE_DEFAULT;
    emux_get_int(Setting_MouseType, &tmp);
    child->value = 0;
    for (k = 0; k < child->num_choices; ++k) {
      if (child->choice_ints[k] == tmp) {
        child->value = k;
      }
    }
    tmp = 100;
    emux_get_int(Setting_MouseSensitivity, &tmp);
    ui_menu_add_range(MENU_MOUSE_SENSITIVITY, parent, "Sensitivity (%)",
                      10, 200, 10, tmp);
  }

  parent = ui_menu_add_folder(root, "Joyports");

  if (emu_get_num_joysticks() > 1) {
      ui_menu_add_button(MENU_SWAP_JOYSTICKS, parent, "Swap Joystick Ports");
  }

  port_1_menu_item = NULL;
  if (emu_get_num_joysticks() > 0) {
    port_1_menu_item = add_joyport_options(parent, 1);
  }
  port_2_menu_item = NULL;
  if (emu_get_num_joysticks() > 1) {
    port_2_menu_item = add_joyport_options(parent, 2);
  }




  spinner_sens_item = NULL;
  if (emux_machine_class == BMC64_MACHINE_CLASS_C64 ||
      emux_machine_class == BMC64_MACHINE_CLASS_C128 ||
      emux_machine_class == BMC64_MACHINE_CLASS_VIC20 || emux_mega65) {
    static const int percento[8] = {25, 50, 75, 100, 150, 200, 300, 400};
    int p;
    spinner_sens_item = ui_menu_add_multiple_choice(
        MENU_SPINNER_SENSITIVITY, parent, "Spinner Sensitivity");
    spinner_sens_item->num_choices = 8;
    spinner_sens_item->value = 3;
    for (p = 0; p < 8; p++) {
      snprintf(spinner_sens_item->choices[p], MAX_MENU_STR, "%d%%", percento[p]);
      spinner_sens_item->choice_ints[p] = percento[p];
    }
  }
  port_3_menu_item = NULL;
  port_4_menu_item = NULL;
  memset(port_v8_menu_item, 0, sizeof(port_v8_menu_item));

  emux_add_userport_joys(parent);

  ui_menu_add_button(MENU_USB_0_CONFIGURE, parent, "Configure USB Gamepad 1...");
  ui_menu_add_button(MENU_USB_1_CONFIGURE, parent, "Configure USB Gamepad 2...");
  ui_menu_add_button(MENU_USB_2_CONFIGURE, parent, "Configure USB Gamepad 3...");
  ui_menu_add_button(MENU_USB_3_CONFIGURE, parent, "Configure USB Gamepad 4...");

  for (j = 0; j < MAX_USB_BUTTONS; j++) {
    usb_button_bits[j] = 1 << j;
  }

  for (k = 0; k < MAX_USB_DEVICES; k++) {
    usb_gamepad_reset_to_defaults(k);
  }
  menu_usb_mapping_initialize();

  ui_menu_add_button(MENU_CONFIGURE_KEYSET1, parent, "Configure Keyset 1...");
  ui_menu_add_button(MENU_CONFIGURE_KEYSET2, parent, "Configure Keyset 2...");










  autofire_item[0] = autofire_item[1] = NULL;
  if (emu_get_num_joysticks() > 0 &&
      emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
    parent = ui_menu_add_folder(root, "Autofire");
    for (k = 0; k < emu_get_num_joysticks() && k < 2; k++) {
      autofire_item[k] = ui_menu_add_multiple_choice(
          k == 0 ? MENU_AUTOFIRE_1 : MENU_AUTOFIRE_2, parent,
          k == 0 ? "Port 1" : "Port 2");
      autofire_item[k]->num_choices = 3;
      strcpy(autofire_item[k]->choices[0], "Off");
      strcpy(autofire_item[k]->choices[1], "Slow");
      strcpy(autofire_item[k]->choices[2], "Fast");
      autofire_item[k]->value = 0;
    }
  }

  parent = ui_menu_add_folder(root, "GPIO");

  child = gpio_config_item =
      ui_menu_add_multiple_choice(MENU_GPIO_CONFIG, parent, "Config");
     child->num_choices = 6;
     child->value = 0;
     strcpy(child->choices[0], "Disabled");
     strcpy(child->choices[1], "#1 (Nav+Joy)");
     strcpy(child->choices[2], "#2 (Kyb+Joy)");
     strcpy(child->choices[3], "#3 (Waveshare Hat)");
     if (circle_gpio_outputs_enabled() &&
         emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU &&
         emux_machine_class != BMC64_MACHINE_CLASS_PLUS4) {
        strcpy(child->choices[4], "#4 (Userport+Joy)");
     } else {
        strcpy(child->choices[4], "#4 (N/A)");
     }
     strcpy(child->choices[5], "#5 (Custom)");
     child->choice_ints[0] = GPIO_CONFIG_DISABLED;
     child->choice_ints[1] = GPIO_CONFIG_NAV_JOY;
     child->choice_ints[2] = GPIO_CONFIG_KYB_JOY;
     child->choice_ints[3] = GPIO_CONFIG_WAVESHARE;
     child->choice_ints[4] = GPIO_CONFIG_USERPORT;
     child->choice_ints[5] = GPIO_CONFIG_CUSTOM;

     if (!circle_gpio_enabled()) {
        child->choice_disabled[1] = 1;
        child->choice_disabled[2] = 1;
        child->choice_disabled[3] = 1;
        child->choice_disabled[4] = 1;
        child->choice_disabled[5] = 1;
     }

     if (circle_gpio_enabled()) {
        ui_menu_add_button(MENU_CONFIGURE_GPIO,
                        parent, "Configure Custom GPIO...");
     }

  ui_menu_add_divider(root);

  parent = ui_menu_add_folder(root, "Prefs");


  {
    struct menu_item *screenshot_parent =
        ui_menu_add_folder(parent, "Screenshots");
    struct menu_item *bottone;
    screenshot_stage_item = ui_menu_add_multiple_choice(MENU_ID_DO_NOTHING,
        screenshot_parent, "Capture point");
    screenshot_stage_item->num_choices = 4;
    strcpy(screenshot_stage_item->choices[SCREENSHOT_EMULATOR], "Emulator");
    strcpy(screenshot_stage_item->choices[SCREENSHOT_SCALED], "Scaled");
    strcpy(screenshot_stage_item->choices[SCREENSHOT_CRT], "CRT");
    strcpy(screenshot_stage_item->choices[SCREENSHOT_SCREEN], "Screen");
    screenshot_stage_item->value = SCREENSHOT_CRT;
    screenshot_size_item = ui_menu_add_multiple_choice(MENU_ID_DO_NOTHING,
        screenshot_parent, "Size");
    screenshot_refresh_sizes();
    screenshot_format_item = ui_menu_add_multiple_choice(MENU_ID_DO_NOTHING,
        screenshot_parent, "Format");
    screenshot_format_item->num_choices = 2;
    strcpy(screenshot_format_item->choices[SCREENSHOT_FORMAT_PPM], "PPM");
    strcpy(screenshot_format_item->choices[SCREENSHOT_FORMAT_PNG], "PNG");
    screenshot_format_item->value = SCREENSHOT_FORMAT_PNG;
    bottone = ui_menu_add_button(MENU_SCREENSHOT_TAKE, screenshot_parent,
                                 "Take screenshot");
    bottone->on_value_changed = screenshot_from_menu;
  }



  const int rumori_nel_mixer = emux_c64u && emux_machine_class == BMC64_MACHINE_CLASS_C64;
  if ((emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU || emux_mega65) && !rumori_nel_mixer) {
    drive_sounds_item = ui_menu_add_toggle(MENU_DRIVE_SOUND_EMULATION, parent,
                                         "Drive sound emulation", 0);



    drive_sounds_vol_item =
        ui_menu_add_range(MENU_DRIVE_SOUND_EMULATION_VOLUME, parent,
                        "Drive sound emulation volume", 0, 4000, 250, 1000);
  }
  if (!rumori_nel_mixer && emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU &&
      emux_machine_class != BMC64_MACHINE_CLASS_SCPU64 &&
      emux_machine_class != BMC64_MACHINE_CLASS_C64DTV) {



    tape_sounds_item = ui_menu_add_toggle(MENU_TAPE_SOUND_EMULATION, parent,
                                         "Tape sound emulation", 0);
    tape_sounds_vol_item =
        ui_menu_add_range(MENU_TAPE_SOUND_EMULATION_VOLUME, parent,
                        "Tape sound emulation volume", 0, 4096, 256, 1024);
  }

  statusbar_item =
      ui_menu_add_multiple_choice(MENU_OVERLAY, parent, "Show Status Bar");
  statusbar_item->num_choices = 3;
  statusbar_item->value = 0;
  strcpy(statusbar_item->choices[OVERLAY_NEVER], "Never");
  strcpy(statusbar_item->choices[OVERLAY_ALWAYS], "Always");
  strcpy(statusbar_item->choices[OVERLAY_ON_ACTIVITY], "On Activity");

  statusbar_padding_item =
      ui_menu_add_range(MENU_OVERLAY_PADDING, parent, "Status Bar Padding",
          0, 64, 1, 0);

  statusbar_info_item =
      ui_menu_add_toggle(MENU_OVERLAY_INFO, parent,
          "Status Bar Line 2: temp/MHz/speed", 1);

  vkbd_transparency_item =
      ui_menu_add_range(MENU_VKBD_TRANSPARENCY, parent, "Keyboard Transparency %",
          0, 50, 1, 0);

  reset_confirm_item = ui_menu_add_toggle(MENU_RESET_CONFIRM, parent,
                                          "Confirm Reset from Emulator", 1);


  menu_mouse_item = ui_menu_add_toggle(MENU_MOUSE_NEL_MENU, parent, "Mouse in Menu", 1);

  invio_coda_item = ui_menu_add_multiple_choice(MENU_ID_DO_NOTHING, parent,
                                                "Enter shows name end");
  invio_coda_item->num_choices = 6;
  strcpy(invio_coda_item->choices[0], "Off");
  strcpy(invio_coda_item->choices[1], "100 ms");
  strcpy(invio_coda_item->choices[2], "250 ms");
  strcpy(invio_coda_item->choices[3], "500 ms");
  strcpy(invio_coda_item->choices[4], "750 ms");
  strcpy(invio_coda_item->choices[5], "1 s");
  invio_coda_item->choice_ints[0] = 0;
  invio_coda_item->choice_ints[1] = 100;
  invio_coda_item->choice_ints[2] = 250;
  invio_coda_item->choice_ints[3] = 500;
  invio_coda_item->choice_ints[4] = 750;
  invio_coda_item->choice_ints[5] = 1000;
  invio_coda_item->on_value_changed = invio_coda_cambiato;
  invio_coda_allinea();

  menu_scala_item = ui_menu_add_range(MENU_MENU_SCALE, parent, "Menu Scale %",
                                      UI_MENU_SCALE_MIN, UI_MENU_SCALE_MAX,
                                      UI_MENU_SCALE_STEP,
                                      ui_get_menu_scale_percent());
  menu_scala_item->ministep = UI_MENU_SCALE_FINE_STEP;
  menu_scala_item->on_value_changed = menu_scala_cambiata;
  menu_righe_item = ui_menu_add_range(MENU_MENU_ROW_GAP, parent, "Row Gap px",
                                      UI_MENU_ROW_GAP_MIN, UI_MENU_ROW_GAP_MAX,
                                      UI_MENU_ROW_GAP_STEP,
                                      ui_get_menu_row_gap());
  menu_righe_item->on_value_changed = menu_righe_cambiate;

  char emu_folder[16];
  char folder_emu[16];

  strcpy (emu_folder, files_sub_dir);
  strcat (emu_folder, "/dir");

  strcpy (folder_emu, "/dir");
  strcat (folder_emu, files_sub_dir);

  dir_convention_item = ui_menu_add_toggle_labels(
        MENU_DIR_CONVENTION, parent, "Look for files in", 0,
        folder_emu, emu_folder);





  if (emux_machine_class != BMC64_MACHINE_CLASS_PLUS4EMU) {
    drive_flush_item = ui_menu_add_multiple_choice(MENU_DRIVE_FLUSH, parent,
                                                   "Flush disk writes");
    drive_flush_item->num_choices = 3;
    strcpy(drive_flush_item->choices[DRIVE_FLUSH_ON_DETACH], "On detach");
    strcpy(drive_flush_item->choices[DRIVE_FLUSH_ON_WRITE], "On write");
    strcpy(drive_flush_item->choices[DRIVE_FLUSH_ON_WRITE_LOGGED],
           "On write (log)");
    drive_flush_item->value = DRIVE_FLUSH_ON_WRITE;
  }

  warp_item = ui_menu_add_toggle(MENU_WARP_MODE, root, "Warp Mode", 0);

  // This is an undocumented feature for now. Keep invisible unless it
  // is activated by cmdline.txt
  if (raspi_demo_mode) {
    ui_menu_add_toggle(MENU_DEMO_MODE, root, "Demo Mode", raspi_demo_mode);
  }

  parent = ui_menu_add_folder(root, "Reset");
  ui_menu_add_button(MENU_SOFT_RESET, parent, "Soft Reset");
  ui_menu_add_button(MENU_HARD_RESET, parent, "Hard Reset");






  parent = ui_menu_add_folder(root, "System options");



  ui_menu_add_button(MENU_REBOOT_PI, parent, "Reboot BMC64-NG");
  ui_menu_add_button(MENU_POWEROFF, parent, "Power Off BMC64-NG");






  if (circle_get_model() == 3 || circle_get_model() == 4 ||
      circle_get_model() == 5) {
    build_overclock_menu(root);
  }

  ui_menu_add_button(MENU_SAVE_SETTINGS, root, "Save settings");

  ui_set_on_value_changed_callback(menu_value_changed);
  ui_tasto_nella_lista = ricerca_tasto;
  ui_campo_scritto = ricerca_campo_scritto;
  ui_dopo_i_tasti = ricerca_dopo_i_tasti;

  int settings_loaded = load_settings();
  c64u_rete_dal_c64();
  prg_loading_allinea();
  voci_disco1_aggiorna_tutte();
  nas_carica();
  apply_startup_crt_preset(settings_loaded);
  remember_crt_parameters();



  {
     int tv_righe = 0;
     if (schermo_da_tv(FB_LAYER_VIC, &tv_righe)) {
        switch_standard_gemello(tv_righe == 480);
     }
     geo_uso_controlla(VIC_INDEX, defaultHStretch, defaultVStretch);
     if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
        geo_uso_controlla(VDC_INDEX, DEFAULT_VDC_H_STRETCH, DEFAULT_VDC_V_STRETCH);
     }
  }
  if (is_composite()) {
     geo_comp_controlla();
     geo_composito_all_avvio();
  } else if (use_scaling_params_item[0]->value) {
     if (!do_use_int_scaling(FB_LAYER_VIC, 1 /* silent */)) {
        scala_non_applicata(FB_LAYER_VIC, VIC_INDEX);
     } else {
        schermo_sd_come_composito();
     }
  } else {
     c64u_righe_vere();
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128 &&
         use_scaling_params_item[1]->value) {
     if (!do_use_int_scaling(FB_LAYER_VDC, 1 /* silent */)) {
        scala_non_applicata(FB_LAYER_VDC, VDC_INDEX);
     }
  }

  // Apply shader params
  if (!allow_shader()) {
    s_enable_shader_item->value = 0;
    emux_set_int(Setting_VideoFilter, MENU_VIDEO_FILTER_NONE);
  }
  sanity_check_shader_params();
  handle_shader_param_change();

  set_current_dir_names();

  circle_set_volume(volume_item->value);

  if (palette_item[0] != NULL) {
    emux_change_palette(0, palette_item[0]->value);
  }

  if (c64u_vpl_item != NULL && c64u_vpl_file[0] != '\0') {
    char c64u_vpl_avvio[64];
    snprintf(c64u_vpl_avvio, sizeof(c64u_vpl_avvio), "%s", c64u_vpl_file);
    if (!c64u_vpl_applica(c64u_vpl_avvio, 0)) {
      c64u_vpl_file[0] = '\0';
      c64u_vpl_voce_valore();
    }
  }
  if (c64u_audio_voce != NULL) {
    c64u_audio_applica(c64u_audio);
  }
  if (c64u_uci_voce != NULL) {
    c64u_uci_applica(c64u_uci);
  }
  if (c64u_vol_voce[0] != NULL) {
    c64u_vol_applica_tutti();
  }
  c64_uci_avvio();
  c64u_net_applica();
  c64u_sid_applica();
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128 &&
      palette_item[1] != NULL) {
    emux_change_palette(1, palette_item[1]->value);
  }
  ui_set_hotkeys();
  ui_set_joy_devs();
  ui_set_joy_items();

  do_video_settings(FB_LAYER_VIC);
  circle_set_interpolation(scaling_interp_mode());
  if (pixel_filter_item != NULL) {
    circle_set_pixel_filter(pixel_filter_item->value);
  }

  // If we were saved with the 80 column key down, let's make the
  // active display the VDC.  If this is not wanted, we'll need
  // another flag to control this behavior.  But this is probably
  // what most people want.
  if (emux_machine_class == BMC64_MACHINE_CLASS_C128 &&
      c40_80_column_item->value == 0 &&
      active_display_item->value == MENU_ACTIVE_DISPLAY_VICII) {
    active_display_item->value = MENU_ACTIVE_DISPLAY_VDC;
    vdc_enabled = 1;
    vic_enabled = 0;
  }

  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {
     do_video_settings(FB_LAYER_VDC);
  }
  refresh_crt_shader_runtime();
  overlay_init(statusbar_padding_item->value,
               c40_80_column_item ? c40_80_column_item->value : 1,
               vkbd_transparency_item->value);
  overlay_set_info_line(statusbar_info_item->value);







  if (statusbar_always()) {
    overlay_statusbar_enable();
  }









  if (emux_machine_class == BMC64_MACHINE_CLASS_C128) {












    due_hdmi_nel_giro();
    display_all_avvio = 1;
    menu_value_changed(active_display_item);
    display_all_avvio = 0;
  }



  apply_cartridge_only();
  max_menu(root);

  emux_set_joy_pot_x(0, pot_x_high_value);
  emux_set_joy_pot_x(1, pot_x_high_value);
  emux_set_joy_pot_y(0, pot_y_high_value);
  emux_set_joy_pot_y(1, pot_y_high_value);

  emux_set_video_cache(0);
  emux_set_hw_scale(0);

  // This can somehow get turned off. Make sure its always 1.
  emux_set_int(Setting_Datasette, 1);


  emux_set_int_1(Setting_FileSystemDeviceN, 1, 8);
  emux_set_int_1(Setting_FileSystemDeviceN, 1, 9);
  emux_set_int_1(Setting_FileSystemDeviceN, 1, 10);
  emux_set_int_1(Setting_FileSystemDeviceN, 1, 11);




  if (realdrive_log_item != NULL) {
    emux_set_real_drive_log(realdrive_log_item->value);
  }

  if (caps_led_item != NULL) {
    circle_caps_led_modo(caps_led_item->value);
  }


  if (realdrive_veloce_item != NULL) {
    emux_set_real_drive_veloce(realdrive_veloce_item->value);
  }



  if (realdrive_commodore_item != NULL) {
    if (drive_commodore_da_settings) {


      drive_commodore_da_settings = 0;
      realdrive_commodore_item->value = 1;
      if (cmdline_opzione("drive_commodore", "1") == 0) {
        drive_commodore_cmdline = 1;
        printf("[XUM] Drive on XUM1541: il Commodore dei settings ora in "
               "cmdline.txt, per tutte le macchine\n");
      }
    }
    emux_set_real_drive_commodore(realdrive_commodore_item->value);
  }




  for (int u = 8; u <= 11; u++) {
    if (real_drive_wanted[u - 8]) {




      emux_want_real_drive(u);
    }
  }

  // Restore last iec dirs for all drives
  const char *tmpf;
  emux_get_string_1(Setting_FSDeviceNDir, &tmpf, 8);
  strcpy (last_iec_dir[0], tmpf);
  emux_get_string_1(Setting_FSDeviceNDir, &tmpf, 9);
  strcpy (last_iec_dir[1], tmpf);
  emux_get_string_1(Setting_FSDeviceNDir, &tmpf, 10);
  strcpy (last_iec_dir[2], tmpf);
  emux_get_string_1(Setting_FSDeviceNDir, &tmpf, 11);
  strcpy (last_iec_dir[3], tmpf);

  {
    extern void menu_c64u_come_sul_c64u(struct menu_item *radice);
    menu_c64u_come_sul_c64u(lettore_fuori(root));
  }
}













static struct menu_item *c64u_324_cartella(struct menu_item *padre, const char *nome) {
  struct menu_item *f;
  for (f = padre->first_child; f != NULL; f = f->next) {
    if (f->type == FOLDER && strcmp(f->name, nome) == 0) {
      return f;
    }
  }
  return NULL;
}


static int c64u_324_stacca(struct menu_item *padre, struct menu_item *voce) {
  struct menu_item *p;
  if (padre == NULL || voce == NULL) {
    return 0;
  }
  if (padre->first_child == voce) {
    padre->first_child = voce->next;
    voce->next = NULL;
    return 1;
  }
  for (p = padre->first_child; p != NULL; p = p->next) {
    if (p->next == voce) {
      p->next = voce->next;
      voce->next = NULL;
      return 1;
    }
  }
  return 0;
}


static void c64u_324_metti(struct menu_item *padre, struct menu_item *voce, struct menu_item *prima) {
  struct menu_item *p;
  voce->next = NULL;
  if (padre->first_child == NULL) {
    padre->first_child = voce;
    return;
  }
  if (prima != NULL && padre->first_child == prima) {
    voce->next = prima;
    padre->first_child = voce;
    return;
  }
  for (p = padre->first_child; p->next != NULL; p = p->next) {
    if (prima != NULL && p->next == prima) {
      voce->next = prima;
      p->next = voce;
      return;
    }
  }
  p->next = voce;
}


static struct menu_item *c64u_324_padre(struct menu_item *cartella, struct menu_item *voce, int livello) {
  struct menu_item *f, *q;
  if (cartella == NULL || livello > 8) {
    return NULL;
  }
  for (f = cartella->first_child; f != NULL; f = f->next) {
    if (f == voce) {
      return cartella;
    }
    if (f->type == FOLDER && (q = c64u_324_padre(f, voce, livello + 1)) != NULL) {
      return q;
    }
  }
  return NULL;
}

void menu_c64u_come_sul_c64u(struct menu_item *radice) {
  struct menu_item *c[8], *turbo, *vc, *fw, *p, *dopo;
  int i;

  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || radice == NULL) {
    return;
  }
  turbo = c64u_324_cartella(radice, "C64U Turbo");
  if (turbo == NULL) {
    printf("[C64U] menu: la cartella C64U Turbo non c'e', le cartelle restano come sono\n");
    return;
  }

  dopo = NULL;
  for (p = radice->first_child; p != NULL; p = p->next) {
    if (p->type == FOLDER && (p == turbo || strcmp(p->name, "SID Addressing") == 0 || strcmp(p->name, "Audio Mixer") == 0 ||
                              strcmp(p->name, "UltiSID Configuration") == 0 || strcmp(p->name, "SID Player Behavior") == 0 ||
                              strcmp(p->name, "C64 and Cartridge Settings") == 0)) {
      dopo = p->next;
    }
  }
  snprintf(turbo->name, sizeof(turbo->name), "%s", "Turbo Settings");

  if (c64u_reg_item != NULL && c64u_324_stacca(turbo, c64u_reg_item)) {
    c64u_324_metti(turbo, c64u_reg_item, turbo->first_child);
  }

  fw = NULL;
  if (c64u_fw_item != NULL || c64u_fwf_item != NULL) {



    fw = ui_menu_add_folder(radice, "C64U Firmware (Experimental)");
    if (fw != NULL) {
      c64u_324_stacca(radice, fw);
      if (c64u_fw_item != NULL && c64u_324_stacca(turbo, c64u_fw_item)) {
        c64u_324_metti(fw, c64u_fw_item, NULL);
      }
      if (c64u_fwf_item != NULL && c64u_324_stacca(turbo, c64u_fwf_item)) {
        c64u_324_metti(fw, c64u_fwf_item, NULL);
      }
    }
  }

  vc = NULL;
  if (c64u_vpl_item != NULL) {
    p = c64u_324_padre(radice, c64u_vpl_item, 0);
    if (p != NULL) {
      vc = ui_menu_add_folder(radice, "Video Configuration");
      if (vc != NULL) {
        c64u_324_stacca(radice, vc);
        if (c64u_324_stacca(p, c64u_vpl_item)) {
          c64u_324_metti(vc, c64u_vpl_item, NULL);
        }
      }
    }
  }

  if (vc != NULL && standard_item != NULL) {
    p = c64u_324_padre(radice, standard_item, 0);
    if (p != NULL && c64u_324_stacca(p, standard_item)) {
      c64u_324_metti(vc, standard_item, vc->first_child);
    }
  }

  c[0] = vc;
  c[1] = c64u_324_cartella(radice, "Audio Mixer");
  c[2] = c64u_324_cartella(radice, "C64 and Cartridge Settings");
  c[3] = turbo;
  c[4] = c64u_324_cartella(radice, "SID Addressing");

  c[5] = c64u_324_cartella(radice, "UltiSID Configuration");
  c[6] = c64u_324_cartella(radice, "SID Player Behavior");
  c[7] = fw;
  for (i = 0; i < 8; i++) {
    if (c[i] != NULL) {
      c64u_324_stacca(radice, c[i]);
    }
  }
  for (i = 0; i < 8; i++) {
    if (c[i] != NULL) {
      c64u_324_metti(radice, c[i], dopo);
    }
  }
  printf("[C64U] menu come sul C64U: Video Configuration%s, Turbo Settings (Turbo Control, CPU Speed, Badline Timing), "
         "C64U Firmware%s\n", vc != NULL && vc->first_child != NULL ? " (Palette Definition)" : " no",
         fw != NULL && fw->first_child != NULL ? " (C64U Firmware, Firmware file)" : " no");
}






#define C64U_400_NOME "C64 Ultimate Settings"


#define C64U_400_QUANTE 12
#define C64U_400_TUTTE (C64U_400_QUANTE + 1)
static const char *const c64u_400_cartelle[C64U_400_TUTTE] = {"SID Player Behavior",
                                                               "Video Configuration", "Audio Mixer", "ROMs", "REU",
                                                               "Memory Configuration", "C64 and Cartridge Settings",
                                                               "Volumes", "Turbo Settings", "SID Addressing",
                                                               "UltiSID Configuration",
                                                               "Network Services",
                                                               "C64U Firmware (Experimental)"};


static struct menu_item *c64u_400_trova(const char *nome) {
  struct menu_item *f, *u;
  if (menu_radice == NULL) {
    return NULL;
  }
  f = c64u_324_cartella(menu_radice, nome);
  if (f == NULL && (u = c64u_324_cartella(menu_radice, C64U_400_NOME)) != NULL) {
    f = c64u_324_cartella(u, nome);
  }
  return f;
}

void menu_c64u_una_cartella(void) {
  struct menu_item *c[C64U_400_TUTTE + 3], *u, *p, *dove = NULL;
  int i, n = 0;

  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || sid_macchina || menu_radice == NULL ||
      c64u_324_cartella(menu_radice, C64U_400_NOME) != NULL) {
    return;
  }


  for (p = menu_radice->first_child; p != NULL && n < C64U_400_TUTTE + 3; p = p->next) {
    int del_c64u = p == c64u_uci_voce || p == c64u_uci_nome_voce || p == c64u_audio_voce;
    for (i = 0; !del_c64u && p->type == FOLDER && i < C64U_400_TUTTE; i++) {
      if (strcmp(p->name, c64u_400_cartelle[i]) == 0) {
        del_c64u = 1;
      }
    }
    if (del_c64u) {
      if (n == 0) {
        dove = p;
      }
      c[n++] = p;
    }
  }
  if (n == 0) {
    printf("[C64U] menu: nessuna cartella del C64U, %s non serve\n", C64U_400_NOME);
    return;
  }
  u = ui_menu_add_folder(menu_radice, C64U_400_NOME);
  if (u == NULL) {
    return;
  }
  c64u_324_stacca(menu_radice, u);
  c64u_324_metti(menu_radice, u, dove);


  for (i = 0; i < n; i++) {
    if (c[i] == c64u_uci_voce || c[i] == c64u_uci_nome_voce || c[i] == c64u_audio_voce) {
      continue;
    }
    c64u_324_stacca(menu_radice, c[i]);
    c64u_324_metti(u, c[i], NULL);
  }
  for (i = 0; i < n; i++) {
    if (c[i] == c64u_uci_voce) {
      c64u_324_stacca(menu_radice, c[i]);
      c64u_324_metti(u, c[i], NULL);
    }
  }
  for (i = 0; i < n; i++) {
    if (c[i] == c64u_uci_nome_voce) {
      c64u_324_stacca(menu_radice, c[i]);
      c64u_324_metti(u, c[i], NULL);
    }
  }
  for (i = 0; i < n; i++) {
    if (c[i] == c64u_audio_voce) {
      c64u_324_stacca(menu_radice, c[i]);
      c64u_324_metti(u, c[i], NULL);
    }
  }
  {
    struct menu_item *ultima = u->first_child;
    while (ultima != NULL && ultima->next != NULL) {
      ultima = ultima->next;
    }
    printf("[C64U] menu: %s con %d cartelle (%s ... %s)\n", C64U_400_NOME, n,
           u->first_child != NULL ? u->first_child->name : "-", ultima != NULL ? ultima->name : "-");
  }
  if (c64u_net_voce[0] != NULL) {
    ui_menu_add_divider(u);
    p = ui_menu_add_button(MENU_C64U_RESET_FLASH, u, "Reset from Flash");
    if (p != NULL) {
      p->on_value_changed = c64u_678_dal_flash;
    }
  }
}




































































static int c64u_325_sposta_figlie(struct menu_item *da, struct menu_item *a) {
  struct menu_item *p;
  int n = 0;
  if (da == NULL || a == NULL || da == a) {
    return 0;
  }
  while ((p = da->first_child) != NULL) {
    da->first_child = p->next;
    c64u_324_metti(a, p, NULL);
    n++;
  }
  return n;
}

void menu_c64u_memoria_come_sul_c64u(void) {
  struct menu_item *radice, *mc, *mac, *roms, *reu, *cs, *turbo, *p;
  int n_rom = 0, n_reu = 0, n_cs = 0;

  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || sid_macchina || menu_radice == NULL) {
    return;
  }
  radice = menu_radice;
  turbo = c64u_324_cartella(radice, "Turbo Settings");
  if (turbo == NULL || c64u_324_cartella(radice, "ROMs") != NULL) {
    printf("[C64U] menu: %s, ROMs resta com'e'\n",
           turbo == NULL ? "la cartella Turbo Settings non c'e'" : "ROMs c'e' gia'");
    return;
  }




  mc = ui_menu_add_folder(radice, "ROMs");
  if (mc == NULL) {
    return;
  }
  c64u_324_stacca(radice, mc);

  mac = c64u_324_cartella(radice, "Machine");
  roms = mac != NULL ? c64u_324_cartella(mac, "ROMs...") : NULL;
  n_rom = c64u_325_sposta_figlie(roms, mc);
  if (roms != NULL && roms->first_child == NULL) {
    c64u_324_stacca(mac, roms);
  }

  c64u_324_metti(radice, mc, turbo);


  reu = c64u_324_cartella(radice, "Ram Expansion Unit (REU)");
  if (reu != NULL) {
    c64u_324_stacca(radice, reu);
    if (reu->first_child != NULL) {
      for (p = reu->first_child; p != NULL; p = p->next) {
        n_reu++;
        if (strcmp(p->name, "REU Size") == 0) {
          snprintf(p->name, sizeof(p->name), "%s", "Size");
        }
      }
      snprintf(reu->name, sizeof(reu->name), "%s", "REU");
      c64u_324_metti(radice, reu, turbo);
    }
  }

  cs = c64u_324_cartella(radice, "C64 and Cartridge Settings");
  if (cs != NULL) {
    while ((p = cs->first_child) != NULL) {
      cs->first_child = p->next;
      c64u_324_metti(radice, p, turbo);
      n_cs++;
    }
    c64u_324_stacca(radice, cs);
  }
  printf("[C64U] menu come sul C64U: ROMs (%d ROM), REU (%d voci) e %d voci di C64 and Cartridge Settings al primo livello\n",
         n_rom, n_reu, n_cs);
}




























































































int statusbar_never(void) {
  return statusbar_item->value == OVERLAY_NEVER;
}

int statusbar_always(void) {
  return statusbar_item->value == OVERLAY_ALWAYS || statusbar_forced;
}






static int clock_scalabile(void) {
  static int chiesto = 0;
  static int si = 0;
  if (!chiesto) {


    struct ocx_valori ocx;
    ocx_current(&ocx);
    si = (overclock_current() == 0 && gpuclock_current() == 0 &&
          ocx.core == OCX_AUTO && ocx.v3d == OCX_AUTO);
    chiesto = 1;
  }
  return si;
}




static unsigned arm_hz_pieno = 0;

unsigned menu_arm_hz_pieno(void) {
  if (arm_hz_pieno == 0) {
    arm_hz_pieno = circle_get_arm_clock();
  }
  return arm_hz_pieno;
}





static unsigned long guai_audio(void) {
  return (unsigned long)raspi_snd_cambi + raspi_snd_assenze +
         raspi_snd_tagliati + raspi_snd_scartati;
}

extern int menu_vel_lento;
// Stuff to do when menu is activated


extern void raspi_carico_diag(void) __attribute__((weak));
extern void raspi_menu_chiuso(void) __attribute__((weak));

void menu_about_to_activate() {
  if (emux_stampante_sulla_scheda != NULL) {
    emux_stampante_sulla_scheda(1);
    stampante_mostra();
  }
  uscita_avvisata = 0;
  c64u_519_menu_aperto();
  screenshot_refresh_sizes();



  {
    static int diag_schermo_fatta = 0;

    extern unsigned bmc_righe_boot_nuove(void);

    extern unsigned kbd_tasti_col_gs;
    static unsigned gs_scritti = 0;
    static unsigned long guai_scritti = 0;
    if (!diag_schermo_fatta) {
      diag_schermo_fatta = 1;
      gs_scritti = kbd_tasti_col_gs;
      guai_scritti = guai_audio();
      circle_diag_schermo("alla prima apertura del menu");
      circle_diag_audio("alla prima apertura del menu");
    } else if (kbd_tasti_col_gs != gs_scritti) {
      gs_scritti = kbd_tasti_col_gs;
      circle_diag_schermo("a un'altra apertura del menu, col C64 GS");
    } else if (guai_audio() != guai_scritti) {




      guai_scritti = guai_audio();
      circle_diag_audio("a un'altra apertura del menu, dopo un guaio");
    } else if (menu_vel_lento) {


      menu_vel_lento = 0;
      circle_diag_schermo("a un'altra apertura del menu, dopo un menu F12 lento");
    } else if (bmc_righe_boot_nuove() > 0) {





      circle_diag_schermo("a un'altra apertura del menu");
    }
  }
  if (raspi_carico_diag != NULL) {
    raspi_carico_diag();
  }
  ui_lettore_sid_menu(1);
  emux_menu_about_to_activate();
  menu_modem_aggiorna();
  emux_get_int(Setting_WarpMode, &warp_item->value);
  menu_update_meter();
  risoluzione_dal_file = RISOLUZIONE_DA_LEGGERE;
  if (clock_scalabile()) {
    menu_arm_hz_pieno();
    circle_cpu_slow(1);
  }
}

// Stuff to do before going back to emulator
void menu_about_to_deactivate() {


  rimetti_voci_riavvio(-1);
  if (clock_scalabile()) {
    circle_cpu_slow(0);
  }
  if (raspi_menu_chiuso != NULL) {
    raspi_menu_chiuso();
  }
  ui_lettore_sid_menu(0);
}
















static int attesa_stato = 0;
static int attesa_passi = 0;



#define ATTESA_POSTI 6
static struct {
  int turno;
  struct menu_item *vero;
  struct menu_item copia;
} attesa_posto[ATTESA_POSTI];
static int attesa_turno = 0;
int menu_attesa_riquadro = 0;
static int attesa_ora = 0;

int menu_attesa_aspetta(void) {
  int i;

  for (i = 0; i < ATTESA_POSTI; i++) {
    if (attesa_posto[i].turno != 0) {
      return attesa_posto[i].copia.id;
    }
  }
  return 0;
}
static char attesa_testo[32];

static void attesa_avviso(const char *testo) {
  snprintf(attesa_testo, sizeof(attesa_testo), "%s", testo);
  overlay_avviso(attesa_testo);
  ui_lettore_sid_avviso(attesa_testo);
  attesa_stato = 1;
}

static void menu_attesa_brano(int passo) {
  attesa_passi += passo;
  attesa_avviso(passo > 0 ? "NEXT TUNE: WAIT UP TO 20S" : "PREV TUNE: WAIT UP TO 20S");
}

int menu_attesa_rimanda(struct menu_item *item) {
  int i, k = -1;

  if (attesa_ora) {
    return 0;
  }
  for (i = 0; i < ATTESA_POSTI; i++) {
    if (attesa_posto[i].turno != 0 && attesa_posto[i].copia.id == item->id && attesa_posto[i].copia.sub_id == item->sub_id) {
      k = i;
      break;
    }
    if (attesa_posto[i].turno == 0 && k < 0) {
      k = i;
    }
  }
  if (k < 0) {
    return 0;
  }
  attesa_posto[k].copia = *item;
  attesa_posto[k].vero = menu_attesa_riquadro ? NULL : item;
  attesa_posto[k].turno = ++attesa_turno;
  attesa_avviso("SID: WAIT UP TO 20S");
  return 1;
}

extern void emux_sid_voci_allinea(void) __attribute__((weak));

static void attesa_fai(void) {
  if (attesa_passi != 0) {
    int p = attesa_passi;
    attesa_passi = 0;
    emux_sid_brano(p);
    sid_aggiorna_righe();
  }
  while (menu_attesa_aspetta()) {
    int i, k = -1, riquadro;

    for (i = 0; i < ATTESA_POSTI; i++) {
      if (attesa_posto[i].turno != 0 && (k < 0 || attesa_posto[i].turno < attesa_posto[k].turno)) {
        k = i;
      }
    }
    riquadro = attesa_posto[k].vero == NULL;
    attesa_posto[k].turno = 0;
    attesa_ora = 1;
    emux_handle_menu_change(riquadro ? &attesa_posto[k].copia : attesa_posto[k].vero);
    attesa_ora = 0;
    if (riquadro && emux_sid_voci_allinea != NULL) {
      emux_sid_voci_allinea();
    }
  }
}

void menu_attesa_quadro(void) {
  if (attesa_stato == 0 || ui_enabled) {
    return;
  }
  if (attesa_stato == 1) {


    overlay_avviso(attesa_testo);
    ui_lettore_sid_avviso(attesa_testo);
    attesa_stato = 2;



    return;
  }
  attesa_stato = 0;



  attesa_fai();
  overlay_avviso(attesa_testo);
}

static void menu_attesa_subito(void) {
  if (menu_attesa_aspetta() || attesa_passi != 0) {



    attesa_fai();
  }
}













static int tasto_sid_c_e(void) {
  if (emux_machine_class != BMC64_MACHINE_CLASS_C64) {
    overlay_avviso("NO SID PLAYER ON THIS MACHINE");
    return 0;
  }
  if (emux_sid_quanti_brani() <= 0) {
    overlay_avviso("NO SID LOADED");
    return 0;
  }
  return 1;
}

extern int ui_lettore_sid_pausa_attesa_via(void);
extern int ui_lettore_sid_salto_in_pausa(void);

static void tasto_sid_brano(int passo) {
  char avviso[32];

  if (!tasto_sid_c_e()) {
    return;
  }
  emu_sid_in_pausa = 0;
  ui_lettore_sid_pausa_attesa_via();
  menu_attesa_brano(passo);
  snprintf(avviso, sizeof(avviso), "TUNE %d/%d: WAIT UP TO 15S", emux_sid_quale_brano(),
           emux_sid_quanti_brani());
  (void) avviso;
}








extern int ui_lettore_sid_salta_in_pausa(int secondi);
extern int ui_lettore_sid_pausa_attesa_via(void);


static void tasto_sid_avviso(const char *testo);

static void tasto_sid_salto(int secondi) {
  if (!tasto_sid_c_e()) {
    return;
  }
  if (emu_sid_in_pausa) {
    emu_sid_in_pausa = 0;
    if (ui_lettore_sid_salta_in_pausa(secondi) < 0) {
      emu_sid_in_pausa = 1;
      return;
    }
  } else if (ui_lettore_sid_salta(secondi) < 0) {
    return;
  }
  tasto_sid_avviso(secondi > 0 ? "+10 SEC" : "-10 SEC");
}


void menu_sid_pausa_di_nuovo(void) {
  emu_sid_in_pausa = 1;
  emux_trap_main_loop(emu_sid_pausa_trap, NULL);
}






static char lista_attesa[PREFERITI_LUNGO];

static void menu_attesa_file(const char *percorso, const char *avviso) {
  snprintf(lista_attesa, sizeof(lista_attesa), "%s", percorso);
  attesa_passi = 0;
  attesa_avviso(avviso);
}




static void tasto_sid_file(int passo) {
  const char *avviso = passo > 0 ? "NEXT FILE: WAIT UP TO 20S" : "PREV FILE: WAIT UP TO 20S";

  if (!tasto_sid_c_e()) {
    return;
  }
  emu_sid_in_pausa = 0;
  ui_lettore_sid_pausa_attesa_via();
  if (lista_ora >= 0) {
    lista_vai(lista_ora + passo, avviso);
  } else {
    sid_cartella_vai(passo, avviso);
  }
}



static void tasto_sid_caso(void) {
  const char *avviso = "RANDOM FILE: WAIT UP TO 20S";

  if (!tasto_sid_c_e()) {
    return;
  }
  emu_sid_in_pausa = 0;
  ui_lettore_sid_pausa_attesa_via();
  if (lista_ora >= 0) {
    if (lista_n < 0) {
      lista_leggi();
    }
    lista_vai(altro_a_caso(lista_n, lista_ora), avviso);
  } else {
    sid_cartella_vai(0, avviso);
  }
}





void menu_sid_lista_quadro(int secondi) {
  int d;

  if (lista_attesa[0] != '\0') {
    if (attesa_stato == 0 && !ui_enabled) {
      char p[PREFERITI_LUNGO];
      snprintf(p, sizeof(p), "%s", lista_attesa);
      lista_attesa[0] = '\0';
      sid_carica_ora(p);
    }
    return;
  }
  if (lista_ora < 0 || secondi < 0 || ui_enabled || emu_sid_in_pausa || ui_lettore_sid_salto_in_pausa() || attesa_stato != 0) {
    return;
  }
  d = sid_durata_ora();
  if (secondi >= d) {
    printf("[LISTA] %d s su %d: il file dopo\n", secondi, d);
    lista_vai(lista_ora + 1, "NEXT FILE: WAIT UP TO 20S");
  }
}







static char radio_attesa[PREFERITI_LUNGO];
static int radio_brano_voluto;

void menu_radio_carica(const char *percorso, int brano, const char *avviso) {
  snprintf(radio_attesa, sizeof(radio_attesa), "%s", percorso);
  radio_brano_voluto = brano;
  attesa_passi = 0;
  attesa_avviso(avviso);
}






static int radio_motore = -1;
extern int emux_sid_motore_scelto(void) __attribute__((weak));
extern void emux_sid_motore_scegli(int fp) __attribute__((weak));

void menu_radio_quadro(void) {
  char perc[PREFERITI_LUNGO];
  int ok, ora, p;

  if (radio_attesa[0] == '\0' || attesa_stato != 0 || ui_enabled) {
    return;
  }
  snprintf(perc, sizeof(perc), "%s", radio_attesa);
  radio_attesa[0] = '\0';
  lista_ora = -1;
  emu_sid_in_pausa = 0;
  if (radio_motore >= 0 && emux_sid_motore_scegli) {
    emux_sid_motore_scegli(radio_motore);
  }
  ok = sid_carica_ora(perc) == 0;
  if (ok && radio_brano_voluto > 0 && radio_brano_voluto <= emux_sid_quanti_brani()) {
    ora = emux_sid_quale_brano();
    if (ora < 1) {
      ora = sid_partenza;
    }
    if (radio_brano_voluto != ora) {

      p = radio_brano_voluto - ora;
      emux_sid_brano(p);
      sid_aggiorna_righe();
    }
  }
  printf("[RADIO] DeepSID: '%s' %s, brano %d di %d\n", perc, ok ? "suona" : "non suona", emux_sid_quale_brano(),
         emux_sid_quanti_brani());
  radio_sid_caricato(ok);
}

void menu_radio_ferma_sid(void) {
  radio_attesa[0] = '\0';
  attesa_passi = 0;
  emu_sid_in_pausa = 0;
  sid_lista_ferma();
  emux_sid_ferma();
  sid_aggiorna_righe();
}

int menu_sid_durata_ora(void) {
  return sid_durata_ora();
}








































































































































































































































































































































































































































































































































































































































static void tasto_sid_pausa(void) {
  if (!tasto_sid_c_e()) {
    return;
  }
  if (emu_sid_in_pausa) {

    emu_sid_in_pausa = 0;
    overlay_avviso("TUNE PLAYING");
    return;
  }
  if (ui_lettore_sid_pausa_attesa_via()) {
    overlay_avviso("TUNE PLAYING");
    return;
  }
  emu_sid_in_pausa = 1;
  overlay_avviso("TUNE PAUSED");
  emux_trap_main_loop(emu_sid_pausa_trap, NULL);
}


static int tasti_lettore_ripresa = 0;

static void tasti_lettore_chiusa(struct menu_item *vecchia, struct menu_item *nuova) {
  const int r = tasti_lettore_ripresa;

  (void)vecchia;
  (void)nuova;
  tasti_lettore_ripresa = 0;
  if (r == 1) {
    if (radio_sid_in_pausa()) {
      radio_sid_pausa();
    }
  } else if (r == 2 && emux_sid_quanti_brani() > 0) {
    emu_sid_in_pausa = 1;
    emux_trap_main_loop(emu_sid_pausa_trap, NULL);
  }
}

static int tasti_lettore_tasto(struct menu_item *pagina, struct menu_item *voce, long key) {
  (void)pagina;
  (void)voce;
  if (key != KEYCODE_a) {
    return 0;
  }
  ui_pop_all_and_toggle();
  return 1;
}

static void tasto_apre_i_tasti(void) {
  const int in_pausa = emu_sid_in_pausa;
  struct menu_item *pagina;

  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    return;
  }
  if (!ui_lettore_sid_a_schermo()) {
    return;
  }
  ui_lettore_sid_a_premuta();
  tasti_lettore_ripresa = in_pausa ? 2 : 0;
  if (radio_sid_mp3() && !radio_sid_in_pausa()) {
    radio_sid_pausa();
    tasti_lettore_ripresa = 1;
  }
  ui_pop_all_and_toggle();
  pagina = pagina_tasti_lettore();
  if (pagina != NULL) {
    pagina->on_popped_off = tasti_lettore_chiusa;
    pagina->key_listener_func = tasti_lettore_tasto;
  }
  ui_esc_chiude_tutto = 1;
}

static void menu_quick_func_dentro(int button_assignment);








static void tasto_sid_avviso(const char *testo) {
  overlay_avviso(testo);
  ui_lettore_sid_avviso(testo);
}





static int sid_numeri = 0;
static unsigned long sid_uscita_da = 0;

static void tasto_sid_voce(int i);
static void tasto_sid_muta(int s);
static void tasto_sid_lato(int s);

int menu_sid_numeri(void) {
  return sid_numeri;
}

void menu_sid_numeri_da_capo(void) {
  sid_numeri = 0;
  sid_uscita_da = 0;
}

static void tasto_sid_numeri(void) {
  static const char *const nomi[3] = { "1-0: SID ON/OFF", "1-0: SIDE L C R", "1-0 - +: VOICE ON/OFF" };

  if (!tasto_sid_c_e()) {
    return;
  }
  sid_numeri = (sid_numeri + 1) % (ui_lettore_sid_quanti() > 4 ? 2 : 3);
  tasto_sid_avviso(nomi[sid_numeri]);
}

static void tasto_sid_numero(int n) {
  if (sid_numeri == 2 && ui_lettore_sid_quanti() > 4) {
    sid_numeri = 0;
  }
  if (sid_numeri == 2) {
    tasto_sid_voce(n);
  } else if (n < 10) {
    if (sid_numeri == 1) {
      tasto_sid_lato(n);
    } else {
      tasto_sid_muta(n);
    }
  }
}


static void tasto_sid_esci(void) {
  const unsigned long ora = circle_get_ticks();

  if (!tasto_sid_c_e()) {
    return;
  }
  if (sid_uscita_da != 0 && ora - sid_uscita_da < 3000000ul) {
    sid_uscita_da = 0;
    menu_quick_func_dentro(BTN_ASSIGN_SID_FERMA);
    return;
  }
  sid_uscita_da = ora != 0 ? ora : 1;
  tasto_sid_avviso("Q AGAIN TO EXIT");
}

static void tasto_sid_voce(int i) {
  char avviso[24];
  int mute;

  if (!tasto_sid_c_e()) {
    return;
  }




  if (ui_lettore_sid_quanti() > 4) {
    snprintf(avviso, sizeof(avviso), "%s1-%d: SID ON/OFF", radio_sid_attiva() ? "ALT+" : "", ui_lettore_sid_quanti() % 10);
    tasto_sid_avviso(avviso);
    return;
  }
  if (i / 3 >= ui_lettore_sid_quanti()) {
    snprintf(avviso, sizeof(avviso), "NO SID %d IN THIS TUNE", i / 3 + 1);
    tasto_sid_avviso(avviso);
    return;
  }
  mute = emux_sid_voci_mute() ^ (1 << i);
  emux_sid_voci_imposta(mute);
  snprintf(avviso, sizeof(avviso), "VOICE %d %s", i + 1,
           (mute & (1 << i)) ? "OFF" : "ON");
  tasto_sid_avviso(avviso);
}

static void tasto_sid_muta(int s) {
  char avviso[24];
  const int tre = 7 << (s * 3);
  int mute;

  if (!tasto_sid_c_e()) {
    return;
  }
  if (s >= ui_lettore_sid_quanti()) {
    snprintf(avviso, sizeof(avviso), "NO SID %d IN THIS TUNE", s + 1);
    tasto_sid_avviso(avviso);
    return;
  }

  mute = emux_sid_voci_mute();
  mute = (mute & tre) == tre ? (mute & ~tre) : (mute | tre);
  emux_sid_voci_imposta(mute);
  snprintf(avviso, sizeof(avviso), "SID %d %s", s + 1,
           (mute & tre) ? "OFF" : "ON");
  tasto_sid_avviso(avviso);
}






static void tasto_sid_lato(int s) {
  static const char *const nomi[3] = { "LEFT", "CENTER", "RIGHT" };
  char avviso[24];
  int lato;

  if (!tasto_sid_c_e()) {
    return;
  }
  if (s >= ui_lettore_sid_quanti()) {
    snprintf(avviso, sizeof(avviso), "NO SID %d IN THIS TUNE", s + 1);
    tasto_sid_avviso(avviso);
    return;
  }
  lato = emux_sid_lato_cambia(s);
  if (lato < 0 || lato > 2) {
    tasto_sid_avviso(c64u_sid_nel_lettore == 2 ? "SIDES: SEE AUDIO MIXER" : "CHANNELS: MONO");
    return;
  }
  snprintf(avviso, sizeof(avviso), "SID %d %s", s + 1, nomi[lato]);
  tasto_sid_avviso(avviso);
}










extern const char *emux_sid_motore_cambia(void) __attribute__((weak));

static void tasto_sid_motore(void) {
  const char *nome = NULL;

  if (!tasto_sid_c_e()) {
    return;
  }
  if (emux_sid_motore_cambia) {
    nome = emux_sid_motore_cambia();
  }
  if (nome == NULL) {
    nome = "NO reSIDfp HERE";
  }



  overlay_avviso(nome);
  ui_lettore_sid_motore(nome);
}



static void tasto_sid_filtro(void) {
  char avviso[24];

  if (!tasto_sid_c_e()) {
    return;
  }
  if (c64u_sid_lettore_us(-1) != 1) {
    ui_lettore_sid_motore("FILTER: ULTISID ONLY");
    return;
  }
  c64u_lettore_curva = ((c64u_lettore_curva >= 0 ? c64u_lettore_curva : c64u_us[0][0]) + 1) % 7;
  c64u_sid_applica();
  snprintf(avviso, sizeof(avviso), "FILTER: %s", c64u_us_curve[c64u_lettore_curva]);
  overlay_avviso(avviso);
  ui_lettore_sid_motore(avviso);
}

static void tasto_sid_mostra(int cosa) {
  static const char *nomi[3] = { "VU METERS", "TIME", "TUNE INFO" };
  char avviso[24];
  int si;



  if (!radio_sid_attiva() && !tasto_sid_c_e()) {
    return;
  }
  si = ui_lettore_sid_mostra(cosa);
  if (sid_mostra_item[cosa] != NULL) {
    sid_mostra_item[cosa]->value = si;
  }
  snprintf(avviso, sizeof(avviso), "%s %s", cosa == 2 && radio_sid_attiva() ? "STATION INFO" : nomi[cosa], si ? "ON" : "OFF");
  tasto_sid_avviso(avviso);
}


static void tasto_sid_strumenti(void) {
  if (radio_sid_attiva() && radio_sid_mp3()) {
    tasto_sid_avviso("SID STATIONS ONLY");
    return;
  }
  if (tasto_sid_c_e()) {
    const int si = ui_lettore_sid_strumenti();

    if (sid_mostra_item[3] != NULL) {
      sid_mostra_item[3]->value = si;
    }
    tasto_sid_avviso(si ? "INSTRUMENT NAMES" : "SID MODELS");
  }
}


static void tasto_sid_canali(void) {
  if (tasto_sid_c_e() && emux_canali_cambia != NULL && emux_canali_cambia() >= 0) {
    ui_lettore_sid_da_rifare();
  }
}




static void tasto_sid_velocita(int di) {
  char avviso[32];
  int p;

  if (!tasto_sid_c_e() || bmc_velocita_sid_voluta == NULL || bmc_velocita_sid_imposta == NULL) {
    return;
  }
  p = bmc_velocita_sid_voluta() + di;
  p = p < 50 ? 50 : p > 200 ? 200 : p;
  bmc_velocita_sid_imposta(p);
  snprintf(avviso, sizeof(avviso), "SPEED %d%%", p);
  tasto_sid_avviso(avviso);
  ui_lettore_sid_da_rifare();
}


static void tasto_sid_riverbero(void) {
  static const char *const nomi[] = {"REVERB OFF", "REVERB MIN", "REVERB MID", "REVERB MAX"};

  if (emux_riverbero_metti != NULL && emux_riverbero_metti((bmc_riverbero_livello + 1) & 3) >= 0) {
    tasto_sid_avviso(nomi[bmc_riverbero_livello & 3]);
    ui_lettore_sid_da_rifare();
  }
}




static const char *nome_del_tasto_rapido(int b) {



  if ((b >= BTN_ASSIGN_MODELLO8_NONE && b <= BTN_ASSIGN_MODELLO8_VERO) ||
      (b >= BTN_ASSIGN_MODELLO9_NONE && b <= BTN_ASSIGN_MODELLO9_VERO)) {
    return "modello di drive";
  }
  switch (b) {
    case BTN_ASSIGN_OVERLAY_2:        return "barra di stato";
    case BTN_ASSIGN_OVERLAY_INFO_2:   return "seconda riga della barra";
    case BTN_ASSIGN_ASPETTO_2:        return "proporzioni dello schermo";
    case BTN_ASSIGN_ATTACH_DISK_8_2:
    case BTN_ASSIGN_ATTACH_DISK_9_2:  return "monta un dischetto";
    case BTN_ASSIGN_DETACH_DISK_8_2:
    case BTN_ASSIGN_DETACH_DISK_9_2:  return "smonta il dischetto";
    case BTN_ASSIGN_ATTACH_CART_2:
    case BTN_ASSIGN_DETACH_CART_2:    return "la cartuccia";
    case BTN_ASSIGN_ATTACH_TAPE_2:
    case BTN_ASSIGN_DETACH_TAPE_2:    return "il nastro";
    case BTN_ASSIGN_AUTOSTART_2:      return "autostart";
    case BTN_ASSIGN_RESET_HARD:
    case BTN_ASSIGN_RESET_HARD2:      return "reset duro";
    case BTN_ASSIGN_RESET_SOFT:
    case BTN_ASSIGN_RESET_SOFT2:      return "reset morbido";
    case BTN_ASSIGN_WARP:             return "warp";
    case BTN_ASSIGN_REU_2:            return "REU accesa/spenta";
    case BTN_ASSIGN_SID_2:            return "lettore di SID";
    case BTN_ASSIGN_SID_FERMA:        return "SID fermo e reset";
    case BTN_ASSIGN_REU_MISURA:       return "misura della REU";
    case BTN_ASSIGN_REU_MONTA:        return "immagine della REU";
    case BTN_ASSIGN_REU_SMONTA:       return "immagine della REU via";
    case BTN_ASSIGN_SID_PREV:         return "brano del SID di prima";
    case BTN_ASSIGN_SID_NEXT:         return "brano del SID dopo";
    case BTN_ASSIGN_SID_FILE_PREV:    return "file del SID di prima";
    case BTN_ASSIGN_SID_FILE_NEXT:    return "file del SID dopo";
    case BTN_ASSIGN_SID_CASO:         return "un file del SID o una stazione a caso";
    case BTN_ASSIGN_SID_TASTI:        return "la pagina coi tasti del lettore";
    case BTN_ASSIGN_SID_FILTRO:       return "la curva del filtro dell'UltiSID";
    case BTN_ASSIGN_SYSTEM_MODE:      return "System Mode 50/60 Hz";
    case BTN_ASSIGN_JOYPORT_VIA:      return "le due joyport su None e di nuovo com'erano";
    case BTN_ASSIGN_SID_PAUSA:        return "brano del SID in pausa";
    case BTN_ASSIGN_SID_INDIETRO:     return "brano del SID 10 secondi indietro";
    case BTN_ASSIGN_SID_AVANTI:       return "brano del SID 10 secondi avanti";
    case BTN_ASSIGN_SOLCO_SU:         return "scanline piu' forti";
    case BTN_ASSIGN_SOLCO_GIU:        return "scanline piu' deboli";
    case BTN_ASSIGN_MUTO:             return "silenziatore";
    case BTN_ASSIGN_FLUSH_DISK:       return "riversa il dischetto";
    case BTN_ASSIGN_SCREENSHOT:       return "screenshot";
    case BTN_ASSIGN_RIAVVIA_PI:       return "riavvia il Pi";
    case BTN_ASSIGN_SPEGNI_PI:        return "spegne il Pi";
    case BTN_ASSIGN_ATTACH_DISK_10_2: return "disco sulla 10";
    case BTN_ASSIGN_ATTACH_DISK_11_2: return "disco sulla 11";
    case BTN_ASSIGN_SID_OSD:          return "riquadro del SID";
    case BTN_ASSIGN_SD_SHARING:       return "condivisione della scheda";
    case BTN_ASSIGN_MACHINE_SWITCH:   return "cambio di macchina";
    case BTN_ASSIGN_PREFERITI:        return "preferiti";
    case BTN_ASSIGN_FAV_MACCHINE:     return "macchine preferite";
    default:                          return "";
  }
}









static void radio_finestra_stazioni(void) {




  struct menu_item *root = ui_push_menu(30, -1);
  const int n = radio_sid_quante_tutte();
  int i;

  if (root == NULL) {
    return;
  }
  for (i = 0; i < n; i++) {
    struct menu_item *b = ui_menu_add_button(MENU_RADIO_STAZIONE_SCELTA, root, radio_sid_nome_di(i));
    if (b != NULL) {
      b->value = i;
      if (i == radio_sid_quale()) {
        strcpy(b->displayed_value, "ON");
      }
    }
  }
  righe_cursore_su(root, MENU_RADIO_STAZIONE_SCELTA, radio_sid_quale());



}

static void radio_finestra_citta(void) {
  struct menu_item *root = ui_push_menu(30, -1);
  const int n = radio_sid_capitali();
  int i, qui = -1;

  if (root == NULL) {
    return;
  }
  for (i = 0; i < n; i++) {
    struct menu_item *b = ui_menu_add_button(MENU_RADIO_CITTA_SCELTA, root, radio_sid_capitale(i));
    if (b != NULL) {
      b->value = i;
      if (strcmp(radio_sid_capitale(i), radio_citta) == 0) {
        strcpy(b->displayed_value, "ON");
        qui = i;
      }
    }
  }
  if (qui >= 0) {
    righe_cursore_su(root, MENU_RADIO_CITTA_SCELTA, qui);
  }



}


static void radio_apre_finestra(int stazioni) {
  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    if (ui_enabled) {
      if (stazioni) {
        radio_finestra_stazioni();
      } else {
        radio_finestra_citta();
      }
    }
    return;
  }
  ui_pop_all_and_toggle();
  if (stazioni) {
    radio_finestra_stazioni();
  } else {
    radio_finestra_citta();
  }
  ui_esc_chiude_tutto = 1;
}







static int radio_tasto(int b) {
  switch (b) {
  case BTN_ASSIGN_SID_FILE_NEXT:
  case BTN_ASSIGN_SID_FILE_PREV:
    emu_sid_in_pausa = 0;
    radio_sid_cambia(b == BTN_ASSIGN_SID_FILE_NEXT ? 1 : -1);
    return 1;
  case BTN_ASSIGN_SID_CASO:
    {
      int n = radio_sid_quante_tutte();
      if (n > 1) {
        radio_sid_scegli(altro_a_caso(n, radio_sid_quale()));
      }
      ui_lettore_sid_avviso("RANDOM STATION");
    }
    return 1;
  case BTN_ASSIGN_SID_PAUSA:
    return radio_sid_pausa();
  case BTN_ASSIGN_SID_2:
  case BTN_ASSIGN_ATTACH_CART_2:

    radio_apre_finestra(b == BTN_ASSIGN_SID_2);
    return 1;
  case BTN_ASSIGN_SID_VOCE_1:
  case BTN_ASSIGN_SID_VOCE_2:




    if (radio_sid_mp3()) {
      const int c = b - BTN_ASSIGN_SID_VOCE_1;
      char avviso[24];

      radio_mp3_muta(c, !radio_mp3_muto(c));
      snprintf(avviso, sizeof(avviso), "%s %s", c == 0 ? "LEFT" : "RIGHT", radio_mp3_muto(c) ? "OFF" : "ON");
      tasto_sid_avviso(avviso);
      return 1;
    }
    return 0;
  case BTN_ASSIGN_SID_MOTORE:



    if (radio_sid_mp3()) {
      tasto_sid_avviso("ENGINE: SID STATIONS ONLY");
      return 1;
    }
    tasto_sid_motore();
    if (emux_sid_motore_scelto) {
      radio_motore = emux_sid_motore_scelto();
    }
    printf("[RADIO] tasto S: il motore della radio %d\n", radio_motore);
    return 1;
  case BTN_ASSIGN_SID_RIVERBERO:
    if (radio_sid_mp3()) {
      tasto_sid_avviso("REVERB: SID STATIONS ONLY");
    } else {
      tasto_sid_riverbero();
    }
    return 1;
  case BTN_ASSIGN_SID_NEXT:
  case BTN_ASSIGN_SID_PREV:
  case BTN_ASSIGN_SID_AVANTI:
  case BTN_ASSIGN_SID_INDIETRO:
  case BTN_ASSIGN_SID_FERMA:
    overlay_avviso("NOT IN THE RADIO");
    ui_lettore_sid_avviso("NOT IN THE RADIO");
    return 1;
  default:
    return 0;
  }
}

// These are called on the main loop






static int tasto_senza_diario(int b) {
  return b == BTN_ASSIGN_VOLUME_SU || b == BTN_ASSIGN_VOLUME_GIU || b == BTN_ASSIGN_MUTO || b == BTN_ASSIGN_SID_PREV || b == BTN_ASSIGN_SID_NEXT ||
         b == BTN_ASSIGN_SID_PAUSA || (b >= BTN_ASSIGN_SID_VOCE_1 && b <= BTN_ASSIGN_SID_LATO_8) ||
         (b >= BTN_ASSIGN_SID_MUTA_9 && b <= BTN_ASSIGN_SID_NUMERO_12);
}







void menu_quick_func(int button_assignment) {
  char nome[40];









  if (tasto_senza_diario(button_assignment)) {
    menu_quick_func_dentro(button_assignment);
    return;
  }
  snprintf(nome, sizeof(nome), "il tasto rapido %d (%s)", button_assignment,
           nome_del_tasto_rapido(button_assignment));
  passo_prima(nome);
  menu_quick_func_dentro(button_assignment);
  passo_fatto(nome);
}

static void menu_quick_func_dentro(int button_assignment) {
  int value;



  if (button_assignment == BTN_ASSIGN_RIAVVIA_PI ||
      button_assignment == BTN_ASSIGN_SPEGNI_PI) {
    domanda_dal_tasto_rapido(button_assignment == BTN_ASSIGN_RIAVVIA_PI);
    return;
  }


  if (radio_sid_attiva() && radio_tasto(button_assignment)) {
    return;
  }
  if (emux_handle_quick_func(button_assignment, fullpath)) {
    return;
  }


  if ((button_assignment >= BTN_ASSIGN_TAPE_PLAY2 &&
       button_assignment <= BTN_ASSIGN_TAPE_ZERO2) ||
      button_assignment == BTN_ASSIGN_TAPE_FF_2X ||
      button_assignment == BTN_ASSIGN_TAPE_REW_2X) {
    if (!menu_nastro_pronto()) {
      return;
    }
  }

  switch (button_assignment) {
  case BTN_ASSIGN_TAPE_PLAY2:
    emux_tape_control(EMUX_TAPE_PLAY);
    break;
  case BTN_ASSIGN_TAPE_STOP2:
    emux_tape_control(EMUX_TAPE_STOP);
    break;
  case BTN_ASSIGN_TAPE_FF2:
    emux_tape_control(EMUX_TAPE_FASTFORWARD);
    break;
  case BTN_ASSIGN_TAPE_REW2:
    emux_tape_control(EMUX_TAPE_REWIND);
    break;
  case BTN_ASSIGN_TAPE_ZERO2:
    emux_tape_control(EMUX_TAPE_ZERO);
    break;
  case BTN_ASSIGN_TAPE_FF_2X:
    emux_tape_control_veloce(EMUX_TAPE_FASTFORWARD, 2);
    overlay_avviso("FF 2X");
    break;
  case BTN_ASSIGN_TAPE_REW_2X:
    emux_tape_control_veloce(EMUX_TAPE_REWIND, 2);
    overlay_avviso("REW 2X");
    break;
  case BTN_ASSIGN_SCREENSHOT:
    take_local_screenshot();
    break;
  case BTN_ASSIGN_WARP:
    emux_get_int(Setting_WarpMode, &value);


    if (!value && ui_lettore_sid_a_schermo()) {
      tasto_sid_avviso("NOT IN SID PLAYER");
      break;
    }
    toggle_warp(1 - value);
    break;
  case BTN_ASSIGN_SWAP_PORTS:



    if (emu_get_num_joysticks() < 2) {
      overlay_avviso(emu_get_num_joysticks() == 0 ? "NO JOYSTICK PORTS" : "ONE JOYSTICK PORT ONLY");
      break;
    }
    menu_swap_joysticks();
    break;
  case BTN_ASSIGN_JOYPORT_VIA:
    tasto_joyport_via();
    break;
  case BTN_ASSIGN_VKBD_TOGGLE:
    if (vkbd_showing) {
       vkbd_disable();
    } else {
       vkbd_enable();
    }
    break;
  case BTN_ASSIGN_STATUS_TOGGLE:
    // Ignore this if it's already showing.
    if (statusbar_item->value == OVERLAY_ALWAYS)
      return;

    if (statusbar_showing || statusbar_forced) {
      // Dismiss
      statusbar_forced = 0;
      overlay_statusbar_dismiss();
    } else {
      statusbar_forced = 1;
      overlay_statusbar_enable();
    }
    break;
  case BTN_ASSIGN_TAPE_MENU:

    if (emux_mega65 || emux_tape_presente() < 0) {
      overlay_avviso("NO TAPE ON THIS MACHINE");
      break;
    }
    show_tape_osd_menu();
    break;

  case BTN_ASSIGN_ATTACH_DISK_8_2:
    if (m65_unita_dal_freezer(8)) {
      break;
    }
    unit = 8;
    tasto_apre_i_file(DIR_DISKS, FILTER_DISK, MENU_DISK_FILE);
    break;
  case BTN_ASSIGN_ATTACH_DISK_9_2:
    if (m65_unita_dal_freezer(9)) {
      break;
    }
    unit = 9;
    tasto_apre_i_file(DIR_DISKS, FILTER_DISK, MENU_DISK_FILE);
    break;


  case BTN_ASSIGN_ATTACH_DISK_10_2:
    if (emux_mega65) {
      overlay_avviso("NO DRIVE 10/11 ON MEGA65");
      break;
    }
    unit = 10;
    tasto_apre_i_file(DIR_DISKS, FILTER_DISK, MENU_DISK_FILE);
    break;
  case BTN_ASSIGN_ATTACH_DISK_11_2:
    if (emux_mega65) {
      overlay_avviso("NO DRIVE 10/11 ON MEGA65");
      break;
    }
    unit = 11;
    tasto_apre_i_file(DIR_DISKS, FILTER_DISK, MENU_DISK_FILE);
    break;
  case BTN_ASSIGN_SD_SHARING:
    tasto_condivisione();
    break;
  case BTN_ASSIGN_MACHINE_SWITCH:
    tasto_cambio_macchina();
    break;
  case BTN_ASSIGN_PREFERITI:
    tasto_apre_i_preferiti();
    break;
  case BTN_ASSIGN_FAV_MACCHINE:
    tasto_apre_macchine_preferite();
    break;
  case BTN_ASSIGN_SID_MACCHINA:
    sid_macchina_apre_elenco();
    break;
  case BTN_ASSIGN_SID_OSD:


    overlay_avviso("NO SID OSD ON THIS MACHINE");
    break;
  case BTN_ASSIGN_DETACH_DISK_8_2:
    if (m65_unita_dal_freezer(8)) {
      break;
    }
    emux_detach_disk(8);
    attached_disk_name[0][0] = '\0';
    break;
  case BTN_ASSIGN_DETACH_DISK_9_2:
    if (m65_unita_dal_freezer(9)) {
      break;
    }
    emux_detach_disk(9);
    attached_disk_name[1][0] = '\0';
    break;
  case BTN_ASSIGN_ATTACH_CART_2:
    tasto_apre_la_cartuccia();
    break;
  case BTN_ASSIGN_DETACH_CART_2:
    tasto_stacca_la_cartuccia();
    break;
  case BTN_ASSIGN_ATTACH_TAPE_2:



    if (emux_mega65 || emux_tape_presente() < 0) {
      overlay_avviso("NO TAPE ON THIS MACHINE");
      break;
    }
    tasto_apre_i_file(DIR_TAPES, FILTER_TAPE, MENU_TAPE_FILE);
    break;
  case BTN_ASSIGN_DETACH_TAPE_2:
    emux_detach_tape();
    break;
  case BTN_ASSIGN_AUTOSTART_2:
    tasto_apre_i_file(DIR_PRGS, filtro_autostart(), MENU_AUTOSTART_FILE);
    break;
  case BTN_ASSIGN_MODELLO8_NONE:
    tasto_mette_il_modello(8, 1, 0);
    break;
  case BTN_ASSIGN_MODELLO8_1541:
    tasto_mette_il_modello(8, 2, 1541);
    break;
  case BTN_ASSIGN_MODELLO8_1541II:
    tasto_mette_il_modello(8, 3, DRIVE_MOD_1541II);
    break;
  case BTN_ASSIGN_MODELLO8_1570:
    tasto_mette_il_modello(8, 4, 1570);
    break;
  case BTN_ASSIGN_MODELLO8_1571:
    tasto_mette_il_modello(8, 5, DRIVE_MOD_1571);
    break;
  case BTN_ASSIGN_MODELLO8_1581:
    tasto_mette_il_modello(8, 6, DRIVE_MOD_1581);
    break;
  case BTN_ASSIGN_MODELLO8_VERO:



    if (plus4emu_due_modelli(8, 7)) {
      break;
    }

    if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
      overlay_avviso("NOT A DRIVE OF THE PET");
      break;
    }






    if (!emux_real_drive_available()) {
      overlay_avviso("NO XUM FOUND");
      break;
    }

    passo_prima("prendere il drive vero sull'8");
    emux_want_real_drive(8);
    passo_fatto("prendere il drive vero sull'8");
    emux_refresh_drive_items(8);
    avviso_del_modello(8, "REAL DRIVE");
    break;
  case BTN_ASSIGN_MODELLO9_NONE:
    tasto_mette_il_modello(9, 1, 0);
    break;
  case BTN_ASSIGN_MODELLO9_1541:
    tasto_mette_il_modello(9, 2, 1541);
    break;
  case BTN_ASSIGN_MODELLO9_1541II:
    tasto_mette_il_modello(9, 3, DRIVE_MOD_1541II);
    break;
  case BTN_ASSIGN_MODELLO9_1570:
    tasto_mette_il_modello(9, 4, 1570);
    break;
  case BTN_ASSIGN_MODELLO9_1571:
    tasto_mette_il_modello(9, 5, DRIVE_MOD_1571);
    break;
  case BTN_ASSIGN_MODELLO9_1581:
    tasto_mette_il_modello(9, 6, DRIVE_MOD_1581);
    break;
  case BTN_ASSIGN_MODELLO9_VERO:



    if (plus4emu_due_modelli(9, 7)) {
      break;
    }
    if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
      overlay_avviso("NOT A DRIVE OF THE PET");
      break;
    }






    if (!emux_real_drive_available()) {
      overlay_avviso("NO XUM FOUND");
      break;
    }
    emux_want_real_drive(9);
    emux_refresh_drive_items(9);
    avviso_del_modello(9, "REAL DRIVE");
    break;
  case BTN_ASSIGN_SCHERMO_2:
    tasto_commuta_schermo();
    break;
  case BTN_ASSIGN_COLONNE_2:
    tasto_colonne();
    break;
  case BTN_ASSIGN_COLONNE_80:
    tasto_colonne_a(0);
    break;
  case BTN_ASSIGN_COLONNE_40:
    tasto_colonne_a(1);
    break;
  case BTN_ASSIGN_OVERLAY_2: {



    static int overlay_prima = OVERLAY_ON_ACTIVITY;

    if (statusbar_item == NULL) {
      break;
    }
    if (statusbar_item->value != OVERLAY_NEVER) {
      overlay_prima = statusbar_item->value;
      statusbar_item->value = OVERLAY_NEVER;
    } else {
      statusbar_item->value = overlay_prima;
    }
    menu_value_changed(statusbar_item);
    break;
  }
  case BTN_ASSIGN_OVERLAY_INFO_2: {



    if (statusbar_info_item == NULL) {
      break;
    }
    statusbar_info_item->value = !statusbar_info_item->value;
    menu_value_changed(statusbar_info_item);
    overlay_avviso(statusbar_info_item->value ? "STATUS BAR 2ND LINE ON"
                                              : "STATUS BAR 2ND LINE OFF");
    break;
  }
  case BTN_ASSIGN_MUTO:
    tasto_muto();
    break;
  case BTN_ASSIGN_SID_2:
    tasto_sid();
    break;
  case BTN_ASSIGN_REU_2:
    tasto_reu();
    break;
  case BTN_ASSIGN_REU_MISURA:
    tasto_reu_misura();
    break;
  case BTN_ASSIGN_REU_MONTA:
    tasto_reu_monta();
    break;
  case BTN_ASSIGN_REU_SMONTA:
    tasto_reu_smonta();
    break;
  case BTN_ASSIGN_SID_PREV:
  case BTN_ASSIGN_SID_NEXT:
    tasto_sid_brano(button_assignment == BTN_ASSIGN_SID_NEXT ? 1 : -1);
    break;
  case BTN_ASSIGN_SID_PAUSA:
    tasto_sid_pausa();
    break;
  case BTN_ASSIGN_SID_FILE_PREV:
  case BTN_ASSIGN_SID_FILE_NEXT:
    tasto_sid_file(button_assignment == BTN_ASSIGN_SID_FILE_NEXT ? 1 : -1);
    break;
  case BTN_ASSIGN_SID_CASO:
    tasto_sid_caso();
    break;
  case BTN_ASSIGN_SID_TASTI:
    tasto_apre_i_tasti();
    break;
  case BTN_ASSIGN_SYSTEM_MODE:
    tasto_standard();
    break;
  case BTN_ASSIGN_SID_VOCE_1:
  case BTN_ASSIGN_SID_VOCE_2:
  case BTN_ASSIGN_SID_VOCE_3:
  case BTN_ASSIGN_SID_VOCE_4:
  case BTN_ASSIGN_SID_VOCE_5:
  case BTN_ASSIGN_SID_VOCE_6:
  case BTN_ASSIGN_SID_VOCE_7:
  case BTN_ASSIGN_SID_VOCE_8:
  case BTN_ASSIGN_SID_VOCE_9:
    tasto_sid_voce(button_assignment - BTN_ASSIGN_SID_VOCE_1);
    break;
  case BTN_ASSIGN_SID_MUTA_1:
  case BTN_ASSIGN_SID_MUTA_2:
  case BTN_ASSIGN_SID_MUTA_3:
    tasto_sid_muta(button_assignment - BTN_ASSIGN_SID_MUTA_1);
    break;


  case BTN_ASSIGN_SID_VOCE_10:
  case BTN_ASSIGN_SID_VOCE_11:
  case BTN_ASSIGN_SID_VOCE_12:
    tasto_sid_voce(9 + button_assignment - BTN_ASSIGN_SID_VOCE_10);
    break;
  case BTN_ASSIGN_SID_MUTA_4:
    tasto_sid_muta(3);
    break;

  case BTN_ASSIGN_SID_LATO_1:
  case BTN_ASSIGN_SID_LATO_2:
  case BTN_ASSIGN_SID_LATO_3:
  case BTN_ASSIGN_SID_LATO_4:
    tasto_sid_lato(button_assignment - BTN_ASSIGN_SID_LATO_1);
    break;


  case BTN_ASSIGN_SID_LATO_5:
  case BTN_ASSIGN_SID_LATO_6:
  case BTN_ASSIGN_SID_LATO_7:
  case BTN_ASSIGN_SID_LATO_8:
    tasto_sid_lato(4 + button_assignment - BTN_ASSIGN_SID_LATO_5);
    break;
  case BTN_ASSIGN_SID_LATO_9:
  case BTN_ASSIGN_SID_LATO_10:
    tasto_sid_lato(8 + button_assignment - BTN_ASSIGN_SID_LATO_9);
    break;
  case BTN_ASSIGN_SID_MUTA_9:
  case BTN_ASSIGN_SID_MUTA_10:
    tasto_sid_muta(8 + button_assignment - BTN_ASSIGN_SID_MUTA_9);
    break;
  case BTN_ASSIGN_SID_MUTA_5:
  case BTN_ASSIGN_SID_MUTA_6:
  case BTN_ASSIGN_SID_MUTA_7:
  case BTN_ASSIGN_SID_MUTA_8:
    tasto_sid_muta(4 + button_assignment - BTN_ASSIGN_SID_MUTA_5);
    break;
  case BTN_ASSIGN_SID_INDIETRO:
  case BTN_ASSIGN_SID_AVANTI:
    tasto_sid_salto(button_assignment == BTN_ASSIGN_SID_AVANTI ? 10 : -10);
    break;
  case BTN_ASSIGN_SID_VU:
    tasto_sid_mostra(0);
    break;
  case BTN_ASSIGN_SID_TEMPO:
    tasto_sid_mostra(1);
    break;
  case BTN_ASSIGN_SID_INFO:
    tasto_sid_mostra(2);
    break;
  case BTN_ASSIGN_SID_STRUMENTI:
    tasto_sid_strumenti();
    break;
  case BTN_ASSIGN_SID_NUMERI:
    tasto_sid_numeri();
    break;
  case BTN_ASSIGN_SID_NUMERO_1:
  case BTN_ASSIGN_SID_NUMERO_1 + 1:
  case BTN_ASSIGN_SID_NUMERO_1 + 2:
  case BTN_ASSIGN_SID_NUMERO_1 + 3:
  case BTN_ASSIGN_SID_NUMERO_1 + 4:
  case BTN_ASSIGN_SID_NUMERO_1 + 5:
  case BTN_ASSIGN_SID_NUMERO_1 + 6:
  case BTN_ASSIGN_SID_NUMERO_1 + 7:
  case BTN_ASSIGN_SID_NUMERO_1 + 8:
  case BTN_ASSIGN_SID_NUMERO_1 + 9:
  case BTN_ASSIGN_SID_NUMERO_1 + 10:
  case BTN_ASSIGN_SID_NUMERO_12:
    tasto_sid_numero(button_assignment - BTN_ASSIGN_SID_NUMERO_1);
    break;
  case BTN_ASSIGN_SID_ESCI:
    tasto_sid_esci();
    break;
  case BTN_ASSIGN_SID_RIVERBERO:
    if (tasto_sid_c_e()) {
      tasto_sid_riverbero();
    }
    break;
  case BTN_ASSIGN_SID_PIANO:
    tasto_sid_velocita(-10);
    break;
  case BTN_ASSIGN_SID_SVELTO:
    tasto_sid_velocita(10);
    break;
  case BTN_ASSIGN_SID_CANALI:
    tasto_sid_canali();
    break;
  case BTN_ASSIGN_SID_MOTORE:
    tasto_sid_motore();
    break;
  case BTN_ASSIGN_SID_FILTRO:
    tasto_sid_filtro();
    break;
  case BTN_ASSIGN_SID_FERMA:

    if (emux_machine_class != BMC64_MACHINE_CLASS_C64) {
      overlay_avviso("NO SID PLAYER ON THIS MACHINE");
      break;
    }
    if (emux_sid_quanti_brani() <= 0) {
      break;
    }
    emu_sid_in_pausa = 0;
    sid_lista_ferma();
    emux_sid_ferma();
    sid_aggiorna_righe();
    overlay_avviso("SID PLAYER OFF");
    break;
  case BTN_ASSIGN_VOLUME_SU:
    tasto_volume(5);
    break;
  case BTN_ASSIGN_VOLUME_GIU:
    tasto_volume(-5);
    break;
  case BTN_ASSIGN_SOLCO_SU:
    tasto_scanline(10);
    break;
  case BTN_ASSIGN_SOLCO_GIU:
    tasto_scanline(-10);
    break;
  case BTN_ASSIGN_ASPETTO_2:
    tasto_commuta_aspetto(0  );
    break;
  case BTN_ASSIGN_ASPETTO_ALTRO:
    tasto_commuta_aspetto(1  );
    break;
  case BTN_ASSIGN_CART_MENU:







    if (emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU ||
        emux_machine_class == BMC64_MACHINE_CLASS_PET ||
        emux_machine_class == BMC64_MACHINE_CLASS_C64DTV) {

      tasto_apre_la_cartuccia();
    } else {
      emux_show_cart_osd_menu();
    }
    break;
  case BTN_ASSIGN_RESET_MENU:
    show_reset_osd_menu();
    return;
  case BTN_ASSIGN_RESET_HARD:
    if (reset_confirm_item->value) {
      // Will come back here with HARD2 if confirmed.
      show_confirm_osd_menu(BTN_ASSIGN_RESET_HARD2);
      return;
    }
  // fallthrough
  case BTN_ASSIGN_RESET_HARD2:
    menu_machine_reset(0 /* hard */, 0 /* no pop */);
    break;
  case BTN_ASSIGN_RESET_SOFT:
    if (reset_confirm_item->value) {
      // Will come back here with SOFT2 if confirmed.
      show_confirm_osd_menu(BTN_ASSIGN_RESET_SOFT2);
      return;
    }
  // fallthrough
  case BTN_ASSIGN_RESET_SOFT2:
    menu_machine_reset(1 /* soft */, 0 /* no pop */);
    break;
  case BTN_ASSIGN_ACTIVE_DISPLAY:


    if (active_display_item == NULL) {
      break;
    }
    do {
       active_display_item->value++;
       if (active_display_item->value > MENU_ACTIVE_DISPLAY_DUE_HDMI) {
          active_display_item->value = 0;
       }
    } while (active_display_item->choice_disabled[active_display_item->value]);
    menu_value_changed(active_display_item);
    break;
  case BTN_ASSIGN_PIP_LOCATION:
    if (pip_location_item == NULL) {
      break;
    }
    pip_location_item->value++;
    if (pip_location_item->value > 3) {
       pip_location_item->value = 0;
    }
    menu_value_changed(pip_location_item);
    break;
  case BTN_ASSIGN_PIP_SWAP:
    if (pip_swapped_item == NULL) {
      break;
    }
    pip_swapped_item->value = 1 - pip_swapped_item->value;
    menu_value_changed(pip_swapped_item);
    break;
  case BTN_ASSIGN_40_80_COLUMN:
    if (c40_80_column_item == NULL) {
      break;
    }
    c40_80_column_item->value = 1 - c40_80_column_item->value;
    menu_value_changed(c40_80_column_item);
    break;
  default:
    break;
  }
}

int emu_get_gpio_config() {
  return gpio_config_item->choice_ints[gpio_config_item->value];
}

int emu_get_num_joysticks(void) {
  if (emux_machine_class == BMC64_MACHINE_CLASS_VIC20) {
    return 1;
  } else if (emux_machine_class == BMC64_MACHINE_CLASS_PET) {
    return 0;
  }
  return 2;
}

const char* function_to_string(int button_func) {


  if (button_func >= BTN_ASSIGN_PAD_ATTACH_TAPE &&
      button_func <= BTN_ASSIGN_PAD_SID_PLAYER) {
    button_func = kbd_pad_tasto_rapido(button_func);
  }
  switch (button_func) {
    case BTN_ASSIGN_UNDEF:
       return "None";
    case BTN_ASSIGN_FIRE:
       return "Fire";
    case BTN_ASSIGN_MENU:
       return "Menu";
    case BTN_ASSIGN_WARP:
       return "Warp";
    case BTN_ASSIGN_STATUS_TOGGLE:
       return "Status Toggle";
    case BTN_ASSIGN_SWAP_PORTS:
       return "Swap Ports";
    case BTN_ASSIGN_UP:
       return "Up";
    case BTN_ASSIGN_DOWN:
       return "Down";
    case BTN_ASSIGN_LEFT:
       return "Left";
    case BTN_ASSIGN_RIGHT:
       return "Right";




    case BTN_ASSIGN_POTX:
       return "Fire 2 (POT X)";
    case BTN_ASSIGN_POTY:
       return "Fire 3 (POT Y)";
    case BTN_ASSIGN_TAPE_MENU:
       return "Tape OSD";
    case BTN_ASSIGN_CART_MENU:
       return "Cart OSD";
    case BTN_ASSIGN_CART_FREEZE:
       return "Cart Freeze";
    case BTN_ASSIGN_RESET_MENU:
       return "Reset OSD";
    case BTN_ASSIGN_RESET_HARD:
       return "Hard Reset";
    case BTN_ASSIGN_RESET_SOFT:
       return "Soft Reset";
    case BTN_ASSIGN_RUN_STOP_BACK:
       return "Menu Back";
    case BTN_ASSIGN_CUSTOM_KEY_1:
       return "Custom Key 1";
    case BTN_ASSIGN_CUSTOM_KEY_2:
       return "Custom Key 2";
    case BTN_ASSIGN_CUSTOM_KEY_3:
       return "Custom Key 3";
    case BTN_ASSIGN_CUSTOM_KEY_4:
       return "Custom Key 4";
    case BTN_ASSIGN_CUSTOM_KEY_5:
       return "Custom Key 5";
    case BTN_ASSIGN_CUSTOM_KEY_6:
       return "Custom Key 6";
    case BTN_ASSIGN_ACTIVE_DISPLAY:
       return "Cycle Display";
    case BTN_ASSIGN_PIP_LOCATION:
       return "PIP Location";
    case BTN_ASSIGN_PIP_SWAP:
       return "PIP Swap";
    case BTN_ASSIGN_40_80_COLUMN:
       return "40/80 Column Key";
    case BTN_ASSIGN_VKBD_TOGGLE:
       return "Virtual Keyboard";
    case BTN_ASSIGN_FLUSH_DISK:
       return "Flush Disks";



    case BTN_ASSIGN_RIAVVIA_PI:
       return "Reboot BMC64-NG";
    case BTN_ASSIGN_SPEGNI_PI:
       return "Power Off BMC64-NG";


    case BTN_ASSIGN_ATTACH_TAPE_2:
       return "Attach Tape";
    case BTN_ASSIGN_ATTACH_CART_2:
       return "Attach Cart";
    case BTN_ASSIGN_ATTACH_DISK_8_2:
       return "Attach Drive 8";
    case BTN_ASSIGN_ATTACH_DISK_9_2:
       return "Attach Drive 9";
    case BTN_ASSIGN_ATTACH_DISK_10_2:
       return "Attach Drive 10";
    case BTN_ASSIGN_ATTACH_DISK_11_2:
       return "Attach Drive 11";
    case BTN_ASSIGN_SID_OSD:
       return "SID OSD";
    case BTN_ASSIGN_SCREENSHOT:
       return "Screenshot";

    case BTN_ASSIGN_SD_SHARING:
       return "SD Card Sharing";

    case BTN_ASSIGN_MACHINE_SWITCH:
       return "Machine Switch OSD";

    case BTN_ASSIGN_PREFERITI:
       return "Favourites";

    case BTN_ASSIGN_FAV_MACCHINE:
       return "Favourite Machines";

    case BTN_ASSIGN_SID_2:
       return "SID Player OSD";
    default:
       return "Unknown";
  }
}

void emux_geometry_changed(int layer) {

  // Update the allowed min for border trim items. This lets the user
  // start padding the edges with negative trim values.
  // These are expressed in terms of percentage of the max because they
  // are going into the range item.
  int canvas_index = -1;
  if (layer == FB_LAYER_VIC) {
     canvas_index = VIC_INDEX;
  } else if (layer == FB_LAYER_VDC) {
     canvas_index = VDC_INDEX;
  }

  int dpx, dpy, fbw, fbh, sw, sh, dw, dh;
  circle_get_fbl_dimensions(layer,
                            &dpx, &dpy,
                            &fbw, &fbh,
                            &sw, &sh,
                            &dw, &dh);

  if (canvas_index >= 0) {
    int max_padding_w = MIN(
        canvas_state[canvas_index].extra_offscreen_border_left,
        canvas_state[canvas_index].extra_offscreen_border_right);
    int max_padding_h = canvas_state[canvas_index].first_displayed_line;

    // Update the allowed max h stretch based on the display width and height
    double max_scale = ceil((double)dpx / (double)dpy) * 1000;

    if (h_border_item[canvas_index]) h_border_item[canvas_index]->min = 0;
    if (v_border_item[canvas_index]) v_border_item[canvas_index]->min = 0;
    if (h_border_item[canvas_index]) h_border_item[canvas_index]->max = canvas_state[canvas_index].max_border_w + max_padding_w;
    if (v_border_item[canvas_index]) v_border_item[canvas_index]->max = canvas_state[canvas_index].max_border_h + max_padding_h;
    if (h_stretch_item[canvas_index]) h_stretch_item[canvas_index]->max = max_scale;

    // Stuff these into the canvas state
    canvas_state[canvas_index].max_padding_w = max_padding_w;
    canvas_state[canvas_index].max_padding_h = max_padding_h;
    canvas_state[canvas_index].max_stretch_h = max_scale;
  }



  traccia_geometria(layer, "avvio");

  if (layer == FB_LAYER_VIC) {
     // When the first display changes, we need to update the UI since
     // it's frame buffer dimensions must match.
     ui_geometry_changed(dpx, dpy, fbw, fbh, sw, sh, dw, dh);
  }
}

void emux_frame_buffer_changed(int layer) {
  int canvas_index = layer == FB_LAYER_VIC ? VIC_INDEX : VDC_INDEX;














  if (canvas_index == VIC_INDEX && is_composite()) {
     if (geo_comp[geo_std()].presente != 0x3F &&
         h_border_item[VIC_INDEX] != NULL) {





        if (do_use_int_scaling(layer, 1 /* silent */)) {
           use_h_integer_stretch[VIC_INDEX] = 0;
           use_v_integer_stretch[VIC_INDEX] = 0;
        }
        if (geo_in_passo()) {
           geo_dalle_voci(&geo_messa[geo_std()]);
        }
     }
  } else if (use_scaling_params_item[canvas_index] != NULL &&
      use_scaling_params_item[canvas_index]->value) {
     if (!do_use_int_scaling(layer, 1 /* silent */)) {
        scala_non_applicata(layer, canvas_index);
     } else if (canvas_index == VIC_INDEX) {
        schermo_sd_come_composito();
     }
  } else if (canvas_index == VIC_INDEX) {
     c64u_righe_vere();
  }
  do_video_settings(layer);
}






int menu_lettore_sid_attivo(void) {
  return sid_macchina;
}





static struct menu_item lettore_nascoste;
static struct menu_item *lettore_fuori(struct menu_item *root) {
  if (!sid_macchina) {
    return root;
  }
  lettore_nascoste.type = FOLDER;
  return &lettore_nascoste;
}




static void preferiti_fuori_dal_lettore(struct menu_item *root, struct menu_item *voce) {
  struct menu_item *p;

  if (!sid_macchina || root == NULL || voce == NULL) {
    return;
  }
  if (root->first_child == voce) {
    root->first_child = voce->next;
  } else {
    for (p = root->first_child; p != NULL && p->next != voce; p = p->next) {
    }
    if (p == NULL) {
      return;
    }
    p->next = voce->next;
  }
  voce->next = NULL;
  printf("[PREF] SID Player: la voce Favourites... fuori dal menu (c'e' la play list)\n");
}






























































extern unsigned int *raspi_get_palette(int display, int index) __attribute__((weak));
extern int c64u_colori_segna(const uint8_t *prima, const uint8_t *dopo) __attribute__((weak));
extern void c64u_colori_via(void) __attribute__((weak));
static unsigned int c64u_uci_tav_prima[48];
static int c64u_uci_tav_indice = -1;

static int c64u_uci_tav_adesso(void) {

  return (c64u_vpl_file[0] != '\0' || c64u_vpl_applicata) ? 18 : (palette_item[0] != NULL ? palette_item[0]->value : 0);
}



static void c64u_uci_tav_dimentica(void) {
  c64u_uci_tav_indice = -1;
}








static int c64u_tavolozza_uci_fai(int cosa, int indice, uint8_t *rgb) {
  unsigned int *p;
  uint8_t prima[48], dopo[48];
  int i;

  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || c64u_vpl_palette == NULL || raspi_get_palette == NULL) {
    return 0;
  }
  if ((cosa == 2 || cosa == 4) && c64u_colori_via != NULL) {
    c64u_colori_via();
  }
  if (cosa == 4) {






    char nome[64];






    if (c64u_uci_tav_indice < 0 && !c64u_vpl_applicata) {
      return 1;
    }
    snprintf(nome, sizeof(nome), "%s", c64u_vpl_file);
    c64u_uci_tav_dimentica();
    printf("[C64U] reset del C64: di nuovo la tavolozza del menu (%s)\n", nome[0] != '\0' ? nome : "Color Palette");
    if (nome[0] == '\0' || !c64u_vpl_applica(nome, 0)) {
      c64u_vpl_applica("", 0);
    }
    return 1;
  }
  if (cosa == 3) {
    p = c64u_uci_tav_indice >= 0 ? c64u_vpl_palette : raspi_get_palette(0, c64u_uci_tav_adesso());
    for (i = 0; i < 48; i++) {
      rgb[i] = p != NULL ? (uint8_t)p[i] : 0;
    }
    return 1;
  }
  if (cosa == 2) {
    if (c64u_uci_tav_indice >= 0) {
      for (i = 0; i < 48; i++) {
        c64u_vpl_palette[i] = c64u_uci_tav_prima[i];
      }
      emux_change_palette(0, c64u_uci_tav_indice);
      printf("[C64U] UCI: RESET_PALETTE, di nuovo la tavolozza %d\n", c64u_uci_tav_indice);
      c64u_uci_tav_indice = -1;
    }
    return 1;
  }
  if (c64u_uci_tav_indice < 0) {
    c64u_uci_tav_indice = c64u_uci_tav_adesso();
    p = raspi_get_palette(0, c64u_uci_tav_indice);
    for (i = 0; i < 48; i++) {
      c64u_uci_tav_prima[i] = c64u_vpl_palette[i];
      c64u_vpl_palette[i] = p != NULL ? p[i] : c64u_vpl_palette[i];
    }
  }
  for (i = 0; i < 48; i++) {
    prima[i] = (uint8_t)c64u_vpl_palette[i];
  }
  if (cosa == 0) {
    for (i = 0; i < 48; i++) {
      c64u_vpl_palette[i] = rgb[i];
    }
  } else {
    if (indice < 0 || indice > 15) {
      return 0;
    }
    for (i = 0; i < 3; i++) {
      c64u_vpl_palette[indice * 3 + i] = rgb[i];
    }
  }


  if (c64u_colori_segna != NULL) {
    for (i = 0; i < 48; i++) {
      dopo[i] = (uint8_t)c64u_vpl_palette[i];
    }
    if (c64u_colori_segna(prima, dopo)) {
      return 1;
    }
  }
  emux_change_palette(0, 18);
  return 1;
}






static unsigned c64u_uci_tav_quanti[4];
static unsigned long c64u_uci_tav_dal_us = 0;
static unsigned long c64u_uci_tav_max_us = 0;

int c64u_tavolozza_uci(int cosa, int indice, uint8_t *rgb) {
  unsigned long da = circle_get_ticks();
  int fatto = c64u_tavolozza_uci_fai(cosa, indice, rgb);
  unsigned long durata = circle_get_ticks() - da;
  unsigned tutti;

  if (cosa < 0 || cosa > 3) {
    return fatto;
  }
  if (c64u_uci_tav_dal_us == 0) {
    c64u_uci_tav_dal_us = da;
  }
  if (durata > c64u_uci_tav_max_us) {
    c64u_uci_tav_max_us = durata;
  }
  c64u_uci_tav_quanti[cosa]++;
  tutti = c64u_uci_tav_quanti[0] + c64u_uci_tav_quanti[1] + c64u_uci_tav_quanti[2] + c64u_uci_tav_quanti[3];
  if (tutti <= 6 || (tutti < 10000 ? tutti % 1000 == 0 : tutti % 100000 == 0)) {
    printf("boot: c64u uci tavolozza: comando %u (cosa %d) in %lu us; in %lu ms tutti %u, uno %u, di prima %u, lette %u; il "
           "piu' lungo %lu us\r\n", tutti, cosa, durata, (da - c64u_uci_tav_dal_us) / 1000UL, c64u_uci_tav_quanti[0],
           c64u_uci_tav_quanti[1], c64u_uci_tav_quanti[2], c64u_uci_tav_quanti[3], c64u_uci_tav_max_us);
  }
  return fatto;
}












































































































































































































