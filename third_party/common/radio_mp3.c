











#include "radio_mp3.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>



#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"





#ifndef RADIO_MP3_GUADAGNO
#define RADIO_MP3_GUADAGNO 256
#endif


#ifndef RADIO_MP3_SOGLIA_S
#define RADIO_MP3_SOGLIA_S 6u
#endif






#define ANELLO_BYTE (512u * 1024u)
static uint8_t anello[ANELLO_BYTE];
static volatile unsigned a_scritti;
static volatile unsigned a_letti;


#define INTEST_MAX 8192
static char intest[INTEST_MAX + 1];
static unsigned intest_n;
static int in_intestazioni;
static int metaint;
static int icy_br;
static char nome_icy[96];
static char rimando[512];


static unsigned icy_musica;
static int icy_resto;
static char icy_meta[16 * 255 + 1];
static unsigned icy_meta_n;
static char titolo_icy[160];

static int stato = RADIO_MP3_FERMO;
static int guasto;
static char guasto_testo[64];
static int in_pausa;


static int pausa_saltato, pausa_saltata;





static mp3dec_t dec;
static uint8_t finestra[16384];
static unsigned fin_n;
static int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
static int pcm_quadri;
static int pcm_pos;
static int pcm_canali, pcm_hz, kbps_quadri;


static uint32_t ris_t;
static int ris_l0, ris_r0, ris_l1, ris_r1;
static int ris_pronto;

static volatile int picco_sx, picco_dx;





static volatile int muto_canale[2];



#define radio_mp3_banco_muto_finto 0


static unsigned long c_quadri, c_campioni, c_buttati, c_saltati;
static unsigned c_vuoti;







static unsigned long c_chiesti, c_dec_n, c_dec_us, c_dec_max_us;
static int c_frequenza;
static unsigned c_risposte;
static char risposta[320];


static unsigned long c_via_us, c_vuoto_us;
static unsigned c_via_anello;

extern unsigned long bmc_tempo_us(void) __attribute__((weak));

static unsigned nell_anello(void) {
  return a_scritti - a_letti;
}










static int kbps_testa;
static unsigned testa_provata;

static void leggi_testa(void) {
  static mp3dec_t d;
  static uint8_t t[16384];
  mp3dec_frame_info_t info;
  const unsigned n = nell_anello();
  unsigned da, k, pos = 0, quadri = 0;
  unsigned long byte = 0;
  double secondi = 0.0;

  if (icy_br > 0 || kbps_quadri > 0 || kbps_testa > 0 || n < sizeof(t) || n < testa_provata + sizeof(t)) {
    return;
  }
  testa_provata = n;
  da = a_letti % ANELLO_BYTE;
  k = ANELLO_BYTE - da;
  if (k > sizeof(t)) {
    k = (unsigned)sizeof(t);
  }
  memcpy(t, anello + da, k);
  if (k < sizeof(t)) {
    memcpy(t + k, anello, sizeof(t) - k);
  }
  mp3dec_init(&d);
  while (pos + 4 < sizeof(t) && quadri < 64) {
    int s;
    memset(&info, 0, sizeof(info));
    s = mp3dec_decode_frame(&d, t + pos, (int)(sizeof(t) - pos), NULL, &info);
    if (info.frame_bytes <= 0) {
      break;
    }
    if (s > 0 && info.hz > 0) {
      byte += (unsigned long)info.frame_bytes;
      secondi += (double)s / (double)info.hz;
      quadri++;
    }
    pos += (unsigned)info.frame_bytes;
  }
  if (quadri >= 3 && secondi > 0.0) {
    kbps_testa = (int)((double)byte * 8.0 / secondi / 1000.0 + 0.5);
  }
}


static void ascii_copia(char *d, unsigned n, const char *s, unsigned len) {
  unsigned i, k = 0;

  if (n == 0) {
    return;
  }
  for (i = 0; i < len && s[i] != '\0' && k + 1 < n; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c >= 32 && c < 127) {
      d[k++] = (char)c;
    } else if (c >= 0x80 && c < 0xC0) {
      continue;
    } else if (c >= 0x80) {
      d[k++] = '?';
    }
  }
  d[k] = '\0';
}











