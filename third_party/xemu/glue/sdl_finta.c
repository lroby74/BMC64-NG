











#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <SDL.h>
#include "audio65.h"

extern unsigned long circle_get_ticks(void) __attribute__((weak));
extern void circle_yield(void) __attribute__((weak));
void bmc_m65_fotogramma(const Uint32 *pixels, int pitch, int w, int h) __attribute__((weak));

void bmc_m65_messaggio(const char *titolo, const char *testo) __attribute__((weak));

#define M65_CARTELLA "/MEGA65/"

static unsigned long ora_us(void) {
	if (circle_get_ticks)
		return circle_get_ticks();
	static unsigned long finto = 0;
	return finto += 1000;
}

struct SDL_Window { int w, h; };
struct SDL_Renderer { int lw, lh; };
struct SDL_Texture { Uint32 *pixels; int w, h, pitch; Uint32 format; Uint8 alpha; SDL_BlendMode blend; };

static struct SDL_Window la_finestra = { 800, 600 };
static struct SDL_Renderer il_disegnatore = { 0, 0 };
static struct SDL_Texture *texture_schermo = NULL;
static struct SDL_Texture *texture_sopra = NULL;
static SDL_PixelFormat il_formato;





static Uint32 sdl_accesi = 0;
int SDL_Init(Uint32 flags) { sdl_accesi |= flags; return 0; }
Uint32 SDL_WasInit(Uint32 flags) { return flags ? (sdl_accesi & flags) : sdl_accesi; }
void SDL_Quit(void) { sdl_accesi = 0; }
const char *SDL_GetError(void) { return "SDL finta di BMC64-NG"; }
void SDL_free(void *mem) { free(mem); }
void *SDL_memset(void *dst, int c, size_t len) { return memset(dst, c, len); }
SDL_bool SDL_SetHint(const char *name, const char *value) { (void)name; (void)value; return SDL_TRUE; }
SDL_bool SDL_SetHintWithPriority(const char *name, const char *value, SDL_HintPriority priority) { (void)name; (void)value; (void)priority; return SDL_TRUE; }
SDL_threadID SDL_ThreadID(void) { return 1; }


Uint64 SDL_GetPerformanceCounter(void) { return (Uint64)ora_us(); }
Uint64 SDL_GetPerformanceFrequency(void) { return 1000000ULL; }
Uint32 SDL_GetTicks(void) { return (Uint32)(ora_us() / 1000UL); }

unsigned long bmc_m65_ritardo_us = 0;
void SDL_Delay(Uint32 ms) {
	const unsigned long inizio = ora_us();
	const unsigned long fine = inizio + (unsigned long)ms * 1000UL;
	while ((long)(fine - ora_us()) > 0) {
		if (circle_yield)
			circle_yield();
	}
	bmc_m65_ritardo_us += ora_us() - inizio;
}


void SDL_GetVersion(SDL_version *ver) { ver->major = 2; ver->minor = 30; ver->patch = 10; }
const char *SDL_GetRevision(void) { return "sdl-finta-bmc64ng"; }
const char *SDL_GetPlatform(void) { return "BMC64-NG"; }
int SDL_GetCPUCount(void) { return 4; }
int SDL_GetCPUCacheLineSize(void) { return 64; }
int SDL_GetSystemRAM(void) { return 4096; }
SDL_bool SDL_Has3DNow(void) { return SDL_FALSE; }
SDL_bool SDL_HasAVX(void) { return SDL_FALSE; }
SDL_bool SDL_HasAVX2(void) { return SDL_FALSE; }
SDL_bool SDL_HasAltiVec(void) { return SDL_FALSE; }
SDL_bool SDL_HasMMX(void) { return SDL_FALSE; }
SDL_bool SDL_HasRDTSC(void) { return SDL_FALSE; }
SDL_bool SDL_HasSSE(void) { return SDL_FALSE; }
SDL_bool SDL_HasSSE2(void) { return SDL_FALSE; }
SDL_bool SDL_HasSSE3(void) { return SDL_FALSE; }
SDL_bool SDL_HasSSE41(void) { return SDL_FALSE; }
SDL_bool SDL_HasSSE42(void) { return SDL_FALSE; }
const char *SDL_GetCurrentVideoDriver(void) { return "bmc64ng"; }
const char *SDL_GetCurrentAudioDriver(void) { return "bmc64ng"; }
char *SDL_GetPrefPath(const char *org, const char *app) { (void)org; (void)app; return strdup(M65_CARTELLA); }
char *SDL_GetBasePath(void) { return strdup(M65_CARTELLA); }


int SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *message, SDL_Window *window) {
	(void)flags; (void)window;
	if (bmc_m65_messaggio)
		bmc_m65_messaggio(title, message);
	else
		printf("[M65] %s: %s\n", title ? title : "", message ? message : "");
	return 0;
}
int SDL_ShowMessageBox(const SDL_MessageBoxData *data, int *buttonid) {
	int scelto = -1;
	if (bmc_m65_messaggio)
		bmc_m65_messaggio(data->title, data->message);
	else
		printf("[M65] %s: %s\n", data->title ? data->title : "", data->message ? data->message : "");
	for (int i = 0; i < data->numbuttons; i++)
		if (data->buttons[i].flags & SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT)
			scelto = data->buttons[i].buttonid;
	if (scelto < 0 && data->numbuttons > 0)
		scelto = data->buttons[0].buttonid;
	if (buttonid)
		*buttonid = scelto;
	printf("[M65]   risposta di serie: %d\n", scelto);
	return 0;
}


SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags) {
	(void)title; (void)x; (void)y; (void)flags;
	la_finestra.w = w; la_finestra.h = h;
	return &la_finestra;
}
void SDL_DestroyWindow(SDL_Window *window) { (void)window; }
void SDL_SetWindowTitle(SDL_Window *window, const char *title) { (void)window; (void)title; }
void SDL_SetWindowSize(SDL_Window *window, int w, int h) { window->w = w; window->h = h; }
void SDL_SetWindowIcon(SDL_Window *window, SDL_Surface *icon) { (void)window; (void)icon; }
void SDL_SetWindowGrab(SDL_Window *window, SDL_bool grabbed) { (void)window; (void)grabbed; }
int SDL_SetWindowFullscreen(SDL_Window *window, Uint32 flags) { (void)window; (void)flags; return 0; }
void SDL_GetWindowSize(SDL_Window *window, int *w, int *h) { if (w) *w = window->w; if (h) *h = window->h; }
void SDL_GetWindowPosition(SDL_Window *window, int *x, int *y) { (void)window; if (x) *x = 0; if (y) *y = 0; }
Uint32 SDL_GetWindowID(SDL_Window *window) { (void)window; return 1; }
Uint32 SDL_GetWindowPixelFormat(SDL_Window *window) { (void)window; return SDL_PIXELFORMAT_ARGB8888; }
void SDL_RaiseWindow(SDL_Window *window) { (void)window; }
int SDL_GetDisplayBounds(int displayIndex, SDL_Rect *rect) {
	(void)displayIndex;
	rect->x = 0; rect->y = 0; rect->w = 1920; rect->h = 1080;
	return 0;
}
int SDL_SetRelativeMouseMode(SDL_bool enabled) { (void)enabled; return 0; }
SDL_Surface *SDL_CreateRGBSurfaceFrom(void *pixels, int width, int height, int depth, int pitch, Uint32 Rmask, Uint32 Gmask, Uint32 Bmask, Uint32 Amask) {
	(void)pixels; (void)width; (void)height; (void)depth; (void)pitch; (void)Rmask; (void)Gmask; (void)Bmask; (void)Amask;
	return NULL;
}
void SDL_FreeSurface(SDL_Surface *surface) { (void)surface; }















#ifndef M65_464
#define M65_464 1
#endif
extern int videostd_frametime;
int bmc_m65_tasto_scrive(int scancode);
#define RIP_PRIMA_US 255000ULL
#define RIP_POI_US 36000ULL
static Uint64 rip_tempo_us = 0;
static int rip_sc = -1;
static Uint64 rip_quando = 0;
static int rip_rimanda = 0;
static unsigned char rip_giu[256];

static void rip_tasto(int sc, int premuto) {
	if (!M65_464)
		return;
	if (sc >= 0 && sc < 256)
		rip_giu[sc] = premuto ? 1 : 0;
	if (!premuto) {
		if (sc == rip_sc)
			rip_sc = -1;
	} else if (bmc_m65_tasto_scrive(sc)) {
		rip_sc = sc;
		rip_quando = rip_tempo_us + RIP_PRIMA_US;
		rip_rimanda = 0;
	} else if (rip_sc >= 0) {
		rip_rimanda = 1;
	}
}

