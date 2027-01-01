






























































































#include "csdb.h"
#include "macchine.h"

#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>


#define MINIZ_NO_STDIO
#define MINIZ_NO_TIME
#define MINIZ_NO_MALLOC
#define MINIZ_NO_ARCHIVE_APIS
#define MINIZ_NO_ZLIB_APIS
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "../miniz/miniz.h"

#define CSDB_SITO "csdb.dk"









int circle_http_get_ua(const char *host, const char *percorso, const char *ua, char *dati, unsigned *lunghezza);



#define CSDB_PROGRAMMA "BMC64-NG/2.0"
#define CSDB_PAGINA "https://github.com/lroby74/BMC64-NG"
#define CSDB_EMAIL_CHIAVE "csdb_email"



#define CSDB_EMAIL_FILE "/csdb.txt"

#define CSDB_PAUSA_MS 1000
#define CSDB_BLOCCO_S 120
#define CSDB_BLOCCO_MAX_S 3600
#define CSDB_SENZA_EMAIL (-375)
#define CSDB_FERMO_429 (-429)

#define CSDB_NON_CAPITA (-642)
#define CSDB_VUOTA_US 10000000u













extern uint64_t circle_get_ticks64(void);
extern void circle_yield(void);
static uint64_t adesso_us(void) {
  return circle_get_ticks64();
}
static void cedi_il_turno(void) {
  circle_yield();
}


#define CSDB_NOME 100
#define CSDB_URL 320
#define CSDB_TIPO 48
#define CSDB_LISTE 9
#define CSDB_LISTE_MAX 96
#define CSDB_PER_LISTA 100
#define CSDB_PIU_MAX 500
#define CSDB_GRUPPO_MAX 999
#define CSDB_CERCATE_MAX 16
#ifndef CSDB_USCITE
#define CSDB_USCITE 1024
#endif
#define CSDB_USCITE_MAX 20000
#ifndef CSDB_FILE
#define CSDB_FILE 4096
#endif
#define CSDB_FILE_MAX 40000
#define CSDB_LINK 12
#define CSDB_TENUTI 6
#define CSDB_LIVELLI 12
#define CSDB_DENTRO 256
#define CSDB_PILA 24
#define CSDB_TAG 24
#define CSDB_ULTIME "Latest releases"
#define CSDB_AGGIUNTE "Latest additions"
#define CSDB_PIU "101-500 more"
#define CSDB_TUTTI "All by "
#define CSDB_RISULTATI "Results - "


static const char *const fonti[CSDB_LISTE] = {
    "/webservice/?type=latestrel&depth=1.5&count=100",
    "/webservice/?type=chart&ctype=release&subtype=2&depth=1.5&count=100",
    "/webservice/?type=chart&ctype=release&subtype=1&depth=1.5&count=100",
    "/webservice/?type=chart&ctype=release&subtype=11&depth=1.5&count=100",
    "/webservice/?type=chart&ctype=release&subtype=7&depth=1.5&count=100",
    "/webservice/?type=chart&ctype=release&subtype=8&depth=1.5&count=100",
    "/webservice/?type=chart&ctype=release&subtype=9&depth=1.5&count=100",
    "/webservice/?type=chart&ctype=release&subtype=10&depth=1.5&count=100",
    "/webservice/?type=latestadd&addtype=release&depth=1.5&count=100",
};
#define CSDB_FONTE_AGGIUNTE 8


#define CSDB_RADICE 0
#define CSDB_DI_PIU 1
#define CSDB_GRUPPO 2
#define CSDB_CERCATA 3

struct csdb_file {
  char nome[CSDB_NOME];
  char percorso[CSDB_URL];
  unsigned char zip;
};

struct csdb_uscita {
  char nome[CSDB_NOME];
  char tipo[CSDB_TIPO];
  char gruppo[CSDB_NOME];
  unsigned id;
  unsigned gruppo_id;
  int primo, n;
  unsigned char chiesta;
};

struct csdb_lista {
  char nome[CSDB_NOME];
  int prima, n;
  unsigned char genere;
  unsigned char completa;
  int fonte;
  unsigned chiave;
  int piu;
  int totale;
  int mandate;
};

static struct csdb_lista liste[CSDB_LISTE_MAX];
static int n_liste;
static int n_tutte;
static struct csdb_uscita *uscite;
static int n_uscite;
static int max_uscite;
static struct csdb_file *tutti_i_file;
static int n_file;
static int max_file;
static char errore[200];
static int sid_hvsc = 1;

void csdb_con_sid(int si) {
  sid_hvsc = si != 0;
}


struct csdb_letta {
  unsigned id;
  char nome[CSDB_NOME];
  char tipo[CSDB_TIPO];
  char gruppo[CSDB_NOME];
  char scener[CSDB_NOME];
  unsigned gruppo_id;
  char anno[8];
  char mese[8];
  char giorno[8];
  char aka[200];
  char gruppi[CSDB_NOME];
  char sceners[CSDB_NOME];
  int n_link;
  char link[CSDB_LINK][CSDB_URL];
};
static struct csdb_letta letta;



#define CSDB_SID 16
#define CSDB_DA_HVSC "hvsc:"
static int letta_n_sid;
static char letta_sid[CSDB_SID][CSDB_URL];
static int sid_anche_senza_link;
extern int hvsc_disponibile(void) __attribute__((weak));
extern int hvsc_leggi_percorso(const char *percorso, char **dati, unsigned *dimensione) __attribute__((weak));
extern int hvsc_misura_percorso(const char *percorso, unsigned long long *dimensione) __attribute__((weak));
extern const char *hvsc_errore(void) __attribute__((weak));

struct csdb_tenuto {
  char url[CSDB_URL];
  char *dati;
  unsigned n;
  int stato;
  uint64_t scade;
};
static struct csdb_tenuto tenuti[CSDB_TENUTI];
static unsigned tenuti_prossimo;

struct csdb_cartella {
  int n;
  int i;
  char (*nomi)[CSDB_NOME];
  unsigned char *cartella;
};


struct csdb_dove {
  int livello;
  int macchina;
  int lista;
  int uscita;
  int file;
  char dentro[CSDB_DENTRO];
};

static tinfl_decompressor csdb_infl;

static void sbaglio(const char *fmt, ...) {
  va_list a;
  va_start(a, fmt);
  vsnprintf(errore, sizeof(errore), fmt, a);
  va_end(a);
}

const char *csdb_errore(void) {
  return errore;
}

int csdb_liste(void) {
  return n_liste;
}





static int ascii_di(unsigned v, char *out) {
  static const char latino[] =
      "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTs"
      "aaaaaaaceeeeiiiidnooooo_ouuuuyty";
  if (v < 32 || v == 127) {
    out[0] = ' ';
    return 1;
  }
  if (v < 127) {
    out[0] = (char)v;
    return 1;
  }
  if (v == 0xA0) {
    out[0] = ' ';
    return 1;
  }
  if (v == 0xC6 || v == 0xE6) {
    out[0] = v == 0xC6 ? 'A' : 'a';
    out[1] = v == 0xC6 ? 'E' : 'e';
    return 2;
  }
  if (v == 0xDF) {
    out[0] = 's';
    out[1] = 's';
    return 2;
  }
  if (v >= 0xC0 && v <= 0xFF) {
    out[0] = latino[v - 0xC0];
    return 1;
  }
  if (v == 0x2018 || v == 0x2019 || v == 0xB4 || v == 0x60) {
    out[0] = '\'';
    return 1;
  }
  if (v == 0x2013 || v == 0x2014 || v == 0x2212) {
    out[0] = '-';
    return 1;
  }
  out[0] = '_';
  return 1;
}



static void testo(const char *p, char *out, size_t max, int ascii) {
  size_t k = 0;
  char a[2];

  while (*p != '\0' && *p != '<' && k + 3 < max) {
    unsigned c = (unsigned char)*p;
    unsigned v = c;
    int quanti = 1, j;
    if (c == '&') {
      const char *e = strchr(p, ';');
      if (e != NULL && e - p <= 10) {
        v = '?';
        if (p[1] == '#') {
          v = (p[2] == 'x' || p[2] == 'X') ? (unsigned)strtoul(p + 3, NULL, 16) : (unsigned)strtoul(p + 2, NULL, 10);
        } else if (strncmp(p, "&amp;", 5) == 0) {
          v = '&';
        } else if (strncmp(p, "&lt;", 4) == 0) {
          v = '<';
        } else if (strncmp(p, "&gt;", 4) == 0) {
          v = '>';
        } else if (strncmp(p, "&quot;", 6) == 0) {
          v = '"';
        } else if (strncmp(p, "&apos;", 6) == 0) {
          v = '\'';
        }
        p = e + 1;
        if (!ascii && v < 128) {
          out[k++] = (char)v;
          continue;
        }
        quanti = 0;
      } else {
        p++;
      }
    } else if (c >= 0x80 && ascii) {
      int resto = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : (c >= 0xC0 ? 1 : 0));
      v = resto == 3 ? (c & 0x07) : (resto == 2 ? (c & 0x0F) : (c & 0x1F));
      p++;
      for (j = 0; j < resto && ((unsigned char)*p & 0xC0) == 0x80; j++) {
        v = (v << 6) | ((unsigned char)*p++ & 0x3F);
      }
      if (resto == 0 || j < resto) {
        v = '_';
      }
      quanti = 0;
    } else {
      p++;
    }
    if (quanti == 0 && ascii) {
      int n = ascii_di(v, a);
      for (j = 0; j < n; j++) {
        out[k++] = a[j];
      }
      continue;
    }
    if (quanti == 0) {
      continue;
    }
    out[k++] = (char)(c < 32 ? ' ' : c);
  }
  out[k] = '\0';

  {
    size_t i, j = 0;
    for (i = 0; out[i] != '\0'; i++) {
      if (out[i] == ' ' && (j == 0 || out[j - 1] == ' ')) {
        continue;
      }
      out[j++] = out[i];
    }
    while (j > 0 && out[j - 1] == ' ') {
      j--;
    }
    out[j] = '\0';
  }
}



static void pulisci(char *s, size_t max) {
  size_t i, l;

  for (i = 0; s[i] != '\0'; i++) {
    if ((unsigned char)s[i] < 32 || (unsigned char)s[i] > 126 || strchr("/\\:*?\"<>|", s[i]) != NULL) {
      s[i] = '_';
    }
  }
  if (s[0] == '.') {
    s[0] = '_';
  }
  l = strlen(s);
  if (l >= max) {
    l = max - 1;
    s[l] = '\0';
  }
  while (l > 0 && (s[l - 1] == ' ' || s[l - 1] == '.')) {
    s[--l] = '\0';
  }
}



static void tag_nome(const char *p, char *out) {
  int k = 0;

  while (*p != '\0' && *p != '>' && *p != '/' && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' && k < CSDB_TAG - 1) {
    out[k++] = *p++;
  }
  out[k] = '\0';
}



static void aggiungi_chi(char *lista, size_t max, const char *nome) {
  size_t l = strlen(lista), n = strlen(nome);
  const char *p;

  if (n == 0) {
    return;
  }
  for (p = lista; (p = strstr(p, nome)) != NULL; p += n) {
    if ((p == lista || (p >= lista + 3 && strncmp(p - 3, " & ", 3) == 0)) && (p[n] == '\0' || strncmp(p + n, " & ", 3) == 0)) {
      return;
    }
  }
  if (l == 0) {
    if (n < max) {
      memcpy(lista, nome, n + 1);
    }
  } else if (l + 3 + n < max) {
    memcpy(lista + l, " & ", 3);
    memcpy(lista + l + 3, nome, n + 1);
  }
}