#define RB_N 6
#define RB_LENTE 4
static const float rb_da[RB_N] = {20.0f, 100.0f, 250.0f, 630.0f, 1600.0f, 5000.0f};
static const float rb_a[RB_N] = {100.0f, 250.0f, 630.0f, 1600.0f, 5000.0f, 20000.0f};
struct rb_filtro {
  float b0, b1, b2, a1, a2;
};
struct rb_stato {
  float x1, x2, y1, y2;
};
static struct rb_filtro rb_alto[RB_N], rb_basso[RB_N];
static int rb_basso_c_e[RB_N];
static struct rb_stato rb_s[2][RB_N][4];
static int rb_hz, rb_dispari;
static float rb_mezzo[2];
static volatile int rb_picco[2][RB_N];

static void rb_coeff(struct rb_filtro *f, float hz, float fc, int alto) {
  const float w = 2.0f * 3.14159265f * fc / hz;
  const float c = cosf(w), s = sinf(w);
  const float al = s / (2.0f * 0.70710678f);
  const float a0 = 1.0f + al;

  if (alto) {
    f->b0 = (1.0f + c) / 2.0f / a0;
    f->b1 = -(1.0f + c) / a0;
  } else {
    f->b0 = (1.0f - c) / 2.0f / a0;
    f->b1 = (1.0f - c) / a0;
  }
  f->b2 = f->b0;
  f->a1 = -2.0f * c / a0;
  f->a2 = (1.0f - al) / a0;
}

static float rb_passa(const struct rb_filtro *f, struct rb_stato *s, float x) {
  float y = f->b0 * x + f->b1 * s->x1 + f->b2 * s->x2 - f->a1 * s->y1 - f->a2 * s->y2;

  if (y > -1e-15f && y < 1e-15f) {
    y = 0.0f;
  }
  s->x2 = s->x1;
  s->x1 = x;
  s->y2 = s->y1;
  s->y1 = y;
  return y;
}

static void rb_azzera(void) {
  memset(rb_s, 0, sizeof(rb_s));
  memset((void *)rb_picco, 0, sizeof(rb_picco));
  rb_hz = 0;
  rb_dispari = 0;
}

static void rb_prepara(int hz) {
  int b;

  if (hz <= 0 || hz == rb_hz) {
    return;
  }
  rb_azzera();
  rb_hz = hz;
  for (b = 0; b < RB_N; b++) {
    const float f = b < RB_LENTE ? (float)hz / 2.0f : (float)hz;
    rb_coeff(&rb_alto[b], f, rb_da[b], 1);
    rb_basso_c_e[b] = rb_a[b] < 0.45f * f;
    if (rb_basso_c_e[b]) {
      rb_coeff(&rb_basso[b], f, rb_a[b], 0);
    }
  }
}


static void rb_banda(int c, int b, float x) {
  struct rb_stato *s = rb_s[c][b];
  float y = rb_passa(&rb_alto[b], &s[0], x);
  int v;

  y = rb_passa(&rb_alto[b], &s[1], y);
  if (rb_basso_c_e[b]) {
    y = rb_passa(&rb_basso[b], &s[2], y);
    y = rb_passa(&rb_basso[b], &s[3], y);
  }
  v = (int)(y < 0.0f ? -y : y);
  if (v > rb_picco[c][b]) {
    rb_picco[c][b] = v;
  }
}


static void rb_campione(int l, int r) {
  const float in[2] = {(float)l, (float)r};
  int c, b;

  if (rb_hz <= 0) {
    return;
  }
  for (c = 0; c < 2; c++) {
    for (b = RB_LENTE; b < RB_N; b++) {
      rb_banda(c, b, in[c]);
    }
  }
  if (!rb_dispari) {
    rb_mezzo[0] = in[0];
    rb_mezzo[1] = in[1];
  } else {
    for (c = 0; c < 2; c++) {
      const float m = (rb_mezzo[c] + in[c]) * 0.5f;
      for (b = 0; b < RB_LENTE; b++) {
        rb_banda(c, b, m);
      }
    }
  }
  rb_dispari = !rb_dispari;
}

