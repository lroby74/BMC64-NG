// vice_network.cpp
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
#include "vice_network.h"
#include "network_time_sync.h"
#include "third_party/common/circle.h"
#include "fbl.h"

#include <circle/net/dnsclient.h>
#include <circle/net/httpclient.h>
#include <circle/net/ipaddress.h>

#include <circle/net/in.h>
#include <circle/net/socket.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/netdevice.h>
#include <stdlib.h>
#include <string.h>

#include <stddef.h>

static CNetSubSystem *network_subsystem;
static ViceStdioApp *stdio_app;
static circle_network_status_changed_handler_t *network_status_changed_handler;

static const int acia_network_addresses[] = CIRCLE_ACIA_NETWORK_ADDRESS_VALUES;

static int IsAciaNetworkAddress(int address) {
  for (int index = 0;
       index < (int)(sizeof(acia_network_addresses) /
                     sizeof(acia_network_addresses[0])); index++) {
    if (acia_network_addresses[index] == address) {
      return 1;
    }
  }
  return 0;
}

static int HasOnboardWLAN(TMachineModel machine_model) {
  switch (machine_model) {
  case MachineModelZeroW:
  case MachineModelZero2W:
  case MachineModel3B:
  case MachineModel3APlus:
  case MachineModel3BPlus:
  case MachineModel4B:
  case MachineModel400:
  case MachineModelCM4:
  case MachineModelCM4S:
  case MachineModel5:
  case MachineModel500:
  case MachineModelCM5:
    return 1;
  default:
    return 0;
  }
}

static int HasOnboardEthernet(TMachineModel machine_model) {
  switch (machine_model) {
  case MachineModel2B:
  case MachineModel3B:
  case MachineModel3BPlus:
  case MachineModel4B:
  case MachineModel400:
  case MachineModel5:
  case MachineModel500:
  case MachineModelCM5:
    return 1;
  default:
    return 0;
  }
}

static bool HasWifiFirmwareFile(const char *firmware_path,
                                const char *filename) {
  CString path;
  path.Format("%s%s", firmware_path, filename);

  FIL file;
  if (f_open(&file, (const char *)path, FA_READ) != FR_OK) {
    return false;
  }
  bool has_contents = f_size(&file) > 0;
  f_close(&file);
  return has_contents;
}




static const char *MissingWifiFirmware(const char *firmware_path) {
  const char *firmware_files[] = {
#if RASPPI >= 5
      "brcmfmac43455-sdio.raspberrypi,5-model-b.bin",
      "brcmfmac43455-sdio.raspberrypi,5-model-b.txt",
      "brcmfmac43455-sdio.raspberrypi,5-model-b.clm_blob",
#else
      "brcmfmac43430-sdio.bin",
      "brcmfmac43430-sdio.txt",
      "brcmfmac43430-sdio.clm_blob",
      "brcmfmac43436-sdio.bin",
      "brcmfmac43436-sdio.txt",
      "brcmfmac43436-sdio.clm_blob",
      "brcmfmac43436s-sdio.bin",
      "brcmfmac43436s-sdio.txt",
      "brcmfmac43455-sdio.bin",
      "brcmfmac43455-sdio.clm_blob",
      "brcmfmac43455-sdio.txt",
#endif
  };

  for (unsigned int index = 0;
       index < sizeof(firmware_files) / sizeof(firmware_files[0]); index++) {
    if (!HasWifiFirmwareFile(firmware_path, firmware_files[index])) {
      return firmware_files[index];
    }
  }
#if RASPPI < 5


  TMachineModel machine_model = CMachineInfo::Get()->GetMachineModel();
  if (machine_model == MachineModel400 || machine_model == MachineModelCM4) {
    static const char *const firmware_43456[] = {
        "brcmfmac43456-sdio.bin",
        "brcmfmac43456-sdio.txt",
        "brcmfmac43456-sdio.clm_blob",
    };
    for (unsigned int index = 0;
         index < sizeof(firmware_43456) / sizeof(firmware_43456[0]); index++) {
      if (!HasWifiFirmwareFile(firmware_path, firmware_43456[index])) {
        return firmware_43456[index];
      }
    }
  }
#endif
  return nullptr;
}

static const char *wifi_firmware_mancante = nullptr;

static bool HasWifiFirmware(const char *firmware_path) {
  wifi_firmware_mancante = MissingWifiFirmware(firmware_path);
  return wifi_firmware_mancante == nullptr;
}

