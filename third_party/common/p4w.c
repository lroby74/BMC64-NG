




































#include "p4w.h"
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

#define P4W_SITO "plus4world.com"








int circle_http_get(const char *host, const char *percorso, char *dati, unsigned *lunghezza);


#define P4W_NOME 100
#define P4W_URL 200
#define P4W_ELENCHI 12
#define P4W_TENUTI 6
#define P4W_LIVELLI 14
#define P4W_DENTRO 256
#define P4W_VOCI 8000
#define P4W_PAGINE 60
#define P4W_ATTESI 8
#define P4W_VUOTA_US 10000000u


enum {
  K_RADICE = 1,
  K_GIOCHI,
  K_NASTRI,
  K_SOFTWARE,
  K_NOVITA,
  K_TOP,
  K_LETTERA,
  K_LETTERA_N,
  K_CATEGORIA,
  K_ELENCO,
  K_NUMERATI,
  K_CLASSIFICA,
  K_PROGRAMMA,
  K_FILE,
  K_ZIP,
  K_MACCHINE,
  K_CERCA
};
#define P4W_RISULTATI "Results - "
#define P4W_CERCATE 8
static char cercate[P4W_CERCATE][64];
static int n_cercate;

struct p4w_voce {
  char nome[P4W_NOME];
  char url[P4W_URL];
  unsigned char tipo;
};


struct p4w_elenco {
  unsigned char tipo;
  char url[P4W_URL];
  int n;
  struct p4w_voce *voci;
  unsigned eta;
  uint64_t scade;
};

static struct p4w_elenco elenchi[P4W_ELENCHI];
static unsigned orologio;
static char errore[200];
static int sito_visto;

struct p4w_tenuto {
  char url[P4W_URL];
  char *dati;
  unsigned n;
  int stato;
  uint64_t scade;
};
static struct p4w_tenuto tenuti[P4W_TENUTI];
static unsigned tenuti_prossimo;

struct p4w_cartella {
  int n;
  int i;
  char (*nomi)[P4W_NOME];
  unsigned char *cartella;
};


struct p4w_dove {
  int livello;
  unsigned char tipo;
  char url[P4W_URL];
  char dentro[P4W_DENTRO];
};

static tinfl_decompressor p4w_infl;

static void sbaglio(const char *fmt, ...) {
  va_list a;
  va_start(a, fmt);
  vsnprintf(errore, sizeof(errore), fmt, a);
  va_end(a);
}

const char *p4w_errore(void) {
  return errore;
}






static int ascii_di(unsigned v, char *out) {
  static const char latino[] =
      "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo_ouuuuyty"
      "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlL"
      "lLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
  if (v < 32 || v == 127) {
    out[0] = ' ';
    return 1;
  }
  if (v < 127) {
    out[0] = (char)v;
    return 1;
  }
  switch (v) {
  case 0xA0:
    out[0] = ' ';
    return 1;
  case 0xC6:
    memcpy(out, "AE", 2);
    return 2;
  case 0xE6:
    memcpy(out, "ae", 2);
    return 2;
  case 0xDF:
    memcpy(out, "ss", 2);
    return 2;
  case 0x132:
    memcpy(out, "IJ", 2);
    return 2;
  case 0x133:
    memcpy(out, "ij", 2);
    return 2;
  case 0x152:
    memcpy(out, "OE", 2);
    return 2;
  case 0x153:
    memcpy(out, "oe", 2);
    return 2;
  case 0x2026:
    memcpy(out, "...", 3);
    return 3;
  default:
    break;
  }
  if (v >= 0xC0 && v < 0x180) {
    out[0] = latino[v - 0xC0];
    return 1;
  }
  if (v == 0x2018 || v == 0x2019 || v == 0xB4 || v == 0x2032) {
    out[0] = '\'';
    return 1;
  }
  if (v == 0x201C || v == 0x201D || v == 0x201E) {
    out[0] = '"';
    return 1;
  }
  if (v == 0x2010 || v == 0x2013 || v == 0x2014 || v == 0x2212) {
    out[0] = '-';
    return 1;
  }
  out[0] = '_';
  return 1;
}



static unsigned entita(const char *e, size_t l) {
  static const struct {
    const char *n;
    unsigned v;
  } note[] = {{"amp", '&'},       {"lt", '<'},        {"gt", '>'},        {"quot", '"'},      {"apos", '\''},
              {"nbsp", 0xA0},     {"ndash", 0x2013},  {"mdash", 0x2014},  {"lsquo", 0x2018},  {"rsquo", 0x2019},
              {"ldquo", 0x201C},  {"rdquo", 0x201D},  {"hellip", 0x2026}, {"szlig", 0xDF},    {"aelig", 0xE6},
              {"AElig", 0xC6}};
  static const char *const segni[] = {"acute", "grave", "uml", "circ", "tilde", "ring", "cedil", "slash", "caron", "dblac"};
  size_t i;

  if (l >= 2 && e[0] == '#') {
    if (e[1] == 'x' || e[1] == 'X') {
      return (unsigned)strtoul(e + 2, NULL, 16);
    }
    return (unsigned)strtoul(e + 1, NULL, 10);
  }
  for (i = 0; i < sizeof(note) / sizeof(note[0]); i++) {
    if (strlen(note[i].n) == l && strncmp(e, note[i].n, l) == 0) {
      return note[i].v;
    }
  }
  for (i = 0; i < sizeof(segni) / sizeof(segni[0]); i++) {
    size_t s = strlen(segni[i]);
    if (l == s + 1 && strncmp(e + 1, segni[i], s) == 0 &&
        ((e[0] >= 'a' && e[0] <= 'z') || (e[0] >= 'A' && e[0] <= 'Z'))) {
      return (unsigned char)e[0];
    }
  }
  return 0;
}


static void spazi(char *out) {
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



static void testo_html(const char *p, const char *fine, char *out, size_t max) {
  size_t k = 0;
  char a[3];

  while (p < fine && *p != '\0' && k + 4 < max) {
    unsigned c = (unsigned char)*p;
    unsigned v;
    int j, n;
    if (c == '<') {
      const char *e = p;
      while (e < fine && *e != '\0' && *e != '>') {
        e++;
      }
      if (e >= fine || *e == '\0') {
        break;
      }
      p = e + 1;
      continue;
    }
    if (c == '&') {
      const char *e = p + 1;
      while (e < fine && e - p <= 10 && *e != ';' && *e != '&' && *e != '<' && *e != ' ' && *e != '\0') {
        e++;
      }
      if (e < fine && *e == ';' && e > p + 1) {
        v = entita(p + 1, (size_t)(e - p - 1));
        if (v == 0) {
          v = '?';
        }
        p = e + 1;
      } else {
        v = '&';
        p++;
      }
    } else if (c >= 0x80) {
      int resto = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : (c >= 0xC0 ? 1 : 0));
      v = resto == 3 ? (c & 0x07) : (resto == 2 ? (c & 0x0F) : (c & 0x1F));
      p++;
      for (j = 0; j < resto && p < fine && ((unsigned char)*p & 0xC0) == 0x80; j++) {
        v = (v << 6) | ((unsigned char)*p++ & 0x3F);
      }
      if (resto == 0 || j < resto) {
        v = '_';
      }
    } else {
      v = c;
      p++;
    }
    n = ascii_di(v, a);
    for (j = 0; j < n; j++) {
      out[k++] = a[j];
    }
  }
  out[k] = '\0';
  spazi(out);
}



