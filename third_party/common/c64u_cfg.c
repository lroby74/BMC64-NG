/*
 * c64u_cfg.c - the .CFG files of the C64 Ultimate.
 *
 * The format and the rules follow software/userinterface/configio.cc and
 * software/filetypes of the firmware of the 1541 Ultimate and of the C64
 * Ultimate by Gideon Zweijtzer (GPL v3, github.com/GideonZ/1541ultimate).
 */







#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "c64u_cfg.h"

#define RIGA_MAX 320
#define VOCE_MAX 40

static const char *const si_no[] = {"Disabled", "Enabled", NULL};
static const char *const standard[] = {"PAL", "NTSC", "PAL-60", "NTSC-50", "PAL-60/L", "NTSC-50/L", NULL};
static const char *const turbo[] = {"Off", "Manual", "C64U Turbo Registers", "TurboEnable Bit", NULL};
static const char *const velocita[] = {"1", "2", "3", "4", "6", "8", "10", "12", "14", "16", "20", "24", "32", "40", "48", "64", "77", NULL};
static const char *const reu[] = {"Disabled", "Enabled", "GeoRAM Mode", NULL};
static const char *const reu_misure[] = {"128 KB", "256 KB", "512 KB", "1 MB", "2 MB", "4 MB", "8 MB", "16 MB", NULL};
static const char *const split[] = {"Off", "1/2 (A5)", "1/2 (A6)", "1/2 (A7)", "1/2 (A8)", "1/4 (A5,A6)", "1/4 (A5,A8)", "1/4 (A7,A8)", NULL};
static const char *const pan[] = {"Left 5", "Left 4", "Left 3", "Left 2", "Left 1", "Center", "Right 1", "Right 2", "Right 3", "Right 4", "Right 5", NULL};
static const char *const filtri[] = {"8580 Lo", "8580 Hi", "6581", "6581 Alt", "U2 Low", "U2 Mid", "U2 High", NULL};
static const char *const risonanze[] = {"Low", "High", NULL};
static const char *const combinate[] = {"6581", "8580", NULL};
static const char *const digi[] = {"Off", "Low", "Medium", "High", NULL};
static const char *const no_yes[] = {"No", "Yes", NULL};
static const char *const volumi[] = {"OFF", "-42 dB", "-36 dB", "-30 dB", "-27 dB", "-24 dB", "-18 dB", "-17 dB", "-16 dB", "-15 dB", "-14 dB", "-13 dB",
                                     "-12 dB", "-11 dB", "-10 dB", "-9 dB", "-8 dB", "-7 dB", "-6 dB", "-5 dB", "-4 dB", "-3 dB", "-2 dB", "-1 dB", "0 dB",
                                     "+1 dB", "+2 dB", "+3 dB", "+4 dB", "+5 dB", "+6 dB", NULL};

static const char *const reu_inizi[] = {"0 KB", "128 KB", "256 KB", "512 KB", "1 MB", "2 MB", "4 MB", "8 MB", "16 MB", NULL};
static const char *const mouse[] = {"Cursor", "Mouse", "Mouse + Cursor", "Mouse + Wheel", NULL};
static const char *const modelli[] = {"1541", "1571", "1581", NULL};
static const char *const stampe[] = {"RAW", "ASCII", "PNG B&W", "PNG COLOR", NULL};

#include "c64u_cfg_tutte.h"

enum { SCELTA, NOME, INDIRIZZO, NUMERO };

