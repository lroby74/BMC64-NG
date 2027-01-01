/*
 * bmc_web.c - the WebUI of the card, only while SD Card Sharing is open.
 *
 * The pages (bmc_web_pagine.c) and the v1 API this server speaks are those
 * of the WebUI of BMC64 v5.6.0 by Randy Rossi
 * (https://github.com/randyrossi/bmc64, folder src/webui), written by
 * aminch (https://github.com/aminch), GPL v3 or later. The logic of its
 * webui.cpp, webui_fs.cpp and sd_fs_fatfs.c is ported here to C, with the
 * same texts in the answers, on the transport of BMC64-NG.
 */




















#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "ff.h"
#include "bmc_sock.h"
#include "bmc_web.h"

extern time_t bmc_smb_monotonic_seconds(void);

#define WEB_CLIENTI 4
#define WEB_CODA_ASCOLTO 8
#define WEB_INTEST 4096
#define WEB_SEGMENTO 1600
#define WEB_PERCORSO 560
#define WEB_FAT (WEB_PERCORSO + 16)
#define WEB_TMP (WEB_FAT + 8)
#define WEB_NOME 256
#define WEB_BLOCCO 8192
#define WEB_BLOCCHI_PER_GIRO 8
#ifndef WEB_ATTESA_RICHIESTA
#define WEB_ATTESA_RICHIESTA 15
#endif
#ifndef WEB_ATTESA_DATI
#define WEB_ATTESA_DATI 30
#endif
#define WEB_ATTESA_PAROLA 2
#define WEB_MUTO 2
#define WEB_MAX_VOCI 6000
#define WEB_MODIFICA_MAX (256UL * 1024UL)
#define WEB_SCOLA_MAX (512UL * 1024UL)
#define WEB_CODA_AZIONI 4
#define WEB_CANCELLA_PER_GIRO 16
#define WEB_PROFONDITA_MAX 24
#define WEB_VOCE_MAX (sizeof(((FILINFO *)0)->fname) * 6 + 300)

enum { WS_LIBERO, WS_RICHIESTA, WS_LISTA, WS_SCARICA, WS_CARICA, WS_MANDA, WS_RITARDO, WS_SCOLA, WS_CANCELLA };

struct web_cliente {
  int fd;
  int stato;
  time_t ultimo;
  unsigned n_req;
  char req[WEB_INTEST + WEB_SEGMENTO + 1];
  unsigned long long corpo_resto;
  FIL fil;
  int fil_aperto;
  DIR dir;
  int dir_aperta;
  int primo;
  int radice;
  unsigned voci;
  unsigned long long resto;
  unsigned long long tot;
  int salva;
  int esisteva;
  int ha_mtime;
  WORD mdata, mora;
  int profondita;
  const unsigned char *dati;
  unsigned out_da, out_a;
  int finito;
  char fat[WEB_FAT];
  char vol[16];
  char volf[16];
  char tmp[WEB_TMP];
  char blocco[WEB_BLOCCO];
};

struct richiesta {
  char *metodo;
  char *bersaglio;
  unsigned long long lunghezza;
  int lunghezza_ok;
  int ha_auth;
  int auth;
  int ha_x;
  int aspetta_100;
  int a_pezzi;
  unsigned corpo;
};

static int ascolto = -1;
static struct web_cliente *clienti;
static char volume_web[16] = "SD:";
static char vol_id[16] = "SD";
static char parola_web[64] = "bmc64";
static bmc_web_log_t log_web;
static bmc_web_in_uso_t in_uso_web;
static int spegni_web;


static struct bmc_web_azione coda[WEB_CODA_AZIONI];
static int coda_giri[WEB_CODA_AZIONI];
static unsigned coda_n;

static const char kTestoNome[] =
    "invalid name: no / \\ : * ? \" < > | or control characters, and no leading space or trailing space or dot\n";

