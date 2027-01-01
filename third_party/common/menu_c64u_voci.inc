/*
 * menu_c64u_voci.inc - the other items of the .CFG files of the C64 Ultimate.
 *
 * They work as in the firmware of the 1541 Ultimate and of the C64 Ultimate by
 * Gideon Zweijtzer (GPL v3, github.com/GideonZ/1541ultimate).
 */



#define MENU_C64U_PRELOAD 25939
#define MENU_C64U_PRELOAD_IMG 25940
#define MENU_C64U_PRELOAD_DA 25941
#define MENU_C64U_PRELOAD_QUESTO 25942
#define C64U_PRELOAD_FABBRICA "/Usb0/preload.reu"

static struct menu_item *c64u_324_cartella(struct menu_item *padre, const char *nome);
static int c64u_324_stacca(struct menu_item *padre, struct menu_item *voce);
static void c64u_324_metti(struct menu_item *padre, struct menu_item *voce, struct menu_item *prima);
extern int c64u_reu_preload(int salva, char *detto, size_t max) __attribute__((weak));
extern const char *c64u_dos_volume_dove(int n) __attribute__((weak));

static int c64u_pre = 0;
static int c64u_pre_da = 0;
static char c64u_pre_img[MAX_STR_VAL_LEN] = C64U_PRELOAD_FABBRICA;
static char c64u_pre_img_salvata[MAX_STR_VAL_LEN] = C64U_PRELOAD_FABBRICA;
static struct menu_item *c64u_pre_voce[3];
static int c64u_pre_quadri = 0;


const char *menu_c64u_reu_immagine(void) {
  return c64u_pre_img;
}

unsigned int menu_c64u_reu_da(void) {
  return c64u_pre_da > 0 ? 0x10000u << c64u_pre_da : 0;
}

static void c64u_pre_mostra(void) {
  if (c64u_pre_voce[0] == NULL) {
    return;
  }
  c64u_pre_voce[0]->value = c64u_pre;
  snprintf(c64u_pre_voce[1]->str_value, sizeof(c64u_pre_voce[1]->str_value), "%s", c64u_pre_img);
  c64u_pre_voce[1]->value = (int)strlen(c64u_pre_voce[1]->str_value);
  c64u_pre_voce[2]->value = c64u_pre_da;
}


static void c64u_pre_img_metti(int quale, const char *percorso) {
  char p[sizeof(c64u_pre_img)];
  snprintf(p, sizeof(p), "%s", quale == 1 ? c64u_pre_img_salvata : quale == 2 ? C64U_PRELOAD_FABBRICA : percorso);
  memcpy(c64u_pre_img, p, sizeof(c64u_pre_img));
  c64u_pre_mostra();
}

static void c64u_596_fotografa(void) {
  memcpy(c64u_pre_img_salvata, c64u_pre_img, sizeof(c64u_pre_img_salvata));
}


static void c64u_596_testi(const struct c64u_cfg *c) {
  if (c->parola_c_e) {
    c64u_net_parola_metti(c->parola);
  }
  if (c->preload_c_e) {
    c64u_pre_img_metti(0, c->preload);
  }
}

static void c64u_pre_cambiato(struct menu_item *item) {
  switch (item->id) {
  case MENU_C64U_PRELOAD:
    c64u_pre = item->value ? 1 : 0;
    break;
  case MENU_C64U_PRELOAD_IMG:
    c64u_pre_img_metti(0, item->str_value);
    break;
  case MENU_C64U_PRELOAD_DA:
    c64u_pre_da = item->value;
    break;
  }
}