void radio_mp3_azzera(void) {
  a_scritti = 0;
  a_letti = 0;
  intest_n = 0;
  in_intestazioni = 0;
  metaint = 0;
  icy_br = 0;
  nome_icy[0] = '\0';
  rimando[0] = '\0';
  icy_musica = 0;
  icy_resto = -1;
  icy_meta_n = 0;
  titolo_icy[0] = '\0';
  stato = RADIO_MP3_FERMO;
  guasto = 0;
  guasto_testo[0] = '\0';
  in_pausa = 0;
  pausa_saltato = pausa_saltata = 0;
  mp3dec_init(&dec);
  fin_n = 0;
  pcm_quadri = 0;
  pcm_pos = 0;
  pcm_canali = 0;
  pcm_hz = 0;
  kbps_quadri = 0;
  ris_t = 0;
  ris_pronto = 0;
  picco_sx = 0;
  picco_dx = 0;
  c_quadri = c_campioni = c_buttati = c_saltati = 0;
  c_vuoti = 0;
  risposta[0] = '\0';
  kbps_testa = 0;
  testa_provata = 0;
  rb_azzera();
}

void radio_mp3_nuova_risposta(void) {
  intest_n = 0;
  in_intestazioni = 1;
  metaint = 0;
  rimando[0] = '\0';
  icy_musica = 0;
  icy_resto = -1;
  icy_meta_n = 0;
  guasto = 0;
  guasto_testo[0] = '\0';
  if (!in_pausa) {
    stato = RADIO_MP3_COLLEGA;
  }
}

int radio_mp3_stato(void) {
  return in_pausa ? RADIO_MP3_PAUSA : stato;
}

void radio_mp3_metti_stato(int s) {
  stato = s;
}

const char *radio_mp3_guasto(void) {
  return guasto_testo;
}

const char *radio_mp3_rimando(void) {
  return rimando;
}

static int metti_guasto(int g, const char *testo) {
  guasto = g;
  snprintf(guasto_testo, sizeof(guasto_testo), "%s", testo);
  stato = RADIO_MP3_GUASTO;
  return -g;
}


static const char *intestazione(const char *nome, char *val, unsigned n) {
  const char *p = intest;
  size_t l = strlen(nome);

  while (p != NULL && *p != '\0') {
    const char *fine = strchr(p, '\n');
    if (strncasecmp(p, nome, l) == 0) {
      const char *v = p + l;
      unsigned k = 0;
      while (*v == ' ' || *v == '\t') {
        v++;
      }
      while (*v != '\0' && *v != '\r' && *v != '\n' && k + 1 < n) {
        val[k++] = *v++;
      }
      val[k] = '\0';
      return val;
    }
    p = fine != NULL ? fine + 1 : NULL;
  }
  return NULL;
}



static int tipo_e(const char *val, const char *tipo) {
  size_t l = strlen(tipo);
  return strncasecmp(val, tipo, l) == 0 && (val[l] == '\0' || val[l] == ';' || val[l] == ' ' || val[l] == '\t');
}


static int leggi_intestazioni_dentro(void);



static int leggi_intestazioni(void) {
  const int r = leggi_intestazioni_dentro();
  char prima[64], tipo[64], val[128], dove[96];
  unsigned i;

  for (i = 0; i < sizeof(prima) - 1 && intest[i] != '\0' && intest[i] != '\r' && intest[i] != '\n'; i++) {
  }
  ascii_copia(prima, sizeof(prima), intest, i);
  tipo[0] = '\0';
  if (intestazione("content-type:", val, sizeof(val)) != NULL) {
    ascii_copia(tipo, sizeof(tipo), val, (unsigned)strlen(val));
  }
  ascii_copia(dove, sizeof(dove), r == 1 ? rimando : (r < 0 ? guasto_testo : ""),
              (unsigned)strlen(r == 1 ? rimando : (r < 0 ? guasto_testo : "")));
  snprintf(risposta, sizeof(risposta), "'%s', tipo '%s', icy-br %d, icy-metaint %d, icy-name '%s'%s%s", prima, tipo, icy_br,
           metaint, nome_icy, r == 1 ? ", rimando a " : (r < 0 ? ", guasto: " : ""), dove);
  c_risposte++;
  return r;
}