static void registra(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void registra(const char *fmt, ...) {
  char riga[400];
  va_list ap;
  int n;

  if (log_web == NULL) {
    return;
  }
  n = snprintf(riga, sizeof(riga), "web ");
  va_start(ap, fmt);
  vsnprintf(riga + n, sizeof(riga) - (size_t)n, fmt, ap);
  va_end(ap);
  log_web(riga);
}

static void chiudi_presa(int *fd) {
  if (*fd >= 0) {
    bmc_sock_close(*fd);
    *fd = -1;
  }
}



static int manda_tutto(int fd, const char *p, size_t n) {
  while (n > 0) {
    ssize_t k = send(fd, p, n, 0);
    if (k <= 0) {
      return -1;
    }
    p += k;
    n -= (size_t)k;
  }
  return 0;
}





static long manda_ora(int fd, const char *p, size_t n) {
  ssize_t k;
  if (n == 0) {
    return 0;
  }
  k = send(fd, p, n, MSG_DONTWAIT);
  if (k < 0) {
    return (errno == EAGAIN || errno == EWOULDBLOCK) ? 0 : -1;
  }
  return (long)k;
}

static int in_uso(const char *fat, int cartella) {
  return in_uso_web != NULL && in_uso_web(fat, cartella);
}

static void fine_lavoro(struct web_cliente *c) {
  if (c->fil_aperto) {
    f_close(&c->fil);
    c->fil_aperto = 0;
  }
  if (c->dir_aperta) {
    f_closedir(&c->dir);
    c->dir_aperta = 0;
  }
}

static void chiudi_cliente(struct web_cliente *c) {
  if (c->fd < 0) {
    return;
  }
  fine_lavoro(c);
  chiudi_presa(&c->fd);
  c->stato = WS_LIBERO;
}


static void annulla_carica(struct web_cliente *c) {
  fine_lavoro(c);
  f_unlink(c->tmp);
  chiudi_cliente(c);
}

static const char *testo_stato(int s) {
  switch (s) {
    case 200: return "OK";
    case 202: return "Accepted";
    case 204: return "No Content";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 409: return "Conflict";
    case 411: return "Length Required";
    case 413: return "Payload Too Large";
    case 423: return "Locked";
    case 431: return "Request Header Fields Too Large";
    case 500: return "Internal Server Error";
    case 501: return "Not Implemented";
    case 503: return "Service Unavailable";
    case 507: return "Insufficient Storage";
    default: return "Error";
  }
}



static void dopo_la_risposta(struct web_cliente *c) {
  fine_lavoro(c);
  if (c->corpo_resto > 0) {
    c->resto = c->corpo_resto < WEB_SCOLA_MAX ? c->corpo_resto : WEB_SCOLA_MAX;
    c->corpo_resto = 0;
    c->ultimo = bmc_smb_monotonic_seconds();
    c->stato = WS_SCOLA;
    return;
  }
  chiudi_cliente(c);
}


static void rispondi(struct web_cliente *c, int stato, const char *tipo, const char *extra, const char *corpo, size_t n) {
  char t[600];
  const int k = snprintf(t, sizeof(t),
                         "HTTP/1.1 %d %s\r\n%sContent-Type: %s\r\nContent-Length: %lu\r\nConnection: close\r\n"
                         "Cache-Control: no-store\r\n\r\n",
                         stato, testo_stato(stato), extra != NULL ? extra : "", tipo, (unsigned long)n);
  if (k <= 0 || (size_t)k >= sizeof(t) || manda_tutto(c->fd, t, (size_t)k) != 0 ||
      (n > 0 && manda_tutto(c->fd, corpo, n) != 0)) {
    chiudi_cliente(c);
    return;
  }
  dopo_la_risposta(c);
}

static void errore(struct web_cliente *c, int stato, const char *testo) {
  rispondi(c, stato, "text/plain; charset=utf-8",
           stato == 401 ? "WWW-Authenticate: Basic realm=\"BMC64-NG Web UI - any username, the SD Card Sharing password\", "
                          "charset=\"UTF-8\"\r\n"
                        : NULL,
           testo, strlen(testo));
}

static void va_bene(struct web_cliente *c, int stato) {
  static const char ok[] = "{\"ok\":true}";
  rispondi(c, stato, "application/json", NULL, ok, sizeof(ok) - 1);
}



struct uscita {
  char *b;
  unsigned max;
  unsigned k;
  int ok;
};

static void u_testo(struct uscita *u, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void u_testo(struct uscita *u, const char *fmt, ...) {
  va_list ap;
  int n;

  if (!u->ok) {
    return;
  }
  va_start(ap, fmt);
  n = vsnprintf(u->b + u->k, u->max - u->k, fmt, ap);
  va_end(ap);
  if (n < 0 || (unsigned)n >= u->max - u->k) {
    u->ok = 0;
    return;
  }
  u->k += (unsigned)n;
}


static void u_json(struct uscita *u, const char *s) {
  if (!u->ok) {
    return;
  }
  if (u->k + 2 >= u->max) {
    u->ok = 0;
    return;
  }
  u->b[u->k++] = '"';
  for (; *s != '\0'; s++) {
    const unsigned char ch = (unsigned char)*s;
    if (u->k + 8 >= u->max) {
      u->ok = 0;
      return;
    }
    if (ch == '"' || ch == '\\') {
      u->b[u->k++] = '\\';
      u->b[u->k++] = (char)ch;
    } else if (ch == '\n') {
      u->b[u->k++] = '\\';
      u->b[u->k++] = 'n';
    } else if (ch == '\r') {
      u->b[u->k++] = '\\';
      u->b[u->k++] = 'r';
    } else if (ch == '\t') {
      u->b[u->k++] = '\\';
      u->b[u->k++] = 't';
    } else if (ch < 0x20) {
      u->k += (unsigned)snprintf(u->b + u->k, u->max - u->k, "\\u%04x", (unsigned)ch);
    } else {
      u->b[u->k++] = (char)ch;
    }
  }
  u->b[u->k++] = '"';
  u->b[u->k] = '\0';
}


static void u_data(struct uscita *u, WORD fdate, WORD ftime) {
  if (fdate == 0) {
    return;
  }
  u_testo(u, "%04u-%02u-%02uT%02u:%02u:%02u", (unsigned)(((fdate >> 9) & 0x7F) + 1980), (unsigned)((fdate >> 5) & 0x0F),
          (unsigned)(fdate & 0x1F), (unsigned)((ftime >> 11) & 0x1F), (unsigned)((ftime >> 5) & 0x3F),
          (unsigned)((ftime & 0x1F) * 2));
}



static int esa(int ch) {
  if (ch >= '0' && ch <= '9') {
    return ch - '0';
  }
  if (ch >= 'a' && ch <= 'f') {
    return ch - 'a' + 10;
  }
  if (ch >= 'A' && ch <= 'F') {
    return ch - 'A' + 10;
  }
  return -1;
}



static int decodifica(const char *s, size_t n, char *out, size_t max) {
  size_t k = 0;

  for (size_t i = 0; i < n; i++) {
    int ch = (unsigned char)s[i];
    if (ch == '+') {
      ch = ' ';
    } else if (ch == '%') {
      int a, b;
      if (i + 2 >= n || (a = esa((unsigned char)s[i + 1])) < 0 || (b = esa((unsigned char)s[i + 2])) < 0) {
        return -1;
      }
      ch = a * 16 + b;
      i += 2;
    }
    if (ch < 0x20 || ch == 0x7F || k + 1 >= max) {
      return -1;
    }
    out[k++] = (char)ch;
  }
  out[k] = '\0';
  return 0;
}


static int parametro(const char *query, const char *nome, char *out, size_t max) {
  const size_t ln = strlen(nome);
  const char *p = query;

  while (*p != '\0') {
    const char *fine = strchr(p, '&');
    const size_t l = fine != NULL ? (size_t)(fine - p) : strlen(p);
    if (l > ln && strncmp(p, nome, ln) == 0 && p[ln] == '=') {
      return decodifica(p + ln + 1, l - ln - 1, out, max) == 0 ? 0 : -1;
    }
    if (fine == NULL) {
      break;
    }
    p = fine + 1;
  }
  return 1;
}

static int valore_b64(int ch) {
  if (ch >= 'A' && ch <= 'Z') {
    return ch - 'A';
  }
  if (ch >= 'a' && ch <= 'z') {
    return ch - 'a' + 26;
  }
  if (ch >= '0' && ch <= '9') {
    return ch - '0' + 52;
  }
  if (ch == '+') {
    return 62;
  }
  if (ch == '/') {
    return 63;
  }
  return -1;
}


static int da_base64(const char *s, char *out, size_t max) {
  unsigned acc = 0;
  int bits = 0;
  size_t k = 0;

  for (; *s != '\0' && *s != '=' && *s != ' ' && *s != '\t'; s++) {
    const int v = valore_b64((unsigned char)*s);
    if (v < 0) {
      return -1;
    }
    acc = (acc << 6) | (unsigned)v;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (k + 1 >= max) {
        return -1;
      }
      out[k++] = (char)((acc >> bits) & 0xFF);
      acc &= (1u << bits) - 1u;
    }
  }
  out[k] = '\0';
  return (int)k;
}


static int auth_ok(const char *b64) {
  char dec[160];
  const int n = da_base64(b64, dec, sizeof(dec));
  const char *due, *parola;
  size_t lp, la;
  unsigned diff = 0;

  if (n < 0 || memchr(dec, '\0', (size_t)n) != NULL) {
    return 0;
  }
  due = strchr(dec, ':');
  parola = due != NULL ? due + 1 : dec;
  lp = strlen(parola);
  la = strlen(parola_web);
  if (lp != la) {
    return 0;
  }
  for (size_t i = 0; i < la; i++) {
    diff |= (unsigned)(unsigned char)(parola[i] ^ parola_web[i]);
  }
  return diff == 0;
}

static char *salta_spazi(char *s) {
  while (*s == ' ' || *s == '\t') {
    s++;
  }
  return s;
}


static int cerca_fine(const char *p, unsigned da, unsigned n) {
  for (unsigned i = da; i + 4 <= n; i++) {
    if (p[i] == '\r' && p[i + 1] == '\n' && p[i + 2] == '\r' && p[i + 3] == '\n') {
      return (int)(i + 4);
    }
  }
  return 0;
}


static int analizza(struct web_cliente *c, struct richiesta *r, unsigned fine_int) {
  char *e, *sp, *sp2, *riga;

  memset(r, 0, sizeof(*r));
  r->corpo = fine_int;
  e = strstr(c->req, "\r\n");
  if (e == NULL) {
    return -1;
  }
  *e = '\0';
  sp = strchr(c->req, ' ');
  if (sp == NULL) {
    return -1;
  }
  *sp++ = '\0';
  sp2 = strchr(sp, ' ');
  if (sp2 == NULL) {
    return -1;
  }
  *sp2++ = '\0';
  if (c->req[0] == '\0' || strlen(c->req) > 7 || *sp == '\0' || strncmp(sp2, "HTTP/1.", 7) != 0) {
    return -1;
  }
  r->metodo = c->req;
  r->bersaglio = sp;
  riga = e + 2;
  for (;;) {
    char *f = strstr(riga, "\r\n");
    char *due;
    if (f == NULL) {
      break;
    }
    *f = '\0';
    if (*riga == '\0') {
      break;
    }
    due = strchr(riga, ':');
    if (due != NULL) {
      char *valore;
      *due = '\0';
      valore = salta_spazi(due + 1);
      if (strcasecmp(riga, "authorization") == 0) {
        r->ha_auth = 1;
        if (strncasecmp(valore, "Basic ", 6) == 0) {
          r->auth = auth_ok(salta_spazi(valore + 6));
        }
      } else if (strcasecmp(riga, "content-length") == 0) {
        char *fine_num = NULL;
        errno = 0;
        r->lunghezza = strtoull(valore, &fine_num, 10);
        r->lunghezza_ok = (*valore >= '0' && *valore <= '9' && errno == 0 && *salta_spazi(fine_num) == '\0') ? 1 : -1;
      } else if (strcasecmp(riga, "expect") == 0) {
        r->aspetta_100 = strncasecmp(valore, "100-continue", 12) == 0;
      } else if (strcasecmp(riga, "x-bmc64-web") == 0) {
        r->ha_x = 1;
      } else if (strcasecmp(riga, "transfer-encoding") == 0) {
        r->a_pezzi = 1;
      }
    }
    riga = f + 2;
  }
  return 0;
}





static int pulisci(const char *in, char *out, size_t max) {
  size_t o = 1;
  const char *p = in;

  if (max < 2) {
    return -1;
  }
  if (in == NULL || in[0] == '\0') {
    strcpy(out, "/");
    return 0;
  }
  if (in[0] != '/') {
    return -1;
  }
  out[0] = '/';
  while (*p != '\0') {
    const char *seg;
    size_t l;
    while (*p == '/') {
      p++;
    }
    seg = p;
    while (*p != '\0' && *p != '/') {
      p++;
    }
    l = (size_t)(p - seg);
    if (l == 0) {
      continue;
    }
    if (l > WEB_NOME - 1) {
      return -1;
    }
    if (l == 1 && seg[0] == '.') {
      continue;
    }
    if (l == 2 && seg[0] == '.' && seg[1] == '.') {
      return -1;
    }


    while (l > 0 && (seg[l - 1] == '.' || seg[l - 1] == ' ')) {
      l--;
    }
    if (l == 0) {
      return -1;
    }
    for (size_t i = 0; i < l; i++) {
      const unsigned char ch = (unsigned char)seg[i];
      if (ch < 0x20 || ch == '\\' || ch == ':' || ch == '*' || ch == '?' || ch == '"' || ch == '<' || ch == '>' || ch == '|') {
        return -1;
      }
    }
    if (o > 1) {
      if (o + 1 >= max) {
        return -1;
      }
      out[o++] = '/';
    }
    if (o + l >= max) {
      return -1;
    }
    memcpy(out + o, seg, l);
    o += l;
  }
  out[o] = '\0';
  return 0;
}





static const char *const usb_id_nome[3] = {"USB", "USB2", "USB3"};
static const char *const usb_vol[3] = {"USB:", "USB2:", "USB3:"};


static int usb_montata(int k) {
  DIR d;
  char radice[16];
  snprintf(radice, sizeof(radice), "%s/", usb_vol[k]);
  if (f_opendir(&d, radice) != FR_OK) {
    return 0;
  }
  f_closedir(&d);
  return 1;
}



static void nome_vero(struct web_cliente *c, char *clean) {
  FILINFO fi;
  char *b = strrchr(clean, '/');

  if (b == NULL || b[1] == '\0' || f_stat(c->fat, &fi) != FR_OK || fi.fname[0] == '\0' ||
      (size_t)(b + 1 - clean) + strlen(fi.fname) >= WEB_PERCORSO) {
    return;
  }
  strcpy(b + 1, fi.fname);
  snprintf(c->fat, sizeof(c->fat), "%s%s", c->volf, clean);
}


static int bersaglio(struct web_cliente *c, const char *query, char *clean, int vuole_file) {
  char vol[24];
  char grezzo[WEB_PERCORSO];
  int p = parametro(query, "vol", vol, sizeof(vol));

  snprintf(c->vol, sizeof(c->vol), "%s", vol_id);
  snprintf(c->volf, sizeof(c->volf), "%s", volume_web);
  if (p == 0 && vol[0] != '\0' && strcmp(vol, vol_id) != 0) {
    int k;
    for (k = 0; k < 3 && strcmp(vol, usb_id_nome[k]) != 0; k++) {
    }
    if (k == 3 || !usb_montata(k)) {
      errore(c, 404, "unknown volume\n");
      return -1;
    }
    snprintf(c->vol, sizeof(c->vol), "%s", usb_id_nome[k]);
    snprintf(c->volf, sizeof(c->volf), "%s", usb_vol[k]);
  }
  p = parametro(query, "path", grezzo, sizeof(grezzo));
  if (p < 0) {
    errore(c, 400, "path too long or invalid\n");
    return -1;
  }
  if (p == 1) {
    strcpy(grezzo, "/");
  }
  if (pulisci(grezzo, clean, WEB_PERCORSO) != 0) {
    errore(c, 400, "bad path\n");
    return -1;
  }
  if (vuole_file && strcmp(clean, "/") == 0) {
    errore(c, 400, "not a file\n");
    return -1;
  }
  snprintf(c->fat, sizeof(c->fat), "%s%s", c->volf, clean);
  nome_vero(c, clean);
  return 0;
}


static int uguale_ci(const char *a, const char *b) {
  for (; *a != '\0' && *b != '\0'; a++, b++) {
    char ca = *a, cb = *b;
    if (ca >= 'A' && ca <= 'Z') {
      ca = (char)(ca + 32);
    }
    if (cb >= 'A' && cb <= 'Z') {
      cb = (char)(cb + 32);
    }
    if (ca != cb) {
      return 0;
    }
  }
  return *a == *b;
}

static int comincia_ci(const char *s, const char *inizio) {
  return strncasecmp(s, inizio, strlen(inizio)) == 0;
}

static int finisce_ci(const char *s, const char *fine) {
  const size_t ls = strlen(s), lf = strlen(fine);
  return ls >= lf && uguale_ci(s + ls - lf, fine);
}

static const char *nome_di(const char *clean) {
  const char *b = strrchr(clean, '/');
  return b != NULL ? b + 1 : clean;
}


static int e_file_di_configurazione(const char *nome) {
  static const char *const k[] = {"settings.txt",        "settings-c128.txt",     "settings-vic20.txt", "settings-plus4.txt",
                                  "settings-plus4emu.txt", "settings-pet.txt",     "wpa_supplicant.conf", "cmdline.txt",
                                  "config.txt",          "machines.txt"};
  for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); i++) {
    if (uguale_ci(nome, k[i])) {
      return 1;
    }
  }
  return 0;
}



