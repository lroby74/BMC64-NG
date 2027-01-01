//
// kernel.cpp
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     https://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "kernel.h"
#include "screenshot/screenshot.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <circle/gpiopin.h>
#include <circle/usb/usbdevice.h>
#include <circle/usb/usbfloppydevice.h>
#include <circle/usb/usbstandardhub.h>
#include <circle/bcm2835.h>
#include <circle/bcmpropertytags.h>
#include <circle/machineinfo.h>
#include <circle/memio.h>
#include <circle/synchronize.h>
#include "third_party/circle-stdlib/include/wrap_fatfs.h"
#include <circle/startup.h>

extern "C" {
#include "third_party/common/usb_gamepad_defaults.h"
#include "third_party/common/gamepad_menu_navigation.h"
#include "uscitaaudio.h"
#include "usblog.h"

#include <circle/usb/xhciconfig.h>
}

CKernel *static_kernel = NULL;




extern "C" {
unsigned raspi_snd_dev = 0;
int raspi_snd_play = -1;
unsigned long raspi_snd_written = 0;

unsigned long raspi_snd_dal_vice = 0;
int raspi_snd_space = -1;
int raspi_snd_restart = -1;
unsigned raspi_snd_restarts = 0;



unsigned raspi_snd_picco = 0;
unsigned long raspi_snd_vuoti = 0;
unsigned long raspi_snd_scartati = 0;
unsigned raspi_snd_cambi = 0;
unsigned raspi_snd_assenze = 0;
unsigned long raspi_snd_tagliati = 0;
unsigned raspi_snd_hz = 0;
int raspi_snd_vol_cb = 0;
unsigned raspi_snd_vol_pct = 0;
unsigned raspi_snd_canali = 1;
unsigned raspi_snd_porta = 0;
volatile int bmc_audio_hdmi_rifai = 0;




unsigned raspi_snd_picco_sx = 0;
unsigned raspi_snd_picco_dx = 0;




unsigned long raspi_vchiq_byte = 0;
unsigned raspi_vchiq_coda = 0;
unsigned raspi_vchiq_inizio = 0;
unsigned long raspi_vchiq_attese = 0;
}


static bool snd_era_a_secco = false;




void circle_snd_azzera_conti(void) {
  raspi_snd_picco = 0;
  raspi_snd_picco_sx = 0;
  raspi_snd_picco_dx = 0;
  raspi_snd_vuoti = 0;
  raspi_snd_scartati = 0;
  raspi_snd_tagliati = 0;
  snd_era_a_secco = false;
}

#define MAX_KEY_CODES 128
#define TICKS_PER_SECOND 1000000L

// A global to control whether our special VICE CIA port changes
// should take effect. Only set while GPIO config #4 (userport) is in use,
// which needs gpio_outputs_enabled.
int raspi_userport_enabled;






static bool key_states[MAX_USB_DEVICES][MAX_KEY_CODES];




extern "C" volatile int emu_due_cursori;
static bool quattro_frecce[MAX_USB_DEVICES];
static unsigned char mod_states[MAX_USB_DEVICES];
static unsigned mouse_button_states[MAX_USB_DEVICES];



static bool mouse_pannello[MAX_USB_DEVICES];
static unsigned usb_input_indices[MAX_USB_DEVICES];
static bool merged_key_states[MAX_KEY_CODES];
static unsigned char merged_mod_states;
static bool uiLeftShift = false;
static bool uiRightShift = false;



extern "C" int emux_set_sound_sample_rate(int sample_rate);

static int vol_percent_to_vchiq(int percent) {








  raspi_snd_vol_pct = (unsigned)(percent < 0 ? 0 : percent);
  if (percent <= 0) {
    raspi_snd_vol_cb = VCHIQ_SOUND_VOLUME_MIN;
    return VCHIQ_SOUND_VOLUME_MIN;
  }







  int range = 0-(-2720);
  raspi_snd_vol_cb = (int)(range * ((float)percent)/100.0 + (-2720));
  return raspi_snd_vol_cb;
}





static void aspetta_che_si_fermi(ViceSoundOut *snd) {
  unsigned inizio = CTimer::GetClockTicks();
  while (snd->PlaybackActive() && CTimer::GetClockTicks() - inizio < 1000000) {
    CScheduler::Get()->Yield();
    CTimer::SimpleusDelay(1000);
  }
}


static TVCHIQSoundDestination uscita_del_vchiq(const ViceOptions &opzioni) {
  const TMachineModel modello = CMachineInfo::Get()->GetMachineModel();
  const unsigned modo = opzioni.GetMachineTiming();
  if (opzioni.Composito() || modo == MACHINE_TIMING_NTSC_COMPOSITE || modo == MACHINE_TIMING_PAL_COMPOSITE) {
    return uscita_audio_vera(VCHIQSoundDestinationHeadphones, modello);
  }
  const TVCHIQSoundDestination dest = uscita_audio_vera(opzioni.GetAudioOut(), modello);
  return dest == VCHIQSoundDestinationUSB ? VCHIQSoundDestinationAuto : dest;
}
static ViceSoundOut *s_vchiq_da_parte = 0;
extern int bmc_vchiq_acceso;



static int s_suono_tentato = 0;

ViceSoundOut *CKernel::CreateSound(void) {
  s_suono_tentato = 1;
  mCanaliAperti = mNumSoundChannels;
  ViceSoundOut *snd;



  TVCHIQSoundDestination uscita = uscita_audio_vera(
      mViceOptions.GetAudioOut(), CMachineInfo::Get()->GetMachineModel());
  if (uscita != mViceOptions.GetAudioOut()) {
    CLogger::Get()->Write("vice", LogNotice,
                          "audio_out=analog, ma questo Pi non ha il jack: "
                          "si suona dall'HDMI");
  }




#ifdef BMC64_HAVE_USB_SOUND
  if (mViceOptions.GetAudioOut() == VCHIQSoundDestinationUSB) {



    const unsigned frequenza = ViceSoundUSB::ScegliFrequenza();
    ViceSoundUSB *usb = new ViceSoundUSB(frequenza);
    if (usb != 0) {





      const int prestata = circle_usb_presta();
      const boolean partito =
          prestata &&
          usb->Playback(vol_percent_to_vchiq(mVolume), mNumSoundChannels);
      circle_usb_restituisci();
      if (partito) {
        if (frequenza != mSoundSampleRate) {



          const unsigned prima = mSoundSampleRate;
          mSoundSampleRate = frequenza;
          if (emux_set_sound_sample_rate((int)frequenza) == 0) {
            printf("[AUDIO] DAC USB a %u Hz: il VICE passa da %u a %u\n",
                   frequenza, prima, frequenza);
          } else {
            mSoundSampleRate = prima;
            printf("[AUDIO] il DAC USB vuole %u Hz e questo emulatore non la "
                   "cambia: si torna all'HDMI\n", frequenza);
            usb->CancelPlayback();
            aspetta_che_si_fermi(usb);
            if (!usb->PlaybackActive()) {
              delete usb;
            }
            usb = 0;
          }
        }
        if (usb != 0) {
          raspi_snd_dev = 3;
          raspi_snd_play = 1;
          raspi_snd_hz = frequenza;
          printf("[AUDIO] uscita: DAC USB a %u Hz\n", frequenza);
          return usb;
        }
      } else {
        printf("[AUDIO] il DAC USB non parte (%s): si torna all'uscita di "
               "sempre\n", ViceSoundUSB::UscitaPresente() ? "c'e' ma rifiuta"
                                                          : "non c'e'");
        delete usb;
      }
    }
  }
#endif

#ifdef BMC64_HAVE_USB_SOUND



  if (mSoundSampleRate != SAMPLE_RATE) {
    const unsigned prima = mSoundSampleRate;
    mSoundSampleRate = SAMPLE_RATE;
    if (emux_set_sound_sample_rate((int)SAMPLE_RATE) == 0) {
      printf("[AUDIO] di nuovo l'uscita di sempre: il VICE torna da %u a %u "
             "Hz\n", prima, (unsigned)SAMPLE_RATE);
    } else {
      mSoundSampleRate = prima;
    }
  }
#endif

#if defined(BMC64_USE_HDMI_SOUND) || defined(BMC64_HAVE_HDMI_SOUND)




  if (uscita != VCHIQSoundDestinationHeadphones &&
      !mViceOptions.AudioForceVCHIQ()) {




    raspi_snd_porta = raspi_fb_display == 1 ? 1 : 0;
    ViceSoundHDMI *hdmi = new ViceSoundHDMI(&mInterrupt, raspi_snd_porta);
    if (hdmi != 0) {
      raspi_snd_dev = 2;
      raspi_snd_hz = mSoundSampleRate;
      if (hdmi->Playback(vol_percent_to_vchiq(mVolume), mNumSoundChannels)) {
        raspi_snd_play = 1;
        printf("[AUDIO] uscita: HDMI diretto, porta %u\n", raspi_snd_porta);
        return hdmi;
      }



      raspi_snd_play = 0;
      delete hdmi;
      raspi_snd_dev = 0;
    }
  }
#endif

#ifndef BMC64_USE_HDMI_SOUND




  const TVCHIQSoundDestination dest = uscita_del_vchiq(mViceOptions);


  if (!bmc_vchiq_acceso) {
    printf("[AUDIO] nessuna uscita: l'HDMI non ha l'audio e il VCHIQ non e' acceso\n");
    return 0;
  }

  snd = s_vchiq_da_parte;
  s_vchiq_da_parte = 0;
  const bool ripreso = snd != 0;
  if (!ripreso) {
    snd = new ViceSound(&mVCHIQ, dest);
  }
  raspi_snd_dev = 1;
  raspi_snd_hz = mSoundSampleRate;
#else
  snd = 0;
#endif
  if (snd == 0) {
    return 0;
  }






  raspi_snd_play = snd->Playback(vol_percent_to_vchiq(mVolume),
                                 mNumSoundChannels) ? 1 : 0;
#ifndef BMC64_USE_HDMI_SOUND
  if (ripreso) {
    snd->SetControl(vol_percent_to_vchiq(mVolume), dest);
  }
#endif
  printf("[AUDIO] uscita: VCHIQ (%s), avvio %d\n",
         uscita_del_vchiq(mViceOptions) == VCHIQSoundDestinationHeadphones ? "jack" : "auto/HDMI",
         raspi_snd_play);
  return snd;
}

// Real keyboard matrix states
static bool kbdMatrixStates[8][8];
// These for translating row/col scans into equivalent keycodes.





static long kbdMatrixKeyCodes[8][8] = {
 {KEYCODE_Backspace, KEYCODE_3,         KEYCODE_5, KEYCODE_7, KEYCODE_9, KEYCODE_Dash,        KEYCODE_Insert,       KEYCODE_1},
 {KEYCODE_Return,    KEYCODE_w,         KEYCODE_r, KEYCODE_y, KEYCODE_i, KEYCODE_p,           KEYCODE_RightBracket, KEYCODE_BackQuote},
 {KEYCODE_Right,     KEYCODE_a,         KEYCODE_d, KEYCODE_g, KEYCODE_j, KEYCODE_l,           KEYCODE_SingleQuote,  KEYCODE_Tab},
 {KEYCODE_F7,        KEYCODE_4,         KEYCODE_6, KEYCODE_8, KEYCODE_0, KEYCODE_Equals,      KEYCODE_Home,         KEYCODE_2},
 {KEYCODE_F1,        KEYCODE_z,         KEYCODE_c, KEYCODE_b, KEYCODE_m, KEYCODE_Period,      KEYCODE_RightShift,   KEYCODE_Space},
 {KEYCODE_F3,        KEYCODE_s,         KEYCODE_f, KEYCODE_h, KEYCODE_k, KEYCODE_SemiColon,   KEYCODE_BackSlash,    KEYCODE_LeftControl},
 {KEYCODE_F5,        KEYCODE_e,         KEYCODE_t, KEYCODE_u, KEYCODE_o, KEYCODE_LeftBracket, KEYCODE_Delete,       KEYCODE_q},
 {KEYCODE_Down,      KEYCODE_LeftShift, KEYCODE_x, KEYCODE_v, KEYCODE_n, KEYCODE_Comma,       KEYCODE_Slash,        KEYCODE_Escape},
};
static int kbdRestoreState;







static volatile unsigned char kbd_fuori_scala = 0;
static int kbd_fuori_scala_detto = 0;






static volatile unsigned char kbd_led_voluto = 0;
static volatile bool kbd_led_da_mandare = false;







static volatile int kbd_led_modo = 0;
static volatile unsigned kbd_led_cambi_shift = 0;
static volatile unsigned kbd_led_cambi_menu = 0;
static volatile unsigned kbd_led_rimandi = 0;
static volatile unsigned kbd_led_mandati = 0;
static volatile unsigned kbd_led_ultimo_ms = 0;
static volatile unsigned char kbd_led_ultimo_perche = 0;
static volatile unsigned kbd_caps_premuti = 0;
static volatile unsigned kbd_caps_ultimo_ms = 0;








#define KBD_RAPPORTI 24
static volatile unsigned kbd_rapporti_n = 0;
static unsigned kbd_rapporti_ms[KBD_RAPPORTI];
static unsigned char kbd_rapporti_dati[KBD_RAPPORTI][9];










#define PAD_RAPPORTI 24
#define PAD_RAPPORTI_ASSI 4
struct pad_rapporto {
  unsigned ms;
  unsigned posto;
  unsigned pulsanti;
  int croce;
  int nassi;
  int assi[PAD_RAPPORTI_ASSI];
};
static volatile unsigned pad_rapporti_n = 0;
static struct pad_rapporto pad_rapporti[PAD_RAPPORTI];
static struct pad_rapporto pad_tenuto[MAX_USB_DEVICES];
static int pad_tenuto_c[MAX_USB_DEVICES];
struct pad_scheda {
  int c;
  int collegato;
  unsigned volte;
  unsigned tolti;
  unsigned ms;
  unsigned vid, pid, bcd;
  unsigned cls, sub, proto;
  unsigned proprieta;
  unsigned profilo;
  int assi, croci, pulsanti, desc;
  char venditore[24];
  char nome[48];
  const char *driver;
};
static struct pad_scheda pad_schede[MAX_USB_DEVICES];






static const struct {
  const char *venditore;
  const char *driver;
} pad_driver_tabella[] = {
    {"ven54c-268", "PS3"},
    {"ven54c-5c4", "PS4"},
    {"ven54c-9cc", "PS4"},
    {"ven2dc8-310b", "8BitDo Pro"},
    {"ven2dc8-3106", "8BitDo XInput"},
    {"ven45e-28e", "Xbox 360"},
    {"ven45e-28f", "Xbox 360"},
    {"ven45e-719", "Xbox 360 PC Wireless"},
    {"ven45e-2a9", "Xbox 360 PC Wireless"},
    {"ven45e-2d1", "Xbox One"},
    {"ven45e-2dd", "Xbox One"},
    {"ven45e-2e3", "Xbox One"},
    {"ven45e-2ea", "Xbox One"},
    {"ven45e-b12", "Xbox One"},
    {"ven57e-2009", "Switch Pro"},
};

static const char *pad_driver_di(const char *venditore, unsigned cls, unsigned sub, unsigned proto) {
  for (unsigned i = 0; i < sizeof(pad_driver_tabella) / sizeof(pad_driver_tabella[0]); i++) {
    if (venditore != NULL && strcmp(venditore, pad_driver_tabella[i].venditore) == 0) {
      return pad_driver_tabella[i].driver;
    }
  }
  if (cls == 0xFF && sub == 0x5D && proto == 0x01) {
    return "Xbox 360 (XInput by class ff-5d-01)";
  }
  if (cls == 0xFF && sub == 0x5D && proto == 0x81) {
    return "Xbox 360 PC Wireless (XInput by class ff-5d-81)";
  }
  if (cls == 0xFF && sub == 0x47 && proto == 0xD0) {
    return "Xbox One (XInput by class ff-47-d0)";
  }
  if (cls == 0x03) {
    return "HID standard";
  }
  return "?";
}


static void pad_scheda_metti(unsigned posto, unsigned vid, unsigned pid, unsigned bcd, unsigned cls, unsigned sub,
                             unsigned proto, const char *venditore, int desc, unsigned proprieta, unsigned profilo, int assi,
                             int croci, int pulsanti, const char *nome, unsigned ms) {
  if (posto >= MAX_USB_DEVICES) {
    return;
  }
  struct pad_scheda *p = &pad_schede[posto];
  p->c = 1;
  p->collegato = 1;
  p->volte++;
  p->ms = ms;
  p->vid = vid;
  p->pid = pid;
  p->bcd = bcd;
  p->cls = cls;
  p->sub = sub;
  p->proto = proto;
  p->proprieta = proprieta;
  p->profilo = profilo;
  p->assi = assi;
  p->croci = croci;
  p->pulsanti = pulsanti;
  p->desc = desc;
  snprintf(p->venditore, sizeof(p->venditore), "%s", venditore != NULL ? venditore : "?");
  snprintf(p->nome, sizeof(p->nome), "%s", nome != NULL ? nome : "");
  p->driver = pad_driver_di(venditore, cls, sub, proto);
}


static void pad_scheda_tolto(unsigned posto) {
  if (posto < MAX_USB_DEVICES) {
    pad_schede[posto].collegato = 0;
    pad_schede[posto].tolti++;
  }
}



static void pad_rapporto_tieni(unsigned posto, const TGamePadState *s, unsigned ms) {
  struct pad_rapporto r;
  if (posto >= MAX_USB_DEVICES || s == NULL) {
    return;
  }
  memset(&r, 0, sizeof r);
  r.posto = posto;
  r.pulsanti = s->buttons;
  r.croce = s->nhats > 0 ? s->hats[0] : -1;
  r.nassi = s->naxes < 0 ? 0 : (s->naxes > PAD_RAPPORTI_ASSI ? PAD_RAPPORTI_ASSI : s->naxes);
  for (int i = 0; i < r.nassi; i++) {
    r.assi[i] = s->axes[i].value;
  }
  if (pad_tenuto_c[posto]) {
    const struct pad_rapporto *u = &pad_tenuto[posto];
    int uguale = u->pulsanti == r.pulsanti && u->croce == r.croce && u->nassi == r.nassi;
    for (int i = 0; uguale && i < r.nassi; i++) {
      const long long corsa = (long long)s->axes[i].maximum - (long long)s->axes[i].minimum;
      const long long soglia = corsa >= 32 ? corsa / 16 : 1;
      const long long d = (long long)r.assi[i] - (long long)u->assi[i];
      if (d >= soglia || d <= -soglia) {
        uguale = 0;
      }
    }
    if (uguale) {
      return;
    }
  }
  r.ms = ms;
  pad_tenuto[posto] = r;
  pad_tenuto_c[posto] = 1;
  unsigned tot = pad_rapporti_n;
  pad_rapporti[tot % PAD_RAPPORTI] = r;
  pad_rapporti_n = tot + 1;
}


