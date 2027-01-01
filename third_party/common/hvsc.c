









#include "hvsc.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>







#define HVSC_SITO "www.hvsc.de"
#define HVSC_RADICE "/download/C64Music"
#define HVSC_ELENCO "/DOCUMENTS/Songlengths.md5"









int circle_https_get(const char *host, const char *percorso, char *dati, unsigned *lunghezza);


int circle_https_ce(void);



int hvsc_disponibile(void) {



  return circle_https_ce();

}

#define HVSC_ELENCO_MAX (12u * 1024u * 1024u)
#define HVSC_NOME 128
#define HVSC_PERCORSO 300
#define HVSC_TENUTI 8

static char errore[256];
static char *elenco;
static unsigned elenco_n;
static char **percorsi;
static int n_percorsi;

struct hvsc_tenuto {
  char percorso[HVSC_PERCORSO];
  char *dati;
  unsigned n;
};
static struct hvsc_tenuto tenuti[HVSC_TENUTI];
static int prossimo_tenuto;

struct hvsc_cartella {
  char (*nomi)[HVSC_NOME];
  unsigned char *cartella;
  int n, max, i;
};

static void sbaglio(const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  vsnprintf(errore, sizeof(errore), fmt, ap);
  va_end(ap);
}

const char *hvsc_errore(void) {
  return errore;
}

int hvsc_quanti(void) {
  return n_percorsi;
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

static int trasporto(const char *url, char *buf, unsigned *len) {
  RETE_DEL_LETTORE();
















































































  return circle_https_get(HVSC_SITO, url, buf, len);

}

static void errore_di(int st, const char *cosa) {
  if (st == -1) {
    sbaglio("No network: the Pi must be on the Internet");
  } else if (st == -2) {
    sbaglio("HVSC: %s does not resolve (DNS)", HVSC_SITO);
  } else if (st == -4) {
    sbaglio("HVSC: the secure connection (HTTPS) does not work");
  } else if (st == -5) {
    sbaglio("HVSC: HTTPS needs the time from the network (NTP): try later");
  } else if (st == 404) {
    sbaglio("Not on HVSC: %s", cosa);
  } else if (st == 553) {
    sbaglio("Too big from HVSC: %s", cosa);
  } else if (st < 0) {
    sbaglio("HVSC is not answering now (%d): try later", st);
  } else {
    sbaglio("HVSC answered %d: %s", st, cosa);
  }
}


static void url_di(const char *rel, char *url, size_t max) {
  static const char cifre[] = "0123456789ABCDEF";
  size_t k = (size_t)snprintf(url, max, "%s", HVSC_RADICE);
  const unsigned char *p;

  for (p = (const unsigned char *)rel; *p != '\0' && k + 4 < max; p++) {
    if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || strchr("/._-~", *p) != NULL) {
      url[k++] = (char)*p;
    } else {
      url[k++] = '%';
      url[k++] = cifre[*p >> 4];
      url[k++] = cifre[*p & 15];
    }
  }
  url[k] = '\0';
}

static int confronta_percorsi(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}


