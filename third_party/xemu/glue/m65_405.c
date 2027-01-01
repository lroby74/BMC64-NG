





























































#include "xemu/emutools.h"
#include "xemu/cia6526.h"
#include "xemu/f011_core.h"
#include "xemu/d81access.h"
#include "io_mapper.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifndef M65_405
#define M65_405 1
#endif
#ifndef M65_405_SCRITTURA
#define M65_405_SCRITTURA 1
#endif
#ifndef M65_435
#define M65_435 1
#endif
#ifndef M65_485
#define M65_485 1
#endif


extern int  raspi_opencbm_available(void);
extern int  raspi_opencbm_dir_apri(int unita, char *stato, int stato_max);
extern int  raspi_opencbm_dir_settore(int traccia, int settore, unsigned char *buf, char *stato, int stato_max);
extern int  raspi_opencbm_dir_scrivi(int traccia, int settore, const unsigned char *buf, char *stato, int stato_max);
extern void raspi_opencbm_dir_chiudi(void);

extern int  raspi_opencbm_sett_apri(int unita);
extern int  raspi_opencbm_sett_vai(int scrivi, int traccia, int settore, unsigned char *buf);
extern void raspi_opencbm_sett_chiudi(void);
extern int  raspi_opencbm_sett_aperta(void);
extern unsigned long raspi_opencbm_sett_silenzio_ms(void);
extern int  raspi_opencbm_sett_conti(unsigned long *v, int n);
extern void overlay_avviso(const char *testo);
extern int  bmc_m65_xum_adattatore(int acceso);

extern int  bmc_m65_435_posta(int (*lavoro)(void));
extern int  bmc_m65_435_fatta(int *esito);
extern int  bmc_m65_435_occupata(void);
extern void bmc_m65_435_aspetta(void);
extern void bmc_m65_435_riga(const char *formato, ...) __attribute__((format(printf, 1, 2)));
extern int  bmc_m65_444_testa(int d);
extern int  raspi_opencbm_sett_cambiato(int unita);

extern int  bmc_m65_512_altro(int d);
extern int  bmc_m65_512_acceso_da_sola(void);
extern void bmc_m65_512_fdc_set_disk(int which, int disco, int scrive);
extern void bmc_m65_514_controllo(Uint8 data);
extern Uint8 bmc_m65_514_stato_b(Uint8 b);
extern void bmc_m65_514_cambiato(int d);
extern int  bmc_m65_514_comando_per(int d);
extern Uint8 disk_buffers[0x1000];
#define M65_435_FD_BUFFER_POS 0x0C00

#define M65_405_DIR_1581   2
#define M65_405_UNITA_DA   8
#define M65_405_UNITA_A    11
#define M65_405_CERCA      250

#define M65_405_OGNI       25
#ifndef M65_444
#define M65_444 1
#endif
#define M65_485_SILENZIO_MS 3000
#ifndef M65_514
#define M65_514 1
#endif
#define M65_514_FERMO 25
#define M65_514_OGNI  50

static int m65_405_bit = 0;
static int m65_405_attivo = 0;
static int m65_405_vuotato = 0;
static int m65_405_unita = 0;
static unsigned long m65_405_quadri = 0;
static int m65_405_cerca = 0;
static int m65_405_cercando = 0;
unsigned long bmc_m65_405_letti = 0;
unsigned long bmc_m65_405_scritti = 0;
unsigned long bmc_m65_405_errori = 0;
unsigned long bmc_m65_444_tracce = 0;


static struct {
	int scrivi;
	int side, track, sector;
	Uint8 dati[512];
} m65_435_job;
static Uint8 m65_435_tenuto = 0;
static int m65_435_lavoro = 0;

static unsigned long m65_514_lavorato = 0;
static unsigned long m65_514_chiesto = 0;
unsigned long bmc_m65_514_domande = 0;
unsigned long bmc_m65_514_cambi = 0;



static int m65_405_suo(void)
{
	return m65_405_attivo && (D6XX_registers[0xA1] & 4);
}
static int m65_435_orfano = 0;
static int m65_435_consegna = 0;
static int m65_435_esito = 0;
unsigned long bmc_m65_435_tenuti = 0;
unsigned long bmc_m65_435_orfani = 0;
unsigned long bmc_m65_435_sincroni = 0;



