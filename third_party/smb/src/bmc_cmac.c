










#include <stdint.h>
#include <string.h>

#include "bmc_cmac.h"

static const uint8_t cassa[256] = {
	0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76, 0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
	0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15, 0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
	0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84, 0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
	0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8, 0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
	0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73, 0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
	0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79, 0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
	0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a, 0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
	0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf, 0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};



static uint32_t tavola[256];
static volatile int tavola_piena;

static void fai_tavola(void)
{
	int i;

	for (i = 0; i < 256; i++) {
		const uint32_t s = cassa[i];
		const uint32_t d = ((s << 1) ^ ((s >> 7) * 0x1b)) & 0xff;

		tavola[i] = d | s << 8 | s << 16 | (d ^ s) << 24;
	}
	__sync_synchronize();
	tavola_piena = 1;
}

static inline uint32_t leggi32(const uint8_t *p)
{
	uint32_t v;

	memcpy(&v, p, 4);
	return v;
}

#define RUOTA(v, n) ((v) << (n) | (v) >> (32 - (n)))

static void fai_chiavi(const uint8_t chiave[16], uint32_t w[44])
{
	uint32_t giro = 1;
	int i;

	for (i = 0; i < 4; i++) {
		w[i] = leggi32(chiave + 4 * i);
	}
	for (i = 4; i < 44; i += 4) {
		const uint32_t t = w[i - 1];

		w[i] = w[i - 4] ^ giro ^ ((uint32_t) cassa[(t >> 8) & 0xff] | (uint32_t) cassa[(t >> 16) & 0xff] << 8 | (uint32_t) cassa[t >> 24] << 16 | (uint32_t) cassa[t & 0xff] << 24);
		w[i + 1] = w[i - 3] ^ w[i];
		w[i + 2] = w[i - 2] ^ w[i + 1];
		w[i + 3] = w[i - 1] ^ w[i + 2];
		giro = ((giro << 1) ^ ((giro >> 7) * 0x1b)) & 0xff;
	}
}

#if defined(__aarch64__) && defined(RASPPI) && RASPPI == 5
#include <arm_neon.h>


__attribute__((target("+crypto"))) static void blocchi(uint8_t mac[16], const uint32_t w[44], const uint8_t *p, size_t quanti)
{
	uint8x16_t k[11];
	uint8x16_t s = vld1q_u8(mac);
	int i;

	for (i = 0; i < 11; i++) {
		k[i] = vreinterpretq_u8_u32(vld1q_u32(w + 4 * i));
	}
	while (quanti--) {
		s = veorq_u8(s, vld1q_u8(p));
		p += 16;
		for (i = 0; i < 9; i++) {
			s = vaesmcq_u8(vaeseq_u8(s, k[i]));
		}
		s = veorq_u8(vaeseq_u8(s, k[9]), k[10]);
	}
	vst1q_u8(mac, s);
}
#else
static void blocchi(uint8_t mac[16], const uint32_t w[44], const uint8_t *p, size_t quanti)
{
	const uint32_t *const T = tavola;
	uint32_t a = leggi32(mac), b = leggi32(mac + 4), c = leggi32(mac + 8), d = leggi32(mac + 12);

	while (quanti--) {
		const uint32_t *k = w + 4;
		uint32_t e, f, g, h;
		int i;

		a ^= leggi32(p) ^ w[0];
		b ^= leggi32(p + 4) ^ w[1];
		c ^= leggi32(p + 8) ^ w[2];
		d ^= leggi32(p + 12) ^ w[3];
		p += 16;
		for (i = 0; i < 9; i++, k += 4) {
			e = T[a & 0xff] ^ RUOTA(T[(b >> 8) & 0xff], 8) ^ RUOTA(T[(c >> 16) & 0xff], 16) ^ RUOTA(T[d >> 24], 24) ^ k[0];
			f = T[b & 0xff] ^ RUOTA(T[(c >> 8) & 0xff], 8) ^ RUOTA(T[(d >> 16) & 0xff], 16) ^ RUOTA(T[a >> 24], 24) ^ k[1];
			g = T[c & 0xff] ^ RUOTA(T[(d >> 8) & 0xff], 8) ^ RUOTA(T[(a >> 16) & 0xff], 16) ^ RUOTA(T[b >> 24], 24) ^ k[2];
			h = T[d & 0xff] ^ RUOTA(T[(a >> 8) & 0xff], 8) ^ RUOTA(T[(b >> 16) & 0xff], 16) ^ RUOTA(T[c >> 24], 24) ^ k[3];
			a = e;
			b = f;
			c = g;
			d = h;
		}
		e = ((uint32_t) cassa[a & 0xff] | (uint32_t) cassa[(b >> 8) & 0xff] << 8 | (uint32_t) cassa[(c >> 16) & 0xff] << 16 | (uint32_t) cassa[d >> 24] << 24) ^ k[0];
		f = ((uint32_t) cassa[b & 0xff] | (uint32_t) cassa[(c >> 8) & 0xff] << 8 | (uint32_t) cassa[(d >> 16) & 0xff] << 16 | (uint32_t) cassa[a >> 24] << 24) ^ k[1];
		g = ((uint32_t) cassa[c & 0xff] | (uint32_t) cassa[(d >> 8) & 0xff] << 8 | (uint32_t) cassa[(a >> 16) & 0xff] << 16 | (uint32_t) cassa[b >> 24] << 24) ^ k[2];
		h = ((uint32_t) cassa[d & 0xff] | (uint32_t) cassa[(a >> 8) & 0xff] << 8 | (uint32_t) cassa[(b >> 16) & 0xff] << 16 | (uint32_t) cassa[c >> 24] << 24) ^ k[3];
		a = e;
		b = f;
		c = g;
		d = h;
	}
	memcpy(mac, &a, 4);
	memcpy(mac + 4, &b, 4);
	memcpy(mac + 8, &c, 4);
	memcpy(mac + 12, &d, 4);
}
#endif