static int xml_uscite(const char *xml, void (*una)(void *), void *ctx) {
  char pila[CSDB_PILA][CSDB_TAG];
  int alto = 0;
  int rel = -1;
  int quante = 0;
  const char *p = xml;

  while ((p = strchr(p, '<')) != NULL) {
    const char *fine;
    char nome[CSDB_TAG];

    if (strncmp(p, "<!--", 4) == 0) {
      fine = strstr(p + 4, "-->");
      if (fine == NULL) {
        break;
      }
      p = fine + 3;
      continue;
    }
    if (strncmp(p, "<![CDATA[", 9) == 0) {
      fine = strstr(p + 9, "]]>");
      if (fine == NULL) {
        break;
      }
      p = fine + 3;
      continue;
    }
    fine = strchr(p, '>');
    if (fine == NULL) {
      break;
    }
    if (p[1] == '?' || p[1] == '!') {
      p = fine + 1;
      continue;
    }
    if (p[1] == '/') {
      if (alto > 0) {
        alto--;
      }
      if (rel >= 0 && alto == rel) {
        if (letta.id != 0) {
          una(ctx);
          quante++;
        }
        rel = -1;
      }
    } else {
      int vuoto = fine[-1] == '/';
      tag_nome(p + 1, nome);
      if (alto < CSDB_PILA) {
        snprintf(pila[alto], CSDB_TAG, "%s", nome);
      }
      alto++;


      if (strcmp(nome, "Release") == 0 && (rel < 0 || (alto - 1 - rel == 1 && letta.id == 0))) {
        memset(&letta, 0, sizeof(letta));
        rel = alto - 1;
        letta_n_sid = 0;
      } else if (rel >= 0 && !vuoto && rel + 3 < CSDB_PILA) {
        int d = alto - 1 - rel;
        const char *t = fine + 1;
        if (d == 1 && strcmp(nome, "ID") == 0) {
          letta.id = (unsigned)strtoul(t, NULL, 10);
        } else if (d == 1 && strcmp(nome, "Name") == 0) {
          testo(t, letta.nome, sizeof(letta.nome), 1);
        } else if (d == 1 && strcmp(nome, "Type") == 0) {
          testo(t, letta.tipo, sizeof(letta.tipo), 1);
        } else if (d == 1 && strcmp(nome, "ReleaseYear") == 0) {
          testo(t, letta.anno, sizeof(letta.anno), 1);
        } else if (d == 1 && strcmp(nome, "ReleaseMonth") == 0) {
          testo(t, letta.mese, sizeof(letta.mese), 1);
        } else if (d == 1 && strcmp(nome, "ReleaseDay") == 0) {
          testo(t, letta.giorno, sizeof(letta.giorno), 1);
        } else if (d == 1 && strcmp(nome, "AKA") == 0) {
          testo(t, letta.aka, sizeof(letta.aka), 1);
        } else if (d == 3 && strcmp(pila[rel + 1], "ReleasedBy") == 0) {
          if (strcmp(pila[rel + 2], "Group") == 0 && strcmp(nome, "ID") == 0 && letta.gruppo_id == 0 && letta.gruppo[0] == '\0') {
            letta.gruppo_id = (unsigned)strtoul(t, NULL, 10);
          } else if (strcmp(pila[rel + 2], "Group") == 0 && strcmp(nome, "Name") == 0) {
            char g[CSDB_NOME];
            testo(t, g, sizeof(g), 1);
            if (letta.gruppo[0] == '\0') {
              snprintf(letta.gruppo, sizeof(letta.gruppo), "%s", g);
            }
            aggiungi_chi(letta.gruppi, sizeof(letta.gruppi), g);
          } else if (strcmp(pila[rel + 2], "Handle") == 0 && strcmp(nome, "Handle") == 0) {
            char h[CSDB_NOME];
            testo(t, h, sizeof(h), 1);
            if (letta.scener[0] == '\0') {
              snprintf(letta.scener, sizeof(letta.scener), "%s", h);
            }
            aggiungi_chi(letta.sceners, sizeof(letta.sceners), h);
          }
        } else if (d == 3 && strcmp(pila[rel + 1], "UsedSIDs") == 0 && strcmp(pila[rel + 2], "SID") == 0 &&
                   strcmp(nome, "HVSCPath") == 0 && letta_n_sid < CSDB_SID) {

          testo(t, letta_sid[letta_n_sid], CSDB_URL - 8, 1);
          if (letta_sid[letta_n_sid][0] == '/' && strstr(letta_sid[letta_n_sid], "..") == NULL) {
            letta_n_sid++;
          }
        } else if (d == 3 && strcmp(pila[rel + 1], "DownloadLinks") == 0 && strcmp(pila[rel + 2], "DownloadLink") == 0 &&
                   strcmp(nome, "Link") == 0 && letta.n_link < CSDB_LINK) {
          testo(t, letta.link[letta.n_link], CSDB_URL, 0);
          if (letta.link[letta.n_link][0] != '\0') {
            letta.n_link++;
          }
        }
      }
      if (vuoto) {
        alto--;
        if (rel >= 0 && alto == rel) {
          rel = -1;
        }
      }
    }
    p = fine + 1;
  }
  return quante;
}



static int file_da_link(const char *link, struct csdb_file *f) {
  const char *p = link, *ultimo;
  char grezzo[CSDB_NOME * 3];
  size_t k = 0, l;

  if (strncasecmp(p, "http://", 7) == 0) {
    p += 7;
  } else if (strncasecmp(p, "https://", 8) == 0) {
    p += 8;
  } else {
    return 0;
  }
  if (strncasecmp(p, "www.", 4) == 0) {
    p += 4;
  }
  if (strncasecmp(p, "csdb.dk/getinternalfile.php/", 28) != 0) {
    return 0;
  }
  p += 7;
  for (; *p != '\0' && k + 4 < sizeof(f->percorso); p++) {
    unsigned char c = (unsigned char)*p;
    if (c <= 32 || c >= 127 || c == '"' || c == '<' || c == '>') {
      k += (size_t)snprintf(f->percorso + k, sizeof(f->percorso) - k, "%%%02X", c);
    } else {
      f->percorso[k++] = (char)c;
    }
  }
  if (*p != '\0') {
    return 0;
  }
  f->percorso[k] = '\0';
  ultimo = strrchr(f->percorso, '/');
  if (ultimo == NULL || ultimo[1] == '\0') {
    return 0;
  }

  for (k = 0, p = ultimo + 1; *p != '\0' && k + 1 < sizeof(grezzo); p++) {
    if (p[0] == '%' && p[1] != '\0' && p[2] != '\0' && strchr("0123456789abcdefABCDEF", p[1]) != NULL &&
        strchr("0123456789abcdefABCDEF", p[2]) != NULL) {
      char h[3] = {p[1], p[2], '\0'};
      grezzo[k++] = (char)strtoul(h, NULL, 16);
      p += 2;
    } else {
      grezzo[k++] = *p;
    }
  }
  grezzo[k] = '\0';
  testo(grezzo, f->nome, sizeof(f->nome), 1);
  pulisci(f->nome, CSDB_NOME - 12);
  if (f->nome[0] == '\0') {
    return 0;
  }
  l = strlen(f->nome);
  f->zip = l > 4 && strcasecmp(f->nome + l - 4, ".zip") == 0;
  return 1;
}



static int posto_per_un_file(void) {
  int nuovo;
  struct csdb_file *p;

  if (n_file < max_file) {
    return 1;
  }
  if (max_file >= CSDB_FILE_MAX) {
    return 0;
  }
  nuovo = max_file * 2 > CSDB_FILE_MAX ? CSDB_FILE_MAX : max_file * 2;
  p = realloc(tutti_i_file, (size_t)nuovo * sizeof(*p));
  if (p == NULL) {
    return 0;
  }
  tutti_i_file = p;
  max_file = nuovo;
  return 1;
}

static int posto_per_un_uscita(void) {
  int nuovo;
  struct csdb_uscita *p;

  if (n_uscite < max_uscite) {
    return 1;
  }
  if (max_uscite >= CSDB_USCITE_MAX) {
    return 0;
  }
  nuovo = max_uscite * 2 > CSDB_USCITE_MAX ? CSDB_USCITE_MAX : max_uscite * 2;
  p = realloc(uscite, (size_t)nuovo * sizeof(*p));
  if (p == NULL) {
    return 0;
  }
  uscite = p;
  max_uscite = nuovo;
  return 1;
}





static int metti_i_sid(int primo) {
  int i, quanti = 0;

  if (!sid_hvsc || hvsc_disponibile == NULL || !hvsc_disponibile()) {
    return 0;
  }












  for (i = 0; i < letta_n_sid && posto_per_un_file(); i++) {
    struct csdb_file *f = &tutti_i_file[n_file];
    const char *ultimo = strrchr(letta_sid[i], '/');
    char base[CSDB_NOME];
    int j, volte;
    if (ultimo == NULL || ultimo[1] == '\0') {
      continue;
    }
    snprintf(base, sizeof(base), "%.90s", ultimo + 1);
    pulisci(base, CSDB_NOME - 12);
    if (base[0] == '\0') {
      continue;
    }
    snprintf(f->nome, sizeof(f->nome), "%s", base);
    for (volte = 2; volte < 50; volte++) {
      int gia = 0;
      for (j = primo; j < n_file; j++) {
        gia |= strcasecmp(tutti_i_file[j].nome, f->nome) == 0;
      }
      if (!gia) {
        break;
      }
      {
        char *punto = strrchr(base, '.');
        if (punto != NULL && punto != base) {
          *punto = '\0';
          snprintf(f->nome, sizeof(f->nome), "%.70s (%d).%.12s", base, volte, punto + 1);
          *punto = '.';
        } else {
          snprintf(f->nome, sizeof(f->nome), "%.70s (%d)", base, volte);
        }
      }
    }
    snprintf(f->percorso, sizeof(f->percorso), "%s%.300s", CSDB_DA_HVSC, letta_sid[i]);
    f->zip = 0;
    quanti++;
    n_file++;
  }
  return quanti;
}


static int metti_i_file(void) {
  int i, primo = n_file, quanti = 0;

  for (i = 0; i < letta.n_link && posto_per_un_file(); i++) {
    struct csdb_file *f = &tutti_i_file[n_file];
    int j, uguali = 1, giro;
    if (!file_da_link(letta.link[i], f)) {
      continue;
    }
    for (giro = 0; giro < 50; giro++) {
      int gia = 0;
      for (j = primo; j < n_file; j++) {
        gia |= strcasecmp(tutti_i_file[j].nome, f->nome) == 0;
      }
      if (!gia) {
        break;
      }

      {
        char base[CSDB_NOME], *punto;
        const char *estensione = "";
        snprintf(base, sizeof(base), "%s", f->nome);
        if (uguali > 1) {
          char *aperta = strrchr(base, '(');
          if (aperta != NULL && aperta > base) {
            char *dopo = strchr(aperta, ')');
            if (dopo != NULL) {
              memmove(aperta - 1, dopo + 1, strlen(dopo + 1) + 1);
            }
          }
        }
        uguali++;
        punto = strrchr(base, '.');
        if (punto != NULL && punto != base) {
          static char est[CSDB_NOME];
          snprintf(est, sizeof(est), "%s", punto);
          estensione = est;
          *punto = '\0';
        }
        base[CSDB_NOME - 24] = '\0';
        snprintf(f->nome, sizeof(f->nome), "%.70s (%d)%.20s", base, uguali % 100, estensione);
      }
    }
    n_file++;
    quanti++;
  }
  if (quanti > 0 || sid_anche_senza_link) {
    quanti += metti_i_sid(primo);
  }
  return quanti;
}




#define CSDB_SEGUITI 5
#define CSDB_SEGUITO_ATTESE 3
#define CSDB_LETTERE 36
#define CSDB_VISTE_MAX 3200

struct csdb_nodo {
  char parola[64];
  int totale, mandate;
  int viste[CSDB_LETTERE];
  unsigned char chiesta[CSDB_LETTERE];
  int ultima;
};

struct csdb_seguito {
  struct csdb_nodo nodi[CSDB_SEGUITI + 1];
  int n;
  unsigned id[CSDB_VISTE_MAX];
  int n_id;
  int nuove;
};

