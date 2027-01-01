/*
 * ui.c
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

#include "ui.h"

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

// RASPI includes
#include "emux_api.h"
#include "circle.h"
#include "joy.h"
#include "kbd.h"
#include "menu.h"
#include "menu_text_layout.h"
#include "font.h"
#include "menu_timing.h"
#include "ui_geometry.h"
#include "overlay.h"
#include "menu_usb.h"
#include "keycodes.h"
#include "radio_sid.h"
#include "radio_mp3.h"
#include "sid_durata.h"










































































































extern int circle_file_aperti(int stampa);

#define COLOR16(r,g,b) (((r)>>3)<<11 | ((g)>>2)<<5 | (b)>>3)

#ifdef RASPI_LITE

#define BG_COLOR 6
#define FG_COLOR 3
#define DISABLED_COLOR 11
#define READ_ONLY_DESCRIPTION_COLOR 15
#define HILITE_COLOR 2
#define BORDER_COLOR 14
#define TRANSPARENT_COLOR 16

#else

#define BG_COLOR 0
#define FG_COLOR 1
#define DISABLED_COLOR 11
#define READ_ONLY_DESCRIPTION_COLOR 15
#define HILITE_COLOR 2
#define BORDER_COLOR 3
#define TRANSPARENT_COLOR 16

#endif

uint8_t *video_font;
uint16_t video_font_translate[256];
uint8_t *raw_video_font;










#define UI_USE_COMMON_MENU_FONT 1






#define FONT_NOTDEF_INDEX 0x7F





static const char *ui_utf8_next(const char *s, uint32_t *cp) {
  const uint8_t *p = (const uint8_t *)s;
  uint8_t c = p[0];
  int n;
  int i;
  uint32_t v;
  if (c < 0x80) { *cp = c; return s + 1; }
  else if ((c & 0xE0) == 0xC0) { n = 1; v = c & 0x1F; }
  else if ((c & 0xF0) == 0xE0) { n = 2; v = c & 0x0F; }
  else if ((c & 0xF8) == 0xF0) { n = 3; v = c & 0x07; }
  else { *cp = 0xFFFD; return s + 1; }
  for (i = 1; i <= n; i++) {
    if ((p[i] & 0xC0) != 0x80) { *cp = 0xFFFD; return s + 1; }
    v = (v << 6) | (p[i] & 0x3F);
  }
  *cp = v;
  return s + n + 1;
}

// Is the UI layer enabled? (either OSD or MENU)
volatile int ui_enabled;
int ui_showing;
// Countdown to toggle menu on/off
int ui_toggle_pending;
// One of the quick functions that can be invoked by button assignments
int pending_emu_quick_func;

static int osd_active;
static int ui_commodore_down;
static int ui_transparent;
static int ui_transparent_layer; // which layer we are revealing for adjustment
static int ui_render_current_item_only;

// Stubs for vice callbacks. Unimplemented for now.
void ui_pause_emulation(int flag) {}
int ui_emulation_is_paused(void) { return 0; }

// Width and height of our text menu in characters
const int menu_width_chars = 40;
const int menu_height_chars = 25;











static int ui_menu_scale = UI_MENU_SCALE_DEFAULT;
static int ui_menu_row_gap = UI_MENU_ROW_GAP_DEFAULT;
static void ui_apply_menu_row_gap_layout(void);

int ui_get_menu_scale_percent(void) {
  return ui_menu_scale;
}

int ui_set_menu_scale_percent(int percent) {
  if (!ui_menu_scale_is_valid(percent)) {
    return 0;
  }
  ui_menu_scale = percent;
  circle_set_scale_fbl(FB_LAYER_UI, percent);
  if (ui_showing) {
    circle_hide_fbl(FB_LAYER_UI);
    ui_showing = 0;
  }
  return 1;
}

int ui_get_menu_row_gap(void) {
  return ui_menu_row_gap;
}

int ui_set_menu_row_gap(int gap) {
  if (!ui_menu_row_gap_is_valid(gap)) {
    return 0;
  }
  if (gap != ui_menu_row_gap) {
    ui_menu_row_gap = gap;
    ui_apply_menu_row_gap_layout();
  }
  return 1;
}


static int ui_menu_altezza(int righe) {
  int h = ui_menu_height_for_rows(righe, ui_menu_row_gap);
  if (h <= 0 || h > menu_height_chars * UI_MENU_GLYPH_HEIGHT) {
    h = menu_height_chars * UI_MENU_GLYPH_HEIGHT;
  }
  return h;
}

// Stack of menu screens
static int current_menu = -1;
struct menu_item menu_roots[NUM_MENU_ROOTS];

// Where is our cursor in the menu?
static int menu_cursor[NUM_MENU_ROOTS];
struct menu_item *menu_cursor_item[NUM_MENU_ROOTS];

// Sliding window marking start and stop of what we're showing.
static int menu_window_top[NUM_MENU_ROOTS];
static int menu_window_bottom[NUM_MENU_ROOTS];

// The index of the last item + 1. Can't set cursor to this or higher.
static int max_index[NUM_MENU_ROOTS];

#define PENDING_UI_KEY_SIZE 64
#define PENDING_UI_KEY_MASK (PENDING_UI_KEY_SIZE - 1)
static int pending_ui_key_head = 0;
static int pending_ui_key_tail = 0;
static long pending_ui_key[PENDING_UI_KEY_SIZE];
static int pending_ui_key_pressed[PENDING_UI_KEY_SIZE];

// Global callback for events that happen on menu items
void (*on_value_changed)(struct menu_item *) = NULL;




int (*ui_tasto_nella_lista)(struct menu_item *cur, char ch) = NULL;







void (*ui_campo_scritto)(struct menu_item *cur) = NULL;
void (*ui_dopo_i_tasti)(void) = NULL;











#define UI_MOUSE_CODA 32U
#define UI_MOUSE_SINISTRO 1U
#define UI_MOUSE_DESTRO 2U
#define UI_MOUSE_CENTRALE 4U
#define UI_MOUSE_ZONA_MORTA 12
#define UI_MOUSE_PASSO_TRASCINA 16
#define UI_MOUSE_MAX_PASSI 4
#define UI_MOUSE_SOMMA_MAX 10000
struct ui_mouse_evento {
  unsigned tasti;
  int dx;
  int dy;
  int rotella;
};
static unsigned ui_mouse_testa;
static unsigned ui_mouse_coda_fine;
static struct ui_mouse_evento ui_mouse_eventi[UI_MOUSE_CODA];
static volatile int ui_mouse_acceso = 1;
static int ui_mouse_sessione;
static int ui_mouse_visto;
static int ui_mouse_x;
static int ui_mouse_y;
static unsigned ui_mouse_tasti;
static struct menu_item *ui_mouse_trascina;
static int ui_mouse_trascina_asse;
static int ui_mouse_trascina_dx;
static int ui_mouse_trascina_dy;
static int ui_mouse_trascina_resto;

static int ui_mouse_al_menu;
static unsigned ui_mouse_ignorati;
static void ui_mouse_sessione_apri(void);
static void ui_mouse_sessione_chiudi(void);
static void ui_mouse_freccia(void);





// Key presses turn into these. Some actions are repeatable and
// the frequency at which they are executed can accelerate the
// longer they are enabled. Key releases will cancel the repeat.
#define ACTION_None 0
#define ACTION_Up 1
#define ACTION_Down 2
#define ACTION_Left 3
#define ACTION_Right 4
#define ACTION_Return 5
#define ACTION_Escape 6
#define ACTION_Exit 7
#define ACTION_MiniLeft 8
#define ACTION_MiniRight 9

#define ACTION_BloccoSu 10
#define ACTION_BloccoGiu 11


















#define INITIAL_ACTION_DELAY 15
#define INITIAL_ACTION_REPEAT_DELAY 4
#define ACTION_REPEAT_MINIMO 1


// State variables managing hold and repeat behavior of menu
// actions.  Frequency of repeat will increase as time goes
// on.
static int ui_key_action;
static long ui_key_ticks;
static long ui_key_ticks_next;
static int ui_key_ticks_repeats;
static int ui_key_ticks_repeats_next;

static void ui_action(long action);





static int ui_keyboard_mapping = KEYBOARD_MAPPING_SYM;
static int ui_keyboard_layout = MENU_TEXT_LAYOUT_US;

void ui_set_keyboard_mapping(int mapping) {
  ui_keyboard_mapping = mapping;
}



int ui_get_keyboard_layout(void) {
  return ui_keyboard_layout;
}

void ui_set_keyboard_layout(int layout) {
  ui_keyboard_layout = layout;
}
static void ui_action_corpo(long action);




static long ui_azione_in_corso = ACTION_None;

int ui_value_changed_by_return(void) {
  return ui_azione_in_corso == ACTION_Return;
}





static int ui_valore_prima_invio = 0;

int ui_value_before_return(void) {
  return ui_valore_prima_invio;
}

static int keyboard_shift = 0;















static int ui_alt = 0;



static int ui_ctrl = 0;

static uint8_t* ui_fb;
static int ui_fb_pitch;
static int ui_fb_w;
static int ui_fb_h;

void ui_init_menu(void) {
  int i;

  assert(emux_machine_class != BMC64_MACHINE_CLASS_UNKNOWN);

  ui_enabled = 0;
  ui_showing = 0;
  current_menu = -1;

  // Init menu roots
  for (i = 0; i < NUM_MENU_ROOTS; i++) {
    memset(&menu_roots[i], 0, sizeof(struct menu_item));
    menu_roots[i].type = FOLDER;
    menu_roots[i].is_expanded = 1;
    menu_roots[i].name[0] = '\0';
  }

  // Root menu is never popped
  struct menu_item *root = ui_push_menu(-2, -2);

  // This also loads our custom settings file. It's safe to have settings
  // here that our videoarch code needs since this is called before any
  // canvases are created.
  build_menu(root);
  passo_nota("menu costruito");


  {
    extern void menu_c64u_memoria_come_sul_c64u(void);
    extern void menu_c64u_una_cartella(void);
    menu_c64u_memoria_come_sul_c64u();
    menu_c64u_una_cartella();
  }

  ui_key_action = ACTION_None;
  ui_key_ticks = 0;
  ui_key_ticks_next = 0;
  ui_key_ticks_repeats = 0;
  ui_key_ticks_repeats_next = 0;
}


static uint8_t ui_spunta[8] = {0x01, 0x03, 0x06, 0x8C, 0xD8, 0x70, 0x20, 0x00};

// Draw a single character at x,y coords into the offscreen area.


static void ui_draw_char(uint32_t c, int pos_x, int pos_y, int color,
                         uint8_t *dst, int dst_pitch, int stretch,
                         int translate) {
  int x, y, s;
  uint8_t fontchar;
  uint8_t *font_pos;
  uint8_t *draw_pos;

  // Destination is our ui frame buffer if not specified.
  if (dst == NULL) {
    dst_pitch = ui_fb_pitch;
    dst = ui_fb;

    // Don't draw out of bounds
    if (pos_y < 0 || pos_y > ui_fb_h - 8*stretch) {
      return;
    }
    if (pos_x < 0 || pos_x > ui_fb_w - 8*stretch) {
      return;
    }
  }

  if (translate) {
#if UI_USE_COMMON_MENU_FONT


     uint32_t gi = (c <= 0xFF) ? c : (uint32_t)FONT_NOTDEF_INDEX;
     font_pos = c == 0x2713 ? ui_spunta : &(((uint8_t *)font8x8_basic)[8 * gi]);
#else


     font_pos = &(video_font[video_font_translate[c & 0xff]]);
#endif
  } else {
     font_pos = &(raw_video_font[(c & 0xff) * 8]);
  }
  draw_pos = &(dst[pos_x + pos_y * dst_pitch]);

  for (y = 0; y < 8*stretch; ++y) {
    fontchar = *font_pos;
    for (x = 0; x < 8; ++x) {
      if (fontchar & (0x80 >> x)) {
        for (s = 0; s < stretch; s++) {
           draw_pos[x*stretch+s] = color;
        }
      }
    }
    if (y % stretch == stretch-1) ++font_pos;
    draw_pos += dst_pitch;
  }
}

// Draw a string of text at location x,y. Does not word wrap.

void ui_draw_text_buf(const char *text, int x, int y, int color, uint8_t *dst,
                      int dst_pitch, int stretch) {
  int x2 = x;
  const char *p = text;
  uint32_t cp;
  while (*p) {
    if (*p == '\n') {
      y = y + 8*stretch;
      x2 = x;
      p++;
      continue;
    }
    p = ui_utf8_next(p, &cp);
    ui_draw_char(cp, x2, y, color, dst, dst_pitch, stretch, 1);
    x2 = x2 + 8*stretch;
  }
}

// No font translation from ascii to petscii
void ui_draw_char_raw(const char singlechar, int x, int y, int color,
                      uint8_t *dst, int dst_pitch, int stretch) {
   ui_draw_char((uint8_t)singlechar, x, y, color, dst, dst_pitch, stretch, 0);
}








static uint8_t ui_petscii_codice_schermo(uint8_t code, int reverse_mode) {
  uint8_t rev = (uint8_t)(reverse_mode ? 0x80 : 0x00);

  if (code >= 0x40 && code <= 0x5f) {
    return (uint8_t)((code - 0x40) | rev);
  } else if (code >= 0x60 && code <= 0x7f) {
    return (uint8_t)((code - 0x20) | rev);
  } else if (code >= 0xa0 && code <= 0xbf) {
    return (uint8_t)((code - 0x40) | rev);
  } else if (code >= 0xc0 && code <= 0xfe) {
    return (uint8_t)((code - 0x80) | rev);
  } else if (code == 0xff) {
    return (uint8_t)(0x5e | rev);
  }
  return (uint8_t)(code | rev);
}

static uint8_t ui_petscii_a_schermo(uint8_t c) {
  if (c < 0x20U) {
    return (uint8_t)(c | 0x80U);
  }
  if (c >= 0x80U && c < 0xa0U) {
    return ui_petscii_codice_schermo((uint8_t)(c - 0x20U), 1);
  }
  return ui_petscii_codice_schermo(c, 0);
}

static void ui_draw_text_petscii(const char *text, int x, int y, int color) {
  const unsigned char *p = (const unsigned char *)text;
  int x2 = x;
  while (*p) {
    ui_draw_char(ui_petscii_a_schermo(*p), x2, y, color, NULL, 0, 1, 0);
    x2 += 8;
    p++;
  }
}

void ui_draw_text(const char *text, int x, int y, int color) {
  ui_draw_text_buf(text, x, y, color, NULL, 0, 1);
}

// Draw a rectangle at x/y of given w/h into the offscreen area
void ui_draw_rect_buf(int x, int y, int w, int h, int color, int fill,
                      uint8_t *dst, int dst_pitch) {
  int xx, yy;
  const int x2 = x + w, y2 = y + h;
  int da_x = x, da_y = y, a_x = x2, a_y = y2;

  // Destination is ui frame buffer if not specified.
  if (dst == NULL) {
    dst_pitch = ui_fb_pitch;
    dst = ui_fb;


    da_x = x < 0 ? 0 : x;
    da_y = y < 0 ? 0 : y;
    a_x = x2 > ui_fb_w ? ui_fb_w : x2;
    a_y = y2 > ui_fb_h ? ui_fb_h : y2;
  }

  if (dst == NULL) {
    return;
  }
  for (yy = da_y; yy < a_y; yy++) {
    for (xx = da_x; xx < a_x; xx++) {
      if (fill | (yy == y || yy == (y2 - 1) || (xx == x) || xx == (x2 - 1))) {
        dst[xx + yy * dst_pitch] = color;
      }
    }
  }
}

void ui_draw_rect(int x, int y, int w, int h, int color, int fill) {
  ui_draw_rect_buf(x, y, w, h, color, fill, NULL, 0);
}






int ui_text_width(const char *text) {
  int n = 0;
  const char *p = text;
  uint32_t cp;
  while (*p) { p = ui_utf8_next(p, &cp); n++; }
  return 8 * n;
}

static void do_on_value_changed(struct menu_item *item) {








  int lascia_traccia = (item != NULL) && (item->type != RANGE)
                       && (item->type != TEXTFIELD);
  char nome[48];

  if (lascia_traccia) {
    snprintf(nome, sizeof(nome), "la voce di menu '%.30s'",
             item->name ? item->name : "?");
    passo_prima(nome);
  }
  if (item->on_value_changed) {
    item->on_value_changed(menu_cursor_item[current_menu]);
  } else if (on_value_changed) {
    on_value_changed(menu_cursor_item[current_menu]);
  }
  if (lascia_traccia) {
    passo_fatto(nome);
  }
}



static struct menu_item *ui_campo_toccato;








static struct menu_item *ui_campo_aperto;
static char ui_campo_prima[MAX_STR_VAL_LEN];
static int ui_campo_prima_coperto;
static struct menu_item *ui_campo_avvisa;
static unsigned long ui_campo_avvisa_da;
#define UI_CAMPO_AVVISO_US 1500000UL
static int ui_tasti_scritti;
static int ui_campo_lascia(struct menu_item *cur);

static int ui_campo_si_scrive(const struct menu_item *v) {
  return v != NULL && v->type == TEXTFIELD &&
         (current_menu > 0 || v == ui_campo_aperto);
}

volatile int ui_si_scrive = 0;
static int ui_campo_disegnato;

static void ui_campo_apri(struct menu_item *v) {
  snprintf(ui_campo_prima, sizeof(ui_campo_prima), "%s", v->str_value);
  ui_campo_prima_coperto = v->textfield_masked;
  v->value = strlen(v->str_value);
  ui_campo_aperto = v;
  ui_si_scrive = 1;
  ui_campo_toccato = NULL;
  ui_campo_avvisa = NULL;
}

static void ui_campo_chiudi(int rimetti) {
  struct menu_item *v = ui_campo_aperto;
  if (v == NULL) {
    return;
  }
  ui_campo_aperto = NULL;
  if (rimetti) {
    snprintf(v->str_value, sizeof(v->str_value), "%s", ui_campo_prima);
    v->textfield_masked = ui_campo_prima_coperto;
    ui_campo_toccato = NULL;
  }
  v->value = strlen(v->str_value);
}



void ui_open_text_field(struct menu_item *item) {
  if (item != NULL && item->type == TEXTFIELD && !item->disabled &&
      item == menu_cursor_item[current_menu]) {
    ui_campo_apri(item);
  }
}






static int ui_tasto_doppio(long key) {
  return key == KEYCODE_BackQuote ? 1 : key == KEYCODE_Space ? 2 : 0;
}

static void ui_type_char(char ch) {
  struct menu_item *cur = menu_cursor_item[current_menu];
  if (cur == NULL) {
    return;
  }
  if (cur->type == TEXTFIELD) {
    if (!ui_campo_si_scrive(cur)) {
      ui_campo_avvisa = cur;
      ui_campo_avvisa_da = circle_get_ticks();
      return;
    }
    ui_campo_toccato = cur;







    if (cur->textfield_masked) {
      cur->textfield_masked = 0;
      cur->str_value[0] = '\0';
      cur->value = 0;
      if (ch == '\b') {
        return;
      }
    }









    if (cur->textfield_code) {
      if (ch == '\b') {
        cur->str_value[0] = '\0';
        cur->value = 0;
        return;
      }
      if (ch >= 'a' && ch <= 'z') {
        ch = (char)(ch - 'a' + 'A');
      }
      if (strlen(cur->str_value) >= cur->max_length) {
        cur->str_value[0] = '\0';
        cur->value = 0;
      }
    }
    if (ch == '\b') {
      if (cur->value <= 0) {

        if (ui_tasto_nella_lista != NULL) {
          (void)ui_tasto_nella_lista(cur, ch);
        }
        return;
      }
      char *str = cur->str_value;
      int prima = cur->value - 1;
      while (prima > 0 && ((unsigned char)str[prima] & 0xC0) == 0x80) {
        prima--;
      }
      memmove(str + prima, str + cur->value,
              (strlen(str) - cur->value + 1) * sizeof(char));
      cur->value = prima;
      if (ui_campo_scritto != NULL) {
        ui_campo_scritto(cur);
      }
    } else {
      if (strlen(cur->str_value) >= cur->max_length)
        return;

      char *str = cur->str_value;
      memmove(str + cur->value + 1, str + cur->value,
              (strlen(str) - cur->value + 1) * sizeof(char));
      str[cur->value] = ch;
      cur->value++;
      if (cur->textfield_code && strlen(str) == cur->max_length) {
        ui_campo_chiudi(0);
        do_on_value_changed(cur);
      }
      if (ui_campo_scritto != NULL) {
        ui_campo_scritto(cur);
      }
    }
  } else {




    if (ui_tasto_nella_lista != NULL && ui_tasto_nella_lista(cur, ch)) {
      return;
    }
    ui_find_first(ch);
  }
}









static void ui_stato_normale(void) {
  ui_transparent = 0;
  ui_transparent_layer = -1;
  ui_render_current_item_only = 0;
}




static void ui_action_tasto(long action) {
  if (action == ACTION_BloccoSu) {
    ui_page_up();
  } else if (action == ACTION_BloccoGiu) {
    ui_page_down();
  } else {
    ui_action(action);
  }
}







static int ui_browser_tail_delay = 250;
static int invio_giu;
static int invio_consumato;
static int invio_riparte;
static struct menu_item *invio_voce;
static unsigned long invio_da;
static int lettere_utf8(const char *s);

static int invio_voce_lunga(struct menu_item *v) {
  return v != NULL && !v->disabled && v->nome_lungo != NULL &&
         lettere_utf8(v->nome_lungo) > MAX_MENU_STR - 1;
}

static void ui_invio_giu(long key) {
  if (key != KEYCODE_Return || ui_browser_tail_delay <= 0 || invio_giu) {
    return;
  }
  if (!invio_voce_lunga(menu_cursor_item[current_menu])) {
    return;
  }
  invio_giu = 1;
  invio_consumato = 0;
  invio_voce = menu_cursor_item[current_menu];
  invio_da = circle_get_ticks();
}



static int ui_invio_su(long key) {
  int mangiato;
  if (key != KEYCODE_Return || !invio_giu) {
    return 0;
  }
  mangiato = invio_consumato || invio_voce != menu_cursor_item[current_menu] ||
             (circle_get_ticks() - invio_da) >=
                 (unsigned long)ui_browser_tail_delay * 1000UL;
  invio_giu = 0;
  invio_voce = NULL;
  if (mangiato) {
    invio_riparte = 1;
  }
  return mangiato;
}


static void ui_invio_reset(void) {
  invio_voce = NULL;
  if (invio_giu) {
    invio_consumato = 1;
  }
}

int ui_get_browser_tail_delay(void) {
  return ui_browser_tail_delay;
}

int ui_set_browser_tail_delay(int ms) {
  if (ms != 0 && ms != 100 && ms != 250 && ms != 500 && ms != 750 &&
      ms != 1000) {
    return 0;
  }
  ui_browser_tail_delay = ms;
  ui_invio_reset();
  return 1;
}



#define TASTI_BUTTATI 8
static long tasti_buttati[TASTI_BUTTATI];
static int tasti_buttati_n = 0;

static int tasto_buttato_togli(long key) {
  int i;
  for (i = 0; i < tasti_buttati_n; i++) {
    if (tasti_buttati[i] == key) {
      tasti_buttati[i] = tasti_buttati[--tasti_buttati_n];
      return 1;
    }
  }
  return 0;
}

static void tasto_buttato_segna(long key) {
  tasto_buttato_togli(key);
  if (tasti_buttati_n < TASTI_BUTTATI) {
    tasti_buttati[tasti_buttati_n++] = key;
  }
}

// Happens on main loop.
static void ui_key_pressed(long key) {
  tasto_buttato_togli(key);
  ui_invio_giu(key);
  // Anything other than left/right will reset transparency
  // and render current item only flags. They are applicable
  // only while the user is on the item they were triggered
  // for.
  if (key != KEYCODE_Left && key != KEYCODE_Right) {
    ui_stato_normale();
  }

  if (key == commodore_key_sym) {
     ui_commodore_down = 1;
     return;
  }



  if (menu_roots[current_menu].key_listener_func != NULL &&
      menu_roots[current_menu].key_listener_func(
          &menu_roots[current_menu], menu_cursor_item[current_menu], key)) {
    return;
  }









  int shift_eff = keyboard_shift || emu_get_keyboard_shiftlock();

  if (menu_cursor_item[current_menu] != NULL &&
      menu_cursor_item[current_menu]->type == TEXTFIELD) {



    if (ui_alt & 2) {
      char gr = menu_text_layout_altgr_to_char(key, shift_eff,
                                               ui_keyboard_mapping,
                                               ui_keyboard_layout);
      if (gr != '\0') {
        if (ui_campo_si_scrive(menu_cursor_item[current_menu])) {
          ui_tasti_scritti |= ui_tasto_doppio(key);
        }
        ui_type_char(gr);
        return;
      }
      if (key >= KEYCODE_a && key <= KEYCODE_0 &&
          (ui_keyboard_layout == MENU_TEXT_LAYOUT_IT ||
           ui_keyboard_layout == MENU_TEXT_LAYOUT_DE ||
           ui_keyboard_layout == MENU_TEXT_LAYOUT_ES)) {
        return;
      }
    }
    char ch = menu_text_layout_key_to_char(key, shift_eff,
                                           ui_keyboard_mapping,
                                           ui_keyboard_layout);
    if (ch != '\0') {
      if (ui_campo_si_scrive(menu_cursor_item[current_menu])) {
        ui_tasti_scritti |= ui_tasto_doppio(key);
      }
      ui_type_char(ch);
      return;
    }
  }

  switch (key) {
  case KEYCODE_Up:
  case KEYCODE_Down:
  case KEYCODE_Left:
  case KEYCODE_Right:
  case KEYCODE_Comma:
  case KEYCODE_Period:
    switch (key) {
      case KEYCODE_Up:
        ui_key_action = ui_alt ? ACTION_BloccoSu : ACTION_Up; break;
      case KEYCODE_Down:
        ui_key_action = ui_alt ? ACTION_BloccoGiu : ACTION_Down; break;
      case KEYCODE_Left:
        ui_key_action = ACTION_Left; break;
      case KEYCODE_Right:
        ui_key_action = ACTION_Right; break;
      case KEYCODE_Comma:
        ui_key_action = ACTION_MiniLeft; break;
      case KEYCODE_Period:
        ui_key_action = ACTION_MiniRight; break;
      default:
        return;
    }
    ui_key_ticks = INITIAL_ACTION_DELAY;
    ui_key_ticks_next = INITIAL_ACTION_REPEAT_DELAY;
    ui_key_ticks_repeats = 0;
    ui_key_ticks_repeats_next = 8;
    ui_action_tasto(ui_key_action);
    return;
  case KEYCODE_Escape:
    return;
  case KEYCODE_LeftShift:
    keyboard_shift |= 1;
    return;
  case KEYCODE_RightShift:
    keyboard_shift |= 2;
    return;
  case KEYCODE_LeftAlt:
    ui_alt |= 1;
    return;
  case KEYCODE_RightAlt:
    ui_alt |= 2;
    return;
  case KEYCODE_LeftControl:
    ui_ctrl |= 1;
    return;
  case KEYCODE_RightControl:
    ui_ctrl |= 2;
    return;
  }

  if (key >= KEYCODE_a && key <= KEYCODE_z) {
    char ch;
    if (shift_eff)
      ch = 'A' + key - KEYCODE_a;
    else
      ch = 'a' + key - KEYCODE_a;
    ui_type_char(ch);
  } else if (key == KEYCODE_Backspace) {
    ui_type_char('\b');
  } else {



    char ch = menu_text_layout_key_to_char(key, shift_eff,
                                           ui_keyboard_mapping,
                                           ui_keyboard_layout);
    if (ch != '\0') {
      ui_type_char(ch);
    }
  }
}




int ui_tasto_f_mangiato = 0;

// Happens on main loop. Process a key release for the ui.
static void ui_key_released(long key) {
  if (tasto_buttato_togli(key)) {
    return;
  }

  if (ui_tasto_f_mangiato && (key == KEYCODE_F1 || key == KEYCODE_F7 || key == KEYCODE_F3)) {
    ui_tasto_f_mangiato = 0;
    return;
  }
  if (ui_invio_su(key)) {
    return;
  }
  if (ui_tasti_scritti & ui_tasto_doppio(key)) {
    ui_tasti_scritti &= ~ui_tasto_doppio(key);
    return;
  }
  if (key == commodore_key_sym) {
    ui_commodore_down = 0;
    return;
  }

  switch (key) {
  case KEYCODE_Up:
  case KEYCODE_Down:
  case KEYCODE_Left:
  case KEYCODE_Right:
  case KEYCODE_Comma:
  case KEYCODE_Period:
    ui_key_action = ACTION_None;
    return;
  case KEYCODE_Return:
    ui_action(ACTION_Return);
    return;
  case KEYCODE_Space:


    menu_quick_access_try_assign(menu_cursor_item[current_menu]);
    return;
  case KEYCODE_Escape:
  case KEYCODE_BackQuote:
    ui_action(ACTION_Escape);
    return;
  case KEYCODE_F12:
    ui_action(ACTION_Exit);
    return;
  // Since FX keys are also used for hotkeys,
  // best not to perform these ui functions if
  // the cntrl key is down. It may trigger a
  // hotkey function and we don't want these
  // to happen as well.
  case KEYCODE_Home:
  case KEYCODE_F1:
    if (!ui_commodore_down) ui_to_top();
    return;
  case KEYCODE_End:
  case KEYCODE_F7:
    if (!ui_commodore_down) ui_to_bottom();
    return;
  case KEYCODE_PageUp:
  case KEYCODE_F3:
    if (!ui_commodore_down) ui_page_up();
    return;
  case KEYCODE_PageDown:
  case KEYCODE_F5:
    if (!ui_commodore_down) ui_page_down();
    return;
  case KEYCODE_LeftShift:
    keyboard_shift &= ~1;
    return;
  case KEYCODE_RightShift:
    keyboard_shift &= ~2;
    return;
  case KEYCODE_LeftAlt:
    ui_alt &= ~1;
    return;
  case KEYCODE_RightAlt:
    ui_alt &= ~2;
    return;
  case KEYCODE_LeftControl:
    ui_ctrl &= ~1;
    return;
  case KEYCODE_RightControl:
    ui_ctrl &= ~2;
    return;
  }
}

// Do the next ui action based on key pressed and timeout
static void ui_action_frame() {
  if (ui_key_action != ACTION_None) {
    ui_key_ticks--;
    // When key ticks hits zero, repeat the action.
    if (ui_key_ticks == 0) {
      ui_action_tasto(ui_key_action);



      // Set new ticks
      ui_key_ticks = ui_key_ticks_next;
      // Keep track of how many repeats
      ui_key_ticks_repeats++;
      if (ui_key_ticks_repeats >= ui_key_ticks_repeats_next) {
        ui_key_ticks_repeats_next *= 4;
        ui_key_ticks_next /= 2;

        if (ui_key_ticks_next < ACTION_REPEAT_MINIMO)
          ui_key_ticks_next = ACTION_REPEAT_MINIMO;
      }
    }
  }
}







#define AVANZA_PASSI 32
#define AVANZA_COLONNE (AVANZA_PASSI + 2)
#define AVANZA_OGNI_US 40000UL
static struct {
  int aperta, livello, passo;
  unsigned long misura, da;
} avanza;



static void barra_presenta(int livello, int passo) {
  const struct menu_item *root = &menu_roots[livello];
  int i, y;

  if (ui_fb == NULL) {
    return;
  }
  if (osd_active) {
    ui_render_now(-1);
  } else {
    memset(ui_fb, TRANSPARENT_COLOR, ui_fb_h * ui_fb_pitch);
    for (i = 0; i <= current_menu; i++) {
      ui_render_now(i);
    }
  }
  y = root->menu_top + ui_menu_row_pitch(ui_menu_row_gap);
  ui_draw_rect(root->menu_left, y, root->menu_width, 8, BG_COLOR, 1);
  if (passo > 0) {
    ui_draw_rect(root->menu_left + 8, y, passo * 8, 8, FG_COLOR, 1);
  }
  circle_present_fbl(FB_LAYER_MASK(FB_LAYER_UI), 1 /* sync */);
  circle_yield();
}

static void avanza_presenta(void) {
  barra_presenta(avanza.livello, avanza.passo);
  avanza.da = circle_get_ticks();
}

