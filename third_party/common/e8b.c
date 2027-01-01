




























#include "e8b.h"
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





#include <fatfs/ff.h>
#define E8B_CREA_CARTELLA(p) f_mkdir(p)


#ifndef E8B_SCHEDA
#define E8B_SCHEDA "SD:/edicola8bit"
#endif
#define E8B_CATALOGO E8B_SCHEDA "/sitemap-giochi.xml"
#define E8B_SITO "www.edicola8bit.com"








int circle_http_get(const char *host, const char *percorso, char *dati, unsigned *lunghezza);


#define E8B_NOME 100
#define E8B_COLLANE 600
#define E8B_GIOCHI 48000
#define E8B_TENUTI 8
#define E8B_LIVELLI 8
#define E8B_DENTRO 256
#define E8B_NUMERO_COMPLETO "(numero completo)"
#define E8B_URL 320

static const char *const console_sito[3] = {"c64", "c16", "vic20"};
static const char *const console_cartella[3] = {"C64", "C16", "VIC20"};


static const int console_mac[3] = {MAC_C64, MAC_PLUS4, MAC_VIC20};

static int console_di_mac(int m) {
  return m == MAC_C64 ? 0 : (m == MAC_PLUS4 ? 1 : (m == MAC_VIC20 ? 2 : -1));
}

static const char *const tipo_visto[3] = {".tap", ".prg", "_orig.prg"};
static const char *const tipo_sito[3] = {".tap.zip", ".prg", "_orig.prg"};

struct e8b_collana {
  char nome[E8B_NOME];
  int console;
};

struct e8b_gioco {
  unsigned short collana;
  unsigned short numero;
  unsigned codice;
};

static struct e8b_collana *collane;
static int n_collane;
static struct e8b_gioco *giochi;
static int n_giochi;
static char *nomi;
static unsigned nomi_n, nomi_max;
static char errore[160];

struct e8b_tenuto {
  char url[E8B_URL];
  char *dati;
  unsigned n;
  int stato;
};
static struct e8b_tenuto tenuti[E8B_TENUTI];
static unsigned tenuti_prossimo;

struct e8b_cartella {
  int n;
  int i;
  char (*nomi)[E8B_NOME];
  unsigned char *cartella;
};


struct e8b_dove {
  int livello;
  int filtro;
  int console;
  int collana;
  unsigned numero;
  int gioco;
  int tipo;
  int completo;
  char dentro[E8B_DENTRO];
  int ricerca;
};

static tinfl_decompressor e8b_infl;

static void sbaglio(const char *fmt, ...) {
  va_list a;
  va_start(a, fmt);
  vsnprintf(errore, sizeof(errore), fmt, a);
  va_end(a);
}

const char *e8b_errore(void) {
  return errore;
}

int e8b_giochi(void) {
  return n_giochi;
}



static void ricerche_via(void);

static void catalogo_via(void) {
  ricerche_via();
  free(collane);
  free(giochi);
  free(nomi);
  collane = NULL;
  giochi = NULL;
  nomi = NULL;
  n_collane = 0;
  n_giochi = 0;
  nomi_n = 0;
  nomi_max = 0;
}


static int campo(const char *loc, const char *chiave, char *out, size_t max) {
  const char *p = strstr(loc, chiave);
  size_t i = 0;

  if (p == NULL) {
    return 0;
  }
  p += strlen(chiave);
  while (*p != '\0' && *p != '&' && *p != '<') {
    if (i + 1 >= max) {
      return 0;
    }
    out[i++] = *p++;
  }
  out[i] = '\0';
  return 1;
}


static int nome_valido(const char *s) {
  size_t l = strlen(s);

  if (l == 0 || l > E8B_NOME - 12 || s[0] == '.') {
    return 0;
  }
  for (; *s != '\0'; s++) {
    if ((unsigned char)*s < 32 || strchr("/\\:*?\"<>|", *s) != NULL) {
      return 0;
    }
  }
  return 1;
}

static int console_di(const char *s) {
  int c;

  for (c = 0; c < 3; c++) {
    if (strcmp(s, console_sito[c]) == 0) {
      return c;
    }
  }
  return -1;
}

static int collana_di(const char *nome, int console) {
  static int ultima = -1;
  int i;

  if (ultima >= 0 && ultima < n_collane && collane[ultima].console == console && strcmp(collane[ultima].nome, nome) == 0) {
    return ultima;
  }
  for (i = 0; i < n_collane; i++) {
    if (collane[i].console == console && strcmp(collane[i].nome, nome) == 0) {
      return ultima = i;
    }
  }
  if (n_collane >= E8B_COLLANE) {
    return -1;
  }
  snprintf(collane[n_collane].nome, E8B_NOME, "%s", nome);
  collane[n_collane].console = console;
  return ultima = n_collane++;
}