int hvsc_pronto(void) {
  char *b, *r, *p, *fine;
  unsigned n = HVSC_ELENCO_MAX;
  int st, quanti = 0;

  if (elenco != NULL) {
    return 0;
  }
  b = malloc(HVSC_ELENCO_MAX + 1);
  if (b == NULL) {
    sbaglio("HVSC: no memory for the list of the SIDs");
    return -1;
  }
  st = trasporto(HVSC_RADICE HVSC_ELENCO, b, &n);
  if (st != 200) {
    errore_di(st, HVSC_ELENCO);
    free(b);
    return -1;
  }
  r = realloc(b, (size_t)n + 1);
  if (r != NULL) {
    b = r;
  }
  b[n] = '\0';
  fine = b + n;
  for (p = b; p < fine;) {
    char *a_capo = memchr(p, '\n', (size_t)(fine - p));
    char *e = a_capo != NULL ? a_capo : fine;
    if (e - p > 3 && p[0] == ';' && p[1] == ' ' && p[2] == '/') {
      quanti++;
    }
    p = e + 1;
  }
  percorsi = malloc(sizeof(char *) * (size_t)(quanti > 0 ? quanti : 1));
  if (percorsi == NULL) {
    sbaglio("HVSC: no memory for the list of the SIDs");
    free(b);
    return -1;
  }
  n_percorsi = 0;
  for (p = b; p < fine;) {
    char *a_capo = memchr(p, '\n', (size_t)(fine - p));
    char *e = a_capo != NULL ? a_capo : fine;
    char *dopo = e + 1;
    if (e - p > 3 && p[0] == ';' && p[1] == ' ' && p[2] == '/' && n_percorsi < quanti) {
      *e = '\0';
      while (e > p + 2 && (e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t')) {
        *--e = '\0';
      }
      if (e - (p + 2) < HVSC_PERCORSO) {
        percorsi[n_percorsi++] = p + 2;
      }
    }
    p = dopo;
  }
  if (n_percorsi == 0) {
    sbaglio("HVSC: the list of the SIDs is empty");
    free(percorsi);
    percorsi = NULL;
    free(b);
    return -1;
  }
  qsort(percorsi, (size_t)n_percorsi, sizeof(char *), confronta_percorsi);
  elenco = b;
  elenco_n = n;
  printf("[HVSC] elenco: %d SID (%u byte)\n", n_percorsi, n);
  return 0;
}


static int primo_da(const char *chiave) {
  int a = 0, b = n_percorsi;

  while (a < b) {
    int m = a + (b - a) / 2;
    if (strcmp(percorsi[m], chiave) < 0) {
      a = m + 1;
    } else {
      b = m;
    }
  }
  return a;
}


static int normale(const char *percorso, char *out, size_t max) {
  const char *p = percorso;
  size_t k = 0;

  if (p == NULL) {
    return -ENOENT;
  }
  if (strncasecmp(p, "HVSC:", 5) == 0) {
    p += 5;
  }
  for (; *p != '\0'; p++) {
    if (*p == '/' && k > 0 && out[k - 1] == '/') {
      continue;
    }
    if (k + 3 >= max) {
      return -ENAMETOOLONG;
    }
    if (k == 0 && *p != '/') {
      out[k++] = '/';
    }
    out[k++] = *p;
  }
  while (k > 0 && out[k - 1] == '/') {
    k--;
  }
  out[k] = '\0';
  return 0;
}

static int e_cartella(const char *rel) {
  char pre[HVSC_PERCORSO + 2];
  int i;

  if (rel[0] == '\0') {
    return 1;
  }
  snprintf(pre, sizeof(pre), "%s/", rel);
  i = primo_da(pre);
  return i < n_percorsi && strncmp(percorsi[i], pre, strlen(pre)) == 0;
}

static int e_file(const char *rel) {
  int i;

  if (rel[0] == '\0') {
    return 0;
  }
  i = primo_da(rel);
  return i < n_percorsi && strcmp(percorsi[i], rel) == 0;
}

static int tenuto(const char *rel) {
  int t;

  for (t = 0; t < HVSC_TENUTI; t++) {
    if (tenuti[t].dati != NULL && strcmp(tenuti[t].percorso, rel) == 0) {
      return t;
    }
  }
  return -1;
}


static int scarica(const char *rel) {
  char url[1000];
  char *b, *r;
  unsigned n = HVSC_MASSIMO;
  int st, t = tenuto(rel);

  if (t >= 0) {
    return t;
  }
  b = malloc(HVSC_MASSIMO + 1);
  if (b == NULL) {
    return -ENOMEM;
  }
  url_di(rel, url, sizeof(url));
  st = trasporto(url, b, &n);
  if (st != 200) {
    errore_di(st, rel);
    free(b);
    return st == 404 ? -ENOENT : st == 553 ? -EFBIG : -EIO;
  }
  if (n < 4 || (memcmp(b, "PSID", 4) != 0 && memcmp(b, "RSID", 4) != 0)) {
    sbaglio("Not a SID file from HVSC: %s", rel);
    free(b);
    return -EIO;
  }
  r = realloc(b, (size_t)n + 1);
  if (r != NULL) {
    b = r;
  }
  t = prossimo_tenuto;
  free(tenuti[t].dati);
  snprintf(tenuti[t].percorso, sizeof(tenuti[t].percorso), "%s", rel);
  tenuti[t].dati = b;
  tenuti[t].n = n;
  prossimo_tenuto = (prossimo_tenuto + 1) % HVSC_TENUTI;
  return t;
}









#define HVSC_RISULTATI "Results - "
#define HVSC_CERCATE 8
#define HVSC_TROVATI 500

struct hvsc_trovato {
  char nome[HVSC_NOME];
  int indice;
};

struct hvsc_ricerca {
  char cartella[HVSC_NOME];
  int n;
  struct hvsc_trovato *voci;
};

static struct hvsc_ricerca cercate[HVSC_CERCATE];
static int n_cercate;

static struct hvsc_ricerca *ricerca_di(const char *cartella) {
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
      trovata = (t == testo || strchr("/_-., ()[]", t[-1]) != NULL) && strncasecmp(t, p, l) == 0;
    }
    if (!trovata) {
      return 0;
    }
    p += l;
  }
}

