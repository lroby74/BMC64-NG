















#include <stdint.h>
#include <stdio.h>
#include "m65_drivesuono_campioni.h"
#include "m65_drivesuono_1581.h"

#define M65_DS_DRIVE 4

static const signed char m65_ds_niente[1] = { 0 };
static const signed char *m65_ds_motore[M65_DS_DRIVE] = { m65_ds_niente, m65_ds_niente, m65_ds_niente, m65_ds_niente };
static const signed char *m65_ds_passo[M65_DS_DRIVE] = { m65_ds_niente, m65_ds_niente, m65_ds_niente, m65_ds_niente };
static int m65_ds_volpasso[M65_DS_DRIVE];
static int m65_ds_1581[M65_DS_DRIVE] = { 1, 1, 0, 0 };
static int m65_ds_traccia_f011[2];
static int m65_ds_motore_su[M65_DS_DRIVE];
static int m65_ds_acceso = 0;
static int m65_ds_volume = 1000;
static int m65_ds_scelto = 0;
unsigned long bmc_m65_ds_passi = 0;
unsigned long bmc_m65_ds_motori = 0;
unsigned long bmc_m65_ds_quadri = 0;
unsigned long bmc_m65_ds_dischetti = 0;


void bmc_m65_drive_suono_ferma(int d) {
	if (d < 0 || d >= M65_DS_DRIVE)
		return;
	m65_ds_motore[d] = m65_ds_niente;
	m65_ds_passo[d] = m65_ds_niente;
	m65_ds_volpasso[d] = 0;
}

void bmc_m65_drive_suono_imposta(int acceso, int volume) {
	int d;
	m65_ds_acceso = acceso ? 1 : 0;
	m65_ds_volume = volume < 0 ? 0 : (volume > 4000 ? 4000 : volume);
	if (!m65_ds_acceso) {
		for (d = 0; d < M65_DS_DRIVE; d++)
			bmc_m65_drive_suono_ferma(d);
	}
}


void bmc_m65_drive_suono_modello(int d, int mille581) {
	if (d < 0 || d >= M65_DS_DRIVE)
		return;
	m65_ds_1581[d] = mille581 ? 1 : 0;
}


static int m65_ds_motore_gira(int d) {
	const signed char *p = m65_ds_motore[d];
	return (p >= spinup && p < &spinup[sizeof(spinup)])
	    || (p >= hum && p < &hum[sizeof(hum)])
	    || (p >= u1581_spinup && p < &u1581_spinup[sizeof(u1581_spinup)])
	    || (p >= u1581_hum && p < &u1581_hum[sizeof(u1581_hum)]);
}


void bmc_m65_drive_suono_motore(int d, int su) {
	if (d < 0 || d >= M65_DS_DRIVE || m65_ds_motore_su[d] == (su ? 1 : 0))
		return;
	m65_ds_motore_su[d] = su ? 1 : 0;
	if (su)
		bmc_m65_ds_motori++;
	printf("[M65] drive %d: motore %s (passi %lu, quadri col suono %lu)\n", 8 + d, su ? "acceso" : "spento",
	       bmc_m65_ds_passi, bmc_m65_ds_quadri);
	if (!m65_ds_acceso)
		return;
	if (su)
		m65_ds_motore[d] = m65_ds_1581[d] ? u1581_spinup : spinup;
	else if (m65_ds_motore_gira(d))
		m65_ds_motore[d] = m65_ds_1581[d] ? u1581_spindown : spindown;
}



static void m65_ds_passo_testa(int d, int traccia, int dir, int puo_sbattere) {
	if (!m65_ds_acceso)
		return;
	m65_ds_volpasso[d] = 100 - traccia;
	if (puo_sbattere && traccia == 2 && dir == -1) {
		if (m65_ds_passo[d] < bump || m65_ds_passo[d] > &bump[sizeof(bump)])
			m65_ds_passo[d] = bump;
	} else if (m65_ds_1581[d]) {
		m65_ds_passo[d] = (traccia < 40) ? u1581_stepping : u1581_stepping2;
	} else {
		m65_ds_passo[d] = (traccia < 18) ? stepping : stepping2;
	}
}


void bmc_m65_drive_suono_testa(int d, int traccia, int dir) {
	if (d < 0 || d >= M65_DS_DRIVE)
		return;
	bmc_m65_ds_passi++;
	m65_ds_passo_testa(d, traccia, dir, !m65_ds_1581[d]);
}


