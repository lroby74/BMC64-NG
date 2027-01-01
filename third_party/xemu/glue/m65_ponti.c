

















#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <sys/time.h>
#include "xemu/emutools.h"
#include "xemu/cia6526.h"
#include "mega65.h"
#include "io_mapper.h"
#include "vic4.h"
#include "sdcard.h"
#include "inject.h"
#include "sdcontent.h"
#include "rom.h"

extern struct Cia6526 cia1;
extern int circle_get_local_time(unsigned *secs);
extern unsigned long circle_get_ticks(void);
extern const char XEMU_BUILDINFO_CDATE[];


int bmc_m65_monta(int unita, const char *file) {
	if (unita < 8 || unita > 9 || file == NULL || file[0] == '\0')
		return -1;
	return sdcard_external_mount(unita - 8, file, NULL) ? -1 : 0;
}

void bmc_m65_smonta(int unita) {
	if (unita >= 8 && unita <= 9)
		sdcard_unmount(unita - 8);
}

const char *bmc_m65_montato(int unita) {
	return (unita >= 8 && unita <= 9) ? sdcard_get_external_mount_name(unita - 8) : NULL;
}


static unsigned m65_reset_chiesto = 0;
static char m65_prg_chiesto[512];
static int m65_comando_chiesto = 0;
int bmc_m65_xemu_partito = 0;

void bmc_m65_reset(int soft) {
	m65_reset_chiesto = soft ? RESET_MEGA65_SOFT : RESET_MEGA65_HARD;
}

void bmc_m65_avvia_prg(const char *file) {
	snprintf(m65_prg_chiesto, sizeof m65_prg_chiesto, "%s", file ? file : "");
	m65_comando_chiesto = 0;
	m65_reset_chiesto = RESET_MEGA65_HARD | RESET_MEGA65_NO_CART;
}

void bmc_m65_avvia_disco(void) {
	m65_prg_chiesto[0] = '\0';
	m65_comando_chiesto = 1;
	m65_reset_chiesto = RESET_MEGA65_HARD | RESET_MEGA65_NO_CART;
}





static char m65_comando_testo[128];

void bmc_m65_comando_dopo_il_reset(const char *comando) {
	snprintf(m65_comando_testo, sizeof m65_comando_testo, "%s", (comando && comando[0]) ? comando : "run\"*\"");
	m65_prg_chiesto[0] = '\0';
	m65_comando_chiesto = 2;
}

void bmc_m65_avvia_comando(const char *comando) {
	bmc_m65_comando_dopo_il_reset(comando);
	m65_reset_chiesto = RESET_MEGA65_HARD | RESET_MEGA65_NO_CART;
}


static Uint8 (*m65_cia1_ina_vera)(void) = NULL;
static Uint8 (*m65_cia1_inb_vera)(void) = NULL;
static volatile Uint8 m65_joy[2];





#define M65_MOUSE_MASSIMO 63
extern int m65_mouse_dove(int *tipo);
static int m65_mouse_dx, m65_mouse_dy;
static int m65_mouse_sens = 100;
enum { M65_1351 = 0, M65_NEOS, M65_AMIGA, M65_CX22, M65_ST, M65_SMART, M65_MICROMYS, M65_1350, M65_AMIGA_1351 = 100 };
static int m65_mouse_amiga_1351;
static int m65_mouse_porta, m65_mouse_tipo;
static int m65_mouse_x, m65_mouse_y;
static int m65_mouse_rx, m65_mouse_ry;
static volatile Uint8 m65_mouse_tasti;
static int m65_mouse_scatti;
static int m65_mouse_pausa;
static volatile Uint8 m65_paddle[2] = { 0xFF, 0xFF };

void bmc_m65_mouse_mosso(int dx, int dy) {
	__atomic_fetch_add(&m65_mouse_dx, dx, __ATOMIC_RELAXED);
	__atomic_fetch_add(&m65_mouse_dy, dy, __ATOMIC_RELAXED);
}
void bmc_m65_mouse_tasto(int bit, int giu) {
	if (giu)
		__atomic_fetch_or(&m65_mouse_tasti, (Uint8)bit, __ATOMIC_RELAXED);
	else
		__atomic_fetch_and(&m65_mouse_tasti, (Uint8)~bit, __ATOMIC_RELAXED);
}
void bmc_m65_mouse_rotella(int verso) {
	__atomic_fetch_add(&m65_mouse_scatti, verso * 2, __ATOMIC_RELAXED);
}
void bmc_m65_mouse_sensibilita(int percento) {
	m65_mouse_sens = percento < 10 ? 10 : percento > 200 ? 200 : percento;
}
void bmc_m65_paddle(int porta, int valore) {
	if (porta == 1 || porta == 2)
		m65_paddle[porta - 1] = (Uint8)valore;
}