struct wifi_bss_info {
  uint32_t version;
  uint32_t length;
  uint8_t bssid[6];
  uint16_t beacon_period;
  uint16_t capability;
  uint8_t ssid_length;
  uint8_t ssid[32];
  struct {
    uint32_t count;
    uint8_t rates[16];
  } rateset;
  uint16_t chanspec;
  uint16_t atim_window;
  uint8_t dtim_period;
  int16_t rssi;
  int8_t phy_noise;
  uint8_t n_cap;
  uint32_t nbss_cap;
  uint8_t ctl_ch;
  uint32_t reserved32[1];
  uint8_t flags;
  uint8_t reserved[3];
  uint8_t basic_mcs[16];
  uint16_t ie_offset;
  uint32_t ie_length;
  uint16_t snr;
};

struct wifi_scan_result {
  uint32_t buffer_length;
  uint32_t version;
  uint16_t sync_id;
  uint16_t bss_count;
  struct wifi_bss_info bss;
};

static const uint16_t WIFI_CAPABILITY_PRIVACY = 0x0010;

static unsigned int ParseWifiScanResult(
    const uint8_t *buffer, unsigned int result_length,
    struct wifi_access_point *access_points, unsigned int max_access_points,
    unsigned int count) {
  const unsigned int minimum_bss_length =
      offsetof(struct wifi_bss_info, rssi) + sizeof(int16_t);

  if (result_length < sizeof(struct wifi_scan_result)) {
    return count;
  }

  const struct wifi_scan_result *scan =
      (const struct wifi_scan_result *)buffer;
  const uint8_t *record = (const uint8_t *)&scan->bss;
  const uint8_t *end = buffer + result_length;
  for (unsigned int index = 0; index < scan->bss_count &&
       record + minimum_bss_length <= end; index++) {
    const struct wifi_bss_info *bss = (const struct wifi_bss_info *)record;
    if (bss->length < minimum_bss_length || record + bss->length > end) {
      break;
    }

    unsigned int ssid_length = bss->ssid_length;
    if (ssid_length > sizeof(bss->ssid)) {
      ssid_length = sizeof(bss->ssid);
    }

    if (ssid_length <= bss->length - offsetof(struct wifi_bss_info, ssid) &&
        ssid_length > 0 && bss->ssid[0] != 0) {
      unsigned int channel = bss->chanspec & 0xff;
      if (bss->length > offsetof(struct wifi_bss_info, ctl_ch) &&
          bss->ctl_ch != 0) {
        channel = bss->ctl_ch;
      }
      int mhz = 0;
      if (channel >= 1 && channel <= 13) {
        mhz = 2407 + 5 * (int)channel;
      } else if (channel == 14) {
        mhz = 2484;
      } else if (channel >= 32 && channel <= 177) {
        mhz = 5000 + 5 * (int)channel;
      }
      bool duplicate = false;
      for (unsigned int existing = 0; existing < count; existing++) {
        if (strlen(access_points[existing].ssid) == ssid_length &&
            memcmp(access_points[existing].ssid, bss->ssid,
                   ssid_length) == 0 &&
            access_points[existing].mhz == mhz) {
          duplicate = true;
          if (bss->rssi > access_points[existing].signal) {
            access_points[existing].signal = bss->rssi;
            access_points[existing].channel = (int)channel;
            access_points[existing].secure =
                (bss->capability & WIFI_CAPABILITY_PRIVACY) != 0;
          }
          break;
        }
      }
      if (!duplicate && count < max_access_points) {
        memcpy(access_points[count].ssid, bss->ssid, ssid_length);
        access_points[count].ssid[ssid_length] = '\0';
        access_points[count].signal = bss->rssi;
        access_points[count].secure =
            (bss->capability & WIFI_CAPABILITY_PRIVACY) != 0;
        access_points[count].mhz = mhz;
        access_points[count].channel = (int)channel;
        count++;
      }
    }
    record += bss->length;
  }
  return count;
}

static unsigned int CollectWifiScanResults(
    CBcm4343Device *wlan, struct wifi_access_point *access_points,
    unsigned int max_access_points, unsigned int count,
    unsigned int *result_messages) {
  uint8_t buffer[FRAME_BUFFER_SIZE];
  unsigned int result_length;
  while (wlan->ReceiveScanResult(buffer, &result_length)) {
    (*result_messages)++;
    count = ParseWifiScanResult(buffer, result_length, access_points,
                                max_access_points, count);
  }
  return count;
}




#if (defined(RASPI_C64) && !defined(RASPI_C64DTV)) || defined(RASPI_C128)
extern "C" {
#include "third_party/vice-3.3/src/resources.h"
}

extern "C" int circle_get_acia_network_enabled(void) {
  int enabled = 0;
  resources_get_int("Acia1Enable", &enabled);
  return enabled;
}