static void c64u_596_voci(struct menu_item *root) {
  static const char *const misure[9] = {"0 KB", "128 KB", "256 KB", "512 KB", "1 MB", "2 MB", "4 MB", "8 MB", "16 MB"};
  struct menu_item *f, *dopo;
  int i;

  memset(c64u_pre_voce, 0, sizeof(c64u_pre_voce));
  if (!emux_c64u || emux_machine_class != BMC64_MACHINE_CLASS_C64 || c64u_reu_preload == NULL || (f = c64u_324_cartella(root, "Ram Expansion Unit (REU)")) == NULL) {
    return;
  }
  dopo = c64u_324_cartella(f, "Ram Image (optional)");
  c64u_pre_voce[0] = ui_menu_add_multiple_choice(MENU_C64U_PRELOAD, f, "REU Preload");
  c64u_pre_voce[0]->num_choices = 2;
  strcpy(c64u_pre_voce[0]->choices[0], "Disabled");
  strcpy(c64u_pre_voce[0]->choices[1], "Enabled");
  c64u_pre_voce[0]->choice_ints[1] = 1;
  c64u_pre_voce[1] = ui_menu_add_text_field_limit(MENU_C64U_PRELOAD_IMG, f, "REU Preload Image", c64u_pre_img, MAX_STR_VAL_LEN - 1);
  c64u_pre_voce[1]->textfield_right_aligned = 1;
  c64u_pre_voce[1]->textfield_suggerimento = "RETURN on a .reu file sets it";
  c64u_pre_voce[2] = ui_menu_add_multiple_choice(MENU_C64U_PRELOAD_DA, f, "REU Preload Offset");
  c64u_pre_voce[2]->num_choices = 9;
  for (i = 0; i < 9; i++) {
    strcpy(c64u_pre_voce[2]->choices[i], misure[i]);
    c64u_pre_voce[2]->choice_ints[i] = i;
  }
  for (i = 0; i < 3; i++) {
    c64u_pre_voce[i]->on_value_changed = c64u_pre_cambiato;
    if (dopo != NULL && c64u_324_stacca(f, c64u_pre_voce[i])) {
      c64u_324_metti(f, c64u_pre_voce[i], dopo);
    }
  }
  c64u_pre_mostra();
}

static void c64u_596_salva(FILE *fp) {
  if (c64u_pre_voce[0] == NULL) {
    return;
  }
  fprintf(fp, "c64u_reu_preload=%d\nc64u_reu_image=%s\nc64u_reu_offset=%d\n", c64u_pre, c64u_pre_img, c64u_pre_da);
}


static int c64u_596_chiave(const char *name, const char *value_str, int value) {
  if (strcmp(name, "c64u_reu_preload") == 0) {
    c64u_pre = value ? 1 : 0;
  } else if (strcmp(name, "c64u_reu_image") == 0) {
    size_t n = strcspn(value_str, "\r\n");
    snprintf(c64u_pre_img, sizeof(c64u_pre_img), "%.*s", n < sizeof(c64u_pre_img) ? (int)n : (int)sizeof(c64u_pre_img) - 1, value_str);
    memcpy(c64u_pre_img_salvata, c64u_pre_img, sizeof(c64u_pre_img_salvata));
  } else if (strcmp(name, "c64u_reu_offset") == 0) {
    c64u_pre_da = value >= 0 && value <= 8 ? value : 0;
  } else {
    return 0;
  }
  c64u_pre_mostra();
  return 1;
}



static void c64u_596_quadro(void) {
  static const short quando[5] = {1, 50, 150, 300, 500};
  char detto[320], avviso[40];
  int i, n;

  if (c64u_pre_quadri < 0 || c64u_pre_voce[0] == NULL) {
    return;
  }
  c64u_pre_quadri++;
  for (i = 0; i < 5 && quando[i] != c64u_pre_quadri; i++) {
  }
  if (i == 5) {
    return;
  }
  if (!c64u_pre || c64u_firmware) {
    c64u_pre_quadri = -1;
    return;
  }
  n = c64u_reu_preload(0, detto, sizeof(detto));
  printf("[C64U] REU Preload: %s (%d)\n", detto, n);
  if (n == -1 && i < 4) {
    return;
  }
  c64u_pre_quadri = -1;
  if (n > 0) {
    snprintf(avviso, sizeof(avviso), "REU PRELOAD: %d KB", (n + 1023) / 1024);
  } else {
    snprintf(avviso, sizeof(avviso), "REU PRELOAD: %s", n == -2 ? "THE REU IS OFF" : n == -1 ? "FILE NOT FOUND" : "NOTHING LOADED");
  }
  overlay_avviso(avviso);
}


