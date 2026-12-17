#ifndef P4W_H
#define P4W_H






#ifdef __cplusplus
extern "C" {
#endif


#define P4W_MASSIMO (32u * 1024u * 1024u)

int p4w_pronto(void);
const char *p4w_errore(void);

int p4w_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione);
int p4w_stat(const char *percorso, unsigned long long *dimensione, int *cartella);

#define P4W_VOCE_CERCA "Search Plus/4 World..."
int p4w_cerca(const char *termine, char *cartella, int max);


int p4w_cerca_cat(const char *termine, int cat, char *cartella, int max);
void *p4w_apri_cartella(const char *percorso);
int p4w_leggi_cartella(void *c, char *nome, int max, int *cartella);
void p4w_riavvolgi_cartella(void *c);
void p4w_chiudi_cartella(void *c);

#ifdef __cplusplus
}
#endif

#endif
