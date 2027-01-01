#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <assert.h>
#include <ctype.h>
#include "plus4lib/plus4emu.h"
#include "plus4lib/acia_modem.h"
#include "../common/circle.h"
#include "../common/emux_api.h"
#include "../common/keycodes.h"
#include "../common/overlay.h"
#include "../common/demo.h"
#include "../common/menu.h"
#include "../common/kbd.h"




#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>
extern int xemu_mega65_main(int argc, char **argv);
#define M65_W  704
#define M65_H  576
#define M65_X0 48


extern uint8_t videostd_id;
#define M65_Y0 (videostd_id == 1 ? 0 : 16)
static void m65_tavolozza(void);
static void m65_avvia(void);
static void m65_voce_rom(struct menu_item *parent);
static void m65_rom_cambiata(struct menu_item *item);

extern const char *bmc_m65_805_rom(int *c_e);
static const char *m65_805_rom = NULL;
static int m65_665_rom(void) {
  int c_e = 0;
  m65_805_rom = bmc_m65_805_rom(&c_e);
  return m65_805_rom != NULL ? 1 : c_e ? 0 : -1;
}
static int m65_rom_open = 0;
static struct menu_item *m65_rom_item = NULL;
#define MENU_M65_ROM 25950

#define MENU_M65_SID_FILTRO 25963
#define MENU_M65_SID_CAMPIONAMENTO 25964
static int m65_357_filtro = 1;
static int m65_357_campionamento = 2;
static struct menu_item *m65_357_filtro_item = NULL;
static struct menu_item *m65_357_campionamento_item = NULL;
static void m65_357_voci(struct menu_item *parent);
static void m65_357_cambiata(struct menu_item *item);
static void m65_357_tick(void);
extern void bmc_m65_357_imposta(int filtro, int campionamento);
extern int bmc_m65_357_d63c(void);
extern void bmc_m65_357_stampe(void);
extern unsigned bmc_m65_357_ultimo_lavoro(int *c, int *f, int *core, int *tabella, unsigned long *ms_tabella,
                                          unsigned long *ms_sid);
#define MENU_M65_RESET_ALT 25951
#define MENU_M65_RESET_MEGA 25953
static void m65_327b_voci(struct menu_item *parent);
static void m65_327b_reset(int quale);
static void m65_327b_tick(void);
extern void bmc_m65_rom(int open);
static unsigned long m65_freno_us = 0;
static void m65_tasto_usb(int keysym, int premuto);
static void m65_alza_i_tasti(void);
#include <time.h>
#include <strings.h>
static int m65_attacca(int unit, const char *filename);
static void m65_stacca(int unit);
static int m65_autostart(const char *filename);
static int m65_338_tipo(const char *file);

static int m65_377_elenco(const char *path, void (*riga)(int tipo, unsigned int numero, const char *testo, void *ctx), void *ctx);
static int m65_377_avvia(const char *filename, unsigned int numero);
extern void bmc_m65_comando_dopo_il_reset(const char *comando);
extern void bmc_m65_avvia_comando(const char *comando);
static void m65_joystick_a_xemu(void);
extern void bmc_m65_reset(int soft);
extern int bmc_m65_monta(int unita, const char *file);
extern void bmc_m65_smonta(int unita);
extern void bmc_m65_avvia_prg(const char *file);
extern void bmc_m65_avvia_disco(void);
extern void bmc_m65_joystick(int porta, int bit);
extern int bmc_m65_porte_scambiate(void);
extern void bmc_m65_paddle(int porta, int valore);
extern void bmc_m65_mouse_mosso(int dx, int dy);
extern void bmc_m65_mouse_tasto(int bit, int giu);
extern void bmc_m65_mouse_rotella(int verso);
extern void bmc_m65_mouse_sensibilita(int percento);
void m65_mouse_sensibilita(int percento);
static int m65_778_sens = 100;
static int m65_797_tipo = BMX_MOUSE_TYPE_DEFAULT;
static void m65_797_scegli(int tipo);
extern time_t bmc_m65_time(time_t *t);
extern int bmc_sincronizza_file_scritti(void);
extern int bmc_m65_865_riversa(int subito);
static unsigned long m65_ultima_sincronia_us = 0;
static struct menu_item *m65_nascosta(void);

static int m65_ds_acceso = 0;
static int m65_ds_volume = 1000;
extern void bmc_m65_drive_suono_imposta(int acceso, int volume);
extern void bmc_m65_drive_suono_dischetto(int d, int inserito);
extern unsigned long bmc_m65_ds_passi, bmc_m65_ds_motori, bmc_m65_ds_quadri;
static void m65_326a_tick(void);

extern int bmc_m65_iec_attacca(int unita, const char *file);
extern void bmc_m65_iec_stacca(int unita);
extern int bmc_m65_iec_tipo(int unita);
extern unsigned bmc_m65_iec_testa(int unita);
extern void bmc_m65_iec_linee_del_mega65(void);
extern void bmc_m65_iec_scrivi(int unita);
extern void bmc_m65_drive_suono_modello(int d, int mille581);
extern void bmc_m65_drive_suono_motore(int d, int su);
extern void bmc_m65_drive_suono_testa(int d, int traccia, int dir);
static void m65_326b_tick(void);

#include "opencbm_xum1541.h"

static int m65_333_mappa = 0;
static struct menu_item *m65_333_mappa_item = NULL;
#define MENU_M65_MAPPA 25961
static void m65_33x_tasto(int keysym, int premuto);
static void m65_333_voce_mappa(struct menu_item *parent);
static void m65_333_mappa_cambiata(struct menu_item *item);
static void m65_332_tick(void);

#define M65_MAPPE 7
#define MENU_M65_LAYOUT 26030
static int m65_726_layout = 0;
static int m65_726_riga_shift = 0;
static int m65_726_tieni = 0;
static int m65_726_nomina(long key);
static int m65_726_blocco(void);
static void m65_726_azzera(void);
static void m65_726_sc(int sc, int premuto, int keysym);
static void m65_726_layout_cambiato(struct menu_item *item);
static void m65_726_tasti_del_menu(void);
static int m65_726_sx_giu(void);
extern void bmc_m65_caps(int giu);
extern int bmc_m65_caps_stato(void);
extern void bmc_m65_332_riga(char *riga, int n);

static void m65_344_barra(void);
extern void bmc_m65_344_tick(void);
extern int bmc_m65_344_spia(int d);
extern int bmc_m65_344_traccia(int d);
extern const char *bmc_m65_344_nome(int d);
extern void bmc_m65_344_riga(char *riga, int n);
extern int bmc_m65_iec_tipo(int unita);
extern int bmc_m65_iec_led(int unita);
static void m65_326c_voce_modello(struct menu_item *parent, int drive);

#define MENU_M65_SWAP 25970
static int m65_512_si = 0;
static struct menu_item *m65_512_item = NULL;
extern void bmc_m65_512_metti_voce(int si, int avviso);
extern void bmc_m65_512_quadro(void);
extern int bmc_m65_512_altro(int d);
static void m65_512_voce(struct menu_item *parent);
static void m65_512_cambiata(struct menu_item *item);
static void m65_512_autostart(void);

static int m65_511_fps = 0;
static int m65_511_evento = 0;
static void m65_511_schermo_segue(void);
static void m65_511_tick(void);
static void m65_326c_modello(int unit);
static void m65_326c_tick(void);

static int m65_scheda = 6;
static struct menu_item *m65_scheda_item = NULL;
#define MENU_M65_SCHEDA 25960
static void m65_voce_scheda(struct menu_item *parent);
static void m65_scheda_cambiata(struct menu_item *item);
static void m65_328_tick(void);
extern void bmc_m65_scheda(int id, int reset);
extern void bmc_m65_scheda_tick(void);
extern void bmc_m65_scheda_stato(int *modello, int *centesimi);

static Plus4VM            *vm = NULL;













static unsigned char p4_giu[128];








static char disco_nell_otto[MAX_STR_VAL_LEN] = "";





static char disco_nella_nove[MAX_STR_VAL_LEN] = "";

static void manda_tasto(int codice, int premuto) {
  if (codice < 0 || codice >= 128) {
    return;
  }
  p4_giu[codice] = premuto ? 1 : 0;
  Plus4VM_KeyboardEvent(vm, codice, premuto);
}
static Plus4VideoDecoder  *videoDecoder = NULL;

#define TEXT_LINE_LEN 80




#define P4_DRIVE_NIENTE 2










#define MAX_KEY_SYM 0x108
#define P4_SHIFT 15

#define P4_CBM 61








#define TF_SHIFT_MIO     1
#define TF_SHIFT_LIBERO  8
#define TF_SHIFT_TOLTO  16
#define TF_ALTRA_RIGA   32
#define TF_SHIFT_FERMO  64



#define TF_CBM_MIO     2048
#define TF_TENUTE (TF_SHIFT_MIO | TF_SHIFT_LIBERO | TF_SHIFT_TOLTO | \
                   TF_ALTRA_RIGA | TF_SHIFT_FERMO | TF_CBM_MIO)



static int default_bmc64_keycode_to_plus4emu(long keycode);


static int keysymToP4Code[MAX_KEY_SYM];
static int keysymBandiere[MAX_KEY_SYM];







static int keysymP4Shiftato[MAX_KEY_SYM];
static int keysymBandiereShiftate[MAX_KEY_SYM];









static int p4_dato[MAX_KEY_SYM];
static int bandiere_date[MAX_KEY_SYM];

static int shift_fisico = 0;



static int shift_fermo = 0;


static void tastiera_azzera_stato(void) {
  int c;
  for (c = 0; c < MAX_KEY_SYM; c++) {
    p4_dato[c] = -1;
    bandiere_date[c] = 0;
  }
  shift_fisico = 0;
  shift_fermo = 0;
}




static void mappa_azzera(void) {
  int i;
  for (i = 0; i < MAX_KEY_SYM; i++) {
    keysymToP4Code[i] = default_bmc64_keycode_to_plus4emu(i);
    keysymBandiere[i] = TF_SHIFT_LIBERO;
    keysymP4Shiftato[i] = -1;
    keysymBandiereShiftate[i] = 0;
  }
}



static int mappa_riga(char *line) {
  char *sym_name;
  char *pezzo;
  int p4code;
  int bandiere;
  int keysym;





  pezzo = strchr(line, '#');
  if (pezzo != NULL) {
    *pezzo = '\0';
  }

  sym_name = strtok(line, " \t\r\n");
  if (sym_name == NULL) {
    return 0;
  }
  pezzo = strtok(NULL, " \t\r\n");
  if (pezzo == NULL) {
    return 0;
  }
  p4code = atoi(pezzo);
  pezzo = strtok(NULL, " \t\r\n");
  bandiere = (pezzo != NULL) ? atoi(pezzo) : 0;






  bandiere &= TF_TENUTE;
  if (bandiere == 0) {
    bandiere = TF_SHIFT_LIBERO;
  }

  keysym = (int)kbd_arch_keyname_to_keynum(sym_name);
  if (keysym <= 0 || keysym >= MAX_KEY_SYM) {
    printf("WARNING: Ignoring keysym %s\n", sym_name);
    return 0;
  }


  if (p4code < -1 || p4code >= 128) {
    printf("WARNING: keysym %s, codice %d fuori dalla matrice\n",
           sym_name, p4code);
    return 0;
  }




  if ((keysymBandiere[keysym] & TF_ALTRA_RIGA) &&
      keysymP4Shiftato[keysym] < 0) {
    keysymP4Shiftato[keysym] = p4code;
    keysymBandiereShiftate[keysym] = bandiere;
  } else {
    keysymToP4Code[keysym] = p4code;
    keysymBandiere[keysym] = bandiere;
    keysymP4Shiftato[keysym] = -1;
    keysymBandiereShiftate[keysym] = 0;
  }
  return 1;
}










static void rifai_lo_shift(void) {
  int mio = 0;
  int tolto = 0;
  int i;

  for (i = 0; i < MAX_KEY_SYM; i++) {
    if (p4_dato[i] < 0) {
      continue;
    }
    if (bandiere_date[i] & TF_SHIFT_MIO) {
      mio = 1;
    }
    if (bandiere_date[i] & TF_SHIFT_TOLTO) {
      tolto = 1;
    }
  }
  manda_tasto(P4_SHIFT,
              (!tolto && (shift_fisico || mio)) || shift_fermo);
}




static void rifai_il_cbm(void) {
  int giu = 0;
  int i;

  for (i = 0; i < MAX_KEY_SYM; i++) {
    if (p4_dato[i] == P4_CBM ||
        (p4_dato[i] >= 0 && (bandiere_date[i] & TF_CBM_MIO))) {
      giu = 1;
    }
  }
  manda_tasto(P4_CBM, giu);
}


static void tasto_evento(int keysym, int premuto) {
  int p4code;
  int bandiere;

  if (1) {
    m65_33x_tasto(keysym, premuto);
    return;
  }

  if (keysym < 0 || keysym >= MAX_KEY_SYM) {
    return;
  }

  if (premuto) {


    if (shift_fisico && keysymP4Shiftato[keysym] >= 0) {
      p4code = keysymP4Shiftato[keysym];
      bandiere = keysymBandiereShiftate[keysym];
    } else {
      p4code = keysymToP4Code[keysym];
      bandiere = keysymBandiere[keysym];
    }
  } else {

    p4code = p4_dato[keysym];
    bandiere = bandiere_date[keysym];
    p4_dato[keysym] = -1;
    bandiere_date[keysym] = 0;
  }

  if (p4code < 0) {
    return;
  }




  if (bandiere & TF_SHIFT_FERMO) {
    if (premuto) {
      shift_fermo = !shift_fermo;
      rifai_lo_shift();
    }
    return;
  }

  if (p4code == P4_SHIFT) {
    shift_fisico = premuto;
    if (premuto) {
      p4_dato[keysym] = p4code;
      bandiere_date[keysym] = bandiere;
    }
    rifai_lo_shift();
    return;
  }

  if (premuto) {






    if (p4_dato[keysym] >= 0 && p4_dato[keysym] != p4code) {
      manda_tasto(p4_dato[keysym], 0);
    }
    p4_dato[keysym] = p4code;
    bandiere_date[keysym] = bandiere;



    rifai_lo_shift();

    rifai_il_cbm();
    if (p4code != P4_CBM) {
      manda_tasto(p4code, 1);
    }
  } else {


    if (p4code != P4_CBM) {
      manda_tasto(p4code, 0);
    }
    rifai_lo_shift();
    rifai_il_cbm();
  }
}


// Global state variables
static uint8_t *fb_buf;
static int fb_pitch;





static const unsigned char p4_tavolozza[128 * 3] = {
  0x00, 0x00, 0x00, 0x27, 0x27, 0x27, 0x60, 0x0F, 0x10, 0x00, 0x40, 0x3F,
  0x56, 0x04, 0x66, 0x00, 0x4B, 0x00, 0x1A, 0x1A, 0x8C, 0x35, 0x34, 0x00,
  0x53, 0x1E, 0x00, 0x47, 0x28, 0x00, 0x18, 0x43, 0x00, 0x61, 0x08, 0x34,
  0x00, 0x47, 0x1E, 0x04, 0x29, 0x7A, 0x28, 0x13, 0x8F, 0x08, 0x48, 0x00,
  0x00, 0x00, 0x00, 0x37, 0x37, 0x37, 0x6F, 0x1E, 0x1F, 0x00, 0x4F, 0x4E,
  0x65, 0x13, 0x75, 0x04, 0x5A, 0x05, 0x2A, 0x2A, 0x9C, 0x44, 0x44, 0x00,
  0x63, 0x2E, 0x00, 0x56, 0x38, 0x00, 0x28, 0x52, 0x00, 0x70, 0x17, 0x43,
  0x00, 0x56, 0x2E, 0x14, 0x38, 0x8A, 0x38, 0x22, 0x9E, 0x17, 0x58, 0x00,
  0x00, 0x00, 0x00, 0x43, 0x43, 0x43, 0x7C, 0x2B, 0x2C, 0x0B, 0x5C, 0x5B,
  0x72, 0x20, 0x82, 0x11, 0x67, 0x11, 0x36, 0x37, 0xA8, 0x51, 0x50, 0x00,
  0x6F, 0x3A, 0x00, 0x63, 0x44, 0x00, 0x34, 0x5F, 0x00, 0x7D, 0x24, 0x50,
  0x0A, 0x63, 0x3A, 0x21, 0x45, 0x96, 0x45, 0x2F, 0xAB, 0x24, 0x65, 0x00,
  0x00, 0x00, 0x00, 0x55, 0x55, 0x55, 0x8D, 0x3C, 0x3D, 0x1C, 0x6D, 0x6C,
  0x83, 0x31, 0x93, 0x22, 0x78, 0x22, 0x47, 0x48, 0xB9, 0x62, 0x61, 0x00,
  0x80, 0x4B, 0x11, 0x74, 0x55, 0x00, 0x45, 0x70, 0x00, 0x8E, 0x35, 0x61,
  0x1B, 0x74, 0x4B, 0x32, 0x56, 0xA7, 0x56, 0x40, 0xBC, 0x35, 0x76, 0x00,
  0x00, 0x00, 0x00, 0x79, 0x79, 0x79, 0xB2, 0x61, 0x62, 0x40, 0x91, 0x90,
  0xA7, 0x55, 0xB7, 0x46, 0x9D, 0x47, 0x6C, 0x6C, 0xDE, 0x86, 0x86, 0x14,
  0xA5, 0x70, 0x35, 0x99, 0x7A, 0x22, 0x6A, 0x94, 0x15, 0xB3, 0x59, 0x86,
  0x3F, 0x98, 0x70, 0x56, 0x7B, 0xCC, 0x7A, 0x64, 0xE1, 0x59, 0x9A, 0x22,
  0x00, 0x00, 0x00, 0xA9, 0xA9, 0xA9, 0xE1, 0x90, 0x91, 0x70, 0xC1, 0xC0,
  0xD7, 0x85, 0xE7, 0x76, 0xCC, 0x76, 0x9C, 0x9C, 0xFF, 0xB6, 0xB6, 0x44,
  0xD5, 0xA0, 0x65, 0xC8, 0xA9, 0x52, 0x9A, 0xC4, 0x45, 0xE2, 0x89, 0xB5,
  0x6F, 0xC8, 0xA0, 0x86, 0xAA, 0xFB, 0xAA, 0x94, 0xFF, 0x89, 0xCA, 0x52,
  0x00, 0x00, 0x00, 0xC7, 0xC7, 0xC7, 0xFF, 0xAF, 0xB0, 0x8F, 0xE0, 0xDF,
  0xF6, 0xA3, 0xFF, 0x94, 0xEB, 0x95, 0xBA, 0xBA, 0xFF, 0xD4, 0xD4, 0x62,
  0xF3, 0xBE, 0x83, 0xE7, 0xC8, 0x70, 0xB8, 0xE2, 0x63, 0xFF, 0xA7, 0xD4,
  0x8D, 0xE7, 0xBE, 0xA4, 0xC9, 0xFF, 0xC8, 0xB3, 0xFF, 0xA8, 0xE8, 0x70,
  0x00, 0x00, 0x00, 0xFA, 0xFA, 0xFA, 0xFF, 0xE2, 0xE3, 0xC2, 0xFF, 0xFF,
  0xFF, 0xD6, 0xFF, 0xC7, 0xFF, 0xC8, 0xED, 0xED, 0xFF, 0xFF, 0xFF, 0x95,
  0xFF, 0xF1, 0xB6, 0xFF, 0xFB, 0xA3, 0xEB, 0xFF, 0x96, 0xFF, 0xDA, 0xFF,
  0xC0, 0xFF, 0xF1, 0xD7, 0xFC, 0xFF, 0xFB, 0xE6, 0xFF, 0xDB, 0xFF, 0xA3,
};


static uint16_t riga16[512];

static uint8_t *mappa565 = NULL;

static uint16_t p4_rgb565(int r, int g, int b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}


static void p4_prepara_tavolozza(void) {
  int i;

  if (1) {
    m65_tavolozza();
    return;
  }

  for (i = 0; i < 128; i++) {
    circle_set_palette_fbl(FB_LAYER_VIC, (uint8_t)i,
        p4_rgb565(p4_tavolozza[i * 3], p4_tavolozza[i * 3 + 1],
                  p4_tavolozza[i * 3 + 2]));
  }
  circle_update_palette_fbl(FB_LAYER_VIC);

  if (mappa565 != NULL) {
    return;
  }
  mappa565 = (uint8_t *)malloc(65536);
  if (mappa565 == NULL) {
    return;
  }


  for (int v = 0; v < 65536; v++) {
    int r = ((v >> 11) & 0x1F) << 3;
    int g = ((v >> 5) & 0x3F) << 2;
    int b = (v & 0x1F) << 3;
    int migliore = 0;
    long distanza = 1L << 30;
    for (i = 0; i < 128; i++) {
      int dr = r - p4_tavolozza[i * 3];
      int dg = g - p4_tavolozza[i * 3 + 1];
      int db = b - p4_tavolozza[i * 3 + 2];
      long d = (long)dr * dr * 3 + (long)dg * dg * 6 + (long)db * db;
      if (d < distanza) {
        distanza = d;
        migliore = i;
      }
    }
    mappa565[v] = (uint8_t)migliore;
  }
}
static int ui_trap;
static int wait_vsync;
static int ui_warp;
static int joy_latch_value[2];
static int is_tape_motor;
static int is_tape_motor_tick;
static int is_tape_seeking;
static int is_tape_seeking_dir;
static int is_tape_seeking_tick;




static int p4_nastro_svelto = 0;
static double tape_counter_offset;
static char last_iec_dir[256];
static int vertical_res;
static int raster_low;
static int time_advance;

// Things that need to be saved and restored.
int reset_tape_with_cpu = 1;
int tape_feedback = 0;
int ram_size = 64;
int sid_model = 0;


int sid_card = 0;
int sid_write_access = 0;
int sid_digiblaster = 0;
int drive_model_8 = 0;





int drive_model_9 = P4_DRIVE_NIENTE;






int iec_8 = 0;
int iec_9 = 0;
int attach_3plus1_roms = 0;
int keyboard_mapping = 1;



int keyboard_layout = 0;
char rom_basic[MAX_STR_VAL_LEN];
char rom_kernal[MAX_STR_VAL_LEN];
char rom_c0_lo[MAX_STR_VAL_LEN];
char rom_c0_hi[MAX_STR_VAL_LEN];
char rom_c1_lo[MAX_STR_VAL_LEN];
char rom_c1_hi[MAX_STR_VAL_LEN];
char rom_c2_lo[MAX_STR_VAL_LEN];
char rom_c2_hi[MAX_STR_VAL_LEN];
char rom_1541[MAX_STR_VAL_LEN];
char rom_1551[MAX_STR_VAL_LEN];
char rom_1581[MAX_STR_VAL_LEN];
int rom_basic_off;
int rom_kernal_off;
int rom_c0_lo_off;
int rom_c0_hi_off;
int rom_c1_lo_off;
int rom_c1_hi_off;
int rom_c2_lo_off;
int rom_c2_hi_off;
int rom_1541_off;
int rom_1551_off;
int rom_1581_lo_off;
int rom_1581_hi_off;
int color_brightness = 1000;
int color_contrast = 666;
int color_gamma = 800;
int color_tint = 1000;
int color_saturation = 1000;
int raster_skip = 1;
int crt_filter = 1;

static struct menu_item *sid_model_item;
static struct menu_item *sid_card_item;
static struct menu_item *sid_write_access_item;
static struct menu_item *sid_digiblaster_item;
static struct menu_item *tape_feedback_item;
static struct menu_item *ram_size_item;
static struct menu_item *drive_model_8_item;
static struct menu_item *drive_model_9_item;
static struct menu_item *attach_3plus1_roms_item;
static struct menu_item *keyboard_mapping_item;
static struct menu_item *keyboard_layout_item;

static struct menu_item *c0_lo_item;
static struct menu_item *c0_hi_item;
static struct menu_item *c1_lo_item;
static struct menu_item *c1_hi_item;
static struct menu_item *c2_lo_item;
static struct menu_item *c2_hi_item;

static struct menu_item *c0_lo_offset_item;
static struct menu_item *c0_hi_offset_item;
static struct menu_item *c1_lo_offset_item;
static struct menu_item *c1_hi_offset_item;
static struct menu_item *c2_lo_offset_item;
static struct menu_item *c2_hi_offset_item;

static uint32_t prev_drive_state;
static int drive_led_colors[4];

#define COLOR16(r,g,b) (((r)>>3)<<11 | ((g)>>2)<<5 | (b)>>3)

static void init_video(void);

static int p4_isspace(char c) {
  return (c == '\f' || c == '\n' || c == '\r' || c == '\t' || c == '\v');
}

static void rtrim(char *txt) {
  if (!txt) return;
  int p=strlen(txt)-1;
  while (p >= 0 && p4_isspace(txt[p])) { txt[p] = '\0'; p--; }
}

