



















#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "xemu/emutools.h"
#include "sdcard.h"
#include "fat32.h"
#undef O_BINARY
#include <fcntl.h>
#include <unistd.h>


extern struct mfat_part_st mfat_partitions[4];
extern void mfat_open_stream(mfat_stream_t *p, Uint32 cluster);
extern int mfat_read_stream(mfat_stream_t *p, void *buf, int size);


extern int bmc_m65_443_cartella_apri(const char *dove);
extern int bmc_m65_443_cartella_voce(char *nome, size_t max, unsigned long long *misura, unsigned long *ora, int *cartella);
extern void bmc_m65_443_cartella_chiudi(void);
extern int bmc_m65_443_fd;
extern void bmc_m65_443_passo(unsigned long long fatti);
extern int bmc_m65_805_di_fuori(const char **dove, unsigned long long *misura, unsigned long *ora);

#define M443_PROFONDE 8
#define M443_FILE_MAX (32UL << 20)
#define M443_ROM_MISURA 131072UL
#define M443_NOME 255
#define M443_MARCHIO 143
#define M443_VOCI 65536
#define M443_GRUPPO 128

static struct {
	Uint32 primo;
	Uint32 info;
	Uint32 per_cluster;
	Uint32 fat1, fat2, fat_settori;
	Uint32 dati;
	Uint32 cluster;
	Uint32 radice;
	Uint32 *fat;
	Uint8 *fat_sporca;
	Uint32 cerca;
} m443;

static unsigned long long m443_fatti;
unsigned long bmc_m65_443_portati = 0, bmc_m65_443_uguali = 0, bmc_m65_443_cartelle = 0, bmc_m65_443_tolti = 0, bmc_m65_443_saltati = 0;