static Uint32 m65_quadro_lungo(void) {
	return 16U * (videostd_id == 1 ? PHYSICAL_RASTERS_NTSC : PHYSICAL_RASTERS_PAL);
}
static Uint32 m65_ora(void) {
	return vic_frame_counter_since_boot * m65_quadro_lungo() + 16U * (Uint32)vic4_query_physical_raster();
}



static struct {
	int x, y, vx, vy;
	Uint32 ora_x, ora_y, ogni_x, ogni_y;
	Uint8 fase, linee;

	int amiga, conta, d61b;
	Uint8 cx, cy;
} m65_sfera = { .fase = 0xFF, .linee = 0x0F };


static int m65_sfera_passo(int prima, int adesso) {
	static const Uint8 posto[4] = { 0, 1, 3, 2 };
	const int d = (posto[adesso] - posto[prima]) & 3;
	return d == 1 ? 1 : d == 3 ? -1 : 0;
}


static void m65_sfera_core(int prima) {
	const int d = (D6XX_registers[0x1B] >> (m65_mouse_porta - 1)) | m65_mouse_amiga_1351, l = m65_sfera.linee;
	if (!(d & 1))
		m65_sfera.amiga = m65_sfera.conta = 0;
	else {
		if (!(m65_sfera.d61b & 1)) {
			m65_sfera.conta = (d >> 2) & 1;
			m65_sfera.amiga = m65_sfera.conta && l != 0x0F;
		}
		if (m65_sfera.amiga) {
			m65_sfera.cx += m65_sfera_passo((prima >> 2 & 2) | (prima >> 1 & 1), (l >> 2 & 2) | (l >> 1 & 1));
			m65_sfera.cy -= m65_sfera_passo((prima >> 1 & 2) | (prima & 1), (l >> 1 & 2) | (l & 1));
		}
		if (!(l & 0x03) || !(l & 0x0C)) {
			if (!m65_sfera.conta)
				m65_sfera.cx = m65_sfera.cy = 0x3F;
			m65_sfera.amiga = m65_sfera.conta = 1;
		}
	}
	m65_sfera.d61b = d;
}
static void m65_sfera_linee(void) {
	static const Uint8 amiga[4] = { 0, 1, 5, 4 }, st[4] = { 0, 2, 3, 1 };
	const int x = (m65_sfera.x >> 1) & 3, y = (~m65_sfera.y >> 1) & 3, prima = m65_sfera.linee;
	if (m65_sfera.fase != (x | y << 2)) {
		m65_sfera.fase = x | y << 2;
		m65_sfera.linee = m65_mouse_tipo == M65_AMIGA ? amiga[x] << 1 | amiga[y] : m65_mouse_tipo == M65_ST ? st[x] | st[y] << 2 :
		                  (y & 1) << 3 | (m65_sfera.vy < 0) << 2 | (x & 1) << 1 | (m65_sfera.vx > 0);
	}
	m65_sfera_core(prima);
}
static void m65_sfera_gira(void) {
	const Uint32 ora = m65_ora();
	for (;;) {
		const int x = m65_sfera.x != m65_mouse_x && (Sint32)(ora - m65_sfera.ora_x) >= 0, y = m65_sfera.y != m65_mouse_y && (Sint32)(ora - m65_sfera.ora_y) >= 0;
		if (x && (!y || (Sint32)(m65_sfera.ora_y - m65_sfera.ora_x) >= 0)) {
			m65_sfera.x += m65_sfera.vx;
			m65_sfera.ora_x += m65_sfera.ogni_x;
		} else if (y) {
			m65_sfera.y += m65_sfera.vy;
			m65_sfera.ora_y += m65_sfera.ogni_y;
		}
		m65_sfera_linee();
		if (!x && !y)
			return;
	}
}
static void m65_sfera_quadro(void) {
	const Uint32 quadro = m65_quadro_lungo(), meno = quadro / 62;
	const int x = m65_mouse_x - m65_sfera.x, y = m65_mouse_y - m65_sfera.y;
	if (!x && !y)
		return;
	m65_sfera.vx = (x > 0) - (x < 0);
	m65_sfera.vy = (y > 0) - (y < 0);
	m65_sfera.ogni_x = x ? quadro / (Uint32)(x < 0 ? -x : x) : meno;
	m65_sfera.ogni_y = y ? quadro / (Uint32)(y < 0 ? -y : y) : meno;
	if (m65_sfera.ogni_x < meno) {
		m65_sfera.ogni_y = m65_sfera.ogni_y * meno / (m65_sfera.ogni_x ? m65_sfera.ogni_x : 1);
		m65_sfera.ogni_x = meno;
	}
	if (m65_sfera.ogni_y < meno) {
		m65_sfera.ogni_x = m65_sfera.ogni_x * meno / (m65_sfera.ogni_y ? m65_sfera.ogni_y : 1);
		m65_sfera.ogni_y = meno;
	}
	m65_sfera.ora_x = m65_sfera.ora_y = m65_ora();
}



