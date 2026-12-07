#ifndef ARCHIVI_H
#define ARCHIVI_H







#ifdef __cplusplus
extern "C" {
#endif

#define ARCHIVI_ZIM 1
#define ARCHIVI_ARC 2
#define ARCHIVI_C64COM 3

#define ARCHIVI_MASSIMO (32u * 1024u * 1024u)

int archivi_di(const char *percorso);
const char *archivi_prefisso(int sito);
const char *archivi_nome(int sito);
void archivi_macchina(const char *cartella);
int archivi_pronto(int sito);
const char *archivi_errore(void);

int archivi_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione);
int archivi_stat(const char *percorso, unsigned long long *dimensione, int *cartella);
void *archivi_apri_cartella(const char *percorso);
int archivi_leggi_cartella(void *c, char *nome, int max, int *cartella);
void archivi_riavvolgi_cartella(void *c);
void archivi_chiudi_cartella(void *c);

#ifdef __cplusplus
}
#endif

#endif