static char* ltrim(char *txt) {
  if (!txt) return NULL;
  int p=0;
  while (p4_isspace(txt[p])) { p++; }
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





extern const uint8_t meminitdata_chrwom[] __attribute__((weak));

static void set_video_font(void) {
  int i;
  int minuscole = 0x400;
  int letta = 0;

  // Temporary for now. Need to figure out how to get this from the emulator's
  // ROM. Just read the file ourselves.
  uint8_t* chargen = calloc(1, 4096); // never freed
  FILE* fp = fopen(rom_kernal, "r");
  if (fp != NULL) {
    letta = fseek(fp, 0x1000, SEEK_SET) == 0 && fread(chargen,1,4096,fp) == 4096;
    fclose(fp);
  }
  if (!letta && meminitdata_chrwom != NULL) {
    memcpy(chargen, meminitdata_chrwom, 4096);
    minuscole = 0x800;
  }
  if (!letta) {
    printf("[MENU] %s non c'e' o e' corta: le lettere del menu sono quelle %s\n", rom_kernal, meminitdata_chrwom != NULL ? "libere del MEGA65" : "che mancano");
  }

  video_font = &chargen[minuscole];
  raw_video_font = &chargen[0x000];
  for (i = 0; i < 256; ++i) {
    video_font_translate[i] = 8 * ascii_to_petscii[i];
  }
}

static void apply_sid_config() {
  int sid_flags = sid_model_item->choice_ints[sid_model_item->value];
  if (sid_write_access_item->value) sid_flags |= 0x2;
  Plus4VM_SetSIDConfiguration(vm, sid_flags, sid_digiblaster_item->value, 0);





  Plus4VM_SetEnableSIDEmulation(vm, sid_card_item ?
                                    sid_card_item->value : 0);
}



static int carica_banco_cartuccia(int banco, struct menu_item *voce,
                                  int scarto) {
  struct stat s;

  if (voce == NULL || strlen(voce->str_value) == 0) {
    return 1;
  }
  if (scarto != 0 && stat(voce->str_value, &s) == 0 && s.st_size <= scarto) {
    scarto = 0;
  }
  if (Plus4VM_LoadROM(vm, banco, voce->str_value, scarto) != PLUS4EMU_SUCCESS) {
    printf("plus4emu: banco %d, '%s' (+%d) NON si carica\n",
           banco, voce->str_value, scarto);
    return 0;
  }
  return 1;
}




static struct menu_item **const p4_crt_voci[4] = { &c1_lo_item, &c1_hi_item, &c2_lo_item, &c2_hi_item };
static struct menu_item **const p4_crt_scarti[4] = { &c1_lo_offset_item, &c1_hi_offset_item, &c2_lo_offset_item, &c2_hi_offset_item };
static char p4_avviata[MAX_STR_VAL_LEN];
static const char *p4_perche = NULL;

static int p4_e_un_crt(const char *file) {
  const char *punto = strrchr(file, '.');
  return punto != NULL && tolower((unsigned char)punto[1]) == 'c' && tolower((unsigned char)punto[2]) == 'r' &&
         tolower((unsigned char)punto[3]) == 't' && punto[4] == '\0';
}


static int p4_crt_intero(FILE *f, const unsigned char *h) {
  long dove = ((long)h[0x11] << 16) | ((long)h[0x12] << 8) | (long)h[0x13];
  unsigned char c[0x10];
  long lungo;
  int buoni = 0;

  if (fseek(f, 0, SEEK_END) != 0 || (lungo = ftell(f)) < 0) {
    return 0;
  }
  while (dove >= 0x40 && fseek(f, dove, SEEK_SET) == 0 && fread(c, 1, sizeof(c), f) == sizeof(c) && memcmp(c, "CHIP", 4) == 0) {
    const long pacchetto = ((long)c[5] << 16) | ((long)c[6] << 8) | (long)c[7];
    const int banco = (c[10] << 8) | c[11];
    const int inizio = (c[12] << 8) | c[13];
    const int misura = (c[14] << 8) | c[15];
    if (pacchetto < 0x10 + misura || dove + 0x10 + misura > lungo) {
      return 0;
    }
    if (banco <= 1 && (inizio == 0x8000 || inizio == 0xC000) && (misura == 0x1000 || misura == 0x2000 || misura == 0x4000)) {
      buoni++;
    }
    dove += pacchetto;
  }
  return buoni;
}


static int p4_crt_va(const char *file) {
  unsigned char h[0x40];
  int intero = 0;
  FILE *f = fopen(file, "rb");

  p4_perche = NULL;
  if (f == NULL) {
    return 0;
  }
  p4_perche = "This .CRT file is damaged";
  if (fread(h, 1, sizeof(h), f) == sizeof(h)) {
    if (memcmp(h, "PLUS4 CARTRIDGE ", 16) != 0) {
      p4_perche = "This is not a Plus/4 cartridge";
    } else if (h[0x16] != 0 || h[0x17] != 0) {
      p4_perche = "Plus4Emu does not have the hardware\nof this cartridge: use the Plus/4";
    } else if ((intero = p4_crt_intero(f, h)) != 0) {
      p4_perche = NULL;
    }
  }
  fclose(f);
  return intero != 0;
}




static int p4_rom_banchi(const char *file) {
  unsigned char h[10];
  int banchi = 0;
  FILE *f = fopen(file, "rb");

  if (f == NULL) {
    return 0;
  }
  if (fread(h, 1, sizeof(h), f) == sizeof(h) && memcmp(h + 7, "CBM", 3) == 0 && fseek(f, 0, SEEK_END) == 0) {
    const long lungo = ftell(f);
    banchi = lungo == 0x8000 ? 2 : lungo == 0x4000 || lungo == 0x2000 || lungo == 0x1000 ? 1 : 0;
  }
  fclose(f);
  return banchi;
}


static int p4_rom_in_c2(const char *file) {
  static const unsigned char banco3[] = { 0xA2, 0x03, 0x86, 0xFB, 0x9D, 0xD0, 0xFD };
  unsigned char rom[512];
  size_t i, n;
  FILE *f = fopen(file, "rb");

  if (f == NULL) {
    return 0;
  }
  n = fread(rom, 1, sizeof(rom), f);
  fclose(f);
  for (i = 0; i + sizeof(banco3) <= n; i++) {
    if (memcmp(rom + i, banco3, sizeof(banco3)) == 0) {
      return 1;
    }
  }
  return 0;
}


static int p4_e_un_programma(const char *file) {
  unsigned char h[2] = { 0, 0 };
  FILE *f = fopen(file, "rb");

  if (f != NULL) {
    if (fread(h, 1, sizeof(h), f) != sizeof(h)) {
      h[0] = 0;
    }
    fclose(f);
  }
  return h[0] == 0x01 && h[1] == 0x10;
}

static void p4_crt_nome(struct menu_item *voce, const char *file) {
  snprintf(voce->str_value, MAX_STR_VAL_LEN, "%s", file);
  snprintf(voce->displayed_value, MAX_DSP_VAL_LEN, "%s", file);
}



static int p4_crt_nei_banchi(const char *file, int dal_menu) {
  const int rom = p4_e_un_crt(file) ? 0 : p4_rom_banchi(file);
  const int da = rom != 0 && p4_rom_in_c2(file) ? 2 : 0;
  const int resta = dal_menu && rom != 0 && da == 0 ? 0xC : 0;
  int b;
  int presi = 0;

  if (rom == 0 && !p4_e_un_crt(file)) {
    return 0;
  }
  for (b = 0; b < 4; b++) {
    if (resta & (1 << b)) {
      continue;
    }
    if (rom != 0 && (b < da || b >= da + rom)) {
      Plus4VM_LoadROM(vm, (uint8_t)(4 + b), "", 0);
    } else if (Plus4VM_LoadROM(vm, (uint8_t)(4 + b), file, rom != 0 ? (b - da) * 16384 : 0) == PLUS4EMU_SUCCESS) {
      presi |= 1 << b;
    }
  }
  for (b = 0; b < 4; b++) {
    if (resta & (1 << b)) {
      continue;
    }
    if (presi) {
      p4_crt_nome(*p4_crt_voci[b], (presi & (1 << b)) ? file : "");
      (*p4_crt_scarti[b])->value = rom != 0 && b >= da && b < da + rom ? (b - da) * 16384 : 0;
    } else {
      carica_banco_cartuccia(4 + b, *p4_crt_voci[b], (*p4_crt_scarti[b])->value);
    }
  }
  printf("plus4emu: '%s': banchi %X\n", file, presi);
  return presi;
}


static void p4_crt_via(const char *file) {
  char questa[MAX_STR_VAL_LEN];
  int b;
  int quanti = 0;

  snprintf(questa, sizeof(questa), "%s", file);
  for (b = 0; b < 4; b++) {
    quanti += questa[0] != '\0' && strcmp((*p4_crt_voci[b])->str_value, questa) == 0;
  }
  for (b = 0; b < 4; b++) {
    if (questa[0] != '\0' && strcmp((*p4_crt_voci[b])->str_value, questa) == 0) {
      Plus4VM_LoadROM(vm, (uint8_t)(4 + b), "", 0);
      p4_crt_nome(*p4_crt_voci[b], "");
      if (quanti > 1) {
        (*p4_crt_scarti[b])->value = 0;
      }
    }
  }
}


static int p4_da_salvare(const struct menu_item *voce) {
  return voce->str_value[0] != '\0' && strcmp(voce->str_value, p4_avviata) != 0;
}

const char *emux_autostart_perche(void) {
  return p4_perche;
}

static int apply_rom_config() {
  if (Plus4VM_LoadROM(vm, 0x00, rom_basic, 0) != PLUS4EMU_SUCCESS)
    return 1;

  if (Plus4VM_LoadROM(vm, 0x01, rom_kernal, 0) != PLUS4EMU_SUCCESS)
    return 1;

  if (Plus4VM_LoadROM(vm, 0x10, rom_1541, 0) != PLUS4EMU_SUCCESS)
    return 1;

  Plus4VM_LoadROM(vm, 0x20, rom_1551, 0);
  Plus4VM_LoadROM(vm, 0x30, rom_1581, 0);
  Plus4VM_LoadROM(vm, 0x31, rom_1581, 16384);




  carica_banco_cartuccia(2, c0_lo_item, c0_lo_offset_item->value);
  carica_banco_cartuccia(3, c0_hi_item, c0_hi_offset_item->value);
  carica_banco_cartuccia(4, c1_lo_item, c1_lo_offset_item->value);
  carica_banco_cartuccia(5, c1_hi_item, c1_hi_offset_item->value);
  carica_banco_cartuccia(6, c2_lo_item, c2_lo_offset_item->value);
  carica_banco_cartuccia(7, c2_hi_item, c2_hi_offset_item->value);

  return 0;
}

static int apply_settings() {
  // Here, we should make whatever calls are necessary to configure the VM
  // according to any settings that were loaded.
  apply_sid_config();
  Plus4VM_SetTapeFeedbackLevel(vm, tape_feedback);
  Plus4VM_SetRAMConfiguration(vm, ram_size, 0x99999999UL);
  return apply_rom_config();
}









static int modem_attaccato = 0;

static void acia_secondo_la_memoria(int ram) {
  if (modem_attaccato) {
    Plus4VM_SetEnableACIAEmulation(vm, ram >= 64 ? 1 : 0);
  }
}

// This is only used for the latch func for row/col which
// is really only used for the virtual keyboard. Even USB
// GPIO ends up using the keymap so it must match the
// kernel's keysym table.
static int rowColToP4Code[8][8] = {
 {0, 8,  16, 24, 32, 48, 43, 56},
 {1, 9,  17, 25, 33, 41, 49, 57},
 {2, 10, 18, 26, 34, 42, 50, 58},
 {3, 11, 19, 27, 35, 51, 40, 59},
 {4, 12, 20, 28, 36, 44, 52, 60},
 {5, 13, 21, 29, 37, 45, 53, 61},
 {6, 14, 22, 30, 38, 46, 54, 62},
 {7, 15, 23, 31, 39, 47, 55, 63},
};

//     0: Del          1: Return       2: £            3: Help
//     4: F1           5: F2           6: F3           7: @
//     8: 3            9: W           10: A           11: 4
//    12: Z           13: S           14: E           15: Shift
//    16: 5           17: R           18: D           19: 6
//    20: C           21: F           22: T           23: X
//    24: 7           25: Y           26: G           27: 8
//    28: B           29: H           30: U           31: V
//    32: 9           33: I           34: J           35: 0
//    36: M           37: K           38: O           39: N
//    40: Down        41: P           42: L           43: Up
//    44: .           45: :           46: -           47: ,
//    48: Left        49: *           50: ;           51: Right
//    52: Esc         53: =           54: +           55: /
//    56: 1           57: Home        58: Ctrl        59: 2
//    60: Space       61: C=          62: Q           63: Stop
static int default_bmc64_keycode_to_plus4emu(long keycode) {
   switch (keycode) {
      case KEYCODE_Backspace:
         return 0;
      case KEYCODE_Return:
         return 1;
      case KEYCODE_BackSlash:
         return 2;
      case KEYCODE_F7:
         return 3;
      case KEYCODE_F1:
         return 4;
      case KEYCODE_F2:
         return 5;
      case KEYCODE_F3:
         return 6;
      case KEYCODE_Insert:
         return 7;
      case KEYCODE_3:
         return 8;
      case KEYCODE_w:
         return 9;
      case KEYCODE_a:
         return 10;
      case KEYCODE_4:
         return 11;
      case KEYCODE_z:
         return 12;
      case KEYCODE_s:
         return 13;
      case KEYCODE_e:
         return 14;
      case KEYCODE_LeftShift:
      case KEYCODE_RightShift:
         return 15;
      case KEYCODE_5:
         return 16;
      case KEYCODE_r:
         return 17;
      case KEYCODE_d:
         return 18;
      case KEYCODE_6:
         return 19;
      case KEYCODE_c:
         return 20;
      case KEYCODE_f:
         return 21;
      case KEYCODE_t:
         return 22;
      case KEYCODE_x:
         return 23;
      case KEYCODE_7:
         return 24;
      case KEYCODE_y:
         return 25;
      case KEYCODE_g:
         return 26;
      case KEYCODE_8:
         return 27;
      case KEYCODE_b:
         return 28;
      case KEYCODE_h:
         return 29;
      case KEYCODE_u:
         return 30;
      case KEYCODE_v:
         return 31;
      case KEYCODE_9:
         return 32;
      case KEYCODE_i:
         return 33;
      case KEYCODE_j:
         return 34;
      case KEYCODE_0:
         return 35;
      case KEYCODE_m:
         return 36;
      case KEYCODE_k:
         return 37;
      case KEYCODE_o:
         return 38;
      case KEYCODE_n:
         return 39;
      case KEYCODE_Down:
         return 40;
      case KEYCODE_p:
         return 41;
      case KEYCODE_l:
         return 42;
      case KEYCODE_Up:
         return 43;
      case KEYCODE_Period:
         return 44;
      case KEYCODE_SemiColon:
         return 45;
      case KEYCODE_LeftBracket:
         return 46;
      case KEYCODE_Comma:
         return 47;
      case KEYCODE_Left:
         return 48;
      case KEYCODE_Dash:
         return 49;
      case KEYCODE_SingleQuote:
         return 50;
      case KEYCODE_Right:
         return 51;
      case KEYCODE_BackQuote:
         return 52;
      case KEYCODE_RightBracket:
         return 53;
      case KEYCODE_Equals:
         return 54;
      case KEYCODE_Slash:
         return 55;
      case KEYCODE_1:
         return 56;
      case KEYCODE_Home:
         return 57;
      case KEYCODE_Tab:
         return 58;
      case KEYCODE_2:
         return 59;
      case KEYCODE_Space:
         return 60;
      case KEYCODE_LeftControl:
         return 61;
      case KEYCODE_q:
         return 62;
      case KEYCODE_Escape:
         return 63;
      default:
         return -1;
   }
}

static void errorMessage(const char *fmt, ...)
{
  va_list args;
  fprintf(stderr, " *** Plus/4 error: ");
  va_start(args, fmt);
  vfprintf(stderr, fmt, args);
  va_end(args);
  fprintf(stderr, "\n");
  Plus4VM_Destroy(vm);
  exit(-1);
}

static void vmError(void)
{
  fprintf(stderr, " *** Plus/4 error: %s\n", Plus4VM_GetLastErrorMessage(vm));
  Plus4VM_Destroy(vm);
  exit(-1);
}

static void audioOutputCallback(void *userData,
                                const int16_t *buf, size_t nFrames)
{
  if (!ui_warp)
     circle_sound_write((int16_t*)buf, nFrames);
}

static void videoLineCallback(void *userData,
                              int lineNum, const Plus4VideoLineData *lineData)
{
   if (raster_skip == 1) {
      lineNum = lineNum / 2 - raster_low;
   } else {
      lineNum = lineNum - raster_low;
   }
   if (lineNum >= 0 && lineNum < vertical_res && mappa565 != NULL) {


     uint8_t *dest = fb_buf + lineNum * fb_pitch;
     int i;
     Plus4VideoDecoder_DecodeLine(videoDecoder, (uint8_t *)riga16, 384,
                                  lineData);
     for (i = 0; i < 384; i++) {
       dest[i] = mappa565[riga16[i]];
     }
   }
}














#define AVVIO_FERMO    0
#define AVVIO_AL_READY 1
#define AVVIO_AL_FINE  2

static int  avvio_stato = AVVIO_FERMO;
static int  avvio_battiti = 0;
static int  avvio_visto_caricare = 0;

static char avvio_da_battere[48];
static int  avvio_lettera = 0;
static int  avvio_fase = 0;




static int tasto_plus4(char c, int *maiusc) {
  *maiusc = 0;
  switch (c) {
    case 'A': return 10;   case 'D': return 18;   case 'L': return 42;
    case 'N': return 39;   case 'O': return 38;   case 'R': return 17;
    case 'U': return 30;
    case '0': return 35;   case '1': return 56;   case '2': return 59;
    case '8': return 27;
    case ',': return 47;   case '*': return 49;   case ':': return 45;
    case '$': *maiusc = 1; return 11;
    case '"': *maiusc = 1; return 59;
    case '\n': return 1;
    default:  return -1;
  }
}

#define PLUS4_MAIUSC 15



static int  avvio_reset_in_coda = 0;
static char avvio_disco_in_coda[512];
static char avvio_prg_in_coda[512];
static char avvio_crt_in_coda[512];
static void reset_freddo(void);
static void reset_caldo(void);
static void alza_tutti_i_tasti(void);
static char avvio_comando[48];
static char avvio_poi[16];


#define AVVIO_OGNI       10
#define AVVIO_MAX_READY  (50 * 15)
#define AVVIO_MAX_FINE   (50 * 600)
#define AVVIO_MAX_MUTO   (50 * 10)

static const char *ultima_volta(const char *dove, const char *cosa) {
  const char *p = dove, *ultimo = NULL;
  while ((p = strstr(p, cosa)) != NULL) { ultimo = p; p++; }
  return ultimo;
}




static int avvio_warp_prima = 0;

static void avvio_finito(void) {
  avvio_stato = AVVIO_FERMO;
  emux_set_warp(avvio_warp_prima);
}

static void avvio_parti(const char *comando, const char *poi) {
  avvio_warp_prima = ui_warp;
  emux_set_warp(1);
  strncpy(avvio_comando, comando, sizeof(avvio_comando) - 1);
  avvio_comando[sizeof(avvio_comando) - 1] = '\0';
  strncpy(avvio_poi, poi ? poi : "", sizeof(avvio_poi) - 1);
  avvio_poi[sizeof(avvio_poi) - 1] = '\0';
  avvio_stato = AVVIO_AL_READY;
  avvio_battiti = 0;
  avvio_visto_caricare = 0;
}



static void avvio_batti_tasti(void) {
  int codice, maiusc;

  if (avvio_da_battere[0] == '\0') { return; }
  if ((avvio_fase++ & 3) != 0) { return; }

  codice = tasto_plus4(avvio_da_battere[avvio_lettera], &maiusc);
  if ((avvio_fase & 7) == 1) {

    if (codice >= 0) {
      if (maiusc) { manda_tasto(PLUS4_MAIUSC, 1); }
      manda_tasto(codice, 1);
    }
  } else {

    if (codice >= 0) {
      manda_tasto(codice, 0);
      if (maiusc) { manda_tasto(PLUS4_MAIUSC, 0); }
    }
    avvio_lettera++;
    if (avvio_da_battere[avvio_lettera] == '\0') {
      avvio_da_battere[0] = '\0';
      avvio_lettera = 0;
    }
  }
}

static void avvio_scrivi(const char *testo) {
  strncpy(avvio_da_battere, testo, sizeof(avvio_da_battere) - 1);
  avvio_da_battere[sizeof(avvio_da_battere) - 1] = '\0';
  avvio_lettera = 0;
  avvio_fase = 0;
}


static void avvio_incolla_se_serve(void) {
  if (avvio_reset_in_coda) {
    avvio_reset_in_coda = 0;


    if (avvio_stato != AVVIO_FERMO) {
      avvio_da_battere[0] = '\0';
      alza_tutti_i_tasti();
      avvio_finito();
    }
    if (p4_avviata[0] != '\0') {
      p4_crt_via(p4_avviata);
      p4_avviata[0] = '\0';
    }
    if (avvio_crt_in_coda[0] != '\0') {
      if (p4_crt_nei_banchi(avvio_crt_in_coda, 0)) {
        snprintf(p4_avviata, sizeof(p4_avviata), "%s", avvio_crt_in_coda);
      } else {
        overlay_avviso("AUTOSTART FAILED");
      }
      avvio_crt_in_coda[0] = '\0';
      reset_freddo();
      return;
    }

    reset_caldo();
    if (avvio_prg_in_coda[0] != '\0') {
      avvio_parti("RUN\n", NULL);
    }
    if (avvio_disco_in_coda[0] != '\0') {
      int esito = emux_attach_disk_image(8, avvio_disco_in_coda);
      if (esito == 0) {
        avvio_parti("LOAD\"*\",8,1\n", "RUN\n");
      } else {
        overlay_avviso("AUTOSTART FAILED");
      }
      avvio_disco_in_coda[0] = '\0';
    }
  }
}

static void avvio_batti(void) {
  static char schermo[1200];
  const char *pronto, *carica, *cerca;

  avvio_batti_tasti();
  if (avvio_stato == AVVIO_FERMO) { return; }
  avvio_battiti++;
  if ((avvio_battiti % AVVIO_OGNI) != 0) { return; }
  if (avvio_da_battere[0] != '\0') { return; }
  if (Plus4VM_CopyText(vm, schermo, sizeof(schermo), -1, -2) < 0) { return; }

  if (avvio_stato == AVVIO_AL_READY) {
    if (strstr(schermo, "READY.") != NULL) {
      if (avvio_prg_in_coda[0] != '\0') {



        int male;
        if (avvio_battiti < 50) {
          return;
        }
        male = Plus4VM_LoadProgram(vm, avvio_prg_in_coda) != PLUS4EMU_SUCCESS;
        avvio_prg_in_coda[0] = '\0';
        if (male) {
          avvio_finito();
          overlay_avviso("AUTOSTART FAILED");
          return;
        }
      }
      avvio_scrivi(avvio_comando);
      if (avvio_poi[0] == '\0') {
        avvio_finito();
      } else {
        avvio_stato = AVVIO_AL_FINE;
        avvio_battiti = 0;
        avvio_visto_caricare = 0;
      }
    } else if (avvio_battiti > AVVIO_MAX_READY) {
      avvio_finito();
    }
    return;
  }



  carica = ultima_volta(schermo, "LOADING");
  cerca  = ultima_volta(schermo, "SEARCHING");
  pronto = ultima_volta(schermo, "READY.");
  if (carica != NULL) {
    avvio_visto_caricare = 1;
    avvio_battiti = 0;
  }
  if (strstr(schermo, "FILE NOT FOUND") != NULL ||
      strstr(schermo, "DEVICE NOT PRESENT") != NULL) {
    avvio_finito();
    return;
  }



  if (avvio_visto_caricare && pronto != NULL && carica != NULL &&
      pronto > carica) {
    avvio_scrivi(avvio_poi);
    avvio_finito();
    return;
  }



  if (avvio_visto_caricare && pronto == NULL && carica == NULL &&
      cerca == NULL && avvio_battiti > AVVIO_MAX_MUTO) {
    avvio_finito();
    return;
  }
  if (avvio_battiti > AVVIO_MAX_FINE) {
    avvio_finito();
  }
}









static void misura_la_velocita(void) {
  static unsigned long inizio = 0;
  static unsigned quanti = 0;
  unsigned long adesso = circle_get_ticks();
  unsigned long passato;

  quanti++;
  if (inizio == 0) {
    inizio = adesso;
    return;
  }
  passato = adesso - inizio;
  if (passato < 1000000UL) {
    return;
  }

  raspi_meter_fps_x10 = (unsigned)(((unsigned long long)quanti * 10000000ULL + passato / 2)
                                   / passato);
  {
    double nominale = emux_calculate_fps();
    if (nominale > 0.1) {
      raspi_meter_speed_pct =
          (unsigned)((raspi_meter_fps_x10 / 10.0) * 100.0 / nominale + 0.5);
    }
  }


  raspi_meter_frame_avg_us = passato / (quanti ? quanti : 1);
  inizio = adesso;
  quanti = 0;
}



















static unsigned long passo_prossimo_us = 0;


static uint32_t p4_strati_pronti = 0;

static void aspetta_il_passo(void) {
  unsigned long periodo;
  double fps;

  if (ui_warp) {


    passo_prossimo_us = 0;
    return;
  }
  fps = emux_calculate_fps();
  if (fps < 1.0) {
    return;
  }
  periodo = (unsigned long)(1000000.0 / fps + 0.5);
  if (passo_prossimo_us == 0) {
    passo_prossimo_us = circle_get_ticks() + periodo;
    return;
  }
  {
    const unsigned long m65_f0 = circle_get_ticks();
    while ((long)(passo_prossimo_us - circle_get_ticks()) > 0) {

      circle_yield();
    }
    m65_freno_us += circle_get_ticks() - m65_f0;
  }
  passo_prossimo_us += periodo;
  if ((long)(circle_get_ticks() - passo_prossimo_us) > (long)(periodo * 4)) {
    passo_prossimo_us = circle_get_ticks() + periodo;
  }
}









static void alza_tutti_i_tasti(void) {
  int c;

  for (c = 0; c < 128; c++) {
    manda_tasto(c, 0);
  }
  tastiera_azzera_stato();
}




static int p4_alza_i_tasti = 0;
static int p4_quanto_aspetto = 0;







extern int bmc_sincronizza_file_scritti(void);

static void p4_866_dischetti(uint32_t spie) {
  static int mancano[4], conto = 0;
  int u;
  for (u = 0; u < 4; u++) {
    const unsigned int b = (spie >> (8 * u)) & 0xFFu;
    if (b != 0 && (Plus4VM_GetFloppyDriveType(vm, u) != 4 || (b & 1u) != 0)) {
      mancano[u] = 15;
    } else if (mancano[u] > 0 && --mancano[u] == 0) {
      Plus4VM_FlushFloppyDrive(vm, u);
    }
  }
  if (++conto >= 100) {
    conto = 0;
    bmc_sincronizza_file_scritti();
  }
}











static void aggiorna_barra_drive(void) {
  if (1) {
    m65_344_barra();
    return;
  }
  static int acceso_prima = -1;
  static int colori_prima[2] = { -1, -1 };
  static int montato_prima[2] = { -1, -1 };
  static int traccia_prima[2] = { -1, -1 };
  int colori[4];
  uint64_t teste;
  int u;


  int acceso = ((drive_model_8 == P4_DRIVE_NIENTE) ? 0 : 1) |
               ((drive_model_9 == P4_DRIVE_NIENTE) ? 0 : 2);

  colori[0] = 0; colori[1] = 0; colori[2] = 0; colori[3] = 0;







  for (u = 0; u < 2; u++) {
    if (Plus4VM_GetFloppyDriveType(vm, u) == 4) {
      colori[u] = EMUX_LED_ROSSO_SX | EMUX_DRIVE_LED2 | EMUX_LED_BARRA;
    } else if (Plus4VM_GetFloppyDriveType(vm, u) == 1) {
      colori[u] = EMUX_LED_1551;
    }
  }




  if (acceso_prima != acceso || colori_prima[0] != colori[0] ||
      colori_prima[1] != colori[1]) {
    acceso_prima = acceso;
    colori_prima[0] = colori[0];
    colori_prima[1] = colori[1];
    emux_enable_drive_status(acceso, colori);
  }

  teste = Plus4VM_GetDriveHeadPositions(vm);
  for (u = 0; u < 2; u++) {
    const char *disco = (u == 0) ? disco_nell_otto : disco_nella_nove;
    int montato = (disco[0] != '\0') ? 1 : 0;
    int posizione;

    if (montato_prima[u] != montato) {
      montato_prima[u] = montato;
      emux_display_drive_image(u, (char *)disco);
    }



    posizione = (int)((teste >> (16 * u)) & 0xFFFFu);
    if (posizione != 0xFFFF) {
      int traccia = (posizione >> 8) & 0x7F;
      if (traccia != traccia_prima[u]) {
        traccia_prima[u] = traccia;
        emux_display_drive_track(u, traccia * 2);
      }
    }
  }
}






static void videoFrameCallback(void *userData)
{
  misura_la_velocita();















  if (kbd_aspetta_ancora()) {
    if (p4_alza_i_tasti < 3) {
      p4_alza_i_tasti = 3;
    }
    if (++p4_quanto_aspetto >= 600) {
      p4_alza_i_tasti = 0;
    }
  } else {
    p4_quanto_aspetto = 0;
  }
  if (p4_alza_i_tasti > 0) {
    p4_alza_i_tasti--;
    alza_tutti_i_tasti();
  }










  {


    static int quadri_avvio = 0;
    if (quadri_avvio < 140 && ++quadri_avvio == 140) {
      menu_vidtrial_start();
    }
  }
  menu_vidtrial_tick();
  menu_poweroff_tick();

  avvio_batti();






  {








    static unsigned long warp_ultima = 0;
    int mostra = 1;
    if (ui_warp) {
      const unsigned long ora_warp = circle_get_ticks();
      mostra = (ora_warp - warp_ultima >= 100000UL);
      if (mostra) {
        warp_ultima = ora_warp;
      }
    }
    if (mostra) {
      p4_strati_pronti |= FB_LAYER_MASK(FB_LAYER_VIC);
    }
    m65_511_schermo_segue();
    if (p4_strati_pronti != 0) {
      int sync = !ui_warp;
      if (p4_strati_pronti & (FB_LAYER_MASK(FB_LAYER_UI) |
                              FB_LAYER_MASK(FB_LAYER_STATUS))) {
        sync = 1;
      }
      circle_present_fbl(p4_strati_pronti, sync);
      p4_strati_pronti = 0;
    }
  }



  aspetta_il_passo();

  // Something is waiting for vsync, ack and return.
  if (wait_vsync) {
    wait_vsync = 0;
    return;
  }

  emux_ensure_video();

  bmc_giri[1]++;
  bmc_dove = DOVE_EMULA;
  // This render will handle any OSDs we have. ODSs don't pause emulation.
  if (ui_enabled) {
    // The only way we can be here and have ui_enabled=1
    // is for an osd to be enabled.
    ui_render_now(-1); // only render top most menu
    p4_strati_pronti |= FB_LAYER_MASK(FB_LAYER_UI);
    ui_check_key();
  }

  if (statusbar_showing || vkbd_showing) {
    overlay_check();
    if (overlay_dirty) {
       p4_strati_pronti |= FB_LAYER_MASK(FB_LAYER_STATUS);
       overlay_dirty = 0;
    }
  }

  circle_yield();
  circle_check_gpio();

  int reset_demo = 0;

  circle_lock_acquire();



  if (pending_emu_key.lost) {
    pending_emu_key.lost = 0;
    alza_tutti_i_tasti();
    printf("[TAS] coda piena, alzo tutti i tasti\n");
  }
  while (pending_emu_key.head != pending_emu_key.tail) {









    int i = pending_emu_key.head & PENDING_EMU_KEY_MASK;
    reset_demo = 1;
    if (vkbd_enabled) {
      // Kind of nice to have virtual keyboard's state
      // stay in sync with changes happening from USB
      // key events.
      vkbd_sync_event(pending_emu_key.key[i], pending_emu_key.pressed[i]);
    }









    m65_726_riga_shift = pending_emu_key.riga_shift[i];
    tasto_evento(pending_emu_key.key[i], pending_emu_key.pressed[i]);
    pending_emu_key.head++;
  }

  // Joystick event dequeue
  int joy_premuti[2] = { 0, 0 };
  while (pending_emu_joy.head != pending_emu_joy.tail) {
    int i = pending_emu_joy.head & 0x7f;
    reset_demo = 1;
    const int di_chi = vkbd_di_chi(pending_emu_joy.head);
    if (di_chi < 0 || (!di_chi && pending_emu_joy.port[i] < 1)) {
      pending_emu_joy.head++;
      continue;
    }
    if (di_chi) {
      int value = pending_emu_joy.value[i];
      int devd = pending_emu_joy.device[i];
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
      int port = pending_emu_joy.port[i]-1;
      int oldv = joy_latch_value[port];


      {
        const int dato = pending_emu_joy.value[i];
        const int nuovo = pending_emu_joy.type[i] == PENDING_EMU_JOY_TYPE_AND ? oldv & dato
                        : pending_emu_joy.type[i] == PENDING_EMU_JOY_TYPE_OR ? oldv | dato : dato;

        if ((oldv & ~nuovo & joy_premuti[port] & 0x1f) && pending_emu_joy.tail - pending_emu_joy.head <= 4) {
          break;
        }
        joy_premuti[port] |= nuovo & ~oldv;
      }
      switch (pending_emu_joy.type[i]) {
      case PENDING_EMU_JOY_TYPE_ABSOLUTE:
        // If new bit is 0 and old bit is 1, it is an up event
        // If new bit is 1 and old bit is 0, it is a down event
        joy_latch_value[port] = pending_emu_joy.value[i];
        break;
      case PENDING_EMU_JOY_TYPE_AND:
        // If new bit is 0 and old bit is 1, it is an up event
        joy_latch_value[port] &= pending_emu_joy.value[i];
        break;
      case PENDING_EMU_JOY_TYPE_OR:
        // If new bit is 1 and old bit is 0, it is a down event
        joy_latch_value[port] |= pending_emu_joy.value[i];
        break;
      default:
        break;
      }

      //    72: Joy2 Up     73: Joy2 Down   74: Joy2 Left   75: Joy2 Right
      //    79: Joy2 Fire
      //    80: Joy1 Up     81: Joy1 Down   82: Joy1 Left   83: Joy1 Right
      //    86: Joy1 Fire



      const int leva = port == 0 ? 80 : 72;
      const int fuoco = port == 0 ? 86 : 79;
      int newv = joy_latch_value[port];
      if (!(newv & 0x01) && (oldv & 0x01)) {
        manda_tasto(leva, 0);
      } else if ((newv & 0x01) && !(oldv & 0x01)) {
        manda_tasto(leva, 1);
      }
      if (!(newv & 0x02) && (oldv & 0x02)) {
        manda_tasto(leva + 1, 0);
      } else if ((newv & 0x02) && !(oldv & 0x02)) {
        manda_tasto(leva + 1, 1);
      }
      if (!(newv & 0x04) && (oldv & 0x04)) {
        manda_tasto(leva + 2, 0);
      } else if ((newv & 0x04) && !(oldv & 0x04)) {
        manda_tasto(leva + 2, 1);
      }
      if (!(newv & 0x08) && (oldv & 0x08)) {
        manda_tasto(leva + 3, 0);
      } else if ((newv & 0x08) && !(oldv & 0x08)) {
        manda_tasto(leva + 3, 1);
      }
      if (!(newv & 0x10) && (oldv & 0x10)) {
        manda_tasto(fuoco, 0);
      } else if ((newv & 0x10) && !(oldv & 0x10)) {
        manda_tasto(fuoco, 1);
      }
    }
    pending_emu_joy.head++;
  }
  m65_joystick_a_xemu();

  if (ui_trap) {
      ui_trap = 0;
      circle_lock_release();
      emu_pause_trap(0, NULL);
      circle_lock_acquire();
  }

  circle_lock_release();

  ui_handle_toggle_or_quick_func();

  if (reset_demo) {
    demo_reset_timeout();
  }

  if (raspi_demo_mode) {
    demo_check();
  }

  if (is_tape_motor) {
     // Plus4Emu doesn't have a rewind/fastforward state so we
     // fake it here.
     if (is_tape_seeking) {
        is_tape_seeking_tick--;
        if (is_tape_seeking_tick == 0) {
          double pos = Plus4VM_GetTapePosition(vm);
          double newpos = pos + 1 * is_tape_seeking_dir;
          double len = Plus4VM_GetTapeLength(vm);
          if (newpos < 0)
             newpos = 0;
          else if (newpos > len)
             newpos = len;

          if (Plus4VM_TapeSeek(vm, newpos) != PLUS4EMU_SUCCESS) {
             is_tape_seeking = 0;
             is_tape_motor = 0;
          }

          int showing = (int)pos - (int)tape_counter_offset;
          if (showing < 0) showing += 1000;
          emux_display_tape_counter(showing);
          is_tape_seeking_tick = p4_nastro_svelto ? 2 : 5;
        }
     }
     is_tape_motor_tick--;
     if (is_tape_motor_tick == 0) {
       double pos = Plus4VM_GetTapePosition(vm);
       int showing = (int)pos - (int)tape_counter_offset;
       if (showing < 0) showing += 1000;
       emux_display_tape_counter(showing);
       is_tape_motor_tick = 50;
     }
  }

  aggiorna_barra_drive();
  if (1) {
    return;
  }





  uint32_t drive_state = Plus4VM_GetFloppyDriveLEDState(vm);
  if (drive_state != prev_drive_state) {
    int u;
    for (u = 0; u < 2; u++) {
      unsigned int b = (drive_state >> (8 * u)) & 0xFFu;
      if (Plus4VM_GetFloppyDriveType(vm, u) == 4) {



        emux_display_drive_led(u, (b & 1u) ? 1000 : 0, (b & 2u) ? 1000 : 0);
      } else {
        emux_display_drive_led(u, b ? 1000 : 0, 0);
      }
    }
    prev_drive_state = drive_state;
  }
  p4_866_dischetti(drive_state);
}





static const char *i_file_simbolici[] = {
  "/PLUS4EMU/rpi_sym.vkm",
  "/PLUS4EMU/rpi_sym_it.vkm",
  "/PLUS4EMU/rpi_sym_uk.vkm",
  "/PLUS4EMU/rpi_sym_de.vkm",
  "/PLUS4EMU/rpi_sym_es.vkm",
};
#define N_DISPOSIZIONI ((int)(sizeof(i_file_simbolici) / \
                              sizeof(i_file_simbolici[0])))