static const struct {
  const char *sezione, *voce;
  const char *const *scelte;
  int tipo, quale;
} voci[] = {
  {"U64 Specific Settings", "System Mode", standard, SCELTA, C64U_CFG_STANDARD},
  {"U64 Specific Settings", "Turbo Control", turbo, SCELTA, C64U_CFG_TURBO},
  {"U64 Specific Settings", "CPU Speed", velocita, SCELTA, C64U_CFG_VELOCITA},
  {"U64 Specific Settings", "Badline Timing", si_no, SCELTA, C64U_CFG_BADLINE},
  {"U64 Specific Settings", "SuperCPU Detect (D0BC)", si_no, SCELTA, C64U_CFG_SCPU},
  {"C64 and Cartridge Settings", "RAM Expansion Unit", reu, SCELTA, C64U_CFG_REU},
  {"C64 and Cartridge Settings", "REU Size", reu_misure, SCELTA, C64U_CFG_REU_MISURA},
  {"C64 and Cartridge Settings", "Map Ultimate Audio $DF20-DFFF", si_no, SCELTA, C64U_CFG_AUDIO},
  {"C64 and Cartridge Settings", "Command Interface", si_no, SCELTA, C64U_CFG_UCI},
  {"C64 and Cartridge Settings", "Cartridge", NULL, NOME, C64U_CFG_CARTUCCIA},
  {"C64 and Cartridge Settings", "Kernal ROM", NULL, NOME, C64U_CFG_KERNAL},
  {"SID Addressing", "UltiSID 1 Address", NULL, INDIRIZZO, C64U_CFG_SID1},
  {"SID Addressing", "UltiSID 2 Address", NULL, INDIRIZZO, C64U_CFG_SID2},
  {"SID Addressing", "UltiSID Range Split", split, SCELTA, C64U_CFG_SPLIT},
  {"SID Addressing", "Auto Address Mirroring", si_no, SCELTA, C64U_CFG_SPECCHI},
  {"Audio Mixer", "Vol Master", volumi, SCELTA, C64U_CFG_VOL_MASTER},
  {"Audio Mixer", "Vol UltiSid 1", volumi, SCELTA, C64U_CFG_VOL1},
  {"Audio Mixer", "Vol UltiSid 2", volumi, SCELTA, C64U_CFG_VOL2},
  {"Audio Mixer", "Vol Sampler L", volumi, SCELTA, C64U_CFG_VOL_SL},
  {"Audio Mixer", "Vol Sampler R", volumi, SCELTA, C64U_CFG_VOL_SR},
  {"Audio Mixer", "Pan UltiSID 1", pan, SCELTA, C64U_CFG_PAN1},
  {"Audio Mixer", "Pan UltiSID 2", pan, SCELTA, C64U_CFG_PAN2},
  {"Audio Mixer", "Pan Sampler L", pan, SCELTA, C64U_CFG_PAN_SL},
  {"Audio Mixer", "Pan Sampler R", pan, SCELTA, C64U_CFG_PAN_SR},
  {"UltiSID Configuration", "UltiSID 1 Filter Curve", filtri, SCELTA, C64U_CFG_FILTRO},
  {"UltiSID Configuration", "UltiSID 2 Filter Curve", filtri, SCELTA, C64U_CFG_FILTRO2},
  {"UltiSID Configuration", "UltiSID 1 Filter Resonance", risonanze, SCELTA, C64U_CFG_RISONANZA1},
  {"UltiSID Configuration", "UltiSID 2 Filter Resonance", risonanze, SCELTA, C64U_CFG_RISONANZA2},
  {"UltiSID Configuration", "UltiSID 1 Combined Waveforms", combinate, SCELTA, C64U_CFG_COMBINATE1},
  {"UltiSID Configuration", "UltiSID 2 Combined Waveforms", combinate, SCELTA, C64U_CFG_COMBINATE2},
  {"UltiSID Configuration", "UltiSID 1 Digis Level", digi, SCELTA, C64U_CFG_DIGI1},
  {"UltiSID Configuration", "UltiSID 2 Digis Level", digi, SCELTA, C64U_CFG_DIGI2},
  {"U64 Specific Settings", "SID Player Autoconfig", si_no, SCELTA, C64U_CFG_PLAYER_AUTO},
  {"U64 Specific Settings", "Allow Autoconfig uses UltiSid", no_yes, SCELTA, C64U_CFG_PLAYER_US},
  {"Network Settings", "Ultimate Ident Service", si_no, SCELTA, C64U_CFG_NET_IDENT},
  {"Network Settings", "Ultimate DMA Service", si_no, SCELTA, C64U_CFG_NET_DMA},
  {"Network Settings", "FTP File Service", si_no, SCELTA, C64U_CFG_NET_FTP},
  {"Network Settings", "Web Remote Control Service", si_no, SCELTA, C64U_CFG_NET_WEB},
  {"Audio Mixer", "Vol Drive 1", volumi, SCELTA, C64U_CFG_VOL_D1},
  {"Audio Mixer", "Vol Drive 2", volumi, SCELTA, C64U_CFG_VOL_D2},
  {"Audio Mixer", "Vol Tape Read", volumi, SCELTA, C64U_CFG_VOL_TR},
  {"Audio Mixer", "Vol Tape Write", volumi, SCELTA, C64U_CFG_VOL_TW},
  {"Audio Mixer", "Pan Drive 1", pan, SCELTA, C64U_CFG_PAN_D1},
  {"Audio Mixer", "Pan Drive 2", pan, SCELTA, C64U_CFG_PAN_D2},
  {"Audio Mixer", "Pan Tape Read", pan, SCELTA, C64U_CFG_PAN_TR},
  {"Audio Mixer", "Pan Tape Write", pan, SCELTA, C64U_CFG_PAN_TW},
  {"C64 and Cartridge Settings", "REU Preload", si_no, SCELTA, C64U_CFG_REU_PRELOAD},
  {"C64 and Cartridge Settings", "REU Preload Offset", reu_inizi, SCELTA, C64U_CFG_REU_DA},
  {"U64 Specific Settings", "Mouse Mode", mouse, SCELTA, C64U_CFG_MOUSE_MODO},
  {"U64 Specific Settings", "Mouse Sensitivity", NULL, NUMERO, C64U_CFG_MOUSE_SENS},
  {"Drive A Settings", "Drive", si_no, SCELTA, C64U_CFG_DRIVE_A},
  {"Drive A Settings", "Drive Type", modelli, SCELTA, C64U_CFG_TIPO_A},
  {"Drive B Settings", "Drive", si_no, SCELTA, C64U_CFG_DRIVE_B},
  {"Drive B Settings", "Drive Type", modelli, SCELTA, C64U_CFG_TIPO_B},
  {"Printer Settings", "IEC printer", si_no, SCELTA, C64U_CFG_STAMPANTE},
  {"Printer Settings", "Output type", stampe, SCELTA, C64U_CFG_STAMPA},
};
#define VOCI ((int)(sizeof(voci) / sizeof(voci[0])))