static int leggi_intestazioni_dentro(void) {
  char val[256];
  int st = 0;
  const char *p = intest;

  if (strncmp(p, "HTTP/1.", 7) == 0 && (p[7] == '0' || p[7] == '1') && p[8] == ' ') {
    st = atoi(p + 9);
  } else if (strncmp(p, "ICY ", 4) == 0) {
    st = atoi(p + 4);
  } else {
    return metti_guasto(RADIO_MP3_G_RISPOSTA, "NOT AN HTTP ANSWER");
  }
  if (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) {
    if (intestazione("location:", val, sizeof(val)) == NULL || val[0] == '\0') {
      return metti_guasto(RADIO_MP3_G_STATO, "REDIRECT WITHOUT ADDRESS");
    }
    snprintf(rimando, sizeof(rimando), "%s", val);
    return 1;
  }
  if (st != 200) {
    char t[40];
    snprintf(t, sizeof(t), "SERVER SAYS %d", st);
    return metti_guasto(RADIO_MP3_G_STATO, t);
  }
  if (intestazione("content-type:", val, sizeof(val)) != NULL) {

    if (!tipo_e(val, "audio/mpeg") && !tipo_e(val, "audio/mp3") && !tipo_e(val, "audio/mpeg3") &&
        !tipo_e(val, "audio/x-mpeg") && !tipo_e(val, "application/octet-stream")) {
      if (strncasecmp(val, "audio/aac", 9) == 0 || strncasecmp(val, "audio/x-aac", 11) == 0) {
        return metti_guasto(RADIO_MP3_G_TIPO, "AAC: ONLY MP3 STATIONS");
      }
      if (strstr(val, "ogg") != NULL || strstr(val, "opus") != NULL) {
        return metti_guasto(RADIO_MP3_G_TIPO, "OGG: ONLY MP3 STATIONS");
      }
      return metti_guasto(RADIO_MP3_G_TIPO, "NOT AN MP3 STREAM");
    }
  }
  if (intestazione("icy-metaint:", val, sizeof(val)) != NULL) {
    metaint = atoi(val);
    if (metaint < 0 || metaint > 1000000) {
      metaint = 0;
    }
  }
  if (intestazione("icy-br:", val, sizeof(val)) != NULL) {
    icy_br = atoi(val);
    if (icy_br < 8 || icy_br > 640) {
      icy_br = 0;
    }
  }
  if (intestazione("icy-name:", val, sizeof(val)) != NULL) {
    ascii_copia(nome_icy, sizeof(nome_icy), val, (unsigned)strlen(val));
  }
  icy_musica = 0;
  icy_resto = -1;
  icy_meta_n = 0;
  if (!in_pausa) {
    stato = RADIO_MP3_RIEMPIE;
  }
  return 0;
}


static void leggi_metadati(void) {
  const char *p, *q;

  icy_meta[icy_meta_n] = '\0';
  p = strstr(icy_meta, "StreamTitle='");
  if (p == NULL) {
    return;
  }
  p += 13;
  q = strstr(p, "';");
  if (q == NULL) {
    q = p + strlen(p);
    while (q > p && (q[-1] == '\0' || q[-1] == '\'')) {
      q--;
    }
  }
  ascii_copia(titolo_icy, sizeof(titolo_icy), p, (unsigned)(q - p));
}


static void nell_anello_metti(const uint8_t *p, unsigned n) {
  unsigned spazio = ANELLO_BYTE - nell_anello();

  if (in_pausa) {











    if (n > ANELLO_BYTE) {
      c_buttati += n - ANELLO_BYTE;
      p += n - ANELLO_BYTE;
      n = ANELLO_BYTE;
    }
    if (n > spazio) {
      a_letti += n - spazio;
      c_buttati += n - spazio;
      pausa_saltato = 1;
    }
  } else if (n > spazio) {
    c_buttati += n - spazio;
    n = spazio;
  }
  while (n > 0) {
    unsigned da = a_scritti % ANELLO_BYTE;
    unsigned k = ANELLO_BYTE - da;
    if (k > n) {
      k = n;
    }
    memcpy(anello + da, p, k);
    a_scritti += k;
    p += k;
    n -= k;
  }
}

