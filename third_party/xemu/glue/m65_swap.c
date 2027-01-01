






















#include "xemu/emutools.h"
#include "xemu/cpu65.h"
#include "xemu/f011_core.h"
#include "hypervisor.h"
#include "memory_mapper.h"
#include "io_mapper.h"
#include "dma65.h"
#include "sdcard.h"
#include "vic4.h"
#include <stdio.h>

#ifndef M65_512
#define M65_512 1
#endif
#ifndef M65_514
#define M65_514 1
#endif

extern int  raspi_opencbm_available(void);
extern void overlay_avviso(const char *testo);
extern int  bmc_m65_444_testa(int d);
extern int  bmc_m65_405_attivo(void);
extern void bmc_m65_512_finisci(void);

#define M65_512_MOTORE    0x20
#define M65_512_ESTERNO   4
#define M65_512_QUADRI    750
#define M65_512_AVVIATO   50
#define M65_512_FLAG1     0x3D12

static int m65_512_voce = 0;
static int m65_512_ora = 0;
static int m65_512_avviso = 0;
static int m65_512_accendi = 0;
static int m65_512_da_sola = 0;
static struct {
	int disco, scrive;
} m65_512_drive[2];
static Uint8 m65_514_segno[2];
unsigned long bmc_m65_514_detti = 0;

int bmc_m65_512_scambio(void)
{
	return m65_512_ora;
}


int bmc_m65_512_altro(const int d)
{
	return (m65_512_ora && (d == 0 || d == 1)) ? d ^ 1 : d;
}


int bmc_m65_512_acceso_da_sola(void)
{
	const int s = m65_512_da_sola;

	m65_512_da_sola = 0;
	return s;
}


static int m65_512_dalla_rom(void)
{
	Uint32 a;

	if (in_hypervisor)
		return 0;
	a = memory_cpu_addr_to_linear(cpu65.old_pc, NULL);
	return a >= 0x20000 && a < 0x40000;
}



static struct {
	const Uint8 *bit;
	Uint8 *segno;
	Uint8 *drive;
} m65_514_dos;



static int m65_514_trova(void)
{
	const Uint8 *r = main_ram + 0x20000;
	static int p = -1;
	static unsigned int cercata = 0x80000000U;
	int i;

	if (p < 0 || r[p] != 0x20 || r[p + 3] != 0xA6 || r[p + 5] != 0xBD || r[p + 8] != 0x2D || r[p + 11] != 0x60) {
		if (vic_frame_counter - cercata < 50U)
			return 0;
		cercata = vic_frame_counter;
		for (p = -1, i = 0; i < 0x4000 - 12 && p < 0; i++)
			if (r[i] == 0x20 && r[i + 3] == 0xA6 && r[i + 5] == 0xBD && r[i + 8] == 0x2D && r[i + 10] == 0x01 && r[i + 11] == 0x60 &&
			    r[i + 7] >= 0x80 && r[i + 7] < 0xBF)
				p = i;
		if (p < 0)
			return 0;
	}
	m65_514_dos.bit = r + ((r[p + 6] | r[p + 7] << 8) - 0x8000);
	m65_514_dos.segno = main_ram + 0x10000 + (r[p + 9] | r[p + 10] << 8);
	m65_514_dos.drive = main_ram + 0x10000 + r[p + 4];
	return 1;
}


static int m65_514_vivo(void)
{
	return m65_514_trova() && main_ram[0x10113] >= 8 && main_ram[0x10113] <= 30 && main_ram[0x10114] >= 8 && main_ram[0x10114] <= 30 &&
	       *m65_514_dos.drive <= 1;
}


void bmc_m65_514_cambiato(const int d)
{
	if (d != 0 && d != 1)
		return;
	m65_514_segno[d] = 1;
#if M65_514
	if (m65_514_vivo()) {
		*m65_514_dos.segno |= m65_514_dos.bit[d];
		bmc_m65_514_detti++;
	}
#endif
}



void bmc_m65_799_scongelato(void)
{
	bmc_m65_514_cambiato(0);
	bmc_m65_514_cambiato(1);
}


void bmc_m65_514_controllo(const Uint8 data)
{
	const int d = fdc_read_reg(0) & 7;

	if (d < 2 && ((data & 7) != d || !(data & M65_512_MOTORE)))
		m65_514_segno[d] = 0;
}



Uint8 bmc_m65_514_stato_b(const Uint8 b)
{
#if M65_514
	const int d = fdc_read_reg(0) & 7;
	Uint8 s = d < 2 ? m65_514_segno[d] : 0;

	if (s && m65_512_dalla_rom()) {
		if (m65_514_trova())
			s = 0;
		else
			m65_514_segno[d] = 0;
	}
	return (Uint8)((b & 0xFE) | s);
#else
	return b;
#endif
}


int bmc_m65_514_comando_per(const int d)
{
	if (m65_512_dalla_rom() && m65_514_vivo())
		return *m65_514_dos.drive == d;
	return !in_hypervisor && (fdc_read_reg(0) & 7) == d;
}