int c64u_cfg_sezione_nostra(const char *sezione) {
  int i;
  for (i = 0; i < VOCI && strcmp(voci[i].sezione, sezione) != 0; i++) {
  }
  return i < VOCI;
}

const char *c64u_cfg_che_cosa_e(const char *sezione, int italiano) {
  static const char *const quali[][3] = {
    {"Speaker Mixer", "The speaker inside the C64 Ultimate", "l'altoparlante dentro il C64 Ultimate (i volumi di BMC64-NG sono quelli di [Audio Mixer])"},
    {"Keyboard Lighting", "The lights under the keys", "le luci sotto i tasti"},
    {"LED Strip Settings", "The lights inside the case", "le luci dentro la scatola"},
  };
  unsigned i;
  for (i = 0; i < sizeof(quali) / sizeof(quali[0]); i++) {
    if (strcmp(quali[i][0], sezione) == 0) {
      return quali[i][italiano ? 2 : 1];
    }
  }
  return "";
}


static const char *la_sua_sezione(int quale) {
  static char b[60];
  int i, k;
  for (i = 0; i < VOCI && voci[i].quale != quale; i++) {
  }
  for (k = 0; i < VOCI && k < TUTTE; k++) {
    if (strcmp(tutte[k].voce, voci[i].voce) == 0 && !c64u_cfg_sezione_nostra(tutte[k].sezione)) {
      snprintf(b, sizeof(b), "   (%s)", voci[i].sezione);
      return b;
    }
  }
  return "";
}

static const char *senza_spazi_prima(const char *s) {
  while (*s == ' ' || *s == '\t') {
    s++;
  }
  return s;
}

static int lunga_senza_spazi_dopo(const char *s) {
  int n = (int)strlen(s);
  while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t')) {
    n--;
  }
  return n;
}


static int uguali(const char *a, const char *b) {
  int la, lb;
  a = senza_spazi_prima(a);
  b = senza_spazi_prima(b);
  la = lunga_senza_spazi_dopo(a);
  lb = lunga_senza_spazi_dopo(b);
  return la == lb && strncasecmp(a, b, (size_t)la) == 0;
}


static int indirizzo(const char *v) {
  char pulito[16];
  char *fine;
  unsigned long a;
  int n;
  v = senza_spazi_prima(v);
  if (uguali(v, "Unmapped")) {
    return 0;
  }
  n = lunga_senza_spazi_dopo(v);
  if (n != 5 || v[0] != '$') {
    return -1;
  }
  memcpy(pulito, v + 1, 4);
  pulito[4] = '\0';
  a = strtoul(pulito, &fine, 16);
  if (*fine != '\0' || (a & 0x1F) != 0) {
    return -1;
  }
  if (a >= 0xD400 && a <= 0xD7E0) {
    return 1 + (int)((a - 0xD400) >> 5);
  }
  if (a >= 0xDE00 && a <= 0xDFE0) {
    return 33 + (int)((a - 0xDE00) >> 5);
  }
  return -1;
}


