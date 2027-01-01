/*
 * menu_pet.c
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

#include "../raspi_machine.h"

#include <memory.h>
#include <stdio.h>

// VICE includes
#include "pet/pet.h"
#include "pet/petmodel.h"
#include "resources.h"
#include "keyboard.h"
#include "cartridge.h"
#include "tapeport.h"

// RASPI includes
#include "emux_api.h"
#include "menu.h"
#include "ui.h"
#include "keycodes.h"


extern void emux_maxi_segui_tastiera(void);

extern struct video_canvas_s *vic_canvas;

static const char* model_labels[] = { "2001-NB", "3008", "3016", "3032", "3032B", "4016", "4032","4032B","8032","8096","8296","SUPERPET" };






static struct menu_item* model_folder;

static void update_model_label(void) {
  if (model_folder == NULL) {
    return;
  }
  int model = petmodel_get();
  snprintf(model_folder->name, sizeof(model_folder->name), "Model: %s",
           model >= 0 && model < PETMODEL_NUM ? model_labels[model] : "Custom");
}




const char *emux_nome_modello(void);
const char *emux_nome_modello(void) {
  static char nome[24];
  int model = petmodel_get();
  if (model < 0 || model >= PETMODEL_NUM) {
    return NULL;
  }
  snprintf(nome, sizeof(nome), "PET %s", model_labels[model]);
  return nome;
}



extern void bmc_editor_dello_standard(void);
extern void menu_standard_modello_cambiato(void);

static void menu_value_changed(struct menu_item *item) {
  switch (item->id) {
     case MENU_MODEL_PET_2001:
     case MENU_MODEL_PET_3008:
     case MENU_MODEL_PET_3016:
     case MENU_MODEL_PET_3032:
     case MENU_MODEL_PET_3032B:
     case MENU_MODEL_PET_4016:
     case MENU_MODEL_PET_4032:
     case MENU_MODEL_PET_4032B:
     case MENU_MODEL_PET_8032:
     case MENU_MODEL_PET_8096:
     case MENU_MODEL_PET_8296:
     case MENU_MODEL_PET_SUPERPET:
        petmodel_set(item->sub_id);
        bmc_editor_dello_standard();
        menu_standard_modello_cambiato();
        emux_maxi_segui_tastiera();
        update_model_label();
        ui_pop_all_and_toggle();
        break;
     case MENU_PETSPEED_DONGLE:


        resources_set_int("TapePort1Device",
                          item->value ? TAPEPORT_DEVICE_PETSPEED_DONGLE
                                      : TAPEPORT_DEVICE_DATASETTE);
        break;
     default:
        break;
  }
}

unsigned long emux_calculate_timing(double fps) {
  if (fps >= 49 && fps <= 51) {
    return PET_PAL_CYCLES_PER_LINE * PET_PAL_SCREEN_LINES * fps;
  } else if (fps >= 59 && fps <= 61) {
    return PET_NTSC_CYCLES_PER_LINE * PET_NTSC_SCREEN_LINES * fps;
  } else {
    return 0;
  }
}

double emux_calculate_fps() {
  if (is_ntsc()) {
     return (double)circle_cycles_per_sec() / (PET_NTSC_CYCLES_PER_LINE * PET_NTSC_SCREEN_LINES);
  }
  return (double)circle_cycles_per_sec() / (PET_PAL_CYCLES_PER_LINE * PET_PAL_SCREEN_LINES);
}

void emux_set_color_brightness(int display_num, int value) {
  resources_set_int("CrtcColorBrightness", value);
}

void emux_set_color_contrast(int display_num, int value) {
  resources_set_int("CrtcColorContrast", value);
}

void emux_set_color_gamma(int display_num, int value) {
  resources_set_int("CrtcColorGamma", value);
}

void emux_set_color_tint(int display_num, int value) {
  resources_set_int("CrtcColorTint", value);
}

void emux_set_color_saturation(int display_num, int value) {
  resources_set_int("CrtcColorSaturation", value);
}

void emux_set_video_cache(int value) {
  resources_set_int("CrtcVideoCache", value);
}

void emux_set_hw_scale(int value) {


}

int emux_get_color_brightness(int display_num) {
  int value;
  resources_get_int("CrtcColorBrightness", &value);
  return value;
}

int emux_get_color_contrast(int display_num) {
  int value;
  resources_get_int("CrtcColorContrast", &value);
  return value;
}

int emux_get_color_gamma(int display_num) {
  int value;
  resources_get_int("CrtcColorGamma", &value);
  return value;
}

int emux_get_color_tint(int display_num) {
  int value;
  resources_get_int("CrtcColorTint", &value);
  return value;
}

int emux_get_color_saturation(int display_num) {
  int value;
  resources_get_int("CrtcColorSaturation", &value);
  return value;
}




void cartridge_freeze(void) { }

struct menu_item* emux_add_palette_options(int menu_id, struct menu_item* parent) {
  struct menu_item* palette_item =
      ui_menu_add_multiple_choice(menu_id, parent, "Color Palette");
  palette_item->num_choices = 3;
  palette_item->value = 0;
  strcpy(palette_item->choices[0], "Green");
  strcpy(palette_item->choices[1], "Amber");
  strcpy(palette_item->choices[2], "Black/White");
  return palette_item;
}

void emux_add_machine_options(struct menu_item* parent) {
  struct menu_item* model_parent = ui_menu_add_folder(parent, "Model...");
  model_folder = model_parent;
  update_model_label();
  int timing = circle_get_machine_timing();

  struct menu_item* item;

  int num_models = 12;
  static int menu_values[] = { MENU_MODEL_PET_2001, MENU_MODEL_PET_3008, MENU_MODEL_PET_3016, MENU_MODEL_PET_3032, MENU_MODEL_PET_3032B, MENU_MODEL_PET_4016, MENU_MODEL_PET_4032, MENU_MODEL_PET_4032B, MENU_MODEL_PET_8032, MENU_MODEL_PET_8096, MENU_MODEL_PET_8296, MENU_MODEL_PET_SUPERPET };
  static int id_values[] = { PETMODEL_2001, PETMODEL_3008, PETMODEL_3016, PETMODEL_3032, PETMODEL_3032B, PETMODEL_4016, PETMODEL_4032, PETMODEL_4032B, PETMODEL_8032, PETMODEL_8096, PETMODEL_8296, PETMODEL_SUPERPET };

  for (int i=0;i<num_models;i++) {
    item = ui_menu_add_button(menu_values[i], model_parent, model_labels[i]);
    item->sub_id = id_values[i];
    item->on_value_changed = menu_value_changed;
  }

  int dev = TAPEPORT_DEVICE_NONE;
  resources_get_int("TapePort1Device", &dev);
  item = ui_menu_add_toggle(MENU_PETSPEED_DONGLE, parent, "PetSpeed dongle",
                            dev == TAPEPORT_DEVICE_PETSPEED_DONGLE);
  item->on_value_changed = menu_value_changed;
}

struct menu_item* emux_add_cartridge_options(struct menu_item* root) {
  return NULL;
}


int emux_save_reu_image(const char *path) {
  (void)path;
  return -1;
}





int emux_sid_carica(const char *percorso) { (void)percorso; return -1; }
int emux_sid_brano(int passo) { (void)passo; return -1; }
int emux_sid_quanti_brani(void) { return 0; }
int emux_sid_quale_brano(void) { return 0; }

int emux_sid_foto_chiedi(int secondo, unsigned long clk0) { (void)secondo; (void)clk0; return 0; }
int emux_sid_foto_cerca(int dove) { (void)dove; return -1; }
int emux_sid_foto_torna(int secondo, unsigned long *clk0) { (void)secondo; (void)clk0; return -1; }
int emux_sid_foto_in_volo(void) { return -1; }
int emux_sid_foto_andata_male(void) { return 0; }
void emux_sid_foto_via(void) {}
void emux_sid_foto_conta(int *quante, int *dal, int *al, unsigned long *byte,
                         unsigned long *pagine) {
  *quante = 0; *dal = -1; *al = -1; *byte = 0; *pagine = 0;
}
int emux_sid_livelli(int livello[3]) { (void)livello; return 0; }
int emux_sid_voci_mute(void) { return 0; }
void emux_sid_voci_imposta(int mute) { (void)mute; }

int emux_sid_lato(int s) { (void)s; return -1; }
int emux_sid_lato_cambia(int s) { (void)s; return -1; }
void emux_sid_drive_zitti(int zitti) { (void)zitti; }
int emux_sid_drive_zitti_ora(void) { return 0; }
const char *emux_sid_chi_suona(int quale) { (void)quale; return ""; }
const char *emux_sid_velocita(void) { return ""; }
void emux_sid_ferma(void) {}
void emux_sid_lascia_la_porta(void) {}

void emux_reu_image_loaded(int size_kb) {
  (void)size_kb;
}

void emux_machine_load_settings_done(void) {

  emux_maxi_segui_tastiera();

  bmc_editor_dello_standard();
  menu_standard_modello_cambiato();
}


















































void machine_keymap_changed(int row, int col, signed long sym) {
  if (row == 0 && col == 0) {
     // Different keyboards so just be consistent and use these.
     commodore_key_sym = KEYCODE_LeftControl;
     ctrl_key_sym = KEYCODE_Tab;
     restore_key_sym = KEYCODE_PageUp;
  }
}