static int e_segreto(const char *nome) {
  return uguale_ci(nome, "wpa_supplicant.conf") || uguale_ci(nome, "nas.txt") ||
         (comincia_ci(nome, "settings") && finisce_ci(nome, ".txt")) || uguale_ci(nome, "csdb.txt");
}



static int e_di_avvio(const char *nome) {
  return e_segreto(nome) || uguale_ci(nome, "config.txt") || uguale_ci(nome, "cmdline.txt") || uguale_ci(nome, "machines.txt") ||
         comincia_ci(nome, "kernel") || uguale_ci(nome, "bootcode.bin") || comincia_ci(nome, "armstub") || uguale_ci(nome, "config-pi3.txt") ||
         (comincia_ci(nome, "start") && finisce_ci(nome, ".elf")) || (comincia_ci(nome, "fixup") && finisce_ci(nome, ".dat")) ||
         finisce_ci(nome, ".dtb");
}


static int prima_cartella(const char *clean, const char *nome) {
  const char *seg = clean;
  size_t l;
  while (*seg == '/') {
    seg++;
  }
  l = strcspn(seg, "/");
  return l == strlen(nome) && strncasecmp(seg, nome, l) == 0;
}

static int in_radice(const char *clean) {
  return clean[0] == '/' && clean[1] != '\0' && strchr(clean + 1, '/') == NULL;
}



static int e_protetto(const char *clean) {
  const char *nome = nome_di(clean);

  if (prima_cartella(clean, "firmware") || prima_cartella(clean, "overlays")) {
    return 1;
  }
  if (e_file_di_configurazione(nome) || uguale_ci(nome, "bmc64.log")) {
    return 1;
  }
  return in_radice(clean) && e_di_avvio(nome);
}


static int e_modificabile(const char *clean) {
  const char *nome = nome_di(clean);
  return finisce_ci(nome, ".vkm") ? strlen(nome) > 4 : (in_radice(clean) && uguale_ci(nome, "vice.ini"));
}


static int nome_valido(const char *nome) {
  const size_t l = strlen(nome);
  if (l == 0 || l > WEB_NOME - 1 || nome[0] == ' ' || nome[l - 1] == ' ' || nome[l - 1] == '.') {
    return 0;
  }
  for (const char *p = nome; *p != '\0'; p++) {
    const unsigned char ch = (unsigned char)*p;
    if (ch < 0x20 || ch == 0x7F || ch == '/' || ch == '\\' || ch == ':' || ch == '*' || ch == '?' || ch == '"' || ch == '<' ||
        ch == '>' || ch == '|') {
      return 0;
    }
  }
  return 1;
}


static int si_avvia(const char *clean, const char *tipi) {
  const char *nome = nome_di(clean);
  const char *punto = strrchr(nome, '.');
  const char *p = tipi;
  size_t le;

  if (punto == NULL || punto[1] == '\0' || tipi == NULL) {
    return 0;
  }
  punto++;
  le = strlen(punto);
  while (*p != '\0') {
    const size_t l = strcspn(p, ",");
    if (l == le && strncasecmp(p, punto, l) == 0) {
      return 1;
    }
    p += l;
    if (*p == ',') {
      p++;
    }
  }
  return 0;
}

static int e_file(const char *fat) {
  FILINFO fi;
  return f_stat(fat, &fi) == FR_OK && !(fi.fattrib & AM_DIR);
}



static int metti_azione(int tipo, int unita, const char *percorso, int giri) {
  struct bmc_web_azione *a;

  if (coda_n >= WEB_CODA_AZIONI) {
    return -1;
  }
  a = &coda[coda_n];
  memset(a, 0, sizeof(*a));
  a->tipo = tipo;
  a->unita = unita;
  snprintf(a->percorso, sizeof(a->percorso), "%s", percorso != NULL ? percorso : "");
  coda_giri[coda_n] = giri;
  coda_n++;
  return 0;
}

int bmc_web_prendi_azione(struct bmc_web_azione *a) {
  if (coda_n == 0 || coda_giri[0] > 0) {
    return 0;
  }
  *a = coda[0];
  coda_n--;
  memmove(&coda[0], &coda[1], coda_n * sizeof(coda[0]));
  memmove(&coda_giri[0], &coda_giri[1], coda_n * sizeof(coda_giri[0]));
  return 1;
}



static const char *testo_rete(int s) {
  switch (s) {
    case 0: return "disabled";
    case 1: return "Ethernet initializing";
    case 2: return "waiting for DHCP";
    case 3: return "connected (Ethernet)";
    case 4: return "Ethernet unavailable";
    case 5: return "Ethernet init failed";
    case 6: return "Wi-Fi config missing";
    case 7: return "Wi-Fi device initializing";
    case 8: return "Wi-Fi device init failed";
    case 9: return "Wi-Fi network init failed";
    case 10: return "Wi-Fi WPA initializing";
    case 11: return "Wi-Fi WPA init failed";
    case 12: return "Wi-Fi connecting";
    case 13: return "connected (Wi-Fi)";
    case 14: return "Wi-Fi connection timeout";
    case 15: return "Wi-Fi unavailable";
    case 16: return "Wi-Fi device not initialized";
    case 17: return "Wi-Fi unsupported";
    case 18: return "Wi-Fi firmware missing";
    default: return "unknown";
  }
}



static void u_immagine(struct uscita *u, const char *nome) {
  char vol[24] = "";
  const char *percorso = nome;
  const char *due = strchr(nome, ':');
  const char *barra = strchr(nome, '/');

  if (due != NULL && (barra == NULL || due < barra) && (size_t)(due - nome) < sizeof(vol)) {
    memcpy(vol, nome, (size_t)(due - nome));
    vol[due - nome] = '\0';
    percorso = due + 1;
  } else if (nome[0] != '\0') {
    snprintf(vol, sizeof(vol), "%s", vol_id);
  }
  u_testo(u, "\"vol\":");
  u_json(u, vol);
  u_testo(u, ",\"path\":");
  u_json(u, percorso);
}


