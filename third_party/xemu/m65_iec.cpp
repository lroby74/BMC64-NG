














#include "plus4emu.hpp"
#include "fileio.hpp"
#include "serial.hpp"
#include "vc1541.hpp"
#include "vc1581.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace {




  class M65VC1541 : public Plus4::VC1541 {
   public:
    M65VC1541(Plus4::SerialBus& bus_, int unita_) : Plus4::VC1541(bus_, unita_) {}
    bool scrivi() { return flushTrack(); }
  };
  Plus4::SerialBus m65_bus;
  Plus4::FloppyDrive *m65_drive[2] = { (Plus4::FloppyDrive *) 0, (Plus4::FloppyDrive *) 0 };
  int m65_tipo[2] = { 0, 0 };


  bool m65_zitto[2] = { false, false };
  int64_t m65_ora = 0;
  uint8_t *m65_rom1541 = (uint8_t *) 0;
  uint8_t *m65_rom1581 = (uint8_t *) 0;
  bool m65_atn_alto = true;
  char m65_errore[160] = "";

  uint8_t *m65_leggi_rom(const char *nome, size_t misura)
  {
    std::FILE *f = std::fopen(nome, "rb");
    if (!f)
      return (uint8_t *) 0;
    uint8_t *b = new uint8_t[misura];
    const size_t n = std::fread(b, 1, misura, f);
    std::fclose(f);
    if (n != misura) {
      delete[] b;
      return (uint8_t *) 0;
    }
    return b;
  }
}

