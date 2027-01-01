













#include "bmc_nas.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "smb2.h"
#include "libsmb2.h"
extern int bmc_smb_casuali(void *buf, size_t len);

#ifdef BMC_SOCK_CIRCLE

int circle_get_network_ip_address(char *address, unsigned int address_size);

extern volatile unsigned long bmc_scheda_settori;
#define AVANZA() (bmc_scheda_settori++)


extern unsigned long circle_get_ticks(void);
void bmc_log_rete(const char *sorgente, const char *testo);
#define NAS_ORA() circle_get_ticks()
#define NAS_REGISTRA(...) do { char r_[200]; snprintf(r_, sizeof(r_), __VA_ARGS__); \
                               bmc_log_rete("nas", r_); } while (0)







extern volatile int bmc_oss_attivo;
extern volatile unsigned char bmc_oss_ip[4];
extern volatile unsigned bmc_oss_porta, bmc_oss_syn, bmc_oss_ricevuti, bmc_oss_rst, bmc_oss_flag[4];
extern volatile unsigned bmc_oss_arp_chieste, bmc_oss_arp_risposte, bmc_oss_arp_sue, bmc_oss_arp_fallite;
extern volatile unsigned bmc_oss_arp_tabella;
extern volatile unsigned char bmc_oss_arp_mac[6], bmc_oss_arp_mac_tabella[6];
static void __attribute__((unused)) oss_accendi(const char *ip)
{
	unsigned a, b, c, d;
	char resto = '\0';
	int n;

	bmc_oss_attivo = 0;
	n = sscanf(ip, "%u.%u.%u.%u%c", &a, &b, &c, &d, &resto);
	if (n < 4 || (n == 5 && resto != ':') || a > 255 || b > 255 || c > 255 || d > 255) {
		return;
	}
	bmc_oss_ip[0] = (unsigned char) a;
	bmc_oss_ip[1] = (unsigned char) b;
	bmc_oss_ip[2] = (unsigned char) c;
	bmc_oss_ip[3] = (unsigned char) d;
	bmc_oss_porta = 0;
	bmc_oss_syn = 0;
	bmc_oss_ricevuti = 0;
	bmc_oss_rst = 0;
	bmc_oss_flag[0] = bmc_oss_flag[1] = bmc_oss_flag[2] = bmc_oss_flag[3] = 0;
	bmc_oss_arp_chieste = 0;
	bmc_oss_arp_risposte = 0;
	bmc_oss_arp_sue = 0;
	bmc_oss_arp_fallite = 0;
	memset((void *) bmc_oss_arp_mac, 0, sizeof(bmc_oss_arp_mac));
	bmc_oss_arp_tabella = 0;
	memset((void *) bmc_oss_arp_mac_tabella, 0, sizeof(bmc_oss_arp_mac_tabella));
	bmc_oss_attivo = 1;
}

static int __attribute__((unused)) oss_spegni(void)
{
	const int era = bmc_oss_attivo;
	bmc_oss_attivo = 0;
	return era;
}
static void __attribute__((unused)) oss_scrivi(void)
{
	char f[24];
	char mac[32];
	char tab[32];
	unsigned i, n = bmc_oss_ricevuti < 4 ? bmc_oss_ricevuti : 4;
	size_t k = 0;

	f[0] = '\0';
	for (i = 0; i < n && k + 6 < sizeof(f); i++) {
		const unsigned x = bmc_oss_flag[i];
		if (i > 0) {
			f[k++] = ',';
		}
		if (x & 1) {
			f[k++] = 'S';
		}
		if (x & 2) {
			f[k++] = 'A';
		}
		if (x & 4) {
			f[k++] = 'R';
		}
		if (x & 8) {
			f[k++] = 'F';
		}
		f[k] = '\0';
	}
	if (bmc_oss_arp_risposte + bmc_oss_arp_sue > 0) {
		snprintf(mac, sizeof(mac), " col MAC %02x:%02x:%02x:%02x:%02x:%02x", bmc_oss_arp_mac[0], bmc_oss_arp_mac[1],
		         bmc_oss_arp_mac[2], bmc_oss_arp_mac[3], bmc_oss_arp_mac[4], bmc_oss_arp_mac[5]);
	} else {
		mac[0] = '\0';
	}
	if (bmc_oss_arp_tabella > 0) {
		snprintf(tab, sizeof(tab), " col MAC %02x:%02x:%02x:%02x:%02x:%02x", bmc_oss_arp_mac_tabella[0],
		         bmc_oss_arp_mac_tabella[1], bmc_oss_arp_mac_tabella[2], bmc_oss_arp_mac_tabella[3],
		         bmc_oss_arp_mac_tabella[4], bmc_oss_arp_mac_tabella[5]);
	} else {
		tab[0] = '\0';
	}
	NAS_REGISTRA("prova da porta %u: SYN %u, tornati %u (%s), RST %u; ARP: domande %u, fallite %u; dal NAS risposte %u e "
	             "domande %u%s; dalla tabella %u%s", bmc_oss_porta, bmc_oss_syn, bmc_oss_ricevuti, f, bmc_oss_rst,
	             bmc_oss_arp_chieste, bmc_oss_arp_fallite, bmc_oss_arp_risposte, bmc_oss_arp_sue, mac, bmc_oss_arp_tabella, tab);
}
#define OSS_ACCENDI(ip) oss_accendi(ip)
#define OSS_SPEGNI() oss_spegni()
#define OSS_SCRIVI(era) do { if (era) { oss_scrivi(); } } while (0)
#else
#define AVANZA() ((void) 0)
#define NAS_ORA() 0UL
#define NAS_REGISTRA(...) ((void) 0)
#define OSS_ACCENDI(ip) ((void) (ip))
#define OSS_SPEGNI() 0
#define OSS_SCRIVI(era) ((void) (era))
#endif