static void stato(struct web_cliente *c) {
  struct bmc_web_stato s;
  struct uscita u = {c->blocco, WEB_BLOCCO, 0, 1};
  const char *p;

  memset(&s, 0, sizeof(s));
  s.temperatura = -1;
  s.alimentazione = 0xFFFFFFFFu;
  menu_web_stato(&s);
  u_testo(&u, "{\"api_version\":1,\"hostname\":");
  u_json(&u, s.nome_rete != NULL ? s.nome_rete : "");
  u_testo(&u, ",\"version\":");
  u_json(&u, s.versione != NULL ? s.versione : "");
  u_testo(&u, ",\"machine\":");
  u_json(&u, s.macchina != NULL ? s.macchina : "");
  u_testo(&u, ",\"model\":");
  u_json(&u, s.modello != NULL ? s.modello : "");
  u_testo(&u, ",\"ip\":");
  u_json(&u, s.ip);
  u_testo(&u, ",\"net_status\":%d,\"net_text\":", s.rete);
  u_json(&u, testo_rete(s.rete));
  u_testo(&u, ",\"uptime_secs\":%lu,\"soc_temp_c\":", (unsigned long)bmc_smb_monotonic_seconds());
  if (s.temperatura > 0) {
    u_testo(&u, "%d", s.temperatura);
  } else {
    u_testo(&u, "null");
  }
  if (s.alimentazione != 0xFFFFFFFFu) {
    u_testo(&u, ",\"throttled\":%lu", (unsigned long)s.alimentazione);
  } else {
    u_testo(&u, ",\"throttled\":null");
  }

  u_testo(&u, ",\"profile_id\":\"main\",\"profile_name\":\"Main\",\"profiles_in_use\":false,\"profile_error\":\"\"");
  u_testo(&u, ",\"caps\":{\"settings\":");
  u_json(&u, s.impostazioni != NULL ? s.impostazioni : "");
  u_testo(&u, ",\"run\":[");
  p = s.avvio != NULL ? s.avvio : "";
  for (int primo = 1; *p != '\0';) {
    char tipo[16];
    const size_t l = strcspn(p, ",");
    if (l > 0 && l < sizeof(tipo)) {
      memcpy(tipo, p, l);
      tipo[l] = '\0';
      if (!primo) {
        u_testo(&u, ",");
      }
      primo = 0;
      u_json(&u, tipo);
    }
    p += l;
    if (*p == ',') {
      p++;
    }
  }
  u_testo(&u, "],\"basic\":");
  u_json(&u, s.basic != NULL ? s.basic : "");
  u_testo(&u, ",\"c64_section\":");
  u_json(&u, s.sezione_c64 != NULL ? s.sezione_c64 : "C64");
  u_testo(&u, ",\"cart_detach\":%s},\"drives\":[", s.stacca_cart ? "true" : "false");
  for (int i = 0; i < 4; i++) {
    s.disco[i][sizeof(s.disco[i]) - 1] = '\0';
    u_testo(&u, "%s{\"unit\":%d,", i == 0 ? "" : ",", 8 + i);
    u_immagine(&u, s.disco[i]);
    u_testo(&u, "}");
  }
  s.cart[sizeof(s.cart) - 1] = '\0';
  u_testo(&u, "],\"cart\":{");
  u_immagine(&u, s.cart);
  u_testo(&u, "}}");
  if (!u.ok) {
    errore(c, 500, "status encode error\n");
    return;
  }
  rispondi(c, 200, "application/json", NULL, u.b, u.k);
}


static void volumi(struct web_cliente *c) {
  char t[600];
  char radice[24];
  DWORD liberi = 0;
  FATFS *fs = NULL;
  struct uscita u = {t, sizeof(t), 0, 1};

  snprintf(radice, sizeof(radice), "%s/", volume_web);
  u_testo(&u, "{\"volumes\":[");
  if (f_getfree(radice, &liberi, &fs) == FR_OK && fs != NULL) {
    const unsigned long long grappolo = (unsigned long long)fs->csize * 512ULL;
    const unsigned long long tutti = fs->n_fatent > 2 ? (unsigned long long)fs->n_fatent - 2 : 0;
    u_testo(&u, "{\"id\":");
    u_json(&u, vol_id);
    u_testo(&u, ",\"kind\":\"sdcard\",\"total_kb\":%lu,\"free_kb\":%lu}", (unsigned long)(tutti * grappolo / 1024ULL),
            (unsigned long)((unsigned long long)liberi * grappolo / 1024ULL));
  }
  for (int k = 0; k < 3; k++) {
    if (!usb_montata(k)) {
      continue;
    }
    u_testo(&u, u.k > 13 ? ",{\"id\":" : "{\"id\":");
    u_json(&u, usb_id_nome[k]);
    u_testo(&u, ",\"kind\":\"usb\"");
    snprintf(radice, sizeof(radice), "%s/", usb_vol[k]);
    fs = NULL;
    if (f_getfree(radice, &liberi, &fs) == FR_OK && fs != NULL) {
      const unsigned long long grappolo = (unsigned long long)fs->csize * 512ULL;
      const unsigned long long tutti = fs->n_fatent > 2 ? (unsigned long long)fs->n_fatent - 2 : 0;
      u_testo(&u, ",\"total_kb\":%lu,\"free_kb\":%lu", (unsigned long)(tutti * grappolo / 1024ULL),
              (unsigned long)((unsigned long long)liberi * grappolo / 1024ULL));
    }
    u_testo(&u, "}");
  }
  u_testo(&u, "]}");
  if (!u.ok) {
    errore(c, 500, "volumes encode error\n");
    return;
  }
  rispondi(c, 200, "application/json", NULL, t, u.k);
}



static int genera_lista(struct web_cliente *c, unsigned *n_out) {
  struct uscita u = {c->blocco, WEB_BLOCCO, 0, 1};

  while (u.k + WEB_VOCE_MAX < WEB_BLOCCO) {
    FILINFO fi;
    char figlio[WEB_TMP];
    int figlio_ok, cartella;
    if (f_readdir(&c->dir, &fi) != FR_OK) {
      *n_out = u.k;
      return -1;
    }
    if (fi.fname[0] == '\0' || c->voci >= WEB_MAX_VOCI) {
      u_testo(&u, "],\"truncated\":%s}", fi.fname[0] != '\0' ? "true" : "false");
      *n_out = u.k;
      return 1;
    }
    if (strcmp(fi.fname, ".") == 0 || strcmp(fi.fname, "..") == 0) {
      continue;
    }
    cartella = (fi.fattrib & AM_DIR) != 0;
    if (!c->primo) {
      u_testo(&u, ",");
    }
    c->primo = 0;
    u_testo(&u, "{\"name\":");
    u_json(&u, fi.fname);
    u_testo(&u, ",\"size\":%llu,\"dir\":%s,\"mtime\":\"", (unsigned long long)fi.fsize, cartella ? "true" : "false");
    u_data(&u, fi.fdate, fi.ftime);
    u_testo(&u, "\"");
    figlio_ok = snprintf(figlio, sizeof(figlio), "%s%s%s", c->tmp, c->radice ? "" : "/", fi.fname) < (int)sizeof(figlio);
    if (figlio_ok && !cartella && (unsigned long long)fi.fsize <= WEB_MODIFICA_MAX && e_modificabile(figlio)) {
      u_testo(&u, ",\"edit\":true");
    }
    if (figlio_ok && e_protetto(figlio)) {
      u_testo(&u, ",\"protected\":true");
    }
    u_testo(&u, "}");
    c->voci++;
  }
  *n_out = u.ok ? u.k : 0;
  return u.ok ? 0 : -1;
}


static void avvia_lista(struct web_cliente *c, const char *query) {
  char clean[WEB_PERCORSO];
  char t[WEB_PERCORSO * 6 + 300];
  struct uscita u = {t, sizeof(t), 0, 1};
  FRESULT fr;

  if (bersaglio(c, query, clean, 0) != 0) {
    return;
  }
  if (strcmp(clean, "/") != 0) {
    FILINFO fi;
    fr = f_stat(c->fat, &fi);
    if (fr == FR_NO_FILE || fr == FR_NO_PATH || fr == FR_INVALID_NAME || (fr == FR_OK && !(fi.fattrib & AM_DIR))) {
      errore(c, 404, "no such directory\n");
      return;
    }
    if (fr != FR_OK) {
      errore(c, 500, "cannot open directory\n");
      return;
    }
  }
  fr = f_opendir(&c->dir, c->fat);
  if (fr != FR_OK) {
    errore(c, 500, "cannot open directory\n");
    return;
  }
  c->dir_aperta = 1;
  c->primo = 1;
  c->voci = 0;
  c->out_da = c->out_a = 0;
  c->finito = 0;
  c->radice = strcmp(clean, "/") == 0;
  snprintf(c->tmp, sizeof(c->tmp), "%s", clean);
  u_testo(&u, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\nCache-Control: no-store\r\n\r\n{\"vol\":");
  u_json(&u, c->vol);
  u_testo(&u, ",\"path\":");
  u_json(&u, clean);
  u_testo(&u, ",\"entries\":[");
  if (!u.ok || manda_tutto(c->fd, t, u.k) != 0) {
    chiudi_cliente(c);
    return;
  }
  c->ultimo = bmc_smb_monotonic_seconds();
  c->stato = WS_LISTA;
}

static void pct_codifica(const char *s, char *out, size_t max) {
  static const char hex[] = "0123456789ABCDEF";
  size_t k = 0;

  for (; *s != '\0' && k + 4 < max; s++) {
    const unsigned char ch = (unsigned char)*s;
    if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '.' || ch == '-' || ch == '_') {
      out[k++] = (char)ch;
    } else {
      out[k++] = '%';
      out[k++] = hex[ch >> 4];
      out[k++] = hex[ch & 15];
    }
  }
  out[k] = '\0';
}