static int nome_aggiungi(const char *s, unsigned *dove) {
  size_t l = strlen(s) + 1;

  if (nomi_n + l > nomi_max) {
    unsigned nuovo = nomi_max != 0 ? nomi_max * 2 : 262144u;
    char *p;
    while (nuovo < nomi_n + l) {
      nuovo *= 2;
    }
    p = realloc(nomi, nuovo);
    if (p == NULL) {
      return -1;
    }
    nomi = p;
    nomi_max = nuovo;
  }
  memcpy(nomi + nomi_n, s, l);
  *dove = nomi_n;
  nomi_n += (unsigned)l;
  return 0;
}


static int catalogo_da(char *buf) {
  char *p = buf;

  catalogo_via();
  collane = calloc(E8B_COLLANE, sizeof(*collane));
  giochi = malloc(E8B_GIOCHI * sizeof(*giochi));
  if (collane == NULL || giochi == NULL) {
    catalogo_via();
    return -1;
  }
  while ((p = strstr(p, "<loc>")) != NULL) {
    char *fine = strstr(p, "</loc>");
    char col[E8B_NOME], con[16], cod[E8B_NOME], num[16];
    char *resto;
    long id;
    int c, k;
    unsigned dove;

    if (fine == NULL) {
      break;
    }
    *fine = '\0';
    if (strstr(p, "/gioco?") != NULL && campo(p, "collana=", col, sizeof(col)) && campo(p, "console=", con, sizeof(con)) &&
        campo(p, "codice=", cod, sizeof(cod)) && campo(p, "id_rivista=", num, sizeof(num)) && nome_valido(col) &&
        nome_valido(cod) && (c = console_di(con)) >= 0 && n_giochi < E8B_GIOCHI) {
      id = strtol(num, &resto, 10);
      if (*resto == '\0' && id > 0 && id < 65536 && (k = collana_di(col, c)) >= 0 && nome_aggiungi(cod, &dove) == 0) {
        giochi[n_giochi].collana = (unsigned short)k;
        giochi[n_giochi].numero = (unsigned short)id;
        giochi[n_giochi].codice = dove;
        n_giochi++;
      }
    }
    *fine = '<';
    p = fine + 6;
  }
  return n_giochi;
}



static int trasporto(const char *url, char *buf, unsigned *len) {















































  return circle_http_get(E8B_SITO, url, buf, len);

}

static void errore_di(int st, const char *url) {
  if (st == -1) {
    sbaglio("No network: the Pi must be on the Internet");
  } else if (st == -2) {
    sbaglio("%s not found (DNS)", E8B_SITO);
  } else if (st == -ENOMEM) {
    sbaglio("Out of memory");
  } else if (st < 0 || st == 408 || (st >= 550 && st != 553)) {
    sbaglio("No answer from %s (%d)", E8B_SITO, st);
  } else if (st == 553) {
    sbaglio("File too big (32 MB): %s", url);
  } else if (st == 404) {
    sbaglio("Not on the site: %s", url);
  } else {
    sbaglio("The site answered %d: %s", st, url);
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
    if (st != 553 || max >= E8B_MASSIMO) {
      return st;
    }
    max = E8B_MASSIMO;
  }
  return 553;
}


