/*
 * vice_api.c - VICE specific impl of emux_api.h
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
#include "bmc_nib.h"
#include "wic64/config.h"
#include "userport_wic64.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <ctype.h>
#include <math.h>

// VICE includes
#include "raspi_machine.h"
#include "autostart.h"
#include "autostart-prg.h"
#include "charset.h"
#include "imagecontents.h"
#include "diskcontents.h"
#include "tapecontents.h"
#include "lib.h"
#include "diskimage.h"
#include "attach.h"
#include "iecbus.h"
#ifdef HAVE_REALDEVICE
#include "opencbm_xum1541.h"
#endif
#include "cartridge.h"
#include "archdep.h"
#include "interrupt.h"
#include "machine.h"
#include "mem.h"
#include "videoarch.h"
#include "menu.h"
#include "menu_text_layout.h"
#include "menu_timing.h"
#include "bmc64_ui.h"
#include "keyboard.h"
#include "kbd.h"
#include "drive-sound.h"
#include "keymap.h"
#include "sysfile.h"
#include "userport.h"
#include "demo.h"
#include "datasette.h"
#include "tapeport.h"
#include "log.h"
#include "resources.h"
#include "maincpu.h"
#include "kbdbuf.h"
#include "vsync.h"
#include "snapshot.h"
#include "drive.h"
#include "drive-check.h"
#include "drive-snapshot.h"
#include "machine-drive.h"
#include "iecdrive.h"
#include "joyport.h"
#include "joyport/joystick.h"
#include "mousedrv.h"
#include "vdrive.h"
#include "vdrive-internal.h"
#include "tape.h"
#include "sid.h"
#include "sid-resources.h"
#include "userport/userport_joystick.h"
#include "cbmimage.h"
#include "cbmdos.h"

// RASPI includes
#include "circle.h"
#include "keycodes.h"
#include "keymap_editor.h"
#include "keyboard_matrix.h"

struct menu_item *sid_dual_item;

struct menu_item *sid_mono_item;
static int uscita_mono = 0;



int sid_lettore_stereo = 0;
struct menu_item *sid_base_address_item;



#define SIDN (EMUX_SID_MAX - 2)
#define MENU_SIDN_INDIRIZZO 25980
#define MENU_SIDN_MODELLO 25990


#define MENU_SFX_EXPANDER 25998
#define MENU_SFX_CHIP 25999
static struct menu_item *sfx_expander_item;
static struct menu_item *sfx_chip_item;
static struct menu_item *sidn_indirizzo[SIDN];
static struct menu_item *sidn_modello[SIDN];
struct menu_item *sid_engine_item;
struct menu_item *sid_model_item[2];
struct menu_item *sid_filter_item;

struct menu_item *bmc_sidcard_item;
struct menu_item *bmc_sidcard_address_item;
struct menu_item *sid_resampling_item;

static struct menu_item *resid_filtri_item[6];
#ifdef HAVE_RESIDFP
static struct menu_item *residfp_item[6];
#endif

struct menu_item *keyboard_mapping_item;
struct menu_item *keyboard_layout_item;

// TODO: Fix these
extern struct menu_item *port_3_menu_item;
extern struct menu_item *port_4_menu_item;
extern struct menu_item *port_v8_menu_item[];
extern struct menu_item* add_joyport_options(struct menu_item* parent, int port);
extern void ui_set_joy_items();

struct menu_item *enable_item;
struct menu_item *swap_item;
struct menu_item *adapter_type_item;




static struct menu_item *riga_restore_item;
static char riga_restore[40] = "Restore key: ?";

static void aggiorna_riga_restore(void) {
  if (!machine_has_restore_key()) {




    strcpy(riga_restore, "Restore key: none on this machine");
  } else if (key_ctrl_restore1 == -1) {
    strcpy(riga_restore, "Restore key: none");
  } else if (key_ctrl_restore2 == -1 ||
             key_ctrl_restore2 == key_ctrl_restore1) {
    snprintf(riga_restore, sizeof(riga_restore), "Restore key: %s",
             keycode_to_string((long)key_ctrl_restore1));
  } else {


    snprintf(riga_restore, sizeof(riga_restore), "Restore key: %s, %s",
             keycode_to_string((long)key_ctrl_restore1),
             keycode_to_string((long)key_ctrl_restore2));
  }
  if (riga_restore_item != NULL) {
    strncpy(riga_restore_item->name, riga_restore,
            sizeof(riga_restore_item->name) - 1);
  }
}

void raspi_keymap_changed(int, int, signed long);

// SID resource setters mark the engine dirty even when the value is unchanged.
// Avoid reinitializing state that was just restored from a snapshot.
static void set_int_if_changed(const char *resource, int value) {
  int current;
  if (resources_get_int(resource, &current) < 0 || current != value) {
    resources_set_int(resource, value);
  }
}

// Make sure SID options are sane for this model




static int userport_e_joystick(int dev) {
  return (dev >= USERPORT_DEVICE_JOYSTICK_CGA &&
          dev <= USERPORT_DEVICE_JOYSTICK_WOJ) ||
         dev == USERPORT_DEVICE_JOYSTICK_V8;
}

static int userport_tipo_scelto(void) {
  if (adapter_type_item != NULL) {
    return adapter_type_item->choice_ints[adapter_type_item->value];
  }
  return USERPORT_DEVICE_JOYSTICK_CGA;
}








static void userport_menu_dal_vice(void) {
  int dev = USERPORT_DEVICE_NONE;
  int i;
  resources_get_int("UserportDevice", &dev);
  if (enable_item != NULL) {
    enable_item->value = userport_e_joystick(dev);
  }
  if (adapter_type_item == NULL || !userport_e_joystick(dev)) {
    return;
  }
  for (i = 0; i < adapter_type_item->num_choices; i++) {
    if (adapter_type_item->choice_ints[i] == dev) {
      adapter_type_item->value = i;
      return;
    }
  }
}






int emux_modem_porta_utente_acceso(void) {
  int dev = USERPORT_DEVICE_NONE;
  resources_get_int("UserportDevice", &dev);
  return dev == USERPORT_DEVICE_RS232_MODEM;
}

int emux_modem_porta_utente(int accendi) {
  int dev = USERPORT_DEVICE_NONE;
  resources_get_int("UserportDevice", &dev);
  if (accendi) {
    if (resources_set_int("UserportDevice", USERPORT_DEVICE_RS232_MODEM) < 0) {
      return 0;
    }
  } else if (dev == USERPORT_DEVICE_RS232_MODEM) {
    if (resources_set_int("UserportDevice", USERPORT_DEVICE_NONE) < 0) {
      return 0;
    }
  }
  if (enable_item != NULL) {
    resources_get_int("UserportDevice", &dev);
    enable_item->value = userport_e_joystick(dev);
  }
  return 1;
}





static int resource_set_int_if_changed(const char *name, int value) {
  int current = 0;

  if (resources_get_int(name, &current) == 0 && current == value) {
    return 0;
  }

  return resources_set_int(name, value);
}

int emux_wic64_supported(void) {
  return machine_class == VICE_MACHINE_C64 || machine_class == VICE_MACHINE_C64SC;
}

const char *emux_wic64_timezone_name(unsigned index) {
  static char offset_name[32];
  size_t count, n;
  const tzones_t *zones = userport_wic64_get_timezones(&count);
  if (index >= count) return "Unknown";
  if (!strcmp(zones[index].tz_name, "Dont Know Time")) {
    int minutes = zones[index].hour_offs * 60 + zones[index].min_offs;
    snprintf(offset_name, sizeof offset_name, "UTC%c%02d:%02d",
             minutes < 0 ? '-' : '+', abs(minutes) / 60, abs(minutes) % 60);
    return offset_name;
  }

  n = strlen(zones[index].tz_name);
  if (n > 5 && n < sizeof offset_name && !strcmp(zones[index].tz_name + n - 5, " Time")) {
    memcpy(offset_name, zones[index].tz_name, n - 5);
    offset_name[n - 5] = 0;
    return offset_name;
  }
  return zones[index].tz_name;
}

int emux_get_wic64_config(bmx_wic64_config *config) {
  const char *server = NULL;
  int device;
  if (!config || !emux_wic64_supported()) return 1;
  const bmx_wic64_config defaults = BMX_WIC64_CONFIG_DEFAULT;
  *config = defaults;
  if (resources_get_int("UserportDevice", &device) < 0 ||
      resources_get_string("WIC64DefaultServer", &server) < 0 || !server ||
      resources_get_int("WIC64Timezone", &config->timezone) < 0 ||
      resources_get_int("WIC64RemoteTimeout", &config->timeout) < 0 ||
      resources_get_int("WIC64LogLevel", &config->loglevel) < 0) return -1;
  const char *ssid = NULL;
  if (resources_get_int("WIC64RealReporting", &config->reporting.real) < 0 ||
      resources_get_int("WIC64EmulatedRSSI", &config->reporting.rssi) < 0 ||
      resources_get_string("WIC64EmulatedSSID", &ssid) < 0 || !ssid) return -1;
  snprintf(config->reporting.ssid, sizeof config->reporting.ssid, "%s", ssid);
  config->enabled = device == USERPORT_DEVICE_WIC64;
  snprintf(config->server, sizeof config->server, "%s", server);
  return 0;
}

int emux_apply_wic64(const bmx_wic64_config *config) {
  int device;
  if (!emux_wic64_supported()) return 1;
  if (!bmx_wic64_config_valid(config)) return 2;
  if (resources_get_int("UserportDevice", &device) < 0) return -1;
  if (config->enabled && device != USERPORT_DEVICE_NONE &&
      device != USERPORT_DEVICE_WIC64) return 5;


  if (config->enabled &&
      resource_set_int_if_changed("UserportDevice", USERPORT_DEVICE_WIC64) < 0)
    return -1;
  if (!config->enabled && device == USERPORT_DEVICE_WIC64 &&
      resources_set_int("UserportDevice", USERPORT_DEVICE_NONE) < 0) return -1;
  return resources_set_string("WIC64DefaultServer", config->server) |
         resources_set_int("WIC64Timezone", config->timezone) |
         resources_set_int("WIC64RemoteTimeout", config->timeout) |
         resources_set_int("WIC64LogLevel", config->loglevel) |
         resources_set_int("WIC64RealReporting", config->reporting.real) |
         resources_set_int("WIC64EmulatedRSSI", config->reporting.rssi) |
         resources_set_string("WIC64EmulatedSSID", config->reporting.ssid);
}





























































































































































































































































































































































extern int emux_c64u __attribute__((weak));
extern int c64u_sid_uscita(void) __attribute__((weak));
extern void c64u_sid_riapplica(void) __attribute__((weak));



extern int sound_chip_separati;

static void check_sid_options() {
  int value;
  resources_get_int("SidResidSampling", &value);
  // For less capable Pi's, we force fast sampling.
  if (circle_get_model() < 3) {
     set_int_if_changed("SidResidSampling", SID_RESID_SAMPLING_FAST);
  }











  // When dual sid is enabled, SidStereo=1, SoundOutput=2 and
  // the audio driver must be configured for 2 channel output.
  // Otherwise, SidStereo=0, SoundOutput=1 and the driver is
  // configured for 1 channel.
  //
  // Never allow SidStereo=0 and SoundOutput=2 because is results
  // in duplicating the mono channel to 2 channels which costs
  // enough CPU on the Pi2 to blow the vsync budget. When dual sid
  // is enabled, we have some VICE changes to produce the 2nd SID
  // stream on another core so there is no performance penalty.
  if (circle_get_model() >= 2) {






















     int c64u_uscita = (!uscita_mono && !sid_lettore_stereo && c64u_sid_uscita != NULL) ? c64u_sid_uscita() : -1;
     if (c64u_uscita >= 0) {
        set_int_if_changed("SoundOutput", c64u_uscita);
     } else if (!uscita_mono && bmc_riverbero_qui()) {
        set_int_if_changed("SoundOutput", 2);
     } else
     if (machine_class == VICE_MACHINE_VIC20 || machine_class == VICE_MACHINE_PLUS4 ||
         machine_class == VICE_MACHINE_PET) {




        int carta = 0;
        resources_get_int("SidCart", &carta);
        sound_chip_separati = (sid_mono_item != NULL && !uscita_mono && carta) ? 1 : 0;
        set_int_if_changed("SoundOutput", sound_chip_separati ? 2 : 0);
     } else {
     set_int_if_changed("SoundOutput",
                        uscita_mono ? 1 : (sid_lettore_stereo ? 2 : 0));
     }
  } else {
     // Always mono for < Pi2
      set_int_if_changed("SidStereo", 0);
      set_int_if_changed("SoundOutput", 1);
  }
}





void c64u_sid_risorse(int quanti, const int *indirizzi) {
  int k;
  int modello = 0;
  int stereo = 0;
  int ind2 = 0;
  int uscita = 0;
  char nome[24];

  if (quanti < 1) {
    quanti = 1;
  }
  if (quanti > 8) {
    quanti = 8;
  }
  resources_get_int("SidModel", &modello);
  for (k = 1; k < quanti; k++) {
    snprintf(nome, sizeof(nome), "Sid%dAddressStart", k + 1);
    resources_set_int(nome, indirizzi[k]);
    snprintf(nome, sizeof(nome), "Sid%dModel", k + 1);
    resources_set_int(nome, modello);
  }
  resources_set_int("SidStereo", quanti - 1);
  check_sid_options();
  resources_get_int("SidStereo", &stereo);
  resources_get_int("Sid2AddressStart", &ind2);
  resources_get_int("SoundOutput", &uscita);
  printf("[C64U] UltiSID nel VICE: SidStereo %d, Sid2AddressStart $%04x, SoundOutput %d, SidModel %d\n", stereo,
         (unsigned)ind2 & 0xffff, uscita, modello);
}

void emu_machine_init(int raster_skip_enabled, int raster_skip2_enabled) {
  switch (machine_class) {
    case VICE_MACHINE_C64:
    case VICE_MACHINE_C64SC:
       emux_machine_class = BMC64_MACHINE_CLASS_C64;
       break;
    case VICE_MACHINE_SCPU64:
       emux_machine_class = BMC64_MACHINE_CLASS_SCPU64;
       break;
    case VICE_MACHINE_C64DTV:

       emux_machine_class = BMC64_MACHINE_CLASS_C64DTV;
       break;
    case VICE_MACHINE_C128:
       emux_machine_class = BMC64_MACHINE_CLASS_C128;
       break;
    case VICE_MACHINE_VIC20:
       emux_machine_class = BMC64_MACHINE_CLASS_VIC20;
       break;
    case VICE_MACHINE_PLUS4:
       emux_machine_class = BMC64_MACHINE_CLASS_PLUS4;
       break;
    case VICE_MACHINE_PET:
       emux_machine_class = BMC64_MACHINE_CLASS_PET;
       break;
    default:
       assert(0);
       break;
  }

  canvas_state[VIC_INDEX].raster_skip = raster_skip_enabled ? 2 : 1;
  canvas_state[VDC_INDEX].raster_skip = raster_skip2_enabled ? 2 : 1;

  // If raster skip enabled via kernel params, enable lines.
  set_raster_lines(raster_skip_enabled, raster_skip2_enabled);
}

void emux_trap_main_loop_ui(void) {
  interrupt_maincpu_trigger_trap(emu_pause_trap, 0);
}

void emux_trap_main_loop(void (*trap_func)(uint16_t, void *data), void* data) {
  interrupt_maincpu_trigger_trap(trap_func, data);
}

static void vkbd_tasto_pet(int riga, int colonna, int value);


void emux_kbd_set_latch_keyarr(int row, int col, int value) {
  demo_reset_timeout();
  if (machine_class == VICE_MACHINE_PET) {
    vkbd_tasto_pet(row, col, value);
    return;
  }
  keyboard_set_keyarr(row, col, value);
}






int emux_disk_is_read_only(int unit) {
  struct vdrive_s *vd;
  disk_image_t *img;

  if (unit < 8 || unit >= 8 + NUM_DISK_UNITS) {
    return 0;
  }
  vd = file_system_get_vdrive((unsigned int)unit);
  if (vd == NULL) {
    return 0;
  }
  img = vdrive_get_image(vd, 0);
  return (img != NULL && img->read_only) ? 1 : 0;
}




static char *nib_in_g64(char *filename, char *g64, unsigned int len) {
  if (!bmc_nib_e_nib(filename)) {
    return filename;
  }
  if (bmc_nib_prepara(filename, g64, len) < 0) {
    log_error(LOG_DEFAULT, "%s: the .NIB image could not be converted", filename);
    return NULL;
  }
  return g64;
}

int emux_attach_disk_image(int unit, char* filename) {
  static char g64[256];
  filename = nib_in_g64(filename, g64, sizeof g64);
  if (filename == NULL) {
    return -1;
  }


  int esito = file_system_attach_disk(unit, 0, filename);
  if (esito >= 0 && unit >= 8 && unit < 8 + NUM_DISK_UNITS) {
    drive_sound_disk_change(1, unit - 8);
    if (emux_disk_is_read_only(unit)) {
      log_message(LOG_DEFAULT,
                  "unit %d: image attached READ ONLY, writes will fail",
                  unit);
    }
  }
  return esito;
}

void emux_detach_disk(int unit) {
  file_system_detach_disk(unit, 0);
  if (unit >= 8 && unit < 8 + NUM_DISK_UNITS) {
    drive_sound_disk_change(0, unit - 8);
  }
}





int emux_unit_is_dual(int unit);
int emux_unit_is_dual(int unit) {
  if (unit < 8 || unit >= 8 + NUM_DISK_UNITS) {
    return 0;
  }
  return drive_is_dualdrive_by_devnr(unit) ? 1 : 0;
}

int emux_attach_disk_image_drive(int unit, int drive, char *filename);
int emux_attach_disk_image_drive(int unit, int drive, char *filename) {
  static char g64[256];
  int esito;

  if (drive == 0) {
    return emux_attach_disk_image(unit, filename);
  }
  if (drive != 1 || !emux_unit_is_dual(unit)) {
    return -1;
  }
  filename = nib_in_g64(filename, g64, sizeof g64);
  if (filename == NULL) {
    return -1;
  }
  esito = file_system_attach_disk(unit, 1, filename);
  if (esito >= 0) {
    drive_sound_disk_change(1, unit - 8);
  }
  return esito;
}

void emux_detach_disk_drive(int unit, int drive);
void emux_detach_disk_drive(int unit, int drive) {
  if (drive == 0) {
    emux_detach_disk(unit);
    return;
  }
  if (drive != 1 || unit < 8 || unit >= 8 + NUM_DISK_UNITS) {
    return;
  }
  file_system_detach_disk(unit, 1);
  drive_sound_disk_change(0, unit - 8);
}









void emux_detach_cart(int bank) {
  int reu = 0;
  int geo = 0;
  int sidcart = 0;
  // Ignore bank for vice
  if (resources_get_int("REU", &reu) < 0) {
    reu = 0;
  }


  if (&emux_c64u != NULL && emux_c64u && resources_get_int("GEORAM", &geo) < 0) {
    geo = 0;
  }


  if (machine_class == VICE_MACHINE_VIC20 && resources_get_int("SidCart", &sidcart) < 0) {
    sidcart = 0;
  }
  cartridge_detach_image(CARTRIDGE_NONE);
  if (sidcart) {
    resources_set_int("SidCart", 1);
  }
  if (reu) {
    resources_set_int("REU", 1);
  }
  if (geo) {
    resources_set_int("GEORAM", 1);
  }
}

void emux_set_cart_default(void) {
   cartridge_set_default();
}

void emux_real_drive_molla(void) {
#ifdef HAVE_REALDEVICE
  raspi_opencbm_molla();
#endif
}

void emux_reset(int soft) {












  keyboard_clear_keymatrix();









  kbd_aspetta_il_rilascio();
  raspi_alza_i_tasti(3);

  machine_trigger_reset(soft ?
      MACHINE_RESET_MODE_RESET_CPU : MACHINE_RESET_MODE_POWER_CYCLE);
}










void emux_sid_uscita_come_i_chip(void) {
  check_sid_options();
}


int emux_canali(void) {
  return sid_mono_item != NULL ? uscita_mono : -1;
}

int emux_canali_cambia(void) {
  if (sid_mono_item == NULL) {
    return -1;
  }
  uscita_mono = !uscita_mono;
  sid_mono_item->value = uscita_mono;
  check_sid_options();
  return uscita_mono;
}


static struct menu_item *riverbero_item = NULL;

int emux_riverbero_metti(int livello) {
  if (riverbero_item == NULL) {
    return -1;
  }
  bmc_riverbero_livello = livello & 3;
  riverbero_item->value = bmc_riverbero_livello;
  check_sid_options();
  return bmc_riverbero_livello;
}




const char *emux_sid_modello(int chip) {


  static const char *const risorsa[EMUX_SID_MAX] = { "SidModel", "Sid2Model", "Sid3Model",
                                          "Sid4Model", "Sid5Model", "Sid6Model",
                                          "Sid7Model", "Sid8Model", "Sid9Model", "Sid10Model" };
  extern const char *c64u_sid_lettore_nome(int chip) __attribute__((weak));
  const char *ultisid = c64u_sid_lettore_nome != NULL ? c64u_sid_lettore_nome(chip) : NULL;
  int m = -1;

  if (ultisid != NULL) {
    return ultisid;
  }

  if (chip < 0 || chip >= EMUX_SID_MAX || resources_get_int(risorsa[chip], &m) < 0) {
    return NULL;
  }
  if (m == SID_MODEL_SAME_AS_FIRST) {
    resources_get_int("SidModel", &m);
  }
  switch (m) {
    case SID_MODEL_6581:
      return "6581";
    case SID_MODEL_8580:
      return "8580";
    case SID_MODEL_8580D:
      return "8580D";
    default:
      return NULL;
  }
}

unsigned long emux_orologio_cpu(void) {
  return (unsigned long)maincpu_clk;
}




unsigned long emux_cicli_al_secondo(void) {
  return (unsigned long)machine_get_cycles_per_second();
}

void emux_alza_la_tastiera(void) {
  keyboard_key_clear();
}


extern int scpucart_active __attribute__((weak));

extern int bmc_istantanea_non_ci_sta;
int emux_save_state(char *filename) {
  bmc_istantanea_non_ci_sta = 0;


  if (machine_class != VICE_MACHINE_SCPU64 && &scpucart_active != NULL && scpucart_active) {
    log_error(LOG_DEFAULT, "Snapshot: non con la SuperCPU come cartuccia accesa (il 65816 non entra nell'istantanea)");
    return -1;
  }
  snapshot_set_error(SNAPSHOT_NO_ERROR);
  int status = machine_write_snapshot(filename, 1, 1, 0);


  if (status >= 0 && snapshot_get_error() == SNAPSHOT_WRITE_CLOSE_EOF_ERROR) {
    bmc_istantanea_non_ci_sta = 1;
    status = -1;
  }
  if (status < 0) {
    const char *module = snapshot_get_current_module();
    log_error(LOG_DEFAULT,
              "Snapshot save failed: file=%s status=%d error=%d module=%s",
              filename, status, snapshot_get_error(),
              module != NULL ? module : "none");
  }
  return status;
}


extern void vic20_memoria_nel_menu(void) __attribute__((weak));

extern void c64_reu_nel_menu(void) __attribute__((weak));

extern void plus4_memoria_nel_menu(void) __attribute__((weak));

static struct menu_item *voce_ram_drive[4][5];



static int tde_accesa_da_se = 0;
void emux_sid_voci_allinea(void);





static int istantanea_ntsc(const char *nome) {
  uint8_t testa[58], modulo[28];
  long posto;
  int ntsc = -1;
  FILE *fp = fopen(nome, "rb");

  if (fp == NULL) {
    return -1;
  }
  if (fread(testa, 1, sizeof(testa), fp) == sizeof(testa) && memcmp(testa, "VICE Snapshot File\032", 19) == 0) {
    posto = memcmp(testa + 37, "VICE Version\032", 13) == 0 ? 58 : 37;
    while (fseek(fp, posto, SEEK_SET) == 0 && fread(modulo, 1, sizeof(modulo), fp) == sizeof(modulo)) {
      const unsigned long lungo = modulo[18] | (unsigned long)modulo[19] << 8 | (unsigned long)modulo[20] << 16 | (unsigned long)modulo[21] << 24;

      if (memcmp(modulo, "DRIVE", 5) == 0 && modulo[5] >= '1' && modulo[5] <= '9' && modulo[22] != 0) {
        ntsc = modulo[24] == MACHINE_SYNC_NTSC || modulo[24] == MACHINE_SYNC_NTSCOLD ? 1 : modulo[24] == MACHINE_SYNC_PAL || modulo[24] == MACHINE_SYNC_PALN ? 0 : -1;
        break;
      }
      if (lungo < 22 || lungo > 0x4000000) {
        break;
      }
      posto += (long)lungo;
    }
  }
  fclose(fp);
  return ntsc;
}

extern int emux_standard_dopo_reset(void) __attribute__((weak));
extern int bmc_istantanea_altro;
extern int bmc_istantanea_macchina;

int emux_load_state(char *filename) {
  int standard = MACHINE_SYNC_PAL;

  bmc_istantanea_altro = 0;


  if (machine_class != VICE_MACHINE_SCPU64 && &scpucart_active != NULL && scpucart_active) {
    log_error(LOG_DEFAULT, "Snapshot: non con la SuperCPU come cartuccia accesa (il 65816 non entra nell'istantanea)");
    return -1;
  }
  extern int emux_sid_e_istantanea(int fase) __attribute__((weak));
  const int c_era_il_lettore = emux_sid_e_istantanea != NULL && emux_sid_e_istantanea(0);

  int porte[JOYPORT_MAX_PORTS];
  resources_get_int("MachineVideoStandard", &standard);
  {
    const int sua = istantanea_ntsc(filename);

    if (sua >= 0 && sua != (standard == MACHINE_SYNC_NTSC || standard == MACHINE_SYNC_NTSCOLD)) {
      log_error(LOG_DEFAULT, "Snapshot: %s was saved in %s.", filename, sua ? "NTSC" : "PAL");
      bmc_istantanea_altro = (sua ? 2 : 1) + (emux_standard_dopo_reset != NULL && emux_standard_dopo_reset() == sua ? 2 : 0);
      if (c_era_il_lettore) {
        emux_sid_e_istantanea(2);
      }
      return -1;
    }
  }
  joyport_remember_devices(porte);
  snapshot_set_error(SNAPSHOT_NO_ERROR);
  int status = machine_read_snapshot(filename, 0);
  bmc_istantanea_macchina = status < 0 && snapshot_get_error() == SNAPSHOT_MACHINE_MISMATCH_ERROR;
  joyport_restore_devices(porte);
  if (status < 0) {
    int adesso = standard;

    resources_get_int("MachineVideoStandard", &adesso);
    if (adesso != standard) {
      resources_set_int("MachineVideoStandard", standard);
    }
  }
  if (c_era_il_lettore) {
    emux_sid_e_istantanea(status < 0 ? 2 : 1);
  }
  // Somehow, this gets turned off. Vice bug?




  int porta_nastro = TAPEPORT_DEVICE_NONE;
  if (resources_get_int("TapePort1Device", &porta_nastro) == 0 && porta_nastro == TAPEPORT_DEVICE_NONE) {
    resources_set_int("TapePort1Device", TAPEPORT_DEVICE_DATASETTE);
  }

  if (machine_class == VICE_MACHINE_PET) {
     // This is a hack to get sound working after a snapshot load.
     // For some reason, the sound engine is closed after a load
     // Snapshots are disabled for PET but keeping this here in case
     // it's needed again.
     int sid_engine;
     resources_get_int("SidEngine", &sid_engine);
     resources_set_int("SidEngine", 1-sid_engine);
     resources_set_int("SidEngine", sid_engine);
  }

  // This makes sure sid options are sane.
  check_sid_options();

  int tmp;


  userport_menu_dal_vice();
  if (vic20_memoria_nel_menu != NULL) {
    vic20_memoria_nel_menu();
  }
  if (c64_reu_nel_menu != NULL) {
    c64_reu_nel_menu();
  }
  if (plus4_memoria_nel_menu != NULL) {
    plus4_memoria_nel_menu();
  }

  {
    static const char *const banco[5] = { "Drive%iRAM2000", "Drive%iRAM4000", "Drive%iRAM6000", "Drive%iRAM8000", "Drive%iRAMA000" };
    for (int u = 0; u < 4; u++) {
      for (int b = 0; b < 5; b++) {
        if (voce_ram_drive[u][b] != NULL && resources_get_int_sprintf(banco[b], &tmp, u + 8) == 0) {
          voce_ram_drive[u][b]->value = tmp;
        }
      }
    }
  }



  if (sid_dual_item != NULL) {
     resources_get_int("SidStereo", &tmp);
     sid_dual_item->value = tmp + 1;
  }

  if (sid_base_address_item != NULL) {
     resources_get_int("Sid2AddressStart", &tmp);
     for (int i=0;i<sid_base_address_item->num_choices;i=i+1) {
        if (sid_base_address_item->choice_ints[i] == tmp) {
           sid_base_address_item->value = i;
           break;
        }
     }
  }


  emux_sid_voci_allinea();
  if (sid_engine_item != NULL) {
     resources_get_int("SidEngine", &tmp);
     for (int i = 0; i < sid_engine_item->num_choices; i++) {
        if (sid_engine_item->choice_ints[i] == tmp) {
           sid_engine_item->value = i;
           break;
        }
     }
  }

  // Do other menu items too.
  //   Drive%iType, Drive%iParallelCable
  //   Drive%iRAM2000-A000
  //   KeymapIndex, SidEngine, SidModel, SidFilters, DriveSoundEmulation
  //   DriveSoundEmulationVolume, C128ColumnKey, DatasetteResetWithCPU
  //   IECDevice%i, FSDevice%iDir
  

  return status;
}

static int emux_tape_control_interno(int cmd);







int emux_tape_presente(void) {
  const char *nome;



  if (machine_class == VICE_MACHINE_SCPU64 || machine_class == VICE_MACHINE_C64DTV) {
    return -1;
  }
  nome = tape_get_file_name(0);
  return (nome != NULL && nome[0] != '\0') ? 1 : 0;
}




int emux_tape_control_veloce(int cmd, int volte) {
  datasette_svelto = (volte >= 2) ? 2.0 : 1.0;
  return emux_tape_control_interno(cmd);
}

int emux_tape_control(int cmd) {
  datasette_svelto = 1.0;
  return emux_tape_control_interno(cmd);
}

static int emux_tape_control_interno(int cmd) {






  if (emux_tape_presente() <= 0) {
    return -1;
  }
  switch (cmd) {
    case EMUX_TAPE_PLAY:
      datasette_control(0, DATASETTE_CONTROL_START);
      break;
    case EMUX_TAPE_STOP:
      datasette_control(0, DATASETTE_CONTROL_STOP);
      break;
    case EMUX_TAPE_REWIND:
      datasette_control(0, DATASETTE_CONTROL_REWIND);
      break;
    case EMUX_TAPE_FASTFORWARD:
      datasette_control(0, DATASETTE_CONTROL_FORWARD);
      break;
    case EMUX_TAPE_RECORD:
      datasette_control(0, DATASETTE_CONTROL_RECORD);
      break;
    case EMUX_TAPE_RESET:
      datasette_control(0, DATASETTE_CONTROL_RESET);
      break;
    case EMUX_TAPE_ZERO:
      datasette_control(0, DATASETTE_CONTROL_RESET_COUNTER);
      break;
    default:
      assert(0);
      break;
  }



  return 0;
}




























static int autostart_prg_dal_menu = BMX_AUTOSTART_PRG_DISK;

extern int traps_non_installate(void);
extern int traps_kernal_diverso(void);


extern int scpucart_active __attribute__((weak));
static int scpu_qui(void)
{
   return machine_class == VICE_MACHINE_SCPU64 || (&scpucart_active != NULL && scpucart_active);
}

static void autostart_scegli_la_strada(void)
{
   int tipo = DRIVE_TYPE_NONE;
   const char *dischetto = NULL;
   int modo;
   int trappe_mancanti;

   resources_get_int_sprintf("Drive%iType", &tipo, 8);






   trappe_mancanti = scpu_qui() ? traps_kernal_diverso() : traps_non_installate();
   if (trappe_mancanti > 0) {
      int tde = 1;

      resources_get_int_sprintf("Drive%iTrueEmulation", &tde, 8);
      if (tipo != DRIVE_TYPE_NONE && !tde) {
         resources_set_int_sprintf("Drive%iTrueEmulation", 1, 8);
         tde_accesa_da_se = 1;
      }
      log_message(LOG_DEFAULT, "autostart: %d trappole del KERNAL non installate (ROM non originale, JiffyDOS?): "
                  "programmi dritti in RAM%s", trappe_mancanti,
                  (tipo != DRIVE_TYPE_NONE && !tde) ? ", unita 8 con l'emulazione vera" : "");
   }


   emux_refresh_drive_items(8);







   resources_get_string("AutostartPrgDiskImage", &dischetto);

   modo = (autostart_prg_dal_menu == BMX_AUTOSTART_PRG_RAM ||
           trappe_mancanti > 0 ||
           tipo == DRIVE_TYPE_NONE ||
           dischetto == NULL || dischetto[0] == '\0')
              ? AUTOSTART_PRG_MODE_INJECT
              : AUTOSTART_PRG_MODE_DISK;
   resources_set_int("AutostartPrgMode", modo);




   log_message(LOG_DEFAULT,
               "autostart: unita 8 tipo %d, dischetto temporaneo '%s', "
               "strada %s (PRG loading: %s)",
               tipo, dischetto != NULL ? dischetto : "(nessuno)",
               modo == AUTOSTART_PRG_MODE_INJECT ? "RAM" : "dischetto",
               autostart_prg_dal_menu == BMX_AUTOSTART_PRG_RAM
                   ? "Direct to RAM" : "Via disk image");
}
















static int autostart_riprova_iniettando(char *filename, unsigned int modo)
{
   int mode_prima = AUTOSTART_PRG_MODE_DISK;

   resources_get_int("AutostartPrgMode", &mode_prima);
   if (mode_prima == AUTOSTART_PRG_MODE_INJECT) {
      return -1;
   }
   log_message(LOG_DEFAULT, "autostart: il dischetto temporaneo non e'"
                            " riuscito, riprovo mettendo il programma"
                            " dritto in RAM");
   resources_set_int("AutostartPrgMode", AUTOSTART_PRG_MODE_INJECT);
   return autostart_autodetect(filename, NULL, 0, modo);
}




int emux_tasto_nella_mappa(long key) {
   int i;
   if (keyconvmap == NULL) {
      return 0;
   }
   for (i = 0; i < keyconvmap_num_keys; i++) {
      if (keyconvmap[i].sym == key) {
         return 1;
      }
   }
   return 0;
}






















extern int mmu_is_c64config(void) __attribute__((weak));
extern void mmu_go64_autostart(int modo) __attribute__((weak));

static int go64_da_rimettere = 0;

static int c128_modo_da_indirizzo(unsigned int a)
{
   if (a == 0x0801 || a < 0x0400) {
      return 64;
   }
   if (a == 0x1c01 || a == 0x4001) {
      return 128;
   }
   return 0;
}


static long c128_settore(int tipo, int t, int s)
{
   long blocchi = 0;
   int i;

   if (tipo == 81) {
      return (t >= 1 && t <= 80 && s >= 0 && s < 40) ? ((long)(t - 1) * 40 + s) * 256L : -1;
   }
   if (tipo == 71 && t > 35) {
      long lato = c128_settore(64, t - 35, s);
      return (t <= 70 && lato >= 0) ? 174848L + lato : -1;
   }
   if (t < 1 || t > 40) {
      return -1;
   }
   for (i = 1; i < t; i++) {
      blocchi += (i <= 17) ? 21 : (i <= 24) ? 19 : (i <= 30) ? 18 : 17;
   }
   return (blocchi + s) * 256L;
}

static int c128_leggi(FILE *f, long dove, unsigned char *b, size_t n)
{
   if (dove < 0 || fseek(f, dove, SEEK_SET) != 0) {
      return -1;
   }
   return fread(b, 1, n, f) == n ? 0 : -1;
}


static int c128_leggi_settore(FILE *f, vdrive_t *v, int tipo, int t, int s, unsigned char *b, size_t n)
{
   static unsigned char intero[256];

   if (v == NULL) {
      return c128_leggi(f, c128_settore(tipo, t, s), b, n);
   }
   if (vdrive_read_sector(v, intero, (unsigned int)t, (unsigned int)s) != 0) {
      return -1;
   }
   memcpy(b, intero, n);
   return 0;
}

static int c128_modo_del_disco(FILE *f, vdrive_t *v, int tipo, unsigned int numero, char *perche, size_t np)
{
   unsigned char b[256];
   unsigned char d[4];
   int t = (tipo == 81) ? 40 : 18;
   int s = (tipo == 81) ? 3 : 1;
   int giri, e, si_avvia;
   unsigned int contate = 0;

   si_avvia = c128_leggi_settore(f, v, tipo, 1, 0, b, 3) == 0 && b[0] == 'C' && b[1] == 'B' && b[2] == 'M';
   if (si_avvia && numero == 0) {
      snprintf(perche, np, "settore di avvio del C128");
      return 128;
   }
   for (giri = 0; giri < 40 && t != 0; giri++) {
      if (c128_leggi_settore(f, v, tipo, t, s, b, 256) < 0) {
         break;
      }
      for (e = 0; e < 8; e++) {
         unsigned char *voce = b + e * 32;
         if (voce[2] != 0) {
            contate++;
         }
         if ((voce[2] & 0x07) == 2 && (voce[2] & 0x80) && (numero == 0 || contate == numero)) {
            unsigned int a;
            if (c128_leggi_settore(f, v, tipo, voce[3], voce[4], d, 4) < 0) {
               return si_avvia ? 128 : 0;
            }
            a = d[2] | (d[3] << 8);
            snprintf(perche, np, "%s programma del disco a $%04X", numero == 0 ? "primo" : "il", a);
            e = c128_modo_da_indirizzo(a);
            return e == 0 && si_avvia ? 128 : e;
         }
      }
      t = b[0];
      s = b[1];
   }
   snprintf(perche, np, "nessun programma nella directory");
   return 0;
}

static int c128_modo_del_file(const char *nome, unsigned int numero, char *perche, size_t np)
{
   const char *punto = strrchr(nome, '.');
   unsigned char b[28];
   FILE *f;
   int esito = 0;

   snprintf(perche, np, "tipo di file sconosciuto");
   if (punto == NULL) {
      return 0;
   }
   punto++;
   if (!strcasecmp(punto, "tap")) {
      snprintf(perche, np, "nastro");
      return 64;
   }
   if (!strcasecmp(punto, "g64") || !strcasecmp(punto, "g41") || !strcasecmp(punto, "g71") || !strcasecmp(punto, "p64") || !strcasecmp(punto, "x64")) {
      vdrive_t *v = vdrive_internal_open_fsimage(nome, 1);

      if (v == NULL) {
         snprintf(perche, np, "disco che non si legge");
         return 0;
      }
      esito = c128_modo_del_disco(NULL, v, !strcasecmp(punto, "g71") ? 71 : 64, numero, perche, np);
      vdrive_internal_close_disk_image(v);
      return esito;
   }
   f = fopen(nome, "rb");
   if (f == NULL) {
      snprintf(perche, np, "file non leggibile");
      return 0;
   }
   if (!strcasecmp(punto, "prg")) {
      if (c128_leggi(f, 0, b, 2) == 0) {
         unsigned int a = b[0] | (b[1] << 8);
         snprintf(perche, np, "caricamento a $%04X", a);
         esito = c128_modo_da_indirizzo(a);
      }
   } else if ((punto[0] == 'p' || punto[0] == 'P') && isdigit((unsigned char)punto[1]) && isdigit((unsigned char)punto[2]) && punto[3] == '\0') {
      if (c128_leggi(f, 0, b, 28) == 0 && !memcmp(b, "C64File", 7)) {
         unsigned int a = b[26] | (b[27] << 8);
         snprintf(perche, np, "caricamento a $%04X", a);
         esito = c128_modo_da_indirizzo(a);
      }
   } else if (!strcasecmp(punto, "t64")) {
      unsigned int a = 0, i, voci = 0, contate = 0;


      if (c128_leggi(f, 34, b, 2) == 0) {
         voci = b[0] | (b[1] << 8);
         if (voci == 0) {
            voci = 1;
         }
      }
      for (i = 0; i < voci && c128_leggi(f, 64 + 32L * i, b, 4) == 0; i++) {
         if (b[0] == 1 && ++contate == (numero > 0 ? numero : 1)) {
            a = b[2] | (b[3] << 8);
            break;
         }
      }
      snprintf(perche, np, "nastro, programma a $%04X", a);
      esito = c128_modo_da_indirizzo(a) == 128 ? 128 : 64;
   } else if (!strcasecmp(punto, "d64")) {
      esito = c128_modo_del_disco(f, NULL, 64, numero, perche, np);
   } else if (!strcasecmp(punto, "d71")) {
      esito = c128_modo_del_disco(f, NULL, 71, numero, perche, np);
   } else if (!strcasecmp(punto, "d81")) {
      esito = c128_modo_del_disco(f, NULL, 81, numero, perche, np);
   }
   fclose(f);
   return esito;
}

static void c128_autostart_scegli_il_modo(const char *filename, unsigned int numero)
{
   char perche[64];
   int adesso, voluto;

   if (machine_class != VICE_MACHINE_C128 || filename == NULL) {
      return;
   }
   adesso = (mmu_is_c64config != NULL && mmu_is_c64config()) ? 64 : 128;
   voluto = c128_modo_del_file(filename, numero, perche, sizeof perche);
   if (voluto == 0) {
      voluto = adesso;
      strncat(perche, ": resta il modo di adesso", sizeof perche - strlen(perche) - 1);
   }

   if (mmu_go64_autostart != NULL) {
      mmu_go64_autostart(voluto == 64 ? 1 : 0);
   }
   go64_da_rimettere = 1;
   log_message(LOG_DEFAULT, "autostart C128: %s -> modo C%d (%s)", filename, voluto, perche);
}



void bmc_autostart_finito(void)
{
   if (go64_da_rimettere) {
      int go64 = 0;
      if (mmu_go64_autostart != NULL) {
         mmu_go64_autostart(-1);
      }
      go64_da_rimettere = 0;
      resources_get_int("Go64Mode", &go64);
      log_message(LOG_DEFAULT, "autostart C128: Go64Mode di nuovo a %d (il reset torna %s)", go64,
                  go64 ? "al C64" : "al C128");
   }
}

extern void c64u_dos_dalla_rete(void) __attribute__((weak));


static int c128_autostart_esito(int esito)
{
   if (esito < 0) {
      bmc_autostart_finito();
      if (c64u_dos_dalla_rete != NULL) {
         c64u_dos_dalla_rete();
      }
   }
   return esito;
}




void bmc_risorse_caricate(void);

void bmc_risorse_caricate(void)
{
   int go64 = 0;

   if (machine_class != VICE_MACHINE_C128) {
      return;
   }
   if (resources_get_int("Go64Mode", &go64) == 0 && go64 != 0) {
      resources_set_int("Go64Mode", 0);
      log_message(LOG_DEFAULT, "C128: Go64Mode=1 nel vicerc (lasciato da un autostart): rimesso a 0, si parte nel modo C128 come sul ferro");
   }
}










static int scpu_disco_tipo(const char *nome)
{
   const char *punto = strrchr(nome, '.');

   if (punto == NULL) {
      return 0;
   }
   if (!strcasecmp(punto, ".d64")) {
      return 64;
   }
   if (!strcasecmp(punto, ".d71")) {
      return 71;
   }
   if (!strcasecmp(punto, ".d81")) {
      return 81;
   }
   return 0;
}



static long scpu_disco_estrai(const char *immagine, int tipo, unsigned int numero, const char *uscita, char *nome, size_t nn)
{
   unsigned char b[256];
   unsigned char voce[32];
   FILE *f, *o;
   int t = (tipo == 81) ? 40 : 18;
   int s = (tipo == 81) ? 3 : 1;
   int giri, e, i, trovata = 0;
   unsigned int contate = 0;
   long scritti = 0;

   f = fopen(immagine, "rb");
   if (f == NULL) {
      return -1;
   }
   for (giri = 0; giri < 40 && t != 0 && !trovata; giri++) {
      if (c128_leggi(f, c128_settore(tipo, t, s), b, 256) < 0) {
         break;
      }
      for (e = 0; e < 8 && !trovata; e++) {
         unsigned char *v = b + e * 32;

         if (v[2] == 0) {
            continue;
         }
         contate++;
         if (numero == 0 ? ((v[2] & 0x07) == 2 && (v[2] & 0x80)) : (contate == numero)) {
            memcpy(voce, v, 32);
            trovata = 1;
         }
      }
      t = b[0];
      s = b[1];
   }
   if (!trovata || (voce[2] & 0x07) != 2) {
      fclose(f);
      return -1;
   }
   for (i = 0; i < 16 && voce[5 + i] != 0xa0 && (size_t)(i + 1) < nn; i++) {
      nome[i] = (char)(voce[5 + i] & 0x7f);
   }
   nome[i] = '\0';
   o = fopen(uscita, "wb");
   if (o == NULL) {
      fclose(f);
      return -1;
   }
   t = voce[3];
   s = voce[4];
   for (giri = 0; giri < 4000 && t != 0; giri++) {
      size_t n;

      if (c128_leggi(f, c128_settore(tipo, t, s), b, 256) < 0) {
         scritti = -1;
         break;
      }
      n = (b[0] == 0) ? (b[1] >= 2 ? (size_t)b[1] - 1 : 0) : 254;
      if (n > 0 && fwrite(b + 2, 1, n, o) != n) {
         scritti = -1;
         break;
      }
      scritti += (long)n;
      t = b[0];
      s = b[1];
   }
   if (t != 0) {
      scritti = -1;
   }
   if (fclose(o) != 0) {
      scritti = -1;
   }
   fclose(f);
   return scritti >= 2 ? scritti : -1;
}


extern int scpucart_active __attribute__((weak));
static int scpucart_accesa(void)
{
   return &scpucart_active != NULL && scpucart_active;
}







static long scpu_t64_estrai(const char *nastro, unsigned int numero, const char *uscita, char *nome, size_t nn)
{
   static unsigned char b[1024];
   const char *punto = strrchr(nastro, '.');
   unsigned long da = 0, dopo, lunga = 0;
   long misura = 0, scritti = -1;
   unsigned int voci = 0, i, k, contate = 0, inizio = 0, fine;
   int trovata = 0;
   FILE *f, *o;

   if (punto == NULL || strcasecmp(punto, ".t64") != 0) {
      return -1;
   }
   f = fopen(nastro, "rb");
   if (f == NULL) {
      return -1;
   }
   if (fseek(f, 0, SEEK_END) == 0) {
      misura = ftell(f);
   }
   if (misura > 96 && fseek(f, 0, SEEK_SET) == 0 && fread(b, 1, 64, f) == 64 && memcmp(b, "C64", 3) == 0) {
      voci = b[34] | (unsigned int)b[35] << 8;
      if (voci == 0) {
         voci = 1;
      }
      if (voci > (unsigned int)((misura - 64) / 32)) {
         voci = (unsigned int)((misura - 64) / 32);
      }
   }
   dopo = (unsigned long)misura;
   for (k = 0; k < 2; k++) {
      if (voci == 0 || (k == 1 && !trovata) || fseek(f, 64, SEEK_SET) != 0) {
         break;
      }
      for (i = 0; i < voci && fread(b, 1, 32, f) == 32; i++) {
         const unsigned long posto = b[8] | (unsigned long)b[9] << 8 | (unsigned long)b[10] << 16 | (unsigned long)b[11] << 24;

         if (b[0] == 0) {
            continue;
         }
         if (k == 1) {
            if (posto > da && posto < dopo) {
               dopo = posto;
            }
         } else if (++contate == (numero != 0 ? numero : 1)) {
            size_t c;

            trovata = 1;
            da = posto;
            inizio = b[2] | (unsigned int)b[3] << 8;
            fine = b[4] | (unsigned int)b[5] << 8;
            lunga = fine > inizio ? fine - inizio : 0x10000ul - inizio;
            for (c = 0; c < 16 && c + 1 < nn; c++) {
               nome[c] = (b[16 + c] >= 0x20 && b[16 + c] < 0x60) ? (char)b[16 + c] : ' ';
            }
            while (c > 0 && nome[c - 1] == ' ') {
               c--;
            }
            nome[c] = '\0';
            break;
         }
      }
   }
   if (trovata && da < dopo) {
      if (lunga > dopo - da) {
         lunga = dopo - da;
      }
      o = fseek(f, (long)da, SEEK_SET) == 0 ? fopen(uscita, "wb") : NULL;
      if (o != NULL) {
         b[0] = (unsigned char)(inizio & 0xff);
         b[1] = (unsigned char)(inizio >> 8);
         scritti = fwrite(b, 1, 2, o) == 2 ? 2 : -1;
         while (scritti > 0 && lunga > 0) {
            const size_t n = fread(b, 1, lunga < sizeof b ? (size_t)lunga : sizeof b, f);

            if (n == 0 || fwrite(b, 1, n, o) != n) {
               scritti = -1;
               break;
            }
            scritti += (long)n;
            lunga -= n;
         }
         if (fclose(o) != 0) {
            scritti = -1;
         }
      }
   }
   fclose(f);
   return scritti > 2 ? scritti : -1;
}


static int scpu_disco_in_ram(const char *filename, unsigned int numero, unsigned int modo, int *esito)
{
   static char uscita[64];
   char nome[20];
   int tipo, unita = DRIVE_TYPE_NONE;
   long n;

   if (machine_class != VICE_MACHINE_SCPU64 && machine_class != VICE_MACHINE_C64DTV && !scpucart_accesa()) {
      return 0;
   }
   snprintf(uscita, sizeof uscita, "/autostart-%s.prg", machine_name);
   n = scpu_t64_estrai(filename, numero, uscita, nome, sizeof nome);
   if (n > 0) {
      log_message(LOG_DEFAULT, "autostart: qui il registratore non c'e', \"%s\" (%ld byte) dal .T64 parte come un PRG", nome, n);
      *esito = autostart_prg(uscita, modo);
      return 1;
   }
   if (machine_class == VICE_MACHINE_C64DTV || traps_kernal_diverso() == 0) {
      return 0;
   }
   tipo = scpu_disco_tipo(filename);
   resources_get_int_sprintf("Drive%iType", &unita, 8);
   if (tipo == 0 || unita == DRIVE_TYPE_NONE) {
      return 0;
   }
   n = scpu_disco_estrai(filename, tipo, numero, uscita, nome, sizeof nome);
   if (n < 0) {
      log_message(LOG_DEFAULT, "autostart SCPU64: nel dischetto '%s' il programma %u non c'e' o non e' un PRG: strada normale",
                  filename, numero);
      return 0;
   }
   if (file_system_attach_disk(8, 0, filename) < 0) {
      log_message(LOG_DEFAULT, "autostart SCPU64: il dischetto '%s' non si attacca all'unita 8: strada normale", filename);
      return 0;
   }
   log_message(LOG_DEFAULT, "autostart SCPU64: KERNAL senza le trappole, \"%s\" (%ld byte) dal dischetto dritto in RAM; "
               "il dischetto resta sull'unita 8", nome, n);
   *esito = autostart_prg(uscita, modo);
   return 1;
}









static const struct {
   const char *estensione;
   int indirizzo;
} vic20_cartucce[] = {
   {"20", 0x2000}, {"30", 0x3000}, {"40", 0x4000}, {"50", 0x5000},
   {"60", 0x6000}, {"70", 0x7000}, {"a0", 0xa000}, {"b0", 0xb000},
};

static int vic20_tipo_cartuccia(int indirizzo, long lunghezza) {
   if ((lunghezza & 0x7ff) == 2) {
      lunghezza -= 2;
   }
   switch (indirizzo) {
      case 0x2000:

         return lunghezza == 0x1000 ? CARTRIDGE_VIC20_4KB_2000 : lunghezza == 0x2000 ? CARTRIDGE_VIC20_8KB_2000 :
                lunghezza == 0x4000 ? CARTRIDGE_VIC20_16KB_2000 : lunghezza == 0x8000 ? CARTRIDGE_VIC20_DETECT : -1;
      case 0x3000:
         return lunghezza == 0x1000 ? CARTRIDGE_VIC20_4KB_3000 : -1;
      case 0x4000:
         return lunghezza == 0x1000 ? CARTRIDGE_VIC20_4KB_4000 : lunghezza == 0x2000 ? CARTRIDGE_VIC20_8KB_4000 :
                lunghezza == 0x4000 ? CARTRIDGE_VIC20_16KB_4000 : -1;
      case 0x5000:
         return lunghezza == 0x1000 ? CARTRIDGE_VIC20_4KB_5000 : -1;
      case 0x6000:

         return lunghezza == 0x1000 ? CARTRIDGE_VIC20_4KB_6000 : lunghezza == 0x2000 ? CARTRIDGE_VIC20_8KB_6000 :
                lunghezza == 0x4000 ? CARTRIDGE_VIC20_16KB_6000 : -1;
      case 0x7000:
         return lunghezza == 0x1000 ? CARTRIDGE_VIC20_4KB_7000 : -1;
      case 0xa000:
         return lunghezza == 0x1000 ? CARTRIDGE_VIC20_4KB_A000 : lunghezza == 0x2000 ? CARTRIDGE_VIC20_8KB_A000 : -1;
      case 0xb000:
         return lunghezza == 0x0800 ? CARTRIDGE_VIC20_2KB_B000 : lunghezza == 0x1000 ? CARTRIDGE_VIC20_4KB_B000 : -1;
   }
   return -1;
}





















void vic20_sys_dal_nome_tick(void);
int vic20_chip_dal_nome(const char *filename);
static int vic20_sys_indirizzo = -1;
static int vic20_sys_fotogrammi = 0;
static int vic20_sys_reset_visto = 0;
static CLOCK vic20_sys_clk = 0;

static const char *vic20_nome_del_file(const char *filename) {
   const char *barra = strrchr(filename, '/');

   return barra != NULL ? barra + 1 : filename;
}

static void vic20_sys_dal_nome(const char *filename) {
   const char *nome = vic20_nome_del_file(filename);
   const char *p;

   for (p = nome; *p != '\0'; p++) {
      const char *q;
      long v = 0;
      int cifre = 0;

      if ((*p != '[' && *p != '(') || strncasecmp(p + 1, "SYS", 3) != 0) {
         continue;
      }
      for (q = p + 4; *q == ' '; q++) {
      }
      for (; isdigit((unsigned char)*q) && cifre < 6; q++, cifre++) {
         v = v * 10 + (*q - '0');
      }
      while (*q == ' ') {
         q++;
      }
      if (cifre > 0 && v <= 0xffff && *q == (*p == '[' ? ']' : ')')) {
         vic20_sys_indirizzo = (int)v;
         vic20_sys_fotogrammi = 0;
         vic20_sys_reset_visto = 0;
         vic20_sys_clk = maincpu_clk;
         printf("[VIC20SYS] %s: SYS%d quando il BASIC e' pronto\n", nome, vic20_sys_indirizzo);
         return;
      }
   }
}


void vic20_sys_dal_nome_tick(void) {
   static const char pronto[] = "READY.";
   uint16_t riga;
   uint8_t colonna;
   uint8_t larga;
   int acceso;
   char comando[16];
   int i;

   if (vic20_sys_indirizzo < 0) {
      return;
   }
   if (machine_class != VICE_MACHINE_VIC20) {
      vic20_sys_indirizzo = -1;
      return;
   }


   if (!vic20_sys_reset_visto && (maincpu_clk < vic20_sys_clk || vic20_sys_fotogrammi >= 10)) {
      vic20_sys_reset_visto = 1;
   }
   if (++vic20_sys_fotogrammi > 600) {
      printf("[VIC20SYS] SYS%d: in 600 fotogrammi il BASIC non e' pronto (reset %s): niente SYS\n", vic20_sys_indirizzo,
             vic20_sys_reset_visto ? "visto" : "non visto");
      vic20_sys_indirizzo = -1;
      return;
   }
   if (!vic20_sys_reset_visto || !kbdbuf_is_empty() || !kbdbuf_queue_is_empty()) {
      return;
   }
   mem_get_cursor_parameter(&riga, &colonna, &larga, &acceso);
   if (colonna != 0 || acceso == 0) {
      return;
   }
   riga = (uint16_t)(riga - larga);
   for (i = 0; pronto[i] != '\0'; i++) {
      if (mem_read_screen((uint16_t)(riga + i)) != pronto[i] % 64) {
         return;
      }
   }
   snprintf(comando, sizeof comando, "SYS%d\r", vic20_sys_indirizzo);
   kbdbuf_feed(comando);
   printf("[VIC20SYS] READY. al fotogramma %d dopo l'accensione: SYS%d nel buffer della tastiera\n", vic20_sys_fotogrammi,
          vic20_sys_indirizzo);
   vic20_sys_indirizzo = -1;
}






int vic20_basic_pronto(void) {
   static const char pronto[] = "READY.";
   uint16_t riga;
   uint8_t colonna;
   uint8_t larga;
   int acceso;
   int i;

   if (machine_class != VICE_MACHINE_VIC20) {
      return 0;
   }
   mem_get_cursor_parameter(&riga, &colonna, &larga, &acceso);
   if (colonna != 0 || acceso == 0) {
      return 0;
   }
   riga = (uint16_t)(riga - larga);
   for (i = 0; pronto[i] != '\0'; i++) {
      if (mem_read_screen((uint16_t)(riga + i)) != pronto[i] % 64) {
         return 0;
      }
   }
   return 1;
}

static int vic20_indirizzo_noto(int indirizzo) {
   int i;

   for (i = 0; i < 8; i++) {
      if (vic20_cartucce[i].indirizzo == indirizzo) {
         return 1;
      }
   }
   return 0;
}



static int vic20_indirizzo_scritto(const char *s, size_t n) {
   char cifre[6];
   size_t i;
   long v;

   for (i = 0; i < n; i++) {
      if (!isxdigit((unsigned char)s[i])) {
         return -1;
      }
      cifre[i] = s[i];
   }
   cifre[n] = '\0';
   if (n == 5) {
      if (strcasecmp(cifre, "a0000") != 0 && strcasecmp(cifre, "b0000") != 0) {
         return -1;
      }
      cifre[4] = '\0';
   }
   v = strtol(cifre, NULL, 16);
   return vic20_indirizzo_noto((int)v) ? (int)v : -1;
}



static int vic20_etichetta(const char *filename, size_t *dove, size_t *lunga) {
   const char *nome = vic20_nome_del_file(filename);
   const char *punto = strrchr(nome, '.');
   const char *p;
   size_t n;

   for (p = nome; *p != '\0'; p++) {
      int quadra = (*p == '[');

      if (!quadra && *p != '-' && *p != '_' && *p != ' ') {
         continue;
      }
      for (n = 4; n <= 5; n++) {
         int a = vic20_indirizzo_scritto(p + 1, n);
         const char *fine;

         if (a < 0) {
            continue;
         }
         fine = p + 1 + n;
         if (quadra ? *fine == ']' : (punto != NULL ? fine == punto : *fine == '\0')) {
            *dove = (size_t)(p + 1 - filename);
            *lunga = n;
            return a;
         }
      }
   }
   return -1;
}



static int vic20_nome_compagna(const char *filename, size_t dove, size_t lunga, int a, int variante, char *uscita,
                               size_t quanto) {
   const char *etichetta = filename + dove;
   char cifre[8];
   int piccole = 0;
   int grandi = 0;
   size_t i;
   size_t k;

   for (i = 0; i < lunga; i++) {
      piccole |= islower((unsigned char)etichetta[i]) != 0;
      grandi |= isupper((unsigned char)etichetta[i]) != 0;
   }
   if (variante == 1 && (piccole || grandi || a < 0xa000)) {
      return -1;
   }
   snprintf(cifre, sizeof cifre, (piccole || variante == 1) ? "%04x" : "%04X", (unsigned int)a);
   if (lunga == 5 && a >= 0xa000) {
      strcat(cifre, "0");
   }
   k = strlen(cifre);
   if (dove + k + strlen(etichetta + lunga) + 1 > quanto) {
      return -1;
   }
   memcpy(uscita, filename, dove);
   memcpy(uscita + dove, cifre, k);
   strcpy(uscita + dove + k, etichetta + lunga);
   return 0;
}




static int vic20_chip(const char *percorso, int etichetta, int crt, int *tipo, long *lunghezza) {
   unsigned char due[2];
   int letto = -1;
   int indirizzo = -1;
   FILE *f = fopen(percorso, "rb");

   if (f == NULL) {
      return -1;
   }
   fseek(f, 0, SEEK_END);
   *lunghezza = ftell(f);
   fseek(f, 0, SEEK_SET);
   if ((*lunghezza & 0x7ff) == 2 && fread(due, 1, 2, f) == 2) {
      letto = due[0] | (due[1] << 8);
   }
   fclose(f);
   if (crt) {
      indirizzo = (letto >= 0 && vic20_indirizzo_noto(letto)) ? letto : etichetta;
   } else if (letto >= 0 && letto == etichetta) {
      indirizzo = etichetta;
   }
   if (indirizzo < 0) {
      return -1;
   }
   *tipo = vic20_tipo_cartuccia(indirizzo, *lunghezza);
   return *tipo < 0 ? -1 : indirizzo;
}

static int vic20_crt_del_vice(const char *percorso) {
   static const char testa_vice[] = "VIC20 CARTRIDGE ";
   unsigned char testa[16];
   int si = 0;
   FILE *f = fopen(percorso, "rb");

   if (f != NULL) {
      si = fread(testa, 1, 16, f) == 16 && memcmp(testa, testa_vice, 16) == 0;
      fclose(f);
   }
   return si;
}



static int vic20_collega_parti(int n, char percorso[][320], const int *tipo, const int *indirizzo, const char *filename) {
   int i;
   int esito = 0;

   if (n <= 0) {
      return -1;
   }
   for (i = 0; i < n; i++) {
      int r = (i == 0) ? cartridge_attach_image(tipo[i], percorso[i]) : cartridge_attach_add_image(tipo[i], percorso[i]);

      if (tipo[i] == CARTRIDGE_CRT) {
         printf("[VIC20CART] %s (il crt del VICE): %s\n", percorso[i], r < 0 ? "NON collegata" : "collegata");
      } else {
         printf("[VIC20CART] %s a $%04X: %s\n", percorso[i], (unsigned int)indirizzo[i], r < 0 ? "NON collegata" : "collegata");
      }
      if (r < 0) {
         esito = -1;
      }
   }
   if (esito == 0) {
      machine_trigger_reset(MACHINE_RESET_MODE_POWER_CYCLE);
      vic20_sys_dal_nome(filename);
   }
   return esito;
}



static int vic20_cartuccia_dall_etichetta(const char *filename, const char *estensione) {
   static char percorso[8][320];
   int tipo[8];
   int indirizzo[8];
   size_t dove = 0;
   size_t lunga = 0;
   long lunghezza = 0;
   int crt = !strcasecmp(estensione, "crt");
   int etichetta;
   int proprio;
   int t = -1;
   int i;
   int n = 0;

   if ((!crt && strcasecmp(estensione, "prg") != 0) || strlen(filename) >= sizeof percorso[0]) {
      return -2;
   }
   if (crt && vic20_crt_del_vice(filename)) {
      snprintf(percorso[0], sizeof percorso[0], "%s", filename);
      tipo[0] = CARTRIDGE_CRT;
      indirizzo[0] = 0;
      return vic20_collega_parti(1, percorso, tipo, indirizzo, filename);
   }
   etichetta = vic20_etichetta(filename, &dove, &lunga);
   if (!crt && etichetta < 0) {
      return -2;
   }
   proprio = vic20_chip(filename, etichetta, crt, &t, &lunghezza);
   if (proprio < 0) {
      if (crt) {
         printf("[VIC20CART] %s: ne' il crt del VICE ne' un chip di cui si sappia l'indirizzo: l'autostart di prima\n", filename);
      }
      return -2;
   }
   for (i = 0; i < 8; i++) {
      int a = vic20_cartucce[i].indirizzo;
      int v;

      if (a == proprio) {
         snprintf(percorso[n], sizeof percorso[n], "%s", filename);
         printf("[VIC20CART] %s: $%04X, %ld byte, tipo %d\n", percorso[n], (unsigned int)a, lunghezza, t);
         tipo[n] = t;
         indirizzo[n] = a;
         n++;
         continue;
      }
      if (etichetta != proprio) {
         continue;
      }
      for (v = 0; v < 2; v++) {
         int tc = -1;
         long lc = 0;

         if (vic20_nome_compagna(filename, dove, lunga, a, v, percorso[n], sizeof percorso[n]) < 0) {
            continue;
         }
         if (vic20_chip(percorso[n], a, crt, &tc, &lc) == a) {
            printf("[VIC20CART] %s: $%04X, %ld byte, tipo %d (la compagna)\n", percorso[n], (unsigned int)a, lc, tc);
            tipo[n] = tc;
            indirizzo[n] = a;
            n++;
            break;
         }
      }
   }
   return vic20_collega_parti(n, percorso, tipo, indirizzo, filename);
}




int vic20_chip_dal_nome(const char *filename) {
   const char *nome;
   const char *punto;
   size_t dove = 0;
   size_t lunga = 0;
   long lunghezza = 0;
   int etichetta;
   int t = -1;
   int crt;
   int i;

   if (filename == NULL) {
      return -1;
   }
   nome = vic20_nome_del_file(filename);
   punto = strrchr(nome, '.');
   if (punto == NULL) {
      return -1;
   }
   for (i = 0; i < 8; i++) {
      if (!strcasecmp(punto + 1, vic20_cartucce[i].estensione)) {
         return vic20_cartucce[i].indirizzo;
      }
   }
   crt = !strcasecmp(punto + 1, "crt");
   if (!crt && strcasecmp(punto + 1, "prg") != 0) {
      return -1;
   }
   if (crt && vic20_crt_del_vice(filename)) {
      return 0;
   }
   etichetta = vic20_etichetta(filename, &dove, &lunga);
   if (!crt && etichetta < 0) {
      return -1;
   }
   return vic20_chip(filename, etichetta, crt, &t, &lunghezza);
}


int vic20_cartuccia_dal_nome(const char *filename) {
   static char percorso[8][320];
   int tipo[8];
   int indirizzo[8];
   const char *punto;
   const char *barra;
   size_t lunga;
   int i;
   int n = 0;
   int scelto = -1;

   vic20_sys_indirizzo = -1;
   if (machine_class != VICE_MACHINE_VIC20 || filename == NULL) {
      return -2;
   }
   barra = strrchr(filename, '/');
   punto = strrchr(filename, '.');
   if (punto == NULL || (barra != NULL && punto < barra)) {
      return -2;
   }
   for (i = 0; i < 8; i++) {
      if (!strcasecmp(punto + 1, vic20_cartucce[i].estensione)) {
         scelto = i;
      }
   }
   if (scelto < 0) {

      return vic20_cartuccia_dall_etichetta(filename, punto + 1);
   }
   lunga = (size_t)(punto - filename);
   if (lunga + 4 > sizeof percorso[0]) {
      return -1;
   }
   for (i = 0; i < 8; i++) {
      FILE *f;
      long lunghezza;
      int t;

      if (i == scelto) {
         snprintf(percorso[n], sizeof percorso[n], "%s", filename);
      } else {
         memcpy(percorso[n], filename, lunga);
         snprintf(percorso[n] + lunga, sizeof percorso[n] - lunga, ".%s", vic20_cartucce[i].estensione);
      }
      f = fopen(percorso[n], "rb");
      if (f == NULL) {
         if (i == scelto) {
            return -1;
         }
         continue;
      }
      fseek(f, 0, SEEK_END);
      lunghezza = ftell(f);
      fclose(f);
      t = vic20_tipo_cartuccia(vic20_cartucce[i].indirizzo, lunghezza);
      printf("[VIC20CART] %s: $%04X, %ld byte, tipo %d\n", percorso[n], vic20_cartucce[i].indirizzo, lunghezza, t);
      if (t < 0) {
         if (i == scelto) {
            return -1;
         }
         continue;
      }
      tipo[n] = t;
      indirizzo[n] = vic20_cartucce[i].indirizzo;
      n++;
   }

   return vic20_collega_parti(n, percorso, tipo, indirizzo, filename);
}
















#define VIC20_CARTUCCIA_PARTI (-100)

static int vic20_firma_a0cbm(FILE *f, long dove) {
   static const unsigned char a0cbm[5] = {0x41, 0x30, 0xc3, 0xc2, 0xcd};
   unsigned char letti[5];

   return fseek(f, dove, SEEK_SET) == 0 && fread(letti, 1, 5, f) == 5 && memcmp(letti, a0cbm, 5) == 0;
}

int vic20_cartuccia_riconosci(const char *filename) {
   static const char crt_vic20[] = "VIC20 CARTRIDGE ";
   unsigned char testa[16];
   const char *punto;
   const char *barra;
   const char *cosa = "generica (Smart attach del VICE)";
   FILE *f;
   long lunghezza;
   int tipo = CARTRIDGE_VIC20_DETECT;
   int i;

   if (filename == NULL) {
      return CARTRIDGE_VIC20_DETECT;
   }
   barra = strrchr(filename, '/');
   punto = strrchr(filename, '.');
   if (punto != NULL && (barra == NULL || punto > barra)) {
      for (i = 0; i < 8; i++) {
         if (!strcasecmp(punto + 1, vic20_cartucce[i].estensione)) {
            printf("[VIC20CART] %s: le parti dall'estensione\n", filename);
            return VIC20_CARTUCCIA_PARTI;
         }
      }
   }


   if (vic20_chip_dal_nome(filename) > 0) {
      printf("[VIC20CART] %s: un chip dall'etichetta del nome\n", filename);
      return VIC20_CARTUCCIA_PARTI;
   }
   f = fopen(filename, "rb");
   if (f == NULL) {
      return CARTRIDGE_VIC20_DETECT;
   }
   if (fread(testa, 1, 16, f) == 16 && memcmp(testa, crt_vic20, 16) == 0) {
      tipo = CARTRIDGE_CRT;
      cosa = "crt del VIC-20";
   } else {
      fseek(f, 0, SEEK_END);
      lunghezza = ftell(f);
      if (lunghezza == 0x200000) {
         if (vic20_firma_a0cbm(f, 0x1fe004)) {
            tipo = CARTRIDGE_VIC20_MEGACART;
            cosa = "Mega-Cart (A0CBM nel banco alto $7F)";
         } else if (vic20_firma_a0cbm(f, 0x0004)) {

            tipo = CARTRIDGE_VIC20_BEHRBONZ;
            cosa = "Behr-Bonz (A0CBM nel banco 0)";
         } else {
            cosa = "2 MB senza la firma della Mega-Cart ne' della Behr-Bonz";
         }
      } else if (lunghezza == 0x400000) {
         tipo = CARTRIDGE_VIC20_FP;
         cosa = "Vic Flash Plugin (4 MB)";
      } else if (lunghezza == 0x800000 || lunghezza == 0x1000000) {
         tipo = CARTRIDGE_VIC20_UM;
         cosa = "UltiMem (8 o 16 MB)";
      } else if (lunghezza == 0x80000) {
         if (vic20_firma_a0cbm(f, 0x6004)) {
            tipo = CARTRIDGE_VIC20_FINAL_EXPANSION;
            cosa = "Final Expansion (A0CBM a 0x6000)";
         } else if (vic20_firma_a0cbm(f, 0x0004)) {
            tipo = CARTRIDGE_VIC20_UM;
            cosa = "UltiMem 512K (A0CBM a 0)";
         } else {
            cosa = "512 KB senza la firma della Final Expansion ne' della UltiMem";
         }
      }
   }
   fclose(f);
   printf("[VIC20CART] %s: %s, tipo %d\n", filename, cosa, tipo);
   return tipo;
}

extern void c64u_dos_lanciato(const char *percorso) __attribute__((weak));

int emux_autostart_file(char* filename) {
   static char g64[256];
   int esito;

   if (c64u_dos_lanciato != NULL) {
      c64u_dos_lanciato(filename);
   }


   esito = vic20_cartuccia_dal_nome(filename);
   if (esito != -2) {
      return esito;
   }
   filename = nib_in_g64(filename, g64, sizeof g64);
   if (filename == NULL) {
      return c128_autostart_esito(-1);
   }
   autostart_scegli_la_strada();
   c128_autostart_scegli_il_modo(filename, 0);
   if (scpu_disco_in_ram(filename, 0, AUTOSTART_MODE_RUN, &esito)) {
      return c128_autostart_esito(esito);
   }
   esito = autostart_autodetect(filename, NULL, 0, AUTOSTART_MODE_RUN);
   if (esito < 0) {
      esito = autostart_riprova_iniettando(filename, AUTOSTART_MODE_RUN);
   }
   return c128_autostart_esito(esito);
}




static image_contents_t *nib_contenuti(const char *path) {
   static const char g64[] = BMC_NIB_DIR "/contents.tmp";
   extern void bmc_nib_cartella(void);
   image_contents_t *contents;

   bmc_nib_cartella();
   if (!bmc_nib_in_g64(path, g64)) {
      archdep_remove(g64);
      return NULL;
   }
   contents = diskcontents_filesystem_read(g64);
   archdep_remove(g64);
   return contents;
}







int emux_image_contents(const char *path,
                        void (*riga)(int tipo, unsigned int numero,
                                     const char *testo, void *ctx),
                        void *ctx) {
   image_contents_t *contents;
   image_contents_file_list_t *entry;
   unsigned int numero = 0;
   char *testo;

   if (path == NULL || riga == NULL) {
      return -1;
   }
   if (bmc_nib_e_nib(path)) {
      contents = nib_contenuti(path);
   } else {
      contents = diskcontents_filesystem_read(path);
      if (contents == NULL) {
         contents = tapecontents_read(path);
      }
   }
   if (contents == NULL) {
      return -1;
   }
   testo = image_contents_to_string(contents, IMAGE_CONTENTS_STRING_PETSCII);
   if (testo != NULL) {
      riga(0, 0, testo, ctx);
      lib_free(testo);
   }
   for (entry = contents->file_list; entry != NULL; entry = entry->next) {
      ++numero;
      testo = image_contents_file_to_string(entry,
                                            IMAGE_CONTENTS_STRING_PETSCII);
      if (testo != NULL) {
         riga(1, numero, testo, ctx);
         lib_free(testo);
      }
   }
   if (contents->blocks_free >= 0) {
      char liberi[32];
      snprintf(liberi, sizeof liberi, "%d BLOCKS FREE.",
               contents->blocks_free);
      riga(2, 0, liberi, ctx);
   }
   image_contents_destroy(contents);
   return 0;
}



int emux_autostart_file_n(char* filename, unsigned int program_number) {
   static char g64[256];

   if (program_number == 0) {
      return emux_autostart_file(filename);
   }
   if (c64u_dos_lanciato != NULL) {
      c64u_dos_lanciato(filename);
   }
   filename = nib_in_g64(filename, g64, sizeof g64);
   if (filename == NULL) {
      return c128_autostart_esito(-1);
   }
   autostart_scegli_la_strada();
   c128_autostart_scegli_il_modo(filename, program_number);
   {
      int esito;

      if (scpu_disco_in_ram(filename, program_number, AUTOSTART_MODE_RUN, &esito)) {
         return c128_autostart_esito(esito);
      }
   }
   return c128_autostart_esito(autostart_autodetect(filename, NULL, program_number,
                                                    AUTOSTART_MODE_RUN));
}

int emux_load_prg_file(char* filename) {
   static char g64[256];
   int esito;

   if (c64u_dos_lanciato != NULL) {
      c64u_dos_lanciato(filename);
   }
   filename = nib_in_g64(filename, g64, sizeof g64);
   if (filename == NULL) {
      return c128_autostart_esito(-1);
   }
   autostart_scegli_la_strada();
   c128_autostart_scegli_il_modo(filename, 0);
   esito = autostart_autodetect(filename, NULL, 0, AUTOSTART_MODE_LOAD);
   if (esito < 0) {
      esito = autostart_riprova_iniettando(filename, AUTOSTART_MODE_LOAD);
   }
   return c128_autostart_esito(esito);
}

void emux_drive_change_model(int unit) {
  struct menu_item *item;



  const int larghezza_max = 38;
  const int altezza_max = 22;

  int current_drive_type;
  int drive_reale_acceso = 0;
  resources_get_int_sprintf("Drive%iType", &current_drive_type, unit);
#ifdef HAVE_REALDEVICE
  drive_reale_acceso = emux_is_real_drive(unit);
#endif

  static int num_supported_drives = 19;
  static int supported_drives[] = {
     DRIVE_TYPE_1540,
     DRIVE_TYPE_1541,
     DRIVE_TYPE_1541II,
     DRIVE_TYPE_1551,
     DRIVE_TYPE_1570,
     DRIVE_TYPE_1571,
     DRIVE_TYPE_1571CR,
     DRIVE_TYPE_1581,
     DRIVE_TYPE_2000,
     DRIVE_TYPE_4000,
     DRIVE_TYPE_CMDHD,
     DRIVE_TYPE_2031,
     DRIVE_TYPE_2040,
     DRIVE_TYPE_3040,
     DRIVE_TYPE_4040,
     DRIVE_TYPE_1001,
     DRIVE_TYPE_8050,
     DRIVE_TYPE_8250,
     DRIVE_TYPE_9000,
  };

  static const char* drive_labels[] = {
     "1540",
     "1541",
     "1541II",
     "1551",
     "1570",
     "1571",
     "1571CR",
     "1581",
     "FD-2000",
     "FD-4000",
     "CMD HD",
     "2031",
     "2040",
     "3040",
     "4040",
     "SFD-1001",
     "8050",
     "8250",
     "D9090/60",
  };










  int usabili[32];
  int mancanti[8];
  int quanti = 0;
  int quanti_mancanti = 0;
  unsigned int bus = iec_available_busses();
  for (int i = 0 ; i < num_supported_drives; i++) {
    int tipo = supported_drives[i];



    if (tipo == DRIVE_TYPE_1540 && machine_class != VICE_MACHINE_VIC20) {
      continue;
    }












    if (drive_check_type(tipo, unit - 8) > 0) {
      usabili[quanti++] = i;
      continue;
    }
    if (   (tipo == DRIVE_TYPE_2000
         || tipo == DRIVE_TYPE_4000
         || tipo == DRIVE_TYPE_CMDHD)
        && drive_check_bus(tipo, bus)) {
      mancanti[quanti_mancanti++] = i;
    }
  }

#ifdef HAVE_REALDEVICE



  int mostra_reale = (bus & IEC_BUS_IEC) != 0;
  int reale_disponibile = emux_real_drive_available();



  int dove_reale = quanti > 0 ? quanti - 1 : 0;
#endif





  int larghezza = (int)strlen("None");
  for (int k = 0; k < quanti; k++) {
    int n = (int)strlen(drive_labels[usabili[k]]);
    if (n > larghezza) {
      larghezza = n;
    }
  }
  for (int k = 0; k < quanti_mancanti; k++) {
    int n = (int)strlen(drive_labels[mancanti[k]]) + (int)strlen(" (no ROM)");
    if (n > larghezza) {
      larghezza = n;
    }
  }
  int righe = quanti + quanti_mancanti + 1;
#ifdef HAVE_REALDEVICE
  if (mostra_reale) {
    if ((int)strlen("Real drive") > larghezza) {
      larghezza = (int)strlen("Real drive");
    }
    righe++;
  }
#endif
  larghezza += (int)strlen(" (*)") + 2;
  if (larghezza > larghezza_max) {
    larghezza = larghezza_max;
  }
  if (righe > altezza_max) {
    righe = altezza_max;
  }

  struct menu_item *model_root = ui_push_menu(larghezza, righe);

  item = ui_menu_add_button(MENU_DRIVE_MODEL_SELECT, model_root, "None");
  item->value = DRIVE_TYPE_NONE;
  if (current_drive_type == DRIVE_TYPE_NONE && !drive_reale_acceso) {
    strcat(item->displayed_value, " (*)");
  }

  for (int k = 0; k < quanti; k++) {
#ifdef HAVE_REALDEVICE
    if (mostra_reale && k == dove_reale) {



      item = ui_menu_add_button(MENU_DRIVE_MODEL_REAL, model_root,
                                "Real drive");
      if (!reale_disponibile) {
        item->disabled = 1;
      } else if (drive_reale_acceso) {
        strcat(item->displayed_value, " (*)");
      }
    }
#endif
    int i = usabili[k];
    item = ui_menu_add_button(MENU_DRIVE_MODEL_SELECT, model_root, drive_labels[i]);
    item->value = supported_drives[i];



    if (current_drive_type == supported_drives[i] && !drive_reale_acceso) {
      strcat(item->displayed_value, " (*)");
    }
  }

#ifdef HAVE_REALDEVICE








  if (mostra_reale && quanti == 0) {
    item = ui_menu_add_button(MENU_DRIVE_MODEL_REAL, model_root,
                              "Real drive");
    if (!reale_disponibile) {
      item->disabled = 1;
    } else if (drive_reale_acceso) {
      strcat(item->displayed_value, " (*)");
    }
  }
#endif



  for (int k = 0; k < quanti_mancanti; k++) {
    char scritta[48];
    int i = mancanti[k];
    snprintf(scritta, sizeof(scritta), "%s (no ROM)", drive_labels[i]);
    item = ui_menu_add_button(MENU_DRIVE_MODEL_SELECT, model_root, scritta);
    item->value = supported_drives[i];
    item->disabled = 1;
  }
}







int emux_get_shiftlock(void) {
  return keyboard_get_shiftlock();
}










































































































































































































































































































































































































































































































































































































void overlay_avviso(const char *testo);
void overlay_drive_xum(int posto, int si);

int emux_real_drive_available(void) {








#ifdef HAVE_REALDEVICE
  return raspi_opencbm_available();
#else
  return 0;
#endif
}






#ifdef HAVE_REALDEVICE











static int reale_passa_dal_bus(void) {
  return machine_class != VICE_MACHINE_VIC20;
}







#define RIPROVE_REALE 30
static int reale_voluto[4];
static int reale_tentativi[4];
static int reale_giri;



static int tde_prima_del_reale[4] = { -1, -1, -1, -1 };





static int bus_prima_del_reale[4] = { -1, -1, -1, -1 };
#endif

#ifdef HAVE_REALDEVICE



static void unita_vere_al_driver(void) {
  unsigned int maschera = 0;
  int u;

  for (u = 0; u < 4; u++) {
    if (reale_voluto[u]) {
      maschera |= 1u << (u + 8);
    }
  }
  raspi_opencbm_unita_vere(maschera);
}
#endif

void emux_set_real_drive(int unit) {
#ifdef HAVE_REALDEVICE
  int tmp = 1;
  int fsdev = ATTACH_DEVICE_NONE;

  if (unit < 8 || unit > 11) {
    return;
  }



  if (unit >= 8 && unit <= 11 && tde_prima_del_reale[unit - 8] < 0) {
    int gia = 0;
    resources_get_int_sprintf("BusDevice%i", &gia, unit);
    resources_get_int_sprintf("Drive%iTrueEmulation", &tmp, unit);
    tde_prima_del_reale[unit - 8] = gia ? 1 : tmp;
  }

  if (unit >= 8 && unit <= 11 && bus_prima_del_reale[unit - 8] < 0) {
    bus_prima_del_reale[unit - 8] = 0;
  }







  resources_set_int_sprintf("TrapDevice%i", reale_passa_dal_bus() ? 0 : 1,
                            unit);
  resources_set_int_sprintf("Drive%iTrueEmulation", 0, unit);
  if (reale_passa_dal_bus()) {
    resources_set_int_sprintf("BusDevice%i", 1, unit);
  }
  resources_set_int_sprintf("FileSystemDevice%i", ATTACH_DEVICE_REAL, unit);





  reale_voluto[unit - 8] = 1;
  unita_vere_al_driver();
  resources_get_int_sprintf("FileSystemDevice%i", &fsdev, unit);
  if (fsdev == ATTACH_DEVICE_REAL) {
    reale_tentativi[unit - 8] = 0;
  } else {
    reale_tentativi[unit - 8]++;
  }
#else
  (void)unit;
#endif
}






void emux_set_real_drive_log(int acceso) {
#ifdef HAVE_REALDEVICE
  raspi_opencbm_set_log(acceso);
#else
  (void)acceso;
#endif
}

int emux_real_drive_counters(int *v, int n) {
#ifdef HAVE_REALDEVICE
  return raspi_opencbm_conti(v, n);
#else
  (void)v; (void)n;
  return 0;
#endif
}

void emux_real_drive_reset_counters(void) {
#ifdef HAVE_REALDEVICE
  raspi_opencbm_azzera_conti();
#endif
}

int emux_real_drive_measure(int *v, int n) {
#ifdef HAVE_REALDEVICE
  return raspi_opencbm_misura(v, n);
#else
  (void)v; (void)n;
  return 0;
#endif
}

void emux_set_real_drive_veloce(int acceso) {
#ifdef HAVE_REALDEVICE
  raspi_opencbm_set_veloce(acceso);
#else
  (void)acceso;
#endif
}

void emux_set_real_drive_commodore(int si) {
#ifdef HAVE_REALDEVICE
  raspi_opencbm_set_commodore(si);
#else
  (void)si;
#endif
}

int emux_get_real_drive_commodore(void) {
#ifdef HAVE_REALDEVICE
  return raspi_opencbm_get_commodore();
#else
  return 0;
#endif
}













#define AUTOFIRE_SLOW 7
#define AUTOFIRE_FAST 14
void emux_set_autofire(int porta, int livello) {
  char nome[32];

  if (porta < 1 || porta > 2) {
    return;
  }
  if (livello < 0 || livello > 2) {
    livello = 0;
  }
  snprintf(nome, sizeof(nome), "JoyStick%dAutoFireMode", porta);
  if (resources_set_int(nome, JOYSTICK_AUTOFIRE_MODE_PRESS) < 0) {
    printf("[AF] Autofire porta %d: la porta non c'e'\n", porta);
    return;
  }
  snprintf(nome, sizeof(nome), "JoyStick%dAutoFireSpeed", porta);
  resources_set_int(nome, livello == 2 ? AUTOFIRE_FAST : AUTOFIRE_SLOW);
  snprintf(nome, sizeof(nome), "JoyStick%dAutoFire", porta);
  resources_set_int(nome, livello ? JOYSTICK_AUTOFIRE_ON : JOYSTICK_AUTOFIRE_OFF);
  printf("[AF] Autofire porta %d: %s\n", porta,
         livello == 2 ? "Fast" : (livello == 1 ? "Slow" : "Off"));
}












































int emux_real_drive_recover(int unit, int *v, int n) {
#ifdef HAVE_REALDEVICE
  unita_vere_al_driver();
  return raspi_opencbm_rimetti_in_piedi(unit, v, n);
#else
  (void)unit; (void)v; (void)n;
  return 0;
#endif
}



int emux_real_drive_unit_result(int unit, int *stato, int *tipo) {
#ifdef HAVE_REALDEVICE
  return raspi_opencbm_esito_unita(unit, stato, tipo);
#else
  (void)unit;
  if (stato != NULL) {
    *stato = 99;
  }
  if (tipo != NULL) {
    *tipo = 0;
  }
  return 0;
#endif
}















#ifndef RASPI_DIR_1541
#define RASPI_DIR_1541 0
#define RASPI_DIR_1571 1
#define RASPI_DIR_1581 2
#endif
#define DIR_XUM_SETTORI_MAX 64

typedef int (*dir_settore_t)(void *ctx, int traccia, int settore,
                             unsigned char *b, char *stato, int stato_max);



static void dir_contenuti_in_righe(image_contents_t *contents,
                                   void (*riga)(int tipo, unsigned int numero,
                                                const char *testo, void *ctx),
                                   void *ctx) {
  image_contents_file_list_t *entry;
  unsigned int numero = 0;
  char *testo;

  testo = image_contents_to_string(contents, IMAGE_CONTENTS_STRING_PETSCII);
  if (testo != NULL) {
    riga(0, 0, testo, ctx);
    lib_free(testo);
  }
  for (entry = contents->file_list; entry != NULL; entry = entry->next) {
    ++numero;
    testo = image_contents_file_to_string(entry,
                                          IMAGE_CONTENTS_STRING_PETSCII);
    if (testo != NULL) {
      riga(1, numero, testo, ctx);
      lib_free(testo);
    }
  }
  if (contents->blocks_free >= 0) {
    char liberi[32];
    snprintf(liberi, sizeof liberi, "%d BLOCKS FREE.",
             contents->blocks_free);
    riga(2, 0, liberi, ctx);
  }
}

static image_contents_t *dir_dai_settori(dir_settore_t leggi, void *ctx,
                                         int formato, char *stato,
                                         int stato_max, int *fermato) {
  unsigned char h[256], b1[256], b2[256], buf[256];
  unsigned char visti_t[DIR_XUM_SETTORI_MAX], visti_s[DIR_XUM_SETTORI_MAX];
  image_contents_t *contents;
  image_contents_file_list_t *lp = NULL;
  int t, s, k, j, visti = 0, liberi = 0, codice;
  int dir_t = formato == RASPI_DIR_1581 ? 40 : 18;

  *fermato = 0;
  if (leggi(ctx, dir_t, 0, h, stato, stato_max) != 0) {
    return NULL;
  }
  if (formato == RASPI_DIR_1581 &&
      (leggi(ctx, 40, 1, b1, stato, stato_max) != 0 ||
       leggi(ctx, 40, 2, b2, stato, stato_max) != 0)) {
    return NULL;
  }

  contents = image_contents_new();
  if (formato == RASPI_DIR_1581) {
    memcpy(contents->name, h + 4, IMAGE_CONTENTS_NAME_LEN);
    memcpy(contents->id, h + 22, IMAGE_CONTENTS_ID_LEN);
    for (t = 1; t < 40; t++) {
      liberi += b1[16 + 6 * (t - 1)];
    }
    for (t = 41; t <= 80; t++) {
      liberi += b2[16 + 6 * (t - 41)];
    }
  } else {
    memcpy(contents->name, h + 144, IMAGE_CONTENTS_NAME_LEN);
    memcpy(contents->id, h + 162, IMAGE_CONTENTS_ID_LEN);
    for (t = 1; t <= 35; t++) {
      if (t != 18) {
        liberi += h[4 * t];
      }
    }
    if (formato == RASPI_DIR_1571 && (h[3] & 0x80)) {
      for (t = 36; t <= 70; t++) {
        if (t != 53) {
          liberi += h[221 + t - 36];
        }
      }
    }
  }
  contents->name[IMAGE_CONTENTS_NAME_LEN] = 0;
  contents->id[IMAGE_CONTENTS_ID_LEN] = 0;
  contents->blocks_free = liberi;
  contents->partition = 0;
  contents->file_list = NULL;

  t = dir_t;
  s = formato == RASPI_DIR_1581 ? 3 : 1;
  while (visti < DIR_XUM_SETTORI_MAX) {
    for (k = 0; k < visti; k++) {
      if (visti_t[k] == t && visti_s[k] == s) {
        break;
      }
    }
    if (k < visti) {
      break;
    }
    visti_t[visti] = (unsigned char)t;
    visti_s[visti] = (unsigned char)s;
    visti++;

    codice = leggi(ctx, t, s, buf, stato, stato_max);
    if (codice != 0) {
      *fermato = codice;
      break;
    }
    for (j = 0; j < 8; j++) {
      const unsigned char *p = buf + 32 * j;
      if (p[2] != 0) {
        image_contents_file_list_t *nuovo = lib_malloc(sizeof(*nuovo));
        int i;

        nuovo->size = (int)p[30] + ((int)p[31] << 8);
        for (i = 0; i < IMAGE_CONTENTS_FILE_NAME_LEN; i++) {
          nuovo->name[i] = p[5 + i];
        }
        nuovo->name[IMAGE_CONTENTS_FILE_NAME_LEN] = 0;
        sprintf((char *)nuovo->type, "%c%s%c",
                (p[2] & CBMDOS_FT_CLOSED) ? ' ' : '*',
                cbmdos_filetype_get(p[2] & 0x07),
                (p[2] & CBMDOS_FT_LOCKED) ? '<' : ' ');
        nuovo->next = NULL;
        nuovo->prev = lp;
        if (lp == NULL) {
          contents->file_list = nuovo;
        } else {
          lp->next = nuovo;
        }
        lp = nuovo;
      }
    }
    if (buf[0] == 0) {
      break;
    }
    t = buf[0];
    s = buf[1];
  }
  return contents;
}

#ifdef HAVE_REALDEVICE
static int dir_xum_leggi(void *ctx, int traccia, int settore,
                         unsigned char *b, char *stato, int stato_max) {
  (void)ctx;
  return raspi_opencbm_dir_settore(traccia, settore, b, stato, stato_max);
}
#endif


























































































int emux_real_drive_directory(int unita,
                              void (*riga)(int tipo, unsigned int numero,
                                           const char *testo, void *ctx),
                              void *ctx, char *perche, int perche_max,
                              int *fermato) {
  image_contents_t *contents = NULL;
  char stato[48];
  int esito = -1;
  int fermo = 0;

  stato[0] = 0;
  if (perche != NULL && perche_max > 0) {
    perche[0] = 0;
  }







  {
#ifdef HAVE_REALDEVICE
    int formato = raspi_opencbm_dir_apri(unita, stato, (int)sizeof(stato));
    if (formato < 0) {
      esito = formato;
    } else {
      contents = dir_dai_settori(dir_xum_leggi, NULL, formato, stato,
                                 (int)sizeof(stato), &fermo);
      raspi_opencbm_dir_chiudi();
      esito = contents != NULL ? 0 : -4;
    }
#else
    (void)unita;
#endif
  }
  if (perche != NULL && perche_max > 0 && (esito != 0 || fermo)) {
    snprintf(perche, (size_t)perche_max, "%s", stato);
  }
  if (fermato != NULL) {
    *fermato = fermo;
  }
  if (contents != NULL) {
    if (riga != NULL) {
      dir_contenuti_in_righe(contents, riga, ctx);
    }
    image_contents_destroy(contents);
  }
  printf("[XUM] Directory of drive %d on XUM1541: esito %d, fermato %d%s%s\n",
         unita, esito, fermo, stato[0] ? ", " : "", stato);
  return esito;
}

void emux_set_real_drive_respiro(int us) {
#ifdef HAVE_REALDEVICE
  raspi_opencbm_set_respiro(us);
#else
  (void)us;
#endif
}

int emux_real_drive_turbo(int unit, char *nome, int nome_max,
                          char *dove, int dove_max, int *v, int n) {
#ifdef HAVE_REALDEVICE
  return raspi_opencbm_turbo_prova(unit, nome, nome_max, dove, dove_max, v, n);
#else
  (void)unit; (void)nome; (void)nome_max; (void)dove; (void)dove_max;
  (void)v; (void)n;
  return 0;
#endif
}

void emux_want_real_drive(int unit) {
#ifdef HAVE_REALDEVICE
  if (unit < 8 || unit > 11) {
    return;
  }
  reale_voluto[unit - 8] = 1;
  reale_tentativi[unit - 8] = 0;
  unita_vere_al_driver();
  if (emux_real_drive_available()) {
    emux_set_real_drive(unit);
  }
#else
  (void)unit;
#endif
}



void emux_real_drive_tick(void) {
#ifdef HAVE_REALDEVICE
  int u;
  int lavoro = 0;


  overlay_drive_xum(0, reale_voluto[0]);
  overlay_drive_xum(1, reale_voluto[1]);

  for (u = 0; u < 4; u++) {
    if (reale_voluto[u] && reale_tentativi[u] < RIPROVE_REALE) {
      lavoro = 1;
    }
  }
  if (!lavoro) {
    return;
  }
  if (++reale_giri < 50) {
    return;
  }
  reale_giri = 0;




  if (!emux_real_drive_available()) {





















    static unsigned long usb_pronta_da = 0;
    if (bmc_usb_pronta && usb_pronta_da == 0) {
      usb_pronta_da = circle_get_ticks();
      if (usb_pronta_da == 0) {
        usb_pronta_da = 1;
      }
    } else if (usb_pronta_da != 0 &&
               circle_get_ticks() - usb_pronta_da >=
                   (circle_get_model() >= 4 ? 12000000UL : 3000000UL)) {
      int tornate = 0;
      for (u = 0; u < 4; u++) {
        int fsdev = ATTACH_DEVICE_NONE;
        if (!reale_voluto[u]) {
          continue;
        }
        resources_get_int_sprintf("FileSystemDevice%i", &fsdev, u + 8);
        if (fsdev == ATTACH_DEVICE_REAL) {
          continue;
        }
        emux_leave_real_drive(u + 8);
        emux_use_emulated_drive(u + 8);
        emux_refresh_drive_items(u + 8);
        tornate++;




      }
      if (tornate) {
        overlay_avviso("NO XUM FOUND");
      }
    }
    return;
  }

  for (u = 0; u < 4; u++) {
    int fsdev = ATTACH_DEVICE_NONE;
    if (!reale_voluto[u] || reale_tentativi[u] >= RIPROVE_REALE) {
      continue;
    }
    resources_get_int_sprintf("FileSystemDevice%i", &fsdev, u + 8);
    if (fsdev == ATTACH_DEVICE_REAL) {
      reale_tentativi[u] = 0;
      continue;
    }
    emux_set_real_drive(u + 8);
    emux_refresh_drive_items(u + 8);
  }
#endif
}





void emux_leave_real_drive(int unit) {
#ifdef HAVE_REALDEVICE
  int fsdev = ATTACH_DEVICE_NONE;
  int bus = 0;

  if (unit < 8 || unit > 11) {
    return;
  }

  resources_get_int_sprintf("FileSystemDevice%i", &fsdev, unit);
  resources_get_int_sprintf("BusDevice%i", &bus, unit);








  if (fsdev != ATTACH_DEVICE_REAL && bus == 0 && !reale_voluto[unit - 8]) {
    return;
  }



  reale_voluto[unit - 8] = 0;
  reale_tentativi[unit - 8] = 0;
  unita_vere_al_driver();

  resources_set_int_sprintf("FileSystemDevice%i", ATTACH_DEVICE_FS, unit);





  resources_set_int_sprintf("Drive%iTrueEmulation",
                            tde_prima_del_reale[unit - 8] >= 0
                                ? tde_prima_del_reale[unit - 8] : 1, unit);
  tde_prima_del_reale[unit - 8] = -1;

  resources_set_int_sprintf("BusDevice%i",
                            bus_prima_del_reale[unit - 8] >= 0
                                ? bus_prima_del_reale[unit - 8] : 0, unit);
  bus_prima_del_reale[unit - 8] = -1;
#else
  (void)unit;
#endif
}









void emux_tde_scelta(int unit) {
  if (unit == 8) {
    tde_accesa_da_se = 0;
  }
}

void emux_use_emulated_drive(int unit) {
  int ora = -1;

  if (unit < 8 || unit > 11) {
    return;
  }



  if (resources_get_int_sprintf("TrapDevice%i", &ora, unit) < 0 || ora != 0) {
    resources_set_int_sprintf("TrapDevice%i", 0, unit);
  }
  if (resources_get_int_sprintf("Drive%iTrueEmulation", &ora, unit) < 0 || ora != 1) {
    resources_set_int_sprintf("Drive%iTrueEmulation", 1, unit);
    if (unit == 8) {
      tde_accesa_da_se = 1;
    }
  }
}






int emux_is_real_drive(int unit) {
  int fsdev = ATTACH_DEVICE_NONE;
  int bus = 0;

  if (unit < 8 || unit > 11) {
    return 0;
  }
  resources_get_int_sprintf("FileSystemDevice%i", &fsdev, unit);
  resources_get_int_sprintf("BusDevice%i", &bus, unit);
#ifdef HAVE_REALDEVICE




  if (reale_voluto[unit - 8]) {
    return 1;
  }
#endif
  return (fsdev == ATTACH_DEVICE_REAL || bus != 0) ? 1 : 0;
}






void voci_disco1_aggiorna(int unit);


int bmc_vicerc_ha(const char *parte);
int bmc_vicerc_ha(const char *parte) {
  char riga[256];
  int si = 0;
  FILE *fp = fopen("/vicerc", "r");
  if (fp == NULL) {
    return 0;
  }
  while (!si && fgets(riga, sizeof(riga), fp) != NULL) {
    si = strncmp(riga, parte, strlen(parte)) == 0;
  }
  fclose(fp);
  return si;
}

static struct menu_item *voce_virtuali = NULL;
void emux_refresh_drive_items(int unit) {
  int tmp = 0;

  if (unit < 8 || unit > 11) {
    return;
  }
  if (voce_tde[unit - 8] != NULL) {
    resources_get_int_sprintf("Drive%iTrueEmulation", &tmp, unit);
    voce_tde[unit - 8]->value = tmp ? 1 : 0;
  }
  if (voce_iec[unit - 8] != NULL) {
    emux_get_int_1(Setting_IECDeviceN, &tmp, unit);
    voce_iec[unit - 8]->value = tmp ? 1 : 0;
  }
  if (unit == 8 && voce_virtuali != NULL) {
    emux_get_int_1(Setting_IECDeviceN, &tmp, 8);
    voce_virtuali->value = tmp ? 1 : 0;
  }
  voci_disco1_aggiorna(unit);
}

void emux_add_drive_option(struct menu_item* root, int drive) {
  int tmp;





  if (emux_machine_class == BMC64_MACHINE_CLASS_PET ||
      emux_machine_class == BMC64_MACHINE_CLASS_PLUS4EMU) {
    return;
  }

  if (drive < 0) {
     // Options applicable to all drives


     tmp = 0;
     emux_get_int_1(Setting_IECDeviceN, &tmp, 8);
     voce_virtuali = ui_menu_add_toggle(MENU_VIRTUAL_DEVICES, root, "Virtual Devices", tmp);
     return;
  }

  assert (drive >=8 && drive <=11);

  struct menu_item* parent = ui_menu_add_folder(root, "Options");

  resources_get_int_sprintf("Drive%iTrueEmulation", &tmp, drive);
  voce_tde[drive - 8] =
      ui_menu_add_toggle(MENU_DRIVE_TRUE_EMULATION, parent,
                         "True Drive Emulation", tmp);
  voce_tde[drive - 8]->sub_id = drive;



  if (emux_machine_class != BMC64_MACHINE_CLASS_C64 &&
      emux_machine_class != BMC64_MACHINE_CLASS_SCPU64 &&
      emux_machine_class != BMC64_MACHINE_CLASS_C128) {
    return;
  }

  resources_get_int_sprintf("Drive%iParallelCable", &tmp, drive);

  int index = 0;
  switch (tmp) {
    case DRIVE_PC_NONE:
       index = 0; break;
    case DRIVE_PC_STANDARD:
       index = 1; break;
    case DRIVE_PC_DD3:
       index = 2; break;
    case DRIVE_PC_FORMEL64:
       index = 3; break;
    default:
       return;
  }

  int id;
  switch (drive) {
     case 8:
        id = MENU_PARALLEL_8;
        break;
     case 9:
        id = MENU_PARALLEL_9;
        break;
     case 10:
        id = MENU_PARALLEL_10;
        break;
     case 11:
        id = MENU_PARALLEL_11;
        break;
     default:
        id = MENU_PARALLEL_8;
  }

  struct menu_item* child =
      ui_menu_add_multiple_choice(id, parent, "Parallel Cable");
  child->num_choices = 4;
  child->value = index;
  strcpy(child->choices[0], "None");
  strcpy(child->choices[1], "Standard");
  strcpy(child->choices[2], "Dolphin DOS");
  strcpy(child->choices[3], "Formel 64");
  child->choice_ints[0] = DRIVE_PC_NONE;
  child->choice_ints[1] = DRIVE_PC_STANDARD;
  child->choice_ints[2] = DRIVE_PC_DD3;
  child->choice_ints[3] = DRIVE_PC_FORMEL64;


  resources_get_int_sprintf("Drive%iRAM2000", &tmp, drive);
  voce_ram_drive[drive - 8][0] = ui_menu_add_toggle(MENU_DRIVE_RAM_2000, parent, "RAM 2000", tmp);
  voce_ram_drive[drive - 8][0]->sub_id = drive;

  resources_get_int_sprintf("Drive%iRAM4000", &tmp, drive);
  voce_ram_drive[drive - 8][1] = ui_menu_add_toggle(MENU_DRIVE_RAM_4000, parent, "RAM 4000", tmp);
  voce_ram_drive[drive - 8][1]->sub_id = drive;

  resources_get_int_sprintf("Drive%iRAM6000", &tmp, drive);
  voce_ram_drive[drive - 8][2] = ui_menu_add_toggle(MENU_DRIVE_RAM_6000, parent, "RAM 6000", tmp);
  voce_ram_drive[drive - 8][2]->sub_id = drive;

  resources_get_int_sprintf("Drive%iRAM8000", &tmp, drive);
  voce_ram_drive[drive - 8][3] = ui_menu_add_toggle(MENU_DRIVE_RAM_8000, parent, "RAM 8000", tmp);
  voce_ram_drive[drive - 8][3]->sub_id = drive;

  resources_get_int_sprintf("Drive%iRAMA000", &tmp, drive);
  voce_ram_drive[drive - 8][4] = ui_menu_add_toggle(MENU_DRIVE_RAM_A000, parent, "RAM A000", tmp);
  voce_ram_drive[drive - 8][4]->sub_id = drive;

  int button;
  switch (drive) {
     case 8:
        id = MENU_CMDHD_MODE_8;
        button = drive_get_button(0);
        break;
     case 9:
        id = MENU_CMDHD_MODE_9;
        button = drive_get_button(1);
        break;
     case 10:
        id = MENU_CMDHD_MODE_10;
        button = drive_get_button(2);
        break;
     case 11:
        id = MENU_CMDHD_MODE_11;
        button = drive_get_button(3);
        break;
     default:
        id = MENU_CMDHD_MODE_8;
        button = drive_get_button(0);
        break;
  }

  if (button == 1) {
     index = 2; // Configuration
  } else if (button == 6) {
     index = 1; // Initialization
  } else {
     index = 0; // Normal
  }

  child = ui_menu_add_multiple_choice(id, parent, "CMDHD Mode");
  child->num_choices = 3;
  child->value = index;
  strcpy(child->choices[0], "Normal");
  strcpy(child->choices[1], "Initialization");
  strcpy(child->choices[2], "Configuration");
  child->choice_ints[0] = 0; // all switches off
  child->choice_ints[1] = 6; // swap8 and swap9 on
  child->choice_ints[2] = 1; // write protect on
}



static int nome_gia_usato(const char *percorso) {
  FILE *fp = fopen(percorso, "rb");

  if (fp == NULL) {
    return 0;
  }
  fclose(fp);
  ui_error("File already exists");
  return 1;
}

void emux_create_disk(struct menu_item* item, fullpath_func f_fullpath) {
     char ext[5];
     int image_type;
     switch (item->id) {
       case MENU_CREATE_D64_FILE:
         image_type = DISK_IMAGE_TYPE_D64;
         strcpy(ext, ".d64");
         break;
       case MENU_CREATE_D67_FILE:
         image_type = DISK_IMAGE_TYPE_D67;
         strcpy(ext, ".d67");
         break;
       case MENU_CREATE_D71_FILE:
         image_type = DISK_IMAGE_TYPE_D71;
         strcpy(ext, ".d71");
         break;
       case MENU_CREATE_D80_FILE:
         image_type = DISK_IMAGE_TYPE_D80;
         strcpy(ext, ".d80");
         break;
       case MENU_CREATE_D81_FILE:
         image_type = DISK_IMAGE_TYPE_D81;
         strcpy(ext, ".d81");
         break;
       case MENU_CREATE_D82_FILE:
         image_type = DISK_IMAGE_TYPE_D82;
         strcpy(ext, ".d82");
         break;
       case MENU_CREATE_D1M_FILE:
         image_type = DISK_IMAGE_TYPE_D1M;
         strcpy(ext, ".d1m");
         break;
       case MENU_CREATE_D2M_FILE:
         image_type = DISK_IMAGE_TYPE_D2M;
         strcpy(ext, ".d2m");
         break;
       case MENU_CREATE_D4M_FILE:
         image_type = DISK_IMAGE_TYPE_D4M;
         strcpy(ext, ".d4m");
         break;
       case MENU_CREATE_G64_FILE:
         image_type = DISK_IMAGE_TYPE_G64;
         strcpy(ext, ".g64");
         break;
       case MENU_CREATE_G71_FILE:
         image_type = DISK_IMAGE_TYPE_G71;
         strcpy(ext, ".g71");
         break;
       case MENU_CREATE_P64_FILE:
         image_type = DISK_IMAGE_TYPE_P64;
         strcpy(ext, ".p64");
         break;
       case MENU_CREATE_X64_FILE:
         image_type = DISK_IMAGE_TYPE_X64;
         strcpy(ext, ".x64");
         break;
       case MENU_CREATE_DHD_FILE:
         image_type = DISK_IMAGE_TYPE_DHD;
         strcpy(ext, ".dhd");
         break;
       default:
         return;
     }

    char *fname = item->str_value;
    // Don't allow overwriting an existing file. Just ignore it.
    if (item->type != TEXTFIELD || !menu_nome_nuovo(fname, ext)) {
      return;
    }

    if (nome_gia_usato(f_fullpath(DIR_DISKS, fname))) {
      return;
    }

    ui_info("Creating...");
    if (vdrive_internal_create_format_disk_image(
         f_fullpath(DIR_DISKS, fname), "DISK", image_type) < 0) {
      ui_pop_menu();
      ui_error("Create disk image failed");
    } else {
      menu_file_nuovo(0, fname, f_fullpath(DIR_DISKS, fname));
    }
}

void emux_create_tape(struct menu_item* item, fullpath_func f_fullpath) {
    char ext[5];
    int image_type;

    image_type = DISK_IMAGE_TYPE_TAP;
    strcpy(ext, ".tap");

    char *fname = item->str_value;
    // Don't allow overwriting an existing file. Just ignore it.
    if (item->type != TEXTFIELD || !menu_nome_nuovo(fname, ext)) {
      return;
    }

    if (nome_gia_usato(f_fullpath(DIR_TAPES, fname))) {
      return;
    }

    ui_info("Creating...");
    if (cbmimage_create_image(
         f_fullpath(DIR_TAPES, fname), image_type) < 0) {
      ui_pop_menu();
      ui_error("Create tape image failed");
    } else {
      menu_file_nuovo(1, fname, f_fullpath(DIR_TAPES, fname));
    }
}

void emux_set_joy_port_device(int port_num, int dev_id) {
  int vice_id = JOYPORT_ID_NONE;
  switch (dev_id) {
     case JOYDEV_NONE:
        vice_id = JOYPORT_ID_NONE;
        break;
     case JOYDEV_MOUSE:

        vice_id = mousedrv_mouse_type_to_joyport_id(
            mousedrv_get_mouse_type());
        break;
     case JOYDEV_MOUSE_MICROMYS:
        vice_id = JOYPORT_ID_MOUSE_MICROMYS;
        break;
     case JOYDEV_SPINNER:





        vice_id = JOYPORT_ID_PADDLES;
        if (port_num == 1 || port_num == 2) {
           resources_set_int(port_num == 1 ? "PaddlesInput1" : "PaddlesInput2",
                             1);
           joystick_set_paddle_value(port_num - 1, 0);
        }
        break;
     default:
        vice_id = JOYPORT_ID_JOYSTICK;
        break;
  }



  {
    extern int pot_x_high_value, pot_y_high_value;
    if (port_num >= 1 && port_num <= 4) {
      joystick_set_potx(port_num - 1, (uint8_t)pot_x_high_value);
      joystick_set_poty(port_num - 1, (uint8_t)pot_y_high_value);
    }
  }
  switch (port_num) {
  case 1:
     resources_set_int("JoyPort1Device", vice_id);
     break;
  case 2:
     resources_set_int("JoyPort2Device", vice_id);
     break;
  case 3:
     resources_set_int("JoyPort3Device", vice_id);
     break;
  case 4:
     resources_set_int("JoyPort4Device", vice_id);
     break;
  default:

     if (port_num >= 5 && port_num <= MAX_JOY_PORTS) {
        resources_set_int_sprintf("JoyPort%iDevice", vice_id, port_num);
     }
     break;
  }
}

void emux_set_joy_pot_x(int port, int value) {
   joystick_set_potx(port, value);
}

void emux_set_joy_pot_y(int port, int value) {
   joystick_set_poty(port, value);
}

extern int emux_nastro_sulla_scheda(int subito);

int emux_attach_tape_image(char* filename) {
   emux_nastro_sulla_scheda(1);
   int esito = tape_image_attach(1, filename);


   if (esito == 0) {
     emux_set_int(Setting_Datasette, 1);
   }
   return esito;
}

void emux_detach_tape(void) {
   emux_nastro_sulla_scheda(1);
   tape_image_detach(1);
}

static int viceSidEngineToBmcChoice(int viceEngine) {
  switch (viceEngine) {
  case SID_ENGINE_FASTSID:
    return MENU_SID_ENGINE_FAST;
  case SID_ENGINE_RESID:
    return MENU_SID_ENGINE_RESID;
#ifdef HAVE_RESIDFP
  case SID_ENGINE_RESIDFP:
    return MENU_SID_ENGINE_RESIDFP;
#endif
  default:
    return MENU_SID_ENGINE_RESID;
  }
}

static int viceSidModelToBmcChoice(int viceModel) {
  switch (viceModel) {
  case SID_MODEL_6581:
    return MENU_SID_MODEL_6581;
  case SID_MODEL_8580:
    return MENU_SID_MODEL_8580;
  case SID_MODEL_8580D:
    return MENU_SID_MODEL_8580_DIGIBOOST;
  case SID_MODEL_DTVSID:
    return MENU_SID_MODEL_DTVSID;
  default:
    return MENU_SID_MODEL_6581;
  }
}





static void sid_scelte_modello(struct menu_item *child) {
  child->num_choices = 3;
  strcpy(child->choices[MENU_SID_MODEL_6581], "6581");
  strcpy(child->choices[MENU_SID_MODEL_8580], "8580");
  strcpy(child->choices[MENU_SID_MODEL_8580_DIGIBOOST], "8580 + Digi Boost");
  child->choice_ints[MENU_SID_MODEL_6581] = SID_MODEL_6581;
  child->choice_ints[MENU_SID_MODEL_8580] = SID_MODEL_8580;
  child->choice_ints[MENU_SID_MODEL_8580_DIGIBOOST] = SID_MODEL_8580D;

  if (machine_class == VICE_MACHINE_C64DTV) {
    child->num_choices = 4;
    strcpy(child->choices[MENU_SID_MODEL_DTVSID], "DTV SID");
    child->choice_ints[MENU_SID_MODEL_DTVSID] = SID_MODEL_DTVSID;
  }
}

static int viceSidResamplingToBmcChoice(int method) {
  switch (method) {
  case SID_RESID_SAMPLING_FAST:
    return MENU_SID_SAMPLING_FAST;
  case SID_RESID_SAMPLING_INTERPOLATION:
    return MENU_SID_SAMPLING_INTERPOLATION;
  case SID_RESID_SAMPLING_RESAMPLING:
    return MENU_SID_SAMPLING_RESAMPLING;
  case SID_RESID_SAMPLING_FAST_RESAMPLING:
    return MENU_SID_SAMPLING_FAST_RESAMPLING;
  default:
    return MENU_SID_SAMPLING_FAST;
  }
}

void emux_add_tape_options(struct menu_item* parent) {
}







#define BMC_INDICE_CUSTOM (KBD_INDEX_USERPOS + 100)



#define BMC_INDICE_KEYRAH (KBD_INDEX_USERPOS + 101)
#define BMC_FILE_KEYRAH "rpi_keyrah_v3_pos.vkm"



#define BMC_INDICE_TYNEMOUTH (KBD_INDEX_USERPOS + 102)
#define BMC_FILE_TYNEMOUTH "rpi_tynemouth_pos.vkm"

static int layout_conta_per_indice(int idx) {
  return idx == KBD_INDEX_SYM || idx == KBD_INDEX_POS;
}


static int keymap_esiste(const char *nome) {
  char *dove = NULL;
  int res = sysfile_locate(nome, machine_name, &dove);
  lib_free(dove);
  return res == 0;
}



static int tipo_tastiera(void) {
  int tipo;
  if (resources_get_int("KeyboardType", &tipo) < 0) {
    return -1;
  }
  return tipo;
}

static const struct {
  const char *nome;
  int mappa;
} le_disposizioni[] = {
  { "US", KBD_MAPPING_US },
  { "Italiana", KBD_MAPPING_IT },
  { "British", KBD_MAPPING_UK },
  { "Deutsch", KBD_MAPPING_DE },
  { "Espanol", KBD_MAPPING_ES },
};
#define N_DISPOSIZIONI ((int)(sizeof(le_disposizioni) / sizeof(le_disposizioni[0])))











static int mappatura_per_il_menu(int idx) {
  switch (idx) {
  case KBD_INDEX_POS:     return KEYBOARD_MAPPING_POS;
  case KBD_INDEX_USERPOS: return KEYBOARD_MAPPING_MAXI;
  case BMC_INDICE_CUSTOM:  return KEYBOARD_MAPPING_CUSTOM;
  case BMC_INDICE_KEYRAH:  return KEYBOARD_MAPPING_KEYRAH;
  case BMC_INDICE_TYNEMOUTH: return KEYBOARD_MAPPING_TYNEMOUTH;
  default:                return KEYBOARD_MAPPING_SYM;
  }
}

static int disposizione_per_il_menu(int mappa) {
  switch (mappa) {
  case KBD_MAPPING_IT: return MENU_TEXT_LAYOUT_IT;
  case KBD_MAPPING_UK: return MENU_TEXT_LAYOUT_UK;
  case KBD_MAPPING_DE: return MENU_TEXT_LAYOUT_DE;
  case KBD_MAPPING_ES: return MENU_TEXT_LAYOUT_ES;
  default:             return MENU_TEXT_LAYOUT_US;
  }
}




static void aggiorna_tastiera_del_menu(void) {
  if (keyboard_mapping_item != NULL) {
    ui_set_keyboard_mapping(mappatura_per_il_menu(
        keyboard_mapping_item->choice_ints[keyboard_mapping_item->value]));
  }
  if (keyboard_layout_item != NULL) {
    ui_set_keyboard_layout(disposizione_per_il_menu(
        keyboard_layout_item->choice_ints[keyboard_layout_item->value]));
  }
}

static void rifai_elenco_disposizioni(int idx) {
  int tipo = tipo_tastiera();
  int mappa_ora = KBD_MAPPING_US;
  int conta = layout_conta_per_indice(idx);
  int n = 0;
  int i;

  if (keyboard_layout_item == NULL) {
    return;
  }
  resources_get_int("KeyboardMapping", &mappa_ora);

  for (i = 0; i < N_DISPOSIZIONI; i++) {
    if (!conta && le_disposizioni[i].mappa != KBD_MAPPING_US) {
      continue;
    }
    if (conta &&
        keyboard_is_keymap_valid(idx, le_disposizioni[i].mappa, tipo) != 0) {
      continue;
    }
    strcpy(keyboard_layout_item->choices[n], le_disposizioni[i].nome);
    keyboard_layout_item->choice_ints[n] = le_disposizioni[i].mappa;
    n++;
  }
  if (n == 0) {
    strcpy(keyboard_layout_item->choices[0], "US");
    keyboard_layout_item->choice_ints[0] = KBD_MAPPING_US;
    n = 1;
  }
  keyboard_layout_item->num_choices = n;
  keyboard_layout_item->disabled = (n <= 1);

  keyboard_layout_item->value = 0;
  for (i = 0; i < n; i++) {
    if (keyboard_layout_item->choice_ints[i] == mappa_ora) {
      keyboard_layout_item->value = i;
      break;
    }
  }



  if (keyboard_layout_item->choice_ints[keyboard_layout_item->value] !=
      mappa_ora) {
    resources_set_int("KeyboardMapping",
        keyboard_layout_item->choice_ints[keyboard_layout_item->value]);
  }
}








#define BMC_FILE_CUSTOM "user_pos.vkm"

static int user_pos_keymap_is(const char *expected) {
   const char *name = NULL;
   if (resources_get_string("KeymapUserPosFile", &name) < 0 || name == NULL) {
      return 0;
   }
   return strcmp(name, expected) == 0;
}





#define BMC_FILE_MAXI "rpi_maxi_pos.vkm"
#define BMC_FILE_MAXI_PET_GRAFICA "rpi_maxi_grus_pos.vkm"
#define BMC_FILE_MAXI_PET_BUSINESS "rpi_maxi_buuk_pos.vkm"

static const char *bmc_file_maxi(void) {
   if (machine_class != VICE_MACHINE_PET) {
      return BMC_FILE_MAXI;
   }
   return tipo_tastiera() == 4 ? BMC_FILE_MAXI_PET_GRAFICA : BMC_FILE_MAXI_PET_BUSINESS;
}







extern const char *emux_nome_modello(void) __attribute__((weak));

static void maxi_nome(char *dove, size_t quanto) {
   const char *m = NULL;
   if (machine_class != VICE_MACHINE_PET) {
      snprintf(dove, quanto, "Maxi Positional");
      return;
   }
   if (emux_nome_modello != NULL) {
      m = emux_nome_modello();
   }
   snprintf(dove, quanto, "%s (C64 Keys)", m != NULL ? m : "PET");
}

static void maxi_nome_aggiorna(void) {
   int i;
   if (keyboard_mapping_item == NULL) {
      return;
   }
   for (i = 0; i < keyboard_mapping_item->num_choices; i++) {
      if (keyboard_mapping_item->choice_ints[i] == KBD_INDEX_USERPOS) {
         maxi_nome(keyboard_mapping_item->choices[i], sizeof(keyboard_mapping_item->choices[i]));
      }
   }
}




void emux_maxi_segui_tastiera(void);
void emux_maxi_segui_tastiera(void) {
   int indice = -1;
   maxi_nome_aggiorna();
   if (machine_class != VICE_MACHINE_PET ||
       resources_get_int("KeymapIndex", &indice) < 0 || indice != KBD_INDEX_USERPOS) {
      return;
   }
   if (!user_pos_keymap_is(BMC_FILE_MAXI_PET_GRAFICA) &&
       !user_pos_keymap_is(BMC_FILE_MAXI_PET_BUSINESS)) {
      return;
   }
   if (!user_pos_keymap_is(bmc_file_maxi()) && keymap_esiste(bmc_file_maxi())) {
      resources_set_string("KeymapUserPosFile", bmc_file_maxi());
      log_message(LOG_DEFAULT, "Maxi del PET: %s (tipo di tastiera %d)",
                  bmc_file_maxi(), tipo_tastiera());
   }
}

static int indice_vice(int scelta) {
   return (scelta == BMC_INDICE_CUSTOM || scelta == BMC_INDICE_KEYRAH ||
           scelta == BMC_INDICE_TYNEMOUTH) ? KBD_INDEX_USERPOS : scelta;
}

static int emux_active_keyboard_matrix(BmxKeyboardMatrix *matrix) {
   if (matrix == NULL) {
      return 0;
   }
   switch (machine_class) {
      case VICE_MACHINE_C64:
      case VICE_MACHINE_C64SC:
      case VICE_MACHINE_SCPU64:
      case VICE_MACHINE_C64DTV:
         *matrix = BMX_KEYBOARD_MATRIX_C64;
         break;
      case VICE_MACHINE_C128:
         *matrix = BMX_KEYBOARD_MATRIX_C128;
         break;
      case VICE_MACHINE_VIC20:
         *matrix = BMX_KEYBOARD_MATRIX_VIC20;
         break;
      case VICE_MACHINE_PLUS4:
         *matrix = BMX_KEYBOARD_MATRIX_PLUS4;
         break;
      case VICE_MACHINE_PET:
         switch (tipo_tastiera()) {
            case 1:
               *matrix = BMX_KEYBOARD_MATRIX_PET_BUSINESS_US;
               break;
            case 2:
               *matrix = BMX_KEYBOARD_MATRIX_PET_BUSINESS_DE;
               break;
            case 4:
               *matrix = BMX_KEYBOARD_MATRIX_PET_GRAPHICS;
               break;
            default:
               /* The Japanese PET matrix is not documented separately. */
               *matrix = BMX_KEYBOARD_MATRIX_PET_BUSINESS_UK;
               break;
         }
         break;
      default:
         return 0;
   }
   return 1;
}

