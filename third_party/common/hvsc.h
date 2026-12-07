#ifndef HVSC_H
#define HVSC_H






#ifdef __cplusplus
extern "C" {
#endif

#define HVSC_MASSIMO (1024u * 1024u)

int hvsc_disponibile(void);
int hvsc_pronto(void);

int hvsc_leggi_percorso(const char *percorso, char **dati, unsigned *dimensione);
int hvsc_misura_percorso(const char *percorso, unsigned long long *dimensione);
const char *hvsc_errore(void);



#define HVSC_VOCE_CERCA "Search HVSC..."
int hvsc_cerca(const char *termine, char *cartella, int max);
int hvsc_quanti(void);

int hvsc_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione);
int hvsc_stat(const char *percorso, unsigned long long *dimensione, int *cartella);
void *hvsc_apri_cartella(const char *percorso);
int hvsc_leggi_cartella(void *c, char *nome, int max, int *cartella);
void hvsc_riavvolgi_cartella(void *c);
void hvsc_chiudi_cartella(void *c);


int hvsc_durate(const char *percorso, int *durate, int max);


int hvsc_a_caso(const char *prefisso, char *percorso, int max, unsigned caso);

#ifdef __cplusplus
}
#endif

#endif