static void rip_giro(void) {
	SDL_Event e;
	if (rip_sc < 0 || rip_tempo_us < rip_quando)
		return;
	if (rip_rimanda && rip_sc == SDL_SCANCODE_TAB && rip_giu[SDL_SCANCODE_LCTRL]) {
		rip_sc = -1;
		return;
	}
	memset(&e, 0, sizeof e);
	e.type = SDL_KEYDOWN;
	e.key.type = SDL_KEYDOWN;
	e.key.timestamp = SDL_GetTicks();
	e.key.windowID = 0;
	e.key.state = SDL_PRESSED;
	e.key.repeat = rip_rimanda ? 0 : 1;
	e.key.keysym.scancode = (SDL_Scancode)rip_sc;
	if (SDL_PushEvent(&e))
		rip_rimanda = 0;
	rip_quando += RIP_POI_US;
	if (rip_quando <= rip_tempo_us)
		rip_quando = rip_tempo_us + RIP_POI_US;
}


static void riempi_info(SDL_RendererInfo *info) {
	memset(info, 0, sizeof(*info));
	info->name = "bmc64ng";
	info->flags = SDL_RENDERER_ACCELERATED;
	info->num_texture_formats = 1;
	info->texture_formats[0] = SDL_PIXELFORMAT_ARGB8888;
	info->max_texture_width = 4096;
	info->max_texture_height = 4096;
}
SDL_Renderer *SDL_CreateRenderer(SDL_Window *window, int index, Uint32 flags) { (void)window; (void)index; (void)flags; return &il_disegnatore; }
int SDL_GetRendererInfo(SDL_Renderer *renderer, SDL_RendererInfo *info) { (void)renderer; riempi_info(info); return 0; }
int SDL_GetNumRenderDrivers(void) { return 1; }
int SDL_GetRenderDriverInfo(int index, SDL_RendererInfo *info) { (void)index; riempi_info(info); return 0; }
int SDL_RenderSetLogicalSize(SDL_Renderer *renderer, int w, int h) { renderer->lw = w; renderer->lh = h; return 0; }
int SDL_SetRenderDrawColor(SDL_Renderer *renderer, Uint8 r, Uint8 g, Uint8 b, Uint8 a) { (void)renderer; (void)r; (void)g; (void)b; (void)a; return 0; }
int SDL_RenderClear(SDL_Renderer *renderer) { (void)renderer; return 0; }
int SDL_RenderCopy(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *srcrect, const SDL_Rect *dstrect) {
	(void)renderer; (void)srcrect; (void)dstrect;
	if (texture && (!texture_schermo || texture->w * texture->h >= texture_schermo->w * texture_schermo->h))
		texture_schermo = texture;
	else if (texture)
		texture_sopra = texture;
	return 0;
}
void SDL_RenderPresent(SDL_Renderer *renderer) {
	(void)renderer;
	rip_tempo_us += (Uint64)(videostd_frametime > 0 ? videostd_frametime : 20000);
	if (texture_schermo && bmc_m65_fotogramma)
		bmc_m65_fotogramma(texture_schermo->pixels, texture_schermo->pitch, texture_schermo->w, texture_schermo->h);
	texture_sopra = NULL;
}


const Uint32 *bmc_m65_sopra(int *w, int *h, int *alpha) {
	if (texture_sopra == NULL)
		return NULL;
	*w = texture_sopra->w;
	*h = texture_sopra->h;
	*alpha = texture_sopra->blend == SDL_BLENDMODE_BLEND ? texture_sopra->alpha : 255;
	return texture_sopra->pixels;
}
SDL_Texture *SDL_CreateTexture(SDL_Renderer *renderer, Uint32 format, int access, int w, int h) {
	(void)renderer; (void)access;
	struct SDL_Texture *t = calloc(1, sizeof(*t));
	if (!t)
		return NULL;
	t->pixels = calloc((size_t)w * (size_t)h, 4);
	if (!t->pixels) {
		free(t);
		return NULL;
	}
	t->w = w; t->h = h; t->pitch = w * 4; t->format = format;
	t->alpha = 255; t->blend = SDL_BLENDMODE_NONE;
	printf("[M65] texture %dx%d (formato %s)\n", w, h, SDL_GetPixelFormatName(format));
	if (!texture_schermo || w * h > texture_schermo->w * texture_schermo->h)
		texture_schermo = t;
	return t;
}
int SDL_LockTexture(SDL_Texture *texture, const SDL_Rect *rect, void **pixels, int *pitch) {
	int x = rect ? rect->x : 0, y = rect ? rect->y : 0;
	*pixels = (Uint8 *)texture->pixels + y * texture->pitch + x * 4;
	*pitch = texture->pitch;
	return 0;
}
void SDL_UnlockTexture(SDL_Texture *texture) { (void)texture; }
int SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch) {
	const int x = rect ? rect->x : 0, y = rect ? rect->y : 0;
	const int w = rect ? rect->w : texture->w, h = rect ? rect->h : texture->h;
	for (int r = 0; r < h; r++)
		memcpy((Uint8 *)texture->pixels + (y + r) * texture->pitch + x * 4, (const Uint8 *)pixels + r * pitch, (size_t)w * 4);
	return 0;
}
void SDL_DestroyTexture(SDL_Texture *texture) {
	if (!texture)
		return;
	if (texture == texture_schermo)
		texture_schermo = NULL;
	if (texture == texture_sopra)
		texture_sopra = NULL;
	free(texture->pixels);
	free(texture);
}