static void m65_514_traccia_0(const int d)
{
	const Uint8 c = fdc_read_reg(0);

	fdc_write_reg(0, (Uint8)((c & 0x78) | d));
	fdc_write_reg(1, 0x10);
	if (bmc_m65_444_testa(d) > 0)
		fdc_write_reg(1, 0x18);
	fdc_write_reg(0, c);
}

static void m65_512_metti(const int d, const int disco, const int scrive)
{
	fdc_set_disk(d, disco, scrive);
#if M65_514
	if (d == 0 || d == 1)
		m65_514_traccia_0(d);
#endif
	bmc_m65_514_cambiato(d);
}




void bmc_m65_512_fdc_set_disk(const int which, const int disco, const int scrive)
{
	if (which == 0 || which == 1) {
		m65_512_drive[which].disco = disco;
		m65_512_drive[which].scrive = scrive;
	}
	m65_512_metti(bmc_m65_512_altro(which), disco, scrive);
}


static Uint8 m65_512_gira_b(const Uint8 b)
{
	return (Uint8)((b & 0x07) << 3 | (b & 0x38) >> 3 | (b & 0x40) << 1 | (b & 0x80) >> 1);
}


Uint8 bmc_m65_512_sdcard_read_register(const int reg)
{
	Uint8 b = sdcard_read_register(reg);

	if ((reg == 0x0A || reg == 0x0B) && (m65_512_ora || bmc_m65_405_attivo()) && m65_512_dalla_rom()) {
		if (bmc_m65_405_attivo())
			b &= reg == 0x0A ? 0x7F : 0x47;
		if (m65_512_ora)
			b = reg == 0x0A ? (Uint8)((b & 0x3F) | (b & 0x40) << 1 | (b & 0x80) >> 1) : m65_512_gira_b(b);
	}
	return b;
}

void bmc_m65_512_sdcard_write_register(const int reg, const Uint8 data)
{
	if (reg == 0x0B && m65_512_ora && m65_512_dalla_rom()) {
		sdcard_write_register(reg, m65_512_gira_b(data));
		return;
	}
	sdcard_write_register(reg, data);
}



void bmc_m65_512_trap(const int trapno)
{
	if (m65_512_ora && !in_dma && trapno == TRAP_DOS && m65_512_dalla_rom()) {
		if (cpu65.a == 0x40)
			cpu65.a = 0x46;
		else if (cpu65.a == 0x46)
			cpu65.a = 0x40;
		else if (cpu65.a == 0x4A && (cpu65.x & 0x82) != 0x82)
			cpu65.x ^= 1;
	}
	hypervisor_enter_via_write_trap(trapno);
}




void bmc_m65_512_metti_voce(const int si, const int avviso)
{
#if M65_512
	m65_512_voce = si ? 1 : 0;
	m65_512_avviso = avviso;
	if (m65_512_voce && m65_512_ora)
		m65_512_accendi = M65_512_QUADRI;
#endif
}


void bmc_m65_512_quadro(void)
{
	static unsigned int avvio_prima = 0;
	int d;

	if (m65_512_voce != m65_512_ora && !in_hypervisor && !(fdc_read_reg(0) & M65_512_MOTORE)) {
		bmc_m65_512_finisci();
		m65_512_ora = m65_512_voce;
		for (d = 0; d < 2; d++) {
			const int x = bmc_m65_512_altro(d);

			m65_512_metti(d, m65_512_drive[x].disco, m65_512_drive[x].scrive);
		}
		printf("[M65] 512: Swap Drives %s: per il DOS il drive 0 e' il %d di Xemu, il drive 1 il %d\n", m65_512_ora ? "acceso" : "spento",
		       bmc_m65_512_altro(0), bmc_m65_512_altro(1));
		if (m65_512_avviso)
			overlay_avviso(m65_512_ora ? "SWAP DRIVES ON" : "SWAP DRIVES OFF");
		m65_512_avviso = 0;
		m65_512_accendi = m65_512_ora ? M65_512_QUADRI : 0;
	}

	if (vic_frame_counter_since_boot < avvio_prima && m65_512_ora)
		m65_512_accendi = M65_512_QUADRI;
	avvio_prima = vic_frame_counter_since_boot;

	if (m65_512_accendi > 0 && m65_512_voce && !in_hypervisor && vic_frame_counter_since_boot > M65_512_AVVIATO) {
		m65_512_accendi--;
		if ((D6XX_registers[0xA1] & M65_512_ESTERNO) || raspi_opencbm_available()) {
			if (!(D6XX_registers[0xA1] & M65_512_ESTERNO)) {
				m65_512_da_sola = 1;
				printf("[M65] 512: c'e' la XUM: l'External 1565 si accende con lo scambio\n");
				if (m65_512_avviso)
					overlay_avviso("SWAP DRIVES ON");
			}
			m65_512_avviso = 0;
			D6XX_registers[0xA1] |= M65_512_ESTERNO;
			hypervisor_ram[M65_512_FLAG1] = 0;
			m65_512_accendi = 0;
		}
	}
}