#define PEZZO 65536

static const enum smb2_negotiate_version versioni[6] = {
	SMB2_VERSION_ANY, SMB2_VERSION_0202, SMB2_VERSION_0210,
	SMB2_VERSION_0300, SMB2_VERSION_0302, SMB2_VERSION_0311
};
static const char *const nomi_versioni[6] = {
	"Auto", "SMB 2.0", "SMB 2.1", "SMB 3.0", "SMB 3.0.2", "SMB 3.1.1"
};

static struct smb2_context *g_smb2;




static int g_puo_collegarsi = 1;
static char g_ip[48];
static char g_utente[64];
static char g_password[128];

static char g_condivisione[128] = BMC_NAS_CONDIVISIONE;
static int g_versione;
static char g_errore[96];

static void copia(char *a, size_t max, const char *b)
{
	snprintf(a, max, "%s", b ? b : "");
}





#define RICORDO_US 5000000UL
#define RICORDO_MASSIMO (4u * 1024 * 1024)
static struct {
	char percorso[1024];
	char *dati;
	unsigned dim;
	unsigned long long data;
	unsigned long da;
} g_ricordo;

static void ricordo_via(void)
{
	free(g_ricordo.dati);
	g_ricordo.dati = NULL;
}


static char *ricordo_prendi(const char *p, unsigned long long dim, unsigned long long data)
{
	char *buf;

	if (g_ricordo.dati == NULL) {
		return NULL;
	}
	if (NAS_ORA() - g_ricordo.da > RICORDO_US) {
		ricordo_via();
		return NULL;
	}
	if (dim != g_ricordo.dim || data != g_ricordo.data || strcmp(p, g_ricordo.percorso) != 0) {
		return NULL;
	}
	buf = malloc((size_t) dim + 1);
	if (buf != NULL) {
		memcpy(buf, g_ricordo.dati, (size_t) dim);
		g_ricordo.da = NAS_ORA();
	}
	return buf;
}

static void ricordo_metti(const char *p, const char *dati, unsigned dim, unsigned long long data)
{
	ricordo_via();
	if (dim == 0 || dim > RICORDO_MASSIMO || strlen(p) >= sizeof(g_ricordo.percorso)) {
		return;
	}
	g_ricordo.dati = malloc(dim);
	if (g_ricordo.dati == NULL) {
		return;
	}
	memcpy(g_ricordo.dati, dati, dim);
	copia(g_ricordo.percorso, sizeof(g_ricordo.percorso), p);
	g_ricordo.dim = dim;
	g_ricordo.data = data;
	g_ricordo.da = NAS_ORA();
}

void bmc_nas_imposta(const char *ip, const char *utente, const char *password, int versione)
{
	if (versione < 0 || versione > 5) {
		versione = 0;
	}

	if (strcmp(ip ? ip : "", g_ip) != 0 || strcmp(utente ? utente : "", g_utente) != 0 ||
	    strcmp(password ? password : "", g_password) != 0 || versione != g_versione) {
		bmc_nas_scollega();
	}
	copia(g_ip, sizeof(g_ip), ip);
	copia(g_utente, sizeof(g_utente), utente);
	copia(g_password, sizeof(g_password), password);
	g_versione = versione;
}




void bmc_nas_imposta_condivisione(const char *nome)
{
	if (nome == NULL || nome[0] == '\0') {
		nome = BMC_NAS_CONDIVISIONE;
	}
	if (strcmp(nome, g_condivisione) != 0) {
		bmc_nas_scollega();
	}
	copia(g_condivisione, sizeof(g_condivisione), nome);
}

