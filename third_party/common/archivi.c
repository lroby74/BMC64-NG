






















#include "archivi.h"

#include <ctype.h>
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

#define ZIM_SITO "www.zimmers.net"
#define ZIM_RADICE "/anonftp/pub/cbm/"
#define ARC_SITO "archive.org"
#define ARC_RACCOLTA "C64RomCollectionByGhostware"
#define C64COM_SITO "www.c64.com"








int circle_http_get(const char *host, const char *percorso, char *dati, unsigned *lunghezza);








extern void circle_sleep(long);
static void aspetta_un_poco(void) {
  circle_sleep(3000000);
}


#define AR_NOME 100
#define AR_HREF 300
#define AR_URL 640
#define AR_LIVELLI 14
#define AR_DENTRO 256
#define AR_ELENCHI 12
#define AR_TENUTI 6
#define AR_PAGINE 40
#define AR_PRIMA (2u * 1024u * 1024u)

enum { T_CARTELLA = 1, T_FILE, T_GZ, T_ZIP };

struct ar_voce {
  char nome[AR_NOME];
  char href[AR_HREF];
  unsigned char tipo;
};

struct ar_elenco {
  int sito;
  char chiave[AR_URL];
  struct ar_voce *v;
  int n, max;
  unsigned eta;
};

static struct ar_elenco elenchi[AR_ELENCHI];
static unsigned orologio;

struct ar_tenuto {
  int sito;
  char url[AR_URL];
  char *dati;
  unsigned n;
};
static struct ar_tenuto tenuti[AR_TENUTI];
static unsigned tenuti_prossimo;

struct ar_cartella {
  char (*nomi)[AR_NOME];
  unsigned char *cartella;
  int n, i;
};


struct arc_file {
  char nome[AR_NOME];
  char *vero;
};
static struct arc_file *arc_tutti;
static int arc_n, arc_max, arc_senza_memoria;
static char arc_server[2][128];
static char arc_d[2][128];
static char arc_dir[256];

static char errore[256];
static char zim_macchina[16] = "c64";
static tinfl_decompressor ar_infl;

static const char *const prefissi[4] = {"", "ZIM:", "ARC:", "C64COM:"};
static const char *const nomi_siti[4] = {"", "Zimmers", "Archive.org", "C64.COM"};

static void sbaglio(const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  vsnprintf(errore, sizeof(errore), fmt, ap);
  va_end(ap);
}

const char *archivi_errore(void) {
  return errore;
}

int archivi_di(const char *p) {
  int s;

  if (p == NULL) {
    return 0;
  }
  for (s = 1; s <= 3; s++) {
    if (strncasecmp(p, prefissi[s], strlen(prefissi[s])) == 0) {
      return s;
    }
  }
  return 0;
}

const char *archivi_prefisso(int sito) {
  return sito >= 1 && sito <= 3 ? prefissi[sito] : "";
}

const char *archivi_nome(int sito) {
  return sito >= 1 && sito <= 3 ? nomi_siti[sito] : "";
}