int hvsc_cerca(const char *termine, char *cartella, int max) {
  char cerco[48];
  char nome[HVSC_NOME];
  struct hvsc_ricerca *r;
  struct hvsc_trovato *v;
  size_t a, b;
  int i, n = 0;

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
  if (hvsc_pronto() != 0) {
    return -1;
  }
  snprintf(nome, sizeof(nome), "%s%s", HVSC_RISULTATI, cerco);
  if ((r = ricerca_di(nome)) != NULL) {
    snprintf(cartella, (size_t)max, "%s", r->cartella);
    return 0;
  }
  v = calloc(HVSC_TROVATI, sizeof(*v));
  if (v == NULL) {
    sbaglio("Out of memory");
    return -1;
  }
  for (i = 0; i < n_percorsi && n < HVSC_TROVATI; i++) {
    const char *p = percorsi[i];
    const char *file, *cart;
    char lungo[2 * HVSC_NOME + 8];
    size_t lf, lc, l;
    int k;

    if (!parole_trovate(p, cerco)) {
      continue;
    }
    file = strrchr(p, '/');
    file = file != NULL ? file + 1 : p;
    lf = strlen(file);
    if (lf > 4 && strcasecmp(file + lf - 4, ".sid") == 0) {
      lf -= 4;
    }
    for (cart = file > p ? file - 1 : file; cart > p && cart[-1] != '/'; cart--) {
    }
    lc = file > cart ? (size_t)(file - 1 - cart) : 0;
    snprintf(lungo, sizeof(lungo), "%.*s - %.*s", (int)lf, file, (int)lc, cart);
    l = strlen(lungo);
    if (l > HVSC_NOME - 6) {
      l = HVSC_NOME - 6;
    }
    memcpy(v[n].nome, lungo, l);
    memcpy(v[n].nome + l, ".sid", 5);
    for (k = 0; k < n && strcmp(v[k].nome, v[n].nome) != 0; k++) {
    }
    if (k < n) {
      continue;
    }
    v[n].indice = i;
    n++;
  }
  if (n == 0) {
    free(v);
    sbaglio("Nothing found for '%s'", cerco);
    return -1;
  }
  if (n_cercate == HVSC_CERCATE) {
    free(cercate[0].voci);
    memmove(&cercate[0], &cercate[1], (HVSC_CERCATE - 1) * sizeof(cercate[0]));
    n_cercate--;
  }
  r = &cercate[n_cercate++];
  snprintf(r->cartella, sizeof(r->cartella), "%s", nome);
  r->n = n;
  r->voci = v;
  snprintf(cartella, (size_t)max, "%s", r->cartella);
  printf("[HVSC] cercato '%s': %d SID in '%s'\n", cerco, n, r->cartella);
  return 0;
}



