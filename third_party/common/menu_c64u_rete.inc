





#include "c64u_servizi.h"

#define MENU_C64U_NET 25922
#define MENU_C64U_NET_PAROLA 25926
#define C64U_NET_NOME "Network Services"


extern void c64u_servizi_imposta(int ident, int dma, int ftp, int web, const char *parola) __attribute__((weak));
extern struct c64u_fa *c64u_servizi_prendi(void) __attribute__((weak));
extern void c64u_servizi_fatta(struct c64u_fa *f) __attribute__((weak));
extern int c64u_servizi_in_fila(void) __attribute__((weak));

extern int c64u_rete_memoria(int scrivi, unsigned a, unsigned char *dati, unsigned n) __attribute__((weak));
extern int c64u_rete_reu(unsigned a, const unsigned char *dati, unsigned n) __attribute__((weak));
extern void c64u_rete_drive_reset(int unita) __attribute__((weak));
extern void c64u_rete_sola_lettura(int unita) __attribute__((weak));
extern int c64u_rete_disco_nuovo(const char *file, int tipo, const char *nome) __attribute__((weak));
extern int c64u_rete_avvio_in_corso(void) __attribute__((weak));
extern void c64u_rete_batti(const char *testo) __attribute__((weak));
extern int bmc_file_in_uso(const char *path, int is_dir) __attribute__((weak));

static int c64u_net[4];
static char c64u_net_parola[32];
static struct menu_item *c64u_net_voce[5];
static const char *const c64u_net_chiavi[5] = {"c64u_net_ident", "c64u_net_dma", "c64u_net_ftp", "c64u_net_web", "c64u_net_password"};

static void c64u_net_applica(void) {
  int i;
  for (i = 0; i < 4 && c64u_net_voce[i] != NULL; i++) {
    c64u_net_voce[i]->value = c64u_net[i];
  }
  if (c64u_net_voce[4] != NULL) {
    snprintf(c64u_net_voce[4]->str_value, sizeof(c64u_net_voce[4]->str_value), "%s", c64u_net_parola);
    c64u_net_voce[4]->value = (int)strlen(c64u_net_parola);
  }
  if (c64u_servizi_imposta != NULL && c64u_net_voce[0] != NULL) {
    c64u_servizi_imposta(c64u_net[0], c64u_net[1], c64u_net[2], c64u_net[3], c64u_net_parola);
  }
}

static void c64u_net_parola_metti(const char *p) {
  snprintf(c64u_net_parola, sizeof(c64u_net_parola), "%s", p);
  c64u_net_applica();
}

static void c64u_net_cambiato(struct menu_item *item) {
  if (item->id == MENU_C64U_NET_PAROLA) {
    c64u_net_parola_metti(item->str_value);
  } else if (item->id >= MENU_C64U_NET && item->id < MENU_C64U_NET + 4) {
    c64u_net[item->id - MENU_C64U_NET] = item->value ? 1 : 0;
    c64u_net_applica();
  }
}


static void c64u_net_voci(struct menu_item *root) {
  static char *const nomi[4] = {"Ultimate Ident Service", "Ultimate DMA Service", "FTP File Service", "Web Remote Control Service"};
  struct menu_item *f;
  int i;

  memset(c64u_net_voce, 0, sizeof(c64u_net_voce));
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || c64u_servizi_imposta == NULL) {
    return;
  }
  f = ui_menu_add_folder(root, C64U_NET_NOME);
  for (i = 0; i < 4; i++) {
    struct menu_item *v = ui_menu_add_multiple_choice(MENU_C64U_NET + i, f, nomi[i]);
    v->num_choices = 2;
    strcpy(v->choices[0], "Disabled");
    strcpy(v->choices[1], "Enabled");
    v->choice_ints[1] = 1;
    v->value = c64u_net[i];
    v->on_value_changed = c64u_net_cambiato;
    c64u_net_voce[i] = v;
  }
  c64u_net_voce[4] = ui_menu_add_text_field_limit(MENU_C64U_NET_PAROLA, f, "Network Password", c64u_net_parola, 31);
  c64u_net_voce[4]->textfield_right_aligned = 1;
  c64u_net_voce[4]->textfield_suggerimento = "Asked by all the services";
  c64u_net_voce[4]->on_value_changed = c64u_net_cambiato;
}

static void c64u_net_salva(FILE *fp) {
  int i;
  for (i = 0; i < 4 && c64u_net_voce[i] != NULL; i++) {
    fprintf(fp, "%s=%d\n", c64u_net_chiavi[i], c64u_net[i]);
  }
  if (c64u_net_voce[4] != NULL && c64u_net_parola[0] != '\0') {
    fprintf(fp, "%s=%s\n", c64u_net_chiavi[4], c64u_net_parola);
  }
}