static const char *sezione_di_qui(const char *nome) {
  int i;
  if (strcasecmp(nome, "C64U Specific Settings") == 0) {
    return "U64 Specific Settings";
  }
  for (i = 0; i < TUTTE; i++) {
    if (strcasecmp(tutte[i].sezione, nome) == 0) {
      return tutte[i].sezione;
    }
  }
  return NULL;
}


static int fra_le_scelte(const char *valore, const char *scelte) {
  char una[80];
  size_t n;
  while (scelte != NULL && *scelte != '\0') {
    n = strcspn(scelte, "|");
    if (n < sizeof(una)) {
      memcpy(una, scelte, n);
      una[n] = '\0';
      if (uguali(valore, una)) {
        return 1;
      }
    }
    scelte += n + (scelte[n] == '|');
  }
  return 0;
}


static int un_numero(const char *sezione, const char *voce, const char *valore) {
  char *fine;
  const long n = strtol(valore, &fine, 10);
  int i;
  if (fine == valore) {
    return -1;
  }
  for (i = 0; i < TUTTE && !(strcmp(tutte[i].sezione, sezione) == 0 && strcmp(tutte[i].voce, voce) == 0); i++) {
  }
  return i < TUTTE && n >= tutte[i].minimo && n <= tutte[i].massimo ? (int)n : -1;
}

struct lettura {
  struct c64u_cfg *c;
  c64u_cfg_riga riga;
  void *ctx;
};

static void di(struct lettura *l, int tipo, const char *testo) {
  if (tipo == 0) {
    l->c->messe++;
  } else if (tipo == 1) {
    l->c->altrove++;
  } else if (tipo == 3) {
    l->c->ignorate++;
  } else {
    l->c->errori++;
  }
  if (l->riga != NULL) {
    l->riga(tipo, testo, l->ctx);
  }
}


static void leggi_voce(struct lettura *l, const char *sezione, const char *linea, int numero) {
  char voce[VOCE_MAX + 1];
  char testo[RIGA_MAX + 64];
  const char *valore = NULL;
  const char *nome;
  int i, k, v;

  l->c->voce = -1;
  for (i = 0; linea[i] != '\0' && i < VOCE_MAX; i++) {
    if (linea[i] == '=') {
      valore = linea + i + 1;
      break;
    }
    voce[i] = linea[i];
  }
  voce[i] = '\0';
  voce[lunga_senza_spazi_dopo(voce)] = '\0';
  nome = senza_spazi_prima(voce);
  if (*nome == '\0') {
    snprintf(testo, sizeof(testo), "Line %d: No item name.", numero);
    di(l, 2, testo);
    return;
  }
  if (valore == NULL) {
    snprintf(testo, sizeof(testo), "Line %d: No value given for item '%s'.", numero, nome);
    di(l, 2, testo);
    return;
  }
  for (i = 0; i < VOCI && !(strcmp(voci[i].sezione, sezione) == 0 && strcasecmp(voci[i].voce, nome) == 0); i++) {
  }
  snprintf(testo, sizeof(testo), "%s=%s", nome, valore);
  if (strcmp(sezione, "Network Settings") == 0 && strcasecmp(nome, "Network Password") == 0) {
    snprintf(l->c->parola, sizeof(l->c->parola), "%.31s", valore);
    l->c->parola_c_e = 1;
    di(l, 0, valore[0] != '\0' ? "Network Password=***" : "Network Password=");
    return;
  }
  if (strcmp(sezione, "C64 and Cartridge Settings") == 0 && strcasecmp(nome, "REU Preload Image") == 0) {
    snprintf(l->c->preload, sizeof(l->c->preload), "%s", valore);
    l->c->preload_c_e = 1;
    di(l, 0, testo);
    return;
  }
  if (i == VOCI) {

    for (i = 0; i < TUTTE && !(strcmp(tutte[i].sezione, sezione) == 0 && strcasecmp(tutte[i].voce, nome) == 0); i++) {
    }
    if (i == TUTTE) {
      snprintf(testo, sizeof(testo), "Line %d: Item '%s' not found in this store [%s].", numero, nome, sezione);
      di(l, 2, testo);
    } else if (tutte[i].tipo == 'S' && !fra_le_scelte(valore, tutte[i].scelte)) {
      snprintf(testo, sizeof(testo), "Line %d: Value '%s' is not a valid choice for item %s", numero, valore, tutte[i].voce);
      di(l, 2, testo);
    } else {
      di(l, 3, testo);
    }
    return;
  }
  l->c->voce = voci[i].quale;
  v = -1;
  if (voci[i].tipo == NOME) {
    v = valore[0] != '\0';
  } else if (voci[i].tipo == INDIRIZZO) {
    v = indirizzo(valore);
  } else if (voci[i].tipo == NUMERO) {
    v = un_numero(voci[i].sezione, voci[i].voce, valore);
  } else {
    for (k = 0; voci[i].scelte[k] != NULL; k++) {
      if (uguali(valore, voci[i].scelte[k])) {
        v = k;
        break;
      }
    }
  }
  if (v < 0) {
    snprintf(testo, sizeof(testo), "Line %d: Value '%s' is not a valid choice for item %s", numero, valore, voci[i].voce);
    di(l, 2, testo);
    return;
  }
  if (voci[i].tipo == NOME && v == 1) {
    l->c->valore[voci[i].quale] = -1;
    di(l, 1, testo);
    return;
  }
  if (voci[i].quale == C64U_CFG_MOUSE_MODO && (v == 0 || v == 2)) {
    l->c->valore[voci[i].quale] = -1;
    di(l, 3, testo);
    return;
  }
  l->c->valore[voci[i].quale] = v;
  di(l, 0, testo);
}