static void scarica(struct web_cliente *c, const char *query) {
  char clean[WEB_PERCORSO];
  char sicuro[128];
  char cod[WEB_NOME * 3 + 4];
  char t[1400];
  FILINFO fi;
  const char *nome;
  unsigned si = 0;
  int k;

  if (bersaglio(c, query, clean, 1) != 0) {
    return;
  }
  nome = nome_di(clean);
  if (e_segreto(nome)) {
    errore(c, 403, "passwords and settings are not served to the browser\n");
    return;
  }
  if (f_stat(c->fat, &fi) != FR_OK || (fi.fattrib & AM_DIR) || f_open(&c->fil, c->fat, FA_READ) != FR_OK) {
    errore(c, 404, "cannot open file\n");
    return;
  }
  c->fil_aperto = 1;
  c->resto = (unsigned long long)fi.fsize;
  c->tot = 0;
  c->out_da = c->out_a = 0;
  for (const char *p = nome; *p != '\0' && si + 1 < sizeof(sicuro); p++) {
    const unsigned char ch = (unsigned char)*p;
    if (ch == '"' || ch == '\\' || ch < 0x20) {
      continue;
    }
    sicuro[si++] = ch >= 0x7F ? '_' : (char)ch;
  }
  sicuro[si] = '\0';
  if (si == 0) {
    strcpy(sicuro, "download");
  }
  pct_codifica(nome, cod, sizeof(cod));
  k = snprintf(t, sizeof(t),
               "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: %llu\r\n"
               "Content-Disposition: attachment; filename=\"%s\"; filename*=UTF-8''%s\r\n"
               "Connection: close\r\nCache-Control: no-store\r\n\r\n",
               (unsigned long long)c->resto, sicuro, cod);
  if (k <= 0 || (size_t)k >= sizeof(t) || manda_tutto(c->fd, t, (size_t)k) != 0) {
    chiudi_cliente(c);
    return;
  }
  c->ultimo = bmc_smb_monotonic_seconds();
  c->stato = WS_SCARICA;
}


static int leggi_data(const char *s, WORD *fdate, WORD *ftime) {
  unsigned a, me, g, o, mi, se;
  if (sscanf(s, "%4u-%2u-%2uT%2u:%2u:%2u", &a, &me, &g, &o, &mi, &se) != 6 || a < 1980 || a > 2107 || me < 1 || me > 12 ||
      g < 1 || g > 31 || o > 23 || mi > 59 || se > 59) {
    return -1;
  }
  *fdate = (WORD)(((a - 1980) << 9) | (me << 5) | g);
  *ftime = (WORD)((o << 11) | (mi << 5) | (se / 2));
  return 0;
}


static void finisci_carica(struct web_cliente *c) {
  FRESULT fr = f_close(&c->fil);
  char risposta[64];

  c->fil_aperto = 0;
  c->corpo_resto = 0;
  if (fr != FR_OK) {
    f_unlink(c->tmp);
    errore(c, 507, "write failed (disk full?)\n");
    return;
  }
  if (in_uso(c->fat, 0)) {
    f_unlink(c->tmp);
    errore(c, 423, "the emulator is using that file\n");
    return;
  }
  {


    FILINFO nuovo;
    if (f_stat(c->tmp, &nuovo) != FR_OK) {
      registra("caricato ma il temporaneo non c'e' piu': %s", c->tmp);
      errore(c, 409, "the uploaded file is gone, the old one was not touched\n");
      return;
    }
  }
  if (c->salva) {
    char bak[WEB_TMP];
    snprintf(bak, sizeof(bak), "%s.bak", c->fat);

    if (c->esisteva) {
      f_unlink(bak);
      if (f_rename(c->fat, bak) != FR_OK) {
        f_unlink(c->tmp);
        errore(c, 500, "cannot back up the existing file\n");
        return;
      }
    }
    if (f_rename(c->tmp, c->fat) != FR_OK) {
      if (c->esisteva) {
        f_rename(bak, c->fat);
      }
      f_unlink(c->tmp);
      errore(c, 500, "cannot finalise save\n");
      return;
    }
    registra("salvato %s: %llu byte", c->fat, c->tot);
  } else {


    char via[WEB_TMP + 8];
    FILINFO fv;
    int da_parte = 0;
    snprintf(via, sizeof(via), "%s.old~", c->tmp);
    if (f_stat(c->fat, &fv) == FR_OK) {
      f_unlink(via);
      da_parte = f_rename(c->fat, via) == FR_OK;
      if (!da_parte) {
        f_unlink(c->fat);
      }
    }
    const FRESULT messo = f_rename(c->tmp, c->fat);
    if (da_parte) {
      if (messo == FR_OK) {
        f_unlink(via);
      } else {
        f_rename(via, c->fat);
      }
    }
    if (messo != FR_OK) {
      f_unlink(c->tmp);
      registra("caricato ma non rinominato: %s", c->fat);
      errore(c, 500, "cannot finalise upload\n");
      return;
    }
    if (c->ha_mtime) {
      FILINFO fi;
      memset(&fi, 0, sizeof(fi));
      fi.fdate = c->mdata;
      fi.ftime = c->mora;
      f_utime(c->fat, &fi);
    }
    registra("caricato %s: %llu byte", c->fat, c->tot);
  }
  snprintf(risposta, sizeof(risposta), "{\"ok\":true,\"size\":%llu}", c->tot);
  rispondi(c, 200, "application/json", NULL, risposta, strlen(risposta));
}


