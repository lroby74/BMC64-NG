

















#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "xemu/emutools.h"
#include "xemu/sid.h"
#include "audio65.h"
#include "io_mapper.h"

extern struct SidEmulation sid[NUMBER_OF_SIDS];
extern unsigned long circle_get_ticks(void) __attribute__((weak));


extern void bmc_m65_resid_init(int i, unsigned long cicli, unsigned long frequenza);
extern void bmc_m65_resid_scrivi(int i, int reg, int val);
extern void bmc_m65_resid_rendi(int i, short *buf, int n, int modello8580);
extern void bmc_m65_resid_imposta(int i, int filtro, int campionamento);
extern void bmc_m65_resid_dopo(int i, const short *buf, int n);
extern unsigned bmc_m65_resid_richiesta(void);
extern int bmc_m65_resid_voluto(void);
extern int bmc_m65_resid_voluto_filtro(void);
extern int bmc_m65_resid_prepara(int c);
extern void bmc_m65_resid_applica(int i, int c, int f);
int bmc_m65_357_printf(const char *fmt, ...);



static const int m65_357_bit[NUMBER_OF_SIDS] = { 1, 3, 0, 2 };

static int m65_357_indice(const struct SidEmulation *s) {
	const int i = (int)(s - sid);
	return (i >= 0 && i < NUMBER_OF_SIDS) ? i : -1;
}

void bmc_m65_357_sid_init(struct SidEmulation *s, unsigned long cicli, unsigned long frequenza) {
	const int i = m65_357_indice(s);
	if (i >= 0) {
		bmc_m65_resid_init(i, cicli, frequenza);
		__asm__ volatile("sev" ::: "memory");
	}
}



extern void bmc_m65_resid_clock(unsigned long cicli);
void audio65_sid_clock_changed(const int clock) {
	bmc_m65_resid_clock((unsigned long)clock);
	__asm__ volatile("sev" ::: "memory");
}

void bmc_m65_357_sid_write_reg(struct SidEmulation *s, int reg, unsigned char val) {
	const int i = m65_357_indice(s);
	if (i >= 0)
		bmc_m65_resid_scrivi(i, reg, val);
}

void bmc_m65_357_sid_render(struct SidEmulation *s, short *buf, unsigned long len, int step) {
	const int i = m65_357_indice(s);
	(void)step;
	if (i < 0) {
		memset(buf, 0, len * sizeof *buf);
		return;
	}
	bmc_m65_resid_rendi(i, buf, (int)len, (D6XX_registers[0x3C] >> m65_357_bit[i]) & 1);
	bmc_m65_resid_dopo(i, buf, (int)len);
}



void bmc_m65_357_imposta(int filtro, int campionamento) {
	bmc_m65_resid_imposta(-1, filtro, campionamento);
	__asm__ volatile("sev" ::: "memory");
}








static unsigned m65_357_lavori = 0;
static int m65_357_l_c, m65_357_l_f, m65_357_l_core, m65_357_l_tabella;
static unsigned long m65_357_l_ms_tabella, m65_357_l_ms_sid;

void bmc_m65_357_lavoro(void) {
	static unsigned vista = 0;
	const unsigned r = bmc_m65_resid_richiesta();
	if (r == vista)
		return;

	const int c = bmc_m65_resid_voluto();
	const int f = bmc_m65_resid_voluto_filtro();
	const unsigned long t0 = circle_get_ticks ? circle_get_ticks() : 0;
	const int tabella = bmc_m65_resid_prepara(c);
	const unsigned long t1 = circle_get_ticks ? circle_get_ticks() : 0;
	for (int i = 0; i < NUMBER_OF_SIDS; i++) {
		SDL_AtomicLock(&sid[i].spinlock);
		bmc_m65_resid_applica(i, c, f);
		SDL_AtomicUnlock(&sid[i].spinlock);
	}
	vista = r;
	{
		unsigned long core;
		__asm__ volatile("mrs %0, mpidr_el1" : "=r"(core));
		m65_357_l_c = c;
		m65_357_l_f = f;
		m65_357_l_core = (int)(core & 3);
		m65_357_l_tabella = tabella;
		m65_357_l_ms_tabella = (t1 - t0) / 1000UL;
		m65_357_l_ms_sid = ((circle_get_ticks ? circle_get_ticks() : 0) - t1) / 1000UL;
		__atomic_store_n(&m65_357_lavori, m65_357_lavori + 1, __ATOMIC_RELEASE);
	}
}