int c64u_cfg_leggi(const char *percorso, struct c64u_cfg *c, c64u_cfg_riga riga, void *ctx) {
  struct lettura l;
  char linea[RIGA_MAX];
  char testo[RIGA_MAX + 64];
  const char *sezione = NULL;
  int numero = 0;
  int n = 0, troppo = 0, i, k;
  FILE *f;

  for (i = 0; i < C64U_CFG_QUANTE; i++) {
    c->valore[i] = -1;
  }
  c->messe = c->altrove = c->ignorate = c->errori = 0;
  c->riga = 0;
  c->voce = -1;
  c->sezione = NULL;
  c->parola_c_e = 0;
  c->parola[0] = '\0';
  c->preload_c_e = 0;
  c->preload[0] = '\0';
  l.c = c;
  l.riga = riga;
  l.ctx = ctx;
  f = fopen(percorso, "rb");
  if (f == NULL) {
    return -1;
  }
  for (;;) {
    k = fgetc(f);
    if (k == EOF) {
      c->riga = numero + 1;
      c->voce = -1;
      if (troppo) {
        snprintf(testo, sizeof(testo), "Line %d: Line too long.", numero + 1);
        di(&l, 2, testo);
      } else if (n > 0) {
        linea[n] = '\0';
        if (linea[0] != '#' && linea[0] != ';') {
          snprintf(testo, sizeof(testo), "Line %d has no line end: not read, as on the C64U", numero + 1);
          di(&l, 1, testo);
        }
      }
      break;
    }
    if (k == 0x0D) {
      continue;
    }
    if (k != 0x0A) {
      if (n < RIGA_MAX - 1) {
        linea[n++] = (char)k;
      } else {
        troppo = 1;
      }
      continue;
    }
    linea[n] = '\0';
    numero++;
    c->riga = numero;
    c->voce = -1;
    i = n;
    n = 0;
    if (troppo) {
      troppo = 0;
      snprintf(testo, sizeof(testo), "Line %d: Line too long.", numero);
      di(&l, 2, testo);
      if (linea[0] == '[') {
        sezione = NULL;
      }
      continue;
    }
    if (linea[0] == '#' || linea[0] == ';' || i == 0) {
      continue;
    }
    if (linea[0] == '[') {
      char *fine = strchr(linea, ']');
      sezione = NULL;
      if (fine != NULL) {
        *fine = '\0';
        sezione = sezione_di_qui(linea + 1);
        if (sezione == NULL) {
          snprintf(testo, sizeof(testo), "Line %d: Store name '%s' not found.", numero, linea + 1);
          di(&l, 2, testo);
        }
      }
      continue;
    }
    c->sezione = sezione;
    if (sezione != NULL) {
      leggi_voce(&l, sezione, linea, numero);
    } else {
      snprintf(testo, sizeof(testo), "Line %d: Not inside valid store.", numero);
      di(&l, 2, testo);
    }
  }
  fclose(f);
  return 0;
}

static const char *estensione(const char *nome) {
  const char *b = strrchr(nome, '/');
  const char *p;
  b = b != NULL ? b + 1 : nome;
  p = strrchr(b, '.');
  return (p != NULL && p != b) ? p : NULL;
}

