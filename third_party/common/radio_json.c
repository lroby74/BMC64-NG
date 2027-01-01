





#include "radio_json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>


static const char *json_stringa(const char *p, char *d, unsigned n) {
  unsigned k = 0;

  while (*p != '\0' && *p != '"') {
    int c = (unsigned char)*p++;
    if (c == '\\' && *p != '\0') {
      int e = (unsigned char)*p++;
      switch (e) {
        case 'n': case 'r': case 't': case 'b': case 'f': c = ' '; break;
        case 'u': {
          int v = 0, j;
          for (j = 0; j < 4 && *p != '\0'; j++, p++) {
            int h = (unsigned char)*p;
            v = v * 16 + (h >= '0' && h <= '9' ? h - '0' : (h | 32) >= 'a' && (h | 32) <= 'f' ? (h | 32) - 'a' + 10 : 0);
          }
          c = (v >= 32 && v < 127) ? v : '?';
          break;
        }
        default: c = e; break;
      }
    } else if (c >= 0x80 && c < 0xC0) {
      continue;
    } else if (c >= 0x80 || c < 32) {
      c = '?';
    }
    if (k + 1 < n) {
      d[k++] = (char)c;
    }
  }
  if (n > 0) {
    d[k] = '\0';
  }
  return *p == '"' ? p + 1 : p;
}


static int json_testo(const char *inizio, const char *fine, const char *chiave, char *d, unsigned n) {
  char k[48];
  const char *p;

  snprintf(k, sizeof(k), "\"%s\":\"", chiave);
  p = strstr(inizio, k);
  if (p == NULL || (fine != NULL && p >= fine)) {
    if (n > 0) {
      d[0] = '\0';
    }
    return 0;
  }
  json_stringa(p + strlen(k), d, n);
  return 1;
}


static int numero_e6(const char *p, long *v) {
  long intero = 0, frazione = 0, scala = 1000000;
  int segno = 1, cifre = 0;

  while (*p == ' ') {
    p++;
  }
  if (*p == '-') {
    segno = -1;
    p++;
  }
  while (*p >= '0' && *p <= '9') {
    intero = intero * 10 + (*p++ - '0');
    cifre++;
    if (intero > 100000000L) {
      return 0;
    }
  }
  if (*p == '.') {
    p++;
    while (*p >= '0' && *p <= '9') {
      if (scala > 1) {
        scala /= 10;
        frazione += (*p - '0') * scala;
      } else if (scala == 1 && *p >= '5') {
        frazione++;
        scala = 0;
      }
      p++;
      cifre++;
    }
  }
  if (cifre == 0) {
    return 0;
  }
  *v = segno * (intero * 1000000L + frazione);
  return 1;
}


static int json_numero_e6(const char *inizio, const char *fine, const char *chiave, long *v) {
  char k[48];
  const char *p;

  snprintf(k, sizeof(k), "\"%s\":", chiave);
  p = strstr(inizio, k);
  if (p == NULL || (fine != NULL && p >= fine)) {
    return 0;
  }
  return numero_e6(p + strlen(k), v);
}

int radio_url_dividi(const char *url, char *nome, unsigned nn, int *porta, char *percorso, unsigned np) {
  const char *p, *q;
  unsigned k;

  if (url == NULL || strncasecmp(url, "http://", 7) != 0 || nn == 0 || np == 0) {
    return 0;
  }
  p = url + 7;
  q = p;
  while (*q != '\0' && *q != ':' && *q != '/' && *q != '?') {
    q++;
  }
  k = (unsigned)(q - p);
  if (k == 0 || k + 1 > nn) {
    return 0;
  }
  memcpy(nome, p, k);
  nome[k] = '\0';
  *porta = 80;
  if (*q == ':') {
    *porta = atoi(q + 1);
    q++;
    while (*q >= '0' && *q <= '9') {
      q++;
    }
    if (*porta <= 0 || *porta > 65535) {
      return 0;
    }
  }
  if (*q == '\0') {
    snprintf(percorso, np, "/");
  } else if (*q == '/') {
    snprintf(percorso, np, "%s", q);
  } else {
    snprintf(percorso, np, "/%s", q);
  }
  return 1;
}

