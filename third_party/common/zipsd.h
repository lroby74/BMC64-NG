/*
 * zipsd.h - the .zip and .7z files of the card as folders.
 *
 * Zip: stored and deflate with miniz (tinfl and tdefl). 7z: the LZMA SDK
 * by Igor Pavlov (public domain, third_party/common/lzma).
 */






#ifndef ZIPSD_H
#define ZIPSD_H

#ifdef __cplusplus
extern "C" {
#endif

#define ZIPSD_MASSIMO (64u * 1024u * 1024u)
#define ZIPSD_VOCE_MASSIMO (32u * 1024u * 1024u)
#define ZIPSD_SUBITO (4u * 1024u * 1024u)


int zipsd_di(const char *p);

int zipsd_e_contenitore(const char *nome);

int zipsd_volume_locale(const char *p);

int zipsd_nel_nome(const char *p);

int zipsd_stat(const char *p, unsigned long long *dim, int *cartella);
int zipsd_data(const char *p, unsigned *fat, long long *utc);
void *zipsd_apri_cartella(const char *p);
int zipsd_leggi_cartella(void *c, char *nome, int max, int *cartella);
unsigned long long zipsd_misura_voce(void *c);
void zipsd_riavvolgi_cartella(void *c);
void zipsd_chiudi_cartella(void *c);

int zipsd_leggi_tutto(const char *p, char **dati, unsigned *dim);

int zipsd_scrivi(const char *p, const char *dati, unsigned dim);

unsigned zipsd_misura_contenitore(const char *p);
const char *zipsd_errore(void);



int bmc_zipsd_firma(const char *contenitore, unsigned long long *firma, int *cartella);

int bmc_zipsd_carica(const char *contenitore, char **dati, unsigned *dim, unsigned long long *firma);

int bmc_zipsd_salva(const char *contenitore, const char *dati, unsigned dim, unsigned long long *firma);

#ifdef __cplusplus
}
#endif

#endif