struct csdb_da_lista {
  int lista;
  int rango;
  int salta;
  int massimo;
  int con_anno;
  unsigned filtro;
  int sito;
  const char *termine;
  struct csdb_seguito *seguito;
};




static const char *const etichette[] = {"C128", "SCPU", "REU", "EF", "IDE64", "DTV"};
static const char *const tipi_etichetta[] = {"C128 Release", "SuperCPU Release", "REU Release", "EasyFlash Release",
                                             "IDE64 Release", "C64 DTV"};
#define N_ETICHETTE ((int)(sizeof(etichette) / sizeof(etichette[0])))

static int etichetta_tipo(const char *tipo) {
  int i;
  for (i = 0; i < N_ETICHETTE; i++) {
    if (strcasecmp(tipo, tipi_etichetta[i]) == 0) {
      return i;
    }
  }
  return -1;
}


static int macchina_di(const struct csdb_uscita *u) {
  if (strcasecmp(u->tipo, "C128 Release") == 0) {
    return MAC_C128;
  }
  return strcasecmp(u->tipo, "C64 DTV") == 0 ? MAC_DTV : MAC_C64;
}



#define CSDB_SCPU MAC_N
#define CSDB_CARTELLA_SCPU "SuperCPU 64"

static const char *cs_cartella(int m) {
  return m == CSDB_SCPU ? CSDB_CARTELLA_SCPU : mac_cartella(m);
}


static int cs_di(const char *nome) {
  int m;

  if (nome != NULL && strcasecmp(nome, CSDB_CARTELLA_SCPU) == 0) {
    return CSDB_SCPU;
  }
  m = mac_di(nome);
  return m == MAC_C64 || m == MAC_C128 || m == MAC_DTV ? m : -1;
}



int csdb_e_cartella_macchina(const char *nome) {
  return cs_di(nome) >= 0;
}


static int appartiene(const struct csdb_uscita *u, int m) {
  if (m == CSDB_SCPU) {
    return strcasecmp(u->tipo, "SuperCPU Release") == 0;
  }
  return macchina_di(u) == m;
}



static int cs_radice(int *ordine) {
  int q = 0;

  switch (mac_accesa()) {
  case MAC_C128:
    ordine[q++] = MAC_C128;
    ordine[q++] = MAC_C64;
    ordine[q++] = MAC_DTV;
    break;
  case MAC_DTV:
    ordine[q++] = MAC_DTV;
    ordine[q++] = MAC_C64;
    break;
  default:
    ordine[q++] = MAC_C64;
    ordine[q++] = CSDB_SCPU;
    ordine[q++] = MAC_DTV;
    break;
  }
  return q;
}


static int solo_ricerca(int m) {
  return m == MAC_C128 || m == MAC_DTV || m == CSDB_SCPU;
}


static int lista_ha(const struct csdb_lista *l, int m) {
  int i;

  for (i = 0; i < l->n; i++) {
    if (m < 0 || appartiene(&uscite[l->prima + i], m)) {
      return 1;
    }
  }
  return 0;
}


static int lista_quante(const struct csdb_lista *l, int m) {
  int i, n = 0;

  for (i = 0; i < l->n; i++) {
    if (appartiene(&uscite[l->prima + i], m)) {
      n++;
    }
  }
  return n;
}


static int contiene(const char *s, const char *parola) {
  size_t n = strlen(parola), i;

  if (n == 0) {
    return 1;
  }
  for (; *s != '\0'; s++) {
    for (i = 0; i < n && s[i] != '\0'; i++) {
      char a = s[i], b = parola[i];
      if (a >= 'A' && a <= 'Z') {
        a = (char)(a + 32);
      }
      if (b >= 'A' && b <= 'Z') {
        b = (char)(b + 32);
      }
      if (a != b) {
        break;
      }
    }
    if (i == n) {
      return 1;
    }
  }
  return 0;
}





static void nome_come_il_sito(const struct csdb_da_lista *dl, const char *pre, const char *nome, char *out, size_t max) {
  const char *chi = letta.gruppi[0] != '\0' ? letta.gruppi : letta.sceners;
  char aka[CSDB_NOME] = "", data[40] = "";
  size_t k;

  if (dl->termine != NULL && dl->termine[0] != '\0' && letta.aka[0] != '\0' && !contiene(nome, dl->termine)) {
    const char *p = letta.aka;
    while (*p != '\0') {
      const char *f = strchr(p, ',');
      size_t n = f != NULL ? (size_t)(f - p) : strlen(p);
      char uno[CSDB_NOME];
      while (n > 0 && *p == ' ') {
        p++;
        n--;
      }
      if (n >= sizeof(uno)) {
        n = sizeof(uno) - 1;
      }
      memcpy(uno, p, n);
      uno[n] = '\0';
      if (contiene(uno, dl->termine)) {
        snprintf(aka, sizeof(aka), " (aka %.80s)", uno);
        break;
      }
      if (f == NULL) {
        break;
      }
      p = f + 1;
    }
  }
  if (letta.anno[0] != '\0' && letta.mese[0] != '\0' && letta.giorno[0] != '\0') {
    snprintf(data, sizeof(data), " (%s.%s.%s)", letta.giorno, letta.mese, letta.anno);
  } else if (letta.anno[0] != '\0' && letta.mese[0] != '\0') {
    snprintf(data, sizeof(data), " (%s.%s)", letta.mese, letta.anno);
  } else if (letta.anno[0] != '\0') {
    snprintf(data, sizeof(data), " (%s)", letta.anno);
  }
  k = (size_t)snprintf(out, max, "%s%s%s", pre, nome, aka);
  if (letta.tipo[0] != '\0' && k < max) {
    k += (size_t)snprintf(out + k, max - k, " (%s)", letta.tipo);
  }
  if (chi[0] != '\0' && k < max) {
    k += (size_t)snprintf(out + k, max - k, " by %s", chi);
  }
  if (k < max) {
    snprintf(out + k, max - k, "%s", data);
  }
}



static int dopo_la_parola(const char *s, const char *parola) {
  const size_t n = strlen(parola);

  for (; *s != '\0'; s++) {
    if (strncasecmp(s, parola, n) == 0) {
      const char c = s[n];
      if (c >= 'a' && c <= 'z') {
        return c - 'a';
      }
      if (c >= 'A' && c <= 'Z') {
        return c - 'A';
      }
      return c >= '0' && c <= '9' ? 26 + (c - '0') : -1;
    }
  }
  return -2;
}



static int segui_uscita(struct csdb_seguito *s) {
  struct csdb_nodo *o = &s->nodi[s->n - 1];
  int c = dopo_la_parola(letta.nome, o->parola), i;

  o->ultima = c >= 0 && strncasecmp(letta.nome, o->parola, strlen(o->parola)) == 0 ? c : -1;
  if (c == -2) {
    c = dopo_la_parola(letta.aka, o->parola);
  }
  if (c >= 0) {
    o->viste[c]++;
  }
  for (i = 0; i < s->n_id; i++) {
    if (s->id[i] == letta.id) {
      return s->n == 1;
    }
  }
  if (s->n_id < CSDB_VISTE_MAX) {
    s->id[s->n_id++] = letta.id;
  }
  s->nuove++;
  return 1;
}

static void una_della_lista(void *ctx) {
  struct csdb_da_lista *dl = ctx;
  struct csdb_uscita *u;
  char base[CSDB_NOME * 2 + 32];
  const char *chi = letta.gruppo[0] != '\0' ? letta.gruppo : letta.scener;
  const char *nome = letta.nome[0] != '\0' ? letta.nome : "(no name)";
  const int et = etichetta_tipo(letta.tipo);
  char pre[16];

  if (dl->seguito != NULL && !segui_uscita(dl->seguito)) {
    return;
  }
  if (dl->rango >= dl->massimo || !posto_per_un_uscita()) {
    return;
  }
  if (dl->filtro != 0 && (et < 0 || !(dl->filtro & (1u << et)))) {
    return;
  }
  dl->rango++;
  if (dl->rango <= dl->salta) {
    return;
  }
  u = &uscite[n_uscite];
  memset(u, 0, sizeof(*u));

  snprintf(pre, sizeof(pre), "%s%s%s", et >= 0 ? "[" : "", et >= 0 ? etichette[et] : "", et >= 0 ? "] " : "");
  if (dl->sito) {
    nome_come_il_sito(dl, pre, nome, base, sizeof(base));
  } else if (dl->con_anno) {
    snprintf(base, sizeof(base), "%s%s%s%s%s", pre, nome, letta.anno[0] != '\0' ? " (" : "", letta.anno,
             letta.anno[0] != '\0' ? ")" : "");
  } else if (chi[0] != '\0') {
    snprintf(base, sizeof(base), "%s%s - %s", pre, nome, chi);
  } else {
    snprintf(base, sizeof(base), "%s%s", pre, nome);
  }
  pulisci(base, CSDB_NOME - 16);
  snprintf(u->nome, sizeof(u->nome), "%03d %.83s", dl->rango % 1000, base);
  snprintf(u->tipo, sizeof(u->tipo), "%s", letta.tipo);
  snprintf(u->gruppo, sizeof(u->gruppo), "%s", letta.gruppo);
  u->gruppo_id = letta.gruppo_id;
  u->id = letta.id;
  u->primo = n_file;
  u->n = metti_i_file();
  n_uscite++;
}


static int lista_da(const char *xml, int i) {
  struct csdb_da_lista dl;
  struct csdb_lista *l = &liste[n_liste];
  int prima = n_uscite, j, k, meglio = -1, volte_meglio = 0;

  dl.lista = n_liste;
  dl.rango = 0;
  dl.salta = 0;
  dl.massimo = CSDB_PER_LISTA;
  dl.con_anno = 0;
  dl.filtro = 0;
  dl.sito = 0;
  dl.termine = NULL;
  dl.seguito = NULL;
  xml_uscite(xml, una_della_lista, &dl);
  if (n_uscite == prima) {
    return 0;
  }
  l->prima = prima;
  l->n = n_uscite - prima;
  l->genere = CSDB_RADICE;
  l->fonte = i;
  l->chiave = 0;
  l->piu = -1;
  l->completa = l->n < CSDB_PER_LISTA;
  if (i == 0) {
    snprintf(l->nome, sizeof(l->nome), "%s", CSDB_ULTIME);
  } else if (i == CSDB_FONTE_AGGIUNTE) {
    snprintf(l->nome, sizeof(l->nome), "%s", CSDB_AGGIUNTE);
  } else {
    for (j = prima; j < n_uscite; j++) {
      int volte = 0;
      if (uscite[j].tipo[0] == '\0') {
        continue;
      }
      for (k = prima; k < n_uscite; k++) {
        volte += strcmp(uscite[k].tipo, uscite[j].tipo) == 0;
      }
      if (volte > volte_meglio) {
        volte_meglio = volte;
        meglio = j;
      }
    }
    if (meglio >= 0) {
      snprintf(l->nome, sizeof(l->nome), "%s - top %d", uscite[meglio].tipo, l->n);
    } else {
      snprintf(l->nome, sizeof(l->nome), "Chart %d - top %d", i, l->n);
    }
    pulisci(l->nome, CSDB_NOME - 16);

    for (j = 0; j < n_liste; j++) {
      if (strcasecmp(liste[j].nome, l->nome) == 0) {
        char altro[16];
        size_t n = strlen(l->nome), m;
        snprintf(altro, sizeof(altro), " (%d)", i % 100);
        m = strlen(altro);
        if (n + m < sizeof(l->nome)) {
          memcpy(l->nome + n, altro, m + 1);
        }
        break;
      }
    }
  }
  n_liste++;
  n_tutte = n_liste;
  return l->n;
}