int c64u_cfg_e_cfg(const char *nome) {
  const char *e = nome != NULL ? estensione(nome) : NULL;
  return e != NULL && strcasecmp(e, ".cfg") == 0;
}

int c64u_cfg_associato(const char *programma, char *cfg, size_t max) {

  static const char *const altri[] = {".d64", ".d71", ".d81", ".g64", ".nib", ".tap", ".crt"};
  const char *e = programma != NULL ? estensione(programma) : NULL;
  int prg, i;
  size_t base;
  FILE *f;

  if (e == NULL) {
    return 0;
  }
  prg = strcasecmp(e, ".prg") == 0 || ((e[1] == 'p' || e[1] == 'P') && e[2] >= '0' && e[2] <= '9' && e[3] >= '0' && e[3] <= '9' && e[4] == '\0');
  for (i = 0; !prg && i < (int)(sizeof(altri) / sizeof(altri[0])) && strcasecmp(e, altri[i]) != 0; i++) {
  }
  if (!prg && i == (int)(sizeof(altri) / sizeof(altri[0]))) {
    return 0;
  }
  base = (size_t)(e - programma);
  if (base + 5 > max) {
    return 0;
  }
  for (i = 0; i < (prg ? 2 : 1); i++) {
    memcpy(cfg, programma, base);
    strcpy(cfg + base, i == 0 ? ".cfg" : ".usr");
    f = fopen(cfg, "rb");
    if (f != NULL) {
      fclose(f);
      return 1;
    }
  }
  return 0;
}





#define REGISTRO_MAX 65536
#define REGISTRO_TIENI 32768
#define REGISTRO_SALTATE 60
#define REGISTRO_BLOCCO "\n==== "

const char *c64u_cfg_voce(int quale) {
  int i;
  if (quale >= C64U_CFG_DRIVE_A && quale <= C64U_CFG_TIPO_B) {
    static const char *const nomi[4] = {"Drive A", "Drive A Type", "Drive B", "Drive B Type"};
    return nomi[quale - C64U_CFG_DRIVE_A];
  }
  for (i = 0; i < VOCI; i++) {
    if (voci[i].quale == quale) {
      return voci[i].voce;
    }
  }
  return "";
}

void c64u_cfg_scelta(int quale, int v, char *t, size_t max) {
  int i, k;
  for (i = 0; i < VOCI && voci[i].quale != quale; i++) {
  }
  if (i == VOCI || v < 0) {
    snprintf(t, max, "?");
  } else if (voci[i].tipo == NUMERO) {
    snprintf(t, max, "%d", v);
  } else if (voci[i].tipo == NOME) {
    snprintf(t, max, "%s", v == 0 ? "(vuoto)" : "(un file)");
  } else if (voci[i].tipo == INDIRIZZO) {
    if (v == 0) {
      snprintf(t, max, "Unmapped");
    } else {
      snprintf(t, max, "$%04X", v < 33 ? 0xD400 + (v - 1) * 0x20 : 0xDE00 + (v - 33) * 0x20);
    }
  } else {
    for (k = 0; k < v && voci[i].scelte[k] != NULL; k++) {
    }
    snprintf(t, max, "%s", voci[i].scelte[k] != NULL ? voci[i].scelte[k] : "?");
  }
}


static int sessanta(int v) {
  return v == 1 || v == 2 || v == 4;
}

int c64u_cfg_a_posto(int quale, int chiesto, int riletto) {
  if (chiesto < 0 || riletto == C64U_CFG_NON_SI_SA) {
    return -1;
  }
  if (riletto < 0) {
    return 0;
  }
  if (quale == C64U_CFG_STANDARD) {
    return sessanta(chiesto) == sessanta(riletto);
  }
  if (quale == C64U_CFG_FILTRO) {
    return (chiesto >= 2) == (riletto >= 2);
  }
  return chiesto == riletto;
}

static FILE *registro_apri(const char *nome) {
  FILE *f = fopen(nome, "rb");
  long dim = 0;
  if (f != NULL) {
    if (fseek(f, 0, SEEK_END) == 0) {
      dim = ftell(f);
    }
    if (dim > REGISTRO_MAX) {
      char *coda = (char *)malloc(REGISTRO_TIENI + 1);
      const char *da = NULL;
      size_t n = 0;
      if (coda != NULL && fseek(f, dim - REGISTRO_TIENI, SEEK_SET) == 0) {
        n = fread(coda, 1, REGISTRO_TIENI, f);
        coda[n] = '\0';
        da = strstr(coda, REGISTRO_BLOCCO);
      }
      fclose(f);
      f = fopen(nome, "wb");
      if (f != NULL && da != NULL) {
        fwrite(da, 1, n - (size_t)(da - coda), f);
      }
      free(coda);
      return f;
    }
    fclose(f);
  }
  return fopen(nome, "ab");
}