static struct {
	int stato;
	Uint8 prima, x, y, ux, uy;
	Uint32 ora;
} m65_neos = { 3, 0xFF, 0, 0, 0, 0, 0 };

static void m65_neos_mossa(void) {
	const Uint8 x = (Uint8)(m65_mouse_x >> 1), y = (Uint8)(m65_mouse_y >> 1);
	m65_neos.x = m65_neos.ux - x;
	m65_neos.y = y - m65_neos.uy;
	m65_neos.ux = x;
	m65_neos.uy = y;
}
static void m65_neos_scade(void) {
	if (m65_neos.stato && m65_ora() - m65_neos.ora > 16U * 6U) {
		m65_neos.stato = 0;
		m65_neos_mossa();
	}
}
static void m65_neos_comanda(int porta, Uint8 v) {
	if (porta != m65_mouse_porta || m65_mouse_tipo != M65_NEOS || !((v ^ m65_neos.prima) & 0x10))
		return;
	m65_neos_scade();
	if ((m65_neos.stato & 1 ? m65_neos.prima : v) & 0x10) {
		m65_neos.stato = (m65_neos.stato + 1) & 3;
		if (!m65_neos.stato)
			m65_neos_mossa();
	}
	m65_neos.ora = m65_ora();
	m65_neos.prima = v;
}
static Uint8 m65_neos_legge(void) {
	m65_neos_scade();
	return (m65_neos.stato & 2 ? m65_neos.y : m65_neos.x) >> (m65_neos.stato & 1 ? 0 : 4) & 0x0F;
}
static void (*m65_cia1_outa_vera)(Uint8) = NULL;
static void (*m65_cia1_outb_vera)(Uint8) = NULL;
static void m65_cia1_outa(Uint8 v) {
	m65_cia1_outa_vera(v);
	m65_neos_comanda(2, v | (Uint8)~cia1.DDRA);
}
static void m65_cia1_outb(Uint8 v) {
	m65_cia1_outb_vera(v);
	m65_neos_comanda(1, v | (Uint8)~cia1.DDRB);
}



static struct {
	int x, y;
	Uint8 giu;
	Uint32 fine_y, fine_x;
} m65_mouse_1350;

static Uint8 m65_1350_legge(void) {
	const int x = m65_mouse_x - m65_mouse_1350.x, y = m65_mouse_y - m65_mouse_1350.y;
	const Uint32 ora = m65_ora(), dura = m65_quadro_lungo() * 3 / 2;
	if (y > 8 || y < -8) {
		m65_mouse_1350.giu = (m65_mouse_1350.giu & 0x0C) | (y > 0 ? 0x01 : 0x02);
		m65_mouse_1350.fine_y = ora + dura;
		m65_mouse_1350.y = m65_mouse_y;
	} else if (m65_mouse_1350.fine_y - ora > dura)
		m65_mouse_1350.giu &= 0x0C;
	if (x > 8 || x < -8) {
		m65_mouse_1350.giu = (m65_mouse_1350.giu & 0x03) | (x > 0 ? 0x08 : 0x04);
		m65_mouse_1350.fine_x = ora + dura;
		m65_mouse_1350.x = m65_mouse_x;
	} else if (m65_mouse_1350.fine_x - ora > dura)
		m65_mouse_1350.giu &= 0x03;
	return m65_mouse_1350.giu;
}


static void m65_mouse_nuovo(void) {
	memset(&m65_sfera, 0, sizeof m65_sfera);
	m65_sfera.x = m65_mouse_1350.x = m65_mouse_x;
	m65_sfera.y = m65_mouse_1350.y = m65_mouse_y;
	m65_sfera.fase = 0xFF;
	m65_sfera.linee = 0x0F;
	m65_neos.ux = (Uint8)(m65_mouse_x >> 1);
	m65_neos.uy = (Uint8)(m65_mouse_y >> 1);
	m65_neos.x = m65_neos.y = 0;
	m65_mouse_1350.giu = 0;
}

static Uint8 m65_mouse_linee(void) {
	const Uint8 tasti = m65_mouse_tasti;
	switch (m65_mouse_tipo) {
		case M65_MICROMYS: {
			const int scatti = m65_mouse_scatti;
			return (tasti & 0x13) | (!(scatti & 1) ? 0 : scatti > 0 ? 0x04 : 0x08);
		}
		case M65_AMIGA:
		case M65_ST:
		case M65_CX22:
			m65_sfera_gira();
			if (m65_sfera.amiga)
				return tasti & 0x11;
			return ((m65_mouse_tipo == M65_CX22 ? tasti & 0x11 : tasti & 0x10) ? 0x10 : 0) | (~m65_sfera.linee & 0x0F);
		case M65_NEOS:
			return (tasti & 0x10) ? 0x1F : (~m65_neos_legge() & 0x0F);
		case M65_1350:
			return (tasti & 0x10) | m65_1350_legge();
		default:
			return tasti & 0x11;
	}
}

