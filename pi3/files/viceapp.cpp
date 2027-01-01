//
// viceapp.cpp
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

#include "viceapp.h"



extern "C" {
extern int sid_coda_accesa __attribute__((weak));
extern int sid_coda_permessa __attribute__((weak));
extern volatile unsigned long sid_coda_tratti[4] __attribute__((weak));
extern volatile unsigned long sid_coda_fermate __attribute__((weak));
extern volatile unsigned long sid_coda_core1 __attribute__((weak));
extern volatile unsigned long sid_coda_letture __attribute__((weak));
extern volatile unsigned long sid_coda_errori __attribute__((weak));

extern const char *sound_coda_chip __attribute__((weak));
extern volatile unsigned long sound_coda_rigiocati __attribute__((weak));
}

#include "usblog.h"
#include "vice_network.h"
#include "network_time_sync.h"



extern "C" int fbl_stato_scalatore(void);
extern "C" int fbl_stato_v3d(void);
extern "C" void circle_diag_schermo(const char *quando);
extern "C" void menu_velocita_diag(char *buf, unsigned n);
extern "C" void circle_diag_audio(const char *quando);
extern "C" void radio_sid_diag(FILE *fp);
extern "C" void bmc_righe_boot_scrivi(FILE *fp);
extern "C" int circle_fb_display_chiesto(void);
extern "C" int cmdline_cifra(const char *chiave);
extern "C" const char *bmc_diag_nome(void);
extern "C" int circle_composito_chiesto(void);
extern "C" const char *circle_nome_in_rete(void);
extern "C" unsigned bmc_firmware_versione(void);


extern "C" int circle_board_type(void);
extern "C" int uscita_avvio(int board, int qemu, int n_display, int edid);
extern "C" const char *uscita_avvio_perche(void);
extern "C" int emux_c64u;
extern "C" void bmc_uci_rete_avvia(void);
extern "C" void bmc_uci_http_avvia(void);
extern "C" void bmc_c64u_servizi_avvia(void);
extern "C" unsigned bmc_alimentazione_chiedi(void);
extern "C" const char *bmc_alimentazione_it(unsigned v);
extern "C" volatile unsigned bmc_emmc_mhz;
extern "C" volatile unsigned bmc_compiti_vivi, bmc_compiti_massimo;
extern "C" const unsigned bmc_compiti_posti;
extern "C" volatile unsigned bmc_emmc_rallentate;
#include "third_party/common/circle.h"
#include <circle/sound/hdmisoundbasedevice.h>


extern "C" int vidtrial_pending(void);
#include <circle/usb/usbdevicefactory.h>
#include <circle/usb/xhciconfig.h>
#include <circle/net/tcpconnection.h>
#include <circle/synchronize.h>
#include <circle/bcm2835.h>
#include <circle/memio.h>
#include <circle/timer.h>
#include <circle/bcmpropertytags.h>
#include <circle/bcmframebuffer.h>
#include <circle/startup.h>
#include "fbl.h"
#include "uscitaaudio.h"



extern "C" const char *bmc64_version_string(void);

static const unsigned int WIFI_SCAN_DURATION_US = 4000000;
static const unsigned int WIFI_CONNECT_TIMEOUT_US = 30000000;

#if defined(RASPI_C64DTV)

#include "bootstat_c64dtv.h"
#elif defined(RASPI_SCPU64)

#include "bootstat_scpu64.h"
#elif defined(RASPI_C64)
#include "bootstat_c64.h"
#elif defined(RASPI_C128)
#include "bootstat_c128.h"
#elif defined(RASPI_VIC20)
#include "bootstat_vic20.h"
#elif defined(RASPI_PLUS4)
#include "bootstat_plus4.h"
#elif defined(RASPI_PLUS4EMU)
#include "bootstat_plus4emu.h"
#elif defined(RASPI_PET)
#include "bootstat_pet.h"
#else
  #error Unknown RASPI_ variant
#endif

//
// ViceApp impl
//

bool ViceApp::Initialize(void) {
  if (!mSerial.Initialize(115200)) {
    return false;
  }

  // Initialize our replacement newlib stdio. Give it
  // a pointer to our serial device so we can use printf
  // to serial as soon as possible.
  CGlueStdioInit(mViceOptions.SerialEnabled() ? &mSerial : nullptr);

  if (!mInterrupt.Initialize()) {
    return false;
  }

  return true;
}

int ViceApp::circle_get_machine_timing() {
  // See circle.h for valid values
  return mViceOptions.GetMachineTiming();
}













extern unsigned long bmc_fw_quadro_misurato_us(void);
static int cicli_composito(int cicli_hdmi, int hz, int randy) {
  static int fatti[2] = {0, 0};
  const int i = hz == 60 ? 1 : 0;
  if (fatti[i] != 0) {
    return fatti[i];
  }
  const double nominale = 1000000.0 / hz;
  const unsigned long p = bmc_fw_quadro_misurato_us();




  if (p == 0 && !bmc_vice_partito) {
    return randy;
  }
  if (p == 0 || p < nominale * 0.98 || p > nominale * 1.02) {
    fatti[i] = randy;
    printf("boot: composito: ritorno di quadro %lu us, fuori misura: "
           "cicli senza la misura %d\r\n", p, randy);
  } else {
    fatti[i] = (int)((double)cicli_hdmi * nominale / (double)p + 0.5);
    const unsigned long mhz = (unsigned long)(1000000000000.0 / (double)p);
    printf("boot: composito: ritorno di quadro %lu us (%lu.%04lu Hz), "
           "cicli %d (senza la misura %d)\r\n", p, mhz / 1000000UL,
           (mhz % 1000000UL) / 100UL, fatti[i], randy);
  }
  return fatti[i];
}










extern "C" long bmc_cicli_del_suono(long cicli, long quadro);
extern "C" long bmc_cicli_del_suono(long cicli, long quadro) {
  if (!circle_composito_chiesto() || cicli <= 0 || quadro <= 0) {
    return cicli;
  }
  const double macchina = (double)cicli / (double)quadro;
  double segnale = macchina > 55.0 ? 13500000.0 / (858.0 * 262.0) : 13500000.0 / (864.0 * 312.0);
  const unsigned long p = bmc_fw_quadro_misurato_us();
  if (p != 0) {
    const double misurato = 1000000.0 / (double)p;
    const double scarto = misurato / segnale - 1.0;
    if ((scarto > 0.001 && scarto < 0.02) || (scarto < -0.001 && scarto > -0.02)) {
      segnale = misurato;
    }
  }
  return macchina > segnale ? (long)((double)quadro * segnale + 0.5) : cicli;
}