struct registro {
  FILE *f;
  struct c64u_cfg c;
  const int *finali;
  int saltate;
  const char *sezione;
};

static void registro_riga(int tipo, const char *testo, void *ctx) {
  struct registro *r = (struct registro *)ctx;
  const char *p;
  char valore[40];

  if (tipo == 1) {
    if (r->saltate++ >= REGISTRO_SALTATE) {
      return;
    }
    fprintf(r->f, "  riga %4d       saltata: %s%s\n", r->c.riga, testo,
            strncmp(testo, "Line ", 5) == 0 ? "" : "  (un file nella memoria del C64U: qui non c'e')");
  } else if (tipo == 3) {
    if (r->c.sezione != NULL && r->c.sezione != r->sezione && !c64u_cfg_sezione_nostra(r->c.sezione)) {
      p = c64u_cfg_che_cosa_e(r->c.sezione, 1);
      r->sezione = r->c.sezione;
      fprintf(r->f, "  [%s] qui non c'e'%s%s\n", r->c.sezione, p[0] != '\0' ? ": " : "", p);
    }
    fprintf(r->f, "  riga %4d       giusta, qui non cambia niente: %s\n", r->c.riga, testo);
  } else if (tipo == 2) {
    p = strncmp(testo, "Line ", 5) == 0 ? strstr(testo, ": ") : NULL;
    fprintf(r->f, "  riga %4d       SBAGLIATA: %s\n", r->c.riga, p != NULL ? p + 2 : testo);
    if (r->c.voce >= 0) {
      if (strstr(testo, "'U64 Turbo Registers'") != NULL) {
        fprintf(r->f, "                  e' il nome dell'Ultimate 64: il C64U non lo conosce, e segna l'errore anche lui\n");
      }
      if (r->finali[r->c.voce] >= 0) {
        c64u_cfg_scelta(r->c.voce, r->finali[r->c.voce], valore, sizeof(valore));
        fprintf(r->f, "                  un'altra riga la mette a posto: %s = %s\n", c64u_cfg_voce(r->c.voce), valore);
      } else {
        fprintf(r->f, "                  nessun'altra riga la mette a posto: %s resta com'era\n", c64u_cfg_voce(r->c.voce));
      }
    }
  }
}

int c64u_cfg_registro(const char *registro, const char *cfg, const char *come, const int *chiesti, const int *riletti) {
  struct registro r;
  char ora[40], uno[40], due[40];
  const time_t adesso = time(NULL);
  const struct tm *l = localtime(&adesso);
  int q, e, bene = 0, male = 0, dopo = 0;

  r.f = registro_apri(registro);
  if (r.f == NULL) {
    return 0;
  }
  if (l == NULL || l->tm_year + 1900 < 2024 || strftime(ora, sizeof(ora), "%d/%m/%Y %H:%M:%S", l) == 0) {
    snprintf(ora, sizeof(ora), "l'ora non c'e' ancora");
  }
  fprintf(r.f, "%s%s ====\n", REGISTRO_BLOCCO, ora);
  fprintf(r.f, "file              %s\n", cfg);
  fprintf(r.f, "letto             %s\n", come);
  if (chiesti == NULL) {
    fclose(r.f);
    return 0;
  }
  r.finali = chiesti;
  r.saltate = 0;
  r.sezione = NULL;
  if (c64u_cfg_leggi(cfg, &r.c, registro_riga, &r) != 0) {
    fprintf(r.f, "                  NON SI APRE PIU'\n");
  }
  if (r.saltate > REGISTRO_SALTATE) {
    fprintf(r.f, "                  e altre %d saltate\n", r.saltate - REGISTRO_SALTATE);
  }
  fprintf(r.f, "impostazioni      %d prese, %d giuste che qui non cambiano niente, %d saltate, %d sbagliate\n", r.c.messe, r.c.ignorate, r.c.altrove, r.c.errori);
  for (q = 0; q < C64U_CFG_QUANTE; q++) {
    e = chiesti[q] >= 0 ? c64u_cfg_a_posto(q, chiesti[q], riletti[q]) : 2;
    bene += e == 1;
    male += e == 0;
    dopo += e == -1;
  }
  fprintf(r.f, "sulla macchina    %d a posto, %d NON ANDATE", bene, male);
  if (dopo > 0) {
    fprintf(r.f, ", %d da riguardare fra poco", dopo);
  }
  fprintf(r.f, "\n");
  for (q = 0; q < C64U_CFG_QUANTE; q++) {
    if (chiesti[q] < 0) {
      continue;
    }
    e = c64u_cfg_a_posto(q, chiesti[q], riletti[q]);
    c64u_cfg_scelta(q, chiesti[q], uno, sizeof(uno));
    c64u_cfg_scelta(q, riletti[q], due, sizeof(due));
    if (e == 1) {
      fprintf(r.f, "  %-30s %s%s\n", c64u_cfg_voce(q), uno, la_sua_sezione(q));
    } else if (e == 0) {
      fprintf(r.f, "  %-30s %s%s   <-- NON ANDATA: la macchina ha %s\n", c64u_cfg_voce(q), uno, la_sua_sezione(q), due);
    } else {
      fprintf(r.f, "  %-30s %s   (sta cambiando)\n", c64u_cfg_voce(q), uno);
    }
  }
  fclose(r.f);
  return male;
}