static int m65_405_apri(void)
{
	char stato[48];
	int k, u, f;

	if (!raspi_opencbm_available())
		return -1;
	for (k = -1; k <= M65_405_UNITA_A - M65_405_UNITA_DA; k++) {
		u = (k < 0) ? m65_405_unita : M65_405_UNITA_DA + k;
		if (u < M65_405_UNITA_DA || u > M65_405_UNITA_A || (k >= 0 && u == m65_405_unita))
			continue;
		stato[0] = 0;
		f = raspi_opencbm_dir_apri(u, stato, (int)sizeof(stato));
		if (f == M65_405_DIR_1581) {
			m65_405_unita = u;
			return 0;
		}
		if (f >= 0)
			raspi_opencbm_dir_chiudi();
		else if (f == -1 || f == -2)
			return -1;
	}
	return -1;
}



static int m65_405_settore(const int scrivi, Uint8 *buffer, const int side, const int track, const int sector)
{
	char stato[48];
	int blocco, t, s, k, r = 0;

	if (side < 0 || side > 1 || track < 0 || track > 79 || sector < 1 || sector > 10) {
		bmc_m65_405_errori++;
		return -1;
	}
	blocco = 40 * track + 20 * side + 2 * (sector - 1);
	t = blocco / 40 + 1;
	s = blocco % 40;
#if M65_485 && M65_444
	if (scrivi == 2) {

		static int fatta = -1, lato = -1;

		if (track == fatta && side != lato) {
			fatta = -1;
			return 0;
		}
		fatta = -1;
		r = raspi_opencbm_sett_apri(m65_405_unita);
		if (r == 0)
			r = raspi_opencbm_sett_vai(2, track + 1, 0, NULL);
		if (r != 0) {
			bmc_m65_405_errori++;
			bmc_m65_435_riga("[M65] 444: la traccia %d non si formatta: %d\n", track + 1, r);
			return -1;
		}
		fatta = track;
		lato = side;
		bmc_m65_444_tracce++;
		return 0;
	}
#endif
#if M65_485


	for (k = 0; k < 2 && m65_405_unita && raspi_opencbm_sett_apri(m65_405_unita) == 0; k++) {
		r = raspi_opencbm_sett_vai(scrivi, t, s, buffer);
		if (r == 0) {
			if (scrivi)
				bmc_m65_405_scritti++;
			else
				bmc_m65_405_letti++;
			return 0;
		}
		if (r != 99) {
			bmc_m65_405_errori++;
			if (bmc_m65_405_errori <= 8)
				bmc_m65_435_riga("[M65] 485: %s del settore F011 (lato %d, traccia %d, settore %d) = DOS %d/%d: errore %d\n",
				                 scrivi ? "scrittura" : "lettura", side, track, sector, t, s, r);
			return -1;
		}
	}
	r = 0;
#endif
	if (m65_405_apri()) {
		bmc_m65_405_errori++;
		return -1;
	}
	stato[0] = 0;
	for (k = 0; k < 2 && r == 0; k++) {
		if (scrivi)
			r = raspi_opencbm_dir_scrivi(t, s + k, buffer + 256 * k, stato, (int)sizeof(stato));
		else
			r = raspi_opencbm_dir_settore(t, s + k, buffer + 256 * k, stato, (int)sizeof(stato));
	}
	raspi_opencbm_dir_chiudi();
	if (r) {
		bmc_m65_405_errori++;
		if (bmc_m65_405_errori <= 8)
			bmc_m65_435_riga("[M65] 405: %s del settore F011 (lato %d, traccia %d, settore %d) = DOS %d/%d: errore %d %s\n",
			                 scrivi ? "scrittura" : "lettura", side, track, sector, t, s + k - 1, r, stato);
		return -1;
	}
	if (scrivi)
		bmc_m65_405_scritti++;
	else
		bmc_m65_405_letti++;
	return 0;
}

#if M65_405 && M65_435

static int m65_435_lavoro_settore(void)
{
	return m65_405_settore(m65_435_job.scrivi, m65_435_job.dati, m65_435_job.side, m65_435_job.track, m65_435_job.sector);
}

static int m65_435_lavoro_cerca(void)
{
	if (m65_405_apri() != 0)
		return -1;
	raspi_opencbm_dir_chiudi();
	return 0;
}

#if M65_485

static int m65_485_lavoro_chiudi(void)
{
	raspi_opencbm_sett_chiudi();
	return 0;
}
#endif
#endif