static int scarica(const char *url, const char **dati, unsigned *n) {
  struct e8b_tenuto *t = NULL;
  char *b = NULL;
  unsigned l = 0;
  int i, st;

  for (i = 0; i < E8B_TENUTI; i++) {
    if (tenuti[i].stato != 0 && strcmp(tenuti[i].url, url) == 0) {
      t = &tenuti[i];
    }
  }
  if (t == NULL) {
    st = http_get(url, &b, &l, 2u * 1024u * 1024u);

    if (st == 301 || st == 302 || st == 410) {
      st = 404;
    }
    if (st != 200 && st != 404) {
      errore_di(st, url);
      printf("[E8B] %s: %s\n", url, errore);
      return st == 0 ? -EIO : st;
    }
    t = &tenuti[tenuti_prossimo++ % E8B_TENUTI];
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

struct e8b_voce {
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


static int zip_voce(const unsigned char *z, unsigned fine, unsigned *p, struct e8b_voce *v) {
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


static int zip_dati(const unsigned char *z, unsigned n, const struct e8b_voce *v, char **dati, unsigned *dim) {
  unsigned inizio;
  char *out;

  *dati = NULL;
  *dim = 0;
  if (v->usize > E8B_MASSIMO) {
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
    tinfl_init(&e8b_infl);
    st = tinfl_decompress(&e8b_infl, z + inizio, &in_n, (mz_uint8 *)out, (mz_uint8 *)out, &out_n,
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


static int scompatta(const unsigned char *z, unsigned n, char **dati, unsigned *dim) {
  struct e8b_voce v, scelta;
  unsigned p, voci, fine, k;
  int trovata = 0, scelta_tap = 0;

  *dati = NULL;
  *dim = 0;
  if (zip_inizio(z, n, &p, &voci, &fine) < 0) {
    return -EIO;
  }
  for (k = 0; k < voci; k++) {
    if (zip_voce(z, fine, &p, &v) < 0) {
      return -EIO;
    }
    if (v.nl > 0 && v.nome[v.nl - 1] != '/') {
      int tap = v.nl > 4 && strncasecmp(v.nome + v.nl - 4, ".tap", 4) == 0;
      if (!trovata || (tap && !scelta_tap)) {
        scelta = v;
        trovata = 1;
        scelta_tap = tap;
      }
    }
  }
  if (!trovata) {
    return -EIO;
  }
  return zip_dati(z, n, &scelta, dati, dim);
}


static int zip_cerca(const unsigned char *z, unsigned n, const char *nome, struct e8b_voce *trovata) {
  struct e8b_voce v;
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



static struct e8b_cartella *cartella_nuova(int max);
static void cartella_metti(struct e8b_cartella *c, const char *nome, int cartella);
void e8b_chiudi_cartella(void *cp);

static struct e8b_cartella *zip_elenco(const unsigned char *z, unsigned n, const char *dentro, int *r) {
  struct e8b_cartella *c;
  struct e8b_voce v;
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
    char nome[E8B_NOME];
    const char *resto;
    unsigned lr, lp;
    int cart, i, gia = 0;
    if (zip_voce(z, fine, &p, &v) < 0) {
      e8b_chiudi_cartella(c);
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
    if (lp >= E8B_NOME) {
      continue;
    }
    memcpy(nome, resto, lp);
    nome[lp] = '\0';
    if (!nome_valido(nome)) {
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
    e8b_chiudi_cartella(c);
    *r = -ENOENT;
    return NULL;
  }
  *r = 0;
  return c;
}



static int scheda_leggi(const char *percorso, char **dati, unsigned *n) {
  FILE *f = fopen(percorso, "rb");
  long l;
  char *b;

  *dati = NULL;
  *n = 0;
  if (f == NULL) {
    return -1;
  }
  fseek(f, 0, SEEK_END);
  l = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (l <= 0 || (unsigned long)l > E8B_MASSIMO) {
    fclose(f);
    return -1;
  }
  b = malloc((size_t)l + 1);
  if (b == NULL) {
    fclose(f);
    return -1;
  }
  if (fread(b, 1, (size_t)l, f) != (size_t)l) {
    free(b);
    fclose(f);
    return -1;
  }
  fclose(f);
  b[l] = '\0';
  *dati = b;
  *n = (unsigned)l;
  return 0;
}

static void scheda_scrivi(const char *percorso, const char *dati, unsigned n) {
  FILE *f;
  int ok;

  E8B_CREA_CARTELLA(E8B_SCHEDA);
  f = fopen(percorso, "wb");
  if (f == NULL) {
    printf("[E8B] %s non si scrive: il catalogo si riscarichera'\n", percorso);
    return;
  }
  ok = fwrite(dati, 1, n, f) == n;
  if (fclose(f) != 0) {
    ok = 0;
  }
  if (!ok) {
    printf("[E8B] %s scritto male: si cancella\n", percorso);
    remove(percorso);
  }
}


int e8b_pronto(void) {
  char *b = NULL;
  unsigned n = 0;
  int st;

  if (n_giochi > 0) {
    return 0;
  }
  errore[0] = '\0';
  if (scheda_leggi(E8B_CATALOGO, &b, &n) == 0) {
    int g = catalogo_da(b);
    free(b);
    if (g > 0) {
      printf("[E8B] catalogo dalla scheda (%s): %d giochi, %d collane\n", E8B_CATALOGO, g, n_collane);
      return 0;
    }
  }
  st = http_get("/sitemap-giochi.xml", &b, &n, 12u * 1024u * 1024u);
  if (st != 200) {
    errore_di(st, "/sitemap-giochi.xml");
    printf("[E8B] catalogo: %s\n", errore);
    return -1;
  }
  if (catalogo_da(b) <= 0) {
    free(b);
    catalogo_via();
    sbaglio("The catalog of the site was not understood");
    printf("[E8B] catalogo: %u byte senza giochi di C64, C16 o VIC-20\n", n);
    return -1;
  }
  scheda_scrivi(E8B_CATALOGO, b, n);
  free(b);
  printf("[E8B] catalogo scaricato: %u byte, %d giochi, %d collane, nella scheda in %s\n", n, n_giochi, n_collane, E8B_CATALOGO);
  return 0;
}














#define E8B_RISULTATI "Results - "
#define E8B_CERCATE 8
#define E8B_TROVATI 300
#define QUANTE_CONSOLE ((int)(sizeof(console_cartella) / sizeof(console_cartella[0])))
static int per_console[sizeof(console_cartella) / sizeof(console_cartella[0])];
#define E8B_TROVATO_NOME (E8B_NOME - 13)

struct e8b_trovato {
  char nome[E8B_NOME];
  unsigned short collana;
  unsigned short numero;
};

struct e8b_ricerca {
  char cartella[E8B_NOME];
  int n;
  struct e8b_trovato *voci;
};

static struct e8b_ricerca cercate[E8B_CERCATE];
static int n_cercate;

static void ricerche_via(void) {
  int i;

  for (i = 0; i < n_cercate; i++) {
    free(cercate[i].voci);
  }
  memset(cercate, 0, sizeof(cercate));
  n_cercate = 0;
}

static struct e8b_ricerca *ricerca_di(const char *cartella) {
  int i;

  for (i = 0; i < n_cercate; i++) {
    if (strcasecmp(cercate[i].cartella, cartella) == 0) {
      return &cercate[i];
    }
  }
  return NULL;
}


static int parole_trovate(const char *testo, const char *cerco) {
  const char *p = cerco;

  for (;;) {
    const char *t;
    size_t l;
    int trovata = 0;

    while (*p == ' ') {
      p++;
    }
    if (*p == '\0') {
      return 1;
    }
    l = strcspn(p, " ");
    for (t = testo; *t != '\0' && !trovata; t++) {
      trovata = (t == testo || strchr("_-., ()[]", t[-1]) != NULL) && strncasecmp(t, p, l) == 0;
    }
    if (!trovata) {
      return 0;
    }
    p += l;
  }
}

int e8b_cerca(const char *termine, char *cartella, int max) {
  char cerco[48];
  char nome[E8B_NOME];
  struct e8b_ricerca *r;
  struct e8b_trovato *v;
  size_t a, b;
  int i, k, n = 0;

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
  if (e8b_pronto() != 0) {
    return -1;
  }
  snprintf(nome, sizeof(nome), "%s%s", E8B_RISULTATI, cerco);
  if ((r = ricerca_di(nome)) != NULL) {
    snprintf(cartella, (size_t)max, "%s", r->cartella);
    return 0;
  }


  memset(per_console, 0, sizeof(per_console));
  v = calloc(E8B_TROVATI * QUANTE_CONSOLE, sizeof(*v));
  if (v == NULL) {
    sbaglio("Out of memory");
    return -1;
  }
  for (i = 0; i < n_giochi; i++) {
    const char *cod = nomi + giochi[i].codice;
    if (!parole_trovate(cod, cerco)) {
      continue;
    }
    for (k = 0; k < n && (v[k].collana != giochi[i].collana || v[k].numero != giochi[i].numero); k++) {
    }
    if (k == n) {
      char lungo[3 * E8B_NOME];
      size_t l;
      if (per_console[collane[giochi[i].collana].console] >= E8B_TROVATI) {
        continue;
      }
      per_console[collane[giochi[i].collana].console]++;
      v[n].collana = giochi[i].collana;
      v[n].numero = giochi[i].numero;
      snprintf(lungo, sizeof(lungo), "%s %03u %s - %s", collane[giochi[i].collana].nome, (unsigned)giochi[i].numero,
               console_cartella[collane[giochi[i].collana].console], cod);
      l = strlen(lungo);
      if (l > E8B_TROVATO_NOME) {
        l = E8B_TROVATO_NOME;
      }
      memcpy(v[n].nome, lungo, l);
      v[n].nome[l] = '\0';
      n++;
    } else {
      a = strlen(v[k].nome);
      if (a + 2 + strlen(cod) <= E8B_TROVATO_NOME) {
        snprintf(v[k].nome + a, E8B_NOME - a, ", %s", cod);
      }
    }
  }
  if (n == 0) {
    free(v);
    sbaglio("Nothing found for '%s'", cerco);
    return -1;
  }
  if (n_cercate == E8B_CERCATE) {
    free(cercate[0].voci);
    memmove(&cercate[0], &cercate[1], (E8B_CERCATE - 1) * sizeof(cercate[0]));
    n_cercate--;
  }
  r = &cercate[n_cercate++];
  snprintf(r->cartella, sizeof(r->cartella), "%s", nome);
  r->n = n;
  r->voci = v;
  snprintf(cartella, (size_t)max, "%s", r->cartella);
  printf("[E8B] cercato '%s': %d numeri in '%s'\n", cerco, n, r->cartella);
  return 0;
}

static int parti_di(const char *percorso, char parti[E8B_LIVELLI][E8B_NOME]) {
  const char *p = percorso;
  int n = 0;

  if (strncasecmp(p, "E8B:", 4) == 0) {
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
    if (n >= E8B_LIVELLI || l >= E8B_NOME) {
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

static int trova(const char *percorso, struct e8b_dove *d) {
  char parti[E8B_LIVELLI][E8B_NOME];
  int n, i;

  memset(d, 0, sizeof(*d));
  d->console = d->collana = d->gioco = d->tipo = -1;
  d->filtro = -1;
  if (percorso == NULL || (n = parti_di(percorso, parti)) < 0) {
    return -ENOENT;
  }
  if (e8b_pronto() != 0) {
    return -EIO;
  }



  d->ricerca = -1;


  if (n >= 1) {
    int c = console_di_mac(mac_di(parti[0]));
    if (c >= 0) {
      snprintf(parti[0], E8B_NOME, "%s", console_cartella[c]);
      if (n >= 2 && (strcmp(parti[1], E8B_VOCE_CERCA) == 0 || strncmp(parti[1], E8B_RISULTATI, strlen(E8B_RISULTATI)) == 0)) {
        d->filtro = c;
        memmove(parti[0], parti[1], (size_t)(n - 1) * sizeof(parti[0]));
        n--;
      }
    }
  }
  if (n == 1 && strcmp(parti[0], E8B_VOCE_CERCA) == 0) {
    d->livello = 1;
    d->ricerca = -2;
    return 0;
  }
  if (n >= 1 && strncmp(parti[0], E8B_RISULTATI, strlen(E8B_RISULTATI)) == 0) {
    const struct e8b_ricerca *s = ricerca_di(parti[0]);
    if (s == NULL) {


      char rifatta[E8B_NOME];
      if (e8b_cerca(parti[0] + strlen(E8B_RISULTATI), rifatta, sizeof(rifatta)) != 0 ||
          (s = ricerca_di(parti[0])) == NULL) {
        return -ENOENT;
      }
    }
    if (n == 1) {
      d->livello = 1;
      d->ricerca = (int)(s - cercate);
      return 0;
    }
    for (i = 0; i < s->n && strcmp(s->voci[i].nome, parti[1]) != 0; i++) {
    }
    if (i == s->n || n + 1 > E8B_LIVELLI) {
      return -ENOENT;
    }
    memmove(parti[3], parti[2], (size_t)(n - 2) * sizeof(parti[0]));
    snprintf(parti[0], E8B_NOME, "%s", console_cartella[collane[s->voci[i].collana].console]);
    snprintf(parti[1], E8B_NOME, "%s", collane[s->voci[i].collana].nome);
    snprintf(parti[2], E8B_NOME, "%03u", (unsigned)s->voci[i].numero);
    n++;
  }
  d->livello = n;
  if (n >= 1) {
    for (i = 0; i < 3; i++) {
      if (strcasecmp(parti[0], console_cartella[i]) == 0) {
        d->console = i;
      }
    }
    if (d->console < 0) {
      return -ENOENT;
    }
  }


  if (n >= 2) {
    int simile = -1;
    for (i = 0; i < n_collane; i++) {
      if (collane[i].console != d->console) {
        continue;
      }
      if (strcmp(collane[i].nome, parti[1]) == 0) {
        break;
      }
      if (simile < 0 && strcasecmp(collane[i].nome, parti[1]) == 0) {
        simile = i;
      }
    }
    d->collana = i < n_collane ? i : simile;
    if (d->collana < 0) {
      return -ENOENT;
    }
  }
  if (n >= 3) {
    char *resto;
    unsigned long v = strtoul(parti[2], &resto, 10);
    int trovato = -1, simile = -1;
    if (*resto != '\0' || v == 0 || v > 65535) {
      return -ENOENT;
    }
    d->numero = (unsigned)v;

    if (n >= 4 && strcasecmp(parti[3], E8B_NUMERO_COMPLETO) == 0) {
      size_t k = 0;
      for (i = 0; i < n_giochi && (giochi[i].collana != d->collana || giochi[i].numero != d->numero); i++) {
      }
      if (i == n_giochi) {
        return -ENOENT;
      }
      d->completo = 1;
      d->dentro[0] = '\0';
      for (i = 4; i < n; i++) {
        int w = snprintf(d->dentro + k, sizeof(d->dentro) - k, "%s%s", k > 0 ? "/" : "", parti[i]);
        if (w < 0 || (size_t)w >= sizeof(d->dentro) - k) {
          return -ENOENT;
        }
        k += (size_t)w;
      }
      return 0;
    }
    for (i = 0; i < n_giochi && trovato < 0; i++) {
      if (giochi[i].collana != d->collana || giochi[i].numero != d->numero) {
        continue;
      }
      if (n == 3 || strcmp(nomi + giochi[i].codice, parti[3]) == 0) {
        trovato = i;
      } else if (simile < 0 && strcasecmp(nomi + giochi[i].codice, parti[3]) == 0) {
        simile = i;
      }
    }
    if (trovato < 0) {
      trovato = simile;
    }
    if (trovato < 0) {
      return -ENOENT;
    }
    if (n >= 4) {
      d->gioco = trovato;
    }
  }
  if (n > 5) {
    return -ENOENT;
  }
  if (n == 5) {
    const char *cod = nomi + giochi[d->gioco].codice;
    size_t l = strlen(cod);
    for (i = 0; i < 3; i++) {
      if (strncasecmp(parti[4], cod, l) == 0 && strcasecmp(parti[4] + l, tipo_visto[i]) == 0) {
        d->tipo = i;
      }
    }
    if (d->tipo < 0) {
      return -ENOENT;
    }
  }
  return 0;
}

static void url_completo(const struct e8b_dove *d, char *url, size_t max) {
  snprintf(url, max, "/media/%s/%s/program/tap_%u.zip", collane[d->collana].nome, console_sito[d->console], d->numero);
}


static int zip_completo(const struct e8b_dove *d, const unsigned char **z, unsigned *n) {
  char url[E8B_URL];
  const char *dati;
  int st;

  url_completo(d, url, sizeof(url));
  st = scarica(url, &dati, n);
  *z = (const unsigned char *)dati;
  return st;
}

static void url_di(const struct e8b_dove *d, int tipo, char *url, size_t max) {
  snprintf(url, max, "/media/%s/%s/program/%s%s", collane[d->collana].nome, console_sito[d->console],
           nomi + giochi[d->gioco].codice, tipo_sito[tipo]);
}



int e8b_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione) {
  struct e8b_dove d;
  const char *z;
  unsigned n;
  char url[E8B_URL];
  int r, st;

  *dati = NULL;
  *dimensione = 0;
  r = trova(percorso, &d);
  if (r < 0) {
    return r == -EIO ? -EIO : -ENOENT;
  }
  if (d.completo) {
    const unsigned char *zz;
    struct e8b_voce v;
    unsigned nz;
    if (d.dentro[0] == '\0') {
      return -ENOENT;
    }
    st = zip_completo(&d, &zz, &nz);
    if (st == 404) {
      return -ENOENT;
    }
    if (st != 200) {
      return -EIO;
    }
    url_completo(&d, url, sizeof(url));
    r = zip_cerca(zz, nz, d.dentro, &v);
    if (r == 0) {
      r = zip_dati(zz, nz, &v, dati, dimensione);
    }
    if (r == -EIO) {
      sbaglio("Damaged file on the site: %s", url);
    } else if (r == -EFBIG) {
      sbaglio("File too big (32 MB): %s", d.dentro);
    } else if (r == -ENOMEM) {
      sbaglio("Out of memory");
    }
    printf("[E8B] %s, %s: %s (%u byte)\n", url, d.dentro, r == 0 ? "scompattato" : (r == -ENOENT ? "non c'e'" : errore), *dimensione);
    return r;
  }
  if (d.livello != 5) {
    return -ENOENT;
  }
  url_di(&d, d.tipo, url, sizeof(url));
  st = scarica(url, &z, &n);
  if (st == 404) {
    errore_di(404, url);
    return -ENOENT;
  }
  if (st != 200) {
    return -EIO;
  }
  if (d.tipo == 0) {
    r = scompatta((const unsigned char *)z, n, dati, dimensione);
    if (r == -EIO) {
      sbaglio("Damaged file on the site: %s", url);
    } else if (r == -EFBIG) {
      sbaglio("File too big (32 MB): %s", url);
    } else if (r == -ENOMEM) {
      sbaglio("Out of memory");
    }
    printf("[E8B] %s: %s (%u byte)\n", url, r == 0 ? "scompattato" : errore, *dimensione);
    return r;
  }
  if (n > E8B_MASSIMO) {
    sbaglio("File too big (32 MB): %s", url);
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

int e8b_stat(const char *percorso, unsigned long long *dimensione, int *cartella) {
  struct e8b_dove d;
  char *dati;
  unsigned n;
  int r;

  *dimensione = 0;
  *cartella = 0;
  r = trova(percorso, &d);
  if (r < 0) {
    return r;
  }
  if (d.completo && d.dentro[0] != '\0') {
    const unsigned char *zz;
    struct e8b_voce v;
    unsigned nz;
    int st = zip_completo(&d, &zz, &nz);
    if (st == 404) {
      return -ENOENT;
    }
    if (st != 200) {
      return -EIO;
    }
    r = zip_cerca(zz, nz, d.dentro, &v);
    if (r == 0) {
      *dimensione = v.usize;
      return 0;
    }
    if (r == -ENOENT) {
      struct e8b_cartella *c = zip_elenco(zz, nz, d.dentro, &r);
      if (c != NULL) {
        e8b_chiudi_cartella(c);
        *cartella = 1;
        return 0;
      }
    }
    return r;
  }
  if (d.livello <= 4 || d.completo) {
    *cartella = 1;
    return 0;
  }

  r = e8b_leggi_tutto(percorso, &dati, &n);
  if (r < 0) {
    return r;
  }
  free(dati);
  *dimensione = n;
  return 0;
}




static int confronta(const void *a, const void *b) {
  int r = strcasecmp((const char *)a, (const char *)b);
  return r != 0 ? r : strcmp((const char *)a, (const char *)b);
}

static struct e8b_cartella *cartella_nuova(int max) {
  struct e8b_cartella *c = calloc(1, sizeof(*c));

  if (c == NULL) {
    return NULL;
  }
  if (max < 1) {
    max = 1;
  }
  c->nomi = malloc((size_t)max * E8B_NOME);
  c->cartella = malloc((size_t)max);
  if (c->nomi == NULL || c->cartella == NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
    return NULL;
  }
  return c;
}

static void cartella_metti(struct e8b_cartella *c, const char *nome, int cartella) {
  snprintf(c->nomi[c->n], E8B_NOME, "%s", nome);
  c->cartella[c->n++] = (unsigned char)cartella;
}




static void cartella_ordina(struct e8b_cartella *c) {
  int i, j;

  if (c->n < 2) {
    return;
  }
  for (i = 0; i < c->n; i++) {
    c->nomi[i][E8B_NOME - 1] = (char)c->cartella[i];
  }
  qsort(c->nomi, (size_t)c->n, E8B_NOME, confronta);
  for (i = 0; i < c->n; i++) {
    c->cartella[i] = (unsigned char)c->nomi[i][E8B_NOME - 1];
    c->nomi[i][E8B_NOME - 1] = '\0';
  }
  for (i = 1, j = 1; i < c->n; i++) {
    if (strcmp(c->nomi[i], c->nomi[j - 1]) != 0) {
      if (i != j) {
        memcpy(c->nomi[j], c->nomi[i], E8B_NOME);
      }
      j++;
    }
  }
  c->n = j;
}

void e8b_chiudi_cartella(void *cp) {
  struct e8b_cartella *c = cp;

  if (c != NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
  }
}

void *e8b_apri_cartella(const char *percorso) {
  struct e8b_dove d;
  struct e8b_cartella *c = NULL;
  char nome[E8B_NOME];
  int i, quanti = 0;
  int r = trova(percorso, &d);

  if (r < 0 || (d.livello > 4 && !d.completo)) {
    errno = r < 0 ? -r : ENOTDIR;
    return NULL;
  }

  if (d.ricerca == -2) {
    return cartella_nuova(1);
  }
  if (d.ricerca >= 0) {
    const struct e8b_ricerca *s = &cercate[d.ricerca];
    c = cartella_nuova(s->n);
    for (i = 0; c != NULL && i < s->n; i++) {
      if (d.filtro < 0 || collane[s->voci[i].collana].console == d.filtro) {
        cartella_metti(c, s->voci[i].nome, 1);
      }
    }
    if (c == NULL) {
      errno = ENOMEM;
      return NULL;
    }
    cartella_ordina(c);
    return c;
  }
  if (d.completo) {
    const unsigned char *zz;
    unsigned nz;
    int st = zip_completo(&d, &zz, &nz);
    if (st == 404 && d.dentro[0] == '\0') {
      c = cartella_nuova(1);
    } else if (st == 404) {
      errno = ENOENT;
      return NULL;
    } else if (st != 200) {
      errno = EIO;
      return NULL;
    } else {
      c = zip_elenco(zz, nz, d.dentro, &r);
      if (c == NULL) {
        errno = -r;
        return NULL;
      }
    }
    if (c == NULL) {
      errno = ENOMEM;
      return NULL;
    }
    cartella_ordina(c);
    return c;
  }
  switch (d.livello) {
  case 0:
    c = cartella_nuova(3 + 1 + E8B_CERCATE);
    {
      unsigned quali = 0;
      int ordine[MAC_N], q, k;
      for (i = 0; i < 3; i++) {
        for (k = 0; k < n_collane && collane[k].console != i; k++) {
        }
        if (k < n_collane) {
          quali |= 1u << console_mac[i];
        }
      }
      q = mac_ordine(quali, ordine);
      if (!mac_attive()) {
        for (q = 0, i = 0; i < 3; i++) {
          if (quali & (1u << console_mac[i])) {
            ordine[q++] = console_mac[i];
          }
        }
      }
      for (i = 0; c != NULL && i < q; i++) {
        cartella_metti(c, mac_attive() ? mac_cartella(ordine[i]) : console_cartella[console_di_mac(ordine[i])], 1);
      }
    }

    if (c != NULL && n_giochi > 0 && !mac_attive()) {
      cartella_metti(c, E8B_VOCE_CERCA, 1);
      for (i = 0; i < n_cercate; i++) {
        cartella_metti(c, cercate[i].cartella, 1);
      }
    }
    break;
  case 1:
    c = cartella_nuova(n_collane + 1 + E8B_CERCATE);
    for (i = 0; c != NULL && i < n_collane; i++) {
      if (collane[i].console == d.console) {
        cartella_metti(c, collane[i].nome, 1);
      }
    }
    if (c != NULL && mac_attive() && n_giochi > 0) {
      cartella_ordina(c);
      cartella_metti(c, E8B_VOCE_CERCA, 1);
      for (i = 0; i < n_cercate; i++) {
        int k;
        for (k = 0; k < cercate[i].n && collane[cercate[i].voci[k].collana].console != d.console; k++) {
        }
        if (k < cercate[i].n) {
          cartella_metti(c, cercate[i].cartella, 1);
        }
      }
      return c;
    }
    break;
  case 2:
  case 3:
    for (i = 0; i < n_giochi; i++) {
      quanti += giochi[i].collana == d.collana && (d.livello == 2 || giochi[i].numero == d.numero);
    }
    c = cartella_nuova(quanti + 1);
    if (c != NULL && d.livello == 3) {
      cartella_metti(c, E8B_NUMERO_COMPLETO, 1);
    }
    for (i = 0; c != NULL && i < n_giochi; i++) {
      if (giochi[i].collana != d.collana) {
        continue;
      }
      if (d.livello == 2) {
        snprintf(nome, sizeof(nome), "%03u", (unsigned)giochi[i].numero);
        cartella_metti(c, nome, 1);
      } else if (giochi[i].numero == d.numero) {
        cartella_metti(c, nomi + giochi[i].codice, 1);
      }
    }
    break;
  default: {

    const char *cod = nomi + giochi[d.gioco].codice;
    c = cartella_nuova(3);
    for (i = 0; c != NULL && i < 3; i++) {
      char url[E8B_URL];
      const char *z;
      unsigned n;
      int st;
      url_di(&d, i, url, sizeof(url));
      st = scarica(url, &z, &n);
      if (st == 200) {
        snprintf(nome, sizeof(nome), "%s%s", cod, tipo_visto[i]);
        cartella_metti(c, nome, 0);
      } else if (st != 404) {

        e8b_chiudi_cartella(c);
        errno = EIO;
        return NULL;
      }
    }
    break;
  }
  }
  if (c == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  if (d.livello >= 1 && d.livello <= 3) {
    cartella_ordina(c);
  }
  return c;
}

int e8b_leggi_cartella(void *cp, char *nome, int max, int *cartella) {
  struct e8b_cartella *c = cp;

  if (c == NULL || c->i >= c->n) {
    return 0;
  }
  snprintf(nome, (size_t)max, "%s", c->nomi[c->i]);
  *cartella = c->cartella[c->i];
  c->i++;
  return 1;
}

void e8b_riavvolgi_cartella(void *cp) {
  if (cp != NULL) {
    ((struct e8b_cartella *)cp)->i = 0;
  }
}


int e8b_cerca_in(const char *dove, const char *termine, char *cartella, int max) {
  char parti[E8B_LIVELLI][E8B_NOME], nome[E8B_NOME];
  const struct e8b_ricerca *s;
  int n, c = -1, k;

  if (dove != NULL && (n = parti_di(dove, parti)) > 0) {
    c = console_di_mac(mac_di(parti[0]));
  }
  if (e8b_cerca(termine, nome, sizeof(nome)) != 0) {
    return -1;
  }
  if (c < 0 || !mac_attive()) {
    snprintf(cartella, (size_t)max, "%s", nome);
    return 0;
  }
  s = ricerca_di(nome);
  for (k = 0; s != NULL && k < s->n && collane[s->voci[k].collana].console != c; k++) {
  }
  if (s == NULL || k == s->n) {
    sbaglio("Nothing found for '%s' on %s", nome + strlen(E8B_RISULTATI), mac_cartella(console_mac[c]));
    return -1;
  }
  snprintf(cartella, (size_t)max, "%s/%s", mac_cartella(console_mac[c]), nome);
  return 0;
}