extern "C" {



extern void menu_poweroff_key(void);



static int s_timing_al_volo = -1;
static int s_cicli_al_volo = 0;

void circle_set_machine_timing_al_volo(int timing, int cicli) {
  s_timing_al_volo = timing;
  s_cicli_al_volo = cicli;
}

int circle_machine_timing_avvio() {
  return static_kernel->circle_get_machine_timing();
}

int circle_cycles_per_sec_avvio() {
  return static_kernel->circle_cycles_per_second();
}

int circle_get_machine_timing() {
  if (s_timing_al_volo >= 0) {
    return s_timing_al_volo;
  }
  return static_kernel->circle_get_machine_timing();
}

void circle_sleep(long delay) {
  // Timer guaranteed to be ready before vice can call this.
  return static_kernel->circle_sleep(delay);
}

unsigned long circle_get_ticks() {
  // Timer guaranteed to be ready before vice can call this.
  return static_kernel->circle_get_ticks();
}



extern "C" void bmc_wlan_contatori_nel_registro(void) {
  if (static_kernel != nullptr) {
    static_kernel->RegistraContatoriWlan();
  }
}

int circle_sound_bufferspace() {
  // Sound init will happen before this so this is okay
  return static_kernel->circle_sound_bufferspace();
}

int circle_sound_init(const char *param, int *speed, int *fragsize, int *fragnr,
                      int *channels) {
  // VCHIQ is guaranteed to have been constructed but not necessarily
  // initialized so we defer its initialization until this method is
  // called by vice.
  return static_kernel->circle_sound_init(param, speed, fragsize, fragnr,
                                          channels);
}

int circle_sound_write(int16_t *pbuf, size_t nr) {
  // Sound init will happen before this so this is okay
  return static_kernel->circle_sound_write(pbuf, nr);
}

void circle_sound_close(void) {
  // Sound init will happen before this so this is okay
  static_kernel->circle_sound_close();
}

int circle_sound_suspend(void) {
  // Sound init will happen before this so this is okay
  return static_kernel->circle_sound_suspend();
}

int circle_sound_resume(void) {
  // Sound init will happen before this so this is okay
  return static_kernel->circle_sound_resume();
}

void circle_yield(void) {
  // Scheduler guaranteed to be ready before vice calls this.
  static_kernel->circle_yield();
}


























































extern volatile unsigned bmc_mouse_presi;
extern volatile unsigned bmc_mouse_scartati;
extern volatile unsigned bmc_mouse_lunghezza;
extern volatile unsigned char bmc_mouse_ultimo[8];
extern volatile int bmc_mouse_rotella;

extern "C" void bmc_wic64_menu_aperto(void) __attribute__((weak));

extern "C" void bmc_radio_menu_aperto(void) __attribute__((weak));

void circle_usb_nota_menu(void) {
  static unsigned presi = ~0u, scartati = ~0u;
  usblog_circle("all'apertura del menu");
  netlog_circle("all'apertura del menu");


  if (bmc_wic64_menu_aperto != nullptr) {
    bmc_wic64_menu_aperto();
  }

  if (bmc_radio_menu_aperto != nullptr) {
    bmc_radio_menu_aperto();
  }
  const unsigned p = bmc_mouse_presi, s = bmc_mouse_scartati;
  if (p == presi && s == scartati) {
    return;
  }
  presi = p;
  scartati = s;
  usblog_riga("mouse USB: rapporti presi %u, scartati %u; l'ultimo %u byte: "
              "%02x %02x %02x %02x %02x %02x %02x %02x; rotella in tutto %d",
              p, s, bmc_mouse_lunghezza, bmc_mouse_ultimo[0],
              bmc_mouse_ultimo[1], bmc_mouse_ultimo[2], bmc_mouse_ultimo[3],
              bmc_mouse_ultimo[4], bmc_mouse_ultimo[5], bmc_mouse_ultimo[6],
              bmc_mouse_ultimo[7], bmc_mouse_rotella);
}

void circle_check_gpio() {
  // GPIO pins guaranteed to be setup before vice calls this.
  static_kernel->circle_check_gpio();
#if RASPPI >= 5


  static int pwrbtn_was = 0;
  int pwrbtn_now = is_power_button_pressed() ? 1 : 0;
  if (pwrbtn_now && !pwrbtn_was) {
    menu_poweroff_key();
  }
  pwrbtn_was = pwrbtn_now;
#endif
}

void circle_reset_gpio(int gpio_config) {
  // Ensure GPIO pins are in correct configuration for current mode.
  static_kernel->circle_reset_gpio(gpio_config);
}

void circle_lock_acquire() {
  // Always ok
  static_kernel->circle_lock_acquire();
}

void circle_lock_release() {
  // Always ok
  static_kernel->circle_lock_release();
}

void circle_boot_complete() {
  // Always ok
  static_kernel->circle_boot_complete();
}

int circle_cycles_per_sec() {
  // Always ok
  if (s_timing_al_volo >= 0 && s_cicli_al_volo > 0) {
    return s_cicli_al_volo;
  }
  return static_kernel->circle_cycles_per_second();
}

int circle_alloc_fbl(int layer, int pixelmode, uint8_t **pixels,
                     int width, int height, int *pitch) {
  return static_kernel->circle_alloc_fbl(layer, pixelmode, pixels, width, height, pitch);
}

int circle_realloc_fbl(int layer, int shader) {
  return static_kernel->circle_realloc_fbl(layer, shader);
}

int circle_shader_backend_available() {
  return static_kernel->circle_shader_backend_available();
}

int circle_shader_backend_available_for_layer(int layer) {
  return static_kernel->circle_shader_backend_available_for_layer(layer);
}

int circle_status_layer_can_coexist_with_ui() {
  return static_kernel->circle_status_layer_can_coexist_with_ui();
}

void circle_free_fbl(int layer) {
  static_kernel->circle_free_fbl(layer);
}

void circle_clear_fbl(int layer) {
  static_kernel->circle_clear_fbl(layer);
}

void circle_show_fbl(int layer) {
  static_kernel->circle_show_fbl(layer);
}

void circle_hide_fbl(int layer) {
  static_kernel->circle_hide_fbl(layer);
}



int circle_take_screenshot(int stage, int maximum_width, int layer, int x,
                           int y, int width, int height, int format,
                           char *name, int name_size) {
  return static_kernel->TakeScreenshot(stage, maximum_width, layer, x, y,
                                       width, height, format, name,
                                       name_size);
}

uint64_t circle_get_ticks64(void) { return CTimer::GetClockTicks64(); }

void circle_present_fbl(uint32_t ready_mask, int sync) {

  int dove_prima = bmc_dove;
  bmc_dove = DOVE_SCHERMO;
  static_kernel->circle_present_fbl(ready_mask, sync);
  bmc_dove = dove_prima;
}

void circle_set_palette_fbl(int layer, uint8_t index, uint16_t rgb565) {
  static_kernel->circle_set_palette_fbl(layer, index, rgb565);
}

void circle_set_palette32_fbl(int layer, uint8_t index, uint32_t argb) {
  static_kernel->circle_set_palette32_fbl(layer, index, argb);
}

void circle_update_palette_fbl(int layer) {
  static_kernel->circle_update_palette_fbl(layer);
}

void circle_set_stretch_fbl(int layer, double hstretch, double vstretch, int hintstr, int vintstr, int use_hintstr, int use_vintstr) {
  static_kernel->circle_set_stretch_fbl(layer, hstretch, vstretch, hintstr, vintstr, use_hintstr, use_vintstr);
}


void circle_set_scale_fbl(int layer, int percent) {
  static_kernel->circle_set_scale_fbl(layer, percent);
}


void circle_set_larghezza_fbl(int layer, int x1000) {
  static_kernel->circle_set_larghezza_fbl(layer, x1000);
}


void circle_set_altezza_fbl(int layer, int x1000) {
  static_kernel->circle_set_altezza_fbl(layer, x1000);
}

void circle_set_center_offset(int layer, int cx, int cy) {
  static_kernel->circle_set_center_offset(layer, cx, cy);
}

void circle_set_src_rect_fbl(int layer, int x, int y, int w, int h) {
  static_kernel->circle_set_src_rect_fbl(layer, x,y,w,h);
}

void circle_set_valign_fbl(int layer, int align, int padding) {
  static_kernel->circle_set_valign_fbl(layer, align, padding);
}

void circle_set_halign_fbl(int layer, int align, int padding) {
  static_kernel->circle_set_halign_fbl(layer, align, padding);
}

void circle_set_padding_fbl(int layer, double lpad, double rpad, double tpad, double bpad) {
  static_kernel->circle_set_padding_fbl(layer, lpad, rpad, tpad, bpad);
}

void circle_set_zlayer_fbl(int layer, int zlayer) {
  static_kernel->circle_set_zlayer_fbl(layer, zlayer);
}

int circle_get_zlayer_fbl(int layer) {
  return static_kernel->circle_get_zlayer_fbl(layer);
}

void circle_find_usb(int (*usb)[3]) {
  return static_kernel->circle_find_usb(usb);
}

int circle_mount_usb(int usb) {
  return static_kernel->circle_mount_usb(usb);
}

int circle_unmount_usb(int usb) {
  return static_kernel->circle_unmount_usb(usb);
}

void circle_find_floppy(int (*flp)[2]) {
  return static_kernel->circle_find_floppy(flp);
}






int circle_floppy_stato(int n) {
  CDevice *pDev =
      CDeviceNameService::Get()->GetDevice(n == 0 ? "ufd1" : "ufd2", TRUE);
  if (pDev == nullptr) {
    return -3;
  }
  int stato = FLOPPY_MEDIA_ERROR;
  if (!circle_usb_presta()) {
    return FLOPPY_MEDIA_ERROR;
  }
  if (pDev->IOCtl(DEVICE_IOCTL_MEDIA_STATE, &stato) < 0) {
    stato = FLOPPY_MEDIA_ERROR;
  }
  circle_usb_restituisci();
  return stato;
}

void circle_set_volume(int value) {
  static_kernel->circle_set_volume(value);
}

int circle_get_model() {
  return static_kernel->circle_get_model();
}

unsigned circle_get_arm_clock() {
  return static_kernel->circle_get_arm_clock();
}

unsigned circle_get_temperature() {
  return static_kernel->circle_get_temperature();
}

void circle_cpu_slow(int slow) {
  static_kernel->circle_cpu_slow(slow);
}


//







//


#if RASPPI <= 4





#define EXP_GLOBAL_SHUTDOWN     5
#define PROPTAG_GET_GPIO_CONFIG 0x00030043
#define PROPTAG_SET_GPIO_CONFIG 0x00038043

struct TPropertyTagGPIOConfig {
  TPropertyTag Tag;
  u32 nGPIO;
  u32 nDirection;
  u32 nPolarity;
  u32 nTermEn;
  u32 nTermPullUp;
  u32 nState;
} PACKED;

static void expgpio_out(unsigned nPin, unsigned nState) {
  CBcmPropertyTags Tags;
  TPropertyTagGPIOConfig C;
  memset(&C, 0, sizeof C);
  C.nGPIO = EXP_GPIO_BASE + nPin;

  Tags.GetTag(PROPTAG_GET_GPIO_CONFIG, &C, sizeof C, 4);
  C.nGPIO = EXP_GPIO_BASE + nPin;
  C.nDirection = 1;
  C.nTermEn = 0;
  C.nTermPullUp = 0;
  C.nState = nState;
  Tags.GetTag(PROPTAG_SET_GPIO_CONFIG, &C, sizeof C, 24);
}

static void expgpio_set(unsigned nPin, unsigned nState) {
  CBcmPropertyTags Tags;
  TPropertyTagGPIOState S;
  S.nGPIO = EXP_GPIO_BASE + nPin;
  S.nState = nState;
  Tags.GetTag(PROPTAG_SET_SET_GPIO_STATE, &S, sizeof S, 8);
}

#endif









int circle_ha_il_tasto_power(void) {
#if RASPPI >= 5
  return 1;
#else










  return CMachineInfo::Get()->GetMachineModel() == MachineModel400 ? 1 : 0;
#endif
}






void circle_poweroff(void) {
#if RASPPI >= 5
  poweroff();
#else
  if (CMachineInfo::Get()->GetMachineModel() == MachineModel400) {





    expgpio_out(EXP_GLOBAL_SHUTDOWN, 1);
    CTimer::SimpleMsDelay(100);
    expgpio_set(EXP_GLOBAL_SHUTDOWN, 0);
    CTimer::SimpleMsDelay(100);
    expgpio_set(EXP_GLOBAL_SHUTDOWN, 1);
    CTimer::SimpleMsDelay(3000);





    return;
  }






  PeripheralEntry();

  u32 rsts = read32(ARM_PM_RSTS);
  rsts &= ARM_PM_RSTS_PART_CLEAR;
  rsts |= 0x555;
  write32(ARM_PM_RSTS, ARM_PM_PASSWD | rsts);

  write32(ARM_PM_WDOG, ARM_PM_PASSWD | 10);

  u32 rstc = read32(ARM_PM_RSTC);
  rstc &= ARM_PM_RSTC_CLEAR;
  write32(ARM_PM_RSTC, ARM_PM_PASSWD | rstc | ARM_PM_RSTC_REBOOT);

  for (;;);
#endif
}



int circle_power_button_pressed(void) {
#if RASPPI >= 5
  return is_power_button_pressed() ? 1 : 0;
#else
  return 0;
#endif
}








unsigned circle_arm_max_mhz(void) {
  return CCPUThrottle::Get()->GetMaxClockRate() / 1000000;
}













static volatile unsigned s_bmc_core_mhz = 0;
static volatile unsigned s_bmc_v3d_mhz = 0;

unsigned circle_gpu_mhz(int quale, int massimo) {
  const u32 id = quale ? 5 : CLOCK_ID_CORE;
  if (!massimo) {
    const unsigned letta = quale ? s_bmc_v3d_mhz : s_bmc_core_mhz;
    if (letta != 0) {
      return letta;
    }
    return CMachineInfo::Get()->GetClockRate(id) / 1000000;
  }
  CBcmPropertyTags Tags;
  TPropertyTagClockRate Tag;
  Tag.nClockId = id;
  if (Tags.GetTag(PROPTAG_GET_MAX_CLOCK_RATE, &Tag, sizeof Tag, 4)) {
    return Tag.nRate / 1000000;
  }
  return 0;
}






unsigned circle_get_gpu_mhz(void) {
  return s_bmc_v3d_mhz != 0 ? s_bmc_v3d_mhz : s_bmc_core_mhz;
}





int circle_get_local_time(unsigned *secs) {
  CTimer *timer = CTimer::Get();
  if (timer->GetUniversalTime() < 1000000000u) {
    return 0;
  }
  *secs = timer->GetLocalTime();
  return 1;
}




int circle_board_type(void) {
  u32 r = CMachineInfo::Get()->GetRevisionRaw();
  if (!(r & (1U << 23))) {
    return -1;
  }
  return (int)((r >> 4) & 0xFF);
}




extern "C" const char *bmc_diag_nome(void) {
  return circle_board_type() == 0x0e ? "/BMC64-DIAG" "-3A.TXT" : "/BMC64-DIAG" ".TXT";
}



extern "C" int circle_ha_il_jack(void) {
  return uscita_audio_ha_il_jack(CMachineInfo::Get()->GetMachineModel()) ? 1 : 0;
}

int circle_gpio_enabled() {
  return static_kernel->circle_gpio_enabled();
}

int circle_gpio_outputs_enabled() {
  return static_kernel->circle_gpio_outputs_enabled();
}

void circle_kernel_core_init_complete(int core) {
  static_kernel->circle_kernel_core_init_complete(core);
}

void circle_get_fbl_dimensions(int layer, int *display_w, int *display_h,
                               int *fb_w, int *fb_h,
                               int *src_w, int *src_h,
                               int *dst_w, int *dst_h) {
  static_kernel->circle_get_fbl_dimensions(layer, display_w, display_h,
                                           fb_w, fb_h,
                                           src_w, src_h, dst_w, dst_h);
}

void circle_get_scaling_params(int display,
                               int *fbw, int *fbh,
                               int *sx, int *sy) {
  static_kernel->circle_get_scaling_params(display, fbw, fbh, sx, sy);
}

void circle_set_interpolation(int enable) {
  static_kernel->circle_set_interpolation(enable);
}


void circle_set_pixel_filter(int mode) {
  FrameBufferLayer::SetPixelFilter(mode);
}

void circle_set_use_shader(int enable) {
  static_kernel->circle_set_use_shader(enable);
}

void circle_set_shader_params(const struct bmx_crt_effect_params *params) {
  if (params != nullptr) {
    static_kernel->circle_set_shader_params(*params);
  }
}
};

namespace {

long func_to_keycode(int btn_func) {
   switch (btn_func) {
      case BTN_ASSIGN_UP:
         return KEYCODE_Up;
      case BTN_ASSIGN_DOWN:
         return KEYCODE_Down;
      case BTN_ASSIGN_LEFT:
         return KEYCODE_Left;
      case BTN_ASSIGN_RIGHT:
         return KEYCODE_Right;
      case BTN_ASSIGN_FIRE:
         return KEYCODE_Return;
      default:
         return 0;
   }
}

}

#ifndef ARM_ALLOW_MULTI_CORE
class CKernel::USBPlugAndPlayTask : public CTask {
public:
  explicit USBPlugAndPlayTask(CKernel *kernel) : mKernel(kernel) {
    SetName("usbpnp");
  }

  void Run(void) override {
    for (;;) {
      mKernel->UpdateUSBPlugAndPlay();
      mKernel->UpdateKeyboardLEDs();
      CScheduler::Get()->MsSleep(100);
    }
  }

private:
  CKernel *mKernel;
};
#endif

CKernel::CKernel(void)
    : ViceStdioApp("vice"), mViceSound(nullptr),
#ifndef ARM_ALLOW_MULTI_CORE
      mUSBPlugAndPlayTask(nullptr),
#endif
      mNumJoy(emu_get_num_joysticks()),
      mVolume(100), mNumCoresComplete(0),
      mNeedSoundInit(false), mNumSoundChannels(1),
      mSoundSampleRate(SAMPLE_RATE), mAttesaUsbDa(0), mCambioUsbAudio(0),
      mDacViaDa(0), mDacRiprova(0), mCanaliAperti(0) {
  static_kernel = this;
  memset(key_states, 0, sizeof(key_states));
  memset(mod_states, 0, sizeof(mod_states));
  memset(mouse_button_states, 0, sizeof(mouse_button_states));
  memset(merged_key_states, 0, sizeof(merged_key_states));
  merged_mod_states = 0;

  // Only used for pins that are used as buttons. See viceapp.h.
  for (int i = 0; i < NUM_GPIO_PINS; i++) {
    gpio_debounce_state[i] = BTN_UP;
    gpio_prev_state[i] = HIGH;
  }
  for (int i = 0; i < MAX_USB_DEVICES; i++) {
    m_pKeyboard[i] = 0;
    m_pMouse[i] = 0;
    m_pGamePad[i] = 0;


    usb_input_indices[i] = i;
  }
  kbdRestoreState = HIGH;

  for (int i = 0; i < 8; i++) {
    for (int j = 0; j < 8; j++) {
      kbdMatrixStates[i][j] = HIGH;
    }
  }

  fbl[FB_LAYER_VIC].SetLayer(0);
  fbl[FB_LAYER_VIC].SetTransparency(false);

  fbl[FB_LAYER_VDC].SetLayer(1);
  fbl[FB_LAYER_VDC].SetTransparency(false);

  fbl[FB_LAYER_STATUS].SetLayer(2);
  fbl[FB_LAYER_STATUS].SetTransparency(true);

  fbl[FB_LAYER_UI].SetLayer(3);
  fbl[FB_LAYER_UI].SetTransparency(true);
}

static void bmc_panico(void);

#if RASPPI >= 5
#include <circle/bcm2712.h>
#include <circle/gpioclock.h>





























#define VENTOLA_PIEDINO 45
#define VENTOLA_CANALE 3
#define VENTOLA_RANGE 2078
#define PWM1_GLOBALE (ARM_PWM1_BASE + 0x00)
#define PWM1_CANALE(c) (ARM_PWM1_BASE + 0x14 + (c) * 0x10)
#define PWM1_RANGE(c) (ARM_PWM1_BASE + 0x18 + (c) * 0x10)
#define PWM1_FASE(c) (ARM_PWM1_BASE + 0x1C + (c) * 0x10)
#define PWM1_DUTY(c) (ARM_PWM1_BASE + 0x20 + (c) * 0x10)
#define PWM1_SET_UPDATE (1U << 31)

#define PWM1_CANALE_VENTOLA ((1U << 8) | (1U << 3) | 1U)





static int ventola_gradino(int gradino, unsigned milli) {
  static const unsigned soglia[4] = { 50000, 60000, 67500, 75000 };
  while (gradino < 4 && milli >= soglia[gradino]) {
    gradino++;
  }
  while (gradino > 0 && milli + 5000 < soglia[gradino - 1]) {
    gradino--;
  }
  return gradino;
}


static unsigned ventola_duty_gradino(int gradino) {
  static const unsigned livello[5] = { 0, 75, 125, 175, 250 };
  const unsigned ns = (livello[gradino] * 41565U + 254U) / 255U;
  return (ns + 10U) / 20U;
}


static unsigned ventola_duty_percento(int percento) {
  return (VENTOLA_RANGE * (unsigned)percento + 50U) / 100U;
}


static CGPIOPin s_bmc_ventola;
static int s_ventola_attiva = 0;
static volatile int s_ventola_scelta = -1;
static volatile int s_ventola_cambiata = 0;
static int s_ventola_gradino = 0;
static unsigned s_ventola_duty = 0;
static volatile unsigned s_ventola_milli = 0;
static const char *s_ventola_perche = "no: non e' un Pi 5 B";



static unsigned bmc_temperatura_milli(void) {
  CBcmPropertyTags Tags;
  TPropertyTagTemperature Tag;
  Tag.nTemperatureId = TEMPERATURE_ID;
  if (!Tags.GetTag(PROPTAG_GET_TEMPERATURE, &Tag, sizeof Tag, 4)) {
    return 0;
  }
  return Tag.nValue;
}

static void ventola_scrivi_duty(unsigned duty) {
  write32(PWM1_DUTY(VENTOLA_CANALE), duty);
  write32(PWM1_GLOBALE, read32(PWM1_GLOBALE) | PWM1_SET_UPDATE);
  s_ventola_duty = duty;
}



static void bmc_ventola_aggiorna(unsigned milli) {
  if (!s_ventola_attiva) {
    return;
  }
  const int scelta = s_ventola_scelta;
  unsigned duty;
  if (scelta < 0) {
    if (milli != 0) {
      s_ventola_gradino = ventola_gradino(s_ventola_gradino, milli);
    }
    duty = ventola_duty_gradino(s_ventola_gradino);
  } else {
    duty = ventola_duty_percento(scelta);
  }
  if (duty != s_ventola_duty) {
    ventola_scrivi_duty(duty);
  }
}


static void bmc_ventola_se_cambiata(void) {
  if (s_ventola_cambiata) {
    s_ventola_cambiata = 0;
    DataMemBarrier();
    bmc_ventola_aggiorna(s_ventola_milli);
  }
}

static void bmc_ventola_pi5(int scelta) {
  const unsigned piedino = CKernelOptions::Get()->GetGPIOFanPin();
  if (circle_board_type() != 0x17) {
    return;
  }
  if (piedino != 0 && piedino != VENTOLA_PIEDINO) {
    s_ventola_perche = "di Circle (gpiofanpin= su un altro piedino)";
    return;
  }
  CGPIOClock *orologio =
      new CGPIOClock(GPIOClockPWM1, GPIOClockSourceXOscillator);
  if (orologio == nullptr || !orologio->Start(1)) {

    s_bmc_ventola.AssignPin(VENTOLA_PIEDINO);
    s_bmc_ventola.SetMode(GPIOModeOutput, FALSE);
    s_bmc_ventola.Write(LOW);
    s_ventola_perche = "accesa sempre: il clock della PWM1 non parte";
    printf("boot: ventola del Pi 5 accesa sempre: il clock della PWM1 non "
           "parte\r\n");
    return;
  }
  s_ventola_scelta = scelta;
  s_ventola_milli = bmc_temperatura_milli();
  if (scelta < 0) {
    s_ventola_gradino = ventola_gradino(0, s_ventola_milli);
  }
  write32(PWM1_CANALE(VENTOLA_CANALE), PWM1_CANALE_VENTOLA);
  write32(PWM1_RANGE(VENTOLA_CANALE), VENTOLA_RANGE);
  write32(PWM1_FASE(VENTOLA_CANALE), 0);
  ventola_scrivi_duty(scelta < 0 ? ventola_duty_gradino(s_ventola_gradino)
                                 : ventola_duty_percento(scelta));
  write32(PWM1_GLOBALE, read32(PWM1_GLOBALE) | (1U << VENTOLA_CANALE) |
                            PWM1_SET_UPDATE);
  s_bmc_ventola.AssignPin(VENTOLA_PIEDINO);
  s_bmc_ventola.SetMode(GPIOModeAlternateFunction0);
  s_bmc_ventola.SetPullMode(GPIOPullModeDown);
  s_ventola_attiva = 1;
  printf("boot: ventola del Pi 5 sulla PWM1 (piedino 45, canale 3): %s, "
         "duty %u su %u\r\n", scelta < 0 ? "Auto" : "a mano",
         s_ventola_duty, VENTOLA_RANGE);
}


int circle_ventola_presente(void) {
  return s_ventola_attiva;
}

int circle_ventola_scelta(void) {
  return s_ventola_scelta;
}

