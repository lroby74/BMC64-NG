













#include "modland.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define MODLAND_SITO "modland.com"
#define MODLAND_RADICE "/pub/modules/RealSID/"








int circle_http_get(const char *host, const char *percorso, char *dati, unsigned *lunghezza);


#define ML_NOME 100
#define ML_HREF 260
#define ML_URL 600
#define ML_LIVELLI 8
#define ML_ELENCHI 8
#define ML_TENUTI 8
#define ML_PAGINA (4u * 1024u * 1024u)
#define ML_VUOTA_US 10000000u

#include <stdint.h>








extern uint64_t circle_get_ticks64(void);
static uint64_t adesso_us(void) {
  return circle_get_ticks64();
}


struct ml_voce {
  char nome[ML_NOME];
  char href[ML_HREF];
  unsigned char cartella;
};

struct ml_elenco {
  char url[ML_URL];
  struct ml_voce *v;
  int n;
  unsigned eta;
};

static struct ml_elenco elenchi[ML_ELENCHI];
static char vuota_url[ML_URL];
static uint64_t vuota_fino;
static int solo_in_ram;
static unsigned orologio;

struct ml_tenuto {
  char url[ML_URL];
  char *dati;
  unsigned n;
};
static struct ml_tenuto tenuti[ML_TENUTI];
static int prossimo_tenuto;

struct ml_cartella {
  char (*nomi)[ML_NOME];
  unsigned char *cartella;
  int n, i;
};

static char errore[256];

static void sbaglio(const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  vsnprintf(errore, sizeof(errore), fmt, ap);
  va_end(ap);
}

const char *modland_errore(void) {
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
  if (v == 0x2010 || v == 0x2013 || v == 0x2014 || v == 0x2212) {
    out[0] = '-';
    return 1;
  }
  out[0] = '_';
  return 1;
}


static unsigned entita(const char *e, size_t l) {
  if (l >= 2 && e[0] == '#') {
    return (unsigned)strtoul(e + ((e[1] == 'x' || e[1] == 'X') ? 2 : 1), NULL, (e[1] == 'x' || e[1] == 'X') ? 16 : 10);
  }
  if (l == 3 && strncmp(e, "amp", 3) == 0) {
    return '&';
  }
  if (l == 2 && strncmp(e, "lt", 2) == 0) {
    return '<';
  }
  if (l == 2 && strncmp(e, "gt", 2) == 0) {
    return '>';
  }
  if (l == 4 && strncmp(e, "quot", 4) == 0) {
    return '"';
  }
  if (l == 4 && strncmp(e, "apos", 4) == 0) {
    return '\'';
  }
  return 0;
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

static int cifra16(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}


static void href_vero(const char *p, size_t l, char *out, size_t max) {
  size_t i = 0, k = 0;

  while (i < l && k + 1 < max) {
    if (p[i] == '&') {
      const char *e = memchr(p + i, ';', l - i);
      if (e != NULL && e - (p + i) <= 10 && e > p + i + 1) {
        unsigned v = entita(p + i + 1, (size_t)(e - (p + i) - 1));
        if (v > 0 && v < 128) {
          out[k++] = (char)v;
          i = (size_t)(e - p) + 1;
          continue;
        }
      }
    }
    out[k++] = p[i++];
  }
  out[k] = '\0';
}


static void nome_di(const char *href, char *out, size_t max) {
  unsigned char b[ML_HREF];
  size_t i, k = 0, o = 0, l = strlen(href);

  if (l > 0 && href[l - 1] == '/') {
    l--;
  }
  for (i = 0; i < l && k + 1 < sizeof(b); i++) {
    if (href[i] == '%' && i + 2 < l + 0 && cifra16(href[i + 1]) >= 0 && cifra16(href[i + 2]) >= 0) {
      b[k++] = (unsigned char)(cifra16(href[i + 1]) * 16 + cifra16(href[i + 2]));
      i += 2;
    } else if (href[i] == '%' && i + 2 == l && cifra16(href[i + 1]) >= 0) {
      b[k++] = '%';
    } else {
      b[k++] = (unsigned char)href[i];
    }
  }
  b[k] = '\0';
  for (i = 0; i < k && o + 4 < max;) {
    unsigned c = b[i], v;
    char a[3];
    int resto, j, n;
    if (c < 0x80) {
      v = c;
      i++;
    } else {
      resto = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : (c >= 0xC0 ? 1 : 0));
      v = resto == 3 ? (c & 0x07) : (resto == 2 ? (c & 0x0F) : (c & 0x1F));
      i++;
      for (j = 0; j < resto && i < k && (b[i] & 0xC0) == 0x80; j++) {
        v = (v << 6) | (b[i++] & 0x3F);
      }
      if (resto == 0 || j < resto) {
        v = '_';
      }
    }
    n = ascii_di(v, a);
    for (j = 0; j < n; j++) {
      out[o++] = a[j];
    }
  }
  out[o] = '\0';
  pulisci(out, max);
}