#if defined(RASPI_PLUS4) | defined(RASPI_PLUS4EMU)
int ViceApp::circle_cycles_per_second() {
  int timing = circle_get_machine_timing();
  if (timing == MACHINE_TIMING_NTSC_HDMI || timing == MACHINE_TIMING_NTSC_DPI) {
    // 60hz
    return 1792080;
  } else if (circle_get_machine_timing() == MACHINE_TIMING_NTSC_COMPOSITE) {
    // Actual C64's NTSC Composite frequency is 59.826 but the Pi's vertical
    // sync frequency on composite is 60.053. See c64.h for how this is
    // calculated. This keeps audio buffer to a minimum using ReSid.
    return cicli_composito(1792080, 60, 1793672);
  } else if (timing == MACHINE_TIMING_NTSC_CUSTOM_HDMI || timing == MACHINE_TIMING_NTSC_CUSTOM_DPI) {
    return mViceOptions.GetCyclesPerSecond();
  } else if (timing == MACHINE_TIMING_PAL_HDMI) {
    // 50hz
    return 1778400;
  } else if (timing == MACHINE_TIMING_PAL_COMPOSITE) {
    // Actual C64's PAL Composite frequency is 50.125 but the Pi's vertical
    // sync frequency on composite is 50.0816. See c64.h for how this is
    // calculated.  This keep audio buffer to a minimum using ReSid.
    return cicli_composito(1778400, 50, 1781245);
  } else if (timing == MACHINE_TIMING_PAL_CUSTOM_HDMI || timing == MACHINE_TIMING_PAL_CUSTOM_DPI) {
    return mViceOptions.GetCyclesPerSecond();
  } else {
    return 1778400;
  }
}
#elif defined(RASPI_VIC20)
int ViceApp::circle_cycles_per_second() {
  int timing = circle_get_machine_timing();

  if (timing == MACHINE_TIMING_NTSC_HDMI || timing == MACHINE_TIMING_NTSC_DPI) {
    // 60hz
    return 1017900;
  } else if (timing == MACHINE_TIMING_NTSC_COMPOSITE) {
    // Actual C64's NTSC Composite frequency is 59.826 but the Pi's vertical
    // sync frequency on composite is 60.053. See c64.h for how this is
    // calculated. This keeps audio buffer to a minimum using ReSid.
    return cicli_composito(1017900, 60, 1018804);
  } else if (timing == MACHINE_TIMING_NTSC_CUSTOM_HDMI || timing == MACHINE_TIMING_NTSC_CUSTOM_DPI) {
    return mViceOptions.GetCyclesPerSecond();
  } else if (timing == MACHINE_TIMING_PAL_HDMI || timing == MACHINE_TIMING_PAL_DPI) {
    // 50hz
    return 1107600;
  } else if (timing == MACHINE_TIMING_PAL_COMPOSITE) {
    // Actual C64's PAL Composite frequency is 50.125 but the Pi's vertical
    // sync frequency on composite is 50.0816. See c64.h for how this is
    // calculated.  This keep audio buffer to a minimum using ReSid.
    return cicli_composito(1107600, 50, 1109372);
  } else if (timing == MACHINE_TIMING_PAL_CUSTOM_HDMI || timing == MACHINE_TIMING_PAL_CUSTOM_DPI) {
    return mViceOptions.GetCyclesPerSecond();
  } else {
    return 1017900;
  }
}
#elif defined(RASPI_C64) | defined(RASPI_C128)
int ViceApp::circle_cycles_per_second() {
  int timing = circle_get_machine_timing();

  if (timing == MACHINE_TIMING_NTSC_HDMI || timing == MACHINE_TIMING_NTSC_DPI) {
    // 60hz
    return 1025700;
  } else if (timing == MACHINE_TIMING_NTSC_COMPOSITE) {
    // Actual C64's NTSC Composite frequency is 59.826 but the Pi's vertical
    // sync frequency on composite is 60.053. See c64.h for how this is
    // calculated. This keeps audio buffer to a minimum using ReSid.
    return cicli_composito(1025700, 60, 1026611);
  } else if (timing == MACHINE_TIMING_NTSC_CUSTOM_HDMI || timing == MACHINE_TIMING_NTSC_CUSTOM_DPI) {
    return mViceOptions.GetCyclesPerSecond();
  } else if (timing == MACHINE_TIMING_PAL_HDMI || timing == MACHINE_TIMING_PAL_DPI) {
    // 50hz
    return 982800;
  } else if (timing == MACHINE_TIMING_PAL_COMPOSITE) {
    // Actual C64's PAL Composite frequency is 50.125 but the Pi's vertical
    // sync frequency on composite is 50.0816. See c64.h for how this is
    // calculated.  This keep audio buffer to a minimum using ReSid.
    return cicli_composito(982800, 50, 984404);
  } else if (timing == MACHINE_TIMING_PAL_CUSTOM_HDMI || timing == MACHINE_TIMING_PAL_CUSTOM_DPI) {
    return mViceOptions.GetCyclesPerSecond();
  } else {
    return 982800;
  }
}
#elif defined(RASPI_PET)
int ViceApp::circle_cycles_per_second() {
  int timing = circle_get_machine_timing();

  if (timing == MACHINE_TIMING_NTSC_HDMI || timing == MACHINE_TIMING_NTSC_DPI) {
    // 60hz
    return 1013760;
  } else if (timing == MACHINE_TIMING_NTSC_COMPOSITE) {
    // Actual C64's NTSC Composite frequency is 59.826 but the Pi's vertical
    // sync frequency on composite is 60.053. See c64.h for how this is
    // calculated. This keeps audio buffer to a minimum using ReSid.
    return cicli_composito(1013760, 60, 1014661);
  } else if (timing == MACHINE_TIMING_NTSC_CUSTOM_HDMI || timing == MACHINE_TIMING_NTSC_CUSTOM_DPI) {
    return mViceOptions.GetCyclesPerSecond();
  } else if (timing == MACHINE_TIMING_PAL_HDMI || timing == MACHINE_TIMING_PAL_DPI) {
    // 50hz
    return 1001600;
  } else if (timing == MACHINE_TIMING_PAL_COMPOSITE) {
    // Actual C64's PAL Composite frequency is 50.125 but the Pi's vertical
    // sync frequency on composite is 50.0816. See c64.h for how this is
    // calculated.  This keep audio buffer to a minimum using ReSid.
    return cicli_composito(1001600, 50, 1003202);
  } else if (timing == MACHINE_TIMING_PAL_CUSTOM_HDMI || timing == MACHINE_TIMING_PAL_CUSTOM_DPI) {
    return mViceOptions.GetCyclesPerSecond();
  } else {
    return 1000000;
  }
}
#else
  #error Unknown RASPI_ variant
#endif

//
// ViceScreenApp impl
//


int bmc_vchiq_acceso = 0;

bool ViceScreenApp::Initialize(void) {
  if (!ViceApp::Initialize()) {
    return false;
  }

  if (mViceOptions.SerialEnabled()) {
     if (!mLogger.Initialize(&mSerial)) {
        return false;
     }
  } else {
     if (!mLogger.Initialize(&mNullDevice)) {
        return false;
     }
  }

  mLogger.Write(GetKernelName(), LogNotice, "%s",
                bmc64_version_string());

  if (!mEmulatorCore->Init(&mViceOptions)) {
    return false;
  }

  if (!mTimer.Initialize()) {
    return false;
  }

  if (!mGPIOManager.Initialize()) {
    return false;
  }

#ifndef BMC64_USE_HDMI_SOUND


  //






  const unsigned modo_video = mViceOptions.GetMachineTiming();
  const bool vchiq_chiesto = mViceOptions.GetAudioOut() == VCHIQSoundDestinationHeadphones || mViceOptions.AudioForceVCHIQ();
  if (vchiq_chiesto || mViceOptions.Composito() ||
      modo_video == MACHINE_TIMING_NTSC_COMPOSITE || modo_video == MACHINE_TIMING_PAL_COMPOSITE) {
    bmc_vchiq_acceso = mVCHIQ.Initialize() ? 1 : 0;
    if (!bmc_vchiq_acceso && vchiq_chiesto) {
      return false;
    }
  }
#endif

  SetupGPIO();

  FrameBufferLayer::Initialize();

  return true;
}