void ui_avanza_apri(const char *testo, unsigned long misura) {
  struct menu_item *root = ui_push_menu(AVANZA_COLONNE, 2);
  char riga[MAX_MENU_STR];
  const int vuoto = (AVANZA_COLONNE - (int)strlen(testo)) / 2 - 1;

  snprintf(riga, sizeof(riga), "%*s%s", vuoto > 0 ? vuoto : 0, "", testo);
  ui_menu_add_read_only_heading(root, riga);
  ui_menu_add_read_only_heading(root, "");
  menu_cursor[current_menu] = 1;
  avanza.livello = current_menu;
  avanza.passo = 0;
  avanza.misura = misura;
  avanza.aperta = 1;
  avanza_presenta();
}

void bmc_carica_avanza(unsigned long fatti, unsigned long tutti) {
  int passo;

  if (!avanza.aperta || tutti == 0 || tutti != avanza.misura) {
    return;
  }
  passo = fatti >= tutti ? AVANZA_PASSI : (int)((unsigned long long)fatti * AVANZA_PASSI / tutti);
  if (passo <= avanza.passo) {
    return;
  }
  avanza.passo = passo;
  if (passo == AVANZA_PASSI || circle_get_ticks() - avanza.da >= AVANZA_OGNI_US) {
    avanza_presenta();
  }
}

void ui_avanza_chiudi(void) {
  if (avanza.aperta) {
    avanza.aperta = 0;
    if (current_menu == avanza.livello) {
      ui_pop_menu();
    }
  }
}




#define LAVORO_OGNI_US 200000UL
static struct {
  int livello;
  unsigned long da;
  struct menu_item *riga, *nome;
} lavoro;

void ui_lavoro_mostra(const char *testo, const char *nome, unsigned long long fatti, unsigned long long tutti) {
  const unsigned long ora = circle_get_ticks();
  int k;

  if (lavoro.livello == 0) {
    struct menu_item *root = ui_push_menu(AVANZA_COLONNE, 3);
    if (root == NULL) {
      return;
    }
    lavoro.riga = ui_menu_add_read_only_heading(root, "");
    ui_menu_add_read_only_heading(root, "");
    lavoro.nome = ui_menu_add_read_only_heading(root, "");
    menu_cursor[current_menu] = 1;
    lavoro.livello = current_menu;
  } else if (ora - lavoro.da < LAVORO_OGNI_US) {
    return;
  }
  if (lavoro.riga == NULL || lavoro.nome == NULL) {
    return;
  }
  snprintf(lavoro.riga->name, sizeof(lavoro.riga->name), "%-22.22s ESC: stop", testo);
  for (k = 0; nome[k] != '\0' && (k < AVANZA_PASSI || ((unsigned char)nome[k] & 0xC0) == 0x80); k++) {
  }
  snprintf(lavoro.nome->name, sizeof(lavoro.nome->name), "%.*s", k, nome);
  barra_presenta(lavoro.livello, tutti == 0 ? 0 : fatti >= tutti ? AVANZA_PASSI : (int)(fatti * AVANZA_PASSI / tutti));
  lavoro.da = circle_get_ticks();
}

void ui_lavoro_chiudi(void) {
  if (lavoro.livello != 0) {
    if (current_menu == lavoro.livello) {
      ui_pop_menu();
    }
    memset(&lavoro, 0, sizeof(lavoro));
  }
}



int ui_ferma_chiesto(void) {
  int chiesto = 0;
  int da, a;

  circle_lock_acquire();
  a = pending_ui_key_head;
  for (da = pending_ui_key_head; da != pending_ui_key_tail; da++) {
    const int i = da & PENDING_UI_KEY_MASK;
    if (pending_ui_key_pressed[i]) {
      chiesto |= pending_ui_key[i] == KEYCODE_Escape;
      tasto_buttato_segna(pending_ui_key[i]);
    } else if (!tasto_buttato_togli(pending_ui_key[i])) {
      pending_ui_key[a & PENDING_UI_KEY_MASK] = pending_ui_key[i];
      pending_ui_key_pressed[a & PENDING_UI_KEY_MASK] = 0;
      a++;
    }
  }
  pending_ui_key_tail = a;
  circle_lock_release();
  return chiesto;
}

void ui_render_single_frame() {
  menu_update_network_status();
  menu_update_temperatura();
  menu_usb_capture_refresh();




  if (ui_fb == NULL) {
    return;
  }

  // Start with transparent
  memset(ui_fb, TRANSPARENT_COLOR, ui_fb_h * ui_fb_pitch);

  ui_campo_disegnato = 0;
  for (int msi=0;msi<=current_menu;msi++) {
     ui_render_now(msi);
  }

  ui_si_scrive = ui_enabled && ui_campo_disegnato;
  ui_mouse_freccia();



  {
    uint32_t ready_mask = FB_LAYER_MASK(FB_LAYER_UI);
    if (overlay_dirty) {
      ready_mask |= FB_LAYER_MASK(FB_LAYER_STATUS);
      overlay_dirty = 0;
    }
    circle_present_fbl(ready_mask, 1 /* sync */);
  }
  circle_yield();
}










#define LET_SEG_MAX 20
#define LET_NERO 0
#define LET_BIANCO 1
#define LET_GRIGIO 15
#define LET_GRIGIO_SCURO 11
#define LET_VERDE 40
#define LET_VERDE_SPENTO 41
#define LET_GIALLO 42
#define LET_GIALLO_SPENTO 43
#define LET_ROSSO 44
#define LET_ROSSO_SPENTO 45
#define LET_PICCO 46

static int lettore_mostrato = 0;


extern struct menu_item *volume_item;
static int let_volume_scritto = -1;
#define LET_VOL_LARGO 6






extern volatile unsigned menu_tasti_volume;
static unsigned let_volume_tasti = 0;
static int let_volume_visibile = 0;
static unsigned long let_volume_da = 0;
#define LET_VOL_US 1000000UL





static char let_motore[24];
static int let_motore_visibile = 0;




#define LET_MOTORE_QUADRI 50
static int let_motore_quadri = 0;




static int lettore_vic_spento = 0;

static void lettore_spegne_vic(void) {
  if (!lettore_vic_spento) {
    lettore_vic_spento = 1;
    vic_enabled = 0;
  }
}

static void lettore_rimette_vic(void) {
  if (lettore_vic_spento) {
    lettore_vic_spento = 0;
    vic_enabled = 1;
  }
}
static int lettore_sid = 0;
static int lettore_brano = -1;




static int lettore_acceso[EMUX_SID_VOCI];
static int lettore_picco[EMUX_SID_VOCI];
static int lettore_picco_tempo[EMUX_SID_VOCI];


static int lettore_livelli[EMUX_SID_VOCI];
static int lettore_livelli_c = 0;



static char lettore_etichetta[EMUX_SID_MAX][16];
static const char *lettore_modelli[EMUX_SID_MAX];






static unsigned long let_clk0;
static int let_secondi_scritti = -1;
static int let_seg, let_seg_passo, let_seg_h, let_y_basso;
static int let_x0, let_col, let_gap, let_gap_sid;


static int let_due_righe;

static int let_vol_y;


static int let_ax, let_ay, let_aw, let_ah;





static int let_mostra_vu = 1;
static int let_mostra_tempo = 1;
static int let_mostra_info = 1;
static int let_ridisegna = 0;


static char let_avviso[32];
static int let_avviso_visibile = 0;
static unsigned long let_avviso_da = 0;
#define LET_AVVISO_US 1000000UL
static unsigned long let_avviso_us = LET_AVVISO_US;






static char let_domanda[40];
static int let_domanda_visibile = 0;


#define LET_A_US 20000000UL
#define LET_A_TESTO "A: KEYS"
#define LET_A_LUNGA ((int)sizeof(LET_A_TESTO) * 8 - 8)
static int let_a = 0;
static unsigned long let_a_da = 0;

static int lettore_dice_la_a(void) {
  if (let_a == 0) {
    let_a = 1;
    let_a_da = circle_get_ticks();
  }
  return let_a == 1;
}

static void lettore_la_a_scade(void) {
  if (let_a == 1 && circle_get_ticks() - let_a_da >= LET_A_US) {
    let_a = 2;
    let_ridisegna = 1;
  }
}

void ui_lettore_sid_a_premuta(void) {
  let_a = 2;
  let_ridisegna = 1;
}



static int let_salto_fino = -1;
static int let_salto_pausa = 0;
static int let_salto_brano = 0;


static int let_foto_ultima = -1;

static void lettore_area(void) {
  int rs = canvas_state[VIC_INDEX].raster_skip;

  if (rs < 1) {
    rs = 1;
  }
  let_ax = canvas_state[VIC_INDEX].left;
  let_aw = canvas_state[VIC_INDEX].vis_w;
  let_ay = canvas_state[VIC_INDEX].first_displayed_line +
           (canvas_state[VIC_INDEX].max_border_h -
            canvas_state[VIC_INDEX].border_h) / rs;
  let_ah = canvas_state[VIC_INDEX].vis_h / rs;
  if (let_ax < 0) {
    let_ax = 0;
  }
  if (let_ay < 0) {
    let_ay = 0;
  }
  if (let_ax + let_aw > ui_fb_w) {
    let_aw = ui_fb_w - let_ax;
  }
  if (let_ay + let_ah > ui_fb_h) {
    let_ah = ui_fb_h - let_ay;
  }
  if (let_aw < 64 || let_ah < 64) {
    let_ax = 0;
    let_ay = 0;
    let_aw = ui_fb_w;
    let_ah = ui_fb_h;
  }
}

static void lettore_tavolozza(void) {
  circle_set_palette32_fbl(FB_LAYER_UI, LET_VERDE, 0xFF30E838);
  circle_set_palette32_fbl(FB_LAYER_UI, LET_VERDE_SPENTO, 0xFF0C2E10);
  circle_set_palette32_fbl(FB_LAYER_UI, LET_GIALLO, 0xFFFFD820);
  circle_set_palette32_fbl(FB_LAYER_UI, LET_GIALLO_SPENTO, 0xFF3C3208);
  circle_set_palette32_fbl(FB_LAYER_UI, LET_ROSSO, 0xFFFF3020);
  circle_set_palette32_fbl(FB_LAYER_UI, LET_ROSSO_SPENTO, 0xFF3C0C08);
  circle_set_palette32_fbl(FB_LAYER_UI, LET_PICCO, 0xFFFFFFFF);
  circle_update_palette_fbl(FB_LAYER_UI);
}








#define LET_RIGA_SU 11
static int let_riga_su = LET_RIGA_SU;
extern int menu_schermo_altezza(void);
static int lettore_riga_in_basso(void) {
  return let_ay + let_ah - 10 - let_riga_su;
}










#define lettore_bordo 12


static void lettore_geometria(void) {
  int alto;
  int largo;
  int unita = 16 * lettore_sid + 6 * (lettore_sid - 1);
  int u;
  int righe;



  const int radio = radio_sid_attiva();
  const int radio_su = radio ? 11 : 0;
  int fondo;

  lettore_area();
  let_riga_su = !radio && menu_schermo_altezza() == 1080 ? 0 : LET_RIGA_SU;
  fondo = lettore_riga_in_basso() - 2;
  alto = let_ah - 40 - 36 - radio_su - let_riga_su;
  largo = let_aw * 4 / 5;
  u = largo / unita;
  let_seg = LET_SEG_MAX;
  if (alto / let_seg < 3) {
    let_seg = alto / 3;
  }
  if (let_seg < 4) {
    let_seg = 4;
  }
  let_seg_passo = alto / let_seg;
  if (let_seg_passo < 2) {
    let_seg_passo = 2;
  }
  if (u > 15) {
    u = 15;
  }
  if (u < 1) {
    u = 1;
  }
  let_col = 4 * u;
  let_gap = 2 * u;
  let_gap_sid = 6 * u;
  let_x0 = let_ax + (let_aw - (unita * u)) / 2;













  if (lettore_sid >= 4) {
    const int n = lettore_sid;
    const int spazio = let_aw - 2 * lettore_bordo;
    int c = 60;

    while (c > 4 && 3 * n * c + 2 * n * (c / 4) + (n - 1) * c > spazio) {
      c--;
    }
    if (c > let_col) {
      const int resto = spazio - (3 * n * c + 2 * n * (c / 4) + (n - 1) * c);

      let_col = c;
      let_gap = c / 4;
      let_gap_sid = c + resto / (n - 1);
      let_x0 = let_ax + lettore_bordo + (resto % (n - 1)) / 2;
    }
  }






  righe = (9 * 8 > 3 * let_col + 2 * let_gap + let_gap_sid) ? 2 : 1;
  if (lettore_sid > 1 && lettore_sid % 2 != 0) {
    righe = 2;
  }
  let_due_righe = (righe == 2);
  for (;;) {
    let_seg_h = let_seg_passo - (let_seg_passo >= 5 ? 2 : 1);
    let_y_basso = let_ay + 40 + radio_su + let_seg * let_seg_passo;
    if (let_y_basso + 14 + 10 * righe + 8 <= fondo || let_seg_passo <= 2) {
      break;
    }
    let_seg_passo--;
  }



  if (!radio) {
    let_y_basso = lettore_riga_in_basso() - 10 - 14 - 10 * righe;
    while (let_y_basso - (let_seg + 1) * let_seg_passo >= let_ay + 40) {
      let_seg++;
    }
  }
  let_vol_y = let_y_basso + 14 + 10 * righe;
}

static int lettore_x(int s, int v) {
  return let_x0 + s * (3 * let_col + 2 * let_gap + let_gap_sid)
         + v * (let_col + let_gap);
}

static int lettore_colore(int seg, int acceso, int picco) {
  if (picco) {
    return LET_PICCO;
  }
  if (seg >= let_seg - let_seg * 3 / 20) {
    return acceso ? LET_ROSSO : LET_ROSSO_SPENTO;
  }
  if (seg >= let_seg - let_seg * 8 / 20) {
    return acceso ? LET_GIALLO : LET_GIALLO_SPENTO;
  }
  return acceso ? LET_VERDE : LET_VERDE_SPENTO;
}







static void lettore_testo(const char *s, int x, int y, int colore) {
  char buf[64];
  int n = 0;
  int i;

  for (i = 0; s != NULL && s[i] && n < (int)sizeof(buf) - 1; i++) {
    unsigned char c = (unsigned char)s[i];
    buf[n++] = (c >= 32 && c < 127) ? (char)c : '?';
  }
  buf[n] = 0;
  if (n > let_aw / 8) {
    n = let_aw / 8;
    buf[n] = 0;
  }
  if (x < 0) {
    x = let_ax + (let_aw - n * 8) / 2;
  }





  ui_draw_text_buf(buf, x, y, colore, ui_fb, ui_fb_pitch, 1);
}



























static void lettore_testo_in_mezzo(const char *s, int y, int colore, int margine) {
  char buf[48];
  int max = (let_aw - 2 * margine) / 8;
  int n = 0;
  int i;

  if (max > (int)sizeof(buf) - 1) {
    max = (int)sizeof(buf) - 1;
  }
  for (i = 0; s != NULL && s[i] && n < max; i++) {
    unsigned char c = (unsigned char)s[i];
    buf[n++] = (c >= 32 && c < 127) ? (char)c : '?';
  }
  buf[n] = 0;
  lettore_testo(buf, let_ax + margine + ((let_aw - 2 * margine) - n * 8) / 2,
                y, colore);
}

#include <stddef.h>
#include <stdint.h>







#define AV_PLAY_MAX 131072
#define AV_SECONDI 720
#define AV_SID_MAX 10
#define AV_ISTRUZIONI_MAX 200000

enum { AV_FERMO = 0, AV_CORRE, AV_CERCA, AV_PRONTO, AV_NIENTE };

typedef struct {
  uint16_t ancora[AV_SID_MAX][3];
  uint16_t rilascio[16];
} avanti_orecchio_t;

typedef struct {
  uint8_t ram[65536];
  uint8_t reg[AV_SID_MAX][32];
  uint16_t ind[AV_SID_MAX];
  int sid;

  uint16_t pc;
  uint8_t a, x, y, s, p;
  int guasto;

  uint16_t play;
  int cia;
  uint32_t quadro;
  uint32_t hz;
  uint16_t timer;
  int stato;
  uint32_t n;
  uint64_t cicli;
  avanti_orecchio_t orecchio;
  uint32_t scarto;
  uint32_t t_prima;
  uint32_t ritardo[AV_SECONDI + 8];
  uint32_t h[AV_PLAY_MAX];
  uint32_t t[AV_PLAY_MAX];
  uint16_t g[AV_PLAY_MAX];

  uint32_t cerca_p;
  uint32_t da, giro;
  uint32_t visti, uguali;
} avanti_t;

static const uint16_t av_rilascio_ms[16] = { 6, 24, 48, 72, 114, 168, 204, 240, 300, 750, 1500, 2400, 3000, 9000, 15000, 24000 };


static void avanti_orecchio(avanti_orecchio_t *o, uint32_t passo, uint32_t hz) {
  int i;

  memset(o, 0, sizeof(*o));
  for (i = 0; i < 16; i++) {
    const uint64_t k = ((uint64_t)av_rilascio_ms[i] * 5 / 4 + 40) * hz / 1000 / passo + 1;

    o->rilascio[i] = (uint16_t)(k > 65535 ? 65535 : k);
  }
}



static uint32_t avanti_impronta(avanti_orecchio_t *o, const uint8_t *const *reg, int sid) {
  uint32_t h = 2166136261u;
  int s, v;

#define AV_METTI(b) h = (h ^ (uint8_t)(b)) * 16777619u
  for (s = 0; s < sid; s++) {
    const uint8_t *r = reg[s];

    for (v = 0; v < 3; v++) {
      const uint8_t *q = r + 7 * v;
      const uint8_t c = q[4], dopo = r[7 * ((v + 1) % 3) + 4];
      const int serve = (dopo & 0x02) != 0 || (dopo & 0x14) == 0x14;
      int muta;

      if (c & 1) {
        o->ancora[s][v] = o->rilascio[q[6] & 15];
      } else if (o->ancora[s][v] > 0) {
        o->ancora[s][v]--;
      }
      muta = o->ancora[s][v] == 0;
      AV_METTI(muta);
      if (!muta || serve) {
        AV_METTI(q[0]);
        AV_METTI(q[1]);
      }
      if (!muta) {
        AV_METTI(c);
        AV_METTI(q[5]);
        AV_METTI(q[6]);
        if (c & 0x40) {
          AV_METTI(q[2]);
          AV_METTI(q[3] & 15);
        }
      }
    }
    if (r[23] & 7) {
      AV_METTI(r[21] & 7);
      AV_METTI(r[22]);
      AV_METTI(r[24] >> 4);
    }
    AV_METTI(r[23]);
    AV_METTI(r[24] & 0x8f);
  }
#undef AV_METTI
  return h;
}


static uint16_t avanti_comandi(const uint8_t *const *reg, int sid) {
  uint32_t h = 2166136261u;
  int s, v;

  for (s = 0; s < sid; s++) {
    for (v = 4; v < 21; v += 7) {
      h = (h ^ reg[s][v]) * 16777619u;
      h = (h ^ reg[s][v + 1]) * 16777619u;
      h = (h ^ reg[s][v + 2]) * 16777619u;
    }
    h = (h ^ (reg[s][24] & 0x0f)) * 16777619u;
  }
  return (uint16_t)(h ^ h >> 16);
}


enum { AV_C = 1, AV_Z = 2, AV_I = 4, AV_D = 8, AV_B = 16, AV_U = 32, AV_V = 64, AV_N = 128 };

static void av_scrivi(avanti_t *m, uint16_t a, uint8_t v) {
  if (a >= 0xd000 && a < 0xe000 && (m->ram[1] & 3) != 0) {
    if ((a >= 0xd400 && a < 0xd800) || a >= 0xde00) {
      int s;

      for (s = 0; s < m->sid; s++) {
        if (a >= m->ind[s] && a < m->ind[s] + 0x20) {
          m->reg[s][a - m->ind[s]] = v;
          return;
        }
      }
      if (a < 0xd800) {
        m->reg[0][a & 0x1f] = v;
      }
    } else if (a == 0xdc04) {
      m->timer = (uint16_t)((m->timer & 0xff00) | v);
    } else if (a == 0xdc05) {
      m->timer = (uint16_t)((m->timer & 0x00ff) | v << 8);
    }
    return;
  }
  m->ram[a] = v;
}

#define AV_NZ(v) (m->p = (uint8_t)((m->p & ~(AV_N | AV_Z)) | ((v) & 0x80) | ((uint8_t)(v) ? 0 : AV_Z)))
#define AV_W(q) ((uint16_t)(ram[(uint16_t)(q)] | ram[(uint16_t)((q) + 1)] << 8))

static void av_adc(avanti_t *m, uint8_t v) {
  const int c = m->p & AV_C;

  if (m->p & AV_D) {
    int lo = (m->a & 15) + (v & 15) + c, hi = (m->a >> 4) + (v >> 4);
    const uint8_t z = (uint8_t)(m->a + v + c);

    if (lo > 9) {
      lo += 6;
      hi++;
    }
    m->p = (uint8_t)((m->p & ~(AV_C | AV_V | AV_N | AV_Z)) | (z ? 0 : AV_Z) | ((hi << 4) & 0x80) | ((~(m->a ^ v) & (m->a ^ (hi << 4)) & 0x80) ? AV_V : 0));
    if (hi > 9) {
      hi += 6;
    }
    m->p = (uint8_t)(m->p | (hi > 15 ? AV_C : 0));
    m->a = (uint8_t)(hi << 4 | (lo & 15));
  } else {
    const int r = m->a + v + c;

    m->p = (uint8_t)((m->p & ~(AV_C | AV_V)) | (r > 255 ? AV_C : 0) | ((~(m->a ^ v) & (m->a ^ r) & 0x80) ? AV_V : 0));
    m->a = (uint8_t)r;
    AV_NZ(m->a);
  }
}

static void av_sbc(avanti_t *m, uint8_t v) {
  if (m->p & AV_D) {
    const int c = m->p & AV_C ? 0 : 1, r = m->a - v - c;
    int lo = (m->a & 15) - (v & 15) - c, hi = (m->a >> 4) - (v >> 4);

    if (lo < 0) {
      lo += 10;
      hi--;
    }
    if (hi < 0) {
      hi += 10;
    }
    m->p = (uint8_t)((m->p & ~(AV_C | AV_V | AV_N | AV_Z)) | (r >= 0 ? AV_C : 0) | ((uint8_t)r ? 0 : AV_Z) | (r & 0x80) | (((m->a ^ v) & (m->a ^ r) & 0x80) ? AV_V : 0));
    m->a = (uint8_t)(hi << 4 | (lo & 15));
  } else {
    av_adc(m, (uint8_t)~v);
  }
}

static void av_cmp(avanti_t *m, uint8_t r, uint8_t v) {
  m->p = (uint8_t)((m->p & ~AV_C) | (r >= v ? AV_C : 0));
  AV_NZ((uint8_t)(r - v));
}


static int av_chiama(avanti_t *m, uint16_t dove, uint8_t a) {
  uint8_t *const ram = m->ram;
  long n = AV_ISTRUZIONI_MAX;

  m->s = 0xff;
  ram[0x100 + m->s--] = 0xff;
  ram[0x100 + m->s--] = 0xff;
  m->a = m->x = m->y = a;
  m->p = AV_U | AV_I;
  m->pc = dove;
  while (--n > 0) {
    const uint16_t pc = m->pc;
    const uint8_t op = ram[pc], b1 = ram[(uint16_t)(pc + 1)];
    const int g = op & 3, k = op >> 5, mo = (op >> 2) & 7;
    uint16_t ea = 0;
    uint8_t v;

    if (pc == 0x0000 || pc == 0xea31 || pc == 0xea81 || pc == 0xea7e) {
      return 0;
    }
    if (pc >= 0xa000 && ((pc < 0xc000 && (ram[1] & 3) == 3) || (pc >= 0xe000 && (ram[1] & 2)))) {
      return -1;
    }
    if (g == 1) {
      switch (mo) {
        case 0: ea = (uint8_t)(b1 + m->x); ea = (uint16_t)(ram[ea] | ram[(uint8_t)(ea + 1)] << 8); m->pc = (uint16_t)(pc + 2); break;
        case 1: ea = b1; m->pc = (uint16_t)(pc + 2); break;
        case 2: ea = (uint16_t)(pc + 1); m->pc = (uint16_t)(pc + 2); break;
        case 3: ea = AV_W(pc + 1); m->pc = (uint16_t)(pc + 3); break;
        case 4: ea = (uint16_t)((ram[b1] | ram[(uint8_t)(b1 + 1)] << 8) + m->y); m->pc = (uint16_t)(pc + 2); break;
        case 5: ea = (uint8_t)(b1 + m->x); m->pc = (uint16_t)(pc + 2); break;
        case 6: ea = (uint16_t)(AV_W(pc + 1) + m->y); m->pc = (uint16_t)(pc + 3); break;
        default: ea = (uint16_t)(AV_W(pc + 1) + m->x); m->pc = (uint16_t)(pc + 3); break;
      }
      if (k == 4) {
        if (mo == 2) {
          continue;
        }
        av_scrivi(m, ea, m->a);
        continue;
      }
      v = ram[ea];
      switch (k) {
        case 0: m->a |= v; AV_NZ(m->a); break;
        case 1: m->a &= v; AV_NZ(m->a); break;
        case 2: m->a ^= v; AV_NZ(m->a); break;
        case 3: av_adc(m, v); break;
        case 5: m->a = v; AV_NZ(v); break;
        case 6: av_cmp(m, m->a, v); break;
        default: av_sbc(m, v); break;
      }
      continue;
    }
    if (g == 3) {
      if (k != 4 && k != 5) {
        return -1;
      }
      switch (mo) {
        case 0: ea = (uint8_t)(b1 + m->x); ea = (uint16_t)(ram[ea] | ram[(uint8_t)(ea + 1)] << 8); m->pc = (uint16_t)(pc + 2); break;
        case 1: ea = b1; m->pc = (uint16_t)(pc + 2); break;
        case 3: ea = AV_W(pc + 1); m->pc = (uint16_t)(pc + 3); break;
        case 4: if (k == 4) { return -1; } ea = (uint16_t)((ram[b1] | ram[(uint8_t)(b1 + 1)] << 8) + m->y); m->pc = (uint16_t)(pc + 2); break;
        case 5: ea = (uint8_t)(b1 + m->y); m->pc = (uint16_t)(pc + 2); break;
        case 7: if (k == 4) { return -1; } ea = (uint16_t)(AV_W(pc + 1) + m->y); m->pc = (uint16_t)(pc + 3); break;
        default: return -1;
      }
      if (k == 4) {
        av_scrivi(m, ea, m->a & m->x);
      } else {
        m->a = m->x = ram[ea];
        AV_NZ(m->a);
      }
      continue;
    }
    m->pc = (uint16_t)(pc + 1);
    if (g == 2) {
      switch (op) {
        case 0x8a: m->a = m->x; AV_NZ(m->a); continue;
        case 0xaa: m->x = m->a; AV_NZ(m->x); continue;
        case 0xca: m->x--; AV_NZ(m->x); continue;
        case 0x9a: m->s = m->x; continue;
        case 0xba: m->x = m->s; AV_NZ(m->x); continue;
        case 0xea: case 0x1a: case 0x3a: case 0x5a: case 0x7a: case 0xda: case 0xfa: continue;
        case 0x82: case 0xc2: case 0xe2: m->pc = (uint16_t)(pc + 2); continue;
        default: break;
      }
      if (mo == 2) {
        const uint8_t c = m->p & AV_C;

        if (k > 3) {
          return -1;
        }
        v = m->a;
        m->p = (uint8_t)((m->p & ~AV_C) | (k < 2 ? v >> 7 : v & 1));
        v = (uint8_t)(k == 0 ? v << 1 : k == 1 ? v << 1 | c : k == 2 ? v >> 1 : v >> 1 | c << 7);
        m->a = v;
        AV_NZ(v);
        continue;
      }
      switch (mo) {
        case 0: if (k != 5) { return -1; } ea = (uint16_t)(pc + 1); m->pc = (uint16_t)(pc + 2); break;
        case 1: ea = b1; m->pc = (uint16_t)(pc + 2); break;
        case 3: ea = AV_W(pc + 1); m->pc = (uint16_t)(pc + 3); break;
        case 5: ea = (uint8_t)(b1 + (k == 4 || k == 5 ? m->y : m->x)); m->pc = (uint16_t)(pc + 2); break;
        case 7: if (k == 4) { return -1; } ea = (uint16_t)(AV_W(pc + 1) + (k == 5 ? m->y : m->x)); m->pc = (uint16_t)(pc + 3); break;
        default: return -1;
      }
      if (k == 4) {
        av_scrivi(m, ea, m->x);
        continue;
      }
      v = ram[ea];
      if (k == 5) {
        m->x = v;
        AV_NZ(v);
        continue;
      }
      if (k == 6) {
        v--;
      } else if (k == 7) {
        v++;
      } else {
        const uint8_t c = m->p & AV_C;

        m->p = (uint8_t)((m->p & ~AV_C) | (k < 2 ? v >> 7 : v & 1));
        v = (uint8_t)(k == 0 ? v << 1 : k == 1 ? v << 1 | c : k == 2 ? v >> 1 : v >> 1 | c << 7);
      }
      AV_NZ(v);
      av_scrivi(m, ea, v);
      continue;
    }
    if ((op & 0x1f) == 0x10) {
      static const uint8_t bit[4] = { AV_N, AV_V, AV_C, AV_Z };
      const int si = ((m->p & bit[op >> 6]) != 0) == ((op >> 5) & 1);

      m->pc = (uint16_t)(pc + 2 + (si ? (int8_t)b1 : 0));
      continue;
    }
    switch (op) {
      case 0x98: m->a = m->y; AV_NZ(m->a); break;
      case 0xa8: m->y = m->a; AV_NZ(m->y); break;
      case 0x88: m->y--; AV_NZ(m->y); break;
      case 0xc8: m->y++; AV_NZ(m->y); break;
      case 0xe8: m->x++; AV_NZ(m->x); break;
      case 0x18: m->p &= ~AV_C; break;
      case 0x38: m->p |= AV_C; break;
      case 0x58: m->p &= ~AV_I; break;
      case 0x78: m->p |= AV_I; break;
      case 0xb8: m->p &= ~AV_V; break;
      case 0xd8: m->p &= ~AV_D; break;
      case 0xf8: m->p |= AV_D; break;
      case 0x48: ram[0x100 + m->s--] = m->a; break;
      case 0x68: m->a = ram[0x100 + ++m->s]; AV_NZ(m->a); break;
      case 0x08: ram[0x100 + m->s--] = m->p | AV_B | AV_U; break;
      case 0x28: m->p = ram[0x100 + ++m->s] | AV_U; break;
      case 0x20: {
        const uint16_t q = AV_W(pc + 1), r = (uint16_t)(pc + 2);

        ram[0x100 + m->s--] = (uint8_t)(r >> 8);
        ram[0x100 + m->s--] = (uint8_t)r;
        m->pc = q;
        break;
      }
      case 0x60: {
        uint16_t q = ram[0x100 + ++m->s];

        q |= (uint16_t)(ram[0x100 + ++m->s] << 8);
        m->pc = (uint16_t)(q + 1);
        break;
      }
      case 0x40: return 0;
      case 0x4c: m->pc = AV_W(pc + 1); break;
      case 0x6c: {
        const uint16_t q = AV_W(pc + 1);

        m->pc = (uint16_t)(ram[q] | ram[(q & 0xff00) | ((q + 1) & 0xff)] << 8);
        break;
      }
      case 0x24: case 0x2c:
        ea = op == 0x24 ? b1 : AV_W(pc + 1);
        m->pc = (uint16_t)(pc + (op == 0x24 ? 2 : 3));
        v = ram[ea];
        m->p = (uint8_t)((m->p & ~(AV_N | AV_V | AV_Z)) | (v & 0xc0) | ((m->a & v) ? 0 : AV_Z));
        break;
      case 0xa0: m->y = b1; m->pc = (uint16_t)(pc + 2); AV_NZ(m->y); break;
      case 0xa4: m->y = ram[b1]; m->pc = (uint16_t)(pc + 2); AV_NZ(m->y); break;
      case 0xb4: m->y = ram[(uint8_t)(b1 + m->x)]; m->pc = (uint16_t)(pc + 2); AV_NZ(m->y); break;
      case 0xac: m->y = ram[AV_W(pc + 1)]; m->pc = (uint16_t)(pc + 3); AV_NZ(m->y); break;
      case 0xbc: m->y = ram[(uint16_t)(AV_W(pc + 1) + m->x)]; m->pc = (uint16_t)(pc + 3); AV_NZ(m->y); break;
      case 0x84: m->pc = (uint16_t)(pc + 2); av_scrivi(m, b1, m->y); break;
      case 0x94: m->pc = (uint16_t)(pc + 2); av_scrivi(m, (uint8_t)(b1 + m->x), m->y); break;
      case 0x8c: m->pc = (uint16_t)(pc + 3); av_scrivi(m, AV_W(pc + 1), m->y); break;
      case 0xc0: m->pc = (uint16_t)(pc + 2); av_cmp(m, m->y, b1); break;
      case 0xc4: m->pc = (uint16_t)(pc + 2); av_cmp(m, m->y, ram[b1]); break;
      case 0xcc: m->pc = (uint16_t)(pc + 3); av_cmp(m, m->y, ram[AV_W(pc + 1)]); break;
      case 0xe0: m->pc = (uint16_t)(pc + 2); av_cmp(m, m->x, b1); break;
      case 0xe4: m->pc = (uint16_t)(pc + 2); av_cmp(m, m->x, ram[b1]); break;
      case 0xec: m->pc = (uint16_t)(pc + 3); av_cmp(m, m->x, ram[AV_W(pc + 1)]); break;
      case 0x04: case 0x44: case 0x64: case 0x14: case 0x34: case 0x54: case 0x74: case 0xd4: case 0xf4: case 0x80: m->pc = (uint16_t)(pc + 2); break;
      case 0x0c: case 0x1c: case 0x3c: case 0x5c: case 0x7c: case 0xdc: case 0xfc: m->pc = (uint16_t)(pc + 3); break;
      default: return -1;
    }
  }
  return -1;
}