static int m65_mouse_passi(int *resto) {
	const int passi = *resto / 100;
	*resto -= passi * 100;
	return passi;
}


static void m65_mouse_quadro(void) {
	int tipo = M65_1351;
	const int porta = m65_mouse_dove(&tipo);
	m65_mouse_amiga_1351 = tipo == M65_AMIGA_1351;
	if (m65_mouse_amiga_1351)
		tipo = M65_AMIGA;
	const int dx = __atomic_exchange_n(&m65_mouse_dx, 0, __ATOMIC_ACQ_REL), dy = __atomic_exchange_n(&m65_mouse_dy, 0, __ATOMIC_ACQ_REL);
	if (porta != m65_mouse_porta || tipo != m65_mouse_tipo) {
		m65_mouse_porta = porta;
		m65_mouse_tipo = tipo;
		m65_mouse_rx = m65_mouse_ry = 0;
		m65_mouse_scatti = 0;
		m65_mouse_nuovo();
		return;
	}
	if (!porta)
		return;
	const int sfere = tipo == M65_AMIGA || tipo == M65_ST || tipo == M65_CX22;
	if (sfere)
		m65_sfera_gira();
	m65_mouse_rx += dx * m65_mouse_sens;
	m65_mouse_ry -= dy * m65_mouse_sens;
	const int ax = m65_mouse_rx < 0 ? -m65_mouse_rx : m65_mouse_rx, ay = m65_mouse_ry < 0 ? -m65_mouse_ry : m65_mouse_ry, piu = ax > ay ? ax : ay;
	if (piu > M65_MOUSE_MASSIMO * 100) {
		m65_mouse_rx = (int)((long long)m65_mouse_rx * (M65_MOUSE_MASSIMO * 100) / piu);
		m65_mouse_ry = (int)((long long)m65_mouse_ry * (M65_MOUSE_MASSIMO * 100) / piu);
	}
	m65_mouse_x += m65_mouse_passi(&m65_mouse_rx);
	m65_mouse_y += m65_mouse_passi(&m65_mouse_ry);
	if (sfere)
		m65_sfera_quadro();
	if (m65_mouse_pausa > 0)
		m65_mouse_pausa--;
	else {
		const int scatti = m65_mouse_scatti;
		if (scatti) {
			__atomic_fetch_add(&m65_mouse_scatti, scatti > 0 ? -1 : 1, __ATOMIC_RELAXED);
			m65_mouse_pausa = 2;
		}
	}
}


static Uint8 m65_pot_della_presa(int porta, int asse) {
	if (porta && porta == m65_mouse_porta) {
		const int destro = m65_mouse_tasti & 0x01;
		switch (m65_mouse_tipo) {
			case M65_NEOS:  return asse || destro ? 0xFF : 0;
			case M65_1350:  return asse || !destro ? 0xFF : 0;
			case M65_AMIGA:
			case M65_ST:
			case M65_CX22:  return 0xFF;
			default:        return (Uint8)(((asse ? m65_mouse_y : m65_mouse_x) & 0x7F) + 0x40);
		}
	}
	return (asse || porta < 1 || porta > 2) ? 0xFF : m65_paddle[porta - 1];
}
Uint8 bmc_m65_pot(int porta, int asse) {
	if (porta && porta == m65_mouse_porta && (m65_mouse_tipo == M65_AMIGA || m65_mouse_tipo == M65_ST || m65_mouse_tipo == M65_CX22)) {
		m65_sfera_gira();
		if (m65_sfera.conta)
			return (Uint8)(((asse ? m65_sfera.cy : m65_sfera.cx) & 0x7F) + 0x40);
	}
	return m65_pot_della_presa(porta, asse);
}



static Uint8 m65_joy_alla_porta(int porta) {
	const Uint8 d612 = D6XX_registers[0x12];
	const int preso = (d612 & 0x20) ? 1 - porta : porta;
	const Uint8 v = (m65_joy[preso] | (m65_mouse_porta == preso + 1 ? m65_mouse_linee() : 0)) & 0x1F;
	return (d612 & (0x40 << preso)) ? (Uint8)((v & 0x10) | ((v & 5) << 1) | ((v & 10) >> 1)) : v;
}