static int ricerca_rel(char *rel, size_t max, int *quale) {
  const char *p = rel;
  const char *barra;
  char cart[HVSC_NOME];
  struct hvsc_ricerca *s;
  size_t l;
  int i;

  if (p[0] != '/') {
    return 0;
  }
  p++;
  if (strcmp(p, HVSC_VOCE_CERCA) == 0) {
    *quale = -1;
    return 2;
  }
  if (strncmp(p, HVSC_RISULTATI, strlen(HVSC_RISULTATI)) != 0) {
    return 0;
  }
  barra = strchr(p, '/');
  l = barra != NULL ? (size_t)(barra - p) : strlen(p);
  if (l >= sizeof(cart)) {
    return -1;
  }
  memcpy(cart, p, l);
  cart[l] = '\0';
  s = ricerca_di(cart);
  if (s == NULL) {

    char rifatta[HVSC_NOME];
    if (hvsc_cerca(cart + strlen(HVSC_RISULTATI), rifatta, sizeof(rifatta)) != 0 || (s = ricerca_di(cart)) == NULL) {
      return -1;
    }
  }
  if (barra == NULL) {
    *quale = (int)(s - cercate);
    return 2;
  }
  for (i = 0; i < s->n && strcmp(s->voci[i].nome, barra + 1) != 0; i++) {
  }
  if (i == s->n) {
    return -1;
  }
  snprintf(rel, max, "%s", percorsi[s->voci[i].indice]);
  return 1;
}