static void carica(struct web_cliente *c, const struct richiesta *r, const char *query, int salva) {
  char clean[WEB_PERCORSO];
  char valore[24];
  FILINFO fi;
  UINT scritti = 0;
  unsigned gia;
  int c_e;

  if (bersaglio(c, query, clean, 1) != 0) {
    return;
  }
  if (salva && (!e_modificabile(clean) || (in_radice(clean) && e_di_avvio(nome_di(clean))))) {
    errore(c, 403, "that file cannot be edited\n");
    return;
  }
  if (r->a_pezzi || r->lunghezza_ok != 1) {
    errore(c, 411, "Content-Length header required\n");
    return;
  }
  if (salva ? r->lunghezza > WEB_MODIFICA_MAX : r->lunghezza > 0xFFFFFFFFULL) {
    errore(c, 413, salva ? "file too large to edit\n" : "a FAT32 file is 4 GB at most\n");
    return;
  }
  if (!salva && e_protetto(clean)) {
    errore(c, 403, "that path is protected\n");
    return;
  }
  if (in_uso(c->fat, 0)) {
    errore(c, 423, "that file is in use (the emulator, another PC or another upload)\n");
    return;
  }
  c_e = f_stat(c->fat, &fi) == FR_OK;
  if (c_e && (fi.fattrib & AM_DIR)) {
    errore(c, 409, "target is a directory\n");
    return;
  }
  if (c_e && !salva && !(parametro(query, "overwrite", valore, sizeof(valore)) == 0 && valore[0] == '1')) {
    errore(c, 409, "file exists\n");
    return;
  }
  if (strlen(c->fat) + 6 > sizeof(c->tmp)) {
    errore(c, 400, "path too long\n");
    return;
  }
  c->ha_mtime = !salva && parametro(query, "mtime", valore, sizeof(valore)) == 0 && leggi_data(valore, &c->mdata, &c->mora) == 0;
  c->salva = salva;
  c->esisteva = c_e;
  snprintf(c->tmp, sizeof(c->tmp), "%s.part", c->fat);
  if (f_open(&c->fil, c->tmp, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) {
    errore(c, 500, "cannot create file\n");
    return;
  }
  c->fil_aperto = 1;
  c->tot = 0;
  c->resto = r->lunghezza;
  if (r->aspetta_100) {
    static const char continua[] = "HTTP/1.1 100 Continue\r\n\r\n";
    manda_tutto(c->fd, continua, sizeof(continua) - 1);
  }
  gia = c->n_req - r->corpo;
  if ((unsigned long long)gia > c->resto) {
    gia = (unsigned)c->resto;
  }
  if (gia > 0) {
    if (salva && memchr(c->req + r->corpo, '\0', gia) != NULL) {
      fine_lavoro(c);
      f_unlink(c->tmp);
      c->corpo_resto = c->resto - gia;
      errore(c, 400, "not a text file\n");
      return;
    }
    if (f_write(&c->fil, c->req + r->corpo, gia, &scritti) != FR_OK || scritti != gia) {
      fine_lavoro(c);
      f_unlink(c->tmp);
      c->corpo_resto = c->resto - gia;
      errore(c, 507, "write failed (disk full?)\n");
      return;
    }
    c->resto -= gia;
    c->tot += gia;
  }
  c->corpo_resto = c->resto;
  c->ultimo = bmc_smb_monotonic_seconds();
  if (c->resto == 0) {
    finisci_carica(c);
    return;
  }
  c->stato = WS_CARICA;
}




static int cancella_un_po(struct web_cliente *c) {
  unsigned fatte = 0;

  while (fatte < WEB_CANCELLA_PER_GIRO) {
    DIR d;
    FILINFO fi;
    int entra = 0;
    if (f_opendir(&d, c->tmp) != FR_OK) {
      return -1;
    }
    for (;;) {
      char figlio[WEB_TMP];
      if (f_readdir(&d, &fi) != FR_OK) {
        f_closedir(&d);
        return -1;
      }
      if (fi.fname[0] == '\0') {
        break;
      }
      if (strcmp(fi.fname, ".") == 0 || strcmp(fi.fname, "..") == 0) {
        continue;
      }
      if (snprintf(figlio, sizeof(figlio), "%s/%s", c->tmp, fi.fname) >= (int)sizeof(figlio)) {
        f_closedir(&d);
        return -1;
      }
      if (fi.fattrib & AM_DIR) {
        if (c->profondita >= WEB_PROFONDITA_MAX) {
          f_closedir(&d);
          return -1;
        }
        strcpy(c->tmp, figlio);
        c->profondita++;
        entra = 1;
        break;
      }
      if (in_uso(figlio, 0) || f_unlink(figlio) != FR_OK) {
        f_closedir(&d);
        return -1;
      }
      c->voci++;
      if (++fatte >= WEB_CANCELLA_PER_GIRO) {
        f_closedir(&d);
        return 0;
      }
    }
    f_closedir(&d);
    if (entra) {
      continue;
    }
    if (f_unlink(c->tmp) != FR_OK) {
      return -1;
    }
    c->voci++;
    fatte++;
    if (c->profondita == 0) {
      return 1;
    }
    *strrchr(c->tmp, '/') = '\0';
    c->profondita--;
  }
  return 0;
}


static void cancella(struct web_cliente *c, const char *query) {
  char clean[WEB_PERCORSO];
  char valore[8];
  FILINFO fi;
  FRESULT fr;
  int c_e;

  if (bersaglio(c, query, clean, 1) != 0) {
    return;
  }
  if (e_protetto(clean)) {
    errore(c, 403, "that path is protected\n");
    return;
  }
  c_e = f_stat(c->fat, &fi) == FR_OK;
  if (c_e && in_uso(c->fat, (fi.fattrib & AM_DIR) ? 1 : 0)) {
    errore(c, 423, "that is in use (the emulator, another PC or an upload)\n");
    return;
  }

  if (c_e && (fi.fattrib & AM_DIR) && parametro(query, "recursive", valore, sizeof(valore)) == 0 && valore[0] == '1') {
    snprintf(c->tmp, sizeof(c->tmp), "%s", c->fat);
    c->profondita = 0;
    c->voci = 0;
    c->ultimo = bmc_smb_monotonic_seconds();
    c->stato = WS_CANCELLA;
    return;
  }
  fr = f_unlink(c->fat);
  if (fr == FR_NO_FILE || fr == FR_NO_PATH || fr == FR_INVALID_NAME) {
    errore(c, 404, "no such file\n");
    return;
  }
  if (fr == FR_DENIED) {
    errore(c, 409, "cannot delete (directory not empty or read-only)\n");
    return;
  }
  if (fr == FR_LOCKED) {
    errore(c, 423, "the file is in use\n");
    return;
  }
  if (fr != FR_OK) {
    errore(c, 500, "delete failed\n");
    return;
  }
  registra("cancellato %s", c->fat);
  va_bene(c, 200);
}


static void nuova_cartella(struct web_cliente *c, const char *query) {
  char clean[WEB_PERCORSO];
  FILINFO fi;
  FRESULT fr;

  if (bersaglio(c, query, clean, 1) != 0) {
    return;
  }
  if (!nome_valido(nome_di(clean))) {
    errore(c, 400, kTestoNome);
    return;
  }
  if (e_protetto(clean)) {
    errore(c, 403, "that path is protected\n");
    return;
  }
  if (f_stat(c->fat, &fi) == FR_OK) {
    errore(c, 409, "already exists\n");
    return;
  }
  fr = f_mkdir(c->fat);
  if (fr == FR_EXIST) {
    errore(c, 409, "already exists\n");
    return;
  }
  if (fr == FR_NO_PATH || fr == FR_NO_FILE) {
    errore(c, 404, "parent folder not found\n");
    return;
  }
  if (fr == FR_INVALID_NAME) {
    errore(c, 400, kTestoNome);
    return;
  }
  if (fr != FR_OK) {
    errore(c, 500, "cannot create folder\n");
    return;
  }
  registra("cartella nuova %s", c->fat);
  va_bene(c, 200);
}


static void rinomina(struct web_cliente *c, const char *query) {
  char clean[WEB_PERCORSO];
  char nuovo[WEB_NOME];
  char nuovo_clean[WEB_PERCORSO];
  char nuovo_fat[WEB_FAT];
  const char *vecchio;
  FILINFO fi;
  FRESULT fr;
  int uguale, solo_maiuscole;

  if (bersaglio(c, query, clean, 1) != 0) {
    return;
  }
  if (parametro(query, "to", nuovo, sizeof(nuovo)) != 0 || !nome_valido(nuovo)) {
    errore(c, 400, kTestoNome);
    return;
  }
  vecchio = nome_di(clean);
  if (snprintf(nuovo_clean, sizeof(nuovo_clean), "%.*s/%s", (int)(vecchio - 1 - clean), clean, nuovo) >= (int)sizeof(nuovo_clean)) {
    errore(c, 400, "path too long\n");
    return;
  }

  if (e_protetto(clean) || e_protetto(nuovo_clean)) {
    errore(c, 403, "that path is protected\n");
    return;
  }
  if (e_segreto(vecchio)) {
    errore(c, 403, "passwords and settings are not served to the browser\n");
    return;
  }
  if (f_stat(c->fat, &fi) != FR_OK) {
    errore(c, 404, "no such file\n");
    return;
  }
  if (in_uso(c->fat, (fi.fattrib & AM_DIR) ? 1 : 0)) {
    errore(c, 423, "that is in use (the emulator, another PC or an upload)\n");
    return;
  }
  if (snprintf(nuovo_fat, sizeof(nuovo_fat), "%s%s", c->volf, nuovo_clean) >= (int)sizeof(nuovo_fat)) {
    errore(c, 400, "path too long\n");
    return;
  }
  uguale = strcmp(vecchio, nuovo) == 0;
  solo_maiuscole = !uguale && uguale_ci(vecchio, nuovo);
  if (!uguale && !solo_maiuscole && f_stat(nuovo_fat, &fi) == FR_OK) {
    errore(c, 409, "already exists\n");
    return;
  }
  fr = uguale ? FR_OK : f_rename(c->fat, nuovo_fat);
  if (fr == FR_EXIST) {
    errore(c, 409, "already exists\n");
    return;
  }
  if (fr == FR_NO_FILE || fr == FR_NO_PATH) {
    errore(c, 404, "no such file\n");
    return;
  }
  if (fr != FR_OK) {
    errore(c, 500, "rename failed\n");
    return;
  }
  registra("rinominato %s in %s", c->fat, nuovo);
  va_bene(c, 200);
}


static void avvia(struct web_cliente *c, const char *query) {
  char clean[WEB_PERCORSO];
  struct bmc_web_stato s;

  if (bersaglio(c, query, clean, 1) != 0) {
    return;
  }
  memset(&s, 0, sizeof(s));
  menu_web_stato(&s);
  if (!si_avvia(clean, s.avvio)) {
    errore(c, 400, "not an autostartable file type\n");
    return;
  }
  if (!e_file(c->fat)) {
    errore(c, 404, "no such file\n");
    return;
  }
  if (metti_azione(BMC_WEB_AZ_AVVIA, 0, c->fat, 2) != 0) {
    errore(c, 503, "too many requests waiting\n");
    return;
  }
  registra("autostart %s", c->fat);
  va_bene(c, 202);
}


static int unita_di(const char *query) {
  char t[4];
  int u = 0;
  if (parametro(query, "unit", t, sizeof(t)) != 0 || t[0] == '\0') {
    return -1;
  }
  for (const char *p = t; *p != '\0'; p++) {
    if (*p < '0' || *p > '9') {
      return -1;
    }
    u = u * 10 + (*p - '0');
  }
  return (u >= 8 && u <= 11) ? u : -1;
}



static void attacca(struct web_cliente *c, const char *query) {
  char clean[WEB_PERCORSO];
  const int u = unita_di(query);

  if (u < 0) {
    errore(c, 400, "unit must be 8 to 11\n");
    return;
  }
  if (bersaglio(c, query, clean, 1) != 0) {
    return;
  }
  if (!e_file(c->fat)) {
    errore(c, 404, "no such file\n");
    return;
  }
  if (metti_azione(BMC_WEB_AZ_ATTACCA, u, c->fat, 0) != 0) {
    errore(c, 503, "too many drive requests waiting\n");
    return;
  }
  registra("attacca %s all'unita' %d", c->fat, u);
  va_bene(c, 202);
}


static void stacca(struct web_cliente *c, const char *query, int cartuccia) {
  int u = 0;

  if (cartuccia) {
    struct bmc_web_stato s;
    memset(&s, 0, sizeof(s));
    menu_web_stato(&s);
    if (!s.stacca_cart) {
      errore(c, 501, "not supported on this machine\n");
      return;
    }
  } else {
    u = unita_di(query);
    if (u < 0) {
      errore(c, 400, "unit must be 8 to 11\n");
      return;
    }
  }
  if (metti_azione(cartuccia ? BMC_WEB_AZ_STACCA_CART : BMC_WEB_AZ_STACCA, u, "", 0) != 0) {
    errore(c, 503, "too many drive requests waiting\n");
    return;
  }
  if (cartuccia) {
    registra("stacca la cartuccia");
  } else {
    registra("stacca l'unita' %d", u);
  }
  va_bene(c, 202);
}


static void comando(struct web_cliente *c, int tipo, int giri, const char *cosa) {
  if (metti_azione(tipo, 0, "", giri) != 0) {
    errore(c, 503, "too many requests waiting\n");
    return;
  }
  registra("%s chiesto dal browser", cosa);
  va_bene(c, 202);
}

static const struct bmc_web_pagina *trova_pagina(const char *percorso) {
  for (unsigned i = 0; i < bmc_web_pagine_quante; i++) {
    if (strcmp(bmc_web_pagine[i].percorso, percorso) == 0) {
      return &bmc_web_pagine[i];
    }
  }
  return NULL;
}


static void manda_pagina(struct web_cliente *c, const struct bmc_web_pagina *p) {
  char t[300];
  const int k = snprintf(t, sizeof(t),
                         "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n"
                         "Cache-Control: no-store\r\n\r\n",
                         p->tipo, p->lunghezza);
  if (k <= 0 || (size_t)k >= sizeof(t) || manda_tutto(c->fd, t, (size_t)k) != 0) {
    chiudi_cliente(c);
    return;
  }
  c->dati = p->dati;
  c->resto = p->lunghezza;
  c->ultimo = bmc_smb_monotonic_seconds();
  c->stato = WS_MANDA;
}

static void instrada(struct web_cliente *c, struct richiesta *r) {
  const int e_get = strcmp(r->metodo, "GET") == 0;
  const int e_post = strcmp(r->metodo, "POST") == 0;
  const char *query = "";
  const char *b = r->bersaglio;
  char *q = strchr(r->bersaglio, '?');

  if (q != NULL) {
    *q = '\0';
    query = q + 1;
  }
  if (e_get && strcmp(b, "/favicon.ico") == 0) {
    rispondi(c, 204, "text/plain", NULL, "", 0);
    return;
  }
  if (!r->auth) {
    if (r->ha_auth) {
      registra("parola sbagliata");
      c->ultimo = bmc_smb_monotonic_seconds();
      c->stato = WS_RITARDO;
      return;
    }
    errore(c, 401, "authentication required\n");
    return;
  }
  if (!e_get && !e_post) {
    errore(c, 405, "method not allowed\n");
    return;
  }
  if (e_post && !r->ha_x) {
    errore(c, 403, "missing X-BMC64-Web header\n");
    return;
  }
  if (e_get) {
    const struct bmc_web_pagina *p;
    if (strcmp(b, "/api/status") == 0) {
      stato(c);
    } else if (strcmp(b, "/api/volumes") == 0) {
      volumi(c);
    } else if (strcmp(b, "/api/fs/list") == 0) {
      avvia_lista(c, query);
    } else if (strcmp(b, "/api/fs/download") == 0) {
      scarica(c, query);
    } else if ((p = trova_pagina(b)) != NULL) {
      manda_pagina(c, p);
    } else {
      errore(c, 404, "not found\n");
    }
    return;
  }
  if (strcmp(b, "/api/fs/upload") == 0) {
    carica(c, r, query, 0);
  } else if (strcmp(b, "/api/fs/save") == 0) {
    carica(c, r, query, 1);
  } else if (strcmp(b, "/api/fs/delete") == 0) {
    cancella(c, query);
  } else if (strcmp(b, "/api/fs/mkdir") == 0) {
    nuova_cartella(c, query);
  } else if (strcmp(b, "/api/fs/rename") == 0) {
    rinomina(c, query);
  } else if (strcmp(b, "/api/fs/autostart") == 0) {
    avvia(c, query);
  } else if (strcmp(b, "/api/drive/attach") == 0) {
    attacca(c, query);
  } else if (strcmp(b, "/api/drive/detach") == 0) {
    stacca(c, query, 0);
  } else if (strcmp(b, "/api/cart/detach") == 0) {
    stacca(c, query, 1);
  } else if (strcmp(b, "/api/reset") == 0) {
    comando(c, BMC_WEB_AZ_RESET, 0, "hard reset");
  } else if (strcmp(b, "/api/reboot") == 0) {
    comando(c, BMC_WEB_AZ_RIAVVIA, 2, "riavvio");
  } else if (strcmp(b, "/api/shutdown") == 0) {
    comando(c, BMC_WEB_AZ_SPEGNI, 2, "spegnimento");
  } else if (strcmp(b, "/api/webui/disable") == 0) {
    registra("WebUI spenta dal browser");
    spegni_web = 1;
    va_bene(c, 200);
  } else {
    errore(c, 404, "not found\n");
  }
}



static int presa_in_ascolto(unsigned short porta) {
  struct sockaddr_in a;
  int fd = socket(AF_INET, SOCK_STREAM, 0);

  if (fd < 0) {
    return -1;
  }
#ifndef BMC_SOCK_CIRCLE
  {
    int si = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &si, sizeof(si));
  }
#endif
  memset(&a, 0, sizeof(a));
  a.sin_family = AF_INET;
  a.sin_port = htons(porta);
  a.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(fd, (struct sockaddr *)&a, sizeof(a)) != 0 || listen(fd, WEB_CODA_ASCOLTO) != 0) {
    bmc_sock_close(fd);
    return -1;
  }
  return fd;
}