int radio_url_unisci(const char *base, const char *dove, char *esce, unsigned n) {
  char nome[128], perc[600], *fine;
  int porta, k;

  if (dove == NULL || n == 0 || dove[0] == '\0') {
    return 0;
  }
  if (strncasecmp(dove, "http://", 7) == 0) {
    k = snprintf(esce, n, "%s", dove);
    return k > 0 && (unsigned)k < n;
  }
  if (strncmp(dove, "//", 2) == 0) {
    k = snprintf(esce, n, "http:%s", dove);
    return k > 0 && (unsigned)k < n;
  }
  for (k = 0; (dove[k] >= 'a' && dove[k] <= 'z') || (dove[k] >= 'A' && dove[k] <= 'Z'); k++) {
  }
  if (k > 0 && dove[k] == ':') {
    return 0;
  }
  if (!radio_url_dividi(base, nome, sizeof(nome), &porta, perc, sizeof(perc))) {
    return 0;
  }
  if (dove[0] == '/') {
    perc[0] = '\0';
  } else {
    fine = strpbrk(perc, "?#");
    if (fine != NULL) {
      *fine = '\0';
    }
    fine = strrchr(perc, '/');
    if (fine != NULL) {
      fine[1] = '\0';
    }
  }
  k = porta == 80 ? snprintf(esce, n, "http://%s%s%s", nome, perc, dove) : snprintf(esce, n, "http://%s:%d%s%s", nome, porta, perc, dove);
  return k > 0 && (unsigned)k < n;
}

int radio_np_leggi(const char *json, char *testo, unsigned n, int *durata, int *passati) {
  const char *np, *fine, *song;
  char autore[96], titolo[120];
  long v;

  if (durata != NULL) {
    *durata = -1;
  }
  if (passati != NULL) {
    *passati = -1;
  }
  if (testo == NULL || n == 0) {
    return 0;
  }
  testo[0] = '\0';
  if (json == NULL || (np = strstr(json, "\"now_playing\"")) == NULL) {
    return 0;
  }
  fine = strstr(np, "\"playing_next\"");
  song = strstr(np, "\"song\":");
  if (song == NULL || (fine != NULL && song >= fine)) {
    return 0;
  }
  json_testo(song, fine, "artist", autore, sizeof(autore));
  json_testo(song, fine, "title", titolo, sizeof(titolo));
  if (autore[0] != '\0' && titolo[0] != '\0') {
    snprintf(testo, n, "%s - %s", autore, titolo);
  } else if (titolo[0] != '\0') {
    snprintf(testo, n, "%s", titolo);
  } else if (!json_testo(song, fine, "text", testo, n) || testo[0] == '\0') {
    return 0;
  }
  if (durata != NULL && json_numero_e6(np, fine, "duration", &v) && v >= 0) {
    *durata = (int)(v / 1000000L);
  }
  if (passati != NULL && json_numero_e6(np, fine, "elapsed", &v) && v >= 0) {
    *passati = (int)(v / 1000000L);
  }
  return 1;
}

int radio_deepsid_leggi(const char *json, char *percorso, unsigned n, int *brano) {
  static const char hvsc[] = "_High Voltage SID Collection/";
  char stato[16], p[400];
  long v;

  if (n > 0) {
    percorso[0] = '\0';
  }
  if (brano != NULL) {
    *brano = 0;
  }
  if (json == NULL || !json_testo(json, NULL, "status", stato, sizeof(stato)) || strcmp(stato, "ok") != 0) {
    return 0;
  }
  if (!json_testo(json, NULL, "path", p, sizeof(p)) || strncmp(p, hvsc, sizeof(hvsc) - 1) != 0) {
    return 0;
  }
  if (strstr(p, "..") != NULL || strlen(p) < sizeof(hvsc) + 4 || strcasecmp(p + strlen(p) - 4, ".sid") != 0) {
    return 0;
  }
  snprintf(percorso, n, "HVSC:/%s", p + sizeof(hvsc) - 1);
  if (brano != NULL && json_numero_e6(json, NULL, "subtune", &v) && v >= 1000000L && v <= 256000000L) {
    *brano = (int)(v / 1000000L);
  }
  return 1;
}




static void citta_parti(const char *citta, char *nome, unsigned nn, char *filtro, unsigned nf) {
  const char *v = strchr(citta, ',');
  const char *a = citta, *b = v != NULL ? v : citta + strlen(citta);
  unsigned k;

  while (a < b && *a == ' ') {
    a++;
  }
  while (b > a && b[-1] == ' ') {
    b--;
  }
  k = (unsigned)(b - a) < nn - 1 ? (unsigned)(b - a) : nn - 1;
  memcpy(nome, a, k);
  nome[k] = '\0';
  filtro[0] = '\0';
  if (v != NULL) {
    a = v + 1;
    while (*a == ' ') {
      a++;
    }
    b = a + strlen(a);
    while (b > a && b[-1] == ' ') {
      b--;
    }
    k = (unsigned)(b - a) < nf - 1 ? (unsigned)(b - a) : nf - 1;
    memcpy(filtro, a, k);
    filtro[k] = '\0';
  }
}