int SDL_SetTextureBlendMode(SDL_Texture *texture, SDL_BlendMode blendMode) { if (texture) texture->blend = blendMode; return 0; }
int SDL_SetTextureAlphaMod(SDL_Texture *texture, Uint8 alpha) { if (texture) texture->alpha = alpha; return 0; }
SDL_PixelFormat *SDL_AllocFormat(Uint32 pixel_format) {
	memset(&il_formato, 0, sizeof il_formato);
	il_formato.format = pixel_format;
	il_formato.BitsPerPixel = 32; il_formato.BytesPerPixel = 4;
	il_formato.Amask = 0xFF000000U; il_formato.Rmask = 0x00FF0000U; il_formato.Gmask = 0x0000FF00U; il_formato.Bmask = 0x000000FFU;
	il_formato.Ashift = 24; il_formato.Rshift = 16; il_formato.Gshift = 8; il_formato.Bshift = 0;
	il_formato.refcount = 1;
	return &il_formato;
}
Uint32 SDL_MapRGBA(const SDL_PixelFormat *format, Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
	(void)format;
	return ((Uint32)a << 24) | ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)b;
}
const char *SDL_GetPixelFormatName(Uint32 format) {
	return format == SDL_PIXELFORMAT_ARGB8888 ? "SDL_PIXELFORMAT_ARGB8888" : "SDL_PIXELFORMAT_UNKNOWN";
}





#define CODA_EVENTI 32
static SDL_Event coda_eventi[CODA_EVENTI];
static int coda_testa = 0, coda_fondo = 0;
int SDL_PushEvent(SDL_Event *event) {
	const int dopo = (coda_fondo + 1) % CODA_EVENTI;
	if (!event || dopo == coda_testa)
		return 0;
	coda_eventi[coda_fondo] = *event;
	coda_fondo = dopo;
	return 1;
}
void bmc_m65_prima_degli_eventi(void) __attribute__((weak));
int SDL_PollEvent(SDL_Event *event) {


	if (bmc_m65_prima_degli_eventi)
		bmc_m65_prima_degli_eventi();
	rip_giro();
	if (coda_testa == coda_fondo)
		return 0;
	if (!event)
		return 1;
	*event = coda_eventi[coda_testa];
	coda_testa = (coda_testa + 1) % CODA_EVENTI;
	return 1;
}
void SDL_PumpEvents(void) { }
void SDL_FlushEvent(Uint32 type) {

	SDL_Event resto[CODA_EVENTI];
	int n = 0;
	while (coda_testa != coda_fondo) {
		if (coda_eventi[coda_testa].type != type)
			resto[n++] = coda_eventi[coda_testa];
		coda_testa = (coda_testa + 1) % CODA_EVENTI;
	}
	coda_testa = coda_fondo = 0;
	for (int i = 0; i < n; i++)
		SDL_PushEvent(&resto[i]);
}

void bmc_m65_tasto(int scancode, int premuto) {
	SDL_Event e;
	memset(&e, 0, sizeof e);
	e.type = premuto ? SDL_KEYDOWN : SDL_KEYUP;
	e.key.type = e.type;
	e.key.timestamp = SDL_GetTicks();
	e.key.windowID = 0;
	e.key.state = premuto ? SDL_PRESSED : SDL_RELEASED;
	e.key.repeat = 0;
	e.key.keysym.scancode = (SDL_Scancode)scancode;
	SDL_PushEvent(&e);
	rip_tasto(scancode, premuto);
}
const char *SDL_GetScancodeName(SDL_Scancode scancode) { (void)scancode; return ""; }

SDL_Scancode SDL_GetScancodeFromName(const char *name) {
	if (name != NULL && strcmp(name, "ScrollLock") == 0)
		return SDL_SCANCODE_SCROLLLOCK;
	if (name != NULL && strcmp(name, "F15") == 0)
		return SDL_SCANCODE_F15;
	if (name != NULL && strcmp(name, "F16") == 0)
		return SDL_SCANCODE_F16;
	return SDL_SCANCODE_UNKNOWN;
}
SDL_Joystick *SDL_JoystickOpen(int device_index) { (void)device_index; return NULL; }
const char *SDL_JoystickName(SDL_Joystick *joystick) { (void)joystick; return NULL; }
void SDL_JoystickClose(SDL_Joystick *joystick) { (void)joystick; }
int SDL_JoystickEventState(int state) { (void)state; return 0; }
int SDL_GameControllerEventState(int state) { (void)state; return 0; }






