Uint8 bmc_m65_d61b(void) {
	Uint8 v = 0, l = m65_joy[1];
	int p, a;
	for (p = 1; p <= 2; p++) {
		int bordi = 1;
		for (a = 0; a < 2; a++) {
			const Uint8 q = m65_pot_della_presa(p, a) >> 4;
			bordi &= q == 0x0F || q == 0;
		}
		v |= (bordi | (p == m65_mouse_porta && m65_sfera.amiga) << 1) << (2 * p - 2);
	}
	if (m65_mouse_porta == 2)
		l |= (m65_mouse_tipo == M65_AMIGA || m65_mouse_tipo == M65_ST || m65_mouse_tipo == M65_CX22) ? (Uint8)~m65_sfera.linee : m65_mouse_linee();
	l = ~l;
	return v | (l & 1) << 4 | (l & 4) << 3 | (l & 2) << 5 | (l & 8) << 4;
}
static Uint8 m65_cia1_ina(void) {
	return (m65_cia1_ina_vera ? m65_cia1_ina_vera() : 0xFF) & (Uint8)~m65_joy_alla_porta(1);
}
static Uint8 m65_cia1_inb(void) {
	return (m65_cia1_inb_vera ? m65_cia1_inb_vera() : 0xFF) & (Uint8)~m65_joy_alla_porta(0);
}


int bmc_m65_porte_scambiate(void) {
	return (D6XX_registers[0x12] >> 5) & 1;
}

void bmc_m65_joystick(int porta, int bit) {
	if (porta == 1 || porta == 2)
		m65_joy[porta - 1] = (Uint8)bit;
}







static int m65_rom_chiesta = -1;
void bmc_m65_rom(int open) {
	m65_rom_chiesta = open ? 1 : 0;
}






extern const char *hid_keymap_add_mapping(const char *emu_key_name, const char *host_key_name);
static int m65_327_noscroll = 0;
extern void bmc_m65_iec_aggancia(void);
extern void bmc_m65_iec_reset(void);
static void m65_665_nvram(void);

void bmc_m65_prima_degli_eventi(void) {
	bmc_m65_xemu_partito = 1;
	m65_665_nvram();
	if (!m65_327_noscroll) {
		const char *e;
		m65_327_noscroll = 1;
		e = hid_keymap_add_mapping("NOSCROLL", "ScrollLock");


		hid_keymap_add_mapping("F9", "F15");
		hid_keymap_add_mapping("F11", "F16");
		printf("[M65] NO SCROLL su BlocScorr: %s\n", e ? e : "fatto");




		printf("[M65] i file di sistema nella SD del MEGA65: %d\n",
		       sdcontent_handle(sdcard_get_size(), NULL, SDCONTENT_DO_FILES | SDCONTENT_HDOS_DIR_TOO));
	}
	{



		static int m65_329b_sd_utente = 0;
		if (!m65_329b_sd_utente) {
			m65_329b_sd_utente = 1;
			printf("[M65] i file della cartella MEGA65/SD sopra quelli di Xemu: %d\n",
			       sdcontent_handle(sdcard_get_size(), "/MEGA65/SD", 0));
		}
	}

	if (cia1.ina != NULL && cia1.ina != m65_cia1_ina) {
		m65_cia1_ina_vera = cia1.ina;
		cia1.ina = m65_cia1_ina;
	}
	if (cia1.inb != NULL && cia1.inb != m65_cia1_inb) {
		m65_cia1_inb_vera = cia1.inb;
		cia1.inb = m65_cia1_inb;
	}
	if (cia1.outa != NULL && cia1.outa != m65_cia1_outa) {
		m65_cia1_outa_vera = cia1.outa;
		cia1.outa = m65_cia1_outa;
	}
	if (cia1.outb != NULL && cia1.outb != m65_cia1_outb) {
		m65_cia1_outb_vera = cia1.outb;
		cia1.outb = m65_cia1_outb;
	}
	m65_mouse_quadro();
	bmc_m65_iec_aggancia();
	if (m65_rom_chiesta >= 0) {
		const int open = m65_rom_chiesta;
		m65_rom_chiesta = -1;
		extern const char *bmc_m65_805_rom(int *c_e);
		const char *dove = open ? NULL : bmc_m65_805_rom(NULL);
		rom_unset_requests();
		if (dove == NULL || rom_load_custom(dove) <= 0)
			rom_initrom_requested = 1;
		printf("[M65ROM] la ROM dal menu: %s, hard reset\n", rom_initrom_requested ? "Open ROMs (init-ROM di Xemu)" : dove);
		m65_prg_chiesto[0] = '\0';
		m65_comando_chiesto = 0;
		m65_reset_chiesto = RESET_MEGA65_HARD;
	}
	if (m65_reset_chiesto) {
		const unsigned r = m65_reset_chiesto;
		m65_reset_chiesto = 0;
		reset_mega65(r);
		bmc_m65_iec_reset();
		if (m65_prg_chiesto[0]) {
			inject_register_prg(m65_prg_chiesto, 0, false);
			m65_prg_chiesto[0] = '\0';
		} else if (m65_comando_chiesto == 2) {
			printf("[M65] dopo il reset, al READY.: %s\n", m65_comando_testo);
			inject_register_command(m65_comando_testo);
			m65_comando_chiesto = 0;
		} else if (m65_comando_chiesto) {
			inject_register_command("run\"*\"");
			m65_comando_chiesto = 0;
		}
	}
}