static void raddoppia(uint8_t k[16])
{
	const int fuori = k[0] >> 7;
	int i;

	for (i = 0; i < 15; i++) {
		k[i] = (uint8_t) (k[i] << 1 | k[i + 1] >> 7);
	}
	k[15] = (uint8_t) (k[15] << 1 ^ (fuori ? 0x87 : 0));
}

uint64_t (*bmc_cmac_orologio)(void) = NULL;
uint64_t bmc_cmac_us = 0;

void bmc_cmac_inizia(struct bmc_cmac *c, const uint8_t chiave[16])
{
	c->da = bmc_cmac_orologio != NULL ? bmc_cmac_orologio() : 0;
	if (!tavola_piena) {
		fai_tavola();
	}
	fai_chiavi(chiave, c->w);
	memset(c->mac, 0, sizeof(c->mac));
	c->n = 0;
}


void bmc_cmac_pezzo(struct bmc_cmac *c, const uint8_t *p, size_t quanti)
{
	if (quanti == 0) {
		return;
	}
	if (c->n > 0) {
		size_t presi = 16 - c->n;

		if (presi > quanti) {
			presi = quanti;
		}
		memcpy(c->resto + c->n, p, presi);
		c->n += presi;
		p += presi;
		quanti -= presi;
		if (quanti == 0) {
			return;
		}
		blocchi(c->mac, c->w, c->resto, 1);
		c->n = 0;
	}
	if (quanti > 16) {
		const size_t interi = (quanti - 1) / 16;

		blocchi(c->mac, c->w, p, interi);
		p += interi * 16;
		quanti -= interi * 16;
	}
	memcpy(c->resto, p, quanti);
	c->n = quanti;
}

void bmc_cmac_finisce(struct bmc_cmac *c, uint8_t mac[16])
{
	static const uint8_t zero[16] = {0};
	uint8_t k[16] = {0};
	int i;

	blocchi(k, c->w, zero, 1);
	raddoppia(k);
	if (c->n < 16) {
		raddoppia(k);
		c->resto[c->n] = 0x80;
		memset(c->resto + c->n + 1, 0, 15 - c->n);
	}
	for (i = 0; i < 16; i++) {
		c->resto[i] ^= k[i];
	}
	blocchi(c->mac, c->w, c->resto, 1);
	memcpy(mac, c->mac, 16);
	if (bmc_cmac_orologio != NULL) {
		bmc_cmac_us += bmc_cmac_orologio() - c->da;
	}
}