int radio_mp3_ricevuti(const uint8_t *p, unsigned n) {
  while (n > 0 && in_intestazioni) {

    if (intest_n >= INTEST_MAX) {
      in_intestazioni = 0;
      return metti_guasto(RADIO_MP3_G_INTESTAZIONI, "ANSWER HEADERS TOO LONG");
    }
    intest[intest_n++] = (char)*p++;
    n--;
    intest[intest_n] = '\0';
    if ((intest_n >= 4 && memcmp(intest + intest_n - 4, "\r\n\r\n", 4) == 0) ||
        (intest_n >= 2 && memcmp(intest + intest_n - 2, "\n\n", 2) == 0)) {
      int r;
      in_intestazioni = 0;
      r = leggi_intestazioni();
      if (r != 0) {
        return r;
      }
    }
  }
  if (stato == RADIO_MP3_GUASTO) {
    return -guasto;
  }
  if (metaint <= 0) {
    nell_anello_metti(p, n);
    return 0;
  }
  while (n > 0) {
    if (icy_musica < (unsigned)metaint) {
      unsigned k = (unsigned)metaint - icy_musica;
      if (k > n) {
        k = n;
      }
      nell_anello_metti(p, k);
      icy_musica += k;
      p += k;
      n -= k;
    } else if (icy_resto < 0) {
      icy_resto = 16 * (int)*p++;
      n--;
      icy_meta_n = 0;
      if (icy_resto == 0) {
        icy_musica = 0;
        icy_resto = -1;
      }
    } else {
      unsigned k = (unsigned)icy_resto;
      if (k > n) {
        k = n;
      }
      memcpy(icy_meta + icy_meta_n, p, k);
      icy_meta_n += k;
      icy_resto -= (int)k;
      p += k;
      n -= k;
      if (icy_resto == 0) {
        leggi_metadati();
        icy_musica = 0;
        icy_resto = -1;
      }
    }
  }
  return 0;
}

void radio_mp3_pausa(int si) {
  if (si) {
    in_pausa = 1;
    return;
  }
  if (!in_pausa) {
    return;
  }
  in_pausa = 0;

















  pausa_saltata = 0;
  if (nell_anello() > ANELLO_BYTE / 2) {
    c_buttati += nell_anello() - ANELLO_BYTE / 2;
    a_letti = a_scritti - ANELLO_BYTE / 2;
    pausa_saltato = 1;
  }
  if (pausa_saltato) {
    fin_n = 0;
    pcm_pos = pcm_quadri;
    ris_pronto = 0;
    mp3dec_init(&dec);
    pausa_saltato = 0;
    pausa_saltata = 1;
  }
}


int radio_mp3_pausa_saltata(void) {
  return pausa_saltata;
}

unsigned radio_mp3_nell_anello(void) {
  return nell_anello() + fin_n;
}

int radio_mp3_kbps(void) {

  return icy_br > 0 ? icy_br : (kbps_quadri > 0 ? kbps_quadri : kbps_testa);
}

unsigned radio_mp3_soglia(void) {
  int k = radio_mp3_kbps();
  unsigned s;

  if (k <= 0) {
    k = 128;
  }
  s = (unsigned)k * 1000u / 8u * RADIO_MP3_SOGLIA_S;
  return s > ANELLO_BYTE / 2 ? ANELLO_BYTE / 2 : s;
}


unsigned radio_mp3_scritti(void) {
  return a_scritti;
}