int radio_meteo_domanda_citta(const char *citta, char *percorso, unsigned n) {
  char nome[64], filtro[48], cod[200];
  unsigned i, k = 0;

  if (citta == NULL || n == 0) {
    return 0;
  }
  citta_parti(citta, nome, sizeof(nome), filtro, sizeof(filtro));
  if (nome[0] == '\0') {
    return 0;
  }
  for (i = 0; nome[i] != '\0' && k + 4 < sizeof(cod); i++) {
    unsigned char c = (unsigned char)nome[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.') {
      cod[k++] = (char)c;
    } else {
      snprintf(cod + k, sizeof(cod) - k, "%%%02X", c);
      k += 3;
    }
  }
  cod[k] = '\0';
  if (strlen(filtro) == 2 && ((filtro[0] | 32) >= 'a' && (filtro[0] | 32) <= 'z') &&
      ((filtro[1] | 32) >= 'a' && (filtro[1] | 32) <= 'z')) {
    snprintf(percorso, n, "/v1/search?name=%s&count=10&language=it&format=json&countryCode=%c%c", cod, filtro[0] & ~32,
             filtro[1] & ~32);
  } else {
    snprintf(percorso, n, "/v1/search?name=%s&count=10&language=it&format=json", cod);
  }
  return 1;
}



static int filtro_va(const char *inizio, const char *fine, const char *filtro) {
  static const char *const chiavi[] = { "admin1", "admin2", "admin3", "country", "country_code" };
  char v[96];
  unsigned i;

  if (filtro[0] == '\0') {
    return 1;
  }
  for (i = 0; i < sizeof(chiavi) / sizeof(chiavi[0]); i++) {
    if (json_testo(inizio, fine, chiavi[i], v, sizeof(v)) && strncasecmp(v, filtro, strlen(filtro)) == 0) {
      return 1;
    }
  }
  return 0;
}

int radio_meteo_leggi_citta(const char *json, const char *citta, long *lat_e6, long *lon_e6, char *nome, unsigned n) {
  char nm[64], filtro[48], fc[16];
  const char *p;

  if (json == NULL || citta == NULL) {
    return 0;
  }
  citta_parti(citta, nm, sizeof(nm), filtro, sizeof(filtro));
  p = strstr(json, "\"results\"");
  while (p != NULL && (p = strstr(p, "{\"id\":")) != NULL) {
    const char *fine = strstr(p + 6, "{\"id\":");
    long la, lo;
    if (json_testo(p, fine, "feature_code", fc, sizeof(fc)) && strncmp(fc, "PPL", 3) == 0 && filtro_va(p, fine, filtro) &&
        json_numero_e6(p, fine, "latitude", &la) && json_numero_e6(p, fine, "longitude", &lo)) {
      *lat_e6 = la;
      *lon_e6 = lo;
      if (nome != NULL && n > 0) {
        json_testo(p, fine, "name", nome, n);
      }
      return 1;
    }
    p = fine;
  }
  return 0;
}

static void gradi_e6(char *d, unsigned n, long v) {
  long a = v < 0 ? -v : v;
  snprintf(d, n, "%s%ld.%06ld", v < 0 ? "-" : "", a / 1000000L, a % 1000000L);
}

int radio_meteo_domanda_tempo(long lat_e6, long lon_e6, char *percorso, unsigned n) {
  char la[24], lo[24];

  if (lat_e6 < -90000000L || lat_e6 > 90000000L || lon_e6 < -180000000L || lon_e6 > 180000000L || n == 0) {
    return 0;
  }
  gradi_e6(la, sizeof(la), lat_e6);
  gradi_e6(lo, sizeof(lo), lon_e6);
  snprintf(percorso, n, "/v1/forecast?latitude=%s&longitude=%s&current=temperature_2m", la, lo);
  return 1;
}

int radio_meteo_leggi_tempo(const char *json, int *decimi) {
  const char *c;
  long v;

  if (json == NULL || (c = strstr(json, "\"current\":")) == NULL) {
    return 0;
  }
  if (!json_numero_e6(c, NULL, "temperature_2m", &v) || v < -90000000L || v > 70000000L) {
    return 0;
  }
  *decimi = (int)((v >= 0 ? v + 50000L : v - 50000L) / 100000L);
  return 1;
}