static void load_keymap(void) {
  FILE *fp = NULL;




  char line[256];



  mappa_azzera();
  alza_tutti_i_tasti();

  if (keyboard_mapping_item->value == KEYBOARD_MAPPING_SYM) {
     int quale = keyboard_layout_item != NULL
                   ? keyboard_layout_item->value : keyboard_layout;
     if (quale < 0 || quale >= N_DISPOSIZIONI) {
        quale = 0;
     }
     fp = fopen(i_file_simbolici[quale], "r");
     if (fp == NULL) {
        printf("WARNING: manca %s\n", i_file_simbolici[quale]);


        if (quale != 0) {
           fp = fopen(i_file_simbolici[0], "r");
        }
     }
  } else if (keyboard_mapping_item->value == KEYBOARD_MAPPING_POS) {
     fp = fopen("/PLUS4EMU/rpi_pos.vkm", "r");
  } else if (keyboard_mapping_item->value == KEYBOARD_MAPPING_MAXI) {
     fp = fopen("/PLUS4EMU/rpi_maxi_pos.vkm", "r");
  }
  if (fp != NULL) {
    while (fgets(line, sizeof(line) - 1, fp)) {
      mappa_riga(line);
    }
    fclose(fp);
  } else {
    printf ("WARNING: No keymap found, using default\n");
  }
}

static void machine_kbd_init(void) {
  // Discover these keys from the keymap.
  commodore_key_sym = KEYCODE_LeftControl;
  ctrl_key_sym = KEYCODE_Tab;



  restore_key_sym = KEYCODE_PrintScreen;
  commodore_key_sym_set = 0;
  ctrl_key_sym_set = 0;
  restore_key_sym_set = 0;

  for (int i=0;i<MAX_KEY_SYM;i++) {
     if (keysymToP4Code[i] == 61 && !commodore_key_sym_set) {
        commodore_key_sym = i;
        commodore_key_sym_set = 1;
     } else if (keysymToP4Code[i] == 58 && !ctrl_key_sym_set) {
        ctrl_key_sym = i;
        ctrl_key_sym_set = 1;
     }
  }
}

// This is made to look like VICE's main entry point so our
// Plus4Emu version of EmulatorCore can look more or less the same
// as the Vice version.







static void applica_modello_drive(int unita, int modello);
static void drive_vuoti_tornano(void) {
  if (disco_nell_otto[0] == '\0') {
    applica_modello_drive(8, drive_model_8);
  }
  if (disco_nella_nove[0] == '\0') {
    applica_modello_drive(9, drive_model_9);
  }
}

static int p4_kernal_nuovo = 0;

static void p4_kernal_dello_schermo(void) {
  if (p4_kernal_nuovo) {
    p4_kernal_nuovo = 0;
    if (Plus4VM_LoadROM(vm, 0x01, rom_kernal, 0) != PLUS4EMU_SUCCESS) {
      printf("[403] Plus4Emu: il KERNAL %s non si carica\n", rom_kernal);
    }
  }
}

static void reset_freddo(void) {
  p4_kernal_dello_schermo();
  Plus4VM_Reset(vm, 1);
  drive_vuoti_tornano();
}


static void reset_caldo(void) {
  p4_kernal_dello_schermo();
  Plus4VM_Reset(vm, 0);
}

int main_program(int argc, char **argv)
{
  (void) argc;
  (void) argv;

  printf ("Init\n");

  strcpy (last_iec_dir, ".");

  // Default keymap
  mappa_azzera();
  tastiera_azzera_stato();

  int timing = circle_get_machine_timing();

  vm = Plus4VM_Create();
  if (!vm)
    errorMessage("could not create Plus/4 emulator object");

  Plus4VM_SetAudioOutputCallback(vm, &audioOutputCallback, NULL);
  if (Plus4VM_SetAudioOutputQuality(vm, 1) != PLUS4EMU_SUCCESS)
    vmError();

  int audioSampleRate;
  int fragsize;
  int fragnr;
  int channels = 2;

  circle_sound_init(NULL, &audioSampleRate, &fragsize, &fragnr, &channels);
  if (Plus4VM_SetAudioSampleRate(vm, audioSampleRate) != PLUS4EMU_SUCCESS)
    vmError();

  if (Plus4VM_SetWorkingDirectory(vm, ".") != PLUS4EMU_SUCCESS)
    vmError();
  /* enable read-write IEC level drive emulation for unit 8 */
  Plus4VM_SetIECDriveReadOnlyMode(vm, 0);

  emux_detach_disk(8);

  videoDecoder =
      Plus4VideoDecoder_Create(&videoLineCallback, &videoFrameCallback, NULL);
  if (!videoDecoder)
    errorMessage("could not create video decoder object");
  Plus4VM_SetVideoOutputCallback(vm, &Plus4VideoDecoder_VideoCallback,
                                 (void *) videoDecoder);

  vic_enabled = 1; // really TED

  init_video();
  ui_init_menu(); // loads settings
  emux_geometry_changed(FB_LAYER_VIC);

  load_keymap();
  machine_kbd_init();
  m65_726_tasti_del_menu();


  strcpy(rom_basic,"/PLUS4EMU/p4_basic.rom");
  strcpy(rom_1541,"/PLUS4EMU/dos1541.rom");
  strcpy(rom_1551,"/PLUS4EMU/dos1551.rom");
  strcpy(rom_1581,"/PLUS4EMU/dos1581.rom");

  // Global settings vars have been restored by our load settings hook.
  // Use them to configure the VM.


  if (circle_get_network_status() != CIRCLE_NETWORK_DISABLED) {
    acia_modem_attach(vm);
    modem_attaccato = 1;
    acia_secondo_la_memoria(ram_size);
  }

  set_video_font();

  printf ("Enter emulation loop\n");
  reset_freddo();

  // Fake two core init complete. Temp solution to get sound back for plus4emu.
  circle_kernel_core_init_complete(1);
  circle_kernel_core_init_complete(2);

  circle_boot_complete();

  assert(time_advance > 0);
  m65_avvia();

  Plus4VM_Destroy(vm);
  Plus4VideoDecoder_Destroy(videoDecoder);
  return 0;
}

// Begin emu_api impl.

void emu_machine_init(int raster_skip_enabled, int raster_skip2_enabled) {
  emux_machine_class = BMC64_MACHINE_CLASS_PLUS4EMU;
  emux_mega65 = 1;

  raster_skip = raster_skip_enabled ? 2 : 1;

  // For plus4emu, raster_skip can't be turned off
  // at runtime. There's no line dupe like in our
  // VICE mod.
}



int emux_handle_reu_image_change(const char *path) {
   (void)path;
   return -1;
}

int emux_save_reu_image(const char *path) {
   (void)path;
   return -1;
}



int emux_prepare_shutdown(void) {




   { extern int bmc_m65_865_riversa(int); bmc_m65_865_riversa(1); }
   emux_detach_tape();
   return 0;
}

void emux_reu_image_loaded(int size_kb) {
   (void)size_kb;
}

int emux_handle_ide64_image_change(int device, const char *path) {
   (void)device;
   (void)path;
   return -1;
}



void emux_flush_disks_now(fullpath_func f_fullpath) {
  (void)f_fullpath;
  { extern int bmc_m65_865_riversa(int), bmc_sincronizza_file_scritti(void); bmc_m65_865_riversa(1); bmc_m65_iec_scrivi(10); bmc_m65_iec_scrivi(11); bmc_sincronizza_file_scritti(); }
}


static __attribute__((unused)) void p4_866_stacca(void) {
  int u;



  for (u = 0; u < 4; u++) {
    Plus4VM_SetDiskImageFile(vm, u, "", 0);
  }
}

void emux_dischetti_prima_di_uscire(void) {
  { extern void bmc_m65_435_aspetta(void); bmc_m65_435_aspetta(); }
  { extern void bmc_m65_865_uscita(void); bmc_m65_865_uscita(); bmc_m65_iec_stacca(10); bmc_m65_iec_stacca(11); }
  raspi_opencbm_prima_di_uscire();
}

void emux_trap_main_loop_ui(void) {
  circle_lock_acquire();
  ui_trap = 1;
  circle_lock_release();
}

void emux_trap_main_loop(void (*trap_func)(uint16_t, void *data), void* data) {
}



static const short m65_665_tasto[64] = {
  0x2A, 0x28, 0x49, 0x40, 0x3A, 0x3E, 0x3C, 0x2F,
  0x20, 0x1A, 0x04, 0x21, 0x1D, 0x16, 0x08, 0x100,
  0x22, 0x15, 0x07, 0x23, 0x06, 0x09, 0x17, 0x1B,
  0x24, 0x1C, 0x0A, 0x25, 0x05, 0x0B, 0x18, 0x19,
  0x26, 0x0C, 0x0D, 0x27, 0x10, 0x0E, 0x12, 0x11,
  0x51, 0x13, 0x0F, 0x52, 0x37, 0x33, 0x2E, 0x36,
  0x50, 0x30, 0x34, 0x4F, 0x42, 0x31, 0x2D, 0x38,
  0x1E, 0x4A, 0x2B, 0x1F, 0x2C, 0x102, 0x14, 0x29
};

void emux_kbd_set_latch_keyarr(int row, int col, int pressed) {
  int p4code = rowColToP4Code[col][row];
  if (p4code >= 0) {
    m65_tasto_usb(m65_665_tasto[p4code], pressed);
  }
}

static int iec_acceso(int unita) {
  return (unita == 8) ? iec_8 : ((unita == 9) ? iec_9 : 0);
}




static void cartella_iec(int n) {
  Plus4VM_SetWorkingDirectory(vm, last_iec_dir);
  Plus4VM_SetDiskImageFile(vm, n, "", 0);
  Plus4VM_SetDiskImageFile(vm, n, "", 1);
}

static char disco_p4[4][MAX_STR_VAL_LEN];
static void applica_modello_drive(int unita, int modello) {
  char *disco = (unita == 9) ? disco_nella_nove : disco_nell_otto;
  struct menu_item *voce = (unita == 9) ? drive_model_9_item
                                        : drive_model_8_item;
  int n = (unita == 9) ? 1 : 0;

  if (unita == 9) {
    drive_model_9 = modello;
  } else {
    drive_model_8 = modello;
  }
  if (voce != NULL) {
    voce->value = modello;
  }
  if (modello == P4_DRIVE_NIENTE) {



    disco[0] = '\0';
    disco_p4[(unita == 9) ? 1 : 0][0] = '\0';






    Plus4VM_SetDiskImageFile(vm, n, "", 1);
    Plus4VM_SetDiskImageFile(vm, n, "", 0);


    if (iec_acceso(unita)) {
      cartella_iec(n);
    }
    return;
  }
  if (disco[0] != '\0') {
    Plus4VM_SetDiskImageFile(vm, n, disco, modello);
  } else if (iec_acceso(unita)) {

    cartella_iec(n);
  } else if (unita <= 9) {









    Plus4VM_SetEmptyFloppyDrive(vm, n, modello);
  }
}


static char disco_p4[4][MAX_STR_VAL_LEN];
const char *emux_disk_image_name(int unit) {
  if (unit < 8 || unit > 11 || disco_p4[unit - 8][0] == '\0') {
    return NULL;
  }
  return disco_p4[unit - 8];
}

int emux_attach_disk_image(int unit, char *filename) {
  if (1) {
    const int esito_m65 = m65_attacca(unit, filename);
    if (esito_m65 == 0 && unit >= 8 && unit <= 11) {
      bmc_m65_drive_suono_dischetto(unit - 8, 1);
    }
    return esito_m65;
  }






  int modello = (unit == 8) ? drive_model_8
                            : ((unit == 9) ? drive_model_9 : 0);

  if (unit < 8 || unit > 11) {
    return -1;
  }



  if (modello == P4_DRIVE_NIENTE) {
    modello = 0;
    if (unit == 8 || unit == 9) {
      applica_modello_drive(unit, 0);
    }
  }
  if (Plus4VM_SetDiskImageFile(vm, unit-8, filename, modello)
        != PLUS4EMU_SUCCESS) {
    return -1;
  }
  if (unit == 8) {
    strncpy(disco_nell_otto, filename, MAX_STR_VAL_LEN - 1);
    disco_nell_otto[MAX_STR_VAL_LEN - 1] = '\0';
  } else if (unit == 9) {
    strncpy(disco_nella_nove, filename, MAX_STR_VAL_LEN - 1);
    disco_nella_nove[MAX_STR_VAL_LEN - 1] = '\0';
  }
  snprintf(disco_p4[unit - 8], MAX_STR_VAL_LEN, "%s", filename);



  return 0;
}

void emux_detach_disk(int unit) {
  if (1) {
    m65_stacca(unit);
    if (unit >= 8 && unit <= 11) {
      bmc_m65_drive_suono_dischetto(unit - 8, 0);
    }
    return;
  }
  if (unit < 8 || unit > 11) {
    return;
  }
  disco_p4[unit - 8][0] = '\0';
  if (unit == 8) {
    disco_nell_otto[0] = '\0';
  } else if (unit == 9) {
    disco_nella_nove[0] = '\0';
  }




  if (unit <= 9) {
    applica_modello_drive(unit, unit == 9 ? drive_model_9 : drive_model_8);
    return;
  }
  Plus4VM_SetWorkingDirectory(vm, last_iec_dir);
  Plus4VM_SetDiskImageFile(vm, unit-8, "", 0);
}














static int p4_nastro_attaccato = 0;

int emux_tape_presente(void) {
  return p4_nastro_attaccato;
}

int emux_attach_tape_image(char *filename) {
  Plus4VM_TapeStop(vm);
  is_tape_seeking = 0;
  is_tape_motor = 0;
  tape_counter_offset = 0;
  emux_display_tape_counter(0);
  emux_display_tape_motor_status(EMUX_TAPE_STOP);
  if (Plus4VM_SetTapeFileName(vm, filename) != PLUS4EMU_SUCCESS) {
    p4_nastro_attaccato = 0;
    return -1;
  }
  p4_nastro_attaccato = (filename != NULL && filename[0] != '\0');
  return 0;
}

void emux_detach_tape(void) {
  Plus4VM_TapeStop(vm);
  is_tape_seeking = 0;
  is_tape_motor = 0;
  tape_counter_offset = 0;
  emux_display_tape_counter(0);
  emux_display_tape_motor_status(EMUX_TAPE_STOP);
  Plus4VM_SetTapeFileName(vm, "");
  p4_nastro_attaccato = 0;
}



static void p4_avviata_guarda(const char *messa) {
  int b;

  for (b = 0; b < 4; b++) {
    if (strcmp(p4_avviata, messa) != 0 && strcmp((*p4_crt_voci[b])->str_value, p4_avviata) == 0) {
      return;
    }
  }
  p4_avviata[0] = '\0';
}

int emux_attach_cart(int menu_id, char *filename) {
  if (1) {
    extern int m65_338_attacca(int menu_id, char *filename);
    return m65_338_attacca(menu_id, filename);
  }
  int bank;
  int offset, scarto;
  struct menu_item* item;
  struct menu_item *const scarti[6] = { c0_lo_offset_item, c0_hi_offset_item, c1_lo_offset_item, c1_hi_offset_item, c2_lo_offset_item, c2_hi_offset_item };
  struct stat s;

  ui_info("Attaching...");



  if (p4_e_un_crt(filename) || (menu_id == MENU_PLUS4_CART_C1_LO_FILE && c1_lo_offset_item->value == 0 &&
                                (p4_rom_banchi(filename) == 2 || (p4_rom_banchi(filename) == 1 && p4_rom_in_c2(filename))))) {
    p4_perche = NULL;
    if ((p4_e_un_crt(filename) && !p4_crt_va(filename)) || !p4_crt_nei_banchi(filename, 1)) {
      ui_pop_menu();
      ui_error("%s", p4_perche != NULL ? p4_perche : "Failed to attach cart image");
      return 1;
    }
    p4_avviata_guarda(filename);
    ui_pop_all_and_toggle();
    reset_freddo();
    return 0;
  }

  switch (menu_id) {
     case MENU_PLUS4_CART_C0_LO_FILE:
        bank = 2;
        offset = c0_lo_offset_item->value;
        item = c0_lo_item;
        break;
     case MENU_PLUS4_CART_C0_HI_FILE:
        bank = 3;
        offset = c0_hi_offset_item->value;
        item = c0_hi_item;
        break;
     case MENU_PLUS4_CART_C1_LO_FILE:
        bank = 4;
        offset = c1_lo_offset_item->value;
        item = c1_lo_item;
        break;
     case MENU_PLUS4_CART_C1_HI_FILE:
        bank = 5;
        offset = c1_hi_offset_item->value;
        item = c1_hi_item;
        break;
     case MENU_PLUS4_CART_C2_LO_FILE:
        bank = 6;
        offset = c2_lo_offset_item->value;
        item = c2_lo_item;
        break;
     case MENU_PLUS4_CART_C2_HI_FILE:
        bank = 7;
        offset = c2_hi_offset_item->value;
        item = c2_hi_item;
        break;
     default:


        ui_pop_menu();
        ui_error("Unknown cartridge slot");
        return 1;
  }


  scarto = offset != 0 && stat(filename, &s) == 0 && s.st_size <= offset ? 0 : offset;
  if (Plus4VM_LoadROM(vm, bank, filename, scarto) != PLUS4EMU_SUCCESS) {


     carica_banco_cartuccia(bank, item, offset);
     ui_pop_menu();
     ui_error("Failed to attach cart image");
     return 1;
  } else {
     ui_pop_all_and_toggle();
     reset_freddo();
  }

  // Update attached cart name
  strncpy(item->str_value, filename, MAX_STR_VAL_LEN - 1);
  strncpy(item->displayed_value, filename, MAX_DSP_VAL_LEN - 1);
  if (scarto != offset) {
    scarti[bank - 2]->value = scarto;
  }
  if (strcmp(p4_avviata, filename) == 0) {
    p4_avviata[0] = '\0';
  }
  return 0;
}

void emux_set_cart_default(void) {
}

static int p4_crt_dallo_stato = 0;

void emux_detach_cart(int menu_id) {
  if (1) {
    extern void m65_338_stacca(void);
    (void)menu_id;
    m65_338_stacca();
    return;
  }
  int bank;
  struct menu_item* item;
  if (menu_id == 0) {

    int b, tolte = 0;
    for (b = 0; b < 4; b++) {
      if ((*p4_crt_voci[b])->str_value[0] != '\0') {
        p4_crt_via((*p4_crt_voci[b])->str_value);
        tolte = 1;
      }
    }
    if (p4_crt_dallo_stato) {
      p4_crt_dallo_stato = 0;
      for (b = 4; b < 8; b++) {
        Plus4VM_LoadROM(vm, (uint8_t)b, "", 0);
      }
      tolte = 1;
    }
    if (tolte) {
      p4_avviata[0] = '\0';
      reset_freddo();
    }
    return;
  }
  switch (menu_id) {
     case MENU_PLUS4_DETACH_CART_C0_LO:
        bank = 2;
        item = c0_lo_item;
        break;
     case MENU_PLUS4_DETACH_CART_C0_HI:
        bank = 3;
        item = c0_hi_item;
        break;
     case MENU_PLUS4_DETACH_CART_C1_LO:
        bank = 4;
        item = c1_lo_item;
        break;
     case MENU_PLUS4_DETACH_CART_C1_HI:
        bank = 5;
        item = c1_hi_item;
        break;
     case MENU_PLUS4_DETACH_CART_C2_LO:
        bank = 6;
        item = c2_lo_item;
        break;
     case MENU_PLUS4_DETACH_CART_C2_HI:
        bank = 7;
        item = c2_hi_item;
        break;
     default:








        return;
  }
  if (item == NULL) {
     return;
  }

  if (bank >= 4) {
    p4_crt_via(item->str_value);
  }
  Plus4VM_LoadROM(vm, bank, "", 0);
  reset_freddo();
  item->displayed_value[0] = '\0';
  item->str_value[0] = '\0';
}

static void reset_tape_drive() {
  Plus4VM_TapeSeek(vm, 0);
  Plus4VM_TapeStop(vm);
  is_tape_motor = 0;
  tape_counter_offset = 0;
  emux_display_tape_counter(0);
}

void emux_alza_la_tastiera(void) {
  alza_tutti_i_tasti();
  m65_alza_i_tasti();
}

static int p4_stato_caricato = 0;




static void p4_rimetti_il_menu(void) {
  int banco;
  if (!p4_stato_caricato) {
    return;
  }
  p4_stato_caricato = 0;
  p4_crt_dallo_stato = 0;
  apply_sid_config();
  Plus4VM_SetRAMConfiguration(vm,
     ram_size_item->choice_ints[ram_size_item->value], 0x99999999UL);
  for (banco = 2; banco <= 7; banco++) {
    Plus4VM_LoadROM(vm, banco, "", 0);
  }
  apply_rom_config();
  acia_secondo_la_memoria(ram_size_item->choice_ints[ram_size_item->value]);
}

void emux_reset(int isSoft) {
  if (1) {
    bmc_m65_reset(isSoft);
    alza_tutti_i_tasti();
    m65_alza_i_tasti();
    kbd_aspetta_il_rilascio();
    return;
  }


  avvio_reset_in_coda = 0;
  avvio_disco_in_coda[0] = '\0';
  avvio_prg_in_coda[0] = '\0';
  avvio_crt_in_coda[0] = '\0';
  avvio_da_battere[0] = '\0';
  if (avvio_stato != AVVIO_FERMO) {
    avvio_finito();
  }
  if (isSoft) {
    reset_caldo();
  } else {
    p4_rimetti_il_menu();
    reset_freddo();
  }
  alza_tutti_i_tasti();
  kbd_aspetta_il_rilascio();
  p4_alza_i_tasti = 3;
  p4_quanto_aspetto = 0;
  if (reset_tape_with_cpu) {
     emux_display_tape_control_status(EMUX_TAPE_STOP);
     reset_tape_drive();
     emux_display_tape_motor_status(is_tape_motor);
  }
}


int emux_save_state(char *filename) {
  if (Plus4VM_SaveState(vm, filename) != PLUS4EMU_SUCCESS) {
    return -1;
  }
  return 0;
}

int emux_load_state(char *filename) {
  p4_stato_caricato = 1;
  p4_crt_dallo_stato = 1;
  p4_kernal_nuovo = 1;
  if (Plus4VM_LoadState(vm, filename) != PLUS4EMU_SUCCESS) {
    drive_vuoti_tornano();
    return -1;
  }


  drive_vuoti_tornano();

  if (Plus4VM_GetVideoStandard(vm) != (is_ntsc() ? 1 : 0)) {
    Plus4VM_SetVideoStandard(vm, is_ntsc() ? 1 : 0);
  }
  acia_secondo_la_memoria(ram_size_item->choice_ints[ram_size_item->value]);
  return 0;
}





static int emux_tape_control_interno(int cmd);

int emux_tape_control_veloce(int cmd, int volte) {
  p4_nastro_svelto = (volte >= 2);
  return emux_tape_control_interno(cmd);
}

int emux_tape_control(int cmd) {
  p4_nastro_svelto = 0;
  return emux_tape_control_interno(cmd);
}

static int emux_tape_control_interno(int cmd) {

    if (!p4_nastro_attaccato) {
      return -1;
    }
    emux_display_tape_control_status(cmd);



    if (cmd == EMUX_TAPE_REWIND || cmd == EMUX_TAPE_FASTFORWARD) {
      Plus4VM_TapeStop(vm);
    }
    switch (cmd) {
    case EMUX_TAPE_PLAY:
      Plus4VM_TapePlay(vm);
      is_tape_seeking = 0;
      is_tape_motor = 1;
      is_tape_motor_tick = 50;
      break;
    case EMUX_TAPE_STOP:
      Plus4VM_TapeStop(vm);
      is_tape_seeking = 0;
      is_tape_motor = 0;
      break;
    case EMUX_TAPE_REWIND:
      is_tape_seeking = 1;
      is_tape_seeking_dir = -1;
      is_tape_seeking_tick = p4_nastro_svelto ? 2 : 5;
      is_tape_motor = 1;
      is_tape_motor_tick = 50;
      break;
    case EMUX_TAPE_FASTFORWARD:
      is_tape_seeking = 1;
      is_tape_seeking_dir = 1;
      is_tape_seeking_tick = p4_nastro_svelto ? 2 : 5;
      is_tape_motor = 1;
      is_tape_motor_tick = 50;
      break;
    case EMUX_TAPE_RECORD:
      Plus4VM_TapeRecord(vm);
      is_tape_seeking = 0;
      is_tape_motor = 1;
      is_tape_motor_tick = 50;
      break;
    case EMUX_TAPE_RESET:
      reset_tape_drive();
      break;
    case EMUX_TAPE_ZERO:
      tape_counter_offset = Plus4VM_GetTapePosition(vm);
      emux_display_tape_counter(0);
      break;
    default:
      assert(0);
      break;
  }
  emux_display_tape_motor_status(is_tape_motor);
}

void emux_show_cart_osd_menu(void) {
}

unsigned long emux_calculate_timing(double fps) {
  // TODO: Enable custom timing calc in common when this if fixed.
  return 0;
}

double emux_calculate_fps() {
  // TODO: Enable custom timing calc in common when this if fixed.

  if (m65_511_fps > 0) {
    return m65_511_fps;
  }
  {

    extern uint8_t videostd_id;



    const int t477 = circle_get_machine_timing();
    const int vero = t477 == MACHINE_TIMING_PAL_CUSTOM_HDMI || t477 == MACHINE_TIMING_NTSC_CUSTOM_HDMI;


    extern long circle_cicli_quadro_hz(int hz, long quadro);



    const int m65_std = videostd_id == 0 || videostd_id == 1 ? videostd_id : (is_ntsc() ? 1 : 0);
    if (is_composite() && !vero) {
      return (double)circle_cicli_quadro_hz(m65_std == 1 ? 60 : 50, 1000000L) / 1000000.0;
    }
    if (m65_std == 1) {
      return vero ? 27000000.0 / (858.0 * 526.0) : 60;
    }
    return vero ? 27000000.0 / (864.0 * 624.0) : 50;
  }
}

















extern int bmc_m65_uscita_frequenza(int hz);
int emux_set_sound_sample_rate(int sample_rate) {
  return bmc_m65_uscita_frequenza(sample_rate);
}







































void emux_set_autofire(int porta, int livello) { (void)porta; (void)livello; }



static __attribute__((unused)) int p4_vuota_unit_result(int unit, int *stato, int *tipo) {
  (void)unit;
  if (stato != NULL) {
    *stato = 99;
  }
  if (tipo != NULL) {
    *tipo = 0;
  }
  return 0;
}
static __attribute__((unused)) int p4_vuota_recover(int unit, int *v, int n) {
  (void)unit; (void)v; (void)n; return 0;
}
static __attribute__((unused)) int p4_vuota_turbo(int unit, char *nome, int nome_max,
                          char *dove, int dove_max, int *v, int n) {
  (void)unit; (void)nome; (void)nome_max; (void)dove; (void)dove_max;
  (void)v; (void)n; return 0;
}

static __attribute__((unused)) int p4_vuota_directory(int unita,
                              void (*riga)(int tipo, unsigned int numero,
                                           const char *testo, void *ctx),
                              void *ctx, char *perche, int perche_max,
                              int *fermato) {
  (void)unita; (void)riga; (void)ctx;
  if (perche != NULL && perche_max > 0) { perche[0] = 0; }
  if (fermato != NULL) { *fermato = 0; }
  return -1;
}









void emux_use_emulated_drive(int unit) { (void)unit; }

void emux_refresh_drive_items(int unit) { (void)unit; }

int emux_wic64_supported(void) { return 0; }
const char *emux_wic64_timezone_name(unsigned index) { (void)index; return ""; }
int emux_get_wic64_config(struct bmx_wic64_config *config) { (void)config; return 1; }
int emux_apply_wic64(const struct bmx_wic64_config *config) { (void)config; return 1; }