#include "matrix_mode.h"
#include "xemu/emutools_hid.h"
#include "xemu/c64_kbd_mapping.h"
static const Uint8 m65_ascii_base[72] = {0x14,0x0D,0x1d,0xf7,0xf1,0xf3,0xf5,0x11,0x33,0x77,0x61,0x34,0x7a,0x73,0x65,0x00,0x35,0x72,0x64,0x36,0x63,0x66,0x74,0x78,0x37,0x79,0x67,0x38,0x62,0x68,0x75,0x76,0x39,0x69,0x6a,0x30,0x6d,0x6b,0x6f,0x6e,0x2b,0x70,0x6c,0x2d,0x2e,0x3a,0x40,0x2c,0xa3,0x2a,0x3b,0x13,0x00,0x3d,0xAF,0x2f,0x31,0x5f,0x00,0x32,0x20,0x00,0x71,0x03,0x00,0x09,0x00,0x1f,0xf9,0xfb,0xfd,0x1b};
static const Uint8 m65_ascii_shift[72] = {0x94,0x0D,0x9d,0xf8,0xf2,0xf4,0xf6,0x91,0x23,0x57,0x41,0x24,0x5a,0x53,0x45,0x00,0x25,0x52,0x44,0x26,0x43,0x46,0x54,0x58,0x27,0x59,0x47,0x28,0x42,0x48,0x55,0x56,0x29,0x49,0x4a,0x7b,0x4d,0x4b,0x4f,0x4e,0x00,0x50,0x4c,0x00,0x3e,0x5b,0x00,0x3c,0xE0,0x00,0x5d,0x93,0x00,0x5f,0x00,0x3f,0x21,0x60,0x00,0x22,0x20,0x00,0x51,0xa3,0x00,0x0f,0x00,0x1f,0xfa,0xfc,0xfe,0x1b};




int bmc_m65_tasto_scrive(int sc) {
	const struct KeyMappingDefault *m;
	int scan;
	if (sc == SDL_SCANCODE_F15 || sc == SDL_SCANCODE_F16)

		return m65_ascii_base[sc == SDL_SCANCODE_F15 ? 68 : 69] != 0;
	for (m = c64_key_map; m->pos != -1; m++) {
		if ((int)m->scan == sc) {
			if (m->pos < 0 || m->pos > 0xFF)
				return 0;
			scan = ((m->pos & 0xF0) >> 1) | (m->pos & 7);
			return scan < 72 && m65_ascii_base[scan] != 0;
		}
	}
	return 0;
}

int bmc_m65_matrice(void) {
	return in_the_matrix ? 1 : 0;
}

void bmc_m65_matrice_cambia(void) {
	matrix_mode_toggle(!in_the_matrix);
	printf("[M65] MATRIX MODE %s (MEGA + TAB)\n", in_the_matrix ? "accesa" : "spenta");
}

static void m65_console_tasto(SDL_Scancode sc, SDL_Keycode sym) {
	SDL_Event e;
	memset(&e, 0, sizeof e);
	e.type = SDL_KEYDOWN;
	e.key.type = SDL_KEYDOWN;
	e.key.state = SDL_PRESSED;
	e.key.keysym.scancode = sc;
	e.key.keysym.sym = sym;
	SDL_PushEvent(&e);
}

static void m65_console_testo(char c) {
	SDL_Event e;
	memset(&e, 0, sizeof e);
	e.type = SDL_TEXTINPUT;
	e.text.type = SDL_TEXTINPUT;
	e.text.text[0] = c;
	e.text.text[1] = '\0';
	SDL_PushEvent(&e);
}



void bmc_m65_matrice_tasto(int sc, int maiuscolo) {
	const struct KeyMappingDefault *m;
	int pos = -1, scan;
	Uint8 c;
	for (m = c64_key_map; m->pos != -1; m++) {
		if ((int)m->scan == sc && m->pos >= 0 && m->pos <= 0xFF) {
			pos = m->pos;
			break;
		}
	}
	if (pos < 0)
		return;
	scan = ((pos & 0xF0) >> 1) | (pos & 7);
	if (scan >= 72)
		return;
	c = (maiuscolo || (pos & 8)) ? m65_ascii_shift[scan] : m65_ascii_base[scan];
	switch (c) {
		case 0x0D:
			m65_console_tasto(SDL_SCANCODE_RETURN, SDLK_RETURN);
			break;
		case 0x14:
		case 0x94:
			m65_console_tasto(SDL_SCANCODE_BACKSPACE, SDLK_BACKSPACE);
			break;
		case 0x11:
			m65_console_tasto(SDL_SCANCODE_DOWN, SDLK_DOWN);
			break;
		case 0x91:
			m65_console_tasto(SDL_SCANCODE_UP, SDLK_UP);
			break;
		default:
			if (c >= 0x20 && c < 0x7F)
				m65_console_testo((char)c);
			break;
	}
}