static int matrice_cerca(BmxKeyboardMatrix matrice, const char *nome, int *riga, int *colonna) {
   char n[24];
   size_t i;
   for (i = 0; keyboard_matrix_key_at(matrice, i, riga, colonna); i++) {
      if (keyboard_matrix_format_emulated_key(matrice, *riga, *colonna, 0, n, sizeof(n)) && strcmp(n, nome) == 0) {
         return 1;
      }
   }
   return 0;
}






static void vkbd_tasto_pet(int riga, int colonna, int value) {
   static const struct { const char *tasto; const char *segno; int business; } col_shift[] = {
      { "1", "Exclamation", 0 }, { "2", "Double Quote", 0 }, { "3", "Number Sign", 0 }, { "4", "Dollar", 0 },
      { "5", "Percent", 0 }, { "6", "Ampersand", 0 }, { "7", "Apostrophe", 0 }, { "8", "Left Parenthesis", 0 },
      { "9", "Right Parenthesis", 0 }, { "Comma", "Less Than", 0 }, { "Period", "Greater Than", 0 },
      { "Slash", "Question Mark", 0 }, { "Colon", "Left Bracket", 1 }, { "Semicolon", "Right Bracket", 1 } };
   static const char *const business_con_shift[][2] = { { "Plus", "Semicolon" }, { "Asterisk", "Colon" }, { "Equals", "Minus" } };

   static int giu_riga = -1, giu_colonna = -1, alzato[2], messo;
   BmxKeyboardMatrix pet;
   char nome[24];
   const char *cerca;
   int r, c, sr[2], sc[2], e_shift[2], giu[2], i;

   if (!emux_active_keyboard_matrix(&pet) ||
       !keyboard_matrix_format_emulated_key(BMX_KEYBOARD_MATRIX_C64, riga, colonna, 0, nome, sizeof(nome))) {
      return;
   }
   e_shift[0] = strcmp(nome, "Left Shift") == 0;
   e_shift[1] = strcmp(nome, "Right Shift") == 0;
   for (i = 0; i < 2; i++) {
      if (!matrice_cerca(pet, i == 0 ? "Left Shift" : "Right Shift", &sr[i], &sc[i])) {
         return;
      }
      giu[i] = (keyarr[sr[i]] & (1 << sc[i])) != 0;
   }
   for (i = 0; i < 2; i++) {
      if (e_shift[i]) {
         keyboard_set_keyarr(sr[i], sc[i], value);
         return;
      }
   }

   if (giu_riga >= 0) {
      keyboard_set_keyarr(giu_riga, giu_colonna, 0);
      if (messo) {
         keyboard_set_keyarr(sr[0], sc[0], 0);
      }
      for (i = 0; i < 2; i++) {
         if (alzato[i]) {
            keyboard_set_keyarr(sr[i], sc[i], 1);
         }
      }
      giu_riga = -1;
      messo = alzato[0] = alzato[1] = 0;
   }
   if (!value) {
      return;
   }

   cerca = nome;
   if (giu[0] || giu[1]) {
      for (i = 0; i < (int)(sizeof(col_shift) / sizeof(col_shift[0])); i++) {

         if ((pet == BMX_KEYBOARD_MATRIX_PET_GRAPHICS || col_shift[i].business) && strcmp(nome, col_shift[i].tasto) == 0 &&
             matrice_cerca(pet, col_shift[i].segno, &r, &c)) {
            cerca = col_shift[i].segno;
            alzato[0] = giu[0];
            alzato[1] = giu[1];
            break;
         }
      }
   }
   if (!matrice_cerca(pet, cerca, &r, &c)) {
      for (i = 0; i < 3; i++) {
         if (pet != BMX_KEYBOARD_MATRIX_PET_GRAPHICS && pet != BMX_KEYBOARD_MATRIX_PET_BUSINESS_DE &&
             strcmp(nome, business_con_shift[i][0]) == 0 && matrice_cerca(pet, business_con_shift[i][1], &r, &c)) {
            break;
         }
      }
      if (i == 3) {
         return;
      }
      messo = !giu[0] && !giu[1];
   }
   for (i = 0; i < 2; i++) {
      if (alzato[i]) {
         keyboard_set_keyarr(sr[i], sc[i], 0);
      }
   }
   if (messo) {
      keyboard_set_keyarr(sr[0], sc[0], 1);
   }
   keyboard_set_keyarr(r, c, 1);
   giu_riga = r;
   giu_colonna = c;
}