int emux_get_shiftlock(void) {
  return m65_726_blocco();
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





unsigned long emux_orologio_cpu(void) { return 0; }
void emux_sid_uscita_come_i_chip(void) { }
int emux_sid_livelli(int livello[3]) { (void)livello; return 0; }
int emux_sid_voci_mute(void) { return 0; }
void emux_sid_voci_imposta(int mute) { (void)mute; }

int emux_sid_lato(int s) { (void)s; return -1; }
int emux_sid_lato_cambia(int s) { (void)s; return -1; }
void emux_sid_corsa(int on) { (void)on; }
void emux_sid_drive_zitti(int zitti) { (void)zitti; }
int emux_sid_drive_zitti_ora(void) { return 0; }
const char *emux_sid_chi_suona(int quale) { (void)quale; return ""; }
void emux_sid_ferma(void) {}
void emux_sid_lascia_la_porta(void) {}
const char *emux_sid_modello(int chip) { (void)chip; return NULL; }



unsigned long emux_cicli_al_secondo(void) { return 0; }
const char *emux_sid_velocita(void) { return ""; }



























































































int emux_image_contents(const char *path,
                        void (*riga)(int tipo, unsigned int numero,
                                     const char *testo, void *ctx),
                        void *ctx) {
  if (1) {
    return m65_377_elenco(path, riga, ctx);
  }
  (void)path;
  (void)riga;
  (void)ctx;
  return -1;
}

int emux_autostart_file_n(char* filename, unsigned int program_number) {
  if (1) {
    return m65_377_avvia(filename, program_number);
  }
  (void)program_number;
  return emux_autostart_file(filename);
}

int emux_load_prg_file(char* filename) {
  if (1) {
    return m65_autostart(filename);
  }
  if (Plus4VM_LoadProgram(vm, filename) != PLUS4EMU_SUCCESS) {
     return -1;
  }
  return 0;
}







int emux_tasto_nella_mappa(long key) {
  return m65_726_nomina(key);
}

int emux_autostart_file(char* filename) {
  if (1) {
    return m65_autostart(filename);
  }
  const char *punto = strrchr(filename, '.');
  char est[8];
  int i;

  est[0] = '\0';
  if (punto != NULL) {
    for (i = 0; i < 7 && punto[i + 1] != '\0'; i++) {
      est[i] = tolower((unsigned char)punto[i + 1]);
    }
    est[i] = '\0';
  }

  p4_perche = NULL;
  if ((strcmp(est, "bin") == 0 || strcmp(est, "rom") == 0) && p4_rom_banchi(filename) == 0) {
    if (!p4_e_un_programma(filename)) {
      p4_perche = "Not a Plus/4 cartridge,\nand not a program";
      return -1;
    }
    est[0] = '\0';
  }
  if (strcmp(est, "crt") == 0 || strcmp(est, "bin") == 0 || strcmp(est, "rom") == 0) {
    if (est[0] == 'c' && !p4_crt_va(filename)) {
      return -1;
    }
    snprintf(avvio_crt_in_coda, sizeof(avvio_crt_in_coda), "%s", filename);
    avvio_disco_in_coda[0] = '\0';
    avvio_prg_in_coda[0] = '\0';
    avvio_reset_in_coda = 1;
    return 0;
  }
  avvio_crt_in_coda[0] = '\0';

  if (strcmp(est, "d64") == 0 || strcmp(est, "d81") == 0) {
    avvio_prg_in_coda[0] = '\0';


    strncpy(avvio_disco_in_coda, filename, sizeof(avvio_disco_in_coda) - 1);
    avvio_disco_in_coda[sizeof(avvio_disco_in_coda) - 1] = '\0';
    avvio_reset_in_coda = 1;
    return 0;
  }





  if (punto != NULL && strchr(punto, '/') != NULL) {
    est[0] = '\0';
  }
  if (est[0] != '\0' && strcmp(est, "prg") != 0 && strcmp(est, "p00") != 0) {
    return -1;
  }
  {
    FILE *f = fopen(filename, "rb");
    if (f == NULL) {
      return -1;
    }
    fclose(f);
  }
  snprintf(avvio_prg_in_coda, sizeof(avvio_prg_in_coda), "%s", filename);
  avvio_disco_in_coda[0] = '\0';
  avvio_reset_in_coda = 1;
  return 0;
}

void emux_drive_change_model(int unit) {
  m65_326c_modello(unit);
}











void emux_add_drive_option(struct menu_item* parent, int drive) {
  struct menu_item *voce = NULL;
  if (drive == -1) {
    m65_512_voce(parent);
  }
  m65_326c_voce_modello(parent, drive);
  parent = m65_nascosta();

  if (drive == 8) {
    voce = ui_menu_add_multiple_choice(MENU_DRIVE_TYPE_8, parent,
                                       "Drive Model");
    voce->value = drive_model_8;
    drive_model_8_item = voce;
  } else if (drive == 9) {
    voce = ui_menu_add_multiple_choice(MENU_DRIVE_TYPE_9, parent,
                                       "Drive Model");
    voce->value = drive_model_9;
    drive_model_9_item = voce;
  }
  if (voce == NULL) {
    return;
  }
  voce->num_choices = 3;
  strcpy(voce->choices[0], "1541");
  strcpy(voce->choices[1], "1551");
  strcpy(voce->choices[2], "None");
}




#define P4_D64_BYTE 174848
#define P4_D81_BYTE 819200

static void p4_dischetto_vuoto(unsigned char *d, int d81) {
  unsigned char *b;
  int t;
  int s;
  int n;

  memset(d, 0, d81 ? P4_D81_BYTE : P4_D64_BYTE);
  if (!d81) {
    b = d + 357 * 256;
    b[0] = 18;
    b[1] = 1;
    b[2] = 'A';
    for (t = 1; t <= 35; t++) {
      n = t < 18 ? 21 : t < 25 ? 19 : t < 31 ? 18 : 17;
      b[t * 4] = (unsigned char)(t == 18 ? n - 2 : n);
      for (s = t == 18 ? 2 : 0; s < n; s++) {
        b[t * 4 + 1 + s / 8] |= (unsigned char)(1 << (s & 7));
      }
    }
    memset(b + 0x90, 0xA0, 27);
    memcpy(b + 0x90, "DISK", 4);
    memcpy(b + 0xA2, "  ", 2);
    memcpy(b + 0xA5, "2A", 2);
    b[256 + 1] = 0xFF;
    return;
  }
  b = d + 39 * 40 * 256;
  b[0] = 40;
  b[1] = 3;
  b[2] = 'D';
  memset(b + 4, 0xA0, 25);
  memcpy(b + 4, "DISK", 4);
  memcpy(b + 22, "  ", 2);
  memcpy(b + 25, "3D", 2);
  for (n = 1; n <= 2; n++) {
    unsigned char *m = b + n * 256;

    m[0] = (unsigned char)(n == 1 ? 40 : 0);
    m[1] = (unsigned char)(n == 1 ? 2 : 0xFF);
    m[2] = 'D';
    m[3] = 0xBB;
    memcpy(m + 4, "  ", 2);
    m[6] = 0xC0;
    for (t = 0; t < 40; t++) {
      m[16 + t * 6] = 40;
      memset(m + 17 + t * 6, 0xFF, 5);
    }
    if (n == 1) {
      m[16 + 39 * 6] = 36;
      m[17 + 39 * 6] = 0xF0;
    }
  }
  b[3 * 256 + 1] = 0xFF;
}


static int p4_scrivi_nuovo(const char *percorso, const unsigned char *dati, size_t quanti) {
  FILE *f = fopen(percorso, "wb");
  int bene;

  if (f == NULL) {
    return -1;
  }
  bene = fwrite(dati, 1, quanti, f) == quanti;
  if (fclose(f) != 0) {
    bene = 0;
  }
  if (!bene) {
    remove(percorso);
    return -1;
  }
  return 0;
}

static int p4_nome_gia_usato(const char *percorso) {
  FILE *f = fopen(percorso, "rb");

  if (f == NULL) {
    return 0;
  }
  fclose(f);
  ui_error("File already exists");
  return 1;
}

void emux_create_disk(struct menu_item* item, fullpath_func fullpath) {
  int d81 = item->id == MENU_CREATE_D81_FILE;
  size_t quanti = d81 ? P4_D81_BYTE : P4_D64_BYTE;
  unsigned char *d;
  int r = -1;

  if ((!d81 && item->id != MENU_CREATE_D64_FILE) || item->type != TEXTFIELD ||
      !menu_nome_nuovo(item->str_value, d81 ? ".d81" : ".d64") || p4_nome_gia_usato(fullpath(DIR_DISKS, item->str_value))) {
    return;
  }
  ui_info("Creating...");
  d = (unsigned char *)malloc(quanti);
  if (d != NULL) {
    p4_dischetto_vuoto(d, d81);
    r = p4_scrivi_nuovo(fullpath(DIR_DISKS, item->str_value), d, quanti);
    free(d);
  }
  if (r < 0) {
    ui_pop_menu();
    ui_error("Create disk image failed");
    return;
  }
  menu_file_nuovo(0, item->str_value, fullpath(DIR_DISKS, item->str_value));
}

void emux_create_tape(struct menu_item* item, fullpath_func fullpath) {
  static const unsigned char testa[16] = {0x02, 0x75, 0xCD, 0x72, 0x1C, 0x44, 0x51, 0x26, 0, 0, 0, 1, 0, 0, 0x5D, 0xC0};
  unsigned char d[4096];

  if (item->type != TEXTFIELD || !menu_nome_nuovo(item->str_value, ".tap") || p4_nome_gia_usato(fullpath(DIR_TAPES, item->str_value))) {
    return;
  }
  ui_info("Creating...");
  memset(d, 0xFF, sizeof(d));
  memcpy(d, testa, sizeof(testa));
  if (p4_scrivi_nuovo(fullpath(DIR_TAPES, item->str_value), d, sizeof(d)) < 0) {
    ui_pop_menu();
    ui_error("Create tape image failed");
    return;
  }
  menu_file_nuovo(1, item->str_value, fullpath(DIR_TAPES, item->str_value));
}

void emux_set_joy_port_device(int port_num, int dev_id) {
}

void emux_set_joy_pot_x(int port,int value) {
  // Not supported on plus4emu
}

void emux_set_joy_pot_y(int port, int value) {
  // Not supported on plus4emu
}

void emux_add_tape_options(struct menu_item* parent) {
  tape_feedback_item =
      ui_menu_add_range(MENU_TAPE_FEEDBACK, parent,
          "Tape Audible Feedback Level", 0, 10, 1, tape_feedback);
}





static void aggiorna_voce_layout(void) {
  if (keyboard_layout_item == NULL) {
    return;
  }
  keyboard_layout_item->disabled =
      (keyboard_mapping_item->value != KEYBOARD_MAPPING_SYM);
}






static void aggiorna_tastiera_del_menu(void) {
  if (keyboard_mapping_item != NULL) {
    ui_set_keyboard_mapping(keyboard_mapping_item->value);
  }
  if (keyboard_layout_item != NULL) {
    ui_set_keyboard_layout(keyboard_layout_item->value);
  }
}

void emux_add_keyboard_options(struct menu_item* parent) {
  m65_333_voce_mappa(parent);
  parent = m65_nascosta();
  keyboard_mapping_item = ui_menu_add_multiple_choice(
      MENU_KEYBOARD_MAPPING, parent, "Mapping");
  keyboard_mapping_item->num_choices = 3;

  keyboard_mapping_item->value = keyboard_mapping;
  strcpy(keyboard_mapping_item->choices[KEYBOARD_MAPPING_SYM], "Symbolic");
  strcpy(keyboard_mapping_item->choices[KEYBOARD_MAPPING_POS], "Positional");
  strcpy(keyboard_mapping_item->choices[KEYBOARD_MAPPING_MAXI], "Maxi Positional");








  keyboard_layout_item = ui_menu_add_multiple_choice(
      MENU_KEYBOARD_LAYOUT, parent, "Layout");
  keyboard_layout_item->num_choices = N_DISPOSIZIONI;
  strcpy(keyboard_layout_item->choices[0], "US");
  strcpy(keyboard_layout_item->choices[1], "Italiana");
  strcpy(keyboard_layout_item->choices[2], "British");
  strcpy(keyboard_layout_item->choices[3], "Deutsch");
  strcpy(keyboard_layout_item->choices[4], "Espanol");
  keyboard_layout_item->value =
      (keyboard_layout >= 0 && keyboard_layout < N_DISPOSIZIONI)
        ? keyboard_layout : 0;
  aggiorna_voce_layout();
  aggiorna_tastiera_del_menu();
}

void emux_add_sound_options(struct menu_item* parent) {
  m65_357_voci(parent);
  parent = m65_nascosta();


  sid_card_item = ui_menu_add_toggle(MENU_SIDCART_ENABLE, parent,
      "SID Card", sid_card);










  struct menu_item* child = sid_model_item =
      ui_menu_add_multiple_choice(MENU_SID_MODEL, parent, "Sid Model");
  child->num_choices = 2;
  child->value = sid_model;
  strcpy(child->choices[0], "8580");
  child->choice_ints[0] = 0; // 8580 for sidflags
  strcpy(child->choices[1], "6581");
  child->choice_ints[1] = 1;

  // Write access at $d400-d41f
  sid_write_access_item =
      ui_menu_add_toggle(MENU_SID_WRITE_D400, parent,
          "Write Access $D400-D41F", sid_write_access);

  // Digiblaster
  sid_digiblaster_item =
      ui_menu_add_toggle(MENU_SID_DIGIBLASTER, parent,
          "Enable Digiblaster", sid_digiblaster);
}

void emux_video_color_setting_changed(int display_num) {
  Plus4VideoDecoder_UpdatePalette(videoDecoder);
  // Plus4Emu doesn't use an indexed palette so we have to allow
  // the decoder to draw a frame after we change a color param.


  for (int giro = 0; giro < 2; giro++) {
    wait_vsync = 1;
    do {
      Plus4VM_Run(vm, 2000);
    } while (wait_vsync);
  }
}

void emux_set_color_brightness(int display_num, int value) {
  // Incoming 0-2000, Outgoing -.5 - .5
  // Default 0
  color_brightness = value;
  double v = value;
  v = v - 1000;
  v = v / 2000;
  Plus4VideoDecoder_SetBrightness(videoDecoder,v,v,v,v);
}

void emux_set_color_contrast(int display_num, int value) {
  // Incoming 0-2000, Outgoing .5 - 2.0
  // Default 1
  color_contrast = value;
  double v = value / 1333.33d;
  v = v + .5;
  if (v < .5) v = .5;
  if (v > 2.0) v = 2.0;
  Plus4VideoDecoder_SetContrast(videoDecoder,v,v,v,v);
}

void emux_set_color_gamma(int display_num, int value) {
  // Incoming 0-4000, Outgoing .25 - 4.0
  // Default 1
  color_gamma = value;
  double v = value / 1066.66d;
  v = v + .25;
  if (v < .25) v = .25;
  if (v > 4.0) v = 4.0;
  Plus4VideoDecoder_SetGamma(videoDecoder,v,v,v,v);
}

void emux_set_color_tint(int display_num, int value) {
  // Incoming 0-2000, Outgoing -180, 180
  // Default 0
  color_tint = value;
  double v = value / 5.555d;
  v = v - 180;
  if (v < -180) v = -180;
  if (v > 180) v = 180;
  Plus4VideoDecoder_SetHueShift(videoDecoder,v);
}

void emux_set_color_saturation(int display_num, int value) {






  double v;
  color_saturation = value;
  v = value / 1000.0d;
  if (v < 0.0) v = 0.0;
  if (v > 2.0) v = 2.0;
  Plus4VideoDecoder_SetSaturation(videoDecoder, v);
}

int emux_get_color_brightness(int display_num) {
  return color_brightness;
}

int emux_get_color_contrast(int display_num) {
  return color_contrast;
}

int emux_get_color_gamma(int display_num) {
  return color_gamma;
}

int emux_get_color_tint(int display_num) {
  return color_tint;
}

int emux_get_color_saturation(int display_num) {
  return color_saturation;
}

void emux_set_video_cache(int value) {
  // Ignore for plus/4
}

void emux_set_hw_scale(int value) {
  // Ignore for plus/4
}

struct menu_item* emux_add_palette_options(int menu_id,
                                           struct menu_item* parent) {








  return NULL;
}

static void menu_value_changed(struct menu_item *item) {
  // Forward to our emux_ handler
  emux_handle_menu_change(item);
}

void emux_add_machine_options(struct menu_item* parent) {
  m65_voce_rom(parent);
  m65_327b_voci(parent);
  m65_voce_scheda(parent);
  parent = m65_nascosta();
  // TODO : Memory and cartridge configurations
  // C16-16k
  // C16-64k
  // Plus/4-64k

  ram_size_item =
      ui_menu_add_multiple_choice(MENU_MEMORY, parent, "Memory");
  ram_size_item->num_choices = 5;

  switch (ram_size) {
    case 16:
      ram_size_item->value = 0;
      break;
    case 32:
      ram_size_item->value = 1;
      break;
    case 64:
      ram_size_item->value = 2;
      break;
    case 256:
      ram_size_item->value = 3;
      break;
    case 1024:
    default:
      ram_size_item->value = 4;
      break;
  }

  strcpy(ram_size_item->choices[0], "16k");
  strcpy(ram_size_item->choices[1], "32k");
  strcpy(ram_size_item->choices[2], "64k");
  strcpy(ram_size_item->choices[3], "256k");
  strcpy(ram_size_item->choices[4], "1024k");
  ram_size_item->choice_ints[0] = 16;
  ram_size_item->choice_ints[1] = 32;
  ram_size_item->choice_ints[2] = 64;
  ram_size_item->choice_ints[3] = 256;
  ram_size_item->choice_ints[4] = 1024;
  ram_size_item->on_value_changed = menu_value_changed;

  attach_3plus1_roms_item = ui_menu_add_toggle(MENU_PLUS4_3PLUS1_ROMS, parent,
          "Attach 3Plus1 ROMs", attach_3plus1_roms);
}

struct menu_item* emux_add_cartridge_options(struct menu_item* root) {
  extern void m65_338_voci(struct menu_item *root);
  m65_338_voci(root);
  struct menu_item* parent = ui_menu_add_folder(m65_nascosta(), "Cartridge");

  ui_menu_add_divider(parent);
  c0_lo_item = ui_menu_add_button_with_value(MENU_TEXT, parent,
     "C0 LO:",0,rom_c0_lo,"");
  c0_lo_item->prefer_str = 1;
  strncpy(c0_lo_item->displayed_value, rom_c0_lo, MAX_DSP_VAL_LEN - 1);
  ui_menu_add_button(MENU_PLUS4_ATTACH_CART_C0_LO, parent, "Attach...");
  c0_lo_offset_item = ui_menu_add_range(MENU_PLUS4_ATTACH_CART_C0_LO_OFFSET,
     parent, "Offset", 0, 16384, 16384, rom_c0_lo_off);
  ui_menu_add_button(MENU_PLUS4_DETACH_CART_C0_LO, parent, "Detach");
  ui_menu_add_divider(parent);

  c0_hi_item = ui_menu_add_button_with_value(MENU_TEXT, parent,
      "C0 HI:",0,rom_c0_hi,"");
  c0_hi_item->prefer_str = 1;
  strncpy(c0_hi_item->displayed_value, rom_c0_hi, MAX_DSP_VAL_LEN - 1);
  ui_menu_add_button(MENU_PLUS4_ATTACH_CART_C0_HI, parent, "Attach...");
  c0_hi_offset_item = ui_menu_add_range(MENU_PLUS4_ATTACH_CART_C0_HI_OFFSET,
     parent, "Offset", 0, 16384, 16384, rom_c0_hi_off);
  ui_menu_add_button(MENU_PLUS4_DETACH_CART_C0_HI, parent, "Detach");
  ui_menu_add_divider(parent);

  c1_lo_item = ui_menu_add_button_with_value(MENU_TEXT, parent,
      "C1 LO:",0,rom_c1_lo,"");
  c1_lo_item->prefer_str = 1;
  strncpy(c1_lo_item->displayed_value, rom_c1_lo, MAX_DSP_VAL_LEN - 1);
  ui_menu_add_button(MENU_PLUS4_ATTACH_CART_C1_LO, parent, "Attach...");
  c1_lo_offset_item = ui_menu_add_range(MENU_PLUS4_ATTACH_CART_C1_LO_OFFSET,
      parent, "Offset", 0, 16384, 16384, rom_c1_lo_off);
  ui_menu_add_button(MENU_PLUS4_DETACH_CART_C1_LO, parent, "Detach");
  ui_menu_add_divider(parent);

  c1_hi_item = ui_menu_add_button_with_value(MENU_TEXT, parent,
      "C1 HI:",0,rom_c1_hi,"");
  c1_hi_item->prefer_str = 1;
  strncpy(c1_hi_item->displayed_value, rom_c1_hi, MAX_DSP_VAL_LEN - 1);
  ui_menu_add_button(MENU_PLUS4_ATTACH_CART_C1_HI, parent, "Attach...");
  c1_hi_offset_item = ui_menu_add_range(MENU_PLUS4_ATTACH_CART_C1_HI_OFFSET,
      parent, "Offset", 0, 16384, 16384, rom_c1_hi_off);
  ui_menu_add_button(MENU_PLUS4_DETACH_CART_C1_HI, parent, "Detach");
  ui_menu_add_divider(parent);

  c2_lo_item = ui_menu_add_button_with_value(MENU_TEXT, parent,
      "C2 LO:",0,rom_c2_lo,"");
  c2_lo_item->prefer_str = 1;
  strncpy(c2_lo_item->displayed_value, rom_c2_lo, MAX_DSP_VAL_LEN - 1);
  ui_menu_add_button(MENU_PLUS4_ATTACH_CART_C2_LO, parent, "Attach...");
  c2_lo_offset_item = ui_menu_add_range(MENU_PLUS4_ATTACH_CART_C2_LO_OFFSET,
      parent, "Offset", 0, 16384, 16384, rom_c2_lo_off);
  ui_menu_add_button(MENU_PLUS4_DETACH_CART_C2_LO, parent, "Detach");
  ui_menu_add_divider(parent);

  c2_hi_item = ui_menu_add_button_with_value(MENU_TEXT, parent,
      "C2 HI:",0,rom_c2_hi,"");
  c2_hi_item->prefer_str = 1;
  strncpy(c2_hi_item->displayed_value, rom_c2_hi, MAX_DSP_VAL_LEN - 1);
  ui_menu_add_button(MENU_PLUS4_ATTACH_CART_C2_HI, parent, "Attach...");
  c2_hi_offset_item = ui_menu_add_range(MENU_PLUS4_ATTACH_CART_C2_HI_OFFSET,
      parent, "Offset", 0, 16384, 16384, rom_c2_hi_off);
  ui_menu_add_button(MENU_PLUS4_DETACH_CART_C2_HI, parent, "Detach");

  return parent;
}

void emux_set_warp(int warp) {
  ui_warp = warp;
}

void emux_change_palette(int display_num, int palette_index) {
  // Never called for Plus4Emu
}

int emux_handle_rom_change(struct menu_item* item, fullpath_func fullpath) {
  return 0;
}

void emux_set_iec_dir(int unit, char* dir) {
  Plus4VM_SetWorkingDirectory(vm, dir);
  snprintf(last_iec_dir, sizeof(last_iec_dir), "%s", dir);
}


const char *emux_get_engine_version(void) {
  return "plus4emu";
}

void emux_set_int(IntSetting setting, int value) {
  switch (setting) {
    case Setting_MouseSensitivity:
       m65_mouse_sensibilita(value);
       break;
    case Setting_MouseType:
       m65_797_scegli(value);
       break;
    case Setting_Mouse:
       break;
    case Setting_DatasetteResetWithCPU:
       reset_tape_with_cpu = value;
       break;
    case Setting_Datasette:
       // Not applicable
       break;
    case Setting_VideoFilter:
       crt_filter = value;
       break;
    case Setting_DriveSoundEmulation:
       m65_ds_acceso = value ? 1 : 0;
       bmc_m65_drive_suono_imposta(m65_ds_acceso, m65_ds_volume);
       break;
    case Setting_DriveSoundEmulationVolume:
       m65_ds_volume = value;
       bmc_m65_drive_suono_imposta(m65_ds_acceso, m65_ds_volume);
       break;
    default:
       printf ("Unhandled set int %d\n", setting);
  }
}

void emux_set_int_1(IntSetting setting, int value, int param) {
  switch (setting) {
     case Setting_FileSystemDeviceN:
        // Nothing to do
        break;
     case Setting_IECDeviceN:



        if (param == 8 || param == 9) {
          if (param == 8) {
            iec_8 = value ? 1 : 0;
          } else {
            iec_9 = value ? 1 : 0;
          }
          if ((param == 9 ? disco_nella_nove : disco_nell_otto)[0] == '\0') {
            applica_modello_drive(param, param == 9 ? drive_model_9
                                                    : drive_model_8);
          }
        }
        break;
     case Setting_DriveNType:






        if (param == 8 || param == 9) {
          if (value == 1541) {
            applica_modello_drive(param, 0);
          } else if (value == 1551) {
            applica_modello_drive(param, 1);
          } else if (value == 0) {


            applica_modello_drive(param, P4_DRIVE_NIENTE);
          }
        }
        break;
     default:
        printf ("Unhandled set int_1 %d\n", setting);
        break;
  }
}

void emux_get_int(IntSetting setting, int* dest) {
   switch (setting) {
      case Setting_MouseSensitivity:
          *dest = m65_778_sens;
          break;
      case Setting_MouseType:
          *dest = m65_797_tipo;
          break;
      case Setting_WarpMode:
          *dest = ui_warp;
          break;
      case Setting_DatasetteResetWithCPU:
          *dest = reset_tape_with_cpu;
          break;
      case Setting_DriveSoundEmulation:
          *dest = m65_ds_acceso;
          break;
      case Setting_DriveSoundEmulationVolume:
          *dest = m65_ds_volume;
          break;
      case Setting_TapeSoundEmulation:
      case Setting_TapeSoundEmulationVolume:
          *dest = 0;
          // Not applicable
          break;
      case Setting_VideoFilter:
          *dest = crt_filter;
          break;
      default:
          printf ("WARNING: Tried to get unsupported setting %d\n",setting);
          break;
   }
}

void emux_get_int_1(IntSetting setting, int* dest, int param) {
  switch (setting) {
     case Setting_FileSystemDeviceN:
        *dest = 1;
        return;
     case Setting_IECDeviceN:



        *dest = (param == 8) ? iec_8 : ((param == 9) ? iec_9 : 0);
        break;
     default:
        printf ("Unhandled get int_1 %d\n", setting);
  }
}

void emux_get_string_1(StringSetting setting, const char** dest, int param) {
  switch (setting) {
     case Setting_FSDeviceNDir:
        *dest = last_iec_dir;
        break;
     default:
        printf ("Unhandled set string_1 %d\n", setting);
        break;
  }
}

int emux_save_settings(void) {
  // All our  additional settings are handled by emux_save_additional_settings
  // Nothing to do here.
  return 0;
}

void emux_log_settings_file(const char *filename) {
   printf("Writing settings file `%s'.\n", filename);
}

void emux_log_riga(const char *riga) {
   printf("%s\n", riga);
}

// Handle any menu item we've created for this emulator.
int emux_handle_menu_change(struct menu_item* item) {
  if (item->id >= MENU_M65_SID_FILTRO && item->id <= MENU_M65_SID_CAMPIONAMENTO) {
    m65_357_cambiata(item);
    return 1;
  }
  if (item->id == MENU_M65_SWAP) {
    m65_512_cambiata(item);
    return 1;
  }
  if (item->id == MENU_M65_MAPPA) {
    m65_333_mappa_cambiata(item);
    return 1;
  }
  if (item->id == MENU_M65_LAYOUT) {
    m65_726_layout_cambiato(item);
    return 1;
  }
  if (item->id >= MENU_M65_RESET_ALT && item->id <= MENU_M65_RESET_MEGA) {
    m65_327b_reset(item->id - MENU_M65_RESET_ALT);
    ui_pop_all_and_toggle();
    return 1;
  }
  if (item->id == MENU_M65_ROM) {
    m65_rom_cambiata(item);
    return 1;
  }
  if (item->id == MENU_M65_SCHEDA) {
    m65_scheda_cambiata(item);
    return 1;
  }
  switch (item->id) {
    case MENU_SIDCART_ENABLE:
    case MENU_SID_MODEL:
    case MENU_SID_WRITE_D400:
    case MENU_SID_DIGIBLASTER:
      apply_sid_config();
      return 1;
    case MENU_TAPE_FEEDBACK:
      Plus4VM_SetTapeFeedbackLevel(vm, item->value);
      return 1;
    case MENU_MEMORY:
      Plus4VM_SetRAMConfiguration(vm,
         ram_size_item->choice_ints[ram_size_item->value], 0x99999999UL);
      apply_rom_config();
      drive_vuoti_tornano();
      acia_secondo_la_memoria(
         ram_size_item->choice_ints[ram_size_item->value]);
      return 1;
    case MENU_DRIVE_TYPE_8:


      applica_modello_drive(8, item->value);
      return 1;
    case MENU_DRIVE_TYPE_9:
      applica_modello_drive(9, item->value);
      return 1;
    case MENU_PLUS4_3PLUS1_ROMS:
      if (item->value) {
         strcpy (c0_lo_item->str_value,"/PLUS4EMU/3plus1.rom");
         strcpy (c0_lo_item->displayed_value,"/PLUS4EMU/3plus1.rom");
         c0_lo_offset_item->value = 0;
         strcpy (c0_hi_item->str_value,"/PLUS4EMU/3plus1.rom");
         strcpy (c0_hi_item->displayed_value,"/PLUS4EMU/3plus1.rom");
         c0_hi_offset_item->value = 16384;
      } else {
         strcpy (c0_lo_item->str_value,"");
         strcpy (c0_lo_item->displayed_value,"");
         c0_lo_offset_item->value = 0;
         strcpy (c0_hi_item->str_value,"");
         strcpy (c0_hi_item->displayed_value,"");
         c0_hi_offset_item->value = 0;
         Plus4VM_LoadROM(vm, 2, "", 0);
         Plus4VM_LoadROM(vm, 3, "", 0);
      }






      if (!carica_banco_cartuccia(2, c0_lo_item, c0_lo_offset_item->value) ||
          !carica_banco_cartuccia(3, c0_hi_item, c0_hi_offset_item->value)) {
         item->value = 0;
         c0_lo_item->str_value[0] = '\0';
         c0_lo_item->displayed_value[0] = '\0';
         c0_lo_offset_item->value = 0;
         c0_hi_item->str_value[0] = '\0';
         c0_hi_item->displayed_value[0] = '\0';
         c0_hi_offset_item->value = 0;
         Plus4VM_LoadROM(vm, 2, "", 0);
         Plus4VM_LoadROM(vm, 3, "", 0);
         ui_error("Need /PLUS4EMU/3plus1.rom - 32K, lo then hi");
         return 1;
      }
      reset_freddo();
      return 1;
    case MENU_KEYBOARD_MAPPING:
      keyboard_mapping = item->value;
      aggiorna_voce_layout();
      aggiorna_tastiera_del_menu();
      load_keymap();
      machine_kbd_init();
      return 1;
    case MENU_KEYBOARD_LAYOUT:
      aggiorna_tastiera_del_menu();
      load_keymap();
      machine_kbd_init();
      return 1;
    default:
      return 0;
  }
}

int emux_handle_quick_func(int button_func, fullpath_func fullpath) {


  if (button_func == BTN_ASSIGN_FLUSH_DISK) {
    { extern int bmc_m65_865_riversa(int), bmc_sincronizza_file_scritti(void); bmc_m65_iec_scrivi(10); bmc_m65_iec_scrivi(11); if (bmc_m65_865_riversa(1) == 0 && bmc_sincronizza_file_scritti() >= 0) overlay_avviso("DISKS FLUSHED"); }
    return 1;
  }
  return 0;
}

// For Plus4emu, we grab additional settings from the same txt file.
void emux_load_additional_settings() {
  // NOTE: This is called before any menu items have been constructed.

  strcpy(rom_c0_lo, "");
  strcpy(rom_c0_hi, "");
  strcpy(rom_c1_lo, "");
  strcpy(rom_c1_hi, "");
  strcpy(rom_c2_lo, "");
  strcpy(rom_c2_hi, "");

  FILE *fp;
  fp = fopen("/settings-mega65.txt", "r");
  if (fp == NULL) {
     return;
  }

  char name_value[256];
  size_t len;
  int value;
  int usb_btn_0_i = 0;
  int usb_btn_1_i = 0;
  while (1) {
    char *line = fgets(name_value, 255, fp);
    if (feof(fp) || line == NULL) break;

    strcpy(name_value, line);

    char *name;
    char *value_str;
    get_key_and_value(name_value, &name, &value_str);
    if (!name || !value_str ||
       strlen(name) == 0 ||
          strlen(value_str) == 0) {
       continue;
    }

    value = atoi(value_str);

    if (strcmp(name,"m65_sid_engine") == 0 || strcmp(name,"m65_sid_filter") == 0 || strcmp(name,"m65_sid_sampling") == 0) {


       static int di_xemu = 0;
       if (name[8] == 'e') {
         di_xemu = value == 0;
         continue;
       }
       if (di_xemu) {
         di_xemu = name[8] == 'f';
         continue;
       }
       if (name[8] == 'f') {
         m65_357_filtro = value ? 1 : 0;
       } else {
         m65_357_campionamento = (value >= 0 && value <= 3) ? value : 0;
         if (m65_357_campionamento == 2 && circle_get_model() < 4) {
           m65_357_campionamento = 0;
         }
       }
       bmc_m65_357_imposta(m65_357_filtro, m65_357_campionamento);
       continue;
    }
    if (strcmp(name,"m65_swap_drives") == 0) {
       m65_512_si = value ? 1 : 0;
       bmc_m65_512_metti_voce(m65_512_si, 0);
       continue;
    }
    if (strcmp(name,"m65_keymap") == 0) {
       m65_333_mappa = (value >= 0 && value < M65_MAPPE) ? value : 0;
       continue;
    }
    if (strcmp(name,"m65_layout") == 0) {
       m65_726_layout = (value >= 0 && value < 5) ? value : 0;
       continue;
    }
    if (strcmp(name,"m65_mouse_sensitivity") == 0) {
       m65_mouse_sensibilita(value);
       continue;
    }
    if (strcmp(name,"m65_mouse_type") == 0) {
       m65_797_scegli(value);
       continue;
    }
    if (strcmp(name,"m65_rom") == 0) {
       m65_rom_open = value ? 1 : 0;
       continue;
    }
    if (strcmp(name,"m65_drive_sound") == 0) {
       m65_ds_acceso = value ? 1 : 0;
       bmc_m65_drive_suono_imposta(m65_ds_acceso, m65_ds_volume);
       continue;
    }
    if (strcmp(name,"m65_drive_sound_vol") == 0) {
       m65_ds_volume = value;
       bmc_m65_drive_suono_imposta(m65_ds_acceso, m65_ds_volume);
       continue;
    }
    if (strcmp(name,"m65_board") == 0) {
       m65_scheda = (value == 3) ? 3 : 6;
       continue;
    }
    if (strcmp(name,"sid_model") == 0) {
       sid_model = value;
    } else if (strcmp(name,"sid_card") == 0) {
       sid_card = value;
    } else if (strcmp(name,"sid_write_access") == 0) {
       sid_write_access = value;
    } else if (strcmp(name,"sid_digiblaster") == 0) {
       sid_digiblaster = value;
    } else if (strcmp(name,"reset_tape_with_cpu") == 0) {
       reset_tape_with_cpu = value;
    } else if (strcmp(name,"tape_feedback") == 0) {
       tape_feedback = value;
    } else if (strcmp(name,"ram_size") == 0) {
       ram_size = value;
    } else if (strcmp(name,"drive_model_8") == 0) {
       drive_model_8 = value;
    } else if (strcmp(name,"drive_model_9") == 0) {
       drive_model_9 = value;
    } else if (strcmp(name,"iec_8") == 0) {
       iec_8 = value ? 1 : 0;
    } else if (strcmp(name,"iec_9") == 0) {
       iec_9 = value ? 1 : 0;
    } else if (strcmp(name,"attach_3plus1_roms") == 0) {
       attach_3plus1_roms = value;
    } else if (strcmp(name,"rom_c0_lo") == 0) {
       strcpy(rom_c0_lo, value_str);
    } else if (strcmp(name,"rom_c0_hi") == 0) {
       strcpy(rom_c0_hi, value_str);
    } else if (strcmp(name,"rom_c1_lo") == 0) {
       strcpy(rom_c1_lo, value_str);
    } else if (strcmp(name,"rom_c1_hi") == 0) {
       strcpy(rom_c1_hi, value_str);
    } else if (strcmp(name,"rom_c2_lo") == 0) {
       strcpy(rom_c2_lo, value_str);
    } else if (strcmp(name,"rom_c2_hi") == 0) {
       strcpy(rom_c2_hi, value_str);
    } else if (strcmp(name,"rom_c0_lo_off") == 0) {
       rom_c0_lo_off = value;
    } else if (strcmp(name,"rom_c0_hi_off") == 0) {
       rom_c0_hi_off = value;
    } else if (strcmp(name,"rom_c1_lo_off") == 0) {
       rom_c1_lo_off = value;
    } else if (strcmp(name,"rom_c1_hi_off") == 0) {
       rom_c1_hi_off = value;
    } else if (strcmp(name,"rom_c2_lo_off") == 0) {
       rom_c2_lo_off = value;
    } else if (strcmp(name,"rom_c2_hi_off") == 0) {
       rom_c2_hi_off = value;
    } else if (strcmp(name,"color_brightness") == 0) {
       color_brightness = value;
    } else if (strcmp(name,"color_contrast") == 0) {
       color_contrast = value;
    } else if (strcmp(name,"color_gamma") == 0) {
       color_gamma = value;
    } else if (strcmp(name,"color_tint") == 0 || strcmp(name,"tintcolor_") == 0) {
       color_tint = value;
    } else if (strcmp(name,"color_saturation") == 0) {
       color_saturation = value;
    } else if (strcmp(name,"keyboard_mapping") == 0) {
       keyboard_mapping = value;
    } else if (strcmp(name,"keyboard_layout") == 0) {
       keyboard_layout = value;
    } else if (strcmp(name,"crt_filter") == 0) {
       crt_filter = value;
    }
  }

  fclose(fp);
}

void emux_save_additional_settings(FILE *fp) {
  fprintf (fp,"m65_sid_filter=%d\n", m65_357_filtro);
  fprintf (fp,"m65_sid_sampling=%d\n", m65_357_campionamento);
  fprintf (fp,"m65_keymap=%d\n", m65_333_mappa);
  fprintf (fp,"m65_layout=%d\n", m65_726_layout);
  fprintf (fp,"m65_swap_drives=%d\n", m65_512_si);
  fprintf (fp,"m65_mouse_sensitivity=%d\n", m65_778_sens);
  fprintf (fp,"m65_mouse_type=%d\n", m65_797_tipo);
  fprintf (fp,"m65_rom=%d\n", m65_rom_open);
  fprintf (fp,"m65_drive_sound=%d\n", m65_ds_acceso);
  fprintf (fp,"m65_drive_sound_vol=%d\n", m65_ds_volume);
  fprintf (fp,"m65_board=%d\n", m65_scheda);
  fprintf (fp,"sid_model=%d\n", sid_model_item->value);
  fprintf (fp,"sid_card=%d\n", sid_card_item->value);
  fprintf (fp,"sid_write_access=%d\n", sid_write_access_item->value);
  fprintf (fp,"sid_digiblaster=%d\n", sid_digiblaster_item->value);
  fprintf (fp,"reset_tape_with_cpu=%d\n", reset_tape_with_cpu);
  fprintf (fp,"tape_feedback=%d\n", tape_feedback_item->value);
  fprintf (fp,"ram_size=%d\n", ram_size_item->choice_ints[ram_size_item->value]);
  fprintf (fp,"drive_model_8=%d\n", drive_model_8_item->value);




  if (drive_model_9_item != NULL) {
    fprintf (fp,"drive_model_9=%d\n", drive_model_9_item->value);
  }

  fprintf (fp,"iec_8=%d\n", iec_8);
  fprintf (fp,"iec_9=%d\n", iec_9);
  fprintf (fp,"attach_3plus1_roms=%d\n", attach_3plus1_roms_item->value);
  if (strlen(c0_lo_item->str_value) > 0) {
     fprintf (fp,"rom_c0_lo=%s\n", c0_lo_item->str_value);
  }
  if (strlen(c0_hi_item->str_value) > 0) {
     fprintf (fp,"rom_c0_hi=%s\n", c0_hi_item->str_value);
  }
  if (p4_da_salvare(c1_lo_item)) {
     fprintf (fp,"rom_c1_lo=%s\n", c1_lo_item->str_value);
  }
  if (p4_da_salvare(c1_hi_item)) {
     fprintf (fp,"rom_c1_hi=%s\n", c1_hi_item->str_value);
  }
  if (p4_da_salvare(c2_lo_item)) {
     fprintf (fp,"rom_c2_lo=%s\n", c2_lo_item->str_value);
  }
  if (p4_da_salvare(c2_hi_item)) {
     fprintf (fp,"rom_c2_hi=%s\n", c2_hi_item->str_value);
  }
  fprintf (fp,"rom_c0_lo_off=%d\n", c0_lo_offset_item->value);
  fprintf (fp,"rom_c0_hi_off=%d\n", c0_hi_offset_item->value);
  fprintf (fp,"rom_c1_lo_off=%d\n", c1_lo_offset_item->value);
  fprintf (fp,"rom_c1_hi_off=%d\n", c1_hi_offset_item->value);
  fprintf (fp,"rom_c2_lo_off=%d\n", c2_lo_offset_item->value);
  fprintf (fp,"rom_c2_hi_off=%d\n", c2_hi_offset_item->value);
  fprintf (fp,"color_brightness=%d\n", color_brightness);
  fprintf (fp,"color_contrast=%d\n", color_contrast);
  fprintf (fp,"color_gamma=%d\n", color_gamma);
  fprintf (fp,"color_tint=%d\n", color_tint);
  fprintf (fp,"color_saturation=%d\n", color_saturation);
  fprintf (fp,"keyboard_mapping=%d\n", keyboard_mapping_item->value);
  fprintf (fp,"keyboard_layout=%d\n", keyboard_layout_item->value);
  fprintf (fp,"crt_filter=%d\n", crt_filter);
}

void emux_get_default_color_setting(int *brightness, int *contrast,
                                    int *gamma, int *tint, int *saturation) {
  *brightness = 1000;
  *contrast = 666;
  *gamma = 800;
  *tint = 1000;
  *saturation = 1000;
}

int emux_handle_loaded_setting(char *name, char* value_str, int value) {
  return 0;
}

void emux_menu_about_to_activate(void) {}

void emux_load_settings_done(void) {





  applica_modello_drive(8, drive_model_8);
  applica_modello_drive(9, drive_model_9);


  if (color_brightness != 1000) {
    emux_set_color_brightness(0, color_brightness);
  }
  if (color_contrast != 666) {
    emux_set_color_contrast(0, color_contrast);
  }
  if (color_gamma != 800) {
    emux_set_color_gamma(0, color_gamma);
  }
  if (color_tint != 1000) {
    emux_set_color_tint(0, color_tint);
  }
  if (color_saturation != 1000) {
    emux_set_color_saturation(0, color_saturation);
  }


  for (int unit = 8; unit <= 11; unit++) {
    const char *path = menu_disco_tenuto(unit);
    if (path == NULL || !menu_disco_tenuto_volume(unit)) {
      continue;
    }
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
      printf("Keep disk: '%s' sull'unita %d non c'e'\n", path, unit);
      continue;
    }
    fclose(f);
    printf("Keep disk: '%s' sull'unita %d\n", path, unit);
    emux_attach_disk_image(unit, (char *)path);
  }
}

