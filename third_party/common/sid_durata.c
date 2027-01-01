




#include "sid_durata.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>



static const unsigned int md5_k[64] = {
  0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
  0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
  0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
  0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
  0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
  0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
  0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
  0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
};

static const unsigned char md5_r[64] = {
  7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
  5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
  4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
  6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

static void md5_blocco(unsigned int h[4], const unsigned char *p) {
  unsigned int w[16];
  unsigned int a = h[0], b = h[1], c = h[2], d = h[3];
  int i;

  for (i = 0; i < 16; i++) {
    w[i] = (unsigned int)p[i * 4] | ((unsigned int)p[i * 4 + 1] << 8) |
           ((unsigned int)p[i * 4 + 2] << 16) | ((unsigned int)p[i * 4 + 3] << 24);
  }
  for (i = 0; i < 64; i++) {
    unsigned int f, t;
    int g;
    if (i < 16) {
      f = (b & c) | (~b & d);
      g = i;
    } else if (i < 32) {
      f = (d & b) | (~d & c);
      g = (5 * i + 1) & 15;
    } else if (i < 48) {
      f = b ^ c ^ d;
      g = (3 * i + 5) & 15;
    } else {
      f = c ^ (b | ~d);
      g = (7 * i) & 15;
    }
    t = d;
    d = c;
    c = b;
    f = a + f + md5_k[i] + w[g];
    b = b + ((f << md5_r[i]) | (f >> (32 - md5_r[i])));
    a = t;
  }
  h[0] += a;
  h[1] += b;
  h[2] += c;
  h[3] += d;
}

void sid_durata_md5(const unsigned char *dati, unsigned long n, unsigned char out[16]) {
  unsigned int h[4] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 };
  unsigned char coda[128];
  unsigned long pieni = n & ~63UL;
  unsigned long resto = n - pieni;
  unsigned long long bit = (unsigned long long)n * 8ULL;
  unsigned long i, lungo;

  for (i = 0; i < pieni; i += 64) {
    md5_blocco(h, dati + i);
  }
  memset(coda, 0, sizeof(coda));
  memcpy(coda, dati + pieni, resto);
  coda[resto] = 0x80;
  lungo = (resto < 56) ? 64 : 128;
  for (i = 0; i < 8; i++) {
    coda[lungo - 8 + i] = (unsigned char)(bit >> (8 * i));
  }
  md5_blocco(h, coda);
  if (lungo == 128) {
    md5_blocco(h, coda + 64);
  }
  for (i = 0; i < 16; i++) {
    out[i] = (unsigned char)(h[i / 4] >> (8 * (i % 4)));
  }
}

static unsigned int firma_ora = 0;

unsigned int sid_durata_firma(void) {
  return firma_ora;
}





static unsigned char *leggi_tutto(const char *percorso, unsigned long tetto, unsigned long davanti, unsigned long *n) {
  FILE *fp = fopen(percorso, "rb");
  unsigned long cap = 65536, len = 0;
  unsigned char *b;

  if (fp == NULL) {
    return NULL;
  }
  b = (unsigned char *)malloc(davanti + cap + 1);
  if (b == NULL) {
    fclose(fp);
    return NULL;
  }
  for (;;) {
    size_t r;
    if (len == cap) {
      unsigned char *nb;
      if (cap >= tetto) {
        free(b);
        fclose(fp);
        return NULL;
      }
      cap *= 2;
      if (cap > tetto) {
        cap = tetto;
      }
      nb = (unsigned char *)realloc(b, davanti + cap + 1);
      if (nb == NULL) {
        free(b);
        fclose(fp);
        return NULL;
      }
      b = nb;
    }
    r = fread(b + davanti + len, 1, cap - len, fp);
    if (r == 0) {
      break;
    }
    len += r;
  }
  fclose(fp);
  b[davanti + len] = 0;
  *n = len;
  return b;
}



#define DB_PERCORSO 512
static char db_cartella[DB_PERCORSO];
static int db_cercato = 0;
static char db_percorso[DB_PERCORSO];
static char db_caricato[DB_PERCORSO];
static unsigned char *db = NULL;
static unsigned long db_n = 0;

const char *sid_durata_db(void) {
  return db_percorso;
}

static int prova_db(const char *dir, const char *nome) {
  FILE *fp;
  snprintf(db_percorso, sizeof(db_percorso), "%s/%s", dir, nome);
  fp = fopen(db_percorso, "rb");
  if (fp == NULL) {
    db_percorso[0] = '\0';
    return 0;
  }
  fclose(fp);
  return 1;
}


static int trova_db(const char *percorso_sid) {
  char dir[DB_PERCORSO];
  char *s;
  unsigned long n = 0;

  snprintf(dir, sizeof(dir), "%s", percorso_sid);
  s = strrchr(dir, '/');
  if (s != NULL) {
    *s = '\0';
  } else {
    dir[0] = '\0';
  }
  if (!db_cercato || strcmp(dir, db_cartella) != 0) {
    db_cercato = 1;
    snprintf(db_cartella, sizeof(db_cartella), "%s", dir);
    db_percorso[0] = '\0';
    for (;;) {
      if (prova_db(dir, "DOCUMENTS/Songlengths.md5") || prova_db(dir, "Songlengths.md5")) {
        break;
      }
      s = strrchr(dir, '/');
      if (s == NULL) {
        break;
      }
      *s = '\0';
    }
    printf("[DURATA] database per '%s': '%s'\n", db_cartella, db_percorso);
  }
  if (db_percorso[0] == '\0') {
    return 0;
  }
  if (db != NULL && strcmp(db_caricato, db_percorso) == 0) {
    return 1;
  }
  if (db != NULL) {
    free(db);
    db = NULL;
    db_caricato[0] = '\0';
  }
  db = leggi_tutto(db_percorso, 64UL * 1024UL * 1024UL, 1, &n);
  if (db == NULL) {
    printf("[DURATA] '%s' non si legge\n", db_percorso);
    db_percorso[0] = '\0';
    return 0;
  }
  db[0] = '\n';
  db_n = n + 1;
  snprintf(db_caricato, sizeof(db_caricato), "%s", db_percorso);
  printf("[DURATA] letto '%s': %lu byte\n", db_percorso, n);
  return 1;
}