int emux_keyboard_mapping_target_name(int row, int column, int flags,
                                      char *buffer, size_t buffer_size) {
   BmxKeyboardMatrix matrix;

   if (!emux_active_keyboard_matrix(&matrix)) {
      if (buffer != NULL && buffer_size > 0) {
         buffer[0] = '\0';
      }
      return 0;
   }
   return keyboard_matrix_format_emulated_key(matrix, row, column, flags,
                                               buffer, buffer_size);
}

const char *emux_keyboard_mapping_file(void) {
   static const char *resource_names[] = {
      "KeymapSymFile",
      "KeymapPosFile",
      "KeymapUserSymFile",
      "KeymapUserPosFile"
   };
   const char *name = NULL;
   int index;
   if (resources_get_int("KeymapIndex", &index) < 0 ||
       index < KBD_INDEX_SYM || index > KBD_INDEX_USERPOS) {
      return "(unknown)";
   }
   if (resources_get_string(resource_names[index], &name) < 0 ||
       name == NULL || *name == '\0') {
      return "(default)";
   }
   return name;
}

#define KEYMAP_EDITOR_FILE_LIMIT (64U * 1024U)

static void keymap_editor_error(char *error, size_t error_size,
                                const char *message) {
   if (error != NULL && error_size > 0) {
      snprintf(error, error_size, "%s", message);
   }
}