const char *bmc_nas_condivisione(void)
{
	return g_condivisione;
}




unsigned bmc_nas_destinazione(void)
{
	const char *nomi[3];
	unsigned h = 2166136261u;
	int i;

	nomi[0] = g_ip;
	nomi[1] = g_utente;
	nomi[2] = g_condivisione;
	for (i = 0; i < 3; i++) {
		const unsigned char *p = (const unsigned char *) nomi[i];

		do {
			h = (h ^ (unsigned) tolower(*p)) * 16777619u;
		} while (*p++ != '\0');
	}
	return h;
}


int bmc_nas_stesso(unsigned destinazione)
{
	if (destinazione == bmc_nas_destinazione()) {
		return 1;
	}
	copia(g_errore, sizeof(g_errore), "The NAS was changed after this file was opened");
	return 0;
}

int bmc_nas_configurato(void)
{
	return g_ip[0] != '\0';
}

int bmc_nas_collegato(void)
{
	return g_smb2 != NULL;
}

int bmc_nas_permetti_collegamento(int si)
{
	int prima = g_puo_collegarsi;

	g_puo_collegarsi = si;
	return prima;
}

const char *bmc_nas_errore(void)
{
	return g_errore;
}

const char *bmc_nas_versione_usata(void)
{
	return nomi_versioni[g_versione];
}






extern void sid_preload_rete_entra(void) __attribute__((weak));
extern void sid_preload_rete_esci(void) __attribute__((weak));

extern void bmc_carica_avanza(unsigned long fatti, unsigned long tutti) __attribute__((weak));
static void rete_del_lettore_esci(int *tenuta)
{
	if (*tenuta && sid_preload_rete_esci) {
		sid_preload_rete_esci();
	}
}
#define RETE_DEL_LETTORE() \
  int rete_del_lettore_tenuta __attribute__((cleanup(rete_del_lettore_esci), unused)) = \
      (sid_preload_rete_entra ? (sid_preload_rete_entra(), 1) : 0)


static void spiega(const char *msg, int err)
{
	if (msg == NULL) {
		msg = "";
	}
	if (strstr(msg, "LOGON_FAILURE") || strstr(msg, "ACCESS_DENIED") ||
	    strstr(msg, "WRONG_PASSWORD") || strstr(msg, "ACCOUNT")) {
		copia(g_errore, sizeof(g_errore), "Wrong user name or password");
	} else if (strstr(msg, "BAD_NETWORK_NAME")) {
		snprintf(g_errore, sizeof(g_errore), "Share \"%s\" not found on the NAS", g_condivisione);
	} else if (strstr(msg, "NOT_SUPPORTED") || strstr(msg, "egotiat")) {
		copia(g_errore, sizeof(g_errore), "The NAS refuses this SMB version");
	} else if (strstr(msg, "onnect") || strstr(msg, "imeout") || strstr(msg, "imed out") ||
		   err == -ETIMEDOUT || err == -ECONNREFUSED) {
		copia(g_errore, sizeof(g_errore), "NAS not reachable");
	} else if (msg[0] != '\0') {
		copia(g_errore, sizeof(g_errore), msg);
	} else {
		snprintf(g_errore, sizeof(g_errore), "NAS error %d", err);
	}
}

static unsigned g_sessione;

static int g_collegando;




static uint64_t g_sessione_nas;
static char g_sessione_ip[sizeof(g_ip)];






#define A_VUOTO_SECONDI 10
extern time_t bmc_smb_monotonic_seconds(void);
static time_t g_a_vuoto;


static int scaduta(void)
{
	return (unsigned) smb2_get_nterror(g_smb2) == 0xC00000B5U;
}


static void sessione_muta_via(void)
{
	RETE_DEL_LETTORE();
	g_sessione++;
	ricordo_via();
	if (g_smb2 != NULL) {
		smb2_destroy_context(g_smb2);
		g_smb2 = NULL;
	}
}

static struct smb2fh *apri_per_leggere(const char *p)
{
	struct smb2fh *fh = smb2_open(g_smb2, p, O_RDONLY);

	if (fh == NULL && scaduta()) {
		fh = smb2_open(g_smb2, p, O_RDONLY);
	}
	return fh;
}

static int leggi_o_rileggi(struct smb2fh *fh, void *dati, uint32_t quanti, uint64_t da)
{
	int r = smb2_pread(g_smb2, fh, (uint8_t *) dati, quanti, da);

	if (r == -ETIMEDOUT) {
		r = smb2_pread(g_smb2, fh, (uint8_t *) dati, quanti, da);
	}
	return r;
}

