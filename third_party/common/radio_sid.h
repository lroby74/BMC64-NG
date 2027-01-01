











#ifndef RADIO_SID_H
#define RADIO_SID_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RADIO_TIPO_MP3 0
#define RADIO_TIPO_DEEPSID 1
#define RADIO_TIPO_HVSC 2


int radio_sid_attiva(void);


void radio_sid_quadro(void);

void radio_sid_caricato(int suona);


void radio_sid_fine_brano(int secondi, int durata_lettore);

void radio_sid_cambia(int passo);

int radio_sid_pausa(void);

int radio_sid_mp3(void);
int radio_sid_in_pausa(void);
int radio_sid_quante(void);
int radio_sid_quale(void);
const char *radio_sid_nome(void);


int radio_sid_quante_tutte(void);
const char *radio_sid_nome_di(int i);
void radio_sid_scegli(int i);

int radio_sid_capitali(void);
const char *radio_sid_capitale(int i);

void radio_sid_brano(char *testo, unsigned n);

const char *radio_sid_stato(void);

int radio_sid_secondi(void);

void radio_sid_formato(char *testo, unsigned n);

void radio_sid_ora(char *testo, unsigned n);

void radio_sid_meteo(char *testo, unsigned n);

void radio_sid_gradi(char *testo, unsigned n);

void radio_sid_livelli(int *livello);

void radio_sid_bande(int *livello);

unsigned radio_sid_versione(void);

void radio_sid_metti_citta(const char *citta);

void radio_sid_diag(FILE *fp);

void radio_sid_banco(int cosa);



void menu_radio_carica(const char *percorso, int brano, const char *avviso);

void menu_radio_quadro(void);

void menu_radio_ferma_sid(void);

int menu_sid_durata_ora(void);

#ifdef __cplusplus
}
#endif

#endif