static int keymap_editor_add_snapshot_binding(
    struct keymap_editor_binding *bindings, size_t *count,
    long keycode, int row, int column, int flags) {
   if (keycode < 0) {
      return 1;
   }
   if (*count >= KEYMAP_EDITOR_MAX_BINDINGS) {
      return 0;
   }
   bindings[*count].keycode = keycode;
   bindings[*count].row = row;
   bindings[*count].column = column;
   bindings[*count].flags = flags;
   ++*count;
   return 1;
}

static int keymap_editor_read_custom(char **contents, size_t *contents_size,
                                     char **complete_path,
                                     char *error, size_t error_size);

static int keymap_editor_custom_selected(void) {
   int keymap_index;
   return resources_get_int("KeymapIndex", &keymap_index) >= 0 &&
          keymap_index == KBD_INDEX_USERPOS &&
          user_pos_keymap_is(BMC_FILE_CUSTOM);
}

int emux_keymap_editor_begin(struct keymap_editor_model *model,
                             int *editable,
                             char *error, size_t error_size) {
   static struct keymap_editor_binding bindings[KEYMAP_EDITOR_MAX_BINDINGS];
   static struct keymap_editor_target catalog[KEYMAP_EDITOR_MAX_TARGETS];
   BmxKeyboardMatrix matrix;
   char *contents = NULL;
   char *complete_path = NULL;
   size_t contents_size = 0;
   size_t count = 0;
   size_t catalog_count;
   size_t target;
   int i;

   if (model == NULL || editable == NULL) {
      keymap_editor_error(error, error_size, "Internal editor error");
      return 0;
   }
   /* Opening the editor snapshots the active map and must never select a
      different mapping as a side effect. */
   *editable = keymap_editor_custom_selected();

   for (i = 0; i < keyconvmap_num_keys; ++i) {
      if (!keymap_editor_add_snapshot_binding(
              bindings, &count, keyconvmap[i].sym, keyconvmap[i].row,
              keyconvmap[i].column, keyconvmap[i].shift)) {
         keymap_editor_error(error, error_size, "Keymap is too large to edit");
         return 0;
      }
   }
   if (!keymap_editor_add_snapshot_binding(
           bindings, &count, key_ctrl_restore1,
           KBD_ROW_RESTORE_1, KBD_COL_RESTORE_1, key_flags_restore1) ||
       !keymap_editor_add_snapshot_binding(
           bindings, &count, key_ctrl_restore2,
           KBD_ROW_RESTORE_2, KBD_COL_RESTORE_2, key_flags_restore2) ||
       !keymap_editor_add_snapshot_binding(
           bindings, &count, key_ctrl_column4080,
           KBD_ROW_4080COLUMN, KBD_COL_4080COLUMN, key_flags_column4080) ||
       !keymap_editor_add_snapshot_binding(
           bindings, &count, key_ctrl_caps,
           KBD_ROW_CAPSLOCK, KBD_COL_CAPSLOCK, key_flags_caps) ||
       !keymap_editor_model_init(model, bindings, count)) {
      keymap_editor_error(error, error_size, "Keymap is too large to edit");
      return 0;
   }
   if (*editable) {
      if (!keymap_editor_read_custom(&contents, &contents_size, &complete_path,
                                     error, error_size)) {
         return 0;
      }
      if (!keymap_editor_merge_target_catalog(model, contents,
                                              contents_size)) {
         free(contents);
         lib_free(complete_path);
         keymap_editor_error(error, error_size,
                             "Saved keymap editor data is invalid");
         return 0;
      }
   }
   free(contents);
   lib_free(complete_path);

   if (!emux_active_keyboard_matrix(&matrix)) {
      keymap_editor_error(error, error_size, "Unsupported keyboard matrix");
      return 0;
   }
   catalog_count = keyboard_matrix_editor_target_count(matrix);
   if (catalog_count > KEYMAP_EDITOR_MAX_TARGETS) {
      keymap_editor_error(error, error_size,
                          "Keyboard has too many keys to edit");
      return 0;
   }
   for (target = 0; target < catalog_count; ++target) {
      int row;
      int column;
      int flags;
      if (!keyboard_matrix_editor_target_at(
              matrix, target, &row, &column, &flags)) {
         keymap_editor_error(error, error_size,
                             "Keyboard has too many keys to edit");
         return 0;
      }
      catalog[target].row = row;
      catalog[target].column = column;
      catalog[target].flags = flags &
          (KEYMAP_EDITOR_VIRTUAL_SHIFT | KEYMAP_EDITOR_VIRTUAL_CBM |
           KEYMAP_EDITOR_VIRTUAL_CTRL);
      catalog[target].mapping_flags = flags;
   }
   if (!keymap_editor_model_order_targets(model, catalog, catalog_count)) {
      keymap_editor_error(error, error_size,
                          "Keyboard has too many keys to edit");
      return 0;
   }
   return 1;
}