static int leggi_tempo(const char **pp) {
  const char *p = *pp;
  long m = 0, s = 0, ms = 0;
  int cifre = 0, cms = 0;

  while (*p >= '0' && *p <= '9') {
    if (cifre < 6) {
      m = m * 10 + (*p - '0');
    }
    p++;
    cifre++;
  }
  if (cifre == 0 || *p != ':') {
    return -1;
  }
  p++;
  cifre = 0;
  while (*p >= '0' && *p <= '9') {
    if (cifre < 6) {
      s = s * 10 + (*p - '0');
    }
    p++;
    cifre++;
  }
  if (cifre == 0) {
    return -1;
  }
  if (*p == '.') {
    p++;
    while (*p >= '0' && *p <= '9') {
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
  if (*p == '(') {
    while (*p != '\0' && *p != ')' && *p != '\n' && *p != '\r') {
      p++;
    }
    if (*p == ')') {
      p++;
    }
  }
  *pp = p;
  return (int)(m * 60 + s + (ms >= 500 ? 1 : 0));
}



static int durate_nel_file(const unsigned char *f, unsigned long n, int brani, int *durate) {
  const unsigned long tabella = 4UL * (((unsigned long)f[0x0e] << 8) | f[0x0f]);
  int i, lette = 0;

  if (n < 0x7c || f[4] != 0 || f[5] != 5 || !(f[0x76] & 0x04) || tabella < 4UL * (unsigned long)brani || n < 0x7c + tabella) {
    return 0;
  }
  for (i = 0; i < brani; i++) {
    const unsigned char *p = f + n - tabella + i * 4;
    const int t = ((p[0] >> 4) * 10 + (p[0] & 15)) * 60 + (p[1] >> 4) * 10 + (p[1] & 15) + ((p[2] & 15) >= 5 ? 1 : 0);

    durate[i] = t > 0 ? t : -1;
    lette += t > 0;
  }
  return lette;
}

int sid_durata_leggi(const char *percorso, int *durate, int max, int *partenza, int *nel_db) {
  unsigned long n = 0;
  unsigned char *f = leggi_tutto(percorso, 1024UL * 1024UL, 0, &n);
  unsigned char md5[16];
  char chiave[40];
  int brani, inizio, i;

  if (partenza != NULL) {
    *partenza = 1;
  }
  if (nel_db != NULL) {
    *nel_db = 0;
  }
  firma_ora = 0;
  if (f == NULL) {
    return 0;
  }
  if (n < 0x12 || (memcmp(f, "PSID", 4) != 0 && memcmp(f, "RSID", 4) != 0)) {
    free(f);
    return 0;
  }
  brani = (f[0x0e] << 8) | f[0x0f];
  inizio = (f[0x10] << 8) | f[0x11];
  if (brani < 1) {
    brani = 1;
  }
  if (inizio < 1 || inizio > brani) {
    inizio = 1;
  }
  if (brani > max) {
    brani = max;
  }
  if (partenza != NULL) {
    *partenza = inizio;
  }
  for (i = 0; i < brani; i++) {
    durate[i] = -1;
  }
  sid_durata_md5(f, n, md5);
  firma_ora = ((unsigned int)md5[0] << 24) | ((unsigned int)md5[1] << 16) | ((unsigned int)md5[2] << 8) | md5[3];
  firma_ora += firma_ora == 0;
  if (durate_nel_file(f, n, brani, durate) == brani) {
    printf("[DURATA] nel file: %d brani, il primo %d s\n", brani, durate[0]);
    if (nel_db != NULL) {
      *nel_db = 1;
    }
    free(f);
    return brani;
  }
  free(f);
  chiave[0] = '\n';
  for (i = 0; i < 16; i++) {
    snprintf(chiave + 1 + i * 2, 3, "%02x", md5[i]);
  }
  chiave[33] = '=';
  chiave[34] = '\0';
  if (trova_db(percorso)) {

    const char *riga = strstr((const char *)db, chiave);
    if (riga == NULL) {

      printf("[DURATA] %s non e' nel database\n", chiave + 1);
    } else {
      const char *p = riga + 34;
      if (nel_db != NULL) {
        *nel_db = 1;
      }
      for (i = 0; i < brani; i++) {
        int t;
        while (*p == ' ' || *p == '\t') {
          p++;
        }
        if (*p == '\0' || *p == '\n' || *p == '\r') {
          break;
        }
        t = leggi_tempo(&p);
        if (t < 0) {
          break;
        }
        if (durate[i] <= 0) {
          durate[i] = t;
        }
      }
      printf("[DURATA] %s: %d brani, il primo %d s\n", chiave + 1, brani, durate[0]);
    }
  }
  return brani;
}