static int c64u_596_percorso(const char *scheda, char *t, size_t max) {
  static const char *const volumi[4] = {"SD", "Usb0", "Usb1", "Usb2"};
  char qui[MAX_STR_VAL_LEN + 80];
  int v;

  snprintf(qui, sizeof(qui), "%s%s", scheda[0] == '/' ? "SD:" : "", scheda);
  for (v = 0; v < 4 && c64u_dos_volume_dove != NULL; v++) {
    const char *base = c64u_dos_volume_dove(v);
    const size_t l = strlen(base);
    if (l > 0 && strncasecmp(qui, base, l) == 0 && qui[l] == '/') {
      return (size_t)snprintf(t, max, "/%s%s", volumi[v], qui + l) < max;
    }
  }
  return (size_t)snprintf(t, max, "%s", qui) < max;
}


static void c64u_596_questo(struct menu_item *item) {
  struct menu_item *root, *b;
  char p[sizeof(c64u_pre_img)];

  ui_pop_menu();
  if (!c64u_596_percorso(c64u_reu_file, p, sizeof(p))) {
    ui_error("The path is too long");
    return;
  }
  c64u_pre_img_metti(0, p);
  printf("[C64U] REU Preload Image: '%s'\n", c64u_pre_img);
  root = ui_push_menu(35, c64u_pre ? 2 : 3);
  if (root == NULL) {
    return;
  }
  b = ui_menu_add_button(MENU_C64U_REU_OK, root, "Set as REU Preload Image");
  b->on_value_changed = c64u_reu_letto;
  if (!c64u_pre) {
    b = ui_menu_add_button(MENU_C64U_REU_OK, root, "(REU Preload is Disabled)");
    b->on_value_changed = c64u_reu_letto;
  }
  b = ui_menu_add_button(MENU_C64U_REU_OK, root, "OK");
  b->on_value_changed = c64u_reu_letto;
}



static void c64u_596_voce_mouse(int id, int valore) {
  struct menu_item *v = menu_radice != NULL ? ui_find_item_by_id(menu_radice->first_child, id) : NULL;
  int k;

  if (v == NULL) {
    return;
  }
  if (v->type != MULTIPLE_CHOICE) {
    v->value = valore;
    return;
  }
  for (k = 0; k < v->num_choices; k++) {
    if (v->choice_ints[k] == valore) {
      v->value = k;
    }
  }
}

static void c64u_596_mouse(int modo, int sensibilita) {
  int ora = -1, serve;

  if (modo == 1 || modo == 3) {
    serve = modo == 3 ? BMX_MOUSE_TYPE_MICROMYS : BMX_MOUSE_TYPE_1351;
    emux_get_int(Setting_MouseType, &ora);
    if (ora != serve) {
      emux_set_int(Setting_MouseType, serve);
      c64u_596_voce_mouse(MENU_MOUSE_TYPE, serve);
    }
  }
  if (sensibilita >= 1 && sensibilita <= 16) {
    serve = (sensibilita * 25 + 1) / 2;
    ora = -1;
    emux_get_int(Setting_MouseSensitivity, &ora);
    if ((ora * 2 + 12) / 25 != sensibilita) {
      emux_set_int(Setting_MouseSensitivity, serve);
      c64u_596_voce_mouse(MENU_MOUSE_SENSITIVITY, serve);
    }
  }
}