static void init_video(void) {
  if (is_ntsc()) {
     vertical_res = 244 * raster_skip;
     raster_low = 18 * raster_skip;
  } else {
     vertical_res = 288 * raster_skip;
     raster_low = 0;
  }

  // BMC64 Video Init

  if (circle_alloc_fbl(FB_LAYER_VIC, 0  , &fb_buf,
                              M65_W, M65_H, &fb_pitch)) {
    printf ("Failed to create video buf.\n");
    assert(0);
  }
  circle_clear_fbl(FB_LAYER_VIC);
  circle_show_fbl(FB_LAYER_VIC);
  p4_prepara_tavolozza();

  canvas_state[VIC_INDEX].gfx_w = 40*8;
  canvas_state[VIC_INDEX].gfx_h = 25*8 * raster_skip;
  canvas_state[VIC_INDEX].raster_skip = raster_skip;

  if (is_ntsc()) {
    canvas_state[VIC_INDEX].max_padding_w = 0;
    canvas_state[VIC_INDEX].max_padding_h = 0;
    canvas_state[VIC_INDEX].max_border_w = 32;
    canvas_state[VIC_INDEX].max_border_h = 22 * raster_skip;
    time_advance = 1666;
    Plus4VM_SetVideoClockFrequency(vm, 14318180);
    strcpy(rom_kernal,"/PLUS4EMU/p4_ntsc.rom");
    Plus4VideoDecoder_SetNTSCMode(videoDecoder, 1);
  } else {
    canvas_state[VIC_INDEX].max_padding_w = 0;
    canvas_state[VIC_INDEX].max_padding_h = 0;
    canvas_state[VIC_INDEX].max_border_w = 32;
    canvas_state[VIC_INDEX].max_border_h = 40 * raster_skip;
    time_advance = 2000;
    Plus4VM_SetVideoClockFrequency(vm, 17734475);
    strcpy(rom_kernal,"/PLUS4EMU/p4kernal.rom");
    Plus4VideoDecoder_SetNTSCMode(videoDecoder, 0);
  }

  canvas_state[VIC_INDEX].gfx_w = 640;
  canvas_state[VIC_INDEX].gfx_h = 400;
  canvas_state[VIC_INDEX].raster_skip = 1;
  canvas_state[VIC_INDEX].max_padding_w = 0;
  canvas_state[VIC_INDEX].max_padding_h = 0;
  canvas_state[VIC_INDEX].max_border_w = (M65_W - 640) / 2;
  canvas_state[VIC_INDEX].max_border_h = (M65_H - 400) / 2;
}

void emux_add_userport_joys(struct menu_item* parent) {
}

uint8_t circle_get_userport_ddr(void) {
  return 0;
}

uint8_t circle_get_userport(void) {
  return 0xff;
}

void circle_set_userport(uint8_t value) {
}








static void m65_tavolozza(void) {
  int i;
  if (1) {
    extern void m65_337_azzera(void);
    m65_337_azzera();
    return;
  }
  for (i = 0; i < 256; i++) {
    int r = ((i >> 5) & 7) * 255 / 7;
    int g = ((i >> 2) & 7) * 255 / 7;
    int b = (i & 3) * 255 / 3;
    circle_set_palette_fbl(FB_LAYER_VIC, (uint8_t)i, p4_rgb565(r, g, b));
  }
  circle_update_palette_fbl(FB_LAYER_VIC);
}

static unsigned long m65_quadri = 0;
static unsigned long m65_inizio_us = 0;
static unsigned long m65_ultimo_registro_us = 0;

static void m65_registro(const char *riga) {
  FILE *f = fopen("/MEGA65/VELOCITA.TXT", "a");
  if (f) {
    fprintf(f, "%s\n", riga);
    fclose(f);
  }
  printf("[M65] %s\n", riga);
}






extern void bmc_m65_tasto(int scancode, int premuto);
#define M65_SCANCODE_RETURN 40
static int m65_onboarding_fatto = 0;
static int m65_return_premuti = 0;
static int m65_return_giu = 0;
static unsigned long m65_return_quadro = 0;


















static unsigned char m65_giu[256];
static int m65_327_blocco = 0;
static int m65_327_lshift = 0;

extern int bmc_m65_matrice(void);
extern void bmc_m65_matrice_cambia(void);
extern void bmc_m65_matrice_tasto(int sc, int maiuscolo);
extern const uint32_t *bmc_m65_sopra(int *w, int *h, int *alpha);
static int m65_327e_mega = 0;
static int m65_327e_shift[2] = {0, 0};

static int m65_327_scancode(int keysym) {
  switch (keysym) {
    case 0x29:  return 77;
    case 0x2B:  return 224;
    case 0x102: return 226;
    case 0x104: return 226;
    case 0x46:  return 78;
    case 0x4B:  return 78;
    case 0x4E:  return 78;
    case 0x49:  return 76;
    case 0x64:  return 76;
    case 0x4C:  return 49;
    case 0x31:  return 46;
    case 0x32:  return 46;
    case 0x2E:  return 45;
    case 0x2D:  return 73;
    case 0x33:  return 52;
    case 0x34:  return 51;
    case 0x42:  return 41;
    case 0x43:  return 43;
    case 0x4D:  return 75;
    case 0x44:  return 107;

    default:    return -1;
  }
}

static void m65_327_manda(int sc, int premuto) {
  if (!premuto && !m65_giu[sc]) {
    return;
  }
  m65_giu[sc] = premuto ? 1 : 0;
  bmc_m65_tasto(sc, premuto);



  if (!premuto && (sc == 80 || sc == 82 || sc == 59 || sc == 61 || sc == 63 || sc == 65) &&
      (m65_giu[229] || m65_giu[80] || m65_giu[82] || m65_giu[59] || m65_giu[61] || m65_giu[63] || m65_giu[65])) {
    bmc_m65_tasto(229, 1);
  }
}

static void m65_tasto_usb(int keysym, int premuto) {
  int sc;
  if (keysym == 0x45) {

    return;
  }
  if (keysym == 0x39) {
    if (premuto) {
      m65_327_blocco = !m65_327_blocco;
      if (!m65_327_lshift) {
        m65_327_manda(225, m65_327_blocco);
      }
    }
    return;
  }
  sc = m65_327_scancode(keysym);
  if (sc < 0) {
    switch (keysym) {
      case 0x100: sc = 225; break;
      case 0x101: sc = 229; break;
      case 0x103: sc = 228; break;
      case 0x105: sc = 230; break;
      case 0x106: sc = 227; break;
      case 0x107: sc = 231; break;
      default:
        if (keysym <= 0 || keysym >= 0x100) {
          return;
        }
        sc = keysym;
        break;
    }
  }
  m65_726_sc(sc, premuto, keysym);
}


static void m65_726_sc(int sc, int premuto, int keysym) {


  if (sc == 226) {
    m65_327e_mega = premuto;
  } else if (sc == 225 || sc == 229) {
    m65_327e_shift[sc == 229] = premuto;
  }
  if (sc == 43 && m65_327e_mega && (premuto || !m65_giu[43])) {

    if (premuto) {
      const int mega = m65_327e_mega;
      m65_726_tieni = 1;
      m65_alza_i_tasti();
      m65_726_tieni = 0;
      m65_327e_mega = mega;
      bmc_m65_matrice_cambia();
    }
    return;
  }
  if (bmc_m65_matrice()) {
    if (premuto) {
      extern void bmc_m65_340_tasto_sc(int sc, int maiuscolo);
      bmc_m65_340_tasto_sc(sc, m65_327e_shift[0] || m65_327e_shift[1] || m65_327_blocco);
    }
    return;
  }
  if (sc == 225) {
    m65_327_lshift = premuto;
    if (m65_327_blocco || (!premuto && m65_726_sx_giu())) {
      return;
    }
  }
  if (sc == 78) {
    printf("[M65] RESTORE %s (tasto 0x%x)\n", premuto ? "giu'" : "su", keysym);
  }
  m65_327_manda(sc, premuto);
}

static void m65_alza_i_tasti(void) {
  int sc;
  m65_327_blocco = 0;
  m65_327_lshift = 0;
  m65_327e_mega = 0;
  m65_327e_shift[0] = m65_327e_shift[1] = 0;
  m65_726_azzera();
  for (sc = 0; sc < 256; sc++) {
    if (m65_giu[sc]) {
      m65_giu[sc] = 0;
      bmc_m65_tasto(sc, 0);
    }
  }
}



void bmc_m65_messaggio(const char *titolo, const char *testo) {
  char riga[300];
  snprintf(riga, sizeof riga, "XEMU %s: %s", titolo ? titolo : "", testo ? testo : "");
  m65_registro(riga);
  if (testo != NULL && strstr(testo, "FPGA reconfiguration") != NULL && !m65_onboarding_fatto) {
    m65_onboarding_fatto = 1;
    snprintf(riga, sizeof riga, "l'onboarding del MEGA65 e' passato (RETURN %d volte, riconfigurazione accettata)",
             m65_return_premuti);
    m65_registro(riga);
  }
}


extern void bmc_m65_suono(int warp);
extern unsigned long bmc_m65_audio_resi;
extern unsigned long bmc_m65_audio_us;
extern int bmc_m65_audio_picco;
static unsigned long m65_audio_resi_prima = 0;
static unsigned long m65_audio_us_prima = 0;

extern unsigned long bmc_m65_audio_us2;
extern unsigned long bmc_m65_audio_vuoti;
extern int bmc_m65_audio_coda;
extern int bmc_m65_audio_passo;
static unsigned long m65_audio_us2_prima = 0;
static unsigned long m65_audio_vuoti_prima = 0;

extern unsigned long bmc_m65_lucchetto_us[4];
extern unsigned long bmc_m65_lucchetto_volte[4];
extern unsigned long bmc_m65_ritardo_us;
extern unsigned long bmc_m65_uscita_us;
static unsigned long m65_fine_us = 0;
static unsigned long m65_emula_us = 0, m65_copia_us = 0, m65_suono_us = 0, m65_cedi_us = 0, m65_video_us = 0;
static unsigned long m65_p_emula = 0, m65_p_copia = 0, m65_p_suono = 0, m65_p_cedi = 0, m65_p_video = 0, m65_p_freno = 0;
static unsigned long m65_p_ritardo = 0, m65_p_uscita = 0, m65_p_lucc[4], m65_p_luccv[4];



static void m65_326a_tick(void) {
  static unsigned long passi = 0, motori = 0, quadri = 0;
  if (m65_quadri % 500 != 0) {
    return;
  }
  if (bmc_m65_ds_passi != passi || bmc_m65_ds_motori != motori || bmc_m65_ds_quadri != quadri) {
    passi = bmc_m65_ds_passi;
    motori = bmc_m65_ds_motori;
    quadri = bmc_m65_ds_quadri;
    printf("[M65] suono dei drive: %s, volume %d; motore acceso %lu volte, passi %lu, quadri col suono %lu\n",
           m65_ds_acceso ? "acceso" : "spento", m65_ds_volume, motori, passi, quadri);
  }
}


void bmc_m65_fotogramma(const uint32_t *pixels, int pitch, int w, int h) {
  int y, x;
  const unsigned long m65_t0 = circle_get_ticks();
  if (m65_fine_us != 0) {
    m65_emula_us += m65_t0 - m65_fine_us;
  }



  extern uint8_t videostd_id;
  const int m65_ntsc = (videostd_id == 1);
  const int m65_vis = m65_ntsc ? 480 : M65_H;
  int m65_dy = m65_ntsc ? (M65_H - 480) / 2 : 0;




  if (m65_ntsc) {
    extern uint8_t vic_registers[];
    static int m65_testo = 56;
    const int su = vic_registers[0x48] | (vic_registers[0x49] & 0x0F) << 8, giu = vic_registers[0x4A] | (vic_registers[0x4B] & 0x0F) << 8;
    const int finestra = canvas_state[VIC_INDEX].gfx_h + 2 * canvas_state[VIC_INDEX].border_h, prima = (M65_H - finestra) / 2, ultima = prima + finestra;
    if (giu - su == 400 && su >= 36 && su <= 80) {
      m65_testo = su;
    }
    if (finestra >= 400 && m65_dy + m65_testo + 400 > ultima) {
      m65_dy = ultima - 400 - m65_testo > prima - m65_testo ? ultima - 400 - m65_testo : prima - m65_testo;
    }
  }
  const int righe = h - M65_Y0 < M65_H ? h - M65_Y0 : M65_H;
  const int colonne = w - M65_X0 < M65_W ? w - M65_X0 : M65_W;


  int m65_ow = 0, m65_oh = 0, m65_oa = 0;
  extern const uint32_t *bmc_m65_340_sopra(int *w, int *h, int *alpha);
  const uint32_t *m65_osd = bmc_m65_matrice() ? bmc_m65_340_sopra(&m65_ow, &m65_oh, &m65_oa) : NULL;
  extern void m65_337_inizio(void);
  extern void m65_337_fine(void);
  extern void m65_337_riga(const uint32_t *s, uint8_t *d, int n, const uint32_t *s0, const uint8_t *d0);
  extern uint8_t m65_337_indice(uint32_t p);
  m65_337_inizio();
  const uint8_t m65_nero = m65_ntsc ? m65_337_indice(0) : 0;
  if (fb_buf != NULL) {
    for (y = 0; y < righe; y++) {
      const int ys = y - m65_dy;
      uint8_t *d = fb_buf + y * fb_pitch;
      if (ys < 0 || ys >= m65_vis || ys + M65_Y0 >= h) {
        memset(d, m65_nero, (size_t)colonne);
        continue;
      }
      const uint32_t *s = (const uint32_t *)((const uint8_t *)pixels + (ys + M65_Y0) * pitch) + M65_X0;
      if (m65_osd == NULL || m65_ow <= 0 || m65_oh <= 0) {

        m65_337_riga(s, d, colonne, ys > 0 ? (const uint32_t *)((const uint8_t *)s - pitch) : NULL, ys > 0 ? d - fb_pitch : NULL);
      } else {
        const uint32_t *o = m65_osd + (ys * m65_oh / m65_vis) * m65_ow;
        for (x = 0; x < colonne; x++) {
          uint32_t p = s[x];
          const uint32_t q = o[x * m65_ow / colonne];
          const uint32_t a = ((q >> 24) * (uint32_t)m65_oa) / 255U;
          if (a != 0) {
            const uint32_t r = (((p >> 16) & 0xFF) * (255U - a) + ((q >> 16) & 0xFF) * a) / 255U;
            const uint32_t g = (((p >> 8) & 0xFF) * (255U - a) + ((q >> 8) & 0xFF) * a) / 255U;
            const uint32_t b = ((p & 0xFF) * (255U - a) + (q & 0xFF) * a) / 255U;
            p = (r << 16) | (g << 8) | b;
          }
          d[x] = m65_337_indice(p);
        }
      }
    }
  }










































































  m65_337_fine();
  m65_copia_us += circle_get_ticks() - m65_t0;
  m65_quadri++;
  m65_327b_tick();
  m65_326a_tick();
  m65_326b_tick();
  {
    extern void bmc_m65_405_quadro(void);
    bmc_m65_512_quadro();
    bmc_m65_405_quadro();
  }
  m65_326c_tick();
  m65_328_tick();
  m65_332_tick();
  {
    extern void bmc_m65_334_quadro(const uint32_t *pixels, int pitch, int w, int h);
    bmc_m65_334_quadro(pixels, pitch, w, h);
  }
  {
    extern void m65_338_tick(void);
    m65_338_tick();
  }
  {
    extern void bmc_m65_340_tick(void);
    bmc_m65_340_tick();
  }
  m65_357_tick();
  {

    extern int bmc_m65_335_configure_valida(void);
    extern int bmc_m65_335_immagine;
    static int m65_335_visto = 0, m65_335_tenuto = 0;
    if (!m65_335_visto && bmc_m65_335_immagine) {
      const int v = bmc_m65_335_configure_valida();
      if (v < 0) {
        if (!m65_onboarding_fatto) {
          m65_onboarding_fatto = 1;
          m65_335_tenuto = 1;
        }
      } else {
        m65_335_visto = 1;
        if (v == 1) {
          m65_onboarding_fatto = 1;
          printf("[M65] SD: il Configure c'e' gia' (SD.IMG): niente onboarding, niente RETURN automatici\n");
        } else if (m65_335_tenuto) {
          m65_onboarding_fatto = 0;
        }
      }
    }
  }

  if (m65_return_giu) {
    if (m65_quadri - m65_return_quadro >= 5) {
      bmc_m65_tasto(M65_SCANCODE_RETURN, 0);
      m65_return_giu = 0;
    }
  } else if (!m65_onboarding_fatto && m65_return_premuti < 30 && m65_quadri % 100 == 0) {
    bmc_m65_tasto(M65_SCANCODE_RETURN, 1);
    m65_return_giu = 1;
    m65_return_quadro = m65_quadri;
    m65_return_premuti++;
    if (m65_return_premuti == 1) {
      m65_registro("l'onboarding: il kernel di prova preme RETURN ogni 2 secondi");
    }
  }


  {

    const unsigned long m65_s0 = circle_get_ticks();
    unsigned long m65_s1, m65_s2;
    bmc_m65_suono(ui_warp);
    m65_s1 = circle_get_ticks();
    circle_yield();
    m65_s2 = circle_get_ticks();
    m65_511_tick();
    videoFrameCallback(NULL);
    m65_suono_us += m65_s1 - m65_s0;
    m65_cedi_us += m65_s2 - m65_s1;
    m65_video_us += circle_get_ticks() - m65_s2;
  }
  {
    const unsigned long ora = circle_get_ticks();

    if (ora - m65_ultima_sincronia_us >= 2000000UL) {
      bmc_sincronizza_file_scritti();
      bmc_m65_865_riversa(0);
      m65_ultima_sincronia_us = ora;
    }
    if (m65_inizio_us == 0) {
      char riga[160];
      time_t adesso = bmc_m65_time(NULL);
      struct tm *t = gmtime(&adesso);
      char quando[40];
      m65_inizio_us = ora;
      m65_ultimo_registro_us = ora;
      snprintf(riga, sizeof riga, "il primo fotogramma di Xemu (%dx%d)", w, h);
      m65_registro(riga);
      if (t == NULL || strftime(quando, sizeof quando, "%d-%m-%Y %H:%M:%S", t) == 0) {
        snprintf(quando, sizeof quando, "?");
      }
      snprintf(riga, sizeof riga, "l'ora del MEGA65: %s", quando);
      m65_registro(riga);
    } else if (ora - m65_ultimo_registro_us >= 10000000UL) {
      char riga[220];
      const unsigned long dt = ora - m65_ultimo_registro_us;




      snprintf(riga, sizeof riga, "%5lu s  %lu quadri  %u.%u fps  velocita %u%%  warp %d  suono %lu Hz costo %lu permille picco %d"
               "  core2 %lu permille vuoti %lu coda %d passo %d",
               (ora - m65_inizio_us) / 1000000UL, m65_quadri, raspi_meter_fps_x10 / 10, raspi_meter_fps_x10 % 10,
               raspi_meter_speed_pct, ui_warp,
               (unsigned long)((unsigned long long)(bmc_m65_audio_resi - m65_audio_resi_prima) * 1000000ULL / dt),
               (unsigned long)((unsigned long long)(bmc_m65_audio_us - m65_audio_us_prima) * 1000ULL / dt),
               bmc_m65_audio_picco,
               (unsigned long)((unsigned long long)(bmc_m65_audio_us2 - m65_audio_us2_prima) * 1000ULL / dt),
               bmc_m65_audio_vuoti - m65_audio_vuoti_prima, bmc_m65_audio_coda, bmc_m65_audio_passo);
      m65_registro(riga);
      {


        char riga2[280];
        unsigned long core, i;
#define M65_PM(x) ((unsigned long)((unsigned long long)(x) * 1000ULL / dt))
        __asm__ volatile("mrs %0, mpidr_el1" : "=r"(core));
        core &= 3;
        snprintf(riga2, sizeof riga2, "      tempi del core %lu (permille): emula %lu, lucchetti %lu (%lu volte), SDL_Delay %lu;"
                 " copia %lu; suono %lu, uscita %lu; cedi %lu; video %lu, freno %lu; lucchetti del core 2 %lu (%lu volte)",
                 core, M65_PM(m65_emula_us - m65_p_emula), M65_PM(bmc_m65_lucchetto_us[core] - m65_p_lucc[core]),
                 bmc_m65_lucchetto_volte[core] - m65_p_luccv[core], M65_PM(bmc_m65_ritardo_us - m65_p_ritardo),
                 M65_PM(m65_copia_us - m65_p_copia), M65_PM(m65_suono_us - m65_p_suono), M65_PM(bmc_m65_uscita_us - m65_p_uscita),
                 M65_PM(m65_cedi_us - m65_p_cedi), M65_PM(m65_video_us - m65_p_video), M65_PM(m65_freno_us - m65_p_freno),
                 M65_PM(bmc_m65_lucchetto_us[2] - m65_p_lucc[2]), bmc_m65_lucchetto_volte[2] - m65_p_luccv[2]);
#undef M65_PM
        m65_registro(riga2);
        m65_p_emula = m65_emula_us; m65_p_copia = m65_copia_us; m65_p_suono = m65_suono_us; m65_p_cedi = m65_cedi_us;
        m65_p_video = m65_video_us; m65_p_freno = m65_freno_us; m65_p_ritardo = bmc_m65_ritardo_us;
        m65_p_uscita = bmc_m65_uscita_us;
        for (i = 0; i < 4; i++) {
          m65_p_lucc[i] = bmc_m65_lucchetto_us[i];
          m65_p_luccv[i] = bmc_m65_lucchetto_volte[i];
        }
      }
      m65_audio_resi_prima = bmc_m65_audio_resi;
      m65_audio_us_prima = bmc_m65_audio_us;
      m65_audio_us2_prima = bmc_m65_audio_us2;
      m65_audio_vuoti_prima = bmc_m65_audio_vuoti;
      bmc_m65_audio_picco = 0;
      m65_ultimo_registro_us = ora;
    }
  }
  m65_fine_us = circle_get_ticks();
}