extern int circle_sound_write(int16_t *pbuf, size_t nr) __attribute__((weak));
extern void bmc_m65_drive_suono_mescola(int16_t *buf, int quadri);
extern int circle_sound_bufferspace(void) __attribute__((weak));
extern volatile unsigned long bmc_giri[4] __attribute__((weak));
#define M65_AUDIO_ID    2
#define M65_AUDIO_HZ    44100
#define M65_AUDIO_CODA  4096
#define M65_ANELLO_Q    8192
static SDL_AudioCallback m65_audio_cb = NULL;
static void *m65_audio_ud = NULL;
static int m65_audio_aperto = 0;
static int m65_audio_pausa = 1;
static Sint16 m65_anello[2 * M65_ANELLO_Q];
static unsigned m65_testa = 0;
static unsigned m65_coda = 0;
static int m65_core2_pronto = 0;
static int m65_core2_attivo = 0;
static int m65_core2_dentro = 0;
static unsigned long m65_audio_ultimo = 0;
static Uint32 m65_audio_tempo = 0;
static double m65_veri = 0, m65_emulati = 0;
static double m65_scarto = 0;
unsigned long bmc_m65_audio_resi = 0;
unsigned long bmc_m65_audio_us = 0;
unsigned long bmc_m65_audio_us2 = 0;
unsigned long bmc_m65_uscita_us = 0;
unsigned long bmc_m65_audio_vuoti = 0;
int bmc_m65_audio_picco = 0;
int bmc_m65_audio_coda = 0;
int bmc_m65_audio_passo = 1000;
int bmc_m65_suono_core1 = 0;


void audio65_sound_due(void) { __asm__ volatile("sev" ::: "memory"); }


static int m65_rendi_pezzo(void) {
	const unsigned t = m65_testa;
	Sint16 *b = m65_anello + 2 * (t % M65_ANELLO_Q);
	int i, p = bmc_m65_audio_picco;
	if (M65_ANELLO_Q - (t - __atomic_load_n(&m65_coda, __ATOMIC_ACQUIRE)) < AUDIO_PIECE_SAMPLES || audio65_get_due_samples() < AUDIO_PIECE_SAMPLES)
		return 0;
	m65_audio_cb(m65_audio_ud, (Uint8 *)b, AUDIO_PIECE_SAMPLES * 4);
	for (i = 0; i < 2 * AUDIO_PIECE_SAMPLES; i++) {
		const int v = b[i] < 0 ? -b[i] : b[i];
		if (v > p)
			p = v;
	}
	bmc_m65_audio_picco = p;
	__atomic_store_n(&m65_testa, t + AUDIO_PIECE_SAMPLES, __ATOMIC_RELEASE);
	return 1;
}

void bmc_m65_audio_lavoratore(void) {
	__atomic_store_n(&m65_core2_pronto, 1, __ATOMIC_RELEASE);
	for (;;) {
		int fatto = 0;
		{



			void bmc_m65_357_lavoro(void);
			bmc_m65_357_lavoro();
		}
		if (__atomic_load_n(&m65_core2_attivo, __ATOMIC_ACQUIRE)) {
			__atomic_store_n(&m65_core2_dentro, 1, __ATOMIC_SEQ_CST);
			if (__atomic_load_n(&m65_core2_attivo, __ATOMIC_SEQ_CST) && m65_audio_cb != NULL) {
				const unsigned long t0 = circle_get_ticks ? circle_get_ticks() : 0;
				fatto = m65_rendi_pezzo();
				if (fatto && circle_get_ticks)
					bmc_m65_audio_us2 += circle_get_ticks() - t0;
			}
			__atomic_store_n(&m65_core2_dentro, 0, __ATOMIC_RELEASE);
		}
		if (!fatto)
			__asm__ volatile("wfe" ::: "memory");
		else if (bmc_giri)
			bmc_giri[2]++;
	}
}

static void m65_core2_metti(int attivo) {
	if (__atomic_load_n(&m65_core2_attivo, __ATOMIC_RELAXED) != attivo) {
		__atomic_store_n(&m65_core2_attivo, attivo, __ATOMIC_SEQ_CST);
		__asm__ volatile("sev" ::: "memory");
	}
}