static void c64u_596_drive(int unita, int acceso, int tipo) {
  static const short modelli[3] = {1541, DRIVE_MOD_1571, DRIVE_MOD_1581};
  int ora = 0;

  if ((acceso < 0 && tipo < 0) || emux_is_real_drive(unita)) {
    return;
  }
  emux_get_int_1(Setting_DriveNType, &ora, unita);
  if (ora == 0) {
    if (tipo > 0 || (tipo == 0 && c64u_595_modello[unita - 8] != 1540 && c64u_595_modello[unita - 8] != 1541)) {
      c64u_595_modello[unita - 8] = tipo == 0 ? DRIVE_MOD_1541II : modelli[tipo];
    }
    if (acceso == 1) {
      c64u_595_drive(unita, 1);
    }
    return;
  }
  if (tipo >= 0) {
    c64u_595_drive(unita, modelli[tipo]);
  }
  if (acceso == 0) {
    c64u_595_drive(unita, 0);
  }
}



static void stampante_da_cfg(int accesa, int uscita);
static void stampante_per_cfg(int *accesa, int *uscita);

static void c64u_596_da_cfg(const int *v) {
  if (c64u_pre_voce[0] != NULL) {
    if (v[C64U_CFG_REU_PRELOAD] >= 0) {
      c64u_pre = v[C64U_CFG_REU_PRELOAD] ? 1 : 0;
    }
    if (v[C64U_CFG_REU_DA] >= 0 && v[C64U_CFG_REU_DA] <= 8) {
      c64u_pre_da = v[C64U_CFG_REU_DA];
    }
    c64u_pre_mostra();
  }
  c64u_596_mouse(v[C64U_CFG_MOUSE_MODO], v[C64U_CFG_MOUSE_SENS]);
  c64u_596_drive(8, v[C64U_CFG_DRIVE_A], v[C64U_CFG_TIPO_A]);
  c64u_596_drive(9, v[C64U_CFG_DRIVE_B], v[C64U_CFG_TIPO_B]);
  stampante_da_cfg(v[C64U_CFG_STAMPANTE], v[C64U_CFG_STAMPA]);
}

static void c64u_596_rileggi(int *v) {
  static const unsigned char dove[2][2] = {{C64U_CFG_DRIVE_A, C64U_CFG_TIPO_A}, {C64U_CFG_DRIVE_B, C64U_CFG_TIPO_B}};
  int k, ora;

  if (c64u_pre_voce[0] != NULL) {
    v[C64U_CFG_REU_PRELOAD] = c64u_pre;
    v[C64U_CFG_REU_DA] = c64u_pre_da;
  }
  ora = -1;
  emux_get_int(Setting_MouseType, &ora);
  v[C64U_CFG_MOUSE_MODO] = ora == BMX_MOUSE_TYPE_1351 ? 1 : ora == BMX_MOUSE_TYPE_MICROMYS ? 3 : C64U_CFG_NON_PRESA;
  ora = 0;
  emux_get_int(Setting_MouseSensitivity, &ora);
  ora = (ora * 2 + 12) / 25;
  v[C64U_CFG_MOUSE_SENS] = ora < 1 ? 1 : ora > 16 ? 16 : ora;
  stampante_per_cfg(&v[C64U_CFG_STAMPANTE], &v[C64U_CFG_STAMPA]);
  for (k = 0; k < 2; k++) {
    if (emux_is_real_drive(8 + k)) {
      continue;
    }
    ora = 0;
    emux_get_int_1(Setting_DriveNType, &ora, 8 + k);
    v[dove[k][0]] = ora != 0;
    if (ora == 0) {
      ora = c64u_595_modello[k] != 0 ? c64u_595_modello[k] : DRIVE_MOD_1541II;
    }
    v[dove[k][1]] = ora == 1540 || ora == 1541 || ora == DRIVE_MOD_1541II ? 0 : ora == 1570 || ora == DRIVE_MOD_1571 || ora == DRIVE_MOD_1571CR ? 1 : ora == DRIVE_MOD_1581 ? 2 : C64U_CFG_NON_PRESA;
  }
}