static void metti(int fd, fd_set *s, int *maxfd) {
  if (fd >= 0) {
    FD_SET(fd, s);
    if (fd > *maxfd) {
      *maxfd = fd;
    }
  }
}

static void chiudi_tutto(void) {
  if (clienti != NULL) {
    for (int i = 0; i < WEB_CLIENTI; i++) {
      struct web_cliente *c = &clienti[i];
      if (c->fd >= 0) {
        if (c->stato == WS_CARICA) {
          annulla_carica(c);
        } else {
          if (c->stato == WS_CANCELLA) {
            registra("cancellazione interrotta: %s (%u voci tolte)", c->fat, c->voci);
          }
          chiudi_cliente(c);
        }
      }
    }
    free(clienti);
    clienti = NULL;
  }
  coda_n = 0;
}



int bmc_web_tiene(const char *fat, int cartella) {
  const size_t n = strlen(fat);
  int i;
  for (i = 0; clienti != NULL && i < WEB_CLIENTI; i++) {
    const struct web_cliente *c = &clienti[i];
    if (c->fd < 0 || !c->fil_aperto) {
      continue;
    }
    if (strncasecmp(c->fat, fat, n) == 0 && (c->fat[n] == '\0' || (cartella && c->fat[n] == '/'))) {
      return 1;
    }
    if (c->stato == WS_CARICA && strcasecmp(c->tmp, fat) == 0) {
      return 1;
    }
  }
  return 0;
}

int bmc_web_apri(const unsigned char ip[4], unsigned short porta, const char *volume, const char *utente, const char *parola,
                 bmc_web_log_t log, bmc_web_in_uso_t in_uso_cb) {
  size_t l;

  (void)ip;
  (void)utente;
  bmc_web_chiudi();
  snprintf(volume_web, sizeof(volume_web), "%s", volume != NULL ? volume : "SD:");
  snprintf(vol_id, sizeof(vol_id), "%s", volume_web);
  l = strlen(vol_id);
  if (l > 0 && vol_id[l - 1] == ':') {
    vol_id[l - 1] = '\0';
  }
  snprintf(parola_web, sizeof(parola_web), "%s", parola != NULL ? parola : "bmc64");
  log_web = log;
  in_uso_web = in_uso_cb;
  spegni_web = 0;
  coda_n = 0;
  clienti = (struct web_cliente *)calloc(WEB_CLIENTI, sizeof(struct web_cliente));
  if (clienti == NULL) {
    registra("niente memoria per i clienti");
    return -1;
  }
  for (int i = 0; i < WEB_CLIENTI; i++) {
    clienti[i].fd = -1;
  }
  ascolto = presa_in_ascolto(porta);
  if (ascolto < 0) {
    registra("la porta %u non si apre (%d)", (unsigned)porta, errno);
    free(clienti);
    clienti = NULL;
    return -1;
  }
  registra("in ascolto sulla porta %u (le pagine di BMC64 v5.6.0, %u file)", (unsigned)porta, bmc_web_pagine_quante);
  return 0;
}

int bmc_web_in_ascolto(void) {
  return ascolto >= 0;
}




static struct web_cliente *posto_libero(int prendi, time_t ora) {
  struct web_cliente *muto = NULL;

  for (int i = 0; i < WEB_CLIENTI; i++) {
    struct web_cliente *c = &clienti[i];
    if (c->fd < 0) {
      return c;
    }
    if (muto == NULL && c->stato == WS_RICHIESTA && c->n_req == 0 && ora - c->ultimo >= WEB_MUTO) {
      muto = c;
    }
  }
  if (muto != NULL && prendi) {
    chiudi_cliente(muto);
  }
  return muto;
}

void bmc_web_fdset(fd_set *rfds, fd_set *wfds, int *maxfd) {
  if (ascolto < 0 || clienti == NULL) {
    return;
  }
  if (posto_libero(0, bmc_smb_monotonic_seconds()) != NULL) {
    metti(ascolto, rfds, maxfd);
  }
  for (int i = 0; i < WEB_CLIENTI; i++) {
    const struct web_cliente *c = &clienti[i];
    if (c->fd < 0) {
      continue;
    }
    switch (c->stato) {
      case WS_LISTA:
      case WS_SCARICA:
      case WS_MANDA:
      case WS_CANCELLA:
        metti(c->fd, wfds, maxfd);
        break;
      case WS_RITARDO:
        break;
      default:
        metti(c->fd, rfds, maxfd);
        break;
    }
  }
}

