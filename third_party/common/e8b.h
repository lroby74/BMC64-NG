#ifndef E8B_H
#define E8B_H





#ifdef __cplusplus
extern "C" {
#endif


#define E8B_MASSIMO (32u * 1024u * 1024u)

int e8b_pronto(void);
int e8b_giochi(void);
const char *e8b_errore(void);




#define E8B_VOCE_CERCA "Search Edicola8bit..."

int e8b_cerca_in(const char *dove, const char *termine, char *cartella, int max);
int e8b_cerca(const char *termine, char *cartella, int max);

int e8b_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione);
int e8b_stat(const char *percorso, unsigned long long *dimensione, int *cartella);
void *e8b_apri_cartella(const char *percorso);
int e8b_leggi_cartella(void *c, char *nome, int max, int *cartella);
void e8b_riavvolgi_cartella(void *c);
void e8b_chiudi_cartella(void *c);

#ifdef __cplusplus
}
#endif

#endif