extern void sid_preload_rete_entra(void) __attribute__((weak));
extern void sid_preload_rete_esci(void) __attribute__((weak));
static void rete_del_lettore_esci(int *tenuta) {
  if (*tenuta && sid_preload_rete_esci) {
    sid_preload_rete_esci();
  }
}
#define RETE_DEL_LETTORE() \
  int rete_del_lettore_tenuta __attribute__((cleanup(rete_del_lettore_esci), unused)) = \
      (sid_preload_rete_entra ? (sid_preload_rete_entra(), 1) : 0)


















static int trasporto_rete(const char *url, char *buf, unsigned *len, const char *ua) {
  RETE_DEL_LETTORE();












































































  return circle_http_get_ua(CSDB_SITO, url, ua, buf, len);

}





static char email[64];
static int email_letta;


static int email_valida(const char *e) {
  int i, at = -1, chiocciole = 0, punto = 0;
  const int n = (int)strlen(e);

  if (n < 6 || n > 63) {
    return 0;
  }
  for (i = 0; i < n; i++) {
    const unsigned char c = (unsigned char)e[i];
    if (c == '@') {
      chiocciole++;
      at = i;
    } else if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '%' ||
                 c == '+' || c == '-')) {
      return 0;
    } else if (c == '.' && at >= 0 && i > at + 1 && i < n - 1) {
      punto = 1;
    }
  }
  return chiocciole == 1 && at > 0 && punto;
}

static void email_carica(void) {
  char riga[160];
  FILE *f;

  if (email_letta) {
    return;
  }
  email_letta = 1;
  email[0] = '\0';
  f = fopen(CSDB_EMAIL_FILE, "r");
  while (f != NULL && fgets(riga, sizeof(riga), f) != NULL) {
    char *v = strchr(riga, '=');
    if (v == NULL) {
      continue;
    }
    *v++ = '\0';
    v[strcspn(v, "\r\n")] = '\0';
    if (strcmp(riga, CSDB_EMAIL_CHIAVE) == 0 && email_valida(v)) {
      snprintf(email, sizeof(email), "%s", v);
    }
  }
  if (f != NULL) {
    fclose(f);
  }





}

int csdb_email_c_e(void) {
  email_carica();
  return email[0] != '\0';
}

const char *csdb_email(void) {
  email_carica();
  return email;
}


int csdb_email_imposta(const char *e) {
  char pulita[64];
  size_t j;
  FILE *f;

  email_carica();
  while (e != NULL && *e == ' ') {
    e++;
  }
  if (e != NULL && strlen(e) >= sizeof(pulita)) {
    return -1;
  }
  snprintf(pulita, sizeof(pulita), "%s", e != NULL ? e : "");
  for (j = strlen(pulita); j > 0 && pulita[j - 1] == ' '; j--) {
    pulita[j - 1] = '\0';
  }
  if (pulita[0] != '\0' && !email_valida(pulita)) {
    return -1;
  }
  f = fopen(CSDB_EMAIL_FILE, "w");
  if (f == NULL) {
    return -2;
  }
  if (pulita[0] != '\0') {
    fprintf(f, "%s=%s\n", CSDB_EMAIL_CHIAVE, pulita);
  }
  if (fclose(f) != 0) {
    return -2;
  }
  snprintf(email, sizeof(email), "%s", pulita);
  printf("[CSDB] l'e-mail %s (%s)\n", pulita[0] != '\0' ? "salvata" : "tolta", CSDB_EMAIL_FILE);
  return 0;
}


static uint64_t ultima_fine_us;
static uint64_t fermo_fino_us;
static unsigned blocco_s = CSDB_BLOCCO_S;

static unsigned fermo_ancora_s(void) {
  const uint64_t ora = adesso_us();
  return fermo_fino_us > ora ? (unsigned)((fermo_fino_us - ora + 999999u) / 1000000u) : 0;
}

static unsigned pausa_ms(void) {



  return CSDB_PAUSA_MS;

}



static int trasporto(const char *url, char *buf, unsigned *len) {
  char ua[160];
  uint64_t ora;
  unsigned ms;
  int st;

  if (!csdb_email_c_e()) {
    printf("[CSDB] %s: senza l'e-mail CSDb non si chiama\n", url);
    return CSDB_SENZA_EMAIL;
  }
  if (fermo_ancora_s() > 0) {
    printf("[CSDB] %s: fermo per il 429, ancora %u s\n", url, fermo_ancora_s());
    return CSDB_FERMO_429;
  }
  ms = pausa_ms();
  ora = adesso_us();
  if (ms > 0 && ultima_fine_us != 0 && ora < ultima_fine_us + (uint64_t)ms * 1000u) {
    const uint64_t fino = ultima_fine_us + (uint64_t)ms * 1000u;
    printf("[CSDB] pausa di %u ms prima di %s\n", (unsigned)((fino - ora) / 1000u), url);
    while (adesso_us() < fino) {
      cedi_il_turno();
    }
  }
  snprintf(ua, sizeof(ua), "%s (%s; %s)", CSDB_PROGRAMMA, CSDB_PAGINA, email);
  st = trasporto_rete(url, buf, len, ua);
  ultima_fine_us = adesso_us() | 1u;
  if (st == 429) {
    fermo_fino_us = ultima_fine_us + (uint64_t)blocco_s * 1000000u;
    printf("[CSDB] %s: 429, niente domande per %u s\n", url, blocco_s);
    blocco_s = blocco_s * 2 > CSDB_BLOCCO_MAX_S ? CSDB_BLOCCO_MAX_S : blocco_s * 2;
  } else if (st == 200) {
    blocco_s = CSDB_BLOCCO_S;
  }
  return st;
}

static void errore_di(int st, const char *url) {
  if (st == CSDB_SENZA_EMAIL) {
    sbaglio("CSDb asks for your e-mail:\nNetwork > CSDb E-mail");
  } else if (st == 429 || st == CSDB_FERMO_429) {
    sbaglio("too many requests (HTTP 429)\nwait %u s, then try again", fermo_ancora_s());
  } else if (st == 403) {
    sbaglio("request refused (HTTP 403)\ncheck Network > CSDb E-mail");
  } else if (st == -1) {



    sbaglio("No network:\nthe Pi must be on the Internet");
  } else if (st == -2) {
    sbaglio("%s not found (DNS)", CSDB_SITO);
  } else if (st == -ENOMEM) {
    sbaglio("Out of memory");
  } else if (st == CSDB_NON_CAPITA) {
    sbaglio("page not understood:\nmaintenance, or a WiFi login page?");
  } else if (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) {
    sbaglio("CSDb sends this elsewhere\n(HTTP %d, maybe HTTPS)", st);
  } else if (st < 0 || st == 408 || (st >= 550 && st != 553)) {
    sbaglio("No answer from %s (%d)", CSDB_SITO, st);
  } else if (st == 553) {
    sbaglio("File too big (32 MB)");
  } else if (st == 404) {
    sbaglio("Not on CSDb (HTTP 404)");
  } else {
    sbaglio("CSDb answered HTTP %d", st);
  }
  (void)url;
}


static int http_get(const char *url, char **dati, unsigned *n, unsigned primo) {
  unsigned max = primo;
  int giro;

  *dati = NULL;
  *n = 0;
  for (giro = 0; giro < 2; giro++) {
    unsigned len = max;
    char *b = malloc((size_t)max + 1);
    int st;

    if (b == NULL) {
      return -ENOMEM;
    }
    st = trasporto(url, b, &len);
    if (st == 200) {
      char *r = realloc(b, (size_t)len + 1);
      if (r != NULL) {
        b = r;
      }
      b[len] = '\0';


      if (strncmp(url, "/webservice/", 12) == 0 && strstr(b, "<CSDbData") == NULL) {
        free(b);
        return CSDB_NON_CAPITA;
      }
      *dati = b;
      *n = len;
      return 200;
    }
    free(b);
    if (st != 553 || max >= CSDB_MASSIMO) {
      return st;
    }
    max = CSDB_MASSIMO;
  }
  return 553;
}


static int pagina_web(const char *p, unsigned n) {
  unsigned i = n >= 3 && memcmp(p, "\xEF\xBB\xBF", 3) == 0 ? 3 : 0;

  while (i < n && (p[i] == ' ' || p[i] == '\t' || p[i] == '\r' || p[i] == '\n')) {
    i++;
  }
  return (n - i >= 14 && strncasecmp(p + i, "<!DOCTYPE html", 14) == 0) || (n - i >= 5 && strncasecmp(p + i, "<html", 5) == 0);
}


static int scarica(const char *url, const char **dati, unsigned *n) {
  struct csdb_tenuto *t = NULL;
  char *b = NULL;
  unsigned l = 0;
  int i, st;

  for (i = 0; i < CSDB_TENUTI; i++) {
    if (tenuti[i].stato != 0 && strcmp(tenuti[i].url, url) == 0 && (tenuti[i].scade == 0 || adesso_us() < tenuti[i].scade)) {
      t = &tenuti[i];
    }
  }
  if (t == NULL) {
    st = http_get(url, &b, &l, 2u * 1024u * 1024u);
    if (st == 410) {
      st = 404;
    }

    if (st == 200 && strncmp(url, "/webservice/", 12) != 0 && pagina_web(b, l)) {
      free(b);
      b = NULL;
      st = CSDB_NON_CAPITA;
    }
    if (st != 200 && st != 404) {
      errore_di(st, url);
      printf("[CSDB] %s: %s\n", url, errore);
      return st == 0 ? -EIO : st;
    }
    t = &tenuti[tenuti_prossimo++ % CSDB_TENUTI];
    free(t->dati);
    snprintf(t->url, sizeof(t->url), "%s", url);
    t->dati = st == 200 ? b : NULL;
    t->n = st == 200 ? l : 0;
    t->stato = st;
    t->scade = st == 200 ? 0 : adesso_us() + CSDB_VUOTA_US;
  }
  *dati = t->dati;
  *n = t->n;
  return t->stato;
}





static unsigned fonti_mancanti;
static uint64_t fonti_quando;

int csdb_pronto(void) {
  int i, prese = 0, risposte = 0;
  const int di_nuovo = n_liste > 0;


  if (n_liste > 0 && (fonti_mancanti == 0 || n_tutte > n_liste || circle_get_ticks64() - fonti_quando < 60000000u)) {
    return 0;
  }
  fonti_quando = circle_get_ticks64();
  errore[0] = '\0';
  if (uscite == NULL) {
    uscite = malloc(CSDB_USCITE * sizeof(*uscite));
    tutti_i_file = malloc(CSDB_FILE * sizeof(*tutti_i_file));
    if (uscite == NULL || tutti_i_file == NULL) {
      free(uscite);
      free(tutti_i_file);
      uscite = NULL;
      tutti_i_file = NULL;
      sbaglio("Out of memory");
      return -1;
    }
    max_uscite = CSDB_USCITE;
    max_file = CSDB_FILE;
  }
  if (!di_nuovo) {
    n_uscite = 0;
    n_file = 0;
    n_tutte = 0;
    fonti_mancanti = (1u << CSDB_LISTE) - 1u;
  }
  for (i = 0; i < CSDB_LISTE; i++) {
    char *b;
    unsigned n;
    int st, k;
    if ((fonti_mancanti & (1u << i)) == 0) {
      continue;
    }
    st = http_get(fonti[i], &b, &n, 2u * 1024u * 1024u);
    if (st == 200) {
      fonti_mancanti &= ~(1u << i);
    }
    if (st != 200) {
      errore_di(st, fonti[i]);
      printf("[CSDB] %s: %s\n", fonti[i], errore);
      if (st < 0 || st == 403 || st == 429 || st == 408 || st == 550) {
        break;
      }
      continue;
    }
    risposte++;
    k = lista_da(b, i);
    free(b);
    printf("[CSDB] %s: %u byte, %d uscite%s%s\n", fonti[i], n, k, k > 0 ? ", la lista " : " (non si vede)",
           k > 0 ? liste[n_liste - 1].nome : "");
    prese += k > 0;
  }
  if (di_nuovo) {
    errore[0] = '\0';
    return 0;
  }
  if (prese == 0) {
    if (risposte > 0 || errore[0] == '\0') {
      sbaglio("CSDb answered,\nbut with no releases");
    }
    n_liste = 0;
    n_tutte = 0;
    printf("[CSDB] liste: nessuna (%s)\n", errore);
    return -1;
  }
  errore[0] = '\0';
  printf("[CSDB] liste: %d, %d uscite, %d file\n", n_liste, n_uscite, n_file);
  return 0;
}


