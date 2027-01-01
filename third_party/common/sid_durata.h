#ifndef SID_DURATA_H
#define SID_DURATA_H







#define SID_DURATA_MAX_BRANI 256




int sid_durata_leggi(const char *percorso, int *durate, int max, int *partenza, int *nel_db);


void sid_durata_md5(const unsigned char *dati, unsigned long n, unsigned char out[16]);


unsigned int sid_durata_firma(void);


const char *sid_durata_db(void);

#endif