static int avanti_comincia(avanti_t *m, const uint8_t *dati, unsigned lung, unsigned load, unsigned init, unsigned play, int brano, int sid, const uint16_t *ind, int cia, int ntsc, uint32_t quadro,
                           uint32_t hz) {
  int i;

  memset(m, 0, offsetof(avanti_t, h));
  m->da = m->giro = m->visti = m->uguali = m->cerca_p = 0;
  m->stato = AV_NIENTE;
  if (play == 0 || sid < 1 || sid > AV_SID_MAX || lung == 0 || load + lung > 65536 || quadro == 0 || hz == 0) {
    return -1;
  }
  memcpy(m->ram + load, dati, lung);
  m->sid = sid;
  for (i = 0; i < sid; i++) {
    m->ind[i] = ind[i];
  }
  m->play = (uint16_t)play;
  m->cia = cia;
  m->quadro = quadro;
  m->hz = hz;
  m->timer = ntsc ? 0x4295 : 0x4025;


  m->reg[0][24] = 0x0f;
  m->ram[0x2a6] = ntsc != 1;
  m->ram[780] = m->ram[781] = m->ram[782] = (uint8_t)brano;
  m->ram[0] = 0x2f;
  m->ram[1] = init >= 0xe000 ? 0x35 : (init >= 0xd000 ? 0x34 : (load + lung > 0xa000 ? 0x36 : 0x37));
  if (av_chiama(m, (uint16_t)(init ? init : load), (uint8_t)brano) != 0) {
    return -1;
  }
  m->ram[1] = play >= 0xe000 ? 0x35 : (play >= 0xd000 ? 0x34 : (play >= 0xa000 ? 0x36 : 0x37));
  avanti_orecchio(&m->orecchio, cia ? (uint32_t)m->timer + 1 : quadro, hz);
  m->stato = AV_CORRE;
  return 0;
}


static void avanti_cerca(avanti_t *m, long lavoro) {
  const uint32_t n = m->n;

  for (; m->cerca_p <= n / 2; m->cerca_p++) {
    const uint32_t p = m->cerca_p;
    uint32_t q = n;

    if (lavoro <= 0) {
      return;
    }
    while (q > p && m->h[q - 1] == m->h[q - 1 - p]) {
      q--;
    }
    lavoro -= (long)(n - q) + 1;
    if (n - q >= p && n - q >= n / 20 * 9) {
      const uint32_t da = q - p;
      uint32_t k = da + 1;

      m->da = m->t[da];
      m->giro = m->t[da + p] - m->t[da];
      while (k < da + p && m->h[k] == m->h[da]) {
        k++;
      }
      if (k == da + p) {
        m->giro = 0;
      } else if (m->da > 2 * (m->hz / 16) && m->giro < 20 * (m->hz / 16)) {
        m->giro = 0;
      }
      break;
    }
  }
  m->stato = AV_PRONTO;
}


static int avanti_lavora(avanti_t *m, unsigned long us, unsigned long (*ora)(void)) {
  const unsigned long inizio = ora();
  const uint8_t *reg[AV_SID_MAX];
  int i;

  if (m->stato == AV_CERCA) {
    avanti_cerca(m, 200000);
    return m->stato == AV_CERCA;
  }
  if (m->stato != AV_CORRE) {
    return 0;
  }
  for (i = 0; i < m->sid; i++) {
    reg[i] = m->reg[i];
  }
  do {
    if (m->n >= AV_PLAY_MAX || m->cicli >= (uint64_t)m->hz * AV_SECONDI) {
      m->cerca_p = 1;
      while (m->cerca_p < m->n && m->t[m->cerca_p] < 5 * (m->hz / 16)) {
        m->cerca_p++;
      }
      m->stato = AV_CERCA;
      return 1;
    }
    if (av_chiama(m, m->play, 0) != 0) {
      m->stato = AV_NIENTE;
      return 0;
    }
    m->h[m->n] = avanti_impronta(&m->orecchio, reg, m->sid);
    m->g[m->n] = avanti_comandi(reg, m->sid);
    m->t[m->n] = (uint32_t)(m->cicli / 16);
    m->n++;
    m->cicli += m->cia ? (uint32_t)m->timer + 1 : m->quadro;
  } while (ora() - inizio < us);
  return 1;
}


static uint32_t avanti_secondo(const avanti_t *m, uint32_t t) {
  const uint32_t s = t / (m->hz / 16);

  return s < AV_SECONDI + 8 ? s : AV_SECONDI + 7;
}







static void avanti_guarda(avanti_t *m, const uint8_t *const *reg, uint64_t dove) {
  const uint16_t h = avanti_comandi(reg, m->sid);
  const uint32_t t = (uint32_t)(dove / 16), largo = m->quadro / 16;
  uint32_t a = 0, b = m->n, c, d, i, qui;

  if ((t < m->t_prima || t > m->t_prima + 3 * largo) && m->ritardo[avanti_secondo(m, t)] != 0) {
    m->scarto = m->ritardo[avanti_secondo(m, t)] - 1;
  }
  m->t_prima = t;
  qui = t > m->scarto ? t - m->scarto : 0;
  if (m->n < 16 || (m->stato != AV_PRONTO && qui + m->hz / 16 > m->t[m->n - 1])) {
    return;
  }
  while (a < b) {
    c = (a + b) / 2;
    if (m->t[c] <= qui) {
      a = c + 1;
    } else {
      b = c;
    }
  }
  if (m->visti >= 100000) {
    m->visti /= 2;
    m->uguali /= 2;
  }
  m->visti++;
  c = a > 0 ? a - 1 : 0;
  for (d = 0;; d++) {
    const int prima = c >= d && m->t[c - d] + 7 * largo > qui, dopo = c + d < m->n && m->t[c + d] < qui + 7 * largo;

    if (prima && m->g[c - d] == h) {
      i = c - d;
      break;
    }
    if (dopo && m->g[c + d] == h) {
      i = c + d;
      break;
    }
    if (!prima && !dopo) {
      return;
    }
  }
  m->uguali++;
  if (i <= c) {
    m->scarto += m->t[c] - m->t[i];
  } else {
    m->scarto -= m->t[i] - m->t[c] < m->scarto ? m->t[i] - m->t[c] : m->scarto;
  }
  m->ritardo[avanti_secondo(m, t)] = m->scarto + 1;
}



static uint64_t avanti_giro(avanti_t *m, uint64_t dove) {
  const uint32_t t = (uint32_t)(dove / 16);
  uint32_t prima, tolto;

  if (m->stato != AV_PRONTO || m->giro == 0 || m->visti < 100 || m->uguali * 4 < m->visti * 3 || t < m->scarto || t - m->scarto < m->da + m->giro) {
    return 0;
  }
  prima = m->ritardo[avanti_secondo(m, m->da)];
  prima = prima != 0 && prima - 1 < m->scarto ? prima - 1 : m->scarto;
  tolto = m->giro + m->scarto - prima;
  m->scarto = prima;
  m->t_prima = t - tolto;
  return (uint64_t)tolto * 16;
}











#include <stdint.h>
extern int emux_sid_impronta(uint64_t *impronta) __attribute__((weak));
#define LET_GIRO_POSTI 0x40000u
#define LET_GIRO_CONFERME 8
#define LET_GIRO_BIT 10
typedef struct {
  uint64_t chiave;
  uint32_t primo, ultimo;
} let_giro_t;
static let_giro_t *let_giro = NULL;
static int let_giro_niente = 0;
static uint64_t let_giro_quale = 1;
static uint32_t let_giro_voci = 0;
static int let_giro_visti = 0, let_giro_attesa = 0;
static uint32_t let_giro_distanza = 0;
static unsigned long let_tolti = 0;
static avanti_orecchio_t let_orecchio;
static int let_orecchio_sid = 0;
static uint32_t let_suono = 0, let_suono_da = 0;

static void lettore_giro_via(void) {
  if (let_giro_voci > 0) {
    let_giro_voci = 0;
    if (++let_giro_quale >= ((uint64_t)1 << 20)) {
      memset(let_giro, 0, LET_GIRO_POSTI * sizeof(let_giro[0]));
      let_giro_quale = 1;
    }
  }
  let_giro_visti = 0;
  let_tolti = 0;
  let_orecchio_sid = 0;
}

static avanti_t *let_avanti = NULL;
static int let_avanti_stato = 0;
#define LET_AVANTI_US 2000




static int let_riparte = 0;

static void lettore_tempo_riparte(void) {
  let_clk0 = emux_orologio_cpu();
  let_secondi_scritti = -1;
  let_foto_ultima = -1;
  lettore_giro_via();
  let_avanti_stato = 0;
  let_riparte = 0;
}






static int lettore_secondi(void) {
  unsigned long hz = emux_cicli_al_secondo();
  unsigned long ora = emux_orologio_cpu();

  if (ora < let_clk0) {
    let_clk0 = ora;
    let_avanti_stato = 0;
    let_riparte = 0;
  }
  if (hz == 0) {
    return 0;
  }
  return (int)((ora - let_clk0) / hz);
}


static int lettore_aspetta_reset(void) {
  const unsigned long ora = emux_orologio_cpu();

  if (let_riparte && ora >= let_clk0 && ora - let_clk0 >= emux_cicli_al_secondo() / 10) {
    let_riparte = 0;
  }
  return let_riparte;
}



static int lettore_secondi_in_tutto(void) {
  const unsigned long hz = emux_cicli_al_secondo();
  const int s = lettore_secondi();

  return hz == 0 ? s : (int)((emux_orologio_cpu() - let_clk0 + let_tolti) / hz);
}


static void lettore_giro_finito(unsigned long cicli) {
  const unsigned long hz = emux_cicli_al_secondo();

  let_giro_visti = 0;
  let_clk0 += cicli;
  let_tolti += cicli;
  let_secondi_scritti = -1;
  if (let_salto_fino >= 0) {
    let_salto_fino -= (int)((cicli + hz / 2) / hz);
    if (let_salto_fino < 0) {
      let_salto_fino = 0;
    }
  }
}


extern int emux_sid_programma(const uint8_t **dati, unsigned int *lung, unsigned int *load, unsigned int *init, unsigned int *play, int *brano, uint16_t *ind, int *cia, int *ntsc,
                              unsigned int *quadro) __attribute__((weak));
extern const uint8_t *emux_sid_registri(int s) __attribute__((weak));

static unsigned long lettore_avanti_ora(void) {
  return circle_get_ticks();
}


static void lettore_avanti_quadro(void) {
  const unsigned long hz = emux_cicli_al_secondo(), ora = emux_orologio_cpu();
  const uint8_t *reg[AV_SID_MAX];
  uint64_t giro;
  int s;

  if (let_avanti_stato == 0) {
    const uint8_t *dati = NULL;
    unsigned int lung = 0, load = 0, init = 0, play = 0, quadro = 0;
    uint16_t ind[AV_SID_MAX];
    int brano = 0, cia = 0, ntsc = 0, quanti;

    let_avanti_stato = -1;
    if (emux_sid_programma == NULL || (let_avanti == NULL && (let_avanti = malloc(sizeof(*let_avanti))) == NULL)) {
      return;
    }
    quanti = emux_sid_programma(&dati, &lung, &load, &init, &play, &brano, ind, &cia, &ntsc, &quadro);
    if (quanti < 1 || avanti_comincia(let_avanti, dati, lung, load, init, play, brano, quanti, ind, cia, ntsc, quadro, (uint32_t)hz) != 0) {
      printf("[SID] questo brano non si corre in anticipo\n");
      return;
    }
    let_avanti_stato = 1;
    return;
  }
  if (let_avanti_stato < 0) {
    return;
  }
  if (let_avanti->stato == AV_NIENTE) {
    printf("[SID] questo brano non si corre in anticipo: si e' fermato al PLAY %lu, $%04X\n", (unsigned long)let_avanti->n, let_avanti->pc);
    let_avanti_stato = -1;
    return;
  }
  if (let_salto_fino < 0) {
    const int prima = let_avanti->stato;

    avanti_lavora(let_avanti, LET_AVANTI_US, lettore_avanti_ora);
    if (prima == AV_CERCA && let_avanti->stato == AV_PRONTO) {
      printf("[SID] il brano in anticipo: %lu PLAY, si ripete da %lu decimi di secondo per %lu decimi, riconosciuto %lu volte su %lu\n", (unsigned long)let_avanti->n,
             (unsigned long)(let_avanti->da * 160ull / hz), (unsigned long)(let_avanti->giro * 160ull / hz), (unsigned long)let_avanti->uguali, (unsigned long)let_avanti->visti);
    }
  }
  for (s = 0; s < let_avanti->sid; s++) {
    if ((reg[s] = emux_sid_registri(s)) == NULL) {
      return;
    }
  }
  avanti_guarda(let_avanti, reg, (uint64_t)(ora - let_clk0));
  giro = avanti_giro(let_avanti, (uint64_t)(ora - let_clk0));
  if (giro > 0) {
    const uint64_t qui = (uint64_t)(ora - let_clk0) - giro;

    printf("[SID] il brano e' tornato a %lu.%lu s, dopo un giro di %lu.%lu s (in anticipo, riconosciuto %lu volte su %lu)\n", (unsigned long)(qui / hz), (unsigned long)(qui % hz * 10 / hz),
           (unsigned long)(giro / hz), (unsigned long)(giro % hz * 10 / hz), (unsigned long)let_avanti->uguali, (unsigned long)let_avanti->visti);
    lettore_giro_finito((unsigned long)giro);
  }
}




static int lettore_suono_fermo(uint32_t qui, uint32_t secondo, unsigned long hz) {
  const uint8_t *reg[AV_SID_MAX];
  uint32_t h;
  int s;

  if (emux_sid_registri == NULL || lettore_sid < 1 || lettore_sid > AV_SID_MAX) {
    return 0;
  }
  for (s = 0; s < lettore_sid; s++) {
    if ((reg[s] = emux_sid_registri(s)) == NULL) {
      return 0;
    }
  }
  if (let_orecchio_sid != lettore_sid) {
    const double fps = emux_calculate_fps();

    avanti_orecchio(&let_orecchio, (uint32_t)(hz / (fps > 1 ? fps : 50)), (uint32_t)hz);
    let_orecchio_sid = lettore_sid;
    let_suono_da = qui;
  }
  h = avanti_impronta(&let_orecchio, reg, lettore_sid);
  if (h != let_suono || qui < let_suono_da) {
    let_suono = h;
    let_suono_da = qui;
  }
  return qui - let_suono_da >= secondo;
}


static void lettore_giro_quadro(void) {
  const uint64_t maschera = ((uint64_t)1 << 44) - 1;
  const unsigned long hz = emux_cicli_al_secondo();
  const unsigned long ora = emux_orologio_cpu();
  const uint32_t secondo = (uint32_t)(hz >> LET_GIRO_BIT);
  uint32_t qui, i;
  uint64_t h, chiave;
  let_giro_t *g;
  int fermo;

  if (emux_sid_impronta == NULL || let_giro_niente || secondo == 0 || !lettore_mostrato || lettore_brano != emux_sid_quale_brano() ||
      emux_sid_foto_in_volo() >= 0 || ora < let_clk0 || lettore_aspetta_reset()) {
    return;
  }
  lettore_avanti_quadro();
  if (ora < let_clk0 || !emux_sid_impronta(&h)) {
    return;
  }
  if (let_giro == NULL) {
    let_giro = calloc(LET_GIRO_POSTI, sizeof(let_giro[0]));
    if (let_giro == NULL) {
      let_giro_niente = 1;
      return;
    }
  }
  if (let_giro_visti > 0 && --let_giro_attesa <= 0) {
    let_giro_visti = 0;
  }
  qui = (uint32_t)((ora - let_clk0) >> LET_GIRO_BIT);
  fermo = lettore_suono_fermo(qui, secondo, hz);
  chiave = let_giro_quale << 44 | (h & maschera);
  i = (uint32_t)(h >> 46) & (LET_GIRO_POSTI - 1);
  while (let_giro[i].chiave != chiave && let_giro[i].chiave >> 44 == let_giro_quale) {
    i = (i + 1) & (LET_GIRO_POSTI - 1);
  }
  g = &let_giro[i];
  if (g->chiave != chiave) {
    if (let_giro_voci < LET_GIRO_POSTI / 4 * 3) {
      g->chiave = chiave;
      g->primo = g->ultimo = qui;
      let_giro_voci++;
    }
    return;
  }
  if (qui <= g->ultimo) {
    return;
  }
  if (qui - g->ultimo < 2 * secondo) {
    g->ultimo = qui;
    return;
  }
  if (let_giro_visti > 0 && qui - let_giro_distanza + secondo / 20 >= g->primo && qui - let_giro_distanza <= g->ultimo + secondo / 20) {
    let_giro_visti++;
  } else if (g->primo < 2 * secondo || qui - g->primo >= 20 * secondo) {
    let_giro_visti = 1;
    let_giro_attesa = (int)(emux_calculate_fps() + 0.5);
    let_giro_distanza = qui - g->primo;
  } else {
    g->primo = g->ultimo = qui;
    return;
  }
  if (let_giro_visti < LET_GIRO_CONFERME) {
    return;
  }
  if (fermo) {
    let_giro_visti = 0;
    return;
  }
  lettore_giro_finito((unsigned long)let_giro_distanza << LET_GIRO_BIT);
  printf("[SID] il brano e' tornato a %d.%d s, dopo un giro di %d.%d s\n", (int)((qui - let_giro_distanza) / secondo),
         (int)((qui - let_giro_distanza) % secondo * 10 / secondo), (int)(let_giro_distanza / secondo), (int)(let_giro_distanza % secondo * 10 / secondo));
}



static void lettore_disegna_tempo(void) {
  char t[12];
  const char *v = emux_sid_velocita();
  int s = lettore_secondi();
  int n = (int)strlen(v);

  snprintf(t, sizeof(t), "%02d:%02d", (s / 60) % 100, s % 60);
  ui_draw_rect_buf(let_ax + 4, let_ay + 28, 7 * 8, 10, LET_NERO, 1,
                   ui_fb, ui_fb_pitch);
  if (let_mostra_tempo) {
    lettore_testo(t, let_ax + lettore_bordo, let_ay + 28, LET_GRIGIO);
  }



  ui_draw_rect_buf(let_ax + let_aw - 11 * 8, let_ay + 28, 11 * 8 - 4, 10,
                   LET_NERO, 1, ui_fb, ui_fb_pitch);
  if (let_mostra_info && n > 0 && n <= 10) {

    int x = let_ax + let_aw - lettore_bordo - n * 8;
    if (x < let_ax + let_aw - 11 * 8) {
      x = let_ax + let_aw - 11 * 8;
    }
    lettore_testo(v, x, let_ay + 28, LET_GRIGIO);
  }
  let_secondi_scritti = s;
}




























































static int lettore_volume(void) {
  return volume_item != NULL ? volume_item->value : 100;
}



static void lettore_volume_geometria(int *bx, int *sw, int *tx, int *x1) {
  const int fine = lettore_x(lettore_sid - 1, 2) + let_col;
  const int spazio = fine - let_x0 - 5 * 8;

  *bx = let_x0;
  *x1 = fine;
  *sw = spazio >= 3 * let_seg ? (spazio + 2) / let_seg - 2 : 0;
  *tx = let_x0 + let_seg * (*sw + 2) - 2 + 8;
}

static void lettore_disegna_volume(void) {
  const int v = lettore_volume();
  int bx, sw, tx, x1, accesi, k;
  char t[8];

  let_volume_scritto = v;
  lettore_volume_geometria(&bx, &sw, &tx, &x1);
  if (x1 <= bx) {
    return;
  }
  ui_draw_rect_buf(bx, let_vol_y, x1 - bx, 9, LET_NERO, 1, ui_fb, ui_fb_pitch);
  if (sw <= 0) {
    return;
  }
  accesi = (v * let_seg + 50) / 100;
  if (v > 0 && accesi == 0) {
    accesi = 1;
  }
  for (k = 0; k < let_seg; k++) {
    ui_draw_rect_buf(bx + k * (sw + 2), let_vol_y + 1, sw, 6,
                     k < accesi ? LET_GRIGIO : LET_GRIGIO_SCURO, 1,
                     ui_fb, ui_fb_pitch);
  }
  if (v == 0) {
    snprintf(t, sizeof(t), "MUTE");
  } else {
    snprintf(t, sizeof(t), "%d%%", v);
  }
  lettore_testo(t, tx, let_vol_y, v == 0 ? LET_ROSSO : LET_GRIGIO);
}



static void lettore_cancella_volume(void) {
  int bx, sw, tx, x1;

  let_volume_scritto = -1;
  lettore_volume_geometria(&bx, &sw, &tx, &x1);
  if (x1 <= bx) {
    return;
  }
  ui_draw_rect_buf(bx, let_vol_y, x1 - bx, 9, LET_NERO, 1, ui_fb, ui_fb_pitch);
}


static void lettore_disegna_motore(void) {
  int bx, sw, tx, x1, x;

  lettore_volume_geometria(&bx, &sw, &tx, &x1);
  if (x1 <= bx) {
    return;
  }
  ui_draw_rect_buf(bx, let_vol_y, x1 - bx, 9, LET_NERO, 1, ui_fb, ui_fb_pitch);
  x = bx + ((x1 - bx) - (int)strlen(let_motore) * 8) / 2;
  lettore_testo(let_motore, x > bx ? x : bx, let_vol_y, LET_GRIGIO);
}

static void lettore_disegna_colonne(void) {
  int s, v, seg;
  const int spente = emux_sid_voci_mute();

  if (!let_mostra_vu) {
    return;
  }
  for (s = 0; s < lettore_sid; s++) {
    for (v = 0; v < 3; v++) {
      int i = s * 3 + v;
      int x = lettore_x(s, v);
      for (seg = 0; seg < let_seg; seg++) {
        int y = let_y_basso - (seg + 1) * let_seg_passo;

        ui_draw_rect_buf(x, y, let_col, let_seg_h,
                         (spente & (1 << i)) ? LET_GRIGIO_SCURO :
                         lettore_colore(seg, seg < lettore_acceso[i],
                                        lettore_picco[i] > 0 &&
                                        seg == lettore_picco[i] - 1),
                         1, ui_fb, ui_fb_pitch);
      }
    }
  }
}








#define STR_QUADRI 10
#define STR_ONDE 4

typedef struct {
  unsigned char ad, sr;
  unsigned char on;
  unsigned char onde[STR_ONDE];
  unsigned char corretto;
  char nome[5];
} str_suono_t;

typedef struct {
  unsigned char gate;
  signed char n;
  signed char accesa;
  unsigned char banda;
  unsigned char ad, sr;
  unsigned char c[STR_QUADRI];
  unsigned short f[STR_QUADRI], pw[STR_QUADRI];
  int zitta;
  char nome[5];
} str_voce_t;


static const unsigned short str_ms[16] = { 2, 8, 16, 24, 38, 56, 68, 80, 100, 250, 500, 800, 1000, 3000, 5000, 8000 };

static void str_impronta(const str_voce_t *q, str_suono_t *s) {
  int k;

  memset(s, 0, sizeof(*s));
  s->ad = q->ad;
  s->sr = q->sr;
  for (k = 0; k < q->n && s->on < STR_ONDE; k++) {
    const unsigned char w = q->c[k] & 0xf6;

    if ((w & 0xf0) != 0 && (s->on == 0 || s->onde[s->on - 1] != w)) {
      s->onde[s->on++] = w;
    }
  }
}


static const char *str_indovina(const str_voce_t *q) {
  const int a = q->ad >> 4, d = q->ad & 15, su = q->sr >> 4, re = q->sr & 15;
  int k, k0 = -1, kn = -1, t0 = -1, t1 = -1, rumori = 0, suoni = 0, onde = 0, campana = 0, dur, dolce, pizzico;
  int fmin = 0x10000, fmax = 0, fr = 0, scende = 1, torna = 0, diversi = 0, pwmin = 0x1000, pwmax = 0;
  int alt[STR_QUADRI];
  int f, stretto, quadra, mossa;

  for (k = 0; k < q->n; k++) {
    if ((q->c[k] & 0xf0) == 0) {
      continue;
    }
    if (k0 < 0) {
      k0 = k;
    }
    kn = k;
    if (q->c[k] & 0x80) {
      rumori++;
      if (q->f[k] > fr) {
        fr = q->f[k];
      }
      continue;
    }
    suoni++;
    if (t0 < 0) {
      t0 = k;
    }
    t1 = k;
    onde |= q->c[k] & 0x76;
    if ((q->c[k] & 0x14) == 0x14) {
      campana = 1;
    }
    if (q->f[k] < fmin) {
      fmin = q->f[k];
    }
    if (q->f[k] > fmax) {
      fmax = q->f[k];
    }
    if (q->pw[k] < pwmin) {
      pwmin = q->pw[k];
    }
    if (q->pw[k] > pwmax) {
      pwmax = q->pw[k];
    }
  }
  if (k0 < 0) {
    return "";
  }

  dur = su == 0 ? str_ms[a] + 3 * str_ms[d] : 100000;
  if (q->accesa < q->n && q->accesa * 20 + 3 * str_ms[re] < dur) {
    dur = q->accesa * 20 + 3 * str_ms[re];
  }
  pizzico = a <= 4 && (dur <= 1600 || su <= 3);
  dolce = a >= 8;


  if (suoni == 0) {
    if (dolce) {
      return "WIND";
    }
    if (dur > 900) {
      return "CYMB";
    }
    return fr >= 0x3000 ? "HIHT" : "SNAR";
  }

  {
    int prima = -1;

    for (k = t0; k <= t1; k++) {
      int j, nuovo = 1;

      if ((q->c[k] & 0x80) || (q->c[k] & 0xf0) == 0) {
        continue;
      }
      if (prima >= 0 && q->f[k] > prima + prima / 40) {
        scende = 0;
      }
      if (prima >= 0 && (q->f[k] > prima + prima / 10 || q->f[k] < prima - prima / 10)) {
        torna++;
      }
      prima = q->f[k];
      for (j = 0; j < diversi; j++) {
        if (q->f[k] <= alt[j] + alt[j] / 20 && q->f[k] >= alt[j] - alt[j] / 20) {
          nuovo = 0;
        }
      }
      if (nuovo) {
        alt[diversi++] = q->f[k];
      }
    }
  }
  if (rumori > 0) {
    if (q->c[kn] & 0x80) {
      return dur > 900 ? "CYMB" : (fmin >= 0x2000 ? "HIHT" : "SNAR");
    }
    if (scende && q->f[t1] < 0x0900 && dur < 700 && (dur < 260 || q->f[t1] * 10 < q->f[t0] * 8)) {
      return "KICK";
    }
    if (dur < 260 && rumori >= 2) {
      return "SNAR";
    }
    if (dur < 300 && (q->c[t1] & 0x70) == 0x10) {
      return "TOM";
    }
  }
  if (scende && diversi >= 3 && q->f[t1] * 10 < q->f[t0] * 6) {
    return q->f[t1] < 0x0900 ? "KICK" : "TOM";
  }
  f = q->f[t1];
  if (campana) {
    return f < 0x0c00 ? "GONG" : "BELL";
  }
  if ((onde & 0x02) != 0) {
    return "SYNC";
  }
  if (diversi >= 3 && torna >= 3) {
    return "CHRD";
  }
  if (diversi == 2 && torna >= 3 && fmax * 10 < fmin * 19) {
    return "CHRD";
  }
  if (fmin < 0x0900 && !dolce) {
    return "BASS";
  }
  if (pizzico && f >= 0x0c00 && fmax * 10 > f * 19 && q->f[t0] == fmax) {
    return "BELL";
  }
  stretto = pwmin < 0x0280 || pwmax > 0x0d80;
  quadra = pwmin >= 0x0680 && pwmax <= 0x0980;
  mossa = pwmax - pwmin > 0x60;
  onde = q->c[t1] & 0x70;
  if (onde == 0x10) {
    if (pizzico) {
      return dur <= 260 ? "XYLO" : (dur <= 800 ? "MARI" : "VIBR");
    }
    return a < 3 && f >= 0x2300 ? "WHIS" : "FLUT";
  }
  if (onde == 0x20) {
    if (pizzico) {
      return dur <= 200 ? "PIZZ" : "GUIT";
    }
    if (a >= 5) {
      return re >= 10 && dolce ? "PAD" : (f < 0x0d00 ? "CELL" : "VIOL");
    }
    return f < 0x0d00 ? "HORN" : "TRUM";
  }
  if (onde == 0x40) {
    if (pizzico) {
      if (stretto) {
        return dur <= 400 ? "BANJ" : "HRPS";
      }
      return dur <= 160 ? "MARI" : "PIAN";
    }


    if (a >= 2 && a <= 10 && q->banda * 2 > q->n && (quadra || stretto)) {
      return quadra ? "FLUT" : (f < 0x0d00 ? "HORN" : "TRUM");
    }
    if (dolce) {
      return re >= 10 || mossa ? "PAD" : (stretto ? "OBOE" : "CLAR");
    }
    if (mossa) {
      return a >= 5 ? "VIOL" : "LEAD";
    }
    if (stretto) {
      return "OBOE";
    }
    return a >= 3 ? (quadra ? "CLAR" : "SAXO") : "ORGA";
  }

  if (pizzico) {
    return onde == 0x50 ? "GUIT" : "EPIA";
  }
  return a >= 3 ? "BRAS" : "HARM";
}

extern const uint8_t *emux_sid_registri(int s) __attribute__((weak));

#define STR_FILE "/instruments.txt"
#define STR_MAX 64
#define STR_DB_MAX 16384

typedef struct {
  unsigned int brano;
  str_suono_t s;
} str_riga_t;

static int let_strumenti = 0;
static str_voce_t str_voci[EMUX_SID_VOCI];
static str_suono_t str_brano[STR_MAX];
static unsigned char str_nuovo[STR_MAX];
static int str_brano_n = 0;
static unsigned int str_firma = 0;
static char str_titolo[72];
static str_riga_t *str_db = NULL;
static int str_db_n = 0, str_db_cap = 0;
static int str_db_troppi = 0;
static int str_cambiati = 0;






typedef struct {
  unsigned int brano;
  unsigned short secondi;
  unsigned char sid, voce;
  unsigned char suo;
  char nome[5];
} str_posto_t;

#define STR_MIEI_MAX 512
static str_posto_t *str_posti = NULL;
static int str_posti_n = 0, str_posti_cap = 0;
static str_posto_t str_miei[STR_MIEI_MAX];
static int str_miei_n = 0;
static char str_accanto[512];
static int str_accanto_vecchio = 1;
static int str_accanto_righe = 0, str_accanto_posti = 0;

static int str_db_aggiungi(unsigned int brano, const str_suono_t *s) {
  if (str_db_n >= str_db_cap) {
    const int cap = str_db_cap ? str_db_cap * 2 : 256;
    str_riga_t *p = cap > STR_DB_MAX ? NULL : (str_riga_t *)realloc(str_db, (size_t)cap * sizeof(*p));

    if (p == NULL) {
      str_db_troppi = 1;
      return -1;
    }
    str_db = p;
    str_db_cap = cap;
  }
  str_db[str_db_n].brano = brano;
  str_db[str_db_n].s = *s;
  str_db_n++;
  return 0;
}