static int trasporto(const char *url, char *buf, unsigned *len) {














































  return circle_http_get(MODLAND_SITO, url, buf, len);

}

static void errore_di(int st, const char *cosa) {
  if (st == -1) {
    sbaglio("No network: the Pi must be on the Internet");
  } else if (st == -2) {
    sbaglio("Modland: %s does not resolve (DNS)", MODLAND_SITO);
  } else if (st == 404) {
    sbaglio("Not on Modland: %s", cosa);
  } else if (st == 553) {
    sbaglio("Too big from Modland: %s", cosa);
  } else if (st < 0 || st >= 500) {
    sbaglio("Modland is not answering now (%d): try later", st);
  } else {
    sbaglio("Modland answered %d: %s", st, cosa);
  }
}

static int confronta_voci(const void *a, const void *b) {
  const struct ml_voce *x = a, *y = b;
  int r = strcasecmp(x->nome, y->nome);
  return r != 0 ? r : strcmp(x->nome, y->nome);
}



static int leggi_pagina(const char *html, struct ml_elenco *e) {
  const char *p = html;
  int max = 0, i;

  e->v = NULL;
  e->n = 0;
  while ((p = strstr(p, "<a href=\"")) != NULL) {
    const char *q;
    char h[ML_HREF], nome[ML_NOME];
    size_t l;
    int cartella;
    p += 9;
    q = strchr(p, '"');
    if (q == NULL) {
      break;
    }
    l = (size_t)(q - p);
    if (l == 0 || l >= ML_HREF) {
      p = q + 1;
      continue;
    }
    href_vero(p, l, h, sizeof(h));
    p = q + 1;
    if (h[0] == '?' || h[0] == '/' || h[0] == '#' || strncmp(h, "../", 3) == 0 || strstr(h, "://") != NULL ||
        strncasecmp(h, "mailto:", 7) == 0) {
      continue;
    }
    l = strlen(h);
    cartella = h[l - 1] == '/';
    nome_di(h, nome, sizeof(nome));
    if (nome[0] == '\0') {
      continue;
    }
    if (!cartella) {
      size_t m = strlen(nome);
      if (m > 5 && strcasecmp(nome + m - 5, ".rsid") == 0) {
        strcpy(nome + m - 5, ".sid");
      } else if (!(m > 4 && strcasecmp(nome + m - 4, ".sid") == 0)) {
        continue;
      }
    }
    for (i = 0; i < e->n && strcmp(e->v[i].nome, nome) != 0; i++) {
    }
    if (i < e->n) {
      continue;
    }
    if (e->n == max) {
      int m = max > 0 ? max * 2 : 64;
      void *a = realloc(e->v, sizeof(struct ml_voce) * (size_t)m);
      if (a == NULL) {
        sbaglio("Modland: no memory for the folder");
        return -ENOMEM;
      }
      e->v = a;
      max = m;
    }
    snprintf(e->v[e->n].nome, sizeof(e->v[e->n].nome), "%s", nome);
    snprintf(e->v[e->n].href, sizeof(e->v[e->n].href), "%s", h);
    e->v[e->n].cartella = (unsigned char)cartella;
    e->n++;
  }
  if (e->n > 1) {
    qsort(e->v, (size_t)e->n, sizeof(struct ml_voce), confronta_voci);
  }
  return 0;
}