static void c64u_596_dopo_il_cfg(const char *percorso, const int *v) {
  int prima = -1, dopo = -1;

  if (v[C64U_CFG_DRIVE_A] < 0 && v[C64U_CFG_TIPO_A] < 0) {
    return;
  }
  emux_get_int_1(Setting_DriveNType, &prima, 8);
  modello_secondo_immagine(percorso, 8);
  emux_get_int_1(Setting_DriveNType, &dopo, 8);
  if (prima != dopo) {
    c64u_519_chiesti[C64U_CFG_DRIVE_A] = c64u_519_chiesti[C64U_CFG_TIPO_A] = -1;
  }
}



struct c64u_596_testo {
  char *t;
  size_t max, n;
};


static void c64u_596_riga(int tipo, const char *testo, void *ctx) {
  struct c64u_596_testo *l = (struct c64u_596_testo *)ctx;
  if (tipo == 2 && l->n + strlen(testo) + 2 <= l->max) {
    l->n += (size_t)snprintf(l->t + l->n, l->max - l->n, "%s\n", testo);
  }
}


static int c64u_596_carica_cfg(const char *percorso, char *detto, size_t max) {
  struct c64u_596_testo l = {detto, max, 0};
  struct c64u_cfg c;
  int r = 0;

  if (c64u_cfg_leggi(percorso, &c, c64u_596_riga, &l) != 0) {
    return -1;
  }
  if (c.messe > 0) {
    r = c64u_449_applica(c.valore);
  }
  c64u_596_testi(&c);
  c64u_519_registra(percorso, "la Command Interface (LOAD_CONFIG)", c.valore, r);
  return c.errori > 0 ? 1 : 0;
}


static int c64u_596_scambia(int unita) {
  char via[C64U_FA_NOME];
  const char *montato = emux_disk_image_name(unita);
  char *nome;
  char prima, cima, fondo, c;
  int i;
  FILE *f;

  if (montato == NULL || strlen(montato) >= sizeof(via)) {
    return 0;
  }
  strcpy(via, montato);
  nome = strrchr(via, '/');
  nome = nome != NULL ? nome + 1 : via;
  for (i = (int)strlen(nome) - 5; i >= 0; i--) {
    const unsigned char x = (unsigned char)nome[i], d = (unsigned char)nome[i + 1], s = i > 0 ? (unsigned char)nome[i - 1] : ' ';
    if ((isdigit(x) && !isdigit(d)) || (isalpha(x) && !isalpha(d) && !isalpha(s))) {
      break;
    }
  }
  if (i < 0) {
    return 0;
  }
  prima = nome[i];
  cima = isdigit((unsigned char)prima) ? '0' : prima >= 'a' ? 'a' : 'A';
  fondo = isdigit((unsigned char)prima) ? '9' : prima >= 'a' ? 'z' : 'Z';
  for (c = prima == fondo ? cima : prima + 1; c != prima; c = c == fondo ? cima : c + 1) {
    nome[i] = c;
    f = fopen(via, "rb");
    if (f != NULL) {
      fclose(f);
      return c64u_595_monta(unita, via, 0);
    }
  }
  return 0;
}


int menu_c64u_uci(int cosa, int unita, const char *percorso, char *detto, size_t max) {
  struct c64u_fa f;

  memset(&f, 0, sizeof(f));
  switch (cosa) {
  case 0x05:
    f.cosa = C64U_FA_MENU;
    return c64u_595_fa(&f);
  case 0x06:
    f.cosa = C64U_FA_RESET;
    return c64u_595_fa(&f);
  case 0x30:
  case 0x32:
    return c64u_595_drive(cosa == 0x30 ? 8 : 9, 1);
  case 0x31:
  case 0x33:
    return c64u_595_drive(cosa == 0x31 ? 8 : 9, 0);
  case 0x50:
    return c64u_596_carica_cfg(percorso, detto, max);
  case 0x123:
    return c64u_595_monta(unita, percorso, 0);
  case 0x124:
    f.cosa = C64U_FA_STACCA;
    f.a = (unsigned)unita;
    return c64u_595_fa(&f);
  case 0x125:
    return c64u_596_scambia(unita);
  default:
    return -100;
  }
}