static int c64u_net_chiave(const char *name, const char *value_str, int value) {
  int i;
  for (i = 0; i < 4; i++) {
    if (strcmp(name, c64u_net_chiavi[i]) == 0) {
      c64u_net[i] = value ? 1 : 0;
      return 1;
    }
  }
  if (strcmp(name, c64u_net_chiavi[4]) == 0) {
    size_t n = strcspn(value_str, "\r\n");
    snprintf(c64u_net_parola, sizeof(c64u_net_parola), "%.*s", n < sizeof(c64u_net_parola) ? (int)n : (int)sizeof(c64u_net_parola) - 1, value_str);
    return 1;
  }
  return 0;
}


static void c64u_net_da_cfg(const int *v) {
  static const unsigned char quali[4] = {C64U_CFG_NET_IDENT, C64U_CFG_NET_DMA, C64U_CFG_NET_FTP, C64U_CFG_NET_WEB};
  int i, cambia = 0;
  for (i = 0; i < 4; i++) {
    if (v[quali[i]] >= 0 && v[quali[i]] != c64u_net[i]) {
      c64u_net[i] = v[quali[i]] ? 1 : 0;
      cambia = 1;
    }
  }
  if (cambia) {
    c64u_net_applica();
  }
}

static void c64u_net_rileggi(int *v) {
  if (c64u_net_voce[0] != NULL) {
    v[C64U_CFG_NET_IDENT] = c64u_net[0];
    v[C64U_CFG_NET_DMA] = c64u_net[1];
    v[C64U_CFG_NET_FTP] = c64u_net[2];
    v[C64U_CFG_NET_WEB] = c64u_net[3];
  }
}



static int c64u_595_salvati[C64U_CFG_QUANTE];
static int c64u_595_foto = 0;
static int c64u_595_quadri = 0;
static int c64u_595_armata = 0;
static int c64u_595_attesa = 0;
static int c64u_595_salto = -1;
static int c64u_595_modello[2];
static int c64u_595_cartuccia = 0;


extern void emux_c64u_kernal_nome(char *nome, size_t max) __attribute__((weak));
extern int emux_c64u_kernal_rimetti(const char *nome) __attribute__((weak));
static char c64u_678_kernal[MAX_STR_VAL_LEN];
static char c64u_678_parola[sizeof(c64u_net_parola)];

static void c64u_595_fotografa(void) {
  if (c64u_net_voce[0] != NULL) {
    c64u_519_rileggi(c64u_595_salvati);
    c64u_596_fotografa();
    if (emux_c64u_kernal_nome != NULL) {
      emux_c64u_kernal_nome(c64u_678_kernal, sizeof(c64u_678_kernal));
    }
    memcpy(c64u_678_parola, c64u_net_parola, sizeof(c64u_678_parola));
    c64u_595_foto = 1;
  }
}





static void c64u_678_dal_flash(struct menu_item *item) {
  int v[C64U_CFG_QUANTE];
  int r;

  (void)item;
  if (!c64u_595_foto) {
    c64u_595_fotografa();
  }
  memcpy(v, c64u_595_salvati, sizeof(v));
  v[C64U_CFG_CARTUCCIA] = -1;
  v[C64U_CFG_KERNAL] = -1;
  r = c64u_449_applica(v);
  if (emux_c64u_kernal_rimetti != NULL && emux_c64u_kernal_rimetti(c64u_678_kernal)) {
    printf("[C64U] Reset from Flash: torna il kernal %s\n", c64u_678_kernal);
  }
  c64u_pre_img_metti(1, "");
  if (strcmp(c64u_678_parola, c64u_net_parola) != 0) {
    c64u_net_parola_metti(c64u_678_parola);
    if (c64u_net_voce[4] != NULL) {
      snprintf(c64u_net_voce[4]->str_value, sizeof(c64u_net_voce[4]->str_value), "%s", c64u_net_parola);
      c64u_net_voce[4]->value = (int)strlen(c64u_net_voce[4]->str_value);
    }
  }
  c64u_519_passati = -1;
  c64u_519_da_dire = 0;
  printf("[C64U] Reset from Flash: %d\n", r);
  overlay_avviso(r < 0 ? "SYSTEM MODE CANNOT CHANGE NOW" : "SAVED SETTINGS ARE BACK");
}

static int c64u_595_testata(const char *percorso, unsigned char *t, int n) {
  FILE *f = fopen(percorso, "rb");
  int letti = 0;
  if (f != NULL) {
    letti = (int)fread(t, 1, (size_t)n, f);
    fclose(f);
  }
  return letti == n;
}