// Setup GPIO pins for scanning keyboard, button or joysticks.
void ViceScreenApp::SetupGPIOForInput() {
  // PA - Set to output-low for when scanning each
  // row. Otherwise set to input-pullup.
  // Note: Lines 0 and 7 are swapped. The order here is
  // from keyboard connector pins 20 down to 13.

  // Connector Pin 20 - PA7
  gpioPins[7] =
      new CGPIOPin(26, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 19 - PA1
  gpioPins[1] =
      new CGPIOPin(20, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 18 - PA2
  gpioPins[2] =
      new CGPIOPin(19, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 17 - PA3
  gpioPins[3] =
      new CGPIOPin(16, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 16 - PA4
  gpioPins[4] =
      new CGPIOPin(13, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 15 - PA5
  gpioPins[5] =
      new CGPIOPin(6, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 14 - PA6
  gpioPins[6] =
      new CGPIOPin(12, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 13 - PA0
  gpioPins[0] =
      new CGPIOPin(5, GPIOModeInputPullUp, &mGPIOManager);

  // PB - Always input-pullup for read during kbd scan or joy port 1
  // Note: Lines 3 and 7 are swapped. The order here is from
  // keyboard connector pins 12 down to 5

  // Connector Pin 12 - PB 0
  gpioPins[8] =
      new CGPIOPin(8, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 11 - PB 1
  gpioPins[9] =
      new CGPIOPin(25, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 10 - PB 2
  gpioPins[10] =
      new CGPIOPin(24, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 9 - PB 7
  gpioPins[15] =
      new CGPIOPin(22, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 8 - PB 4
  gpioPins[12] =
      new CGPIOPin(23, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 7 - PB 5
  gpioPins[13] =
      new CGPIOPin(27, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 6 - PB 6
  gpioPins[14] =
      new CGPIOPin(17, GPIOModeInputPullUp, &mGPIOManager);
  // Connector Pin 5 - PB 3
  gpioPins[11] =
      new CGPIOPin(18, GPIOModeInputPullUp, &mGPIOManager);

  // A few more special pins
  gpioPins[GPIO_KBD_RESTORE_INDEX] =
      new CGPIOPin(GPIO_KBD_RESTORE, GPIOModeInputPullUp, &mGPIOManager);
  gpioPins[GPIO_JS1_SELECT_INDEX] =
      new CGPIOPin(GPIO_JS1_SELECT, GPIOModeInputPullUp, &mGPIOManager);
  gpioPins[GPIO_JS2_SELECT_INDEX] =
      new CGPIOPin(GPIO_JS2_SELECT, GPIOModeInputPullUp, &mGPIOManager);

  gpioPins[NO_FIXED_PURPOSE_1_INDEX] =
      new CGPIOPin(2, GPIOModeInputPullUp, &mGPIOManager);
  gpioPins[NO_FIXED_PURPOSE_2_INDEX] =
      new CGPIOPin(3, GPIOModeInputPullUp, &mGPIOManager);
  gpioPins[NO_FIXED_PURPOSE_3_INDEX] =
      new CGPIOPin(9, GPIOModeInputPullUp, &mGPIOManager);
  gpioPins[NO_FIXED_PURPOSE_4_INDEX] =
      new CGPIOPin(10, GPIOModeInputPullUp, &mGPIOManager);

  // Convenience arrays for joysticks
  config_1_joystickPins1[JOY_UP] = gpioPins[GPIO_CONFIG_1_JOY_1_UP_INDEX];
  config_1_joystickPins1[JOY_DOWN] = gpioPins[GPIO_CONFIG_1_JOY_1_DOWN_INDEX];
  config_1_joystickPins1[JOY_LEFT] = gpioPins[GPIO_CONFIG_1_JOY_1_LEFT_INDEX];
  config_1_joystickPins1[JOY_RIGHT] = gpioPins[GPIO_CONFIG_1_JOY_1_RIGHT_INDEX];
  config_1_joystickPins1[JOY_FIRE] = gpioPins[GPIO_CONFIG_1_JOY_1_FIRE_INDEX];

  config_1_joystickPins2[JOY_UP] = gpioPins[GPIO_CONFIG_1_JOY_2_UP_INDEX];
  config_1_joystickPins2[JOY_DOWN] = gpioPins[GPIO_CONFIG_1_JOY_2_DOWN_INDEX];
  config_1_joystickPins2[JOY_LEFT] = gpioPins[GPIO_CONFIG_1_JOY_2_LEFT_INDEX];
  config_1_joystickPins2[JOY_RIGHT] = gpioPins[GPIO_CONFIG_1_JOY_2_RIGHT_INDEX];
  config_1_joystickPins2[JOY_FIRE] = gpioPins[GPIO_CONFIG_1_JOY_2_FIRE_INDEX];

  config_0_joystickPins1[JOY_UP] = gpioPins[GPIO_CONFIG_0_JOY_1_UP_INDEX];
  config_0_joystickPins1[JOY_DOWN] = gpioPins[GPIO_CONFIG_0_JOY_1_DOWN_INDEX];
  config_0_joystickPins1[JOY_LEFT] = gpioPins[GPIO_CONFIG_0_JOY_1_LEFT_INDEX];
  config_0_joystickPins1[JOY_RIGHT] = gpioPins[GPIO_CONFIG_0_JOY_1_RIGHT_INDEX];
  config_0_joystickPins1[JOY_FIRE] = gpioPins[GPIO_CONFIG_0_JOY_1_FIRE_INDEX];

  config_0_joystickPins2[JOY_UP] = gpioPins[GPIO_CONFIG_0_JOY_2_UP_INDEX];
  config_0_joystickPins2[JOY_DOWN] = gpioPins[GPIO_CONFIG_0_JOY_2_DOWN_INDEX];
  config_0_joystickPins2[JOY_LEFT] = gpioPins[GPIO_CONFIG_0_JOY_2_LEFT_INDEX];
  config_0_joystickPins2[JOY_RIGHT] = gpioPins[GPIO_CONFIG_0_JOY_2_RIGHT_INDEX];
  config_0_joystickPins2[JOY_FIRE] = gpioPins[GPIO_CONFIG_0_JOY_2_FIRE_INDEX];

  config_2_joystickPins[JOY_UP] = gpioPins[GPIO_CONFIG_2_WAVESHARE_UP_INDEX];
  config_2_joystickPins[JOY_DOWN] = gpioPins[GPIO_CONFIG_2_WAVESHARE_DOWN_INDEX];
  config_2_joystickPins[JOY_LEFT] = gpioPins[GPIO_CONFIG_2_WAVESHARE_LEFT_INDEX];
  config_2_joystickPins[JOY_RIGHT] = gpioPins[GPIO_CONFIG_2_WAVESHARE_RIGHT_INDEX];
  config_2_joystickPins[JOY_FIRE] = gpioPins[GPIO_CONFIG_2_WAVESHARE_B_INDEX];
  config_2_joystickPins[JOY_POTX] = gpioPins[GPIO_CONFIG_2_WAVESHARE_A_INDEX];
  config_2_joystickPins[JOY_POTY] = gpioPins[GPIO_CONFIG_2_WAVESHARE_Y_INDEX];

  config_3_joystickPins1[JOY_UP] = gpioPins[GPIO_CONFIG_3_JOY_1_UP_INDEX];
  config_3_joystickPins1[JOY_DOWN] = gpioPins[GPIO_CONFIG_3_JOY_1_DOWN_INDEX];
  config_3_joystickPins1[JOY_LEFT] = gpioPins[GPIO_CONFIG_3_JOY_1_LEFT_INDEX];
  config_3_joystickPins1[JOY_RIGHT] = gpioPins[GPIO_CONFIG_3_JOY_1_RIGHT_INDEX];
  config_3_joystickPins1[JOY_FIRE] = gpioPins[GPIO_CONFIG_3_JOY_1_FIRE_INDEX];

  config_3_joystickPins2[JOY_UP] = gpioPins[GPIO_CONFIG_3_JOY_2_UP_INDEX];
  config_3_joystickPins2[JOY_DOWN] = gpioPins[GPIO_CONFIG_3_JOY_2_DOWN_INDEX];
  config_3_joystickPins2[JOY_LEFT] = gpioPins[GPIO_CONFIG_3_JOY_2_LEFT_INDEX];
  config_3_joystickPins2[JOY_RIGHT] = gpioPins[GPIO_CONFIG_3_JOY_2_RIGHT_INDEX];
  config_3_joystickPins2[JOY_FIRE] = gpioPins[GPIO_CONFIG_3_JOY_2_FIRE_INDEX];

  config_3_userportPins[USERPORT_PB0] = gpioPins[GPIO_CONFIG_3_USERPORT_PB0_INDEX];
  config_3_userportPins[USERPORT_PB1] = gpioPins[GPIO_CONFIG_3_USERPORT_PB1_INDEX];
  config_3_userportPins[USERPORT_PB2] = gpioPins[GPIO_CONFIG_3_USERPORT_PB2_INDEX];
  config_3_userportPins[USERPORT_PB3] = gpioPins[GPIO_CONFIG_3_USERPORT_PB3_INDEX];
  config_3_userportPins[USERPORT_PB4] = gpioPins[GPIO_CONFIG_3_USERPORT_PB4_INDEX];
  config_3_userportPins[USERPORT_PB5] = gpioPins[GPIO_CONFIG_3_USERPORT_PB5_INDEX];
  config_3_userportPins[USERPORT_PB6] = gpioPins[GPIO_CONFIG_3_USERPORT_PB6_INDEX];
  config_3_userportPins[USERPORT_PB7] = gpioPins[GPIO_CONFIG_3_USERPORT_PB7_INDEX];
}

// Setup GPIO pins for DPI
void ViceScreenApp::SetupGPIOForDPI() {
  for (int i=0; i< 28; i++) {
    DPIPins[i] =
      new CGPIOPin(i, GPIOModeAlternateFunction2, &mGPIOManager);
  }
}

void ViceScreenApp::SetupGPIO() {
  if (mViceOptions.DPIEnabled()) {
     SetupGPIOForDPI();
  } else {
     SetupGPIOForInput();
  }
}

//
// ViceStdioApp impl
//








static void diag_echo_file(FILE *out, const char *path, const char *keys[]) {
  FILE *in = fopen(path, "r");
  if (in == NULL) {
    fprintf(out, "  (%s non leggibile)\n", path);
    return;
  }
  char line[512];




  while (fgets(line, sizeof(line) - 1, in)) {
    for (int i = 0; keys[i] != NULL; i++) {
      if (strstr(line, keys[i]) != NULL &&
          (line[0] != '#' || strncmp(line, "# BMC64-", 8) == 0)) {
        int n = strlen(line);
        while (n > 0 && (line[n - 1] == '\r' || line[n - 1] == '\n')) {
          line[--n] = '\0';
        }
        fprintf(out, "  %s\n", line);
        break;
      }
    }
  }
  fclose(in);
}



#define DIAG_KEEP 32768









extern "C" void circle_caps_led_diag(char *riga, unsigned n);
extern "C" void circle_rapporti_usb_diag(char *buf, unsigned n);
extern "C" void circle_pad_diag(char *buf, unsigned n);
extern "C" void kbd_diag_alla_macchina(char *buf, unsigned n);
extern "C" void circle_tynemouth_diag(char *riga, unsigned n);
extern "C" int circle_tynemouth_diag117(char *riga, unsigned n);
#if RASPPI <= 3

extern "C" volatile unsigned bmc_dwhci_ssplit_nak, bmc_dwhci_csplit_nyet_max, bmc_dwhci_csplit_arresi,
    bmc_dwhci_falliti, bmc_dwhci_ultimo_fase, bmc_dwhci_ultimo_stato, bmc_dwhci_ultimo_ep;


extern "C" volatile unsigned bmc_dwhci_split_ripresi, bmc_dwhci_csplit_nak;


extern "C" volatile unsigned bmc_dwhci_toggle_ripresi;


extern "C" void bmc_usb_divisa_riga(char *buf, unsigned n) {
  static const char *const fasi[4] = {"nessuno", "senza split", "start split", "complete split"};
  unsigned fase = bmc_dwhci_ultimo_fase;
  snprintf(buf, n, "USB divisa (12 Mbit dietro l'hub): start split col NAK ripresi %u, NYET di fila al massimo %u "
                   "(prima dopo 3 si lasciava), complete split arresi %u, errori di transazione ripresi %u (prima "
                   "il trasferimento falliva), complete split col NAK del dispositivo %u, bit dei pacchetti sbagliato "
                   "al complete split ripresi %u (prima il trasferimento falliva); trasferimenti falliti %u, "
                   "l'ultimo: %s, stato 0x%08x, endpoint 0x%03x",
           bmc_dwhci_ssplit_nak, bmc_dwhci_csplit_nyet_max, bmc_dwhci_csplit_arresi, bmc_dwhci_split_ripresi,
           bmc_dwhci_csplit_nak, bmc_dwhci_toggle_ripresi, bmc_dwhci_falliti, fasi[fase <= 3 ? fase : 0],
           bmc_dwhci_ultimo_stato, bmc_dwhci_ultimo_ep);
}
#else


extern "C" void bmc_usb_divisa_riga(char *buf, unsigned n) {
  if (buf != 0 && n > 0) {
    snprintf(buf, n, "USB: xHCI (Pi 4 e Pi 5), niente trasferimenti divisi");
  }
}
#endif
extern "C" void circle_diag_schermo(const char *quando) {
  FILE *fp = fopen(bmc_diag_nome(), "a");
  if (fp == NULL) {
    return;
  }
  fprintf(fp, "\n-- lo schermo di BMX, %s: scalatore %d, shader V3D %d --\n",
          quando != NULL ? quando : "?", fbl_stato_scalatore(),
          fbl_stato_v3d());

  fprintf(fp, "   core 0 nella scheda a VICE partito: %d%s%s\n",
          bmc_core0_nella_scheda,
          bmc_core0_nella_scheda != 0 ? " volte, l'ultima: " : "",
          bmc_core0_nella_scheda != 0 && bmc_core0_nella_scheda_cosa != nullptr
              ? bmc_core0_nella_scheda_cosa : "");


  fprintf(fp, "   compiti di Circle: %u adesso, %u al massimo, %u posti\n", bmc_compiti_vivi, bmc_compiti_massimo, bmc_compiti_posti);


  {
    extern unsigned kbd_tasti_arrivati, kbd_tasti_col_gs;
    extern long kbd_ultimo_tasto;
    fprintf(fp, "   tastiera: %u tasti arrivati, %u col C64 GS "
                "(l'ultimo 0x%lx)\n",
            kbd_tasti_arrivati, kbd_tasti_col_gs,
            (unsigned long)kbd_ultimo_tasto);
  }



  {
    static char tasti[1200];
    circle_caps_led_diag(tasti, sizeof(tasti));
    fprintf(fp, "   spia del Caps Lock: %s\n", tasti);
    circle_rapporti_usb_diag(tasti, sizeof(tasti));
    fprintf(fp, "   tastiera USB, i rapporti: %s\n", tasti);
    kbd_diag_alla_macchina(tasti, sizeof(tasti));
    fprintf(fp, "   tastiera, i tasti alla macchina: %s\n", tasti);
    circle_tynemouth_diag(tasti, sizeof(tasti));
    fprintf(fp, "   tastiera Tynemouth: %s\n", tasti);
  }


  {
    static char pad[3200];
    circle_pad_diag(pad, sizeof(pad));
    fprintf(fp, "   pad USB: %s\n", pad);
  }


  {
    static char menu_vel[320];
    menu_velocita_diag(menu_vel, sizeof(menu_vel));
    fprintf(fp, "   menu F12: %s\n", menu_vel);
  }
  {
    static char t117[160];
    if (circle_tynemouth_diag117(t117, sizeof(t117))) {
      fprintf(fp, "   Tynemouth, i tasti tenuti (voce 117): %s\n", t117);
    }
  }
#if RASPPI <= 3


  {
    static char riga[640];
    bmc_usb_divisa_riga(riga, sizeof(riga));
    fprintf(fp, "   %s\n", riga);
  }
#endif
#if RASPPI >= 3




  {
    char riga[192];
    circle_ventola_diag(riga, sizeof(riga));
    fprintf(fp, "   ventola: %s\n", riga);
  }
#endif
  bmc_righe_boot_scrivi(fp);
  fclose(fp);


  printf("[DIAG] scritta: %s\n", quando != NULL ? quando : "?");
}






extern "C" void circle_diag_audio(const char *quando) {
  static const char *chi[] = { "niente", "VCHIQ", "HDMI diretto", "DAC USB" };
  FILE *fp = fopen(bmc_diag_nome(), "a");

  if (fp == NULL) {
    return;
  }
  fprintf(fp, "\n-- audio, %s --\n", quando != NULL ? quando : "?");
  fprintf(fp, "   uscita            %s, avvio %d, a %u Hz\n",
          chi[raspi_snd_dev < 4 ? raspi_snd_dev : 0], raspi_snd_play,
          raspi_snd_hz);




  fprintf(fp, "   canali            il VICE ne manda %u%s\n", raspi_snd_canali,
          raspi_snd_dev != 1 ? ""
          : raspi_snd_canali == 2 ? ", al VCHIQ due"
                                  : ", al VCHIQ due (raddoppiato)");



  fprintf(fp, "   SID 2 sul core 2  %lu pezzi calcolati\n", bmc_giri[2]);


  fprintf(fp, "   SID sul core 3    %lu pezzi calcolati\n", bmc_sid3_lavori);




  if (&sid_coda_permessa != nullptr && &sid_coda_tratti[0] != nullptr) {
    fprintf(fp, "   SID in coda       %s, tratti: core 2 %lu, core 0 %lu, "
                "core 3 %lu, core 1 %lu\n",
            !sid_coda_permessa ? "spenta (sid_coda=0)"
            : sid_coda_accesa ? "accesa" : "pronta",
            sid_coda_tratti[2], sid_coda_tratti[0], sid_coda_tratti[3],
            sid_coda_tratti[1]);
    fprintf(fp, "   coda dei SID      %lu fermate, %lu volte il core 1, "
                "%lu letture, %lu errori\n",
            sid_coda_fermate, sid_coda_core1, sid_coda_letture,
            sid_coda_errori);
    if (&sound_coda_chip != nullptr && sound_coda_chip != nullptr && sound_coda_chip[0] != 0) {
      fprintf(fp, "   coda, la macchina %s al rigioco, %lu tratti rigiocati\n", sound_coda_chip,
              &sound_coda_rigiocati != nullptr ? sound_coda_rigiocati : 0UL);
    }
  }
  if (raspi_snd_dev == 1) {



    const unsigned trascorsi = CTimer::GetClockTicks() - raspi_vchiq_inizio;
    const unsigned long consumati = raspi_vchiq_byte > raspi_vchiq_coda
                                        ? raspi_vchiq_byte - raspi_vchiq_coda
                                        : 0;
    const unsigned long al_secondo =
        trascorsi > 0 ? (unsigned long)((unsigned long long)consumati *
                                        1000000ULL / trascorsi)
                      : 0;
    fprintf(fp, "   VC4 consuma       %lu byte/s in %u,%u s (atteso 176400)\n",
            al_secondo, trascorsi / 1000000, (trascorsi / 100000) % 10);
    fprintf(fp, "   attese coda piena %lu  (atteso 0)\n", raspi_vchiq_attese);
  }



  if (raspi_snd_dev == 2) {
    fprintf(fp, "   porta HDMI        %u\n", raspi_snd_porta);
  }
#if RASPPI >= 4
  for (unsigned porta = 0; porta < 2; porta++) {
    uintptr base, pacchetti, mai;
    unsigned dreq;
    CHDMISoundBaseDevice::GetPortLayout(porta, &base, &pacchetti, &mai, &dreq);
    fprintf(fp, "   registri HDMI%u    hdmi 0x%lx  packet 0x%lx  mai 0x%lx  dreq %u\n",
            porta, (unsigned long)base, (unsigned long)pacchetti,
            (unsigned long)mai, dreq);
  }
#endif
  fprintf(fp, "   volume            %u%% (%d centesimi di dB)\n",
          raspi_snd_vol_pct, raspi_snd_vol_cb);
  fprintf(fp, "   picco del VICE    %u su 32767%s\n", raspi_snd_picco,
          raspi_snd_picco > 20000 ? "  <-- vicino al fondo scala" : "");
  fprintf(fp, "   campioni mandati  %lu\n", raspi_snd_written);
  fprintf(fp, "   coda vuota        %lu volte  (i buchi)\n", raspi_snd_vuoti);
  fprintf(fp, "   campioni buttati  %lu  (coda piena)\n", raspi_snd_scartati);
  fprintf(fp, "   campioni tagliati %lu  (dal guadagno del volume)%s\n",
          raspi_snd_tagliati,
          raspi_snd_tagliati > 0 ? "  <-- il volume storce il suono" : "");
  fprintf(fp, "   riaperture        %u  (l'ultima ha detto %d)\n",
          raspi_snd_restarts, raspi_snd_restart);
  fprintf(fp, "   cambi d'uscita    %u  (DAC sparito %u volte)\n",
          raspi_snd_cambi, raspi_snd_assenze);


  radio_sid_diag(fp);
  fclose(fp);
}




void ViceStdioApp::ScriviListeDopoLaUsb(void) {
  usblog_vl805();
  usblog_elenco("dopo l'avvio della USB");
  circle_diag_schermo("dopo l'avvio della USB");
  circle_diag_audio("dopo l'avvio della USB");
}

void ViceStdioApp::WriteBootDiag(void) {



  static char keep[DIAG_KEEP + 1];
  unsigned kept = 0;
  {






    FILE *old = fopen(bmc_diag_nome(), "r");
    if (old != NULL) {
      long dim = 0;
      if (fseek(old, 0, SEEK_END) == 0) {
        dim = ftell(old);
      }
      long da = dim > DIAG_KEEP ? dim - DIAG_KEEP : 0;
      if (fseek(old, da, SEEK_SET) == 0) {
        kept = fread(keep, 1, DIAG_KEEP, old);
      }
      fclose(old);
      keep[kept] = '\0';
      if (da > 0 && kept > 0) {

        char *inizio = strstr(keep, "\n========");
        if (inizio == NULL) {
          inizio = strchr(keep, '\n');
        }
        if (inizio != NULL) {
          unsigned via = (unsigned)(inizio + 1 - keep);
          memmove(keep, inizio + 1, kept - via);
          kept -= via;
        } else {
          kept = 0;
        }
      }
    }
  }
  keep[kept] = '\0';

  FILE *fp = fopen(bmc_diag_nome(), "w");
  if (fp == NULL) {
    return;
  }
  if (kept > 0) {
    fwrite(keep, 1, kept, fp);
  }
  fprintf(fp, "\n========================================\n");
  fprintf(fp, "BMC64 - diagnosi di avvio\n");
  fprintf(fp, "kernel            %s\n", GetKernelName());
  fprintf(fp, "machine_timing    %u\n", mViceOptions.GetMachineTiming());
  fprintf(fp, "enable_dpi        %d\n", mViceOptions.DPIEnabled() ? 1 : 0);
  fprintf(fp, "audio_out         %d (0=auto 1=jack 2=hdmi 3=usb)\n",
          (int)mViceOptions.GetAudioOut());
  fprintf(fp, "audio vchiq forz. %d\n", mViceOptions.AudioForceVCHIQ() ? 1 : 0);
  fprintf(fp, "modello del Pi    %s\n", CMachineInfo::Get()->GetMachineName());

  fprintf(fp, "revisione         %06x\n",
          (unsigned)CMachineInfo::Get()->GetRevisionRaw());

  {
    const unsigned alimentazione = bmc_alimentazione_chiedi();
    fprintf(fp, "firmware          %u\n", bmc_firmware_versione());
    fprintf(fp, "alimentazione     %s (0x%08x)\n",
            bmc_alimentazione_it(alimentazione), alimentazione);
  }
  fprintf(fp, "microSD           %u MHz%s\n", bmc_emmc_mhz,
          bmc_emmc_rallentate ? " (tornata da 50 dopo un errore)" : "");
  fprintf(fp, "jack cuffie       %s\n",
          uscita_audio_ha_il_jack(CMachineInfo::Get()->GetMachineModel())
              ? "si'" : "no (audio_out=analog suona dall'HDMI)");
  fprintf(fp, "\n-- video --\n");
  fprintf(fp, "display firmware  %u x %u\n", raspi_disp_w, raspi_disp_h);
  fprintf(fp, "display aperto    %u  di %u\n", raspi_fb_display,
          raspi_fb_displays);
  fprintf(fp, "display chiesto   %d  (fb_display, Main HDMI Output)\n",
          circle_fb_display_chiesto());
  fprintf(fp, "composito AV      %s\n",
          !circle_composito_chiesto() ? "no"
          : fbl_stato_scalatore()
              ? "si' (composito=1: HDMI spenta, jack, strati sullo "
                "scalatore della GPU)"
              : "si' (composito=1: HDMI spenta, jack, schermo al firmware, "
                "composto dal core 3)");

  fprintf(fp, "uscita all'avvio  %s\n", uscita_avvio_perche());
  fprintf(fp, "framebuffer chies %u x %u\n", raspi_fb_ask_w, raspi_fb_ask_h);
  fprintf(fp, "framebuffer avuto %u x %u\n", raspi_fb_got_w, raspi_fb_got_h);
  fprintf(fp, "pitch / size      %u / %u byte\n", raspi_fb_pitch,
          raspi_fb_size);
  fprintf(fp, "pagine            %u\n", raspi_fb_pages);
  fprintf(fp, "scalatore (kms)   %d  (1 = lo schermo di BMX sull'HVS, 0 = ripiego sul framebuffer del firmware)\n",
          fbl_stato_scalatore());
  fprintf(fp, "\n-- lo schermo di BMX: le righe \"boot:\" del driver --\n");
  bmc_righe_boot_scrivi(fp);

  fprintf(fp, "\n-- cosa e' stato CHIESTO al firmware --\n");
  {
    static const char *cfg_keys[] = {
      "hdmi_group", "hdmi_mode", "hdmi_timings", "hdmi_cvt", "hdmi_drive",
      "sdtv_mode", "dpi_group", "dpi_mode", "dpi_timings",
      "dpi_output_format", "enable_dpi_lcd", "display_default_lcd",
      "kernel=", "arm_freq",



      "_freq", "force_turbo", "over_voltage", "arm_boost", "[",
      "BMC64-", NULL
    };
    static const char *cmd_keys[] = { "machine_timing", "hdmi_group",
                                      "v3dcrt", NULL };
    fprintf(fp, "config.txt:\n");
    diag_echo_file(fp, "/config.txt", cfg_keys);
    fprintf(fp, "cmdline.txt:\n");
    diag_echo_file(fp, "/cmdline.txt", cmd_keys);
  }

  fprintf(fp, "\nprova modo video in corso: %s\n",
          vidtrial_pending() ? "SI" : "no");
  fclose(fp);
}

void ViceStdioApp::InitBootStat() {
  FILE *fp;
#if defined(RASPI_C64DTV)
  fp = fopen("/C64DTV/bootstat.txt", "r");
#elif defined(RASPI_SCPU64)
  fp = fopen("/SCPU64/bootstat.txt", "r");
#elif defined(RASPI_C64)

  fp = emux_c64u ? fopen("/C64U/bootstat.txt", "r") : NULL;
  if (fp == NULL) {
    fp = fopen("/C64/bootstat.txt", "r");
  }
#elif defined(RASPI_C128)
  fp = fopen("/C128/bootstat.txt", "r");
#elif defined(RASPI_VIC20)
  fp = fopen("/VIC20/bootstat.txt", "r");
#elif defined(RASPI_PLUS4)
  fp = fopen("/PLUS4/bootstat.txt", "r");
#elif defined(RASPI_PLUS4EMU)
  fp = NULL;
#elif defined(RASPI_PET)
  fp = fopen("/PET/bootstat.txt", "r");
#else
  #error Unknown RASPI_ variant
#endif

  if (fp == NULL) {
    printf("Could not find bootstat. Using default list.\n");

    CGlueStdioInitBootStat(dflt_bootStatNum, dflt_bootStatWhat,
                           dflt_bootStatFile, dflt_bootStatSize);

    return;
  }

  char line[80];
  int num = 0;


  while (fgets(line, 79, fp)) {
    if (strlen(line) == 0)
      continue;
    if (line[0] == '#')
      continue;
    char *what = strtok(line, ",");
    if (what == NULL)
      continue;
    char *file = strtok(NULL, ",");
    if (file == NULL)
      continue;
    char *size = strtok(NULL, ",");
    if (size == NULL)
      continue;
    if (size[strlen(size) - 1] == '\n') {
      size[strlen(size) - 1] = '\0';
    }

    if (num >= MAX_BOOTSTAT_LINES) {
      printf("Warning: bootstat.txt too long, max %d entries\n",
             MAX_BOOTSTAT_LINES);
      break;
    }

    if (strcmp(what, "stat") == 0) {
      if (strcmp(file, "d1541II") == 0) {
        // Ignore legacy d1541II faking found file without a fully
        // qualified path.
        printf("Ignoring d1541II in bootstat.txt\n");
        continue;
      }
      mBootStatWhat[num] = BOOTSTAT_WHAT_STAT;
    } else if (strcmp(what, "fail") == 0) {
      if (strcmp(file,"rpi_pos.vkm") == 0) {
        // Ignore legacy mistake blocking rpi_pos.vkm
        printf("Ignoring rpi_pos.vkm in bootstat.txt\n");
        continue;
      }
      mBootStatWhat[num] = BOOTSTAT_WHAT_FAIL;
    } else {
      printf("Ignoring unknown bootstat.txt '%s'\n", what);
      continue;
    }

    // These never get freed...
    mBootStatFile[num] = (char *)malloc(MAX_BOOTSTAT_FLEN);
    strncpy(mBootStatFile[num], file, MAX_BOOTSTAT_FLEN - 1);
    mBootStatFile[num][MAX_BOOTSTAT_FLEN - 1] = '\0';
    mBootStatSize[num] = atoi(size);

    num++;
  }

  fclose(fp);
  printf("bootstat.txt: %d voci\n", num);

  CGlueStdioInitBootStat(num, mBootStatWhat, (const char **)mBootStatFile,
                         mBootStatSize);
}

void ViceStdioApp::DisableBootStat() {
  CGlueStdioInitBootStat(0, nullptr, nullptr, nullptr);
}


static bool LeggiIndirizzo(const char *testo, u8 *byte) {
  unsigned a, b, c, d;
  char dopo = 0;
  int n = sscanf(testo, "%u.%u.%u.%u%c", &a, &b, &c, &d, &dopo);
  if (n < 4 || (n == 5 && dopo != '\n' && dopo != '\r' && dopo != ' ') ||
      a > 255 || b > 255 || c > 255 || d > 255) {
    return false;
  }
  byte[0] = a; byte[1] = b; byte[2] = c; byte[3] = d;
  return true;
}


static bool rete_nel_file(const char *nome) {
  FILE *f = fopen(nome, "r");
  if (f == nullptr) {
    return false;
  }
  char riga[192];
  int scelta = 0, sua = 0, letta;
  while (fgets(riga, sizeof(riga), f) != nullptr) {
    if (sscanf(riga, "network_device=%d", &letta) == 1) {
      scelta = letta;
    } else if (sscanf(riga, "network_own=%d", &letta) == 1) {
      sua = letta;
    }
  }
  fclose(f);
  return scelta > 0 || sua;
}

void ViceStdioApp::LoadNetworkDevice() {
  memset(mStaticAddress, 0, sizeof(mStaticAddress));
  const char *settings_path;
#if defined(RASPI_C64DTV)
  settings_path = "/settings-c64dtv.txt";
#elif defined(RASPI_SCPU64)
  settings_path = "/settings-scpu64.txt";
#elif defined(RASPI_C64)

  settings_path = cmdline_cifra("lettore_sid") == 1 ? "/settings-sidplayer.txt" : "/settings.txt";

  if (!emux_c64u && cmdline_cifra("lettore_sid") != 1 && cmdline_cifra("max_machine") == 1 && rete_nel_file("/settings-max.txt")) {
    settings_path = "/settings-max.txt";
  }
#elif defined(RASPI_C128)
  settings_path = "/settings-c128.txt";
#elif defined(RASPI_VIC20)
  settings_path = "/settings-vic20.txt";
#elif defined(RASPI_MEGA65)
  settings_path = "/settings-mega65.txt";
#elif defined(RASPI_PLUS4EMU)
  settings_path = "/settings-plus4emu.txt";
#elif defined(RASPI_PLUS4)
  settings_path = "/settings-plus4.txt";
#elif defined(RASPI_PET)
  settings_path = "/settings-pet.txt";
#else
  return;
#endif



  if (emux_c64u && strcmp(settings_path, "/settings.txt") == 0) {
    const bool sua = rete_nel_file("/settings-c64u.txt");
    if (sua) {
      settings_path = "/settings-c64u.txt";
    }
    CLogger::Get()->Write(GetKernelName(), LogNotice, "[516] C64U: la rete da %s", settings_path);
  }

  FILE *settings = fopen(settings_path, "r");
  if (settings == nullptr) {
    return;
  }


  char line[192];
  int ntp_acceso = 1, ntp_minuti = 15;
  char ntp_server[128] = "pool.ntp.org", ntp_riserva[128] = "";
  bool ntp_letto = false;
  while (fgets(line, sizeof(line), settings) != nullptr) {
    int network_device;
    if (sscanf(line, "network_device=%d", &network_device) == 1 &&
        network_device >= 0 && network_device <= 2) {
      mNetworkDevice = network_device;
      continue;
    }

    int timezone_offset_minutes;
    if (sscanf(line, "timezone_offset_minutes=%d",
               &timezone_offset_minutes) == 1 &&
        timezone_offset_minutes >= -12 * 60 &&
        timezone_offset_minutes <= 14 * 60) {
      mTimezoneOffsetMinutes = timezone_offset_minutes;
      continue;
    }

    int valore;
    if (sscanf(line, "timezone_dst=%d", &valore) == 1 &&
        valore >= 0 && valore <= 2) {
      mTimezoneDst = valore;
      continue;
    }
    if (sscanf(line, "network_address_mode=%d", &valore) == 1) {
      mAddressMode = valore == 1 ? 1 : 0;
      continue;
    }


    if (sscanf(line, "ntp_enabled=%d", &valore) == 1) {
      ntp_acceso = valore ? 1 : 0;
      continue;
    }
    if (sscanf(line, "ntp_interval_min=%d", &valore) == 1) {
      ntp_minuti = valore;
      continue;
    }
    {
      static const char *const testi[2] = {"ntp_server=", "ntp_fallback="};
      char *dove[2] = {ntp_server, ntp_riserva};
      bool preso = false;
      for (int i = 0; i < 2 && !preso; i++) {
        size_t lunga = strlen(testi[i]);
        if (strncmp(line, testi[i], lunga) == 0) {
          size_t n = strcspn(line + lunga, "\r\n");
          if (n > sizeof(ntp_server) - 1) {
            n = sizeof(ntp_server) - 1;
          }
          memcpy(dove[i], line + lunga, n);
          dove[i][n] = '\0';
          ntp_letto = true;
          preso = true;
        }
      }
      if (preso) {
        continue;
      }
    }
    static const char *const chiavi[4] = {
        "network_ip=", "network_netmask=", "network_gateway=", "network_dns="};
    for (int i = 0; i < 4; i++) {
      size_t lunga = strlen(chiavi[i]);
      if (strncmp(line, chiavi[i], lunga) == 0 &&
          !LeggiIndirizzo(line + lunga, mStaticAddress[i])) {
        memset(mStaticAddress[i], 0, 4);
      }
    }
  }
  fclose(settings);

  if (ntp_letto || ntp_acceso != 1 || ntp_minuti != 15) {
    circle_ntp_imposta(ntp_acceso, ntp_server, ntp_riserva, ntp_minuti);
  }
}



extern "C" {
unsigned bmc_finestra_tcp = 0;
int bmc_rete_wlan = 0;
}





CNetSubSystem *ViceStdioApp::NuovaRete(TNetDeviceType tipo) {
  const u8 *ip = 0, *maschera = 0, *gateway = 0, *dns = 0;
  static const u8 maschera24[4] = {255, 255, 255, 0};
  if (mAddressMode == 1 && (mStaticAddress[0][0] | mStaticAddress[0][1] |
                            mStaticAddress[0][2] | mStaticAddress[0][3])) {
    ip = mStaticAddress[0];
    maschera = (mStaticAddress[1][0] | mStaticAddress[1][1] |
                mStaticAddress[1][2] | mStaticAddress[1][3])
                   ? mStaticAddress[1] : maschera24;
    gateway = mStaticAddress[2];
    dns = mStaticAddress[3];
    mLogger.Write(GetKernelName(), LogNotice, "Networking: static IP %u.%u.%u.%u",
                  ip[0], ip[1], ip[2], ip[3]);
  }















#if RASPPI == 3
  const unsigned finestra_tcp = tipo == NetDeviceTypeWLAN ? 44 : 10;
#else
  const unsigned finestra_tcp = 44;
#endif
  CTCPConnection::SetReceiveWindow(finestra_tcp);
  bmc_finestra_tcp = finestra_tcp;
  bmc_rete_wlan = tipo == NetDeviceTypeWLAN ? 1 : 0;
  mLogger.Write(GetKernelName(), LogNotice,
                "TCP receive window: %u segments (%s)", finestra_tcp,
                tipo == NetDeviceTypeWLAN ? "Wi-Fi" : "Ethernet");
  return new CNetSubSystem(ip, maschera, gateway, dns, circle_nome_in_rete(),
                           tipo);
}

void ViceStdioApp::InitializeNetwork() {
  if (mNetworkDevice == 0) {
    SetNetworkStatus(CIRCLE_NETWORK_DISABLED);
    mLogger.Write(GetKernelName(), LogNotice, "Networking not enabled");
    return;
  }

  if (mNetworkDevice == 1 &&
      ViceNetworkHasOnboardEthernet(mMachineInfo.GetMachineModel())) {
    SetNetworkStatus(CIRCLE_NETWORK_ETHERNET_INITIALIZING);
    mNet = NuovaRete(NetDeviceTypeEthernet);
    if (!mNet->Initialize(FALSE)) {
      SetNetworkStatus(CIRCLE_NETWORK_ETHERNET_INIT_FAILED);
      mLogger.Write(GetKernelName(), LogError,
                    "Cannot initialize Ethernet network stack");
      delete mNet;
      mNet = nullptr;
    } else {
#if RASPPI == 4


      if (mNet->GetNetDeviceLayer()->RestartAutoNegotiation() < 0) {
        mLogger.Write(GetKernelName(), LogWarning, "Ethernet link restart failed");
      }
#endif
      ViceNetworkSetSubsystem(mNet);
      StartNetworkTimeSync(mNet);
      SetNetworkStatus(CIRCLE_NETWORK_ETHERNET_WAITING_FOR_DHCP);
      mLogger.Write(GetKernelName(), LogNotice, "Networking: Ethernet initialized");
    }
    return;
  }

  if (mNetworkDevice == 1) {
    mLogger.Write(GetKernelName(), LogNotice,
                  "Ethernet selected, but this Raspberry Pi has no onboard Ethernet; disabling networking");
    mNetworkDevice = 0;
    SetNetworkStatus(CIRCLE_NETWORK_DISABLED);
    return;
  }

  if (!ViceNetworkHasOnboardWifi(mMachineInfo.GetMachineModel())) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_UNAVAILABLE);
    mLogger.Write(GetKernelName(), LogError,
                  "Wi-Fi selected, but this Raspberry Pi has no onboard WLAN");
    return;
  }

  CString firmwarePath;
  CString configPath;
  firmwarePath.Format("%s:/firmware/", mViceOptions.GetDiskVolume());
  configPath.Format("%s:/wpa_supplicant.conf", mViceOptions.GetDiskVolume());

  if (!ViceNetworkHasWifiFirmware((const char *)firmwarePath)) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_FIRMWARE_MISSING);
    mLogger.Write(GetKernelName(), LogError,
                  "Wi-Fi firmware is missing from %s",
                  (const char *)firmwarePath);
    return;
  }

  FIL configFile;
  if (f_open(&configFile, (const char *)configPath, FA_READ) != FR_OK) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_CONFIG_MISSING);
    mLogger.Write(GetKernelName(), LogError,
                  "Wi-Fi enabled but WPA config is missing: %s",
                  (const char *)configPath);
    return;
  }
  f_close(&configFile);

  SetNetworkStatus(CIRCLE_NETWORK_WIFI_DEVICE_INITIALIZING);
  mWLAN = new CBcm4343Device((const char *)firmwarePath);
  if (!mWLAN->Initialize()) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_DEVICE_INIT_FAILED);
    mLogger.Write(GetKernelName(), LogError, "Cannot initialize WLAN");



    mWLANNonPartito = mWLAN;
    mWLAN = nullptr;
    return;
  }

  mNet = NuovaRete(NetDeviceTypeWLAN);
  if (!mNet->Initialize(FALSE)) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_NETWORK_INIT_FAILED);
    mLogger.Write(GetKernelName(), LogError, "Cannot initialize WLAN network stack");
    delete mNet;
    mNet = nullptr;
    delete mWLAN;
    mWLAN = nullptr;
    return;
  }
  ViceNetworkSetSubsystem(mNet);
  StartNetworkTimeSync(mNet);
  SetNetworkStatus(CIRCLE_NETWORK_WIFI_WPA_INITIALIZING);
  mLogger.Write(GetKernelName(), LogNotice, "Networking: Wi-Fi initialized");

  mWPASupplicant = new CWPASupplicant((const char *)configPath);
  if (!mWPASupplicant->Initialize()) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_WPA_INIT_FAILED);
    mLogger.Write(GetKernelName(), LogError, "Cannot initialize WPA supplicant");
    delete mWPASupplicant;
    mWPASupplicant = nullptr;
  } else {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_CONNECTING);
  }
}