static int m65_326b_attacca(int unit, const char *filename) {
  if (bmc_m65_iec_attacca(unit, filename) != 0) {
    return 1;
  }
  bmc_m65_iec_linee_del_mega65();
  bmc_m65_drive_suono_modello(unit - 8, bmc_m65_iec_tipo(unit) == 1581);
  return 0;
}




static void m65_326b_tick(void) {
  static int traccia[2] = { -1, -1 }, settore[2] = { -1, -1 }, fermo[2] = { 0, 0 };
  int n;

















  for (n = 0; n < 2; n++) {
    const int unit = 10 + n, d = 2 + n;
    const unsigned pos = bmc_m65_iec_testa(unit);
    if (pos == 0xFFFFu) {
      if (traccia[n] >= 0) {
        bmc_m65_drive_suono_motore(d, 0);
      }
      traccia[n] = settore[n] = -1;
      continue;
    }
    {
      const int t = (int)((pos >> 8) & 0x7F), s = (int)(pos & 0x7F);
      const int mille581 = bmc_m65_iec_tipo(unit) == 1581;
      if (traccia[n] >= 0 && t != traccia[n]) {
        const int dir = t > traccia[n] ? 1 : -1;
        int passo = mille581 ? traccia[n] : traccia[n] * 2, arrivo = mille581 ? t : t * 2;
        while (passo != arrivo) {
          passo += dir;
          bmc_m65_drive_suono_testa(d, passo, dir);
        }
      }
      if (settore[n] >= 0 && s != settore[n]) {
        bmc_m65_drive_suono_motore(d, 1);
        fermo[n] = 0;
      } else if (++fermo[n] >= 25) {
        bmc_m65_drive_suono_motore(d, 0);
        if (fermo[n] == 25) {
          bmc_m65_iec_scrivi(unit);
        }
      }
      traccia[n] = t;
      settore[n] = s;
    }
  }
}

static int m65_attacca(int unit, const char *filename) {
  char riga[300];

  const int r = (unit >= 10) ? m65_326b_attacca(unit, filename) : bmc_m65_monta(unit, filename);
  snprintf(riga, sizeof riga, "D81 sull'unita' %d: %s (%s)", unit, filename ? filename : "", r == 0 ? "montato" : "NON montato");
  m65_registro(riga);
  if (r != 0) {
    return -1;
  }
  snprintf(disco_p4[unit - 8], MAX_STR_VAL_LEN, "%s", filename);
  if (unit == 8) {
    snprintf(disco_nell_otto, MAX_STR_VAL_LEN, "%s", filename);
  } else if (unit == 9) {
    snprintf(disco_nella_nove, MAX_STR_VAL_LEN, "%s", filename);
  }
  return 0;
}

static void m65_stacca(int unit) {
  if (unit < 8 || unit > 11) {
    return;
  }
  if (unit >= 10) {
    bmc_m65_iec_stacca(unit);
  } else {
    bmc_m65_smonta(unit);
  }
  disco_p4[unit - 8][0] = '\0';
  if (unit == 8) {
    disco_nell_otto[0] = '\0';
  } else if (unit == 9) {
    disco_nella_nove[0] = '\0';
  }
}

static int m65_autostart(const char *filename) {
  const char *punto = filename ? strrchr(filename, '.') : NULL;
  char riga[300];
  if (filename == NULL || filename[0] == '\0') {
    return -1;
  }


  if (punto != NULL && strcasecmp(punto, ".crt") == 0) {
    extern int bmc_m65_338_attacca(const char *file);
    const int r = m65_338_tipo(filename) > 0 ? bmc_m65_338_attacca(filename) : -1;
    if (r < 0) {
      overlay_avviso("NOT A MEGA65 CARTRIDGE");
      return -1;
    }
    overlay_avviso(r > 0 ? "CARTRIDGE ATTACHED: RESET" : "CARTRIDGE: NO M65 AUTOSTART");
    return 0;
  }
  if (punto == NULL || (strcasecmp(punto, ".prg") != 0 && strcasecmp(punto, ".d81") != 0 && strcasecmp(punto, ".d64") != 0 &&
                        strcasecmp(punto, ".d65") != 0)) {
    overlay_avviso("NOT A PRG OR DISK IMAGE");
    return -1;
  }
  if (punto != NULL && (strcasecmp(punto, ".d81") == 0 || strcasecmp(punto, ".d64") == 0)) {
    return m65_377_avvia(filename, 0);
  }
  if (punto != NULL && (strcasecmp(punto, ".d81") == 0 || strcasecmp(punto, ".d64") == 0 || strcasecmp(punto, ".d65") == 0)) {
    m65_512_autostart();
    if (m65_attacca(8, filename) != 0) {
      return -1;
    }
    bmc_m65_avvia_disco();
    snprintf(riga, sizeof riga, "autostart: %s sull'8, reset e run\"*\"", filename);
  } else {
    bmc_m65_avvia_prg(filename);
    snprintf(riga, sizeof riga, "autostart: reset e %s iniettato da Xemu", filename);
  }
  m65_registro(riga);
  return 0;
}


static struct menu_item m65_cartella_nascosta;
static struct menu_item *m65_nascosta(void) {
  m65_cartella_nascosta.type = FOLDER;
  return &m65_cartella_nascosta;
}


static int m65_dispositivo(int porta) {
  int j;
  for (j = 0; j < MAX_JOY_PORTS; j++) {
    if (joydevs[j].port == porta) {
      return joydevs[j].device;
    }
  }
  return JOYDEV_NONE;
}
static void m65_joystick_a_xemu(void) {
  int p;
  for (p = 0; p < 2; p++) {
    const int v = joy_latch_value[p], paddle = m65_dispositivo(p + 1) == JOYDEV_SPINNER;
    bmc_m65_joystick(p + 1, !paddle ? v : (v & 0x10) ? 0x04 : 0);
    bmc_m65_paddle(p + 1, paddle ? (v >> 5) & 0xFF : 0xFF);
  }
  menu_porte_della_macchina(bmc_m65_porte_scambiate());
}




static void m65_797_scegli(int tipo) {
  m65_797_tipo = tipo != M65_MOUSE_TYPE_AMIGA_1351 && (tipo < 0 || tipo >= BMX_MOUSE_TYPE_NUM || tipo == BMX_MOUSE_TYPE_SMART) ? BMX_MOUSE_TYPE_DEFAULT : tipo;
}
int m65_mouse_dove(int *tipo) {
  int p;
  for (p = 1; p <= 2; p++) {
    const int d = m65_dispositivo(p);
    if (d == JOYDEV_MOUSE || d == JOYDEV_MOUSE_MICROMYS) {
      *tipo = d == JOYDEV_MOUSE_MICROMYS ? BMX_MOUSE_TYPE_MICROMYS : m65_797_tipo;
      return p;
    }
  }
  return 0;
}
void emu_mouse_move(int x, int y) { bmc_m65_mouse_mosso(x, y); }
void emu_mouse_button_left(int pressed) { bmc_m65_mouse_tasto(0x10, pressed); }
void emu_mouse_button_right(int pressed) { bmc_m65_mouse_tasto(0x01, pressed); }
void emu_mouse_button_middle(int pressed) { bmc_m65_mouse_tasto(0x02, pressed); }
void emu_mouse_wheel_up(int pressed) { if (pressed) bmc_m65_mouse_rotella(1); }
void emu_mouse_wheel_down(int pressed) { if (pressed) bmc_m65_mouse_rotella(-1); }
void m65_mouse_sensibilita(int percento) {
  m65_778_sens = percento < 10 ? 10 : percento > 200 ? 200 : percento;
  bmc_m65_mouse_sensibilita(m65_778_sens);
}









static const int m65_327b_sc[3] = { 230, 77, 226 };
static const char *m65_327b_nomi[3] = { "Reset holding ALT (Utility Menu)", "Reset holding RUN/STOP (Monitor)",
                                        "Reset holding MEGA (GO64)" };
static int m65_327b_chiesto = -1;
static int m65_327b_tenuto = -1;
static unsigned long m65_327b_da = 0;

static void m65_327b_voci(struct menu_item *parent) {
  int i;
  for (i = 1; i < 3; i++) {
    ui_menu_add_button(MENU_M65_RESET_ALT + i, parent, (char *)m65_327b_nomi[i]);
  }
}

static void m65_327b_reset(int quale) {
  if (quale >= 0 && quale <= 2) {
    m65_327b_chiesto = quale;
  }
}









































static void m65_327b_tick(void) {



















  if (m65_327b_chiesto >= 0) {
    const int q = m65_327b_chiesto;
    m65_327b_chiesto = -1;
    m65_alza_i_tasti();
    m65_327_manda(m65_327b_sc[q], 1);
    m65_327b_tenuto = q;
    m65_327b_da = m65_quadri;
    bmc_m65_reset(0);
    printf("[M65] %s: hard reset col tasto giu'\n", m65_327b_nomi[q]);
  } else if (m65_327b_tenuto >= 0 && m65_quadri - m65_327b_da >= 150) {
    m65_327_manda(m65_327b_sc[m65_327b_tenuto], 0);
    printf("[M65] %s: tasto su dopo %lu fotogrammi\n", m65_327b_nomi[m65_327b_tenuto], m65_quadri - m65_327b_da);
    m65_327b_tenuto = -1;
  }
}

static void m65_avvia(void) {
  static char *argv_x[24];
  int n = 0, rom;
  char riga[200];
  mkdir("/MEGA65", 0777);
  mkdir("/MEGA65/SD", 0777);
  rom = m65_665_rom();
  if (rom == 0 && !m65_rom_open) {
    overlay_avviso("BAD MEGA65.ROM: OPEN ROMS");
  }
  rom = rom == 1;
  snprintf(riga, sizeof riga, "=== KERNEL DI PROVA DEL MEGA65 (Xemu dentro BMC64-NG), Pi %d, ROM %s",
           RASPPI, (rom && !m65_rom_open) ? m65_805_rom :
           (m65_rom_open ? "Open ROMs (scelte nel menu, m65_rom=1)" : "Open ROMs (MEGA65.ROM MANCA O NON E' DI 128 KB)"));
  m65_registro(riga);
  argv_x[n++] = "xmega65";
  if (rom && !m65_rom_open) {
    argv_x[n++] = "-rom";
    argv_x[n++] = (char *)m65_805_rom;
  } else {


    argv_x[n++] = "-useinitrom";
  }
  {
    extern int bmc_m65_335_prepara(void);
    if (bmc_m65_335_prepara()) {
      argv_x[n++] = "-sdimg";
      argv_x[n++] = "/MEGA65/SD.IMG";
    } else {
      argv_x[n++] = "-virtsd";
      argv_x[n++] = "-sdimg";
      argv_x[n++] = "/MEGA65/SD";
    }
  }
  argv_x[n++] = "-besure";

  argv_x[n++] = "-sleepless";
  argv_x[n++] = "-skipunhandledmem";
  argv_x[n++] = "-allowfreezer";
  argv_x[n++] = "-matrixdisable";

  argv_x[n++] = "-model";
  argv_x[n++] = (m65_scheda == 3) ? "3" : "6";
  snprintf(riga, sizeof riga, "la scheda madre: MEGA65 R%d (Machine > Mainboard, m65_board)", m65_scheda);
  m65_registro(riga);
  {

    FILE *h = fopen("/MEGA65/HICKUP.M65", "rb");
    if (h != NULL) {
      fclose(h);
      argv_x[n++] = "-hickup";
      argv_x[n++] = "/MEGA65/HICKUP.M65";
      m65_registro("l'hypervisor: /MEGA65/HICKUP.M65 (il tuo, al posto di quello di Xemu)");
    } else {
      m65_registro("l'hypervisor: quello di Xemu (MEGA65 0.97)");
    }
  }
  {

    const int m65_ntsc_voce = is_ntsc() ? 1 : 0;
    argv_x[n++] = "-videostd";
    argv_x[n++] = m65_ntsc_voce ? "1" : "0";
    snprintf(riga, sizeof riga, "lo standard video: %s (la voce dello Switch, machine_timing; Xemu -videostd %d)", m65_ntsc_voce ? "NTSC" : "PAL",
             m65_ntsc_voce);
    m65_registro(riga);
  }
  argv_x[n] = NULL;
  xemu_mega65_main(n, argv_x);
  m65_registro("Xemu e' uscito");
  for (;;) {
    circle_yield();
  }
}






static void m65_voce_rom(struct menu_item *parent) {
  m65_rom_item = ui_menu_add_multiple_choice(MENU_M65_ROM, parent, "ROM");
  m65_rom_item->num_choices = 2;
  m65_rom_item->value = m65_rom_open;
  strcpy(m65_rom_item->choices[0], "MEGA65.ROM");
  strcpy(m65_rom_item->choices[1], "Open ROMs");
  m65_rom_item->on_value_changed = menu_value_changed;
}

static void m65_rom_cambiata(struct menu_item *item) {
  const int com_e = m65_665_rom();
  const int c_e = (com_e == 1);
  char riga[120];

  m65_rom_open = item->value ? 1 : 0;
  if (!m65_rom_open && !c_e) {
    overlay_avviso(com_e < 0 ? "NO MEGA65.ROM: OPEN ROMS" : "BAD MEGA65.ROM: OPEN ROMS");
    bmc_m65_rom(1);
  } else {
    overlay_avviso(m65_rom_open ? "ROM: OPEN ROMS, RESET" : "ROM: MEGA65.ROM, RESET");
    bmc_m65_rom(m65_rom_open);
  }
  m65_alza_i_tasti();
  snprintf(riga, sizeof riga, "ROM dal menu: %s%s", m65_rom_open ? "Open ROMs" : c_e ? m65_805_rom : "/MEGA65/MEGA65.ROM",
           (!m65_rom_open && !c_e) ? " (MANCA: Open ROMs)" : "");
  m65_registro(riga);
}

















extern int bmc_m65_405_attivo(void);























#define m65_465_attivo bmc_m65_405_attivo

static void m65_344_barra(void) {





  extern int bmc_m65_436_unita(int d);
  static int acceso_prima = -1;
  static int colori_prima[4] = { -1, -1, -1, -1 };
  static int traccia_prima[4] = { -1, -1, -1, -1 };
  static int spia_prima[4] = { -1, -1, -1, -1 };
  static int posto_prima[2] = { -1, -1 };
  static char nome_prima[2][64] = { "\001", "\001" };
  int colori[4] = { 0, 0, 0, 0 };
  int numero[2], di_xemu[2], xum[2];
  int acceso, u, cambiati = 0;

  for (u = 0; u < 2; u++) {
    int posto;
    colori[u] = EMUX_LED_ROSSO_SX | EMUX_DRIVE_LED2 | EMUX_LED_BARRA;
    numero[u] = bmc_m65_436_unita(u);
    di_xemu[u] = bmc_m65_512_altro(u);
    xum[u] = di_xemu[u] == 1 && m65_465_attivo();
    overlay_drive_numero(u, numero[u]);
    overlay_drive_xum(u, xum[u]);
    posto = numero[u] | (di_xemu[u] << 8) | (xum[u] << 9);
    cambiati |= posto != posto_prima[u];
    posto_prima[u] = posto;
  }
  acceso = 1 | (numero[1] != numero[0] ? 2 : 0);
  for (u = 2; u < 4; u++) {
    const int tipo = (8 + u == numero[0] || 8 + u == numero[1]) ? 0 : bmc_m65_iec_tipo(8 + u);
    if (tipo) {
      acceso |= 1 << u;
      if (tipo == 1581) {
        colori[u] = EMUX_LED_ROSSO_SX | EMUX_DRIVE_LED2 | EMUX_LED_BARRA;
      }
    }
  }
  for (u = 0; u < 4; u++) {
    cambiati |= colori_prima[u] != colori[u];
  }
  if (acceso_prima != acceso || cambiati) {
    acceso_prima = acceso;
    for (u = 0; u < 4; u++) {
      colori_prima[u] = colori[u];
      traccia_prima[u] = -1;
      spia_prima[u] = -1;
    }
    nome_prima[0][0] = nome_prima[1][0] = '\001';
    emux_enable_drive_status(acceso, colori);



  }
  bmc_m65_344_tick();
  for (u = 0; u < 2; u++) {
    const char *n = bmc_m65_344_nome(di_xemu[u]);
    const int t = bmc_m65_344_traccia(u);
    const int s = bmc_m65_344_spia(u);
    if (xum[u] || !(acceso & (1 << u))) {
      continue;
    }
    if (strncmp(n, nome_prima[u], sizeof nome_prima[u] - 1) != 0) {
      strncpy(nome_prima[u], n, sizeof nome_prima[u] - 1);
      nome_prima[u][sizeof nome_prima[u] - 1] = '\0';
      emux_display_drive_image(u, (char *)n);



    }
    if (t != traccia_prima[u]) {
      traccia_prima[u] = t;
      emux_display_drive_track(u, t * 2);



    }
    if (s != spia_prima[u]) {
      spia_prima[u] = s;
      emux_display_drive_led(u, (s & 1) ? 1000 : 0, (s & 2) ? 1000 : 0);



    }
  }
  for (u = 2; u < 4; u++) {
    unsigned p;
    int b;
    if (!(acceso & (1 << u))) {
      continue;
    }
    p = bmc_m65_iec_testa(8 + u);
    if (p != 0xFFFFu) {
      const int t = (int)((p >> 8) & 0x7Fu);
      if (t != traccia_prima[u]) {
        traccia_prima[u] = t;
        emux_display_drive_track(u, t * 2);
      }
    }
    b = bmc_m65_iec_led(8 + u);
    if (b != spia_prima[u]) {
      spia_prima[u] = b;
      if (colori[u] & EMUX_DRIVE_LED2) {
        emux_display_drive_led(u, (b & 1) ? 1000 : 0, (b & 2) ? 1000 : 0);
      } else {
        emux_display_drive_led(u, b ? 1000 : 0, 0);
      }
    }
  }







}

static void m65_332_tick(void) {








}














static void m65_voce_scheda(struct menu_item *parent) {
  m65_scheda_item = ui_menu_add_multiple_choice(MENU_M65_SCHEDA, parent, "Mainboard");
  m65_scheda_item->num_choices = 2;
  m65_scheda_item->value = (m65_scheda == 3) ? 0 : 1;
  strcpy(m65_scheda_item->choices[0], "R3");
  strcpy(m65_scheda_item->choices[1], "R6");
  m65_scheda_item->on_value_changed = menu_value_changed;
}

static void m65_scheda_cambiata(struct menu_item *item) {
  char riga[120];

  m65_scheda = item->value ? 6 : 3;
  overlay_avviso(m65_scheda == 6 ? "MAINBOARD R6, RESET" : "MAINBOARD R3, RESET");
  bmc_m65_scheda(m65_scheda, 1);
  m65_alza_i_tasti();
  snprintf(riga, sizeof riga, "la scheda madre dal menu: MEGA65 R%d", m65_scheda);
  m65_registro(riga);
}

static void m65_328_tick(void) {
  bmc_m65_scheda_tick();



































}













#include "opencbm_xum1541.h"
extern int bmc_m65_xum_metti(int unita, int acceso);
extern int bmc_m65_xum_acceso(int unita);
extern int bmc_m65_xum_quanti(void);

extern void bmc_m65_435_aspetta(void);
extern int bmc_m65_435_occupata(void);
extern void bmc_m65_435_log_versa(void);
extern unsigned long bmc_m65_xum_chiamate, bmc_m65_xum_letti, bmc_m65_xum_scritti;
void overlay_avviso(const char *testo);




#define M65_RIPROVE_REALE 30
static int m65_reale_voluto[4];
static int m65_reale_tentativi[4];
static int m65_reale_giri;

int emux_real_drive_available(void) {




  return raspi_opencbm_available();

}



static void m65_unita_vere_al_driver(void) {
  unsigned int maschera = 0;
  int u;

  for (u = 0; u < 4; u++) {
    if (m65_reale_voluto[u]) {
      maschera |= 1u << (u + 8);
    }
  }
  bmc_m65_435_aspetta(); raspi_opencbm_unita_vere(maschera);
}

void emux_set_real_drive(int unit) {
  if (unit < 8 || unit > 11) {
    return;
  }
  m65_reale_voluto[unit - 8] = 1;
  m65_unita_vere_al_driver();
  if (bmc_m65_xum_metti(unit, 1) == 0) {
    m65_reale_tentativi[unit - 8] = 0;
    bmc_m65_iec_linee_del_mega65();
  } else {
    m65_reale_tentativi[unit - 8]++;
  }
}

void emux_want_real_drive(int unit) {
  if (unit < 8 || unit > 11) {
    return;
  }
  m65_reale_voluto[unit - 8] = 1;
  m65_reale_tentativi[unit - 8] = 0;
  m65_unita_vere_al_driver();
  if (emux_real_drive_available()) {
    emux_set_real_drive(unit);
  }
}

void emux_leave_real_drive(int unit) {
  if (unit < 8 || unit > 11) {
    return;
  }
  if (!m65_reale_voluto[unit - 8] && !bmc_m65_xum_acceso(unit)) {
    return;
  }
  m65_reale_voluto[unit - 8] = 0;
  m65_reale_tentativi[unit - 8] = 0;
  m65_unita_vere_al_driver();
  bmc_m65_xum_metti(unit, 0);
}

int emux_is_real_drive(int unit) {
  if (unit < 8 || unit > 11) {
    return 0;
  }
  return (m65_reale_voluto[unit - 8] || bmc_m65_xum_acceso(unit)) ? 1 : 0;
}



void emux_real_drive_tick(void) {
  int u;
  int lavoro = 0;

  for (u = 0; u < 4; u++) {
    if (m65_reale_voluto[u] && !bmc_m65_xum_acceso(u + 8) && m65_reale_tentativi[u] < M65_RIPROVE_REALE) {
      lavoro = 1;
    }
  }
  if (!lavoro) {
    return;
  }
  if (++m65_reale_giri < 50) {
    return;
  }
  m65_reale_giri = 0;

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
        if (!m65_reale_voluto[u] || bmc_m65_xum_acceso(u + 8)) {
          continue;
        }
        emux_leave_real_drive(u + 8);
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
    if (!m65_reale_voluto[u] || m65_reale_tentativi[u] >= M65_RIPROVE_REALE) {
      continue;
    }
    if (bmc_m65_xum_acceso(u + 8)) {
      m65_reale_tentativi[u] = 0;
      continue;
    }
    emux_set_real_drive(u + 8);
    emux_refresh_drive_items(u + 8);
  }
}

void emux_set_real_drive_log(int acceso) { bmc_m65_435_aspetta(); raspi_opencbm_set_log(acceso); }
int emux_real_drive_counters(int *v, int n) { bmc_m65_435_aspetta(); return raspi_opencbm_conti(v, n); }
void emux_real_drive_reset_counters(void) { bmc_m65_435_aspetta(); raspi_opencbm_azzera_conti(); }
int emux_real_drive_measure(int *v, int n) { bmc_m65_435_aspetta(); return raspi_opencbm_misura(v, n); }
void emux_set_real_drive_veloce(int acceso) { bmc_m65_435_aspetta(); raspi_opencbm_set_veloce(acceso); }
void emux_set_real_drive_commodore(int si) { bmc_m65_435_aspetta(); raspi_opencbm_set_commodore(si); }
int emux_get_real_drive_commodore(void) { return raspi_opencbm_get_commodore(); }
void emux_real_drive_molla(void) { bmc_m65_435_aspetta(); raspi_opencbm_molla(); }
void emux_set_real_drive_respiro(int us) { bmc_m65_435_aspetta(); raspi_opencbm_set_respiro(us); }

int emux_real_drive_recover(int unit, int *v, int n) {
  m65_unita_vere_al_driver();
  bmc_m65_435_aspetta(); 
  return raspi_opencbm_rimetti_in_piedi(unit, v, n);
}

int emux_real_drive_unit_result(int unit, int *stato, int *tipo) {
  return raspi_opencbm_esito_unita(unit, stato, tipo);
}

int emux_real_drive_turbo(int unit, char *nome, int nome_max, char *dove, int dove_max, int *v, int n) {
  bmc_m65_435_aspetta(); 
  return raspi_opencbm_turbo_prova(unit, nome, nome_max, dove, dove_max, v, n);
}






#define M65_DIR_SETTORI_MAX 64
static const char *const m65_cbmdos_ft[] = { "DEL", "SEQ", "PRG", "USR", "REL", "CBM", "DIR", "???" };


static const char *m65_dir_nome(const unsigned char *name) {
  static char print_name[16 + 3];
  char encountered_a0 = 0;
  int i;

  memset(print_name, 0x20, sizeof(print_name) - 1);
  print_name[sizeof(print_name) - 1] = 0;
  print_name[0] = '\"';
  for (i = 0; i < 16; i++) {
    if (name[i] == 0) {
      print_name[i + 1] = '?';
    } else if (name[i] == 0xa0) {
      encountered_a0++;
      if (encountered_a0 == 1) {
        print_name[i + 1] = '\"';
      } else {
        print_name[i + 1] = 0x20;
      }
    } else {
      print_name[i + 1] = (char)name[i];
    }
  }
  if (!encountered_a0) {
    print_name[i + 1] = '\"';
  }
  return print_name;
}