static int keymap_editor_read_custom(char **contents, size_t *contents_size,
                                     char **complete_path,
                                     char *error, size_t error_size) {
   FILE *fp;
   size_t size;
   int extra;

   *contents = NULL;
   *complete_path = NULL;
   fp = sysfile_open(BMC_FILE_CUSTOM, machine_name, complete_path, "rb");
   if (fp == NULL || *complete_path == NULL) {
      if (fp != NULL) fclose(fp);
      keymap_editor_error(error, error_size, "Custom keymap file not found");
      return 0;
   }
   *contents = (char *)malloc(KEYMAP_EDITOR_FILE_LIMIT + 1U);
   if (*contents == NULL) {
      fclose(fp);
      keymap_editor_error(error, error_size, "Not enough memory");
      return 0;
   }
   size = fread(*contents, 1, KEYMAP_EDITOR_FILE_LIMIT, fp);
   extra = fgetc(fp);
   if (ferror(fp) || extra != EOF) {
      fclose(fp);
      free(*contents);
      *contents = NULL;
      keymap_editor_error(error, error_size,
                          "Custom keymap is too large or unreadable");
      return 0;
   }
   fclose(fp);
   (*contents)[size] = '\0';
   *contents_size = size;
   return 1;
}

static int keymap_editor_write_and_reload(const char *block,
                                          size_t block_size,
                                          char *error, size_t error_size) {
   char *input = NULL;
   char *output = NULL;
   char *complete_path = NULL;
   char *temp_path = NULL;
   char *backup_path = NULL;
   size_t input_size = 0;
   size_t output_size = 0;
   size_t path_size;
   FILE *fp = NULL;
   int result = 0;

   if (!keymap_editor_read_custom(&input, &input_size, &complete_path,
                                  error, error_size)) {
      goto done;
   }
   output = (char *)malloc(KEYMAP_EDITOR_FILE_LIMIT * 2U + 1U);
   if (output == NULL ||
       !keymap_editor_replace_block(
           input, input_size, block, block_size, output,
           KEYMAP_EDITOR_FILE_LIMIT * 2U + 1U, &output_size)) {
      keymap_editor_error(error, error_size,
                          "Could not create the edited keymap");
      goto done;
   }

   path_size = strlen(complete_path) + 16U;
   temp_path = (char *)malloc(path_size);
   backup_path = (char *)malloc(path_size);
   if (temp_path == NULL || backup_path == NULL) {
      keymap_editor_error(error, error_size, "Not enough memory");
      goto done;
   }
   snprintf(temp_path, path_size, "%s.bmx.tmp", complete_path);
   snprintf(backup_path, path_size, "%s.bmx.bak", complete_path);
   archdep_remove(temp_path);
   archdep_remove(backup_path);

   fp = fopen(temp_path, "wb");
   if (fp == NULL || fwrite(output, 1, output_size, fp) != output_size ||
       fflush(fp) != 0) {
      if (fp != NULL) fclose(fp);
      fp = NULL;
      archdep_remove(temp_path);
      keymap_editor_error(error, error_size, "Could not write custom keymap");
      goto done;
   }
   if (fclose(fp) != 0) {
      fp = NULL;
      archdep_remove(temp_path);
      keymap_editor_error(error, error_size, "Could not close custom keymap");
      goto done;
   }
   fp = NULL;
   if (archdep_rename(complete_path, backup_path) != 0) {
      archdep_remove(temp_path);
      keymap_editor_error(error, error_size,
                          "Could not back up custom keymap");
      goto done;
   }
   if (archdep_rename(temp_path, complete_path) != 0) {
      archdep_remove(temp_path);
      if (archdep_rename(backup_path, complete_path) == 0) {
         keymap_editor_error(error, error_size,
                             "Could not replace custom keymap");
      } else {
         keymap_editor_error(
             error, error_size,
             "Could not replace keymap; original remains in .bmx.bak");
      }
      goto done;
   }
   if (keyboard_set_keymap_index(KBD_INDEX_USERPOS, NULL) < 0) {
      if (archdep_remove(complete_path) == 0 &&
          archdep_rename(backup_path, complete_path) == 0) {
         keyboard_set_keymap_index(KBD_INDEX_USERPOS, NULL);
         keymap_editor_error(error, error_size,
                             "Edited keymap is invalid; original restored");
      } else {
         keymap_editor_error(
             error, error_size,
             "Edited keymap is invalid; original remains in .bmx.bak");
      }
      goto done;
   }
   archdep_remove(backup_path);
   aggiorna_riga_restore();
   result = 1;

done:
   if (fp != NULL) fclose(fp);
   free(backup_path);
   free(temp_path);
   free(output);
   free(input);
   lib_free(complete_path);
   return result;
}

int emux_keymap_editor_save(const struct keymap_editor_model *model,
                            char *error, size_t error_size) {
   char *block;
   size_t block_size;
   int result;
   if (model == NULL) {
      keymap_editor_error(error, error_size, "Internal editor error");
      return 0;
   }
   if (!keymap_editor_custom_selected()) {
      keymap_editor_error(error, error_size,
                          "Select Mapping: Custom to edit");
      return 0;
   }
   block = (char *)malloc(KEYMAP_EDITOR_FILE_LIMIT + 1U);
   if (block == NULL) {
      keymap_editor_error(error, error_size, "Not enough memory");
      return 0;
   }
   if (!keymap_editor_serialize_block(model, block,
                                      KEYMAP_EDITOR_FILE_LIMIT + 1U,
                                      &block_size)) {
      free(block);
      keymap_editor_error(error, error_size, "Edited keymap is too large");
      return 0;
   }
   result = keymap_editor_write_and_reload(block, block_size,
                                           error, error_size);




   free(block);
   return result;
}

int emux_keymap_editor_restore_defaults(char *error, size_t error_size) {
   if (!keymap_editor_custom_selected()) {
      keymap_editor_error(error, error_size,
                          "Select Mapping: Custom to edit");
      return 0;
   }
   return keymap_editor_write_and_reload("", 0, error, error_size);
}

void emux_add_keyboard_options(struct menu_item* parent) {
  int tipo = tipo_tastiera();
  int n_map = 0;
  int i;

  keyboard_mapping_item = ui_menu_add_multiple_choice(
      MENU_KEYBOARD_MAPPING, parent, "Mapping");




  if (keyboard_is_keymap_valid(KBD_INDEX_SYM, KBD_MAPPING_US, tipo) == 0) {
    strcpy(keyboard_mapping_item->choices[n_map], "Symbolic");
    keyboard_mapping_item->choice_ints[n_map++] = KBD_INDEX_SYM;
  }
  if (keyboard_is_keymap_valid(KBD_INDEX_POS, KBD_MAPPING_US, tipo) == 0) {
    strcpy(keyboard_mapping_item->choices[n_map], "Positional");
    keyboard_mapping_item->choice_ints[n_map++] = KBD_INDEX_POS;
  }




  if (n_map == 0) {
    strcpy(keyboard_mapping_item->choices[n_map], "Symbolic");
    keyboard_mapping_item->choice_ints[n_map++] = KBD_INDEX_SYM;
  }
  if (keymap_esiste(bmc_file_maxi())) {
    maxi_nome(keyboard_mapping_item->choices[n_map], sizeof(keyboard_mapping_item->choices[n_map]));
    keyboard_mapping_item->choice_ints[n_map++] = KBD_INDEX_USERPOS;
  }
  if (keymap_esiste("rpi_petsciiboard_sym.vkm")) {
    strcpy(keyboard_mapping_item->choices[n_map], "PETSCIIBOARD");
    keyboard_mapping_item->choice_ints[n_map++] = KBD_INDEX_USERSYM;
  }
  if (n_map == 0) {
    strcpy(keyboard_mapping_item->choices[n_map], "Symbolic");
    keyboard_mapping_item->choice_ints[n_map++] = KBD_INDEX_SYM;
  }





  if (keymap_esiste(BMC_FILE_CUSTOM)) {
    strcpy(keyboard_mapping_item->choices[n_map], "Custom");
    keyboard_mapping_item->choice_ints[n_map++] = BMC_INDICE_CUSTOM;
  }

  if (keymap_esiste(BMC_FILE_KEYRAH)) {
    strcpy(keyboard_mapping_item->choices[n_map], "Keyrah V3");
    keyboard_mapping_item->choice_ints[n_map++] = BMC_INDICE_KEYRAH;
  }


  if (keymap_esiste(BMC_FILE_TYNEMOUTH)) {
    strcpy(keyboard_mapping_item->choices[n_map], "Tynemouth");
    keyboard_mapping_item->choice_ints[n_map++] = BMC_INDICE_TYNEMOUTH;
  }
  keyboard_mapping_item->num_choices = n_map;

  int tmp_value;
  resources_get_int("KeymapIndex", &tmp_value);

  int scelta_salvata = tmp_value;
  if (tmp_value == KBD_INDEX_USERPOS && user_pos_keymap_is(BMC_FILE_CUSTOM)) {
    scelta_salvata = BMC_INDICE_CUSTOM;
  } else if (tmp_value == KBD_INDEX_USERPOS && user_pos_keymap_is(BMC_FILE_KEYRAH)) {
    scelta_salvata = BMC_INDICE_KEYRAH;
  } else if (tmp_value == KBD_INDEX_USERPOS && user_pos_keymap_is(BMC_FILE_TYNEMOUTH)) {
    scelta_salvata = BMC_INDICE_TYNEMOUTH;
  }
  keyboard_mapping_item->value = 0;
  for (i = 0; i < n_map; i++) {
    if (keyboard_mapping_item->choice_ints[i] == scelta_salvata) {
      keyboard_mapping_item->value = i;
      break;
    }
  }


  if (keyboard_mapping_item->choice_ints[keyboard_mapping_item->value] !=
      scelta_salvata) {
    resources_set_int("KeymapIndex", indice_vice(
        keyboard_mapping_item->choice_ints[keyboard_mapping_item->value]));
  }






  keyboard_layout_item = ui_menu_add_multiple_choice(
      MENU_KEYBOARD_LAYOUT, parent, "Layout");
  rifai_elenco_disposizioni(
      keyboard_mapping_item->choice_ints[keyboard_mapping_item->value]);




  riga_restore_item = ui_menu_add_read_only_heading(parent, riga_restore);
  aggiorna_riga_restore();
  aggiorna_tastiera_del_menu();

}

#ifdef HAVE_RESIDFP














typedef struct {
  const char *nome;
  double valore;
} residfp_profilo_t;

static const residfp_profilo_t residfp_profili[] = {
    { "Anthony Lees",                        1.3 },
    { "Antony Crowther (Ratt)",              1.1 },
    { "Barry Leitch (The Jackal)",           0.3 },
    { "Ben Daglish",                         0.6 },
    { "Carsten Berggreen (Scarzix)",         0.7 },
    { "Charles Deenen",                      0.2 },
    { "Chris Huelsbeck",                     0.9 },
    { "David Dunn",                          0.1 },
    { "David Dunn & Aidan Bell",             0.1 },
    { "David Whittaker",                     0.15 },
    { "Edwin van Santen",                    0.5 },
    { "Edwin van Santen & Falco Paul",       0.4 },
    { "Edwin van Santen & Venom",            0.4 },
    { "Falco Paul",                          0.15 },
    { "Falco Paul & Edwin van Santen",       0.4 },
    { "Figge Wasberger (Fegolhuzz)",         0.25 },
    { "Fred Gray",                           0.4 },
    { "Geir Tjelta",                         0.5 },
    { "Geoff Follin",                        0.85 },
    { "Georg Feil",                          0.2 },
    { "Glenn Rune Gallefoss",                1.3 },
    { "Graham Jarvis & Rob Hartshorne",      0.25 },
    { "Jason Page",                          0.35 },
    { "Jeroen Tel",                          0.35 },
    { "Johannes Bjerregaard",                0.35 },
    { "Jonathan Dunn",                       0.25 },
    { "Jouni Ikonen (Mixer)",                0.25 },
    { "Jori Olkkonen",                       0.15 },
    { "Jori Olkkonen (Yip)",                 0.35 },
    { "Kim Christensen (Future Freak)",      0.35 },
    { "Linus Akesson (lft)",                 0.3 },
    { "Mark Cooksey",                        0.4 },
    { "Mark Wilson",                         0.2 },
    { "Markus Mueller (Superbrain)",         0.5 },
    { "Martin Galway",                       0.65 },
    { "Martin Walker",                       0.15 },
    { "Matt Gray",                           0.3 },
    { "Michael Hendriks",                    0.35 },
    { "Mitch & Dane",                        0.85 },
    { "M. Nilsson-Vonderburgh (Mic)",        0.3 },
    { "M. Nilsson-Vonderburgh (Mitch)",      0.3 },
    { "M. Nilsson-Vonderburgh (Yankee)",     0.3 },
    { "NM156",                               0.7 },
    { "Neil Brennan",                        0.25 },
    { "Peter Clarke",                        0.2 },
    { "Pex Tufvesson (Mahoney)",             0.35 },
    { "Pex Tufvesson (Zax)",                 0.35 },
    { "Renato Brosowski (Zoci-Joe)",         0.3 },
    { "Reyn Ouwehand",                       0.8 },
    { "Richard Joseph",                      0.3 },
    { "Rob Hubbard",                         0.35 },
    { "Russell Lieblich",                    0.25 },
    { "Stellan Andersson (Dane)",            0.85 },
    { "Steve Turner",                        0.6 },
    { "Tim Follin",                          0.5 },
    { "Thomas E. Petersen (Laxity)",         0.3 },
    { "Thomas E. Petersen (TSS)",            0.3 },
    { "Thomas Mogensen (DRAX)",              0.3 },
};

#define RESIDFP_PROFILI \
  ((int)(sizeof(residfp_profili) / sizeof(residfp_profili[0])))


static int residfp_profilo = -1;



static int residfp_range_del_profilo(int k) {
  double value;
  if (k < 0 || k >= RESIDFP_PROFILI) {
    return RESIDFP_6581_FILTER_RANGE_DEFAULT;
  }
  value = ((residfp_profili[k].valore * 20.0f) - 1.0f) / 39.0f;
  return (int)round(value * 1000.0f);
}


static int residfp_profilo_vale(int k) {
  int curva = -1, range = -1, forme = -1;
  resources_get_int("SidResid6581FilterCurve", &curva);
  resources_get_int("SidResid6581FilterRange", &range);
  resources_get_int("SidResidCombinedWaveformStrength", &forme);
  return curva == RESIDFP_6581_FILTER_CURVE_DEFAULT &&
         forme == RESIDFP_COMBINED_WAVEFORM_STRENGTH_DEFAULT &&
         range == residfp_range_del_profilo(k);
}


static void residfp_scegli_profilo(void) {
  struct menu_item *root;
  struct menu_item *item;
  int larghezza = (int)strlen("None");
  int riga = 0;
  int k;

  for (k = 0; k < RESIDFP_PROFILI; k++) {
    int n = (int)strlen(residfp_profili[k].nome);
    if (n > larghezza) {
      larghezza = n;
    }
  }
  larghezza += (int)strlen(" (*)") + 2;
  root = ui_push_menu(larghezza, 22);
  item = ui_menu_add_button(MENU_SID_RESIDFP_PROFILE_SELECT, root, "None");
  item->value = -1;
  if (residfp_profilo_vale(-1)) {
    strcat(item->displayed_value, " (*)");
  }
  for (k = 0; k < RESIDFP_PROFILI; k++) {
    item = ui_menu_add_button(MENU_SID_RESIDFP_PROFILE_SELECT, root,
                              residfp_profili[k].nome);
    item->value = k;
    if (k == residfp_profilo && residfp_profilo_vale(k)) {
      strcat(item->displayed_value, " (*)");
      riga = k + 1;
    }
  }
  ui_set_cur_pos(riga);
}



static void residfp_metti_profilo(int k) {
  int v;
  if (k < -1 || k >= RESIDFP_PROFILI) {
    return;
  }
  resources_set_int("SidResid6581FilterCurve",
                    RESIDFP_6581_FILTER_CURVE_DEFAULT);
  resources_set_int("SidResidCombinedWaveformStrength",
                    RESIDFP_COMBINED_WAVEFORM_STRENGTH_DEFAULT);
  resources_set_int("SidResid6581FilterRange", residfp_range_del_profilo(k));
  residfp_profilo = k;
  if (residfp_item[0] != NULL &&
      resources_get_int("SidResidCombinedWaveformStrength", &v) == 0 &&
      v >= 0 && v <= 2) {
    residfp_item[0]->value = v;
  }
  if (residfp_item[1] != NULL) {
    resources_get_int("SidResid6581FilterCurve", &residfp_item[1]->value);
  }
  if (residfp_item[2] != NULL) {
    resources_get_int("SidResid6581FilterRange", &residfp_item[2]->value);
  }
}










static void residfp_regolazioni(struct menu_item *parent) {
  struct menu_item *fp = ui_menu_add_folder(parent, "reSIDfp Settings");
  struct menu_item *fp6581 = ui_menu_add_folder(fp, "6581");
  struct menu_item *fp8580 = ui_menu_add_folder(fp, "8580");
  struct menu_item *c;
  int v, k;

  v = RESIDFP_COMBINED_WAVEFORM_STRENGTH_DEFAULT;
  resources_get_int("SidResidCombinedWaveformStrength", &v);
  c = residfp_item[0] = ui_menu_add_multiple_choice(
     MENU_SID_RESIDFP_COMBINED, fp, "Combined Waveforms");
  c->num_choices = 3;
  strcpy(c->choices[0], "Weak");
  strcpy(c->choices[1], "Average");
  strcpy(c->choices[2], "Strong");
  c->choice_ints[0] = 0;
  c->choice_ints[1] = 1;
  c->choice_ints[2] = 2;
  c->value = (v >= 0 && v <= 2) ? v : RESIDFP_COMBINED_WAVEFORM_STRENGTH_DEFAULT;









  v = 100;
  resources_get_int("SidResidBackgroundNoise", &v);
  c = residfp_item[5] = ui_menu_add_multiple_choice(
     MENU_SID_RESIDFP_NOISE, fp, "Background Noise");
  c->num_choices = 21;
  strcpy(c->choices[0], "OFF");
  c->choice_ints[0] = 0;
  for (k = 1; k <= 20; k++) {
    sprintf(c->choices[k], "%d%%", k * 10);
    c->choice_ints[k] = k * 10;
  }
  c->value = (v >= 0 && v <= 200) ? (v + 5) / 10 : 10;



  ui_menu_add_button(MENU_SID_RESIDFP_6581_PROFILE, fp6581,
                     "Composer Profile...");

  v = RESIDFP_6581_FILTER_CURVE_DEFAULT;
  resources_get_int("SidResid6581FilterCurve", &v);
  c = residfp_item[1] = ui_menu_add_range(MENU_SID_RESIDFP_6581_CURVE,
     fp6581, "Filter Curve", RESIDFP_6581_FILTER_CURVE_MIN,
     RESIDFP_6581_FILTER_CURVE_MAX, 50, v);
  c->ministep = 10;
  c->divisor = RESIDFP_6581_FILTER_CURVE_ONE;
  v = RESIDFP_6581_FILTER_RANGE_DEFAULT;
  resources_get_int("SidResid6581FilterRange", &v);
  c = residfp_item[2] = ui_menu_add_range(MENU_SID_RESIDFP_6581_RANGE,
     fp6581, "Filter Range", RESIDFP_6581_FILTER_RANGE_MIN,
     RESIDFP_6581_FILTER_RANGE_MAX, 50, v);
  c->ministep = 10;
  c->divisor = RESIDFP_6581_FILTER_RANGE_ONE;
  v = 0;
  resources_get_int("SidResid6581OldCaps", &v);
  residfp_item[3] = ui_menu_add_toggle(MENU_SID_RESIDFP_6581_OLDCAPS,
     fp6581, "Old Caps (2200pF)", v);

  v = RESIDFP_8580_FILTER_CURVE_DEFAULT;
  resources_get_int("SidResid8580FilterCurve", &v);
  c = residfp_item[4] = ui_menu_add_range(MENU_SID_RESIDFP_8580_CURVE,
     fp8580, "Filter Curve", RESIDFP_8580_FILTER_CURVE_MIN,
     RESIDFP_8580_FILTER_CURVE_MAX, 50, v);
  c->ministep = 10;
  c->divisor = RESIDFP_8580_FILTER_CURVE_ONE;
}
#endif