static int elenco_di(const char *url, struct ml_elenco **e) {
  struct ml_elenco nuovo;
  char *b;
  unsigned n = ML_PAGINA;
  int i, k, st, r;

  for (i = 0; i < ML_ELENCHI; i++) {
    if (elenchi[i].url[0] != '\0' && strcmp(elenchi[i].url, url) == 0) {
      elenchi[i].eta = ++orologio;
      *e = &elenchi[i];
      return 0;
    }
  }
  if (strcmp(url, vuota_url) == 0 && adesso_us() < vuota_fino) {
    sbaglio("no SIDs on this page");
    return -EIO;
  }
  if (solo_in_ram) {
    return -EAGAIN;
  }
  b = malloc(ML_PAGINA + 1);
  if (b == NULL) {
    sbaglio("Modland: no memory for the page");
    return -ENOMEM;
  }
  st = trasporto(url, b, &n);
  if (st != 200) {
    errore_di(st, url);
    free(b);
    return st == 404 ? -ENOENT : -EIO;
  }
  b[n] = '\0';
  memset(&nuovo, 0, sizeof(nuovo));
  snprintf(nuovo.url, sizeof(nuovo.url), "%s", url);
  r = leggi_pagina(b, &nuovo);
  free(b);
  if (r != 0) {
    free(nuovo.v);
    return r;
  }


  if (nuovo.n == 0 && strcmp(url, MODLAND_RADICE) != 0) {
    snprintf(vuota_url, sizeof(vuota_url), "%s", url);
    vuota_fino = adesso_us() + ML_VUOTA_US;
    sbaglio("no SIDs on this page");
    free(nuovo.v);
    return -EIO;
  }
  if (strcmp(url, MODLAND_RADICE) == 0) {
    if (nuovo.n == 0) {
      sbaglio("Modland: no SID authors on %s%s", MODLAND_SITO, MODLAND_RADICE);
      free(nuovo.v);
      return -EIO;
    }
    i = 0;
  } else {
    for (i = 1; i < ML_ELENCHI && elenchi[i].url[0] != '\0'; i++) {
    }
    if (i == ML_ELENCHI) {
      for (i = 1, k = 2; k < ML_ELENCHI; k++) {
        if (elenchi[k].eta < elenchi[i].eta) {
          i = k;
        }
      }
    }
  }
  free(elenchi[i].v);
  elenchi[i] = nuovo;
  elenchi[i].eta = ++orologio;
  *e = &elenchi[i];
  printf("[MODLAND] cartella %s: %d voci\n", url, nuovo.n);
  return 0;
}

int modland_pronto(void) {
  struct ml_elenco *e;

  return elenco_di(MODLAND_RADICE, &e) == 0 ? 0 : -1;
}



static int risolvi(const char *percorso, char *url, size_t max, int *cartella) {
  char parti[ML_LIVELLI][ML_NOME];
  const char *p = percorso;
  int np = 0, k;

  if (p == NULL) {
    return -ENOENT;
  }
  if (strncasecmp(p, "MOD:", 4) == 0) {
    p += 4;
  }
  while (*p != '\0') {
    const char *s;
    size_t l;
    while (*p == '/') {
      p++;
    }
    if (*p == '\0') {
      break;
    }
    s = strchr(p, '/');
    l = s != NULL ? (size_t)(s - p) : strlen(p);
    if (np == ML_LIVELLI || l >= ML_NOME) {
      return -ENAMETOOLONG;
    }
    memcpy(parti[np], p, l);
    parti[np][l] = '\0';
    p += l;
    if (strcmp(parti[np], ".") != 0) {
      np++;
    }
  }
  snprintf(url, max, "%s", MODLAND_RADICE);
  *cartella = 1;
  for (k = 0; k < np; k++) {
    struct ml_elenco *e;
    int i, r = elenco_di(url, &e);
    if (r != 0) {
      return r;
    }
    for (i = 0; i < e->n && strcmp(e->v[i].nome, parti[k]) != 0; i++) {
    }
    if (i == e->n) {
      for (i = 0; i < e->n && strcasecmp(e->v[i].nome, parti[k]) != 0; i++) {
      }
    }
    if (i == e->n) {
      sbaglio("Not on Modland: %s", parti[k]);
      return -ENOENT;
    }
    if (strlen(url) + strlen(e->v[i].href) + 1 > max) {
      return -ENAMETOOLONG;
    }
    strcat(url, e->v[i].href);
    if (!e->v[i].cartella) {
      if (k != np - 1) {
        return -ENOTDIR;
      }
      *cartella = 0;
      return 0;
    }
  }
  return 0;
}

static int tenuto(const char *url) {
  int t;

  for (t = 0; t < ML_TENUTI; t++) {
    if (tenuti[t].dati != NULL && strcmp(tenuti[t].url, url) == 0) {
      return t;
    }
  }
  return -1;
}