void circle_ventola_scegli(int scelta) {
  s_ventola_scelta = scelta < 0 ? -1 : scelta > 100 ? 100 : scelta;
  DataMemBarrier();
  s_ventola_cambiata = 1;
}

void circle_ventola_diag(char *riga, unsigned dim) {
  if (!s_ventola_attiva) {
    snprintf(riga, dim, "%s", s_ventola_perche);
    return;
  }
  char come[24];
  const int scelta = s_ventola_scelta;
  if (scelta < 0) {
    snprintf(come, sizeof(come), "Auto, gradino %d", s_ventola_gradino);
  } else {
    snprintf(come, sizeof(come), "%d%%", scelta);
  }
  const unsigned milli = s_ventola_milli;
  const unsigned duty = read32(PWM1_DUTY(VENTOLA_CANALE));
  snprintf(riga, dim,
           "%s a %u,%u C; PWM1 canale 3: ctrl 0x%x range %u duty %u "
           "(%u%%), globale 0x%08x",
           come, milli / 1000, (milli % 1000) / 100,
           (unsigned)read32(PWM1_CANALE(VENTOLA_CANALE)),
           (unsigned)read32(PWM1_RANGE(VENTOLA_CANALE)), duty,
           (duty * 100 + VENTOLA_RANGE / 2) / VENTOLA_RANGE,
           (unsigned)read32(PWM1_GLOBALE));
}
#endif

#if RASPPI == 4 || RASPPI == 3





















#define VENTOLA_GPIO_PIEDINO 14
#define VENTOLA_GPIO_PERIODO_US 40000U



static bool ventola_gpio_modello(void) {
#if RASPPI == 3
  return true;
#else
  return circle_board_type() == 0x11;
#endif
}




static int ventola_gradino(int gradino, unsigned milli) {
  static const unsigned soglia[4] = { 50000, 60000, 67500, 75000 };
  while (gradino < 4 && milli >= soglia[gradino]) {
    gradino++;
  }
  while (gradino > 0 && milli + 5000 < soglia[gradino - 1]) {
    gradino--;
  }
  return gradino;
}


static unsigned ventola_gpio_millesimi_gradino(int gradino) {
  static const unsigned livello[5] = { 0, 75, 125, 175, 250 };
  return (livello[gradino] * 1000U + 127U) / 255U;
}


static unsigned ventola_gpio_millesimi_percento(int percento) {
  return (unsigned)percento * 10U;
}


static CGPIOPin s_bmc_ventola;
static CUserTimer *s_ventola_gpio_timer = nullptr;
static int s_ventola_attiva = 0;
static int s_ventola_gpio_piedino = 0;
static volatile int s_ventola_scelta = -1;
static volatile int s_ventola_cambiata = 0;
static int s_ventola_gradino = 0;
static volatile unsigned s_ventola_gpio_voluti = 0;
static unsigned s_ventola_gpio_fissati = 0;
static volatile int s_ventola_gpio_spinta = 0;
static unsigned long s_ventola_gpio_spinta_da = 0;
static volatile int s_ventola_gpio_alto = 0;
static volatile unsigned s_ventola_milli = 0;
static const char *s_ventola_perche = "no: non partita";



static unsigned bmc_temperatura_milli(void) {
  CBcmPropertyTags Tags;
  TPropertyTagTemperature Tag;
  Tag.nTemperatureId = TEMPERATURE_ID;
  if (!Tags.GetTag(PROPTAG_GET_TEMPERATURE, &Tag, sizeof Tag, 4)) {
    return 0;
  }
  return Tag.nValue;
}

static void ventola_gpio_scrivi(int alto) {
  s_ventola_gpio_alto = alto;
  if (s_ventola_gpio_piedino) {
    s_bmc_ventola.Write(alto ? HIGH : LOW);
  }
}




static void ventola_gpio_tic(CUserTimer *timer, void *) {
  const unsigned m = s_ventola_gpio_voluti;
  if (m == 0U || m >= 1000U) {
    ventola_gpio_scrivi(m >= 1000U);
    timer->Start(VENTOLA_GPIO_PERIODO_US);
    return;
  }
  const unsigned acceso = (VENTOLA_GPIO_PERIODO_US / 1000U) * m;
  if (!s_ventola_gpio_alto) {
    ventola_gpio_scrivi(1);
    timer->Start(acceso);
  } else {
    ventola_gpio_scrivi(0);
    timer->Start(VENTOLA_GPIO_PERIODO_US - acceso);
  }
}




static void bmc_ventola_aggiorna(unsigned milli) {
  if (!s_ventola_attiva) {
    return;
  }
  const int scelta = s_ventola_scelta;
  unsigned m;
  if (scelta < 0) {
    if (milli != 0) {
      s_ventola_gradino = ventola_gradino(s_ventola_gradino, milli);
    }
    m = ventola_gpio_millesimi_gradino(s_ventola_gradino);
  } else {
    m = ventola_gpio_millesimi_percento(scelta);
  }
  if (m != 0U && s_ventola_gpio_fissati == 0U && !s_ventola_gpio_spinta) {
    s_ventola_gpio_spinta = 1;
    s_ventola_gpio_spinta_da = circle_get_ticks();
    s_ventola_gpio_voluti = 1000U;
    return;
  }


  if (s_ventola_gpio_spinta && m != 0U && circle_get_ticks() - s_ventola_gpio_spinta_da < 900000UL) {
    return;
  }
  s_ventola_gpio_spinta = 0;
  s_ventola_gpio_fissati = m;
  s_ventola_gpio_voluti = m;
}


static void bmc_ventola_se_cambiata(void) {
  if (s_ventola_cambiata) {
    s_ventola_cambiata = 0;
    DataMemBarrier();
    bmc_ventola_aggiorna(s_ventola_milli);
  }
}

static void bmc_ventola_gpio14(int scelta, CInterruptSystem *interruzioni,
                               bool seriale, bool dpi) {
  if (!ventola_gpio_modello()) {
    s_ventola_perche = "no: solo sul Pi 4 B";
    return;
  }
  if (CKernelOptions::Get()->GetGPIOFanPin() != 0) {
    s_ventola_perche = "di Circle (gpiofanpin= nel cmdline.txt)";
    return;
  }
  if (dpi) {
    s_ventola_perche = "no: col DPI il GPIO 14 e' un filo del colore";
    return;
  }
  s_ventola_gpio_timer =
      new CUserTimer(interruzioni, ventola_gpio_tic, nullptr);
  if (s_ventola_gpio_timer == nullptr || !s_ventola_gpio_timer->Initialize()) {
    s_ventola_perche = "no: il timer di sistema non parte";
    return;
  }
  if (!seriale) {
    s_bmc_ventola.AssignPin(VENTOLA_GPIO_PIEDINO);
    s_bmc_ventola.SetMode(GPIOModeOutput, FALSE);
    s_bmc_ventola.Write(LOW);
    s_ventola_gpio_piedino = 1;
  }
  s_ventola_scelta = scelta;
  s_ventola_milli = bmc_temperatura_milli();
  if (scelta < 0) {
    s_ventola_gradino = ventola_gradino(0, s_ventola_milli);
  }
  s_ventola_attiva = 1;
  bmc_ventola_aggiorna(s_ventola_milli);
  s_ventola_gpio_timer->Start(VENTOLA_GPIO_PERIODO_US);
  printf("boot: ventola sul GPIO 14 (PWM software a 25 Hz): %s, %u "
         "millesimi%s\r\n", scelta < 0 ? "Auto" : "a mano",
         (unsigned)s_ventola_gpio_voluti,
         seriale ? "; il piedino resta al seriale (enable_serial=1)" : "");
}


int circle_ventola_presente(void) {
  return s_ventola_attiva;
}

int circle_ventola_scelta(void) {
  return s_ventola_scelta;
}

void circle_ventola_scegli(int scelta) {
  s_ventola_scelta = scelta < 0 ? -1 : scelta > 100 ? 100 : scelta;
  DataMemBarrier();
  s_ventola_cambiata = 1;
}

void circle_ventola_diag(char *riga, unsigned dim) {
  if (!s_ventola_attiva) {
    snprintf(riga, dim, "%s", s_ventola_perche);
    return;
  }
  char come[24];
  const int scelta = s_ventola_scelta;
  if (scelta < 0) {
    snprintf(come, sizeof(come), "Auto, gradino %d", s_ventola_gradino);
  } else {
    snprintf(come, sizeof(come), "%d%%", scelta);
  }
  const unsigned milli = s_ventola_milli;
  const unsigned m = s_ventola_gpio_voluti;
  snprintf(riga, dim,
           "%s a %u,%u C; GPIO 14 %s, PWM software 25 Hz: %u,%u%%%s",
           come, milli / 1000, (milli % 1000) / 100,
           s_ventola_gpio_piedino ? "nostro" : "al seriale, non toccato",
           m / 10, m % 10,
           s_ventola_gpio_spinta ? " (la spinta della partenza)" : "");
}
#endif

bool CKernel::Initialize(void) {
  if (!ViceStdioApp::Initialize()) {
    return false;
  }

  CLogger::Get()->RegisterPanicHandler(bmc_panico);







  return true;
}






void CKernel::PrimaDelVice(void) {















#if RASPPI >= 5

  bmc_ventola_pi5(mViceOptions.Ventola());
#endif
#if RASPPI == 4 || RASPPI == 3

  bmc_ventola_gpio14(mViceOptions.Ventola(), &mInterrupt,
                     mViceOptions.SerialEnabled(), mViceOptions.DPIEnabled());
#endif
#if RASPPI >= 4
  passo_nota(circle_ventola_presente()
                 ? "core 0: ventola nostra, prima del VICE"
                 : "core 0: ventola non nostra, prima del VICE");
#endif
}

static void exec_button_func(int button_func, int is_press, int is_ui) {
   // KEEP THIS IN SYNC WITH kbd.c
   switch (button_func) {
     case BTN_ASSIGN_MENU:
       if (is_press) {
          emu_key_pressed(KEYCODE_F12);
       } else {
          emu_key_released(KEYCODE_F12);
       }
       break;
     case BTN_ASSIGN_WARP:
     case BTN_ASSIGN_SWAP_PORTS:
     case BTN_ASSIGN_STATUS_TOGGLE:
     case BTN_ASSIGN_TAPE_MENU:
     case BTN_ASSIGN_CART_MENU:
     case BTN_ASSIGN_CART_FREEZE:
     case BTN_ASSIGN_RESET_MENU:
     case BTN_ASSIGN_RESET_HARD:
     case BTN_ASSIGN_RESET_SOFT:
     case BTN_ASSIGN_ACTIVE_DISPLAY:
     case BTN_ASSIGN_PIP_LOCATION:
     case BTN_ASSIGN_PIP_SWAP:
     case BTN_ASSIGN_40_80_COLUMN:
     case BTN_ASSIGN_VKBD_TOGGLE:
     case BTN_ASSIGN_FLUSH_DISK:
       if (is_press) {
          emu_quick_func_interrupt(button_func);
       }
       break;






     case BTN_ASSIGN_PAD_ATTACH_TAPE:
     case BTN_ASSIGN_PAD_ATTACH_CART:
     case BTN_ASSIGN_PAD_ATTACH_DISK_8:
     case BTN_ASSIGN_PAD_ATTACH_DISK_9:
     case BTN_ASSIGN_PAD_ATTACH_DISK_10:
     case BTN_ASSIGN_PAD_ATTACH_DISK_11:
     case BTN_ASSIGN_PAD_SID_OSD:
     case BTN_ASSIGN_PAD_SCREENSHOT:
     case BTN_ASSIGN_PAD_RIAVVIA_PI:
     case BTN_ASSIGN_PAD_SPEGNI_PI:
     case BTN_ASSIGN_PAD_SD_SHARING:
     case BTN_ASSIGN_PAD_MACHINE_SWITCH:
     case BTN_ASSIGN_PAD_SID_PLAYER:
       if (is_press && kbd_pad_ammesso(button_func)) {
          emu_quick_func_interrupt(kbd_pad_tasto_rapido(button_func));
       }
       break;
     case BTN_ASSIGN_CUSTOM_KEY_1:
     case BTN_ASSIGN_CUSTOM_KEY_2:
     case BTN_ASSIGN_CUSTOM_KEY_3:
     case BTN_ASSIGN_CUSTOM_KEY_4:
     case BTN_ASSIGN_CUSTOM_KEY_5:
     case BTN_ASSIGN_CUSTOM_KEY_6:
        if (is_press) {
           emu_key_pressed(
               emu_get_key_binding(button_func - BTN_ASSIGN_CUSTOM_KEY_1));
        } else {
           emu_key_released(
               emu_get_key_binding(button_func - BTN_ASSIGN_CUSTOM_KEY_1));
        }
        break;
     case BTN_ASSIGN_RUN_STOP_BACK:
       if (is_ui) {
         emu_ui_key_interrupt(KEYCODE_Escape, is_press);
       } else {
         if (is_press) {
            emu_key_pressed(KEYCODE_Escape);
         } else {
            emu_key_released(KEYCODE_Escape);
         }
       }
       break;
     // Only do direction/fire button assignments for UI, joy is handled
     // in circle_add_usb_values seperately.
     case BTN_ASSIGN_UP:
     case BTN_ASSIGN_DOWN:
     case BTN_ASSIGN_LEFT:
     case BTN_ASSIGN_RIGHT:
     case BTN_ASSIGN_FIRE:
       if (is_ui) {
         emu_ui_key_interrupt(func_to_keycode(button_func), is_press);
       }
       break;
     default:
       break;
   }
}

// KEEP THIS IN SYNC WITH kbd.c
static void handle_button_function(bool is_ui, int device, unsigned buttons) {
  int button_num = 0;

  int button_func;
  int is_press;

  while (emu_button_function(device, button_num, buttons,
                             &button_func, &is_press) >= 0) {
    exec_button_func(button_func, is_press, is_ui);
    button_num++;
  }
}

#if 0 // COUNT INVOCATIONS PER SECOND
static unsigned long entry_delay = 5 * TICKS_PER_SECOND;
static unsigned long entry_start = 0;
static long invoked;
#endif







static BmxGamepadMenuNavigation
    gamepad_menu_navigation[MAX_USB_DEVICES];

static void handle_gamepad_menu_directions(unsigned device, int menu_active,
                                           uint32_t current_directions) {
  static const long direction_keys[4] = {
      KEYCODE_Up, KEYCODE_Down, KEYCODE_Left, KEYCODE_Right};
  uint32_t pressed_directions;
  uint32_t released_directions;

  bmx_gamepad_menu_navigation_update(
      &gamepad_menu_navigation[device], menu_active, current_directions,
      &pressed_directions, &released_directions);




  for (unsigned direction = 0; direction < 4; direction++) {
    if ((released_directions & (UINT32_C(1) << direction)) != 0U) {
      emu_ui_key_interrupt(direction_keys[direction], 0);
    }
  }
  for (unsigned direction = 0; direction < 4; direction++) {
    if ((pressed_directions & (UINT32_C(1) << direction)) != 0U) {
      emu_ui_key_interrupt(direction_keys[direction], 1);
    }
  }
}