void ViceStdioApp::SetNetworkStatus(int status) {
  if (mNetworkStatus == status) {
    return;
  }
  mNetworkStatus = status;
  ViceNetworkNotifyStatusChanged();
}

int ViceStdioApp::GetNetworkStatus(void) const {
  if (mNet != nullptr && mNet->IsRunning()) {
    CString address;
    mNet->GetConfig()->GetIPAddress()->Format(&address);
    if (strcmp((const char *)address, "0.0.0.0") != 0) {
      return mNetworkDevice == 1 ? CIRCLE_NETWORK_ETHERNET_CONNECTED
                                 : CIRCLE_NETWORK_WIFI_CONNECTED;
    }
  }

  return mNetworkStatus;
}

int ViceStdioApp::WifiIsRunning(void) const {
  return ViceNetworkHasOnboardWifi(mMachineInfo.GetMachineModel()) && mWLAN != nullptr;
}

int ViceStdioApp::ConnectWifi(void) {
  if (!ViceNetworkHasOnboardWifi(mMachineInfo.GetMachineModel())) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_UNAVAILABLE);
    return 0;
  }

  if (mWLAN == nullptr) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_DEVICE_NOT_INITIALIZED);
    mLogger.Write(GetKernelName(), LogError,
                  "Wi-Fi connection requested without WLAN");
    return 0;
  }

  CString config_path;
  config_path.Format("%s:/wpa_supplicant.conf", mViceOptions.GetDiskVolume());
  SetNetworkStatus(CIRCLE_NETWORK_WIFI_CONNECTING);
  mLogger.Write(GetKernelName(), LogNotice,
                "Wi-Fi reconnecting with %s", (const char *)config_path);
  delete mWPASupplicant;
  mWPASupplicant = new CWPASupplicant((const char *)config_path);
  if (!mWPASupplicant->Initialize()) {
    SetNetworkStatus(CIRCLE_NETWORK_WIFI_WPA_INIT_FAILED);
    mLogger.Write(GetKernelName(), LogError,
                  "Cannot restart WPA supplicant");
    delete mWPASupplicant;
    mWPASupplicant = nullptr;
    return 0;
  }

  unsigned int connect_started_at = CTimer::GetClockTicks();
  while (!CWPASupplicant::IsConnected()) {
    if ((unsigned int)(CTimer::GetClockTicks() - connect_started_at) >=
        WIFI_CONNECT_TIMEOUT_US) {
      mLogger.Write(GetKernelName(), LogError,
                    "Wi-Fi connection timed out after %u seconds",
                    WIFI_CONNECT_TIMEOUT_US / 1000000);
      SetNetworkStatus(CIRCLE_NETWORK_WIFI_CONNECTION_TIMEOUT);
      return 0;
    }
    CScheduler::Get()->MsSleep(100);
  }
  mLogger.Write(GetKernelName(), LogNotice, "Wi-Fi connected");
  SetNetworkStatus(CIRCLE_NETWORK_WIFI_CONNECTED);
  return 1;
}

