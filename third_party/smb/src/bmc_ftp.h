#ifndef BMC_FTP_H
#define BMC_FTP_H









#include <sys/select.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*bmc_ftp_log_t)(const char *testo);
typedef int (*bmc_ftp_in_uso_t)(const char *path, int is_dir);


int bmc_ftp_apri(const unsigned char ip[4], unsigned short porta, const char *volume, const char *utente, const char *parola,
                 bmc_ftp_log_t log, bmc_ftp_in_uso_t in_uso);
void bmc_ftp_fdset(fd_set *rfds, fd_set *wfds, int *maxfd);
void bmc_ftp_servi(fd_set *rfds, fd_set *wfds);
void bmc_ftp_chiudi(void);
int bmc_ftp_in_ascolto(void);
int bmc_ftp_tiene(const char *fat, int cartella);

#ifdef __cplusplus
}
#endif

#endif