static int stat_del_nas(const char *p, struct smb2_stat_64 *st)
{
	int r = smb2_stat(g_smb2, p, st);

	if (r == -ETIMEDOUT) {
		r = smb2_stat(g_smb2, p, st);
	}
	return r;
}

void bmc_nas_scollega(void)
{
	g_a_vuoto = 0;


	if (g_smb2 == NULL && !g_collegando) {
		return;
	}
	RETE_DEL_LETTORE();
	g_sessione++;
	ricordo_via();
	if (g_smb2 != NULL) {
		if (smb2_disconnect_share(g_smb2) == 0) {
			g_sessione_nas = 0;
		}
		smb2_destroy_context(g_smb2);
		g_smb2 = NULL;
	}
}





static void sessione_morta_via(void)
{
	if (g_smb2 != NULL && smb2_get_fd(g_smb2) < 0) {
		bmc_nas_scollega();
	}
}

static int collega(int insisti)
{
	RETE_DEL_LETTORE();
	struct smb2_context *s;
	int r;

	sessione_morta_via();
	if (g_smb2 != NULL) {
		return 0;
	}
	g_errore[0] = '\0';
	if (g_ip[0] == '\0') {
		copia(g_errore, sizeof(g_errore), "NAS IP address not set");
		return -1;
	}
	if (g_condivisione[0] == '\0') {
		copia(g_errore, sizeof(g_errore), "NAS Path not set");
		return -1;
	}
	if (!g_puo_collegarsi) {
		copia(g_errore, sizeof(g_errore), "NAS not connected");
		return -1;
	}
	const time_t adesso = bmc_smb_monotonic_seconds();
	if (!insisti && g_a_vuoto != 0 && adesso - g_a_vuoto < A_VUOTO_SECONDI) {
		copia(g_errore, sizeof(g_errore), "NAS not reachable");
		return -1;
	}
	g_a_vuoto = 0;
#ifdef BMC_SOCK_CIRCLE
	{
		char nostro[32];
		if (!circle_get_network_ip_address(nostro, sizeof(nostro))) {
			copia(g_errore, sizeof(g_errore), "No network (Network Device is Off?)");
			return -1;
		}
	}
#endif
	const unsigned long t0 = NAS_ORA();
	(void) t0;
	smb2_set_random_provider(bmc_smb_casuali);
	s = smb2_init_context();
	if (s == NULL) {
		copia(g_errore, sizeof(g_errore), "Out of memory");
		return -1;
	}
	smb2_set_security_mode(s, SMB2_NEGOTIATE_SIGNING_ENABLED);
	smb2_set_version(s, versioni[g_versione]);
	smb2_set_user(s, g_utente);
	smb2_set_password(s, g_password);
	smb2_set_timeout(s, 5);
	if (g_sessione_nas != 0 && strcmp(g_sessione_ip, g_ip) == 0) {
		smb2_set_previous_session_id(s, g_sessione_nas);
	}
	OSS_ACCENDI(g_ip);
	g_collegando = 1;
	r = smb2_connect_share(s, g_ip, g_condivisione, NULL);
	g_collegando = 0;
	const int oss_era = OSS_SPEGNI();
	if (r < 0) {



		switch ((unsigned) smb2_get_nterror(s)) {
		case 0xC000006DU:
		case 0xC000006AU:
		case 0xC0000064U:
		case 0xC000006EU:
		case 0xC0000072U:
		case 0xC0000234U:
			copia(g_errore, sizeof(g_errore), "Wrong user name or password");
			break;
		case 0xC0000022U:
			snprintf(g_errore, sizeof(g_errore), "The NAS denies access to \"%s\"", g_condivisione);
			break;
		case 0xC00000CCU:
			snprintf(g_errore, sizeof(g_errore), "Share \"%s\" not found on the NAS", g_condivisione);
			break;
		default:
			spiega(smb2_get_error(s), r);
			break;
		}
		NAS_REGISTRA("collegamento a %s (%s) fallito dopo %lu ms: %s", g_ip,
		             g_condivisione, (NAS_ORA() - t0) / 1000UL, g_errore);
		OSS_SCRIVI(oss_era);
		smb2_destroy_context(s);
		if (bmc_smb_monotonic_seconds() - adesso >= 2) {
			g_a_vuoto = bmc_smb_monotonic_seconds();
		}
		return -1;
	}
	g_smb2 = s;
	g_sessione_nas = 0;
	smb2_get_session_id(s, &g_sessione_nas);
	copia(g_sessione_ip, sizeof(g_sessione_ip), g_ip);
	NAS_REGISTRA("collegato a %s (%s, %s) in %lu ms", g_ip, g_condivisione,
	             nomi_versioni[g_versione], (NAS_ORA() - t0) / 1000UL);
	OSS_SCRIVI(oss_era);
	return 0;
}

