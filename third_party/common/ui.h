/*
 * ui.h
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

#ifndef RASPI_UI_H_
#define RASPI_UI_H_

#include <stdint.h>

#define NUM_MENU_ROOTS 10
#define MAX_CHOICES    64
#define MAX_MENU_STR   36
#define MAX_FN_NAME    20 // only limit for new file names

#define MAX_STR_VAL_LEN 256 // should match max fn from ffconf.h
#define MAX_DSP_VAL_LEN 32  // should be below display width

// Special menu id for items that do nothing or have no action callback
#define MENU_ID_DO_NOTHING -1

typedef enum menu_item_type {
  TOGGLE,          // true/false
  CHECKBOX,        // on/off
  MULTIPLE_CHOICE, // one selection among a list of options
  BUTTON,          // an action with optional displayable value to hold
  RANGE,           // something with a min, max and step
  FOLDER,          // contains sub-items/folders
  DIVIDER,         // just a line
  TEXTFIELD,       // editable text field
  READ_ONLY_HEADING,
  READ_ONLY_DESCRIPTION,
} menu_item_type;

struct menu_item {
  // Client defined id.
  int id;

  // Menu item is visible but disabled.
  int disabled;

  // Client sub-identifier
  int sub_id;

  menu_item_type type;

  // For all
  char name[MAX_MENU_STR];



  char *nome_lungo;

  // Symbol on left edge
  int symbol;
#define UI_SIMBOLO_SPUNTA (-1)

  // 0/1 for TOGGLE or CHECKBOX, or range value for RANGE
  // index for MULTIPLE_CHOICE
  // cursor position for TEXTFIELD
  int value;

  // Maximum number of characters for TEXTFIELD
  int max_length;

  // Draw the TEXTFIELD value against the right edge of the menu.
  int textfield_right_aligned;



  int textfield_gap;

  // Render TEXTFIELD characters as asterisks.
  int textfield_masked;




  int textfield_code;



  const char *textfield_suggerimento;

  // For MULTIPLE_CHOICE
  int num_choices;
  char choices[MAX_CHOICES][MAX_MENU_STR];
  int choice_ints[MAX_CHOICES];
  int choice_disabled[MAX_CHOICES];

  // For RANGE
  int min;
  int max;
  int step;
  int ministep;
  int divisor;

  // For FOLDER
  int is_expanded;
  struct menu_item *first_child;

  // For all
  struct menu_item *next;



  int scroll_text_first_row;
  int scroll_text_end_row;

  // Always changing, not for external use.
  int render_index;

  // Scratch space for text
  char scratch[64];

  char custom_toggle_label[2][32];

  // For buttons - optional values
  // Also for TEXTFIELD, holds text
  char str_value[MAX_STR_VAL_LEN];
  char displayed_value[MAX_DSP_VAL_LEN];
  // Set to 1 for prefer displayed value over int value
  int prefer_str;


  int name_petscii;


  int menu_rows;

  // Optional menu item specific value changed function
  void (*on_value_changed)(struct menu_item *);

  // Optional mapping of button value to some other int for display
  int (*map_value_func)(int);

  // By default these are set to the full screen but can be overridden
  // when pushing a new root node to paint smaller dialogs overtop the
  // previous menu.
  int menu_width;
  int menu_height;
  int menu_left;
  int menu_top;

  void (*cursor_listener_func)(struct menu_item* parent, int);


  int (*left_right_listener_func)(struct menu_item* parent,
                                  struct menu_item* current, int right);
  int (*key_listener_func)(struct menu_item* parent,
                           struct menu_item* current, long key);

  // For menu roots only, called on menu being popped off the stack (old_root)
  // By the time this is called, the popped root has already been cleared of
  // all its children.
  void (*on_popped_off)(struct menu_item* old_root,
                        struct menu_item* new_root);
  // For menu roots only, called on the menu being made visible after a pop
  // (new_root). By the time this is called, the popped root has already been
  // cleared of all its children.
  void (*on_popped_to)(struct menu_item* old_root,
                       struct menu_item* new_root);
};

struct menu_item *ui_menu_add_toggle(int id, struct menu_item *folder,
                                     char *name, int initial_state);
struct menu_item *ui_menu_add_toggle_labels(int id, struct menu_item *folder,
                                     char *name, int initial_state,
                                     char *custom_0, char *custom_1);
struct menu_item *ui_menu_add_checkbox(int id, struct menu_item *folder,
                                       char *name, int initial_state);
struct menu_item *ui_menu_add_multiple_choice(int id, struct menu_item *folder,
                                              char *name);
struct menu_item *ui_menu_add_button(int id, struct menu_item *folder,
                                     const char *name);
struct menu_item *ui_menu_add_button_with_value(int id,
                                                struct menu_item *folder,
                                                const char *name, int int_value,
                                                const char *str_value,
                                                const char *displayed_value);
struct menu_item *ui_menu_add_range(int id, struct menu_item *folder,
                                    char *name, int min, int max, int step,
                                    int initial_value);
struct menu_item *ui_menu_add_folder(struct menu_item *folder, char *name);
struct menu_item *ui_menu_add_divider(struct menu_item *folder);
struct menu_item *ui_menu_add_read_only_heading(struct menu_item *folder,
                                                const char *name);
struct menu_item *ui_menu_add_text_field(int id, struct menu_item *folder,
                                         char *name, char *value);
struct menu_item *ui_menu_add_text_field_limit(int id, struct menu_item *folder,
                                               char *name, char *value,
                                               int max_length);

// Move ownership of all children from src onto dest
void ui_add_all(struct menu_item *src, struct menu_item *dest);

// Stubs for vice calls. Unimplemented for now.
void ui_pause_emulation(int flag);
int ui_emulation_is_paused(void);

// Begin raspi ui code
void ui_init_menu(void);

// Draws a single character with no ascii to petscii translation
void ui_draw_char_raw(const char singlechar, int x, int y, int color,
                      uint8_t *dst, int dst_pitch, int stretch);

// Draws a string with ascii to petscii translation into the provided buffer
void ui_draw_text_buf(const char *text, int x, int y, int color, uint8_t *dst,
                      int dst_pitch, int stretch);

// Draws a string with ascii to petscii translation into the menu buffer
void ui_draw_text(const char *text, int x, int y, int color);

void ui_draw_rect_buf(int x, int y, int w, int h, int color, int fill,
                      uint8_t *dst, int dst_pitch);

void ui_draw_rect(int x, int y, int w, int h, int color, int fill);

int ui_text_width(const char *text);
void ui_select_first_interactive_item(void);
void ui_render_single_frame(void);


void ui_avanza_apri(const char *testo, unsigned long misura);
void bmc_carica_avanza(unsigned long fatti, unsigned long tutti);
void ui_avanza_chiudi(void);


void ui_lavoro_mostra(const char *testo, const char *nome, unsigned long long fatti, unsigned long long tutti);
void ui_lavoro_chiudi(void);

int ui_ferma_chiesto(void);

int ui_attesa_fermata(void);

struct menu_item *ui_scelte_wrapped(const char *title, const char *txt, const char *const *voci, const int *valori, int n,
                                    void (*scelto)(struct menu_item *));

void ui_check_key(void);




void ui_set_keyboard_mapping(int mapping);
void ui_set_keyboard_layout(int layout);
int ui_get_keyboard_layout(void);

void ui_pop_all_and_toggle(void);

extern int ui_esc_chiude_tutto;

// Attach this to any OSD menu or dialog that should
// disable the osd when its popped.
void glob_osd_popped(struct menu_item *new_root,
                     struct menu_item *old_root);

void ui_make_transparent(void);



int ui_lettore_sid_tick(void);

int ui_lettore_sid_strumenti(void);

void ui_lettore_sid_da_rifare(void);
void ui_lettore_sid_menu(int aperto);
const char *ui_lettore_sid_nome(int voce);



int ui_lettore_sid_a_schermo(void);



int ui_lettore_sid_mostra(int cosa);

void ui_lettore_sid_mostra_metti(int cosa, int si);

int ui_lettore_sid_salta(int secondi);
void ui_lettore_sid_avviso(const char *testo);

extern volatile int ui_si_scrive;
void ui_lettore_sid_a_premuta(void);
void ui_lettore_sid_avviso_lungo(const char *testo);



void ui_lettore_sid_domanda(const char *testo);
int ui_lettore_sid_pausa_tick(void);
int ui_cima_conferma(int ok_id);

void ui_lettore_sid_motore(const char *testo);
int ui_lettore_sid_quanti(void);
int ui_osd_attivo(void);
void ui_render_now(int menu_stack_index);



extern int ui_value_changed_by_return(void);


extern int ui_value_before_return(void);
extern void ui_menu_fit_height(int max_rows);








void ui_error(const char *format, ...);
void ui_info(const char *format, ...);
void ui_confirm_wrapped(char *title, const char *txt, int ok_value, int ok_id);

void ui_confirm_wrapped_cancel_default(char *title, const char *txt,
                                       int ok_value, int ok_id);
void ui_error_wrapped(const char *txt);
int ui_keyboard_shift_active(void);
int ui_keyboard_ctrl_active(void);
void ui_keyboard_clear_shift(void);
void ui_menu_set_button_value_fitted(struct menu_item *item,
                                     const char *value, int indent);
void ui_confirm_wrapped_labels(char *title, const char *txt, int ok_value,
                               int ok_id, const char *ok_label,
                               const char *cancel_label);

void ui_confirm_wrapped_labels_cancel_default(char *title, const char *txt,
                                              int ok_value, int ok_id,
                                              const char *ok_label,
                                              const char *cancel_label);


extern int ui_tasto_f_mangiato;

struct menu_item *ui_pop_menu(void);

// Pass in -1,-1 for a full screen menu.
struct menu_item *ui_push_menu(int w_chars, int h_chars);

// Sets the global on value changed function. Applies to all menu items
// unless overridden by the item.
void ui_set_on_value_changed_callback(
    void (*on_value_changed)(struct menu_item *));



extern int (*ui_tasto_nella_lista)(struct menu_item *cur, char ch);


extern void (*ui_campo_scritto)(struct menu_item *cur);
extern void (*ui_dopo_i_tasti)(void);

struct menu_item *ui_menu_in_cima(void);

int ui_get_menu_mouse_enabled(void);
void ui_set_menu_mouse_enabled(int acceso);


int ui_get_browser_tail_delay(void);
int ui_set_browser_tail_delay(int ms);


int ui_get_menu_scale_percent(void);
int ui_set_menu_scale_percent(int percent);
int ui_get_menu_row_gap(void);
int ui_set_menu_row_gap(int gap);

void ui_check_key();
void ui_page_down(void);
void ui_page_up(void);
void ui_to_top(void);
void ui_to_bottom(void);
void ui_find_first(char letter);
void ui_set_cur_pos(int pos);

void ui_enable_osd(void);
void ui_disable_osd(void);
void ui_dismiss_osd_if_active(void);

void ui_set_render_current_item_only(int v);

struct menu_item* ui_find_item_by_id(struct menu_item *node, int id);


void ui_focus_item(struct menu_item *item);


void ui_open_text_field(struct menu_item *item);
struct menu_item *ui_menu_root(void);





extern int ui_memoria_finita;

extern volatile int ui_enabled;
extern int ui_showing;

void ui_handle_toggle_or_quick_func(void);
void ui_render_single_frame(void);
void ui_geometry_changed(int dpx, int dpy,
                         int fbw, int fbh,
                         int sw, int sh,
                         int dw, int dh);

// Used to ensure we process all key events before transitioning to
// the ui. Can be set to 2 from an ISR to ensure handling from key queue and
// give emulator at least one frame to process the key events we send.
// Should acquire lock around changing.
extern int ui_toggle_pending;

extern uint8_t *video_font;
extern uint16_t video_font_translate[256];
extern uint8_t *raw_video_font;

// If layer is visible right now, make the ui transparent and tell the
// ui only to render the current item. This is used to assist the user
// in making video adjustments in real time (color, hstretch,
// etc). Only takes effect while the user remains on the current menu
// item.
extern void ui_canvas_reveal_temp(int layer);

#endif