static void sid_card_canali(struct menu_item *parent) {
  uscita_mono = 1;
  sid_mono_item = ui_menu_add_toggle_labels(MENU_SOUND_MONO, parent,
     "Channels", uscita_mono, "Stereo", "Mono");
}



static void resid_filtri_cartella(struct menu_item *parent) {






  {
     struct menu_item *filtri =
        ui_menu_add_folder(parent, "reSID Filter Settings");
     struct menu_item *m6581 = ui_menu_add_folder(filtri, "6581");
     struct menu_item *m8580 = ui_menu_add_folder(filtri, "8580");
     int v;

     v = RESID_6581_PASSBAND_DEFAULT;
     resources_get_int("SidResidPassband", &v);
     resid_filtri_item[0] = ui_menu_add_range(MENU_SID_RESID_6581_PASSBAND,
        m6581, "Passband %", RESID_6581_PASSBAND_MIN, RESID_6581_PASSBAND_MAX,
        1, v);
     v = RESID_6581_FILTER_GAIN_DEFAULT;
     resources_get_int("SidResidGain", &v);
     resid_filtri_item[1] = ui_menu_add_range(MENU_SID_RESID_6581_GAIN,
        m6581, "Gain %", RESID_6581_FILTER_GAIN_MIN,
        RESID_6581_FILTER_GAIN_MAX, 1, v);
     v = RESID_6581_FILTER_BIAS_DEFAULT;
     resources_get_int("SidResidFilterBias", &v);
     resid_filtri_item[2] = ui_menu_add_range(MENU_SID_RESID_6581_FILTER_BIAS,
        m6581, "Filter Bias (mV)", RESID_6581_FILTER_BIAS_MIN,
        RESID_6581_FILTER_BIAS_MAX, 100, v);
     resid_filtri_item[2]->ministep = 10;

     v = RESID_8580_PASSBAND_DEFAULT;
     resources_get_int("SidResid8580Passband", &v);
     resid_filtri_item[3] = ui_menu_add_range(MENU_SID_RESID_8580_PASSBAND,
        m8580, "Passband %", RESID_8580_PASSBAND_MIN, RESID_8580_PASSBAND_MAX,
        1, v);
     v = RESID_8580_FILTER_GAIN_DEFAULT;
     resources_get_int("SidResid8580Gain", &v);
     resid_filtri_item[4] = ui_menu_add_range(MENU_SID_RESID_8580_GAIN,
        m8580, "Gain %", RESID_8580_FILTER_GAIN_MIN,
        RESID_8580_FILTER_GAIN_MAX, 1, v);
     v = RESID_8580_FILTER_BIAS_DEFAULT;
     resources_get_int("SidResid8580FilterBias", &v);
     resid_filtri_item[5] = ui_menu_add_range(MENU_SID_RESID_8580_FILTER_BIAS,
        m8580, "Filter Bias (mV)", RESID_8580_FILTER_BIAS_MIN,
        RESID_8580_FILTER_BIAS_MAX, 100, v);
     resid_filtri_item[5]->ministep = 10;
  }
}




static void sid_card_campionamento(struct menu_item *parent) {
  struct menu_item *child;
  int v = SID_RESID_SAMPLING_FAST;

  if (circle_get_model() < 3) {
    return;
  }
  resources_get_int("SidResidSampling", &v);
  child = sid_resampling_item =
      ui_menu_add_multiple_choice(MENU_SID_SAMPLING, parent, "SID Card Resampling");
  child->num_choices = 4;
  strcpy(child->choices[MENU_SID_SAMPLING_FAST], "Fast");
  strcpy(child->choices[MENU_SID_SAMPLING_INTERPOLATION], "Interpolation");
  strcpy(child->choices[MENU_SID_SAMPLING_RESAMPLING], "Resampling");
  strcpy(child->choices[MENU_SID_SAMPLING_FAST_RESAMPLING], "Fast Resampling");
  child->choice_ints[MENU_SID_SAMPLING_FAST] = SID_RESID_SAMPLING_FAST;
  child->choice_ints[MENU_SID_SAMPLING_INTERPOLATION] = SID_RESID_SAMPLING_INTERPOLATION;
  child->choice_ints[MENU_SID_SAMPLING_RESAMPLING] = SID_RESID_SAMPLING_RESAMPLING;
  child->choice_ints[MENU_SID_SAMPLING_FAST_RESAMPLING] = SID_RESID_SAMPLING_FAST_RESAMPLING;
  child->value = viceSidResamplingToBmcChoice(v);
  resid_filtri_cartella(parent);
}

static void sid_card_motore(struct menu_item *parent) {
  struct menu_item *child;
  int v = SID_ENGINE_RESID;

  resources_get_int("SidEngine", &v);
#ifdef HAVE_RESIDFP
  if (v != SID_ENGINE_RESIDFP) {
    v = SID_ENGINE_RESID;
  }
#else
  v = SID_ENGINE_RESID;
#endif
  set_int_if_changed("SidEngine", v);
  child = sid_engine_item =
      ui_menu_add_multiple_choice(MENU_SID_ENGINE, parent, "SID Card Engine");
  child->num_choices = 1;
  strcpy(child->choices[0], "ReSid");
  child->choice_ints[0] = SID_ENGINE_RESID;
  child->value = 0;
#ifdef HAVE_RESIDFP
  child->num_choices = 2;
  strcpy(child->choices[1], "ReSIDfp");
  child->choice_ints[1] = SID_ENGINE_RESIDFP;
  child->value = v == SID_ENGINE_RESIDFP ? 1 : 0;
  residfp_regolazioni(parent);
#endif
}








static void plus4_la_cartuccia_sid(struct menu_item* parent) {
  struct menu_item* child;
  int v;

  v = 0;
  resources_get_int("SidCart", &v);
  sid_card_canali(parent);
  bmc_sidcard_item =
      ui_menu_add_toggle(MENU_SIDCART_ENABLE, parent, "SID Card", v);

  v = SID_MODEL_6581;
  resources_get_int("SidModel", &v);
  child = sid_model_item[0] =
      ui_menu_add_multiple_choice(MENU_SID_MODEL, parent, "SID Card Model");
  sid_scelte_modello(child);
  child->value = viceSidModelToBmcChoice(v);

  v = 0xfd40;
  resources_get_int("SidAddress", &v);
  child = bmc_sidcard_address_item =
      ui_menu_add_multiple_choice(MENU_SIDCART_ADDRESS, parent,
                                  "SID Card Address");
  child->num_choices = 2;
  strcpy(child->choices[0], "$FD40");
  strcpy(child->choices[1], "$FE80");
  child->choice_ints[0] = 0xfd40;
  child->choice_ints[1] = 0xfe80;
  child->value = v == 0xfe80 ? 1 : 0;

  v = 1;
  resources_get_int("SidFilters", &v);
  sid_filter_item = ui_menu_add_toggle(MENU_SID_FILTER, parent,
                                       "SID Card Filter", v);




  sid_card_motore(parent);
  sid_card_campionamento(parent);
}






static void pet_la_cartuccia_sid(struct menu_item* parent) {
  struct menu_item* child;
  int v;

  v = 0;
  resources_get_int("SidCart", &v);
  sid_card_canali(parent);
  bmc_sidcard_item =
      ui_menu_add_toggle(MENU_SIDCART_ENABLE, parent, "SID Card", v);

  v = SID_MODEL_6581;
  resources_get_int("SidModel", &v);
  child = sid_model_item[0] =
      ui_menu_add_multiple_choice(MENU_SID_MODEL, parent, "SID Card Model");
  sid_scelte_modello(child);
  child->value = viceSidModelToBmcChoice(v);

  v = 0x8f00;
  resources_get_int("SidAddress", &v);
  child = bmc_sidcard_address_item =
      ui_menu_add_multiple_choice(MENU_SIDCART_ADDRESS, parent,
                                  "SID Card Address");
  child->num_choices = 2;
  strcpy(child->choices[0], "$8F00");
  strcpy(child->choices[1], "$E900");
  child->choice_ints[0] = 0x8f00;
  child->choice_ints[1] = 0xe900;
  child->value = v == 0xe900 ? 1 : 0;

  v = 1;
  resources_get_int("SidFilters", &v);
  sid_filter_item = ui_menu_add_toggle(MENU_SID_FILTER, parent,
                                       "SID Card Filter", v);




  sid_card_motore(parent);
  sid_card_campionamento(parent);
}








static void vic20_la_cartuccia_sid(struct menu_item* parent) {
  struct menu_item* child;
  int v;

  v = 0;
  resources_get_int("SidCart", &v);
  sid_card_canali(parent);
  bmc_sidcard_item =
      ui_menu_add_toggle(MENU_SIDCART_ENABLE, parent, "SID Card", v);

  v = SID_MODEL_6581;
  resources_get_int("SidModel", &v);
  child = sid_model_item[0] =
      ui_menu_add_multiple_choice(MENU_SID_MODEL, parent, "SID Card Model");
  sid_scelte_modello(child);
  child->value = viceSidModelToBmcChoice(v);

  v = 0x9800;
  resources_get_int("SidAddress", &v);
  child = bmc_sidcard_address_item =
      ui_menu_add_multiple_choice(MENU_SIDCART_ADDRESS, parent,
                                  "SID Card Address");
  child->num_choices = 2;
  strcpy(child->choices[0], "$9800");
  strcpy(child->choices[1], "$9C00");
  child->choice_ints[0] = 0x9800;
  child->choice_ints[1] = 0x9c00;
  child->value = v == 0x9c00 ? 1 : 0;





  v = 1;
  resources_get_int("SidClock", &v);
  child = ui_menu_add_multiple_choice(MENU_SIDCART_CLOCK, parent, "SID Card Clock");
  child->num_choices = 2;
  strcpy(child->choices[0], "C64");
  strcpy(child->choices[1], "VIC20");
  child->choice_ints[0] = 0;
  child->choice_ints[1] = 1;
  child->value = v == 0 ? 0 : 1;

  v = 1;
  resources_get_int("SidFilters", &v);
  sid_filter_item = ui_menu_add_toggle(MENU_SID_FILTER, parent,
                                       "SID Card Filter", v);

  sid_card_motore(parent);
  sid_card_campionamento(parent);
}

// NOTES: 0xd400 is normally not an option in VICE for the 2nd SID but
// we added mirroring support for BMC64. Also, each sid can be configured
// to have different models unlike upstream VICE.

static void sid_voce_a(struct menu_item *item, int valore) {
  int i;

  for (i = 0; item != NULL && i < item->num_choices; i++) {
    if (item->choice_ints[i] == valore) {
      item->value = i;
      return;
    }
  }
}

static void sfx_allinea(void) {
  int v;

  if (sfx_expander_item != NULL && resources_get_int("SFXSoundExpander", &v) == 0) {
    sfx_expander_item->value = v ? 1 : 0;
  }
  if (sfx_chip_item != NULL && resources_get_int("SFXSoundExpanderChip", &v) == 0) {
    sid_voce_a(sfx_chip_item, v);
  }
}

static void sidn_allinea(void) {
  int k, v;

  for (k = 0; k < SIDN; k++) {
    if (sidn_indirizzo[k] != NULL && resources_get_int_sprintf("Sid%dAddressStart", &v, k + 3) == 0) {
      sid_voce_a(sidn_indirizzo[k], v);
    }
    if (sidn_modello[k] != NULL && resources_get_int_sprintf("Sid%dModel", &v, k + 3) == 0) {
      if (v == SID_MODEL_SAME_AS_FIRST) {
        resources_get_int("SidModel", &v);
      }
      sid_voce_a(sidn_modello[k], v);
    }
  }
}

void emux_add_sound_options(struct menu_item* parent) {

  static int addresses[] = {


      0xd400, 0xd420, 0xd440, 0xd460, 0xd480, 0xd4a0, 0xd4c0, 0xd4e0,
      0xd500, 0xd520, 0xd540, 0xd560, 0xd580, 0xd5a0, 0xd5c0, 0xd5e0,
      0xd600, 0xd620, 0xd640, 0xd660, 0xd680, 0xd6a0, 0xd6c0, 0xd6e0,
      0xd700, 0xd720, 0xd740, 0xd760, 0xd780, 0xd7a0, 0xd7c0, 0xd7e0,
      0xde00, 0xde20, 0xde40, 0xde60, 0xde80, 0xdea0, 0xdec0, 0xdee0,
      0xdf00, 0xdf20, 0xdf40, 0xdf60, 0xdf80, 0xdfa0, 0xdfc0, 0xdfe0,
  };

  check_sid_options();

  // The pet has terrible lag when using ReSid, use FAST since it only
  // ever makes simple beeps anyway.
  if (machine_class == VICE_MACHINE_PET) {










     pet_la_cartuccia_sid(parent);
     return;
  }






  if (machine_class == VICE_MACHINE_VIC20) {
     vic20_la_cartuccia_sid(parent);
     return;
  }

  if (machine_class == VICE_MACHINE_PLUS4) {
     plus4_la_cartuccia_sid(parent);
     return;
  }

  int supports_dual_sid = (machine_class == VICE_MACHINE_C64 || machine_class == VICE_MACHINE_C64SC ||
                           machine_class == VICE_MACHINE_SCPU64 || machine_class == VICE_MACHINE_C128) &&
                           circle_get_model() >= 2;





  if (supports_dual_sid) {
     sid_mono_item = ui_menu_add_toggle_labels(MENU_SOUND_MONO, parent,
        "Channels", uscita_mono, "Stereo", "Mono");
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_C64) {
     riverbero_item = ui_menu_add_multiple_choice(MENU_SOUND_RIVERBERO, parent, "SID Player Reverb");
     riverbero_item->num_choices = 4;
     riverbero_item->value = bmc_riverbero_livello;
     strcpy(riverbero_item->choices[0], "Off");
     strcpy(riverbero_item->choices[1], "Min");
     strcpy(riverbero_item->choices[2], "Mid");
     strcpy(riverbero_item->choices[3], "Max");
  }

  // Resid by default
  struct menu_item* child = sid_engine_item =
      ui_menu_add_multiple_choice(MENU_SID_ENGINE, parent, "SID Engine");



  child->num_choices = 1;
  child->value = 0;
  strcpy(child->choices[0], "ReSid");
  child->choice_ints[0] = SID_ENGINE_RESID;
#ifdef HAVE_RESIDFP



  if (machine_class != VICE_MACHINE_C64DTV) {
    child->num_choices = 3;
    strcpy(child->choices[MENU_SID_ENGINE_RESIDFP], "ReSIDfp");
    child->choice_ints[MENU_SID_ENGINE_RESIDFP] = SID_ENGINE_RESIDFP;
  }
#endif


  if (child->num_choices == 3) {
    strcpy(child->choices[1], child->choices[2]);
    child->choice_ints[1] = child->choice_ints[2];
    child->num_choices = 2;
  }

  // 6581 by default
  child = sid_model_item[0] =
    ui_menu_add_multiple_choice(MENU_SID_MODEL, parent, "SID Model");
  sid_scelte_modello(child);
  child->value = MENU_SID_MODEL_6581;

  // Filter on by default
  sid_filter_item =
      ui_menu_add_toggle(MENU_SID_FILTER, parent, "SID Filter", 0);

  if (circle_get_model() >= 3) {
     child = sid_resampling_item =
         ui_menu_add_multiple_choice(MENU_SID_SAMPLING,
             parent, "SID Resampling");
     child->num_choices = 4;
     strcpy(child->choices[MENU_SID_SAMPLING_FAST], "Fast");
     strcpy(child->choices[MENU_SID_SAMPLING_INTERPOLATION], "Interpolation");
     strcpy(child->choices[MENU_SID_SAMPLING_RESAMPLING], "Resampling");
     strcpy(child->choices[MENU_SID_SAMPLING_FAST_RESAMPLING], "Fast Resampling");
     child->choice_ints[MENU_SID_SAMPLING_FAST] =
         SID_RESID_SAMPLING_FAST;
     child->choice_ints[MENU_SID_SAMPLING_INTERPOLATION] =
         SID_RESID_SAMPLING_INTERPOLATION;
     child->choice_ints[MENU_SID_SAMPLING_RESAMPLING] =
         SID_RESID_SAMPLING_RESAMPLING;
     child->choice_ints[MENU_SID_SAMPLING_FAST_RESAMPLING] =
         SID_RESID_SAMPLING_FAST_RESAMPLING;
  }

  resid_filtri_cartella(parent);

#ifdef HAVE_RESIDFP


  if (machine_class != VICE_MACHINE_C64DTV) {
     residfp_regolazioni(parent);
  }
#endif



  if (&emux_c64u != NULL && emux_c64u) {
     supports_dual_sid = 0;
  }
  if (supports_dual_sid) {
     ui_menu_add_divider(parent);

     int value;
     resources_get_int("SidStereo", &value);
     sid_dual_item =
        ui_menu_add_range(MENU_SID2_ENABLE, parent, "Number of SIDs", 1, EMUX_SID_MAX, 1, value + 1);

     child = sid_base_address_item =
        ui_menu_add_multiple_choice(MENU_SID2_ADDRESS, parent, "SID2 Address");
     child->num_choices = 48;

     int cur_addr;
     resources_get_int("Sid2AddressStart", &cur_addr);

     if ((cur_addr & 0xff) == 0xd0 && ((cur_addr >> 8) == 0xd4 || (cur_addr >> 8) == 0xd5 || (cur_addr >> 8) == 0xd6 ||
                                       (cur_addr >> 8) == 0xd7 || (cur_addr >> 8) == 0xde || (cur_addr >> 8) == 0xdf)) {
        printf("[SID] SID2 Address: $%04x della lista vecchia -> $%04x (voce 323)\n", (unsigned)cur_addr,
               (unsigned)cur_addr + 0x10);
        cur_addr += 0x10;
        resources_set_int("Sid2AddressStart", cur_addr);
     }
     printf("[SID] SID2 Address: 48 scelte, l'ottava $%04x, l'ultima $%04x (voce 323)\n", (unsigned)addresses[7],
            (unsigned)addresses[47]);

     int validi = 0;
     for (int i=0;i<48;i=i+1) {
        char label[32];
        if (machine_class == VICE_MACHINE_C128 && (addresses[i] >> 8 == 0xd5 || addresses[i] >> 8 == 0xd6)) {
           continue;
        }
        sprintf (label, "0x%04x", addresses[i]);
        strcpy(child->choices[validi], label);
        child->choice_ints[validi] = addresses[i];
        if (addresses[i] == cur_addr) {
           child->value = validi;
        }
        validi++;
     }
     child->num_choices = validi;

     // 6581 by default
     child = sid_model_item[1] =
       ui_menu_add_multiple_choice(MENU_SID2_MODEL, parent, "SID2 Model");
     sid_scelte_modello(child);
     child->value = MENU_SID_MODEL_6581;


     struct menu_item *altri = ui_menu_add_folder(parent, "SID 3 to SID 10");
     for (int k = 0; k < SIDN; k++) {
        char nome[24];

        snprintf(nome, sizeof(nome), "SID%d Address", k + 3);
        child = sidn_indirizzo[k] = ui_menu_add_multiple_choice(MENU_SIDN_INDIRIZZO + k, altri, nome);
        child->num_choices = sid_base_address_item->num_choices;
        memcpy(child->choices, sid_base_address_item->choices, sizeof(child->choices));
        memcpy(child->choice_ints, sid_base_address_item->choice_ints, sizeof(child->choice_ints));
        snprintf(nome, sizeof(nome), "SID%d Model", k + 3);
        child = sidn_modello[k] = ui_menu_add_multiple_choice(MENU_SIDN_MODELLO + k, altri, nome);
        sid_scelte_modello(child);
     }
     sidn_allinea();

     sfx_expander_item = ui_menu_add_toggle(MENU_SFX_EXPANDER, parent, "SFX Sound Expander", 0);
     child = sfx_chip_item = ui_menu_add_multiple_choice(MENU_SFX_CHIP, parent, "SFX FM Chip");
     child->num_choices = 2;
     strcpy(child->choices[0], "YM3526 (OPL)");
     strcpy(child->choices[1], "YM3812 (OPL2)");
     child->choice_ints[0] = 3526;
     child->choice_ints[1] = 3812;
     sfx_allinea();
  }

  int tmp_value;

  resources_get_int("SidEngine", &tmp_value);
  sid_engine_item->value = viceSidEngineToBmcChoice(tmp_value);

  {
    int k98;
    sid_engine_item->value = 0;
    for (k98 = 0; k98 < sid_engine_item->num_choices; k98++) {
      if (sid_engine_item->choice_ints[k98] == tmp_value) {
        sid_engine_item->value = k98;
      }
    }
  }

  resources_get_int("SidModel", &tmp_value);
  sid_model_item[0]->value = viceSidModelToBmcChoice(tmp_value);



  if (sid_model_item[1] != NULL) {
     resources_get_int("Sid2Model", &tmp_value);
     sid_model_item[1]->value = viceSidModelToBmcChoice(tmp_value);
  }

  resources_get_int("SidFilters", &tmp_value);
  sid_filter_item->value = tmp_value;

  if (circle_get_model() >= 3 ) {
    resources_get_int("SidResidSampling", &tmp_value);
    sid_resampling_item->value =
        viceSidResamplingToBmcChoice(tmp_value);
  }
}

void emux_set_warp(int warp) {









  resources_set_int("SoundEmulateOnWarp", 0);
  vsync_set_warp_mode(warp);
}










void emux_sid_corsa(int on) {
  resources_set_int("SoundEmulateOnWarp", 0);
  vsync_set_warp_mode(on ? 1 : 0);
}











static void tipi_leggi(int t[4]) {
  int u;
  for (u = 0; u < 4; u++) {
    t[u] = 0;
    resources_get_int_sprintf("Drive%iType", &t[u], u + 8);
  }
}





static void tipi_rimetti(const int t[4]) {
  int u, ora;
  for (u = 0; u < 4; u++) {
    ora = 0;
    resources_get_int_sprintf("Drive%iType", &ora, u + 8);
    if (ora != t[u]) {
      printf("[ROM] unita %d spenta dal VICE (era %d), la rimetto a %d\n",
             u + 8, ora, t[u]);
      resources_set_int_sprintf("Drive%iType", t[u], u + 8);
    }
  }
}


static int rom_di_sistema(const char *percorso) {
  static const char *const cartelle[] = { "/C64", "/C64U", "/C128", "/VIC20", "/PLUS4", "/PET", "/SCPU64", "/C64DTV", "/DRIVES", "/PRINTER" };
  const char *fine = strrchr(percorso, '/');
  size_t n = fine != NULL ? (size_t)(fine - percorso) : 0;
  size_t i;

  for (i = 0; i < sizeof(cartelle) / sizeof(cartelle[0]); i++) {
    if (n == strlen(cartelle[i]) && strncasecmp(percorso, cartelle[i], n) == 0) {
      return 1;
    }
  }
  return 0;
}

static int metti_rom(const char *risorsa, struct menu_item *item,
                     fullpath_func f_fullpath) {
  const char *prima = NULL;
  char vecchio[512];
  char *pieno;
  char *barra;
  int tipi[4];



  tipi_leggi(tipi);

  vecchio[0] = '\0';
  if (resources_get_string(risorsa, &prima) >= 0 && prima != NULL) {
    strncpy(vecchio, prima, sizeof(vecchio) - 1);
    vecchio[sizeof(vecchio) - 1] = '\0';
  }




  pieno = f_fullpath(DIR_ROMS, item->str_value);


  if (pieno != NULL && pieno[0] != '/' && strncasecmp(pieno, "SD:", 3) != 0) {
    return -2;
  }
  barra = pieno != NULL ? strchr(pieno, '/') : NULL;
  if (barra != NULL && !rom_di_sistema(barra) && resources_set_string(risorsa, barra) >= 0) {
    tipi_rimetti(tipi);
    return 0;
  }
  if (resources_set_string(risorsa, item->str_value) >= 0) {
    tipi_rimetti(tipi);
    return 0;
  }

  if (barra != NULL && resources_set_string(risorsa, barra) >= 0) {
    tipi_rimetti(tipi);
    return 0;
  }

  resources_set_string(risorsa, vecchio);
  tipi_rimetti(tipi);
  return -1;
}





extern void menu_c128_funzioni_aggiorna(void) __attribute__((weak));
static int metti_rom_funzioni(struct menu_item *item, fullpath_func f_fullpath) {
  int tipo_prima = 0, esito;
  const char *n = NULL;
  char nome_prima[512];

  resources_get_int("InternalFunctionROM", &tipo_prima);
  nome_prima[0] = '\0';
  if (resources_get_string("InternalFunctionName", &n) >= 0 && n != NULL) {
    strncpy(nome_prima, n, sizeof(nome_prima) - 1);
    nome_prima[sizeof(nome_prima) - 1] = '\0';
  }
  resources_set_string("InternalFunctionName", "");
  resources_set_int("InternalFunctionROM", 1);
  esito = metti_rom("InternalFunctionName", item, f_fullpath);
  if (esito == 0) {
    if (menu_c128_funzioni_aggiorna != NULL) {
      menu_c128_funzioni_aggiorna();
    }
    emux_real_drive_molla();
    emux_reset(0);
    return 0;
  }
  resources_set_int("InternalFunctionROM", tipo_prima);
  resources_set_string("InternalFunctionName", nome_prima);
  return esito;
}


extern int c64dtvflash_new_c64_roms(void) __attribute__((weak));

