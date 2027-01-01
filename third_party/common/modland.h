#ifndef MODLAND_H
#define MODLAND_H








#ifdef __cplusplus
extern "C" {
#endif

#define MODLAND_MASSIMO (1024u * 1024u)

int modland_pronto(void);
const char *modland_errore(void);
int modland_serve_rete(const char *percorso);
int modland_prepara(const char *percorso);

int modland_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione);
int modland_stat(const char *percorso, unsigned long long *dimensione, int *cartella);
void *modland_apri_cartella(const char *percorso);
int modland_leggi_cartella(void *c, char *nome, int max, int *cartella);
void modland_riavvolgi_cartella(void *c);
void modland_chiudi_cartella(void *c);

#ifdef __cplusplus
}
#endif

#endif
