



























#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "xemu/emutools.h"
#include "sdcard.h"

extern int videostd_frametime;

static Uint8 m65_344_controllo = 0;
static int m65_344_traccia[2];
static unsigned long m65_344_passi = 0, m65_344_scritture = 0;


#define M65_344_EVENTI 128
typedef struct {
	unsigned long long t;
	Uint8 c;
	unsigned char tr[2];
} m65_344_evento_t;
static m65_344_evento_t m65_344_coda[M65_344_EVENTI];
static int m65_344_primo = 0, m65_344_quanti = 0;
static unsigned long long m65_344_ora = 0;
static unsigned long long m65_344_ferro = 0;
static Uint8 m65_344_passo = 0x80;
static Uint8 m65_344_ctrl_ferro = 0;
static Uint8 m65_344_visto = 0;
static int m65_344_traccia_vista[2];
static int m65_344_spia_fotogramma[2];
static int m65_537_rossa_fotogramma[2] = { 1, 1 };
static unsigned long m65_344_piene = 0;





#define M65_537_PASSO 41350ULL

static int m65_344_accesa(Uint8 c, int d, unsigned long long us) {
	(void)us;
	return (c & 7) == d && (c & 32) != 0;
}

static int m65_537_rossa(Uint8 c, int d, unsigned long long us) {
	if ((c & 7) != d || (c & 32) || !(c & 64))
		return 1;
	return ((us / M65_537_PASSO) & 1) == 0;
}

static void m65_344_mostra(const m65_344_evento_t *e) {
	int d;
	m65_344_visto = e->c;
	m65_344_traccia_vista[0] = e->tr[0];
	m65_344_traccia_vista[1] = e->tr[1];
	for (d = 0; d < 2; d++)
		m65_344_spia_fotogramma[d] |= m65_344_accesa(m65_344_visto, d, e->t);
}

static void m65_344_accoda(unsigned long long t) {
	m65_344_evento_t *e;
	if (m65_344_quanti > 0) {
		e = &m65_344_coda[(m65_344_primo + m65_344_quanti - 1) % M65_344_EVENTI];
		if (e->t == t) {
			e->c = m65_344_ctrl_ferro;
			e->tr[0] = (unsigned char)m65_344_traccia[0];
			e->tr[1] = (unsigned char)m65_344_traccia[1];
			return;
		}
	}
	if (m65_344_quanti == M65_344_EVENTI) {
		m65_344_mostra(&m65_344_coda[m65_344_primo]);
		m65_344_primo = (m65_344_primo + 1) % M65_344_EVENTI;
		m65_344_quanti--;
		m65_344_piene++;
	}
	e = &m65_344_coda[(m65_344_primo + m65_344_quanti) % M65_344_EVENTI];
	e->t = t;
	e->c = m65_344_ctrl_ferro;
	e->tr[0] = (unsigned char)m65_344_traccia[0];
	e->tr[1] = (unsigned char)m65_344_traccia[1];
	m65_344_quanti++;
}

extern void fdc_write_reg(int addr, Uint8 data);
void bmc_m65_344_fdc_write_reg(int addr, Uint8 data) {
	const unsigned long long t = m65_344_ferro > m65_344_ora ? m65_344_ferro : m65_344_ora;
	unsigned long long attesa = 0;
	int cambia = 0;
	m65_344_scritture++;
	if (addr == 0) {
		m65_344_controllo = data;
		if (data != m65_344_ctrl_ferro) {
			m65_344_ctrl_ferro = data;
			cambia = 1;
		}
	} else if (addr == 1) {
		const int d = m65_344_controllo & 7;
		switch (data & 0xF8) {
			case 0x10:
				if (d < 2 && !(data & 4) && m65_344_traccia[d] > 0) {
					m65_344_traccia[d]--;
					m65_344_passi++;
					cambia = 1;
				}
				attesa = (unsigned long long)m65_344_passo * 125ULL / 2ULL;
				break;
			case 0x18:
				if (d < 2 && m65_344_traccia[d] < 128) {
					m65_344_traccia[d]++;
					m65_344_passi++;
					cambia = 1;
				}
				attesa = (unsigned long long)m65_344_passo * 125ULL / 2ULL;
				break;
			case 0x20:
				m65_344_controllo |= 32;
				attesa = 1000000ULL;
				break;
			default:
				break;
		}
	} else if (addr == 9) {
		m65_344_passo = data;
	}
	if (cambia)
		m65_344_accoda(t);
	if (attesa)
		m65_344_ferro = t + attesa;
	fdc_write_reg(addr, data);
}



void bmc_m65_344_tick(void) {
	const unsigned long long inizio = m65_344_ora;
	int d;
	m65_344_ora += videostd_frametime > 0 ? (unsigned long long)videostd_frametime : 20000ULL;
	for (d = 0; d < 2; d++)
		m65_344_spia_fotogramma[d] = m65_344_accesa(m65_344_visto, d, inizio);
	while (m65_344_quanti > 0 && m65_344_coda[m65_344_primo].t <= m65_344_ora) {
		m65_344_mostra(&m65_344_coda[m65_344_primo]);
		m65_344_primo = (m65_344_primo + 1) % M65_344_EVENTI;
		m65_344_quanti--;
	}
	for (d = 0; d < 2; d++) {
		m65_344_spia_fotogramma[d] |= m65_344_accesa(m65_344_visto, d, m65_344_ora);
		m65_537_rossa_fotogramma[d] = m65_537_rossa(m65_344_visto, d, m65_344_ora);
	}
}


int bmc_m65_344_spia(int d) {
	return (d == 0 || d == 1) ? m65_344_spia_fotogramma[d] | m65_537_rossa_fotogramma[d] << 1 : 0;
}


int bmc_m65_344_traccia(int d) {
	return (d == 0 || d == 1) ? m65_344_traccia_vista[d] : 0;
}


const char *bmc_m65_344_nome(int d) {
	int interno = 0;
	const char *s;
	if (d != 0 && d != 1)
		return "";
	s = sdcard_get_mount_info(d, &interno);
	if (s == NULL || !strcmp(s, "<EMPTY>"))
		return "";
	{
		const char *b = strrchr(s, '/');
		return b ? b + 1 : s;
	}
}



extern Uint8 main_ram[];
int bmc_m65_436_unita(int d) {
	const int u = main_ram[0x10113 + (d & 1)];
	return (u >= 8 && u <= 30) ? u : 8 + (d & 1);
}


int bmc_m65_444_testa(int d) {
	return m65_344_traccia[d & 1];
}


void bmc_m65_344_riga(char *riga, int n) {
	snprintf(riga, n, "controllo $%02X (drive %d, motore %d, LED %d), tracce %d e %d, passi %lu, scritture %lu, spie %d %d, "
	         "dischetti '%s' '%s', ferro +%llu ms, in coda %d, piena %lu, passo $%02X", m65_344_controllo, m65_344_controllo & 7,
	         (m65_344_controllo >> 5) & 1, (m65_344_controllo >> 6) & 1, m65_344_traccia_vista[0], m65_344_traccia_vista[1],
	         m65_344_passi, m65_344_scritture, bmc_m65_344_spia(0), bmc_m65_344_spia(1), bmc_m65_344_nome(0), bmc_m65_344_nome(1),
	         m65_344_ferro > m65_344_ora ? (m65_344_ferro - m65_344_ora) / 1000ULL : 0ULL, m65_344_quanti, m65_344_piene,
	         m65_344_passo);
}