int ViceStdioApp::ScanWifiAccessPoints(struct wifi_access_point *access_points,
                                       unsigned int max_access_points) {
  if (!ViceNetworkHasOnboardWifi(mMachineInfo.GetMachineModel())) {
    return 0;
  }



  if (mWLAN == nullptr) {
    if (mWLANNonPartito != nullptr) {
      mLogger.Write(GetKernelName(), LogError,
                    "Wi-Fi scan: the WLAN did not start before, not retried");
      return CIRCLE_WIFI_SCAN_NOT_STARTED;
    }
    CString firmwarePath;
    firmwarePath.Format("%s:/firmware/", mViceOptions.GetDiskVolume());
    if (!ViceNetworkHasWifiFirmware((const char *)firmwarePath)) {
      mLogger.Write(GetKernelName(), LogError,
                    "Wi-Fi scan: firmware is missing from %s",
                    (const char *)firmwarePath);
      return CIRCLE_WIFI_SCAN_NO_FIRMWARE;
    }
    mWLAN = new CBcm4343Device((const char *)firmwarePath);
    if (!mWLAN->Initialize()) {
      mLogger.Write(GetKernelName(), LogError, "Wi-Fi scan: cannot initialize WLAN");
      mWLANNonPartito = mWLAN;
      mWLAN = nullptr;
      return CIRCLE_WIFI_SCAN_NOT_STARTED;
    }
    mLogger.Write(GetKernelName(), LogNotice, "Wi-Fi scan: WLAN started for the scan");
  }

  uint8_t buffer[FRAME_BUFFER_SIZE];
  unsigned int result_length;
  while (mWLAN->ReceiveScanResult(buffer, &result_length)) {
  }

  if (!mWLAN->Control("escan %u", 3)) {
    mLogger.Write(GetKernelName(), LogError, "Cannot start Wi-Fi scan");
    return 0;
  }

  unsigned int count = 0;
  unsigned int result_messages = 0;
  unsigned int scan_started_at = CTimer::GetClockTicks();
  do {
    count = ViceNetworkCollectWifiScanResults(mWLAN, access_points, max_access_points,
                                   count, &result_messages);
    CScheduler::Get()->MsSleep(100);
  } while ((unsigned int)(CTimer::GetClockTicks() - scan_started_at) <
           WIFI_SCAN_DURATION_US);

  mWLAN->Control("escan 0");
  count = ViceNetworkCollectWifiScanResults(mWLAN, access_points, max_access_points,
                                 count, &result_messages);
  mLogger.Write(GetKernelName(), LogNotice,
                "Wi-Fi scan received %u results, found %u access points",
                result_messages, count);
  return count;
}
bool ViceStdioApp::Initialize(void) {
  ViceNetworkSetStdioApp(this);
  if (!ViceScreenApp::Initialize()) {
    return false;
  }

  if (!mEMMC.Initialize()) {


    mLogger.Write(GetKernelName(), LogError,
                  "EMMC: Initialize() ha detto no, non si prosegue");
    return false;
  }

  int partition = mViceOptions.GetDiskPartition();
  int ss = 0;
  if (partition > 4) {
    // User is forcing a start sector by specifying
    // a partition above 4. Tell glue code partition
    // is 5 and this will set the start sector to what
    // they provided when the disk is mounted.
    ss = partition;
    partition = 5;
  }

  // When mounting, fatfs gets ":" appended.  But StdioInit
  // does not.
  const char *volumeName = mViceOptions.GetDiskVolume();
  char fatFsVol[VOLUME_NAME_LEN];
  strncpy(fatFsVol, volumeName, VOLUME_NAME_LEN - 2);
  strcat(fatFsVol, ":");

  CGlueStdioSetPartitionForVolume(volumeName, partition, ss);

  if (f_mount(&mFileSystemSD, fatFsVol, 1) != FR_OK) {
    mLogger.Write(GetKernelName(), LogError, "Cannot mount partition: %s",
                  fatFsVol);
    return false;
  }






  f_mount(&mFileSystemFLP1, "FLP1:", 0);
  f_mount(&mFileSystemFLP2, "FLP2:", 0);

  {




    extern DWORD g_nFatUltimaDataNota;
    char radice[VOLUME_NAME_LEN + 1];
    DIR dir;
    FILINFO info;
    strcpy(radice, fatFsVol);
    strcat(radice, "/");
    if (f_opendir(&dir, radice) == FR_OK) {
      while (f_readdir(&dir, &info) == FR_OK && info.fname[0] != 0) {
        const DWORD data = ((DWORD)info.fdate << 16) | info.ftime;
        const unsigned mese = (info.fdate >> 5) & 15;
        if (mese >= 1 && mese <= 12 && (info.fdate & 31) != 0 &&
            data > g_nFatUltimaDataNota) {
          g_nFatUltimaDataNota = data;
        }
      }
      f_closedir(&dir);
    }
  }







  {
    int edid = 0;
    TPropertyTagEDIDBlock blocco;
    memset(&blocco, 0, sizeof blocco);
    blocco.nBlockNumber = EDID_FIRST_BLOCK;
    CBcmPropertyTags Tags;
    if (Tags.GetTag(PROPTAG_GET_EDID_BLOCK, &blocco, sizeof blocco, 4) &&
        blocco.nStatus == EDID_STATUS_SUCCESS && blocco.Block[0] == 0x00 &&
        blocco.Block[1] == 0xFF && blocco.Block[6] == 0xFF &&
        blocco.Block[7] == 0x00) {
      edid = 1;
    }
    if (uscita_avvio(circle_board_type(),
                     bmc_firmware_versione() < 1000000000U ? 1 : 0,
                     (int)CBcmFrameBuffer::GetNumDisplays(), edid)) {
      WriteBootDiag();
      mLogger.Write(GetKernelName(), LogNotice, "uscita all'avvio: %s: si riparte",
                    uscita_avvio_perche());
      CTimer::SimpleMsDelay(200);
      reboot();
    }
  }
  WriteBootDiag();




  usblog_avvio();
  InitBootStat();


  bmc_core0_dove = "rete (WiFi, Ethernet)";
  {






    PeripheralEntry();
    u32 hi = read32(ARM_SYSTIMER_CHI);
    u32 lo = read32(ARM_SYSTIMER_CLO);
    if (hi != read32(ARM_SYSTIMER_CHI)) {
      hi = read32(ARM_SYSTIMER_CHI);
      lo = read32(ARM_SYSTIMER_CLO);
    }
    const u32 rsts = read32(ARM_PM_RSTS);
    PeripheralExit();
    const unsigned long soc_ms = ((((unsigned long)hi) << 32) | lo) / 1000;
    const unsigned long nostro_ms = (unsigned long)(CTimer::GetClockTicks64() / 1000);
    char riga[176];
    snprintf(riga, sizeof riga,
             "orologio del SoC %lu ms, nostro %lu ms: prima di noi %ld ms; RSTS 0x%08x",
             soc_ms, nostro_ms, (long)soc_ms - (long)nostro_ms, (unsigned)rsts);
    passo_nota(riga);
  }
  passo_nota("core 0: rete, inizio");
  LoadNetworkDevice();
  if (!ConfigureDaylightSaving(mTimezoneOffsetMinutes, mTimezoneDst)) {
    mLogger.Write(GetKernelName(), LogWarning, "Cannot configure timezone");
  }
#if RASPPI == 3



  const bool rete_dopo_usb = mNetworkDevice == 1;
  if (!rete_dopo_usb) {
    InitializeNetwork();
  }
#else
  InitializeNetwork();
#endif
  passo_nota("core 0: rete, fatta");
#if defined(RASPI_C64) && !defined(RASPI_SCPU64) && !defined(RASPI_C64DTV)



  bmc_wic64_avvia();

  if (emux_c64u) {
    bmc_uci_rete_avvia();
    bmc_uci_http_avvia();
    bmc_c64u_servizi_avvia();
  }
#endif
  bmc_core0_dove = "lancio del VICE";










  PrimaDelVice();

  // Now that emmc is initialized, launch
  // the emulator main loop on CORE 1 before USBHCII.
  int timing_int = mViceOptions.GetMachineTiming();
  if (timing_int == MACHINE_TIMING_NTSC_HDMI ||
      timing_int == MACHINE_TIMING_NTSC_CUSTOM_HDMI ||
      timing_int == MACHINE_TIMING_NTSC_COMPOSITE ||
      timing_int == MACHINE_TIMING_NTSC_DPI ||
      timing_int == MACHINE_TIMING_NTSC_CUSTOM_DPI) {
    strcpy(mTimingOption, "-ntsc");
  } else {
    strcpy(mTimingOption, "-pal");
  }
















  const bool dopo_usb = mViceOptions.ViceDopoUsb();
#ifdef ARM_ALLOW_MULTI_CORE
  if (!dopo_usb) {
    passo_nota("core 0: lancio del VICE, poi la USB");

    bmc_vice_partito = 1;
    DataMemBarrier();
    mEmulatorCore->LaunchEmulator(mTimingOption);
  } else {
    passo_nota("core 0: prima la USB, poi il VICE");
  }
#endif

#if RASPPI >= 3





  CUSBDeviceFactory::EnableAudioClass(
      mViceOptions.GetAudioOut() == VCHIQSoundDestinationUSB);
#endif

#if RASPPI == 4



  g_nXHCIIMODIAvvio = XHCI_IMODI_AVVIO_LENTO;
#endif
  // This takes 1.5 seconds to init.
  bmc_core0_dove = "USB: inizializzazione (1,5 s)";
  if (!mUSBHCII.Initialize()) {
    return false;
  }


















  bmc_dopo_usb_da_scrivere = 1;
  bmc_usb_pronta = 1;
  DataMemBarrier();
  bmc_core0_dove = "USB fatta";
#if RASPPI == 3



  if (rete_dopo_usb) {
    bmc_core0_dove = "rete via cavo (USB)";
    InitializeNetwork();
    bmc_core0_dove = "USB e rete fatte";
  }
#endif
#ifdef ARM_ALLOW_MULTI_CORE
  if (dopo_usb) {
    passo_nota("core 0: USB fatta, lancio del VICE");
    bmc_vice_partito = 1;
    DataMemBarrier();
    mEmulatorCore->LaunchEmulator(mTimingOption);
  }
#endif

  return true;
}