static int str_cifra(int c) {
  return c >= '0' && c <= '9' ? c - '0' : (c >= 'a' && c <= 'f' ? c - 'a' + 10 : (c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1));
}


static int str_esa(const char **pp, int max, unsigned int *v) {
  int n = 0, c;

  *v = 0;
  while (n < max && (c = str_cifra((unsigned char)**pp)) >= 0) {
    *v = (*v << 4) | (unsigned int)c;
    (*pp)++;
    n++;
  }
  return n;
}


static int str_numero(const char **pp, int max) {
  int v = 0, cifre = 0;

  while (**pp >= '0' && **pp <= '9' && cifre < 5) {
    v = v * 10 + (**pp - '0');
    (*pp)++;
    cifre++;
  }
  return cifre > 0 && v <= max ? v : -1;
}


static int str_legge_nome(const char **pp, char *nome) {
  int k;

  for (k = 0; k < 4 && **pp > ' ' && **pp != '?' && **pp < 127; k++, (*pp)++) {
    nome[k] = (char)toupper((unsigned char)**pp);
  }
  nome[k] = '\0';
  return k;
}


static int str_legge_posto(const char *p, str_posto_t *q) {
  int n;

  memset(q, 0, sizeof(*q));
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  if (str_esa(&p, 8, &q->brano) != 8 || q->brano == 0) {
    return 0;
  }
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  if (*p != '@') {
    return 0;
  }
  p++;
  if ((n = str_numero(&p, EMUX_SID_VOCI / 3)) < 1) {
    return 0;
  }
  q->sid = (unsigned char)n;
  if (*p == '.') {
    p++;
    if ((n = str_numero(&p, 3)) < 1) {
      return 0;
    }
    q->voce = (unsigned char)n;
  }
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  if (*p >= '0' && *p <= '9' && p[strspn(p, "0123456789")] == ':') {
    const int m = str_numero(&p, 999);

    if (m < 0 || *p != ':') {
      return 0;
    }
    p++;
    if ((n = str_numero(&p, 59)) < 0) {
      return 0;
    }
    q->secondi = (unsigned short)(60 * m + n);
    while (*p == ' ' || *p == '\t') {
      p++;
    }
  }
  return str_legge_nome(&p, q->nome) > 0;
}

static void str_posti_aggiungi(const str_posto_t *q) {
  if (str_posti_n >= str_posti_cap) {
    const int cap = str_posti_cap ? str_posti_cap * 2 : 64;
    str_posto_t *p = cap > STR_DB_MAX ? NULL : (str_posto_t *)realloc(str_posti, (size_t)cap * sizeof(*p));

    if (p == NULL) {
      return;
    }
    str_posti = p;
    str_posti_cap = cap;
  }
  str_posti[str_posti_n++] = *q;
}



static void str_miei_prendi(void) {
  int i, suo;

  str_miei_n = 0;
  for (suo = 1; suo >= 0; suo--) {
    for (i = 0; i < str_posti_n && str_firma != 0 && str_miei_n < STR_MIEI_MAX; i++) {
      if (str_posti[i].brano == str_firma && str_posti[i].suo == suo) {
        str_miei[str_miei_n++] = str_posti[i];
      }
    }
  }
}


static const char *str_nome_scritto(int voce) {
  const str_posto_t *m = NULL;
  int i, ora;

  if (str_miei_n == 0) {
    return NULL;
  }
  ora = lettore_secondi();
  for (i = 0; i < str_miei_n; i++) {
    const str_posto_t *q = &str_miei[i];

    if (q->sid != voce / 3 + 1 || (q->voce != 0 && q->voce != voce % 3 + 1) || q->secondi > ora) {
      continue;
    }
    if (m == NULL || (q->suo != m->suo ? q->suo > m->suo : ((q->voce != 0) != (m->voce != 0) ? q->voce != 0 : q->secondi >= m->secondi))) {
      m = q;
    }
  }
  return m != NULL ? m->nome : NULL;
}


static int str_legge_riga(const char *p, unsigned int *brano, str_suono_t *s) {
  unsigned int v;
  int k;

  memset(s, 0, sizeof(*s));
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  if (*p == '*') {
    *brano = 0;
    p++;
  } else if (str_esa(&p, 8, brano) != 8) {
    return 0;
  }
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  if (str_esa(&p, 4, &v) != 4 || *p != '-') {
    return 0;
  }
  s->ad = (unsigned char)(v >> 8);
  s->sr = (unsigned char)v;
  p++;
  while (s->on < STR_ONDE && str_esa(&p, 2, &v) == 2) {
    s->onde[s->on++] = (unsigned char)v;
  }
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  k = str_legge_nome(&p, s->nome);
  s->corretto = k > 0 && *p != '?';
  return s->on > 0 && k > 0;
}

static void str_db_leggi_file(const char *percorso, int suo) {
  FILE *fp = fopen(percorso, "r");
  char riga[128];
  int corretti = 0;
  const int prima = str_db_n, posti = str_posti_n;

  if (fp == NULL) {
    return;
  }
  while (!str_db_troppi && fgets(riga, sizeof(riga), fp) != NULL) {
    unsigned int brano;
    str_suono_t s;
    str_posto_t q;
    const int intera = strchr(riga, '\n') != NULL;

    if (riga[0] == '#' || riga[0] == ';') {

    } else if (str_legge_riga(riga, &brano, &s)) {
      corretti += s.corretto;
      str_db_aggiungi(brano, &s);
    } else if (str_legge_posto(riga, &q)) {
      q.suo = (unsigned char)suo;
      str_posti_aggiungi(&q);
    }
    if (!intera) {
      int c;

      while ((c = fgetc(fp)) != EOF && c != '\n') {
      }
    }
  }
  fclose(fp);
  printf("[STRUM] %s: %d strumenti, %d coi nomi corretti a mano, %d nomi di SID\n", percorso, str_db_n - prima, corretti, str_posti_n - posti);
}




static void str_db_leggi(void) {
  if (str_accanto_vecchio) {
    str_accanto_vecchio = 0;
    str_db_n = 0;
    str_db_troppi = 0;
    str_posti_n = 0;
    if (str_accanto[0]) {
      str_db_leggi_file(str_accanto, 0);
    }
    str_accanto_righe = str_db_n;
    str_accanto_posti = str_posti_n;
  }
  str_db_n = str_accanto_righe;
  str_db_troppi = str_db_n >= STR_DB_MAX;
  str_posti_n = str_accanto_posti;
  str_db_leggi_file(STR_FILE, 1);
}



static void str_accanto_a(const char *percorso) {
  const char *barra = percorso != NULL ? strrchr(percorso, '/') : NULL;
  const char *dentro = percorso;

  str_accanto[0] = '\0';
  if (barra == NULL) {
    return;
  }
  if (strncmp(percorso, "SD:", 3) == 0) {
    dentro += 3;
  } else if (percorso[0] != '/' && strncmp(percorso, "USB", 3) != 0 && strncmp(percorso, "NAS:", 4) != 0) {
    return;
  }
  if (barra == dentro) {
    return;
  }
  if ((size_t)(barra - percorso) + sizeof(STR_FILE) <= sizeof(str_accanto)) {
    memcpy(str_accanto, percorso, (size_t)(barra - percorso));
    memcpy(str_accanto + (barra - percorso), STR_FILE, sizeof(STR_FILE));
  }
}

static int str_uguali(const str_suono_t *a, const str_suono_t *b) {
  return a->on == b->on && memcmp(a->onde, b->onde, STR_ONDE) == 0;
}

static int str_lontani(const str_suono_t *a, const str_suono_t *b) {
  return abs((a->ad >> 4) - (b->ad >> 4)) + abs((a->ad & 15) - (b->ad & 15)) + abs((a->sr >> 4) - (b->sr >> 4)) + abs((a->sr & 15) - (b->sr & 15));
}


static void str_battezza(const str_voce_t *q, str_suono_t *s, int *gia_scritto) {
  int i, meglio = 1000, scelto = -1;
  const char *indovinato = str_indovina(q);
  const int basso = strcmp(indovinato, "BASS") == 0;

  *gia_scritto = 0;
  for (i = 0; i < str_db_n; i++) {
    const str_riga_t *r = &str_db[i];
    int d;

    if (!str_uguali(&r->s, s)) {
      continue;
    }
    d = str_lontani(&r->s, s);
    if (r->brano == str_firma && d == 0) {
      *gia_scritto = 1;
      d = -100;
    } else if (r->brano == 0 ? d != 0 : basso || d > 3) {
      continue;
    } else {
      d += r->brano != 0;
    }
    if (r->s.corretto && d <= meglio) {
      meglio = d;
      scelto = i;
    }
  }
  snprintf(s->nome, sizeof(s->nome), "%s", scelto >= 0 ? str_db[scelto].s.nome : indovinato);
  s->corretto = scelto >= 0;
}


static void str_salva(void) {
  FILE *fp;
  int i, k, nuovi = 0;

  for (i = 0; i < str_brano_n; i++) {
    nuovi += str_nuovo[i];
  }
  if (nuovi == 0 || str_firma == 0 || str_db_troppi) {
    return;
  }
  fp = fopen(STR_FILE, "r");
  if (fp != NULL) {
    int ultimo = '\n';

    if (fseek(fp, -1L, SEEK_END) == 0) {
      ultimo = fgetc(fp);
    }
    fclose(fp);
    fp = fopen(STR_FILE, "a");
    if (fp != NULL && ultimo != '\n' && ultimo != EOF) {
      fputc('\n', fp);
    }
  } else {
    fp = fopen(STR_FILE, "w");
    if (fp != NULL) {
      fprintf(fp, "# BMC64-NG: the instruments of the SID Player (key I). One per line: SONG SOUND NAME.\n"
                  "# A name with ? is a guess. Write the right one, 4 letters without the ?, and the player uses it;\n"
                  "# with * in place of SONG it is used for every song.\n"
                  "# SONG @4 TRUM names the whole SID 4, SONG @4.2 TRUM only its voice 2, SONG @4 1:08 TRUM from 1:08 on.\n");
    }
  }
  if (fp == NULL) {
    printf("[STRUM] %s non si scrive\n", STR_FILE);
    return;
  }
  fprintf(fp, "# %s\n", str_titolo);
  for (i = 0; i < str_brano_n; i++) {
    str_suono_t *s = &str_brano[i];

    if (!str_nuovo[i]) {
      continue;
    }
    str_nuovo[i] = 0;
    fprintf(fp, "%08X %02X%02X-", str_firma, s->ad, s->sr);
    for (k = 0; k < s->on; k++) {
      fprintf(fp, "%02X", s->onde[k]);
    }
    fprintf(fp, " %s?\n", s->nome);
    {
      str_suono_t scritto = *s;

      scritto.corretto = 0;
      str_db_aggiungi(str_firma, &scritto);
    }
  }
  if (fclose(fp) != 0) {
    printf("[STRUM] %s non si scrive\n", STR_FILE);
    return;
  }
  printf("[STRUM] %d strumenti nuovi in %s: %s\n", nuovi, STR_FILE, str_titolo);
}


static void str_voci_da_capo(void) {
  int i;

  memset(str_voci, 0, sizeof(str_voci));
  for (i = 0; i < EMUX_SID_VOCI; i++) {
    str_voci[i].n = -1;
    str_voci[i].gate = 1;
  }
}





static int str_db_vecchio = 1;

static void str_dal_file(void) {
  if (str_db_vecchio) {
    str_salva();
    str_db_vecchio = 0;
    str_db_leggi();
    str_firma = 0;
    str_brano_n = 0;
  }
}


void ui_lettore_sid_menu(int aperto) {
  if (aperto) {
    str_salva();
    str_db_vecchio = 1;
    if (strncmp(str_accanto, "NAS:", 4) != 0) {
      str_accanto_vecchio = 1;
    }
  } else if (emux_sid_quanti_brani() > 0) {
    str_dal_file();
  }
}


static void str_altro_brano(unsigned int firma) {
  str_salva();
  str_brano_n = 0;
  str_firma = firma;
  str_miei_prendi();
  str_voci_da_capo();
  snprintf(str_titolo, sizeof(str_titolo), "%s - %s", firma ? emux_sid_chi_suona(0) : "", firma ? emux_sid_chi_suona(1) : "");
  str_cambiati = 1;
}


static void str_nota_letta(str_voce_t *q) {
  str_suono_t s;
  int i, scritto;

  str_impronta(q, &s);
  if (s.on == 0) {
    q->n = -2;
    return;
  }
  for (i = 0; i < str_brano_n; i++) {
    if (str_uguali(&str_brano[i], &s) && str_lontani(&str_brano[i], &s) == 0) {
      break;
    }
  }
  if (i == str_brano_n) {
    str_battezza(q, &s, &scritto);
    if (str_brano_n < STR_MAX) {
      str_brano[str_brano_n] = s;
      str_nuovo[str_brano_n++] = !scritto;
    }
  } else {
    s = str_brano[i];
  }
  if (strcmp(q->nome, s.nome) != 0) {
    snprintf(q->nome, sizeof(q->nome), "%s", s.nome);
    str_cambiati = 1;
  }
  q->n = -2;
}


static void str_quadro(int sid) {
  const unsigned int firma = sid_durata_firma();
  int i;

  if (!let_strumenti || emux_sid_registri == NULL) {
    return;
  }
  if (firma != str_firma) {
    str_altro_brano(firma);
  }
  for (i = 0; i < 3 * sid && i < EMUX_SID_VOCI; i++) {
    const uint8_t *r = emux_sid_registri(i / 3) + 7 * (i % 3);
    str_voce_t *q = &str_voci[i];
    const int gate = r[4] & 1;
    const char *scritto = gate && (!q->gate || q->n == -1) ? str_nome_scritto(i) : NULL;

    if (scritto != NULL) {
      if (strcmp(q->nome, scritto) != 0) {
        snprintf(q->nome, sizeof(q->nome), "%s", scritto);
        str_cambiati = 1;
      }
      q->n = -2;
    } else if (gate && !q->gate) {
      if (q->n > 1) {
        str_nota_letta(q);
      }
      q->n = 0;
      q->accesa = 0;
      q->banda = 0;
    }
    q->gate = (unsigned char)gate;
    q->zitta = gate ? 0 : q->zitta + 1;
    if (q->zitta == 150 && q->nome[0]) {
      q->nome[0] = '\0';
      str_cambiati = 1;
    }
    if (q->n < 0) {
      continue;
    }
    if (q->n <= 1) {
      q->ad = r[5];
      q->sr = r[6];
    }
    q->c[q->n] = r[4];
    q->f[q->n] = (unsigned short)(r[0] | (r[1] << 8));
    q->pw[q->n] = (unsigned short)((r[2] | (r[3] << 8)) & 0xfff);
    q->accesa += (signed char)gate;
    {
      const uint8_t *chip = emux_sid_registri(i / 3);

      q->banda += (chip[0x17] >> (i % 3) & 1) != 0 && chip[0x17] >= 0x80 && (chip[0x18] & 0x70) == 0x20;
    }
    if (++q->n == STR_QUADRI) {
      str_nota_letta(q);
    }
  }
}



static int str_righe(void) {
  const int voce = let_col + let_gap, sid = let_col + let_gap_sid;

  if (voce >= 34 && sid >= 34) {
    return 1;
  }
  return (2 * voce >= 33 && sid >= 33) || !let_due_righe ? 2 : 3;
}



static int str_posto(void) {
  return let_due_righe ? 3 : 2;
}

static void str_disegna(void) {
  const int righe = str_righe();
  const int y0 = let_y_basso + 4 + 10 * (str_posto() - righe);
  const int spente = emux_sid_voci_mute();
  int i;

  str_cambiati = 0;
  if (!let_mostra_vu) {
    return;
  }
  ui_draw_rect_buf(let_ax, y0, let_aw, 10 * righe - 2, LET_NERO, 1, ui_fb, ui_fb_pitch);
  for (i = 0; i < 3 * lettore_sid; i++) {
    const int v = i % 3;
    const char *n = str_voci[i].nome;
    const int largo = (int)strlen(n) * 8;
    const int da = lettore_x(i / 3, 0), a = da + 3 * let_col + 2 * let_gap - largo;
    int x = lettore_x(i / 3, v) + let_col / 2 - largo / 2;

    if (a < da) {
      x = (da + a) / 2;
    } else if (x < da) {
      x = da;
    } else if (x > a) {
      x = a;
    }
    if (largo > 0) {
      lettore_testo(n, x, y0 + 10 * (righe == 1 ? 0 : (righe == 2 ? v == 1 : v)), (spente & (1 << i)) ? LET_ROSSO : LET_GRIGIO);
    }
  }
}


const char *ui_lettore_sid_nome(int voce) {
  return let_strumenti && voce >= 0 && voce < EMUX_SID_VOCI ? str_voci[voce].nome : "";
}


int ui_lettore_sid_strumenti(void) {
  let_strumenti = !let_strumenti && emux_sid_registri != NULL;
  if (let_strumenti) {
    str_dal_file();
    str_voci_da_capo();
    str_cambiati = 1;
  }
  let_ridisegna = 1;
  return let_strumenti;
}




static const char *lettore_modello_di_tutti(void) {
  const char *primo = emux_sid_modello(0);
  int s;

  if (lettore_sid < 2 || primo == NULL || (!let_due_righe && lettore_sid % 2 != 0)) {
    return NULL;
  }
  for (s = 1; s < lettore_sid; s++) {
    const char *m = emux_sid_modello(s);

    if (m == NULL || strcmp(m, primo) != 0) {
      return NULL;
    }
  }
  return primo;
}

static void lettore_disegna_tutto(void) {
  char riga[48];
  int s, v;
  int brano = emux_sid_quale_brano();
  int quanti = emux_sid_quanti_brani();
  const char *di_tutti;

  memset(ui_fb, LET_NERO, ui_fb_h * ui_fb_pitch);
  lettore_geometria();
  di_tutti = lettore_modello_di_tutti();
  memset(lettore_etichetta, 0, sizeof(lettore_etichetta));
  memset(lettore_modelli, 0, sizeof(lettore_modelli));
  if (let_mostra_info) {
    lettore_testo(emux_sid_chi_suona(0), -1, let_ay + 6, LET_BIANCO);
    lettore_testo(emux_sid_chi_suona(1), -1, let_ay + 17, LET_GRIGIO);

    lettore_testo_in_mezzo(emux_sid_chi_suona(2), let_ay + 28,
                           LET_GRIGIO_SCURO, 11 * 8);
  }
  for (s = 0; s < lettore_sid; s++) {
    for (v = 0; v < 3 && let_mostra_vu && (!let_strumenti || str_righe() < str_posto()); v++) {
      snprintf(riga, sizeof(riga), "%d", v + 1);

      lettore_testo(riga, lettore_x(s, v) + let_col / 2 - 4,
                    let_y_basso + 4,
                    (emux_sid_voci_mute() & (1 << (s * 3 + v)))
                        ? LET_ROSSO : menu_sid_numeri() == 2 ? LET_GIALLO : LET_GRIGIO_SCURO);
    }





    {
      const char *modello = emux_sid_modello(s);
      int passo = 3 * let_col + 2 * let_gap + let_gap_sid;
      char sotto[16];
      char solo[8];

      lettore_modelli[s] = modello;
      riga[0] = 0;
      sotto[0] = 0;








      {
        const int lato = emux_sid_lato(s);
        char l[3] = { 0, 0, 0 };

        if (lato >= 0 && lato <= 2) {
          l[0] = ' ';
          l[1] = "LCR"[lato];
        }
        snprintf(solo, sizeof(solo), "%d%s", s + 1, l);
        if (modello != NULL) {
          snprintf(riga, sizeof(riga), "%d %s%s", s + 1, modello, l);
          if (((int)strlen(riga) + 1) * 8 > passo) {
            if (let_due_righe) {
              snprintf(riga, sizeof(riga), "%d%s", s + 1, l);
              snprintf(sotto, sizeof(sotto), "%s", modello);
            } else {
              snprintf(riga, sizeof(riga), "%s", modello);
            }
          }
        } else {
          snprintf(riga, sizeof(riga), "%d%s", s + 1, l);
        }
      }
      if (sotto[0]) {
        snprintf(lettore_etichetta[s], sizeof(lettore_etichetta[s]), "%s %s",
                 riga, sotto);
      } else {
        snprintf(lettore_etichetta[s], sizeof(lettore_etichetta[s]), "%s", riga);
      }
      if (di_tutti != NULL) {
        snprintf(riga, sizeof(riga), "%s", solo);
        sotto[0] = 0;
      } else if (let_due_righe && !sotto[0] && modello != NULL) {
        snprintf(riga, sizeof(riga), "%s", solo);
        snprintf(sotto, sizeof(sotto), "%s", modello);
      }
      if (riga[0] && let_mostra_vu && !let_strumenti) {
        lettore_testo(riga, lettore_x(s, 1) + let_col / 2 - (int)strlen(riga) * 4,
                      let_y_basso + 14, menu_sid_numeri() == 1 ? LET_GIALLO : LET_GRIGIO);
      }
      if (sotto[0] && let_mostra_vu && !let_strumenti) {
        lettore_testo(sotto, lettore_x(s, 1) + let_col / 2 - (int)strlen(sotto) * 4,
                      let_y_basso + 24, LET_GRIGIO);
      }
    }
  }
  if (let_strumenti) {
    str_disegna();
  } else if (di_tutti != NULL && let_mostra_vu) {
    lettore_testo(di_tutti, -1, let_y_basso + (let_due_righe ? 24 : 14), LET_GRIGIO);
  }
  if (brano > 0) {
    snprintf(riga, sizeof(riga), "TUNE %d OF %d", brano, quanti);
  } else {
    snprintf(riga, sizeof(riga), "DEFAULT TUNE (%d IN FILE)", quanti);
  }




  {
    const int mono = emux_canali != NULL ? emux_canali() : -1;
    const char *lati = mono < 0 ? "" : mono ? "MONO" : "STEREO";
    const int passo = bmc_velocita_sid_voluta != NULL ? bmc_velocita_sid_voluta() : 100;
    char canali[24];
    const char *mezzo = let_domanda_visibile ? let_domanda : let_avviso_visibile ? let_avviso : NULL;
    const int y = lettore_riga_in_basso();
    const int sinistra = let_ax + lettore_bordo;
    const int fine = mezzo != NULL ? let_ax + (let_aw + (int)strlen(mezzo) * 8) / 2 : sinistra + (int)strlen(riga) * 8;
    int destra;

    canali[0] = '\0';
    if (passo != 100) {
      snprintf(canali, sizeof(canali), "%d%% ", passo);
    }
    snprintf(canali + strlen(canali), sizeof(canali) - strlen(canali), "%s%s", bmc_riverbero_qui() ? "REV " : "", lati);
    destra = let_ax + let_aw - lettore_bordo - (int)strlen(canali) * 8;
    if (fine + 8 > destra) {
      snprintf(canali, sizeof(canali), "%s", lati);
      destra = let_ax + let_aw - lettore_bordo - (int)strlen(canali) * 8;
    }
    if (mezzo == NULL && lettore_dice_la_a() && destra - fine >= LET_A_LUNGA + 16) {
      lettore_testo(LET_A_TESTO, fine + (destra - fine - LET_A_LUNGA) / 2, y, LET_GRIGIO);
    }
    if (canali[0] && fine + 8 <= destra) {
      lettore_testo(canali, destra, y, LET_GRIGIO);
    }
    if (mezzo != NULL) {
      lettore_testo(mezzo, -1, y, LET_GIALLO);
    } else {
      lettore_testo(riga, sinistra, y, LET_GRIGIO);
    }
  }
  lettore_disegna_tempo();
  if (let_volume_visibile) {
    lettore_disegna_volume();
  } else if (let_motore_visibile) {
    lettore_disegna_motore();
  }
  lettore_disegna_colonne();
}

int ui_lettore_sid_a_schermo(void) {
  return lettore_mostrato;
}






















#define LET_JOY_INSIEME_US 200000UL
#define LET_JOY_TARDI_US 300000UL
static int let_joy[5];
static int let_joy_fuoco_usato[5];
static unsigned long let_joy_fuoco_da[5];
static int let_joy_dir_attesa[5];
static unsigned long let_joy_dir_da[5];
static int let_joy_pausa_attesa[5];


static void lettore_joy_fa(int porta, int funzione, const char *cosa) {



  (void)porta;
  (void)cosa;

  emu_quick_func_interrupt(funzione);
}

static void lettore_joy_file(int porta, int dir) {
  lettore_joy_fa(porta, dir == 0x08 ? BTN_ASSIGN_SID_FILE_NEXT : BTN_ASSIGN_SID_FILE_PREV,
                 dir == 0x08 ? "file dopo" : "file prima");
}

static void lettore_joy_brano(int porta, int dir) {
  let_joy_fuoco_usato[porta] = 1;
  lettore_joy_fa(porta, dir == 0x08 ? BTN_ASSIGN_SID_NEXT : BTN_ASSIGN_SID_PREV,
                 dir == 0x08 ? "brano dopo" : "brano prima");
}



static void lettore_joy_scadenze(void) {
  unsigned long adesso, eta;
  int p;

  for (p = 1; p <= 4; p++) {
    if (!let_joy_dir_attesa[p] && !let_joy_pausa_attesa[p]) {
      continue;
    }
    if (!lettore_mostrato || ui_enabled) {
      let_joy_dir_attesa[p] = 0;
      let_joy_pausa_attesa[p] = 0;
      continue;
    }
    adesso = circle_get_ticks();
    eta = adesso - let_joy_dir_da[p];
    if (let_joy_dir_attesa[p] && eta >= LET_JOY_INSIEME_US) {
      if (eta < LET_JOY_INSIEME_US + LET_JOY_TARDI_US) {
        lettore_joy_file(p, let_joy_dir_attesa[p]);
      }
      let_joy_dir_attesa[p] = 0;
    }
    eta = adesso - let_joy_fuoco_da[p];
    if (let_joy_pausa_attesa[p] && eta >= LET_JOY_INSIEME_US) {
      let_joy_pausa_attesa[p] = 0;
      if (eta < LET_JOY_INSIEME_US + LET_JOY_TARDI_US) {
        lettore_joy_fa(p, BTN_ASSIGN_SID_PAUSA, "pausa");
      }
    }
  }
}

int ui_lettore_sid_joy(int porta, int tipo, int valore) {
  int prima, ora, giu, su;
  unsigned long adesso;

  if (porta < 1 || porta > 4) {
    return 0;
  }
  if (!lettore_mostrato || ui_enabled) {
    let_joy[porta] = 0;
    let_joy_fuoco_usato[porta] = 0;
    let_joy_dir_attesa[porta] = 0;
    let_joy_pausa_attesa[porta] = 0;
    return 0;
  }
  lettore_joy_scadenze();
  prima = let_joy[porta];
  if (tipo == PENDING_EMU_JOY_TYPE_ABSOLUTE) {
    ora = valore;
  } else if (tipo == PENDING_EMU_JOY_TYPE_OR) {
    ora = prima | valore;
  } else if (tipo == PENDING_EMU_JOY_TYPE_AND) {
    ora = prima & valore;
  } else {
    return 1;
  }
  ora &= 0x1f;
  let_joy[porta] = ora;
  giu = ora & ~prima;
  su = prima & ~ora;
  adesso = circle_get_ticks();
  if (giu & 0x10) {
    if (let_joy_pausa_attesa[porta]) {
      let_joy_pausa_attesa[porta] = 0;
      lettore_joy_fa(porta, BTN_ASSIGN_SID_PAUSA, "pausa");
    }
    let_joy_fuoco_usato[porta] = 0;
    let_joy_fuoco_da[porta] = adesso;
    if (let_joy_dir_attesa[porta]) {
      lettore_joy_brano(porta, let_joy_dir_attesa[porta]);
      let_joy_dir_attesa[porta] = 0;
    } else if (prima & 0x0c) {
      let_joy_fuoco_usato[porta] = 1;
    }
  }
  if (giu & 0x0c) {
    int dir = (giu & 0x08) ? 0x08 : 0x04;
    if (ora & 0x10) {
      lettore_joy_brano(porta, dir);
    } else if (let_joy_pausa_attesa[porta]) {
      let_joy_pausa_attesa[porta] = 0;
      lettore_joy_brano(porta, dir);
    } else {
      if (let_joy_dir_attesa[porta]) {
        lettore_joy_file(porta, let_joy_dir_attesa[porta]);
      }
      let_joy_dir_attesa[porta] = dir;
      let_joy_dir_da[porta] = adesso;
    }
  }
  if (giu & 0x03) {
    if (ora & 0x10) {
      let_joy_fuoco_usato[porta] = 1;
    }
    lettore_joy_fa(porta, (giu & 0x01) ? BTN_ASSIGN_VOLUME_SU : BTN_ASSIGN_VOLUME_GIU,
                   (giu & 0x01) ? "volume su" : "volume giu");
  }
  if ((su & 0x10) && !let_joy_fuoco_usato[porta]) {
    if (adesso - let_joy_fuoco_da[porta] >= LET_JOY_INSIEME_US) {
      lettore_joy_fa(porta, BTN_ASSIGN_SID_PAUSA, "pausa");
    } else {
      let_joy_pausa_attesa[porta] = 1;
    }
  }



  return 1;
}



void ui_lettore_sid_joy_attese(void);
void ui_lettore_sid_joy_attese(void) {
  lettore_joy_scadenze();
}



int ui_lettore_sid_mostra(int cosa) {
  int *f = cosa == 0 ? &let_mostra_vu
                     : (cosa == 1 ? &let_mostra_tempo : &let_mostra_info);

  *f = !*f;
  let_ridisegna = 1;
  return *f;
}



void ui_lettore_sid_mostra_metti(int cosa, int si) {
  if (cosa == 3) {
    let_strumenti = si && emux_sid_registri != NULL;
    str_voci_da_capo();
    str_cambiati = 1;
  } else {
    *(cosa == 0 ? &let_mostra_vu : cosa == 1 ? &let_mostra_tempo : &let_mostra_info) = si != 0;
  }
  let_ridisegna = 1;
}

void ui_lettore_sid_da_rifare(void) {
  let_ridisegna = 1;
}


void ui_lettore_sid_avviso(const char *testo) {
  snprintf(let_avviso, sizeof(let_avviso), "%s", testo);
  let_avviso_visibile = 1;
  let_avviso_da = circle_get_ticks();
  let_avviso_us = LET_AVVISO_US;
  let_ridisegna = 1;
}


void ui_lettore_sid_avviso_lungo(const char *testo) {
  ui_lettore_sid_avviso(testo);
  let_avviso_us = 4 * LET_AVVISO_US;
}




void ui_lettore_sid_domanda(const char *testo) {
  if (testo == NULL) {
    if (!let_domanda_visibile) {
      return;
    }
    let_domanda_visibile = 0;
  } else {
    if (let_domanda_visibile && strcmp(let_domanda, testo) == 0) {
      return;
    }
    snprintf(let_domanda, sizeof(let_domanda), "%s", testo);
    let_domanda_visibile = 1;
  }
  let_ridisegna = 1;
}






static int ui_radio_tick(void);

int ui_lettore_sid_pausa_tick(void) {


  if (ui_fb != NULL && !ui_enabled && !lettore_mostrato && lettore_sid > 0) {
    if (radio_sid_attiva()) {
      return ui_radio_tick();
    }
    lettore_geometria();
    lettore_tavolozza();
    let_ridisegna = 0;
    lettore_disegna_tutto();
    circle_show_fbl(FB_LAYER_UI);
    lettore_spegne_vic();
    overlay_lettore_sid(1);
    ui_showing = 1;
    lettore_mostrato = 1;
    return 1;
  }
  if (ui_fb == NULL || ui_enabled || !lettore_mostrato || !ui_showing) {
    return 0;
  }
  if (let_avviso_visibile &&
      circle_get_ticks() - let_avviso_da >= let_avviso_us) {
    let_avviso_visibile = 0;
    let_ridisegna = 1;
  }
  if (!let_ridisegna) {
    return 0;
  }
  let_ridisegna = 0;
  lettore_disegna_tutto();
  return 1;
}




int ui_cima_conferma(int ok_id) {
  struct menu_item *it;

  if (!ui_enabled || current_menu < 0) {
    return 0;
  }
  for (it = menu_roots[current_menu].first_child; it != NULL; it = it->next) {
    if (it->id == MENU_CONFIRM_OK && it->sub_id == ok_id) {
      return 1;
    }
  }
  return 0;
}



