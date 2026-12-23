// pi3_native_kms.cpp - the picture of the Raspberry Pi 3 on the scaler of the
// GPU (HVS4). Modelled on pi4kms of BMX by kdre76 (GPL v3); the registers and
// the fields of the display list are those of the Linux driver vc4
// (vc4_regs.h, vc4_plane.c).






#include "pi3kms/pi3_native_kms.h"
#include "pi3kms/pi3_kms_dlist.h"

#include <circle/bcm2835.h>
#include <circle/memio.h>
#include <circle/synchronize.h>
#include <circle/timer.h>

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

namespace pi3nativekms {

namespace {

const uintptr kHvs = ARM_IO_BASE + 0x400000U;
const uintptr kPixelValve2 = ARM_IO_BASE + 0x807000U;
const uintptr kVec = ARM_IO_BASE + 0x806000U;

const uint32_t kDispCtrl = 0x00U;
const uint32_t kDispList0 = 0x20U;
const uint32_t kDispList1 = 0x24U;
const uint32_t kDispList2 = 0x28U;
const uint32_t kDispAct0 = 0x30U;
const uint32_t kDispAct1 = 0x34U;
const uint32_t kDispAct2 = 0x38U;
const uint32_t kDispCtrl0 = 0x40U;
const uint32_t kDispCtrl1 = 0x50U;
const uint32_t kDispBkgnd1 = 0x54U;
const uint32_t kDispStat1 = 0x58U;
const uint32_t kDispCtrl2 = 0x60U;
const uint32_t kDlistStart = 0x2000U;
const uint32_t kEnable = 1U << 31U;
const uint32_t kBkgndInterlace = 1U << 30U;
const uint32_t kPvVcontrol = 0x04U;
const uint32_t kPvVcontrolInterlace = 1U << 4U;
const uint32_t kVecConfig2 = 0x18cU;
const uint32_t kVecConfig2ProgScan = 1U << 15U;
const uint32_t kSwitchTimeoutUs = 50000U;
const uint32_t kFirmwareListMax = 64U;
const unsigned kRiprese = 6U;
const uint32_t kKernelFirst = pi3kms::kHvs4MitchellKernelSlot;
const uint32_t kKernelEnd = pi3kms::kHvs4LowKernelSlot + pi3kms::kHvs4FilterKernelWords;

bool g_preso = false;
bool g_attivo = false;
bool g_arreso = false;
bool g_composito = false;
uintptr g_fw_fb = 0;
u32 g_tela_w = 0U, g_tela_h = 0U;
u32 g_canale_w = 0U, g_canale_h = 0U;
u32 g_schermo_w = 0U, g_schermo_h = 0U;
u32 g_fw_lista = 0U, g_fw_parole = 0U;
u32 g_fw_attesa = 0U, g_fw_attesa_parole = 0U;
u32 g_inviato = 0U;
uint64_t g_storia = 0U;
u32 g_ripresa_volte = 0U;
bool g_kernel_pronti[3] = {false, false, false};
PresentTiming g_ultimo = {};
u32 g_sequenza = 0U;

uint32_t Leggi(uint32_t off) {
  return read32(kHvs + off);
}

void Scrivi(uint32_t off, uint32_t v) {
  DataSyncBarrier();
  write32(kHvs + off, v);
  DataSyncBarrier();
}

uint32_t LeggiLista(uint32_t parola) {
  return read32(kHvs + kDlistStart + parola * 4U);
}

bool Sovrapposti(uint32_t a, uint32_t na, uint32_t b, uint32_t nb) {
  return a < b + nb && b < a + na;
}



bool PostoLibero(uint32_t slot, uint32_t n) {
  if (n == 0U || slot < 32U || slot + n > pi3kms::kHvs4DlistWordCapacity) {
    return false;
  }
  if (Sovrapposti(slot, n, g_fw_lista, g_fw_parole) || Sovrapposti(slot, n, g_fw_attesa, g_fw_attesa_parole)) {
    return false;
  }
  const uint32_t altri[4] = {Leggi(kDispList0), Leggi(kDispList2), Leggi(kDispAct0), Leggi(kDispAct2)};
  for (uint32_t i = 0U; i < 4U; ++i) {
    if (altri[i] >= slot && altri[i] < slot + n) {
      return false;
    }
  }
  return true;
}

bool ScriviEVerifica(uint32_t slot, const uint32_t *parole, uint32_t n) {
  for (int tentativo = 0; tentativo < 3; ++tentativo) {
    for (uint32_t i = 0U; i < n; ++i) {
      write32(kHvs + kDlistStart + (slot + i) * 4U, parole[i]);
    }
    DataSyncBarrier();
    bool uguale = true;
    for (uint32_t i = 0U; i < n && uguale; ++i) {
      uguale = LeggiLista(slot + i) == parole[i];
    }
    if (uguale) {
      return true;
    }
    CTimer::SimpleusDelay(10U);
  }
  return false;
}

bool AttendiAttiva(uint32_t ptr, uint32_t timeout_us) {
  const uint64_t inizio = CTimer::GetClockTicks64();
  do {
    if (Leggi(kDispAct1) == ptr) {
      return true;
    }
  } while (CTimer::GetClockTicks64() - inizio < timeout_us);
  return Leggi(kDispAct1) == ptr;
}


uint32_t ParoleDellaLista(uint32_t ptr, uint32_t *parole, uint32_t max, pi3kms::Hvs4DlistInfo *info) {
  uint32_t n = 0U;
  for (; n < max && ptr + n < pi3kms::kHvs4DlistWordCapacity; ++n) {
    parole[n] = LeggiLista(ptr + n);
  }
  if (!pi3kms::InspectHvs4Dlist(parole, n, info) || !info->end_found) {
    return 0U;
  }
  return info->used_words;
}



void Sincronizza(uint32_t precedente) {
  bool nostra = true;
  const uint64_t inizio = CTimer::GetClockTicks64();
  for (;;) {
    if (Leggi(kDispList1) != precedente) {
      nostra = false;
      break;
    }
    if (Leggi(kDispAct1) == precedente) {
      break;
    }
    if (CTimer::GetClockTicks64() - inizio >= kSwitchTimeoutUs) {
      break;
    }
  }
  if (!nostra) {
    if (++g_ripresa_volte <= 8U || (g_ripresa_volte & 1023U) == 0U) {
      printf("boot: pi3 hvs lista ripresa dal firmware volte=%u posto=%u in attesa=%u attiva=%u\r\n",
             static_cast<unsigned>(g_ripresa_volte), static_cast<unsigned>(precedente),
             static_cast<unsigned>(Leggi(kDispList1)), static_cast<unsigned>(Leggi(kDispAct1)));
    }
    Scrivi(kDispList1, precedente);
  }
  g_storia = (g_storia << 1U) | (nostra ? 0U : 1U);
  if (!g_arreso && static_cast<unsigned>(__builtin_popcountll(g_storia)) >= kRiprese) {
    g_arreso = true;
    printf("boot: pi3 hvs resa: il firmware si e' ripreso la lista %u volte negli ultimi 64 quadri (%u in tutto)\r\n",
           kRiprese, static_cast<unsigned>(g_ripresa_volte));
  }
}

bool CaricaKernel(int quale) {
  if (g_kernel_pronti[quale]) {
    return true;
  }
  uint32_t k[pi3kms::kHvs4FilterKernelWords];
  uint32_t slot;
  if (quale == 0) {
    pi3kms::BuildHvs4NearestKernel(k);
    slot = pi3kms::kHvs4NearestKernelSlot;
  } else if (quale == 1) {
    pi3kms::BuildHvs4MitchellKernel(k);
    slot = pi3kms::kHvs4MitchellKernelSlot;
  } else {
    pi3kms::BuildHvs4LowKernel(k);
    slot = pi3kms::kHvs4LowKernelSlot;
  }
  if (!PostoLibero(slot, pi3kms::kHvs4FilterKernelWords) ||
      !ScriviEVerifica(slot, k, pi3kms::kHvs4FilterKernelWords)) {
    printf("boot: pi3 hvs kernel %d non caricato (posto %u)\r\n", quale, static_cast<unsigned>(slot));
    return false;
  }
  g_kernel_pronti[quale] = true;
  return true;
}


u32 SulCanale(u32 v, u32 canale, u32 tela) {
  return static_cast<u32>((static_cast<uint64_t>(v) * canale + tela / 2U) / tela);
}

bool Traduci(const Plane &p, pi3kms::Hvs4Plane *q) {
  if (p.framebuffer_bus_address == 0U || p.pitch == 0U || p.width == 0U || p.height == 0U ||
      (p.depth != 16U && p.depth != 32U) || p.source.x != 0 || p.source.y != 0 ||
      p.source.width == 0U || p.source.height == 0U || p.source.width > p.width ||
      p.source.height > p.height || p.destination.x < 0 || p.destination.y < 0 ||
      p.destination.width == 0U || p.destination.height == 0U ||
      (p.format == kPixelFormatRgb565 && p.depth != 16U) ||
      (p.format == kPixelFormatArgb8888 && p.depth != 32U)) {
    return false;
  }
  const u32 x0 = SulCanale(static_cast<u32>(p.destination.x), g_canale_w, g_tela_w);
  const u32 y0 = SulCanale(static_cast<u32>(p.destination.y), g_canale_h, g_tela_h);
  u32 x1 = SulCanale(static_cast<u32>(p.destination.x) + p.destination.width, g_canale_w, g_tela_w);
  u32 y1 = SulCanale(static_cast<u32>(p.destination.y) + p.destination.height, g_canale_h, g_tela_h);
  if (x1 > g_canale_w) {
    x1 = g_canale_w;
  }
  if (y1 > g_canale_h) {
    y1 = g_canale_h;
  }
  if (x1 <= x0 || y1 <= y0) {
    return false;
  }
  memset(q, 0, sizeof *q);
  q->framebuffer_bus_address = BUS_ADDRESS(p.framebuffer_bus_address);
  q->pitch = p.pitch;
  q->width = p.source.width;
  q->height = p.source.height;
  q->format = p.format == kPixelFormatArgb8888 ? pi3kms::kHvs4PixelFormatArgb8888 : pi3kms::kHvs4PixelFormatRgb565;
  q->filter = p.filter == kScaleFilterLow ? pi3kms::kHvs4ScaleFilterLow
            : p.filter == kScaleFilterMitchell ? pi3kms::kHvs4ScaleFilterMitchell : pi3kms::kHvs4ScaleFilterNearest;
  q->destination_x = x0;
  q->destination_y = y0;
  q->destination_width = x1 - x0;
  q->destination_height = y1 - y0;
  return true;
}

void RimettiIlFirmware(const char *perche) {
  Scrivi(kDispList1, g_fw_lista);
  const bool presa = AttendiAttiva(g_fw_lista, kSwitchTimeoutUs) || AttendiAttiva(g_fw_lista, kSwitchTimeoutUs);
  printf("boot: pi3 hvs lista del firmware rimessa (%s): lista=%u presa=%u\r\n", perche,
         static_cast<unsigned>(g_fw_lista), presa ? 1U : 0U);
  g_attivo = false;
}

}

bool ResolveBmcMode(unsigned, unsigned, const char *, const char *, Mode *mode) {
  if (mode != nullptr) {
    memset(mode, 0, sizeof(*mode));
  }
  return false;
}

bool SetMode(const Mode &) { return false; }

bool CreateFramebuffer(u32 width, u32 height, u32 depth, Framebuffer *fb) {
  if (fb == nullptr || width == 0U || height == 0U || (depth != 16U && depth != 32U)) {
    return false;
  }
  memset(fb, 0, sizeof *fb);
  const u32 bpp = depth / 8U;
  const u32 pitch = (width * bpp + 31U) & ~31U;
  const u32 size = pitch * height;
  uint8_t *allocation = new uint8_t[size + 63U];
  if (allocation == nullptr) {
    return false;
  }
  const uintptr aligned = (reinterpret_cast<uintptr>(allocation) + 63U) & ~static_cast<uintptr>(63U);
  if (aligned + size > 0x40000000UL) {
    delete[] allocation;
    return false;
  }
  uint8_t *pixels = reinterpret_cast<uint8_t *>(aligned);
  memset(pixels, 0, size);
  CleanAndInvalidateDataCacheRange(aligned, size);
  fb->allocation = allocation;
  fb->pixels = pixels;
  fb->width = width;
  fb->height = height;
  fb->pitch = pitch;
  fb->depth = depth;
  fb->size = size;
  return true;
}

void DestroyFramebuffer(Framebuffer *fb) {
  if (fb == nullptr) {
    return;
  }
  delete[] fb->allocation;
  memset(fb, 0, sizeof *fb);
}

void ClearFramebuffer(const Framebuffer &fb) {
  if (fb.pixels == nullptr || fb.size == 0U) {
    return;
  }
  memset(fb.pixels, 0, fb.size);
  FlushFramebuffer(fb);
}

void FlushFramebuffer(const Framebuffer &fb) {
  if (fb.pixels != nullptr && fb.size != 0U) {
    CleanAndInvalidateDataCacheRange(reinterpret_cast<uintptr>(fb.pixels), fb.size);
  }
}

void FlushFramebufferRows(const Framebuffer &fb, u32 first_row, u32 row_count) {
  if (fb.pixels == nullptr || fb.pitch == 0U || first_row >= fb.height || row_count == 0U ||
      row_count > fb.height - first_row) {
    return;
  }
  CleanAndInvalidateDataCacheRange(reinterpret_cast<uintptr>(fb.pixels + first_row * fb.pitch),
                                   static_cast<uintptr>(row_count) * fb.pitch);
}

bool SynchronizePreviousPresent() {
  if (!g_attivo) {
    return true;
  }
  Sincronizza(pi3kms::kHvs4ArmDlistSlots[g_inviato]);
  return true;
}

bool WaitForVBlank(unsigned timeout_us) {
  if (!g_attivo) {
    return false;
  }

  const uint32_t prima = (Leggi(kDispStat1) >> 12U) & 0x3fU;
  const uint64_t inizio = CTimer::GetClockTicks64();
  while (CTimer::GetClockTicks64() - inizio < timeout_us) {
    if (((Leggi(kDispStat1) >> 12U) & 0x3fU) != prima) {
      return true;
    }
  }
  return false;
}

bool WaitForNextVBlank(unsigned timeout_us) {
  return WaitForVBlank(timeout_us);
}

bool ConfigureScanout(const Framebuffer &fb) {
  return ConfigureScanout(static_cast<u32>(reinterpret_cast<uintptr>(fb.pixels)), fb.pitch, fb.width, fb.height,
                          fb.depth);
}

bool ConfigureScanout(u32 framebuffer_bus_address, u32 pitch, u32 width, u32 height, u32 depth) {
  const Plane plane = {
    framebuffer_bus_address, pitch, width, height, depth,
    depth == 32U ? kPixelFormatArgb8888 : kPixelFormatRgb565, kScaleFilterNearest,
    {0, 0, width, height}, {0, 0, width, height}
  };
  return ConfigureScanout(plane, width, height);
}

bool ConfigureScanout(const Plane &plane, u32 display_width, u32 display_height) {
  return ConfigureScanout(&plane, 1U, display_width, display_height);
}

bool ConfigureScanout(const Plane *planes, unsigned plane_count, u32 display_width, u32 display_height) {
  return PresentScanout(planes, plane_count, display_width, display_height, true);
}

bool PresentScanout(const Plane *planes, unsigned plane_count, u32 display_width, u32 display_height,
                    bool wait_for_vblank) {
  if (!g_preso || g_arreso || planes == nullptr || plane_count == 0U ||
      plane_count > pi3kms::kHvs4MaximumPlanes || display_width != g_tela_w || display_height != g_tela_h) {
    return false;
  }
  const uint64_t inizio = CTimer::GetClockTicks64();
  pi3kms::Hvs4Plane piani[pi3kms::kHvs4MaximumPlanes];
  for (unsigned i = 0U; i < plane_count; ++i) {
    if (!Traduci(planes[i], &piani[i])) {
      return false;
    }
  }
  uint32_t parole[pi3kms::kHvs4MaximumArmDlistWords];
  uint32_t n = 0U;
  pi3kms::Hvs4FilterKernelUsage kernel = {};
  if (!pi3kms::BuildHvs4Dlist(piani, plane_count, g_canale_w, g_canale_h, parole,
                              pi3kms::kHvs4MaximumArmDlistWords, &n, &kernel)) {
    return false;
  }
  if ((kernel.nearest && !CaricaKernel(0)) || (kernel.mitchell && !CaricaKernel(1)) ||
      (kernel.low && !CaricaKernel(2))) {
    return false;
  }
  const uint32_t indice = g_attivo ? (g_inviato ^ 1U) : 0U;
  const uint32_t posto = pi3kms::kHvs4ArmDlistSlots[indice];
  if (g_attivo) {

    if (wait_for_vblank || Leggi(kDispAct1) == posto) {
      Sincronizza(pi3kms::kHvs4ArmDlistSlots[g_inviato]);
      if (Leggi(kDispAct1) == posto) {
        return false;
      }
    }
  }
  if (!PostoLibero(posto, n) || !ScriviEVerifica(posto, parole, n)) {
    printf("boot: pi3 hvs lista non scritta: posto=%u parole=%u\r\n", static_cast<unsigned>(posto),
           static_cast<unsigned>(n));
    if (!g_attivo) {
      g_preso = false;
    }
    return false;
  }
  Scrivi(kDispList1, posto);
  if (!g_attivo) {
    if (!AttendiAttiva(posto, kSwitchTimeoutUs) && !AttendiAttiva(posto, kSwitchTimeoutUs)) {
      printf("boot: pi3 hvs la prima lista non si prende: posto=%u in attesa=%u attiva=%u\r\n",
             static_cast<unsigned>(posto), static_cast<unsigned>(Leggi(kDispList1)),
             static_cast<unsigned>(Leggi(kDispAct1)));
      RimettiIlFirmware("la prima lista");
      g_preso = false;
      return false;
    }
    printf("boot: pi3 hvs lo schermo allo scalatore della GPU: lista=%u parole=%u piani=%u canale=%ux%u tela=%ux%u\r\n",
           static_cast<unsigned>(posto), static_cast<unsigned>(n), plane_count,
           static_cast<unsigned>(g_canale_w), static_cast<unsigned>(g_canale_h),
           static_cast<unsigned>(g_tela_w), static_cast<unsigned>(g_tela_h));
  }
  g_attivo = true;
  g_inviato = indice;
  ++g_sequenza;
  g_ultimo.valid = true;
  g_ultimo.wait_requested = wait_for_vblank;
  g_ultimo.sequence = g_sequenza;
  g_ultimo.wait_us = 0U;
  g_ultimo.total_us = static_cast<u32>(CTimer::GetClockTicks64() - inizio);
  return true;
}

bool GetLastPresentTiming(PresentTiming *timing) {
  if (timing == nullptr || !g_ultimo.valid) {
    return false;
  }
  *timing = g_ultimo;
  return true;
}

void RequestHdmiPort(unsigned) {}
unsigned ActiveHdmiPort() { return 0U; }
bool HdmiPortSupported(unsigned port) { return port == 0U; }
void SondaHdmi1() {}

void ImpostaFramebufferFirmware(const void *pixels, bool composito) {
  g_fw_fb = reinterpret_cast<uintptr>(pixels);
  g_composito = composito;
}




bool SetCompositeMode(u32 canvas_width, u32 canvas_height, u32 *channel_width, u32 *channel_height) {
  g_preso = false;
  g_attivo = false;
  g_arreso = false;
  g_storia = 0U;
  g_ripresa_volte = 0U;
  memset(g_kernel_pronti, 0, sizeof g_kernel_pronti);
  if (channel_width == nullptr || channel_height == nullptr || canvas_width == 0U || canvas_height == 0U) {
    return false;
  }
  const uint32_t ctrl = Leggi(kDispCtrl);
  const uint32_t c0 = Leggi(kDispCtrl0);
  const uint32_t c1 = Leggi(kDispCtrl1);
  const uint32_t c2 = Leggi(kDispCtrl2);
  const uint32_t b1 = Leggi(kDispBkgnd1);
  const uint32_t s1 = Leggi(kDispStat1);
  const uint32_t attesa = Leggi(kDispList1);
  const uint32_t attiva = Leggi(kDispAct1);
  const u32 w = (c1 >> 12U) & 0xfffU;
  const u32 h = c1 & 0xfffU;


  if (w != 0U && h != 0U) {
    g_schermo_w = w;
    g_schermo_h = h;
  }
  const uint32_t modo = s1 >> 30U;
  printf("boot: pi3 hvs sonda control=0x%08x canali 0x%08x/0x%08x/0x%08x sfondo1=0x%08x stato1=0x%08x "
         "lista in attesa=%u attiva=%u canale %ux%u tela %ux%u %s\r\n",
         static_cast<unsigned>(ctrl), static_cast<unsigned>(c0), static_cast<unsigned>(c1), static_cast<unsigned>(c2),
         static_cast<unsigned>(b1), static_cast<unsigned>(s1), static_cast<unsigned>(attesa),
         static_cast<unsigned>(attiva), static_cast<unsigned>(w), static_cast<unsigned>(h),
         static_cast<unsigned>(canvas_width), static_cast<unsigned>(canvas_height),
         g_composito ? "composito" : "HDMI");
  const char *rifiuto = nullptr;
  uint32_t fw[kFirmwareListMax] = {};
  pi3kms::Hvs4DlistInfo info = {};
  if ((ctrl & kEnable) == 0U || (c1 & kEnable) == 0U) {
    rifiuto = "hvs-spento";
  } else if ((c0 & kEnable) != 0U || (c2 & kEnable) != 0U) {
    rifiuto = "altro-canale-acceso";
  } else if (w < 320U || h < 200U) {

    rifiuto = "misure";
  } else if (modo != 2U && modo != 3U) {
    rifiuto = "canale-fermo";
  } else if (attiva >= pi3kms::kHvs4DlistWordCapacity || attesa >= pi3kms::kHvs4DlistWordCapacity) {
    rifiuto = "lista";
  } else if (g_fw_fb == 0U) {
    rifiuto = "framebuffer";
  }
  if (rifiuto == nullptr && (b1 & kBkgndInterlace) != 0U) {

    const uint32_t pv = read32(kPixelValve2 + kPvVcontrol);
    const bool vec_progressivo = !g_composito || (read32(kVec + kVecConfig2) & kVecConfig2ProgScan) != 0U;
    printf("boot: pi3 hvs semiquadri dell'HVS: pv2 vcontrol=0x%08x vec progressivo=%u\r\n", static_cast<unsigned>(pv),
           vec_progressivo ? 1U : 0U);
    if ((pv & kPvVcontrolInterlace) != 0U || !vec_progressivo) {
      rifiuto = "interlacciato";
    }
  }
  if (rifiuto == nullptr) {
    g_fw_lista = attiva;
    g_fw_parole = ParoleDellaLista(attiva, fw, kFirmwareListMax, &info);
    g_fw_attesa = attesa;
    g_fw_attesa_parole = g_fw_parole;
    if (attesa != attiva) {
      uint32_t altra[kFirmwareListMax] = {};
      pi3kms::Hvs4DlistInfo info2 = {};
      g_fw_attesa_parole = ParoleDellaLista(attesa, altra, kFirmwareListMax, &info2);
    }
    if (g_fw_parole == 0U || g_fw_attesa_parole == 0U) {
      rifiuto = "lista-del-firmware";
    }
  }
  if (rifiuto == nullptr) {

    const uint32_t cerca = static_cast<uint32_t>(g_fw_fb) & 0x3fffffffU;
    uint32_t trovato = 0U;
    for (uint32_t i = 0U; i < g_fw_parole && trovato == 0U; ++i) {
      if ((fw[i] & 0x3fffffffU) == cerca && fw[i] != 0U) {
        trovato = fw[i];
      }
    }
    printf("boot: pi3 hvs lista del firmware %u parole %u piani, il suo framebuffer 0x%08x %s 0x%08x, il nostro alias 0x%08x\r\n",
           static_cast<unsigned>(g_fw_parole), static_cast<unsigned>(info.plane_count), static_cast<unsigned>(cerca),
           trovato != 0U ? "nella lista come" : "NON nella lista", static_cast<unsigned>(trovato),
           static_cast<unsigned>(BUS_ADDRESS(cerca)));
    if (trovato == 0U) {
      rifiuto = "framebuffer-non-nella-lista";
    }
  }
  const uint32_t prova = pi3kms::kHvs4ArmDlistSlots[1];
  if (rifiuto == nullptr &&
      (!PostoLibero(pi3kms::kHvs4ArmDlistSlots[0], pi3kms::kHvs4MaximumArmDlistWords) ||
       !PostoLibero(prova, pi3kms::kHvs4MaximumArmDlistWords) || !PostoLibero(kKernelFirst, kKernelEnd - kKernelFirst))) {
    rifiuto = "posti";
  }
  if (rifiuto == nullptr && !ScriviEVerifica(prova, fw, g_fw_parole)) {
    rifiuto = "copia";
  }
  bool presa = false;
  uint32_t controlli = 0U, persi = 0U, toccate = 0U, contesto = 0U, quali = 0U;
  if (rifiuto == nullptr) {

    Scrivi(kDispList1, prova);
    presa = AttendiAttiva(prova, kSwitchTimeoutUs) || AttendiAttiva(prova, kSwitchTimeoutUs);
    if (!presa) {
      Scrivi(kDispList1, attesa);
      rifiuto = "presa";
    }
  }
  if (rifiuto == nullptr) {
    const uint64_t inizio = CTimer::GetClockTicks64();
    while (CTimer::GetClockTicks64() - inizio < 600000U) {
      ++controlli;
      if (Leggi(kDispList1) != prova || Leggi(kDispAct1) != prova) {
        ++persi;
      }
      CTimer::SimpleusDelay(2000U);
    }




    for (uint32_t i = 0U; i < g_fw_parole; ++i) {
      if (LeggiLista(prova + i) != fw[i]) {
        if (i < 32U) {
          quali |= 1U << i;
        }
        if (pi3kms::Hvs4ControlOrEndWord(fw, g_fw_parole, i)) {
          ++toccate;
        } else {
          ++contesto;
        }
      }
    }
    Scrivi(kDispList1, attiva);
    const bool tornata = AttendiAttiva(attiva, kSwitchTimeoutUs) || AttendiAttiva(attiva, kSwitchTimeoutUs);
    printf("boot: pi3 hvs prova di tenuta: controlli=%u persi=%u toccate=%u ritorno=%u contesto=%u parole=0x%x\r\n",
           static_cast<unsigned>(controlli), static_cast<unsigned>(persi), static_cast<unsigned>(toccate),
           tornata ? 1U : 0U, static_cast<unsigned>(contesto), static_cast<unsigned>(quali));
    if (persi != 0U || toccate != 0U || !tornata) {
      rifiuto = "tenuta";
    }
  }
  if (rifiuto != nullptr) {
    printf("boot: pi3 hvs no (rifiuto=%s): il core 3 compone come prima\r\n", rifiuto);
    return false;
  }
  g_tela_w = canvas_width;
  g_tela_h = canvas_height;
  g_canale_w = w;
  g_canale_h = h;
  g_preso = true;
  *channel_width = w;
  *channel_height = h;
  printf("boot: pi3 hvs canale 1 preso: %ux%u (%s), la tela %ux%u la ingrandisce l'HVS\r\n", static_cast<unsigned>(w),
         static_cast<unsigned>(h), g_composito ? "composito" : "HDMI", static_cast<unsigned>(canvas_width),
         static_cast<unsigned>(canvas_height));
  return true;
}

bool RestoreComposite() {
  if (g_attivo) {
    RimettiIlFirmware("ritorno");
  }
  g_preso = false;
  return true;
}

bool CompositeArreso() {
  return g_preso && g_arreso;
}

void CompositeLascia() {
  if (g_attivo) {
    RimettiIlFirmware("resa");
  }
  g_preso = false;
  printf("boot: pi3 hvs scalatore lasciato al firmware (riprese %u)\r\n", static_cast<unsigned>(g_ripresa_volte));
}

}





extern "C" int bmc_pi3_schermo_vero(unsigned *w, unsigned *h) {
  if (w == nullptr || h == nullptr || pi3nativekms::g_schermo_w == 0U || pi3nativekms::g_schermo_h == 0U) {
    return 0;
  }
  *w = static_cast<unsigned>(pi3nativekms::g_schermo_w);
  *h = static_cast<unsigned>(pi3nativekms::g_schermo_h);
  return 1;
}