static int m65_dir_dai_settori(int formato, char *stato, int stato_max, int *fermato,
                               void (*riga)(int tipo, unsigned int numero, const char *testo, void *ctx), void *ctx) {
  unsigned char h[256], b1[256], b2[256], buf[256];
  unsigned char visti_t[M65_DIR_SETTORI_MAX], visti_s[M65_DIR_SETTORI_MAX];
  unsigned char nome[17], id[6];
  char testo[80];
  unsigned int numero = 0;
  int t, s, k, j, visti = 0, liberi = 0, codice;
  const int dir_t = formato == RASPI_DIR_1581 ? 40 : 18;

  *fermato = 0;
  if (raspi_opencbm_dir_settore(dir_t, 0, h, stato, stato_max) != 0) {
    return -4;
  }
  if (formato == RASPI_DIR_1581 &&
      (raspi_opencbm_dir_settore(40, 1, b1, stato, stato_max) != 0 ||
       raspi_opencbm_dir_settore(40, 2, b2, stato, stato_max) != 0)) {
    return -4;
  }
  if (formato == RASPI_DIR_1581) {
    memcpy(nome, h + 4, 16);
    memcpy(id, h + 22, 5);
    for (t = 1; t < 40; t++) {
      liberi += b1[16 + 6 * (t - 1)];
    }
    for (t = 41; t <= 80; t++) {
      liberi += b2[16 + 6 * (t - 41)];
    }
  } else {
    memcpy(nome, h + 144, 16);
    memcpy(id, h + 162, 5);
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
  nome[16] = 0;
  id[5] = 0;
  snprintf(testo, sizeof testo, "%d \"%s\" %s", 0, (const char *)nome, (const char *)id);
  riga(0, 0, testo, ctx);

  t = dir_t;
  s = formato == RASPI_DIR_1581 ? 3 : 1;
  while (visti < M65_DIR_SETTORI_MAX) {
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
    codice = raspi_opencbm_dir_settore(t, s, buf, stato, stato_max);
    if (codice != 0) {
      *fermato = codice;
      break;
    }
    for (j = 0; j < 8; j++) {
      const unsigned char *p = buf + 32 * j;
      if (p[2] != 0) {
        char tipo[8];
        snprintf(tipo, sizeof tipo, "%c%s%c", (p[2] & 0x80) ? ' ' : '*', m65_cbmdos_ft[p[2] & 0x07],
                 (p[2] & 0x40) ? '<' : ' ');
        snprintf(testo, sizeof testo, "%-4u %s%s", (unsigned)((int)p[30] + ((int)p[31] << 8)), m65_dir_nome(p + 5), tipo);
        riga(1, ++numero, testo, ctx);
      }
    }
    if (buf[0] == 0) {
      break;
    }
    t = buf[0];
    s = buf[1];
  }
  snprintf(testo, sizeof testo, "%d BLOCKS FREE.", liberi);
  riga(2, 0, testo, ctx);
  return 0;
}

int emux_real_drive_directory(int unita,
                              void (*riga)(int tipo, unsigned int numero,
                                           const char *testo, void *ctx),
                              void *ctx, char *perche, int perche_max,
                              int *fermato) {
  char stato[48];
  int esito, fermo = 0;
  int formato;
  void (*r)(int, unsigned int, const char *, void *) = riga;

  stato[0] = 0;
  if (perche != NULL && perche_max > 0) {
    perche[0] = 0;
  }
  bmc_m65_435_aspetta(); 
  formato = raspi_opencbm_dir_apri(unita, stato, (int)sizeof(stato));
  if (formato < 0) {
    esito = formato;
  } else {
    if (r == NULL) {
      esito = -4;
    } else {
      esito = m65_dir_dai_settori(formato, stato, (int)sizeof(stato), &fermo, r, ctx);
    }
    raspi_opencbm_dir_chiudi();
  }
  if (perche != NULL && perche_max > 0 && (esito != 0 || fermo)) {
    snprintf(perche, (size_t)perche_max, "%s", stato);
  }
  if (fermato != NULL) {
    *fermato = fermo;
  }
  printf("[XUM] Directory of drive %d on XUM1541: esito %d, fermato %d%s%s\n",
         unita, esito, fermo, stato[0] ? ", " : "", stato);
  return esito;
}


static void m65_326c_voce_modello(struct menu_item *parent, int drive) {
  int id;

  switch (drive) {
    case 8: id = MENU_DRIVE_CHANGE_MODEL_8; break;
    case 9: id = MENU_DRIVE_CHANGE_MODEL_9; break;
    case 10: id = MENU_DRIVE_CHANGE_MODEL_10; break;
    case 11: id = MENU_DRIVE_CHANGE_MODEL_11; break;
    default: return;
  }
  ui_menu_add_button(id, parent, "Change Model...");
}




static void m65_326c_modello(int unit) {
  struct menu_item *root, *item;
  const int reale = emux_is_real_drive(unit);
  const char *emulato = unit <= 9 ? "Internal drive" : "Disk image";
  int larghezza = (int)strlen(emulato);

  if ((int)strlen("Real drive") > larghezza) {
    larghezza = (int)strlen("Real drive");
  }
  larghezza += (int)strlen(" (*)") + 2;
  root = ui_push_menu(larghezza, 2);
  item = ui_menu_add_button(MENU_DRIVE_MODEL_SELECT, root, emulato);
  item->value = -1;
  if (!reale) {
    strcat(item->displayed_value, " (*)");
  }
  item = ui_menu_add_button(MENU_DRIVE_MODEL_REAL, root, "Real drive");
  if (!emux_real_drive_available()) {
    item->disabled = 1;
  } else if (reale) {
    strcat(item->displayed_value, " (*)");
  }
}



static void m65_326c_tick(void) {
  if (bmc_m65_435_occupata()) {
    return;
  }
  bmc_m65_435_log_versa();
  raspi_opencbm_tick();
  emux_real_drive_tick();












}









extern int bmc_m65_338_attacca(const char *file);
extern void bmc_m65_338_stacca(void);
extern const char *bmc_m65_338_nome(void);
void overlay_avviso(const char *testo);
static struct menu_item *m65_338_file_item = NULL;
static int m65_338_su = 0;

static void m65_338_riga(const char *file) {
  const char *base = file != NULL ? strrchr(file, '/') : NULL;
  m65_338_su = file != NULL;
  if (m65_338_file_item == NULL) {
    return;
  }
  base = base != NULL ? base + 1 : (file != NULL ? file : "");
  strncpy(m65_338_file_item->str_value, file != NULL ? file : "", MAX_STR_VAL_LEN - 1);
  m65_338_file_item->str_value[MAX_STR_VAL_LEN - 1] = '\0';
  strncpy(m65_338_file_item->displayed_value, base, MAX_DSP_VAL_LEN - 1);
  m65_338_file_item->displayed_value[MAX_DSP_VAL_LEN - 1] = '\0';
}

void m65_338_voci(struct menu_item *root) {
  struct menu_item *parent = ui_menu_add_folder(root, "Cartridge");
  m65_338_file_item = ui_menu_add_button_with_value(MENU_TEXT, parent, "File:", 0, "", "");
  m65_338_file_item->prefer_str = 1;
  ui_menu_add_button(MENU_PLUS4_ATTACH_CART, parent, "Attach...");
  ui_menu_add_button(MENU_DETACH_CART, parent, "Detach");
  m65_338_riga(bmc_m65_338_nome());
}


static int m65_338_tipo(const char *file) {
  unsigned char t[0x40];
  size_t n;
  int a, crt = 0;
  FILE *f = (file != NULL && file[0] != '\0') ? fopen(file, "rb") : NULL;
  if (f == NULL) {
    return -1;
  }
  n = fread(t, 1, sizeof t, f);
  fclose(f);
  if (n != sizeof t) {
    return -1;
  }
  for (a = 3; a < 7; a++) {
    if (memcmp(t + a, " CARTRIDGE", 10) == 0) {
      crt = 1;
    }
  }
  if (crt) {
    return memcmp(t, "MEGA65", 6) == 0 ? 1 : 0;
  }
  return memcmp(t + 7, "M65", 3) == 0 ? 1 : 0;
}

int m65_338_attacca(int menu_id, char *filename) {
  const int tipo = m65_338_tipo(filename);
  int r = -1;
  printf("[M65CART] la voce %d porta %s: %s\n", menu_id, filename != NULL ? filename : "-",
         tipo > 0 ? "una cartuccia del MEGA65" : (tipo == 0 ? "NON e' una cartuccia del MEGA65" : "il file non si legge"));
  if (tipo > 0) {
    r = bmc_m65_338_attacca(filename);
  }
  if (r < 0) {
    if (ui_enabled) {
      ui_pop_menu();
    }
    ui_error(tipo == 0 ? "Not a MEGA65 cartridge:\nXemu cannot run C64 carts" : "Failed to attach cart image");
    return 1;
  }
  m65_338_riga(filename);
  if (ui_enabled) {
    ui_pop_all_and_toggle();
  }
  overlay_avviso(r > 0 ? "CARTRIDGE ATTACHED: RESET" : "CARTRIDGE: NO M65 AUTOSTART");
  return 0;
}

void m65_338_stacca(void) {
  bmc_m65_338_stacca();
  m65_338_riga(NULL);
  overlay_avviso("CARTRIDGE DETACHED");
}

void m65_338_tick(void) {
  const char *n = bmc_m65_338_nome();
  if ((n != NULL) != m65_338_su) {
    m65_338_riga(n);
    printf("[M65CART] la riga File: segue Xemu: %s\n", n != NULL ? n : "nessuna cartuccia (staccata dal reset dell'Autostart)");
  }
}








static uint16_t m337_tab[65536];
static uint16_t m337_voce[256];
static int m337_usate = 0;
static int m337_piena = 0;
static int m337_nuove = 0;
static unsigned long m337_ripartenze = 0, m337_copiate = 0, m337_fatte = 0, m337_quadri = 0;

void m65_337_azzera(void) {
  int i;
  memset(m337_tab, 0, sizeof m337_tab);
  for (i = 0; i < 256; i++) {
    m337_voce[i] = 0;
    circle_set_palette_fbl(FB_LAYER_VIC, (uint8_t)i, 0);
  }
  circle_update_palette_fbl(FB_LAYER_VIC);
  m337_usate = 0;
  m337_piena = 0;
  m337_nuove = 0;
}

static uint8_t m337_lento(uint16_t k) {
  int i, migliore = 0;
  unsigned dmin = 0xFFFFFFFFU;
  if (m337_usate < 256) {
    i = m337_usate++;
    m337_voce[i] = k;
    m337_tab[k] = (uint16_t)(i + 1);
    circle_set_palette_fbl(FB_LAYER_VIC, (uint8_t)i, k);
    m337_nuove++;
    return (uint8_t)i;
  }
  m337_piena = 1;
  for (i = 0; i < 256; i++) {
    const int dr = (int)(k >> 11) - (int)(m337_voce[i] >> 11);
    const int dg = (int)((k >> 5) & 63) - (int)((m337_voce[i] >> 5) & 63);
    const int db = (int)(k & 31) - (int)(m337_voce[i] & 31);
    const unsigned dd = (unsigned)(4 * dr * dr + dg * dg + 4 * db * db);
    if (dd < dmin) {
      dmin = dd;
      migliore = i;
    }
  }
  m337_tab[k] = (uint16_t)(migliore + 1);
  return (uint8_t)migliore;
}

uint8_t m65_337_indice(uint32_t p) {
  const uint16_t k = (uint16_t)(((p >> 8) & 0xF800) | ((p >> 5) & 0x07E0) | ((p >> 3) & 0x001F));
  const uint16_t v = m337_tab[k];
  return v != 0 ? (uint8_t)(v - 1) : m337_lento(k);
}

static int m337_uguali(const uint32_t *a, const uint32_t *b, int n) {
  int i;
  if (((((uintptr_t)a) | ((uintptr_t)b)) & 7) == 0) {
    const uint64_t *x = (const uint64_t *)a;
    const uint64_t *z = (const uint64_t *)b;
    for (i = 0; i < n / 2; i++) {
      if (x[i] != z[i]) {
        return 0;
      }
    }
    return (n & 1) ? a[n - 1] == b[n - 1] : 1;
  }
  for (i = 0; i < n; i++) {
    if (a[i] != b[i]) {
      return 0;
    }
  }
  return 1;
}

void m65_337_riga(const uint32_t *s, uint8_t *d, int n, const uint32_t *s0, const uint8_t *d0) {
  int x;
  if (s0 != NULL && d0 != NULL && m337_uguali(s, s0, n)) {
    memcpy(d, d0, (size_t)n);
    m337_copiate++;
    return;
  }








  if (n > 0) {
    uint32_t pp = s[0];
    uint8_t ii = m65_337_indice(pp);
    d[0] = ii;
    for (x = 1; x < n; x++) {
      const uint32_t p = s[x];
      if (p != pp) {
        pp = p;
        ii = m65_337_indice(p);
      }
      d[x] = ii;
    }
  }

  m337_fatte++;
}

void m65_337_inizio(void) {
  if (m337_piena) {
    m65_337_azzera();
    m337_ripartenze++;
  }
}

void m65_337_fine(void) {
  if (m337_nuove) {
    circle_update_palette_fbl(FB_LAYER_VIC);
    m337_nuove = 0;
  }
  if (++m337_quadri % 500 == 0) {
    printf("[M65] colori dello strato: %d voci; ripartenze (piu' di 256 colori) %lu; righe convertite %lu, copiate da sopra %lu\n",
           m337_usate, m337_ripartenze, m337_fatte, m337_copiate);
  }
}










static void m65_357_voci(struct menu_item *parent) {
  struct menu_item *v;

  if (m65_357_campionamento == 2 && circle_get_model() < 4) {
    m65_357_campionamento = 0;
    bmc_m65_357_imposta(m65_357_filtro, m65_357_campionamento);
  }
  v = m65_357_filtro_item = ui_menu_add_toggle(MENU_M65_SID_FILTRO, parent, "SID Filter", m65_357_filtro);
  v->on_value_changed = menu_value_changed;
  if (circle_get_model() >= 3) {
    v = m65_357_campionamento_item = ui_menu_add_multiple_choice(MENU_M65_SID_CAMPIONAMENTO, parent, "SID Resampling");
    v->num_choices = 4;
    v->value = m65_357_campionamento;
    strcpy(v->choices[0], "Fast");
    strcpy(v->choices[1], "Interpolation");
    strcpy(v->choices[2], "Resampling");
    strcpy(v->choices[3], "Fast Resampling");
    if (circle_get_model() < 4) {
      v->choice_disabled[2] = 1;
    }
    v->on_value_changed = menu_value_changed;
  }








}

static void m65_357_cambiata(struct menu_item *item) {
  static const char *const camp[4] = {"Fast", "Interpolation", "Resampling", "Fast Resampling"};
  char riga[160];

  if (item->id == MENU_M65_SID_FILTRO) {
    m65_357_filtro = item->value ? 1 : 0;
  } else {
    m65_357_campionamento = (item->value >= 0 && item->value <= 3) ? item->value : 0;
  }
  bmc_m65_357_imposta(m65_357_filtro, m65_357_campionamento);
  snprintf(riga, sizeof riga, "i 4 SID dal menu: SID Filter %s, SID Resampling %s", m65_357_filtro ? "On" : "Off", camp[m65_357_campionamento & 3]);
  m65_registro(riga);
}

static void m65_357_tick(void) {
  static int d63c_prima = -1;
  const int d = bmc_m65_357_d63c() & 0xFF;

  bmc_m65_357_stampe();
  {


    static const char *const camp[4] = {"Fast", "Interpolation", "Resampling", "Fast Resampling"};
    static unsigned visti = 0;
    int c, f, core, tabella;
    unsigned long ms_tabella, ms_sid;
    const unsigned n = bmc_m65_357_ultimo_lavoro(&c, &f, &core, &tabella, &ms_tabella, &ms_sid);
    if (n != visti) {
      char riga[200];
      visti = n;
      if (tabella) {
        snprintf(riga, sizeof riga, "SID: SID Resampling %s, SID Filter %s nei 4 SID (il core %d; la tabella del ricampionamento in "
                 "%lu ms, i 4 SID in %lu ms)", camp[c & 3], f ? "On" : "Off", core, ms_tabella, ms_sid);
      } else {
        snprintf(riga, sizeof riga, "SID: SID Resampling %s, SID Filter %s nei 4 SID (il core %d; nessuna tabella nuova, i 4 SID in "
                 "%lu ms)", camp[c & 3], f ? "On" : "Off", core, ms_sid);
      }
      m65_registro(riga);
    }
  }
  if (d != d63c_prima) {
    char riga[160];
    snprintf(riga, sizeof riga, "SID: $D63C=$%02X, i modelli dei 4 SID ($D400 $D420 $D440 $D460): %s %s %s %s", d,
             (d & 2) ? "8580" : "6581", (d & 8) ? "8580" : "6581", (d & 1) ? "8580" : "6581", (d & 4) ? "8580" : "6581");
    m65_registro(riga);
    d63c_prima = d;
  }










































}


























#define M65_377_D64 1
#define M65_377_D81 2

typedef struct {
  FILE *f;
  int tipo, tracce;
  unsigned char bam[768];
} m65_377_disco_t;

static int m65_377_settori_d64(int traccia) {
  return traccia <= 17 ? 21 : (traccia <= 24 ? 19 : (traccia <= 30 ? 18 : 17));
}


static long m65_377_indice(const m65_377_disco_t *d, int t, int s) {
  long n = 0;
  int k;
  if (t < 1 || t > d->tracce || s < 0) {
    return -1;
  }
  if (d->tipo == M65_377_D81) {
    return s < 40 ? (long)(t - 1) * 40 + s : -1;
  }
  if (s >= m65_377_settori_d64(t)) {
    return -1;
  }
  for (k = 1; k < t; k++) {
    n += m65_377_settori_d64(k);
  }
  return n + s;
}

static int m65_377_settore(const m65_377_disco_t *d, int t, int s, unsigned char *b) {
  const long n = m65_377_indice(d, t, s);
  if (n < 0 || fseek(d->f, n * 256L, SEEK_SET) != 0 || fread(b, 1, 256, d->f) != 256) {
    return -1;
  }
  return 0;
}


static int m65_377_apri(const char *path, m65_377_disco_t *d) {
  const char *punto = path != NULL ? strrchr(path, '.') : NULL;
  long misura;
  d->f = NULL;
  d->tipo = 0;
  d->tracce = 0;
  memset(d->bam, 0, sizeof d->bam);
  if (punto == NULL || (d->f = fopen(path, "rb")) == NULL) {
    return -1;
  }
  if (fseek(d->f, 0, SEEK_END) == 0) {
    misura = ftell(d->f);
    if (strcasecmp(punto, ".d64") == 0) {
      d->tipo = M65_377_D64;
      d->tracce = (misura == 174848L || misura == 175531L) ? 35 :
                  (misura == 196608L || misura == 197376L) ? 40 :
                  (misura == 205312L || misura == 206114L) ? 42 : 0;
    } else if (strcasecmp(punto, ".d81") == 0) {
      d->tipo = M65_377_D81;
      d->tracce = (misura == 819200L || misura == 822400L) ? 80 : 0;
    }
  }
  if (d->tracce > 0 &&
      ((d->tipo == M65_377_D64 && m65_377_settore(d, 18, 0, d->bam) == 0) ||
       (d->tipo == M65_377_D81 && m65_377_settore(d, 40, 0, d->bam) == 0 && m65_377_settore(d, 40, 1, d->bam + 256) == 0 &&
        m65_377_settore(d, 40, 2, d->bam + 512) == 0))) {
    return 0;
  }
  fclose(d->f);
  d->f = NULL;
  return -1;
}



static int m65_377_giro(const m65_377_disco_t *d, int (*posto)(unsigned int n, const unsigned char *p, void *ctx), void *ctx) {
  static unsigned char visto[3200];
  unsigned char b[256];
  int t = d->tipo == M65_377_D81 ? 40 : 18, s = d->tipo == M65_377_D81 ? 3 : 1, j;
  unsigned int n = 0;
  memset(visto, 0, sizeof visto);
  for (;;) {
    const long i = m65_377_indice(d, t, s);
    if (i < 0 || i >= (long)sizeof visto || m65_377_settore(d, t, s, b) != 0 || visto[i]) {
      break;
    }
    visto[i] = 1;
    for (j = 0; j < 8; j++) {
      const unsigned char *p = b + 32 * j;
      if (p[2] != 0) {
        n++;
        if (posto(n, p, ctx)) {
          return (int)n;
        }
      }
    }
    if (b[0] == 0) {
      break;
    }
    t = b[0];
    s = b[1];
  }
  return (int)n;
}


static void m65_377_riga_file(const unsigned char *p, char *riga, size_t max) {
  static const char *const ft[8] = {"DEL", "SEQ", "PRG", "USR", "REL", "CBM", "DIR", "???"};
  char nome[19];
  int i, a0 = 0;
  memset(nome, 0x20, sizeof nome - 1);
  nome[sizeof nome - 1] = '\0';
  nome[0] = '"';
  for (i = 0; i < 16; i++) {
    const unsigned char c = p[5 + i];
    if (c == 0) {
      nome[i + 1] = '?';
    } else if (c == 0xA0) {
      a0++;
      nome[i + 1] = a0 == 1 ? '"' : 0x20;
    } else {
      nome[i + 1] = (char)c;
    }
  }
  if (!a0) {
    nome[17] = '"';
  }
  snprintf(riga, max, "%-4u %s%c%s%c", (unsigned)(p[30] | (p[31] << 8)), nome, (p[2] & 0x80) ? ' ' : '*', ft[p[2] & 7],
           (p[2] & 0x40) ? '<' : ' ');
}


static int m65_377_liberi(const m65_377_disco_t *d) {
  int t, n = 0;
  if (d->tipo == M65_377_D81) {
    for (t = 1; t <= 80; t++) {
      if (t != 40) {
        n += t <= 40 ? d->bam[0x100 + 16 + 6 * (t - 1)] : d->bam[0x200 + 16 + 6 * (t - 41)];
      }
    }
  } else {
    for (t = 1; t <= 35; t++) {
      if (t != 18) {
        n += d->bam[4 + 4 * (t - 1)];
      }
    }
  }
  return n;
}

struct m65_377_elenco_ctx {
  void (*riga)(int tipo, unsigned int numero, const char *testo, void *ctx);
  void *ctx;
};

static int m65_377_posto_elenco(unsigned int n, const unsigned char *p, void *ctx) {
  struct m65_377_elenco_ctx *c = (struct m65_377_elenco_ctx *)ctx;
  char riga[64];
  m65_377_riga_file(p, riga, sizeof riga);
  c->riga(1, n, riga, c->ctx);
  return 0;
}

static int m65_377_elenco(const char *path, void (*riga)(int tipo, unsigned int numero, const char *testo, void *ctx), void *ctx) {
  m65_377_disco_t d;
  struct m65_377_elenco_ctx c;
  char testo[64], nome[17], id[6];
  int n;
  if (riga == NULL || m65_377_apri(path, &d) != 0) {
    printf("[M65-377] l'elenco di %s non si legge\n", path ? path : "(niente)");
    return -1;
  }
  memcpy(nome, d.bam + (d.tipo == M65_377_D81 ? 0x04 : 0x90), 16);
  nome[16] = '\0';
  memcpy(id, d.bam + (d.tipo == M65_377_D81 ? 0x16 : 0xA2), 5);
  id[5] = '\0';
  snprintf(testo, sizeof testo, "%d \"%s\" %s", 0, nome, id);
  riga(0, 0, testo, ctx);
  c.riga = riga;
  c.ctx = ctx;
  n = m65_377_giro(&d, m65_377_posto_elenco, &c);
  snprintf(testo, sizeof testo, "%d BLOCKS FREE.", m65_377_liberi(&d));
  riga(2, 0, testo, ctx);
  fclose(d.f);
  printf("[M65-377] l'elenco di %s: %s, %d posti, %s\n", path, d.tipo == M65_377_D81 ? "D81" : "D64", n, testo);
  return 0;
}

struct m65_377_trova_ctx {
  unsigned int voluto;
  unsigned char posto[32];
  int trovato;
};

static int m65_377_posto_trova(unsigned int n, const unsigned char *p, void *ctx) {
  struct m65_377_trova_ctx *c = (struct m65_377_trova_ctx *)ctx;
  if (n != c->voluto) {
    return 0;
  }
  memcpy(c->posto, p, 32);
  c->trovato = 1;
  return 1;
}


static void m65_377_nome_da_battere(const unsigned char *p, char *nome, size_t max) {
  size_t k = 0;
  int i;
  for (i = 0; i < 16 && k + 1 < max; i++) {
    const unsigned char c = p[5 + i];
    if (c == 0xA0) {
      break;
    }
    if (c >= 0x41 && c <= 0x5A) {
      nome[k++] = (char)(c + 0x20);
    } else if (c >= 0x5B && c <= 0x5F) {
      nome[k++] = (char)(c - 0x40);
    } else if (c >= 0x20 && c <= 0x3F && strchr("\"*,:=$#", (int)c) == NULL) {
      nome[k++] = (char)c;
    } else {
      nome[k++] = '?';
    }
  }
  if (k == 0 && max > 1) {
    nome[k++] = '*';
  }
  nome[k] = '\0';
}


static int m65_377_avvia(const char *filename, unsigned int numero) {
  m65_377_disco_t d;
  struct m65_377_trova_ctx c;
  char nome[20], comando[96], riga[400];
  int carico = -1;
  if (filename == NULL || filename[0] == '\0') {
    return -1;
  }
  memset(&c, 0, sizeof c);
  c.voluto = numero == 0 ? 1 : numero;
  if (m65_377_apri(filename, &d) == 0) {
    unsigned char b[256];
    m65_377_giro(&d, m65_377_posto_trova, &c);
    if (c.trovato && (c.posto[2] & 7) == 2 && m65_377_settore(&d, c.posto[3], c.posto[4], b) == 0) {
      carico = b[2] | (b[3] << 8);
    }
    fclose(d.f);
  }
  if (numero > 0 && !c.trovato) {
    printf("[M65-377] %s: il programma %u non c'e'\n", filename, numero);
    return -1;
  }
  m65_512_autostart();
  if (m65_attacca(8, filename) != 0) {
    return -1;
  }
  if (numero == 0) {
    snprintf(nome, sizeof nome, "*");
  } else {
    m65_377_nome_da_battere(c.posto, nome, sizeof nome);
  }
  if (carico < 0 || carico == 0x2001) {
    if (numero == 0) {
      bmc_m65_avvia_disco();
    } else {
      snprintf(comando, sizeof comando, "run\"%s\"", nome);
      bmc_m65_avvia_comando(comando);
    }
    snprintf(riga, sizeof riga, "autostart: %s sull'8, il programma %u (carico %s%04X), modo MEGA65: reset e run\"%s\"", filename,
             numero, carico < 0 ? "?" : "$", carico < 0 ? 0 : carico, nome);
  } else {
    snprintf(comando, sizeof comando, "poke0,65:load\"%s\",8,1|poke0,64:run", nome);
    bmc_m65_comando_dopo_il_reset(comando);
    m65_327b_reset(2);
    snprintf(riga, sizeof riga, "autostart: %s sull'8, il programma %u (carico $%04X), modo C64: reset col MEGA tenuto e %s",
             filename, numero, carico, comando);
  }
  m65_registro(riga);
  return 0;
}






static void m65_512_voce(struct menu_item *parent) {
  m65_512_item = ui_menu_add_toggle(MENU_M65_SWAP, parent, "Swap Drives", m65_512_si);
  m65_512_item->on_value_changed = menu_value_changed;
}

static void m65_512_cambiata(struct menu_item *item) {
  m65_512_si = item->value ? 1 : 0;
  bmc_m65_512_metti_voce(m65_512_si, 1);
  m65_registro(m65_512_si ? "Swap Drives acceso dal menu" : "Swap Drives spento dal menu");
}

static void m65_512_autostart(void) {
  if (!m65_512_si) {
    return;
  }
  m65_512_si = 0;
  if (m65_512_item != NULL) {
    m65_512_item->value = 0;
  }
  bmc_m65_512_metti_voce(0, 1);
  m65_registro("l'Autostart parte dall'8: Swap Drives spento");
}








extern int bmc_m65_511_macchina(void);
extern void bmc_m65_511_standard(int ntsc);
extern void circle_set_machine_timing_al_volo(int timing, int cicli);
extern int circle_machine_timing_avvio(void);
extern int circle_cycles_per_sec_avvio(void);
extern int circle_cambia_hz(int hz) __attribute__((weak));
extern void circle_hz_vero(int mhz) __attribute__((weak));
extern void menu_standard_fatto(int hz, int esito) __attribute__((weak));
extern int menu_standard_da_sola(int ntsc, int *hz_quadro) __attribute__((weak));

#define M65_511_ATTESA 250
#define M65_511_DA_SOLA 25

static int m65_511_armato = 0;
static int m65_511_detto = 0;
static int m65_511_voluto = 0;
static int m65_511_hz = 0;
static int m65_511_schermo = 0;



void bmc_standard_cicli_veri(long pal, long ntsc);
void bmc_standard_cicli_veri(long pal, long ntsc) {
  (void)pal;
  (void)ntsc;
}

static int m65_511_timing_ntsc(int k) {
  return k == MACHINE_TIMING_NTSC_HDMI || k == MACHINE_TIMING_NTSC_COMPOSITE || k == MACHINE_TIMING_NTSC_CUSTOM_HDMI ||
         k == MACHINE_TIMING_NTSC_DPI || k == MACHINE_TIMING_NTSC_CUSTOM_DPI;
}


static int m65_511_timing_gemello(int k, int ntsc) {
  switch (k) {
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

int emux_standard_al_volo(void);
int emux_cambia_standard(int ntsc, int hz_quadro, int cambia_schermo);


int emux_standard_al_volo(void) {
  return 1;
}


int emux_cambia_standard(int ntsc, int hz_quadro, int cambia_schermo) {
  if (m65_511_armato > 0 || m65_511_evento != 0) {
    return -1;
  }
  m65_511_voluto = ntsc ? 1 : 0;
  m65_511_hz = hz_quadro;
  m65_511_schermo = cambia_schermo ? 1 : 0;
  m65_511_detto = 0;
  m65_511_armato = M65_511_ATTESA;
  return 0;
}


static void m65_511_tempi(int ntsc, int hz_quadro, int schermo) {
  const int avvio = circle_machine_timing_avvio();
  const int ntsc_avvio = m65_511_timing_ntsc(avvio);

  if (hz_quadro < 0 && ntsc == ntsc_avvio) {
    circle_set_machine_timing_al_volo(-1, 0);
  } else {
    circle_set_machine_timing_al_volo(m65_511_timing_gemello(avvio, ntsc), circle_cycles_per_sec_avvio());
  }
  m65_511_fps = (schermo || hz_quadro < 0) ? 0 : (hz_quadro > 0 ? hz_quadro : (ntsc_avvio ? 60 : 50));
  m65_511_evento = schermo ? (ntsc ? 60 : 50) : -1;
  printf("[511] il MEGA65 e' %s: timing %d, %d millesimi di quadro al secondo, schermo %s\n", ntsc ? "NTSC" : "PAL", circle_get_machine_timing(),
         (int)(emux_calculate_fps() * 1000.0 + 0.5), schermo ? "che cambia" : "che resta");
}


static void m65_511_tick(void) {
  static int prima = -1, quanti = 0, chiesto = 0;
  const int std = bmc_m65_511_macchina();

  if (m65_511_armato > 0) {
    if (!m65_511_detto || m65_511_armato % 25 == 0) {
      m65_511_detto = 1;
      bmc_m65_511_standard(m65_511_voluto);
    }
    if (std == m65_511_voluto) {
      m65_511_armato = 0;
      prima = std;
      m65_511_tempi(std, m65_511_hz, m65_511_schermo);
    } else if (std >= 0 && --m65_511_armato == 0) {
      printf("[511] il MEGA65 non ha preso lo standard %s: qualcosa riscrive $D06F\n", m65_511_voluto ? "NTSC" : "PAL");
      m65_511_evento = -1;
    }
    return;
  }
  if (std < 0) {
    quanti = 0;
    return;
  }
  if (std != prima) {
    prima = std;
    quanti = 0;
    chiesto = 0;
    m65_511_fps = 0;
  }
  if (std == (is_ntsc() ? 1 : 0) || chiesto || menu_standard_da_sola == NULL) {
    return;
  }
  if (++quanti >= M65_511_DA_SOLA) {
    int hz_quadro = 0;
    const int r = menu_standard_da_sola(std, &hz_quadro);
    if (r >= 0) {
      chiesto = 1;
      printf("[511] il MEGA65 e' passato da se' a %s: lo schermo %s\n", std ? "NTSC" : "PAL", r ? "lo segue" : "resta");
      if (r) {
        m65_511_tempi(std, hz_quadro, 1);
      }
    }
  }
}


static void m65_511_schermo_segue(void) {
  const int hz = m65_511_evento;
  int esito = 1;

  if (hz == 0) {
    return;
  }
  m65_511_evento = 0;
  if (hz > 0 && circle_cambia_hz != NULL) {
    if (circle_hz_vero != NULL) {
      circle_hz_vero((int)(emux_calculate_fps() * 1000.0 + 0.5));
    }
    esito = circle_cambia_hz(hz);
  }
  if (menu_standard_fatto != NULL) {
    menu_standard_fatto(hz, esito);
  }
}














#include "../common/keyboard_matrix.h"
#include "../common/keymap_editor.h"

enum { M65_MAPPA_POS, M65_MAPPA_KEYRAH, M65_MAPPA_SYM, M65_MAPPA_MAXI, M65_MAPPA_PETSCII, M65_MAPPA_CUSTOM, M65_MAPPA_TYNEMOUTH };

static const char *const m65_726_nomi[M65_MAPPE] = {
  "Positional", "Keyrah V3", "Symbolic", "Maxi Positional", "PETSCIIBOARD", "Custom", "Tynemouth"
};
static const char *const m65_726_file[M65_MAPPE] = {
  "rpi_pos.vkm", "rpi_keyrah_v3_pos.vkm", "rpi_sym.vkm", "rpi_maxi_pos.vkm", "rpi_petsciiboard_sym.vkm", "user_pos.vkm", "rpi_tynemouth_pos.vkm"
};

#define M65_726_LAYOUT 5
static const char *const m65_726_layout_nomi[M65_726_LAYOUT] = {"US", "Italiana", "British", "Deutsch", "Espanol"};
static const char *const m65_726_layout_file[M65_726_LAYOUT] = {
  "rpi_sym.vkm", "rpi_sym_it.vkm", "rpi_sym_uk.vkm", "rpi_sym_de.vkm", "rpi_sym_es.vkm"
};

#define M65_726_POSTI 72
#define M65_726_MAX 384
#define M65_726_TASTI 512
#define M65_726_CARTELLE "/MEGA65/", "/C64/"


#define SG_SHIFT_FINTO KEYMAP_EDITOR_VIRTUAL_SHIFT
#define SG_SHIFT_SX KEYMAP_EDITOR_LEFT_SHIFT
#define SG_SHIFT_DX KEYMAP_EDITOR_RIGHT_SHIFT
#define SG_SHIFT_TOLTO KEYMAP_EDITOR_DESHIFT
#define SG_ALTRA_RIGA KEYMAP_EDITOR_ALLOW_OTHER
#define SG_SHIFT_LOCK KEYMAP_EDITOR_SHIFT_LOCK
#define SG_CBM_FINTO KEYMAP_EDITOR_VIRTUAL_CBM
#define SG_CTRL_FINTO KEYMAP_EDITOR_VIRTUAL_CTRL
#define SG_CBM KEYMAP_EDITOR_LEFT_CBM
#define SG_CTRL KEYMAP_EDITOR_LEFT_CTRL
#define SG_NON_A_SCATTO KEYMAP_EDITOR_NO_LOCK

struct m65_726_riga {
  short tasto;
  short riga, colonna;
  int segni;
};


static struct m65_726_riga m65_726_mappa[M65_726_MAX];
static int m65_726_quante = 0;
static int m65_726_restore[2] = {-1, -1};
static int m65_726_caps = -1;
static int m65_726_caps_segni = 0;
static int m65_726_posto[4] = {-1, -1, -1, -1};
static int m65_726_finto[4] = {0, 0, 0, 0};
static int m65_726_attiva = 0;
extern int emux_mega65_riga_shift;


static int m65_726_vero[4];
static int m65_726_fermo = 0;
static unsigned short m65_726_vuole[M65_726_POSTI];
static unsigned char m65_726_matrice[M65_726_POSTI / 8];
static short m65_726_premuta[M65_726_TASTI];

static const struct m65_726_riga m65_726_base[] = {
  {KEYCODE_F9, 8, 7, 8},
  {KEYCODE_F10, 8, 1, 8},
  {KEYCODE_End, 8, 3, 8},
  {KEYCODE_ScrollLock, 8, 0, 8},
  {KEYCODE_F11, 8, 5, 8},
  {KEYCODE_RightAlt, 8, 2, 8},
};
#define M65_726_BASE ((int)(sizeof(m65_726_base) / sizeof(m65_726_base[0])))
static int m65_726_di_base = 0;

static void m65_726_da_capo(void) {
  int i;
  memcpy(m65_726_mappa, m65_726_base, sizeof(m65_726_base));
  m65_726_quante = M65_726_BASE;
  m65_726_di_base = (2 << M65_726_BASE) - 1;
  m65_726_restore[0] = m65_726_restore[1] = -1;
  m65_726_caps = KEYCODE_Pause;
  m65_726_caps_segni = 0;
  for (i = 0; i < 4; i++) {
    m65_726_posto[i] = -1;
    m65_726_finto[i] = 0;
  }
}


static void m65_726_togli(int tasto) {
  int i, n = 0;
  for (i = 0; i < m65_726_quante; i++) {
    if (m65_726_mappa[i].tasto != tasto) {
      m65_726_mappa[n++] = m65_726_mappa[i];
    }
  }
  m65_726_quante = n;
  for (i = 0; i < 2; i++) {
    if (m65_726_restore[i] == tasto) {
      m65_726_restore[i] = -1;
    }
  }
  if (m65_726_caps == tasto) {
    m65_726_caps = -1;
  }
}

static void m65_726_aggiungi(int tasto, int riga, int colonna, int segni) {
  int i;

  for (i = 0; i <= M65_726_BASE; i++) {
    if ((m65_726_di_base & (1 << i)) && tasto == (i < M65_726_BASE ? m65_726_base[i].tasto : KEYCODE_Pause)) {
      m65_726_togli(tasto);
      m65_726_di_base &= ~(1 << i);
    }
  }
  if (riga == -3 && (colonna == 0 || colonna == 1)) {
    m65_726_restore[colonna] = tasto;
  } else if (riga == -4 && colonna == 1) {
    m65_726_caps = tasto;
    m65_726_caps_segni = segni;
    m65_726_di_base &= ~(1 << M65_726_BASE);
  }
  if (riga < 0 || riga >= M65_726_POSTI / 8 || colonna < 0 || colonna > 7) {
    return;
  }
  for (i = 0; i < m65_726_quante; i++) {
    if (m65_726_mappa[i].tasto == tasto && !(m65_726_mappa[i].segni & (SG_ALTRA_RIGA | KEYMAP_EDITOR_ALT_MAP))) {
      break;
    }
  }
  if (i == M65_726_MAX) {
    return;
  }
  m65_726_mappa[i].tasto = (short)tasto;
  m65_726_mappa[i].riga = (short)riga;
  m65_726_mappa[i].colonna = (short)colonna;
  m65_726_mappa[i].segni = segni;
  if (i == m65_726_quante) {
    m65_726_quante++;
  }
}

static FILE *m65_726_apri(const char *nome) {
  static const char *const cartelle[] = {M65_726_CARTELLE};
  char dove[120];
  FILE *f = NULL;
  int i;
  for (i = 0; f == NULL && i < (int)(sizeof(cartelle) / sizeof(cartelle[0])); i++) {
    snprintf(dove, sizeof(dove), "%s%s", cartelle[i], nome);
    f = fopen(dove, "rb");
  }
  return f;
}

static int m65_726_c_e(const char *nome) {
  FILE *f = m65_726_apri(nome);
  if (f != NULL) {
    fclose(f);
  }
  return f != NULL;
}

static int m65_726_leggi(const char *nome, int livello);


static void m65_726_parola(char *riga, int livello) {
  static const char *const posti[4] = {"LSHIFT", "RSHIFT", "LCBM", "LCTRL"};
  static const char *const finti[4] = {"VSHIFT", "SHIFTL", "VCBM", "VCTRL"};
  char *resto = NULL;
  char *p = strtok_r(riga, " \t:", &resto), *a, *b;
  int i;

  if (p == NULL) {
    return;
  }
  if (strcmp(p, "CLEAR") == 0) {
    m65_726_da_capo();
    return;
  }
  a = strtok_r(NULL, " \t,", &resto);
  if (a == NULL) {
    return;
  }
  if (strcmp(p, "INCLUDE") == 0) {
    m65_726_leggi(a, livello + 1);
  } else if (strcmp(p, "UNDEF") == 0) {
    const long tasto = kbd_arch_keyname_to_keynum(a);
    if (tasto >= 0) {
      m65_726_togli((int)tasto);
      for (i = 0; i <= M65_726_BASE; i++) {
        if (tasto == (i < M65_726_BASE ? m65_726_base[i].tasto : KEYCODE_Pause)) {
          m65_726_di_base &= ~(1 << i);
        }
      }
    }
  } else {
    b = strtok_r(NULL, " \t,", &resto);
    for (i = 0; i < 4; i++) {
      if (strcmp(p, posti[i]) == 0 && b != NULL) {
        const int r = atoi(a), c = atoi(b);
        if (r >= 0 && r < 8 && c >= 0 && c < 8) {
          m65_726_posto[i] = r * 8 + c;
        }
      } else if (strcmp(p, finti[i]) == 0) {
        m65_726_finto[i] = strcmp(a, i < 2 ? "LSHIFT" : posti[i]) == 0 ? 1 : i < 2 && strcmp(a, "RSHIFT") == 0 ? 2 : m65_726_finto[i];
      }
    }
  }
}

static int m65_726_leggi(const char *nome, int livello) {
  char *riga;
  FILE *f;

  if (livello > 8 || (f = m65_726_apri(nome)) == NULL) {
    return -1;
  }
  riga = (char *)malloc(1000);
  while (riga != NULL && fgets(riga, 1000, f) != NULL) {
    char *resto = NULL, *p, *a, *b, *c;
    long tasto, r;

    riga[strcspn(riga, "\r\n#")] = '\0';
    if (riga[0] == '!') {
      m65_726_parola(riga + 1, livello);
      continue;
    }
    p = strtok_r(riga, " \t:", &resto);
    a = p != NULL ? strtok_r(NULL, " \t,", &resto) : NULL;
    b = a != NULL ? strtok_r(NULL, " \t,", &resto) : NULL;
    c = b != NULL ? strtok_r(NULL, " \t", &resto) : NULL;
    if (b == NULL) {
      continue;
    }
    tasto = kbd_arch_keyname_to_keynum(p);
    r = strtol(a, NULL, 0);
    if (tasto < 0 || tasto >= M65_726_TASTI || (c == NULL && r >= 0)) {
      continue;
    }
    m65_726_aggiungi((int)tasto, (int)r, (int)strtol(b, NULL, 0), c != NULL ? (int)strtol(c, NULL, 0) : 0);
  }
  free(riga);
  fclose(f);
  return 0;
}


static int m65_726_trova(int tasto, int riga_shift) {
  int i, trovata = -1;
  for (i = 0; i < m65_726_quante; i++) {
    const int segni = m65_726_mappa[i].segni;
    if (m65_726_mappa[i].tasto != tasto || (segni & (KEYMAP_EDITOR_ALT_MAP | KEYMAP_EDITOR_MAP_MOD_RIGHT_ALT | KEYMAP_EDITOR_MAP_MOD_CTRL)) ||
        ((segni & KEYMAP_EDITOR_MAP_MOD_SHIFT) && !riga_shift)) {
      continue;
    }
    trovata = i;
    if (!(segni & SG_ALTRA_RIGA) || (!m65_726_vero[0] && !m65_726_vero[1] && !riga_shift)) {
      break;
    }
  }
  return trovata;
}

static void m65_726_metti(int posto, int giu) {
  if (posto >= 0) {
    const unsigned char bit = (unsigned char)(1 << (posto & 7));
    m65_726_matrice[posto >> 3] = (unsigned char)(giu ? m65_726_matrice[posto >> 3] | bit : m65_726_matrice[posto >> 3] & ~bit);
  }
}


static void m65_726_modificatori(void) {
  const int sx = m65_726_posto[0] >= 0 && m65_726_vero[0], dx = m65_726_posto[1] >= 0 && m65_726_vero[1];
  int i, vuole = 0, tolto, finto;

  for (i = 0; i < M65_726_POSTI; i++) {
    vuole |= m65_726_vuole[i];
  }
  tolto = (vuole & SG_SHIFT_TOLTO) != 0;
  finto = !tolto && (vuole & SG_SHIFT_FINTO);
  m65_726_metti(m65_726_posto[0], (sx && !tolto) || (finto && m65_726_finto[0] == 1 && !dx) || (m65_726_fermo && m65_726_finto[1] == 1));
  m65_726_metti(m65_726_posto[1], (dx && !tolto) || (finto && m65_726_finto[0] == 2 && !sx) || (m65_726_fermo && m65_726_finto[1] == 2));
  m65_726_metti(m65_726_posto[2], m65_726_vero[2] || ((vuole & SG_CBM_FINTO) && m65_726_finto[2]));
  m65_726_metti(m65_726_posto[3], m65_726_vero[3] || ((vuole & SG_CTRL_FINTO) && m65_726_finto[3]));
}


static void m65_726_applica(const struct m65_726_riga *m, int premuto) {
  const int posto = m->riga * 8 + m->colonna, segni = m->segni;
  int i, vale = 1;

  if (segni & SG_SHIFT_SX) {
    m65_726_vero[0] = premuto;
    vale = premuto || !(m65_726_fermo && m65_726_finto[1] == 1);
  }
  if (segni & SG_SHIFT_DX) {
    m65_726_vero[1] = premuto;
    vale = vale && (premuto || !(m65_726_fermo && m65_726_finto[1] == 2));
  }
  if (segni & SG_SHIFT_LOCK) {
    if (premuto) {
      m65_726_fermo ^= 1;
    } else if (m65_726_fermo) {
      return;
    }
  }
  if ((segni & SG_CBM) && m65_726_posto[2] >= 0) {
    m65_726_vero[2] = premuto;
  }
  if ((segni & SG_CTRL) && m65_726_posto[3] >= 0) {
    m65_726_vero[3] = premuto;
  }
  if (premuto) {
    if (segni & (SG_SHIFT_FINTO | SG_SHIFT_TOLTO)) {

      const int contrario = (segni & SG_SHIFT_TOLTO) ? SG_SHIFT_FINTO : SG_SHIFT_TOLTO;
      for (i = 0; i < M65_726_POSTI; i++) {
        if (i != posto && (m65_726_vuole[i] & contrario)) {
          m65_726_vuole[i] = 0;
          m65_726_metti(i, 0);
        }
      }
    }
    m65_726_vuole[posto] |= (unsigned short)(segni & (SG_SHIFT_FINTO | SG_SHIFT_TOLTO | SG_CBM_FINTO | SG_CTRL_FINTO));
  } else {
    m65_726_vuole[posto] = 0;
  }
  m65_726_modificatori();
  for (i = 0; i < 4; i++) {
    if (posto == m65_726_posto[i]) {
      return;
    }
  }
  if (vale) {
    m65_726_metti(posto, premuto);
  }
}


static const unsigned char m65_726_scancode[M65_726_POSTI] = {
  42, 40, 79, 64, 58, 60, 62, 81,
  32, 26, 4, 33, 29, 22, 8, 225,
  34, 21, 7, 35, 6, 9, 23, 27,
  36, 28, 10, 37, 5, 11, 24, 25,
  38, 12, 13, 39, 16, 14, 18, 17,
  73, 19, 15, 45, 55, 52, 47, 54,
  76, 48, 51, 74, 229, 46, 49, 56,
  30, 53, 224, 31, 44, 226, 20, 77,
  71, 43, 230, 75, 106, 107, 104, 41
};



static unsigned char m65_726_dato[M65_726_POSTI];


static void m65_726_manda(const unsigned char *prima, int tasto) {
  static const unsigned char modi[M65_726_POSTI / 8] = {0, 0x80, 0, 0, 0, 0, 0x10, 0x24, 0x04};
  unsigned char ora[M65_726_POSTI / 8];
  int giro, i;

  memcpy(ora, m65_726_matrice, sizeof(ora));
  for (giro = 0; giro < 3; giro++) {
    for (i = 0; i < M65_726_POSTI; i++) {
      const int bit = 1 << (i & 7), giu = (ora[i >> 3] & bit) != 0;
      if (giu != ((prima[i >> 3] & bit) != 0) && giro == ((modi[i >> 3] & bit) ? 1 : giu ? 2 : 0)) {
        int sc = m65_726_scancode[i];
        if (giu && (ora[6] & 0x10) && (tasto == KEYCODE_Left ? i == 2 : tasto == KEYCODE_Up && i == 7)) {
          sc = i == 2 ? 80 : 82;
        } else if (!giu && m65_726_dato[i]) {
          sc = m65_726_dato[i];
        }
        m65_726_dato[i] = (unsigned char)(giu ? sc : 0);
        m65_726_sc(sc, giu, tasto);
      }
    }
  }
}

static void m65_332_caps(int giu) {
  bmc_m65_caps(giu);
  overlay_avviso(giu ? "CAPS LOCK ON" : "CAPS LOCK OFF");
  m65_registro(giu ? "il CAPS LOCK del MEGA65 giu': la CPU a 40 MHz" : "il CAPS LOCK del MEGA65 su");
}


static int m65_726_tasto(int tasto, int premuto) {
  unsigned char prima[M65_726_POSTI / 8];
  int m;

  if (tasto < 0 || tasto >= M65_726_TASTI) {
    return 1;
  }
  if (tasto == m65_726_restore[0] || tasto == m65_726_restore[1]) {
    m65_726_sc(78, premuto, tasto);
    return 1;
  }
  if (tasto == m65_726_caps) {
    if (m65_726_caps_segni & SG_NON_A_SCATTO) {
      if (premuto != (bmc_m65_caps_stato() != 0)) {
        m65_332_caps(premuto);
      }
    } else if (premuto) {
      m65_332_caps(!bmc_m65_caps_stato());
    }
    return 1;
  }
  memcpy(prima, m65_726_matrice, sizeof(prima));
  m = m65_726_trova(tasto, m65_726_riga_shift);
  if (m65_726_premuta[tasto] >= 0) {
    if (premuto) {
      m65_726_applica(&m65_726_mappa[m65_726_premuta[tasto]], 0);
      m = m65_726_trova(tasto, m65_726_riga_shift);
    } else {
      m = m65_726_premuta[tasto];
    }
  }
  if (m < 0) {
    return 0;
  }
  m65_726_premuta[tasto] = (short)(premuto ? m : -1);
  m65_726_applica(&m65_726_mappa[m], premuto);
  m65_726_manda(prima, tasto);
  return 1;
}



static void m65_726_azzera(void) {
  const int mega = m65_726_tieni && (m65_726_matrice[7] & 0x20);

  memset(m65_726_vero, 0, sizeof(m65_726_vero));
  memset(m65_726_vuole, 0, sizeof(m65_726_vuole));
  memset(m65_726_matrice, 0, sizeof(m65_726_matrice));
  memset(m65_726_dato, 0, sizeof(m65_726_dato));
  m65_726_fermo = 0;
  if (mega) {
    m65_726_matrice[7] = 0x20;
    m65_726_vero[2] = m65_726_posto[2] >= 0;
  }
  if (!m65_726_tieni) {
    memset(m65_726_premuta, 0xff, sizeof(m65_726_premuta));
  }
}

static int m65_726_nomina(long key) {
  int i;
  for (i = 0; m65_726_attiva && i < m65_726_quante; i++) {
    if (m65_726_mappa[i].tasto == key) {
      return 1;
    }
  }
  return 0;
}

static int m65_726_blocco(void) {
  return m65_726_attiva ? m65_726_fermo : m65_327_blocco;
}


static int m65_726_sx_giu(void) {
  return m65_726_attiva && (m65_726_matrice[1] & 0x80) != 0;
}



static void m65_726_tasti_del_menu(void) {
  static const unsigned char per_il_menu[M65_MAPPE] = {
    KEYBOARD_MAPPING_POS, KEYBOARD_MAPPING_KEYRAH, KEYBOARD_MAPPING_SYM, KEYBOARD_MAPPING_MAXI, KEYBOARD_MAPPING_SYM, KEYBOARD_MAPPING_CUSTOM,
    KEYBOARD_MAPPING_TYNEMOUTH
  };
  int i;

  commodore_key_sym = KEYCODE_LeftControl;
  ctrl_key_sym = KEYCODE_Tab;
  restore_key_sym = m65_726_restore[0] >= 0 ? m65_726_restore[0] : KEYCODE_PrintScreen;
  for (i = m65_726_quante; i-- > 0;) {
    if (m65_726_mappa[i].riga == 7 && m65_726_mappa[i].colonna == 5) {
      commodore_key_sym = m65_726_mappa[i].tasto;
    } else if (m65_726_mappa[i].riga == 7 && m65_726_mappa[i].colonna == 2) {
      ctrl_key_sym = m65_726_mappa[i].tasto;
    }
  }
  ui_set_keyboard_mapping(per_il_menu[m65_333_mappa]);
  ui_set_keyboard_layout(m65_333_mappa == M65_MAPPA_SYM ? m65_726_layout : 0);
}

static const char *m65_726_nome_file(void) {
  return m65_333_mappa == M65_MAPPA_SYM ? m65_726_layout_file[m65_726_layout] : m65_726_file[m65_333_mappa];
}


static int m65_726_carica(void) {
  static const struct m65_726_riga tynemouth[] = {
    {KEYCODE_Tab, 8, 1, 8},
    {KEYCODE_Escape, 8, 7, SG_ALTRA_RIGA},
    {KEYCODE_Escape, 7, 1, SG_SHIFT_TOLTO},
    {KEYCODE_CapsLock, -4, 1, SG_NON_A_SCATTO},
  };
  int i, esito;

  m65_alza_i_tasti();
  m65_726_da_capo();
  esito = m65_726_leggi(m65_726_nome_file(), 0);
  if (esito != 0 && m65_333_mappa == M65_MAPPA_CUSTOM) {
    esito = m65_726_leggi(m65_726_file[M65_MAPPA_POS], 0);
  }
  if (m65_333_mappa == M65_MAPPA_TYNEMOUTH && esito == 0) {
    FILE *sua = fopen("/MEGA65/rpi_tynemouth_pos.vkm", "rb");
    if (sua != NULL) {
      fclose(sua);
    } else {
      for (i = 0; i < (int)(sizeof(tynemouth) / sizeof(tynemouth[0])); i++) {
        if (i == 0 || tynemouth[i].tasto != tynemouth[i - 1].tasto) {
          m65_726_togli(tynemouth[i].tasto);
        }
        m65_726_aggiungi(tynemouth[i].tasto, tynemouth[i].riga, tynemouth[i].colonna, tynemouth[i].segni);
      }
    }
  }
  m65_726_attiva = esito == 0 && m65_333_mappa > M65_MAPPA_KEYRAH;
  emux_mega65_riga_shift = m65_726_attiva;
  m65_726_tasti_del_menu();
  return esito;
}





static void m65_33x_tasto(int keysym, int premuto) {
  if (m65_726_attiva && (m65_726_tasto(keysym, premuto) ||
                         (keysym != KEYCODE_PageDown && (keysym < KEYCODE_KP_Divide || keysym > KEYCODE_KP_Decimal)))) {
    return;
  }
  if (keysym == KEYCODE_Pause) {
    if (premuto) {
      m65_332_caps(!bmc_m65_caps_stato());
    }
    return;
  }
  if (m65_333_mappa == M65_MAPPA_KEYRAH) {
    switch (keysym) {
      case 0x4E: keysym = 0x31; break;
      case 0x4D: keysym = 0x49; break;
      case 0x31: keysym = 0x4C; break;
      default: break;
    }
  }
  m65_tasto_usb(keysym, premuto);
}



static struct menu_item *m65_726_layout_item = NULL;

static void m65_726_voce_layout(void) {
  struct menu_item *m = m65_726_layout_item;
  int i;
  if (m == NULL) {
    return;
  }
  m->disabled = m65_333_mappa != M65_MAPPA_SYM || m->num_choices < 2;
  for (i = 0; i < m->num_choices; i++) {
    if (m->choice_ints[i] == m65_726_layout) {
      m->value = i;
    }
  }
}

static void m65_333_voce_mappa(struct menu_item *parent) {
  static const unsigned char ordine[M65_MAPPE] = {
    M65_MAPPA_SYM, M65_MAPPA_POS, M65_MAPPA_MAXI, M65_MAPPA_PETSCII, M65_MAPPA_CUSTOM, M65_MAPPA_KEYRAH, M65_MAPPA_TYNEMOUTH
  };
  struct menu_item *m;
  int i, n = 0, trovata = -1, positional = 0;

  m = m65_333_mappa_item = ui_menu_add_multiple_choice(MENU_M65_MAPPA, parent, "Mapping");
  for (i = 0; i < M65_MAPPE; i++) {
    const int k = ordine[i];
    if (k != M65_MAPPA_POS && k != M65_MAPPA_KEYRAH && !m65_726_c_e(m65_726_file[k]) &&
        !(k == M65_MAPPA_CUSTOM && m65_726_c_e(m65_726_file[M65_MAPPA_POS]))) {
      continue;
    }
    strcpy(m->choices[n], m65_726_nomi[k]);
    m->choice_ints[n] = k;
    if (k == m65_333_mappa) {
      trovata = n;
    }
    if (k == M65_MAPPA_POS) {
      positional = n;
    }
    n++;
  }
  m->num_choices = n;
  if (trovata < 0) {
    m65_333_mappa = M65_MAPPA_POS;
    trovata = positional;
  }
  m->value = trovata;
  m->on_value_changed = menu_value_changed;

  m = m65_726_layout_item = ui_menu_add_multiple_choice(MENU_M65_LAYOUT, parent, "Layout");
  for (i = n = 0; i < M65_726_LAYOUT; i++) {
    if (i == 0 || m65_726_c_e(m65_726_layout_file[i])) {
      strcpy(m->choices[n], m65_726_layout_nomi[i]);
      m->choice_ints[n++] = i;
    } else if (i == m65_726_layout) {
      m65_726_layout = 0;
    }
  }
  m->num_choices = n;
  m->value = 0;
  m->on_value_changed = menu_value_changed;
  m65_726_voce_layout();
  m65_726_carica();
}

static void m65_726_registra(int esito) {
  char riga[160];
  snprintf(riga, sizeof(riga), "la mappa della tastiera dal menu: %s, %s%s", m65_726_nomi[m65_333_mappa], m65_726_nome_file(), esito ? " NON C'E'" : "");
  m65_registro(riga);
}

static void m65_333_mappa_cambiata(struct menu_item *item) {
  m65_333_mappa = item->choice_ints[item->value];
  m65_726_voce_layout();
  m65_726_registra(m65_726_carica());
}

static void m65_726_layout_cambiato(struct menu_item *item) {
  m65_726_layout = item->choice_ints[item->value];
  m65_726_registra(m65_726_carica());
}



#define M65_726_CUSTOM "/MEGA65/user_pos.vkm"
#define M65_726_LIMITE (64U * 1024U)

static int m65_726_errore(char *error, size_t error_size, const char *testo) {
  if (error != NULL && error_size > 0) {
    snprintf(error, error_size, "%s", testo);
  }
  return 0;
}


static char *m65_726_custom_leggi(size_t *quanti) {
  char *t = (char *)malloc(M65_726_LIMITE + 1U);
  FILE *f = t != NULL ? m65_726_apri(m65_726_file[M65_MAPPA_CUSTOM]) : NULL;

  if (t == NULL) {
    return NULL;
  }
  if (f == NULL) {
    *quanti = (size_t)snprintf(t, M65_726_LIMITE, "!INCLUDE %s\n", m65_726_file[M65_MAPPA_POS]);
    return t;
  }
  *quanti = fread(t, 1, M65_726_LIMITE, f);
  if (ferror(f) || fgetc(f) != EOF) {
    fclose(f);
    free(t);
    return NULL;
  }
  fclose(f);
  t[*quanti] = '\0';
  return t;
}

int emux_keymap_editor_begin(struct keymap_editor_model *model, int *editable, char *error, size_t error_size) {
  static struct keymap_editor_binding righe[KEYMAP_EDITOR_MAX_BINDINGS];
  static struct keymap_editor_target posti[KEYMAP_EDITOR_MAX_TARGETS];
  const size_t quanti_posti = keyboard_matrix_editor_target_count(BMX_KEYBOARD_MATRIX_MEGA65);
  size_t n = 0, k;
  int i;

  if (model == NULL || editable == NULL) {
    return m65_726_errore(error, error_size, "Internal editor error");
  }
  *editable = m65_333_mappa == M65_MAPPA_CUSTOM;
  if (m65_726_quante + 3 > KEYMAP_EDITOR_MAX_BINDINGS || quanti_posti > KEYMAP_EDITOR_MAX_TARGETS) {
    return m65_726_errore(error, error_size, "Keymap is too large to edit");
  }
  for (i = 0; i < m65_726_quante; i++) {
    righe[n++] = (struct keymap_editor_binding){m65_726_mappa[i].tasto, m65_726_mappa[i].riga, m65_726_mappa[i].colonna, m65_726_mappa[i].segni};
  }
  for (i = 0; i < 2; i++) {
    if (m65_726_restore[i] >= 0) {
      righe[n++] = (struct keymap_editor_binding){m65_726_restore[i], -3, i, 0};
    }
  }
  if (m65_726_caps >= 0) {
    righe[n++] = (struct keymap_editor_binding){m65_726_caps, -4, 1, m65_726_caps_segni};
  }
  if (!keymap_editor_model_init(model, righe, n)) {
    return m65_726_errore(error, error_size, "Keymap is too large to edit");
  }
  if (*editable) {
    char *t = m65_726_custom_leggi(&k);
    const int bene = t != NULL && keymap_editor_merge_target_catalog(model, t, k);
    free(t);
    if (!bene) {
      return m65_726_errore(error, error_size, "Saved keymap editor data is invalid");
    }
  }
  for (k = 0; k < quanti_posti; k++) {
    int r, c, segni;
    if (!keyboard_matrix_editor_target_at(BMX_KEYBOARD_MATRIX_MEGA65, k, &r, &c, &segni)) {
      return m65_726_errore(error, error_size, "Internal editor error");
    }
    posti[k].row = r;
    posti[k].column = c;
    posti[k].flags = segni & (KEYMAP_EDITOR_VIRTUAL_SHIFT | KEYMAP_EDITOR_VIRTUAL_CBM | KEYMAP_EDITOR_VIRTUAL_CTRL);
    posti[k].mapping_flags = segni;
  }
  if (!keymap_editor_model_order_targets(model, posti, quanti_posti)) {
    return m65_726_errore(error, error_size, "Keyboard has too many keys to edit");
  }
  return 1;
}


static int m65_726_custom_scrivi(const char *blocco, size_t quanto, char *error, size_t error_size) {
  size_t n = 0, m = 0;
  char *prima = m65_726_custom_leggi(&n), *dopo = (char *)malloc(M65_726_LIMITE * 2U + 1U);
  FILE *f;
  int bene = 0, c_era;

  if (prima == NULL || dopo == NULL || !keymap_editor_replace_block(prima, n, blocco, quanto, dopo, M65_726_LIMITE * 2U + 1U, &m)) {
    m65_726_errore(error, error_size, "Could not create the edited keymap");
  } else {
    mkdir("/MEGA65", 0777);
    remove(M65_726_CUSTOM ".tmp");
    f = fopen(M65_726_CUSTOM ".tmp", "wb");
    bene = f != NULL && fwrite(dopo, 1, m, f) == m;
    if (f != NULL && fclose(f) != 0) {
      bene = 0;
    }
    if (bene) {
      remove(M65_726_CUSTOM ".bak");
      c_era = rename(M65_726_CUSTOM, M65_726_CUSTOM ".bak") == 0;
      bene = rename(M65_726_CUSTOM ".tmp", M65_726_CUSTOM) == 0;
      if (c_era) {
        if (bene) {
          remove(M65_726_CUSTOM ".bak");
        } else {
          rename(M65_726_CUSTOM ".bak", M65_726_CUSTOM);
        }
      }
    }
    if (!bene) {
      remove(M65_726_CUSTOM ".tmp");
      m65_726_errore(error, error_size, "Could not write custom keymap");
    }
  }
  free(prima);
  free(dopo);
  if (bene) {
    m65_726_registra(m65_726_carica());
  }
  return bene;
}

int emux_keymap_editor_save(const struct keymap_editor_model *model, char *error, size_t error_size) {
  char *blocco;
  size_t quanto = 0;
  int bene;

  if (model == NULL || m65_333_mappa != M65_MAPPA_CUSTOM) {
    return m65_726_errore(error, error_size, "Select Mapping: Custom to edit");
  }
  blocco = (char *)malloc(M65_726_LIMITE + 1U);
  if (blocco == NULL || !keymap_editor_serialize_block(model, blocco, M65_726_LIMITE + 1U, &quanto)) {
    free(blocco);
    return m65_726_errore(error, error_size, "Edited keymap is too large");
  }
  bene = m65_726_custom_scrivi(blocco, quanto, error, error_size);
  free(blocco);
  return bene;
}

int emux_keymap_editor_restore_defaults(char *error, size_t error_size) {
  if (m65_333_mappa != M65_MAPPA_CUSTOM) {
    return m65_726_errore(error, error_size, "Select Mapping: Custom to edit");
  }
  return m65_726_custom_scrivi("", 0, error, error_size);
}

int emux_keyboard_mapping_target_name(int row, int column, int flags, char *buffer, size_t buffer_size) {
  return keyboard_matrix_format_emulated_key(BMX_KEYBOARD_MATRIX_MEGA65, row, column, flags, buffer, buffer_size);
}

const char *emux_keyboard_mapping_file(void) {
  return m65_726_nome_file();
}