extern "C" int circle_get_acia_network_address(void) {
  int address = 0;
  resources_get_int("Acia1Base", &address);
  return address;
}

extern "C" int circle_set_acia_network_address(int address) {
  if (!IsAciaNetworkAddress(address)) {
    return 0;
  }
  return resources_set_int("Acia1Mode", 1) == 0 &&
         resources_set_int("Acia1Base", address) == 0;
}

extern "C" int circle_set_acia_network_enabled(int enabled) {
  if (enabled) {
    if (resources_set_int("Acia1Mode", 1) < 0) {
      return 0;
    }
  }
  return resources_set_int("Acia1Enable", enabled) == 0;
}
#elif defined(RASPI_VIC20)
extern "C" {
#include "third_party/vice-3.3/src/resources.h"

int emux_modem_porta_utente_acceso(void);
int emux_modem_porta_utente(int accendi);
}




extern "C" int circle_get_acia_network_enabled(void) {
  return emux_modem_porta_utente_acceso();
}

extern "C" int circle_get_acia_network_address(void) {
  return 0;
}

extern "C" int circle_set_acia_network_address(int address) {
  (void) address;
  return 0;
}

extern "C" int circle_set_acia_network_enabled(int enabled) {
  return emux_modem_porta_utente(enabled);
}
#else
extern "C" int circle_get_acia_network_enabled(void) {
  return 0;
}

extern "C" int circle_get_acia_network_address(void) {
  return 0;
}

extern "C" int circle_set_acia_network_address(int address) {
  (void) address;
  return 0;
}

extern "C" int circle_set_acia_network_enabled(int enabled) {
  (void) enabled;
  return 0;
}
#endif





#if defined(RASPI_VIC20)
extern "C" int circle_get_network_modem_baud(void) {
  int baud = 0;
  resources_get_int("RsUserBaud", &baud);
  return baud;
}

extern "C" int circle_set_network_modem_baud(int baud) {
  return resources_set_int("RsUserBaud", baud) == 0;
}
#else
extern "C" int circle_get_network_modem_baud(void) {
  return 0;
}

extern "C" int circle_set_network_modem_baud(int baud) {
  (void) baud;
  return 0;
}
#endif

extern "C" int circle_get_network_ip_address(char *address,
                                              unsigned int address_size) {
  if (address == nullptr || address_size == 0 || network_subsystem == nullptr ||
      !network_subsystem->IsRunning()) {
    return 0;
  }

  CString formatted_address;
  network_subsystem->GetConfig()->GetIPAddress()->Format(&formatted_address);
  if (strcmp(static_cast<const char *>(formatted_address), "0.0.0.0") == 0) {
    return 0;
  }
  strncpy(address, static_cast<const char *>(formatted_address), address_size - 1);
  address[address_size - 1] = '\0';
  return 1;
}







extern "C" void sid_preload_rete_entra(void) __attribute__((weak));
extern "C" void sid_preload_rete_esci(void) __attribute__((weak));
namespace {
struct ReteDelLettore {
  ReteDelLettore() { if (sid_preload_rete_entra != nullptr) sid_preload_rete_entra(); }
  ~ReteDelLettore() { if (sid_preload_rete_esci != nullptr) sid_preload_rete_esci(); }
};
}




extern "C" int bmc_rete_basta(const void *chi, unsigned ms, unsigned limite) __attribute__((weak));

extern "C" const void *circle_compito(void) {
  return CScheduler::Get()->GetCurrentTask();
}

extern "C" int circle_rete_basta(unsigned ms, unsigned limite) {
  return bmc_rete_basta != nullptr ? bmc_rete_basta(circle_compito(), ms, limite) : ms >= limite;
}





static int http_prendi(const char *host, const char *percorso, const char *chi, char *dati, unsigned *lunghezza);

extern "C" int circle_http_get(const char *host, const char *percorso,
                               char *dati, unsigned *lunghezza) {
  return http_prendi(host, percorso, "User-Agent: BMC64-NG CHTTPClient/0.02 (Circle)", dati, lunghezza);
}









static int csdb_stato_http(const char *riga) {
  if (strncmp(riga, "HTTP/", 5) != 0) {
    return HTTPInvalidResponseCode;
  }
  const char *s = strchr(riga, ' ');
  if (s == nullptr) {
    return HTTPInvalidResponseCode;
  }
  while (*s == ' ') {
    s++;
  }
  char *fine = nullptr;
  unsigned long v = strtoul(s, &fine, 10);
  if (fine == s || (*fine != ' ' && *fine != '\0') || v < 100 || v > 999) {
    return HTTPInvalidResponseCode;
  }
  return (int)v;
}

