





































#include "csdb.h"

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








int circle_http_get(const char *host, const char *percorso, char *dati, unsigned *lunghezza);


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


struct csdb_letta {
  unsigned id;
  char nome[CSDB_NOME];
  char tipo[CSDB_TIPO];
  char gruppo[CSDB_NOME];
  char scener[CSDB_NOME];
  unsigned gruppo_id;
  char anno[8];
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
        } else if (d == 3 && strcmp(pila[rel + 1], "ReleasedBy") == 0) {
          if (strcmp(pila[rel + 2], "Group") == 0 && strcmp(nome, "ID") == 0 && letta.gruppo_id == 0 && letta.gruppo[0] == '\0') {
            letta.gruppo_id = (unsigned)strtoul(t, NULL, 10);
          } else if (strcmp(pila[rel + 2], "Group") == 0 && strcmp(nome, "Name") == 0 && letta.gruppo[0] == '\0') {
            testo(t, letta.gruppo, sizeof(letta.gruppo), 1);
          } else if (strcmp(pila[rel + 2], "Handle") == 0 && strcmp(nome, "Handle") == 0 && letta.scener[0] == '\0') {
            testo(t, letta.scener, sizeof(letta.scener), 1);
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

  if (hvsc_disponibile == NULL || !hvsc_disponibile()) {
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
          snprintf(f->nome, sizeof(f->nome), "%.70s (%d).%.20s", base, volte, punto + 1);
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



struct csdb_da_lista {
  int lista;
  int rango;
  int salta;
  int massimo;
  int con_anno;
  unsigned filtro;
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

static void una_della_lista(void *ctx) {
  struct csdb_da_lista *dl = ctx;
  struct csdb_uscita *u;
  char base[CSDB_NOME * 2 + 32];
  const char *chi = letta.gruppo[0] != '\0' ? letta.gruppo : letta.scener;
  const char *nome = letta.nome[0] != '\0' ? letta.nome : "(no name)";
  const int et = etichetta_tipo(letta.tipo);
  char pre[16];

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
  if (dl->con_anno) {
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



static int trasporto(const char *url, char *buf, unsigned *len) {














































  return circle_http_get(CSDB_SITO, url, buf, len);

}

static void errore_di(int st, const char *url) {
  if (st == -1) {
    sbaglio("No network: the Pi must be on the Internet");
  } else if (st == -2) {
    sbaglio("%s not found (DNS)", CSDB_SITO);
  } else if (st == -ENOMEM) {
    sbaglio("Out of memory");
  } else if (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) {
    sbaglio("CSDb sends this elsewhere (HTTP %d, maybe HTTPS): %s", st, url);
  } else if (st < 0 || st == 408 || (st >= 550 && st != 553)) {
    sbaglio("No answer from %s (%d)", CSDB_SITO, st);
  } else if (st == 553) {
    sbaglio("File too big (32 MB): %s", url);
  } else if (st == 404) {
    sbaglio("Not on CSDb: %s", url);
  } else {
    sbaglio("CSDb answered %d: %s", st, url);
  }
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


static int scarica(const char *url, const char **dati, unsigned *n) {
  struct csdb_tenuto *t = NULL;
  char *b = NULL;
  unsigned l = 0;
  int i, st;

  for (i = 0; i < CSDB_TENUTI; i++) {
    if (tenuti[i].stato != 0 && strcmp(tenuti[i].url, url) == 0) {
      t = &tenuti[i];
    }
  }
  if (t == NULL) {
    st = http_get(url, &b, &l, 2u * 1024u * 1024u);
    if (st == 410) {
      st = 404;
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
  }
  *dati = t->dati;
  *n = t->n;
  return t->stato;
}



int csdb_pronto(void) {
  int i, prese = 0, risposte = 0;

  if (n_liste > 0) {
    return 0;
  }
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
  n_uscite = 0;
  n_file = 0;
  n_tutte = 0;
  for (i = 0; i < CSDB_LISTE; i++) {
    char *b;
    unsigned n;
    int st = http_get(fonti[i], &b, &n, 2u * 1024u * 1024u);
    int k;
    if (st != 200) {
      errore_di(st, fonti[i]);
      printf("[CSDB] %s: %s\n", fonti[i], errore);
      if (st < 0) {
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
  if (prese == 0) {
    if (risposte > 0 || errore[0] == '\0') {
      sbaglio("CSDb answered, but with no releases");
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

static int link_della_uscita(int k) {
  struct csdb_uscita *u = &uscite[k];
  char url[96];
  char *b;
  unsigned n;
  int st;

  if (u->n > 0 || u->chiesta) {
    return 0;
  }
  snprintf(url, sizeof(url), "/webservice/?type=release&id=%u&depth=1.5", u->id);
  st = http_get(url, &b, &n, 2u * 1024u * 1024u);
  if (st != 200) {
    errore_di(st, url);
    printf("[CSDB] %s: %s\n", url, errore);
    if (st < 0) {
      return -1;
    }
    u->chiesta = 1;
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



static int lista_dopo(unsigned char genere, const char *nome, const char *url, struct csdb_da_lista *dl, const char *vuota) {
  struct csdb_lista *l;
  char *b;
  unsigned n;
  int st, prima, i = n_tutte;

  if (n_tutte >= CSDB_LISTE_MAX) {
    sbaglio("Too many CSDb folders: restart to open new ones");
    return -ENOMEM;
  }
  st = http_get(url, &b, &n, 2u * 1024u * 1024u);
  if (st != 200) {
    errore_di(st, url);
    printf("[CSDB] %s: %s\n", url, errore);
    return st == 404 ? -ENOENT : (st == -ENOMEM ? -ENOMEM : -EIO);
  }
  prima = n_uscite;
  dl->lista = i;
  xml_uscite(b, una_della_lista, dl);
  free(b);
  printf("[CSDB] %s: %u byte, %d uscite\n", url, n, n_uscite - prima);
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
    sbaglio("CSDb gives no more than %d here", liste[L].n);
    return -ENOENT;
  }
  if (senza_rete) {
    return -EAGAIN;
  }
  snprintf(url, sizeof(url), "%s", fonti[liste[L].fonte]);
  c = strstr(url, "count=100");
  if (c == NULL) {
    liste[L].piu = -2;
    sbaglio("CSDb gives no more than %d here", liste[L].n);
    return -ENOENT;
  }
  memcpy(c + 6, "500", 3);
  memset(&dl, 0, sizeof(dl));
  dl.salta = CSDB_PER_LISTA;
  dl.massimo = CSDB_PIU_MAX;
  snprintf(vuota, sizeof(vuota), "CSDb gives no more than %d here", liste[L].n);
  r = lista_dopo(CSDB_DI_PIU, CSDB_PIU, url, &dl, vuota);
  if (r >= 0) {
    liste[L].piu = r;
  } else if (r == -ENOENT) {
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
  r = lista_dopo(CSDB_GRUPPO, nome, url, &dl, "No releases of this group on CSDb");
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



int csdb_cerca(const char *termine, char *cartella, int max) {
  char pulito[64], url[CSDB_URL], nome[CSDB_NOME];
  char cercato[64];
  unsigned filtro;
  struct csdb_da_lista dl;
  const char *p;
  size_t k, j;
  int i, r;

  if (csdb_pronto() != 0) {
    return -1;
  }
  errore[0] = '\0';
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
    sbaglio("Type a name, then C128, SCPU, REU, EF, IDE64 or DTV");
    return -1;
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
      return 0;
    }
  }
  if (cercate >= CSDB_CERCATE_MAX) {
    sbaglio("Too many searches: restart to search more");
    return -1;
  }
  k = (size_t)snprintf(url, sizeof(url), "/webservice/?type=search&stype=release&q=");
  for (p = cercato; *p != '\0' && k + 16 < sizeof(url); p++) {
    unsigned char c = (unsigned char)*p;
    if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || c == '-' || c == '_' || c == '.' || c == '~') {
      url[k++] = (char)c;
    } else {
      k += (size_t)snprintf(url + k, sizeof(url) - k, "%%%02X", c);
    }
  }
  snprintf(url + k, sizeof(url) - k, "&depth=1.5");
  memset(&dl, 0, sizeof(dl));
  dl.massimo = CSDB_PIU_MAX;
  dl.filtro = filtro;
  {
    char vuota[96];
    snprintf(vuota, sizeof(vuota), "Nothing on CSDb for: %.40s", pulito);
    r = lista_dopo(CSDB_CERCATA, nome, url, &dl, vuota);
  }
  if (r < 0) {
    return -1;
  }
  cercate++;
  snprintf(cartella, (size_t)max, "%s", liste[r].nome);
  printf("[CSDB] cercato '%s': %d uscite in '%s'\n", pulito, liste[r].n, liste[r].nome);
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
  if (percorso == NULL || (n = parti_di(percorso, parti)) < 0) {
    return -ENOENT;
  }
  if (csdb_pronto() != 0) {
    return -EIO;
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
      sbaglio("Damaged file on CSDb: %s", f->percorso);
    } else if (r == -EFBIG) {
      sbaglio("File too big (32 MB): %s", d.dentro);
    } else if (r == -ENOMEM) {
      sbaglio("Out of memory");
    }
    printf("[CSDB] %s, %s: %s (%u byte)\n", f->percorso, d.dentro, r == 0 ? "scompattato" : (r == -ENOENT ? "non c'e'" : errore),
           *dimensione);
    return r;
  }
  if (n > CSDB_MASSIMO) {
    sbaglio("File too big (32 MB): %s", f->percorso);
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
        sbaglio("Damaged file on CSDb: %s", f->percorso);
      }
      errno = -r;
      return NULL;
    }
    cartella_ordina(c);
    return c;
  }
  switch (d.livello) {
  case 0:

    c = cartella_nuova(n_tutte + 1);
    for (i = 0; c != NULL && i < n_tutte; i++) {
      if (liste[i].genere == CSDB_RADICE) {
        cartella_metti(c, liste[i].nome, 1);
      }
    }
    if (c != NULL) {
      cartella_metti(c, CSDB_VOCE_CERCA, 1);
    }
    for (i = 0; c != NULL && i < n_tutte; i++) {
      if (liste[i].genere == CSDB_CERCATA) {
        cartella_metti(c, liste[i].nome, 1);
      }
    }
    break;
  case 1: {
    const struct csdb_lista *l = &liste[d.lista];
    c = cartella_nuova(l->n + 1);
    for (i = 0; c != NULL && i < l->n; i++) {
      cartella_metti(c, uscite[l->prima + i].nome, 1);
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