void archivi_macchina(const char *cartella) {
  if (cartella != NULL && cartella[0] != '\0' && strlen(cartella) < sizeof(zim_macchina)) {
    snprintf(zim_macchina, sizeof(zim_macchina), "%s", cartella);
  }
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
  static const struct {
    const char *n;
    unsigned v;
  } nomi[] = {{"amp", '&'},     {"lt", '<'},      {"gt", '>'},      {"quot", '"'},    {"apos", '\''},   {"nbsp", 0xA0},
              {"eacute", 0xE9}, {"egrave", 0xE8}, {"aacute", 0xE1}, {"agrave", 0xE0}, {"iacute", 0xED}, {"oacute", 0xF3},
              {"uacute", 0xFA}, {"auml", 0xE4},   {"ouml", 0xF6},   {"uuml", 0xFC},   {"Auml", 0xC4},   {"Ouml", 0xD6},
              {"Uuml", 0xDC},   {"szlig", 0xDF},  {"aring", 0xE5},  {"Aring", 0xC5},  {"oslash", 0xF8}, {"Oslash", 0xD8},
              {"ntilde", 0xF1}, {"ccedil", 0xE7}, {"Eacute", 0xC9}, {"eacute", 0xE9}};
  size_t i;

  if (l >= 2 && e[0] == '#') {
    return (unsigned)strtoul(e + ((e[1] == 'x' || e[1] == 'X') ? 2 : 1), NULL, (e[1] == 'x' || e[1] == 'X') ? 16 : 10);
  }
  for (i = 0; i < sizeof(nomi) / sizeof(nomi[0]); i++) {
    if (strlen(nomi[i].n) == l && strncmp(e, nomi[i].n, l) == 0) {
      return nomi[i].v;
    }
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
  while (s[0] == ' ') {
    memmove(s, s + 1, strlen(s));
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


static size_t utf8_metti(unsigned v, unsigned char *out) {
  if (v < 0x80) {
    out[0] = (unsigned char)v;
    return 1;
  }
  if (v < 0x800) {
    out[0] = (unsigned char)(0xC0 | (v >> 6));
    out[1] = (unsigned char)(0x80 | (v & 0x3F));
    return 2;
  }
  if (v < 0x10000) {
    out[0] = (unsigned char)(0xE0 | (v >> 12));
    out[1] = (unsigned char)(0x80 | ((v >> 6) & 0x3F));
    out[2] = (unsigned char)(0x80 | (v & 0x3F));
    return 3;
  }
  out[0] = (unsigned char)(0xF0 | ((v >> 18) & 0x07));
  out[1] = (unsigned char)(0x80 | ((v >> 12) & 0x3F));
  out[2] = (unsigned char)(0x80 | ((v >> 6) & 0x3F));
  out[3] = (unsigned char)(0x80 | (v & 0x3F));
  return 4;
}


static void utf8_nome(const unsigned char *b, size_t k, char *out, size_t max) {
  size_t i, o = 0;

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
  unsigned char b[AR_HREF];
  size_t i, k = 0, l = strlen(href);

  for (i = 0; i < l && k + 1 < sizeof(b); i++) {
    if (href[i] == '%' && i + 2 < l && cifra16(href[i + 1]) >= 0 && cifra16(href[i + 2]) >= 0) {
      b[k++] = (unsigned char)(cifra16(href[i + 1]) * 16 + cifra16(href[i + 2]));
      i += 2;
    } else {
      b[k++] = (unsigned char)href[i];
    }
  }
  utf8_nome(b, k, out, max);
}



static void testo_nome(const char *p, const char *fine, char *out, size_t max) {
  unsigned char b[AR_NOME * 4];
  size_t k = 0;

  while (fine > p && (fine[-1] == '/' || fine[-1] == '@' || fine[-1] == ' ' || fine[-1] == '\n' || fine[-1] == '\r')) {
    fine--;
  }
  while (p < fine && k + 5 < sizeof(b)) {
    if (*p == '<') {
      const char *q = memchr(p, '>', (size_t)(fine - p));
      if (q == NULL) {
        break;
      }
      p = q + 1;
      continue;
    }
    if (*p == '&') {
      const char *e = memchr(p, ';', (size_t)(fine - p));
      if (e != NULL && e - p <= 10 && e > p + 1) {
        unsigned v = entita(p + 1, (size_t)(e - p - 1));
        if (v > 0) {
          k += utf8_metti(v, b + k);
          p = e + 1;
          continue;
        }
      }
    }
    b[k++] = (unsigned char)(*p == '\n' || *p == '\r' || *p == '\t' ? ' ' : *p);
    p++;
  }
  utf8_nome(b, k, out, max);
}


static void minuscola_estensione(char *nome) {
  char *d = strrchr(nome, '.');

  if (d != NULL && d != nome) {
    for (d++; *d != '\0'; d++) {
      *d = (char)tolower((unsigned char)*d);
    }
  }
}


static const char *const buone[] = {".prg", ".p00", ".t64", ".tap", ".d64", ".d71", ".d80", ".d81",
                                    ".d82", ".g64", ".g71", ".x64", ".crt"};

static int estensione_buona(const char *nome, size_t l) {
  size_t i;

  for (i = 0; i < sizeof(buone) / sizeof(buone[0]); i++) {
    size_t m = strlen(buone[i]);
    if (l > m && strncasecmp(nome + l - m, buone[i], m) == 0) {
      return 1;
    }
  }
  return 0;
}



static int ha_nome(const struct ar_elenco *e, const char *nome) {
  int i;

  for (i = 0; i < e->n; i++) {
    if (strcmp(e->v[i].nome, nome) == 0) {
      return 1;
    }
  }
  return 0;
}


static void nome_unico(const struct ar_elenco *e, char *nome, size_t max, int file) {
  char base[AR_NOME], est[8] = "";
  int k;

  if (!ha_nome(e, nome)) {
    return;
  }
  snprintf(base, sizeof(base), "%s", nome);
  if (file) {
    char *d = strrchr(base, '.');
    if (d != NULL && d != base && strlen(d) < sizeof(est)) {
      memcpy(est, d, strlen(d) + 1);
      *d = '\0';
    }
  }
  for (k = 2; k < 1000; k++) {
    char prova[AR_NOME + 24];
    int spazio = (int)max - 1 - (int)strlen(est) - 7;
    if (spazio < 1) {
      return;
    }
    snprintf(prova, sizeof(prova), "%.*s (%d)%s", spazio, base, k, est);
    if (!ha_nome(e, prova)) {
      snprintf(nome, max, "%s", prova);
      return;
    }
  }
}

static int metti(struct ar_elenco *e, const char *nome, const char *href, unsigned char tipo) {
  struct ar_voce *v;

  if (strlen(href) >= AR_HREF || nome[0] == '\0') {
    return 0;
  }
  if (e->n == e->max) {
    int m = e->max > 0 ? e->max * 2 : 64;
    void *a = realloc(e->v, sizeof(struct ar_voce) * (size_t)m);
    if (a == NULL) {
      sbaglio("Out of memory");
      return -ENOMEM;
    }
    e->v = a;
    e->max = m;
  }
  v = &e->v[e->n++];
  snprintf(v->nome, sizeof(v->nome), "%s", nome);
  snprintf(v->href, sizeof(v->href), "%s", href);
  v->tipo = tipo;
  return 0;
}

static int confronta_voci(const void *a, const void *b) {
  const struct ar_voce *x = a, *y = b;
  int r = strcasecmp(x->nome, y->nome);
  return r != 0 ? r : strcmp(x->nome, y->nome);
}

static struct ar_elenco *elenco_tenuto(int sito, const char *chiave) {
  int i;

  for (i = 0; i < AR_ELENCHI; i++) {
    if (elenchi[i].chiave[0] != '\0' && elenchi[i].sito == sito && strcmp(elenchi[i].chiave, chiave) == 0) {
      elenchi[i].eta = ++orologio;
      return &elenchi[i];
    }
  }
  return NULL;
}

static struct ar_elenco *posto_libero(void) {
  int i, k;

  for (i = 0; i < AR_ELENCHI; i++) {
    if (elenchi[i].chiave[0] == '\0') {
      return &elenchi[i];
    }
  }
  for (i = 0, k = 1; k < AR_ELENCHI; k++) {
    if (elenchi[k].eta < elenchi[i].eta) {
      i = k;
    }
  }
  free(elenchi[i].v);
  memset(&elenchi[i], 0, sizeof(elenchi[i]));
  return &elenchi[i];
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

static int trasporto(const char *host, const char *url, char *buf, unsigned *len) {














































  return circle_http_get(host, url, buf, len);

}

static int occupato(int st) {
  return st == 502 || st == 503 || st == 504;
}

static void errore_di(int sito, int st, const char *cosa) {
  const char *s = nomi_siti[sito];

  if (st == -1) {
    sbaglio("No network: the Pi must be on the Internet");
  } else if (st == -2) {
    sbaglio("%s: the site name does not resolve (DNS)", s);
  } else if (st == -ENOMEM) {
    sbaglio("Out of memory");
  } else if (st == 404 || st == 410) {
    sbaglio("Not on %s: %s", s, cosa);
  } else if (st == 553) {
    sbaglio("Too big from %s: %s", s, cosa);
  } else if (st >= 300 && st < 400) {
    sbaglio("%s sends this elsewhere (HTTP %d): %s", s, st, cosa);
  } else if (st < 0 || st == 408 || st >= 500) {
    sbaglio("%s is not answering now (%d): try later", s, st);
  } else {
    sbaglio("%s answered %d: %s", s, st, cosa);
  }
}



static int http_get(const char *host, const char *url, char **dati, unsigned *n) {
  unsigned max = AR_PRIMA;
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
    st = trasporto(host, url, b, &len);
    if (occupato(st)) {
      printf("[ARCHIVI] %s%s: %d, si riprova fra 3 secondi\n", host, url, st);
      aspetta_un_poco();
      len = max;
      st = trasporto(host, url, b, &len);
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
    if (st != 553 || max >= ARCHIVI_MASSIMO) {
      return st;
    }
    max = ARCHIVI_MASSIMO;
  }
  return 553;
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
  if (misura > ARCHIVI_MASSIMO) {
    return -1;
  }
  o = malloc((size_t)misura + 1);
  if (o == NULL) {
    return -ENOMEM;
  }
  in_n = n - 8 - p;
  out_n = misura;
  tinfl_init(&ar_infl);
  st = tinfl_decompress(&ar_infl, g + p, &in_n, (mz_uint8 *)o, (mz_uint8 *)o, &out_n, TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
  if (st != TINFL_STATUS_DONE || out_n != misura || crc_di((const unsigned char *)o, misura) != crc) {
    free(o);
    return -1;
  }
  o[misura] = '\0';
  *out = o;
  *dim = misura;
  return 0;
}

static int guaio_di(int st) {
  return st == 404 || st == 410 ? -ENOENT : (st == 553 ? -EFBIG : (st == -ENOMEM ? -ENOMEM : -EIO));
}



static int pagina(int sito, const char *host, const char *url, char **html, unsigned *n) {
  int st = http_get(host, url, html, n);

  if (st != 200) {
    errore_di(sito, st, url);
    printf("[ARCHIVI] %s%s: %s\n", host, url, errore);
    return guaio_di(st);
  }
  if (*n >= 3 && (unsigned char)(*html)[0] == 0x1f && (unsigned char)(*html)[1] == 0x8b && (unsigned char)(*html)[2] == 8) {
    char *g;
    unsigned gl;
    int r = gunzip((const unsigned char *)*html, *n, &g, &gl);
    free(*html);
    *html = NULL;
    if (r != 0) {
      if (r == -ENOMEM) {
        sbaglio("Out of memory");
        return -ENOMEM;
      }
      sbaglio("Damaged page from %s: %s", nomi_siti[sito], url);
      return -EIO;
    }
    *html = g;
    *n = gl;
  }
  printf("[ARCHIVI] %s%s: %u byte\n", host, url, *n);
  return 0;
}


static int scarica(int sito, const char *host, const char *url, int gz, const char *nome, const char **dati, unsigned *n) {
  struct ar_tenuto *t;
  char *b;
  unsigned l;
  int i, st;

  for (i = 0; i < AR_TENUTI; i++) {
    if (tenuti[i].dati != NULL && tenuti[i].sito == sito && strcmp(tenuti[i].url, url) == 0) {
      *dati = tenuti[i].dati;
      *n = tenuti[i].n;
      return 0;
    }
  }
  if (strlen(url) >= AR_URL) {
    sbaglio("Name too long for %s: %s", nomi_siti[sito], nome);
    return -ENOENT;
  }
  st = http_get(host, url, &b, &l);
  if (st != 200) {
    errore_di(sito, st, nome);
    printf("[ARCHIVI] %s%s: %s\n", host, url, errore);
    return guaio_di(st);
  }
  if (gz) {
    char *g;
    unsigned gl;
    int r = gunzip((const unsigned char *)b, l, &g, &gl);
    free(b);
    if (r != 0) {
      if (r == -ENOMEM) {
        sbaglio("Out of memory");
        return -ENOMEM;
      }
      sbaglio("Damaged file from %s: %s", nomi_siti[sito], nome);
      return -EIO;
    }
    printf("[ARCHIVI] %s%s: %u byte compressi, %u scompattati\n", host, url, l, gl);
    b = g;
    l = gl;
  } else {
    printf("[ARCHIVI] %s%s: %u byte\n", host, url, l);
  }
  t = &tenuti[tenuti_prossimo++ % AR_TENUTI];
  free(t->dati);
  t->sito = sito;
  snprintf(t->url, sizeof(t->url), "%s", url);
  t->dati = b;
  t->n = l;
  *dati = b;
  *n = l;
  return 0;
}




static int unisci(const char *cartella, const char *rel, char *out, size_t max) {
  char t[AR_URL * 2];
  char *parti[64];
  int n = 0, i, barra;
  size_t k = 1;
  char *p;

  if ((size_t)snprintf(t, sizeof(t), "%s%s", cartella, rel) >= sizeof(t) || t[0] != '/') {
    return -1;
  }
  barra = t[strlen(t) - 1] == '/';
  for (p = t + 1; *p != '\0';) {
    char *s = strchr(p, '/');
    if (s != NULL) {
      *s = '\0';
    }
    if (strcmp(p, "..") == 0) {
      if (n > 0) {
        n--;
      }
    } else if (p[0] != '\0' && strcmp(p, ".") != 0) {
      if (n == 64) {
        return -1;
      }
      parti[n++] = p;
    }
    if (s == NULL) {
      break;
    }
    p = s + 1;
  }
  if (max < 2) {
    return -1;
  }
  out[0] = '/';
  for (i = 0; i < n; i++) {
    size_t m = strlen(parti[i]);
    if (k + m + 2 > max) {
      return -1;
    }
    memcpy(out + k, parti[i], m);
    k += m;
    out[k++] = '/';
  }
  if (!barra && k > 1) {
    k--;
  }
  out[k] = '\0';
  return 0;
}





static int zim_leggi(const char *html, const char *cartella, struct ar_elenco *e) {
  const char *p = html;

  while ((p = strstr(p, "<dt><a href=\"")) != NULL) {
    char h[AR_HREF], nome[AR_NOME], url[AR_URL];
    const char *a = p + 13, *q, *t, *te;
    size_t l;
    unsigned char tipo;

    q = strchr(a, '"');
    if (q == NULL) {
      break;
    }
    t = strchr(q, '>');
    te = t != NULL ? strstr(t, "</a>") : NULL;
    if (te == NULL) {
      break;
    }
    p = te + 4;
    l = (size_t)(q - a);
    if (l == 0 || l >= sizeof(h)) {
      continue;
    }
    href_vero(a, l, h, sizeof(h));
    if (h[0] == '/' || h[0] == '?' || h[0] == '#' || strstr(h, "://") != NULL || strncasecmp(h, "mailto:", 7) == 0) {
      continue;
    }
    l = strlen(h);
    if (l > 11 && strcmp(h + l - 11, "/index.html") == 0) {
      char rel[AR_HREF];
      memcpy(rel, h, l - 10);
      rel[l - 10] = '\0';
      if (unisci(cartella, rel, url, sizeof(url)) != 0) {
        continue;
      }
      testo_nome(t + 1, te, nome, sizeof(nome));
      tipo = T_CARTELLA;
    } else {
      size_t m;
      if (strchr(h, '/') != NULL) {
        continue;
      }
      nome_di(h, nome, sizeof(nome));
      m = strlen(nome);
      if (m > 4 && strcasecmp(nome + m - 4, ".zip") == 0) {
        tipo = T_ZIP;
      } else if (m > 3 && strcasecmp(nome + m - 3, ".gz") == 0 && estensione_buona(nome, m - 3)) {
        tipo = T_GZ;
        nome[m - 3] = '\0';
      } else if (estensione_buona(nome, m)) {
        tipo = T_FILE;
      } else {
        continue;
      }
      minuscola_estensione(nome);
      if ((size_t)snprintf(url, sizeof(url), "%s%s", cartella, h) >= sizeof(url)) {
        continue;
      }
    }
    if (nome[0] == '\0') {
      continue;
    }
    nome_unico(e, nome, sizeof(nome), tipo != T_CARTELLA);
    if (metti(e, nome, url, tipo) != 0) {
      return -ENOMEM;
    }
  }
  if (e->n > 1) {
    qsort(e->v, (size_t)e->n, sizeof(struct ar_voce), confronta_voci);
  }
  return 0;
}

static int zim_elenco(const char *cartella, struct ar_elenco *e) {
  char url[AR_URL];
  char *html;
  unsigned n;
  int r;

  if ((size_t)snprintf(url, sizeof(url), "%sindex.html", cartella) >= sizeof(url)) {
    return -ENOENT;
  }
  r = pagina(ARCHIVI_ZIM, ZIM_SITO, url, &html, &n);
  if (r != 0) {
    return r;
  }
  r = zim_leggi(html, cartella, e);
  free(html);
  return r;
}



static const char *js_spazi(const char *p, const char *f) {
  while (p < f && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
    p++;
  }
  return p;
}



static const char *js_stringa(const char *p, const char *f, char *out, size_t max) {
  size_t k = 0;
  int troppo = 0;

  if (p >= f || *p != '"') {
    return NULL;
  }
  p++;
  while (p < f && *p != '"') {
    unsigned char c[4];
    size_t m = 1;
    c[0] = (unsigned char)*p++;
    if (c[0] == '\\') {
      if (p >= f) {
        return NULL;
      }
      c[0] = (unsigned char)*p++;
      if (c[0] == 'n') {
        c[0] = '\n';
      } else if (c[0] == 't') {
        c[0] = '\t';
      } else if (c[0] == 'r') {
        c[0] = '\r';
      } else if (c[0] == 'b') {
        c[0] = 8;
      } else if (c[0] == 'f') {
        c[0] = 12;
      } else if (c[0] == 'u') {
        unsigned v = 0;
        int i;
        if (f - p < 4) {
          return NULL;
        }
        for (i = 0; i < 4; i++) {
          int d = cifra16(p[i]);
          if (d < 0) {
            return NULL;
          }
          v = v * 16 + (unsigned)d;
        }
        p += 4;
        if (v >= 0xD800 && v < 0xDC00 && f - p >= 6 && p[0] == '\\' && p[1] == 'u') {
          unsigned w = 0;
          int buono = 1;
          for (i = 0; i < 4; i++) {
            int d = cifra16(p[2 + i]);
            if (d < 0) {
              buono = 0;
              break;
            }
            w = w * 16 + (unsigned)d;
          }
          if (buono && w >= 0xDC00 && w < 0xE000) {
            v = 0x10000 + ((v - 0xD800) << 10) + (w - 0xDC00);
            p += 6;
          }
        }
        if (v == 0) {
          v = '_';
        }
        m = utf8_metti(v, c);
      }
    }
    if (k + m < max) {
      memcpy(out + k, c, m);
      k += m;
    } else {
      troppo = 1;
    }
  }
  if (p >= f) {
    return NULL;
  }
  out[troppo ? 0 : k] = '\0';
  return p + 1;
}


static const char *js_salta(const char *p, const char *f) {
  int fondo = 0;

  p = js_spazi(p, f);
  if (p >= f) {
    return NULL;
  }
  if (*p != '{' && *p != '[' && *p != '"') {
    while (p < f && strchr(",}] \t\r\n", *p) == NULL) {
      p++;
    }
    return p;
  }
  while (p < f) {
    if (*p == '"') {
      for (p++; p < f && *p != '"'; p++) {
        if (*p == '\\') {
          p++;
        }
      }
      if (p >= f) {
        return NULL;
      }
      p++;
      if (fondo == 0) {
        return p;
      }
      continue;
    }
    if (*p == '{' || *p == '[') {
      fondo++;
    } else if (*p == '}' || *p == ']') {
      if (--fondo == 0) {
        return p + 1;
      }
    }
    p++;
  }
  return NULL;
}

static int lettera_di(const char *nome) {
  unsigned char c = (unsigned char)nome[0];
  return isalpha(c) ? toupper(c) : '0';
}

static int confronta_arc(const void *a, const void *b) {
  const struct arc_file *x = a, *y = b;
  int r = strcasecmp(x->nome, y->nome);
  return r != 0 ? r : strcmp(x->nome, y->nome);
}

static void arc_libera(void) {
  int i;

  for (i = 0; i < arc_n; i++) {
    free(arc_tutti[i].vero);
  }
  free(arc_tutti);
  arc_tutti = NULL;
  arc_n = arc_max = 0;
}


static const char *arc_un_file(const char *p, const char *f) {
  char vero[512], fonte[32];

  vero[0] = fonte[0] = '\0';
  p = js_spazi(p, f);
  if (p >= f || *p != '{') {
    return js_salta(p, f);
  }
  p++;
  for (;;) {
    char chiave[24];
    p = js_spazi(p, f);
    if (p < f && *p == '}') {
      p++;
      break;
    }
    if (p >= f || *p != '"' || (p = js_stringa(p, f, chiave, sizeof(chiave))) == NULL) {
      return NULL;
    }
    p = js_spazi(p, f);
    if (p >= f || *p != ':') {
      return NULL;
    }
    p = js_spazi(p + 1, f);
    if (strcmp(chiave, "name") == 0 && p < f && *p == '"') {
      p = js_stringa(p, f, vero, sizeof(vero));
    } else if (strcmp(chiave, "source") == 0 && p < f && *p == '"') {
      p = js_stringa(p, f, fonte, sizeof(fonte));
    } else {
      p = js_salta(p, f);
    }
    if (p == NULL) {
      return NULL;
    }
    p = js_spazi(p, f);
    if (p < f && *p == ',') {
      p++;
      continue;
    }
    if (p < f && *p == '}') {
      p++;
      break;
    }
    return NULL;
  }
  if (strcmp(fonte, "original") == 0 && vero[0] != '\0' && strchr(vero, '/') == NULL && strlen(vero) < AR_HREF &&
      estensione_buona(vero, strlen(vero))) {
    struct arc_file *a;
    if (arc_n == arc_max) {
      int m = arc_max > 0 ? arc_max * 2 : 1024;
      void *x = realloc(arc_tutti, sizeof(struct arc_file) * (size_t)m);
      if (x == NULL) {
        arc_senza_memoria = 1;
        return NULL;
      }
      arc_tutti = x;
      arc_max = m;
    }
    a = &arc_tutti[arc_n];
    a->vero = malloc(strlen(vero) + 1);
    if (a->vero == NULL) {
      arc_senza_memoria = 1;
      return NULL;
    }
    strcpy(a->vero, vero);
    utf8_nome((const unsigned char *)vero, strlen(vero), a->nome, sizeof(a->nome));
    minuscola_estensione(a->nome);
    if (a->nome[0] == '\0') {
      free(a->vero);
    } else {
      arc_n++;
    }
  }
  return p;
}


static int arc_leggi(const char *j, unsigned n) {
  const char *p = j, *f = j + n;
  char server[128] = "";

  arc_senza_memoria = 0;
  arc_d[0][0] = arc_d[1][0] = arc_dir[0] = '\0';
  p = js_spazi(p, f);
  if (p >= f || *p != '{') {
    return -1;
  }
  p++;
  for (;;) {
    char chiave[24];
    p = js_spazi(p, f);
    if (p < f && *p == '}') {
      break;
    }
    if (p >= f || *p != '"' || (p = js_stringa(p, f, chiave, sizeof(chiave))) == NULL) {
      return -1;
    }
    p = js_spazi(p, f);
    if (p >= f || *p != ':') {
      return -1;
    }
    p = js_spazi(p + 1, f);
    if (strcmp(chiave, "server") == 0 && p < f && *p == '"') {
      p = js_stringa(p, f, server, sizeof(server));
    } else if (strcmp(chiave, "d1") == 0 && p < f && *p == '"') {
      p = js_stringa(p, f, arc_d[0], sizeof(arc_d[0]));
    } else if (strcmp(chiave, "d2") == 0 && p < f && *p == '"') {
      p = js_stringa(p, f, arc_d[1], sizeof(arc_d[1]));
    } else if (strcmp(chiave, "dir") == 0 && p < f && *p == '"') {
      p = js_stringa(p, f, arc_dir, sizeof(arc_dir));
    } else if (strcmp(chiave, "files") == 0 && p < f && *p == '[') {
      p = js_spazi(p + 1, f);
      while (p != NULL && p < f && *p != ']') {
        p = arc_un_file(p, f);
        if (p == NULL) {
          break;
        }
        p = js_spazi(p, f);
        if (p < f && *p == ',') {
          p = js_spazi(p + 1, f);
        }
      }
      if (p == NULL) {
        return arc_senza_memoria ? -ENOMEM : -1;
      }
      if (p < f) {
        p++;
      }
    } else {
      p = js_salta(p, f);
    }
    if (p == NULL) {
      return -1;
    }
    p = js_spazi(p, f);
    if (p < f && *p == ',') {
      p++;
      continue;
    }
    if (p < f && *p == '}') {
      break;
    }
    return -1;
  }

  snprintf(arc_server[0], sizeof(arc_server[0]), "%s", server[0] != '\0' ? server : arc_d[0]);
  snprintf(arc_server[1], sizeof(arc_server[1]), "%s", strcmp(arc_d[0], arc_server[0]) != 0 ? arc_d[0] : arc_d[1]);
  return 0;
}

static int arc_carica(void) {
  char *j, prima[AR_NOME] = "";
  unsigned n;
  int r, i, k = 1;

  if (arc_tutti != NULL) {
    return 0;
  }
  r = pagina(ARCHIVI_ARC, ARC_SITO, "/metadata/" ARC_RACCOLTA, &j, &n);
  if (r != 0) {
    return r;
  }
  r = arc_leggi(j, n);
  free(j);
  if (r != 0) {
    arc_libera();
    if (r == -ENOMEM) {
      sbaglio("Out of memory");
      return -ENOMEM;
    }
    sbaglio("Archive.org: damaged list of the collection");
    return -EIO;
  }
  if (arc_n == 0 || arc_server[0][0] == '\0' || arc_dir[0] != '/') {
    arc_libera();
    sbaglio("Archive.org: the collection is not there any more");
    return -ENOENT;
  }
  qsort(arc_tutti, (size_t)arc_n, sizeof(struct arc_file), confronta_arc);
  for (i = 0; i < arc_n; i++) {
    if (i > 0 && strcmp(arc_tutti[i].nome, prima) == 0) {
      char base[AR_NOME], *d;
      k++;
      snprintf(base, sizeof(base), "%s", arc_tutti[i].nome);
      d = strrchr(base, '.');
      if (d != NULL && d != base) {
        char est[16];
        snprintf(est, sizeof(est), "%s", d);
        *d = '\0';
        snprintf(arc_tutti[i].nome, sizeof(arc_tutti[i].nome), "%.*s (%d)%s", (int)(AR_NOME - 24), base, k, est);
      } else {
        snprintf(arc_tutti[i].nome, sizeof(arc_tutti[i].nome), "%.*s (%d)", (int)(AR_NOME - 24), base, k);
      }
    } else {
      k = 1;
      snprintf(prima, sizeof(prima), "%s", arc_tutti[i].nome);
    }
  }
  printf("[ARCHIVI] archive.org: %d file, i server dei dati %s e %s, la cartella %s\n", arc_n, arc_server[0], arc_server[1], arc_dir);
  return 0;
}

static int arc_elenco(const char *chiave, struct ar_elenco *e) {
  int r = arc_carica(), i;

  if (r != 0) {
    return r;
  }
  if (strcmp(chiave, "#") == 0) {
    static const char *const nomi[27] = {"0-9", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
                                         "N",   "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z"};
    int c[27] = {0};
    for (i = 0; i < arc_n; i++) {
      int l = lettera_di(arc_tutti[i].nome);
      c[l == '0' ? 0 : l - 'A' + 1]++;
    }
    for (i = 0; i < 27; i++) {
      char h[4] = {'#', i == 0 ? '0' : (char)('A' + i - 1), '\0', '\0'};
      if (c[i] > 0 && metti(e, nomi[i], h, T_CARTELLA) != 0) {
        return -ENOMEM;
      }
    }
    return 0;
  }
  if (chiave[0] != '#' || chiave[1] == '\0' || chiave[2] != '\0') {
    return -ENOENT;
  }
  for (i = 0; i < arc_n; i++) {
    if (lettera_di(arc_tutti[i].nome) == chiave[1] && metti(e, arc_tutti[i].nome, arc_tutti[i].vero, T_FILE) != 0) {
      return -ENOMEM;
    }
  }
  return 0;
}


static int arc_url(const char *vero, char *out, size_t max) {
  size_t k = (size_t)snprintf(out, max, "%s/", arc_dir);
  const unsigned char *s = (const unsigned char *)vero;

  if (k >= max) {
    return -1;
  }
  for (; *s != '\0'; s++) {
    if (isalnum(*s) || *s == '-' || *s == '_' || *s == '.' || *s == '~') {
      if (k + 2 > max) {
        return -1;
      }
      out[k++] = (char)*s;
    } else {
      if (k + 4 > max) {
        return -1;
      }
      snprintf(out + k, 4, "%%%02X", *s);
      k += 3;
    }
  }
  out[k] = '\0';
  return 0;
}







static int c64com_leggi(const char *html, int giochi, int cifre, unsigned da, struct ar_elenco *e, int *dopo, int *lettere) {
  const char *p = html;
  char segno[48];
  int nuove = 0;

  snprintf(segno, sizeof(segno), "from=%u&range=100", da + 100);
  *dopo = strstr(html, segno) != NULL;
  *lettere = 0;
  while ((p = strstr(p, "showid=")) != NULL) {
    char nome[AR_NOME], href[64];
    char *q;
    const char *g, *b, *fb, *s;
    unsigned long id;
    int i;

    p += 7;
    id = strtoul(p, &q, 10);
    if (q == p || strncmp(q, "&searchfor=&searchfor_special=", 30) != 0) {
      continue;
    }
    g = strchr(q, '"');
    if (g == NULL) {
      break;
    }
    g = strchr(g + 1, '>');
    if (g == NULL) {
      break;
    }
    if (strncmp(g, "><b>", 4) != 0) {
      continue;
    }
    b = g + 4;
    fb = strstr(b, "</b>");
    if (fb == NULL || fb - b > 400) {
      continue;
    }
    p = fb + 4;
    testo_nome(b, fb, nome, sizeof(nome));
    if (nome[0] == '\0') {
      continue;
    }
    snprintf(href, sizeof(href), "%s/download.php?id=%lu", giochi ? "/games" : "/demos", id);
    for (i = 0; i < e->n && strcmp(e->v[i].href, href) != 0; i++) {
    }
    if (i < e->n) {
      continue;
    }
    s = strncasecmp(nome, "The ", 4) == 0 ? nome + 4 : nome;
    if (cifre && isalpha((unsigned char)s[0])) {
      *lettere = 1;
      continue;
    }
    nome_unico(e, nome, sizeof(nome), 0);
    if (metti(e, nome, href, T_ZIP) != 0) {
      return -ENOMEM;
    }
    nuove++;
  }
  return nuove;
}

static int c64com_elenco(const char *chiave, struct ar_elenco *e) {
  static const char *const nomi[27] = {"0-9", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
                                       "N",   "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z"};
  int i, giochi;
  unsigned da;

  if (strcmp(chiave, "#") == 0) {
    if (metti(e, "Demos", "#d", T_CARTELLA) != 0 || metti(e, "Games", "#g", T_CARTELLA) != 0) {
      return -ENOMEM;
    }
    return 0;
  }
  if (chiave[0] != '#' || (chiave[1] != 'g' && chiave[1] != 'd')) {
    return -ENOENT;
  }
  giochi = chiave[1] == 'g';
  if (chiave[2] == '\0') {
    for (i = 0; i < 27; i++) {
      char h[4] = {'#', chiave[1], i == 0 ? '0' : (char)('a' + i - 1), '\0'};
      if (metti(e, nomi[i], h, T_CARTELLA) != 0) {
        return -ENOMEM;
      }
    }
    return 0;
  }
  if (chiave[3] != '\0' || (chiave[2] != '0' && (chiave[2] < 'a' || chiave[2] > 'z'))) {
    return -ENOENT;
  }
  for (i = 0, da = 0; i < AR_PAGINE; i++, da += 100) {
    char url[200], sf[4] = {chiave[2], '\0', '\0', '\0'};
    char *html;
    unsigned n;
    int dopo, lettere, r;

    if (chiave[2] == '0') {
      strcpy(sf, "1");
    }
    snprintf(url, sizeof(url), "%s?searchfor_special=%s&main=1&from=%u&range=100", giochi ? "/games/no-frame.php" : "/demos/demos_show.php",
             sf, da);
    r = pagina(ARCHIVI_C64COM, C64COM_SITO, url, &html, &n);
    if (r != 0) {
      return r;
    }
    r = c64com_leggi(html, giochi, chiave[2] == '0', da, e, &dopo, &lettere);
    free(html);
    if (r < 0) {
      return r;
    }
    if (!dopo || lettere || r == 0) {
      break;
    }
  }
  return 0;
}



static void radice_di(int sito, char *chiave, size_t max) {
  if (sito == ARCHIVI_ZIM) {
    snprintf(chiave, max, "%s%s/", ZIM_RADICE, zim_macchina);
  } else {
    snprintf(chiave, max, "#");
  }
}


static int elenco_di(int sito, const char *chiave, struct ar_elenco **out) {
  struct ar_elenco nuovo, *e = elenco_tenuto(sito, chiave);
  int r;

  if (e != NULL) {
    *out = e;
    return 0;
  }
  memset(&nuovo, 0, sizeof(nuovo));
  nuovo.sito = sito;
  if (strlen(chiave) >= sizeof(nuovo.chiave)) {
    return -ENOENT;
  }
  strcpy(nuovo.chiave, chiave);
  if (sito == ARCHIVI_ZIM) {
    r = zim_elenco(chiave, &nuovo);
  } else if (sito == ARCHIVI_ARC) {
    r = arc_elenco(chiave, &nuovo);
  } else {
    r = c64com_elenco(chiave, &nuovo);
  }
  if (r < 0) {
    free(nuovo.v);
    return r;
  }
  e = posto_libero();
  *e = nuovo;
  e->eta = ++orologio;
  printf("[ARCHIVI] %s, la cartella %s: %d voci\n", nomi_siti[sito], chiave, e->n);
  *out = e;
  return 0;
}

int archivi_pronto(int sito) {
  struct ar_elenco *e;
  char chiave[AR_URL];

  if (sito < 1 || sito > 3) {
    sbaglio("Unknown volume");
    return -1;
  }
  if (sito == ARCHIVI_C64COM) {
    char *h;
    unsigned n;
    if (pagina(sito, C64COM_SITO, "/games/games.php", &h, &n) != 0) {
      return -1;
    }
    free(h);
    return 0;
  }
  radice_di(sito, chiave, sizeof(chiave));
  return elenco_di(sito, chiave, &e) == 0 ? 0 : -1;
}



struct ar_zvoce {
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

static int zip_voce(const unsigned char *z, unsigned fine, unsigned *p, struct ar_zvoce *v) {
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

static int zip_dati(const unsigned char *z, unsigned n, const struct ar_zvoce *v, char **dati, unsigned *dim) {
  unsigned inizio;
  char *out;

  *dati = NULL;
  *dim = 0;
  if (v->usize > ARCHIVI_MASSIMO) {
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
    tinfl_init(&ar_infl);
    st = tinfl_decompress(&ar_infl, z + inizio, &in_n, (mz_uint8 *)out, (mz_uint8 *)out, &out_n,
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

static int zip_cerca(const unsigned char *z, unsigned n, const char *nome, struct ar_zvoce *trovata) {
  struct ar_zvoce v;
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

static struct ar_cartella *cartella_nuova(int max) {
  struct ar_cartella *c = calloc(1, sizeof(*c));

  if (c == NULL) {
    return NULL;
  }
  if (max < 1) {
    max = 1;
  }
  c->nomi = malloc((size_t)max * AR_NOME);
  c->cartella = malloc((size_t)max);
  if (c->nomi == NULL || c->cartella == NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
    return NULL;
  }
  return c;
}

static void cartella_metti(struct ar_cartella *c, const char *nome, int cartella) {
  snprintf(c->nomi[c->n], AR_NOME, "%s", nome);
  c->cartella[c->n++] = (unsigned char)cartella;
}

void archivi_chiudi_cartella(void *cp) {
  struct ar_cartella *c = cp;

  if (c != NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
  }
}



static struct ar_cartella *zip_elenco(const unsigned char *z, unsigned n, const char *dentro, int *r) {
  struct ar_cartella *c;
  struct ar_zvoce v;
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
    char nome[AR_NOME];
    const char *resto;
    unsigned lr, lp;
    int cart, i, gia = 0;
    if (zip_voce(z, fine, &p, &v) < 0) {
      archivi_chiudi_cartella(c);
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
    if (lp == 0 || lp >= AR_NOME - 12) {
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
    archivi_chiudi_cartella(c);
    *r = -ENOENT;
    return NULL;
  }
  *r = 0;
  return c;
}

static int confronta_nomi(const void *a, const void *b) {
  int r = strcasecmp((const char *)a, (const char *)b);
  return r != 0 ? r : strcmp((const char *)a, (const char *)b);
}


static void cartella_ordina(struct ar_cartella *c) {
  int i;

  if (c->n < 2) {
    return;
  }
  for (i = 0; i < c->n; i++) {
    c->nomi[i][AR_NOME - 1] = (char)c->cartella[i];
  }
  qsort(c->nomi, (size_t)c->n, AR_NOME, confronta_nomi);
  for (i = 0; i < c->n; i++) {
    c->cartella[i] = (unsigned char)c->nomi[i][AR_NOME - 1];
    c->nomi[i][AR_NOME - 1] = '\0';
  }
}



struct ar_dove {
  int sito;
  unsigned char tipo;
  char href[AR_URL];
  char nome[AR_NOME];
  char dentro[AR_DENTRO];
};


static int parti_di(const char *percorso, int sito, char parti[AR_LIVELLI][AR_NOME]) {
  const char *p = percorso + strlen(prefissi[sito]);
  int n = 0;

  for (;;) {
    size_t l;
    while (*p == '/' || *p == '\\') {
      p++;
    }
    if (*p == '\0') {
      return n;
    }
    l = strcspn(p, "/\\");
    if (n >= AR_LIVELLI || l >= AR_NOME) {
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



static int trova(const char *percorso, struct ar_dove *d) {
  char parti[AR_LIVELLI][AR_NOME];
  int n, i;

  memset(d, 0, sizeof(*d));
  d->sito = archivi_di(percorso);
  if (d->sito == 0 || (n = parti_di(percorso, d->sito, parti)) < 0) {
    return -ENOENT;
  }
  d->tipo = T_CARTELLA;
  radice_di(d->sito, d->href, sizeof(d->href));
  snprintf(d->nome, sizeof(d->nome), "%s", prefissi[d->sito]);
  for (i = 0; i < n; i++) {
    struct ar_elenco *e;
    int j, r;
    if (d->tipo == T_ZIP) {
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
    if (d->tipo != T_CARTELLA) {
      return -ENOENT;
    }
    r = elenco_di(d->sito, d->href, &e);
    if (r < 0) {
      return r;
    }
    for (j = 0; j < e->n && strcmp(e->v[j].nome, parti[i]) != 0; j++) {
    }
    if (j == e->n) {
      for (j = 0; j < e->n && strcasecmp(e->v[j].nome, parti[i]) != 0; j++) {
      }
    }
    if (j == e->n) {
      sbaglio("Not on %s: %s", nomi_siti[d->sito], parti[i]);
      return -ENOENT;
    }
    d->tipo = e->v[j].tipo;
    snprintf(d->href, sizeof(d->href), "%s", e->v[j].href);
    snprintf(d->nome, sizeof(d->nome), "%s", e->v[j].nome);
  }
  return 0;
}


static int file_di(const struct ar_dove *d, const char **z, unsigned *n) {
  if (d->sito == ARCHIVI_ARC) {
    char url[AR_URL];
    int r;
    if (arc_url(d->href, url, sizeof(url)) != 0) {
      sbaglio("Name too long for Archive.org: %s", d->nome);
      return -ENOENT;
    }
    r = scarica(ARCHIVI_ARC, arc_server[0], url, 0, d->nome, z, n);
    if (r == -EIO && arc_server[1][0] != '\0') {
      printf("[ARCHIVI] archive.org: %s non risponde, si prova %s\n", arc_server[0], arc_server[1]);
      r = scarica(ARCHIVI_ARC, arc_server[1], url, 0, d->nome, z, n);
    }
    return r;
  }
  return scarica(d->sito, d->sito == ARCHIVI_ZIM ? ZIM_SITO : C64COM_SITO, d->href, d->tipo == T_GZ, d->nome, z, n);
}



int archivi_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione) {
  struct ar_dove d;
  const char *z;
  unsigned n;
  int r;

  *dati = NULL;
  *dimensione = 0;
  r = trova(percorso, &d);
  if (r < 0) {
    return r == -ENOMEM ? -ENOMEM : (r == -EIO ? -EIO : -ENOENT);
  }
  if (d.tipo == T_CARTELLA || (d.tipo == T_ZIP && d.dentro[0] == '\0')) {
    return -EISDIR;
  }
  r = file_di(&d, &z, &n);
  if (r < 0) {
    return r;
  }
  if (d.tipo == T_ZIP) {
    struct ar_zvoce v;
    r = zip_cerca((const unsigned char *)z, n, d.dentro, &v);
    if (r == 0) {
      r = zip_dati((const unsigned char *)z, n, &v, dati, dimensione);
    }
    if (r == -EIO) {
      sbaglio("Damaged file from %s: %s", nomi_siti[d.sito], d.nome);
    } else if (r == -EFBIG) {
      sbaglio("Too big from %s: %s", nomi_siti[d.sito], d.dentro);
    } else if (r == -ENOMEM) {
      sbaglio("Out of memory");
    } else if (r == -ENOENT) {
      sbaglio("Not in %s: %s", d.nome, d.dentro);
    }
    printf("[ARCHIVI] %s, %s: %s (%u byte)\n", d.nome, d.dentro, r == 0 ? "scompattato" : errore, *dimensione);
    return r;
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

int archivi_stat(const char *percorso, unsigned long long *dimensione, int *cartella) {
  struct ar_dove d;
  const char *z;
  unsigned n;
  int r;

  *dimensione = 0;
  *cartella = 0;
  r = trova(percorso, &d);
  if (r < 0) {
    return r;
  }
  if (d.tipo == T_CARTELLA || (d.tipo == T_ZIP && d.dentro[0] == '\0')) {
    *cartella = 1;
    return 0;
  }
  r = file_di(&d, &z, &n);
  if (r < 0) {
    return r;
  }
  if (d.tipo == T_ZIP) {
    struct ar_zvoce v;
    r = zip_cerca((const unsigned char *)z, n, d.dentro, &v);
    if (r == 0) {
      *dimensione = v.usize;
      return 0;
    }
    if (r == -ENOENT) {
      struct ar_cartella *c = zip_elenco((const unsigned char *)z, n, d.dentro, &r);
      if (c != NULL) {
        archivi_chiudi_cartella(c);
        *cartella = 1;
        return 0;
      }
    }
    return r;
  }
  *dimensione = n;
  return 0;
}



void *archivi_apri_cartella(const char *percorso) {
  struct ar_dove d;
  struct ar_cartella *c;
  struct ar_elenco *e;
  int i, r = trova(percorso, &d);

  if (r < 0) {
    errno = -r;
    return NULL;
  }
  if (d.tipo == T_FILE || d.tipo == T_GZ) {
    errno = ENOTDIR;
    return NULL;
  }
  if (d.tipo == T_ZIP) {
    const char *z;
    unsigned n;
    r = file_di(&d, &z, &n);
    if (r < 0) {
      errno = -r;
      return NULL;
    }
    c = zip_elenco((const unsigned char *)z, n, d.dentro, &r);
    if (c == NULL) {
      if (r == -EIO) {
        sbaglio("Damaged file from %s: %s", nomi_siti[d.sito], d.nome);
      }
      errno = -r;
      return NULL;
    }
    cartella_ordina(c);
    return c;
  }
  r = elenco_di(d.sito, d.href, &e);
  if (r < 0) {
    errno = -r;
    return NULL;
  }
  c = cartella_nuova(e->n);
  if (c == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  for (i = 0; i < e->n; i++) {
    cartella_metti(c, e->v[i].nome, e->v[i].tipo == T_CARTELLA || e->v[i].tipo == T_ZIP);
  }
  return c;
}

int archivi_leggi_cartella(void *cp, char *nome, int max, int *cartella) {
  struct ar_cartella *c = cp;

  if (c == NULL || c->i >= c->n) {
    return 0;
  }
  snprintf(nome, (size_t)max, "%s", c->nomi[c->i]);
  *cartella = c->cartella[c->i];
  c->i++;
  return 1;
}

void archivi_riavvolgi_cartella(void *cp) {
  if (cp != NULL) {
    ((struct ar_cartella *)cp)->i = 0;
  }
}