int bmc_nas_collega(void)
{
	return collega(1);
}


static int percorso_smb(const char *p, char *out, size_t max)
{
	size_t n;
	char *c;

	if (p == NULL) {
		return -1;
	}
	if (strncasecmp(p, "NAS:", 4) == 0) {
		p += 4;
	}
	while (*p == '/' || *p == '\\') {
		p++;
	}
	n = strlen(p);
	if (n >= max) {
		return -1;
	}
	memcpy(out, p, n + 1);
	while (n > 0 && (out[n - 1] == '/' || out[n - 1] == '\\')) {
		out[--n] = '\0';
	}
	for (c = out; *c; c++) {
		if (*c == '/') {
			*c = '\\';
		}
	}
	return 0;
}



static void forse_caduta(int r)
{
	if (r == -ETIMEDOUT) {
		sessione_muta_via();
	} else if (r == -ENOTCONN || r == -ECONNRESET || r == -EPIPE || r == -EIO) {
		bmc_nas_scollega();
	}
}

int bmc_nas_leggi_tutto(const char *percorso, char **dati, unsigned *dimensione)
{
	RETE_DEL_LETTORE();
	char p[1024];
	struct smb2_stat_64 st;
	struct smb2fh *fh;
	char *buf;
	uint64_t fatto = 0;
	uint32_t pezzo;
	int r;

	*dati = NULL;
	*dimensione = 0;
	if (percorso_smb(percorso, p, sizeof(p)) < 0) {
		return -ENAMETOOLONG;
	}
	if (collega(0) < 0) {
		return -EIO;
	}
	fh = apri_per_leggere(p);
	if (fh == NULL) {
		r = -ENOENT;
		spiega(smb2_get_error(g_smb2), r);
		if (scaduta()) {
			sessione_muta_via();
		}
		return r;
	}
	r = smb2_fstat(g_smb2, fh, &st);
	if (r == -ETIMEDOUT) {
		forse_caduta(r);
		return r;
	}
	if (r < 0 || st.smb2_type == SMB2_TYPE_DIRECTORY) {
		smb2_close(g_smb2, fh);
		return r < 0 ? r : -EISDIR;
	}
	if (st.smb2_size > BMC_NAS_MASSIMO) {
		smb2_close(g_smb2, fh);
		copia(g_errore, sizeof(g_errore), "File too big for the NAS (32 MB)");
		return -EFBIG;
	}
	const unsigned long long data = (unsigned long long) st.smb2_mtime * 1000000000ULL + st.smb2_mtime_nsec;
	buf = ricordo_prendi(p, st.smb2_size, data);
	if (buf != NULL) {
		smb2_close(g_smb2, fh);
		*dati = buf;
		*dimensione = (unsigned) st.smb2_size;
		return 0;
	}
	buf = malloc((size_t) st.smb2_size + 1);
	if (buf == NULL) {
		smb2_close(g_smb2, fh);
		return -ENOMEM;
	}
	pezzo = smb2_get_max_read_size(g_smb2);
	if (pezzo == 0 || pezzo > PEZZO) {
		pezzo = PEZZO;
	}
	const unsigned long t0 = NAS_ORA();
	unsigned long lenta = 0;
	unsigned richieste = 0;
	(void) t0;
	while (fatto < st.smb2_size) {
		uint32_t vuoi = (uint32_t) (st.smb2_size - fatto);
		if (vuoi > pezzo) {
			vuoi = pezzo;
		}
		const unsigned long t1 = NAS_ORA();
		r = leggi_o_rileggi(fh, buf + fatto, vuoi, fatto);
		if (NAS_ORA() - t1 > lenta) {
			lenta = NAS_ORA() - t1;
		}
		richieste++;
		if (r < 0) {
			spiega(smb2_get_error(g_smb2), r);
			if (r != -ETIMEDOUT) {
				smb2_close(g_smb2, fh);
			}
			forse_caduta(r);
			free(buf);
			return r;
		}
		if (r == 0) {
			break;
		}
		fatto += (uint64_t) r;
		AVANZA();
		if (bmc_carica_avanza) {
			bmc_carica_avanza((unsigned long) fatto, (unsigned long) st.smb2_size);
		}
	}
	smb2_close(g_smb2, fh);
	{
		const unsigned long ms = (NAS_ORA() - t0) / 1000UL;
		(void) ms;
		NAS_REGISTRA("letti %lu byte di %s in %lu ms (%lu KB/s), %u richieste da %u byte, "
		             "la piu' lenta %lu ms", (unsigned long) fatto, p, ms,
		             ms ? (unsigned long) (fatto / ms) : 0UL, richieste, (unsigned) pezzo,
		             lenta / 1000UL);
	}
	(void) lenta;
	(void) richieste;
	if (fatto == st.smb2_size) {
		ricordo_metti(p, buf, (unsigned) fatto, data);
	}
	*dati = buf;
	*dimensione = (unsigned) fatto;
	return 0;
}

