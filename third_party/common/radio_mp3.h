









#ifndef RADIO_MP3_H
#define RADIO_MP3_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


#define RADIO_MP3_FERMO 0
#define RADIO_MP3_COLLEGA 1
#define RADIO_MP3_RIEMPIE 2
#define RADIO_MP3_SUONA 3
#define RADIO_MP3_PAUSA 4
#define RADIO_MP3_GUASTO 5


#define RADIO_MP3_G_RISPOSTA 1
#define RADIO_MP3_G_STATO 2
#define RADIO_MP3_G_TIPO 3
#define RADIO_MP3_G_INTESTAZIONI 4


void radio_mp3_azzera(void);

void radio_mp3_nuova_risposta(void);


int radio_mp3_ricevuti(const uint8_t *p, unsigned n);
const char *radio_mp3_rimando(void);

int radio_mp3_stato(void);
void radio_mp3_metti_stato(int stato);
const char *radio_mp3_guasto(void);



void radio_mp3_pausa(int si);

int radio_mp3_pausa_saltata(void);


unsigned radio_mp3_nell_anello(void);
unsigned radio_mp3_soglia(void);

unsigned radio_mp3_scritti(void);



int radio_mp3_riempi(int16_t *out, unsigned campioni, int canali, int frequenza);

void radio_mp3_picchi(int *sx, int *dx);

void radio_mp3_bande(int *picchi);

void radio_mp3_muta(int canale, int si);
int radio_mp3_muto(int canale);


const char *radio_mp3_nome_icy(void);
int radio_mp3_kbps(void);
int radio_mp3_hz(void);
int radio_mp3_canali(void);
const char *radio_mp3_titolo_icy(void);

int radio_mp3_guadagno(void);


void radio_mp3_conti(unsigned long *quadri, unsigned long *campioni, unsigned *vuoti, unsigned long *buttati,
                     unsigned long *saltati);



void radio_mp3_conti_registro(unsigned long *chiesti, int *frequenza, unsigned long *dec_n, unsigned long *dec_us,
                              unsigned long *dec_max_us);
unsigned radio_mp3_risposte(void);
const char *radio_mp3_risposta(void);


void radio_mp3_momenti(unsigned long *via_us, unsigned *via_anello, unsigned long *vuoto_us);

#ifdef __cplusplus
}
#endif

#endif