static int scarica(const char *url, const char *nome) {
  char *b, *r;
  unsigned n = MODLAND_MASSIMO;
  int st, t = tenuto(url);

  if (t >= 0) {
    return t;
  }
  b = malloc(MODLAND_MASSIMO + 1);
  if (b == NULL) {
    return -ENOMEM;
  }
  st = trasporto(url, b, &n);
  if (st != 200) {
    errore_di(st, nome);
    free(b);
    return st == 404 ? -ENOENT : st == 553 ? -EFBIG : -EIO;
  }
  if (n < 4 || (memcmp(b, "RSID", 4) != 0 && memcmp(b, "PSID", 4) != 0)) {
    sbaglio("Not a SID file from Modland: %s", nome);
    free(b);
    return -EIO;
  }
  r = realloc(b, (size_t)n + 1);
  if (r != NULL) {
    b = r;
  }
  t = prossimo_tenuto;
  free(tenuti[t].dati);
  snprintf(tenuti[t].url, sizeof(tenuti[t].url), "%s", url);
  tenuti[t].dati = b;
  tenuti[t].n = n;
  prossimo_tenuto = (prossimo_tenuto + 1) % ML_TENUTI;
  return t;
}


int modland_prepara(const char *percorso) {
  char url[ML_URL];
  struct ml_elenco *e;
  int cartella, r;

  errore[0] = '\0';
  r = risolvi(percorso, url, sizeof(url), &cartella);
  if (r == 0 && cartella) {
    r = elenco_di(url, &e);
  }
  if (r != 0 && r != -EAGAIN && errore[0] == '\0') {
    sbaglio("the folder does not open");
  }
  return r;
}


int modland_serve_rete(const char *percorso) {
  int r;

  solo_in_ram = 1;
  r = modland_prepara(percorso);
  solo_in_ram = 0;
  return r != 0;
}

int modland_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione) {
  char url[ML_URL];
  int cartella, t, r = risolvi(percorso, url, sizeof(url), &cartella);

  if (r != 0) {
    return r;
  }
  if (cartella) {
    return -EISDIR;
  }
  t = scarica(url, percorso);
  if (t < 0) {
    return t;
  }
  *dati = malloc((size_t)tenuti[t].n + 1);
  if (*dati == NULL) {
    return -ENOMEM;
  }
  memcpy(*dati, tenuti[t].dati, tenuti[t].n);
  (*dati)[tenuti[t].n] = '\0';
  *dimensione = tenuti[t].n;
  return 0;
}

int modland_stat(const char *percorso, unsigned long long *dimensione, int *cartella) {
  char url[ML_URL];
  int t, r;

  *dimensione = 0;
  *cartella = 0;
  r = risolvi(percorso, url, sizeof(url), cartella);
  if (r != 0) {
    return r;
  }
  if (*cartella) {
    return 0;
  }
  t = scarica(url, percorso);
  if (t < 0) {
    return t;
  }
  *dimensione = tenuti[t].n;
  return 0;
}

void modland_chiudi_cartella(void *cp) {
  struct ml_cartella *c = cp;

  if (c != NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
  }
}

void *modland_apri_cartella(const char *percorso) {
  char url[ML_URL];
  struct ml_elenco *e;
  struct ml_cartella *c;
  int cartella, i, r = risolvi(percorso, url, sizeof(url), &cartella);

  if (r != 0) {
    errno = -r;
    return NULL;
  }
  if (!cartella) {
    errno = ENOTDIR;
    return NULL;
  }
  r = elenco_di(url, &e);
  if (r != 0) {
    errno = -r;
    return NULL;
  }
  c = calloc(1, sizeof(*c));
  if (c == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  c->nomi = malloc((size_t)(e->n > 0 ? e->n : 1) * ML_NOME);
  c->cartella = malloc((size_t)(e->n > 0 ? e->n : 1));
  if (c->nomi == NULL || c->cartella == NULL) {
    modland_chiudi_cartella(c);
    errno = ENOMEM;
    return NULL;
  }
  for (i = 0; i < e->n; i++) {
    memcpy(c->nomi[i], e->v[i].nome, ML_NOME);
    c->cartella[i] = e->v[i].cartella;
  }
  c->n = e->n;
  return c;
}

int modland_leggi_cartella(void *cp, char *nome, int max, int *cartella) {
  struct ml_cartella *c = cp;

  if (c == NULL || c->i >= c->n) {
    return 0;
  }
  snprintf(nome, (size_t)max, "%s", c->nomi[c->i]);
  *cartella = c->cartella[c->i];
  c->i++;
  return 1;
}

void modland_riavvolgi_cartella(void *cp) {
  if (cp != NULL) {
    ((struct ml_cartella *)cp)->i = 0;
  }
}