// Interrupt handler. Make this quick.
void CKernel::GamePadStatusHandler(unsigned nDeviceIndex,
                                   const TGamePadState *pState) {

#if 0 // COUNT INVOCATIONS PER SECOND
invoked++;
if (static_kernel->circle_get_ticks() - entry_start >= entry_delay) {
   printf ("%ld\n", invoked / 5);
   invoked = 0;
   entry_start = static_kernel->circle_get_ticks();
}
#endif

  static int dpad_to_joy[8] = {0x01, 0x09, 0x08, 0x0a, 0x02, 0x06, 0x04, 0x05};

  static unsigned int prev_buttons[MAX_USB_DEVICES] = {0, 0, 0, 0};
  static int prev_dpad[MAX_USB_DEVICES] = {8, 8, 8, 8};
  static int prev_axes_dirs[MAX_USB_DEVICES][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
  static int prev_xaxes_values[MAX_USB_DEVICES] = {0,0,0,0};
  static int prev_yaxes_values[MAX_USB_DEVICES] = {0,0,0,0};

  if (nDeviceIndex >= MAX_USB_DEVICES)
    return;


  pad_rapporto_tieni(nDeviceIndex, pState, (unsigned)(CTimer::GetClockTicks64() / 1000u));

  if (emu_wants_raw_usb()) {
    // Send the raw usb data and we're done.
    int axes[16];
    for (int i = 0; i < pState->naxes; i++) {
      axes[i] = pState->axes[i].value;
    }
    emu_set_raw_usb(nDeviceIndex, pState->buttons, pState->hats, axes);
    return;
  }



  if (emu_gamepad_button_capture_report(nDeviceIndex, pState->buttons,
                                        pState->nbuttons)) {
    return;
  }

  int ui_activated = emu_is_ui_activated();

  unsigned b = pState->buttons;

  // usb_pref is the value of the usb pref menu item
  int usb_pref;
  int axis_x;
  int axis_y;
  float thresh_x;
  float thresh_y;
  emu_get_usb_pref(nDeviceIndex, &usb_pref, &axis_x, &axis_y, &thresh_x,
                   &thresh_y);

  int max_index = axis_x;
  if (axis_y > max_index)
    max_index = axis_y;

  if ((usb_pref == USB_PREF_HAT || usb_pref == USB_PREF_HAT_AND_PADDLES) &&
        pState->nhats > 0) {
    int dpad = pState->hats[0];

    uint32_t menu_directions = 0U;
    if (dpad == 0) {
      menu_directions = BMX_GAMEPAD_MENU_UP;
    } else if (dpad == 4) {
      menu_directions = BMX_GAMEPAD_MENU_DOWN;
    } else if (dpad == 6) {
      menu_directions = BMX_GAMEPAD_MENU_LEFT;
    } else if (dpad == 2) {
      menu_directions = BMX_GAMEPAD_MENU_RIGHT;
    }
    handle_gamepad_menu_directions(nDeviceIndex, ui_activated,
                                   menu_directions);
    bool has_changed =
        (prev_buttons[nDeviceIndex] != b) || (prev_dpad[nDeviceIndex] != dpad);

    if (usb_pref == USB_PREF_HAT_AND_PADDLES) {
       int xval = pState->axes[axis_x].value;
       int yval = pState->axes[axis_y].value;
       has_changed |=
          prev_xaxes_values[nDeviceIndex] != xval ||
	   prev_yaxes_values[nDeviceIndex] != yval;
       prev_xaxes_values[nDeviceIndex] = xval;
       prev_yaxes_values[nDeviceIndex] = yval;
    }

    if (has_changed) {
      prev_buttons[nDeviceIndex] = b;
      prev_dpad[nDeviceIndex] = dpad;



      if (ui_activated) {
        handle_button_function(true, nDeviceIndex, b);
        return;
      }

      handle_button_function(false, nDeviceIndex, b);

      int value = 0;
      if (dpad < 8)
        value |= dpad_to_joy[dpad];
      value |= emu_add_button_values(nDeviceIndex, b);

      // Handle axes as paddles here. This will potentially overwrite
      // 2nd/3rd button configs from the call above if they were
      // assigned.  The UI does not prevent the user from assigning
      // potx/poty as buttons and specifying axes as paddles at the same
      // time.
      if (usb_pref == USB_PREF_HAT_AND_PADDLES && pState->naxes > max_index) {
         int minx = pState->axes[axis_x].minimum;
         int maxx = pState->axes[axis_x].maximum;
         int miny = pState->axes[axis_y].minimum;
         int maxy = pState->axes[axis_y].maximum;
         int distx = maxx - minx;
         int disty = maxy - miny;
         double scalex = distx / 255.0d;
         double scaley = disty / 255.0d;
         unsigned char valuex = (pState->axes[axis_x].value - minx) / scalex;
         unsigned char valuey = (pState->axes[axis_y].value - miny) / scaley;
         value &= ~ 0x1fffe0; // null out potx and poty
         value |= (valuex << 5);
         value |= (valuey << 13);
      }

      emu_set_joy_usb_interrupt(nDeviceIndex, value);
    }


  } else if (usb_pref == USB_PREF_ANALOG && pState->naxes > max_index) {
    // TODO: Do this just once at init
    int minx = pState->axes[axis_x].minimum;
    int maxx = pState->axes[axis_x].maximum;
    int miny = pState->axes[axis_y].minimum;
    int maxy = pState->axes[axis_y].maximum;
    int tx = (maxx - minx) / 2 * thresh_x;
    int mx = (maxx + minx) / 2;
    int ty = (maxy - miny) / 2 * thresh_y;
    int my = (maxy + miny) / 2;
    int a_left = pState->axes[axis_x].value < mx - tx;
    int a_right = pState->axes[axis_x].value > mx + tx;
    int a_up = pState->axes[axis_y].value < my - ty;
    int a_down = pState->axes[axis_y].value > my + ty;

    uint32_t menu_directions =
        (a_up ? BMX_GAMEPAD_MENU_UP : 0U) |
        (a_down ? BMX_GAMEPAD_MENU_DOWN : 0U) |
        (a_left ? BMX_GAMEPAD_MENU_LEFT : 0U) |
        (a_right ? BMX_GAMEPAD_MENU_RIGHT : 0U);
    handle_gamepad_menu_directions(nDeviceIndex, ui_activated,
                                   menu_directions);
    bool has_changed = (prev_buttons[nDeviceIndex] != b) ||
                       (prev_axes_dirs[nDeviceIndex][0] != a_up) ||
                       (prev_axes_dirs[nDeviceIndex][1] != a_down) ||
                       (prev_axes_dirs[nDeviceIndex][2] != a_left) ||
                       (prev_axes_dirs[nDeviceIndex][3] != a_right);
    if (has_changed) {
      prev_axes_dirs[nDeviceIndex][0] = a_up;
      prev_axes_dirs[nDeviceIndex][1] = a_down;
      prev_axes_dirs[nDeviceIndex][2] = a_left;
      prev_axes_dirs[nDeviceIndex][3] = a_right;
      prev_buttons[nDeviceIndex] = b;



      if (ui_activated) {
        handle_button_function(true, nDeviceIndex, b);
        return;
      }

      handle_button_function(false, nDeviceIndex, b);

      int value = 0;
      if (a_left)
        value |= 0x4;
      if (a_right)
        value |= 0x8;
      if (a_up)
        value |= 0x1;
      if (a_down)
        value |= 0x2;
      value |= emu_add_button_values(nDeviceIndex, b);




      emu_set_joy_usb_interrupt(nDeviceIndex, value);
    }
  } else {


    handle_gamepad_menu_directions(nDeviceIndex, ui_activated, 0U);
    if (prev_buttons[nDeviceIndex] != b) {
      prev_buttons[nDeviceIndex] = b;
      handle_button_function(ui_activated, nDeviceIndex, b);

      if (!ui_activated) {





        emu_set_joy_usb_interrupt(nDeviceIndex,
                                  emu_add_button_values(nDeviceIndex, b));
      }
    }
  }
}
























































































void CKernel::MouseRemovedHandler(CDevice *pDevice, void *pContext) {
  if (static_kernel) {
    for (unsigned i = 0; i < MAX_USB_DEVICES; i++) {
      if (static_kernel->m_pMouse[i] == pDevice) {


        MouseStatusHandler(0, 0, 0, 0, &usb_input_indices[i]);
        static_kernel->m_pMouse[i] = 0;
      }
    }
  }
  CLogger::Get()->Write("kernel", LogNotice, "Mouse removed.");
}
void CKernel::KeyRemovedHandler(CDevice *pDevice, void *pContext) {
  if (static_kernel) {
    static const unsigned char nessun_tasto[6] = {0, 0, 0, 0, 0, 0};
    for (unsigned i = 0; i < MAX_USB_DEVICES; i++) {
      if (static_kernel->m_pKeyboard[i] == pDevice) {

        KeyStatusHandlerRaw(0, nessun_tasto, &usb_input_indices[i]);
        static_kernel->m_pKeyboard[i] = 0;
        quattro_frecce[i] = false;
      }
    }
  }
  CLogger::Get()->Write("kernel", LogNotice, "Keyboard removed.");
}
void CKernel::GamePadRemovedHandler(CDevice *pDevice, void *pContext) {
  // Just let the update scan clear nulls
  if (static_kernel) {
     for (int i=0; i<MAX_USB_DEVICES; i++) {
         if (static_kernel->m_pGamePad[i] == pDevice) {


             {
               const int nel_menu = emu_is_ui_activated();
               handle_gamepad_menu_directions(i, nel_menu, 0);
               handle_button_function(nel_menu != 0, i, 0);
               emu_set_joy_usb_interrupt(i, emu_add_button_values(i, 0));
             }
             static_kernel->m_pGamePad[i] = 0;
             pad_scheda_tolto(i);
             CLogger::Get()->Write("kernel", LogNotice, "Gamepad %d removed.", i);
         }
     }
  }
}

void CKernel::SetupUSBKeyboard() {
  for (unsigned i = 0; i < MAX_USB_DEVICES; i++) {
    if (m_pKeyboard[i] == 0) {
      CString nome;
      nome.Format("ukbd%u", i + 1);
      m_pKeyboard[i] =
          (CUSBKeyboardDevice *)mDeviceNameService.GetDevice(nome, FALSE);
      if (m_pKeyboard[i] != 0) {
        m_pKeyboard[i]->RegisterRemovedHandler(KeyRemovedHandler);
        m_pKeyboard[i]->RegisterKeyStatusHandlerRaw(KeyStatusHandlerRaw, FALSE,
                                                    &usb_input_indices[i]);

        kbd_led_da_mandare = true;
        kbd_led_rimandi++;
        CLogger::Get()->Write("kernel", LogNotice,
                              "Keyboard %u connected and registered.", i + 1);
      }
    }
  }
}

void CKernel::SetupUSBMouse() {
  for (unsigned i = 0; i < MAX_USB_DEVICES; i++) {
    if (m_pMouse[i] == 0) {
      CString nome;
      nome.Format("mouse%u", i + 1);
      m_pMouse[i] = (CMouseDevice *)mDeviceNameService.GetDevice(nome, FALSE);
      if (m_pMouse[i] != 0) {
        m_pMouse[i]->RegisterRemovedHandler(MouseRemovedHandler);
        mouse_pannello[i] = m_pMouse[i]->GetButtonCount() == 9;
        m_pMouse[i]->RegisterStatusHandler(MouseStatusHandler,
                                           &usb_input_indices[i]);
        CLogger::Get()->Write("kernel", LogNotice,
                              "Mouse %u connected and registered.", i + 1);
      }
    }
  }
}







extern "C" int circle_gamepad_descriptor(int device, unsigned char *buf,
                                         int max) {
  if (device < 0 || device >= MAX_USB_DEVICES || buf == nullptr || max <= 0) {
    return 0;
  }

  if (static_kernel == nullptr) {
    return 0;
  }

  CUSBGamePadDevice *pPad = static_kernel->GetGamePad(device);
  if (pPad == nullptr) {
    return 0;
  }

  u16 usLength = 0;
  const u8 *pDesc = pPad->GetReportDescriptor(&usLength);
  if (pDesc == nullptr || usLength == 0) {
    return 0;
  }

  int n = (int) usLength;
  if (n > max) {
    n = max;
  }
  memcpy(buf, pDesc, (size_t) n);

  return n;
}




static void pad_scheda_segna(unsigned posto, CUSBGamePadDevice *pPad, unsigned profilo) {
  if (pPad == nullptr) {
    return;
  }
  unsigned vid = 0, pid = 0, bcd = 0;
  CString *ven = nullptr;
  CUSBDevice *dev = pPad->GetDevice();
  if (dev != nullptr) {
    const TUSBDeviceDescriptor *d = dev->GetDeviceDescriptor();
    if (d != nullptr) {
      vid = d->idVendor;
      pid = d->idProduct;
      bcd = d->bcdDevice;
    }
    ven = dev->GetName(DeviceNameVendor);
  }
  u16 lunghezza = 0;
  const int desc = pPad->GetReportDescriptor(&lunghezza) != nullptr && lunghezza > 0;
  const TGamePadState *s = pPad->GetInitialState();
  pad_scheda_metti(posto, vid, pid, bcd, pPad->GetInterfaceClass(), pPad->GetInterfaceSubClass(),
                   pPad->GetInterfaceProtocol(), ven != nullptr ? (const char *) *ven : nullptr, desc,
                   pPad->GetProperties(), profilo, s != nullptr ? s->naxes : 0, s != nullptr ? s->nhats : 0,
                   s != nullptr ? s->nbuttons : 0, pPad->GetProperty(CDevice::PropertyProduct),
                   (unsigned)(CTimer::GetClockTicks64() / 1000u));
  delete ven;
}

void CKernel::SetupUSBGamepads() {
  unsigned num_pads = 0;
  int num_buttons[MAX_USB_DEVICES] = {0, 0, 0, 0};
  int num_axes[MAX_USB_DEVICES] = {0, 0, 0, 0};
  int num_hats[MAX_USB_DEVICES] = {0, 0, 0, 0};

  for (unsigned nDevice = 1; nDevice <= MAX_USB_DEVICES; nDevice++) {
    if (m_pGamePad[nDevice-1] != 0) {
      const TGamePadState *pState = m_pGamePad[nDevice-1]->GetInitialState();


      num_axes[nDevice-1] = pState->naxes;
      num_hats[nDevice-1] = pState->nhats;
      num_buttons[nDevice-1] = pState->nbuttons;
      num_pads++;
      continue;
    }

    CString DeviceName;
    DeviceName.Format("upad%u", nDevice);
    m_pGamePad[nDevice-1] = (CUSBGamePadDevice *)mDeviceNameService.GetDevice(DeviceName, FALSE);
    
    if (m_pGamePad[nDevice-1] != 0) {
      CString *vendor = m_pGamePad[nDevice-1]->GetDevice()->GetName(DeviceNameVendor);
      unsigned profile = USB_GAMEPAD_DEFAULT_PROFILE_NONE;
      if (vendor != 0) {
        profile = usb_gamepad_default_profile_for_vendor((const char *) *vendor);
        CLogger::Get()->Write("kernel", LogNotice,
                              "Gamepad %s uses mapping profile %u",
                              (const char *) *vendor, profile);
        delete vendor;
      }
      {


        unsigned per_marca = profile;
        profile = usb_gamepad_profilo_di_ripiego(
            profile,
            (m_pGamePad[nDevice-1]->GetProperties() & GamePadPropertyIsKnown) != 0,
            m_pGamePad[nDevice-1]->GetInitialState()->nhats);
        if (profile != per_marca) {
          CLogger::Get()->Write("kernel", LogNotice,
                                "Gamepad %u: known mapping, no hats: profile %u",
                                nDevice, profile);
        }
      }
      emu_set_usb_gamepad_mapping_profile(
          nDevice - 1,
          profile);
      emu_set_usb_gamepad_display_name(
        nDevice - 1,
        m_pGamePad[nDevice-1]->GetProperty(CDevice::PropertyProduct));
      m_pGamePad[nDevice-1]->RegisterRemovedHandler(GamePadRemovedHandler);
      m_pGamePad[nDevice-1]->RegisterStatusHandler(GamePadStatusHandler);
      CLogger::Get()->Write("kernel", LogNotice, "Gamepad %d connected and registered.", nDevice);
      pad_scheda_segna(nDevice - 1, m_pGamePad[nDevice-1], profile);

      const TGamePadState *pState = m_pGamePad[nDevice-1]->GetInitialState();
      num_axes[nDevice-1] = pState->naxes;
      num_hats[nDevice-1] = pState->nhats;
      num_buttons[nDevice-1] = pState->nbuttons;
      num_pads++;
    }
  }

  // Tell the emulator what we found
  emu_set_gamepad_info(num_pads, num_buttons, num_axes, num_hats);
}





void CKernel::UpdateKeyboardLEDs() {
  if (!kbd_led_da_mandare) {
    return;
  }
  kbd_led_da_mandare = false;

  unsigned char stato = kbd_led_voluto;
  for (unsigned i = 0; i < MAX_USB_DEVICES; i++) {
    if (m_pKeyboard[i] != 0) {
      m_pKeyboard[i]->SetLEDs(stato);
      kbd_led_mandati++;
    }
  }
}


extern "C" void circle_caps_led_modo(int modo) {
  if (modo < 0 || modo > 2) {
    modo = 0;
  }
  kbd_led_modo = modo;
}


extern "C" void circle_caps_led_diag(char *riga, unsigned n) {
  static const char *const modi[3] = {"Shift Lock", "Always On", "Off"};
  static const char *const perche[3] = {"-", "lo Shift Lock della macchina", "la voce del menu"};
  int modo = kbd_led_modo;
  unsigned p = kbd_led_ultimo_perche;
  if (riga == NULL || n == 0) {
    return;
  }
  snprintf(riga, n,
           "%s, adesso %s; %u cambi (%u dallo Shift Lock, %u dal menu), l'ultimo a %u ms per %s; "
           "rimandata alle tastiere collegate %u volte, mandata %u volte; il tasto Caps Lock e' arrivato "
           "%u volte, l'ultima a %u ms",
           modi[modo >= 0 && modo <= 2 ? modo : 0], kbd_led_voluto ? "accesa" : "spenta",
           kbd_led_cambi_shift + kbd_led_cambi_menu, kbd_led_cambi_shift, kbd_led_cambi_menu,
           kbd_led_ultimo_ms, perche[p <= 2 ? p : 0], kbd_led_rimandi, kbd_led_mandati,
           kbd_caps_premuti, kbd_caps_ultimo_ms);
}



static void rapporti_accoda(char *buf, unsigned n, unsigned *usato, const char *testo) {
  if (*usato + 1 >= n) {
    return;
  }
  int k = snprintf(buf + *usato, n - *usato, "%s", testo);
  if (k < 0) {
    return;
  }
  *usato += (unsigned)k;
  if (*usato >= n) {
    *usato = n - 1;
  }
}

extern "C" void circle_rapporti_usb_diag(char *buf, unsigned n) {
  unsigned tot = kbd_rapporti_n;
  unsigned quanti = tot < KBD_RAPPORTI ? tot : KBD_RAPPORTI;
  unsigned usato = 0;
  char pezzo[160];
  if (buf == NULL || n == 0) {
    return;
  }
  buf[0] = '\0';
  snprintf(pezzo, sizeof(pezzo),
           "%u diversi in tutto, gli ultimi %u (secondi, posto, modificatori/tasti, L = spia del Caps Lock accesa):",
           tot, quanti);
  rapporti_accoda(buf, n, &usato, pezzo);
  for (unsigned j = tot - quanti; j < tot; j++) {
    unsigned r = j % KBD_RAPPORTI;
    if ((j - (tot - quanti)) % 6 == 0) {
      rapporti_accoda(buf, n, &usato, "\n     ");
    }
    snprintf(pezzo, sizeof(pezzo), " %u.%03u %u %02x/", kbd_rapporti_ms[r] / 1000u, kbd_rapporti_ms[r] % 1000u,
             (unsigned)kbd_rapporti_dati[r][0], (unsigned)kbd_rapporti_dati[r][1]);
    rapporti_accoda(buf, n, &usato, pezzo);
    int tasti = 0;
    for (unsigned k = 2; k < 8; k++) {
      if (kbd_rapporti_dati[r][k] != 0) {
        snprintf(pezzo, sizeof(pezzo), tasti ? ",%02x" : "%02x", (unsigned)kbd_rapporti_dati[r][k]);
        rapporti_accoda(buf, n, &usato, pezzo);
        tasti++;
      }
    }
    if (tasti == 0) {
      rapporti_accoda(buf, n, &usato, "-");
    }
    if (kbd_rapporti_dati[r][8] != 0) {
      rapporti_accoda(buf, n, &usato, "L");
    }
  }
}



extern "C" void circle_pad_diag_uno(int dev, char *riga, unsigned n) {
  if (riga == NULL || n == 0) {
    return;
  }
  riga[0] = '\0';
  if (dev < 0 || dev >= MAX_USB_DEVICES) {
    return;
  }
  const struct pad_scheda *p = &pad_schede[dev];
  if (!p->c) {
    snprintf(riga, n, "posto %d: nessun pad registrato dall'avvio", dev + 1);
    return;
  }
  snprintf(riga, n,
           "posto %d: USB %04x:%04x versione %x.%02x (%s), interfaccia %02x-%02x-%02x, driver %s, descrittore HID %s, "
           "proprieta' 0x%02x, profilo %u, %d assi, %d croci, %d pulsanti, \"%s\"; %s, registrato %u volte (l'ultima a "
           "%u.%03u s), staccato %u volte",
           dev + 1, p->vid, p->pid, p->bcd >> 8, p->bcd & 0xffu, p->venditore, p->cls, p->sub, p->proto,
           p->driver != NULL ? p->driver : "?", p->desc ? "si'" : "no", p->proprieta, p->profilo, p->assi, p->croci,
           p->pulsanti, p->nome, p->collegato ? "collegato" : "staccato", p->volte, p->ms / 1000u, p->ms % 1000u, p->tolti);
}

extern "C" void circle_pad_diag(char *buf, unsigned n) {
  unsigned tot = pad_rapporti_n;
  unsigned quanti = tot < PAD_RAPPORTI ? tot : PAD_RAPPORTI;
  unsigned usato = 0;
  int collegati = 0, usati = 0;
  char pezzo[512];
  if (buf == NULL || n == 0) {
    return;
  }
  buf[0] = '\0';
  for (int i = 0; i < MAX_USB_DEVICES; i++) {
    usati += pad_schede[i].c != 0;
    collegati += pad_schede[i].c != 0 && pad_schede[i].collegato != 0;
  }
  snprintf(pezzo, sizeof(pezzo), "%d collegati, %d posti usati dall'avvio", collegati, usati);
  rapporti_accoda(buf, n, &usato, pezzo);
  for (int i = 0; i < MAX_USB_DEVICES; i++) {
    if (pad_schede[i].c) {
      rapporti_accoda(buf, n, &usato, "\n     ");
      circle_pad_diag_uno(i, pezzo, sizeof(pezzo));
      rapporti_accoda(buf, n, &usato, pezzo);
    }
  }
  snprintf(pezzo, sizeof(pezzo),
           "\n     i rapporti: %u diversi in tutto, gli ultimi %u (secondi, posto, pulsanti, croce o - se non ce n'e', i primi "
           "assi):",
           tot, quanti);
  rapporti_accoda(buf, n, &usato, pezzo);
  for (unsigned j = tot - quanti; j < tot; j++) {
    const struct pad_rapporto *r = &pad_rapporti[j % PAD_RAPPORTI];
    if ((j - (tot - quanti)) % 4 == 0) {
      rapporti_accoda(buf, n, &usato, "\n     ");
    }
    snprintf(pezzo, sizeof(pezzo), " %u.%03u %u %08x ", r->ms / 1000u, r->ms % 1000u, r->posto + 1, r->pulsanti);
    rapporti_accoda(buf, n, &usato, pezzo);
    if (r->croce < 0) {
      rapporti_accoda(buf, n, &usato, "-");
    } else {
      snprintf(pezzo, sizeof(pezzo), "%d", r->croce);
      rapporti_accoda(buf, n, &usato, pezzo);
    }
    for (int a = 0; a < r->nassi; a++) {
      snprintf(pezzo, sizeof(pezzo), a ? ",%d" : " %d", r->assi[a]);
      rapporti_accoda(buf, n, &usato, pezzo);
    }
  }
}





extern "C" unsigned long circle_memoria_libera(void) {
  return (unsigned long)CMemorySystem::Get()->GetHeapFreeSpace(HEAP_LOW);
}
























static volatile int usb_chiesta_dal_core1 = 0;
static volatile int usb_ferma_sul_core0 = 0;

extern "C" int circle_usb_presta(void) {
#ifdef ARM_ALLOW_MULTI_CORE
  unsigned long inizio;

  if (CMultiCoreSupport::ThisCore() == 0) {
    return 1;
  }
  usb_chiesta_dal_core1 = 1;
  DataMemBarrier();
  int dove_prima = bmc_dove;
  bmc_dove = DOVE_PRESTITO_USB;
  inizio = circle_get_ticks();
  while (!usb_ferma_sul_core0) {
    if (circle_get_ticks() - inizio > 2000000UL) {

      usb_chiesta_dal_core1 = 0;
      DataMemBarrier();
      bmc_dove = dove_prima;
      return 0;
    }
  }
  DataMemBarrier();
  bmc_dove = dove_prima;
#endif
  return 1;
}

extern "C" void circle_usb_restituisci(void) {
#ifdef ARM_ALLOW_MULTI_CORE
  if (CMultiCoreSupport::ThisCore() == 0) {
    return;
  }
  DataMemBarrier();
  usb_chiesta_dal_core1 = 0;
#endif
}












extern "C" void circle_usb_spegni_per_riavvio(void) {
  static_kernel->circle_usb_spegni_per_riavvio();
}

void CKernel::circle_usb_spegni_per_riavvio() {
#if RASPPI == 4
  const unsigned ms = mViceOptions.UsbSpegniRiavvio();
  if (ms == 0) {
    return;
  }
  if (!::circle_usb_presta()) {
    usblog_riga("usb_spegni_riavvio: il core 0 non presta la USB, porte accese");
    return;
  }
  usblog_riga("usb_spegni_riavvio: porte spente per %u ms prima del riavvio", ms);

  unsigned porte = 0;
  for (unsigned n = 8; n >= 1; n--) {
    CUSBStandardHub *hub =
        (CUSBStandardHub *)CDeviceNameService::Get()->GetDevice("uhub", n, FALSE);
    if (hub != 0) {
      porte += hub->PowerOffAllPorts();
    }
  }
  porte += mUSBHCII.PowerOffUSB3Ports();
  printf("[USB] usb_spegni_riavvio: %u porte spente, %u ms\n", porte, ms);
  circle_sleep((long)ms * 1000L);
#endif
}







extern "C" int circle_usb_spegni_ms(void) {
  return static_kernel->circle_usb_spegni_ms();
}

extern "C" void circle_usb_spegni_imposta(int ms) {
  static_kernel->circle_usb_spegni_imposta(ms);
}

int CKernel::circle_usb_spegni_ms() {
#if RASPPI == 4
  return (int)mViceOptions.UsbSpegniRiavvio();
#else
  return -1;
#endif
}

void CKernel::circle_usb_spegni_imposta(int ms) {
#if RASPPI == 4
  mViceOptions.SetUsbSpegniRiavvio(ms < 0 ? 0 : (unsigned)ms);
#else
  (void)ms;
#endif
}





extern "C" int circle_composito_50125(void) {
  return static_kernel->circle_composito_50125();
}

int CKernel::circle_composito_50125() {







#if RASPPI == 3 && (defined(RASPI_C64) || defined(RASPI_C128))
  return mViceOptions.Composito50125() ? 1 : 0;
#else
  return -1;
#endif
}

#if RASPPI == 4













static unsigned s_imod_primo_giro = 0;
static unsigned s_imod_ultimo_cambio = 0;
static int s_imod_fatto = 0;
#endif

void CKernel::UpdateUSBPlugAndPlay() {
  const boolean cambiato = mUSBHCII.UpdatePlugAndPlay();
#if RASPPI == 4
  if (!s_imod_fatto && g_nXHCIIMODIAvvio != XHCI_CONFIG_IMODI) {
    const unsigned ora = CTimer::GetClockTicks();
    if (s_imod_primo_giro == 0) {
      s_imod_primo_giro = ora != 0 ? ora : 1;
      s_imod_ultimo_cambio = s_imod_primo_giro;
    }
    if (cambiato) {
      s_imod_ultimo_cambio = ora;
    }
    const unsigned dal_primo = ora - s_imod_primo_giro;
    if ((dal_primo >= 3000000U && ora - s_imod_ultimo_cambio >= 1000000U) ||
        dal_primo >= 15000000U) {
      s_imod_fatto = 1;



      if (mUSBHCII.SetInterruptModeration(XHCI_CONFIG_IMODI)) {
        CLogger::Get()->Write("xhci", LogNotice,
            "IMOD %u us while the boot devices were found, now %u us "
            "(%u ms after the first USB pass)",
            g_nXHCIIMODIAvvio / 4, (unsigned)XHCI_CONFIG_IMODI / 4,
            dal_primo / 1000);
      } else {
        CLogger::Get()->Write("xhci", LogNotice,
            "IMOD not changed: no xHCI controller");
      }
    }
  }
#endif
  if (cambiato) {
    SetupUSBKeyboard();
    SetupUSBMouse();
    SetupUSBGamepads();



    mCambioUsbAudio = 1;
    DataMemBarrier();
  }
}







extern "C" {
volatile unsigned long bmc_giri[4] = {0, 0, 0, 0};

volatile unsigned long bmc_sid3_lavori = 0;
volatile int bmc_dove = 0;
volatile int bmc_scheda_in_uso = 0;
volatile int bmc_scheda_core0 = 0;








volatile int bmc_vice_partito = 0;
volatile int bmc_dopo_usb_da_scrivere = 0;
volatile int bmc_usb_pronta = 0;
volatile int bmc_core0_nella_scheda = 0;
const char *volatile bmc_core0_nella_scheda_cosa = nullptr;
volatile int bmc_lucchetto = 0;
volatile int bmc_blocco_scritto = 0;
const char *volatile bmc_scheda_cosa = nullptr;
const char *volatile bmc_scheda_file = nullptr;
volatile unsigned long bmc_scheda_da = 0;



volatile unsigned long bmc_scheda_settori = 0;



volatile int bmc_panico_core = 0;
extern char bmc_assert_testo[];
extern char bmc_assert_pila[];
extern const char *volatile bmc_smb_fase;



const char *volatile bmc_core0_dove = "avvio del kernel";
volatile int bmc_lampeggia = 0;
}

static const char *nome_dove(int d) {
  switch (d) {
  case DOVE_EMULA:        return "emulazione (tra due fotogrammi)";
  case DOVE_SINCRONIA:    return "fine fotogramma, sincronia";
  case DOVE_ATTESA:       return "attesa del tempo giusto (sleep)";
  case DOVE_DOPO:         return "dopo la sincronia (tasti, joystick, menu rapidi)";
  case DOVE_MENU:         return "menu aperto";
  case DOVE_SCHERMO:      return "presentazione dello schermo (scalatore)";
  case DOVE_PRESTITO_USB: return "attesa della USB dal core 0";
  case DOVE_PAUSA_SID:    return "brano del SID in pausa (ALT+P)";
  default:                return "non ancora partito";
  }
}

extern "C" void fbl_scatola_a_schermo(const char *const *righe, int n);
extern "C" unsigned bmc_ultime_righe(char *d, unsigned spazio);
extern "C" void fbl_scatola_via(void);








#define BLOCCO_NON_ANCORA 0
#define BLOCCO_SCRITTO 1
#define BLOCCO_ERRORE 2









static const char *nome_dove_en(int d) {
  switch (d) {
  case DOVE_EMULA:        return "emulation (between two frames)";
  case DOVE_SINCRONIA:    return "end of frame, sync";
  case DOVE_ATTESA:       return "waiting for the right time (sleep)";
  case DOVE_DOPO:         return "after the sync (keys, joystick, hotkeys)";
  case DOVE_MENU:         return "menu open";
  case DOVE_SCHERMO:      return "screen output (scaler)";
  case DOVE_PRESTITO_USB: return "waiting for the USB from core 0";
  case DOVE_PAUSA_SID:    return "SID tune paused (ALT+P)";
  default:                return "not started yet";
  }
}











#define BMC_ALIM_IGNOTA 0xFFFFFFFFU
static volatile unsigned s_bmc_alimentazione = BMC_ALIM_IGNOTA;
static volatile unsigned s_bmc_firmware = 0;

extern "C" unsigned bmc_alimentazione_chiedi(void) {
  CBcmPropertyTags Tags;
  TPropertyTagSimple Tag;
  Tag.nValue = 0;
  if (!Tags.GetTag(PROPTAG_GET_THROTTLED, &Tag, sizeof Tag, 4)) {
    return BMC_ALIM_IGNOTA;
  }
  return Tag.nValue;
}




extern "C" const char *bmc_web_modello_pi(void) { return CMachineInfo::Get()->GetMachineName(); }


extern "C" unsigned bmc_firmware_versione(void) {
  if (s_bmc_firmware == 0) {
    CBcmPropertyTags Tags;
    TPropertyTagSimple Tag;
    if (Tags.GetTag(PROPTAG_GET_FIRMWARE_REVISION, &Tag, sizeof Tag)) {
      s_bmc_firmware = Tag.nValue;
    }
  }
  return s_bmc_firmware;
}

extern "C" const char *bmc_alimentazione_it(unsigned v) {
  if (v == BMC_ALIM_IGNOTA) {
    return "non si sa";
  }
  if (v & (1U << 0)) {
    return "SOTTOTENSIONE ADESSO";
  }
  if (v & (1U << 16)) {
    return "sottotensione dall'accensione";
  }
  return "nessuna sottotensione";
}

static const char *bmc_alimentazione_en(unsigned v) {
  if (v == BMC_ALIM_IGNOTA) {
    return "unknown";
  }
  if (v & (1U << 0)) {
    return "UNDER-VOLTAGE NOW";
  }
  if (v & (1U << 16)) {
    return "under-voltage since boot";
  }
  return "no under-voltage";
}










static void bmc_alimentazione_aggiorna(void) {





  s_bmc_alimentazione = bmc_alimentazione_chiedi();
}

static void scatola_a_schermo(unsigned long ora, unsigned long fermo_da,
                              unsigned long suono_prima,
                              unsigned long schermo_prima, int blocco) {
  static char r[24][80];
  static const char *righe[24];
  int n = 0;
  const int dentro = bmc_scheda_in_uso > 0;

  snprintf(r[n++], sizeof(r[0]), "*** BMC64-NG HAS STOPPED ***");
  r[n++][0] = '\0';
  if (bmc_panico_core != 0) {
    snprintf(r[n++], sizeof(r[0]), "Circle panic on core %d",
             bmc_panico_core);
    if (bmc_assert_testo[0] != '\0') {
      snprintf(r[n++], sizeof(r[0]), "assert    : %.58s", bmc_assert_testo);
    }
  }
  snprintf(r[n++], sizeof(r[0]), "emulator  : core 1 stopped for %lu s",
           (ora - fermo_da) / 1000000UL);
  snprintf(r[n++], sizeof(r[0]), "where     : %.58s",
           nome_dove_en(bmc_dove));
  if (dentro) {
    const char *cosa = bmc_scheda_cosa;
    const char *file = bmc_scheda_file;
    snprintf(r[n++], sizeof(r[0]), "card      : BUSY for %lu ms, %lu sectors",
             (ora - bmc_scheda_da) / 1000UL, bmc_scheda_settori);
    snprintf(r[n++], sizeof(r[0]), "function  : %.20s",
             cosa != nullptr ? cosa : "?");
    snprintf(r[n++], sizeof(r[0]), "file      : %.58s",
             file != nullptr ? file : "-");
  } else {
    snprintf(r[n++], sizeof(r[0]), "card      : idle");
  }
  snprintf(r[n++], sizeof(r[0]), "cores 2, 3: +%lu and +%lu loops",
           bmc_giri[2] - suono_prima, bmc_giri[3] - schermo_prima);
  snprintf(r[n++], sizeof(r[0]), "lock      : %s, USB to core 1: %s",
           bmc_lucchetto == 0 ? "free"
                              : (bmc_lucchetto == 1 ? "core 0"
                                 : (bmc_lucchetto == 2 ? "core 1" : "other")),
           usb_chiesta_dal_core1 ? "yes" : "no");
  snprintf(r[n++], sizeof(r[0]), "power     : %s",
           bmc_alimentazione_en(s_bmc_alimentazione));
  snprintf(r[n++], sizeof(r[0]), "firmware  : %u", s_bmc_firmware);



  snprintf(r[n++], sizeof(r[0]), "%s",
           blocco == BLOCCO_SCRITTO ? "BLOCCO.TXT: written to the SD card"
           : blocco == BLOCCO_ERRORE ? "BLOCCO.TXT: WRITE ERROR"
           : dentro ? "BLOCCO.TXT: not written, the SD card is busy"
                    : "BLOCCO.TXT: being written...");
  r[n++][0] = '\0';
  snprintf(r[n++], sizeof(r[0]), "PLEASE HELP US FIX THIS BUG:");
  snprintf(r[n++], sizeof(r[0]),
           "photograph this screen and open an issue");
  snprintf(r[n++], sizeof(r[0]), "at github.com/lroby74/BMC64-NG/issues");
  snprintf(r[n++], sizeof(r[0]),
           "attaching BLOCCO*.TXT, BMC64-DIAG.TXT and");
  snprintf(r[n++], sizeof(r[0]),
           "PASSI*.TXT from the SD card: they tell us");
  snprintf(r[n++], sizeof(r[0]), "where it stopped, so we can fix it.");
  snprintf(r[n++], sizeof(r[0]), "Then switch off.");
  for (int i = 0; i < n; i++) {
    righe[i] = r[i];
  }
  fbl_scatola_a_schermo(righe, n);
}










static void bmc_panico(void) {
  const unsigned c = CMultiCoreSupport::ThisCore();
  if (c == 0) {
    return;
  }
  bmc_panico_core = (int)c;
  DataSyncBarrier();
  for (;;) {
    asm volatile("wfe");
  }
}









static volatile unsigned s_bmc_temperatura = 0;
static volatile unsigned s_bmc_arm_hz = 0;









static unsigned bmc_v3d_misurata_mhz(void) {
  CBcmPropertyTags Tags;
  TPropertyTagClockRate Tag;
  Tag.nClockId = 5;
  if (Tags.GetTag(PROPTAG_GET_CLOCK_RATE_MEASURED, &Tag, sizeof Tag, 4) &&
      Tag.nRate != 0) {
    return Tag.nRate / 1000000;
  }
  return CMachineInfo::Get()->GetClockRate(5) / 1000000;
}






static volatile unsigned s_bmc_arm_misurata_mhz = 0;
static unsigned bmc_arm_misurata_mhz(void) {
  CBcmPropertyTags Tags;
  TPropertyTagClockRate Tag;
  Tag.nClockId = CLOCK_ID_ARM;
  if (Tags.GetTag(PROPTAG_GET_CLOCK_RATE_MEASURED, &Tag, sizeof Tag, 4) &&
      Tag.nRate != 0) {
    return Tag.nRate / 1000000;
  }
  return 0;
}
extern "C" unsigned bmc_arm_misurata_mhz_ultima(void) { return s_bmc_arm_misurata_mhz; }
extern "C" unsigned bmc_alimentazione_ultima(void) { return s_bmc_alimentazione; }























































































































static void bmc_sensori_aggiorna(void) {
  static unsigned long letti = 0;
  const unsigned long ora = circle_get_ticks();
#if RASPPI >= 3
  bmc_ventola_se_cambiata();
#endif
  if (letti != 0 && ora - letti < 1000000UL) {
    return;
  }
  letti = ora;
#if RASPPI >= 3



  {
    const unsigned milli = bmc_temperatura_milli();
    s_bmc_temperatura = (milli + 500) / 1000;
    if (milli != 0) {
      s_ventola_milli = milli;
    }
    bmc_ventola_aggiorna(milli);


    if (!s_ventola_attiva && CKernelOptions::Get()->GetGPIOFanPin() != 0) {
      CCPUThrottle::Get()->Update();



    }
  }
#else
  s_bmc_temperatura = CCPUThrottle::Get()->GetTemperature();
#endif
  s_bmc_arm_hz = CMachineInfo::Get()->GetClockRate(CLOCK_ID_ARM);

  s_bmc_core_mhz = CMachineInfo::Get()->GetClockRate(CLOCK_ID_CORE) / 1000000;



  static unsigned v3d_giri = 0;
  if (v3d_giri++ % 10 == 0 || s_bmc_v3d_mhz == 0) {
    s_bmc_v3d_mhz = bmc_v3d_misurata_mhz();
    bmc_alimentazione_aggiorna();
    s_bmc_arm_misurata_mhz = bmc_arm_misurata_mhz();
  }
}

static void cane_da_guardia(void) {
  static unsigned long controllato = 0;
  static unsigned long giri_visti = 0;
  static unsigned long fermo_da = 0;
  static unsigned long suono_prima = 0, schermo_prima = 0;
  static unsigned long settori_visti = 0;
  static int scritto = 0;
  static int a_schermo = 0;




  if (!BMC64_SCATOLA_NERA) {
    return;
  }
  unsigned long ora = circle_get_ticks();

  if (ora - controllato < 1000000UL) {
    return;
  }
  controllato = ora;
  const int panico = bmc_panico_core != 0;








  if (!panico && bmc_dove == DOVE_MENU) {
    giri_visti = bmc_giri[1];
    fermo_da = ora;
    scritto = 0;
    if (a_schermo) {
      a_schermo = 0;
      bmc_lampeggia = 0;
      fbl_scatola_via();
    }
    return;
  }
  if (!panico && bmc_giri[1] != giri_visti) {
    giri_visti = bmc_giri[1];
    fermo_da = ora;
    suono_prima = bmc_giri[2];
    schermo_prima = bmc_giri[3];
    scritto = 0;
    if (a_schermo) {
      a_schermo = 0;
      bmc_lampeggia = 0;
      fbl_scatola_via();
    }
    return;
  }









  unsigned long settori = bmc_scheda_settori;
  if (!panico && settori != settori_visti) {
    settori_visti = settori;
    if (bmc_scheda_in_uso) {
      fermo_da = ora;
      scritto = 0;
      if (a_schermo) {
        a_schermo = 0;
        bmc_lampeggia = 0;
        fbl_scatola_via();
      }
      return;
    }
  }






  if (panico) {
    if (fermo_da == 0) {
      fermo_da = ora;
    }
  } else if (giri_visti == 0) {
    if (!bmc_vice_partito) {
      return;
    }
    if (fermo_da == 0) {
      fermo_da = ora;
      return;
    }
    if (ora - fermo_da < 20000000UL) {
      return;
    }
  } else if (ora - fermo_da < 10000000UL) {
    return;
  }
  if (!a_schermo) {
    a_schermo = 1;
    bmc_lampeggia = 1;
    scatola_a_schermo(ora, fermo_da, suono_prima, schermo_prima,
                      BLOCCO_NON_ANCORA);
  }
  if (scritto) {
    return;
  }



  bmc_scheda_core0 = 1;
  DataMemBarrier();
  if (bmc_scheda_in_uso) {
    bmc_scheda_core0 = 0;
    DataMemBarrier();
    return;
  }
  static char t[6144];
  int n = snprintf(t, sizeof(t),
      "LA MACCHINA SI E' FERMATA.\r\n"
      "Lo scrive il core 0, che e' ancora vivo: il core 1 (l'emulatore)\r\n"
      "non avanza piu'. Se la macchina e' ripartita da sola era solo\r\n"
      "un'attesa lunga, e PASSI.TXT lo dice.\r\n\r\n"
      "ora dall'accensione : %lu ms\r\n"
      "fermo da            : %lu ms\r\n"
      "dove era il core 1  : %s (%d)\r\n"
      "giri del core 1     : %lu\r\n"
      "core 2 (suono)      : %lu giri, +%lu da quando il core 1 e' fermo\r\n"
      "core 3 (schermo)    : %lu giri, +%lu da quando il core 1 e' fermo\r\n"
      "lucchetto di Circle : %s\r\n"
      "USB chiesta dal c.1 : %s\r\n"
      "alimentazione       : %s (0x%08x)\r\n"
      "firmware            : %u\r\n",
      ora / 1000, (ora - fermo_da) / 1000,
      nome_dove(bmc_dove), bmc_dove, giri_visti,
      bmc_giri[2], bmc_giri[2] - suono_prima,
      bmc_giri[3], bmc_giri[3] - schermo_prima,
      bmc_lucchetto == 0 ? "libero"
                         : (bmc_lucchetto == 1 ? "preso dal core 0"
                            : (bmc_lucchetto == 2 ? "preso dal core 1"
                               : "preso da un altro core")),
      usb_chiesta_dal_core1 ? "si" : "no",
      bmc_alimentazione_it(s_bmc_alimentazione), s_bmc_alimentazione,
      s_bmc_firmware);
  if (n > 0 && n < (int)sizeof(t) - 256 && panico &&
      bmc_assert_testo[0] != '\0') {
    n += snprintf(t + n, sizeof(t) - n, "ASSERT FALLITO      : %s\r\n",
                  bmc_assert_testo);



    if (bmc_assert_pila[0] != '\0' && n < (int)sizeof(t) - 160) {
      n += snprintf(t + n, sizeof(t) - n, "pila dell'assert    : %s\r\n",
                    bmc_assert_pila);
    }
  }
  if (n > 0 && n < (int)sizeof(t) - 128 && bmc_smb_fase != nullptr) {
    n += snprintf(t + n, sizeof(t) - n, "condivisione        : %s\r\n",
                  (const char *)bmc_smb_fase);
  }


  if (n > 0 && n < (int)sizeof(t) - 64) {
    n += snprintf(t + n, sizeof(t) - n, "%s\r\nle ultime righe stampate "
                  "(ms dall'accensione, core):\r\n",
                  giri_visti == 0 ? "\r\nNESSUN FOTOGRAMMA ANCORA: fermo "
                                    "nell'avvio del VICE.\r\n" : "");
    if (n < (int)sizeof(t)) {
      n += (int)bmc_ultime_righe(t + n, (unsigned)(sizeof(t) - n));
    }
  }


  if (panico && n > 0 && n < (int)sizeof(t) - 128) {
    static char reg[LOGGER_BUFSIZE];
    n += snprintf(t + n, sizeof(t) - n,
                  "\r\nPANICO DI CIRCLE SUL CORE %d. Gli ultimi messaggi "
                  "di Circle:\r\n", bmc_panico_core);
    const int m = CLogger::Get()->Read(reg, sizeof(reg), FALSE);
    for (int i = m > 1800 ? m - 1800 : 0;
         i < m && n < (int)sizeof(t) - 3; i++) {
      const char ch = reg[i];
      if (ch == '\n') {
        t[n++] = '\r';
        t[n++] = '\n';
      } else if (ch >= 32 && ch < 127) {
        t[n++] = ch;
      }
    }
  }
  FIL fb;
  int esito = BLOCCO_ERRORE;
  if (f_open(&fb, "/BLOCCO.TXT", FA_WRITE | FA_CREATE_ALWAYS) == FR_OK) {
    UINT scritti = 0;
    const UINT quanti =
        (UINT)(n < (int)sizeof(t) ? n : (int)sizeof(t) - 1);
    if (f_write(&fb, t, quanti, &scritti) == FR_OK && scritti == quanti) {
      esito = BLOCCO_SCRITTO;
    }
    if (f_close(&fb) != FR_OK) {
      esito = BLOCCO_ERRORE;
    }
  }








  {
    static char d[1300];
    int k = snprintf(d, sizeof(d),
                     "\r\n*** BMC64 STOPPED: %s (guardiano, BLOCCO.TXT) ***\r\n"
                     "    fermo da %lu ms, dove: %s\r\n"
                     "    alimentazione: %s (0x%08x), firmware %u\r\n",
                     panico ? "panico di Circle" : "l'emulatore non avanza",
                     (ora - fermo_da) / 1000, nome_dove(bmc_dove),
                     bmc_alimentazione_it(s_bmc_alimentazione),
                     s_bmc_alimentazione, s_bmc_firmware);
    const int coda = n < 900 ? n : 900;
    int da = n - coda;
    while (da < n && da > 0 && t[da - 1] != '\n') {
      da++;
    }
    if (k > 0 && k + (n - da) < (int)sizeof(d)) {
      memcpy(d + k, t + da, (size_t)(n - da));
      k += n - da;
    }
    FIL fd;
    if (k > 0 && f_open(&fd, bmc_diag_nome(), FA_WRITE | FA_OPEN_APPEND) == FR_OK) {
      UINT scritti = 0;
      f_write(&fd, d, (UINT)k, &scritti);
      f_close(&fd);
    }
  }
  DataMemBarrier();
  bmc_scheda_core0 = 0;
  DataMemBarrier();
  scritto = 1;
  bmc_blocco_scritto = 1;

  scatola_a_schermo(ora, fermo_da, suono_prima, schermo_prima, esito);
}



extern "C" int sid_coda_aiuta(int core, int limite) __attribute__((weak));
extern "C" int sid_coda_aperta_ora(void) __attribute__((weak));



extern "C" int bmc_core0_lavoro(void) __attribute__((weak));

ViceApp::TShutdownMode CKernel::Run(void) {

  bmc_core0_dove = "Run: tastiera, mouse, gamepad USB";
  SetupUSBKeyboard();
  SetupUSBMouse();
  SetupUSBGamepads();
  bmc_core0_dove = "ciclo della guardia";

  emu_set_demo_mode(mViceOptions.DemoEnabled());

#ifndef ARM_ALLOW_MULTI_CORE
  mUSBPlugAndPlayTask = new USBPlugAndPlayTask(this);
  mEmulatorCore->LaunchEmulator(mTimingOption);
#else
  // This core will do nothing but service interrupts from
  // usb or gpio.
  printf("Core 0 idle\n");

  while(1) {
      cane_da_guardia();
      bmc_sensori_aggiorna();
      {
        static unsigned long lampo = 0;
        static bool acceso = false;
        if (bmc_lampeggia) {
          const unsigned long adesso = circle_get_ticks();
          if (adesso - lampo >= 100000UL) {
            lampo = adesso;
            acceso = !acceso;
            if (acceso) {
              mActLED.On();
            } else {
              mActLED.Off();
            }
          }
        } else if (acceso) {
          acceso = false;
          mActLED.Off();
        }
      }




      if (usb_chiesta_dal_core1) {
        usb_ferma_sul_core0 = 1;
        DataMemBarrier();
        asm("wfi");
        continue;
      }
      usb_ferma_sul_core0 = 0;
      DataMemBarrier();

      UpdateUSBPlugAndPlay();


      UpdateKeyboardLEDs();
      if (bmc_core0_lavoro != nullptr && bmc_core0_lavoro()) {
        asm volatile("wfe" ::: "memory");
        continue;
      }







      if (sid_coda_aperta_ora != nullptr && sid_coda_aperta_ora()) {
        const unsigned long inizio_coda = circle_get_ticks();
        while (!usb_chiesta_dal_core1 && sid_coda_aperta_ora() &&
               circle_get_ticks() - inizio_coda < 10000UL) {
          if (!sid_coda_aiuta(0, 64)) {
            asm volatile("wfe" ::: "memory");
          }
        }
        continue;
      }
      asm("wfi");
  }

#endif
  return ShutdownHalt;
}

void CKernel::ScanKeyboard() {
  int ui_activated = emu_is_ui_activated();

  int restore = gpioPins[GPIO_KBD_RESTORE_INDEX]->Read();
  // For restore, there is no public API that triggers it so we will


  if (restore == LOW && kbdRestoreState == HIGH) {
     emu_key_pressed(restore_key_sym);
  } else if (restore == HIGH && kbdRestoreState == LOW) {
     emu_key_released(restore_key_sym);
  }
  kbdRestoreState = restore;

  // Keyboard scan
  for (int kbdPA = 0; kbdPA < 8; kbdPA++) {
    gpioPins[kbdPA]->SetMode(GPIOModeOutput);
    gpioPins[kbdPA]->Write(LOW);
    circle_sleep(10);
    for (int kbdPB = 0; kbdPB < 8; kbdPB++) {
      // Read PB line
      int val = gpioPins[kbdPB + 8]->Read();

      // My PA/PB to keycode matrix is transposed and I'm too lazy to fix
      // it. Just swap PB and PA here for the keycode lookup.
      long keycode = kbdMatrixKeyCodes[kbdPB][kbdPA];

      if (ui_activated) {
        if (val == LOW && kbdMatrixStates[kbdPA][kbdPB] == HIGH) {
          if (keycode == KEYCODE_LeftShift) {
             uiLeftShift = true;
          } else if (keycode == KEYCODE_RightShift) {
             uiRightShift = true;
          }

          if (keycode == KEYCODE_Right && (uiLeftShift || uiRightShift)) {
             emu_key_pressed(KEYCODE_Left);
          } else if (keycode == KEYCODE_Down && (uiLeftShift || uiRightShift)) {
             emu_key_pressed(KEYCODE_Up);
          } else {
             emu_key_pressed(keycode);
          }
        } else if (val == HIGH && kbdMatrixStates[kbdPA][kbdPB] == LOW) {
          if (keycode == KEYCODE_LeftShift) {
             uiLeftShift = false;
          } else if (keycode == KEYCODE_RightShift) {
             uiRightShift = false;
          }
          if (keycode == KEYCODE_Right && (uiLeftShift || uiRightShift)) {
             emu_key_released(KEYCODE_Left);
          } else if (keycode == KEYCODE_Down && (uiLeftShift || uiRightShift)) {
             emu_key_released(KEYCODE_Up);
          } else {
             emu_key_released(keycode);
          }
        }
      } else {
        // TODO: Need to watch out for key combos here.  Hook into
        // the handle functions directly in kbd.c so we can invoke the
        // same hotkey funcs.
        if (val == LOW && kbdMatrixStates[kbdPA][kbdPB] == HIGH) {
          const int prima633 = emu_due_cursori;
          emu_due_cursori = kbdMatrixStates[1][7] == LOW || kbdMatrixStates[6][4] == LOW ? 3 : 1;
          emu_key_pressed(keycode);
          emu_due_cursori = prima633;
        } else if (val == HIGH && kbdMatrixStates[kbdPA][kbdPB] == LOW) {
          if (keycode == KEYCODE_LeftShift) {
             uiLeftShift = false;
          } else if (keycode == KEYCODE_RightShift) {
             uiRightShift = false;
          }
          emu_key_released(keycode);
        }
      }
      kbdMatrixStates[kbdPA][kbdPB] = val;
    }
    gpioPins[kbdPA]->SetMode(GPIOModeInputPullUp);
  }
}

// Read joystick state.
// If gpioConfig is 0, the NavButtons+Joys config is used where pins can
// be grounded.
// If gpioConfig is 1, the Keyboard+Joys PCB config is used (where
// selector is used to drive pins low instead of GND).
// If gpioConfig is 2, the Waveshare HAT layout is used.


static int porta_del_banco_gpio(int dispositivo) {
  for (int i = 0; i < MAX_JOY_PORTS; i++) {
    if (joydevs[i].device == dispositivo) {
      return joydevs[i].port;
    }
  }
  return 0;
}


static int js_prev_0[5] = {HIGH, HIGH, HIGH, HIGH, HIGH};
static int js_prev_1[5] = {HIGH, HIGH, HIGH, HIGH, HIGH};

void CKernel::ReadJoystick(int device, int gpioConfig) {
  int *js_prev;
  CGPIOPin **js_pins = NULL;
  CGPIOPin *js_selector = NULL;
  int port = 0;
  int devd = 0;
  int ui_activated = emu_is_ui_activated();

  // If ui is activated, don't bail if port assignment can't be done
  // since the event will always go to the ui. We want the joystick to
  // function in the ui even if the control port is not assigned to be
  // gpio.
  if (device == 0) {
    if ((port = porta_del_banco_gpio(JOYDEV_GPIO_0)) != 0) {
      devd = JOYDEV_GPIO_0;
    } else if (!ui_activated) {
      return;
    }

    js_prev = js_prev_0;
    switch (gpioConfig) {
       case GPIO_CONFIG_NAV_JOY:
          js_pins = config_0_joystickPins1;
          break;
       case GPIO_CONFIG_KYB_JOY:
          js_selector = gpioPins[GPIO_JS1_SELECT_INDEX];
          js_pins = config_1_joystickPins1;
          break;
       case GPIO_CONFIG_WAVESHARE:
          js_pins = config_2_joystickPins;
          break;
       case GPIO_CONFIG_USERPORT:
          js_pins = config_3_joystickPins1;
          break;
       default:
         assert(false);
    }
  } else {
    if ((port = porta_del_banco_gpio(JOYDEV_GPIO_1)) != 0) {
      devd = JOYDEV_GPIO_1;
    } else if (!ui_activated) {
      return;
    }

    js_prev = js_prev_1;
    switch (gpioConfig) {
       case GPIO_CONFIG_NAV_JOY:
         js_pins = config_0_joystickPins2;
         break;
       case GPIO_CONFIG_KYB_JOY:
         js_selector = gpioPins[GPIO_JS2_SELECT_INDEX];
         js_pins = config_1_joystickPins2;
         break;
       case GPIO_CONFIG_USERPORT:
          js_pins = config_3_joystickPins2;
          break;
       default:
         assert(false);
    }
  }

  if (gpioConfig == 1) {
    // Drive the select pin low. Don't leave this routine
    // before setting it as input-pullup again.
    js_selector->SetMode(GPIOModeOutput);
    js_selector->Write(LOW);
    circle_sleep(10);
  }

  int js_up = js_pins[JOY_UP]->Read();
  int js_down = js_pins[JOY_DOWN]->Read();
  int js_left = js_pins[JOY_LEFT]->Read();
  int js_right = js_pins[JOY_RIGHT]->Read();
  int js_fire = js_pins[JOY_FIRE]->Read();
  int js_potx = gpioConfig == 2 ? js_pins[JOY_POTX]->Read() : HIGH;
  int js_poty = gpioConfig == 2 ? js_pins[JOY_POTY]->Read() : HIGH;

  if (ui_activated) {
    if (js_up == LOW && js_prev[JOY_UP] != LOW) {
      emu_ui_key_interrupt(KEYCODE_Up, 1);
    } else if (js_up != LOW && js_prev[JOY_UP] == LOW) {
      emu_ui_key_interrupt(KEYCODE_Up, 0);
    }

    if (js_down == LOW && js_prev[JOY_DOWN] != LOW) {
      emu_ui_key_interrupt(KEYCODE_Down, 1);
    } else if (js_down != LOW && js_prev[JOY_DOWN] == LOW) {
      emu_ui_key_interrupt(KEYCODE_Down, 0);
    }

    if (js_left == LOW && js_prev[JOY_LEFT] != LOW) {
      emu_ui_key_interrupt(KEYCODE_Left, 1);
    } else if (js_left != LOW && js_prev[JOY_LEFT] == LOW) {
      emu_ui_key_interrupt(KEYCODE_Left, 0);
    }

    if (js_right == LOW && js_prev[JOY_RIGHT] != LOW) {
      emu_ui_key_interrupt(KEYCODE_Right, 1);
    } else if (js_right != LOW && js_prev[JOY_RIGHT] == LOW) {
      emu_ui_key_interrupt(KEYCODE_Right, 0);
    }

    if (js_fire == LOW && js_prev[JOY_FIRE] != LOW) {
      emu_ui_key_interrupt(KEYCODE_Return, 1);
    } else if (js_fire != LOW && js_prev[JOY_FIRE] == LOW) {
      emu_ui_key_interrupt(KEYCODE_Return, 0);
    }
    js_prev[JOY_UP] = js_up;
    js_prev[JOY_DOWN] = js_down;
    js_prev[JOY_LEFT] = js_left;
    js_prev[JOY_RIGHT] = js_right;
    js_prev[JOY_FIRE] = js_fire;
    // not necessary to remember pot values as they are not used for ui
  } else {
    emu_joy_interrupt_abs(port, devd,
                          js_up == LOW,
                          js_down == LOW,
                          js_left == LOW,
                          js_right == LOW,
                          js_fire == LOW,
                          js_potx == LOW,
                          js_poty == LOW);
  }

  if (gpioConfig == 1) {
     js_selector->SetMode(GPIOModeInputPullUp);
  }
}

void CKernel::ReadCustomGPIO() {
  int i;
  unsigned int bank;
  unsigned int func;
  int value;

  int js_up_1 = HIGH;
  int js_down_1 = HIGH;
  int js_left_1 = HIGH;
  int js_right_1 = HIGH;
  int js_fire_1 = HIGH;
  int js_potx_1 = HIGH;
  int js_poty_1 = HIGH;

  int js_up_2 = HIGH;
  int js_down_2 = HIGH;
  int js_left_2 = HIGH;
  int js_right_2 = HIGH;
  int js_fire_2 = HIGH;
  int js_potx_2 = HIGH;
  int js_poty_2 = HIGH;

  int ui_activated = emu_is_ui_activated();
  int port_is_gpio_joy[2] = {0,0};

  for (i = 0 ; i < NUM_GPIO_PINS; i++) {
    bank = gpio_bindings[i] >> 8;
    func = gpio_bindings[i] & 0xFF;
    if (bank > 0) {
      // This is for a joystick bank
      value = gpioPins[i]->Read();
      if (ui_activated) {
        if (value == LOW && gpio_prev_state[i] != LOW) {
          emu_ui_key_interrupt(func_to_keycode(func), 1);
        } else if (value != LOW && gpio_prev_state[i] == LOW) {
          emu_ui_key_interrupt(func_to_keycode(func), 0);
        }
        gpio_prev_state[i] = value;
      } else {
        int dev_match = bank == 1 ? JOYDEV_GPIO_0 : JOYDEV_GPIO_1;


        const int porta_vera = porta_del_banco_gpio(dev_match);
        if (porta_vera == 0) {
          continue;
        }
        const int port = bank == 1 ? 1 : 2;

        port_is_gpio_joy[port-1] = porta_vera;

        switch (func) {
          case BTN_ASSIGN_UP:
            if (port == 1) {
              js_up_1 &= value;
            } else {
              js_up_2 &= value;
            }
            break;
          case BTN_ASSIGN_DOWN:
            if (port == 1) {
              js_down_1 &= value;
            } else {
              js_down_2 &= value;
            }
            break;
          case BTN_ASSIGN_LEFT:
            if (port == 1) {
              js_left_1 &= value;
            } else {
              js_left_2 &= value;
            }
            break;
          case BTN_ASSIGN_RIGHT:
            if (port == 1) {
              js_right_1 &= value;
            } else {
              js_right_2 &= value;
            }
            break;
          case BTN_ASSIGN_FIRE:
            if (port == 1) {
              js_fire_1 &= value;
            } else {
              js_fire_2 &= value;
            }
            break;
          case BTN_ASSIGN_POTX:
            if (port == 1) {
              js_potx_1 &= value;
            } else {
              js_potx_2 &= value;
            }
            break;
          case BTN_ASSIGN_POTY:
            if (port == 1) {
              js_poty_1 &= value;
            } else {
              js_poty_2 &= value;
            }
            break;
          }
        }
      } else {
        int debounced = ReadDebounced(i);
        if (debounced == BTN_PRESS) {
          exec_button_func(func, 1, ui_activated);
        } else if (debounced == BTN_RELEASE) {
          exec_button_func(func, 0, ui_activated);
        }
     }
   }

   // Only send a value if there was a device match
   // The device here doesn't really matter.
   if (port_is_gpio_joy[0]) {
      emu_joy_interrupt_abs(port_is_gpio_joy[0], JOYDEV_GPIO_0,
                         js_up_1 == LOW,
                         js_down_1 == LOW,
                         js_left_1 == LOW,
                         js_right_1 == LOW,
                         js_fire_1 == LOW,
                         js_potx_1 == LOW,
                         js_poty_1 == LOW);
   }

   // The device here doesn't really matter.
   if (port_is_gpio_joy[1]) {
      emu_joy_interrupt_abs(port_is_gpio_joy[1], JOYDEV_GPIO_1,
                         js_up_2 == LOW,
                         js_down_2 == LOW,
                         js_left_2 == LOW,
                         js_right_2 == LOW,
                         js_fire_2 == LOW,
                         js_potx_2 == LOW,
                         js_poty_2 == LOW);
   }
}



static int userport_ddr_messo = -1;

// Configure user port DDR
void CKernel::SetupUserport() {
  // Unless enable_gpio_outputs is true, this will have no effect. Menu item
  // should reflect this.
  if (circle_gpio_outputs_enabled()) {
    uint8_t ddr = circle_get_userport_ddr();
    uint8_t value = circle_get_userport();
    for (int i = 0; i < 8; i++) {
      uint8_t bit_pos = 1<<i;
      uint8_t ddr_value = ddr & bit_pos;
      if (userport_ddr_messo >= 0 && ((userport_ddr_messo ^ ddr) & bit_pos) == 0) {
        continue;
      }
      if (ddr_value) {

        config_3_userportPins[i]->Write((value & bit_pos) ? HIGH : LOW);
        config_3_userportPins[i]->SetMode(GPIOModeOutput, FALSE);
      } else {
        config_3_userportPins[i]->SetMode(GPIOModeInputPullUp);
      }
    }
    userport_ddr_messo = ddr;
  }
}

// Read input pins and send to output pins
void CKernel::ReadWriteUserport() {
  // Unless enable_gpio_outputs is true, this will have no effect. Menu item
  // should reflect this.
  if (circle_gpio_outputs_enabled()) {
    uint8_t ddr = circle_get_userport_ddr();
    uint8_t value = circle_get_userport();
    uint8_t new_value = 0;
    for (int i = 0; i < 8; i++) {
      uint8_t bit_pos = 1<<i;
      uint8_t ddr_value = ddr & bit_pos;
      uint8_t data_value = value & bit_pos;
      if (ddr_value) {
        // output bit
        config_3_userportPins[i]->Write(data_value ? HIGH : LOW);
        new_value |= data_value;
      } else {
        // input bit
        if (config_3_userportPins[i]->Read() == HIGH) {
          new_value |= bit_pos;
        }
      }
    }
    circle_set_userport(new_value);
  }
}

void CKernel::circle_sleep(long delay) { mTimer.SimpleusDelay(delay); }


























extern "C" unsigned long bmc_tempo_us(void) {
#if AARCH == 64
  InstructionSyncBarrier();
  u64 conta, frequenza;
  asm volatile("mrs %0, CNTPCT_EL0" : "=r"(conta));
  asm volatile("mrs %0, CNTFRQ_EL0" : "=r"(frequenza));
  u64 us = (conta / frequenza) * 1000000ULL +
           (conta % frequenza) * 1000000ULL / frequenza;
#else
  u64 us = CTimer::GetClockTicks64();
#endif






  return (unsigned long)us;
}

unsigned long CKernel::circle_get_ticks() { return bmc_tempo_us(); }

// Called from VICE: Core 1
int CKernel::circle_sound_init(const char *param, int *speed, int *fragsize,
                               int *fragnr, int *channels) {

  *speed = (int)mSoundSampleRate;
  *fragsize = FRAG_SIZE;
  *fragnr = NUM_FRAGS;
  mNumSoundChannels = *channels;
  raspi_snd_canali = (unsigned)*channels;














  if (mViceSound && raspi_snd_dev == 3 && mCanaliAperti == *channels &&
      mViceSound->PlaybackActive()) {
     raspi_snd_restart = 2;
     raspi_snd_restarts++;
     return 0;
  }




  if (mViceSound && raspi_snd_dev == 3 && mCanaliAperti != *channels &&
      mViceSound->PlaybackActive() && mViceSound->CambiaCanali(*channels)) {
     mCanaliAperti = *channels;
     raspi_snd_restart = 3;
     raspi_snd_restarts++;
     return 0;
  }

  // NOTE: We init sound after boot is complete to avoid an initial
  // sound sync issue if a cartridge is attached. But if it's already
  // initialised, cancel and restart here in case channels has changed.
  if (mViceSound) {
     mViceSound->CancelPlayback();















     unsigned attesa_inizio = mTimer.GetClockTicks();
     while (mViceSound->PlaybackActive() &&
            mTimer.GetClockTicks() - attesa_inizio < 1000000) {
       CScheduler::Get()->Yield();
       mTimer.SimpleusDelay(1000);
     }



     if (mViceSound->PlaybackActive()) {
       raspi_snd_restart = -2;
     } else {
       const int e_il_dac = raspi_snd_dev == 3;
       const int prestata = e_il_dac ? circle_usb_presta() : 1;
       raspi_snd_restart =
           prestata && mViceSound->Playback(vol_percent_to_vchiq(mVolume),
                                mNumSoundChannels) ? 1 : 0;
       if (e_il_dac) {
         circle_usb_restituisci();
       }
       mCanaliAperti = mNumSoundChannels;
     }
     raspi_snd_restarts++;
  }
  return 0;
}





extern "C" __attribute__((weak)) int radio_flusso_riempi(int16_t *pbuf, unsigned nr, int canali, unsigned frequenza) {
  (void)pbuf;
  (void)nr;
  (void)canali;
  (void)frequenza;
  return 0;
}

extern "C" void bmc_riverbero_suono(int16_t *p, unsigned n, int canali, unsigned hz);

// Called from VICE: Core 1
int CKernel::circle_sound_write(int16_t *pbuf, size_t nr) {

  radio_flusso_riempi(pbuf, (unsigned)nr, (int)mNumSoundChannels, (unsigned)mSoundSampleRate);
  bmc_riverbero_suono(pbuf, (unsigned)nr, (int)mNumSoundChannels, (unsigned)mSoundSampleRate);





  {
    unsigned p = raspi_snd_picco;
    unsigned ps = raspi_snd_picco_sx, pd = raspi_snd_picco_dx;



    const bool due = mNumSoundChannels == 2;
    size_t i;

    for (i = 0; i < nr; i++) {
      int v = pbuf[i];
      unsigned a = (unsigned)(v < 0 ? -v : v);

      if (a > p) {
        p = a;
      }
      if ((!due || (i & 1) == 0) && a > ps) {
        ps = a;
      }
      if ((!due || (i & 1) == 1) && a > pd) {
        pd = a;
      }
    }
    raspi_snd_picco = p;
    raspi_snd_picco_sx = ps;
    raspi_snd_picco_dx = pd;
  }
  raspi_snd_dal_vice += nr;
  if (mViceSound) {



    raspi_snd_written += nr;
    return mViceSound->AddChunk(pbuf, nr);
  }
  return 0;
}

void CKernel::circle_sound_close(void) {
  // Nothing to do here since we never actually close vc4.
}

int CKernel::circle_sound_suspend(void) { return 0; }

int CKernel::circle_sound_resume(void) { return 0; }








static volatile unsigned long snd_pieno_fino = 0;

void circle_sound_banco_blocca(int millisecondi) {
  if (millisecondi <= 0) {



    snd_pieno_fino = (unsigned long)-1;
    printf("[SND] il dispositivo audio si dichiara pieno PER SEMPRE\n");
    return;
  }
  snd_pieno_fino = circle_get_ticks() + (unsigned long)millisecondi * 1000UL;
  printf("[SND] il dispositivo audio si dichiara pieno per %d ms\n",
         millisecondi);
}

int CKernel::circle_sound_bufferspace(void) {
  if (snd_pieno_fino != 0) {
    if (circle_get_ticks() < snd_pieno_fino) {
      return 0;
    }
    snd_pieno_fino = 0;
    printf("[SND] il dispositivo audio si e' sbloccato\n");
  }
  if (mViceSound) {
    raspi_snd_space = mViceSound->BufferSpaceSamples();





    if (raspi_snd_space >= FRAG_SIZE * NUM_FRAGS) {
      if (!snd_era_a_secco) {
        snd_era_a_secco = true;
        raspi_snd_vuoti++;
      }
    } else {
      snd_era_a_secco = false;
    }
    return raspi_snd_space;
  }
  return FRAG_SIZE * NUM_FRAGS;
}

void CKernel::circle_yield(void) { CScheduler::Get()->Yield(); }

void CKernel::MouseStatusHandler(unsigned nButtons, int deltaX, int deltaY,
                                 int nWheelMove, void *pContext) {
  unsigned posto = *(unsigned *)pContext;
  if (posto >= MAX_USB_DEVICES) {
    return;
  }
  if (mouse_pannello[posto] && (nButtons & ~7U) != 0) {
    nButtons |= MOUSE_BUTTON_LEFT;
  }

  unsigned prev_buttons = 0;
  for (unsigned i = 0; i < MAX_USB_DEVICES; i++) {
    prev_buttons |= mouse_button_states[i];
  }
  mouse_button_states[posto] = nButtons;
  unsigned nButtons_uniti = 0;
  for (unsigned i = 0; i < MAX_USB_DEVICES; i++) {
    nButtons_uniti |= mouse_button_states[i];
  }
  nButtons = nButtons_uniti;




  if (ui_mouse_rapporto(&nButtons, &prev_buttons, deltaX, deltaY, nWheelMove)) {
    return;
  }



  emu_spinner_mouse(nButtons, nWheelMove);

  emu_mouse_move(deltaX, deltaY);

  if ((prev_buttons & MOUSE_BUTTON_LEFT) && !(nButtons & MOUSE_BUTTON_LEFT)) {
    emu_mouse_button_left(0);
  } else if (!(prev_buttons & MOUSE_BUTTON_LEFT) &&
             (nButtons & MOUSE_BUTTON_LEFT)) {
    emu_mouse_button_left(1);
  }
  if ((prev_buttons & MOUSE_BUTTON_RIGHT) && !(nButtons & MOUSE_BUTTON_RIGHT)) {
    emu_mouse_button_right(0);
  } else if (!(prev_buttons & MOUSE_BUTTON_RIGHT) &&
             (nButtons & MOUSE_BUTTON_RIGHT)) {
    emu_mouse_button_right(1);
  }




  if ((prev_buttons & MOUSE_BUTTON_MIDDLE) &&
      !(nButtons & MOUSE_BUTTON_MIDDLE)) {
    emu_mouse_button_middle(0);
  } else if (!(prev_buttons & MOUSE_BUTTON_MIDDLE) &&
             (nButtons & MOUSE_BUTTON_MIDDLE)) {
    emu_mouse_button_middle(1);
  }


  while (nWheelMove > 0) {
    emu_mouse_wheel_up(1);
    nWheelMove--;
  }
  while (nWheelMove < 0) {
    emu_mouse_wheel_down(1);
    nWheelMove++;
  }
  prev_buttons = nButtons;
}
























extern "C" int bmc64_tynemouth_simbolica;
static unsigned char tyn117_mod_prima[MAX_USB_DEVICES];
static unsigned char tyn117_tasti_prima[MAX_USB_DEVICES][6];
static bool tyn117_alt[MAX_USB_DEVICES];
static unsigned char tyn117_shift[MAX_USB_DEVICES];
static bool tyn117_home[MAX_USB_DEVICES];
static volatile unsigned tyn117_restore = 0, tyn117_clr = 0;

static bool tyn117_c(const unsigned char tasti[6], unsigned char k) {
  for (unsigned i = 0; i < 6; i++) {
    if (tasti[i] == k) {
      return true;
    }
  }
  return false;
}

static void tyn_tieni(unsigned posto, unsigned char *mod, unsigned char tasti[6]) {
  const unsigned char ora = *mod;
  const unsigned char prima = tyn117_mod_prima[posto];
  unsigned char in[6];
  memcpy(in, tasti, 6);
  if (tyn117_c(in, 0x4D) && !tyn117_c(tyn117_tasti_prima[posto], 0x4D) && (prima & 0x04) && !(ora & 0x04)) {
    tyn117_alt[posto] = true;
    tyn117_restore++;
  }
  if (tyn117_c(in, 0x4B) && !tyn117_c(tyn117_tasti_prima[posto], 0x4B) && (prima & 0x22) && !(ora & 0x22)) {
    tyn117_shift[posto] = (unsigned char)(prima & 0x22);
    tyn117_home[posto] = true;
    tyn117_clr++;
  }
  if (tyn117_alt[posto] && (!tyn117_c(in, 0x4D) || (ora & 0x04))) {
    tyn117_alt[posto] = false;
  }
  if (!tyn117_c(in, 0x4B)) {
    tyn117_home[posto] = false;
  }
  if (tyn117_shift[posto] && (!tyn117_home[posto] || (ora & 0x22))) {
    tyn117_shift[posto] = 0;
  }
  if (tyn117_alt[posto]) {
    *mod = (unsigned char)(*mod | 0x04);
  }
  *mod = (unsigned char)(*mod | tyn117_shift[posto]);
  if (tyn117_home[posto]) {
    for (unsigned i = 0; i < 6; i++) {
      if (tasti[i] == 0x4B) {
        tasti[i] = 0x4A;
      }
    }
  }
  tyn117_mod_prima[posto] = ora;
  memcpy(tyn117_tasti_prima[posto], in, 6);
}














extern "C" volatile int emu_tasto_riga_shift;
extern "C" int emux_tasti_con_riga_shift(void);
static const unsigned char tyn146_sei[6] = {0x34, 0x25, 0x2E, 0x33, 0x20, 0x23};
static unsigned char tyn146_mod_prima[MAX_USB_DEVICES];
static unsigned char tyn146_tasti_prima[MAX_USB_DEVICES][6];
static unsigned char tyn146_tasto[MAX_USB_DEVICES];
static unsigned char tyn146_tolto[MAX_USB_DEVICES];
static bool tyn146_riga[MAX_KEY_CODES];
static volatile unsigned tyn146_volte = 0;

static void tyn146_finto(unsigned posto, unsigned char *mod, const unsigned char tasti[6], int ui_attivo) {
  const unsigned char ora = *mod;
  const unsigned char prima = tyn146_mod_prima[posto];
  if (tyn146_tasto[posto] != 0) {
    if (tyn117_c(tasti, tyn146_tasto[posto])) {
      *mod = (unsigned char)(*mod & ~tyn146_tolto[posto]);
    } else {
      tyn146_riga[tyn146_tasto[posto] & (MAX_KEY_CODES - 1)] = false;
      tyn146_tasto[posto] = 0;
      tyn146_tolto[posto] = 0;
    }
  } else if (!ui_attivo && !(ora & 0x44) && emux_tasti_con_riga_shift()) {
    const unsigned char nuovo_shift = (unsigned char)(ora & 0x22 & ~prima);
    if (nuovo_shift != 0 && !(prima & 0x22)) {
      unsigned char nuovo = 0;
      unsigned quanti = 0;
      for (unsigned i = 0; i < 6; i++) {
        if (tasti[i] != 0 && !tyn117_c(tyn146_tasti_prima[posto], tasti[i])) {
          nuovo = tasti[i];
          quanti++;
        }
      }
      if (quanti == 1 && tyn117_c(tyn146_sei, nuovo)) {
        tyn146_tasto[posto] = nuovo;
        tyn146_tolto[posto] = nuovo_shift;
        tyn146_riga[nuovo & (MAX_KEY_CODES - 1)] = true;
        tyn146_volte++;
        *mod = (unsigned char)(*mod & ~nuovo_shift);
      }
    }
  }
  tyn146_mod_prima[posto] = ora;
  memcpy(tyn146_tasti_prima[posto], tasti, 6);
}


extern "C" int circle_tynemouth_diag117(char *riga, unsigned n) {
  if (riga == NULL || n == 0 || !bmc64_tynemouth_simbolica) {
    return 0;
  }
  snprintf(riga, n, "RUN/STOP + RESTORE %u volte, SHIFT + CLR HOME %u volte, SHIFT finto fermato (voce 146) %u volte",
           tyn117_restore, tyn117_clr, tyn146_volte);
  return 1;
}















extern "C" int bmc64_tynemouth_simbolica;
static unsigned char tyn_mod_prima[MAX_USB_DEVICES];
static unsigned char tyn_tasti_prima[MAX_USB_DEVICES][6];
static unsigned char tyn_sostituto[MAX_USB_DEVICES][256];
static bool tyn_shift_vero[MAX_USB_DEVICES];
static unsigned char tyn_shift_legati[MAX_USB_DEVICES][6];
static volatile unsigned tyn_cambi_shift = 0, tyn_cambi_sterlina = 0;

static bool tyn_contiene(const unsigned char tasti[6], unsigned char k) {
  for (unsigned i = 0; i < 6; i++) {
    if (tasti[i] == k) {
      return true;
    }
  }
  return false;
}

static void tyn_filtra(unsigned posto, unsigned char *mod, const unsigned char in[6], unsigned char out[6]) {
  const unsigned char grezzi = *mod;
  const unsigned char mod_prima = tyn_mod_prima[posto];
  const bool shift_vero = tyn_shift_vero[posto];
  unsigned char nuovi[6] = {0, 0, 0, 0, 0, 0};
  unsigned quanti_nuovi = 0;
  bool altgr_finto = false;
  for (unsigned i = 0; i < 6; i++) {
    const unsigned char k = in[i];
    out[i] = k;
    if (k == 0) {
      continue;
    }
    if (!tyn_contiene(tyn_tasti_prima[posto], k)) {
      unsigned char sost = 0;
      nuovi[quanti_nuovi++] = k;
      if (k == 0x21 && (grezzi & 0x40) && !(mod_prima & 0x40)) {
        sost = 0x68;
        tyn_cambi_sterlina++;
      } else if (shift_vero && (grezzi & 0x22)) {
        if (k == 0x34) {
          sost = 0x54;
        } else if (k == 0x25) {
          sost = 0x55;
        } else if (k == 0x2E) {
          sost = 0x4E;
        }
        if (sost != 0) {
          tyn_cambi_shift++;
        }
      }
      tyn_sostituto[posto][k] = sost;
    }
    if (tyn_sostituto[posto][k] != 0) {
      out[i] = tyn_sostituto[posto][k];
      if (out[i] == 0x68) {
        altgr_finto = true;
      }
    }
  }
  for (unsigned i = 0; i < 6; i++) {
    const unsigned char k = tyn_tasti_prima[posto][i];
    if (k != 0 && !tyn_contiene(in, k)) {
      tyn_sostituto[posto][k] = 0;
    }
  }
  if (!(grezzi & 0x22)) {
    tyn_shift_vero[posto] = false;
    memset(tyn_shift_legati[posto], 0, 6);
  } else if (!(mod_prima & 0x22)) {
    tyn_shift_vero[posto] = (quanti_nuovi == 0);
    memcpy(tyn_shift_legati[posto], nuovi, 6);
  } else if (!shift_vero) {
    bool ancora = false;
    for (unsigned i = 0; i < 6; i++) {
      if (tyn_shift_legati[posto][i] != 0 && tyn_contiene(in, tyn_shift_legati[posto][i])) {
        ancora = true;
      }
    }
    if (!ancora) {
      tyn_shift_vero[posto] = true;
      memset(tyn_shift_legati[posto], 0, 6);
    }
  }
  if (altgr_finto) {
    *mod = (unsigned char)(grezzi & ~0x40);
  }
  tyn_mod_prima[posto] = grezzi;
  memcpy(tyn_tasti_prima[posto], in, 6);
}


extern "C" void circle_tynemouth_diag(char *riga, unsigned n) {
  if (riga == NULL || n == 0) {
    return;
  }
  if (!bmc64_tynemouth_simbolica) {
    snprintf(riga, n, "spenta (tynemouth=1 in cmdline.txt per la scheda Tynemouth in modalita' normale)");
    return;
  }
  snprintf(riga, n, "tynemouth=1: SHIFT vero + @, * o + cambiati %u volte, AltGr + 4 (SHIFT + sterlina) %u volte",
           tyn_cambi_shift, tyn_cambi_sterlina);
}

extern "C" volatile int ui_si_scrive;

void CKernel::KeyStatusHandlerRaw(unsigned char ucModifiers,
                                  const unsigned char RawKeys[6],
                                  void *pContext) {
  unsigned posto = *(unsigned *)pContext;
  if (posto >= MAX_USB_DEVICES) {
    return;
  }


  {
    unsigned char dati[9];


    static bool coperta[MAX_USB_DEVICES];
    bool giu = false;
    for (unsigned i = 0; i < 6; i++) {
      giu = giu || RawKeys[i] != 0;
    }
    coperta[posto] = giu && (ui_si_scrive != 0 || coperta[posto]);
    const bool si_scrive = ui_si_scrive != 0 || coperta[posto];
    dati[0] = (unsigned char)posto;
    dati[1] = si_scrive ? 0 : ucModifiers;
    for (unsigned i = 0; i < 6; i++) {
      dati[2 + i] = si_scrive && RawKeys[i] != 0 ? 0xFF : RawKeys[i];
    }
    dati[8] = kbd_led_voluto;
    unsigned tot = kbd_rapporti_n;
    if (tot == 0 || memcmp(kbd_rapporti_dati[(tot - 1) % KBD_RAPPORTI], dati, sizeof(dati)) != 0) {
      unsigned r = tot % KBD_RAPPORTI;
      kbd_rapporti_ms[r] = (unsigned)(CTimer::GetClockTicks64() / 1000u);
      memcpy(kbd_rapporti_dati[r], dati, sizeof(dati));
      kbd_rapporti_n = tot + 1;
    }
  }




  unsigned char tyn_tasti[6];
  if (bmc64_tynemouth_simbolica) {
    tyn_filtra(posto, &ucModifiers, RawKeys, tyn_tasti);
    RawKeys = tyn_tasti;
  }

  bool new_states[MAX_KEY_CODES];
  memset(new_states, 0, MAX_KEY_CODES * sizeof(bool));



  if (bmc64_tynemouth_simbolica) {
    tyn_tieni(posto, &ucModifiers, tyn_tasti);

    tyn146_finto(posto, &ucModifiers, tyn_tasti, emu_is_ui_activated());
  }


  mod_states[posto] = ucModifiers;


  const bool troppi = RawKeys[0] == 1 && RawKeys[1] == 1 && RawKeys[2] == 1;
  if (troppi) {
    memcpy(new_states, key_states[posto], sizeof(new_states));
  }
  for (unsigned i = 0; i < 6 && !troppi; i++) {
    const unsigned char key = RawKeys[i];






    if (key >= MAX_KEY_CODES) {
      kbd_fuori_scala = key;
      continue;
    }
    if (key != 0) {
      new_states[key] = true;
    }
  }


  if (new_states[0x39] && !key_states[posto][0x39]) {
    kbd_caps_premuti++;
    kbd_caps_ultimo_ms = (unsigned)(CTimer::GetClockTicks64() / 1000u);
  }
  memcpy(key_states[posto], new_states, sizeof(new_states));
  if (new_states[KEYCODE_Up] || new_states[KEYCODE_Left]) {
    quattro_frecce[posto] = true;
  }


  unsigned char mod_uniti = 0;
  for (unsigned i = 0; i < MAX_USB_DEVICES; i++) {
    mod_uniti |= mod_states[i];
  }




  emu_modificatori_grezzi(mod_uniti);






  if (emu_wants_raw_keyboard()) {
    merged_mod_states = mod_uniti;
    if (!(mod_uniti & 0x02)) {
      uiLeftShift = false;
    }
    if (!(mod_uniti & 0x20)) {
      uiRightShift = false;
    }
    for (unsigned i = 1; i < MAX_KEY_CODES; i++) {
      bool stato_unito = false;
      for (unsigned d = 0; d < MAX_USB_DEVICES; d++) {
        stato_unito |= key_states[d][i];
      }
      merged_key_states[i] = stato_unito;
    }
    emu_set_raw_keyboard(posto, ucModifiers, RawKeys);
    return;
  }





  {
    static unsigned char ctrl_rimandato = 0;
    static bool ctrl_tasti[MAX_KEY_CODES];
    bool giu[MAX_KEY_CODES];
    bool nuovo = false;
    giu[0] = false;
    for (unsigned i = 1; i < MAX_KEY_CODES; i++) {
      bool s = false;
      for (unsigned d = 0; d < MAX_USB_DEVICES; d++) {
        s |= key_states[d][i];
      }
      giu[i] = s;
      if (s && !merged_key_states[i]) {
        nuovo = true;
      }
    }
    const unsigned char via = (unsigned char)(merged_mod_states & ~mod_uniti & 0x11);
    if (nuovo && via) {
      ctrl_rimandato |= via;
      for (unsigned i = 1; i < MAX_KEY_CODES; i++) {
        if (giu[i] && !merged_key_states[i]) {
          ctrl_tasti[i] = true;
        }
      }
    }
    if (ctrl_rimandato) {
      ctrl_rimandato &= (unsigned char)~mod_uniti;
      bool ancora = false;
      for (unsigned i = 1; i < MAX_KEY_CODES; i++) {
        if (ctrl_tasti[i] && !giu[i]) {
          ctrl_tasti[i] = false;
        }
        ancora = ancora || ctrl_tasti[i];
      }
      if (!ancora) {
        ctrl_rimandato = 0;
      }
      mod_uniti |= ctrl_rimandato;
    } else {
      memset(ctrl_tasti, 0, sizeof(ctrl_tasti));
    }
  }

  // Compare previous to present and handle press/release that come from
  // modifier keys.
  int v = 1;
  for (int i = 0; i < 8; i++) {
    if ((mod_uniti & v) && !(merged_mod_states & v)) {
      switch (i) {
      case 0: // LeftControl
        emu_key_pressed(KEYCODE_LeftControl);
        break;
      case 4: // RightControl
        emu_key_pressed(KEYCODE_RightControl);
        break;
      case 1: // LeftShift
        if (emu_is_ui_activated()) {
          uiLeftShift = true;
        }
        emu_key_pressed(KEYCODE_LeftShift);
        break;
      case 5: // RightShift
        if (emu_is_ui_activated()) {
          uiRightShift = true;
        }
        emu_key_pressed(KEYCODE_RightShift);
        break;
      case 3: // LeftSuper
        emu_key_pressed(KEYCODE_LeftSuper);
        break;
      case 7:
        emu_key_pressed(KEYCODE_RightSuper);
        break;
      case 2: // LeftAlt
        emu_key_pressed(KEYCODE_LeftAlt);
        break;
      case 6: // RightAlt
        emu_key_pressed(KEYCODE_RightAlt);
        break;
      default:
        break;
      }
    } else if (!(mod_uniti & v) && (merged_mod_states & v)) {
      switch (i) {
      case 0: // LeftControl
        emu_key_released(KEYCODE_LeftControl);
        break;
      case 4: // RightControl
        emu_key_released(KEYCODE_RightControl);
        break;
      case 1: // LeftShift
        uiLeftShift = false;
        emu_key_released(KEYCODE_LeftShift);
        break;
      case 5: // RightShift
        uiRightShift = false;
        emu_key_released(KEYCODE_RightShift);
        break;
      case 3: // LeftSuper
        emu_key_released(KEYCODE_LeftSuper);
        break;
      case 7: // RightSuper
        emu_key_released(KEYCODE_RightSuper);
        break;
      case 2: // LeftAlt
        emu_key_released(KEYCODE_LeftAlt);
        break;
      case 6: // RightAlt
        emu_key_released(KEYCODE_RightAlt);
        break;
      default:
        break;
      }
    }
    v = v * 2;
  }
  merged_mod_states = mod_uniti;

  // Compare previous to present and handle key press/release events.
  int ui_activated = emu_is_ui_activated();
  for (unsigned i = 1; i < MAX_KEY_CODES; i++) {
    bool stato_unito = false;
    for (unsigned d = 0; d < MAX_USB_DEVICES; d++) {
      stato_unito |= key_states[d][i];
    }
    if (merged_key_states[i] == true && stato_unito == false) {
      if (ui_activated) {
        // We have to handle shift+left/right here or else our ui
        // isn't navigable by keyrah with real C64 board. Keep
        // key_states below managing the state of the original key,
        // not the translated one.
        if ((uiLeftShift || uiRightShift) && i == KEYCODE_Right) {
          emu_key_released(KEYCODE_Left);
        } else if ((uiLeftShift || uiRightShift) && i == KEYCODE_Down) {
          emu_key_released(KEYCODE_Up);
        } else {
          emu_key_released(i);
        }
      } else {
        emu_key_released(i);
      }
    } else if (merged_key_states[i] == false && stato_unito == true) {
      if (ui_activated) {
        // See above note on shift.
        if ((uiLeftShift || uiRightShift) && i == KEYCODE_Right) {
          emu_key_pressed(KEYCODE_Left);
        } else if ((uiLeftShift || uiRightShift) && i == KEYCODE_Down) {
          emu_key_pressed(KEYCODE_Up);
        } else {
          emu_key_pressed(i);
        }
      } else if (tyn146_riga[i]) {

        emu_tasto_riga_shift = 1;
        emu_key_pressed(i);
        emu_tasto_riga_shift = 0;
      } else {
        bool due = i == KEYCODE_Down || i == KEYCODE_Right;
        for (unsigned d = 0; d < MAX_USB_DEVICES && due; d++) {
          due = !(key_states[d][i] && quattro_frecce[d]);
        }
        const int prima633 = emu_due_cursori;
        emu_due_cursori = !due ? 0 : (merged_mod_states & 0x22) ? 3 : 1;
        emu_key_pressed(i);
        emu_due_cursori = prima633;
      }
    }
    merged_key_states[i] = stato_unito;
  }
}

int CKernel::ReadDebounced(int pinIndex) {
  CGPIOPin *pin = gpioPins[pinIndex];

  if (gpio_debounce_state[pinIndex] == BTN_PRESS) {
    gpio_debounce_state[pinIndex] = BTN_DOWN;
  } else if (gpio_debounce_state[pinIndex] == BTN_RELEASE) {
    gpio_debounce_state[pinIndex] = BTN_UP;
  }

  if (pin->Read() == LOW) {
    if (gpio_debounce_state[pinIndex] == BTN_UP) {
      circle_sleep(5);
      if (pin->Read() == LOW) {
        gpio_debounce_state[pinIndex] = BTN_PRESS;
      }
    }
  } else {
    if (gpio_debounce_state[pinIndex] == BTN_DOWN) {
      if (pin->Read() == HIGH) {
        circle_sleep(5);
        if (pin->Read() == HIGH) {
          gpio_debounce_state[pinIndex] = BTN_RELEASE;
        }
      }
    }
  }
  return gpio_debounce_state[pinIndex];
}




static void rilascia_gpio_tenuti(int config_di_prima, int *debounce, int *prev) {
  const int ui_activated = emu_is_ui_activated();
  for (int kbdPA = 0; kbdPA < 8; kbdPA++) {
    for (int kbdPB = 0; kbdPB < 8; kbdPB++) {
      if (kbdMatrixStates[kbdPA][kbdPB] != LOW) {
        continue;
      }
      kbdMatrixStates[kbdPA][kbdPB] = HIGH;
      const long keycode = kbdMatrixKeyCodes[kbdPB][kbdPA];
      if (keycode == KEYCODE_LeftShift) {
        uiLeftShift = false;
      } else if (keycode == KEYCODE_RightShift) {
        uiRightShift = false;
      }
      emu_key_released(keycode);
    }
  }
  if (kbdRestoreState == LOW) {
    kbdRestoreState = HIGH;
    emu_key_released(restore_key_sym);
  }
  static const long tasti_js[5] = {KEYCODE_Up, KEYCODE_Down, KEYCODE_Left, KEYCODE_Right, KEYCODE_Return};
  for (int i = 0; i < 5; i++) {
    if (js_prev_0[i] == LOW) {
      js_prev_0[i] = HIGH;
      if (ui_activated) {
        emu_ui_key_interrupt(tasti_js[i], 0);
      }
    }
    if (js_prev_1[i] == LOW) {
      js_prev_1[i] = HIGH;
      if (ui_activated) {
        emu_ui_key_interrupt(tasti_js[i], 0);
      }
    }
  }
  if (config_di_prima != GPIO_CONFIG_CUSTOM) {
    return;
  }
  for (int i = 0; i < NUM_GPIO_PINS; i++) {
    const unsigned int bank = gpio_bindings[i] >> 8;
    const unsigned int func = gpio_bindings[i] & 0xFF;
    if (bank > 0) {
      if (prev[i] == LOW) {
        prev[i] = HIGH;
        if (ui_activated) {
          emu_ui_key_interrupt(func_to_keycode(func), 0);
        }
      }
    } else if (debounce[i] == BTN_PRESS || debounce[i] == BTN_DOWN) {
      debounce[i] = BTN_UP;
      if (func != BTN_ASSIGN_MENU) {
        exec_button_func(func, 0, ui_activated);
      }
    }
  }
}

// Called from main emulation loop before pending event queues are
// drained. Checks whether any of our gpio pins have triggered some
// function. Also scans a real C64 keyboard and joysticks if enabled.
// Otherwise, just scans gpio joysticks.
void CKernel::circle_check_gpio() {





  if (bmc_dopo_usb_da_scrivere) {
    bmc_dopo_usb_da_scrivere = 0;
    DataMemBarrier();
    ScriviListeDopoLaUsb();
  }





  {
    static int modo_visto = 0;
    int modo = kbd_led_modo;
    unsigned char voluto =
        modo == 1 ? 0x02
                  : (modo == 2 ? 0x00
                               : (emu_get_keyboard_shiftlock() ? 0x02 : 0x00));
    if (voluto != kbd_led_voluto) {
      kbd_led_voluto = voluto;
      kbd_led_da_mandare = true;
      if (modo != modo_visto) {
        kbd_led_cambi_menu++;
        kbd_led_ultimo_perche = 2;
      } else {
        kbd_led_cambi_shift++;
        kbd_led_ultimo_perche = 1;
      }
      kbd_led_ultimo_ms = (unsigned)(CTimer::GetClockTicks64() / 1000u);
    }
    modo_visto = modo;
  }




  if (kbd_fuori_scala != 0 && !kbd_fuori_scala_detto) {
    char riga[64];
    kbd_fuori_scala_detto = 1;
    snprintf(riga, sizeof(riga),
             "la tastiera manda il codice %u, oltre i %d della tabella",
             (unsigned)kbd_fuori_scala, MAX_KEY_CODES);
    passo_nota(riga);
  }

  // TODO: Find a better place for this. Piggy back on emulation loop
  // to initialize sound when helper cores were late initializing the sid
  // tables.
#ifdef ARM_ALLOW_MULTI_CORE
  {





    bool crea = false;
    circle_lock_acquire();
    if (mNeedSoundInit && mNumCoresComplete >= 2 && SuonoPuoPartire()) {
       mNeedSoundInit = false;
       crea = true;
    }
    circle_lock_release();
    if (crea) {
       mViceSound = CreateSound();
    }
  }
#endif

  ApplicaCambioAudioUsb();
  RifaiAudioHdmi();

  int gpio_config = emu_get_gpio_config();

  static int config_vista = -1;
  if (gpio_config != config_vista) {
    if (config_vista >= 0) {
      rilascia_gpio_tenuti(config_vista, gpio_debounce_state, gpio_prev_state);
      userport_ddr_messo = -1;
    }
    config_vista = gpio_config;
  }

  switch(gpio_config) {
    case GPIO_CONFIG_NAV_JOY:
     // Nav Buttons + Real Joys
     if (ReadDebounced(GPIO_CONFIG_0_MENU_INDEX) == BTN_PRESS) {
      emu_key_pressed(KEYCODE_F12);
      emu_key_released(KEYCODE_F12);
     }
     if (ReadDebounced(GPIO_CONFIG_0_MENU_BACK_INDEX) == BTN_PRESS) {
      emu_key_pressed(KEYCODE_Escape);
      emu_key_released(KEYCODE_Escape);
     }
     if (ReadDebounced(GPIO_CONFIG_0_MENU_UP_INDEX) == BTN_PRESS) {
      emu_key_pressed(KEYCODE_Up);
      emu_key_released(KEYCODE_Up);
     }
     if (ReadDebounced(GPIO_CONFIG_0_MENU_DOWN_INDEX) == BTN_PRESS) {
      emu_key_pressed(KEYCODE_Down);
      emu_key_released(KEYCODE_Down);
     }
     if (ReadDebounced(GPIO_CONFIG_0_MENU_LEFT_INDEX) == BTN_PRESS) {
      emu_key_pressed(KEYCODE_Left);
      emu_key_released(KEYCODE_Left);
     }
     if (ReadDebounced(GPIO_CONFIG_0_MENU_RIGHT_INDEX) == BTN_PRESS) {
      emu_key_pressed(KEYCODE_Right);
      emu_key_released(KEYCODE_Right);
     }
     if (ReadDebounced(GPIO_CONFIG_0_MENU_ENTER_INDEX) == BTN_PRESS) {
      emu_key_pressed(KEYCODE_Return);
      emu_key_released(KEYCODE_Return);
     }
     if (ReadDebounced(GPIO_CONFIG_0_MENU_VKBD_INDEX) == BTN_PRESS) {
      emu_quick_func_interrupt(BTN_ASSIGN_VKBD_TOGGLE);
     }
     ReadJoystick(0, GPIO_CONFIG_NAV_JOY);
     ReadJoystick(1, GPIO_CONFIG_NAV_JOY);
     break;
    case GPIO_CONFIG_KYB_JOY:
     // Real Kyb + Joys
     ScanKeyboard();
     ReadJoystick(0, GPIO_CONFIG_KYB_JOY);
     ReadJoystick(1, GPIO_CONFIG_KYB_JOY);
     break;
    case GPIO_CONFIG_WAVESHARE:
     // Waveshare Hat
     if (ReadDebounced(GPIO_CONFIG_2_WAVESHARE_START_INDEX) == BTN_PRESS) {
       emu_key_pressed(KEYCODE_F12);
       emu_key_released(KEYCODE_F12);
     }
     if (ReadDebounced(GPIO_CONFIG_2_WAVESHARE_TL_INDEX) == BTN_PRESS) {
       emu_key_pressed(KEYCODE_Escape);
       emu_key_released(KEYCODE_Escape);
     }
     if (ReadDebounced(GPIO_CONFIG_2_WAVESHARE_TR_INDEX) == BTN_PRESS) {
       emu_quick_func_interrupt(BTN_ASSIGN_WARP);
     }
     if (ReadDebounced(GPIO_CONFIG_2_WAVESHARE_X_INDEX) == BTN_PRESS) {
       emu_quick_func_interrupt(BTN_ASSIGN_VKBD_TOGGLE);
     }
     if (ReadDebounced(GPIO_CONFIG_2_WAVESHARE_SELECT_INDEX) == BTN_PRESS) {
       emu_quick_func_interrupt(BTN_ASSIGN_STATUS_TOGGLE);
     }
     ReadJoystick(0, GPIO_CONFIG_WAVESHARE);
     break;
    case GPIO_CONFIG_USERPORT:
     SetupUserport();
     ReadWriteUserport();
     ReadJoystick(0, GPIO_CONFIG_USERPORT);
     ReadJoystick(1, GPIO_CONFIG_USERPORT);
     break;
    case GPIO_CONFIG_CUSTOM:
     ReadCustomGPIO();
     break;
    default:
     // Disabled
     break;
  }
}

// Reset the state of the GPIO pins.
// Needed when switching to and from GPIO_CONFIG_USERPORT
void CKernel::circle_reset_gpio(int gpio_config) {



  raspi_userport_enabled =
      gpio_config == GPIO_CONFIG_USERPORT && circle_gpio_outputs_enabled();
  userport_ddr_messo = -1;

  switch (gpio_config) {
    case GPIO_CONFIG_NAV_JOY:
    case GPIO_CONFIG_KYB_JOY:
    case GPIO_CONFIG_WAVESHARE:
    case GPIO_CONFIG_CUSTOM:
      // Joystick and keyboard settings require all ports
      // to be inputs
      for (int i = 0; i < NUM_GPIO_PINS; i++) {
        gpioPins[i]->SetMode(GPIOModeInputPullUp);
      }
      break;
    case GPIO_CONFIG_USERPORT:
      for (int i = 0; i < 5; i++) {
        config_3_joystickPins1[i]->SetMode(GPIOModeInputPullUp);
        config_3_joystickPins2[i]->SetMode(GPIOModeInputPullUp);
      }
      SetupUserport();
      break;
    default:
      // Disabled

      if (circle_gpio_enabled()) {
        for (int i = 0; i < NUM_GPIO_PINS; i++) {
          gpioPins[i]->SetMode(GPIOModeInputPullUp);
        }
      }
      break;
  }
}

void CKernel::circle_lock_acquire() {
  m_Lock.Acquire();
#ifdef ARM_ALLOW_MULTI_CORE
  bmc_lucchetto = (int)CMultiCoreSupport::ThisCore() + 1;
#endif
}

void CKernel::circle_lock_release() {
  bmc_lucchetto = 0;
  m_Lock.Release();
}









bool CKernel::SuonoPuoPartire(void) {
#ifdef BMC64_HAVE_USB_SOUND
  if (mViceOptions.GetAudioOut() != VCHIQSoundDestinationUSB || bmc_usb_pronta) {
    return true;
  }
  if (mAttesaUsbDa == 0) {
    mAttesaUsbDa = mTimer.GetClockTicks() | 1;
    printf("[AUDIO] audio_out=usb: aspetto la USB prima di aprire il suono\n");
  }
  if (mTimer.GetClockTicks() - mAttesaUsbDa >= 10000000) {
    printf("[AUDIO] la USB non e' pronta dopo 10 s: si apre il suono lo stesso\n");
    return true;
  }
  return false;
#else
  return true;
#endif
}

















void CKernel::RifaiAudioHdmi(void) {
#if RASPPI == 4
  if (!bmc_audio_hdmi_rifai) {
    return;
  }
  bmc_audio_hdmi_rifai = 0;
  if (mViceSound == nullptr || raspi_snd_dev != 2) {
    return;
  }
  mViceSound->CancelPlayback();
  aspetta_che_si_fermi(mViceSound);
  if (mViceSound->PlaybackActive()) {
    printf("[AUDIO] dopo il cambio di modo l'uscita HDMI non si ferma: la lascio\n");
    return;
  }
  delete mViceSound;
  mViceSound = nullptr;
  raspi_snd_dev = 0;
  raspi_snd_play = 0;
  mViceSound = CreateSound();
  printf("[AUDIO] l'uscita HDMI riaccesa dopo il cambio di modo (%u, avvio %d)\n", raspi_snd_dev, raspi_snd_play);
#endif
}

void CKernel::ApplicaCambioAudioUsb(void) {
#ifdef BMC64_HAVE_USB_SOUND




  const unsigned ATTESA_DAC_US = 3000000;
  const int cambiata = mCambioUsbAudio;

  if (cambiata) {
    mCambioUsbAudio = 0;
    DataMemBarrier();
  }


  if (mViceSound == nullptr && s_suono_tentato && cambiata &&
      mViceOptions.GetAudioOut() == VCHIQSoundDestinationUSB && ViceSoundUSB::UscitaPresente()) {
    mDacViaDa = 0;
    raspi_snd_cambi++;
    mViceSound = CreateSound();
    usblog_riga("audio: il DAC e' tornato, adesso si suona %s a %u Hz", raspi_snd_dev == 3 ? "dal DAC USB" : "dall'uscita di sempre", mSoundSampleRate);
    return;
  }
  if (mViceSound == nullptr ||
      mViceOptions.GetAudioOut() != VCHIQSoundDestinationUSB) {
    mDacViaDa = 0;
    return;
  }

  if (raspi_snd_dev == 3) {




    if (mViceSound->PlaybackActive()) {
      mDacViaDa = 0;
      mDacRiprova = 0;
      return;
    }


    if (ViceSoundUSB::UscitaPresente()) {




      const unsigned ora = mTimer.GetClockTicks();

      if (mDacRiprova != 0 && ora - mDacRiprova < 1000000) {
        return;
      }
      mDacRiprova = ora | 1;



      {
        const int prestata = circle_usb_presta();
        raspi_snd_play = prestata && mViceSound->Playback(vol_percent_to_vchiq(mVolume),
                                              mNumSoundChannels) ? 1 : 0;
        circle_usb_restituisci();
      }
      mCanaliAperti = mNumSoundChannels;
      usblog_riga("audio: il DAC si era fermato, riacceso (%d)",
                  raspi_snd_play);
      if (raspi_snd_play) {
        return;
      }
    }

    if (mDacViaDa == 0) {
      mDacViaDa = mTimer.GetClockTicks() | 1;
      raspi_snd_assenze++;
      usblog_riga("audio: il DAC non risponde, aspetto tre secondi");
      return;
    }
    if (mTimer.GetClockTicks() - mDacViaDa < ATTESA_DAC_US) {
      return;
    }
    usblog_riga("audio: il DAC non e' tornato, si cambia uscita");
  } else {

    if (!cambiata || !ViceSoundUSB::UscitaPresente()) {
      return;
    }
    usblog_riga("audio: DAC attaccato dopo l'avvio, si cambia uscita");
  }
  mDacViaDa = 0;
  mViceSound->CancelPlayback();
  aspetta_che_si_fermi(mViceSound);
  if (mViceSound->PlaybackActive()) {


    printf("[AUDIO] l'uscita di prima non si ferma: la lascio\n");
    usblog_riga("audio: l'uscita di prima non si ferma, niente cambio");
    return;
  }
  if (raspi_snd_dev == 1) {


    s_vchiq_da_parte = mViceSound;
  } else {
    delete mViceSound;
  }
  mViceSound = nullptr;
  raspi_snd_dev = 0;
  raspi_snd_play = 0;
  raspi_snd_cambi++;
  mViceSound = CreateSound();
  usblog_riga("audio: adesso si suona %s a %u Hz",
              raspi_snd_dev == 3 ? "dal DAC USB" : "dall'uscita di sempre",
              mSoundSampleRate);
#endif
}

void CKernel::circle_boot_complete() {
  // NOTE: We init the sound device here to avoid a sound sync
  // issue if a cartridge is attached.  If this is done too
  // early, the sound data consumer is a bit further behind.
  if (!mViceSound) {
#ifdef ARM_ALLOW_MULTI_CORE
    bool crea = false;
    circle_lock_acquire();
    if (mNumCoresComplete >= 2 && SuonoPuoPartire()) {
       // Cores 1/2 are done initing sound tables before we tried to
       // start playback device.
       crea = true;
    } else {
       // Cores 1/2 are still initializing sound tables. We'll init
       // sound later.  This is to get around the crashing noise you
       // can get on boot if you have a cartridge attached.
       mNeedSoundInit = true;
    }
    circle_lock_release();
    if (crea) {
       mViceSound = CreateSound();
    }
#else
    mViceSound = CreateSound();
#endif
  }

  DisableBootStat();
}

int CKernel::circle_alloc_fbl(int layer, int pixelmode, uint8_t **pixels,
                              int width, int height, int *pitch) {
  return fbl[layer].Allocate(pixelmode, pixels, width, height, pitch);
}

int CKernel::circle_realloc_fbl(int layer, int shader) {
  return fbl[layer].ReAllocate(shader);
}

int CKernel::circle_shader_backend_available() {
  return FrameBufferLayer::ShaderBackendAvailable() ? 1 : 0;
}

int CKernel::circle_shader_backend_available_for_layer(int layer) {
  return FrameBufferLayer::ShaderBackendAvailableForLayer(layer) ? 1 : 0;
}

int CKernel::circle_status_layer_can_coexist_with_ui() {

  return 1;
}

void CKernel::circle_free_fbl(int layer) {
  fbl[layer].Free();
}

void CKernel::circle_clear_fbl(int layer) {
  fbl[layer].Clear();
}

void CKernel::circle_show_fbl(int layer) {
  fbl[layer].Show();
}

void CKernel::circle_hide_fbl(int layer) {
  fbl[layer].Hide();
}




int CKernel::TakeScreenshot(int stage, int maximum_width, int layer, int x,
                            int y, int width, int height, int format,
                            char *name, int name_size) {
  if (layer != FB_LAYER_VIC && layer != FB_LAYER_VDC) return 0;
#if !BMX_PI4_LEGACY_DISPLAY
  FrameBufferLayer::BmcColoriSu bmc_colori;
#endif




  FrameBufferLayer *da = stage == SCREENSHOT_SCALED || stage == SCREENSHOT_CRT
                             ? FrameBufferLayer::BmcFotoFiltrata(&fbl[layer])
                             : &fbl[layer];
  return bmx::screenshot::Take(*da, stage, maximum_width, x, y, width,
                               height, format, name,
                               name_size > 0 ? (size_t)name_size : 0);
}

void CKernel::circle_present_fbl(uint32_t ready_mask, int sync) {
  PresentFrameBufferLayers(ready_mask, sync);
}



void CKernel::PresentFrameBufferLayers(uint32_t readyMask, int sync) {
  if (readyMask == 0) {
    return;
  }
  for (unsigned i = 0; i < FB_NUM_LAYERS; i++) {
    if (readyMask & FB_LAYER_MASK(i)) {
      fbl[i].FrameReady(sync);
    }
  }
  FrameBufferLayer::PresentLayers(sync, fbl, readyMask);
}

void CKernel::circle_set_palette_fbl(int layer, uint8_t index, uint16_t rgb565) {
  fbl[layer].SetPalette(index, rgb565);
}

void CKernel::circle_set_palette32_fbl(int layer, uint8_t index, uint32_t argb) {
  fbl[layer].SetPalette(index, argb);
}

void CKernel::circle_update_palette_fbl(int layer) {
  fbl[layer].UpdatePalette();
}

void CKernel::circle_set_stretch_fbl(int layer, double hstretch, double vstretch, int hintstr, int vintstr, int use_hintstr, int use_vintstr) {
  fbl[layer].SetStretch(hstretch, vstretch, hintstr, vintstr, use_hintstr, use_vintstr);
}

void CKernel::circle_set_scale_fbl(int layer, int percent) {
  fbl[layer].SetScalePercent(percent);
}

void CKernel::circle_set_larghezza_fbl(int layer, int x1000) {
  fbl[layer].SetLarghezzaX1000(x1000);
}

void CKernel::circle_set_altezza_fbl(int layer, int x1000) {
  fbl[layer].SetAltezzaX1000(x1000);
}

void CKernel::circle_set_center_offset(int layer, int cx, int cy) {
  fbl[layer].SetCenterOffset(cx, cy);
}

void CKernel::circle_set_src_rect_fbl(int layer, int x, int y, int w, int h) {
  fbl[layer].SetSrcRect(x,y,w,h);
}

void CKernel::circle_set_valign_fbl(int layer, int align, int padding) {
  fbl[layer].SetVerticalAlignment(align, padding);
}

void CKernel::circle_set_halign_fbl(int layer, int align, int padding) {
  fbl[layer].SetHorizontalAlignment(align, padding);
}

void CKernel::circle_set_padding_fbl(int layer, double lpad, double rpad, double tpad, double bpad) {
  fbl[layer].SetPadding(lpad, rpad, tpad, bpad);
}

void CKernel::circle_set_zlayer_fbl(int layer, int zlayer) {
  fbl[layer].SetLayer(zlayer);
}

int CKernel::circle_get_zlayer_fbl(int layer) {
  return fbl[layer].GetLayer();
}

void CKernel::circle_set_volume(int value) {
  // TODO: This is a race condition between two cores. Fix this.
  mVolume = value;
  if (mViceSound) {



     mViceSound->SetControl(vol_percent_to_vchiq(value), uscita_del_vchiq(mViceOptions));
  }
}

int CKernel::circle_get_model() {
  return mMachineInfo.GetModelMajor();
}

unsigned CKernel::circle_get_arm_clock() {
  if (s_bmc_arm_hz != 0) {
    return s_bmc_arm_hz;
  }
  return mMachineInfo.GetClockRate(CLOCK_ID_ARM);
}



unsigned CKernel::circle_get_temperature() {
  if (s_bmc_temperatura != 0) {
    return s_bmc_temperatura;
  }
  return CCPUThrottle::Get()->GetTemperature();
}






void CKernel::circle_cpu_slow(int slow) {
  CCPUThrottle::Get()->SetSpeed(slow ? CPUSpeedLow : CPUSpeedMaximum, TRUE);
}

int CKernel::circle_gpio_enabled() {
  // When DPI is enabled, GPIO scanning must be disabled.
  return mViceOptions.DPIEnabled() == 0;
}

int CKernel::circle_gpio_outputs_enabled() {
  return !mViceOptions.DPIEnabled() && mViceOptions.GPIOOutputsEnabled();
}

// Called by cores 1 and 2 after they are done initializing
// sid tables.  Used to know whether volume should be set to
// 0 or requested initial volume after boot.
void CKernel::circle_kernel_core_init_complete(int core) {
  circle_lock_acquire();
  mNumCoresComplete++;
  circle_lock_release();
}

void CKernel::circle_get_fbl_dimensions(int layer,
                               int *display_w, int *display_h,
                               int *fb_w, int *fb_h,
                               int *src_w, int *src_h,
                               int *dst_w, int *dst_h) {
  return fbl[layer].GetDimensions(display_w, display_h,
                                  fb_w, fb_h,
                                  src_w, src_h,
                                  dst_w, dst_h);
}

void CKernel::circle_get_scaling_params(int display,
                                        int *fbw, int *fbh,
                                        int *sx, int *sy) {
  mViceOptions.GetScalingParams(display, fbw, fbh, sx, sy);
}

void CKernel::circle_set_interpolation(int enable) {
  FrameBufferLayer::SetInterpolation(enable);
}

void CKernel::circle_set_use_shader(int enable) {
	// Only the main display (layer 0) ever gets a shader.
  fbl[0].SetUsesShader(enable);
}

void CKernel::circle_set_shader_params(
    const struct bmx_crt_effect_params &params) {
  // Only the main display (layer 0) ever gets a shader.
  fbl[0].SetShaderParams(params);
}