void ui_lettore_sid_motore(const char *testo) {
  snprintf(let_motore, sizeof(let_motore), "%s", testo);
  let_motore_visibile = 1;
  let_motore_quadri = LET_MOTORE_QUADRI;
  let_volume_visibile = 0;
  let_ridisegna = 1;
}


int ui_lettore_sid_quanti(void) {
  return lettore_mostrato ? lettore_sid : 0;
}








static void lettore_salto_ferma(void) {
  let_salto_pausa = 0;
  if (let_salto_fino >= 0) {
    emux_sid_corsa(0);
    let_salto_fino = -1;
  }
}



void ui_lettore_sid_file_nuovo(const char *percorso) {
  lettore_salto_ferma();
  lettore_tempo_riparte();
  let_riparte = 1;
  str_accanto_a(percorso);
  str_accanto_vecchio = 1;
  str_db_vecchio = 1;
  str_dal_file();
}



























int ui_lettore_sid_salta(int secondi) {
  int ora, dove, da, volo;
  unsigned long clk0 = 0;

  if (!lettore_mostrato) {
    return -1;
  }
  volo = emux_sid_foto_in_volo();
  ora = volo >= 0 ? volo : lettore_secondi();
  dove = (let_salto_fino >= 0 ? let_salto_fino : ora) + secondi;
  if (dove < 0) {
    dove = 0;
  }
  da = emux_sid_foto_cerca(dove);
  if (da >= 0 && (dove < ora || da > ora || (dove == 0 && secondi < 0)) &&
      emux_sid_foto_torna(da, &clk0) == 0) {
    let_clk0 = clk0;
    let_secondi_scritti = -1;
    ora = da;
    if (dove == 0) {
      printf("[SID] riavvolto allo 0:00 dalla fotografia, senza reset\n");
    }
  } else if (dove < ora || (dove == 0 && secondi < 0)) {
    emux_sid_brano(0);
    lettore_tempo_riparte();
    let_riparte = 1;
    ora = 0;
  }
  if (dove <= ora && !let_salto_pausa) {
    lettore_salto_ferma();
    return dove;
  }
  let_salto_brano = emux_sid_quale_brano();
  let_salto_fino = dove;
  emux_sid_corsa(1);
  return dove;
}




int ui_lettore_sid_salta_in_pausa(int secondi) {
  int dove;

  let_salto_pausa = 1;
  dove = ui_lettore_sid_salta(secondi);
  if (dove < 0) {
    let_salto_pausa = 0;
  }
  return dove;
}


int ui_lettore_sid_salto_in_pausa(void) {
  return let_salto_pausa && let_salto_fino >= 0;
}


int ui_lettore_sid_pausa_attesa_via(void) {
  const int c_era = let_salto_pausa && let_salto_fino >= 0;

  let_salto_pausa = 0;
  return c_era;
}
































#define RADIO_SEGNO (-77)
static unsigned radio_ver_disegnata;
static int radio_era_mp3 = -1;
static int radio_secondi_scritti = -2;
static char radio_ora_scritta[40];









#define RADIO_BANDE 6
#define RADIO_COLONNE_BANDE (2 * RADIO_BANDE)
#define RADIO_BORDO 12



#define radio_bande_spente 0

static int rb_x0, rb_col, rb_gap, rb_gap_lr;

static void radio_bande_geometria(void) {
  const int spazio = let_aw - 2 * RADIO_BORDO;
  int c = 40;

  while (c > 3 && RADIO_COLONNE_BANDE * c + 2 * (RADIO_BANDE - 1) * (c / 4) + c > spazio) {
    c--;
  }
  rb_col = c;
  rb_gap = c / 4;
  rb_gap_lr = spazio - RADIO_COLONNE_BANDE * c - 2 * (RADIO_BANDE - 1) * rb_gap;
  rb_x0 = let_ax + RADIO_BORDO;
}


static int radio_x_banda(int i) {
  const int gruppo = RADIO_BANDE * rb_col + (RADIO_BANDE - 1) * rb_gap;

  return rb_x0 + (i / RADIO_BANDE) * (gruppo + rb_gap_lr) + (i % RADIO_BANDE) * (rb_col + rb_gap);
}


static int radio_mezzo_gruppo(int canale) {
  const int gruppo = RADIO_BANDE * rb_col + (RADIO_BANDE - 1) * rb_gap;

  return rb_x0 + canale * (gruppo + rb_gap_lr) + gruppo / 2;
}

static void radio_disegna_bande(void) {
  int i, seg;

  radio_bande_geometria();
  for (i = 0; i < RADIO_COLONNE_BANDE; i++) {
    const int x = radio_x_banda(i);

    for (seg = 0; seg < let_seg; seg++) {
      const int y = let_y_basso - (seg + 1) * let_seg_passo;
      ui_draw_rect_buf(x, y, rb_col, let_seg_h,
                       radio_mp3_muto(i / RADIO_BANDE) ? LET_GRIGIO_SCURO :
                       lettore_colore(seg, seg < lettore_acceso[i], lettore_picco[i] > 0 && seg == lettore_picco[i] - 1),
                       1, ui_fb, ui_fb_pitch);
    }
  }
}








static const char *const radio_tagli[RADIO_BANDE] = { "100", "250", "630", "1K6", "5K", "20K" };



#define radio_tagli_spenti 0



static int radio_tagli_si(void) {
  return !radio_tagli_spenti && rb_col + rb_gap >= 3 * 8 + 2;
}


static int radio_y_lettere(void) {
  return radio_tagli_si() ? let_y_basso + 14 : let_y_basso + 4;
}

static void radio_disegna_tagli(void) {
  int i;

  if (!radio_tagli_si()) {
    return;
  }
  for (i = 0; i < RADIO_COLONNE_BANDE; i++) {
    const char *t = radio_tagli[i % RADIO_BANDE];

    lettore_testo(t, radio_x_banda(i) + rb_col / 2 - (int)strlen(t) * 4, let_y_basso + 4, LET_GRIGIO_SCURO);
  }
}


static int radio_muti(void) {
  return (radio_mp3_muto(0) ? 1 : 0) | (radio_mp3_muto(1) ? 2 : 0);
}
static int radio_muti_disegnati = 0;


static int radio_colonne(int mp3) {
  return mp3 && !radio_bande_spente ? RADIO_COLONNE_BANDE : 3 * lettore_sid;
}

static void radio_disegna_colonne(int mp3) {
  int s, v, seg;
  const int spente = mp3 ? (radio_mp3_muto(0) ? 1 : 0) | (radio_mp3_muto(1) ? 4 : 0)
                         : emux_sid_voci_mute();

  if (!let_mostra_vu) {
    return;
  }
  if (mp3 && !radio_bande_spente) {
    radio_disegna_bande();
    return;
  }
  for (s = 0; s < lettore_sid; s++) {
    for (v = 0; v < 3; v++) {
      const int i = s * 3 + v;
      const int x = lettore_x(s, v);

      if (mp3 && v == 1) {
        continue;
      }
      for (seg = 0; seg < let_seg; seg++) {
        const int y = let_y_basso - (seg + 1) * let_seg_passo;
        ui_draw_rect_buf(x, y, let_col, let_seg_h,
                         (spente & (1 << i)) ? LET_GRIGIO_SCURO :
                         lettore_colore(seg, seg < lettore_acceso[i],
                                        lettore_picco[i] > 0 && seg == lettore_picco[i] - 1),
                         1, ui_fb, ui_fb_pitch);
      }
    }
  }
}






#define RADIO_RIGA_ORA 39








#define radio_formato_destra 12



















#define radio_data_sinistra 24
#define radio_tempo_x 12
#define radio_stazione_sinistra 8














#define radio_titolo_margine 12



static int radio_righe_max(void) {
  const int m = (let_aw - 2 * radio_titolo_margine) / 8;

  return m > 63 ? 63 : (m < 8 ? 8 : m);
}


static void radio_disegna_nome(const char *nome) {
  char b[64];

  snprintf(b, sizeof(b), "%.*s", radio_righe_max(), nome != NULL ? nome : "");
  lettore_testo(b, -1, let_ay + 6, LET_BIANCO);
}



static int radio_x_data(int n) {
  const int margine = 11 * 8;
  int x = let_ax + margine + ((let_aw - 2 * margine) - n * 8) / 2 - radio_data_sinistra;

  if (x < let_ax + radio_tempo_x + 6 * 8) {
    x = let_ax + radio_tempo_x + 6 * 8;
  }
  return x;
}


static int radio_x_stazione(int n) {
  int x;

  if (n > let_aw / 8) {
    n = let_aw / 8;
  }
  x = let_ax + (let_aw - n * 8) / 2 - radio_stazione_sinistra;
  return x < let_ax ? let_ax : x;
}



static void radio_riga_stazione(char *riga, int y) {
  int x;

  if ((int)strlen(riga) > radio_righe_max()) {
    riga[radio_righe_max()] = '\0';
  }
  x = radio_x_stazione((int)strlen(riga));
  if (x < let_ax + radio_titolo_margine) {
    x = let_ax + radio_titolo_margine;
  }
  lettore_testo(riga, x, y, LET_GRIGIO);
}

static void radio_disegna_titolo(const char *t) {
  char r1[64], r2[64];
  const int max = radio_righe_max();
  const int n = (int)strlen(t);
  int k;

  if (n <= max || max < 8) {
    lettore_testo(t, -1, let_ay + 17, LET_GRIGIO);
    return;
  }
  for (k = max; k > max / 2 && t[k] != ' '; k--) {
  }
  if (t[k] != ' ') {
    k = max;
  }
  snprintf(r1, sizeof(r1), "%.*s", k, t);
  while (t[k] == ' ') {
    k++;
  }
  snprintf(r2, sizeof(r2), "%.*s", max, t + k);
  lettore_testo(r1, -1, let_ay + 17, LET_GRIGIO);
  lettore_testo(r2, -1, let_ay + 28, LET_GRIGIO);
}
































































































































































































































































static void radio_disegna_ora(int mp3) {
  char t[12], d[40], f[24];


  const int s = mp3 ? radio_sid_secondi() : lettore_secondi();
  const int max = (let_aw - 2 * 11 * 8) / 8;
  const int y = let_ay + RADIO_RIGA_ORA;
  const char *o = d;
  int n;

  radio_sid_ora(d, sizeof(d));
  ui_draw_rect_buf(let_ax, y, let_aw, 10, LET_NERO, 1, ui_fb, ui_fb_pitch);
  if (let_mostra_tempo && s >= 0) {
    snprintf(t, sizeof(t), "%02d:%02d", (s / 60) % 100, s % 60);
    lettore_testo(t, let_ax + radio_tempo_x, y, LET_GRIGIO);
  }
  if ((int)strlen(o) > max && strlen(o) > 4) {
    o += 4;
  }
  if ((int)strlen(o) > max && strlen(o) >= 8) {
    o += strlen(o) - 8;
  }
  if (let_mostra_info) {

    char b[48];

    snprintf(b, sizeof(b), "%.*s", max < 0 ? 0 : (max > 47 ? 47 : max), o);
    lettore_testo(b, radio_x_data((int)strlen(b)), y, LET_GRIGIO);
  }
  if (mp3) {
    radio_sid_formato(f, sizeof(f));
  } else {
    snprintf(f, sizeof(f), "%s", emux_sid_quanti_brani() > 0 ? emux_sid_velocita() : "");
  }
  n = (int)strlen(f);
  if (let_mostra_info && n > 0 && n <= 10) {


    int x = let_ax + let_aw - radio_formato_destra - n * 8;
    if (x < let_ax + let_aw - 11 * 8) {
      x = let_ax + let_aw - 11 * 8;
    }
    lettore_testo(f, x, y, LET_GRIGIO);
  }
  radio_secondi_scritti = s;
  snprintf(radio_ora_scritta, sizeof(radio_ora_scritta), "%s", d);
}


static void radio_disegna_basso(void) {
  char riga[96], m[64];
  const char *st = radio_sid_stato();
  const int y = lettore_riga_in_basso();

  ui_draw_rect_buf(let_ax, y, let_aw, 9, LET_NERO, 1, ui_fb, ui_fb_pitch);
  if (let_domanda_visibile) {
    lettore_testo(let_domanda, -1, y, LET_GIALLO);
  } else if (let_avviso_visibile) {
    lettore_testo(let_avviso, -1, y, LET_GIALLO);
  } else if (st[0] != '\0') {
    lettore_testo(st, -1, y, LET_GIALLO);
  } else {
    radio_sid_meteo(m, sizeof(m));
    if (m[0] != '\0') {
      snprintf(riga, sizeof(riga), "STATION %d OF %d   %s", radio_sid_quale() + 1, radio_sid_quante(), m);
    } else {
      snprintf(riga, sizeof(riga), "STATION %d OF %d", radio_sid_quale() + 1, radio_sid_quante());
    }
    if (lettore_dice_la_a() && ((int)strlen(riga) * 8 + let_aw) / 2 + 8 <= let_aw - lettore_bordo - LET_A_LUNGA) {
      lettore_testo(LET_A_TESTO, let_ax + let_aw - lettore_bordo - LET_A_LUNGA, y, LET_GRIGIO);
    }
    radio_riga_stazione(riga, y);
  }
}

static void radio_disegna_tutto(int mp3) {
  char riga[160];
  int s, v;
  const char *di_tutti;

  memset(ui_fb, LET_NERO, ui_fb_h * ui_fb_pitch);
  lettore_geometria();
  di_tutti = !mp3 && emux_sid_quanti_brani() > 0 ? lettore_modello_di_tutti() : NULL;
  memset(lettore_etichetta, 0, sizeof(lettore_etichetta));
  memset(lettore_modelli, 0, sizeof(lettore_modelli));
  if (let_mostra_info) {
    radio_disegna_nome(radio_sid_nome());
    radio_sid_brano(riga, sizeof(riga));
    radio_disegna_titolo(riga);
  }
  radio_disegna_ora(mp3);
  if (let_mostra_vu && mp3 && !radio_bande_spente) {
    radio_bande_geometria();
    radio_disegna_tagli();

    lettore_testo("L", radio_mezzo_gruppo(0) - 4, radio_y_lettere(), radio_mp3_muto(0) ? LET_ROSSO : LET_GRIGIO_SCURO);
    lettore_testo("R", radio_mezzo_gruppo(1) - 4, radio_y_lettere(), radio_mp3_muto(1) ? LET_ROSSO : LET_GRIGIO_SCURO);
  } else if (let_mostra_vu && mp3) {
    lettore_testo("L", lettore_x(0, 0) + let_col / 2 - 4, let_y_basso + 4, radio_mp3_muto(0) ? LET_ROSSO : LET_GRIGIO_SCURO);
    lettore_testo("R", lettore_x(0, 2) + let_col / 2 - 4, let_y_basso + 4, radio_mp3_muto(1) ? LET_ROSSO : LET_GRIGIO_SCURO);
  }
  for (s = 0; let_mostra_vu && !mp3 && s < lettore_sid; s++) {
    for (v = 0; v < 3 && (!let_strumenti || str_righe() < str_posto()); v++) {
      snprintf(riga, sizeof(riga), "%d", v + 1);
      lettore_testo(riga, lettore_x(s, v) + let_col / 2 - 4, let_y_basso + 4,
                    (emux_sid_voci_mute() & (1 << (s * 3 + v))) ? LET_ROSSO : LET_GRIGIO_SCURO);
    }
    if (emux_sid_quanti_brani() > 0) {
      const char *modello = emux_sid_modello(s);

      lettore_modelli[s] = modello;
      if (modello != NULL) {
        snprintf(riga, sizeof(riga), "%d %s", s + 1, modello);
        if (((int)strlen(riga) + 1) * 8 > 3 * let_col + 2 * let_gap + let_gap_sid) {
          snprintf(riga, sizeof(riga), "%s", modello);
        }
        snprintf(lettore_etichetta[s], sizeof(lettore_etichetta[s]), "%s", riga);
        if (di_tutti != NULL) {
          snprintf(riga, sizeof(riga), "%d", s + 1);
        }
        if (!let_strumenti) {
          lettore_testo(riga, lettore_x(s, 1) + let_col / 2 - (int)strlen(riga) * 4, let_y_basso + 14, LET_GRIGIO);
        }
      }
    }
  }
  if (let_strumenti && !mp3) {
    str_disegna();
  } else if (di_tutti != NULL && let_mostra_vu) {
    lettore_testo(di_tutti, -1, let_y_basso + (let_due_righe ? 24 : 14), LET_GRIGIO);
  }
  radio_disegna_basso();
  if (let_volume_visibile) {
    lettore_disegna_volume();
  } else if (let_motore_visibile) {
    lettore_disegna_motore();
  }
  radio_disegna_colonne(mp3);
  let_secondi_scritti = RADIO_SEGNO;
}


static int ui_radio_tick(void) {
  int livello[EMUX_SID_VOCI];
  int quanti, i, s, mp3;
  int cambiato = 0;
  char d[40];

  menu_radio_quadro();
  radio_sid_quadro();
  mp3 = radio_sid_mp3();
  if (!mp3) {
    radio_sid_fine_brano(lettore_secondi_in_tutto(), menu_sid_durata_ora());
  }
  menu_shader_lettore(1);
  emux_sid_drive_zitti(1);
  for (i = 0; i < EMUX_SID_VOCI; i++) {
    livello[i] = 0;
  }
  if (mp3) {
    int lr[2];

    if (!radio_bande_spente) {
      radio_sid_bande(livello);
    } else {
      radio_sid_livelli(lr);
      livello[0] = lr[0];
      livello[2] = lr[1];
    }
    quanti = 1;
  } else {
    quanti = emux_sid_livelli(livello);
    if (quanti <= 0) {
      quanti = 1;
      for (i = 0; i < EMUX_SID_VOCI; i++) {
        livello[i] = 0;
      }
    } else {
      str_quadro(quanti);
    }
  }
  memcpy(lettore_livelli, livello, sizeof(lettore_livelli));
  lettore_livelli_c = quanti;
  if (lettore_mostrato && (!ui_showing || let_secondi_scritti != RADIO_SEGNO)) {
    lettore_mostrato = 0;
  }
  if (quanti != lettore_sid || mp3 != radio_era_mp3) {
    lettore_sid = quanti;
    radio_era_mp3 = mp3;
    memset(lettore_acceso, 0, sizeof(lettore_acceso));
    memset(lettore_picco, 0, sizeof(lettore_picco));
    lettore_mostrato = 0;
  }
  if (!lettore_mostrato) {
    lettore_geometria();
  }

  for (i = 0; i < radio_colonne(mp3); i++) {
    int n = (livello[i] * let_seg + 128) / 256;
    if (n > let_seg) {
      n = let_seg;
    }
    if (n >= lettore_acceso[i]) {
      if (n != lettore_acceso[i]) {
        cambiato = 1;
      }
      lettore_acceso[i] = n;
    } else {
      lettore_acceso[i] -= (lettore_acceso[i] - n + 1) / 2;
      cambiato = 1;
    }
    if (lettore_acceso[i] >= lettore_picco[i]) {
      if (lettore_picco[i] != lettore_acceso[i]) {
        cambiato = 1;
      }
      lettore_picco[i] = lettore_acceso[i];
      lettore_picco_tempo[i] = 15;
    } else if (--lettore_picco_tempo[i] <= 0) {
      lettore_picco[i]--;
      lettore_picco_tempo[i] = 1;
      cambiato = 1;
    }
  }
  for (s = 0; !mp3 && s < lettore_sid; s++) {
    if (emux_sid_quanti_brani() > 0 && emux_sid_modello(s) != lettore_modelli[s]) {
      let_ridisegna = 1;
    }
  }
  if (!lettore_mostrato || let_ridisegna || radio_sid_versione() != radio_ver_disegnata ||
      (!mp3 && lettore_brano != emux_sid_quale_brano()) ||
      (mp3 && radio_muti() != radio_muti_disegnati)) {
    let_ridisegna = 0;
    radio_muti_disegnati = radio_muti();
    if (!lettore_mostrato) {

      let_volume_tasti = menu_tasti_volume;
      let_volume_visibile = 0;
      let_motore_visibile = 0;
    }
    radio_ver_disegnata = radio_sid_versione();
    lettore_tavolozza();
    radio_disegna_tutto(mp3);
    circle_show_fbl(FB_LAYER_UI);
    lettore_spegne_vic();
    overlay_lettore_sid(1);
    ui_showing = 1;
    lettore_mostrato = 1;
    lettore_brano = emux_sid_quale_brano();
    return 1;
  }
  radio_sid_ora(d, sizeof(d));
  if ((mp3 ? radio_sid_secondi() : lettore_secondi()) != radio_secondi_scritti || strcmp(d, radio_ora_scritta) != 0) {
    radio_disegna_ora(mp3);
    cambiato = 1;
  }
  if (menu_tasti_volume != let_volume_tasti) {
    let_volume_tasti = menu_tasti_volume;
    let_volume_da = circle_get_ticks();
    let_volume_visibile = 1;
    let_motore_visibile = 0;
    lettore_disegna_volume();
    cambiato = 1;
  } else if (let_volume_visibile) {
    if (lettore_volume() != let_volume_scritto) {
      lettore_disegna_volume();
      cambiato = 1;
    }
    if (circle_get_ticks() - let_volume_da >= LET_VOL_US) {
      let_volume_visibile = 0;
      lettore_cancella_volume();
      cambiato = 1;
    }
  }
  if (let_motore_visibile && --let_motore_quadri <= 0) {
    let_motore_visibile = 0;
    if (!let_volume_visibile) {
      lettore_cancella_volume();
    }
    cambiato = 1;
  }
  if (let_avviso_visibile && circle_get_ticks() - let_avviso_da >= let_avviso_us) {
    let_avviso_visibile = 0;
    let_ridisegna = 1;
  }
  lettore_la_a_scade();
  if (let_strumenti && str_cambiati && !mp3) {
    str_disegna();
    cambiato = 1;
  }
  if (cambiato) {
    radio_disegna_colonne(mp3);
    return 1;
  }
  return 0;
}

extern void menu_sid_pausa_di_nuovo(void);
extern void menu_sid_lista_quadro(int secondi);
extern void menu_attesa_quadro(void);
int ui_lettore_sid_tick(void) {
  int livello[EMUX_SID_VOCI];
  int quanti;
  int i;
  int cambiato = 0;

  if (bmc_velocita_sid_quadro != NULL) {
    bmc_velocita_sid_quadro();
  }




  menu_attesa_quadro();
  menu_sid_lista_quadro(lettore_mostrato ? lettore_secondi_in_tutto() : -1);
  lettore_joy_scadenze();


  if (emux_sid_foto_andata_male()) {
    const int in_pausa = let_salto_pausa && let_salto_fino >= 0 && emux_sid_quale_brano() == let_salto_brano;

    lettore_salto_ferma();
    lettore_tempo_riparte();
    if (in_pausa) {
      menu_sid_pausa_di_nuovo();
      let_ridisegna = 1;
    }
  }
  lettore_giro_quadro();



  if (let_salto_fino >= 0 && emux_sid_foto_in_volo() < 0 &&
      lettore_secondi() >= let_salto_fino) {
    if (let_salto_pausa && emux_sid_quanti_brani() > 0) {
      menu_sid_pausa_di_nuovo();
      let_ridisegna = 1;
    }
    lettore_salto_ferma();
  }
  if (ui_fb == NULL || ui_enabled) {
    return 0;
  }




  if (radio_sid_attiva()) {
    return ui_radio_tick();
  }
  menu_sid_macchina_tick();
  for (i = 0; i < EMUX_SID_VOCI; i++) {
    livello[i] = -1;
  }
  quanti = emux_sid_livelli(livello);
  memcpy(lettore_livelli, livello, sizeof(lettore_livelli));
  lettore_livelli_c = quanti;
  if (quanti <= 0) {
    lettore_salto_ferma();
    if (lettore_mostrato) {
      memset(ui_fb, TRANSPARENT_COLOR, ui_fb_h * ui_fb_pitch);
      circle_hide_fbl(FB_LAYER_UI);
      lettore_rimette_vic();
      ui_showing = 0;
      lettore_mostrato = 0;
    }


    overlay_lettore_sid(0);
    lettore_tempo_riparte();
    menu_shader_lettore(0);
    menu_sid_numeri_da_capo();


    if (emux_sid_voci_mute() != 0) {
      emux_sid_voci_imposta(0);
    }
    emux_sid_drive_zitti(0);
    if (str_firma != 0) {
      str_altro_brano(0);
    }
    return 0;
  }
  str_quadro(quanti);




  if (lettore_mostrato && lettore_brano == emux_sid_quale_brano() && !emu_sid_in_pausa &&
      emux_sid_foto_in_volo() < 0 && !lettore_aspetta_reset()) {
    const int s = lettore_secondi();

    if (s != let_foto_ultima) {
      let_foto_ultima = s;
      emux_sid_foto_chiedi(s, let_clk0);
    }
  }


  menu_shader_lettore(1);

  emux_sid_drive_zitti(1);





  if (lettore_mostrato && !ui_showing) {
    lettore_mostrato = 0;
  }
  if (quanti != lettore_sid) {
    lettore_sid = quanti;
    memset(lettore_acceso, 0, sizeof(lettore_acceso));
    memset(lettore_picco, 0, sizeof(lettore_picco));
    lettore_mostrato = 0;
  }
  if (!lettore_mostrato) {
    lettore_geometria();
  }
  for (i = 0; i < 3 * lettore_sid; i++) {
    int n = (livello[i] * let_seg + 128) / 256;
    if (n > let_seg) {
      n = let_seg;
    }






    if (n >= lettore_acceso[i]) {
      if (n != lettore_acceso[i]) {
        cambiato = 1;
      }
      lettore_acceso[i] = n;
    } else {
      lettore_acceso[i] -= (lettore_acceso[i] - n + 1) / 2;
      cambiato = 1;
    }

    if (lettore_acceso[i] >= lettore_picco[i]) {
      if (lettore_picco[i] != lettore_acceso[i]) {
        cambiato = 1;
      }
      lettore_picco[i] = lettore_acceso[i];
      lettore_picco_tempo[i] = 15;
    } else if (--lettore_picco_tempo[i] <= 0) {
      lettore_picco[i]--;
      lettore_picco_tempo[i] = 1;
      cambiato = 1;
    }
  }
  {
    int s;

    for (s = 0; s < lettore_sid; s++) {
      if (emux_sid_modello(s) != lettore_modelli[s]) {



        let_ridisegna = 1;
      }
    }
  }


  if (!lettore_mostrato || let_ridisegna ||
      lettore_brano != emux_sid_quale_brano()) {
    let_ridisegna = 0;
    if (lettore_brano != emux_sid_quale_brano()) {
      lettore_tempo_riparte();
      if (emux_sid_quale_brano() != let_salto_brano) {
        lettore_salto_ferma();
      }
    }
    if (!lettore_mostrato) {

      let_volume_tasti = menu_tasti_volume;
      let_volume_visibile = 0;
      let_motore_visibile = 0;
    }
    lettore_tavolozza();
    lettore_disegna_tutto();






    circle_show_fbl(FB_LAYER_UI);
    lettore_spegne_vic();
    overlay_lettore_sid(1);
    ui_showing = 1;
    lettore_mostrato = 1;
    lettore_brano = emux_sid_quale_brano();
    return 1;
  }
  if (let_salto_fino >= 0) {


    if (lettore_secondi() != let_secondi_scritti) {
      lettore_disegna_tempo();
      return 1;
    }
    return 0;
  }
  if (lettore_secondi() != let_secondi_scritti) {
    lettore_disegna_tempo();
    cambiato = 1;
  }
  if (menu_tasti_volume != let_volume_tasti) {

    let_volume_tasti = menu_tasti_volume;
    let_volume_da = circle_get_ticks();
    let_volume_visibile = 1;
    let_motore_visibile = 0;
    lettore_disegna_volume();
    cambiato = 1;
  } else if (let_volume_visibile) {
    if (lettore_volume() != let_volume_scritto) {
      lettore_disegna_volume();
      cambiato = 1;
    }
    if (circle_get_ticks() - let_volume_da >= LET_VOL_US) {
      let_volume_visibile = 0;
      lettore_cancella_volume();
      cambiato = 1;
    }
  }


  if (let_motore_visibile && --let_motore_quadri <= 0) {
    let_motore_visibile = 0;
    if (!let_volume_visibile) {
      lettore_cancella_volume();
    }
    cambiato = 1;
  }

  if (let_avviso_visibile &&
      circle_get_ticks() - let_avviso_da >= let_avviso_us) {
    let_avviso_visibile = 0;
    let_ridisegna = 1;
  }
  lettore_la_a_scade();
  if (let_strumenti && str_cambiati) {
    str_disegna();
    cambiato = 1;
  }
  if (cambiato) {
    lettore_disegna_colonne();
    return 1;
  }
  return 0;
}


static void ui_lettore_sid_sonda(void) {
  int l[EMUX_SID_VOCI];
  int c;
  int i;
  int x, y;
  long opachi = 0;
  long accesi = 0;
  long fuori = 0;
  long bianchi = 0;

  for (i = 0; i < EMUX_SID_VOCI; i++) {
    l[i] = -1;
  }



  if (lettore_mostrato) {
    memcpy(l, lettore_livelli, sizeof(l));
    c = lettore_livelli_c;
  } else {
    c = emux_sid_livelli(l);
  }
  if (ui_fb != NULL) {
    for (y = 0; y < ui_fb_h; y++) {
      for (x = 0; x < ui_fb_w; x++) {
        uint8_t p = ui_fb[y * ui_fb_pitch + x];
        if (p != TRANSPARENT_COLOR) {
          opachi++;
        }
        if (p == LET_VERDE || p == LET_GIALLO || p == LET_ROSSO) {
          accesi++;
        }
        if (lettore_mostrato && p != LET_NERO &&
            p != TRANSPARENT_COLOR &&
            (x < let_ax || x >= let_ax + let_aw ||
             y < let_ay || y >= let_ay + let_ah)) {
          fuori++;
        }
        if (lettore_mostrato && p == LET_BIANCO) {
          bianchi++;
        }
      }
    }
  }
  printf("[VU] c=%d mostrato=%d livelli %d %d %d | %d %d %d | %d %d %d"
         " segmenti %d %d %d | %d %d %d opachi=%ld%% accesi=%ld %dx%d"
         " menu=%d osd=%d area %d,%d %dx%d fuori=%ld bianchi=%ld"
         " audio %d/%u vis=%d vic=%d comp=%u clk=%lu\n",
         c, lettore_mostrato, l[0], l[1], l[2], l[3], l[4], l[5],
         l[6], l[7], l[8],
         lettore_acceso[0], lettore_acceso[1], lettore_acceso[2],
         lettore_acceso[3], lettore_acceso[4], lettore_acceso[5],
         ui_fb ? opachi * 100 / ((long)ui_fb_w * ui_fb_h) : -1L, accesi,
         ui_fb_w, ui_fb_h, (int)ui_enabled, ui_osd_attivo(),
         let_ax, let_ay, let_aw, let_ah, fuori, bianchi,
         raspi_snd_restart, raspi_snd_restarts, ui_showing,
         vic_showing, fbl_composizioni,
         emux_orologio_cpu());
  printf("[VU] etichette: '%s' '%s' '%s'\n", lettore_etichetta[0],
         lettore_etichetta[1], lettore_etichetta[2]);

  printf("[VU] lati: %d %d %d %d\n", emux_sid_lato(0), emux_sid_lato(1),
         emux_sid_lato(2), emux_sid_lato(3));
  if (c >= 4) {
    printf("[VU] sid4: livelli %d %d %d etichetta '%s'\n", l[9], l[10],
           l[11], lettore_etichetta[3]);
  }


  if (c > 4) {
    int s;

    for (s = 4; s < c && s < EMUX_SID_MAX; s++) {
      printf("[VU] sid%d: livelli %d %d %d etichetta '%s' lato %d\n", s + 1,
             l[s * 3], l[s * 3 + 1], l[s * 3 + 2], lettore_etichetta[s],
             emux_sid_lato(s));
    }
  }



  printf("[VU] geometria col=%d gap=%d gap_sid=%d margine=%d due_righe=%d"
         " fine=%d area=%d volume_y=%d etichette_y=%d fondo_y=%d\n",
         let_col, let_gap, let_gap_sid, let_x0 - let_ax, let_due_righe,
         lettore_x(lettore_sid - 1, 2) + let_col - let_ax, let_aw,
         let_vol_y - let_ay, let_y_basso + 14 - let_ay, lettore_riga_in_basso() - let_ay);
  printf("[VU] tasti: spente=%03x vu=%d tempo=%d info=%d drive_zitti=%d avviso=%d '%s'"
         " secondi=%d salto=%d\n",
         emux_sid_voci_mute(), let_mostra_vu, let_mostra_tempo,
         let_mostra_info, emux_sid_drive_zitti_ora(), let_avviso_visibile, let_avviso,
         lettore_secondi(), let_salto_fino);
}












