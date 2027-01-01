#ifndef HTTPS_RISPOSTA_H
#define HTTPS_RISPOSTA_H










#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define HTTPS_TESTA_MAX 8192

typedef int (*https_ricevi_t)(void *ctx, char *buf, unsigned max);


static const char *https_intestazione(const char *testa, const char *fine, const char *nome) {
  size_t l = strlen(nome);
  const char *p = testa;

  while ((p = strchr(p, '\n')) != NULL && p < fine) {
    p++;
    if (strncasecmp(p, nome, l) == 0 && p[l] == ':') {
      p += l + 1;
      while (*p == ' ' || *p == '\t') {
        p++;
      }
      return p;
    }
  }
  return NULL;
}

static int https_leggi_risposta(https_ricevi_t ricevi, void *ctx, char *dati, unsigned *lunghezza) {
  static char testa[HTTPS_TESTA_MAX];
  unsigned nt = 0, n, corpo;
  char *fine = NULL;
  const char *v;
  long attesi = -1;
  int stato;

  while (fine == NULL) {
    int k;
    if (nt >= sizeof(testa) - 1) {
      return -3;
    }
    k = ricevi(ctx, testa + nt, (unsigned)(sizeof(testa) - 1 - nt));
    if (k <= 0) {
      return -3;
    }
    nt += (unsigned)k;
    testa[nt] = '\0';
    fine = strstr(testa, "\r\n\r\n");
  }
  if (strncmp(testa, "HTTP/1.", 7) != 0 || testa[8] != ' ') {
    return -3;
  }
  stato = atoi(testa + 9);
  if (stato < 100 || stato > 999) {
    return -3;
  }
  if (stato >= 300 && stato < 400 && *lunghezza > 0) {
    v = https_intestazione(testa, fine, "Location");
    for (n = 0; v != NULL && n + 1 < *lunghezza && v[n] != '\r' && v[n] != '\n' && v[n] != '\0'; n++) {
      dati[n] = v[n];
    }
    dati[n] = '\0';
    *lunghezza = n;
    return stato;
  }
  v = https_intestazione(testa, fine, "Transfer-Encoding");
  if (v != NULL && strncasecmp(v, "chunked", 7) == 0) {
    return -3;
  }
  v = https_intestazione(testa, fine, "Content-Length");
  if (v != NULL) {
    attesi = strtol(v, NULL, 10);
    if (attesi < 0) {
      return -3;
    }
  }
  corpo = nt - (unsigned)(fine + 4 - testa);
  if ((attesi >= 0 && (unsigned long)attesi > *lunghezza) || corpo > *lunghezza) {
    *lunghezza = 0;
    return 553;
  }
  memcpy(dati, fine + 4, corpo);
  n = corpo;
  while (attesi < 0 || n < (unsigned long)attesi) {
    int k;
    if (n >= *lunghezza) {
      char uno;
      k = ricevi(ctx, &uno, 1);
      if (k > 0) {
        *lunghezza = 0;
        return 553;
      }
      break;
    }
    k = ricevi(ctx, dati + n, *lunghezza - n);
    if (k == 0) {
      break;
    }
    if (k < 0) {
      return -3;
    }
    n += (unsigned)k;
  }
  if (attesi >= 0 && n < (unsigned long)attesi) {
    return -3;
  }
  *lunghezza = n;
  return stato;
}

#endif