#include <dirent.h>
#include "fat32.h"
#include "xemu/d81access.h"

static int m65_d81_host(const char *fat_name, char *fuori, size_t n) {
	DIR *dir = opendir("/MEGA65/SD");
	struct dirent *e;
	char f[8 + 3 + 1];
	if (dir == NULL)
		return -1;
	while ((e = readdir(dir)) != NULL) {
		if (e->d_name[0] == '.')
			continue;
		if (mfat_fatize_name(f, e->d_name) == 0 && memcmp(f, fat_name, 8 + 3) == 0) {
			snprintf(fuori, n, "/MEGA65/SD/%s", e->d_name);
			closedir(dir);
			return 0;
		}
	}
	closedir(dir);
	return -1;
}

static int m65_d81_copia(Uint32 settore, Uint32 byte, const char *dove) {
	Uint8 blocco[512];
	Uint32 i;
	FILE *f = fopen(dove, "wb");
	if (f == NULL)
		return -1;
	for (i = 0; i < (byte + 511) / 512; i++) {

		const size_t n = byte - i * 512 < 512 ? byte - i * 512 : 512;

		if (sdcard_read_block(settore + i, blocco) || fwrite(blocco, 1, n, f) != n) {
			fclose(f);
			return -1;
		}
	}
	fclose(f);
	return 0;
}

#include <sys/stat.h>
extern int bmc_m65_443_dal_settore(Uint32 settore, char *dove, size_t max, Uint32 *misura);
extern void bmc_m65_443_cartelle_fai(const char *percorso);


static int m65_443_ce(const char *percorso) {
	struct stat st;
	return stat(percorso, &st) == 0;
}

void bmc_m65_d81_attach_fd(int which, int fd, off_t offset, int mode) {
	const Uint32 settore = (Uint32)(offset >> 9);


	static char vero[1100];
	Uint32 misura = 0;
	if (fd >= 0) {
		d81access_attach_fd(which, fd, offset, mode);
		return;
	}
	strcpy(vero, "/MEGA65/SD");
	if (!bmc_m65_443_dal_settore(settore, vero + 10, sizeof vero - 10, &misura)) {
		printf("[M65] MOUNT: nella SD del MEGA65 nessun file comincia al settore $%X: l'unita' %d resta vuota\n", (unsigned)settore, which);
		return;
	}
	if (!m65_443_ce(vero)) {
		char dos[8 + 3 + 1], altro[300];
		if (strchr(vero + 11, '/') == NULL && mfat_fatize_name(dos, vero + 11) == 0 && m65_d81_host(dos, altro, sizeof altro) == 0)
			strcpy(vero, altro);
		else {
			bmc_m65_443_cartelle_fai(vero);
			if (m65_d81_copia(settore, misura, vero)) {
				printf("[M65] MOUNT: %s non si copia sulla microSD: l'unita' %d resta vuota\n", vero, which);
				return;
			}
			printf("[M65] MOUNT: %s (sulla microSD non c'era) copiata\n", vero);
		}
	}
	if (d81access_attach_fsobj(which, vero, D81ACCESS_IMG | D81ACCESS_AUTOCLOSE | (mode & (D81ACCESS_RO | D81ACCESS_D64 |
	                           D81ACCESS_D71 | D81ACCESS_D65 | D81ACCESS_FAKE64)))) {
		printf("[M65] MOUNT: %s non si attacca: l'unita' %d resta vuota\n", vero, which);
		return;
	}
	printf("[M65] MOUNT: l'unita' %d e' %s (dal settore $%X della SD del MEGA65)\n", which, vero, (unsigned)settore);
}







#include <errno.h>
extern int fsync(int fildes);
extern int circle_file_da_sincronizzare(int fildes);
extern int bmc_sincronizza_file_scritti(void);
extern int bmc_m65_865_disco(int which, unsigned int *scritture);
extern void overlay_avviso(const char *testo);

static unsigned int m65_865_visto[8], m65_865_fatto[8];
static int m65_865_detto[8];


int bmc_m65_865_riversa(int subito) {
	int i, male = 0;
	for (i = 0; i < 8; i++) {
		unsigned int n;
		const int fd = bmc_m65_865_disco(i, &n);
		if (fd < 0 || n == m65_865_fatto[i])
			continue;
		if (!subito && n != m65_865_visto[i]) {
			m65_865_visto[i] = n;
			continue;
		}
		m65_865_visto[i] = n;
		if (circle_file_da_sincronizzare(fd) && fsync(fd) != 0) {
			male++;
			if (!m65_865_detto[i]) {
				char testo[32];
				snprintf(testo, sizeof testo, "DISK %d NOT WRITTEN", 8 + i);
				overlay_avviso(testo);
				printf("[M65] il disco dell'unita' %d non e' tornato al suo posto (%s): si riprova\n", i, strerror(errno));
			}
			m65_865_detto[i] = 1;
			continue;
		}
		m65_865_fatto[i] = n;
		m65_865_detto[i] = 0;
	}
	return male;
}