static int decodifica(void) {
  for (;;) {
    mp3dec_frame_info_t info;
    int quanti;

    while (fin_n < sizeof(finestra) && nell_anello() > 0) {
      unsigned da = a_letti % ANELLO_BYTE;
      unsigned k = nell_anello();
      if (k > ANELLO_BYTE - da) {
        k = ANELLO_BYTE - da;
      }
      if (k > sizeof(finestra) - fin_n) {
        k = (unsigned)sizeof(finestra) - fin_n;
      }
      memcpy(finestra + fin_n, anello + da, k);
      fin_n += k;
      a_letti += k;
    }
    if (fin_n == 0) {
      return 0;
    }
    memset(&info, 0, sizeof(info));
    {

      const unsigned long t0 = bmc_tempo_us != NULL ? bmc_tempo_us() : 0;
      quanti = mp3dec_decode_frame(&dec, finestra, (int)fin_n, pcm, &info);
      if (bmc_tempo_us != NULL) {
        const unsigned long d = bmc_tempo_us() - t0;
        c_dec_n++;
        c_dec_us += d;
        if (d > c_dec_max_us) {
          c_dec_max_us = d;
        }
      }
    }
    if (info.frame_bytes > 0 && (unsigned)info.frame_bytes <= fin_n) {
      memmove(finestra, finestra + info.frame_bytes, fin_n - (unsigned)info.frame_bytes);
      fin_n -= (unsigned)info.frame_bytes;
    }
    if (quanti > 0) {
      pcm_quadri = quanti;
      pcm_pos = 0;
      pcm_canali = info.channels;
      pcm_hz = info.hz;
      kbps_quadri = info.bitrate_kbps;
      c_quadri++;
      return 1;
    }
    if (info.frame_bytes == 0) {
      if (fin_n >= sizeof(finestra)) {
        fin_n = 0;
        c_saltati++;
        continue;
      }
      return 0;
    }
    c_saltati++;
  }
}

static int campione_in(int *l, int *r) {
  if (pcm_pos >= pcm_quadri && !decodifica()) {
    return 0;
  }
  if (pcm_canali == 2) {
    *l = pcm[2 * pcm_pos];
    *r = pcm[2 * pcm_pos + 1];
  } else {
    *l = *r = pcm[pcm_pos];
  }
  pcm_pos++;
  return 1;
}

static int campione(int *l, int *r, int frequenza) {
  uint32_t passo;
  int a, b;

  if (pcm_hz == 0 || pcm_hz == frequenza || frequenza <= 0) {
    ris_pronto = 0;
    return campione_in(l, r);
  }
  if (!ris_pronto) {
    if (!campione_in(&a, &b)) {
      return 0;
    }
    ris_l0 = a;
    ris_r0 = b;
    if (!campione_in(&a, &b)) {
      return 0;
    }
    ris_l1 = a;
    ris_r1 = b;
    ris_t = 0;
    ris_pronto = 1;
  }
  *l = ris_l0 + (int)(((long long)(ris_l1 - ris_l0) * (long long)ris_t) >> 16);
  *r = ris_r0 + (int)(((long long)(ris_r1 - ris_r0) * (long long)ris_t) >> 16);
  passo = (uint32_t)(((unsigned long long)pcm_hz << 16) / (unsigned)frequenza);
  ris_t += passo;
  while (ris_t >= 65536u) {
    ris_t -= 65536u;
    ris_l0 = ris_l1;
    ris_r0 = ris_r1;
    if (!campione_in(&a, &b)) {
      ris_pronto = 0;
      return 1;
    }
    ris_l1 = a;
    ris_r1 = b;
  }
  return 1;
}

static int taglia(int v) {
  return v > 32767 ? 32767 : (v < -32768 ? -32768 : v);
}

int radio_mp3_riempi(int16_t *out, unsigned campioni, int canali, int frequenza) {
  unsigned quadri, i;
  int dati = 0;
  int ps = 0, pd = 0;

  if (out == NULL || campioni == 0) {
    return 0;
  }
  if (canali != 2) {
    canali = 1;
  }
  quadri = canali == 2 ? campioni / 2 : campioni;
  c_chiesti += quadri;
  c_frequenza = frequenza;
  rb_prepara(frequenza);

  if (stato == RADIO_MP3_RIEMPIE && !in_pausa) {
    leggi_testa();
  }

  if (stato == RADIO_MP3_RIEMPIE && !in_pausa && radio_mp3_nell_anello() >= radio_mp3_soglia()) {
    stato = RADIO_MP3_SUONA;
    c_via_anello = radio_mp3_nell_anello();
    c_via_us = bmc_tempo_us != NULL ? bmc_tempo_us() : 0;
  }
  if (stato != RADIO_MP3_SUONA || in_pausa) {
    memset(out, 0, campioni * sizeof(int16_t));
    return 0;
  }
  for (i = 0; i < quadri; i++) {
    int l, r;
    if (!campione(&l, &r, frequenza)) {

      memset(out + (size_t)i * (unsigned)canali, 0, (size_t)(campioni - i * (unsigned)canali) * sizeof(int16_t));
      stato = RADIO_MP3_RIEMPIE;
      c_vuoti++;
      c_vuoto_us = bmc_tempo_us != NULL ? bmc_tempo_us() : 0;
      break;
    }
    l = taglia((l * RADIO_MP3_GUADAGNO) / 256);
    r = taglia((r * RADIO_MP3_GUADAGNO) / 256);
    if (!radio_mp3_banco_muto_finto) {
      if (muto_canale[0]) {
        l = 0;
      }
      if (muto_canale[1]) {
        r = 0;
      }
    }
    rb_campione(l, r);
    if (canali == 2) {
      out[2 * i] = (int16_t)l;
      out[2 * i + 1] = (int16_t)r;
    } else {
      out[i] = (int16_t)((l + r) / 2);
    }
    if (l < 0) {
      l = -l;
    }
    if (r < 0) {
      r = -r;
    }
    if (l > ps) {
      ps = l;
    }
    if (r > pd) {
      pd = r;
    }
    dati++;
  }
  if (canali == 2 && (campioni & 1)) {
    out[campioni - 1] = 0;
  }
  if (ps > picco_sx) {
    picco_sx = ps;
  }
  if (pd > picco_dx) {
    picco_dx = pd;
  }
  c_campioni += (unsigned long)dati;
  return dati;
}