int bmc_nas_scrivi(const char *percorso, const char *dati, unsigned da, unsigned quanti, int crea)
{
	RETE_DEL_LETTORE();
	char p[1024];
	struct smb2fh *fh;
	uint32_t pezzo;
	unsigned fatto = 0;
	int r;

	if (percorso_smb(percorso, p, sizeof(p)) < 0) {
		return -ENAMETOOLONG;
	}
	if (bmc_nas_collega() < 0) {
		return -EIO;
	}
	ricordo_via();

	fh = smb2_open(g_smb2, p, crea == 2 ? (O_WRONLY | O_CREAT | O_EXCL) : crea ? (O_WRONLY | O_CREAT | O_TRUNC) : O_WRONLY);
	if (fh == NULL) {
		spiega(smb2_get_error(g_smb2), -EACCES);
		if (scaduta()) {
			sessione_muta_via();
		}
		return crea == 2 ? -EEXIST : -EACCES;
	}
	pezzo = smb2_get_max_write_size(g_smb2);
	if (pezzo == 0 || pezzo > PEZZO) {
		pezzo = PEZZO;
	}
	while (fatto < quanti) {
		uint32_t vuoi = quanti - fatto;
		if (vuoi > pezzo) {
			vuoi = pezzo;
		}
		r = smb2_pwrite(g_smb2, fh, (const uint8_t *) dati + da + fatto, vuoi, (uint64_t) da + fatto);
		if (r <= 0) {
			spiega(smb2_get_error(g_smb2), r);
			if (r != -ETIMEDOUT) {
				smb2_close(g_smb2, fh);
			}
			forse_caduta(r < 0 ? r : -EIO);
			return r < 0 ? r : -EIO;
		}
		fatto += (unsigned) r;
		AVANZA();
	}
	r = smb2_close(g_smb2, fh);
	if (r < 0) {
		spiega(smb2_get_error(g_smb2), r);
		forse_caduta(r);
		return r;
	}
	return 0;
}




struct file_nas {
	struct smb2fh *fh;
	unsigned sessione;
	uint32_t pezzo;
};

void *bmc_nas_apri(const char *percorso, int come, unsigned long long *dimensione)
{
	RETE_DEL_LETTORE();
	char p[1024];
	struct smb2_stat_64 st;
	struct file_nas *f;

	if (percorso_smb(percorso, p, sizeof(p)) < 0 || collega(come != 0) < 0) {
		return NULL;
	}
	f = malloc(sizeof(*f));
	if (f == NULL) {
		return NULL;
	}
	if (come != 0) {
		ricordo_via();
	}
	f->fh = come == 0 ? apri_per_leggere(p) : smb2_open(g_smb2, p, come == 2 ? (O_WRONLY | O_CREAT | O_EXCL) : (O_WRONLY | O_CREAT | O_TRUNC));
	if (f->fh == NULL) {
		spiega(smb2_get_error(g_smb2), -EACCES);
		if (scaduta()) {
			sessione_muta_via();
		}
		sessione_morta_via();
		free(f);
		return NULL;
	}
	f->sessione = g_sessione;
	f->pezzo = come == 0 ? smb2_get_max_read_size(g_smb2) : smb2_get_max_write_size(g_smb2);
	if (f->pezzo == 0 || f->pezzo > PEZZO) {
		f->pezzo = PEZZO;
	}
	if (dimensione != NULL) {
		const int r = smb2_fstat(g_smb2, f->fh, &st);
		if (r < 0 || st.smb2_type == SMB2_TYPE_DIRECTORY) {
			if (r != -ETIMEDOUT) {
				smb2_close(g_smb2, f->fh);
			}
			forse_caduta(r);
			free(f);
			return NULL;
		}
		*dimensione = st.smb2_size;
	}
	return f;
}

