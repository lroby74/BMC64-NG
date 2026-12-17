#ifndef MACCHINE_H
#define MACCHINE_H







#ifdef __cplusplus
extern "C" {
#endif

enum { MAC_C64, MAC_C128, MAC_DTV, MAC_VIC20, MAC_PLUS4, MAC_C65, MAC_PET, MAC_N };

const char *mac_cartella(int m);
int mac_di(const char *nome);
void mac_imposta(int accesa, int attive);
int mac_accesa(void);
int mac_attive(void);
int mac_ordine(unsigned quali, int *ordine);

#ifdef __cplusplus
}
#endif

#endif