static Uint32 m443_le32(const Uint8 *p) { return p[0] | (Uint32)p[1] << 8 | (Uint32)p[2] << 16 | (Uint32)p[3] << 24; }
static Uint32 m443_le16(const Uint8 *p) { return p[0] | (Uint32)p[1] << 8; }
static void m443_w32(Uint8 *p, Uint32 v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
static void m443_w16(Uint8 *p, Uint32 v) { p[0] = v; p[1] = v >> 8; }


static int m443_sul_file(Uint32 s, Uint8 *b, Uint32 n, int scrive) {
	size_t resto = (size_t)n << 9;

	if (lseek(bmc_m65_443_fd, (off_t)s << 9, SEEK_SET) != (off_t)s << 9)
		return -1;
	while (resto) {
		const long q = scrive ? (long)write(bmc_m65_443_fd, b, resto) : (long)read(bmc_m65_443_fd, b, resto);
		if (q <= 0)
			return -1;
		b += q;
		resto -= (size_t)q;
	}
	return 0;
}

static int m443_leggi(Uint32 s, void *b, Uint32 n) {
	Uint32 k;

	if (s + n > sdcard_get_size())
		return -1;
	if (bmc_m65_443_fd >= 0)
		return m443_sul_file(s, b, n, 0);
	for (k = 0; k < n; k++) {
		if (sdcard_read_block(s + k, (Uint8 *)b + (size_t)512 * k))
			return -1;
	}
	return 0;
}

static int m443_scrivi(Uint32 s, void *b, Uint32 n) {
	Uint32 k;

	if (s + n > sdcard_get_size())
		return -1;
	if (bmc_m65_443_fd >= 0)
		return m443_sul_file(s, b, n, 1);
	for (k = 0; k < n; k++) {
		if (sdcard_write_block(s + k, (Uint8 *)b + (size_t)512 * k))
			return -1;
	}
	return 0;
}


static void m443_lascia(void) {
	free(m443.fat);
	free(m443.fat_sporca);
	m443.fat = NULL;
	m443.fat_sporca = NULL;
}


static int m443_apri(void) {
	Uint8 b[512];
	Uint32 misura, tot;
	int p;

	m443_lascia();
	bmc_m65_443_fd = -1;
	if (sdcard_read_block(0, b) || b[510] != 0x55 || b[511] != 0xAA)
		return -1;
	for (p = 0; p < 4; p++) {
		const Uint8 tipo = b[0x1BE + 16 * p + 4];
		if (tipo == 0x0B || tipo == 0x0C)
			break;
	}
	if (p == 4)
		return -1;
	m443.primo = m443_le32(b + 0x1BE + 16 * p + 8);
	misura = m443_le32(b + 0x1BE + 16 * p + 12);
	if (sdcard_read_block(m443.primo, b) || b[510] != 0x55 || b[511] != 0xAA || m443_le16(b + 11) != 512 || b[16] != 2)
		return -2;
	tot = m443_le32(b + 32);
	if (tot == 0 || tot > misura)
		tot = misura;
	m443.per_cluster = b[13];
	m443.info = m443_le16(b + 48);
	m443.info = m443.info == 0 || m443.info == 0xFFFF ? 0 : m443.primo + m443.info;
	m443.fat_settori = m443_le32(b + 36);
	m443.radice = m443_le32(b + 44);
	if (m443.per_cluster == 0 || m443.per_cluster > M443_GRUPPO || m443.fat_settori == 0 || m443.fat_settori > 65536 || m443.radice < 2)
		return -2;
	m443.fat1 = m443.primo + m443_le16(b + 14);
	m443.fat2 = m443.fat1 + m443.fat_settori;
	m443.dati = m443.fat2 + m443.fat_settori;
	if (m443.dati >= m443.primo + tot)
		return -2;
	m443.cluster = (m443.primo + tot - m443.dati) / m443.per_cluster + 2;
	if (m443.cluster > m443.fat_settori * 128)
		m443.cluster = m443.fat_settori * 128;
	m443.fat = malloc((size_t)m443.fat_settori * 512);
	m443.fat_sporca = calloc(1, m443.fat_settori);
	if (m443.fat == NULL || m443.fat_sporca == NULL) {
		m443_lascia();
		return -3;
	}
	if (m443.radice >= m443.cluster || m443_leggi(m443.fat1, m443.fat, m443.fat_settori)) {
		m443_lascia();
		return -4;
	}
	m443.cerca = 3;
	return 0;
}

static void m443_metti_fat(Uint32 c, Uint32 v) {
	m443.fat[c] = (m443.fat[c] & 0xF0000000U) | (v & 0x0FFFFFFFU);
	m443.fat_sporca[c / 128] = 1;
}


static int m443_salva_fat(void) {
	Uint32 k = 0, n;
	int r = 0, scritta = 0;

	while (k < m443.fat_settori) {
		if (!m443.fat_sporca[k]) {
			k++;
			continue;
		}
		for (n = 1; k + n < m443.fat_settori && m443.fat_sporca[k + n]; n++)
			;
		r |= m443_scrivi(m443.fat1 + k, (Uint8 *)m443.fat + (size_t)512 * k, n);
		r |= m443_scrivi(m443.fat2 + k, (Uint8 *)m443.fat + (size_t)512 * k, n);
		memset(m443.fat_sporca + k, 0, n);
		k += n;
		scritta = 1;
	}
	if (scritta && m443.info) {

		Uint8 b[512];
		if (m443_leggi(m443.info, b, 1) == 0 && m443_le32(b) == 0x41615252U && m443_le32(b + 484) == 0x61417272U &&
		    (m443_le32(b + 488) != 0xFFFFFFFFU || m443_le32(b + 492) != 0xFFFFFFFFU)) {
			memset(b + 488, 0xFF, 8);
			r |= m443_scrivi(m443.info, b, 1);
		}
	}
	return r ? -1 : 0;
}

static Uint32 m443_settore(Uint32 c) { return m443.dati + (c - 2) * m443.per_cluster; }

static Uint32 m443_dopo(Uint32 c) {
	const Uint32 v = m443.fat[c] & 0x0FFFFFFFU;
	return (v >= 2 && v < m443.cluster) ? v : 0;
}


static Uint32 m443_alloca(Uint32 quanti) {
	Uint32 c, inizio = 0, n;
	int giro;

	for (giro = 0; giro < 2; giro++) {
		n = 0;
		for (c = giro ? 3 : m443.cerca; c < m443.cluster; c++) {
			if ((m443.fat[c] & 0x0FFFFFFFU) != 0) {
				n = 0;
				continue;
			}
			if (n++ == 0)
				inizio = c;
			if (n == quanti) {
				for (c = inizio; c < inizio + quanti; c++)
					m443_metti_fat(c, c + 1 == inizio + quanti ? 0x0FFFFFFFU : c + 1);
				m443.cerca = inizio + quanti;
				return inizio;
			}
		}
		if (m443.cerca == 3)
			break;
	}
	return 0;
}

static void m443_libera(Uint32 c) {
	Uint32 passi = 0;

	while (c >= 2 && c < m443.cluster && passi++ < m443.cluster) {
		const Uint32 d = m443_dopo(c);
		m443_metti_fat(c, 0);
		if (c < m443.cerca)
			m443.cerca = c < 3 ? 3 : c;
		c = d;
	}
}


typedef struct {
	Uint32 c;
	Uint8 *b;
	Uint32 n;
	int sporca;
} m443_dir_t;

static int m443_dir_leggi(m443_dir_t *d, Uint32 c) {
	const Uint32 per = m443.per_cluster * 16;
	Uint32 k = 0;

	memset(d, 0, sizeof *d);
	d->c = c;
	while (c >= 2 && c < m443.cluster && k * per < M443_VOCI) {
		Uint8 *nuovo = realloc(d->b, (size_t)(k + 1) * per * 32);
		if (nuovo != NULL)
			d->b = nuovo;
		if (nuovo == NULL || m443_leggi(m443_settore(c), d->b + (size_t)k * per * 32, m443.per_cluster)) {
			free(d->b);
			d->b = NULL;
			return -1;
		}
		k++;
		c = m443_dopo(c);
	}
	d->n = k * per;
	return d->b == NULL ? -1 : 0;
}




static int m443_dir_allunga(m443_dir_t *d) {
	Uint32 c = d->c, e, passi = 0;

	while ((e = m443_dopo(c)) != 0 && passi++ < m443.cluster)
		c = e;
	e = m443_alloca(1);
	if (e == 0)
		return -1;
	m443_metti_fat(c, e);
	d->sporca = 1;
	return 0;
}


static int m443_dir_scrivi(m443_dir_t *d) {
	const Uint32 per = m443.per_cluster * 16;
	Uint32 c = d->c, k;
	int r;

	for (k = 1; k * per < d->n; k++) {
		Uint32 e = m443_dopo(c);
		if (e == 0) {
			e = m443_alloca(1);
			if (e == 0)
				return -1;
			m443_metti_fat(c, e);
		}
		c = e;
	}
	r = m443_salva_fat();
	for (k = 0, c = d->c; k * per < d->n && c; k++, c = m443_dopo(c))
		r |= m443_scrivi(m443_settore(c), d->b + (size_t)k * per * 32, m443.per_cluster);
	d->sporca = 0;
	return r ? -1 : 0;
}

static Uint8 m443_somma(const Uint8 *corto) {
	Uint8 s = 0;
	int k;

	for (k = 0; k < 11; k++)
		s = (Uint8)(((s & 1) << 7) + (s >> 1) + corto[k]);
	return s;
}

static Uint32 m443_voce_cluster(const Uint8 *v) { return m443_le16(v + 20) << 16 | m443_le16(v + 26); }


static const Uint8 m443_posti[13] = {1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30};


static int m443_utf16(const char *s, unsigned short *u) {
	int n = 0;

	while (*s) {
		const unsigned char c = (unsigned char)*s++;
		unsigned int v = c;
		int k = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;

		if (k)
			v = c & (0x3F >> k);
		while (k-- > 0) {
			if (((unsigned char)*s & 0xC0) != 0x80)
				return -1;
			v = v << 6 | ((unsigned char)*s++ & 0x3F);
		}
		if (v < 0x20 || v > 0xFFFF || (v < 0x80 && strchr("\"*/:<>?\\|", (int)v) != NULL))
			return -1;
		if (n >= M443_NOME)
			return -1;
		u[n++] = (unsigned short)v;
	}
	return n > 0 ? n : -1;
}


static size_t m443_utf8(const unsigned short *u, int n, char *s, size_t max) {
	size_t q = 0;
	int k;

	for (k = 0; k < n && q + 4 < max; k++) {
		if (u[k] < 0x80)
			s[q++] = (char)u[k];
		else if (u[k] < 0x800) {
			s[q++] = (char)(0xC0 | u[k] >> 6);
			s[q++] = (char)(0x80 | (u[k] & 0x3F));
		} else {
			s[q++] = (char)(0xE0 | u[k] >> 12);
			s[q++] = (char)(0x80 | (u[k] >> 6 & 0x3F));
			s[q++] = (char)(0x80 | (u[k] & 0x3F));
		}
	}
	s[q] = 0;
	return q;
}


static int m443_uguali(const unsigned short *a, int na, const unsigned short *b, int nb) {
	int k;

	if (na != nb)
		return 0;
	for (k = 0; k < na; k++) {
		unsigned short x = a[k], y = b[k];
		if (x >= 'a' && x <= 'z')
			x -= 32;
		if (y >= 'a' && y <= 'z')
			y -= 32;
		if (x != y)
			return 0;
	}
	return 1;
}



static int m443_dir_prossima(const m443_dir_t *d, Uint32 *k, Uint32 *prima, Uint32 *voce, unsigned short *u, int *n) {
	Uint32 inizio = 0;
	int lungo = 0, aspetta = 0, x;
	Uint8 somma = 0;

	for (; *k < d->n; (*k)++) {
		const Uint8 *v = d->b + (size_t)*k * 32;

		if (v[0] == 0)
			return 0;
		if (v[0] == 0xE5) {
			aspetta = 0;
			continue;
		}
		if ((v[11] & 0x3F) == 0x0F) {
			const int q = v[0] & 0x3F;
			if (v[0] & 0x40) {
				aspetta = q;
				lungo = 0;
				somma = v[13];
				inizio = *k;
			}
			if (aspetta <= 0 || q != aspetta || v[13] != somma || q > 20) {
				aspetta = 0;
				continue;
			}
			for (x = 0; x < 13; x++) {
				const unsigned short c = (unsigned short)m443_le16(v + m443_posti[x]);
				if (c == 0 || c == 0xFFFF)
					break;
				if ((q - 1) * 13 + x < M443_NOME)
					u[(q - 1) * 13 + x] = c;
			}
			if (v[0] & 0x40)
				lungo = (q - 1) * 13 + x;
			if (--aspetta == 0)
				aspetta = -1;
			continue;
		}
		if (v[11] & 0x08) {
			aspetta = 0;
			continue;
		}
		*voce = *k;
		if (aspetta == -1 && m443_somma(v) == somma) {
			*prima = inizio;
			*n = lungo > M443_NOME ? M443_NOME : lungo;
		} else {
			*prima = *k;
			*n = 0;
			for (x = 0; x < 11; x++) {
				unsigned short c = v[x];
				if (x == 8 && v[8] != ' ')
					u[(*n)++] = '.';
				if (c == ' ')
					continue;
				if (c == 0x05 && x == 0)
					c = 0xE5;
				if (c >= 'A' && c <= 'Z' && (v[12] & (x < 8 ? 0x08 : 0x10)))
					c += 32;
				u[(*n)++] = c;
			}
		}
		(*k)++;
		return 1;
	}
	return 0;
}


static long m443_dir_cerca(const m443_dir_t *d, const unsigned short *nome, int n, Uint32 *prima) {
	static unsigned short u[M443_NOME + 14];
	Uint32 k = 0, voce;
	int m;

	while (m443_dir_prossima(d, &k, prima, &voce, u, &m)) {
		if (m443_uguali(u, m, nome, n))
			return (long)voce;
	}
	return -1;
}

static void m443_dir_togli(m443_dir_t *d, Uint32 prima, Uint32 voce) {
	Uint32 k;

	for (k = prima; k <= voce; k++)
		d->b[(size_t)k * 32] = 0xE5;
	d->sporca = 1;
}


typedef struct {
	char *nome;
	unsigned long misura, ora;
	Uint8 cartella;
	Uint8 basta;
	Uint8 caso;
	Uint8 corto[11];
	const char *altrove;
} m443_file_t;

static struct { m443_file_t *f; int n; } m443_qui[M443_PROFONDE + 2];


static void m443_corto(m443_file_t *f, const unsigned short *u, int n) {
	int punto = -1, k, parte, da, a, posto, basta = 1;

	memset(f->corto, ' ', 11);
	f->caso = 0;
	for (k = 0; k < n; k++) {
		if (u[k] == '.')
			punto = k;
	}
	for (parte = 0; parte < 2; parte++) {
		int grandi = 0, piccole = 0;
		const int max = parte ? 3 : 8;

		da = parte ? (punto > 0 ? punto + 1 : n) : 0;
		a = parte ? n : (punto > 0 ? punto : n);
		for (k = da, posto = 0; k < a; k++) {
			unsigned short c = u[k];
			if (c == ' ' || c == '.') {
				basta = 0;
				continue;
			}
			if (c >= 'a' && c <= 'z') {
				c -= 32;
				piccole = 1;
			} else if (c >= 'A' && c <= 'Z')
				grandi = 1;
			else if (c >= 0x80 || strchr("!#$%&'()-@^_`{}~0123456789", (int)c) == NULL) {
				c = '_';
				basta = 0;
			}
			if (posto == max) {
				basta = 0;
				break;
			}
			f->corto[parte * 8 + posto++] = (Uint8)c;
		}
		if (parte == 0 && posto == 0) {
			f->corto[0] = '_';
			basta = 0;
		}
		if (grandi && piccole)
			basta = 0;
		if (piccole)
			f->caso |= parte ? 0x10 : 0x08;
	}
	if (punto == n - 1)
		basta = 0;
	f->basta = (Uint8)basta;
	if (!basta)
		f->caso = 0;
}

static int m443_ordine(const void *a, const void *b) {
	const char *x = ((const m443_file_t *)a)->nome, *y = ((const m443_file_t *)b)->nome;
	const int r = strcasecmp(x, y);
	return r ? r : strcmp(x, y);
}



static int m443_con_la_rom(m443_file_t **v, int *n) {
	static const char nome[] = "MEGA65.ROM";
	unsigned short u[sizeof nome + 2];
	unsigned long long misura;
	unsigned long ora;
	const char *dove;
	m443_file_t *w;
	int i;

	if (!bmc_m65_805_di_fuori(&dove, &misura, &ora))
		return 0;
	for (i = 0; i < *n && (strcasecmp((*v)[i].nome, nome) != 0 || (*v)[i].cartella); i++)
		;
	if (i == *n) {
		w = realloc(*v, (size_t)(*n + 1) * sizeof **v);
		if (w == NULL)
			return 0;
		*v = w;
		memset(&w[i], 0, sizeof *w);
		w[i].nome = strdup(nome);
		if (w[i].nome == NULL)
			return 0;
		m443_corto(&w[i], u, m443_utf16(nome, u));
		(*n)++;
	}
	(*v)[i].misura = (unsigned long)misura;
	(*v)[i].ora = ora;
	(*v)[i].altrove = dove;
	return 1;
}


static int m443_elenca(const char *da, int livello) {
	static unsigned short u[M443_NOME + 14];
	static char nome[1024];
	m443_file_t *v = NULL;
	unsigned long long misura;
	unsigned long ora;
	int n = 0, posti = 0, cartella;

	m443_qui[livello].f = NULL;
	m443_qui[livello].n = 0;
	if (bmc_m65_443_cartella_apri(da))
		return -1;
	while (bmc_m65_443_cartella_voce(nome, sizeof nome, &misura, &ora, &cartella) > 0) {
		int l;

		if (nome[0] == '.' || (!cartella && misura == 0))
			continue;
		l = m443_utf16(nome, u);
		if (livello == 0 && !cartella && misura != M443_ROM_MISURA && strcasecmp(nome, "MEGA65.ROM") == 0) {
			bmc_m65_443_saltati++;
			printf("[M65] SD: %s/%s non si porta (non e' di 128 KB)\n", da, nome);
			continue;
		}
		if (l < 0 || (!cartella && misura > M443_FILE_MAX) || (cartella && livello >= M443_PROFONDE)) {
			bmc_m65_443_saltati++;
			printf("[M65] SD: %s/%s non si porta (%s)\n", da, nome, l < 0 ? "il nome" : cartella ? "troppo in fondo" : "troppo grande");
			continue;
		}
		if (n == posti) {
			m443_file_t *w = realloc(v, (size_t)(posti += 128) * sizeof *v);
			if (w == NULL)
				break;
			v = w;
		}
		memset(&v[n], 0, sizeof v[n]);
		v[n].nome = strdup(nome);
		if (v[n].nome == NULL)
			break;
		v[n].misura = (unsigned long)misura;
		v[n].ora = ora;
		v[n].cartella = (Uint8)(cartella != 0);
		m443_corto(&v[n], u, l);
		n++;
	}
	bmc_m65_443_cartella_chiudi();
	if (livello == 0)
		m443_con_la_rom(&v, &n);
	if (n > 1)
		qsort(v, (size_t)n, sizeof *v, m443_ordine);
	m443_qui[livello].f = v;
	m443_qui[livello].n = n;
	return 0;
}

static void m443_elenco_via(int livello) {
	int i;

	for (i = 0; i < m443_qui[livello].n; i++)
		free(m443_qui[livello].f[i].nome);
	free(m443_qui[livello].f);
	m443_qui[livello].f = NULL;
	m443_qui[livello].n = 0;
}


static int m443_preso(const m443_dir_t *d, const Uint8 *corto, int livello, const m443_file_t *io) {
	Uint32 k;
	int i;

	for (k = 0; k < d->n && d->b[(size_t)k * 32] != 0; k++) {
		const Uint8 *e = d->b + (size_t)k * 32;
		if (e[0] != 0xE5 && (e[11] & 0x3F) != 0x0F && memcmp(e, corto, 11) == 0)
			return 1;
	}
	for (i = 0; i < m443_qui[livello].n; i++) {
		const m443_file_t *f = &m443_qui[livello].f[i];
		if (f != io && f->basta && memcmp(f->corto, corto, 11) == 0)
			return 1;
	}
	return 0;
}


static long m443_dir_metti(m443_dir_t *d, const m443_file_t *f, const unsigned short *u, int n, Uint32 c, int livello) {
	const Uint32 per = m443.per_cluster * 16;
	Uint8 corto[11], somma, *v;
	Uint32 k, libere = 0, posto = 0, q, lunghe;
	int i;

	memcpy(corto, f->corto, 11);
	lunghe = f->basta && !m443_preso(d, corto, livello, f) ? 0 : (Uint32)(n + 12) / 13;
	if (lunghe) {


		static Uint8 ultimo[11];
		static Uint32 ultimo_dove;
		static int ultimo_i;

		if (ultimo_dove != d->c || memcmp(ultimo, f->corto, 11)) {
			ultimo_dove = d->c;
			memcpy(ultimo, f->corto, 11);
			ultimo_i = 0;
		}
		for (i = ultimo_i; i < 100000; i++) {
			memcpy(corto, f->corto, 11);
			if (i) {
				char numero[12];
				const int l = snprintf(numero, sizeof numero, "~%d", i);
				int base = 0;
				while (base < 8 && corto[base] != ' ')
					base++;
				memcpy(corto + (base + l > 8 ? 8 - l : base), numero, (size_t)l);
			}
			if (!m443_preso(d, corto, livello, f))
				break;
		}
		if (i == 100000)
			return -1;
		ultimo_i = i;
	}
	for (k = 0; k < d->n && libere < lunghe + 1; k++) {
		const Uint8 p = d->b[(size_t)k * 32];
		if (p == 0 || p == 0xE5) {
			if (libere++ == 0)
				posto = k;
		} else
			libere = 0;
	}
	while (libere < lunghe + 1) {
		Uint8 *nuovo;
		if (d->n + per > M443_VOCI || (nuovo = realloc(d->b, (size_t)(d->n + per) * 32)) == NULL)
			return -1;
		d->b = nuovo;
		if (m443_dir_allunga(d))
			return -1;
		memset(d->b + (size_t)d->n * 32, 0, (size_t)per * 32);
		if (libere == 0)
			posto = d->n;
		libere += per;
		d->n += per;
	}
	somma = m443_somma(corto);
	for (q = lunghe; q > 0; q--) {
		int x;
		v = d->b + (size_t)(posto + lunghe - q) * 32;
		memset(v, 0, 32);
		v[0] = (Uint8)(q | (q == lunghe ? 0x40 : 0));
		v[11] = 0x0F;
		v[13] = somma;
		for (x = 0; x < 13; x++) {
			const int z = (int)(q - 1) * 13 + x;
			m443_w16(v + m443_posti[x], z < n ? u[z] : z == n ? 0 : 0xFFFF);
		}
	}
	v = d->b + (size_t)(posto + lunghe) * 32;
	memset(v, 0, 32);
	memcpy(v, corto, 11);
	v[11] = f->cartella ? 0x10 : 0x20;
	v[12] = lunghe ? 0 : f->caso;
	v[13] = M443_MARCHIO;
	m443_w16(v + 14, f->ora);
	m443_w16(v + 16, f->ora >> 16);
	m443_w16(v + 18, f->ora >> 16);
	m443_w16(v + 22, f->ora);
	m443_w16(v + 24, f->ora >> 16);
	m443_w16(v + 20, c >> 16);
	m443_w16(v + 26, c);
	m443_w32(v + 28, f->cartella ? 0 : (Uint32)f->misura);
	d->sporca = 1;
	return (long)(posto + lunghe);
}


static Uint32 m443_copia(const char *da, Uint32 misura) {
	static Uint8 b[M443_GRUPPO * 512];
	const Uint32 per = m443.per_cluster * 512;
	const Uint32 c = m443_alloca((misura + per - 1) / per);
	Uint32 s, resto = misura;
	int f;

	if (c == 0)
		return 0;
	f = open(da, O_RDONLY);
	s = m443_settore(c);
	while (f >= 0 && resto) {
		const Uint32 q = resto < sizeof b ? resto : (Uint32)sizeof b, n = (q + 511) / 512;
		Uint32 letti = 0;

		while (letti < q) {
			const long l = (long)read(f, b + letti, q - letti);
			if (l <= 0)
				break;
			letti += (Uint32)l;
		}
		if (letti != q)
			break;
		memset(b + q, 0, (size_t)n * 512 - q);
		if (m443_scrivi(s, b, n))
			break;
		s += n;
		resto -= q;
		bmc_m65_443_passo(m443_fatti - resto);
	}
	if (f >= 0)
		close(f);
	if (f < 0 || resto) {
		printf("[M65] SD: %s non si copia\n", da);
		m443_libera(c);
		return 0;
	}
	return c;
}

static int m443_disco(const char *nome) {
	const char *p = strrchr(nome, '.');
	return p != NULL && (!strcasecmp(p, ".d81") || !strcasecmp(p, ".d64") || !strcasecmp(p, ".d65") || !strcasecmp(p, ".d71"));
}


static int m443_di_sistema(const Uint8 *v) {
	return !(v[11] & 0x10) &&
	       (memcmp(v + 8, "M65", 3) == 0 || memcmp(v + 8, "ROM", 3) == 0 || memcmp(v, "MEGA65  D81", 11) == 0);
}


static int m443_togli_via(m443_dir_t *d, const Uint8 *visti, int radice, int profonda) {
	unsigned short *u = malloc((M443_NOME + 14) * sizeof *u);
	Uint32 k = 0, prima, voce;
	int n, resta = 0;

	while (u != NULL && m443_dir_prossima(d, &k, &prima, &voce, u, &n)) {
		const Uint8 *v = d->b + (size_t)voce * 32;
		const Uint32 c = m443_voce_cluster(v);

		if (v[0] == '.')
			continue;

		if (v[13] != M443_MARCHIO || (visti != NULL && visti[voce]) || (radice && m443_di_sistema(v) &&
		    !(memcmp(v, "MEGA65", 6) == 0 && (v[6] == ' ' || v[6] == '~') && memcmp(v + 8, "ROM", 3) == 0 && m443_le32(v + 28) != M443_ROM_MISURA))) {
			resta = 1;
			continue;
		}
		if (v[11] & 0x10) {
			m443_dir_t e;
			int altro = 1;

			if (profonda < M443_PROFONDE + 2 && m443_dir_leggi(&e, c) == 0) {
				altro = m443_togli_via(&e, NULL, 0, profonda + 1);
				if (altro && e.sporca)
					m443_dir_scrivi(&e);
				free(e.b);
			}
			if (altro) {
				resta = 1;
				continue;
			}
		}
		m443_libera(c);
		m443_dir_togli(d, prima, voce);
		bmc_m65_443_tolti++;
	}
	free(u);
	return u == NULL ? 1 : resta;
}


static Uint32 m443_cartella_nuova(Uint32 sopra, unsigned long ora) {
	const Uint32 c = m443_alloca(1);
	m443_dir_t d;
	int r, k;

	if (c == 0)
		return 0;
	d.c = c;
	d.n = m443.per_cluster * 16;
	d.b = calloc(d.n, 32);
	if (d.b == NULL) {
		m443_libera(c);
		return 0;
	}
	for (k = 0; k < 2; k++) {
		Uint8 *v = d.b + 32 * k;
		const Uint32 q = k == 0 ? c : sopra == m443.radice ? 0 : sopra;

		memset(v, ' ', 11);
		v[0] = '.';
		if (k)
			v[1] = '.';
		v[11] = 0x10;
		m443_w16(v + 22, ora);
		m443_w16(v + 24, ora >> 16);
		m443_w16(v + 20, q >> 16);
		m443_w16(v + 26, q);
	}
	r = m443_dir_scrivi(&d);
	free(d.b);
	if (r)
		m443_libera(c);
	return r ? 0 : c;
}


static void m443_vecchia_via(m443_dir_t *d, const m443_file_t *f, const Uint8 *visti) {
	Uint32 k;

	for (k = 0; k < d->n && d->b[(size_t)k * 32] != 0; k++) {
		const Uint8 *e = d->b + (size_t)k * 32;
		if (e[0] == 0xE5 || (e[11] & 0x18) || e[13] == M443_MARCHIO || visti[k] || memcmp(e, f->corto, 11))
			continue;
		if (k && e[-32] != 0xE5 && (e[-32 + 11] & 0x3F) == 0x0F)
			continue;
		m443_libera(m443_voce_cluster(e));
		m443_dir_togli(d, k, k);
		return;
	}
}


static int m443_versa(const char *da, Uint32 c, int livello, int *spazio) {
	m443_dir_t d;
	unsigned short *u;
	char *p;
	Uint8 *visti;
	Uint32 prima;
	int i, n, r = 0;

	if (m443_elenca(da, livello))
		return 0;
	u = malloc((M443_NOME + 14) * sizeof *u);
	p = malloc(1024);
	visti = calloc(1, M443_VOCI);
	if (u == NULL || p == NULL || visti == NULL || m443_dir_leggi(&d, c)) {
		free(u);
		free(p);
		free(visti);
		m443_elenco_via(livello);
		return -1;
	}
	for (i = 0; i < m443_qui[livello].n; i++) {
		const m443_file_t *f = &m443_qui[livello].f[i];
		Uint8 *w;
		Uint32 nuovo;
		long v;

		m443_fatti += f->cartella ? 0 : f->misura;
		n = m443_utf16(f->nome, u);
		if (n < 0 || snprintf(p, 1024, "%s/%s", da, f->nome) >= 1024)
			continue;
		v = m443_dir_cerca(&d, u, n, &prima);
		w = v >= 0 ? d.b + (size_t)v * 32 : NULL;
		if (f->cartella) {
			if (w != NULL && !(w[11] & 0x10)) {
				m443_libera(m443_voce_cluster(w));
				m443_dir_togli(&d, prima, (Uint32)v);
				w = NULL;
			}
			if (w == NULL) {
				nuovo = m443_cartella_nuova(c, f->ora);
				v = nuovo ? m443_dir_metti(&d, f, u, n, nuovo, livello) : -1;
				if (v < 0) {
					m443_libera(nuovo);
					*spazio = 1;
					continue;
				}
			}
			visti[v] = 1;
			bmc_m65_443_cartelle++;
			r |= m443_versa(p, m443_voce_cluster(d.b + (size_t)v * 32), livello + 1, spazio);
			continue;
		}
		if (w != NULL && (w[11] & 0x10)) {
			m443_dir_t e;
			int altro = 1;
			if (m443_dir_leggi(&e, m443_voce_cluster(w)) == 0) {
				altro = m443_togli_via(&e, NULL, 0, livello + 1);
				if (altro && e.sporca)
					m443_dir_scrivi(&e);
				free(e.b);
			}
			if (altro) {
				visti[v] = 1;
				bmc_m65_443_saltati++;
				continue;
			}
			m443_libera(m443_voce_cluster(w));
			m443_dir_togli(&d, prima, (Uint32)v);
			w = NULL;
		}
		if (w != NULL) {
			if (f->altrove == NULL && m443_le32(w + 28) == (Uint32)f->misura &&
			    (m443_disco(f->nome) || (m443_le16(w + 22) | m443_le16(w + 24) << 16) == (Uint32)f->ora)) {
				if (w[13] != M443_MARCHIO) {
					w[13] = M443_MARCHIO;
					d.sporca = 1;
				}
				visti[v] = 1;
				bmc_m65_443_uguali++;
				continue;
			}
			m443_libera(m443_voce_cluster(w));
			m443_dir_togli(&d, prima, (Uint32)v);
		} else if (!f->basta && livello == 0)
			m443_vecchia_via(&d, f, visti);
		nuovo = m443_copia(f->altrove != NULL ? f->altrove : p, (Uint32)f->misura);
		v = nuovo ? m443_dir_metti(&d, f, u, n, nuovo, livello) : -1;
		if (v < 0) {
			m443_libera(nuovo);
			*spazio = 1;
			bmc_m65_443_saltati++;
			continue;
		}
		visti[v] = 1;
		bmc_m65_443_portati++;
	}
	m443_togli_via(&d, visti, livello == 0, livello);
	if (d.sporca && m443_dir_scrivi(&d))
		r = -1;
	free(d.b);
	free(visti);
	free(u);
	free(p);
	m443_elenco_via(livello);
	return r;
}


int bmc_m65_443_versa(const char *da) {
	int spazio = 0, r;

	bmc_m65_443_portati = bmc_m65_443_uguali = bmc_m65_443_cartelle = bmc_m65_443_tolti = bmc_m65_443_saltati = 0;
	m443_fatti = 0;
	r = m443_apri();
	if (r == 0) {
		r = m443_versa(da, m443.radice, 0, &spazio);
		if (m443_salva_fat())
			r = -5;
		m443_lascia();
	}

	mfat_init(sdcard_read_block, sdcard_write_block, sdcard_get_size());
	{
		const int parte = mfat_init_mbr();
		if (parte >= 0 && mfat_use_part(parte) == 0) {

			mfat_stream_t s;
			Uint8 b;

			mfat_open_stream(&s, mfat_partitions[parte].root_dir_cluster + 1);
			mfat_read_stream(&s, &b, 1);
			mfat_open_rootdir(&s);
			mfat_read_stream(&s, &b, 1);
		}
	}
	printf("[M65] SD: l'albero di %s: file portati %lu, gia' uguali %lu, cartelle %lu, tolti %lu, saltati %lu%s (%d)\n", da, bmc_m65_443_portati,
	       bmc_m65_443_uguali, bmc_m65_443_cartelle, bmc_m65_443_tolti, bmc_m65_443_saltati, spazio ? "; NON CI STA TUTTO" : "", r);
	return r ? r : spazio;
}

static int m443_trova(Uint32 c, Uint32 cerca, char *dove, size_t max, Uint32 *misura, int livello) {
	unsigned short *u = malloc((M443_NOME + 14) * sizeof *u);
	m443_dir_t d;
	Uint32 k = 0, prima, voce;
	int n, r = 0;

	if (u == NULL || m443_dir_leggi(&d, c)) {
		free(u);
		return 0;
	}
	while (!r && m443_dir_prossima(&d, &k, &prima, &voce, u, &n)) {
		const Uint8 *v = d.b + (size_t)voce * 32;
		const Uint32 e = m443_voce_cluster(v);
		const size_t l = strlen(dove);

		if (v[0] == '.' || e < 2 || e >= m443.cluster || l + 8 > max || (!(v[11] & 0x10) && e != cerca))
			continue;
		dove[l] = '/';
		m443_utf8(u, n, dove + l + 1, max - l - 1);
		if (v[11] & 0x10)
			r = livello <= M443_PROFONDE ? m443_trova(e, cerca, dove, max, misura, livello + 1) : 0;
		else {
			*misura = m443_le32(v + 28);
			r = 1;
		}
		if (!r)
			dove[l] = 0;
	}
	free(d.b);
	free(u);
	return r;
}


int bmc_m65_443_dal_settore(Uint32 settore, char *dove, size_t max, Uint32 *misura) {
	int r = 0;

	dove[0] = 0;
	*misura = 0;
	if (m443_apri() == 0) {
		if (settore >= m443.dati && (settore - m443.dati) % m443.per_cluster == 0)
			r = m443_trova(m443.radice, (settore - m443.dati) / m443.per_cluster + 2, dove, max, misura, 0);
		m443_lascia();
	}
	return r;
}