int bmc_nas_leggi_pezzo(void *fp, void *dati, unsigned quanti, unsigned long long da)
{
	RETE_DEL_LETTORE();
	struct file_nas *f = fp;
	unsigned fatto = 0;

	if (g_smb2 == NULL || f->sessione != g_sessione) {
		return -EIO;
	}
	while (fatto < quanti) {
		const uint32_t vuoi = quanti - fatto > f->pezzo ? f->pezzo : quanti - fatto;
		const int r = leggi_o_rileggi(f->fh, (uint8_t *) dati + fatto, vuoi, da + fatto);
		if (r < 0) {
			spiega(smb2_get_error(g_smb2), r);
			forse_caduta(r);
			return r;
		}
		if (r == 0) {
			break;
		}
		fatto += (unsigned) r;
		AVANZA();
	}
	return (int) fatto;
}

int bmc_nas_scrivi_pezzo(void *fp, const void *dati, unsigned quanti, unsigned long long da)
{
	RETE_DEL_LETTORE();
	struct file_nas *f = fp;
	unsigned fatto = 0;

	if (g_smb2 == NULL || f->sessione != g_sessione) {
		return -EIO;
	}
	while (fatto < quanti) {
		const uint32_t vuoi = quanti - fatto > f->pezzo ? f->pezzo : quanti - fatto;
		const int r = smb2_pwrite(g_smb2, f->fh, (const uint8_t *) dati + fatto, vuoi, da + fatto);
		if (r <= 0) {
			spiega(smb2_get_error(g_smb2), r);
			forse_caduta(r < 0 ? r : -EIO);
			return r < 0 ? r : -EIO;
		}
		fatto += (unsigned) r;
		AVANZA();
	}
	return 0;
}

int bmc_nas_chiudi(void *fp)
{
	RETE_DEL_LETTORE();
	struct file_nas *f = fp;
	int r = -EIO;

	if (g_smb2 != NULL && f->sessione == g_sessione) {
		r = smb2_close(g_smb2, f->fh);
		if (r < 0) {
			spiega(smb2_get_error(g_smb2), r);
			forse_caduta(r);
		}
	}
	free(f);
	return r < 0 ? r : 0;
}

int bmc_nas_stat(const char *percorso, unsigned long long *dimensione, int *cartella)
{
	RETE_DEL_LETTORE();
	char p[1024];
	struct smb2_stat_64 st;
	int r;

	if (percorso_smb(percorso, p, sizeof(p)) < 0) {
		return -ENAMETOOLONG;
	}
	if (collega(0) < 0) {
		return -EIO;
	}
	r = stat_del_nas(p, &st);
	if (r < 0) {
		forse_caduta(r);
		return r;
	}
	*dimensione = st.smb2_size;
	*cartella = st.smb2_type == SMB2_TYPE_DIRECTORY;
	return 0;
}



#define bmc_nas_collega() collega(0)
#define smb2_stat(contesto, percorso, st) stat_del_nas(percorso, st)



int bmc_nas_firma(const char *percorso, unsigned long long *dimensione, unsigned long long *data)
{
	RETE_DEL_LETTORE();
	char p[1024];
	struct smb2_stat_64 st;
	int r;

	if (percorso_smb(percorso, p, sizeof(p)) < 0) {
		return -ENAMETOOLONG;
	}
	if (bmc_nas_collega() < 0) {
		return -EIO;
	}
	r = smb2_stat(g_smb2, p, &st);
	if (r < 0) {
		forse_caduta(r);
		return r;
	}
	*dimensione = st.smb2_size;
	*data = st.smb2_mtime * 1000000000ULL + st.smb2_mtime_nsec;
	return 0;
}

struct cartella_nas {
	struct smb2dir *dir;
	unsigned sessione;
	unsigned long long misura;
};
#undef bmc_nas_collega
#undef smb2_stat


int bmc_nas_proprieta(const char *percorso, unsigned long long *dimensione, int *cartella, long long *creata, long long *modificata)
{
	RETE_DEL_LETTORE();
	char p[1024];
	struct smb2_stat_64 st;
	int r;

	if (percorso_smb(percorso, p, sizeof(p)) < 0) {
		return -ENAMETOOLONG;
	}
	if (collega(0) < 0) {
		return -EIO;
	}
	r = stat_del_nas(p, &st);
	if (r < 0) {
		forse_caduta(r);
		return r;
	}
	*dimensione = st.smb2_size;
	*cartella = st.smb2_type == SMB2_TYPE_DIRECTORY;
	*creata = (long long) st.smb2_btime;
	*modificata = (long long) st.smb2_mtime;
	return 0;
}