static bool csdb_comincia(const char *s, const char *p) {
  for (; *p != '\0'; s++, p++) {
    char a = *s;
    if (a >= 'A' && a <= 'Z') {
      a = (char)(a + 32);
    }
    if (a != *p) {
      return false;
    }
  }
  return true;
}

extern "C" int circle_http_get_ua(const char *host, const char *percorso, const char *ua,
                                  char *dati, unsigned *lunghezza) {
  CString chi;
  chi.Format("User-Agent: %s", ua);
  return http_prendi(host, percorso, chi, dati, lunghezza);
}

static int http_prendi(const char *host, const char *percorso, const char *chi, char *dati, unsigned *lunghezza) {
  ReteDelLettore rete_del_lettore;
  char ip[32];

  if (network_subsystem == nullptr ||
      !circle_get_network_ip_address(ip, sizeof(ip))) {
    return -1;
  }
  CIPAddress indirizzo;
  CDNSClient dns(network_subsystem);
  if (!dns.Resolve(host, &indirizzo)) {
    return -2;
  }
  CSocket presa(network_subsystem, IPPROTO_TCP);
  if (presa.Connect(indirizzo, 80) < 0) {
    return HTTPRequestTimeout;
  }



  presa.SetOptionReceiveTimeout(100000);
  CString domanda;
  domanda.Format("GET %s HTTP/1.1\r\nHost: %s\r\n%s\r\nConnection: close\r\n\r\n", percorso, host, chi);
  if (presa.Send((const char *)domanda, domanda.GetLength(), 0) < 0) {
    return HTTPConnectionReset;
  }

  unsigned stato = 0, righe = 0, n = 0, preso = 0;
  bool a_pezzi = false;
  unsigned long pezzo = 0;
  long annunciati = -1;
  char buf[FRAME_BUFFER_SIZE];
  char riga[HTTP_MAX_REQUEST_LINE];
  u8 *p = (u8 *)dati;
  int letti = 0;
  const auto ricevi = [&]() -> int {
    const u64 da = CTimer::GetClockTicks64();
    int k;
    while ((k = presa.Receive(buf, sizeof buf, 0)) == -NET_ERROR_WOULD_BLOCK) {
      if (circle_rete_basta((unsigned)((CTimer::GetClockTicks64() - da) / (CLOCKHZ / 1000)), 20000)) {
        break;
      }
    }
    return k;
  };


  while (stato < 5 && !(stato == 1 && annunciati >= 0 && preso >= (unsigned long)annunciati) && (letti = ricevi()) > 0) {
    for (int i = 0; i < letti; i++) {
      const char c = buf[i];
      switch (stato) {
      case 0:
        if (c == '\r') {
          continue;
        }
        if (c == '\n') {
          if (n == 0) {
            stato = a_pezzi ? 2 : 1;
            if (!a_pezzi && annunciati > (long)*lunghezza) {
              return HTTPContentBufferTooSmall;
            }
            break;
          }
          riga[n] = '\0';
          n = 0;
          if (righe++ == 0) {
            const int s = csdb_stato_http(riga);
            if (s != HTTPOK) {
              return s;
            }
          } else if (csdb_comincia(riga, "transfer-encoding:")) {
            for (const char *v = riga + 18; *v != '\0'; v++) {
              if (csdb_comincia(v, "chunked")) {
                a_pezzi = true;
                break;
              }
            }
          } else if (csdb_comincia(riga, "content-length:")) {
            char *fine = nullptr;
            const long quanti = strtol(riga + 15, &fine, 10);
            if (fine != riga + 15 && quanti >= 0) {
              annunciati = quanti;
            }
          }
        } else if (n < sizeof riga - 1) {
          riga[n++] = c;
        }
        break;
      case 1:
        if (preso >= *lunghezza) {
          return HTTPContentBufferTooSmall;
        }
        *p++ = (u8)c;
        preso++;
        break;
      case 2:
        if (c == '\r') {
          continue;
        }
        if (c == '\n') {
          char *fine = nullptr;
          riga[n] = '\0';
          n = 0;
          pezzo = strtoul(riga, &fine, 16);
          if (fine == riga || (*fine != '\0' && *fine != ';' && *fine != ' ')) {
            return HTTPInvalidChunkHeader;
          }
          stato = pezzo != 0 ? 3 : 5;
        } else if (n < sizeof riga - 1) {
          riga[n++] = c;
        }
        break;
      case 3:
        if (preso >= *lunghezza) {
          return HTTPContentBufferTooSmall;
        }
        *p++ = (u8)c;
        preso++;
        if (--pezzo == 0) {
          stato = 4;
        }
        break;
      case 4:
        if (c == '\r') {
          continue;
        }
        if (c != '\n') {
          return HTTPInvalidChunkHeader;
        }
        stato = 2;
        break;
      }
    }
  }
  if (letti == -NET_ERROR_WOULD_BLOCK) {
    return HTTPRequestTimeout;
  }
  if (stato < 5 && (stato != 1 || (annunciati >= 0 && preso < (unsigned long)annunciati))) {
    return HTTPConnectionReset;
  }
  *lunghezza = preso;
  return HTTPOK;
}