int emux_handle_rom_change(struct menu_item* item, fullpath_func f_fullpath) {
  int esito = 0;

  switch (item->id) {
     case MENU_DRIVE_ROM_FILE_1541:
       esito = metti_rom("DosName1541", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_1541II:
       esito = metti_rom("DosName1541ii", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_1551:
       esito = metti_rom("DosName1551", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_1571:
       esito = metti_rom("DosName1571", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_1581:
       esito = metti_rom("DosName1581", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_CMDHD:
       esito = metti_rom("DosNameCMDHD", item, f_fullpath);
       break;



     case MENU_DRIVE_ROM_FILE_2031:
       esito = metti_rom("DosName2031", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_2040:
       esito = metti_rom("DosName2040", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_3040:
       esito = metti_rom("DosName3040", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_4040:
       esito = metti_rom("DosName4040", item, f_fullpath);
       break;
     case MENU_DRIVE_ROM_FILE_1001:
       esito = metti_rom("DosName1001", item, f_fullpath);
       break;
     case MENU_SCPU_ROM_FILE:

       esito = metti_rom("SCPU64Name", item, f_fullpath);
       break;
     case MENU_KERNAL_FILE:

       esito = metti_rom(machine_class == VICE_MACHINE_SCPU64 ? "SCPU64Name" : "KernalName", item, f_fullpath);
       break;
     case MENU_BASIC_FILE:
       esito = metti_rom("BasicName", item, f_fullpath);
       break;
     case MENU_CHARGEN_FILE:
       esito = metti_rom("ChargenName", item, f_fullpath);
       break;
     case MENU_C128_LOAD_KERNAL_FILE:
       esito = metti_rom("KernalIntName", item, f_fullpath);
       break;
     case MENU_C128_LOAD_BASIC_HI_FILE:
       esito = metti_rom("BasicHiName", item, f_fullpath);
       break;
     case MENU_C128_LOAD_BASIC_LO_FILE:
       esito = metti_rom("BasicLoName", item, f_fullpath);
       break;
     case MENU_C128_LOAD_CHARGEN_FILE:
       esito = metti_rom("ChargenIntName", item, f_fullpath);
       break;
     case MENU_C128_LOAD_64_KERNAL_FILE:
       esito = metti_rom("Kernal64Name", item, f_fullpath);
       break;
     case MENU_C128_LOAD_64_BASIC_FILE:
       esito = metti_rom("Basic64Name", item, f_fullpath);
       break;
     case MENU_C128_INTFUNC_FILE:

       esito = metti_rom_funzioni(item, f_fullpath);
       break;
     case MENU_DTV_FLASH_FILE:


       {
         static const char *const flash[6] = { "DTVPALV2FlashName", "DTVNTSCV2FlashName", "DTVPALV3FlashName",
                                               "DTVNTSCV3FlashName", "DTVPALHummerFlashName", "DTVNTSCHummerFlashName" };
         int revisione = 2;
         long byte = 0;
         FILE *f = fopen(f_fullpath(DIR_ROMS, item->str_value), MODE_READ);



         if (f != NULL) {
           if (fseek(f, 0, SEEK_END) == 0) {
             byte = ftell(f);
           }
           fclose(f);
         }
         if (byte != 0x200000) {
           esito = -1;
           break;
         }
         resources_get_int("DTVFlashRevision", &revisione);
         esito = metti_rom(flash[revisione >= 0 && revisione < 6 ? revisione : 2], item, f_fullpath);
       }
       break;
     default:
       assert(0);
  }


  if (esito >= 0 && c64dtvflash_new_c64_roms != NULL &&
      (item->id == MENU_KERNAL_FILE || item->id == MENU_BASIC_FILE || item->id == MENU_CHARGEN_FILE) &&
      c64dtvflash_new_c64_roms() < 0) {
    esito = -3;
  }
  return esito;
}







int emux_handle_reu_image_change(const char *path) {
  struct stat info;
  int size;
  int kb;



  if (stat(path, &info) != 0 || S_ISDIR(info.st_mode) || info.st_size <= 0 || info.st_size > 0x7FFFFFFF) {
    return -1;
  }
  size = (int)info.st_size;
  kb = size / 1024;
  if (&emux_c64u != NULL && emux_c64u) {


    kb = 0;
    resources_get_int("REUsize", &kb);
    if (kb < 128) {
      kb = 128;
    }
    while (kb < 16384 && kb * 1024 < size) {
      kb *= 2;
    }
  } else if ((size % 1024) != 0 || kb < 128 || kb > 16384 || (kb & (kb - 1)) != 0) {


    return -1;
  }

  {
    int accesa = 0, misura = 0;
    resources_get_int("REU", &accesa);
    resources_get_int("REUsize", &misura);
    if (resources_set_int("REU", 0) < 0) {
      return -1;
    }
    if (resources_set_int("REUsize", kb) < 0 ||
        resources_set_string("REUfilename", path) < 0) {
      resources_set_int("REUsize", misura);
      if (accesa) {
        resources_set_int("REU", 1);
      }
      return -1;
    }
  }






  {
    unsigned long t0 = circle_get_ticks();

    if (resources_set_int("REU", 1) < 0) {
      return -1;
    }
    printf("[REU] immagine di %d KB montata in %lu ms\n", size / 1024,
           (circle_get_ticks() - t0) / 1000);
  }
  if (kb != size / 1024) {
    printf("[REU] la REU resta di %d KB\n", kb);
  }

  emux_reu_image_loaded(kb);
  return 0;
}



void emux_reu_dimentica_file(void) {
  int scrivi = 0;

  resources_get_int("REUImageWrite", &scrivi);
  resources_set_int("REUImageWrite", 0);
  resources_set_string("REUfilename", "");
  resources_set_int("REUImageWrite", scrivi);
}

int emux_handle_ide64_image_change(int device, const char *path) {
  if (device >= 1 && device <= 4) {
    int result = resources_set_string_sprintf("IDE64Image%i", path, device);
    if (result == 0) {
      machine_trigger_reset(MACHINE_RESET_MODE_POWER_CYCLE);
    }
    return result;
  }
  return -1;
}

void emux_set_iec_dir(int unit, char* dir) {
  resources_set_string_sprintf("FSDevice%iDir", dir, unit);
}

void emux_set_int(IntSetting setting, int value) {
 switch (setting) {
   case Setting_C128ColumnKey:
     resources_set_int("C128ColumnKey", value);
     break;
   case Setting_Datasette: {


     int dev = TAPEPORT_DEVICE_NONE;
     resources_get_int("TapePort1Device", &dev);
     if (dev != TAPEPORT_DEVICE_PETSPEED_DONGLE) {
       resources_set_int("TapePort1Device",
                         value ? TAPEPORT_DEVICE_DATASETTE
                               : TAPEPORT_DEVICE_NONE);
     }
     break;
   }
   case Setting_DatasetteResetWithCPU:
     resources_set_int("DatasetteResetWithCPU", value);
     break;
   case Setting_DriveSoundEmulation:
     resources_set_int("DriveSoundEmulation", value);
     break;
   case Setting_DriveSoundEmulationVolume:
     resources_set_int("DriveSoundEmulationVolume", value);
     break;
   case Setting_Mouse:
     resources_set_int("Mouse", value);
     break;
   case Setting_RAMBlock0:
     resources_set_int("RAMBlock0", value);
     break;
   case Setting_RAMBlock1:
     resources_set_int("RAMBlock1", value);
     break;
   case Setting_RAMBlock2:
     resources_set_int("RAMBlock2", value);
     break;
   case Setting_RAMBlock3:
     resources_set_int("RAMBlock3", value);
     break;
   case Setting_RAMBlock5:
     resources_set_int("RAMBlock5", value);
     break;
   case Setting_VideoFilter:
     set_filter(0, value);
     break;
   case Setting_AutostartWarp:
     resources_set_int("AutostartWarp", value);
     break;
   case Setting_TapeSoundEmulation:
     resources_set_int("DatasetteSound", value);
     break;
   case Setting_AutostartPrgMode:

     if (value == BMX_AUTOSTART_PRG_RAM || value == BMX_AUTOSTART_PRG_DISK) {
       autostart_prg_dal_menu = value;
     }
     break;
   case Setting_TapeSoundEmulationVolume:
     resources_set_int("DatasetteSoundVolume", value);
     break;
   case Setting_MouseType:


     if (resources_set_int("BMXMouseType", value) == 0) {
       for (int port = 0; port < 2; ++port) {
         if (joydevs[port].device == JOYDEV_MOUSE) {
           emux_set_joy_port_device(port + 1, JOYDEV_MOUSE);
         }
       }
     }
     break;
   case Setting_MouseSensitivity:
     resources_set_int("MouseSensitivity", value);
     break;
   default:
     assert(0);
 }
}

void emux_set_int_1(IntSetting setting, int value, int param) {
 switch (setting) {
   case Setting_FileSystemDeviceN:
     resources_set_int_sprintf("FileSystemDevice%i", value, param);
     break;
   case Setting_DriveNParallelCable:
     resources_set_int_sprintf("Drive%iParallelCable", value, param);
     break;
   case Setting_DriveNType:
     resources_set_int_sprintf("Drive%iType", value, param);
     break;
   case Setting_IECDeviceN:




     if (value) {
       resources_set_int_sprintf("TrapDevice%i", 1, param);
       {
         resources_set_int_sprintf("Drive%iTrueEmulation", 0, param);
         if (param == 8) {
           tde_accesa_da_se = 0;
         }
       }
       resources_set_int_sprintf("FileSystemDevice%i", ATTACH_DEVICE_FS,
                                 param);
     } else {
       resources_set_int_sprintf("TrapDevice%i", 0, param);
       {
         resources_set_int_sprintf("Drive%iTrueEmulation", 1, param);
         if (param == 8) {
           tde_accesa_da_se = 0;
         }
       }
     }
     break;
   case Setting_DriveNCMDHDMode:
     drive_cpu_trigger_reset_button(param-8, value);
     break;
   default:
     assert(0);
 }
}

void emux_get_int(IntSetting setting, int* dest) {
  switch (setting) {

    case Setting_RAMBlock0:
      resources_get_int("RAMBlock0", dest);
      break;
    case Setting_RAMBlock1:
      resources_get_int("RAMBlock1", dest);
      break;
    case Setting_RAMBlock2:
      resources_get_int("RAMBlock2", dest);
      break;
    case Setting_RAMBlock3:
      resources_get_int("RAMBlock3", dest);
      break;
    case Setting_RAMBlock5:
      resources_get_int("RAMBlock5", dest);
      break;
    case Setting_WarpMode:
      *dest = vsync_get_warp_mode();
      break;
    case Setting_DriveSoundEmulation:
      resources_get_int("DriveSoundEmulation", dest);
      break;
    case Setting_DriveSoundEmulationVolume:
      resources_get_int("DriveSoundEmulationVolume", dest);
      break;
    case Setting_C128ColumnKey:
      resources_get_int("C128ColumnKey", dest);
      break;
    case Setting_DatasetteResetWithCPU:
      resources_get_int("DatasetteResetWithCPU", dest);
      break;
    case Setting_VideoSize:
      resources_get_int("VideoSize", dest);
      break;
    case Setting_VideoFilter:
      *dest = get_filter(0);
      break;
    case Setting_AutostartWarp:
      resources_get_int("AutostartWarp", dest);
      break;
    case Setting_TapeSoundEmulation:
      resources_get_int("DatasetteSound", dest);
      break;
    case Setting_AutostartPrgMode:
      *dest = autostart_prg_dal_menu;
      break;
    case Setting_TapeSoundEmulationVolume:
      resources_get_int("DatasetteSoundVolume", dest);
      break;
    case Setting_MouseSensitivity:

      resources_get_int("MouseSensitivity", dest);
      break;
    case Setting_MouseType:
      *dest = mousedrv_get_mouse_type();
      break;
    default:
      assert(0);
  }
}

void emux_get_int_1(IntSetting setting, int* dest, int param) {
  switch (setting) {
    case Setting_DriveNType:
      resources_get_int_sprintf("Drive%iType", dest, param);
      break;
    case Setting_IECDeviceN:
      {



        int tmp_trap = 0;
        int tmp_fsd = ATTACH_DEVICE_NONE;
        resources_get_int_sprintf("TrapDevice%i", &tmp_trap, param);
        resources_get_int_sprintf("FileSystemDevice%i", &tmp_fsd, param);
        *dest = (tmp_trap && tmp_fsd == ATTACH_DEVICE_FS) ? 1 : 0;
      }
      break;
    default:
      assert(0);
  }
}

void emux_get_string_1(StringSetting setting, const char** dest, int param) {
  switch (setting) {
    case Setting_FSDeviceNDir:
      resources_get_string_sprintf("FSDevice%iDir", dest, param);
      break;
    default:
      assert(0);
  }
}




extern int (*resources_salva_invece)(const char *nome, int valore);
static int (*salva_invece_prima)(const char *nome, int valore) = NULL;

static int tde_salva_invece(const char *nome, int valore) {
   if (tde_accesa_da_se && strcmp(nome, "Drive8TrueEmulation") == 0) {
      return 0;
   }
   return salva_invece_prima != NULL ? salva_invece_prima(nome, valore) : valore;
}

int emux_save_settings(void) {
   int r;

   salva_invece_prima = resources_salva_invece;
   resources_salva_invece = tde_salva_invece;
   r = resources_save(NULL);
   resources_salva_invece = salva_invece_prima;
   return r;
}

void emux_log_settings_file(const char *filename) {
  log_message(LOG_DEFAULT, "Writing settings file `%s'.", filename);
}

void emux_log_riga(const char *riga) {
  log_message(LOG_DEFAULT, "%s", riga);
}














extern int easyflash_flash_scritta(void) __attribute__((weak));







#define c64_machines (VICE_MACHINE_C64 | VICE_MACHINE_C64SC | \
                      VICE_MACHINE_SCPU64 | VICE_MACHINE_C128)
static const struct {
    unsigned int machines;
    const char *write_resource;
    int cartridge;
    int secondary;
  } images[] = {
    { c64_machines | VICE_MACHINE_VIC20, "GEORAMImageWrite", CARTRIDGE_GEORAM, 0 },
    { c64_machines, "RAMCARTImageWrite", CARTRIDGE_RAMCART, 0 },
    { c64_machines, "DQBBImageWrite", CARTRIDGE_DQBB, 0 },
    { c64_machines, "ExpertImageWrite", CARTRIDGE_EXPERT, 0 },
    { c64_machines, "IsepicImageWrite", CARTRIDGE_ISEPIC, 0 },
    { c64_machines, "GMod2FlashWrite", CARTRIDGE_GMOD2, 0 },
    { c64_machines, "GMod3FlashWrite", CARTRIDGE_GMOD3, 0 },
    { c64_machines, "MegabyterWriteCRT", CARTRIDGE_MEGABYTER, 0 },
    { c64_machines, "TwoMegabyterWriteCRT", CARTRIDGE_TWOMEGABYTER, 0 },
    { c64_machines, "MMCRImageWrite", CARTRIDGE_MMC_REPLAY, 0 },
    { c64_machines, "RRBiosWrite", CARTRIDGE_RETRO_REPLAY, 0 },
    { c64_machines, "MMC64_bios_write", CARTRIDGE_MMC64, 0 },
#ifdef HAVE_RAWNET
    { c64_machines, "RRNETMK3_bios_write", CARTRIDGE_RRNETMK3, 0 },
#endif
    { c64_machines, "RAMLINKImageWrite", CARTRIDGE_RAMLINK, 1 },
    { c64_machines, "RRFImageWrite", CARTRIDGE_REX_RAMFLOPPY, 1 },
    { c64_machines, "GMod2EEPROMRW", CARTRIDGE_GMOD2, 1 },
    { c64_machines, "MMCREEPROMRW", CARTRIDGE_MMC_REPLAY, 1 },

    { c64_machines, "MagicDeskPlusSRAMWrite", CARTRIDGE_MAGIC_DESK_PLUS, 1 },
    { c64_machines, "MagicDeskPlusEEPROMWrite", CARTRIDGE_MAGIC_DESK_PLUS, 2 },
    { VICE_MACHINE_C128, "GMod128FlashWrite",
      CARTRIDGE_C128_MAKEID(CARTRIDGE_C128_GMOD2C128), 0 },
    { VICE_MACHINE_C128, "GMod128EEPROMRW",
      CARTRIDGE_C128_MAKEID(CARTRIDGE_C128_GMOD2C128), 1 },
    { VICE_MACHINE_VIC20, "VicFlashPluginWriteBack", CARTRIDGE_VIC20_FP, 0 },
    { VICE_MACHINE_VIC20, "UltiMemWriteBack", CARTRIDGE_VIC20_UM, 0 },
    { VICE_MACHINE_VIC20, "FinalExpansionWriteBack", CARTRIDGE_VIC20_FINAL_EXPANSION, 0 },
    { VICE_MACHINE_VIC20, "MinimonImageWrite", CARTRIDGE_VIC20_MINIMON, 0 },
    { VICE_MACHINE_VIC20, "MegaCartNvRAMWriteBack", CARTRIDGE_VIC20_MEGACART, 1 },
  };



extern int gmod3_flash_scritta(void) __attribute__((weak));

extern int georam_immagine_letta(void) __attribute__((weak));

extern int dqbb_immagine_letta(void) __attribute__((weak));
extern int ramcart_immagine_letta(void) __attribute__((weak));
extern int ramlink_immagine_letta(void) __attribute__((weak));


static int immagine_non_sua(const char *risorsa) {
  static const struct {
    const char *risorsa;
    int (*letta)(void);
  } t[] = {
    { "GEORAMImageWrite", georam_immagine_letta },
    { "DQBBImageWrite", dqbb_immagine_letta },
    { "RAMCARTImageWrite", ramcart_immagine_letta },
    { "RAMLINKImageWrite", ramlink_immagine_letta },
  };
  for (unsigned int i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
    if (t[i].letta != NULL && strcmp(risorsa, t[i].risorsa) == 0) {
      return !t[i].letta();
    }
  }
  return 0;
}



extern int gmod2_salva_accanto(void) __attribute__((weak));
extern int c128gmod2_salva_accanto(void) __attribute__((weak));
extern int megabyter_salva_accanto(void) __attribute__((weak));
extern int twomegabyter_salva_accanto(void) __attribute__((weak));

static int flush_altre_cartucce_allo_spegnimento(void) {
  unsigned int i;
  int esito = 0;

  for (i = 0; i < sizeof(images) / sizeof(images[0]); ++i) {
    int write_back = 0;
    int can_flush;
    int result;
    if (!(images[i].machines & machine_class) ||
        resources_get_int(images[i].write_resource, &write_back) < 0 ||
        !write_back) {
      continue;
    }
    can_flush = images[i].secondary == 2
        ? cartridge_can_flush_tertiary_image(images[i].cartridge)
        : images[i].secondary
        ? cartridge_can_flush_secondary_image(images[i].cartridge)
        : cartridge_can_flush_image(images[i].cartridge);
    if (!can_flush) {
      continue;
    }

    if (gmod3_flash_scritta && !gmod3_flash_scritta() &&
        strcmp(images[i].write_resource, "GMod3FlashWrite") == 0) {
      continue;
    }
    if (immagine_non_sua(images[i].write_resource)) {
      continue;
    }
    result = images[i].secondary == 2
        ? cartridge_flush_tertiary_image(images[i].cartridge)
        : images[i].secondary
        ? cartridge_flush_secondary_image(images[i].cartridge)
        : cartridge_flush_image(images[i].cartridge);
    if (result < 0) {
      log_error(LOG_DEFAULT, "%s: il file non si scrive, allo spegnimento",
                images[i].write_resource);
      esito = -1;
    } else {
      log_message(LOG_DEFAULT, "%s: file scritto allo spegnimento",
                  images[i].write_resource);
    }
  }

  if (gmod2_salva_accanto && gmod2_salva_accanto() < 0) {
    log_error(LOG_DEFAULT, "GMod2: i salvataggi accanto al gioco non si scrivono");
    esito = -1;
  }
  if (c128gmod2_salva_accanto && c128gmod2_salva_accanto() < 0) {
    log_error(LOG_DEFAULT, "GMod2 128: i salvataggi accanto al gioco non si scrivono");
    esito = -1;
  }
  if (megabyter_salva_accanto && megabyter_salva_accanto() < 0) {
    log_error(LOG_DEFAULT, "Megabyter: i salvataggi accanto al gioco non si scrivono");
    esito = -1;
  }
  if (twomegabyter_salva_accanto && twomegabyter_salva_accanto() < 0) {
    log_error(LOG_DEFAULT, "TwoMegabyter: i salvataggi accanto al gioco non si scrivono");
    esito = -1;
  }
  return esito;
}




extern char *cartridge_get_filename_by_slot(int slot) __attribute__((weak));

static int risorsa_accesa(const char *nome) {
  int v = 0;
  return resources_query_type(nome) == RES_INTEGER && resources_get_int(nome, &v) == 0 && v;
}


static const char *file_della_scrittura(const char *scrittura) {
  static const char *const coppie[][2] = {
    { "GEORAMImageWrite", "GEORAMfilename" },
    { "RAMCARTImageWrite", "RAMCARTfilename" },
    { "DQBBImageWrite", "DQBBfilename" },
    { "ExpertImageWrite", "Expertfilename" },
    { "IsepicImageWrite", "Isepicfilename" },
    { "MMC64_bios_write", "MMC64BIOSfilename" },
    { "RAMLINKImageWrite", "RAMLINKfilename" },
    { "RRFImageWrite", "RRFfilename" },
    { "GMod2EEPROMRW", "GMod2EEPROMImage" },
    { "MMCREEPROMRW", "MMCREEPROMImage" },
    { "MagicDeskPlusSRAMWrite", "MagicDeskPlusSRAMImage" },
    { "MagicDeskPlusEEPROMWrite", "MagicDeskPlusEEPROMImage" },
    { "GMod128EEPROMRW", "GMod128EEPROMImage" },
    { "MinimonImageWrite", "MinimonFilename" },
    { "MegaCartNvRAMWriteBack", "MegaCartNvRAMfilename" },
  };
  unsigned int i;
  for (i = 0; i < sizeof(coppie) / sizeof(coppie[0]); ++i) {
    if (strcmp(coppie[i][0], scrittura) == 0) {
      return coppie[i][1];
    }
  }
  return NULL;
}

static int aggiungi_riscritto(const char **nomi, int max, int n, const char *risorsa) {
  const char *nome = NULL;
  if (risorsa == NULL) {
    if (cartridge_get_filename_by_slot != NULL) {
      nome = cartridge_get_filename_by_slot(0);
    }
  } else if (resources_query_type(risorsa) == RES_STRING) {
    resources_get_string(risorsa, &nome);
  }
  if (nome != NULL && nome[0] != '\0' && n < max) {
    nomi[n++] = nome;
  }
  return n;
}

int emux_file_riscritti(const char **nomi, int max) {
  int n = 0;
  unsigned int i;

  if (risorsa_accesa("REUImageWrite") && cartridge_can_flush_image(CARTRIDGE_REU)) {
    n = aggiungi_riscritto(nomi, max, n, "REUfilename");
  }
  if (risorsa_accesa("EasyFlashWriteCRT") && cartridge_can_flush_image(CARTRIDGE_EASYFLASH)) {
    n = aggiungi_riscritto(nomi, max, n, NULL);
  }
  for (i = 0; i < sizeof(images) / sizeof(images[0]); ++i) {
    int attaccata;
    if (!(images[i].machines & machine_class) || !risorsa_accesa(images[i].write_resource)) {
      continue;
    }
    attaccata = images[i].secondary == 2
        ? cartridge_can_flush_tertiary_image(images[i].cartridge)
        : images[i].secondary
        ? cartridge_can_flush_secondary_image(images[i].cartridge)
        : cartridge_can_flush_image(images[i].cartridge);
    if (attaccata) {
      n = aggiungi_riscritto(nomi, max, n, file_della_scrittura(images[i].write_resource));
    }
  }
  return n;
}

extern int reu_autosave(void) __attribute__((weak));
extern int emux_stampante_sulla_scheda(int subito);

int emux_prepare_shutdown(void) {
  int scrivi = 0;
  int esito = 0;

  if (resources_get_int("REUImageWrite", &scrivi) == 0 && scrivi && reu_autosave != NULL &&
      cartridge_can_flush_image(CARTRIDGE_REU)) {
    if (reu_autosave() < 0) {
      log_error(LOG_DEFAULT, "REU: il file non si scrive, allo spegnimento");
      esito = -1;
    } else {
      log_message(LOG_DEFAULT, "REU: file scritto allo spegnimento");
    }
  }
  scrivi = 0;
  if (easyflash_flash_scritta != NULL && easyflash_flash_scritta() &&
      resources_get_int("EasyFlashWriteCRT", &scrivi) == 0 && scrivi) {
    if (cartridge_flush_image(CARTRIDGE_EASYFLASH) < 0) {
      log_error(LOG_DEFAULT, "EasyFlash: il .crt non si scrive, allo spegnimento");
      esito = -1;
    } else {
      log_message(LOG_DEFAULT, "EasyFlash: .crt scritto allo spegnimento");
    }
  }

  if (flush_altre_cartucce_allo_spegnimento() < 0) {
    esito = -1;
  }
  {
    extern int tapecart_sulla_scheda(int fermo) __attribute__((weak));
    if (tapecart_sulla_scheda != NULL && tapecart_sulla_scheda(1) < 0) {
      esito = -1;
    }
  }
  if (emux_stampante_sulla_scheda(1) < 0) {
    esito = -1;
  }
  {


    extern void ide64_rtc_flush(void) __attribute__((weak));
    extern void smart_mouse_rtc_flush(void) __attribute__((weak));
    if (ide64_rtc_flush != NULL) {
      ide64_rtc_flush();
    }
    if (smart_mouse_rtc_flush != NULL) {
      smart_mouse_rtc_flush();
    }
  }
  {
    extern int petreu_bmc_save(void) __attribute__((weak));
    extern int petdww_bmc_save(void) __attribute__((weak));
    if (petreu_bmc_save != NULL && petreu_bmc_save() < 0) {
      esito = -1;
    }
    if (petdww_bmc_save != NULL && petdww_bmc_save() < 0) {
      esito = -1;
    }
  }
  if (emux_nastro_sulla_scheda(1) < 0) {
    esito = -1;
  }
  return esito;
}











void emux_dischetti_prima_di_uscire(void) {
  unsigned int unita, d;
#ifdef HAVE_REALDEVICE



  raspi_opencbm_prima_di_uscire();
#endif
  for (unita = 8; unita < 12; unita++) {
    for (d = 0; d < 2; d++) {
      if (file_system_get_disk_name(unita, d) != NULL) {
        file_system_detach_disk(unita, d);
      }
    }
  }
  if (emux_tape_presente() == 1) {
    tape_image_detach(1);
  }
}

extern int menu_attesa_rimanda(struct menu_item *item);
int emux_handle_menu_change(struct menu_item* item) {

  if (item->id >= MENU_SIDN_INDIRIZZO && item->id < MENU_SIDN_INDIRIZZO + SIDN) {
    resources_set_int_sprintf("Sid%dAddressStart", item->choice_ints[item->value], item->id - MENU_SIDN_INDIRIZZO + 3);
    sidn_allinea();
    return 1;
  }
  if (item->id >= MENU_SIDN_MODELLO && item->id < MENU_SIDN_MODELLO + SIDN) {
    resources_set_int_sprintf("Sid%dModel", item->choice_ints[item->value], item->id - MENU_SIDN_MODELLO + 3);
    check_sid_options();
    return 1;
  }
  if (item->id == MENU_SFX_EXPANDER || item->id == MENU_SFX_CHIP) {
    resources_set_int(item->id == MENU_SFX_EXPANDER ? "SFXSoundExpander" : "SFXSoundExpanderChip",
                      item->id == MENU_SFX_EXPANDER ? item->value : item->choice_ints[item->value]);
    sfx_allinea();
    return 1;
  }


  if ((item->id == MENU_SID_SAMPLING || item->id == MENU_SID_ENGINE || item->id == MENU_SID_MODEL) &&
      menu_attesa_rimanda(item)) {
    return 1;
  }
  switch (item->id) {
    case MENU_SID2_ADDRESS:
      resources_set_int("Sid2AddressStart", item->choice_ints[item->value]);
      return 1;
    case MENU_SID2_ENABLE:
      resources_set_int("SidStereo", item->value - 1);
      check_sid_options();
      return 1;
    case MENU_SOUND_MONO:
      uscita_mono = item->value ? 1 : 0;
      check_sid_options();
      return 1;
    case MENU_SOUND_RIVERBERO:
      emux_riverbero_metti(item->value);
      return 1;
    case MENU_SID_ENGINE:
      resources_set_int("SidEngine", item->choice_ints[item->value]);


      {
        int motore = SID_ENGINE_RESID;
        int i;
        resources_get_int("SidEngine", &motore);
        item->value = viceSidEngineToBmcChoice(motore);


        for (i = 0; i < item->num_choices; i++) {
          if (item->choice_ints[i] == motore) {
            item->value = i;
            break;
          }
        }
      }
      check_sid_options();
      return 1;
    case MENU_SID_MODEL:
      resources_set_int("SidModel", item->choice_ints[item->value]);
      if (c64u_sid_riapplica != NULL) {
        c64u_sid_riapplica();
      }
      check_sid_options();
      return 1;
    case MENU_SID2_MODEL:
      resources_set_int("Sid2Model", item->choice_ints[item->value]);
      check_sid_options();
      return 1;
    case MENU_SID_FILTER:
      resources_set_int("SidFilters", item->value);
      check_sid_options();
      return 1;
    case MENU_SID_SAMPLING:
      resources_set_int("SidResidSampling", item->value);

      overlay_avviso("SID: WAIT UP TO 15S");
      return 1;


    case MENU_SID_RESID_6581_PASSBAND:
      resources_set_int("SidResidPassband", item->value);
      resources_get_int("SidResidPassband", &item->value);
      return 1;
    case MENU_SID_RESID_6581_GAIN:
      resources_set_int("SidResidGain", item->value);
      resources_get_int("SidResidGain", &item->value);
      return 1;
    case MENU_SID_RESID_6581_FILTER_BIAS:
      resources_set_int("SidResidFilterBias", item->value);
      resources_get_int("SidResidFilterBias", &item->value);
      return 1;
    case MENU_SID_RESID_8580_PASSBAND:
      resources_set_int("SidResid8580Passband", item->value);
      resources_get_int("SidResid8580Passband", &item->value);
      return 1;
    case MENU_SID_RESID_8580_GAIN:
      resources_set_int("SidResid8580Gain", item->value);
      resources_get_int("SidResid8580Gain", &item->value);
      return 1;
    case MENU_SID_RESID_8580_FILTER_BIAS:
      resources_set_int("SidResid8580FilterBias", item->value);
      resources_get_int("SidResid8580FilterBias", &item->value);
      return 1;
#ifdef HAVE_RESIDFP


    case MENU_SID_RESIDFP_COMBINED:
      resources_set_int("SidResidCombinedWaveformStrength",
                        item->choice_ints[item->value]);
      return 1;
    case MENU_SID_RESIDFP_6581_CURVE:
      resources_set_int("SidResid6581FilterCurve", item->value);
      resources_get_int("SidResid6581FilterCurve", &item->value);
      return 1;
    case MENU_SID_RESIDFP_6581_RANGE:
      resources_set_int("SidResid6581FilterRange", item->value);
      resources_get_int("SidResid6581FilterRange", &item->value);
      return 1;
    case MENU_SID_RESIDFP_6581_OLDCAPS:
      resources_set_int("SidResid6581OldCaps", item->value);
      resources_get_int("SidResid6581OldCaps", &item->value);
      return 1;
    case MENU_SID_RESIDFP_8580_CURVE:
      resources_set_int("SidResid8580FilterCurve", item->value);
      resources_get_int("SidResid8580FilterCurve", &item->value);
      return 1;
    case MENU_SID_RESIDFP_NOISE:

      resources_set_int("SidResidBackgroundNoise",
                        item->choice_ints[item->value]);
      return 1;
    case MENU_SID_RESIDFP_6581_PROFILE:

      residfp_scegli_profilo();
      return 1;
    case MENU_SID_RESIDFP_PROFILE_SELECT:
      residfp_metti_profilo(item->value);
      ui_pop_menu();
      return 1;
#endif
    case MENU_SIDCART_ENABLE:
      resources_set_int("SidCart", item->value);


      resources_get_int("SidCart", &item->value);
      check_sid_options();
      return 1;
    case MENU_SIDCART_ADDRESS:
      resources_set_int("SidAddress", item->choice_ints[item->value]);
      {

        int vero = item->choice_ints[item->value], k;
        resources_get_int("SidAddress", &vero);
        for (k = 0; k < item->num_choices; k++) {
          if (item->choice_ints[k] == vero) {
            item->value = k;
            break;
          }
        }
      }
      return 1;

    case MENU_SIDCART_CLOCK:
      resources_set_int("SidClock", item->choice_ints[item->value]);
      return 1;
    case MENU_SAVE_EASYFLASH:
      if (cartridge_flush_image(CARTRIDGE_EASYFLASH) < 0) {
        ui_error("Problem saving");
      } else {
        ui_pop_all_and_toggle();
      }
      return 1;
    case MENU_SAVE_MAGICDESKPLUS: {

      const int sram =
          cartridge_can_flush_secondary_image(CARTRIDGE_MAGIC_DESK_PLUS);
      const int eeprom =
          cartridge_can_flush_tertiary_image(CARTRIDGE_MAGIC_DESK_PLUS);
      if ((!sram && !eeprom) ||
          (sram &&
           cartridge_flush_secondary_image(CARTRIDGE_MAGIC_DESK_PLUS) < 0) ||
          (eeprom &&
           cartridge_flush_tertiary_image(CARTRIDGE_MAGIC_DESK_PLUS) < 0)) {
        ui_error("Problem saving");
      } else {
        ui_pop_all_and_toggle();
      }
      return 1;
    }
    case MENU_MAGICDESKPLUS_AUTOSAVE:
      resources_set_int("MagicDeskPlusSRAMWrite", item->value);
      resources_set_int("MagicDeskPlusEEPROMWrite", item->value);
      resources_get_int("MagicDeskPlusSRAMWrite", &item->value);
      return 1;




    case MENU_EASYFLASH_WRITE_CRT:
      resources_set_int("EasyFlashWriteCRT", item->value);
      resources_get_int("EasyFlashWriteCRT", &item->value);
      log_message(LOG_DEFAULT, "EasyFlash Write CRT: %s", item->value ? "On" : "Off");
      return 1;
    case MENU_EASYFLASH_OPTIMIZE_CRT:
      resources_set_int("EasyFlashOptimizeCRT", item->value);
      resources_get_int("EasyFlashOptimizeCRT", &item->value);
      log_message(LOG_DEFAULT, "EasyFlash Optimize CRT: %s", item->value ? "On" : "Off");
      return 1;
    case MENU_REU_SAVE_IMAGE:
      if (cartridge_flush_image(CARTRIDGE_REU) < 0) {
        ui_error("Problem saving");
      } else {
        ui_pop_all_and_toggle();
      }
      return 1;
    case MENU_REU_IMAGE_WRITE:

      resources_set_int("REUImageWrite", item->value);
      resources_get_int("REUImageWrite", &item->value);
      return 1;
    case MENU_REU_DETACH_IMAGE:


      if (resources_set_string("REUfilename", "") < 0) {
        ui_error("Problem detaching REU image");
      } else {
        emux_reu_image_loaded(0);
      }
      return 1;
    case MENU_CART_FREEZE:
      cartridge_freeze();
      ui_pop_all_and_toggle();
      return 1;
    case MENU_DRIVE_RAM_2000:
      resources_set_int_sprintf("Drive%iRAM2000", item->value, item->sub_id);
      return 1;
    case MENU_DRIVE_RAM_4000:
      resources_set_int_sprintf("Drive%iRAM4000", item->value, item->sub_id);
      return 1;
    case MENU_DRIVE_RAM_6000:
      resources_set_int_sprintf("Drive%iRAM6000", item->value, item->sub_id);
      return 1;
    case MENU_DRIVE_RAM_8000:
      resources_set_int_sprintf("Drive%iRAM8000", item->value, item->sub_id);
      return 1;
    case MENU_DRIVE_RAM_A000:
      resources_set_int_sprintf("Drive%iRAMA000", item->value, item->sub_id);
      return 1;
    case MENU_KEYBOARD_LAYOUT:

      resources_set_int("KeyboardMapping", item->choice_ints[item->value]);





      aggiorna_riga_restore();
      aggiorna_tastiera_del_menu();
      if (ui_value_changed_by_return()) {
        ui_info("Remember to save..");
      }
      return 1;
    case MENU_KEYBOARD_MAPPING: {


      int idx_nuovo = item->choice_ints[item->value];
      if (idx_nuovo == BMC_INDICE_CUSTOM) {

         resources_set_string("KeymapUserPosFile", BMC_FILE_CUSTOM);
      } else if (idx_nuovo == BMC_INDICE_KEYRAH) {

         resources_set_string("KeymapUserPosFile", BMC_FILE_KEYRAH);
      } else if (idx_nuovo == BMC_INDICE_TYNEMOUTH) {

         resources_set_string("KeymapUserPosFile", BMC_FILE_TYNEMOUTH);
      } else if (idx_nuovo == KBD_INDEX_USERPOS) {
         resources_set_string("KeymapUserPosFile", bmc_file_maxi());
      }
      else if (idx_nuovo == KBD_INDEX_USERSYM) {
         resources_set_string("KeymapUserSymFile", "rpi_petsciiboard_sym.vkm");
      }
      resources_set_int("KeymapIndex", indice_vice(idx_nuovo));

      rifai_elenco_disposizioni(idx_nuovo);
      aggiorna_riga_restore();
      aggiorna_tastiera_del_menu();
      return 1;
    }
    case MENU_DRIVE_TRUE_EMULATION:



      if (item->value) {
        emux_use_emulated_drive(item->sub_id);
      } else {
        resources_set_int_sprintf("Drive%iTrueEmulation", 0, item->sub_id);
      }
      emux_tde_scelta(item->sub_id);
      emux_refresh_drive_items(item->sub_id);
      return 1;
    case MENU_VIRTUAL_DEVICES:
      for (int u = 8; u <= 11; u++) {
        emux_set_int_1(Setting_IECDeviceN, item->value, u);
        emux_refresh_drive_items(u);
      }
      return 1;
    default:
      break;
  }

  return 0;
}














static void riattacca_i_dischetti(void) {
  unsigned int unita, d;
  for (unita = 8; unita < 12; unita++) {
    for (d = 0; d < 2; d++) {
      char nome[1024];
      const char *attaccato = file_system_get_disk_name(unita, d);
      if (attaccato == NULL || attaccato[0] == '\0' ||
          drive_snapshot_disk_has_no_file(unita, d)) {
        continue;
      }
      snprintf(nome, sizeof(nome), "%s", attaccato);
      file_system_detach_disk(unita, d);
      if (file_system_attach_disk(unita, d, nome) < 0) {
        log_error(LOG_DEFAULT, "BMC64: %s non si riattacca all'unita' %u:%u",
                  nome, unita, d);
      }
    }
  }
}




















void overlay_avviso(const char *testo);

static struct menu_item *sid_osd_radice;
static struct menu_item *sid_osd_carta;
static struct menu_item *sid_osd_modello[2];
static struct menu_item *sid_osd_filtro;
static struct menu_item *sid_osd_reg[3];
static struct menu_item *sid_osd_dual;
static struct menu_item *sid_osd_indirizzo;
static int sid_osd_motore;

static int sid_osd_ris(const char *nome, int difetto) {
  int v = difetto;

  if (resources_get_int(nome, &v) < 0) {
    return difetto;
  }
  return v;
}


static void sid_osd_regolazione(int n) {
  struct menu_item *item = sid_osd_reg[n];
  const int modello = sid_osd_ris("SidModel", SID_MODEL_6581);
  const int e8580 = modello == SID_MODEL_8580 || modello == SID_MODEL_8580D;
  const char *nome;
  const char *risorsa;

  if (item == NULL) {
    return;
  }
  item->step = 1;
  item->ministep = 1;
  item->divisor = 1;
  item->disabled = 0;
#ifdef HAVE_RESIDFP
  if (sid_osd_motore == SID_ENGINE_RESIDFP) {
    if (n == 0) {
      nome = "Filter Curve";
      risorsa = e8580 ? "SidResid8580FilterCurve" : "SidResid6581FilterCurve";
      item->id = e8580 ? MENU_SID_RESIDFP_8580_CURVE
                       : MENU_SID_RESIDFP_6581_CURVE;
      item->min = e8580 ? RESIDFP_8580_FILTER_CURVE_MIN
                        : RESIDFP_6581_FILTER_CURVE_MIN;
      item->max = e8580 ? RESIDFP_8580_FILTER_CURVE_MAX
                        : RESIDFP_6581_FILTER_CURVE_MAX;
      item->divisor = e8580 ? RESIDFP_8580_FILTER_CURVE_ONE
                            : RESIDFP_6581_FILTER_CURVE_ONE;
    } else {

      nome = "Filter Range (6581)";
      risorsa = "SidResid6581FilterRange";
      item->id = MENU_SID_RESIDFP_6581_RANGE;
      item->min = RESIDFP_6581_FILTER_RANGE_MIN;
      item->max = RESIDFP_6581_FILTER_RANGE_MAX;
      item->divisor = RESIDFP_6581_FILTER_RANGE_ONE;
      item->disabled = e8580;
    }
    item->step = 50;
    item->ministep = 10;
  } else
#endif
  if (n == 0) {
    nome = "Passband %";
    risorsa = e8580 ? "SidResid8580Passband" : "SidResidPassband";
    item->id = e8580 ? MENU_SID_RESID_8580_PASSBAND
                     : MENU_SID_RESID_6581_PASSBAND;
    item->min = e8580 ? RESID_8580_PASSBAND_MIN : RESID_6581_PASSBAND_MIN;
    item->max = e8580 ? RESID_8580_PASSBAND_MAX : RESID_6581_PASSBAND_MAX;
  } else if (n == 1) {
    nome = "Gain %";
    risorsa = e8580 ? "SidResid8580Gain" : "SidResidGain";
    item->id = e8580 ? MENU_SID_RESID_8580_GAIN : MENU_SID_RESID_6581_GAIN;
    item->min = e8580 ? RESID_8580_FILTER_GAIN_MIN
                      : RESID_6581_FILTER_GAIN_MIN;
    item->max = e8580 ? RESID_8580_FILTER_GAIN_MAX
                      : RESID_6581_FILTER_GAIN_MAX;
  } else {
    nome = "Filter Bias (mV)";
    risorsa = e8580 ? "SidResid8580FilterBias" : "SidResidFilterBias";
    item->id = e8580 ? MENU_SID_RESID_8580_FILTER_BIAS
                     : MENU_SID_RESID_6581_FILTER_BIAS;
    item->min = e8580 ? RESID_8580_FILTER_BIAS_MIN
                      : RESID_6581_FILTER_BIAS_MIN;
    item->max = e8580 ? RESID_8580_FILTER_BIAS_MAX
                      : RESID_6581_FILTER_BIAS_MAX;
    item->step = 100;
    item->ministep = 10;
  }
  snprintf(item->name, sizeof(item->name), "%s", nome);
  item->value = sid_osd_ris(risorsa, item->value);
}

static void sid_osd_indirizzo_di(struct menu_item *item) {
  sid_voce_a(item, sid_osd_ris("Sid2AddressStart", 0xde00));
}



static void sid_osd_allinea(void) {
  static const char *const resid[6] = {
      "SidResidPassband", "SidResidGain", "SidResidFilterBias",
      "SidResid8580Passband", "SidResid8580Gain", "SidResid8580FilterBias" };
  const int carta = sid_osd_ris("SidCart", 0);
  const int modello = viceSidModelToBmcChoice(sid_osd_ris("SidModel", SID_MODEL_6581));
  const int modello2 = viceSidModelToBmcChoice(sid_osd_ris("Sid2Model", SID_MODEL_6581));
  const int filtro = sid_osd_ris("SidFilters", 1);
  const int dual = sid_osd_ris("SidStereo", 0) + 1;
  int i;


  if (sid_osd_carta != NULL) {
    sid_osd_carta->value = carta;
  }
  if (sid_osd_modello[0] != NULL) {
    sid_osd_modello[0]->value = modello;
  }
  if (sid_osd_filtro != NULL) {
    sid_osd_filtro->value = filtro;
  }
  for (i = 0; i < 3; i++) {
    sid_osd_regolazione(i);
  }
  if (sid_osd_dual != NULL) {
    sid_osd_dual->value = dual;
  }
  sid_osd_indirizzo_di(sid_osd_indirizzo);
  if (sid_osd_modello[1] != NULL) {
    sid_osd_modello[1]->value = modello2;
  }


  if (bmc_sidcard_item != NULL) {
    bmc_sidcard_item->value = carta;
  }
  if (sid_model_item[0] != NULL) {
    sid_model_item[0]->value = modello;
  }
  if (sid_model_item[1] != NULL) {
    sid_model_item[1]->value = modello2;
  }
  if (sid_filter_item != NULL) {
    sid_filter_item->value = filtro;
  }
  if (sid_dual_item != NULL) {
    sid_dual_item->value = dual;
  }
  sid_osd_indirizzo_di(sid_base_address_item);
  sidn_allinea();
  sfx_allinea();
  for (i = 0; i < 6; i++) {
    if (resid_filtri_item[i] != NULL) {
      resid_filtri_item[i]->value =
          sid_osd_ris(resid[i], resid_filtri_item[i]->value);
    }
  }
#ifdef HAVE_RESIDFP
  if (residfp_item[1] != NULL) {
    residfp_item[1]->value =
        sid_osd_ris("SidResid6581FilterCurve", residfp_item[1]->value);
  }
  if (residfp_item[2] != NULL) {
    residfp_item[2]->value =
        sid_osd_ris("SidResid6581FilterRange", residfp_item[2]->value);
  }
  if (residfp_item[4] != NULL) {
    residfp_item[4]->value =
        sid_osd_ris("SidResid8580FilterCurve", residfp_item[4]->value);
  }
#endif
}





extern int menu_attesa_riquadro;
extern int menu_attesa_aspetta(void);

static void sid_osd_cambiata(struct menu_item *item) {
  menu_attesa_riquadro = 1;
  emux_handle_menu_change(item);
  menu_attesa_riquadro = 0;
  if (!menu_attesa_aspetta()) {
    sid_osd_allinea();
  }
}


void emux_sid_voci_allinea(void) {
  sid_osd_allinea();
}

static void sid_osd_tolto(struct menu_item *a, struct menu_item *b) {
  sid_osd_radice = NULL;
  sid_osd_carta = NULL;
  sid_osd_filtro = NULL;
  sid_osd_dual = NULL;
  sid_osd_indirizzo = NULL;
  memset(sid_osd_modello, 0, sizeof(sid_osd_modello));
  memset(sid_osd_reg, 0, sizeof(sid_osd_reg));
  glob_osd_popped(a, b);
}

static void sid_osd_mostra(void) {


  const int carta = bmc_sidcard_item != NULL;
  const int due = sid_dual_item != NULL && sid_base_address_item != NULL;
  struct menu_item *root;
  struct menu_item *child;
  int regolazioni = 0;
  int i;



  if (ui_enabled) {
    ui_dismiss_osd_if_active();
    return;
  }
  if (sid_model_item[0] == NULL || sid_filter_item == NULL) {

    overlay_avviso("NO SID ON THIS MACHINE");
    return;
  }



  sid_osd_motore = sid_osd_ris("SidEngine", SID_ENGINE_RESID);
  if (sid_osd_motore == SID_ENGINE_RESID && resid_filtri_item[0] != NULL) {
    regolazioni = 3;
  }
#ifdef HAVE_RESIDFP
  if (sid_osd_motore == SID_ENGINE_RESIDFP && residfp_item[1] != NULL) {
    regolazioni = 2;
  }
#endif

  root = ui_push_menu(38, (carta ? 1 : 0) + 2 + regolazioni + (due ? 4 : 0));
  if (root == NULL) {
    return;
  }
  sid_osd_radice = root;
  root->on_popped_off = sid_osd_tolto;

  if (carta) {
    child = sid_osd_carta =
        ui_menu_add_toggle(MENU_SIDCART_ENABLE, root, "SID Card", 0);
    child->on_value_changed = sid_osd_cambiata;
  }
  child = sid_osd_modello[0] = ui_menu_add_multiple_choice(
      MENU_SID_MODEL, root, carta ? "SID Card Model" : "SID Model");
  sid_scelte_modello(child);
  child->on_value_changed = sid_osd_cambiata;
  child = sid_osd_filtro = ui_menu_add_toggle(
      MENU_SID_FILTER, root, carta ? "SID Card Filter" : "SID Filter", 0);
  child->on_value_changed = sid_osd_cambiata;
  for (i = 0; i < regolazioni; i++) {
    child = sid_osd_reg[i] =
        ui_menu_add_range(MENU_ID_DO_NOTHING, root, "", 0, 1, 1, 0);
    child->on_value_changed = sid_osd_cambiata;
  }
  if (due) {
    ui_menu_add_divider(root);
    child = sid_osd_dual =
        ui_menu_add_range(MENU_SID2_ENABLE, root, "Number of SIDs", 1, EMUX_SID_MAX, 1, 1);
    child->on_value_changed = sid_osd_cambiata;
    child = sid_osd_indirizzo =
        ui_menu_add_multiple_choice(MENU_SID2_ADDRESS, root, "SID2 Address");
    child->num_choices = sid_base_address_item->num_choices;
    memcpy(child->choices, sid_base_address_item->choices,
           sizeof(child->choices));
    memcpy(child->choice_ints, sid_base_address_item->choice_ints,
           sizeof(child->choice_ints));
    child->on_value_changed = sid_osd_cambiata;
    child = sid_osd_modello[1] =
        ui_menu_add_multiple_choice(MENU_SID2_MODEL, root, "SID2 Model");
    sid_scelte_modello(child);
    child->on_value_changed = sid_osd_cambiata;
  }
  sid_osd_allinea();


  ui_enable_osd();
}

int emux_handle_quick_func(int button_func, fullpath_func f_fullpath) {
  struct menu_item *root;
  struct menu_item *child;
  switch (button_func) {
    case BTN_ASSIGN_SID_OSD:

       sid_osd_mostra();
       return 1;
    case BTN_ASSIGN_CART_FREEZE:
       cartridge_freeze();
       return 1;
    case BTN_ASSIGN_FLUSH_DISK:
       if (ui_enabled) {
         ui_dismiss_osd_if_active();
         return 1;
       }


       riattacca_i_dischetti();

       root = ui_push_menu(18, 3);
       root->on_popped_off = glob_osd_popped;
       child = ui_menu_add_button(MENU_ID_DO_NOTHING, root, "Disks flushed...");
       ui_enable_osd();
       return 1;
    default:
       break;
  }
  return 0;
}

void emux_load_additional_settings() {
  // Vice settings are automatically loaded by the emulator. Nothing
  // to do here.

  // CHEAT: Temporarily using this hook to get the max border settings
  // into the canvas structure early.  These are now reqiured by
  // the menu before the border items are created. TODO: FIX THIS!!
  set_canvas_borders(VIC_INDEX,
                     &canvas_state[VIC_INDEX].max_border_w,
                     &canvas_state[VIC_INDEX].max_border_h);
  canvas_state[VIC_INDEX].max_border_h *=
     canvas_state[VIC_INDEX].raster_skip;

  if (machine_class == VICE_MACHINE_C128) {
     set_canvas_borders(VDC_INDEX,
                        &canvas_state[VDC_INDEX].max_border_w,
                        &canvas_state[VDC_INDEX].max_border_h);
     canvas_state[VDC_INDEX].max_border_h *=
        canvas_state[VDC_INDEX].raster_skip;
  }
}


extern void c64_kernal_modelli_salva(FILE *fp) __attribute__((weak));
extern int c64_kernal_modelli_leggi(const char *name, const char *value_str) __attribute__((weak));

void emux_save_additional_settings(FILE *fp) {

  if (sid_mono_item != NULL) {
    fprintf(fp, "sound_mono=%d\n", uscita_mono);
  }
  if (riverbero_item != NULL) {
    fprintf(fp, "sid_reverb=%d\n", bmc_riverbero_livello);
  }
#ifdef HAVE_RESIDFP

  if (residfp_profilo >= 0) {
    fprintf(fp, "residfp_profile=%d\n", residfp_profilo);
  }
#endif

  if (c64_kernal_modelli_salva != NULL) {
    c64_kernal_modelli_salva(fp);
  }
}

void emux_get_default_color_setting(int *brightness, int *contrast,
                                    int *gamma, int *tint, int *saturation) {
    *brightness = 1000;
    *contrast = 1250;
    *gamma = 1000;
    *tint = 1000;
    *saturation = 1250;
}



void emux_colori_di_fabbrica(int display_num, int *brightness, int *contrast, int *gamma, int *tint, int *saturation) {
  static const char *const nomi[5] = { "ColorBrightness", "ColorContrast", "ColorGamma", "ColorTint", "ColorSaturation" };
  int *dove[5] = { brightness, contrast, gamma, tint, saturation };
  const char *chip = machine_class == VICE_MACHINE_VIC20 ? "VIC" : machine_class == VICE_MACHINE_PLUS4 ? "TED" : machine_class == VICE_MACHINE_PET ? "Crtc" :
                     machine_class == VICE_MACHINE_C128 && display_num == 1 ? "VDC" : "VICII";
  int i;

  emux_get_default_color_setting(brightness, contrast, gamma, tint, saturation);
  for (i = 0; i < 5; i++) {
    char nome[40];
    int v = 0;

    snprintf(nome, sizeof(nome), "%s%s", chip, nomi[i]);
    if (resources_get_default_value(nome, &v) >= 0) {
      *dove[i] = v;
    }
  }
}

int emux_handle_loaded_setting(char *name, char* value_str, int value) {

  if (c64_kernal_modelli_leggi != NULL && c64_kernal_modelli_leggi(name, value_str)) {
    return 1;
  }
  if (strcmp(name, "sid_reverb") == 0) {
    emux_riverbero_metti(value >= 0 && value <= 3 ? value : 0);
    return 1;
  }

  if (strcmp(name, "sound_mono") == 0) {
    if (sid_mono_item != NULL) {
      uscita_mono = value ? 1 : 0;
      sid_mono_item->value = uscita_mono;
      check_sid_options();
    }
    return 1;
  }
#ifdef HAVE_RESIDFP


  if (strcmp(name, "residfp_profile") == 0) {
    residfp_profilo = (value >= 0 && value < RESIDFP_PROFILI) ? value : -1;
    return 1;
  }
#endif
  return 0;
}



void emux_menu_about_to_activate(void) {
  aggiorna_riga_restore();



  userport_menu_dal_vice();
}







static int default_disk_file_exists(const char *path) {
  FILE *fp = fopen(path, "rb");
  if (fp == NULL) {
    return 0;
  }
  fclose(fp);
  return 1;
}

static int drive_has_disk_image(int unit) {
  return file_system_get_image(unit, 0) != NULL;
}


const char *emux_disk_image_name(int unit) {
  if (unit < 8 || unit > 11 || !drive_has_disk_image(unit) || drive_snapshot_disk_has_no_file((unsigned int)unit, 0)) {
    return NULL;
  }
  return file_system_get_disk_name((unsigned int)unit, 0);
}

static int ensure_default_disk_drive_type(int unit) {
  int drive_type;
  if (resources_get_int_sprintf("Drive%iType", &drive_type, unit) < 0) {
    return 0;
  }
  if (drive_type != DRIVE_TYPE_NONE) {
    return 1;
  }
  if (resources_get_default_value("Drive8Type", &drive_type) < 0 ||
      drive_type == DRIVE_TYPE_NONE ||
      drive_check_type(drive_type, unit - 8) <= 0) {
    return 0;
  }
  return resources_set_int_sprintf("Drive%iType", drive_type, unit) == 0;
}

static int prepare_default_disk(void) {
  const char *path = menu_default_disk_image();
  int unit = menu_default_disk_drive();
  if (unit < 8 || unit > 11 || path == NULL || path[0] == '\0' ||
      drive_has_disk_image(unit) || !menu_default_disk_prepare_volume() ||
      !default_disk_file_exists(path)) {
    return 0;
  }
  return ensure_default_disk_drive_type(unit);
}

static void attach_default_disk(void) {
  const char *path = menu_default_disk_image();
  int unit = menu_default_disk_drive();
  if (unit < 8 || unit > 11 || path == NULL || path[0] == '\0' ||
      drive_has_disk_image(unit) || !default_disk_file_exists(path)) {
    return;
  }
  log_message(LOG_DEFAULT, "Default disk: '%s' sull'unita %d", path, unit);
  emux_attach_disk_image(unit, (char *)path);
}

static void attach_default_disk_trap(uint16_t addr, void *data) {
  (void)addr;
  (void)data;
  attach_default_disk();
}







static int prepara_dischi_tenuti(void) {
  int n = 0;
  for (int unit = 8; unit <= 11; unit++) {
    const char *path = menu_disco_tenuto(unit);
    if (path == NULL || drive_has_disk_image(unit)) {
      continue;
    }
    if (!menu_disco_tenuto_volume(unit) || !default_disk_file_exists(path)) {
      log_message(LOG_DEFAULT, "Keep disk: '%s' sull'unita %d non c'e'", path, unit);
      continue;
    }
    if (ensure_default_disk_drive_type(unit)) {
      n++;
    }
  }
  return n;
}

static void attach_dischi_tenuti(void) {
  for (int unit = 8; unit <= 11; unit++) {
    const char *path = menu_disco_tenuto(unit);
    if (path == NULL || drive_has_disk_image(unit) || !default_disk_file_exists(path)) {
      continue;
    }
    log_message(LOG_DEFAULT, "Keep disk: '%s' sull'unita %d", path, unit);
    emux_attach_disk_image(unit, (char *)path);
  }
}

static void attach_dischi_avvio_trap(uint16_t addr, void *data) {
  (void)addr;
  (void)data;
  attach_dischi_tenuti();
  attach_default_disk();
}

void emux_load_settings_done(void) {
  aggiorna_riga_restore();


  aggiorna_tastiera_del_menu();
  emux_machine_load_settings_done();

  int tenuti = prepara_dischi_tenuti();
  int di_serie = prepare_default_disk();
  if (tenuti > 0 || di_serie) {
    interrupt_maincpu_trigger_trap(attach_dischi_avvio_trap, NULL);
  }
}

static void swap_userport_joysticks() {
  int tmp = joydevs[2].device;
  joydevs[2].device = joydevs[3].device;
  joydevs[3].device = tmp;
  ui_set_joy_items();
}

static void menu_value_changed(struct menu_item *item) {
   switch (item->id) {
      case MENU_USERPORT_JOYSTICKS:
         {


           int dev = USERPORT_DEVICE_NONE;
           resources_get_int("UserportDevice", &dev);
           if (item->value) {


             if (resources_set_int("UserportDevice", userport_tipo_scelto()) < 0) {
               ui_error("Userport already in use");
               userport_menu_dal_vice();
             }
           } else if (userport_e_joystick(dev)) {
             resources_set_int("UserportDevice", USERPORT_DEVICE_NONE);
           }
         }
         menu_modem_aggiorna();
         break;
      case MENU_SWAP_USERPORT_JOYSTICKS:
         swap_userport_joysticks();
         break;
      case MENU_USERPORT_TYPE:
         if (enable_item == NULL || enable_item->value) {
            resources_set_int("UserportDevice",
                item->choice_ints[item->value]);
         }
         menu_modem_aggiorna();
         break;
      default:
         break;
   }
}

void emux_add_userport_joys(struct menu_item* parent) {
  struct menu_item* parent2 =
     ui_menu_add_folder(parent,
        "Userport Joystick Adapter");
  int value;
  value = 0;
  resources_get_int("UserportDevice", &value);
  value = userport_e_joystick(value);
  enable_item =
     ui_menu_add_toggle(MENU_USERPORT_JOYSTICKS, parent2, "Enable", value);
  swap_item =
     ui_menu_add_button(MENU_SWAP_USERPORT_JOYSTICKS, parent2,
        "Swap Joystick Ports");
  port_3_menu_item = add_joyport_options(parent2, 3);
  port_4_menu_item = add_joyport_options(parent2, 4);

  enable_item->on_value_changed = menu_value_changed;
  swap_item->on_value_changed = menu_value_changed;

  adapter_type_item =
      ui_menu_add_multiple_choice(MENU_USERPORT_TYPE, parent2, "Adapter Type");
  adapter_type_item->num_choices = 10;
  strcpy(adapter_type_item->choices[0], "CGA");
  strcpy(adapter_type_item->choices[1], "PET");
  strcpy(adapter_type_item->choices[2], "Hummer");
  strcpy(adapter_type_item->choices[3], "OEM");
  strcpy(adapter_type_item->choices[4], "HIT");
  strcpy(adapter_type_item->choices[5], "Kingsoft");
  strcpy(adapter_type_item->choices[6], "Starbyte");
  strcpy(adapter_type_item->choices[7], "Synergy");
  strcpy(adapter_type_item->choices[8], "WOJ");

  strcpy(adapter_type_item->choices[9], "V8");
  adapter_type_item->choice_ints[0] = USERPORT_DEVICE_JOYSTICK_CGA;
  adapter_type_item->choice_ints[1] = USERPORT_DEVICE_JOYSTICK_PET;
  adapter_type_item->choice_ints[2] = USERPORT_DEVICE_JOYSTICK_HUMMER;
  adapter_type_item->choice_ints[3] = USERPORT_DEVICE_JOYSTICK_OEM;
  adapter_type_item->choice_ints[4] = USERPORT_DEVICE_JOYSTICK_HIT;
  adapter_type_item->choice_ints[5] = USERPORT_DEVICE_JOYSTICK_KINGSOFT;
  adapter_type_item->choice_ints[6] = USERPORT_DEVICE_JOYSTICK_STARBYTE;
  adapter_type_item->choice_ints[7] = USERPORT_DEVICE_JOYSTICK_SYNERGY;
  adapter_type_item->choice_ints[8] = USERPORT_DEVICE_JOYSTICK_WOJ;
  adapter_type_item->choice_ints[9] = USERPORT_DEVICE_JOYSTICK_V8;
  adapter_type_item->on_value_changed = menu_value_changed;








  {
    userport_desc_t *validi = userport_get_valid_devices(0);
    int i, j, primo = -1;
    for (i = 0; i < adapter_type_item->num_choices; i++) {
      int c = 0;
      for (j = 0; validi != NULL && validi[j].name != NULL; j++) {
        if (validi[j].id == adapter_type_item->choice_ints[i]) {
          c = 1;
          break;
        }
      }
      adapter_type_item->choice_disabled[i] = !c;
      if (c && primo < 0) {
        primo = i;
      }
    }
    lib_free(validi);
    adapter_type_item->value = primo < 0 ? 0 : primo;
  }


  if (!adapter_type_item->choice_disabled[9]) {
    struct menu_item* v8 = ui_menu_add_folder(parent2, "V8 Ports 5-10");
    int p;
    for (p = 5; p <= MAX_JOY_PORTS; p++) {
      port_v8_menu_item[p - 5] = add_joyport_options(v8, p);
    }
  }
  userport_menu_dal_vice();
}

uint8_t circle_get_userport_ddr(void) {
  switch (machine_class) {
    case VICE_MACHINE_C64:
    case VICE_MACHINE_C64SC:
    case VICE_MACHINE_SCPU64:
    case VICE_MACHINE_C128:
    case VICE_MACHINE_VIC20:
    case VICE_MACHINE_PET:
      return userport_get_ddr();
      break;
    default:
      break;
  }
  return 0;
}

uint8_t circle_get_userport(void) {
  switch (machine_class) {
    case VICE_MACHINE_C64:
    case VICE_MACHINE_C64SC:
    case VICE_MACHINE_SCPU64:
    case VICE_MACHINE_C128:
    case VICE_MACHINE_VIC20:
    case VICE_MACHINE_PET:
      return userport_get();
      break;
    default:
      break;
  }
  return 0xff;
}

void circle_set_userport(uint8_t value) {
  switch (machine_class) {
    case VICE_MACHINE_C64:
    case VICE_MACHINE_C64SC:
    case VICE_MACHINE_SCPU64:
    case VICE_MACHINE_C128:
    case VICE_MACHINE_VIC20:
    case VICE_MACHINE_PET:
      userport_set(value);
      break;
    default:
      break;
  }
}




#include "sound.h"
extern int emu_is_ui_activated(void);
int emux_set_sound_sample_rate(int sample_rate) {
  int result = resources_set_int("SoundSampleRate", sample_rate);

  /* The bare-metal menu pauses the normal VSync loop, which otherwise
     consumes sound_state_changed in sound_flush().  Flush synchronously
     while the menu is open so hotplug can reopen and publish the selected
     output before the next menu frame. */
  if (result == 0 && emu_is_ui_activated()) {
    sound_flush();
  }
  return result;
}

const char *emux_get_engine_version(void) {
#ifdef VERSION



  switch (machine_class) {
    case VICE_MACHINE_C64:    return "VICE " VERSION " x64";
    case VICE_MACHINE_C64SC:  return "VICE " VERSION " x64sc";
    case VICE_MACHINE_SCPU64: return "VICE " VERSION " xscpu64";
    case VICE_MACHINE_C64DTV: return "VICE " VERSION " x64dtv";
    case VICE_MACHINE_C128:   return "VICE " VERSION " x128";
    case VICE_MACHINE_VIC20:  return "VICE " VERSION " xvic";
    case VICE_MACHINE_PLUS4:  return "VICE " VERSION " xplus4";
    case VICE_MACHINE_PET:    return "VICE " VERSION " xpet";
    default:                  break;
  }
  return "VICE " VERSION;
#else
  return "VICE";
#endif
}

void raspi_keymap_changed(int row, int col, signed long sym) {
  if (row == -1 && col == -1) {
     // Reset. Mark as not set and default to sane values.
     commodore_key_sym_set = 0;
     ctrl_key_sym_set = 0;
     restore_key_sym_set = 0;
     commodore_key_sym = KEYCODE_LeftControl;
     ctrl_key_sym = KEYCODE_Tab;




     restore_key_sym = KEYCODE_PrintScreen;
  }

  machine_keymap_changed(row, col, sym);
}





void emux_flush_disks_now(fullpath_func f_fullpath) {
  (void)f_fullpath;
  emux_stampante_sulla_scheda(1);
  emux_nastro_sulla_scheda(1);
  riattacca_i_dischetti();
}































































































































































































