void ViceStdioApp::Cleanup(void) {
  ViceNetworkSetStdioApp(nullptr);
  delete mWPASupplicant;
  ViceNetworkSetSubsystem(nullptr);
  delete mNet;
  delete mWLAN;

  // When mounting, fatfs gets ":" appended.  But StdioInit
  // does not.
  const char *volumeName = mViceOptions.GetDiskVolume();
  char fatFsVol[VOLUME_NAME_LEN];
  strncpy(fatFsVol, volumeName, VOLUME_NAME_LEN - 2);
  strcat(fatFsVol, ":");

  if (f_mount(0, fatFsVol, 0) != FR_OK) {
    mLogger.Write(GetKernelName(), LogError, "Cannot unmount drive");
  }
  ViceScreenApp::Cleanup();
}

void ViceStdioApp::circle_find_usb(int (*usb)[3]) {
  CDevice* usb1 = CDeviceNameService::Get()->GetDevice ("umsd1", TRUE);
  (*usb)[0] = usb1 ? 1 : 0;
  CDevice* usb2 = CDeviceNameService::Get()->GetDevice ("umsd2", TRUE);
  (*usb)[1] = usb2 ? 1 : 0;
  CDevice* usb3 = CDeviceNameService::Get()->GetDevice ("umsd3", TRUE);
  (*usb)[2] = usb3 ? 1 : 0;
}