static int una_sola_id;
static int una_sola_presa;

static void una_sola(void *ctx) {
  struct csdb_uscita *u = ctx;
  if (una_sola_presa || letta.id != (unsigned)una_sola_id) {
    return;
  }
  una_sola_presa = 1;
  u->primo = n_file;
  u->n = metti_i_file();
}

static unsigned uscita_404;
static uint64_t uscita_404_fino;

static int link_della_uscita(int k) {
  struct csdb_uscita *u = &uscite[k];
  char url[96];
  char *b;
  unsigned n;
  int st;

  if (u->n > 0 || u->chiesta || (u->id == uscita_404 && adesso_us() < uscita_404_fino)) {
    return 0;
  }
  snprintf(url, sizeof(url), "/webservice/?type=release&id=%u&depth=1.5", u->id);
  st = http_get(url, &b, &n, 2u * 1024u * 1024u);
  if (st != 200) {
    errore_di(st, url);
    printf("[CSDB] %s: %s\n", url, errore);
    if (st != 404) {
      return -1;

    }
    uscita_404 = u->id;
    uscita_404_fino = adesso_us() + CSDB_VUOTA_US;
    return 0;
  }
  u->chiesta = 1;
  sid_anche_senza_link = 1;
  una_sola_id = (int)u->id;
  una_sola_presa = 0;
  xml_uscite(b, una_sola, u);
  sid_anche_senza_link = 0;
  free(b);
  printf("[CSDB] %s: i link dell'uscita %u a parte, %d file\n", url, u->id, u->n);
  return 0;
}



static int senza_rete;
static int cercate;


static void nome_tutti(int U, char *out, size_t max) {
  if (uscite[U].gruppo[0] != '\0') {
    snprintf(out, max, "%s%.80s", CSDB_TUTTI, uscite[U].gruppo);
  } else {
    snprintf(out, max, "%sgroup %u", CSDB_TUTTI, uscite[U].gruppo_id);
  }
  pulisci(out, CSDB_NOME - 16);
}



static void conta_info(const char *xml, int *totale, int *mandate) {
  const char *i = strstr(xml, "<Info>"), *f, *p;

  *totale = 0;
  *mandate = 0;
  if (i == NULL || (f = strstr(i, "</Info>")) == NULL) {
    return;
  }
  p = strstr(i, " - ");
  if (p != NULL && p < f) {
    *mandate = atoi(p + 3);
  }
  p = strstr(i, " of ");
  if (p != NULL && p < f) {
    *totale = atoi(p + 4);
  }
}




static void url_ricerca(const char *cercato, char *url, size_t max) {
  const char *p;
  size_t k = (size_t)snprintf(url, max, "/webservice/?type=search&stype=release&q=");

  for (p = cercato; *p != '\0' && k + 26 < max; p++) {
    unsigned char c = (unsigned char)*p;
    if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || c == '-' || c == '_' || c == '.' || c == '~') {
      url[k++] = (char)c;
    } else {
      k += (size_t)snprintf(url + k, max - k, "%%%02X", c);
    }
  }
  snprintf(url + k, max - k, "&depth=2&count=%d", CSDB_PIU_MAX);
}




static struct csdb_seguito *segui_da(const char *cercato) {
  static struct csdb_seguito s;

  memset(&s, 0, sizeof(s));
  snprintf(s.nodi[0].parola, sizeof(s.nodi[0].parola), "%s", cercato);
  s.nodi[0].ultima = -1;
  s.n = 1;
  return &s;
}





static int segui_quale(const struct csdb_seguito *s, int *lettera) {
  int k, c, meglio = CSDB_SEGUITO_ATTESE - 1, nodo = -1;

  for (k = s->n - 1; k >= 0; k--) {
    const struct csdb_nodo *o = &s->nodi[k];
    const int mancano = o->totale - o->mandate;
    if (mancano <= 0 || strlen(o->parola) > 61) {
      continue;
    }
    for (c = 0; c < CSDB_LETTERE; c++) {
      int attese;
      if (o->viste[c] == 0 || o->chiesta[c]) {
        continue;
      }
      attese = c == o->ultima ? mancano : o->viste[c] * mancano / o->mandate;
      if (attese > o->mandate - o->viste[c]) {
        attese = o->mandate - o->viste[c];
      }
      if (attese > meglio) {
        meglio = attese;
        nodo = k;
        *lettera = c;
      }
    }
  }
  return nodo;
}


static const char *nome_e_basta(const struct csdb_uscita *u) {
  const char *p = strlen(u->nome) > 4 ? u->nome + 4 : u->nome, *q;

  if (*p == '[' && (q = strstr(p, "] ")) != NULL) {
    p = q + 2;
  }
  return p;
}

static int prima_per_nome(const void *a, const void *b) {
  const struct csdb_uscita *x = a, *y = b;
  const int r = strcasecmp(nome_e_basta(x), nome_e_basta(y));

  return r != 0 ? r : (x->id > y->id) - (x->id < y->id);
}




static int segui_la_ricerca(struct csdb_da_lista *dl, int totale, int mandate) {
  struct csdb_seguito *s = dl->seguito;
  const int coda = n_uscite, rango = dl->rango;
  int i, in_tutto = mandate;

  s->nodi[0].totale = totale;
  s->nodi[0].mandate = mandate;
  if (mandate <= 0 || totale <= mandate || totale > mandate * (CSDB_SEGUITI + 1)) {
    return mandate;
  }
  while (s->n <= CSDB_SEGUITI && in_tutto < totale) {
    char url[CSDB_URL], *b;
    unsigned n;
    int st, c = 0;
    const int k = segui_quale(s, &c);
    struct csdb_nodo *o = &s->nodi[s->n];

    if (k < 0) {
      break;
    }
    s->nodi[k].chiesta[c] = 1;
    memset(o, 0, sizeof(*o));
    o->ultima = -1;
    snprintf(o->parola, sizeof(o->parola), "%.61s%c", s->nodi[k].parola, c < 26 ? 'a' + c : '0' + (c - 26));
    url_ricerca(o->parola, url, sizeof(url));
    st = http_get(url, &b, &n, 2u * 1024u * 1024u);
    if (st != 200) {
      printf("[CSDB] %s: HTTP %d, la ricerca resta con le uscite che ha\n", url, st);
      break;
    }
    s->n++;
    s->nuove = 0;
    xml_uscite(b, una_della_lista, dl);
    conta_info(b, &o->totale, &o->mandate);
    free(b);
    in_tutto += s->nuove;
    printf("[CSDB] ancora '%s': CSDb ne ha %d, ne manda %d, nuove %d (%d di %d)\n", o->parola, o->totale, o->mandate, s->nuove,
           in_tutto < totale ? in_tutto : totale, totale);
  }
  if (n_uscite - coda > 1) {
    qsort(&uscite[coda], (size_t)(n_uscite - coda), sizeof(uscite[0]), prima_per_nome);
  }
  for (i = coda; i < n_uscite; i++) {
    char t[8];
    snprintf(t, sizeof(t), "%03d", (rango + 1 + i - coda) % 1000);
    memcpy(uscite[i].nome, t, 3);
  }
  return in_tutto < totale ? in_tutto : totale;
}

static int dopo_404;



static int lista_dopo(unsigned char genere, const char *nome, const char *url, struct csdb_da_lista *dl, const char *vuota) {
  struct csdb_lista *l;
  char *b;
  unsigned n;
  int st, prima, i = n_tutte;
  int totale = 0, mandate = 0;

  if (n_tutte >= CSDB_LISTE_MAX) {
    sbaglio("Too many CSDb folders:\nrestart to open new ones");
    return -ENOMEM;
  }
  st = http_get(url, &b, &n, 2u * 1024u * 1024u);
  dopo_404 = st == 404;
  if (st != 200) {
    errore_di(st, url);
    printf("[CSDB] %s: %s\n", url, errore);
    return st == 404 ? -ENOENT : (st == -ENOMEM ? -ENOMEM : -EIO);
  }
  prima = n_uscite;
  dl->lista = i;
  xml_uscite(b, una_della_lista, dl);
  conta_info(b, &totale, &mandate);
  free(b);
  printf("[CSDB] %s: %u byte, %d uscite\n", url, n, n_uscite - prima);
  if (dl->seguito != NULL) {
    mandate = segui_la_ricerca(dl, totale, mandate);
  }
  if (n_uscite == prima) {
    sbaglio("%s", vuota);
    return -ENOENT;
  }
  l = &liste[i];
  memset(l, 0, sizeof(*l));
  snprintf(l->nome, sizeof(l->nome), "%s", nome);
  l->prima = prima;
  l->n = n_uscite - prima;
  l->genere = genere;
  l->fonte = -1;
  l->piu = -1;
  l->completa = 1;
  l->totale = totale;
  l->mandate = mandate;
  n_tutte++;
  return i;
}


static int lista_piu(int L) {
  char url[CSDB_URL], vuota[64], *c;
  struct csdb_da_lista dl;
  int r;

  if (liste[L].piu >= 0) {
    return liste[L].piu;
  }
  if (liste[L].piu == -2) {
    sbaglio("CSDb gives only %d here", liste[L].n);
    return -ENOENT;
  }
  if (senza_rete) {
    return -EAGAIN;
  }
  snprintf(url, sizeof(url), "%s", fonti[liste[L].fonte]);
  c = strstr(url, "count=100");
  if (c == NULL) {
    liste[L].piu = -2;
    sbaglio("CSDb gives only %d here", liste[L].n);
    return -ENOENT;
  }
  memcpy(c + 6, "500", 3);
  memset(&dl, 0, sizeof(dl));
  dl.salta = CSDB_PER_LISTA;
  dl.massimo = CSDB_PIU_MAX;
  snprintf(vuota, sizeof(vuota), "CSDb gives only %d here", liste[L].n);
  r = lista_dopo(CSDB_DI_PIU, CSDB_PIU, url, &dl, vuota);
  if (r >= 0) {
    liste[L].piu = r;
  } else if (r == -ENOENT && !dopo_404) {
    liste[L].piu = -2;
  }
  return r;
}


static int lista_gruppo(int U) {
  char url[96], nome[CSDB_NOME];
  struct csdb_da_lista dl;
  unsigned gid = uscite[U].gruppo_id;
  int i, r;

  for (i = n_liste; i < n_tutte; i++) {
    if (liste[i].genere == CSDB_GRUPPO && liste[i].chiave == gid) {
      return i;
    }
  }
  if (senza_rete) {
    return -EAGAIN;
  }
  nome_tutti(U, nome, sizeof(nome));
  snprintf(url, sizeof(url), "/webservice/?type=group&id=%u&depth=2", gid);
  memset(&dl, 0, sizeof(dl));
  dl.massimo = CSDB_GRUPPO_MAX;
  dl.con_anno = 1;
  r = lista_dopo(CSDB_GRUPPO, nome, url, &dl, "No releases of this group");
  if (r >= 0) {
    liste[r].chiave = gid;
  }
  return r;
}




