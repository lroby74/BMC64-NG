




















#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "xemu/emutools.h"
#include "mega65.h"
#include "io_mapper.h"
#include "input_devices.h"
#include "hypervisor.h"

static volatile int m65_332_caps = 0;
static unsigned long m65_332_volte = 0;


static unsigned long m65_332_n607 = 0, m65_332_n611 = 0;
static Uint8 m65_332_v607 = 0xFF, m65_332_v611 = 0, m65_332_petscii = 0xFF, m65_332_ascii = 0;

Uint8 bmc_m65_332_modkeys_correnti(void) {
	const Uint8 v = hwa_kbd_get_current_modkeys() | (m65_332_caps ? 0x40 : 0x00);
	m65_332_n611++;
	m65_332_v611 = v;
	return v;
}

Uint8 bmc_m65_332_modkeys_coda(void) {
	Uint8 v = hwa_kbd_get_queued_modkeys();
	if ((v & 0x80) && m65_332_caps)
		v |= 0x40;
	return v;
}

Uint8 bmc_m65_332_ascii_coda(void) {
	Uint8 v = hwa_kbd_get_queued_ascii();
	if (m65_332_caps && v != 0x00 && v != 0xFF) {
		const Uint8 m = hwa_kbd_get_queued_modkeys();
		if ((v >= 0x61 && v <= 0x7A) || (m & 0x10))
			v &= (Uint8)~0x20;
	}
	if (v != 0x00)
		m65_332_ascii = v;
	return v;
}

Uint8 bmc_m65_332_petscii_coda(void) {
	Uint8 v = hwa_kbd_get_queued_petscii();
	if (m65_332_caps && v >= 0x41 && v <= 0x5A) {
		const Uint8 m = hwa_kbd_get_queued_modkeys();
		if ((m & 0x80) && !(m & 0x1F))
			v |= 0x80;
	}
	if (v != 0xFF)
		m65_332_petscii = v;
	return v;
}

Uint8 bmc_m65_332_io_read(unsigned int addr) {
	Uint8 v = io_read(addr);
	if ((addr & 0xFFFU) == 0x607U && ((addr >> 12) & 3U) != 0U) {
		if (m65_332_caps)
			v &= (Uint8)~0x01;
		m65_332_n607++;
		m65_332_v607 = v;
	}
	return v;
}

void bmc_m65_332_velocita(int verbose) {
	if (m65_332_caps && !(D6XX_registers[0x7D] & 16)) {
		D6XX_registers[0x7D] |= 16;
		machine_set_speed(verbose);
		D6XX_registers[0x7D] &= (Uint8)~16;
	} else {
		machine_set_speed(verbose);
	}
}

void bmc_m65_caps(int giu) {
	m65_332_caps = giu ? 1 : 0;
	m65_332_volte++;
	bmc_m65_332_velocita(0);
	printf("[M65] CAPS LOCK %s: la CPU a %s\n", m65_332_caps ? "giu'" : "su", cpu_clock_speed_string_p);
}

int bmc_m65_caps_stato(void) {
	return m65_332_caps;
}



void bmc_m65_332_riga(char *riga, int n) {
	snprintf(riga, n, "caps %d (cambi %lu), $D607 letto %lu volte ultimo $%02X, $D611 letto %lu volte ultimo $%02X, coda: "
	         "PETSCII $%02X ASCII $%02X, CPU %s%s", m65_332_caps, m65_332_volte, m65_332_n607, m65_332_v607, m65_332_n611,
	         m65_332_v611, m65_332_petscii, m65_332_ascii, cpu_clock_speed_string_p, in_hypervisor ? " (hypervisor)" : "");
}