int ViceStdioApp::circle_mount_usb(int usb) {
  int status;
  switch (usb) {
     case 0:
       status = f_mount(&mFileSystemUSB1, "USB:", 1);
       break;
     case 1:





       status = f_mount(&mFileSystemUSB2, "USB2:", 1);
       break;
     case 2:
       status = f_mount(&mFileSystemUSB3, "USB3:", 1);
       break;
     default: return 0;
  }

  if (status != FR_OK) {
    mLogger.Write(GetKernelName(), LogError, "Cannot mount usb %d", usb);
    return 0;
  }

  return 1;
}

int ViceStdioApp::circle_unmount_usb(int usb) {
  int status;
  switch (usb) {
     case 0:
       status = f_mount(0, "USB:", 1);
       break;
     case 1:
       status = f_mount(0, "USB2:", 1);
       break;
     case 2:
       status = f_mount(0, "USB3:", 1);
       break;
     default: return 0;
  }

  if (status != FR_OK) {
    mLogger.Write(GetKernelName(), LogError, "Cannot unmount usb %d", usb);
    return 0;
  }

  return 1;
}




void ViceStdioApp::circle_find_floppy(int (*flp)[2]) {
  (*flp)[0] = CDeviceNameService::Get()->GetDevice("ufd1", TRUE) ? 1 : 0;
  (*flp)[1] = CDeviceNameService::Get()->GetDevice("ufd2", TRUE) ? 1 : 0;
}