static int c64u_595_avvia(const char *file, int come) {
  static char percorso[C64U_FA_NOME];
  unsigned char t[16];
  int e;

  snprintf(percorso, sizeof(percorso), "%s", file);
  if (come == 2 && (!c64u_595_testata(percorso, t, 16) || memcmp(t, "C64 CARTRIDGE", 13) != 0)) {
    return -1;
  }
  if (come == 3 && !c64u_595_testata(percorso, t, 3)) {
    return -1;
  }
  avvia_prepara(percorso, come != 2 && come != 3);
  e = come == 1 || come == 2 ? emux_autostart_file(percorso) : emux_load_prg_file(percorso);
  if (e < 0) {
    return -1;
  }
  {
    extern void c64u_dos_dalla_rete(void) __attribute__((weak));

    if (c64u_dos_dalla_rete != NULL) {
      c64u_dos_dalla_rete();
    }
  }
  c64u_595_cartuccia = come == 2;
  c64u_595_salto = come == 3 ? t[0] | t[1] << 8 : -1;
  if (ui_enabled) {
    ui_pop_all_and_toggle();
  }
  return 0;
}


static int c64u_595_sid(const char *file, int brano) {
  unsigned char t[16];
  if (!c64u_595_testata(file, t, 16) || (memcmp(t, "PSID", 4) != 0 && memcmp(t, "RSID", 4) != 0)) {
    return -1;
  }
  if (brano < 0 || brano > (t[14] << 8 | t[15])) {
    return -2;
  }
  sid_lista_ferma();
  if (sid_carica_ora(file) < 0) {
    return -1;
  }
  if (brano > 0 && brano != emux_sid_quale_brano()) {
    emux_sid_brano(brano - emux_sid_quale_brano());
  }
  if (ui_enabled) {
    ui_pop_all_and_toggle();
  }
  return 0;
}

static int c64u_595_monta(int unita, const char *file, int come) {
  static const char *const note[] = {"d64", "d67", "d71", "d81", "g64", "g71", "x64", "p64", "nib"};
  static char percorso[2][C64U_FA_NOME];
  char nome[MAX_STR_VAL_LEN];
  const char *b = strrchr(file, '/');
  const int modello = come >> 1;
  unsigned i;

  if (unita != 8 && unita != 9) {
    return -1;
  }
  snprintf(percorso[unita - 8], sizeof(percorso[0]), "%s", file);
  snprintf(nome, sizeof(nome), "%s", b != NULL ? b + 1 : file);
  for (i = 0; i < sizeof(note) / sizeof(note[0]) && !estensione_e(nome, note[i]); i++) {
  }
  if (i == sizeof(note) / sizeof(note[0])) {
    snprintf(nome, sizeof(nome), "disk.%s", modello == 1581 ? "d81" : modello == 1571 ? "d71" : "d64");
  }
  if (attacca_dal_menu(unita, 0, nome, percorso[unita - 8]) < 0) {
    return -1;
  }
  if ((come & 1) && c64u_rete_sola_lettura != NULL) {
    c64u_rete_sola_lettura(unita);
  }
  return 0;
}


static int c64u_595_drive(int unita, int cosa) {
  int ora = 0, serve;

  if (unita != 8 && unita != 9) {
    return -1;
  }
  emux_get_int_1(Setting_DriveNType, &ora, unita);
  if (cosa == 2 || (cosa == 1 && ora != 0)) {
    if (c64u_rete_drive_reset != NULL) {
      c64u_rete_drive_reset(unita);
    }
    return 0;
  }


  if (emux_is_real_drive(unita)) {
    return 0;
  }
  if (cosa == 0) {
    if (ora != 0) {
      c64u_595_modello[unita - 8] = ora;
    }
    serve = 0;
  } else if (cosa == 1) {
    serve = c64u_595_modello[unita - 8] != 0 ? c64u_595_modello[unita - 8] : DRIVE_MOD_1541II;
  } else {
    serve = cosa == 1541 && (ora == 1540 || ora == DRIVE_MOD_1541II) ? ora : cosa;
  }
  if (serve != ora) {
    emux_leave_real_drive(unita);
    emux_use_emulated_drive(unita);
    emux_set_int_1(Setting_DriveNType, serve, unita);
    emux_refresh_drive_items(unita);
  }
  return 0;
}