static unsigned togli_filtri(const char *testo, char *resto, size_t max) {
  static const struct { const char *parola; int etichetta; } parole[] = {
    {"C128", 0}, {"SCPU", 1}, {"SUPERCPU", 1}, {"REU", 2}, {"EF", 3}, {"EASYFLASH", 3}, {"IDE64", 4}, {"DTV", 5},
  };
  unsigned bit = 0;
  size_t k = 0;
  const char *p = testo;

  resto[0] = '\0';
  while (*p != '\0') {
    size_t n = 0, j;
    int f = -1;
    while (*p == ' ') {
      p++;
    }
    if (*p == '\0') {
      break;
    }
    while (p[n] != '\0' && p[n] != ' ') {
      n++;
    }
    for (j = 0; j < sizeof(parole) / sizeof(parole[0]); j++) {
      if (strlen(parole[j].parola) == n && strncasecmp(p, parole[j].parola, n) == 0) {
        f = parole[j].etichetta;
      }
    }
    if (f >= 0) {
      bit |= 1u << f;
    } else if (k + n + 2 < max) {
      if (k > 0) {
        resto[k++] = ' ';
      }
      memcpy(resto + k, p, n);
      k += n;
      resto[k] = '\0';
    }
    p += n;
  }
  return bit;
}






static char avviso[200];

static void avviso_di(const struct csdb_lista *l) {
  avviso[0] = '\0';
  if (l->totale > 0 && l->mandate > 0 && l->totale > l->mandate) {


    snprintf(avviso, sizeof(avviso), "CSDb: %d matches, only %d shown\ntype more letters to narrow it", l->totale,
             l->n < l->mandate ? l->n : l->mandate);
  }
}

const char *csdb_avviso(void) {
  return avviso;
}



int csdb_cerca(const char *termine, char *cartella, int max) {
  char pulito[64], url[CSDB_URL], nome[CSDB_NOME];
  char cercato[64];
  unsigned filtro;
  struct csdb_da_lista dl;
  size_t j;
  int i, r;

  if (csdb_pronto() != 0) {
    return -1;
  }
  errore[0] = '\0';
  avviso[0] = '\0';
  while (termine != NULL && *termine == ' ') {
    termine++;
  }
  snprintf(pulito, sizeof(pulito), "%s", termine != NULL ? termine : "");
  for (j = strlen(pulito); j > 0 && pulito[j - 1] == ' '; j--) {
    pulito[j - 1] = '\0';
  }
  if (pulito[0] == '\0') {
    sbaglio("Type a name to search");
    return -1;
  }

  filtro = togli_filtri(pulito, cercato, sizeof(cercato));
  if (filtro == 0) {
    snprintf(cercato, sizeof(cercato), "%s", pulito);
  } else if (cercato[0] == '\0') {



    snprintf(cercato, sizeof(cercato), "%s", pulito);
    filtro = 0;
  }
  snprintf(nome, sizeof(nome), "%s%s", CSDB_RISULTATI, cercato);
  if (filtro != 0) {
    int e, primo = 1;
    size_t lu = strlen(nome);
    for (e = 0; e < N_ETICHETTE && lu + 10 < sizeof(nome); e++) {
      if (filtro & (1u << e)) {
        lu += (size_t)snprintf(nome + lu, sizeof(nome) - lu, "%s%s", primo ? " [" : " ", etichette[e]);
        primo = 0;
      }
    }
    if (lu + 2 < sizeof(nome)) {
      snprintf(nome + lu, sizeof(nome) - lu, "]");
    }
  }
  pulisci(nome, CSDB_NOME - 16);
  for (i = n_liste; i < n_tutte; i++) {
    if (liste[i].genere == CSDB_CERCATA && strcasecmp(liste[i].nome, nome) == 0) {
      snprintf(cartella, (size_t)max, "%s", liste[i].nome);
      avviso_di(&liste[i]);
      return 0;
    }
  }
  if (cercate >= CSDB_CERCATE_MAX) {
    sbaglio("Too many searches:\nrestart to search more");
    return -1;
  }
  url_ricerca(cercato, url, sizeof(url));
  memset(&dl, 0, sizeof(dl));
  dl.massimo = CSDB_GRUPPO_MAX;
  dl.seguito = segui_da(cercato);
  dl.filtro = filtro;
  dl.sito = 1;
  dl.termine = cercato;
  {
    char vuota[96];
    snprintf(vuota, sizeof(vuota), "Nothing on CSDb for:\n%.36s", pulito);
    r = lista_dopo(CSDB_CERCATA, nome, url, &dl, vuota);
  }
  if (r < 0) {
    return -1;
  }
  cercate++;
  snprintf(cartella, (size_t)max, "%s", liste[r].nome);
  printf("[CSDB] cercato '%s': %d uscite in '%s'\n", pulito, liste[r].n, liste[r].nome);
  printf("[CSDB] cercato '%s': CSDb ne ha %d, ne manda %d\n", pulito, liste[r].totale, liste[r].mandate);
  avviso_di(&liste[r]);
  return 0;
}