static struct menu_item *ui_voce_prima_di_esc = NULL;
static void ui_riporta_voce_prima_di_esc(void);
static void ui_traverse(void);










static void ui_tasti_del_menu_alzati(void) {
  ui_key_action = ACTION_None;
  ui_key_ticks = 0;
  ui_key_ticks_next = 0;
  ui_key_ticks_repeats = 0;
  ui_key_ticks_repeats_next = 0;
  keyboard_shift = 0;
  ui_commodore_down = 0;
}

static void ui_toggle(void) {





  if (ui_enabled) {
    ui_riporta_voce_prima_di_esc();
  }




  joy_alza_tutto();
  emux_alza_la_tastiera();
  vkbd_tasti_alzati();
  ui_tasti_del_menu_alzati();
  ui_enabled = 1 - ui_enabled;
  ui_si_scrive = 0;
  {


    extern void menu_standard_nel_menu(int aperto);
    menu_standard_nel_menu(ui_enabled);
  }
  if (!ui_enabled) {
    ui_esc_chiude_tutto = 0;
  }
  ui_campo_aperto = NULL;
  ui_campo_avvisa = NULL;
  ui_tasti_scritti = 0;

  if (ui_enabled) {
    ui_mouse_sessione_apri();
  } else {
    ui_mouse_sessione_chiudi();
  }

  lettore_mostrato = 0;
  lettore_rimette_vic();
  if (ui_enabled) {


    ui_stato_normale();
    ui_voce_prima_di_esc = NULL;
    ui_alt = 0;
    ui_ctrl = 0;
    {


      extern void voci_disco1_aggiorna_tutte(void);
      voci_disco1_aggiorna_tutte();
    }
    emux_trap_main_loop_ui();
  }
}






int ui_esc_chiude_tutto = 0;

void ui_pop_all_and_toggle() {






  if (ui_enabled && ui_campo_aperto != NULL && ui_campo_lascia(ui_campo_aperto)) {
    return;
  }
  while (current_menu > 0) {
    ui_pop_menu();
  }
  ui_toggle();
}

void menu_vel_ascolto(unsigned long us);
static void cursor_pos_updated() {

  ui_voce_prima_di_esc = NULL;
  ui_campo_toccato = NULL;
  ui_campo_chiudi(0);
  ui_campo_avvisa = NULL;
  ui_invio_reset();
  // Tell listener
  if (menu_roots[current_menu].cursor_listener_func) {

     unsigned long ascolto_da = circle_get_ticks();
     menu_roots[current_menu].cursor_listener_func(&menu_roots[current_menu],
                                                   menu_cursor[current_menu]);
     menu_vel_ascolto(circle_get_ticks() - ascolto_da);
  }
}

static struct menu_item *ui_item_at_index(struct menu_item *node,
                                          int target_index, int *index) {
  while (node != NULL) {
    if (*index == target_index) {
      return node;
    }

    *index = *index + 1;
    if (node->type == FOLDER && node->is_expanded &&
        node->first_child != NULL) {
      struct menu_item *item = ui_item_at_index(node->first_child,
                                                target_index, index);
      if (item != NULL) {
        return item;
      }
    }
    node = node->next;
  }

  return NULL;
}

static int ui_cursor_is_selectable(int index) {
  int current_index = 0;
  struct menu_item *item = ui_item_at_index(
      menu_roots[current_menu].first_child, index, &current_index);
  if (item == NULL || item->disabled) {
    return 0;
  }



  return item->type != DIVIDER &&
         item->type != READ_ONLY_HEADING &&
         item->type != READ_ONLY_DESCRIPTION;
}

static void ui_traverse_children(struct menu_item *node, int *index);





void ui_menu_fit_height(int max_rows) {
  struct menu_item *node = menu_roots[current_menu].first_child;
  int n = 0;

  while (node != NULL) {
    n++;
    node = node->next;
  }
  if (n > max_rows) {
    n = max_rows;
  }
  if (ui_menu_altezza(n) > menu_roots[current_menu].menu_height) {

    menu_roots[current_menu].menu_height = ui_menu_altezza(n);
    menu_roots[current_menu].menu_rows = n;
    menu_window_bottom[current_menu] = menu_window_top[current_menu] +
        ui_menu_visible_rows(menu_roots[current_menu].menu_height,
                             ui_menu_row_gap);





    node = menu_roots[current_menu].first_child;
    while (node != NULL) {
      node->menu_height = menu_roots[current_menu].menu_height;
      node = node->next;
    }
  }
}





static void ui_sync_cursor_item(void) {
  int h = menu_window_bottom[current_menu] - menu_window_top[current_menu];
  int idx = 0;

  if (h <= 0) {
    h = 1;
  }
  if (menu_cursor[current_menu] < menu_window_top[current_menu]) {
    menu_window_top[current_menu] = menu_cursor[current_menu];
  } else if (menu_cursor[current_menu] >= menu_window_bottom[current_menu]) {
    menu_window_top[current_menu] = menu_cursor[current_menu] - h + 1;
  }
  if (menu_window_top[current_menu] < 0) {


  menu_cursor_item[current_menu] = NULL;
  menu_window_top[current_menu] = 0;
  }
  menu_window_bottom[current_menu] = menu_window_top[current_menu] + h;

  menu_cursor_item[current_menu] = NULL;
  ui_traverse_children(menu_roots[current_menu].first_child, &idx);
}




static int ui_riga_della_voce(struct menu_item *node,
                              const struct menu_item *v, int *index) {
  while (node != NULL) {
    if (node == v) {
      return *index;
    }
    *index = *index + 1;
    if (node->type == FOLDER && node->is_expanded &&
        node->first_child != NULL) {
      int riga = ui_riga_della_voce(node->first_child, v, index);
      if (riga >= 0) {
        return riga;
      }
    }
    node = node->next;
  }
  return -1;
}




static void ui_riporta_voce_prima_di_esc(void) {
  struct menu_item *v = ui_voce_prima_di_esc;
  int index = 0;
  int riga;

  ui_voce_prima_di_esc = NULL;
  if (v == NULL || current_menu != 0) {
    return;
  }
  riga = ui_riga_della_voce(menu_roots[0].first_child, v, &index);
  if (riga < 0 || !ui_cursor_is_selectable(riga)) {
    return;
  }
  menu_cursor[0] = riga;
  ui_traverse();
  ui_sync_cursor_item();
  cursor_pos_updated();
}

void ui_select_first_interactive_item(void) {
  int index = 0;
  int current_index;

  while (1) {
    current_index = 0;
    if (ui_item_at_index(menu_roots[current_menu].first_child, index,
                         &current_index) == NULL) {
      break;
    }
    if (ui_cursor_is_selectable(index)) {
      menu_cursor[current_menu] = index;
      ui_sync_cursor_item();
      return;
    }
    index++;
  }
}

static void ui_move_cursor(int direction) {
  int old_cursor = menu_cursor[current_menu];

  do {
    menu_cursor[current_menu] += direction;
    if (menu_cursor[current_menu] < 0) {
      menu_cursor[current_menu] = 0;
      break;
    }
    if (menu_cursor[current_menu] >= max_index[current_menu]) {
      menu_cursor[current_menu] = max_index[current_menu] - 1;
      break;
    }
  } while (!ui_cursor_is_selectable(menu_cursor[current_menu]));

  if (!ui_cursor_is_selectable(menu_cursor[current_menu])) {
    menu_cursor[current_menu] = old_cursor;
  }

  cursor_pos_updated();
}

static void ui_action(long action) {


  if (action != ACTION_Escape && action != ACTION_Exit) {
    ui_voce_prima_di_esc = NULL;
  }

  ui_azione_in_corso = action;
  ui_action_corpo(action);
  ui_azione_in_corso = ACTION_None;
}








static int ui_campo_lascia(struct menu_item *cur) {
  int menu_prima = current_menu;
  ui_campo_chiudi(0);
  if (cur == NULL || cur != ui_campo_toccato || cur->type != TEXTFIELD ||
      cur->disabled || cur->sub_id == MENU_SUB_SEARCH ||
      cur->sub_id == MENU_SUB_PICK_FILE || cur->id == MENU_WIFI_SSID ||
      cur->textfield_code) {
    return 0;
  }
  ui_campo_toccato = NULL;
  do_on_value_changed(cur);
  return current_menu != menu_prima;
}