static int c64u_595_fa(struct c64u_fa *f) {
  const char *nome;
  int m;

  switch (f->cosa) {
  case C64U_FA_RESET:
    emu_c64u_in_pausa = 0;
    if (!f->a && c64u_595_cartuccia && emux_c64u_cartuccia_via != NULL) {
      emux_sid_lascia_la_porta();
      if (emux_c64u_cartuccia_via()) {
        automatici_finiti(1, "reboot dalla rete");
      }
    }
    if (!f->a) {
      c64u_595_cartuccia = 0;
    }
    menu_machine_reset(f->a ? 1   : 0  , 0  );
    return 0;
  case C64U_FA_PAUSA:
    emu_c64u_in_pausa = f->a && !ui_enabled;
    return 0;
  case C64U_FA_MENU:
    ui_pop_all_and_toggle();
    return 0;
  case C64U_FA_SPEGNI:
    spegni();
    return -1;
  case C64U_FA_SCRIVI:
  case C64U_FA_LEGGI:
    return c64u_rete_memoria != NULL ? c64u_rete_memoria(f->cosa == C64U_FA_SCRIVI, f->a, f->dati, f->n) : -1;
  case C64U_FA_REU:
    return c64u_rete_reu != NULL ? c64u_rete_reu(f->a, f->dati, f->n) : -1;
  case C64U_FA_AVVIA:
    return c64u_595_avvia(f->nome, (int)f->a);
  case C64U_FA_SID:
    return c64u_595_sid(f->nome, (int)f->a);
  case C64U_FA_MONTA:
    return c64u_595_monta((int)f->a, f->nome, (int)f->b);
  case C64U_FA_STACCA:
    if (f->a != 8 && f->a != 9) {
      return -1;
    }
    emux_detach_disk((int)f->a);
    attached_disk_name[f->a - 8][0] = '\0';
    return 0;
  case C64U_FA_DRIVE:
    return c64u_595_drive((int)f->a, (int)f->b);
  case C64U_FA_DRIVE_CHI:
    m = 0;
    emux_get_int_1(Setting_DriveNType, &m, (int)f->a);
    f->b = (unsigned)m;
    nome = emux_disk_image_name((int)f->a);
    snprintf(f->nome, sizeof(f->nome), "%s", nome != NULL ? nome : "");
    return 0;
  case C64U_FA_CREA:
    return c64u_rete_disco_nuovo != NULL ? c64u_rete_disco_nuovo(f->nome, (int)f->a, (const char *)f->dati) : -1;
  case C64U_FA_IN_USO:
    return bmc_file_in_uso != NULL && bmc_file_in_uso(f->nome, (int)f->a) ? 1 : 0;
  case C64U_FA_CFG_LEGGI:
    if (f->n < sizeof(c64u_595_salvati)) {
      return -1;
    }
    if (f->a) {
      if (!c64u_595_foto) {
        c64u_595_fotografa();
      }
      memcpy(f->dati, c64u_595_salvati, sizeof(c64u_595_salvati));
    } else {
      c64u_519_rileggi((int *)f->dati);
    }
    return 0;
  case C64U_FA_CFG_METTI:
    if (f->n < sizeof(c64u_595_salvati)) {
      return -1;
    }
    c64u_449_applica((const int *)f->dati);
    return 0;
  case C64U_FA_CFG_PAROLA:
    if (f->a) {
      c64u_pre_img_metti((int)f->a - 1, f->nome);
    } else {
      c64u_net_parola_metti(f->nome);
    }
    return 0;
  case C64U_FA_CFG_SALVA:
    return save_settings() != 0 ? -1 : 0;
  default:
    return -1;
  }
}


void menu_c64u_rete(void) {
  struct c64u_fa *f;
  if (c64u_servizi_in_fila == NULL || !c64u_servizi_in_fila()) {
    return;
  }
  while ((f = c64u_servizi_prendi()) != NULL) {
    const int avvio = f->cosa == C64U_FA_AVVIA && !ui_enabled;



    f->esito = c64u_595_fa(f);
    c64u_servizi_fatta(f);
    if (avvio) {
      break;
    }
  }
}

static void c64u_595_trap(uint16_t addr, void *data) {
  c64u_595_armata = 0;
  menu_c64u_rete();
  if (emu_c64u_in_pausa) {
    emu_c64u_pausa_trap(addr, data);
  }
}


static void c64u_595_quadro(void) {
  if (c64u_net_voce[0] == NULL) {
    return;
  }
  if (!c64u_595_foto && ++c64u_595_quadri > 300) {
    c64u_595_fotografa();
  }
  if (c64u_595_salto >= 0 && c64u_rete_avvio_in_corso != NULL && !c64u_rete_avvio_in_corso()) {
    char t[16];
    snprintf(t, sizeof(t), "SYS%d\r", c64u_595_salto);
    c64u_595_salto = -1;
    if (c64u_rete_batti != NULL) {
      c64u_rete_batti(t);
    }
  }
  if (c64u_595_armata > 0) {
    c64u_595_armata--;
    return;
  }
  if (!c64u_servizi_in_fila()) {
    c64u_595_attesa = 0;
    return;
  }

  if (c64u_rete_avvio_in_corso != NULL && c64u_rete_avvio_in_corso() && c64u_595_attesa < 250) {
    c64u_595_attesa++;
    return;
  }
  c64u_595_armata = 10;
  emux_trap_main_loop(c64u_595_trap, NULL);
}