void bmc_m65_865_uscita(void) {
	int i;
	for (i = 0; i < 8; i++) {
		unsigned int n;
		const int fd = bmc_m65_865_disco(i, &n);
		if (fd >= 0 && circle_file_da_sincronizzare(fd))
			d81access_close(i);
	}
	bmc_sincronizza_file_scritti();
}


static long long m65_base_s = 0;
static int m65_base_ok = 0;

static long long m65_riserva(void) {
	struct tm t;
	int a = 2026, me = 1, g = 1, h = 0, mi = 0, s = 0;
	memset(&t, 0, sizeof t);
	if (sscanf(XEMU_BUILDINFO_CDATE, "%4d%2d%2d%2d%2d%2d", &a, &me, &g, &h, &mi, &s) != 6) {
		a = 2026; me = 1; g = 1; h = mi = s = 0;
	}
	t.tm_year = a - 1900; t.tm_mon = me - 1; t.tm_mday = g; t.tm_hour = h; t.tm_min = mi; t.tm_sec = s;
	return (long long)mktime(&t);
}

int bmc_m65_gettimeofday(struct timeval *tv, void *tz) {
	const unsigned long us = circle_get_ticks();
	const long long ora_s = (long long)(us / 1000000UL);
	unsigned locale = 0;
	(void)tz;
	if (circle_get_local_time(&locale)) {
		const long long b = (long long)locale - ora_s;

		if (m65_base_ok != 2 || b - m65_base_s > 2 || m65_base_s - b > 2) {
			m65_base_s = b;
			m65_base_ok = 2;
		}
	} else if (m65_base_ok == 0) {
		m65_base_s = m65_riserva() - ora_s;
		m65_base_ok = 1;
	}
	if (tv) {
		tv->tv_sec = (time_t)(m65_base_s + ora_s);
		tv->tv_usec = (suseconds_t)(us % 1000000UL);
	}
	return 0;
}

time_t bmc_m65_time(time_t *t) {
	struct timeval tv;
	bmc_m65_gettimeofday(&tv, NULL);
	if (t)
		*t = tv.tv_sec;
	return tv.tv_sec;
}









#include "configdb.h"
#include "memory_mapper.h"
#include <fcntl.h>
#include <unistd.h>
#include "xemu/emutools_files.h"




static void m65_665_nvram(void) {
	static Uint8 scritta[I2C_NVRAM_SIZE];
	static Uint8 copia[sizeof i2c_regs];
	static int letta = 0;
	static time_t quando = 0;
	int fd, bene;

	if (!letta) {
		memcpy(scritta, i2c_regs + I2C_NVRAM_OFFSET, I2C_NVRAM_SIZE);
		letta = 1;
		return;
	}
	if (!memcmp(scritta, i2c_regs + I2C_NVRAM_OFFSET, I2C_NVRAM_SIZE) || time(NULL) == quando)
		return;
	quando = time(NULL);
	memcpy(copia, i2c_regs, sizeof copia);
	memset(copia + I2C_RTC_OFFSET, 0, I2C_RTC_SIZE);
	fd = xemu_open_file(I2C_FILE_NAME, O_WRONLY | O_CREAT, NULL, NULL);
	bene = fd >= 0 && xemu_safe_write(fd, copia, sizeof copia) == (ssize_t)sizeof copia;
	if (fd >= 0 && close(fd))
		bene = 0;
	if (bene)
		memcpy(scritta, i2c_regs + I2C_NVRAM_OFFSET, I2C_NVRAM_SIZE);
	printf("[M65] la NVRAM in %s: %s\n", I2C_FILE_NAME, bene ? "scritta" : "NON scritta");
}

void bmc_m65_scheda(int id, int reset) {
	mega65_set_model((Uint8)id);
	printf("[M65] la scheda madre: MEGA65 R%d ($D629 = $%02X)%s\n", id, configdb.mega65_model, reset ? ", hard reset" : "");
	if (reset)
		bmc_m65_reset(0);
}

void bmc_m65_scheda_tick(void) {
	if (configdb.mega65_model >= 4 && configdb.mega65_model <= 6) {
		struct timeval tv;
		unsigned c;
		bmc_m65_gettimeofday(&tv, NULL);
		c = (unsigned)(tv.tv_usec / 10000) % 100;
		i2c_regs[0x117] = (Uint8)(((c / 10) << 4) | (c % 10));
	}
}


void bmc_m65_scheda_stato(int *modello, int *centesimi) {
	*modello = configdb.mega65_model;
	*centesimi = i2c_regs[0x117];
}