static void leggi_richiesta(struct web_cliente *c, time_t ora) {
  const ssize_t k = recv(c->fd, c->req + c->n_req, sizeof(c->req) - 1 - c->n_req, MSG_DONTWAIT);
  unsigned da;
  int fine;

  if (k == 0 || (k < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) {
    chiudi_cliente(c);
    return;
  }
  if (k < 0) {
    return;
  }
  da = c->n_req >= 3 ? c->n_req - 3 : 0;
  c->n_req += (unsigned)k;
  c->req[c->n_req] = '\0';
  c->ultimo = ora;
  fine = cerca_fine(c->req, da, c->n_req);
  if (fine > WEB_INTEST || (fine == 0 && c->n_req >= WEB_INTEST)) {
    errore(c, 431, "request too large\n");
  } else if (fine > 0) {
    struct richiesta r;
    const unsigned gia = c->n_req - (unsigned)fine;
    if (analizza(c, &r, (unsigned)fine) != 0) {
      errore(c, 400, "bad request line\n");
      return;
    }

    c->corpo_resto = (r.lunghezza_ok == 1 && !r.aspetta_100 && r.lunghezza > gia) ? r.lunghezza - gia : 0;
    instrada(c, &r);
  }
}


static int scarica_un_po(struct web_cliente *c, time_t ora) {
  for (int b = 0; b < WEB_BLOCCHI_PER_GIRO; b++) {
    long k;
    if (c->out_da == c->out_a) {
      UINT letti = 0;
      UINT voglio;
      if (c->resto == 0) {
        return 1;
      }
      voglio = c->resto < WEB_BLOCCO ? (UINT)c->resto : (UINT)WEB_BLOCCO;
      if (f_read(&c->fil, c->blocco, voglio, &letti) != FR_OK || letti == 0) {
        return -2;
      }
      c->out_da = 0;
      c->out_a = letti;
      c->resto -= letti;
    }
    k = manda_ora(c->fd, c->blocco + c->out_da, c->out_a - c->out_da);
    if (k < 0) {
      return -1;
    }
    if (k > 0) {
      c->out_da += (unsigned)k;
      c->tot += (unsigned long long)k;
      c->ultimo = ora;
    }
    if (c->out_da < c->out_a) {
      return 0;
    }
  }
  return (c->resto == 0 && c->out_da == c->out_a) ? 1 : 0;
}


static int lista_un_po(struct web_cliente *c, time_t ora) {
  for (int b = 0; b < WEB_BLOCCHI_PER_GIRO; b++) {
    long k;
    if (c->out_da == c->out_a) {
      unsigned n = 0;
      int r;
      if (c->finito) {
        return 1;
      }
      r = genera_lista(c, &n);
      if (r < 0) {
        return -1;
      }
      c->finito = r == 1;
      c->out_da = 0;
      c->out_a = n;
      if (n == 0) {
        continue;
      }
    }
    k = manda_ora(c->fd, c->blocco + c->out_da, c->out_a - c->out_da);
    if (k < 0) {
      return -1;
    }
    if (k > 0) {
      c->out_da += (unsigned)k;
      c->ultimo = ora;
    }
    if (c->out_da < c->out_a) {
      return 0;
    }
  }
  return (c->finito && c->out_da == c->out_a) ? 1 : 0;
}


static int pagina_un_po(struct web_cliente *c, time_t ora) {
  for (int b = 0; b < WEB_BLOCCHI_PER_GIRO && c->resto > 0; b++) {
    const size_t n = c->resto < WEB_BLOCCO ? (size_t)c->resto : (size_t)WEB_BLOCCO;
    const long k = manda_ora(c->fd, (const char *)c->dati, n);
    if (k < 0) {
      return -1;
    }
    if (k == 0) {
      return 0;
    }
    c->dati += k;
    c->resto -= (unsigned long long)k;
    c->ultimo = ora;
    if ((size_t)k < n) {
      return 0;
    }
  }
  return c->resto == 0 ? 1 : 0;
}



static int prendi_un_po(struct web_cliente *c) {
  for (int b = 0; b < WEB_BLOCCHI_PER_GIRO && c->resto > 0; b++) {
    const size_t voglio = c->resto < WEB_BLOCCO ? (size_t)c->resto : (size_t)WEB_BLOCCO;
    const ssize_t k = recv(c->fd, c->blocco, voglio, MSG_DONTWAIT);
    UINT scritti = 0;
    if (k == 0) {
      return -1;
    }
    if (k < 0) {
      return (errno == EAGAIN || errno == EWOULDBLOCK) ? 0 : -1;
    }
    c->ultimo = bmc_smb_monotonic_seconds();
    c->resto -= (unsigned long long)k;
    if (c->salva && memchr(c->blocco, '\0', (size_t)k) != NULL) {
      return -3;
    }
    if (f_write(&c->fil, c->blocco, (UINT)k, &scritti) != FR_OK || scritti != (UINT)k) {
      return -2;
    }
    c->tot += (unsigned long long)k;
  }
  return c->resto == 0 ? 1 : 0;
}


static int scola(struct web_cliente *c) {
  for (int b = 0; b < WEB_BLOCCHI_PER_GIRO && c->resto > 0; b++) {
    const size_t voglio = c->resto < WEB_BLOCCO ? (size_t)c->resto : (size_t)WEB_BLOCCO;
    const ssize_t k = recv(c->fd, c->blocco, voglio, MSG_DONTWAIT);
    if (k == 0) {
      return 1;
    }
    if (k < 0) {
      return (errno == EAGAIN || errno == EWOULDBLOCK) ? 0 : -1;
    }
    c->ultimo = bmc_smb_monotonic_seconds();
    c->resto -= (unsigned long long)k;
  }
  return c->resto == 0 ? 1 : 0;
}

static void servi_cliente(struct web_cliente *c, fd_set *rfds, fd_set *wfds, time_t ora) {
  switch (c->stato) {
    case WS_RICHIESTA:
      if (FD_ISSET(c->fd, rfds)) {
        leggi_richiesta(c, ora);
      }
      if (c->fd >= 0 && c->stato == WS_RICHIESTA && ora - c->ultimo > WEB_ATTESA_RICHIESTA) {
        chiudi_cliente(c);
      }
      break;
    case WS_LISTA:
    case WS_SCARICA:
    case WS_MANDA:
      if (FD_ISSET(c->fd, wfds)) {
        const int r = c->stato == WS_LISTA ? lista_un_po(c, ora) : c->stato == WS_SCARICA ? scarica_un_po(c, ora) : pagina_un_po(c, ora);
        if (r != 0) {
          if (r < 0 && c->stato == WS_SCARICA) {
            registra("scaricamento interrotto (%d): %s", r, c->fat);
          }
          chiudi_cliente(c);
        }
      } else if (ora - c->ultimo > WEB_ATTESA_DATI) {
        registra("il browser non prende piu' i dati: chiuso");
        chiudi_cliente(c);
      }
      break;
    case WS_CARICA: {

      const int r = prendi_un_po(c);
      if (r == 1) {
        finisci_carica(c);
      } else if (r == -2 || r == -3) {
        if (r == -2) {
          registra("caricamento: la scheda non scrive piu' (%s)", c->fat);
        }
        fine_lavoro(c);
        f_unlink(c->tmp);
        c->corpo_resto = c->resto;
        errore(c, r == -2 ? 507 : 400, r == -2 ? "write failed (disk full?)\n" : "not a text file\n");
      } else if (r < 0) {
        registra("caricamento interrotto: %s", c->fat);
        annulla_carica(c);
      } else if (ora - c->ultimo > WEB_ATTESA_DATI) {
        registra("caricamento fermo: %s", c->fat);
        fine_lavoro(c);
        f_unlink(c->tmp);
        c->corpo_resto = 0;
        errore(c, 400, "upload truncated\n");
      }
      break;
    }
    case WS_RITARDO:
      if (ora - c->ultimo >= WEB_ATTESA_PAROLA) {
        errore(c, 401, "authentication required\n");
      }
      break;
    case WS_SCOLA:
      if (FD_ISSET(c->fd, rfds)) {
        if (scola(c) != 0) {
          chiudi_cliente(c);
        }
      } else if (ora - c->ultimo > WEB_ATTESA_DATI) {
        chiudi_cliente(c);
      }
      break;
    case WS_CANCELLA:
      if (FD_ISSET(c->fd, wfds)) {
        const int r = cancella_un_po(c);
        if (r == 1) {
          registra("cancellata %s (%u voci)", c->fat, c->voci);
          va_bene(c, 200);
        } else if (r < 0) {
          char t[200];
          registra("cancellazione fermata: %s (%u voci tolte)", c->fat, c->voci);
          snprintf(t, sizeof(t),
                   "could not delete everything (a file may be read-only): %u item%s removed, the rest of the folder is still "
                   "there\n",
                   c->voci, c->voci == 1 ? "" : "s");
          errore(c, 409, t);
        }
      }
      break;
    default:
      break;
  }
}

void bmc_web_servi(fd_set *rfds, fd_set *wfds) {
  time_t ora;

  if (ascolto < 0 || clienti == NULL) {
    return;
  }
  ora = bmc_smb_monotonic_seconds();
  for (int i = 0; i < WEB_CLIENTI; i++) {
    struct web_cliente *c = &clienti[i];
    if (c->fd >= 0) {
      servi_cliente(c, rfds, wfds, ora);
    }
  }
  if (FD_ISSET(ascolto, rfds)) {
    struct sockaddr_in a;
    socklen_t l = sizeof(a);
    int fd = accept(ascolto, (struct sockaddr *)&a, &l);
    if (fd >= 0) {
      struct web_cliente *c = posto_libero(1, ora);
      if (c == NULL) {
        static const char pieno[] = "HTTP/1.1 503 Service Unavailable\r\nRetry-After: 2\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
        manda_tutto(fd, pieno, sizeof(pieno) - 1);
        bmc_sock_close(fd);
      } else {
        memset(c, 0, sizeof(*c));
        c->fd = fd;
        c->stato = WS_RICHIESTA;
        c->ultimo = ora;
      }
    }
  }
  for (unsigned i = 0; i < coda_n; i++) {
    if (coda_giri[i] > 0) {
      coda_giri[i]--;
    }
  }
  if (spegni_web) {
    spegni_web = 0;
    chiudi_tutto();
    chiudi_presa(&ascolto);
    registra("spenta fino al prossimo SD Card Sharing");
  }
}

void bmc_web_chiudi(void) {
  chiudi_tutto();
  if (ascolto >= 0) {
    chiudi_presa(&ascolto);
    registra("chiuso");
  }
}