extern "C" __attribute__((weak)) int circle_https_ce(void) {
  return 0;
}

extern "C" __attribute__((weak)) int circle_https_get(const char *host, const char *percorso, char *dati,
                                                      unsigned *lunghezza) {
  (void)host;
  (void)percorso;
  (void)dati;
  (void)lunghezza;
  return -4;
}

extern "C" int circle_get_network_config(int which, char *out,
                                          unsigned int size) {
  if (out == nullptr || size == 0 || network_subsystem == nullptr ||
      !network_subsystem->IsRunning()) {
    return 0;
  }
  CNetConfig *config = network_subsystem->GetConfig();
  CIPAddress address;
  switch (which) {
  case 0: address.Set(*config->GetIPAddress()); break;
  case 1: address.Set(config->GetNetMask()); break;
  case 2: address.Set(*config->GetDefaultGateway()); break;
  case 3: address.Set(*config->GetDNSServer()); break;
  default: return 0;
  }
  CString text;
  address.Format(&text);
  if (strcmp(static_cast<const char *>(text), "0.0.0.0") == 0) {
    return 0;
  }
  strncpy(out, static_cast<const char *>(text), size - 1);
  out[size - 1] = '\0';
  return 1;
}

extern "C" int circle_get_network_status(void) {
  if (stdio_app != nullptr) {
    return stdio_app->GetNetworkStatus();
  }
  return CIRCLE_NETWORK_DISABLED;
}

extern "C" void circle_set_network_status_changed_handler(
    circle_network_status_changed_handler_t *handler) {
  network_status_changed_handler = handler;
}

extern "C" int circle_scan_wifi_access_points(
    struct wifi_access_point *access_points, unsigned int max_access_points) {
  if (stdio_app == nullptr || access_points == nullptr ||
      max_access_points == 0) {
    return 0;
  }
  return stdio_app->ScanWifiAccessPoints(access_points, max_access_points);
}

extern "C" const char *circle_missing_wifi_firmware(void) {
  return wifi_firmware_mancante;
}

extern "C" int circle_has_onboard_wifi(void) {
  return stdio_app != nullptr &&
         HasOnboardWLAN(CMachineInfo::Get()->GetMachineModel());
}

extern "C" int circle_has_onboard_ethernet(void) {
  return stdio_app != nullptr &&
         HasOnboardEthernet(CMachineInfo::Get()->GetMachineModel());
}

extern "C" int circle_wifi_is_running(void) {
  return stdio_app != nullptr && stdio_app->WifiIsRunning();
}

extern "C" int circle_connect_wifi(void) {
  return stdio_app != nullptr && stdio_app->ConnectWifi();
}

int ViceNetworkHasOnboardWifi(TMachineModel machine_model) {
  return HasOnboardWLAN(machine_model);
}

int ViceNetworkHasOnboardEthernet(TMachineModel machine_model) {
  return HasOnboardEthernet(machine_model);
}

bool ViceNetworkHasWifiFirmware(const char *firmware_path) {
  return HasWifiFirmware(firmware_path);
}

unsigned int ViceNetworkCollectWifiScanResults(
    CBcm4343Device *wlan, struct wifi_access_point *access_points,
    unsigned int max_access_points, unsigned int count,
    unsigned int *result_messages) {
  return CollectWifiScanResults(wlan, access_points, max_access_points, count,
                                result_messages);
}










namespace _CircleStdlib {
extern CNetSubSystem *pCNet;
}

void ViceNetworkSetSubsystem(CNetSubSystem *subsystem) {
  network_subsystem = subsystem;
  _CircleStdlib::pCNet = subsystem;
}

CNetSubSystem *ViceNetworkGetSubsystem(void) {
  return network_subsystem;
}

void ViceNetworkSetStdioApp(ViceStdioApp *app) {
  stdio_app = app;
}

void ViceNetworkNotifyStatusChanged(void) {
  if (network_status_changed_handler != nullptr) {
    network_status_changed_handler();
  }
}