void *bmc_nas_apri_cartella(const char *percorso)
{
	RETE_DEL_LETTORE();
	char p[1024];
	struct cartella_nas *c;
	struct smb2dir *d;

	if (percorso_smb(percorso, p, sizeof(p)) < 0 || collega(0) < 0) {
		return NULL;
	}
	d = smb2_opendir(g_smb2, p);
	if (d == NULL && scaduta()) {
		d = smb2_opendir(g_smb2, p);
	}
	if (d == NULL) {
		spiega(smb2_get_error(g_smb2), -ENOENT);
		if (scaduta()) {
			sessione_muta_via();
		}
		return NULL;
	}
	c = malloc(sizeof(*c));
	if (c == NULL) {
		smb2_closedir(g_smb2, d);
		return NULL;
	}
	c->dir = d;
	c->sessione = g_sessione;
	c->misura = 0;
	return c;
}


int bmc_nas_leggi_cartella(void *cp, char *nome, int max, int *cartella)
{
	RETE_DEL_LETTORE();
	struct cartella_nas *c = cp;
	struct smb2dirent *e;

	if (c == NULL || g_smb2 == NULL || c->sessione != g_sessione) {
		return 0;
	}
	while ((e = smb2_readdir(g_smb2, c->dir)) != NULL) {
		if (e->name == NULL || strcmp(e->name, ".") == 0 || strcmp(e->name, "..") == 0) {
			continue;
		}
		snprintf(nome, (size_t) max, "%s", e->name);
		*cartella = e->st.smb2_type == SMB2_TYPE_DIRECTORY;
		c->misura = e->st.smb2_size;
		return 1;
	}
	return 0;
}


unsigned long long bmc_nas_misura_voce(void *cp)
{
	return cp != NULL ? ((struct cartella_nas *) cp)->misura : 0;
}

void bmc_nas_riavvolgi_cartella(void *cp)
{
	RETE_DEL_LETTORE();
	struct cartella_nas *c = cp;

	if (c != NULL && g_smb2 != NULL && c->sessione == g_sessione) {
		smb2_rewinddir(g_smb2, c->dir);
	}
}

void bmc_nas_chiudi_cartella(void *cp)
{
	RETE_DEL_LETTORE();
	struct cartella_nas *c = cp;

	if (c == NULL) {
		return;
	}
	if (g_smb2 != NULL && c->sessione == g_sessione) {
		smb2_closedir(g_smb2, c->dir);
	}
	free(c);
}





static int cancella(const char *percorso, int comunque)
{
	RETE_DEL_LETTORE();
	char p[1024];
	int r;

	if (percorso_smb(percorso, p, sizeof(p)) < 0) {
		return -ENAMETOOLONG;
	}
	if (bmc_nas_collega() < 0) {
		return -EIO;
	}
	ricordo_via();
	r = smb2_unlink_exclusive(g_smb2, p);
	if (r == -ETXTBSY && comunque) {
		r = smb2_unlink(g_smb2, p);
	}
	forse_caduta(r);
	return r;
}

int bmc_nas_cancella(const char *percorso)
{
	return cancella(percorso, 0);
}

int bmc_nas_cancella_comunque(const char *percorso)
{
	return cancella(percorso, 1);
}

int bmc_nas_in_attesa(void)
{
	return g_smb2 != NULL && (unsigned) smb2_get_nterror(g_smb2) == 0xC0000056U;
}

int bmc_nas_risponde(void)
{
	return g_smb2 != NULL && smb2_get_fd(g_smb2) >= 0;
}

int bmc_nas_rinomina(const char *da, const char *a)
{
	RETE_DEL_LETTORE();
	char p[1024], q[1024];
	int r;

	if (percorso_smb(da, p, sizeof(p)) < 0 || percorso_smb(a, q, sizeof(q)) < 0) {
		return -ENAMETOOLONG;
	}
	if (bmc_nas_collega() < 0) {
		return -EIO;
	}
	ricordo_via();
	r = smb2_rename(g_smb2, p, q);
	forse_caduta(r);
	return r;
}


int bmc_nas_cancella_cartella(const char *percorso)
{
	RETE_DEL_LETTORE();
	char p[1024];
	int r;

	if (percorso_smb(percorso, p, sizeof(p)) < 0) {
		return -ENAMETOOLONG;
	}
	if (bmc_nas_collega() < 0) {
		return -EIO;
	}
	r = smb2_rmdir(g_smb2, p);
	forse_caduta(r);
	return r;
}


int bmc_nas_crea_cartella(const char *percorso)
{
	RETE_DEL_LETTORE();
	char p[1024];
	int r;

	if (percorso_smb(percorso, p, sizeof(p)) < 0) {
		return -ENAMETOOLONG;
	}
	if (bmc_nas_collega() < 0) {
		return -EIO;
	}
	r = smb2_mkdir(g_smb2, p);
	forse_caduta(r);
	return r;
}

































































































































































































































































































































































































































