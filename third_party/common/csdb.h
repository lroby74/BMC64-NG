#ifndef CSDB_H
#define CSDB_H





#ifdef __cplusplus
extern "C" {
#endif


#define CSDB_MASSIMO (32u * 1024u * 1024u)

int csdb_pronto(void);
int csdb_liste(void);
const char *csdb_errore(void);

int csdb_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione);
int csdb_stat(const char *percorso, unsigned long long *dimensione, int *cartella);
void *csdb_apri_cartella(const char *percorso);
int csdb_leggi_cartella(void *c, char *nome, int max, int *cartella);
void csdb_riavvolgi_cartella(void *c);
void csdb_chiudi_cartella(void *c);




#define CSDB_VOCE_CERCA "Search CSDb..."
int csdb_cerca(const char *termine, char *cartella, int max);
int csdb_serve_rete(const char *percorso);
int csdb_prepara(const char *percorso);

#ifdef __cplusplus
}
#endif

#endif