extern "C" {


int bmc_m65_xum_quanti(void);
int bmc_m65_xum_acceso(int unita);
void bmc_m65_xum_giro(int64_t ora);
void bmc_m65_xum_reset(void);


int bmc_m65_iec_presente(void)
{
  return (m65_drive[0] ? 1 : 0) + (m65_drive[1] ? 1 : 0) + bmc_m65_xum_quanti();
}



int bmc_m65_iec_xum_bus(void)
{
  return (m65_bus.getDATA() ? 0x01 : 0) | (m65_bus.getCLK() ? 0x04 : 0) | (m65_atn_alto ? 0x80 : 0);
}



void bmc_m65_iec_xum_linee(int unita, int clk_libero, int data_libero)
{
  m65_bus.setCLKAndDATA(unita + 4, clk_libero != 0, data_libero != 0);
}

void bmc_m65_iec_xum_togli(int unita)
{
  m65_bus.removeDevice(unita + 4);
}



void bmc_m65_iec_zitto(int unita, int zitto)
{
  const int n = unita - 10;
  if (n < 0 || n > 1 || m65_zitto[n] == (zitto != 0))
    return;
  m65_zitto[n] = (zitto != 0);
  if (m65_zitto[n]) {
    if (m65_drive[n] && m65_tipo[n] == 1541) {
      try {
        static_cast<M65VC1541 *>(m65_drive[n])->scrivi();
      }
      catch (...) {
      }
    }
    m65_bus.removeDevice(unita);
  }
  else if (m65_drive[n]) {
    m65_drive[n]->reset();
    m65_drive[n]->atnStateChangeCallback(m65_atn_alto);
  }
  std::printf("[M65] IEC: il drive di plus4emu dell'unita' %d %s\n", unita, m65_zitto[n] ? "tace (drive vero)" : "torna");
}

const char *bmc_m65_iec_errore(void)
{
  return m65_errore;
}

void bmc_m65_iec_stacca(int unita)
{
  const int n = unita - 10;
  if (n < 0 || n > 1 || !m65_drive[n])
    return;
  try {
    m65_drive[n]->setDiskImageFile((std::FILE *) 0, true);
  }
  catch (...) {
  }
  delete m65_drive[n];
  m65_drive[n] = (Plus4::FloppyDrive *) 0;
  m65_tipo[n] = 0;
  m65_bus.removeDevice(unita);
  std::printf("[M65] IEC: unita' %d staccata\n", unita);
}


int bmc_m65_iec_attacca(int unita, const char *file)
{
  const int n = unita - 10;
  m65_errore[0] = '\0';
  if (n < 0 || n > 1 || file == (char *) 0 || file[0] == '\0') {
    std::snprintf(m65_errore, sizeof(m65_errore), "unita' %d non e' 10 o 11", unita);
    return -1;
  }
  bmc_m65_iec_stacca(unita);
  std::FILE *f = (std::FILE *) 0;
  try {
    int tipo = 1;
    bool solaLettura = false;
    f = Plus4Emu::openPlus4ImageFile(file, tipo, solaLettura);
    if (!f)
      throw Plus4Emu::Exception("non si apre");

    bool isD64 = false, isD81 = false;
    if (std::fseek(f, 0L, SEEK_END) >= 0) {
      const long misura = std::ftell(f);
      long settori = misura / 256L;
      if (settori * 256L != misura) {
        settori = misura / 257L;
        if (settori * 257L != misura)
          settori = 0L;
      }
      settori -= 683L;
      isD64 = (settori >= 0L && settori <= 119L && ((settori / 17L) * 17L) == settori);
      isD81 = (misura == (80L * 2L * 10L * 512L));
    }
    if (!isD64 && !isD81)
      throw Plus4Emu::Exception("non e' un D64 ne' un D81");
    Plus4::FloppyDrive *d;
    if (isD64) {
      if (!m65_rom1541)
        m65_rom1541 = m65_leggi_rom("/PLUS4EMU/dos1541.rom", 16384);
      if (!m65_rom1541)
        throw Plus4Emu::Exception("manca /PLUS4EMU/dos1541.rom");
      M65VC1541 *v = new M65VC1541(m65_bus, unita);
      v->setROMImage(2, m65_rom1541);
      d = v;
    }
    else {
      if (!m65_rom1581)
        m65_rom1581 = m65_leggi_rom("/PLUS4EMU/dos1581.rom", 32768);
      if (!m65_rom1581)
        throw Plus4Emu::Exception("manca /PLUS4EMU/dos1581.rom");
      Plus4::VC1581 *v = new Plus4::VC1581(m65_bus, unita);
      v->setROMImage(0, m65_rom1581);
      v->setROMImage(1, m65_rom1581 + 16384);
      d = v;
    }
    d->setDiskImageFile(f, solaLettura);
    f = (std::FILE *) 0;
    d->reset();
    d->atnStateChangeCallback(m65_atn_alto);
    if (m65_zitto[n])
      m65_bus.removeDevice(unita);
    m65_drive[n] = d;
    m65_tipo[n] = isD64 ? 1541 : 1581;
    std::printf("[M65] IEC: unita' %d = %s %s%s\n", unita, isD64 ? "1541" : "1581", file, solaLettura ? " (sola lettura)" : "");
    return 0;
  }
  catch (std::exception& e) {
    std::snprintf(m65_errore, sizeof(m65_errore), "%s: %s", file, e.what());
  }
  catch (...) {
    std::snprintf(m65_errore, sizeof(m65_errore), "%s: errore", file);
  }
  if (f)
    std::fclose(f);
  std::printf("[M65] IEC: unita' %d no: %s\n", unita, m65_errore);
  return -1;
}


void bmc_m65_iec_host(int atn_giu, int clk_giu, int data_giu)
{
  const bool atn = !atn_giu;

  if (bmc_m65_xum_quanti())
    bmc_m65_xum_giro(m65_ora);
  if (atn != m65_atn_alto) {
    m65_atn_alto = atn;
    m65_bus.setATN(atn);
    for (int n = 0; n < 2; n++) {
      if (m65_drive[n] && !m65_zitto[n])
        m65_drive[n]->atnStateChangeCallback(atn);
    }
  }
  m65_bus.setCLKAndDATA(0, !clk_giu, !data_giu);
}


int bmc_m65_iec_linee(void)
{

  if (bmc_m65_xum_quanti())
    bmc_m65_xum_giro(m65_ora);
  return (m65_bus.getCLK() ? 1 : 0) | (m65_bus.getDATA() ? 2 : 0) | (m65_atn_alto ? 4 : 0);
}


void bmc_m65_iec_avanza(int64_t dt)
{
  if (dt <= 0)
    return;


  m65_ora += dt >> 16;
  m65_bus.timesliceLength = dt;
  for (int n = 0; n < 2; n++) {
    if (m65_drive[n] && !m65_zitto[n]) {
      Plus4::SerialDevice::ProcessCallbackPtr f = m65_drive[n]->getProcessCallback();
      if (f)
        f(m65_drive[n]->getProcessCallbackUserData());
    }
  }
  if (bmc_m65_xum_quanti())
    bmc_m65_xum_giro(m65_ora);
}



unsigned bmc_m65_iec_testa(int unita)
{
  const int n = unita - 10;
  if (n < 0 || n > 1 || !m65_drive[n] || m65_zitto[n])
    return 0xFFFFu;
  return m65_drive[n]->getHeadPosition();
}

int bmc_m65_iec_led(int unita)
{
  const int n = unita - 10;
  if (n < 0 || n > 1 || !m65_drive[n] || m65_zitto[n])
    return 0;
  return m65_drive[n]->getLEDState();
}



void bmc_m65_iec_scrivi(int unita)
{
  const int n = unita - 10;
  if (n < 0 || n > 1 || !m65_drive[n])
    return;
  bool fatto = true;
  try {
    if (m65_tipo[n] == 1541)
      fatto = static_cast<M65VC1541 *>(m65_drive[n])->scrivi();
    m65_drive[n]->syncDiskImage();
  }
  catch (...) {
  }
  std::printf("[M65] IEC: unita' %d ferma, la traccia nel D64: %s\n", unita, fatto ? "fatto" : "errore");
}


int bmc_m65_iec_tipo(int unita)
{
  const int n = unita - 10;
  return (n < 0 || n > 1) ? 0 : m65_tipo[n];
}

void bmc_m65_iec_reset(void)
{
  for (int n = 0; n < 2; n++) {
    if (m65_drive[n] && !m65_zitto[n])
      m65_drive[n]->reset();
  }
  bmc_m65_xum_reset();
}

}