static void m65_405_cercato(const int esito)
{
	if (!m65_405_cercando || !m65_405_bit)
		return;
	if (esito == 0) {
		m65_405_cercando = 0;
		m65_405_cerca = 0;
		m65_405_attivo = 1;
		bmc_m65_512_fdc_set_disk(1, 1, M65_405_SCRITTURA);
		printf("[M65] 405: External 1565 = il 1581 sulla XUM (unita' %d), %s\n", m65_405_unita,
		       M65_405_SCRITTURA ? "scrittura permessa" : "protetto da scrittura");
	}
}

static void m65_405_rinuncia(void)
{
	m65_405_cercando = 0;
	m65_405_cerca = 0;
	m65_405_attivo = 0;
	printf("[M65] 405: External 1565 scelto, ma sulla XUM non c'e' un 1581 (o un Pi1541 con una D81): il drive 1 resta vuoto\n");
	overlay_avviso("NO 1581 ON XUM");
	bmc_m65_xum_adattatore(0);
}

#if M65_405 && M65_435

static void m65_435_consegna_ora(const int esito)
{
	const Uint8 cmd = m65_435_tenuto;

	m65_435_tenuto = 0;


	if (m65_435_job.scrivi == 2 && esito != 0)
		overlay_avviso("1581 FORMAT ERROR");
	if ((fdc_read_reg(0) & 7) != bmc_m65_512_altro(1)) {

		bmc_m65_435_orfani++;
		return;
	}
	m65_435_esito = esito;
	m65_435_consegna = 1;
	fdc_write_reg(1, cmd);
	m65_435_consegna = 0;
}


static void m65_435_raccogli(void)
{
	int esito = 0, che;

	if (!m65_435_lavoro || !bmc_m65_435_fatta(&esito))
		return;
	che = m65_435_lavoro;
	m65_435_lavoro = 0;
	if (che == 2) {
		m65_405_cercato(esito);
		return;
	}
	if (che == 3)
		return;
	if (che == 4) {
		if (esito == 1 && m65_405_suo()) {
			bmc_m65_514_cambi++;
			printf("[M65] 514: nel 1581 della XUM c'e' un altro dischetto: il DOS rilegge la BAM del drive %d\n", bmc_m65_512_altro(1));
			bmc_m65_514_cambiato(bmc_m65_512_altro(1));
		}
		return;
	}
	if (m65_435_orfano || !m65_435_tenuto) {
		m65_435_orfano = 0;
		bmc_m65_435_orfani++;
		return;
	}
	m65_435_consegna_ora(esito);
}


static int m65_435_prendi(const Uint8 cmd)
{
	const int scrivi = (cmd & 0xF0) == 0xA0 ? 2 : (cmd & 0xF8) == 0x80;
	const int mio = bmc_m65_512_altro(1);
	int n, p;

	if ((fdc_read_reg(0) & 7) != mio)
		return 0;
	if (!(fdc_get_status_b(mio) & 8))
		return 0;
	if (scrivi && (fdc_get_status_a(mio) & 2))
		return 0;
	if (fdc_get_status_a(mio) & 128)
		return 0;
	if (m65_435_lavoro) {

		bmc_m65_435_aspetta();
		m65_435_raccogli();
		if (m65_435_lavoro)
			return 0;
	}
	m65_435_job.scrivi = scrivi;
	m65_435_job.side = fdc_read_reg(6);
	m65_435_job.track = fdc_read_reg(4);
	m65_435_job.sector = fdc_read_reg(5);
	if (scrivi == 2) {

		m65_435_job.track = bmc_m65_444_testa(mio);
		m65_435_job.side = (fdc_read_reg(0) >> 3) & 1;
		m65_435_job.sector = 1;
		if (m65_435_job.track > 79)
			return 0;
	}
	if (scrivi == 1) {

		p = fdc_get_buffer_disk_address() & 511;
		for (n = 0; n < 512; n++) {
			m65_435_job.dati[n] = disk_buffers[M65_435_FD_BUFFER_POS + p];
			p = (p + 1) & 511;
		}
	}
	if (bmc_m65_435_posta(m65_435_lavoro_settore) != 0)
		return 0;
	m65_435_lavoro = 1;
	m65_435_orfano = 0;
	m65_435_tenuto = cmd;
	bmc_m65_435_tenuti++;
	return 1;
}
#endif