void radio_mp3_picchi(int *sx, int *dx) {
  if (sx != NULL) {
    *sx = picco_sx;
  }
  if (dx != NULL) {
    *dx = picco_dx;
  }
  picco_sx = 0;
  picco_dx = 0;
}


void radio_mp3_muta(int canale, int si) {
  muto_canale[canale ? 1 : 0] = si ? 1 : 0;
}

int radio_mp3_muto(int canale) {
  return muto_canale[canale ? 1 : 0];
}


void radio_mp3_bande(int *picchi) {
  int c, b;

  for (c = 0; c < 2; c++) {
    for (b = 0; b < RB_N; b++) {
      if (picchi != NULL) {
        picchi[c * RB_N + b] = rb_picco[c][b];
      }
      rb_picco[c][b] = 0;
    }
  }
}

const char *radio_mp3_nome_icy(void) {
  return nome_icy;
}

int radio_mp3_hz(void) {
  return pcm_hz;
}

int radio_mp3_canali(void) {
  return pcm_canali;
}

const char *radio_mp3_titolo_icy(void) {
  return titolo_icy;
}

int radio_mp3_guadagno(void) {
  return RADIO_MP3_GUADAGNO;
}

void radio_mp3_conti(unsigned long *quadri, unsigned long *campioni, unsigned *vuoti, unsigned long *buttati,
                     unsigned long *saltati) {
  if (quadri != NULL) {
    *quadri = c_quadri;
  }
  if (campioni != NULL) {
    *campioni = c_campioni;
  }
  if (vuoti != NULL) {
    *vuoti = c_vuoti;
  }
  if (buttati != NULL) {
    *buttati = c_buttati;
  }
  if (saltati != NULL) {
    *saltati = c_saltati;
  }
}


void radio_mp3_conti_registro(unsigned long *chiesti, int *frequenza, unsigned long *dec_n, unsigned long *dec_us,
                              unsigned long *dec_max_us) {
  if (chiesti != NULL) {
    *chiesti = c_chiesti;
  }
  if (frequenza != NULL) {
    *frequenza = c_frequenza;
  }
  if (dec_n != NULL) {
    *dec_n = c_dec_n;
  }
  if (dec_us != NULL) {
    *dec_us = c_dec_us;
  }
  if (dec_max_us != NULL) {
    *dec_max_us = c_dec_max_us;
  }
  c_dec_max_us = 0;
}

unsigned radio_mp3_risposte(void) {
  return c_risposte;
}

void radio_mp3_momenti(unsigned long *via_us, unsigned *via_anello, unsigned long *vuoto_us) {
  if (via_us != NULL) {
    *via_us = c_via_us;
  }
  if (via_anello != NULL) {
    *via_anello = c_via_anello;
  }
  if (vuoto_us != NULL) {
    *vuoto_us = c_vuoto_us;
  }
}

const char *radio_mp3_risposta(void) {
  return risposta;
}