static unsigned leggi16(const unsigned char *p) {
  return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static uint32_t leggi32(const unsigned char *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t crc_di(const unsigned char *p, unsigned n) {
  uint32_t c = 0xFFFFFFFFu;
  int k;

  while (n-- > 0) {
    c ^= *p++;
    for (k = 0; k < 8; k++) {
      c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
  }
  return c ^ 0xFFFFFFFFu;
}

struct csdb_voce {
  const char *nome;
  unsigned nl;
  uint32_t metodo, crc, csize, usize, loff;
};

static int zip_inizio(const unsigned char *z, unsigned n, unsigned *p, unsigned *voci, unsigned *fine) {
  long e;

  if (n < 22) {
    return -EIO;
  }
  for (e = (long)n - 22; e >= 0 && (long)n - e <= 65557; e--) {
    if (leggi32(z + e) == 0x06054b50u) {
      break;
    }
  }
  if (e < 0 || (long)n - e > 65557) {
    return -EIO;
  }
  *fine = (unsigned)e;
  *voci = leggi16(z + e + 10);
  *p = leggi32(z + e + 16);
  return 0;
}

static int zip_voce(const unsigned char *z, unsigned fine, unsigned *p, struct csdb_voce *v) {
  unsigned nl, el, cl;

  if (*p > fine || fine - *p < 46 || leggi32(z + *p) != 0x02014b50u) {
    return -EIO;
  }
  nl = leggi16(z + *p + 28);
  el = leggi16(z + *p + 30);
  cl = leggi16(z + *p + 32);
  if (fine - *p - 46 < nl) {
    return -EIO;
  }
  v->nome = (const char *)z + *p + 46;
  v->nl = nl;
  v->metodo = leggi16(z + *p + 10);
  v->crc = leggi32(z + *p + 16);
  v->csize = leggi32(z + *p + 20);
  v->usize = leggi32(z + *p + 24);
  v->loff = leggi32(z + *p + 42);
  *p += 46 + nl + el + cl;
  return 0;
}

static int zip_dati(const unsigned char *z, unsigned n, const struct csdb_voce *v, char **dati, unsigned *dim) {
  unsigned inizio;
  char *out;

  *dati = NULL;
  *dim = 0;
  if (v->usize > CSDB_MASSIMO) {
    return -EFBIG;
  }
  if (v->loff > n || n - v->loff < 30 || leggi32(z + v->loff) != 0x04034b50u) {
    return -EIO;
  }
  inizio = v->loff + 30 + leggi16(z + v->loff + 26) + leggi16(z + v->loff + 28);
  if (inizio > n || v->csize > n - inizio) {
    return -EIO;
  }
  out = malloc((size_t)v->usize + 1);
  if (out == NULL) {
    return -ENOMEM;
  }
  if (v->metodo == 0 && v->csize == v->usize) {
    memcpy(out, z + inizio, v->usize);
  } else if (v->metodo == 8) {
    size_t in_n = v->csize, out_n = v->usize;
    tinfl_status st;
    tinfl_init(&csdb_infl);
    st = tinfl_decompress(&csdb_infl, z + inizio, &in_n, (mz_uint8 *)out, (mz_uint8 *)out, &out_n,
                          TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    if (st != TINFL_STATUS_DONE || out_n != v->usize) {
      free(out);
      return -EIO;
    }
  } else {
    free(out);
    return -EIO;
  }
  if (crc_di((const unsigned char *)out, v->usize) != v->crc) {
    free(out);
    return -EIO;
  }
  out[v->usize] = '\0';
  *dati = out;
  *dim = v->usize;
  return 0;
}

static int zip_cerca(const unsigned char *z, unsigned n, const char *nome, struct csdb_voce *trovata) {
  struct csdb_voce v;
  unsigned p, voci, fine, k;
  size_t l = strlen(nome);

  if (zip_inizio(z, n, &p, &voci, &fine) < 0) {
    return -EIO;
  }
  for (k = 0; k < voci; k++) {
    if (zip_voce(z, fine, &p, &v) < 0) {
      return -EIO;
    }
    if (v.nl == l && strncasecmp(v.nome, nome, l) == 0) {
      *trovata = v;
      return 0;
    }
  }
  return -ENOENT;
}

static struct csdb_cartella *cartella_nuova(int max);
static void cartella_metti(struct csdb_cartella *c, const char *nome, int cartella);
void csdb_chiudi_cartella(void *cp);



static struct csdb_cartella *zip_elenco(const unsigned char *z, unsigned n, const char *dentro, int *r) {
  struct csdb_cartella *c;
  struct csdb_voce v;
  unsigned p, voci, fine, k;
  size_t ld = strlen(dentro);
  int c_e = ld == 0;

  if (zip_inizio(z, n, &p, &voci, &fine) < 0) {
    *r = -EIO;
    return NULL;
  }
  c = cartella_nuova((int)voci + 1);
  if (c == NULL) {
    *r = -ENOMEM;
    return NULL;
  }
  for (k = 0; k < voci; k++) {
    char nome[CSDB_NOME];
    const char *resto;
    unsigned lr, lp;
    int cart, i, gia = 0;
    if (zip_voce(z, fine, &p, &v) < 0) {
      csdb_chiudi_cartella(c);
      *r = -EIO;
      return NULL;
    }
    if (ld > 0) {
      if (v.nl <= ld || strncasecmp(v.nome, dentro, ld) != 0 || v.nome[ld] != '/') {
        continue;
      }
      resto = v.nome + ld + 1;
      lr = v.nl - (unsigned)ld - 1;
    } else {
      resto = v.nome;
      lr = v.nl;
    }
    if (lr == 0) {
      c_e = 1;
      continue;
    }
    c_e = 1;
    for (lp = 0; lp < lr && resto[lp] != '/'; lp++) {
    }
    cart = lp < lr;
    if (lp == 0 || lp >= CSDB_NOME - 12) {
      continue;
    }
    memcpy(nome, resto, lp);
    nome[lp] = '\0';
    for (i = 0; nome[i] != '\0'; i++) {
      if ((unsigned char)nome[i] < 32 || strchr("\\:*?\"<>|", nome[i]) != NULL) {
        break;
      }
    }
    if (nome[i] != '\0' || nome[0] == '.') {
      continue;
    }
    for (i = 0; i < c->n && !gia; i++) {
      gia = strcmp(c->nomi[i], nome) == 0;
    }
    if (!gia) {
      cartella_metti(c, nome, cart);
    }
  }
  if (!c_e) {
    csdb_chiudi_cartella(c);
    *r = -ENOENT;
    return NULL;
  }
  *r = 0;
  return c;
}




static int parti_di(const char *percorso, char parti[CSDB_LIVELLI][CSDB_NOME]) {
  const char *p = percorso;
  int n = 0;

  if (strncasecmp(p, "CSDB:", 5) == 0) {
    p += 5;
  }
  for (;;) {
    size_t l;
    while (*p == '/' || *p == '\\') {
      p++;
    }
    if (*p == '\0') {
      return n;
    }
    l = strcspn(p, "/\\");
    if (n >= CSDB_LIVELLI || l >= CSDB_NOME) {
      return -1;
    }
    memcpy(parti[n], p, l);
    parti[n][l] = '\0';
    if (strcmp(parti[n], ".") != 0) {
      n++;
    }
    p += l;
  }
}

static int trova(const char *percorso, struct csdb_dove *d) {
  char parti[CSDB_LIVELLI][CSDB_NOME];
  int n, i;

  memset(d, 0, sizeof(*d));
  d->lista = d->uscita = d->file = -1;
  d->macchina = -1;
  if (percorso == NULL || (n = parti_di(percorso, parti)) < 0) {
    return -ENOENT;
  }
  if (csdb_pronto() != 0) {
    return -EIO;
  }

  if (n > 0) {
    int m = cs_di(parti[0]);
    if (m >= 0) {
      d->macchina = m;
      memmove(parti[0], parti[1], (size_t)(n - 1) * sizeof(parti[0]));
      n--;
    }
  }



  d->livello = 0;
  if (n == 0) {
    return 0;
  }
  for (i = 0; i < n_tutte; i++) {
    if ((liste[i].genere == CSDB_RADICE || liste[i].genere == CSDB_CERCATA) && strcasecmp(liste[i].nome, parti[0]) == 0) {
      break;
    }
  }
  if (i == n_tutte) {
    return -ENOENT;
  }
  {
    int L = i, U = -1, k, r;
    d->livello = 1;
    d->lista = L;
    for (k = 1; k < n; k++) {
      if (U < 0) {
        if (liste[L].genere == CSDB_RADICE && !liste[L].completa && strcasecmp(parti[k], CSDB_PIU) == 0) {
          r = lista_piu(L);
          if (r < 0) {
            return r;
          }
          L = r;
          d->lista = L;
          continue;
        }
        for (i = 0; i < liste[L].n && strcasecmp(uscite[liste[L].prima + i].nome, parti[k]) != 0; i++) {
        }
        if (i == liste[L].n) {
          return -ENOENT;
        }
        U = liste[L].prima + i;
        d->livello = 2;
        d->uscita = U;
        continue;
      }
      if (uscite[U].n == 0 && !uscite[U].chiesta) {
        if (senza_rete) {
          return -EAGAIN;
        }
        if (link_della_uscita(U) < 0) {
          return -EIO;
        }
      }
      if (uscite[U].gruppo_id != 0 && liste[L].genere != CSDB_GRUPPO) {
        char tutti[CSDB_NOME];
        nome_tutti(U, tutti, sizeof(tutti));
        if (strcasecmp(parti[k], tutti) == 0) {
          r = lista_gruppo(U);
          if (r < 0) {
            return r;
          }
          L = r;
          U = -1;
          d->livello = 1;
          d->lista = L;
          d->uscita = -1;
          continue;
        }
      }
      for (i = 0; i < uscite[U].n && strcasecmp(tutti_i_file[uscite[U].primo + i].nome, parti[k]) != 0; i++) {
      }
      if (i == uscite[U].n) {
        return -ENOENT;
      }
      d->file = uscite[U].primo + i;
      d->livello = 3;
      k++;
      break;
    }
    if (k < n) {
      size_t q = 0;
      if (d->file < 0 || !tutti_i_file[d->file].zip) {
        return -ENOENT;
      }
      for (i = k; i < n; i++) {
        int w = snprintf(d->dentro + q, sizeof(d->dentro) - q, "%s%s", q > 0 ? "/" : "", parti[i]);
        if (w < 0 || (size_t)w >= sizeof(d->dentro) - q) {
          return -ENOENT;
        }
        q += (size_t)w;
      }
      d->livello = 4;
    }
  }
  return 0;
}




int csdb_serve_rete(const char *percorso) {
  struct csdb_dove d;
  int r;

  if (n_liste == 0) {
    return 0;
  }
  senza_rete = 1;
  r = trova(percorso, &d);
  senza_rete = 0;
  if (r == 0 && d.livello == 2 && uscite[d.uscita].n == 0 && !uscite[d.uscita].chiesta) {
    r = -EAGAIN;
  }
  if (r == 0 && d.livello >= 3 && tutti_i_file[d.file].zip) {
    r = -EAGAIN;
  }
  return r != 0;
}


int csdb_prepara(const char *percorso) {
  struct csdb_dove d;
  int r;

  errore[0] = '\0';
  r = trova(percorso, &d);
  if (r == 0 && d.livello == 2 && uscite[d.uscita].n == 0 && link_della_uscita(d.uscita) < 0) {
    r = -EIO;
  }
  if (r == 0 && d.livello >= 3 && tutti_i_file[d.file].zip) {
    void *h = csdb_apri_cartella(percorso);
    if (h == NULL) {
      r = errno != 0 ? -errno : -EIO;
    } else {
      csdb_chiudi_cartella(h);
    }
  }
  if (r != 0 && errore[0] == '\0') {
    sbaglio(r == -ENOENT ? "Not on CSDb" : "CSDb does not answer");
  }
  return r == 0 ? 0 : -1;
}



int csdb_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione) {
  struct csdb_dove d;
  const struct csdb_file *f;
  const char *z;
  unsigned n;
  int r, st;

  *dati = NULL;
  *dimensione = 0;
  r = trova(percorso, &d);
  if (r < 0) {
    return r == -EIO ? -EIO : -ENOENT;
  }
  if (d.livello < 3) {
    return -ENOENT;
  }
  f = &tutti_i_file[d.file];
  if (f->zip && d.livello == 3) {
    return -ENOENT;
  }
  if (strncmp(f->percorso, CSDB_DA_HVSC, 5) == 0) {
    r = hvsc_leggi_percorso != NULL ? hvsc_leggi_percorso(f->percorso + 5, dati, dimensione) : -ENOENT;
    if (r != 0 && hvsc_errore != NULL) {
      sbaglio("%s", hvsc_errore());
    }
    printf("[CSDB] il SID %s dall'HVSC: %d (%u byte)\n", f->percorso + 5, r, *dimensione);
    return r;
  }
  st = scarica(f->percorso, &z, &n);
  if (st == 404) {
    errore_di(404, f->percorso);
    printf("[CSDB] %s: %s\n", f->percorso, errore);
    return -ENOENT;
  }
  if (st != 200) {
    return -EIO;
  }
  if (d.livello >= 4) {
    struct csdb_voce v;
    r = zip_cerca((const unsigned char *)z, n, d.dentro, &v);
    if (r == 0) {
      r = zip_dati((const unsigned char *)z, n, &v, dati, dimensione);
    }
    if (r == -EIO) {
      sbaglio("Damaged file on CSDb");
    } else if (r == -EFBIG) {
      sbaglio("File too big (32 MB)");
    } else if (r == -ENOMEM) {
      sbaglio("Out of memory");
    }
    printf("[CSDB] %s, %s: %s (%u byte)\n", f->percorso, d.dentro, r == 0 ? "scompattato" : (r == -ENOENT ? "non c'e'" : errore),
           *dimensione);
    return r;
  }
  if (n > CSDB_MASSIMO) {
    printf("[CSDB] %s: %u byte, troppo grande\n", f->percorso, n);
    sbaglio("File too big (32 MB)");
    return -EFBIG;
  }
  *dati = malloc((size_t)n + 1);
  if (*dati == NULL) {
    return -ENOMEM;
  }
  memcpy(*dati, z, n);
  (*dati)[n] = '\0';
  *dimensione = n;
  return 0;
}

int csdb_stat(const char *percorso, unsigned long long *dimensione, int *cartella) {
  struct csdb_dove d;
  const struct csdb_file *f;
  const char *z;
  unsigned n;
  int r, st;

  *dimensione = 0;
  *cartella = 0;
  r = trova(percorso, &d);
  if (r < 0) {
    return r;
  }
  if (d.livello <= 2) {
    *cartella = 1;
    return 0;
  }
  f = &tutti_i_file[d.file];
  if (f->zip && d.livello == 3) {
    *cartella = 1;
    return 0;
  }
  if (strncmp(f->percorso, CSDB_DA_HVSC, 5) == 0) {
    return hvsc_misura_percorso != NULL ? hvsc_misura_percorso(f->percorso + 5, dimensione) : -ENOENT;
  }
  st = scarica(f->percorso, &z, &n);
  if (st == 404) {
    return -ENOENT;
  }
  if (st != 200) {
    return -EIO;
  }
  if (d.livello >= 4) {
    struct csdb_voce v;
    r = zip_cerca((const unsigned char *)z, n, d.dentro, &v);
    if (r == 0) {
      *dimensione = v.usize;
      return 0;
    }
    if (r == -ENOENT) {
      struct csdb_cartella *c = zip_elenco((const unsigned char *)z, n, d.dentro, &r);
      if (c != NULL) {
        csdb_chiudi_cartella(c);
        *cartella = 1;
        return 0;
      }
    }
    return r;
  }
  *dimensione = n;
  return 0;
}



static int confronta(const void *a, const void *b) {
  int r = strcasecmp((const char *)a, (const char *)b);
  return r != 0 ? r : strcmp((const char *)a, (const char *)b);
}

static struct csdb_cartella *cartella_nuova(int max) {
  struct csdb_cartella *c = calloc(1, sizeof(*c));

  if (c == NULL) {
    return NULL;
  }
  if (max < 1) {
    max = 1;
  }
  c->nomi = malloc((size_t)max * CSDB_NOME);
  c->cartella = malloc((size_t)max);
  if (c->nomi == NULL || c->cartella == NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
    return NULL;
  }
  return c;
}

static void cartella_metti(struct csdb_cartella *c, const char *nome, int cartella) {
  snprintf(c->nomi[c->n], CSDB_NOME, "%s", nome);
  c->cartella[c->n++] = (unsigned char)cartella;
}


static void cartella_ordina(struct csdb_cartella *c) {
  int i;

  if (c->n < 2) {
    return;
  }
  for (i = 0; i < c->n; i++) {
    c->nomi[i][CSDB_NOME - 1] = (char)c->cartella[i];
  }
  qsort(c->nomi, (size_t)c->n, CSDB_NOME, confronta);
  for (i = 0; i < c->n; i++) {
    c->cartella[i] = (unsigned char)c->nomi[i][CSDB_NOME - 1];
    c->nomi[i][CSDB_NOME - 1] = '\0';
  }
}

void csdb_chiudi_cartella(void *cp) {
  struct csdb_cartella *c = cp;

  if (c != NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
  }
}

void *csdb_apri_cartella(const char *percorso) {
  struct csdb_dove d;
  struct csdb_cartella *c = NULL;
  int i;
  int r = trova(percorso, &d);

  if (r < 0) {
    errno = -r;
    return NULL;
  }
  if (d.livello >= 3) {
    const struct csdb_file *f = &tutti_i_file[d.file];
    const char *z;
    unsigned n;
    int st;
    if (!f->zip) {
      errno = ENOTDIR;
      return NULL;
    }
    st = scarica(f->percorso, &z, &n);
    if (st == 404) {
      errno = ENOENT;
      return NULL;
    }
    if (st != 200) {
      errno = EIO;
      return NULL;
    }
    c = zip_elenco((const unsigned char *)z, n, d.dentro, &r);
    if (c == NULL) {
      if (r == -EIO) {
        printf("[CSDB] %s: lo zip e' rovinato\n", f->percorso);
        sbaglio("Damaged file on CSDb");
      }
      errno = -r;
      return NULL;
    }
    cartella_ordina(c);
    return c;
  }
  switch (d.livello) {
  case 0:

    if (d.macchina < 0 && mac_attive()) {
      int ordine[4], q = cs_radice(ordine);
      c = cartella_nuova(q);
      for (i = 0; c != NULL && i < q; i++) {
        cartella_metti(c, cs_cartella(ordine[i]), 1);
      }
      break;
    }


    c = cartella_nuova(n_tutte + 1);
    for (i = 0; c != NULL && i < n_tutte; i++) {

      if (liste[i].genere == CSDB_RADICE && !solo_ricerca(d.macchina) &&
          (lista_ha(&liste[i], d.macchina) || liste[i].fonte == 0 || liste[i].fonte == CSDB_FONTE_AGGIUNTE)) {
        cartella_metti(c, liste[i].nome, 1);
      }
    }
    if (c != NULL) {
      cartella_metti(c, CSDB_VOCE_CERCA, 1);
    }
    for (i = 0; c != NULL && i < n_tutte; i++) {
      if (liste[i].genere == CSDB_CERCATA && lista_ha(&liste[i], d.macchina) &&
          (!solo_ricerca(d.macchina) || strncmp(liste[i].nome, CSDB_RISULTATI, strlen(CSDB_RISULTATI)) == 0)) {
        cartella_metti(c, liste[i].nome, 1);
      }
    }
    break;
  case 1: {
    const struct csdb_lista *l = &liste[d.lista];
    c = cartella_nuova(l->n + 1);
    for (i = 0; c != NULL && i < l->n; i++) {
      if (d.macchina < 0 || appartiene(&uscite[l->prima + i], d.macchina)) {
        cartella_metti(c, uscite[l->prima + i].nome, 1);
      }
    }

    if (c != NULL && l->genere == CSDB_RADICE && !l->completa && l->piu != -2) {
      cartella_metti(c, CSDB_PIU, 1);
    }
    break;
  }
  default: {
    const struct csdb_uscita *u = &uscite[d.uscita];
    if (u->n == 0 && link_della_uscita(d.uscita) < 0) {
      errno = EIO;
      return NULL;
    }
    c = cartella_nuova(u->n + 1);
    for (i = 0; c != NULL && i < u->n; i++) {
      cartella_metti(c, tutti_i_file[u->primo + i].nome, tutti_i_file[u->primo + i].zip);
    }

    if (c != NULL && u->gruppo_id != 0 && liste[d.lista].genere != CSDB_GRUPPO) {
      char tutti[CSDB_NOME];
      nome_tutti(d.uscita, tutti, sizeof(tutti));
      cartella_metti(c, tutti, 1);
    }
    break;
  }
  }
  if (c == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  return c;
}

int csdb_leggi_cartella(void *cp, char *nome, int max, int *cartella) {
  struct csdb_cartella *c = cp;

  if (c == NULL || c->i >= c->n) {
    return 0;
  }
  snprintf(nome, (size_t)max, "%s", c->nomi[c->i]);
  *cartella = c->cartella[c->i];
  c->i++;
  return 1;
}

void csdb_riavvolgi_cartella(void *cp) {
  if (cp != NULL) {
    ((struct csdb_cartella *)cp)->i = 0;
  }
}



int csdb_cerca_in(const char *dove, const char *termine, char *cartella, int max) {
  char parti[CSDB_LIVELLI][CSDB_NOME], nome[CSDB_NOME], resto[64];
  int n, m = -1, i, r;
  unsigned filtro;

  if (dove != NULL && (n = parti_di(dove, parti)) > 0) {
    m = cs_di(parti[0]);
  }
  r = csdb_cerca(termine, nome, sizeof(nome));
  if (r != 0) {
    return r;
  }
  if (m < 0) {
    snprintf(cartella, (size_t)max, "%s", nome);
    return 0;
  }
  filtro = togli_filtri(termine, resto, sizeof(resto));
  if (filtro & (1u << 0)) {
    m = MAC_C128;
  } else if (filtro & (1u << 5)) {
    m = MAC_DTV;
  }
  for (i = n_liste; i < n_tutte; i++) {
    if (liste[i].genere == CSDB_CERCATA && strcasecmp(liste[i].nome, nome) == 0) {
      if (!lista_ha(&liste[i], m)) {




        if (liste[i].totale > liste[i].mandate && liste[i].mandate > 0) {


          sbaglio("none for %s\nin the first %d: add more letters", cs_cartella(m), liste[i].mandate);
          return -1;
        }

        static const int altre[] = {MAC_C64, MAC_C128, MAC_DTV};
        int a, q, quante = 0, dove_sono = -1;
        for (a = 0; a < (int)(sizeof(altre) / sizeof(altre[0])); a++) {
          q = altre[a] != m ? lista_quante(&liste[i], altre[a]) : 0;
          if (q > quante) {
            quante = q;
            dove_sono = altre[a];
          }
        }
        if (dove_sono >= 0) {
          sbaglio("Nothing in %s for:\n%.12s (found %d in %s)", cs_cartella(m), termine, quante, cs_cartella(dove_sono));
        } else {
          sbaglio("Nothing in %s for:\n%.38s", cs_cartella(m), termine);
        }
        return -1;
      }
      break;
    }
  }







  if (i < n_tutte && liste[i].totale > liste[i].mandate && liste[i].mandate > 0) {
    snprintf(avviso, sizeof(avviso), "CSDb: %d for %s\nin the first %d: add more letters", lista_quante(&liste[i], m),
             cs_cartella(m), liste[i].mandate);
  }
  snprintf(cartella, (size_t)max, "%s/%s", cs_cartella(m), nome);
  return 0;
}




int csdb_categorie_qui(const char *dove) {
  char parti[CSDB_LIVELLI][CSDB_NOME];

  if (dove == NULL || parti_di(dove, parti) <= 0) {
    return 1;
  }
  return !solo_ricerca(cs_di(parti[0]));
}






#define CSDB_CAT_DEMO 1
#define CSDB_CAT_GIOCHI 2
#define CSDB_CAT_ALTRO 3
static const char *const categorie[4] = {"All", "Demos", "Games", "Other"};

int csdb_categoria_di(const char *tipo) {
  if (contiene(tipo, "Game")) {
    return CSDB_CAT_GIOCHI;
  }
  if (contiene(tipo, "Demo") || contiene(tipo, "Intro") || contiene(tipo, "Invitation")) {
    return CSDB_CAT_DEMO;
  }
  return contiene(tipo, "Crack") ? CSDB_CAT_GIOCHI : CSDB_CAT_ALTRO;
}



static int lista_di_categoria(const char *nome, const int *da, int nda, int cat) {
  struct csdb_lista *l;
  int i, j, prima = n_uscite, rango = 0;

  if (n_tutte >= CSDB_LISTE_MAX) {
    sbaglio("Too many CSDb folders:\nrestart to open new ones");
    return -ENOMEM;
  }
  for (j = 0; j < nda; j++) {
    const int p0 = liste[da[j]].prima, n0 = liste[da[j]].n;
    for (i = 0; i < n0; i++) {
      struct csdb_uscita *u;
      if (csdb_categoria_di(uscite[p0 + i].tipo) != cat) {
        continue;
      }
      if (!posto_per_un_uscita()) {
        n_uscite = prima;
        sbaglio("Out of memory");
        return -ENOMEM;
      }
      u = &uscite[n_uscite++];
      *u = uscite[p0 + i];
      rango++;
      if (u->nome[0] >= '0' && u->nome[0] <= '9' && u->nome[1] >= '0' && u->nome[1] <= '9' && u->nome[2] >= '0' &&
          u->nome[2] <= '9' && u->nome[3] == ' ') {
        char t[8];
        snprintf(t, sizeof(t), "%03d", rango % 1000);
        memcpy(u->nome, t, 3);
      }
    }
  }
  if (n_uscite == prima) {
    return -ENOENT;
  }
  l = &liste[n_tutte];
  memset(l, 0, sizeof(*l));
  snprintf(l->nome, sizeof(l->nome), "%s", nome);
  l->prima = prima;
  l->n = n_uscite - prima;
  l->genere = CSDB_CERCATA;
  l->fonte = -1;
  l->piu = -1;
  l->completa = 1;
  return n_tutte++;
}



static int senza_tipo(int m, int cat) {
  if (solo_ricerca(m) && cat != CSDB_CAT_ALTRO) {
    sbaglio("%s releases on CSDb\nhave no Demos or Games type", cs_cartella(m));
    return 1;
  }
  return 0;
}






int csdb_cerca_cat(const char *dove, const char *termine, int cat, char *cartella, int max) {
  char base[CSDB_NOME + 16], nome[CSDB_NOME], pulito[64], pre[16] = "";
  const char *b;
  int i, r, L = -1, m = -1, da[2], nda = 0;
  size_t j;

  if (cat < CSDB_CAT_DEMO || cat > CSDB_CAT_ALTRO) {
    return csdb_cerca_in(dove, termine, cartella, max);
  }
  while (termine != NULL && *termine == ' ') {
    termine++;
  }
  snprintf(pulito, sizeof(pulito), "%s", termine != NULL ? termine : "");
  for (j = strlen(pulito); j > 0 && pulito[j - 1] == ' '; j--) {
    pulito[j - 1] = '\0';
  }
  if (pulito[0] != '\0') {
    r = csdb_cerca_in(dove, pulito, base, sizeof(base));
    if (r != 0) {
      return r;
    }
    b = strrchr(base, '/');
    if (b != NULL) {
      snprintf(pre, sizeof(pre), "%.*s", (int)(b - base), base);
      m = cs_di(pre);
      b++;
    } else {
      b = base;
    }
    for (i = n_liste; i < n_tutte && L < 0; i++) {
      if (liste[i].genere == CSDB_CERCATA && strcasecmp(liste[i].nome, b) == 0) {
        L = i;
      }
    }
    if (L < 0) {
      sbaglio("Search lost:\ntry again");
      return -1;
    }
    if (senza_tipo(m, cat)) {
      return -1;
    }
    snprintf(nome, sizeof(nome), "%s (%s)", liste[L].nome, categorie[cat]);
  } else {
    char parti[CSDB_LIVELLI][CSDB_NOME];
    if (dove != NULL && parti_di(dove, parti) > 0) {
      m = cs_di(parti[0]);
      if (m >= 0) {
        snprintf(pre, sizeof(pre), "%s", cs_cartella(m));
      }
    }
    if (senza_tipo(m, cat)) {
      return -1;
    }
    if (csdb_pronto() != 0) {
      return -1;
    }
    errore[0] = '\0';
    avviso[0] = '\0';
    for (i = 0; i < n_liste && L < 0; i++) {
      if (liste[i].genere == CSDB_RADICE && liste[i].fonte == 0) {
        L = i;
      }
    }
    if (L < 0) {
      sbaglio("No latest releases:\nCSDb did not send them");
      return -1;
    }
    snprintf(nome, sizeof(nome), "Latest - %s", categorie[cat]);
  }
  pulisci(nome, CSDB_NOME - 16);
  r = -1;
  for (i = n_liste; i < n_tutte && r < 0; i++) {
    if (liste[i].genere == CSDB_CERCATA && strcasecmp(liste[i].nome, nome) == 0) {
      r = i;
    }
  }
  if (r < 0) {
    if (cercate >= CSDB_CERCATE_MAX) {
      sbaglio("Too many searches:\nrestart to search more");
      return -1;
    }
    da[nda++] = L;
    if (pulito[0] == '\0' && !liste[L].completa) {
      int p = lista_piu(L);
      if (p >= 0) {
        da[nda++] = p;
      } else if (p != -ENOENT && p != -EAGAIN) {
        return -1;
      }
    }
    r = lista_di_categoria(nome, da, nda, cat);
    if (r == -ENOENT) {
      if (pulito[0] != '\0') {
        sbaglio("No %.5s on CSDb for:\n%.30s", categorie[cat], pulito);
      } else {
        sbaglio("No %.5s among the latest\n%d CSDb releases", categorie[cat], liste[L].n + (nda > 1 ? liste[da[1]].n : 0));
      }
      return -1;
    }
    if (r < 0) {
      return -1;
    }
    cercate++;
    printf("[CSDB] categoria %s: %d uscite in '%s'\n", categorie[cat], liste[r].n, liste[r].nome);
  }
  if (m >= 0 && !lista_ha(&liste[r], m)) {
    if (pulito[0] != '\0') {
      sbaglio("No %.5s in %s for:\n%.30s", categorie[cat], cs_cartella(m), pulito);
    } else {
      sbaglio("No %.5s in %s among\nthe latest CSDb releases", categorie[cat], cs_cartella(m));
    }
    return -1;
  }
  if (pre[0] != '\0') {
    snprintf(cartella, (size_t)max, "%s/%s", pre, liste[r].nome);
  } else {
    snprintf(cartella, (size_t)max, "%s", liste[r].nome);
  }
  return 0;
}