SDL_AudioDeviceID SDL_OpenAudioDevice(const char *device, int iscapture, const SDL_AudioSpec *desired, SDL_AudioSpec *obtained, int allowed_changes) {
	(void)device; (void)allowed_changes;
	if (iscapture || desired == NULL || desired->callback == NULL || desired->format != AUDIO_S16SYS ||
	    desired->channels != 2 || desired->freq != M65_AUDIO_HZ)
		return 0;
	if (obtained) {
		*obtained = *desired;
		obtained->size = (Uint32)desired->samples * 4;
		obtained->silence = 0;
	}
	m65_audio_cb = desired->callback;
	m65_audio_ud = desired->userdata;
	m65_audio_aperto = 1;
	m65_audio_pausa = 1;
	m65_audio_ultimo = 0;
	return M65_AUDIO_ID;
}
void SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on) { if (dev == M65_AUDIO_ID) m65_audio_pausa = pause_on ? 1 : 0; }
void SDL_CloseAudioDevice(SDL_AudioDeviceID dev) {
	if (dev == M65_AUDIO_ID) {


		m65_core2_metti(0);
		while (__atomic_load_n(&m65_core2_dentro, __ATOMIC_SEQ_CST))
			__asm__ volatile("yield");
		m65_audio_aperto = 0;
		m65_audio_cb = NULL;
		__atomic_store_n(&m65_coda, __atomic_load_n(&m65_testa, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);
	}
}
int SDL_GetNumAudioDevices(int iscapture) { return iscapture ? 0 : 1; }
const char *SDL_GetAudioDeviceName(int index, int iscapture) { return (index == 0 && !iscapture) ? "BMC64-NG" : NULL; }








#define M65_RIC_N    64
#define M65_RIC_FASI 256
typedef float m65_v4 __attribute__((vector_size(16), aligned(4)));
static int m65_uscita_hz = M65_AUDIO_HZ;
static float m65_ric_tab[(M65_RIC_FASI + 1) * M65_RIC_N];
static float m65_ric_s[2][2 * M65_RIC_N];
static int m65_ric_da = 0;
static unsigned m65_ric_resto = 0;

static double m65_ric_bessel(double x) {
	double s = 1.0, t = 1.0;
	int k;
	for (k = 1; k < 40; k++) {
		t *= (x / (2.0 * k)) * (x / (2.0 * k));
		s += t;
	}
	return s;
}

static void m65_ric_prepara(int hz) {
	const double pi = 3.14159265358979323846, beta = 8.0;
	const double taglio = 0.96 * (hz < M65_AUDIO_HZ ? (double)hz / M65_AUDIO_HZ : 1.0);
	int f, i;
	for (f = 0; f <= M65_RIC_FASI; f++) {
		float *t = m65_ric_tab + f * M65_RIC_N;
		double somma = 0.0;
		for (i = 0; i < M65_RIC_N; i++) {
			const double x = (double)(i - (M65_RIC_N / 2 - 1)) - (double)f / M65_RIC_FASI;
			const double w = 1.0 - (x / (M65_RIC_N / 2)) * (x / (M65_RIC_N / 2));
			const double s = x > -1e-9 && x < 1e-9 ? 1.0 : sin(pi * taglio * x) / (pi * taglio * x);
			t[i] = (float)(s * m65_ric_bessel(beta * sqrt(w > 0.0 ? w : 0.0)));
			somma += t[i];
		}
		for (i = 0; i < M65_RIC_N; i++)
			t[i] = (float)(t[i] / somma);
	}
}


int bmc_m65_uscita_frequenza(int hz) {
	if (hz < 8000 || hz > 192000)
		return -1;
	if (hz != m65_uscita_hz) {
		if (hz != M65_AUDIO_HZ)
			m65_ric_prepara(hz);
		memset(m65_ric_s, 0, sizeof m65_ric_s);
		m65_ric_da = 0;
		m65_ric_resto = 0;
		m65_uscita_hz = hz;
	}
	return 0;
}

static inline Sint16 m65_ric_somma(const m65_v4 a, const m65_v4 b, const m65_v4 c, const m65_v4 d) {
	const m65_v4 t = (a + b) + (c + d);
	const float v = (t[0] + t[1]) + (t[2] + t[3]);
	return v >= 32767.0f ? 32767 : v <= -32768.0f ? -32768 : (Sint16)(v < 0.0f ? v - 0.5f : v + 0.5f);
}


static void m65_ricampiona(const Sint16 *b, int n) {
	static Sint16 u[2 * 512];
	int q = 0;
	while (n-- > 0) {
		m65_ric_s[0][m65_ric_da] = m65_ric_s[0][m65_ric_da + M65_RIC_N] = (float)b[0];
		m65_ric_s[1][m65_ric_da] = m65_ric_s[1][m65_ric_da + M65_RIC_N] = (float)b[1];
		b += 2;
		m65_ric_da = (m65_ric_da + 1) % M65_RIC_N;
		while (m65_ric_resto < (unsigned)m65_uscita_hz) {
			const float dove = (float)((double)m65_ric_resto * M65_RIC_FASI / m65_uscita_hz);
			const int f = (int)dove < M65_RIC_FASI ? (int)dove : M65_RIC_FASI - 1;
			const float r = dove - (float)f;
			const m65_v4 rr = { r, r, r, r };
			const float *t = m65_ric_tab + f * M65_RIC_N, *s = m65_ric_s[0] + m65_ric_da, *d = m65_ric_s[1] + m65_ric_da;
			m65_v4 s0 = { 0 }, s1 = { 0 }, s2 = { 0 }, s3 = { 0 }, d0 = { 0 }, d1 = { 0 }, d2 = { 0 }, d3 = { 0 };
			int i;
#define M65_RIC_QUATTRO(k, a, b) do { \
				const m65_v4 c = *(const m65_v4 *)(t + i + (k)); \
				const m65_v4 h = c + (*(const m65_v4 *)(t + i + (k) + M65_RIC_N) - c) * rr; \
				a += h * *(const m65_v4 *)(s + i + (k)); \
				b += h * *(const m65_v4 *)(d + i + (k)); \
			} while (0)
			for (i = 0; i < M65_RIC_N; i += 16) {
				M65_RIC_QUATTRO(0, s0, d0);
				M65_RIC_QUATTRO(4, s1, d1);
				M65_RIC_QUATTRO(8, s2, d2);
				M65_RIC_QUATTRO(12, s3, d3);
			}
#undef M65_RIC_QUATTRO
			u[2 * q] = m65_ric_somma(s0, s1, s2, s3);
			u[2 * q + 1] = m65_ric_somma(d0, d1, d2, d3);
			if (++q == 512) {
				circle_sound_write(u, 2 * 512);
				q = 0;
			}
			m65_ric_resto += M65_AUDIO_HZ;
		}
		m65_ric_resto -= (unsigned)m65_uscita_hz;
	}
	if (q)
		circle_sound_write(u, (size_t)q * 2);
}