unsigned bmc_m65_357_ultimo_lavoro(int *c, int *f, int *core, int *tabella, unsigned long *ms_tabella, unsigned long *ms_sid) {
	const unsigned n = __atomic_load_n(&m65_357_lavori, __ATOMIC_ACQUIRE);
	*c = m65_357_l_c;
	*f = m65_357_l_f;
	*core = m65_357_l_core;
	*tabella = m65_357_l_tabella;
	*ms_tabella = m65_357_l_ms_tabella;
	*ms_sid = m65_357_l_ms_sid;
	return n;
}






#define M65_357_RIGHE 16
#define M65_357_LUNGA 200
static char m65_357_righe[M65_357_RIGHE][M65_357_LUNGA];
static unsigned m65_357_scritte = 0;
static unsigned m65_357_lette = 0;
static unsigned long m65_357_perse = 0;
static SDL_SpinLock m65_357_lucchetto = 0;

static int m65_357_numero(char *d, int p, unsigned long u, unsigned base) {
	char t[24];
	int n = 0;
	do {
		t[n++] = "0123456789abcdef"[u % base];
		u /= base;
	} while (u && n < (int)sizeof t);
	while (n > 0 && p < M65_357_LUNGA - 1)
		d[p++] = t[--n];
	return p;
}

int bmc_m65_357_printf(const char *fmt, ...) {
	char riga[M65_357_LUNGA];
	int p = 0;
	va_list ap;
	va_start(ap, fmt);
	for (const char *f = fmt; *f && p < M65_357_LUNGA - 1; f++) {
		if (*f != '%') {
			riga[p++] = *f;
			continue;
		}
		f++;
		int lungo = 0;
		while (*f == 'l') {
			lungo = 1;
			f++;
		}
		if (*f == 'd' || *f == 'i') {
			const long v = lungo ? va_arg(ap, long) : (long)va_arg(ap, int);
			if (v < 0)
				riga[p++] = '-';
			p = m65_357_numero(riga, p, v < 0 ? 0UL - (unsigned long)v : (unsigned long)v, 10);
		} else if (*f == 'u' || *f == 'x') {
			const unsigned long v = lungo ? va_arg(ap, unsigned long) : (unsigned long)va_arg(ap, unsigned);
			p = m65_357_numero(riga, p, v, *f == 'x' ? 16 : 10);
		} else if (*f == 's') {
			const char *s = va_arg(ap, const char *);
			for (s = s ? s : "(null)"; *s && p < M65_357_LUNGA - 1; s++)
				riga[p++] = *s;
		} else if (*f == 'c') {
			riga[p++] = (char)va_arg(ap, int);
		} else if (*f == '%') {
			riga[p++] = '%';
		} else {
			break;
		}
	}
	va_end(ap);
	riga[p] = 0;
	SDL_AtomicLock(&m65_357_lucchetto);
	const unsigned w = m65_357_scritte;
	if (w - __atomic_load_n(&m65_357_lette, __ATOMIC_ACQUIRE) < M65_357_RIGHE) {
		memcpy(m65_357_righe[w % M65_357_RIGHE], riga, (size_t)p + 1);
		__atomic_store_n(&m65_357_scritte, w + 1, __ATOMIC_RELEASE);
	} else {
		m65_357_perse++;
	}
	SDL_AtomicUnlock(&m65_357_lucchetto);
	return p;
}


void bmc_m65_357_stampe(void) {
	static unsigned long perse_dette = 0;
	unsigned l = m65_357_lette;
	while (l != __atomic_load_n(&m65_357_scritte, __ATOMIC_ACQUIRE)) {
		printf("%s", m65_357_righe[l % M65_357_RIGHE]);
		l++;
		__atomic_store_n(&m65_357_lette, l, __ATOMIC_RELEASE);
	}
	if (m65_357_perse != perse_dette) {
		perse_dette = m65_357_perse;
		printf("[M65] le stampe del reSID perse (anello pieno): %lu\n", perse_dette);
	}
}


int bmc_m65_357_d63c(void) {
	return D6XX_registers[0x3C];
}