static void ui_action_corpo(long action) {
  struct menu_item *cur = menu_cursor_item[current_menu];




  if (cur == NULL) {
    ui_sync_cursor_item();
    cur = menu_cursor_item[current_menu];
    if (cur == NULL && action != ACTION_Escape && action != ACTION_Exit) {
      return;
    }
  }
  switch (action) {
  case ACTION_Up:
  case ACTION_Down:
    if (ui_campo_lascia(cur)) {
      return;
    }
    ui_move_cursor(action == ACTION_Up ? -1 : 1);







    if (menu_cursor[current_menu] < menu_window_top[current_menu] ||
        menu_cursor[current_menu] >= menu_window_bottom[current_menu]) {
      ui_sync_cursor_item();
    }
    break;
  case ACTION_Left:
  case ACTION_MiniLeft:
    if (action == ACTION_Left &&
        menu_roots[current_menu].left_right_listener_func &&
        menu_roots[current_menu].left_right_listener_func(
            &menu_roots[current_menu], cur, 0)) {
      break;
    }
    if (cur->disabled) break;
    if (action == ACTION_Left && cur->type == FOLDER) {

      if (cur->is_expanded) {
        cur->is_expanded = 0;
        do_on_value_changed(menu_cursor_item[current_menu]);
      }
    } else if (cur->type == RANGE) {
      int prima = cur->value;
      if (action == ACTION_MiniLeft)
         cur->value -= cur->ministep;
      else
         cur->value -= cur->step;




      if (cur->value < cur->min) {
        cur->value = cur->min;
      }
      if (cur->value != prima) {
        do_on_value_changed(menu_cursor_item[current_menu]);
      }
    } else if (cur->type == MULTIPLE_CHOICE) {
      int orig = cur->value;
      cur->value -= 1;
      if (cur->value < 0) {
        cur->value = cur->num_choices - 1;
      }



      while (cur->choice_disabled[cur->value] && cur->value != orig) {
        cur->value = (cur->value + cur->num_choices - 1) % cur->num_choices;
      }
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (cur->type == TOGGLE) {
      cur->value = 1 - cur->value;
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (ui_campo_si_scrive(cur)) {
      // Move cursor left
      do {
        cur->value--;
      } while (cur->value > 0 && ((unsigned char)cur->str_value[cur->value] & 0xC0) == 0x80);
      if (cur->value < 0) {
        cur->value = 0;
      }
    }
    break;
  case ACTION_Right:
  case ACTION_MiniRight:
    if (action == ACTION_Right &&
        menu_roots[current_menu].left_right_listener_func &&
        menu_roots[current_menu].left_right_listener_func(
            &menu_roots[current_menu], cur, 1)) {
      break;
    }
    if (cur->disabled) break;
    if (action == ACTION_Right && cur->type == FOLDER) {

      if (!cur->is_expanded) {
        cur->is_expanded = 1;
        do_on_value_changed(menu_cursor_item[current_menu]);
      }
    } else if (cur->type == RANGE) {
      int prima = cur->value;
      if (action == ACTION_MiniRight)
         cur->value += cur->ministep;
      else
         cur->value += cur->step;

      if (cur->value > cur->max) {
        cur->value = cur->max;
      }
      if (cur->value != prima) {
        do_on_value_changed(menu_cursor_item[current_menu]);
      }
    } else if (cur->type == MULTIPLE_CHOICE) {
      int orig = cur->value;
      cur->value += 1;
      if (cur->value >= cur->num_choices) {
        cur->value = 0;
      }
      while (cur->choice_disabled[cur->value] && cur->value != orig) {
        cur->value = (cur->value + 1) % cur->num_choices;
      }
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (cur->type == TOGGLE) {
      cur->value = 1 - cur->value;
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (ui_campo_si_scrive(cur)) {
      // Move cursor right
      if (cur->value < strlen(cur->str_value)) {
        do {
          cur->value++;
        } while (((unsigned char)cur->str_value[cur->value] & 0xC0) == 0x80);
      }
      if (cur->value >= strlen(cur->str_value)) {
        cur->value = strlen(cur->str_value);
      }
    }
    break;
  case ACTION_Return:
    if (cur->disabled) break;
    if (cur->type == FOLDER) {
      cur->is_expanded = 1 - cur->is_expanded;
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (cur->type == CHECKBOX) {
      cur->value = 1 - cur->value;
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (cur->type == TOGGLE) {
      cur->value = 1 - cur->value;
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (cur->type == BUTTON) {
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (cur->type == MULTIPLE_CHOICE) {
      int orig = cur->value;
      ui_valore_prima_invio = orig;
      cur->value += 1;
      if (cur->value >= cur->num_choices) {
        cur->value = 0;
      }



      while (cur->choice_disabled[cur->value] && cur->value != orig) {
        cur->value = (cur->value + 1) % cur->num_choices;
      }
      do_on_value_changed(menu_cursor_item[current_menu]);
    } else if (cur->type == TEXTFIELD) {



      if (!ui_campo_si_scrive(cur) && cur->id != MENU_WIFI_SSID) {
        ui_campo_apri(cur);
        break;
      }
      if (cur == ui_campo_aperto && cur->id == MENU_WIFI_SSID) {
        ui_campo_chiudi(0);
        break;
      }
      ui_campo_chiudi(0);
      ui_campo_toccato = NULL;
      do_on_value_changed(menu_cursor_item[current_menu]);
    }
    break;
  case ACTION_Escape:
    if (cur != NULL && cur == ui_campo_aperto) {
      ui_campo_chiudi(1);
      break;
    }
    if (current_menu > 0) {
      if (osd_active || ui_esc_chiude_tutto) {
        ui_pop_all_and_toggle();
        return;
      }
      ui_pop_menu();
    } else {


      struct menu_item *quick_access = ui_find_item_by_id(
          menu_roots[0].first_child, MENU_QUICK_ACCESS_FOLDER);
      if (quick_access != NULL && cur != quick_access) {


        struct menu_item *toccata = cur;
        ui_focus_item(quick_access);
        cursor_pos_updated();
        ui_voce_prima_di_esc = toccata;
      } else {
        ui_toggle();
      }
    }
    break;
  case ACTION_Exit:
    ui_pop_all_and_toggle();
    break;
  }
}

// queue a key for press/release on the UI loop
void emu_ui_key_interrupt(long key, int pressed) {
  circle_lock_acquire();



  if (pending_ui_key_tail - pending_ui_key_head < PENDING_UI_KEY_SIZE) {
    int i = pending_ui_key_tail & PENDING_UI_KEY_MASK;
    pending_ui_key[i] = key;
    pending_ui_key_pressed[i] = pressed;
    pending_ui_key_tail++;
  }
  circle_lock_release();
}







#define SCORRI_FERMO_US 800000UL
#define SCORRI_PASSO_US 100000UL
#define SCORRI_FINE_US 1200000UL

static int lettere_utf8(const char *s) {
  int n = 0;
  for (; *s != '\0'; s++) {
    if (((unsigned char)*s & 0xC0) != 0x80) {
      n++;
    }
  }
  return n;
}

static const char *salta_lettere_utf8(const char *s, int quante) {
  while (*s != '\0' && quante > 0) {
    s++;
    while (((unsigned char)*s & 0xC0) == 0x80) {
      s++;
    }
    quante--;
  }
  return s;
}




static int lettere_del_nome(const struct menu_item *node, int indent) {
  int colonne = MAX_MENU_STR - 1;
  if (strcmp(node->displayed_value, "(dir)") == 0) {
    int libere = node->menu_width / 8 - indent - 1 - 6;
    if (libere > 0 && libere < colonne) {
      colonne = libere;
    }
  }
  if (strcmp(node->displayed_value, "*") == 0) {
    int libere = node->menu_width / 8 - indent - 1 - 2;
    if (libere > 0 && libere < colonne) {
      colonne = libere;
    }
  }
  return colonne;
}



static void nome_che_scorre(const char *nome, unsigned long trascorso,
                            int finestra, char *buf, size_t n) {
  int oltre = lettere_utf8(nome) - finestra;
  int passo = 0;
  if (oltre > 0) {
    unsigned long giro = SCORRI_FERMO_US +
                         (unsigned long)oltre * SCORRI_PASSO_US + SCORRI_FINE_US;
    unsigned long t = trascorso % giro;
    if (t >= SCORRI_FERMO_US) {
      passo = (int)((t - SCORRI_FERMO_US) / SCORRI_PASSO_US);
      if (passo > oltre) {
        passo = oltre;
      }
    }
  }
  const char *da = salta_lettere_utf8(nome, passo);
  const char *a = salta_lettere_utf8(da, finestra);
  size_t quanti = (size_t)(a - da);
  if (quanti > n - 1) {
    quanti = n - 1;
  }
  memcpy(buf, da, quanti);
  buf[quanti] = '\0';
}

static struct menu_item *scorre_voce;
static int scorre_cursore = -1;
static unsigned long scorre_da;



static int ui_invio_fine_del_nome(struct menu_item *node, unsigned long ora,
                                  int finestra, char *buf, size_t n) {
  int lettere;
  const char *da;
  size_t quanti;
  if (!invio_giu || invio_voce != node || node->nome_lungo == NULL) {
    return 0;
  }
  if (!invio_consumato &&
      ora - invio_da < (unsigned long)ui_browser_tail_delay * 1000UL) {
    return 0;
  }
  invio_consumato = 1;
  lettere = lettere_utf8(node->nome_lungo);
  da = salta_lettere_utf8(node->nome_lungo,
                          lettere > finestra ? lettere - finestra : 0);
  quanti = strlen(da);
  if (quanti > n - 1) {
    quanti = n - 1;
  }
  memcpy(buf, da, quanti);
  buf[quanti] = '\0';
  return 1;
}



static const char *testo_della_voce(struct menu_item *node,
                                    int sotto_il_cursore, int indent, char *buf,
                                    size_t n) {
  int finestra = lettere_del_nome(node, indent);
  const char *intero = node->name;
  if (node->nome_lungo != NULL &&
      strncmp(node->nome_lungo, node->name, strlen(node->name)) == 0) {
    intero = node->nome_lungo;
  }
  if (lettere_utf8(intero) <= finestra) {
    return intero;
  }
  if (!sotto_il_cursore) {
    nome_che_scorre(node->name, 0, finestra, buf, n);
    return buf;
  }
  unsigned long ora = circle_get_ticks();
  if (intero == node->nome_lungo &&
      ui_invio_fine_del_nome(node, ora, finestra, buf, n)) {
    return buf;
  }
  if (invio_riparte) {
    scorre_voce = NULL;
    invio_riparte = 0;
  }
  if (node != scorre_voce || menu_cursor[current_menu] != scorre_cursore) {
    scorre_voce = node;
    scorre_cursore = menu_cursor[current_menu];
    scorre_da = ora;
  }
  nome_che_scorre(intero, ora - scorre_da, finestra, buf, n);
  return buf;
}


























































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































int ui_get_menu_mouse_enabled(void) {
  return ui_mouse_acceso;
}

void ui_set_menu_mouse_enabled(int acceso) {
  ui_mouse_acceso = acceso ? 1 : 0;
  if (!ui_mouse_acceso) {
    ui_mouse_sessione_chiudi();
  } else if (ui_enabled && !ui_mouse_sessione) {
    ui_mouse_sessione_apri();
  }
}

static void ui_mouse_svuota(void) {
  circle_lock_acquire();
  ui_mouse_testa = ui_mouse_coda_fine;
  circle_lock_release();
}

static void ui_mouse_trascina_finita(void) {
  ui_mouse_trascina = NULL;
  ui_mouse_trascina_asse = 0;
  ui_mouse_trascina_dx = 0;
  ui_mouse_trascina_dy = 0;
  ui_mouse_trascina_resto = 0;
}

static void ui_mouse_sessione_apri(void) {
  struct menu_item *p = NULL;

  ui_mouse_svuota();
  ui_mouse_tasti = 0;
  ui_mouse_trascina_finita();
  ui_mouse_visto = 0;
  ui_mouse_sessione = ui_mouse_acceso;

  if (current_menu >= 0) {
    p = menu_roots[current_menu].first_child;
  }
  if (p != NULL && p->menu_width > 0 && p->menu_height > 0) {
    ui_mouse_x = p->menu_left + p->menu_width / 2;
    ui_mouse_y = p->menu_top + p->menu_height / 2;
  } else {
    ui_mouse_x = ui_fb_w / 2;
    ui_mouse_y = ui_fb_h / 2;
  }
}

static void ui_mouse_sessione_chiudi(void) {
  ui_mouse_svuota();
  ui_mouse_sessione = 0;
  ui_mouse_visto = 0;
  ui_mouse_tasti = 0;
  ui_mouse_trascina_finita();
}

static int ui_mouse_somma(int a, int b) {
  long s = (long)a + (long)b;
  if (s > UI_MOUSE_SOMMA_MAX) return UI_MOUSE_SOMMA_MAX;
  if (s < -UI_MOUSE_SOMMA_MAX) return -UI_MOUSE_SOMMA_MAX;
  return (int)s;
}


static void ui_mouse_metti(unsigned tasti, int dx, int dy, int rotella) {
  struct ui_mouse_evento *e;

  circle_lock_acquire();
  if (ui_mouse_testa != ui_mouse_coda_fine) {
    e = &ui_mouse_eventi[(ui_mouse_coda_fine - 1U) & (UI_MOUSE_CODA - 1U)];
    if (e->tasti == tasti) {
      e->dx = ui_mouse_somma(e->dx, dx);
      e->dy = ui_mouse_somma(e->dy, dy);
      e->rotella = ui_mouse_somma(e->rotella, rotella);
      circle_lock_release();
      return;
    }
  }
  if (ui_mouse_coda_fine - ui_mouse_testa >= UI_MOUSE_CODA) {
    ui_mouse_testa++;
  }
  e = &ui_mouse_eventi[ui_mouse_coda_fine & (UI_MOUSE_CODA - 1U)];
  e->tasti = tasti;
  e->dx = dx;
  e->dy = dy;
  e->rotella = rotella;
  ui_mouse_coda_fine++;
  circle_lock_release();
}





int ui_mouse_rapporto(unsigned *tasti, unsigned *tasti_prima, int dx, int dy, int rotella) {
  if (ui_enabled && ui_mouse_acceso) {
    if (!ui_mouse_al_menu) {
      if (*tasti_prima & UI_MOUSE_SINISTRO) emu_mouse_button_left(0);
      if (*tasti_prima & UI_MOUSE_DESTRO) emu_mouse_button_right(0);
      if (*tasti_prima & UI_MOUSE_CENTRALE) emu_mouse_button_middle(0);
      ui_mouse_ignorati = *tasti_prima & *tasti;
      ui_mouse_al_menu = 1;
    }
    ui_mouse_ignorati &= *tasti;
    ui_mouse_metti(*tasti & ~ui_mouse_ignorati & 7U, dx, dy, rotella);
    return 1;
  }
  if (ui_mouse_al_menu) {
    ui_mouse_al_menu = 0;
    ui_mouse_ignorati = *tasti;
  }
  ui_mouse_ignorati &= *tasti;
  if (ui_mouse_ignorati) {
    *tasti &= ~ui_mouse_ignorati;
    *tasti_prima &= ~ui_mouse_ignorati;
  }
  return 0;
}

static void ui_mouse_muovi(int dx, int dy) {
  ui_mouse_x = ui_mouse_somma(ui_mouse_x, dx);
  ui_mouse_y = ui_mouse_somma(ui_mouse_y, dy);
  if (ui_mouse_x < 0) ui_mouse_x = 0;
  if (ui_mouse_y < 0) ui_mouse_y = 0;
  if (ui_fb_w > 0 && ui_mouse_x > ui_fb_w - 1) ui_mouse_x = ui_fb_w - 1;
  if (ui_fb_h > 0 && ui_mouse_y > ui_fb_h - 1) ui_mouse_y = ui_fb_h - 1;
}



static int ui_mouse_riga(void) {
  struct menu_item *p;
  int indice;

  if (current_menu < 0) return -1;
  p = menu_roots[current_menu].first_child;
  if (p == NULL) return -1;
  if (ui_mouse_x < p->menu_left || ui_mouse_x >= p->menu_left + p->menu_width ||
      ui_mouse_y < p->menu_top || ui_mouse_y >= p->menu_top + p->menu_height) {
    return -1;
  }
  indice = menu_window_top[current_menu] +
           (ui_mouse_y - p->menu_top) / ui_menu_row_pitch(ui_menu_row_gap);
  if (indice >= menu_window_bottom[current_menu] || indice >= max_index[current_menu]) {
    return -1;
  }
  return indice;
}



static struct menu_item *ui_mouse_scegli(void) {
  int quale = current_menu;
  int i = ui_mouse_riga();

  if (i < 0 || !ui_cursor_is_selectable(i)) return NULL;
  if (i != menu_cursor[current_menu]) {
    if (ui_campo_lascia(menu_cursor_item[current_menu])) return NULL;
    menu_cursor[current_menu] = i;
    cursor_pos_updated();
    if (current_menu != quale) return NULL;
    ui_sync_cursor_item();
  }
  return menu_cursor_item[current_menu];
}



static void ui_mouse_bordo(int dy) {
  struct menu_item *p;

  if (current_menu < 0 || dy == 0) return;
  p = menu_roots[current_menu].first_child;
  if (p == NULL) return;
  if (ui_mouse_x < p->menu_left || ui_mouse_x >= p->menu_left + p->menu_width) return;
  if (dy < 0 && ui_mouse_y <= p->menu_top && menu_window_top[current_menu] > 0) {
    if (ui_cursor_is_selectable(menu_window_top[current_menu])) {
      menu_cursor[current_menu] = menu_window_top[current_menu];
    }
    ui_action(ACTION_Up);
  } else if (dy > 0 && ui_mouse_y >= p->menu_top + p->menu_height - 1 &&
             menu_window_bottom[current_menu] < max_index[current_menu]) {
    if (ui_cursor_is_selectable(menu_window_bottom[current_menu] - 1)) {
      menu_cursor[current_menu] = menu_window_bottom[current_menu] - 1;
    }
    ui_action(ACTION_Down);
  }
}


static void ui_mouse_cambia(struct menu_item *v, int passi, int fini) {
  int incremento;
  long nuovo;

  if (v == NULL || v->type != RANGE || v->disabled || passi == 0) return;
  incremento = fini ? v->ministep : v->step;
  if (incremento <= 0) incremento = 1;
  nuovo = (long)v->value + (long)passi * incremento;
  if (nuovo < v->min) nuovo = v->min;
  if (nuovo > v->max) nuovo = v->max;
  if (nuovo == v->value) return;
  v->value = (int)nuovo;
  do_on_value_changed(v);
}



static void ui_mouse_trascina_avanti(const struct ui_mouse_evento *e) {
  int appena = 0;
  int passi;
  int ax, ay;

  if (!(e->tasti & UI_MOUSE_SINISTRO) || current_menu < 0 ||
      ui_mouse_trascina != menu_cursor_item[current_menu]) {
    ui_mouse_trascina_finita();
    return;
  }
  if (ui_mouse_trascina_asse == 0) {
    ui_mouse_trascina_dx = ui_mouse_somma(ui_mouse_trascina_dx, e->dx);
    ui_mouse_trascina_dy = ui_mouse_somma(ui_mouse_trascina_dy, e->dy);
    ax = ui_mouse_trascina_dx < 0 ? -ui_mouse_trascina_dx : ui_mouse_trascina_dx;
    ay = ui_mouse_trascina_dy < 0 ? -ui_mouse_trascina_dy : ui_mouse_trascina_dy;
    if (ax < UI_MOUSE_ZONA_MORTA && ay < UI_MOUSE_ZONA_MORTA) return;
    ui_mouse_trascina_asse = ax >= ay ? 1 : 2;
    ui_mouse_trascina_resto = ui_mouse_trascina_asse == 1 ? ui_mouse_trascina_dx : -ui_mouse_trascina_dy;
    if (ui_mouse_trascina_resto > 0) {
      ui_mouse_trascina_resto -= UI_MOUSE_ZONA_MORTA;
    } else if (ui_mouse_trascina_resto < 0) {
      ui_mouse_trascina_resto += UI_MOUSE_ZONA_MORTA;
    }
    appena = 1;
  }
  if (!appena) {
    ui_mouse_trascina_resto = ui_mouse_somma(ui_mouse_trascina_resto,
                                             ui_mouse_trascina_asse == 1 ? e->dx : -e->dy);
  }
  passi = ui_mouse_trascina_resto / UI_MOUSE_PASSO_TRASCINA;
  if (passi != 0) {
    ui_mouse_trascina_resto %= UI_MOUSE_PASSO_TRASCINA;
    if (passi > UI_MOUSE_MAX_PASSI) passi = UI_MOUSE_MAX_PASSI;
    if (passi < -UI_MOUSE_MAX_PASSI) passi = -UI_MOUSE_MAX_PASSI;
    ui_mouse_cambia(ui_mouse_trascina, passi, 1);
  }
}

static void ui_mouse_servi(const struct ui_mouse_evento *e) {
  unsigned premuti = e->tasti & ~ui_mouse_tasti;
  int era_visto = ui_mouse_visto;
  struct menu_item *v;
  int r;

  ui_mouse_tasti = e->tasti;
  if (!ui_mouse_sessione || !ui_mouse_acceso || !ui_enabled || current_menu < 0) {
    ui_mouse_trascina_finita();
    return;
  }
  ui_mouse_visto = 1;
  if (ui_mouse_trascina != NULL) {
    ui_mouse_trascina_avanti(e);
    return;
  }
  if (e->dx != 0 || e->dy != 0) {
    ui_mouse_muovi(e->dx, e->dy);
    ui_mouse_bordo(e->dy);
    (void)ui_mouse_scegli();
  }
  if (premuti & UI_MOUSE_DESTRO) {
    ui_action(ACTION_Escape);
    return;
  }
  r = e->rotella;
  if (r > 16) r = 16;
  if (r < -16) r = -16;
  if (r != 0) {

    int i = era_visto ? ui_mouse_riga() : -1;
    int contati = 0;
    struct menu_item *sotto =
        i >= 0 ? ui_item_at_index(menu_roots[current_menu].first_child, i, &contati) : NULL;
    if (sotto != NULL && sotto->type == RANGE && !sotto->disabled) {
      v = ui_mouse_scegli();
      if (v == sotto) {
        ui_mouse_cambia(v, r, 0);
      }
      return;
    }
    for (; r > 0; r--) ui_action(ACTION_Up);
    for (; r < 0; r++) ui_action(ACTION_Down);
    return;
  }
  if ((premuti & UI_MOUSE_SINISTRO) && era_visto) {
    v = ui_mouse_scegli();
    if (v == NULL) return;
    if (v->type == RANGE && !v->disabled) {
      ui_mouse_trascina_finita();
      ui_mouse_trascina = v;
    } else {
      ui_action(ACTION_Return);
    }
  }
}


static void ui_check_mouse(void) {
  struct ui_mouse_evento ev[UI_MOUSE_CODA];
  unsigned n = 0;
  unsigned i;

  if (ui_enabled && ui_mouse_acceso && !ui_mouse_sessione) {
    ui_mouse_sessione_apri();
  }
  circle_lock_acquire();
  while (ui_mouse_testa != ui_mouse_coda_fine && n < UI_MOUSE_CODA) {
    ev[n++] = ui_mouse_eventi[ui_mouse_testa & (UI_MOUSE_CODA - 1U)];
    ui_mouse_testa++;
  }
  circle_lock_release();
  for (i = 0; i < n; i++) {
    ui_mouse_servi(&ev[i]);
  }
}


static void ui_mouse_freccia(void) {
  static const char *const disegno[] = {
      "#",          "##",         "#=#",        "#==#",       "#===#",      "#====#",
      "#=====#",    "#======#",   "#=======#",  "#====#####", "#==#=#",     "#=#.#=#",
      "##..#=#",    "#....#=#",   ".....#=#",   "......#",
  };
  unsigned y;
  unsigned x;

  if (!ui_mouse_sessione || !ui_mouse_visto || !ui_mouse_acceso || ui_transparent || ui_fb == NULL) {
    return;
  }
  for (y = 0; y < sizeof(disegno) / sizeof(disegno[0]); y++) {
    for (x = 0; disegno[y][x] != '\0'; x++) {
      int px = ui_mouse_x + (int)x;
      int py = ui_mouse_y + (int)y;
      if (disegno[y][x] == '.' || px < 0 || py < 0 || px >= ui_fb_w || py >= ui_fb_h) continue;
      ui_draw_rect(px, py, 1, 1, disegno[y][x] == '#' ? BG_COLOR : FG_COLOR, 1);
    }
  }
}

























// Do key press/releases on the main loop
void ui_check_key(void) {
  static long process_ui_key[PENDING_UI_KEY_SIZE];
  static int process_ui_key_pressed[PENDING_UI_KEY_SIZE];

  if (!ui_enabled) {
    return;
  }

  // Process ui key event queue
  // Don't hold on to the lock while we call ui handlers.  It causes
  // locking problems with dispmanx calls. Take a copy, then process
  // outside the queue lock.
  circle_lock_acquire();
  int process_index = 0;
  while (pending_ui_key_head != pending_ui_key_tail &&
         process_index < PENDING_UI_KEY_SIZE) {
    int i = pending_ui_key_head & PENDING_UI_KEY_MASK;
    process_ui_key[process_index] = pending_ui_key[i];
    process_ui_key_pressed[process_index] = pending_ui_key_pressed[i];
    process_index++;
    pending_ui_key_head++;
  }
  circle_lock_release();

  // Now process the ui keys
  for (int i=0;i<process_index;i++) {
    if (process_ui_key_pressed[i]) {
      ui_key_pressed(process_ui_key[i]);
    } else {
      ui_key_released(process_ui_key[i]);
    }
  }

  if (process_index > 0 && ui_dopo_i_tasti != NULL) {
    ui_dopo_i_tasti();
  }
  ui_check_mouse();
  {

    extern void menu_before_render(void);
    menu_before_render();
  }

  // Ui action frame tick
  ui_action_frame();
}






static volatile int modo_sicuro_chiesto = 0;

void emu_modo_sicuro_interrupt(void) {
  modo_sicuro_chiesto = 1;
}

void ui_handle_toggle_or_quick_func() {
  if (modo_sicuro_chiesto) {
    modo_sicuro_chiesto = 0;
    menu_modo_sicuro();
    return;
  }
  // This ensures we transition from emulator to ui only after we've
  // submitted key events and let the emulator process them. Otherwise,
  // we can leave keys in a down state unintentionally. Needs to be set
  // to 2 to ensure we dequeue, then let the emulator process those events.
  if (ui_toggle_pending) {
    ui_toggle_pending--;
    if (ui_toggle_pending == 0) {
      // Even when we are entering the menu, we can't assume there aren't
      // already menus stacked on the root. This will ensure we always enter
      // and leave the menu in a known state (only root menu is on stack).
      ui_pop_all_and_toggle();
    }
  } else if (pending_emu_quick_func) {
    menu_quick_func(pending_emu_quick_func);
    pending_emu_quick_func = 0;
  }
}

void ui_add_all(struct menu_item *src, struct menu_item *dest) {
  assert(src != NULL);
  assert(src->type == FOLDER);
  assert(dest != NULL);
  assert(dest->type == FOLDER);
  struct menu_item *dest_prev = NULL;
  struct menu_item *dest_ptr = dest->first_child;
  struct menu_item *src_ptr = src->first_child;

  // Move to end of dest list
  while (dest_ptr != 0) {
    dest_prev = dest_ptr;
    dest_ptr = dest_ptr->next;
  }

  while (src_ptr != 0) {
    // Children must inheret these properties from new parent.
    src_ptr->menu_width = dest->menu_width;
    src_ptr->menu_height = dest->menu_height;
    src_ptr->menu_top = dest->menu_top;
    src_ptr->menu_left = dest->menu_left;
    src_ptr = src_ptr->next;
  }

  // Put src's children onto dest and cut link from src
  if (dest_prev == NULL) {
    dest->first_child = src->first_child;
  } else {
    dest_prev->next = src->first_child;
  }
  src->first_child = NULL;
}

static char *get_button_display_str(struct menu_item *node) {
  if (node->prefer_str || strlen(node->displayed_value) > 0) {
    return node->displayed_value;
  } else {
    // Turn value into string as fallback
    if (node->map_value_func) {
      sprintf(node->scratch, "%d", node->map_value_func(node->value));
    } else {
      sprintf(node->scratch, "%d", node->value);
    }
    return node->scratch;
  }
}

static void append(struct menu_item *folder, struct menu_item *new_item) {
  assert(folder != NULL);
  assert(folder->type == FOLDER);
  struct menu_item *prev = NULL;
  struct menu_item *ptr = folder->first_child;
  while (ptr != 0) {
    prev = ptr;
    ptr = ptr->next;
  }
  if (prev == NULL) {
    folder->first_child = new_item;
  } else {
    prev->next = new_item;
  }
}














int ui_memoria_finita = 0;

static struct menu_item *ui_new_item(struct menu_item *parent, const char *name,
                                     int id) {
  struct menu_item *new_item =
      (struct menu_item *)malloc(sizeof(struct menu_item));
  if (new_item == NULL) {
    ui_memoria_finita = 1;
    return NULL;
  }
  memset(new_item, 0, sizeof(struct menu_item));



  strncpy(new_item->name, name, MAX_MENU_STR - 1);
  new_item->name[MAX_MENU_STR - 1] = '\0';



  if (strlen(name) > MAX_MENU_STR - 1) {


    size_t lungo = strlen(name) + 1;
    new_item->nome_lungo = (char *)malloc(lungo);
    if (new_item->nome_lungo != NULL) {
      memcpy(new_item->nome_lungo, name, lungo);
    }
    int k = MAX_MENU_STR - 1;
    int inizio = k;
    while (inizio > 0 &&
           ((unsigned char)new_item->name[inizio - 1] & 0xC0) == 0x80) {
      inizio--;
    }
    if (inizio > 0) {
      unsigned char c = (unsigned char)new_item->name[inizio - 1];
      int lungo = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 :
                  (c & 0xF0) == 0xE0 ? 3 : 4;
      if (k - (inizio - 1) < lungo) {
        new_item->name[inizio - 1] = '\0';
      }
    }
  }
  new_item->id = id;

  // Inherit parent dimensions
  new_item->menu_width = parent->menu_width;
  new_item->menu_height = parent->menu_height;
  new_item->menu_top = parent->menu_top;
  new_item->menu_left = parent->menu_left;
  return new_item;
}

struct menu_item *ui_menu_add_toggle(int id, struct menu_item *folder,
                                     char *name, int initial_state) {
  struct menu_item *new_item = ui_new_item(folder, name, id);
  if (new_item == NULL) return NULL;
  new_item->type = TOGGLE;
  new_item->value = initial_state;
  append(folder, new_item);
  return new_item;
}

struct menu_item *ui_menu_add_toggle_labels(int id, struct menu_item *folder,
                                     char *name, int initial_state,
                                     char *custom_0, char *custom_1) {
  struct menu_item *new_item =
     ui_menu_add_toggle(id, folder, name, initial_state);
  if (new_item == NULL) return NULL;
  strcpy(new_item->custom_toggle_label[0], custom_0);
  strcpy(new_item->custom_toggle_label[1], custom_1);
  return new_item;
}

struct menu_item *ui_menu_add_checkbox(int id, struct menu_item *folder,
                                       char *name, int initial_state) {
  struct menu_item *new_item = ui_new_item(folder, name, id);
  if (new_item == NULL) return NULL;
  new_item->type = CHECKBOX;
  new_item->value = initial_state;
  append(folder, new_item);
  return new_item;
}

struct menu_item *ui_menu_add_multiple_choice(int id, struct menu_item *folder,
                                              char *name) {
  struct menu_item *new_item = ui_new_item(folder, name, id);
  if (new_item == NULL) return NULL;
  new_item->type = MULTIPLE_CHOICE;
  new_item->num_choices = 0;
  append(folder, new_item);
  return new_item;
}

struct menu_item *ui_menu_add_button(int id, struct menu_item *folder,
                                     const char *name) {
  return ui_menu_add_button_with_value(id, folder, name, 0, " ", " ");
}

struct menu_item *ui_menu_add_button_with_value(int id,
                                                struct menu_item *folder,
                                                const char *name, int value,
                                                const char *str_value,
                                                const char *displayed_value) {
  struct menu_item *new_item = ui_new_item(folder, name, id);
  if (new_item == NULL) return NULL;
  new_item->type = BUTTON;
  new_item->value = value;
  strncpy(new_item->str_value, str_value, MAX_STR_VAL_LEN - 1);
  new_item->str_value[MAX_STR_VAL_LEN - 1] = '\0';
  strncpy(new_item->displayed_value, displayed_value, MAX_DSP_VAL_LEN - 1);
  new_item->displayed_value[MAX_DSP_VAL_LEN - 1] = '\0';
  append(folder, new_item);
  return new_item;
}

struct menu_item *ui_menu_add_range(int id, struct menu_item *folder,
                                    char *name, int min, int max, int step,
                                    int initial_value) {
  struct menu_item *new_item = ui_new_item(folder, name, id);
  if (new_item == NULL) return NULL;
  new_item->type = RANGE;
  new_item->min = min;
  new_item->max = max;
  new_item->step = step;
  new_item->ministep = 1;
  new_item->divisor = 1;
  new_item->value = initial_value;
  append(folder, new_item);
  return new_item;
}

struct menu_item *ui_menu_add_folder(struct menu_item *folder, char *name) {
  struct menu_item *new_item = ui_new_item(folder, name, MENU_ID_DO_NOTHING);
  if (new_item == NULL) return NULL;
  new_item->type = FOLDER;
  append(folder, new_item);
  return new_item;
}

struct menu_item *ui_menu_add_divider(struct menu_item *folder) {
  struct menu_item *new_item = ui_new_item(folder, "", MENU_ID_DO_NOTHING);
  if (new_item == NULL) return NULL;
  new_item->type = DIVIDER;
  append(folder, new_item);
  return new_item;
}

static struct menu_item *ui_menu_add_read_only(struct menu_item *folder,
                                               const char *name,
                                               menu_item_type type) {
  struct menu_item *new_item = ui_new_item(folder, name, MENU_ID_DO_NOTHING);
  if (new_item == NULL) return NULL;
  new_item->type = type;
  new_item->disabled = 1;
  append(folder, new_item);
  return new_item;
}

struct menu_item *ui_menu_add_read_only_heading(struct menu_item *folder,
                                                const char *name) {
  return ui_menu_add_read_only(folder, name, READ_ONLY_HEADING);
}

struct menu_item *ui_menu_add_text_field(int id, struct menu_item *folder,
                                         char *name, char *value_str) {
  return ui_menu_add_text_field_limit(id, folder, name, value_str,
                                      MAX_FN_NAME);
}

struct menu_item *ui_menu_add_text_field_limit(int id, struct menu_item *folder,
                                               char *name, char *value_str,
                                               int max_length) {
  struct menu_item *new_item = ui_new_item(folder, name, id);
  if (new_item == NULL) return NULL;
  new_item->type = TEXTFIELD;
  new_item->max_length = max_length < MAX_STR_VAL_LEN - 1
                             ? max_length : MAX_STR_VAL_LEN - 1;
  strncpy(new_item->str_value, value_str, new_item->max_length);
  new_item->str_value[new_item->max_length] = '\0';
  new_item->value = strlen(new_item->str_value);
  append(folder, new_item);
  return new_item;
}




















#define ui_suggerimenti_spenti 0



static const char *ui_campo_suggerimento(struct menu_item *node, int fuoco, int *x, int *quanti) {
  const char *s = node->textfield_suggerimento;
  int sx, dx, caselle, n;

  if (s == NULL || node->str_value[0] != '\0' || node->textfield_masked || ui_suggerimenti_spenti) {
    return NULL;
  }
  sx = node->menu_left + ui_text_width(node->name) + 8 + node->textfield_gap * 8;
  dx = node->menu_left + node->menu_width;
  caselle = (dx - sx) / 8 - (fuoco ? 1 : 0);
  n = (int)strlen(s);
  if (caselle < 1) {
    return NULL;
  }
  if (n > caselle) {
    n = caselle;
  }
  if (n > (int)sizeof(node->scratch) - 1) {
    n = (int)sizeof(node->scratch) - 1;
  }
  *quanti = n;
  *x = node->textfield_right_aligned ? dx - (fuoco ? 8 : 0) - n * 8 : sx + (fuoco ? 8 : 0);
  return s;
}

static int campo_lettere_prima(const char *testo, int byte) {
  int n = 0;
  for (int i = 0; i < byte && testo[i] != '\0'; i++) {
    if (((unsigned char)testo[i] & 0xC0) != 0x80) {
      n++;
    }
  }
  return n;
}

static void ui_campo_finestra(struct menu_item *node, int fuoco, int *primo,
                              int *quanti, int *x) {

  const char *testo = node->str_value;
  int len = lettere_utf8(testo);
  int sx = node->menu_left + ui_text_width(node->name) + 8 +
           node->textfield_gap * 8;
  int dx = node->menu_left + node->menu_width;
  int caselle = (dx - sx) / 8;
  int c = campo_lettere_prima(testo, node->value);
  int i = 0;
  int n, usate;

  if (caselle < 2) {
    caselle = 2;
  }
  if (c < 0) {
    c = 0;
  }
  if (c > len) {
    c = len;
  }






  if (!fuoco) {
    n = len < caselle ? len : caselle;
    if (n > (int)sizeof(node->scratch) - 1) {
      n = (int)sizeof(node->scratch) - 1;
    }
    *primo = 0;
    *quanti = salta_lettere_utf8(testo, n) - testo;
    if (*quanti > (int)sizeof(node->scratch) - 1) {
      *quanti = (int)sizeof(node->scratch) - 1;
    }
    *x = node->textfield_right_aligned ? dx - n * 8 : sx;
    return;
  }
  if (len >= caselle) {
    i = c - (caselle - 1);
    if (i < 0) {
      i = 0;
    }
  }
  n = len - i;
  if (n > caselle) {
    n = caselle;
  }
  if (n > (int)sizeof(node->scratch) - 1) {
    n = (int)sizeof(node->scratch) - 1;
  }
  usate = n;
  if (c - i >= n) {
    usate = c - i + 1;
  }
  *primo = salta_lettere_utf8(testo, i) - testo;
  *quanti = salta_lettere_utf8(testo + *primo, n) - (testo + *primo);
  if (*quanti > (int)sizeof(node->scratch) - 1) {
    *quanti = (int)sizeof(node->scratch) - 1;
  }
  *x = node->textfield_right_aligned ? dx - usate * 8 : sx;
}




















































static void ui_render_children(struct menu_item *node,
                               int stack_index, int *index, int indent,
                               int row_pitch) {
  while (node != NULL) {
    node->render_index = *index;

    int colour = node->disabled ? DISABLED_COLOR : FG_COLOR;
    if (node->type == READ_ONLY_HEADING) {
      colour = FG_COLOR;
    } else if (node->type == READ_ONLY_DESCRIPTION) {
      colour = READ_ONLY_DESCRIPTION_COLOR;
    }

    // Render a row
    if (*index >= menu_window_top[stack_index] &&
        *index < menu_window_bottom[stack_index]) {

      int y = (*index - menu_window_top[stack_index]) * row_pitch +
              node->menu_top;
      if (*index == menu_cursor[stack_index]) {
        ui_draw_rect(node->menu_left, y, node->menu_width, 8, HILITE_COLOR, 1);
        menu_cursor_item[stack_index] = node;
        if (stack_index == current_menu) {
          ui_campo_disegnato = node->type == TEXTFIELD;
        }
      }

      // Special symbol drawn on left edge
      if (node->symbol == UI_SIMBOLO_SPUNTA) {
          ui_draw_char(0x2713, node->menu_left + indent * 8, y, colour, NULL, 0, 1, 1);
      } else if (node->symbol) {
          ui_draw_char_raw(node->symbol,
              node->menu_left+indent*8, y, colour, NULL, 0, 1);
      }

      // Sometimes, we only want to render the current item. Like when we
      // are adjusting things that affect video and we want to see the display
      // underneath the menu while we are making changes.
      if (!ui_render_current_item_only ||
          *index == menu_cursor[stack_index]) {

        char scorre[(MAX_MENU_STR - 1) * 4 + 1];
        if (node->name_petscii && raw_video_font != NULL) {

          ui_draw_text_petscii(node->name,
                               node->menu_left + (indent + 1) * 8, y, colour);
        } else {
          ui_draw_text(testo_della_voce(node,
                                        *index == menu_cursor[stack_index] &&
                                            stack_index == current_menu,
                                        indent, scorre, sizeof(scorre)),
             node->menu_left + (indent + 1) * 8, y, colour);
        }

        if (node->type == READ_ONLY_HEADING &&
          node->displayed_value[0] != '\0') {
          ui_draw_text(node->displayed_value,
                 node->menu_left + node->menu_width -
                   ui_text_width(node->displayed_value),
                 y, colour);
        } else if (node->type == FOLDER) {
          if (node->is_expanded)
            ui_draw_text("-", node->menu_left + (indent)*8, y, colour);
          else
            ui_draw_text("+", node->menu_left + (indent)*8, y, colour);
        } else if (node->type == TOGGLE) {
          if (node->value) {
            if (node->custom_toggle_label[1][0] == '\0') {
               ui_draw_text("On",
                         node->menu_left + node->menu_width -
                         ui_text_width("On"), y, colour);
            } else {
               ui_draw_text(node->custom_toggle_label[1],
                         node->menu_left + node->menu_width -
                         ui_text_width(node->custom_toggle_label[1]), y,
                                       colour);
            }
          } else {
            if (node->custom_toggle_label[0][0] == '\0') {
               ui_draw_text("Off", node->menu_left + node->menu_width -
                         ui_text_width("Off"), y, colour);
            } else {
               ui_draw_text(node->custom_toggle_label[0],
                         node->menu_left + node->menu_width -
                         ui_text_width(node->custom_toggle_label[0]), y,
                                       colour);
            }
          }
        } else if (node->type == CHECKBOX) {
          if (node->value)
            ui_draw_text("True", node->menu_left + node->menu_width -
                                     ui_text_width("True"),
                         y, colour);
          else
            ui_draw_text("False", node->menu_left + node->menu_width -
                                      ui_text_width("False"),
                         y, colour);
        } else if (node->type == RANGE) {
          if (node->divisor == 1) {
             sprintf(node->scratch, "%d", node->value);
          } else {
             // TODO: Don't assume 3 decimal places. Use divisor.
             sprintf(node->scratch, "%.3f",
                (float)node->value / (float)node->divisor);
          }
          ui_draw_text(node->scratch, node->menu_left + node->menu_width -
                                          ui_text_width(node->scratch),
                       y, colour);
        } else if (node->type == MULTIPLE_CHOICE) {

          const char *scelta = node->value >= 0 && node->value < MAX_CHOICES ? node->choices[node->value] : "?";
          ui_draw_text(scelta,
                       node->menu_left + node->menu_width -
                           ui_text_width(scelta),
                       y, colour);
        } else if (node->type == DIVIDER) {
          ui_draw_rect(node->menu_left, y + 3, node->menu_width, 2, BORDER_COLOR, 1);
        } else if (node->type == BUTTON) {
          char *dsp_string = get_button_display_str(node);
          ui_draw_text(dsp_string, node->menu_left + node->menu_width -
                                       ui_text_width(dsp_string),
                       y, colour);
        } else if (node->type == TEXTFIELD) {
          int primo, quanti, value_x;

          int fuoco = (*index == menu_cursor[stack_index]) &&
                      (stack_index == current_menu);


          const char *avviso = NULL;
          if (fuoco && node == ui_campo_avvisa &&
              circle_get_ticks() - ui_campo_avvisa_da < UI_CAMPO_AVVISO_US) {
            avviso = "Press ENTER to edit";
            if (ui_text_width(avviso) + ui_text_width(node->name) + 8 > node->menu_width) {
              avviso = "ENTER: edit";
            }
          }
          fuoco = fuoco && ui_campo_si_scrive(node);
          ui_campo_finestra(node, fuoco, &primo, &quanti, &value_x);
          if (avviso != NULL) {
            quanti = 0;
          }
          if (node->textfield_masked) {
            memset(node->scratch, '*', quanti);
          } else {
            memcpy(node->scratch, node->str_value + primo, quanti);
          }
          node->scratch[quanti] = '\0';
          if (avviso != NULL) {
            ui_draw_text(avviso, node->menu_left + node->menu_width -
                                     ui_text_width(avviso), y, colour);
          }
          if (fuoco) {
            // draw cursor underneath text
            ui_draw_rect(value_x + campo_lettere_prima(node->str_value + primo, node->value - primo) * 8,
                         y, 8, 8, BORDER_COLOR, 1);
          }
          ui_draw_text(node->scratch, value_x, y, colour);
          {

            int sug_x = 0, sug_n = 0;
            const char *sug = ui_campo_suggerimento(node, fuoco, &sug_x, &sug_n);
            if (sug != NULL && avviso == NULL) {
              memcpy(node->scratch, sug, sug_n);
              node->scratch[sug_n] = '\0';
              ui_draw_text(node->scratch, sug_x, y, DISABLED_COLOR);
            }
          }
        }
      }
    }

    *index = *index + 1;
    if (node->type == FOLDER && node->is_expanded &&
        node->first_child != NULL) {
      ui_render_children(node->first_child, stack_index, index, indent + 1,
                         row_pitch);
    }
    node = node->next;
  }
}

// Make the UI layer fully transparent in preparation for an OSD to
// be displayed.
void ui_make_transparent(void) {
  memset(ui_fb, TRANSPARENT_COLOR, ui_fb_h * ui_fb_pitch);
}

static void ui_draw_shadow_text(const char* txt, int *x, int *y, int col) {
  ui_draw_text(txt, *x+1, *y, 0);
  ui_draw_text(txt, *x-1, *y, 0);
  ui_draw_text(txt, *x, *y+1, 0);
  ui_draw_text(txt, *x, *y-1, 0);
  ui_draw_text(txt, *x, *y, col);
  *x = *x + strlen(txt) *8;
}







static const uint8_t ui_frecce_scorrimento[2][8] = {
  {0x18, 0x3c, 0x7e, 0x18, 0x18, 0x18, 0x18, 0x18},
  {0x18, 0x18, 0x18, 0x18, 0x18, 0x7e, 0x3c, 0x18},
};

static void ui_disegna_freccia(int quale, int x, int y, int colore) {
  int r, c;
  if (x < 0 || y < 0 || x > ui_fb_w - 8 || y > ui_fb_h - 8) {
    return;
  }
  for (r = 0; r < 8; r++) {
    uint8_t riga = ui_frecce_scorrimento[quale][r];
    for (c = 0; c < 8; c++) {
      if (riga & (0x80 >> c)) {
        ui_fb[x + c + (y + r) * ui_fb_pitch] = colore;
      }
    }
  }
}

static void ui_render_scroll_indicators(int menu_stack_index, int total_rows) {
  struct menu_item *root = &menu_roots[menu_stack_index];
  int window_top = menu_window_top[menu_stack_index];
  int window_bottom = menu_window_bottom[menu_stack_index];
  int prima = root->scroll_text_first_row;
  int fine = root->scroll_text_end_row;
  int first_text_row;
  int text_end;
  int marker_x;


  if (prima < 0 && root->sub_id == MENU_SUB_TEXT_CONTENTS) {
    prima = 2;
    fine = total_rows;
  }
  if (prima < 0) {
    return;
  }
  first_text_row = prima > window_top ? prima : window_top;
  text_end = fine < window_bottom ? fine : window_bottom;
  if (text_end > total_rows) {
    text_end = total_rows;
  }
  if (first_text_row >= text_end) {
    return;
  }
  marker_x = root->menu_left + root->menu_width - 8;
  if (window_top > 0) {
    ui_disegna_freccia(0, marker_x,
                       root->menu_top + (first_text_row - window_top) *
                           ui_menu_row_pitch(ui_menu_row_gap),
                       FG_COLOR);
  }
  if (window_bottom < total_rows) {
    ui_disegna_freccia(1, marker_x,
                       root->menu_top + (text_end - 1 - window_top) *
                           ui_menu_row_pitch(ui_menu_row_gap),
                       FG_COLOR);
  }




}

void ui_render_now(int menu_stack_index) {



  if (ui_fb == NULL) {
    return;
  }
  int index = 0;
  int indent = 0;

  if (menu_stack_index == -1) {
    menu_stack_index = current_menu;
    // When rendering only the top most menu, clear with transparent color
    memset(ui_fb, TRANSPARENT_COLOR, ui_fb_h * ui_fb_pitch);
  }

  struct menu_item *ptr = menu_roots[menu_stack_index].first_child;

  // background conditional upon mode
  if (!ui_transparent) {
     ui_draw_rect(ptr->menu_left, ptr->menu_top,
                  ptr->menu_width, ptr->menu_height,
                  BG_COLOR, 1);
  }

  // border
  ui_draw_rect(ptr->menu_left - 1, ptr->menu_top - 1, ptr->menu_width + 2,
               ptr->menu_height + 2, BORDER_COLOR, 0);

  // menu text
  ui_render_children(ptr, menu_stack_index, &index, indent,
                     ui_menu_row_pitch(ui_menu_row_gap));

  max_index[menu_stack_index] = index;
  ui_render_scroll_indicators(menu_stack_index, index);

  if (menu_cursor[menu_stack_index] >= max_index[menu_stack_index]) {
    menu_cursor[menu_stack_index] = max_index[menu_stack_index] - 1;
    cursor_pos_updated();
  }

  // Reveal dimensions in top left corner
  if (ui_transparent && ui_transparent_layer >= 0) {
    char str1[32];
    char str2[32];
    int dpx, dpy, fbw, fbh, dw, dh, sw, sh;

    // We're drawing into the UI layer so get it's fb dims.
    circle_get_fbl_dimensions(FB_LAYER_UI,
                              &dpx, &dpy,
                              &fbw, &fbh,
                              &sw, &sh,
                              &dw, &dh);

    // We can use the 1st display canvas info because our UI layer
    // mirrors it's dimensions all the time.
    int cx = canvas_state[VIC_INDEX].left + sw / 2 - 18 * 8 / 2;
    int cy = canvas_state[VIC_INDEX].top + sh / 2 - 7 * 10 / 2;

    // Now get info about the layer we are djusting
    circle_get_fbl_dimensions(ui_transparent_layer,
                              &dpx, &dpy,
                              &fbw, &fbh,
                              &sw, &sh,
                              &dw, &dh);

    int qx = cx;
    int qy = cy;

    sprintf (str1,"Display: %dx%d", dpx, dpy);
    ui_draw_shadow_text(str1, &qx, &qy, 1);

    qx = cx; qy+=10;
    // Unscaled frame buffer
    sprintf (str1, "FB: %d x %d", sw, sh);
    ui_draw_shadow_text(str1, &qx, &qy, 1);
    qx = qx + 10;

    // Scaled frame buffer. Show green dimension if it is
    // an even multiple of the unscaled frame buffer.
    qx = cx; qy+=10;
    sprintf (str1, "%d", dw);
    sprintf (str2, "%d", dh);
    ui_draw_shadow_text("SFB:", &qx, &qy, 1);
    qx = qx + 8;
    ui_draw_shadow_text(str1, &qx, &qy, dw % sw == 0 ? 5 : 1);
    ui_draw_shadow_text("x", &qx, &qy, 1);
    ui_draw_shadow_text(str2, &qx, &qy, dh % sh == 0 ? 5 : 1);
    qx = qx + 8;
    if (dw % sw == 0) {
       sprintf (str1, "x%d,", dw/sw);
       ui_draw_shadow_text(str1, &qx, &qy, 5);
    } else {
       ui_draw_shadow_text("*", &qx, &qy, 1);
    }
    if (dh % sh == 0) {
       sprintf (str1, "x%d", dh/sh);
       ui_draw_shadow_text(str1, &qx, &qy, 5);
    } else {
       ui_draw_shadow_text("*", &qx, &qy, 1);
    }

    qx = cx; qy+=20;
    ui_draw_shadow_text("Use , and . for", &qx, &qy, 1);
    qx = cx; qy+=10;
    ui_draw_shadow_text("-/+1 increments.", &qx, &qy, 1);
  }
}

// This function will traverse recursively all nodes in the node list
// starting at 'node'.  It fills in the render_index for each node as it
// goes and records the node that matches the current cursor index into
// menu_cursor_item.  No rendering is done here.  It used when
// we need to find the node matching the cursor position, taking into
// account all items that have been expanded/contracted.
static void ui_traverse_children(struct menu_item *node, int *index) {
  while (node != NULL) {
    node->render_index = *index;

    if (*index >= menu_window_top[current_menu] &&
        *index < menu_window_bottom[current_menu]) {
      if (*index == menu_cursor[current_menu]) {
        menu_cursor_item[current_menu] = node;
      }
    }

    *index = *index + 1;
    if (node->type == FOLDER && node->is_expanded &&
        node->first_child != NULL) {
      ui_traverse_children(node->first_child, index);
    }
    node = node->next;
  }
}

// This function will traverse recursively all child nodes in the current
// active menu. See ui_traverse_child for more details on when this
// is useful.  It also records the max index for the current menu taking
// into account all items that have been expanded/contracted.
static void ui_traverse(void) {
  int index = 0;
  struct menu_item *ptr = menu_roots[current_menu].first_child;

  ui_traverse_children(ptr, &index);

  max_index[current_menu] = index;

  if (menu_cursor[current_menu] >= max_index[current_menu]) {
    menu_cursor[current_menu] = max_index[current_menu] - 1;
    cursor_pos_updated();
  }
}

static void ui_clear_child_menu(struct menu_item *node) {
  if (node != NULL && node->type == FOLDER) {
    ui_clear_child_menu(node->first_child);
  }

  while (node != NULL) {
    struct menu_item *next = node->next;
    free(node->nome_lungo);
    free(node);
    node = next;
  }
}

static void ui_clear_menu(int menu_index) {
  ui_campo_toccato = NULL;
  ui_campo_aperto = NULL;
  ui_campo_avvisa = NULL;

  raw_keycode_func = NULL;
  ui_invio_reset();
  struct menu_item *node = &menu_roots[menu_index];
  ui_clear_child_menu(node->first_child);
  node->first_child = NULL;
}

struct menu_item *ui_pop_menu(void) {
  struct menu_item *menu_to_pop = &menu_roots[current_menu];
  ui_clear_menu(current_menu);
  current_menu--;

  if (menu_to_pop->on_popped_off) {
    // Notify pop happened (new_root/old_root)
    menu_to_pop->on_popped_off(&menu_roots[current_menu], menu_to_pop);
  }

  if (menu_roots[current_menu].on_popped_to) {
    // Notify pop happened (new_root/old_root)
    menu_to_pop->on_popped_to(&menu_roots[current_menu], menu_to_pop);
  }

  if (current_menu < 0) {
    printf("FATAL ERROR: tried to pop last menu\n");
    return NULL;
  }
  return &menu_roots[current_menu];
}



static int ui_m65_fattore(void) {
  return emux_mega65 ? 2 : 1;
}

// left + border_w brings us to the left of gfx area
// then we center the menu width inside the gfx_w area
static int calc_root_menu_left() {
   return
       (canvas_state[VIC_INDEX].left +
          canvas_state[VIC_INDEX].border_w +
             canvas_state[VIC_INDEX].gfx_w / 2) / ui_m65_fattore() -
                menu_width_chars * 8 / 2;
}

// top + border_h brings us to the top of the gfx area
// then we center the menu height inside the gfx_h area
// BUT must take into account raster_skip since we don't
// double the height of the UI frame buffer like we do
// the main display.
static int calc_root_menu_top() {
   int raster_skip = canvas_state[VIC_INDEX].raster_skip;

   int ui_top = canvas_state[VIC_INDEX].first_displayed_line +
       canvas_state[VIC_INDEX].max_border_h / raster_skip;

   return (ui_top + canvas_state[VIC_INDEX].gfx_h / 2 /
                      canvas_state[VIC_INDEX].raster_skip) / ui_m65_fattore() -
                         menu_height_chars * 8 / 2;
}

struct menu_item *ui_push_menu(int w_chars, int h_chars) {

  int menu_width = w_chars * 8;


  int menu_height = ui_menu_altezza(h_chars);
  if (w_chars < 0)
    menu_width = menu_width_chars * 8;

  current_menu++;
  if (current_menu >= NUM_MENU_ROOTS) {


    printf("[UI] troppe finestre: la nuova prende il posto di quella in cima\n");
    current_menu = NUM_MENU_ROOTS - 1;
  }
  ui_clear_menu(current_menu);

  // Client must set callback on each push so clear here.
  menu_roots[current_menu].scroll_text_first_row = -1;
  menu_roots[current_menu].scroll_text_end_row = -1;
  menu_roots[current_menu].on_value_changed = NULL;
  menu_roots[current_menu].on_popped_off = NULL;
  menu_roots[current_menu].on_popped_to = NULL;
  menu_roots[current_menu].left_right_listener_func = NULL;
  menu_roots[current_menu].key_listener_func = NULL;


  menu_roots[current_menu].sub_id = MENU_SUB_NONE;
  menu_roots[current_menu].cursor_listener_func = NULL;

  // Set dimensions
  menu_roots[current_menu].menu_width = menu_width;
  menu_roots[current_menu].menu_height = menu_height;
  menu_roots[current_menu].menu_rows = h_chars;

  if (w_chars == -2) {
    menu_roots[current_menu].menu_left = calc_root_menu_left();
  } else if (w_chars == -1) {
    // Inherit the root menu's left
    menu_roots[current_menu].menu_left = menu_roots[0].menu_left;
  } else {
    // Center this smaller menu inside the bounds of the root
    menu_roots[current_menu].menu_left =
       menu_roots[0].menu_left + (menu_roots[0].menu_width - menu_width) / 2;
  }

  if (h_chars == -2) {
    menu_roots[current_menu].menu_top = calc_root_menu_top();
  } else if (h_chars == -1) {
    // Inherit the root menu's top
    menu_roots[current_menu].menu_top = menu_roots[0].menu_top;
  } else {
    // Center this smaller menu inside the bounds of the root
    menu_roots[current_menu].menu_top =
       menu_roots[0].menu_top + (menu_roots[0].menu_height - menu_height) / 2;
  }

  menu_cursor[current_menu] = 0;
  menu_window_top[current_menu] = 0;


  menu_window_bottom[current_menu] =
      ui_menu_visible_rows(menu_height, ui_menu_row_gap);

  return &menu_roots[current_menu];
}

void ui_set_on_value_changed_callback(void (*callback)(struct menu_item *)) {
  on_value_changed = callback;
}

int emu_is_ui_activated(void) {
  return ui_enabled;
}






static int dialog_larghezza = 30;

static int larghezza_del_testo(const char *testo) {
  int piu_lunga = 0;
  const char *riga = testo;
  while (riga != NULL) {
    const char *fine = strchr(riga, '\n');
    char pezzo[MAX_MENU_STR];
    size_t n = fine != NULL ? (size_t)(fine - riga) : strlen(riga);
    if (n > MAX_MENU_STR - 1) {
      n = MAX_MENU_STR - 1;
    }
    memcpy(pezzo, riga, n);
    pezzo[n] = '\0';
    int l = lettere_utf8(pezzo);
    if (l > piu_lunga) {
      piu_lunga = l;
    }
    riga = fine != NULL ? fine + 1 : NULL;
  }
  int w = piu_lunga + 2;
  if (w < 30) {
    w = 30;
  }
  if (w > menu_width_chars) {
    w = menu_width_chars;
  }
  return w;
}

static struct menu_item *ui_push_dialog_header(int is_error) {
  struct menu_item *root = ui_push_menu(dialog_larghezza, 4);
  if (is_error) {
    ui_menu_add_button(MENU_ERROR_DIALOG, root, "Error");
  } else {
    ui_menu_add_button(MENU_INFO_DIALOG, root, "Info");
  }
  ui_menu_add_divider(root);
  return root;
}

// Attach this callback to any OSD dialog
void glob_osd_popped(struct menu_item *new_root,
                     struct menu_item *old_root) {
  ui_disable_osd();
}




int ui_osd_attivo(void) {
  return osd_active;
}



struct menu_item *ui_menu_in_cima(void) {
  return current_menu >= 0 ? &menu_roots[current_menu] : NULL;
}






static void una_riga_in_voci(char *riga, struct menu_item *root, int id) {
  while (lettere_utf8(riga) > MAX_MENU_STR - 1) {
    char *taglio = NULL, *p = riga;
    const char *limite = salta_lettere_utf8(riga, MAX_MENU_STR - 1);
    for (; p <= limite; p++) {
      if (*p == ' ' && p > riga) {
        taglio = p;
      }
    }
    if (taglio == NULL) {
      break;
    }
    *taglio = '\0';
    ui_menu_add_button(id, root, riga);
    riga = taglio + 1;
  }
  ui_menu_add_button(id, root, riga);
}

static void a_capo_in_voci(char *testo, struct menu_item *root, int id) {
  char *riga = testo;
  char *dopo;
  while ((dopo = strchr(riga, '\n')) != NULL) {
    *dopo = '\0';
    una_riga_in_voci(riga, root, id);
    riga = dopo + 1;
  }
  una_riga_in_voci(riga, root, id);
}








static int ui_messaggio_prima_del_menu(const char *tipo, const char *format,
                                       va_list args) {
  char buffer[256];

  if (menu_roots[0].type == FOLDER) {
    return 0;
  }
  vsnprintf(buffer, sizeof(buffer), format, args);
  printf("[UI] %s prima del menu: %s\n", tipo, buffer);
  return 1;
}

void ui_error(const char *format, ...) {
  va_list prima;
  va_start(prima, format);
  if (ui_messaggio_prima_del_menu("errore", format, prima)) {
    va_end(prima);
    return;
  }
  va_end(prima);


  char buffer[256];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, 255, format, args);
  va_end(args);
  dialog_larghezza = larghezza_del_testo(buffer);
  struct menu_item *root = ui_push_dialog_header(1);
  dialog_larghezza = 30;
  // Don't show layer info when we want to show error.
  ui_transparent_layer = 0;
  if (!ui_enabled) {
     // We were called without the UI being up. Make this an OSD.
     ui_enable_osd();
     root->on_popped_off = glob_osd_popped;
  }
  a_capo_in_voci(buffer, root, MENU_ERROR_DIALOG);



  ui_render_single_frame();
}




#define ATTESA_DAL_MENU_MS 45000U
#define ATTESA_SECONDI_DA 3UL
static struct attesa_rete {
  char testo[256];
  unsigned long da;
  unsigned long secondi;
  const void *chi;
  int fermata;
} attesa;
extern const void *circle_compito(void) __attribute__((weak));

void ui_info(const char *format, ...) {
  va_list prima;
  va_start(prima, format);
  if (ui_messaggio_prima_del_menu("avviso", format, prima)) {
    va_end(prima);
    return;
  }


  va_list com_era;
  va_start(com_era, format);
  vsnprintf(attesa.testo, sizeof(attesa.testo) - 1, format, com_era);
  va_end(com_era);
  va_end(prima);


  char buffer[256];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, 255, format, args);
  va_end(args);
  dialog_larghezza = larghezza_del_testo(buffer);
  struct menu_item *root = ui_push_dialog_header(0);
  dialog_larghezza = 30;
  // Don't show layer info when we want to show info.
  ui_transparent_layer = 0;
  if (!ui_enabled) {
     // We were called without the UI being up. Make this an OSD.
     ui_enable_osd();
     root->on_popped_off = glob_osd_popped;
  }
  a_capo_in_voci(buffer, root, MENU_INFO_DIALOG);
  ui_render_single_frame();

  attesa.da = circle_get_ticks();
  attesa.secondi = 0;
  attesa.chi = circle_compito != NULL ? circle_compito() : NULL;
  attesa.fermata = 0;
}

int bmc_rete_basta(const void *chi, unsigned ms, unsigned limite);
int bmc_rete_basta(const void *chi, unsigned ms, unsigned limite) {
  const struct menu_item *cima = ui_menu_in_cima();
  unsigned long s;

  if (!ui_enabled || chi != attesa.chi || cima == NULL || cima->first_child == NULL || cima->first_child->id != MENU_INFO_DIALOG) {
    return ms >= limite;
  }
  if (ui_ferma_chiesto()) {
    attesa.fermata = 1;
    return 1;
  }
  s = (circle_get_ticks() - attesa.da) / 1000000UL;
  if (s >= ATTESA_SECONDI_DA && s != attesa.secondi) {
    const struct attesa_rete prima = attesa;
    ui_pop_menu();
    ui_info("%s\n%lu s, ESC: stop", prima.testo, s);
    attesa = prima;
    attesa.secondi = s;
  }
  return ms >= ATTESA_DAL_MENU_MS;
}

int ui_attesa_fermata(void) {
  return attesa.fermata;
}



#define CONF_LARGHEZZA 32
#define CONF_COLONNE (CONF_LARGHEZZA - 2)


#define CONF_MAX_RIGHE 20
#define CONF_MAX_ALTEZZA 24


static int conf_a_capo(const char *txt, char righe[CONF_MAX_RIGHE][CONF_COLONNE + 2]) {
  int n_righe = 0;
  char buf[512];
  char line[CONF_COLONNE + 2];
  strncpy(buf, txt, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';
  line[0] = '\0';

  int line_pos = 0;
  char* word = strtok(buf," ");
  while (word && n_righe < CONF_MAX_RIGHE) {
     int word_len = strlen(word);
     if (line_pos + word_len < CONF_COLONNE) {
        strcat(line, word);
        strcat(line, " ");
        line_pos += word_len + 1;
     } else {
        if (line_pos > 0) {
           strcpy(righe[n_righe++], line);
        }

        while (word_len >= CONF_COLONNE && n_righe < CONF_MAX_RIGHE) {
           int k = CONF_COLONNE - 1;
           while (k > 1 && ((unsigned char)word[k] & 0xC0) == 0x80) {
              k--;
           }
           memcpy(righe[n_righe], word, k);
           righe[n_righe++][k] = '\0';
           word += k;
           word_len -= k;
        }
        snprintf(line, sizeof(line), "%s ", word);
        line_pos = word_len + 1;
     }
     word = strtok(NULL," ");
  }
  if (strlen(line) > 0 && n_righe < CONF_MAX_RIGHE) {
      strcpy(righe[n_righe++], line);
  }
  return n_righe;
}


struct menu_item *ui_scelte_wrapped(const char *title, const char *txt, const char *const *voci, const int *valori, int n,
                                    void (*scelto)(struct menu_item *)) {
  char righe[CONF_MAX_RIGHE][CONF_COLONNE + 2];
  const int n_righe = conf_a_capo(txt, righe);
  const int altezza = 1   + 1   + n_righe + 1   + n;
  struct menu_item *root = ui_push_menu(CONF_LARGHEZZA, altezza > CONF_MAX_ALTEZZA ? CONF_MAX_ALTEZZA : altezza);
  int i;

  if (root == NULL) {
    return NULL;
  }
  root->scroll_text_first_row = 2;
  root->scroll_text_end_row = 2 + n_righe;
  ui_menu_add_read_only(root, title, READ_ONLY_HEADING);
  ui_menu_add_divider(root);
  for (i = 0; i < n_righe; i++) {
    ui_menu_add_read_only(root, righe[i], READ_ONLY_DESCRIPTION);
  }
  ui_menu_add_divider(root);
  for (i = 0; i < n; i++) {
    struct menu_item *item = ui_menu_add_button(MENU_ID_DO_NOTHING, root, voci[i]);
    if (item != NULL) {
      item->value = valori[i];
      item->on_value_changed = scelto;
    }
  }
  ui_menu_fit_height(20);
  ui_select_first_interactive_item();
  return root;
}

void ui_confirm_wrapped_labels(char *title, const char *txt, int ok_value,
                               int ok_id, const char *ok_label,
                               const char *cancel_label) {




  char righe[CONF_MAX_RIGHE][CONF_COLONNE + 2];
  const int n_righe = conf_a_capo(txt, righe);




  int con_pulsanti = (ok_id >= 0);
  int altezza = 1   + 1   + n_righe + 1
                + (con_pulsanti ? 2 : 0);
  if (altezza > CONF_MAX_ALTEZZA) {
    altezza = CONF_MAX_ALTEZZA;
  }

  struct menu_item *root = ui_push_menu(CONF_LARGHEZZA, altezza);

  root->scroll_text_first_row = 2;
  root->scroll_text_end_row = 2 + n_righe;
  struct menu_item *child = ui_menu_add_read_only(root, title,
                                                   READ_ONLY_HEADING);

  ui_menu_add_divider(root);
  for (int i = 0; i < n_righe; i++) {
    child = ui_menu_add_read_only(root, righe[i], READ_ONLY_DESCRIPTION);
  }

  ui_menu_add_divider(root);
  if (con_pulsanti) {
    child = ui_menu_add_button(MENU_CONFIRM_OK, root, ok_label);
    child->value = ok_value;
    child->sub_id = ok_id;

    ui_menu_add_button(MENU_CONFIRM_CANCEL, root, cancel_label);
  }

  ui_menu_fit_height(20);
  ui_select_first_interactive_item();

  ui_render_single_frame();
}

void ui_confirm_wrapped(char *title, const char *txt, int ok_value, int ok_id) {
  ui_confirm_wrapped_labels(title, txt, ok_value, ok_id, "OK", "CANCEL");
}






int ui_keyboard_shift_active(void) {
  return keyboard_shift != 0;
}


int ui_keyboard_ctrl_active(void) {
  return ui_ctrl != 0 || ui_commodore_down;
}

void ui_keyboard_clear_shift(void) {
  keyboard_shift = 0;
}

void ui_menu_set_button_value_fitted(struct menu_item *item,
                                     const char *value, int indent) {
  size_t available;
  size_t value_len;
  size_t menu_chars;
  size_t label_end;
  int width;

  if (item == NULL || item->type != BUTTON) {
    return;
  }
  if (value == NULL) {
    value = "";
  }

  strncpy(item->str_value, value, MAX_STR_VAL_LEN - 1);
  item->str_value[MAX_STR_VAL_LEN - 1] = '\0';
  item->prefer_str = 1;


  width = item->menu_width > 0 ? item->menu_width
                               : menu_roots[current_menu].menu_width;
  menu_chars = width > 0 ? (size_t)width / 8U : 0U;
  label_end = (size_t)(indent >= 0 ? indent : 0) + 1U + strlen(item->name);
  available = menu_chars > label_end + 2U ? menu_chars - label_end - 2U : 0U;
  if (available >= MAX_DSP_VAL_LEN) {
    available = MAX_DSP_VAL_LEN - 1U;
  }

  value_len = strlen(item->str_value);
  if (value_len <= available) {
    memcpy(item->displayed_value, item->str_value, value_len + 1U);
  } else if (available >= 4U) {
    memcpy(item->displayed_value, item->str_value, available - 3U);
    memcpy(item->displayed_value + available - 3U, "...", 4U);
  } else {
    size_t dots = available < 3U ? available : 3U;
    memset(item->displayed_value, '.', dots);
    item->displayed_value[dots] = '\0';
  }
}


void ui_error_wrapped(const char *txt) {
  ui_confirm_wrapped_labels("Error", txt, 0, -1, "OK", "CANCEL");
}



void ui_confirm_wrapped_cancel_default(char *title, const char *txt,
                                       int ok_value, int ok_id) {
  struct menu_item *it;
  ui_confirm_wrapped_labels(title, txt, ok_value, ok_id, "OK", "CANCEL");
  if (ok_id < 0) {
    return;
  }
  for (it = menu_roots[current_menu].first_child; it != NULL; it = it->next) {
    if (it->id == MENU_CONFIRM_CANCEL) {
      it->value = ok_value;
      it->sub_id = ok_id;
    }
  }
  ui_action_corpo(ACTION_Down);
  ui_render_single_frame();
}



void ui_confirm_wrapped_labels_cancel_default(char *title, const char *txt,
                                              int ok_value, int ok_id,
                                              const char *ok_label,
                                              const char *cancel_label) {
  struct menu_item *it;
  ui_confirm_wrapped_labels(title, txt, ok_value, ok_id, ok_label,
                            cancel_label);
  if (ok_id < 0) {
    return;
  }
  for (it = menu_roots[current_menu].first_child; it != NULL; it = it->next) {
    if (it->id == MENU_CONFIRM_CANCEL) {
      it->value = ok_value;
      it->sub_id = ok_id;
    }
  }
  ui_action_corpo(ACTION_Down);
  ui_render_single_frame();
}

// These nav functions are really inefficient...but oh well.











static int ui_move_cursor_muto(int direction) {
  int old_cursor = menu_cursor[current_menu];

  do {
    menu_cursor[current_menu] += direction;
    if (menu_cursor[current_menu] < 0) {
      menu_cursor[current_menu] = 0;
      break;
    }
    if (menu_cursor[current_menu] >= max_index[current_menu]) {
      menu_cursor[current_menu] = max_index[current_menu] - 1;
      break;
    }
  } while (!ui_cursor_is_selectable(menu_cursor[current_menu]));

  if (!ui_cursor_is_selectable(menu_cursor[current_menu])) {
    menu_cursor[current_menu] = old_cursor;
  }
  return menu_cursor[current_menu] != old_cursor;
}


static void ui_salta_righe(int direction, int righe) {
  int menu_index = current_menu;
  int prima = menu_cursor[current_menu];
  int mosse = 0;

  ui_action(direction < 0 ? ACTION_Up : ACTION_Down);
  if (current_menu != menu_index || menu_cursor[current_menu] == prima) {
    return;
  }
  while (righe <= 0 || mosse + 1 < righe) {
    if (!ui_move_cursor_muto(direction)) {
      break;
    }
    mosse++;
  }
  if (mosse > 0) {
    cursor_pos_updated();
    if (menu_cursor[current_menu] < menu_window_top[current_menu] ||
        menu_cursor[current_menu] >= menu_window_bottom[current_menu]) {
      ui_sync_cursor_item();
    }
  }
}

void ui_page_down() {
  int visible_rows = menu_window_bottom[current_menu] -
                     menu_window_top[current_menu];
  if (visible_rows > 0) {
    ui_salta_righe(1, visible_rows);
  }
}

void ui_page_up() {
  int visible_rows = menu_window_bottom[current_menu] -
                     menu_window_top[current_menu];
  if (visible_rows > 0) {
    ui_salta_righe(-1, visible_rows);
  }
}



















void ui_to_top() {
  if (menu_cursor[current_menu] != 0) {
    ui_salta_righe(-1, 0);
  }
}

void ui_to_bottom() {
  if (menu_cursor[current_menu] < max_index[current_menu] - 1) {
    ui_salta_righe(1, 0);
  }
}

void ui_find_first(char letter) {







  int n = max_index[current_menu];
  int start = menu_cursor[current_menu];
  int i;


  letter = tolower((unsigned char)letter);
  if (n <= 0) return;
  if (start < 0 || start >= n) start = n - 1;
  for (i = 1; i < n; i++) {
    int idx = (start + i) % n;
    int conta = 0;
    struct menu_item *it = ui_item_at_index(menu_roots[current_menu].first_child, idx, &conta);
    if (it == NULL || it->disabled || it->type == DIVIDER ||
        it->type == READ_ONLY_HEADING || it->type == READ_ONLY_DESCRIPTION) {
      continue;
    }
    if (it->name[0] != '\0' && tolower((unsigned char)it->name[0]) == letter) {
      menu_cursor[current_menu] = idx;
      cursor_pos_updated();
      ui_sync_cursor_item();
      return;
    }
  }
}

// Meant to be called immediately after a menu push to position
// the cursor to a known location. Also useful after a call to
// ui_to_top() to do the same.
void ui_set_cur_pos(int pos) {



  ui_traverse();
  while(menu_cursor[current_menu] < pos &&
        menu_cursor[current_menu] < max_index[current_menu] - 1) {
    int prima = menu_cursor[current_menu];
    ui_action(ACTION_Down);

    // We need to recompute max_index and the cursor after each move.
    ui_traverse();


    if (menu_cursor[current_menu] == prima) break;
  }
}




void ui_focus_item(struct menu_item *item) {
  if (item == NULL) {
    return;
  }
  ui_traverse();
  if (item->render_index >= 0) {
    ui_to_top();
    ui_set_cur_pos(item->render_index);
  }
}









struct menu_item *ui_menu_root(void) {
  return current_menu >= 0 ? &menu_roots[0] : NULL;
}

struct menu_item* ui_find_item_by_id(struct menu_item *node, int id) {
  if (node == NULL) {
    return NULL;
  }

  while (node != NULL) {
    if (node->id == id) return node;
    if (node->type == FOLDER) {
       struct menu_item *found = ui_find_item_by_id(node->first_child, id);
       if (found) return found;
    }
    node = node->next;
  }

  return NULL;
}

void ui_enable_osd(void) {



  joy_alza_tutto();
  emux_alza_la_tastiera();
  vkbd_tasti_alzati();
  if (!ui_enabled) {
    ui_tasti_del_menu_alzati();
  }
  osd_active = 1;
  ui_enabled = 1;

  if (!ui_mouse_sessione) {
    ui_mouse_sessione_apri();
  }
  ui_alt = 0;
  ui_ctrl = 0;


  ui_stato_normale();
  ui_make_transparent();
  circle_present_fbl(FB_LAYER_MASK(FB_LAYER_UI), 1  );
  circle_show_fbl(FB_LAYER_UI);
}

void ui_disable_osd(void) {
  osd_active = 0;
  lettore_mostrato = 0;
  lettore_rimette_vic();
  // We don't set ui_enabled to 0 here. We rely on
  // pop and toggle to dismiss OSDs which does the
  // right thing.
  circle_hide_fbl(FB_LAYER_UI);
}

void ui_dismiss_osd_if_active(void) {
  if (osd_active) {
     ui_pop_all_and_toggle();
     ui_disable_osd();
  }
}

void ui_set_render_current_item_only(int v) {
  ui_render_current_item_only = v;
}






















static FILE *passi_f = NULL;
static int passi_rotto = 0;

static void passi_riga(const char *verbo, const char *cosa) {








  if (passi_rotto) {
    return;
  }
  if (passi_f == NULL) {










    const int passi_3a = circle_board_type() == 0x0e;
    const char *passi_nome = passi_3a ? "/PASSI-3A.TXT" : "/PASSI.TXT";
    const char *passi_prima = passi_3a ? "/PASSI-3A-PRIMA.TXT" : "/PASSI-PRIMA.TXT";
    unlink(passi_prima);
    link(passi_nome, passi_prima);


    passi_f = fopen(passi_nome, "w");
    if (passi_f == NULL) {
      passi_rotto = 1;
      return;
    }
    fprintf(passi_f,
            "L'ULTIMA COSA CHE LA MACCHINA STAVA FACENDO.\n"
            "Se l'ultima riga dice \"PRIMA: X\" e non c'e' il suo\n"
            "\"FATTO: X\", e' li' che si e' fermata.\n"
            "Il giro di prima sta in %s.\n\n", passi_prima + 1);
  }
  fprintf(passi_f, "%8lu ms  %s %s\n", circle_get_ticks() / 1000, verbo,
          cosa);
  fflush(passi_f);
  fsync(fileno(passi_f));
}

void passo_prima(const char *cosa) { passi_riga("PRIMA:", cosa); }
void passo_fatto(const char *cosa) { passi_riga("FATTO:", cosa); }
void passo_nota(const char *cosa)  { passi_riga("NOTA: ", cosa); }





extern const char *volatile bmc_core0_dove;
void passo_nota_c0(const char *cosa) {
  char riga[176];
  const char *c0 = bmc_core0_dove;
  snprintf(riga, sizeof riga, "%s  [core 0: %s]", cosa, c0 != NULL ? c0 : "?");
  passi_riga("NOTA: ", riga);
}




int emu_get_keyboard_shiftlock(void) { return emux_get_shiftlock(); }

void emu_quick_func_interrupt(int button_assignment) {
  pending_emu_quick_func = button_assignment;
}

// These will revert back to 0 when the user moves off the
// current item.
void ui_canvas_reveal_temp(int layer) {
  if (layer == FB_LAYER_VIC && vic_showing) {
    ui_transparent = 1;
    ui_transparent_layer = layer;
    ui_set_render_current_item_only(1);
  }
  else if (layer == FB_LAYER_VDC && vdc_showing) {
    ui_transparent = 1;
    ui_transparent_layer = layer;
    ui_set_render_current_item_only(1);
  }
}

void emu_exit(void) {
  // We should never get here.  If we do, it's probably
  // because essential roms are missing.  So display a message
  // to that effect.
  int i;
  uint8_t *fb;
  int fb_pitch;
  int fb_width = 320;
  int fb_height = 240;

  circle_alloc_fbl(FB_LAYER_VIC, 0 /* indexed */, &fb,
                      fb_width, fb_height, &fb_pitch);
  circle_clear_fbl(FB_LAYER_VIC);
  circle_show_fbl(FB_LAYER_VIC);

  video_font = (uint8_t *)&font8x8_basic;
  for (i = 0; i < 256; ++i) {
    video_font_translate[i] = (8 * (i & 0x7f));
  }

  int x = 0;
  int y = 3;
  if (emux_mega65) {
    ui_draw_text_buf("MEGA65 (Xemu)", x, y, 1, fb, fb_pitch, 1);
  } else
  switch (emux_machine_class) {
    case BMC64_MACHINE_CLASS_VIC20:
      ui_draw_text_buf("VIC20 (Vice)", x, y, 1, fb, fb_pitch, 1);
      break;
    case BMC64_MACHINE_CLASS_C64:
      ui_draw_text_buf("C64 (Vice)", x, y, 1, fb, fb_pitch, 1);
      break;
    case BMC64_MACHINE_CLASS_SCPU64:
      ui_draw_text_buf("SCPU64 (Vice)", x, y, 1, fb, fb_pitch, 1);
      break;
    case BMC64_MACHINE_CLASS_C64DTV:
      ui_draw_text_buf("C64DTV (Vice)", x, y, 1, fb, fb_pitch, 1);
      break;
    case BMC64_MACHINE_CLASS_C128:
      ui_draw_text_buf("C128 (Vice)", x, y, 1, fb, fb_pitch, 1);
      break;
    case BMC64_MACHINE_CLASS_PLUS4:
      ui_draw_text_buf("PLUS4 (Vice)", x, y, 1, fb, fb_pitch, 1);
      break;
    case BMC64_MACHINE_CLASS_PLUS4EMU:
      ui_draw_text_buf("PLUS4 (Plus4Emu)", x, y, 1, fb, fb_pitch, 1);
      break;
    case BMC64_MACHINE_CLASS_PET:
      ui_draw_text_buf("PET (Vice)", x, y, 1, fb, fb_pitch, 1);
      break;
  }
  y += 8;
  ui_draw_text_buf("Emulator failed to start.", x, y, 1, fb, fb_pitch, 1);
  y += 8;
  ui_draw_text_buf("This most likely means you are missing", x, y, 1, fb,
                   fb_pitch, 1);
  y += 8;
  ui_draw_text_buf("ROM files. Or you have specified an", x, y, 1, fb,
                   fb_pitch, 1);
  y += 8;
  ui_draw_text_buf("invalid kernal, chargen or basic", x, y, 1, fb, fb_pitch, 1);
  y += 8;
  ui_draw_text_buf("ROM.  See the documentation.", x, y, 1, fb,
                   fb_pitch, 1);

  if (emux_machine_class != BMC64_MACHINE_CLASS_C64) {
     y += 16;
     ui_draw_text_buf("Hold Ctrl/Commodore + F7 for 5 seconds,", x, y, 1, fb,
                   fb_pitch, 1);
     y += 8;
     ui_draw_text_buf("then release F7 to reset back to C64.", x, y, 1, fb,
                   fb_pitch, 1);
  }

  circle_set_palette_fbl(FB_LAYER_VIC, 0, COLOR16(0, 0, 0));
  circle_set_palette_fbl(FB_LAYER_VIC, 1, COLOR16(255, 255, 255));
  circle_update_palette_fbl(FB_LAYER_VIC);
  circle_present_fbl(FB_LAYER_MASK(FB_LAYER_VIC), 0);



  for (;;) {
    if (modo_sicuro_chiesto) {
      modo_sicuro_chiesto = 0;
      menu_modo_sicuro_senza_macchina();
    }
    circle_sleep(20000);
  }
}

static void ui_update_children(struct menu_item *node,
                               int top, int left) {
  while (node != NULL) {
    node->menu_top = top;
    node->menu_left = left;

    if (node->type == FOLDER && node->first_child != NULL) {
      ui_update_children(node->first_child, top, left);
    }
    node = node->next;
  }
}







void ui_menu_fit_height_centrato(int max_rows);
void ui_menu_fit_height_centrato(int max_rows) {
  int prima = menu_roots[current_menu].menu_height;

  ui_menu_fit_height(max_rows);
  if (current_menu <= 0 || menu_roots[current_menu].menu_height == prima) {
    return;
  }
  menu_roots[current_menu].menu_top =
      menu_roots[0].menu_top + (menu_roots[0].menu_height - menu_roots[current_menu].menu_height) / 2;
  ui_update_children(menu_roots[current_menu].first_child, menu_roots[current_menu].menu_top,
                     menu_roots[current_menu].menu_left);
}







static void ui_aggiorna_misure(struct menu_item *node, int top, int left,
                               int width, int height) {
  while (node != NULL) {
    node->menu_top = top;
    node->menu_left = left;
    node->menu_width = width;
    node->menu_height = height;

    if (node->type == FOLDER && node->first_child != NULL) {
      ui_aggiorna_misure(node->first_child, top, left, width, height);
    }
    node = node->next;
  }
}

static void ui_reflow_menu_window(int menu_index) {
  int capacity = ui_menu_visible_rows(
      menu_roots[menu_index].menu_height, ui_menu_row_gap);
  int top = menu_window_top[menu_index];
  int max_top;

  if (capacity < 1) {
    capacity = 1;
  }
  max_top = max_index[menu_index] > capacity
                ? max_index[menu_index] - capacity
                : 0;
  if (top > max_top) {
    top = max_top;
  }
  if (menu_cursor[menu_index] < top) {
    top = menu_cursor[menu_index];
  } else if (menu_cursor[menu_index] >= top + capacity) {
    top = menu_cursor[menu_index] - capacity + 1;
  }
  if (top < 0) {
    top = 0;
  } else if (top > max_top) {
    top = max_top;
  }
  menu_window_top[menu_index] = top;
  menu_window_bottom[menu_index] = top + capacity;
}

static void ui_apply_menu_row_gap_layout(void) {
  int menu_index;

  if (current_menu < 0) {
    return;
  }

  for (menu_index = 0; menu_index <= current_menu; ++menu_index) {
    struct menu_item *root = &menu_roots[menu_index];
    int height = root->menu_rows <= 0
                     ? menu_height_chars * UI_MENU_GLYPH_HEIGHT
                     : ui_menu_altezza(root->menu_rows);

    root->menu_height = height;
    if (menu_index > 0) {
      root->menu_top = root->menu_rows <= 0
                           ? menu_roots[0].menu_top
                           : menu_roots[0].menu_top +
                                 (menu_roots[0].menu_height - height) / 2;
    }
    ui_aggiorna_misure(root->first_child, root->menu_top, root->menu_left,
                       root->menu_width, root->menu_height);
    ui_reflow_menu_window(menu_index);
  }
}














void ui_geometry_changed(int dpx, int dpy,
                         int fbw, int fbh,
                         int sw, int sh,
                         int dw, int dh) {

  // For the UI, we don't want to double the height like we do
  // with the actual display, so we take raster_skip into account
  // here.
  fbh = fbh / canvas_state[VIC_INDEX].raster_skip;
  fbw = fbw / ui_m65_fattore();
  fbh = fbh / ui_m65_fattore();

  // When the ui geometry changes, we need to update some menu
  // fields to match.
  if (fbw != ui_fb_w || fbh != ui_fb_h) {
     // Destroy old fb.
     if (ui_fb) {
        circle_free_fbl(FB_LAYER_UI);
     }

     lettore_mostrato = 0;
     lettore_rimette_vic();
     circle_alloc_fbl(FB_LAYER_UI, 0 /* indexed */, &ui_fb,
                      fbw, fbh, &ui_fb_pitch);
     circle_clear_fbl(FB_LAYER_UI);
    circle_set_palette32_fbl(FB_LAYER_UI, READ_ONLY_DESCRIPTION_COLOR,
              0xFFE0E0E0);
    circle_update_palette_fbl(FB_LAYER_UI);
     ui_fb_w = fbw;
     ui_fb_h = fbh;
   }
   menu_roots[0].menu_top = calc_root_menu_top();
   menu_roots[0].menu_left = calc_root_menu_left();
   ui_update_children(&menu_roots[0],
      menu_roots[0].menu_top, menu_roots[0].menu_left);
}