extern volatile unsigned bmc_tcp_raq_accodati, bmc_tcp_raq_rimessi, bmc_tcp_raq_piena, bmc_tcp_raq_vecchi;
extern volatile unsigned bmc_tcp_tagliati, bmc_tcp_ritrasmessi, bmc_tcp_scadute;
extern volatile unsigned bmc_tcp_rinvii_parziali;
extern volatile unsigned bmc_tcp_a_meta, bmc_rete_rotti;

void ViceStdioApp::RegistraContatoriWlan(void) {



  {

    static unsigned tcp_prima[8] = {~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u, ~0u};
    const unsigned tcp_ora[8] = {bmc_tcp_raq_accodati, bmc_tcp_raq_rimessi, bmc_tcp_raq_piena, bmc_tcp_raq_vecchi,
                                 bmc_tcp_tagliati,    bmc_tcp_ritrasmessi, bmc_tcp_scadute,    bmc_tcp_rinvii_parziali};
    if (memcmp(tcp_ora, tcp_prima, sizeof(tcp_ora)) != 0) {
      memcpy(tcp_prima, tcp_ora, sizeof(tcp_ora));
      mLogger.Write("tcp", LogNotice,
                    "contatori: fuori ordine in coda %u, rimessi in fila %u, buttati a coda piena %u, pezzi gia' "
                    "ricevuti tolti %u, segmenti tagliati %u; ritrasmessi %u, connessioni scadute %u, "
                    "rimandati alla conferma %u",
                    tcp_ora[0], tcp_ora[1], tcp_ora[2], tcp_ora[3], tcp_ora[4], tcp_ora[5], tcp_ora[6], tcp_ora[7]);
    }
  }
  {

    static unsigned a_meta_prima = 0, rotti_prima = 0;
    const unsigned a_meta = bmc_tcp_a_meta, rotti = bmc_rete_rotti;
    if (a_meta != a_meta_prima || rotti != rotti_prima) {
      a_meta_prima = a_meta;
      rotti_prima = rotti;
      mLogger.Write("tcp", LogNotice, "contatori: collegamenti lasciati a meta' e chiusi %u, pacchetti rotti buttati %u", a_meta, rotti);
    }
  }
  static unsigned long rx_prima = ~0UL;
  static unsigned long tx_prima = ~0UL;
  if (mWLAN == nullptr) {
    return;
  }
  bmx_wlan_flow_status_t s;
  memset(&s, 0, sizeof(s));
  if (!mWLAN->GetFlowStatus(&s)) {
    return;
  }
  if ((unsigned long)s.rx_data_frames == rx_prima &&
      (unsigned long)s.tx_frames == tx_prima) {
    return;
  }
  rx_prima = (unsigned long)s.rx_data_frames;
  tx_prima = (unsigned long)s.tx_frames;
  mLogger.Write("wlan", LogNotice,
                "contatori: ricevuti %lu frame (bus SDIO %lu us, il piu' lungo "
                "%lu; turno ceduto %lu volte per %lu us, il piu' lungo %lu; "
                "lucchetto %lu us), mandati %lu frame (finestra piena %lu "
                "volte, la piu' lunga %lu ms; flusso fermo %lu volte, il piu' "
                "lungo %lu ms)",
                rx_prima, (unsigned long)s.rx_sdio_us,
                (unsigned long)s.rx_sdio_max_us,
                (unsigned long)s.rx_pktlock_yield_calls,
                (unsigned long)s.rx_pktlock_yield_us,
                (unsigned long)s.rx_pktlock_yield_max_us,
                (unsigned long)s.rx_pktlock_wait_us, tx_prima,
                (unsigned long)s.tx_window_stalls,
                (unsigned long)s.tx_window_stall_max_ms,
                (unsigned long)s.tx_flow_stalls,
                (unsigned long)s.tx_flow_stall_max_ms);
}