static void pulisci(char *s, size_t max) {
  size_t i, l;

  for (i = 0; s[i] != '\0'; i++) {
    if (s[i] == '/') {
      s[i] = '-';
    } else if ((unsigned char)s[i] < 32 || (unsigned char)s[i] > 126 || strchr("\\:*?\"<>|", s[i]) != NULL) {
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




struct p4w_a {
  char href[P4W_URL];
  char title[P4W_NOME * 2];
  char testo[P4W_NOME * 2];
};

static int spazio(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}


static int attributo(const char *t, const char *fine, const char *nome, char *out, size_t max) {
  size_t ln = strlen(nome);
  const char *p;

  for (p = t + 1; p + ln < fine; p++) {
    const char *q, *v;
    char virg = 0;
    if (!spazio(p[-1]) || strncasecmp(p, nome, ln) != 0) {
      continue;
    }
    q = p + ln;
    while (q < fine && spazio(*q)) {
      q++;
    }
    if (q >= fine || *q != '=') {
      continue;
    }
    q++;
    while (q < fine && spazio(*q)) {
      q++;
    }
    if (q < fine && (*q == '"' || *q == '\'')) {
      virg = *q++;
    }
    v = q;
    while (q < fine && (virg != 0 ? *q != virg : (!spazio(*q) && *q != '>'))) {
      q++;
    }
    if ((size_t)(q - v) >= max) {
      return 0;
    }
    memcpy(out, v, (size_t)(q - v));
    out[q - v] = '\0';
    return 1;
  }
  return 0;
}


static const char *prossimo_a(const char *p, const char *fine, struct p4w_a *a) {
  const char *t = p, *e, *z;
  char grezzo[P4W_NOME * 4];
  char virg = 0;

  while (t + 3 < fine) {
    if (t[0] == '<' && (t[1] == 'a' || t[1] == 'A') && spazio(t[2])) {
      break;
    }
    t++;
  }
  if (t + 3 >= fine) {
    return NULL;
  }
  for (e = t + 2; e < fine && (virg != 0 || *e != '>'); e++) {
    if (virg == 0 && (*e == '"' || *e == '\'')) {
      virg = *e;
    } else if (virg != 0 && *e == virg) {
      virg = 0;
    }
  }
  if (e >= fine) {
    return NULL;
  }
  a->href[0] = a->title[0] = a->testo[0] = '\0';
  if (attributo(t + 2, e, "href", grezzo, sizeof(grezzo))) {
    size_t i, k = 0;
    for (i = 0; grezzo[i] != '\0' && k + 1 < sizeof(a->href); i++) {
      if (strncmp(grezzo + i, "&amp;", 5) == 0) {
        a->href[k++] = '&';
        i += 4;
      } else {
        a->href[k++] = grezzo[i];
      }
    }
    a->href[k] = '\0';
    if (grezzo[i] != '\0') {
      a->href[0] = '\0';
    }
  }
  if (attributo(t + 2, e, "title", grezzo, sizeof(grezzo))) {
    testo_html(grezzo, grezzo + strlen(grezzo), a->title, sizeof(a->title));
  }
  for (z = e + 1; z + 3 < fine; z++) {
    if (z[0] == '<' && z[1] == '/' && (z[2] == 'a' || z[2] == 'A') && z[3] == '>') {
      break;
    }
  }
  if (z + 3 >= fine) {
    z = fine;
  }
  testo_html(e + 1, z, a->testo, sizeof(a->testo));
  return z + 4 <= fine ? z + 4 : fine;
}


struct p4w_fa {
  struct p4w_voce *voci;
  int n, cap;
};

static int fa_ha_url(const struct p4w_fa *f, const char *url) {
  int i;
  for (i = 0; i < f->n; i++) {
    if (strcmp(f->voci[i].url, url) == 0) {
      return 1;
    }
  }
  return 0;
}

static int fa_ha_nome(const struct p4w_fa *f, const char *nome) {
  int i;
  for (i = 0; i < f->n; i++) {
    if (strcasecmp(f->voci[i].nome, nome) == 0) {
      return 1;
    }
  }
  return 0;
}


static void fa_nome_unico(const struct p4w_fa *f, char *nome, size_t max, int file) {
  char base[P4W_NOME], est[P4W_NOME];
  int k;

  if (!fa_ha_nome(f, nome)) {
    return;
  }
  snprintf(base, sizeof(base), "%s", nome);
  est[0] = '\0';
  if (file) {
    char *punto = strrchr(base, '.');
    if (punto != NULL && punto != base) {
      snprintf(est, sizeof(est), "%s", punto);
      *punto = '\0';
    }
  }
  for (k = 2; k < 100; k++) {
    snprintf(nome, max, "%.70s (%d)%.20s", base, k, est);
    if (!fa_ha_nome(f, nome)) {
      return;
    }
  }
}

static int fa_metti(struct p4w_fa *f, const char *nome, const char *url, unsigned char tipo) {
  struct p4w_voce *v;

  if (f->n >= P4W_VOCI) {
    return 0;
  }
  if (f->n == f->cap) {
    int c = f->cap > 0 ? f->cap * 2 : 64;
    void *nuovo = realloc(f->voci, (size_t)c * sizeof(*f->voci));
    if (nuovo == NULL) {
      return -ENOMEM;
    }
    f->voci = nuovo;
    f->cap = c;
  }
  v = &f->voci[f->n++];
  snprintf(v->nome, sizeof(v->nome), "%s", nome);
  snprintf(v->url, sizeof(v->url), "%s", url);
  v->tipo = tipo;
  return 0;
}


static int programma_di(const struct p4w_a *a, char *nome, size_t max) {
  if (strncmp(a->href, "/software/", 10) != 0 || a->href[10] == '\0' || strchr(a->href, '#') != NULL ||
      strncmp(a->title, "Details of ", 11) != 0) {
    return 0;
  }
  snprintf(nome, max, "%s", a->title + 11);
  pulisci(nome, max);
  return nome[0] != '\0';
}






#define P4W_CAT_DEMO 1
#define P4W_CAT_GIOCHI 2
#define P4W_CAT_ALTRO 3
static const char *const p4w_cat[4] = {"All", "Demos", "Games", "Other"};
static int filtro_cat;



static int categoria_dopo(const char *p, const char *fine) {
  const char *td = strstr(p, "<td"), *x;

  if (td == NULL || td >= fine || (x = strchr(td, '>')) == NULL || x >= fine) {
    return 0;
  }
  x++;
  while (x < fine && (*x == ' ' || *x == '\t' || *x == '\r' || *x == '\n')) {
    x++;
  }
  if (strncasecmp(x, "Game", 4) == 0) {
    return P4W_CAT_GIOCHI;
  }
  return strncasecmp(x, "Demo", 4) == 0 ? P4W_CAT_DEMO : P4W_CAT_ALTRO;
}


static int categoria_in_fondo(const char *s, char *parola, size_t max) {
  size_t l = strlen(s), k;
  int c;

  snprintf(parola, max, "%s", s);
  for (c = P4W_CAT_DEMO; c <= P4W_CAT_ALTRO; c++) {
    k = strlen(p4w_cat[c]) + 3;
    if (l > k && s[l - k] == ' ' && s[l - k + 1] == '(' && s[l - 1] == ')' && strncasecmp(s + l - k + 2, p4w_cat[c], k - 3) == 0) {
      if (l - k < max) {
        parola[l - k] = '\0';
      }
      return c;
    }
  }
  return 0;
}



static int leggi_programmi(const char *da, const char *a, struct p4w_fa *f, int numerati) {
  struct p4w_a l;
  const char *p = da;
  int r, primo = f->n, i;

  while ((p = prossimo_a(p, a, &l)) != NULL) {
    char nome[P4W_NOME];
    if (!programma_di(&l, nome, P4W_NOME - 16) || fa_ha_url(f, l.href)) {
      continue;
    }
    if (filtro_cat > 0 && categoria_dopo(p, a) != filtro_cat) {
      continue;
    }
    if (!numerati) {
      fa_nome_unico(f, nome, sizeof(nome), 0);
    }
    r = fa_metti(f, nome, l.href, K_PROGRAMMA);
    if (r < 0) {
      return r;
    }
  }
  if (numerati) {
    int larghe = f->n - primo > 99 ? 3 : 2;
    for (i = primo; i < f->n; i++) {
      char nome[P4W_NOME];
      snprintf(nome, sizeof(nome), "%0*d %.83s", larghe, (i - primo + 1) % 1000, f->voci[i].nome);
      snprintf(f->voci[i].nome, sizeof(f->voci[i].nome), "%s", nome);
    }
  }
  return 0;
}


static void nome_da_percorso(const char *url, char *nome, size_t max) {
  const char *u = strrchr(url, '/');
  char grezzo[P4W_URL];
  size_t k = 0;

  u = u != NULL ? u + 1 : url;
  for (; *u != '\0' && *u != '?' && *u != '#' && k + 1 < sizeof(grezzo); u++) {
    if (u[0] == '%' && u[1] != '\0' && u[2] != '\0' && strchr("0123456789abcdefABCDEF", u[1]) != NULL &&
        strchr("0123456789abcdefABCDEF", u[2]) != NULL) {
      char h[3] = {u[1], u[2], '\0'};
      grezzo[k++] = (char)strtoul(h, NULL, 16);
      u += 2;
    } else {
      grezzo[k++] = *u;
    }
  }
  grezzo[k] = '\0';
  testo_html(grezzo, grezzo + k, nome, max);
  pulisci(nome, max);
}


static int file_buono(const char *url) {
  static const char *const buone[] = {".prg", ".p00", ".tap", ".t64", ".d64", ".d71", ".d81", ".g64", ".crt", ".bin", ".rom", ".zip"};
  size_t l = strlen(url), i;

  if (strncmp(url, "/dl/", 4) != 0 && strncmp(url, "/tap/", 5) != 0) {
    return 0;
  }
  if (strncmp(url, "/dl/source/", 11) == 0 || strncmp(url, "/dl/maps/", 9) == 0 || strncmp(url, "/dl/screenshots/", 16) == 0 ||
      strncmp(url, "/dl/covers/", 11) == 0) {
    return 0;
  }
  for (i = 0; i < sizeof(buone) / sizeof(buone[0]); i++) {
    if (l > 4 && strcasecmp(url + l - 4, buone[i]) == 0) {
      return 1;
    }
  }
  return 0;
}

static int e_zip(const char *url) {
  size_t l = strlen(url);
  return l > 4 && strcasecmp(url + l - 4, ".zip") == 0;
}


static int riquadro_download(const char *html, const char **da, const char **a) {
  const char *p = strstr(html, "id=\"downloads\"");
  const char *d, *q;
  int livello = 0;

  if (p == NULL) {
    return 0;
  }
  for (d = p; d > html && strncasecmp(d, "<div", 4) != 0; d--) {
  }
  for (q = d; *q != '\0'; q++) {
    if (strncasecmp(q, "<div", 4) == 0 && (spazio(q[4]) || q[4] == '>')) {
      livello++;
    } else if (strncasecmp(q, "</div", 5) == 0) {
      if (--livello == 0) {
        break;
      }
    }
  }
  *da = d;
  *a = q;
  return 1;
}


static int leggi_file(const char *html, struct p4w_fa *f) {
  const char *da, *a, *p;
  struct p4w_a l;
  int r;

  if (!riquadro_download(html, &da, &a)) {
    return 0;
  }
  p = da;
  while ((p = prossimo_a(p, a, &l)) != NULL) {
    char nome[P4W_NOME];
    if (!file_buono(l.href) || fa_ha_url(f, l.href)) {
      continue;
    }
    nome_da_percorso(l.href, nome, P4W_NOME - 12);
    if (nome[0] == '\0') {
      continue;
    }
    fa_nome_unico(f, nome, sizeof(nome), 1);
    r = fa_metti(f, nome, l.href, e_zip(l.href) ? K_ZIP : K_FILE);
    if (r < 0) {
      return r;
    }
  }
  return 0;
}


static int leggi_nastri(const char *html, struct p4w_fa *f) {
  char attesi[P4W_ATTESI][P4W_URL];
  int n_attesi = 0, i, r;
  const char *p = html, *fine = html + strlen(html);
  struct p4w_a l;

  for (;;) {
    char nome[P4W_NOME];
    int finito;
    p = prossimo_a(p, fine, &l);
    finito = p == NULL;
    if (!finito && strncmp(l.href, "/tap/", 5) == 0 && e_zip(l.href)) {
      int gia = fa_ha_url(f, l.href);
      for (i = 0; i < n_attesi && !gia; i++) {
        gia = strcmp(attesi[i], l.href) == 0;
      }
      if (!gia && n_attesi < P4W_ATTESI) {
        snprintf(attesi[n_attesi++], P4W_URL, "%s", l.href);
      }
      continue;
    }
    if (!finito && !programma_di(&l, nome, P4W_NOME - 16)) {
      continue;
    }
    for (i = 0; i < n_attesi; i++) {
      char n2[P4W_NOME];
      if (finito) {
        nome_da_percorso(attesi[i], n2, P4W_NOME - 12);
      } else {
        snprintf(n2, sizeof(n2), "%.83s.zip", nome);
      }
      fa_nome_unico(f, n2, sizeof(n2), 1);
      r = fa_metti(f, n2, attesi[i], K_ZIP);
      if (r < 0) {
        return r;
      }
    }
    n_attesi = 0;
    if (finito) {
      return 0;
    }
  }
}



static int leggi_sottocategorie(const char *html, int cat, struct p4w_fa *f) {
  char tutte[24];
  const char *p, *a, *c;
  struct p4w_a l;
  int r;

  snprintf(tutte, sizeof(tutte), "href=\"/sl/%d\"", cat);
  p = strstr(html, tutte);
  if (p == NULL) {
    return 0;
  }
  while (p > html && strncasecmp(p, "<a", 2) != 0) {
    p--;
  }
  a = strstr(p, "</center>");
  c = strstr(p, "</td>");
  if (a == NULL || (c != NULL && c < a)) {
    a = c;
  }
  if (a == NULL) {
    a = p + strlen(p);
  }
  while ((p = prossimo_a(p, a, &l)) != NULL) {
    char nome[P4W_NOME];
    char *s;
    long v;
    size_t k;
    if (strncmp(l.href, "/sl/", 4) != 0 || l.href[4] == '\0' || strspn(l.href + 4, "0123456789") != strlen(l.href + 4)) {
      continue;
    }
    v = strtol(l.href + 4, NULL, 10);
    if (v != cat && (v < cat * 100 || v >= cat * 100 + 100)) {
      continue;
    }
    s = l.testo;
    k = strlen(s);
    if (k >= 2 && s[0] == '[' && s[k - 1] == ']') {
      s[k - 1] = '\0';
      s++;
    }
    snprintf(nome, sizeof(nome), "%.99s", s);
    spazi(nome);
    pulisci(nome, P4W_NOME - 16);
    if (nome[0] == '\0' || fa_ha_url(f, l.href)) {
      continue;
    }
    fa_nome_unico(f, nome, sizeof(nome), 0);
    r = fa_metti(f, nome, l.href, K_ELENCO);
    if (r < 0) {
      return r;
    }
  }
  return 0;
}



static int leggi_classifiche(const char *html, int k, struct p4w_fa *f, const char **da, const char **a) {
  const char *p = html;
  int n = 0, r;

  while ((p = strstr(p, "<span class=\"h\">")) != NULL) {
    const char *t = p + 16, *e = strstr(t, "</span>");
    char nome[P4W_NOME * 2];
    if (e == NULL) {
      break;
    }
    testo_html(t, e, nome, sizeof(nome));
    p = e + 7;
    if (strncmp(nome, "Top ", 4) != 0) {
      continue;
    }
    n++;
    if (k > 0) {
      if (n == k) {
        const char *dopo = strstr(p, "<span class=\"h\">");
        *da = p;
        *a = dopo != NULL ? dopo : p + strlen(p);
        return 1;
      }
      continue;
    }
    {
      char url[32];
      pulisci(nome, P4W_NOME - 16);
      snprintf(url, sizeof(url), "/toplist#%d", n);
      fa_nome_unico(f, nome, sizeof(nome), 0);
      r = fa_metti(f, nome, url, K_CLASSIFICA);
      if (r < 0) {
        return r;
      }
    }
  }
  return k > 0 ? 0 : n;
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
















extern void circle_sleep(long);
extern uint64_t circle_get_ticks64(void);
static uint64_t adesso_us(void) {
  return circle_get_ticks64();
}
static void p4w_aspetta_un_poco(void) {
  circle_sleep(3000000);
}


static int p4w_occupato(int st) {
  return st == 502 || st == 503 || st == 504;
}

static int trasporto(const char *url, char *buf, unsigned *len) {































































  return circle_http_get(P4W_SITO, url, buf, len);

}

static void errore_di(int st, const char *url) {
  if (st == -1) {
    sbaglio("No network: the Pi must be on the Internet");
  } else if (st == -2) {
    sbaglio("%s not found (DNS)", P4W_SITO);
  } else if (st == -ENOMEM) {
    sbaglio("Out of memory");
  } else if (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) {
    sbaglio("Plus/4 World sends this elsewhere (HTTP %d, maybe HTTPS): %s", st, url);
  } else if (p4w_occupato(st)) {
    sbaglio("Plus/4 World is not answering now (%d): try later", st);
  } else if (st < 0 || st == 408 || (st >= 550 && st != 553)) {
    sbaglio("No answer from %s (%d)", P4W_SITO, st);
  } else if (st == 553) {
    sbaglio("File too big (32 MB): %s", url);
  } else if (st == 404) {
    sbaglio("Not on Plus/4 World: %s", url);
  } else {
    sbaglio("Plus/4 World answered %d: %s", st, url);
  }
}



static int gunzip(const unsigned char *g, unsigned n, char **out, unsigned *dim) {
  unsigned p = 10, flg;
  uint32_t crc, misura;
  size_t in_n, out_n;
  tinfl_status st;
  char *o;

  if (n < 18 || g[0] != 0x1f || g[1] != 0x8b || g[2] != 8) {
    return -1;
  }
  flg = g[3];
  if (flg & 4) {
    p += 2 + leggi16(g + p);
  }
  if (flg & 8) {
    while (p < n && g[p] != 0) {
      p++;
    }
    p++;
  }
  if (flg & 16) {
    while (p < n && g[p] != 0) {
      p++;
    }
    p++;
  }
  if (flg & 2) {
    p += 2;
  }
  if (p + 8 > n) {
    return -1;
  }
  crc = leggi32(g + n - 8);
  misura = leggi32(g + n - 4);
  if (misura > P4W_MASSIMO) {
    return -1;
  }
  o = malloc((size_t)misura + 1);
  if (o == NULL) {
    return -ENOMEM;
  }
  in_n = n - 8 - p;
  out_n = misura;
  tinfl_init(&p4w_infl);
  st = tinfl_decompress(&p4w_infl, g + p, &in_n, (mz_uint8 *)o, (mz_uint8 *)o, &out_n, TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
  if (st != TINFL_STATUS_DONE || out_n != misura || crc_di((const unsigned char *)o, misura) != crc) {
    free(o);
    return -1;
  }
  o[misura] = '\0';
  *out = o;
  *dim = misura;
  return 0;
}


static int http_get(const char *url, char **dati, unsigned *n) {
  unsigned max = 2u * 1024u * 1024u;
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
    if (p4w_occupato(st)) {
      printf("[P4W] %s: %d, si riprova fra 3 secondi\n", url, st);
      p4w_aspetta_un_poco();
      len = max;
      st = trasporto(url, b, &len);
    }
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
    if (st != 553 || max >= P4W_MASSIMO) {
      return st;
    }
    max = P4W_MASSIMO;
  }
  return 553;
}



static int scarica(const char *url_intero, const char **dati, unsigned *n) {
  struct p4w_tenuto *t = NULL;
  char url[P4W_URL];
  char *b = NULL;
  unsigned l = 0;
  int i, st;

  snprintf(url, sizeof(url), "%s", url_intero);
  url[strcspn(url, "#")] = '\0';
  for (i = 0; i < P4W_TENUTI; i++) {
    if (tenuti[i].stato != 0 && strcmp(tenuti[i].url, url) == 0 && (tenuti[i].scade == 0 || adesso_us() < tenuti[i].scade)) {
      t = &tenuti[i];
    }
  }
  if (t == NULL) {
    st = http_get(url, &b, &l);
    if (st == 410) {
      st = 404;
    }
    if (st != 200 && st != 404) {
      errore_di(st, url);
      printf("[P4W] %s: %s\n", url, errore);
      return st == 0 ? -EIO : st;
    }
    if (st == 200 && l >= 3 && (unsigned char)b[0] == 0x1f && (unsigned char)b[1] == 0x8b && (unsigned char)b[2] == 8) {
      char *g;
      unsigned gl;
      int r = gunzip((const unsigned char *)b, l, &g, &gl);
      if (r == 0) {
        printf("[P4W] %s: %u byte compressi, %u scompattati\n", url, l, gl);
        free(b);
        b = g;
        l = gl;
      } else if (r == -ENOMEM) {
        free(b);
        sbaglio("Out of memory");
        return -ENOMEM;
      } else if (strncmp(url, "/dl/", 4) != 0 && strncmp(url, "/tap/", 5) != 0) {
        free(b);
        sbaglio("Damaged page from Plus/4 World: %s", url);
        printf("[P4W] %s: %s\n", url, errore);
        return -EIO;
      }
    } else if (st == 200) {
      printf("[P4W] %s: %u byte\n", url, l);
    }
    t = &tenuti[tenuti_prossimo++ % P4W_TENUTI];
    free(t->dati);
    snprintf(t->url, sizeof(t->url), "%s", url);
    t->dati = st == 200 ? b : NULL;
    t->n = st == 200 ? l : 0;
    t->stato = st;
    t->scade = st == 200 ? 0 : adesso_us() + P4W_VUOTA_US;
  }
  *dati = t->dati;
  *n = t->n;
  return t->stato;
}


static int pagina(const char *url, const char **html) {
  unsigned n;
  int st = scarica(url, html, &n);

  if (st == 404) {
    errore_di(404, url);
    printf("[P4W] %s: %s\n", url, errore);
    return -ENOENT;
  }
  if (st == -ENOMEM) {
    return -ENOMEM;
  }
  return st == 200 ? 0 : -EIO;
}



static void dimentica(const char *url) {
  int i;

  for (i = 0; i < P4W_TENUTI; i++) {
    if (tenuti[i].stato != 0 && strcmp(tenuti[i].url, url) == 0) {
      free(tenuti[i].dati);
      tenuti[i].dati = NULL;
      tenuti[i].n = 0;
      tenuti[i].stato = 0;
    }
  }
}


int p4w_pronto(void) {
  const char *html;
  int r;

  if (sito_visto) {
    return 0;
  }
  errore[0] = '\0';
  r = pagina("/games", &html);
  if (r < 0) {
    if (errore[0] == '\0') {
      sbaglio("Out of memory");
    }
    printf("[P4W] il sito non risponde: %s\n", errore);
    dimentica("/games");
    return -1;
  }
  if (strstr(html, "href=\"/games/A\"") == NULL) {
    dimentica("/games");
    sbaglio("Plus/4 World page not understood: /games");
    printf("[P4W] %s\n", errore);
    return -1;
  }
  sito_visto = 1;
  errore[0] = '\0';
  printf("[P4W] il sito risponde\n");
  return 0;
}



static const char *const lettere[27] = {"0-9", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
                                        "N",   "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z"};
static const char *const categorie[6] = {"Game", "Demo", "Utility", "Magazine", "Educational", "Misc-Unknown"};
static const char *const periodi[3][2] = {
    {"Last Week", "/newstuff/7/1"}, {"Last 30 days", "/newstuff/30/1"}, {"Last 60 days", "/newstuff/60/1"}};


static void in_prova(const char *url) {
  size_t l = strcspn(url, "#");
  int i;

  if (l == 0) {
    return;
  }
  for (i = 0; i < P4W_TENUTI; i++) {
    if (tenuti[i].stato != 0 && tenuti[i].scade == 0 && strncmp(tenuti[i].url, url, l) == 0 &&
        (tenuti[i].url[l] == '\0' || tenuti[i].url[l] == '/')) {
      tenuti[i].scade = adesso_us() + P4W_VUOTA_US;
    }
  }
}


static int costruisci(unsigned char tipo, const char *url, struct p4w_fa *f) {
  const char *html;
  char u[P4W_URL];
  int i, r = 0;

  switch (tipo) {
  case K_RADICE:
    if ((r = fa_metti(f, "Games", "", K_GIOCHI)) < 0 || (r = fa_metti(f, "Tapes", "", K_NASTRI)) < 0 ||
        (r = fa_metti(f, "Software", "", K_SOFTWARE)) < 0 || (r = fa_metti(f, "New Stuff", "", K_NOVITA)) < 0 ||
        (r = fa_metti(f, "Top List", "/toplist", K_TOP)) < 0) {
      return r;
    }
    return 0;
  case K_GIOCHI:
  case K_NASTRI:
    for (i = 0; i < 27; i++) {
      snprintf(u, sizeof(u), "/%s/%s", tipo == K_GIOCHI ? "games" : "tapes", i == 0 ? "0" : lettere[i]);
      if ((r = fa_metti(f, lettere[i], u, tipo == K_GIOCHI ? K_LETTERA : K_LETTERA_N)) < 0) {
        return r;
      }
    }
    return 0;
  case K_SOFTWARE:
    for (i = 0; i < 6; i++) {
      snprintf(u, sizeof(u), "/sl/%d", i + 1);
      if ((r = fa_metti(f, categorie[i], u, K_CATEGORIA)) < 0) {
        return r;
      }
    }
    return 0;
  case K_NOVITA:
    for (i = 0; i < 3; i++) {
      if ((r = fa_metti(f, periodi[i][0], periodi[i][1], K_NUMERATI)) < 0) {
        return r;
      }
    }
    return 0;
  case K_TOP:
    if ((r = pagina("/toplist", &html)) < 0) {
      return r;
    }
    r = leggi_classifiche(html, 0, f, NULL, NULL);
    if (r == 0) {
      sbaglio("Plus/4 World page not understood: /toplist");
      printf("[P4W] %s\n", errore);
      return -EIO;
    }
    return r < 0 ? r : 0;
  case K_LETTERA: {
    int k;
    for (k = 0; k < P4W_PAGINE; k++) {
      char prossima[P4W_URL + 16];
      const char *p, *fine;
      struct p4w_a l;
      int c_e = 0;
      if (k == 0) {
        snprintf(u, sizeof(u), "%s", url);
      } else {
        snprintf(u, sizeof(u), "%s/%d", url, k);
      }
      if ((r = pagina(u, &html)) < 0) {
        return r;
      }
      if ((r = leggi_programmi(html, html + strlen(html), f, 0)) < 0) {
        return r;
      }

      snprintf(prossima, sizeof(prossima), "%s/%d", url, k + 1);
      p = html;
      fine = html + strlen(html);
      while (!c_e && (p = prossimo_a(p, fine, &l)) != NULL) {
        c_e = strcmp(l.href, prossima) == 0;
      }
      if (!c_e) {
        break;
      }
    }
    return 0;
  }
  case K_LETTERA_N:
    if ((r = pagina(url, &html)) < 0) {
      return r;
    }
    return leggi_nastri(html, f);
  case K_CATEGORIA: {
    int cat = atoi(url + 4);
    if ((r = pagina(url, &html)) < 0) {
      return r;
    }
    if ((r = leggi_sottocategorie(html, cat, f)) < 0) {
      return r;
    }
    if (f->n == 0) {
      sbaglio("Plus/4 World page not understood: %s", url);
      printf("[P4W] %s\n", errore);
      return -EIO;
    }
    return 0;
  }
  case K_ELENCO: {
    const char *c = strstr(url, "#c");
    const char *fine;
    if ((r = pagina(url, &html)) < 0) {
      return r;
    }
    filtro_cat = c != NULL ? atoi(c + 2) : 0;
    fine = html + strlen(html);
    if (filtro_cat > 0) {


      const char *t = strstr(html, "&nbsp;Software</td>");
      if (t != NULL) {
        fine = t;
      }
    }
    r = leggi_programmi(html, fine, f, 0);
    filtro_cat = 0;
    return r;
  }
  case K_NUMERATI: {
    const char *da, *a;
    if ((r = pagina(url, &html)) < 0) {
      return r;
    }

    da = strstr(html, "<span class=\"h\">Software");
    if (da != NULL) {
      a = strstr(da + 16, "<span class=\"h\">");
      if (a == NULL) {
        a = da + strlen(da);
      }
    } else {
      da = html;
      a = html + strlen(html);
    }
    return leggi_programmi(da, a, f, 1);
  }
  case K_CLASSIFICA: {
    const char *da, *a;
    const char *diesis = strchr(url, '#');
    int k = diesis != NULL ? atoi(diesis + 1) : 0;
    if ((r = pagina(url, &html)) < 0) {
      return r;
    }
    if (k <= 0 || leggi_classifiche(html, k, f, &da, &a) != 1) {
      sbaglio("Not on Plus/4 World: %s", url);
      return -ENOENT;
    }
    return leggi_programmi(da, a, f, 1);
  }
  case K_PROGRAMMA:
    if ((r = pagina(url, &html)) < 0) {
      return r;
    }
    return leggi_file(html, f);
  default:
    return -ENOTDIR;
  }
}


static int elenco_di(unsigned char tipo, const char *url, const struct p4w_elenco **e) {
  struct p4w_fa f;
  int i, posto = -1, r;

  for (i = 0; i < P4W_ELENCHI; i++) {
    if (elenchi[i].tipo == tipo && strcmp(elenchi[i].url, url) == 0) {

      if (elenchi[i].scade != 0 && adesso_us() >= elenchi[i].scade) {
        free(elenchi[i].voci);
        memset(&elenchi[i], 0, sizeof(elenchi[i]));
        break;
      }
      elenchi[i].eta = ++orologio;
      *e = &elenchi[i];
      return 0;
    }
  }
  memset(&f, 0, sizeof(f));
  r = costruisci(tipo, url, &f);

  if (r < 0 || f.n == 0) {
    in_prova(url);
  }
  if (r < 0) {
    free(f.voci);
    return r;
  }
  printf("[P4W] cartella %s (%d): %d voci\n", url[0] != '\0' ? url : "-", tipo, f.n);
  for (i = 0; i < P4W_ELENCHI && posto < 0; i++) {
    if (elenchi[i].tipo == 0) {
      posto = i;
    }
  }
  if (posto < 0) {
    posto = 0;
    for (i = 1; i < P4W_ELENCHI; i++) {
      if (elenchi[i].eta < elenchi[posto].eta) {
        posto = i;
      }
    }
  }
  free(elenchi[posto].voci);
  elenchi[posto].tipo = tipo;
  snprintf(elenchi[posto].url, sizeof(elenchi[posto].url), "%s", url);
  elenchi[posto].voci = f.voci;
  elenchi[posto].n = f.n;
  elenchi[posto].eta = ++orologio;
  elenchi[posto].scade = f.n == 0 ? adesso_us() + P4W_VUOTA_US : 0;
  *e = &elenchi[posto];
  return 0;
}



struct p4w_zvoce {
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

static int zip_voce(const unsigned char *z, unsigned fine, unsigned *p, struct p4w_zvoce *v) {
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

static int zip_dati(const unsigned char *z, unsigned n, const struct p4w_zvoce *v, char **dati, unsigned *dim) {
  unsigned inizio;
  char *out;

  *dati = NULL;
  *dim = 0;
  if (v->usize > P4W_MASSIMO) {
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
    tinfl_init(&p4w_infl);
    st = tinfl_decompress(&p4w_infl, z + inizio, &in_n, (mz_uint8 *)out, (mz_uint8 *)out, &out_n,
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

static int zip_cerca(const unsigned char *z, unsigned n, const char *nome, struct p4w_zvoce *trovata) {
  struct p4w_zvoce v;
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

static struct p4w_cartella *cartella_nuova(int max);
static void cartella_metti(struct p4w_cartella *c, const char *nome, int cartella);



static struct p4w_cartella *zip_elenco(const unsigned char *z, unsigned n, const char *dentro, int *r) {
  struct p4w_cartella *c;
  struct p4w_zvoce v;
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
    char nome[P4W_NOME];
    const char *resto;
    unsigned lr, lp;
    int cart, i, gia = 0;
    if (zip_voce(z, fine, &p, &v) < 0) {
      p4w_chiudi_cartella(c);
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
    if (lp == 0 || lp >= P4W_NOME - 12) {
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
    p4w_chiudi_cartella(c);
    *r = -ENOENT;
    return NULL;
  }
  *r = 0;
  return c;
}




static int parti_di(const char *percorso, char parti[P4W_LIVELLI][P4W_NOME]) {
  const char *p = percorso;
  int n = 0;

  if (strncasecmp(p, "P4W:", 4) == 0) {
    p += 4;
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
    if (n >= P4W_LIVELLI || l >= P4W_NOME) {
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


static void url_ricerca(const char *s, char *url, size_t max) {
  size_t k = (size_t)snprintf(url, max, "/search.php?s=");

  for (; *s != '\0' && k + 4 < max; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || c == '-' || c == '_' || c == '.') {
      url[k++] = (char)c;
    } else {
      k += (size_t)snprintf(url + k, max - k, "%%%02X", c);
    }
  }
  url[k] = '\0';
}


static int trova(const char *percorso, struct p4w_dove *d) {
  char parti[P4W_LIVELLI][P4W_NOME];
  int n, i, r;

  memset(d, 0, sizeof(*d));
  if (percorso == NULL || (n = parti_di(percorso, parti)) < 0) {
    return -ENOENT;
  }

  d->tipo = K_RADICE;
  i = 0;
  if (n > 0 && mac_di(parti[0]) == MAC_PLUS4) {
    i = 1;
  } else if (n == 0 && mac_attive()) {
    d->tipo = K_MACCHINE;
  }
  d->livello = n;
  for (; i < n; i++) {
    const struct p4w_elenco *e;
    int j;
    if (d->tipo == K_RADICE && strcmp(parti[i], P4W_VOCE_CERCA) == 0 && i == n - 1) {
      d->tipo = K_CERCA;
      return 0;
    }
    if (d->tipo == K_RADICE && strncasecmp(parti[i], P4W_RISULTATI, strlen(P4W_RISULTATI)) == 0) {

      char parola[P4W_NOME];
      int c = categoria_in_fondo(parti[i] + strlen(P4W_RISULTATI), parola, sizeof(parola));
      d->tipo = K_ELENCO;
      url_ricerca(parola, d->url, sizeof(d->url));
      if (c > 0) {
        size_t k = strlen(d->url);
        snprintf(d->url + k, sizeof(d->url) - k, "#c%d", c);
      }
      continue;
    }
    if (d->tipo == K_ZIP) {
      size_t k = 0;
      for (; i < n; i++) {
        int w = snprintf(d->dentro + k, sizeof(d->dentro) - k, "%s%s", k > 0 ? "/" : "", parti[i]);
        if (w < 0 || (size_t)w >= sizeof(d->dentro) - k) {
          return -ENOENT;
        }
        k += (size_t)w;
      }
      return 0;
    }
    if (d->tipo == K_FILE) {
      return -ENOENT;
    }
    r = elenco_di(d->tipo, d->url, &e);
    if (r < 0) {
      return r;
    }
    for (j = 0; j < e->n && strcasecmp(e->voci[j].nome, parti[i]) != 0; j++) {
    }
    if (j == e->n) {
      return -ENOENT;
    }
    d->tipo = e->voci[j].tipo;
    snprintf(d->url, sizeof(d->url), "%s", e->voci[j].url);
  }
  return 0;
}



int p4w_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione) {
  struct p4w_dove d;
  const char *z;
  unsigned n;
  int r, st;

  *dati = NULL;
  *dimensione = 0;
  r = trova(percorso, &d);
  if (r < 0) {
    return r == -EIO || r == -ENOMEM ? -EIO : -ENOENT;
  }
  if (d.tipo != K_FILE && !(d.tipo == K_ZIP && d.dentro[0] != '\0')) {
    return -ENOENT;
  }
  st = scarica(d.url, &z, &n);
  if (st == 404) {
    errore_di(404, d.url);
    return -ENOENT;
  }
  if (st != 200) {
    return -EIO;
  }
  if (d.tipo == K_ZIP) {
    struct p4w_zvoce v;
    r = zip_cerca((const unsigned char *)z, n, d.dentro, &v);
    if (r == 0) {
      r = zip_dati((const unsigned char *)z, n, &v, dati, dimensione);
    }
    if (r == -EIO) {
      sbaglio("Damaged file on Plus/4 World: %s", d.url);
    } else if (r == -EFBIG) {
      sbaglio("File too big (32 MB): %s", d.dentro);
    } else if (r == -ENOMEM) {
      sbaglio("Out of memory");
    }
    printf("[P4W] %s, %s: %s (%u byte)\n", d.url, d.dentro, r == 0 ? "scompattato" : (r == -ENOENT ? "non c'e'" : errore),
           *dimensione);
    return r;
  }
  if (n > P4W_MASSIMO) {
    sbaglio("File too big (32 MB): %s", d.url);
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

int p4w_stat(const char *percorso, unsigned long long *dimensione, int *cartella) {
  struct p4w_dove d;
  const char *z;
  unsigned n;
  int r, st;

  *dimensione = 0;
  *cartella = 0;
  r = trova(percorso, &d);
  if (r < 0) {
    return r;
  }
  if (d.tipo != K_FILE && !(d.tipo == K_ZIP && d.dentro[0] != '\0')) {
    *cartella = 1;
    return 0;
  }
  st = scarica(d.url, &z, &n);
  if (st == 404) {
    return -ENOENT;
  }
  if (st != 200) {
    return -EIO;
  }
  if (d.tipo == K_ZIP) {
    struct p4w_zvoce v;
    r = zip_cerca((const unsigned char *)z, n, d.dentro, &v);
    if (r == 0) {
      *dimensione = v.usize;
      return 0;
    }
    if (r == -ENOENT) {
      struct p4w_cartella *c = zip_elenco((const unsigned char *)z, n, d.dentro, &r);
      if (c != NULL) {
        p4w_chiudi_cartella(c);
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

static struct p4w_cartella *cartella_nuova(int max) {
  struct p4w_cartella *c = calloc(1, sizeof(*c));

  if (c == NULL) {
    return NULL;
  }
  if (max < 1) {
    max = 1;
  }
  c->nomi = malloc((size_t)max * P4W_NOME);
  c->cartella = malloc((size_t)max);
  if (c->nomi == NULL || c->cartella == NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
    return NULL;
  }
  return c;
}

static void cartella_metti(struct p4w_cartella *c, const char *nome, int cartella) {
  snprintf(c->nomi[c->n], P4W_NOME, "%s", nome);
  c->cartella[c->n++] = (unsigned char)cartella;
}


static void cartella_ordina(struct p4w_cartella *c) {
  int i;

  if (c->n < 2) {
    return;
  }
  for (i = 0; i < c->n; i++) {
    c->nomi[i][P4W_NOME - 1] = (char)c->cartella[i];
  }
  qsort(c->nomi, (size_t)c->n, P4W_NOME, confronta);
  for (i = 0; i < c->n; i++) {
    c->cartella[i] = (unsigned char)c->nomi[i][P4W_NOME - 1];
    c->nomi[i][P4W_NOME - 1] = '\0';
  }
}

void p4w_chiudi_cartella(void *cp) {
  struct p4w_cartella *c = cp;

  if (c != NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
  }
}

void *p4w_apri_cartella(const char *percorso) {
  struct p4w_dove d;
  struct p4w_cartella *c;
  const struct p4w_elenco *e;
  int i, r = trova(percorso, &d);

  if (r < 0) {
    errno = -r;
    return NULL;
  }
  if (d.tipo == K_FILE) {
    errno = ENOTDIR;
    return NULL;
  }
  if (d.tipo == K_ZIP) {
    const char *z;
    unsigned n;
    int st = scarica(d.url, &z, &n);
    if (st == 404) {
      errore_di(404, d.url);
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
        sbaglio("Damaged file on Plus/4 World: %s", d.url);
      }
      errno = -r;
      return NULL;
    }
    cartella_ordina(c);
    return c;
  }
  if (d.tipo == K_MACCHINE) {
    c = cartella_nuova(1);
    if (c != NULL) {
      cartella_metti(c, mac_cartella(MAC_PLUS4), 1);
    } else {
      errno = ENOMEM;
    }
    return c;
  }
  if (d.tipo == K_CERCA) {
    return cartella_nuova(1);
  }
  r = elenco_di(d.tipo, d.url, &e);
  if (r < 0) {
    errno = -r;
    return NULL;
  }
  c = cartella_nuova(e->n + 1 + P4W_CERCATE);
  if (c == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  for (i = 0; i < e->n; i++) {
    cartella_metti(c, e->voci[i].nome, e->voci[i].tipo != K_FILE);
  }
  if (d.tipo == K_RADICE && mac_attive()) {
    cartella_metti(c, P4W_VOCE_CERCA, 1);
    for (i = 0; i < n_cercate; i++) {
      char nome[80];
      snprintf(nome, sizeof(nome), "%s%s", P4W_RISULTATI, cercate[i]);
      cartella_metti(c, nome, 1);
    }
  }
  return c;
}



static int cerca_con(const char *termine, int cat, char *cartella, int max) {
  const struct p4w_elenco *e;
  char cerco[48], url[P4W_URL], voce[64];
  size_t a, b;
  int i, r;

  errore[0] = '\0';
  while (*termine == ' ') {
    termine++;
  }
  snprintf(cerco, sizeof(cerco), "%s", termine);
  b = strlen(cerco);
  while (b > 0 && cerco[b - 1] == ' ') {
    cerco[--b] = '\0';
  }
  for (a = 0; a < b; a++) {
    if ((unsigned char)cerco[a] < 32 || (unsigned char)cerco[a] > 126 || strchr("/\\:*?\"<>|", cerco[a]) != NULL) {
      cerco[a] = ' ';
    }
  }
  if (strspn(cerco, " ") == b) {
    sbaglio("Type a word to search");
    return -1;
  }
  url_ricerca(cerco, url, sizeof(url));
  if (cat > 0) {
    size_t k = strlen(url);
    snprintf(url + k, sizeof(url) - k, "#c%d", cat);
    snprintf(voce, sizeof(voce), "%.40s (%s)", cerco, p4w_cat[cat]);
  } else {
    snprintf(voce, sizeof(voce), "%s", cerco);
  }
  r = elenco_di(K_ELENCO, url, &e);
  if (r < 0) {
    if (errore[0] == '\0') {
      sbaglio("Plus/4 World does not answer");
    }
    return -1;
  }
  if (e->n == 0) {
    if (cat > 0) {
      sbaglio("No %s on Plus/4 World\nfor: %.30s", p4w_cat[cat], cerco);
    } else {
      sbaglio("Nothing on Plus/4 World for: %s", cerco);
    }
    return -1;
  }
  for (i = 0; i < n_cercate && strcasecmp(cercate[i], voce) != 0; i++) {
  }
  if (i == n_cercate) {
    if (n_cercate == P4W_CERCATE) {
      memmove(cercate[0], cercate[1], (P4W_CERCATE - 1) * sizeof(cercate[0]));
      n_cercate--;
    }
    snprintf(cercate[n_cercate++], sizeof(cercate[0]), "%s", voce);
  }
  snprintf(cartella, (size_t)max, "%s%s%s%s", mac_attive() ? mac_cartella(MAC_PLUS4) : "", mac_attive() ? "/" : "",
           P4W_RISULTATI, voce);
  return 0;
}

int p4w_cerca(const char *termine, char *cartella, int max) {
  return cerca_con(termine, 0, cartella, max);
}




int p4w_cerca_cat(const char *termine, int cat, char *cartella, int max) {
  const char *t = termine != NULL ? termine : "";

  if (cat < P4W_CAT_DEMO || cat > P4W_CAT_ALTRO) {
    return cerca_con(t, 0, cartella, max);
  }
  while (*t == ' ') {
    t++;
  }
  if (*t == '\0') {
    errore[0] = '\0';
    snprintf(cartella, (size_t)max, "%s%sSoftware%s", mac_attive() ? mac_cartella(MAC_PLUS4) : "", mac_attive() ? "/" : "",
             cat == P4W_CAT_GIOCHI ? "/Game" : (cat == P4W_CAT_DEMO ? "/Demo" : ""));
    return 0;
  }
  return cerca_con(t, cat, cartella, max);
}

int p4w_leggi_cartella(void *cp, char *nome, int max, int *cartella) {
  struct p4w_cartella *c = cp;

  if (c == NULL || c->i >= c->n) {
    return 0;
  }
  snprintf(nome, (size_t)max, "%s", c->nomi[c->i]);
  *cartella = c->cartella[c->i];
  c->i++;
  return 1;
}

void p4w_riavvolgi_cartella(void *cp) {
  if (cp != NULL) {
    ((struct p4w_cartella *)cp)->i = 0;
  }
}