void bmc_m65_drive_suono_dischetto(int d, int inserito) {
	if (d < 0 || d >= M65_DS_DRIVE)
		return;
	bmc_m65_ds_dischetti++;
	printf("[M65] drive %d: il dischetto %s\n", 8 + d, inserito ? "entra" : "esce");
	if (!m65_ds_acceso)
		return;
	if (!inserito)
		bmc_m65_drive_suono_ferma(d);
	m65_ds_volpasso[d] = 100;
	if (m65_ds_1581[d])
		m65_ds_passo[d] = inserito ? u1581_insert : u1581_remove;
	else
		m65_ds_passo[d] = inserito ? disk_insert_snd : disk_remove_snd;
}


extern void fdc_write_reg(int addr, uint8_t data);
void bmc_m65_fdc_write_reg(int addr, uint8_t data) {
	if (addr == 0) {
		const int ds = data & 7;
		m65_ds_scelto = ds < 2 ? ds : -1;
		bmc_m65_drive_suono_motore(m65_ds_scelto, (data & 0x20) ? 1 : 0);
	} else if (addr == 1 && m65_ds_scelto >= 0) {
		int *t = &m65_ds_traccia_f011[m65_ds_scelto];
		switch (data & 0xF8) {
			case 0x10:
				if (!(data & 4)) {
					if (*t > 0)
						(*t)--;
					bmc_m65_drive_suono_testa(m65_ds_scelto, *t, -1);
				}
				break;
			case 0x18:
				if (*t < 85)
					(*t)++;
				bmc_m65_drive_suono_testa(m65_ds_scelto, *t, 1);
				break;
			case 0x20:
				bmc_m65_drive_suono_motore(m65_ds_scelto, 1);
				break;
			default:
				break;
		}
	}
	fdc_write_reg(addr, data);
}



static inline int16_t m65_ds_somma(int16_t a, int b) {
	const int s = (int)a + b;
	return (int16_t)(s > 32767 ? 32767 : (s < -32768 ? -32768 : s));
}
void bmc_m65_drive_suono_mescola(int16_t *buf, int quadri) {
	int i, d;
	if (!m65_ds_acceso || buf == NULL)
		return;
	for (i = 0; i < quadri; i++) {
		int v = 0;
		for (d = 0; d < M65_DS_DRIVE; d++) {
			v += (((*m65_ds_motore[d]) * 10) * m65_ds_volume) >> 8;
			v += (((*m65_ds_passo[d]) * m65_ds_volpasso[d]) * m65_ds_volume) >> 8;
		}
		for (d = 0; d < M65_DS_DRIVE; d++) {
			m65_ds_motore[d]++;
			if (m65_ds_motore[d] == &spinup[sizeof(spinup)])
				m65_ds_motore[d] = hum;
			if (m65_ds_motore[d] == &hum[sizeof(hum)])
				m65_ds_motore[d] = hum;
			if (m65_ds_motore[d] == &spindown[sizeof(spindown)])
				m65_ds_motore[d] = m65_ds_niente;
			if (m65_ds_motore[d] == &u1581_spinup[sizeof(u1581_spinup)])
				m65_ds_motore[d] = u1581_hum;
			if (m65_ds_motore[d] == &u1581_hum[sizeof(u1581_hum)])
				m65_ds_motore[d] = u1581_hum;
			if (m65_ds_motore[d] == &u1581_spindown[sizeof(u1581_spindown)])
				m65_ds_motore[d] = m65_ds_niente;
			if (m65_ds_motore[d] == m65_ds_niente + 1)
				m65_ds_motore[d] = m65_ds_niente;
			m65_ds_passo[d]++;
			if (m65_ds_passo[d] == &stepping[sizeof(stepping)] || m65_ds_passo[d] == &stepping2[sizeof(stepping2)] ||
			    m65_ds_passo[d] == &bump[sizeof(bump)] || m65_ds_passo[d] == &disk_insert_snd[sizeof(disk_insert_snd)] ||
			    m65_ds_passo[d] == &disk_remove_snd[sizeof(disk_remove_snd)] ||
			    m65_ds_passo[d] == &u1581_stepping[sizeof(u1581_stepping)] ||
			    m65_ds_passo[d] == &u1581_stepping2[sizeof(u1581_stepping2)] ||
			    m65_ds_passo[d] == &u1581_insert[sizeof(u1581_insert)] || m65_ds_passo[d] == &u1581_remove[sizeof(u1581_remove)] ||
			    m65_ds_passo[d] == m65_ds_niente + 1)
				m65_ds_passo[d] = m65_ds_niente;
		}
		if (v != 0) {
			buf[2 * i] = m65_ds_somma(buf[2 * i], v);
			buf[2 * i + 1] = m65_ds_somma(buf[2 * i + 1], v);
			bmc_m65_ds_quadri++;
		}
	}
}