int hvsc_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione) {
  char rel[HVSC_PERCORSO];
  int t;

  if (hvsc_pronto() != 0) {
    return -EIO;
  }
  if (normale(percorso, rel, sizeof(rel)) != 0) {
    return -ENOENT;
  }
  {
    int quale, k = ricerca_rel(rel, sizeof(rel), &quale);
    if (k < 0) {
      return -ENOENT;
    }
    if (k == 2) {
      return -EISDIR;
    }
  }
  if (!e_file(rel)) {
    return e_cartella(rel) ? -EISDIR : -ENOENT;
  }
  t = scarica(rel);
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




int hvsc_leggi_percorso(const char *percorso, char **dati, unsigned *dimensione) {
  char rel[HVSC_PERCORSO];
  int t;

  if (normale(percorso, rel, sizeof(rel)) != 0 || rel[0] == '\0') {
    return -ENOENT;
  }
  t = scarica(rel);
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

int hvsc_misura_percorso(const char *percorso, unsigned long long *dimensione) {
  char rel[HVSC_PERCORSO];
  int t;

  *dimensione = 0;
  if (normale(percorso, rel, sizeof(rel)) != 0 || rel[0] == '\0') {
    return -ENOENT;
  }
  t = scarica(rel);
  if (t < 0) {
    return t;
  }
  *dimensione = tenuti[t].n;
  return 0;
}

int hvsc_stat(const char *percorso, unsigned long long *dimensione, int *cartella) {
  char rel[HVSC_PERCORSO];
  int t;

  *dimensione = 0;
  *cartella = 0;
  if (hvsc_pronto() != 0) {
    return -EIO;
  }
  if (normale(percorso, rel, sizeof(rel)) != 0) {
    return -ENOENT;
  }
  {
    int quale, k = ricerca_rel(rel, sizeof(rel), &quale);
    if (k < 0) {
      return -ENOENT;
    }
    if (k == 2) {
      *cartella = 1;
      return 0;
    }
  }
  if (e_cartella(rel)) {
    *cartella = 1;
    return 0;
  }
  if (!e_file(rel)) {
    return -ENOENT;
  }
  t = scarica(rel);
  if (t < 0) {
    return t;
  }
  *dimensione = tenuti[t].n;
  return 0;
}

static int cartella_metti(struct hvsc_cartella *c, const char *nome, size_t l, int cartella) {
  if (c->n == c->max) {
    int m = c->max > 0 ? c->max * 2 : 64;
    void *a = realloc(c->nomi, (size_t)m * HVSC_NOME);
    void *b;
    if (a == NULL) {
      return 0;
    }
    c->nomi = a;
    b = realloc(c->cartella, (size_t)m);
    if (b == NULL) {
      return 0;
    }
    c->cartella = b;
    c->max = m;
  }
  memcpy(c->nomi[c->n], nome, l);
  c->nomi[c->n][l] = '\0';
  c->cartella[c->n++] = (unsigned char)cartella;
  return 1;
}

static int confronta(const void *a, const void *b) {
  int r = strcasecmp((const char *)a, (const char *)b);
  return r != 0 ? r : strcmp((const char *)a, (const char *)b);
}


static void cartella_ordina(struct hvsc_cartella *c) {
  int i;

  if (c->n < 2) {
    return;
  }
  for (i = 0; i < c->n; i++) {
    c->nomi[i][HVSC_NOME - 1] = (char)c->cartella[i];
  }
  qsort(c->nomi, (size_t)c->n, HVSC_NOME, confronta);
  for (i = 0; i < c->n; i++) {
    c->cartella[i] = (unsigned char)c->nomi[i][HVSC_NOME - 1];
    c->nomi[i][HVSC_NOME - 1] = '\0';
  }
}

void hvsc_chiudi_cartella(void *cp) {
  struct hvsc_cartella *c = cp;

  if (c != NULL) {
    free(c->nomi);
    free(c->cartella);
    free(c);
  }
}



void *hvsc_apri_cartella(const char *percorso) {
  char rel[HVSC_PERCORSO], pre[HVSC_PERCORSO + 2];
  struct hvsc_cartella *c;
  size_t lp;
  int i;

  if (hvsc_pronto() != 0) {
    errno = EIO;
    return NULL;
  }
  if (normale(percorso, rel, sizeof(rel)) != 0) {
    errno = ENOENT;
    return NULL;
  }
  {
    int quale, k = ricerca_rel(rel, sizeof(rel), &quale);
    if (k < 0 || k == 1) {
      errno = k < 0 ? ENOENT : ENOTDIR;
      return NULL;
    }
    if (k == 2) {
      c = calloc(1, sizeof(*c));
      if (c == NULL) {
        errno = ENOMEM;
        return NULL;
      }
      for (i = 0; quale >= 0 && i < cercate[quale].n; i++) {
        if (!cartella_metti(c, cercate[quale].voci[i].nome, strlen(cercate[quale].voci[i].nome), 0)) {
          hvsc_chiudi_cartella(c);
          errno = ENOMEM;
          return NULL;
        }
      }
      cartella_ordina(c);
      return c;
    }
  }
  if (!e_cartella(rel)) {
    errno = e_file(rel) ? ENOTDIR : ENOENT;
    return NULL;
  }
  snprintf(pre, sizeof(pre), "%s/", rel);
  lp = strlen(pre);
  c = calloc(1, sizeof(*c));
  if (c == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  for (i = primo_da(pre); i < n_percorsi && strncmp(percorsi[i], pre, lp) == 0; i++) {
    const char *resto = percorsi[i] + lp;
    const char *barra = strchr(resto, '/');
    size_t l = barra != NULL ? (size_t)(barra - resto) : strlen(resto);
    if (l == 0 || l >= HVSC_NOME - 1) {
      continue;
    }
    if (c->n > 0 && strncmp(c->nomi[c->n - 1], resto, l) == 0 && c->nomi[c->n - 1][l] == '\0') {
      continue;
    }
    if (!cartella_metti(c, resto, l, barra != NULL)) {
      hvsc_chiudi_cartella(c);
      errno = ENOMEM;
      return NULL;
    }
  }
  cartella_ordina(c);

  for (i = -1; rel[0] == '\0' && i < n_cercate; i++) {
    const char *v = i < 0 ? HVSC_VOCE_CERCA : cercate[i].cartella;
    if (!cartella_metti(c, v, strlen(v), 1)) {
      hvsc_chiudi_cartella(c);
      errno = ENOMEM;
      return NULL;
    }
  }
  return c;
}

int hvsc_leggi_cartella(void *cp, char *nome, int max, int *cartella) {
  struct hvsc_cartella *c = cp;

  if (c == NULL || c->i >= c->n) {
    return 0;
  }
  snprintf(nome, (size_t)max, "%s", c->nomi[c->i]);
  *cartella = c->cartella[c->i];
  c->i++;
  return 1;
}

void hvsc_riavvolgi_cartella(void *cp) {
  if (cp != NULL) {
    ((struct hvsc_cartella *)cp)->i = 0;
  }
}





int hvsc_a_caso(const char *prefisso, char *percorso, int max, unsigned caso) {
  size_t lp;
  int a, b, m, fine;

  if (max > 0) {
    percorso[0] = '\0';
  }
  if (elenco == NULL || prefisso == NULL || max <= 0) {
    return -1;
  }
  lp = strlen(prefisso);
  a = primo_da(prefisso);
  b = a;
  fine = n_percorsi;
  while (b < fine) {
    m = b + (fine - b) / 2;
    if (strncmp(percorsi[m], prefisso, lp) == 0) {
      b = m + 1;
    } else {
      fine = m;
    }
  }
  if (b <= a) {
    return 0;
  }
  snprintf(percorso, (size_t)max, "%s", percorsi[a + (int)(caso % (unsigned)(b - a))]);
  return b - a;
}





int hvsc_durate(const char *percorso, int *durate, int max) {
  char rel[HVSC_PERCORSO];
  const char *p, *fine;
  int i, n = 0;

  if (elenco == NULL || normale(percorso, rel, sizeof(rel)) != 0 || !e_file(rel)) {
    return -1;
  }
  i = primo_da(rel);
  p = percorsi[i] + strlen(percorsi[i]);
  fine = elenco + elenco_n;
  while (p < fine && (*p == '\0' || *p == '\r' || *p == '\n')) {
    p++;
  }
  for (i = 0; i < 32 && p + i < fine && strchr("0123456789abcdefABCDEF", p[i]) != NULL && p[i] != '\0'; i++) {
  }
  if (i != 32 || p + 32 >= fine || p[32] != '=') {
    return 0;
  }
  p += 33;
  while (n < max && p < fine && *p != '\0' && *p != '\n' && *p != '\r') {
    long m = 0, s = 0, ms = 0;
    int cifre = 0, cms = 0;

    while (p < fine && (*p == ' ' || *p == '\t')) {
      p++;
    }
    while (p < fine && *p >= '0' && *p <= '9') {
      if (cifre < 6) {
        m = m * 10 + (*p - '0');
      }
      p++;
      cifre++;
    }
    if (cifre == 0 || p >= fine || *p != ':') {
      break;
    }
    p++;
    cifre = 0;
    while (p < fine && *p >= '0' && *p <= '9') {
      if (cifre < 6) {
        s = s * 10 + (*p - '0');
      }
      p++;
      cifre++;
    }
    if (cifre == 0) {
      break;
    }
    if (p < fine && *p == '.') {
      p++;
      while (p < fine && *p >= '0' && *p <= '9') {
        if (cms < 3) {
          ms = ms * 10 + (*p - '0');
          cms++;
        }
        p++;
      }
      while (cms > 0 && cms < 3) {
        ms *= 10;
        cms++;
      }
    }
    if (p < fine && *p == '(') {
      while (p < fine && *p != ')' && *p != '\0' && *p != '\n') {
        p++;
      }
      if (p < fine && *p == ')') {
        p++;
      }
    }
    durate[n++] = (int)(m * 60 + s + (ms >= 500 ? 1 : 0));
  }
  return n;
}