static void m65_uscita(int n, int silenzio) {
	while (n > 0) {
		static Sint16 zeri[2 * 256];
		const unsigned c = m65_coda;
		const unsigned dove = c % M65_ANELLO_Q;
		int q = n;
		Sint16 *b = m65_anello + 2 * dove;
		if (silenzio) {
			if (q > 256)
				q = 256;
			b = zeri;
		} else if (q > (int)(M65_ANELLO_Q - dove)) {
			q = (int)(M65_ANELLO_Q - dove);
		}
		if (!silenzio)
			bmc_m65_drive_suono_mescola(b, q);
		if (circle_sound_write) {
			const unsigned long u0 = circle_get_ticks();
			if (m65_uscita_hz == M65_AUDIO_HZ)
				circle_sound_write(b, (size_t)q * 2);
			else
				m65_ricampiona(b, q);
			bmc_m65_uscita_us += circle_get_ticks() - u0;
		}
		if (!silenzio) {
			__atomic_store_n(&m65_coda, c + (unsigned)q, __ATOMIC_RELEASE);
			bmc_m65_audio_resi += (unsigned long)q;
		}
		n -= q;
	}
}

void bmc_m65_suono(int warp) {
	const int core2 = __atomic_load_n(&m65_core2_pronto, __ATOMIC_ACQUIRE) && !bmc_m65_suono_core1;
	unsigned long ora;
	int liberi, usati, pronti, voluti, primo, fermo, tutta = M65_AUDIO_CODA;
	if (!m65_audio_aperto || m65_audio_cb == NULL || m65_audio_pausa || !circle_get_ticks) {
		m65_core2_metti(0);
		m65_audio_ultimo = 0;
		return;
	}
	if (warp) {
		m65_core2_metti(0);
		__atomic_store_n(&m65_coda, __atomic_load_n(&m65_testa, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);
		m65_audio_ultimo = 0;
		return;
	}
	ora = circle_get_ticks();
	primo = m65_audio_ultimo == 0 || ora <= m65_audio_ultimo;
	fermo = primo || ora - m65_audio_ultimo >= 250000UL;
	m65_core2_metti(core2);
	if (!core2) {
		while (m65_rendi_pezzo())
			;
		bmc_m65_audio_us += circle_get_ticks() - ora;
	}

	{
		const Uint32 tempo = audio65_get_time();
		if (!fermo) {
			const double veri = (double)(ora - m65_audio_ultimo) * ((double)M65_AUDIO_HZ / 1000000.0);
			const double emulati = (double)(Uint32)(tempo - m65_audio_tempo) / 256.0;
			m65_veri += (veri - m65_veri) / 16.0;
			m65_emulati += (emulati - m65_emulati) / 16.0;
		} else if (primo || m65_veri < 1.0) {
			m65_veri = m65_emulati = (double)M65_AUDIO_HZ / 50.0;
			m65_scarto = 0;
		}
		m65_audio_tempo = tempo;
		m65_audio_ultimo = ora ? ora : 1;
	}

	liberi = circle_sound_bufferspace ? circle_sound_bufferspace() : M65_AUDIO_CODA;
	if (m65_uscita_hz != M65_AUDIO_HZ) {
		liberi = (int)((long long)liberi * M65_AUDIO_HZ / m65_uscita_hz);
		tutta = (int)((long long)M65_AUDIO_CODA * M65_AUDIO_HZ / m65_uscita_hz);
	}
	usati = liberi >= tutta ? 0 : tutta - liberi;
	pronti = (int)(__atomic_load_n(&m65_testa, __ATOMIC_ACQUIRE) - m65_coda);
	voluti = (int)(2.0 * m65_veri) + 2 * AUDIO_PIECE_SAMPLES;
	if (voluti < 1536)
		voluti = 1536;
	else if (voluti > 3400)
		voluti = 3400;
	if (usati == 0) {
		if (!fermo)
			bmc_m65_audio_vuoti++;
		if (pronti < voluti)
			m65_uscita((voluti - pronti) / 2, 1);
		usati = (voluti - pronti) / 2;
		if (usati < 0)
			usati = 0;
		liberi = tutta - usati;
	}
	if (usati + pronti > 2 * voluti + 2048) {
		const int via = usati + pronti - voluti < pronti ? usati + pronti - voluti : pronti;
		__atomic_store_n(&m65_coda, m65_coda + (unsigned)via, __ATOMIC_RELEASE);
		pronti -= via;
	}

	{
		const double x = (double)(usati + pronti - voluti) / (double)voluti;
		double c = 1.0;
		m65_scarto += (x - m65_scarto) / 8.0;
		c += 0.03 * m65_scarto;
		if (x < -0.35)
			c += x + 0.35;
		else if (x > 0.5)
			c += (x - 0.5) * 0.5;
		c *= m65_veri >= 1.0 ? m65_emulati / m65_veri : 1.0;
		audio65_set_pace(c);
		bmc_m65_audio_coda = usati + pronti;
		bmc_m65_audio_passo = (int)(c * 1000.0 + 0.5);
	}
	m65_uscita(pronti < liberi - AUDIO_PIECE_SAMPLES ? pronti : liberi - AUDIO_PIECE_SAMPLES, 0);
	if (core2)
		__asm__ volatile("sev" ::: "memory");
}






unsigned long bmc_m65_lucchetto_us[4];
unsigned long bmc_m65_lucchetto_volte[4];
void SDL_AtomicLock(SDL_SpinLock *lock) {
	unsigned long core, t0;
	if (!__atomic_exchange_n(lock, 1, __ATOMIC_ACQUIRE))
		return;
	__asm__ volatile("mrs %0, mpidr_el1" : "=r"(core));
	core &= 3;
	t0 = circle_get_ticks ? circle_get_ticks() : 0;
	do {
		while (__atomic_load_n(lock, __ATOMIC_RELAXED))
			__asm__ volatile("yield");
	} while (__atomic_exchange_n(lock, 1, __ATOMIC_ACQUIRE));
	if (circle_get_ticks)
		bmc_m65_lucchetto_us[core] += circle_get_ticks() - t0;
	bmc_m65_lucchetto_volte[core]++;
}
void SDL_AtomicUnlock(SDL_SpinLock *lock) { __atomic_store_n(lock, 0, __ATOMIC_RELEASE); }


SDL_RWops *SDL_RWFromFile(const char *file, const char *mode) { (void)file; (void)mode; return NULL; }
size_t SDL_RWwrite(SDL_RWops *context, const void *ptr, size_t size, size_t num) { (void)context; (void)ptr; (void)size; (void)num; return 0; }
int SDL_RWclose(SDL_RWops *context) { (void)context; return 0; }
