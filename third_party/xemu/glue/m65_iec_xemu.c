











#include "xemu/emutools.h"
#include "xemu/cia6526.h"
#include "io_mapper.h"
#include "vic4.h"
#include "dma65.h"
#include <stdint.h>
#include <stdio.h>

extern int  bmc_m65_iec_presente(void);
extern void bmc_m65_iec_host(int atn_giu, int clk_giu, int data_giu);
extern int  bmc_m65_iec_linee(void);
extern void bmc_m65_iec_avanza(int64_t dt);
extern unsigned int cpu_cycles_per_scanline;
extern int cpu65_step(int run_for_cycles);
extern int dma_update_multi_steps(int do_for_cycles);



#define M65_IEC_US ((int64_t)1 << 16)
static int64_t m65_iec_ora = 0;
static int64_t m65_iec_debito = 0;
static int64_t m65_iec_lavoro = -1;
static void (*m65_iec_outa_vera)(Uint8 data) = NULL;
static Uint8 (*m65_iec_ina_vera)(void) = NULL;
unsigned long bmc_m65_iec_scritture = 0;
unsigned long bmc_m65_iec_letture = 0;

static inline void m65_iec_tempo(int cicli, unsigned int per_riga) {
	if (cicli <= 0 || per_riga == 0)
		return;
	const int64_t dt = (int64_t)((double)cicli * (double)videostd_1mhz_cycles_per_scanline / (double)per_riga *
	                             4294967296.0);
	m65_iec_ora += dt >> 16;
	m65_iec_debito += dt;
}


static inline void m65_iec_paga(void) {
	if (m65_iec_debito > 0) {
		bmc_m65_iec_avanza(m65_iec_debito);
		m65_iec_debito = 0;
	}
	if ((bmc_m65_iec_linee() & 7) != 7)
		m65_iec_lavoro = m65_iec_ora;
}

static inline int m65_iec_fine(void) {
	return m65_iec_lavoro >= 0 && m65_iec_ora - m65_iec_lavoro < 200000 * M65_IEC_US;
}

int bmc_m65_cpu65_step(int n) {
	if (!bmc_m65_iec_presente())
		return cpu65_step(n);
	const unsigned int per_riga = cpu_cycles_per_scanline;
	if (n <= 0 || !m65_iec_fine()) {
		const int r = cpu65_step(n);
		m65_iec_tempo(r, per_riga);
		m65_iec_paga();
		return r;
	}
	int pezzo = (int)((double)cpu_cycles_per_scanline / (double)videostd_1mhz_cycles_per_scanline);
	int fatti = 0;
	if (pezzo < 1)
		pezzo = 1;
	while (fatti < n) {
		const int r = cpu65_step(pezzo);
		if (r <= 0)
			break;
		fatti += r;
		m65_iec_tempo(r, per_riga);
		m65_iec_paga();



		if (in_dma || cpu_cycles_per_scanline != per_riga)
			break;
	}
	return fatti;
}

int bmc_m65_dma_update_multi_steps(int n) {
	const unsigned int per_riga = cpu_cycles_per_scanline;
	const int r = dma_update_multi_steps(n);
	if (bmc_m65_iec_presente()) {
		m65_iec_tempo(r, per_riga);
		m65_iec_paga();
	}
	return r;
}


void bmc_m65_iec_linee_del_mega65(void) {
	const Uint8 pin = (Uint8)(cia2.PRA | (Uint8)~cia2.DDRA);
	bmc_m65_iec_host((pin & 0x08) != 0, (pin & 0x10) != 0, (pin & 0x20) != 0);
}

static void m65_iec_outa(Uint8 data) {
	m65_iec_outa_vera(data);
	if (!bmc_m65_iec_presente())
		return;
	m65_iec_paga();
	bmc_m65_iec_linee_del_mega65();
	m65_iec_lavoro = m65_iec_ora;
	bmc_m65_iec_scritture++;
}

static Uint8 m65_iec_ina(void) {
	const Uint8 v = m65_iec_ina_vera();
	if (!bmc_m65_iec_presente())
		return v;
	m65_iec_paga();
	bmc_m65_iec_letture++;
	const int l = bmc_m65_iec_linee();
	return (Uint8)((v & 0x3F) | ((l & 1) ? 0x40 : 0) | ((l & 2) ? 0x80 : 0));
}



void bmc_m65_iec_aggancia(void) {
	static int detto = 0;
	if (cia2.outa != NULL && cia2.outa != m65_iec_outa) {
		m65_iec_outa_vera = cia2.outa;
		cia2.outa = m65_iec_outa;
	}
	if (cia2.ina != NULL && cia2.ina != m65_iec_ina) {
		m65_iec_ina_vera = cia2.ina;
		cia2.ina = m65_iec_ina;
	}
	if (!detto && m65_iec_outa_vera != NULL && m65_iec_ina_vera != NULL) {
		detto = 1;
		printf("[M65] IEC: la CIA2 di Xemu va al bus (ATN, CLK, DATA)\n");
	}
}