int c64u_cfg_registro_dopo(const char *registro, const char *cfg, int secondi, const int *chiesti, const int *riletti) {
  char uno[40], due[40];
  const char *nome = strrchr(cfg, '/');
  FILE *f = registro_apri(registro);
  int q, male = 0;

  if (f == NULL) {
    return 0;
  }
  nome = nome != NULL ? nome + 1 : cfg;
  for (q = 0; q < C64U_CFG_QUANTE; q++) {
    if (c64u_cfg_a_posto(q, chiesti[q], riletti[q]) != 0) {
      continue;
    }
    if (male++ == 0) {
      fprintf(f, "%s, dopo %d secondi, DIVERSE da quelle chieste (non hanno preso, o le hanno cambiate il programma o il menu):\n", nome, secondi);
    }
    c64u_cfg_scelta(q, chiesti[q], uno, sizeof(uno));
    c64u_cfg_scelta(q, riletti[q], due, sizeof(due));
    fprintf(f, "  %-30s chiesta %s, adesso %s\n", c64u_cfg_voce(q), uno, due);
  }
  if (male == 0) {
    fprintf(f, "%s, dopo %d secondi: tutte come chieste\n", nome, secondi);
  }
  fclose(f);
  return male;
}



int c64u_cfg_sezioni(void) {
  return (int)(sizeof(sezioni) / sizeof(sezioni[0]));
}

const char *c64u_cfg_sezione(int i) {
  return i >= 0 && i < c64u_cfg_sezioni() ? sezioni[i] : "";
}

int c64u_cfg_quante(void) {
  return TUTTE;
}

void c64u_cfg_leggi_una(int i, struct c64u_cfg_una *v) {
  static signed char di_qui[TUTTE];
  int k;

  if (di_qui[i] == 0) {
    for (k = 0; k < VOCI && !(strcmp(voci[k].sezione, tutte[i].sezione) == 0 && strcmp(voci[k].voce, tutte[i].voce) == 0); k++) {
    }
    di_qui[i] = k < VOCI ? (signed char)(voci[k].quale + 1) : -1;
  }
  v->sezione = tutte[i].sezione;
  v->voce = tutte[i].voce;
  v->tipo = tutte[i].tipo;
  v->scelte = tutte[i].scelte;
  v->fabbrica = tutte[i].fabbrica;
  v->forma = tutte[i].forma != NULL ? tutte[i].forma : "%d";
  v->minimo = tutte[i].minimo;
  v->massimo = tutte[i].massimo;
  v->quale = di_qui[i] > 0 ? di_qui[i] - 1 : -1;
}

int c64u_cfg_scelta_n(const char *scelte, int n, char *t, size_t max) {
  size_t l;

  while (scelte != NULL) {
    l = strcspn(scelte, "|");
    if (n-- == 0) {
      snprintf(t, max, "%.*s", (int)l, scelte);
      return 1;
    }
    scelte = scelte[l] == '|' ? scelte + l + 1 : NULL;
  }
  if (max > 0) {
    t[0] = '\0';
  }
  return 0;
}

int c64u_cfg_scelta_di(const char *scelte, const char *testo) {
  char una[80];
  int n;

  for (n = 0; c64u_cfg_scelta_n(scelte, n, una, sizeof(una)); n++) {
    if (uguali(una, testo)) {
      return n;
    }
  }
  return -1;
}