int bmc_m65_405_rd_sec(const int which, Uint8 *buffer, const Uint8 side, const Uint8 track, const Uint8 sector)
{
	const int di_xemu = bmc_m65_512_altro(which);
#if M65_405
	if (di_xemu == 1 && m65_405_suo()) {
#if M65_435
		if (m65_435_consegna && !m65_435_job.scrivi && side == m65_435_job.side && track == m65_435_job.track &&
		    sector == m65_435_job.sector) {
			if (m65_435_esito == 0)
				memcpy(buffer, m65_435_job.dati, 512);
			return m65_435_esito;
		}
		bmc_m65_435_aspetta();
		bmc_m65_435_sincroni++;
#endif
		return m65_405_settore(0, buffer, side, track, sector);
	}
#endif
	return fdc_cb_rd_sec(di_xemu, buffer, side, track, sector);
}

int bmc_m65_405_wr_sec(const int which, Uint8 *buffer, const Uint8 side, const Uint8 track, const Uint8 sector)
{
	const int di_xemu = bmc_m65_512_altro(which);
#if M65_405
	if (di_xemu == 1 && m65_405_suo()) {
#if M65_435
		if (m65_435_consegna && m65_435_job.scrivi && side == m65_435_job.side && track == m65_435_job.track &&
		    sector == m65_435_job.sector)
			return m65_435_esito;
		bmc_m65_435_aspetta();
		bmc_m65_435_sincroni++;
#endif
		return m65_405_settore(1, buffer, side, track, sector);
	}
#endif
	return fdc_cb_wr_sec(di_xemu, buffer, side, track, sector);
}



void bmc_m65_435_fdc_write_reg(int addr, Uint8 data)
{
	if (addr == 0)
		bmc_m65_514_controllo(data);
#if M65_405 && M65_435
	if (m65_435_tenuto) {
		if (addr == 1) {
			if ((data & 0xF8) == 0) {

				m65_435_tenuto = 0;
				m65_435_orfano = 1;
				fdc_write_reg(addr, data);
			}
			return;
		}
		fdc_write_reg(addr, data);
		return;
	}
	if (addr == 1 && m65_405_suo() && ((data & 0xF8) == 0x40 || (data & 0xF8) == 0x80 || (M65_444 && M65_485 && (data & 0xF0) == 0xA0)) && m65_435_prendi(data))
		return;
#endif
	fdc_write_reg(addr, data);
}

#if M65_405 && M65_435 && M65_485 && M65_514
static int m65_514_lavoro(void)
{
	return raspi_opencbm_sett_cambiato(m65_405_unita);
}




static void m65_514_chiedi(void)
{
	if (!m65_405_suo() || m65_435_tenuto || m65_405_quadri - m65_514_lavorato < M65_514_FERMO || m65_405_quadri - m65_514_chiesto < M65_514_OGNI ||
	    !bmc_m65_514_comando_per(bmc_m65_512_altro(1)))
		return;
	if (m65_435_lavoro == 3) {
		bmc_m65_435_aspetta();
		m65_435_raccogli();
	}
	if (m65_435_lavoro || bmc_m65_435_posta(m65_514_lavoro) != 0)
		return;
	m65_514_chiesto = m65_405_quadri;
	bmc_m65_514_domande++;
	m65_435_lavoro = 4;
	bmc_m65_435_aspetta();
	m65_435_raccogli();
}
#endif


Uint8 bmc_m65_435_fdc_read_reg(int addr)
{
#if M65_405 && M65_435 && M65_485 && M65_514
	if (addr == 3)
		m65_514_chiedi();
#endif
#if M65_405 && M65_435
	if (m65_435_tenuto) {
		m65_435_raccogli();
		if (m65_435_tenuto) {
			switch (addr) {
				case 1:
					return m65_435_tenuto;
				case 2:
					return (Uint8)((fdc_read_reg(2) | 128) & ~(4 | 8 | 16));
				case 3:
					return bmc_m65_514_stato_b((Uint8)(fdc_read_reg(3) & ~(2 | 64 | 128)));
				default:
					break;
			}
		}
	}
#endif
	return addr == 3 ? bmc_m65_514_stato_b(fdc_read_reg(3)) : fdc_read_reg(addr);
}

int bmc_m65_405_attivo(void)
{
	return m65_405_attivo;
}


void bmc_m65_512_finisci(void)
{
#if M65_405 && M65_435
	if (m65_435_lavoro) {
		bmc_m65_435_aspetta();
		m65_435_raccogli();
	}
#endif
}


