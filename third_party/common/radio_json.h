







#ifndef RADIO_JSON_H
#define RADIO_JSON_H

#ifdef __cplusplus
extern "C" {
#endif



int radio_url_dividi(const char *url, char *nome, unsigned nn, int *porta, char *percorso, unsigned np);

int radio_url_unisci(const char *base, const char *dove, char *esce, unsigned n);



int radio_np_leggi(const char *json, char *testo, unsigned n, int *durata, int *passati);




int radio_deepsid_leggi(const char *json, char *percorso, unsigned n, int *brano);



int radio_meteo_domanda_citta(const char *citta, char *percorso, unsigned n);


int radio_meteo_leggi_citta(const char *json, const char *citta, long *lat_e6, long *lon_e6, char *nome, unsigned n);


int radio_meteo_domanda_tempo(long lat_e6, long lon_e6, char *percorso, unsigned n);
int radio_meteo_leggi_tempo(const char *json, int *decimi);

#ifdef __cplusplus
}
#endif

#endif