void bmc_m65_405_quadro(void)
{
#if M65_405
	const int bit = (D6XX_registers[0xA1] & 4) ? 1 : 0;

	m65_405_quadri++;
#if M65_435
	m65_435_raccogli();
	if ((m65_435_lavoro && m65_435_lavoro != 3) || m65_435_tenuto)
		m65_514_lavorato = m65_405_quadri;
#if M65_485

	if (!m65_435_lavoro && raspi_opencbm_sett_aperta() && raspi_opencbm_sett_silenzio_ms() > M65_485_SILENZIO_MS &&
	    bmc_m65_435_posta(m65_485_lavoro_chiudi) == 0)
		m65_435_lavoro = 3;
#endif
#endif
	if (bit != m65_405_bit) {
		m65_405_bit = bit;
		if (bit) {




			if (!bmc_m65_512_acceso_da_sola()) {
				m65_405_vuotato = 1;
				bmc_m65_512_fdc_set_disk(1, 0, 1);
			}
			if (bmc_m65_xum_adattatore(1) != 0) {
				m65_405_attivo = 0;
				m65_405_cerca = 0;
				m65_405_cercando = 0;
				printf("[M65] 405: External 1565 scelto, ma l'adattatore XUM1541 non si apre: il drive 1 resta vuoto\n");
				overlay_avviso("NO 1581 ON XUM");
			} else {
				m65_405_cerca = M65_405_CERCA;
				m65_405_cercando = 1;
			}
		} else {
			m65_405_cerca = 0;
			m65_405_cercando = 0;
#if M65_435

			if (m65_435_lavoro) {
				bmc_m65_435_aspetta();
				m65_435_raccogli();
			}
#endif
			if (m65_405_attivo || m65_405_vuotato) {

				const int modo = d81access_get_mode(1);
				const int disco = ((modo & 0xFF) != D81ACCESS_EMPTY);

				m65_405_attivo = 0;
				m65_405_vuotato = 0;
				bmc_m65_512_fdc_set_disk(1, disco, !(modo & D81ACCESS_RO) || !disco);
				printf("[M65] 405: External 1565 tolto: il drive 1 e' %s\n", disco ? "il suo D81" : "vuoto");
			}
			bmc_m65_xum_adattatore(0);
		}
	}


	if (m65_405_cercando) {
#if M65_435
		if (!m65_435_lavoro) {
			if (m65_405_cerca == 0)
				m65_405_rinuncia();
			else if ((M65_405_CERCA - m65_405_cerca) % M65_405_OGNI == 0 && bmc_m65_435_posta(m65_435_lavoro_cerca) == 0)
				m65_435_lavoro = 2;
		}
#else

		if (m65_405_cerca > 0 && (M65_405_CERCA - m65_405_cerca) % M65_405_OGNI == 0) {
			if (m65_405_apri() == 0) {
				raspi_opencbm_dir_chiudi();
				m65_405_cercato(0);
			} else if (m65_405_cerca <= M65_405_OGNI) {
				m65_405_rinuncia();
			}
		}
#endif
		if (m65_405_cerca > 0)
			m65_405_cerca--;
	}

	if (m65_405_quadri % 500 == 0) {
		static unsigned long prima = (unsigned long)-1;
		const unsigned long somma = bmc_m65_405_letti + bmc_m65_405_scritti + bmc_m65_405_errori + bmc_m65_435_sincroni + bmc_m65_444_tracce;

		if (somma != prima) {
			prima = somma;
			if (bmc_m65_444_tracce)
				printf("[M65] 444: tracce formattate dal 1581 %lu\n", bmc_m65_444_tracce);
			printf("[M65] 514: domande al 1581 sul dischetto %lu, cambiati %lu\n", bmc_m65_514_domande, bmc_m65_514_cambi);
			printf("[M65] 405: settori letti %lu, scritti %lu, errori %lu; 435: dal core 0 %lu, orfani %lu, sul core 1 %lu\n",
			       bmc_m65_405_letti, bmc_m65_405_scritti, bmc_m65_405_errori, bmc_m65_435_tenuti, bmc_m65_435_orfani,
			       bmc_m65_435_sincroni);
#if M65_485
			{
				unsigned long v[8] = {0};

				if (raspi_opencbm_sett_conti(v, 8) == 8)
					printf("[M65] 485: col caricatore veloce letti %lu, scritti %lu, errori %lu; sessioni %lu, programma caricato %lu, rotte %lu; "
					       "l'ultimo settore %lu ms, in media %lu ms\n", v[0], v[1], v[2], v[3], v[4], v[5], v[6] / 1000UL,
					       (v[0] + v[1] + v[2]) ? v[7] / 1000UL / (v[0] + v[1] + v[2]) : 0UL);
			}
#endif
		}
	}
#endif
}
