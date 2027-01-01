

























#include <stdio.h>
#include <string.h>
#include <math.h>
#include "resid/sid.h"

namespace {





class SidSubito : public reSID::SID {
 public:
  void scrivi(reSID::reg8 r, reSID::reg8 v) {
    write(r, v);
    if (write_pipeline) {
      write_pipeline = 0;
      write();
    }
  }
  void assesta();
};

struct M65Sid {
  SidSubito *s;
  int modello;
  int filtro;
  int campionamento;
  int sveglio;
  unsigned long dall_ultima;
  unsigned long dal_volume;
  int volumi;
  int mai_suonato;
  int azzerati;
  unsigned long cicli, frequenza;
  unsigned long cicli_fatti, frequenza_fatta;
};











struct FiltroEsterno : public reSID::ExternalFilter {
  static int reSID::ExternalFilter::*basso() { return &FiltroEsterno::Vlp; }
  static int reSID::ExternalFilter::*alto() { return &FiltroEsterno::Vhp; }
};

M65Sid m65[4];


int voluto_filtro = 1;
int voluto_campionamento = 2;

unsigned richiesta = 0;

unsigned long voluti_cicli = 0, voluta_frequenza = 0;


SidSubito *scorta = NULL;
int scorta_campionamento = -1;
unsigned long scorta_cicli = 0, scorta_frequenza = 0;

int leggi(const int &v) {
  return __atomic_load_n(&v, __ATOMIC_ACQUIRE);
}
void chiedi() {
  __atomic_add_fetch(&richiesta, 1, __ATOMIC_RELEASE);
}

reSID::sampling_method metodo(int c) {
  switch (c) {
    case 1: return reSID::SAMPLE_INTERPOLATE;
    case 2: return reSID::SAMPLE_RESAMPLE;
    case 3: return reSID::SAMPLE_RESAMPLE_FASTMEM;
    default: return reSID::SAMPLE_FAST;
  }
}





void configura(M65Sid &m, int c, int f) {
  m.s->enable_filter(f != 0);
  m.s->enable_external_filter(true);
  if (!m.s->set_sampling_parameters((double)m.cicli, metodo(c), (double)m.frequenza, m.frequenza * 90 / 200.0, 0.97)) {
    c = 0;
    m.s->set_sampling_parameters((double)m.cicli, reSID::SAMPLE_FAST, (double)m.frequenza, m.frequenza * 90 / 200.0, 0.97);
  }
  m.filtro = f;
  m.campionamento = c;
  m.cicli_fatti = m.cicli;
  m.frequenza_fatta = m.frequenza;
}












}




extern "C" void bmc_m65_resid_init(int i, unsigned long cicli, unsigned long frequenza) {
  if (i < 0 || i > 3 || cicli == 0 || frequenza == 0) {
    return;
  }
  M65Sid &m = m65[i];
  if (m.s == NULL) {
    m.s = new SidSubito;
    m.s->set_voice_mask(0x07);
    m.s->input(0);
    m.s->set_sampling_parameters((double)cicli, reSID::SAMPLE_FAST, (double)frequenza, frequenza * 90 / 200.0, 0.97);
    m.s->enable_filter(leggi(voluto_filtro) != 0);
    m.s->enable_external_filter(true);
    m.filtro = leggi(voluto_filtro);
    m.campionamento = 0;
    m.cicli_fatti = cicli;
    m.frequenza_fatta = frequenza;
    if (__atomic_load_n(&scorta, __ATOMIC_ACQUIRE) == NULL) {
      __atomic_store_n(&scorta, new SidSubito, __ATOMIC_RELEASE);
    }
  }
  m.cicli = cicli;
  m.frequenza = frequenza;
  __atomic_store_n(&voluti_cicli, cicli, __ATOMIC_RELEASE);
  __atomic_store_n(&voluta_frequenza, frequenza, __ATOMIC_RELEASE);
  m.s->reset();
  m.modello = -1;
  m.sveglio = 0;
  m.dall_ultima = 0;
  m.dal_volume = 0;
  m.volumi = 0;
  m.mai_suonato = 1;
  m.azzerati = 0;
  chiedi();
}



extern "C" void bmc_m65_resid_clock(unsigned long cicli) {
  if (cicli == 0) {
    return;
  }
  for (int i = 0; i < 4; i++) {
    __atomic_store_n(&m65[i].cicli, cicli, __ATOMIC_RELEASE);
  }
  __atomic_store_n(&voluti_cicli, cicli, __ATOMIC_RELEASE);
  chiedi();
}


extern "C" void bmc_m65_resid_scrivi(int i, int reg, int val) {
  if (i < 0 || i > 3 || m65[i].s == NULL) {
    return;
  }
  M65Sid &m = m65[i];
  reg &= 0x1F;
  val &= 0xFF;
  m.s->scrivi((reSID::reg8)reg, (reSID::reg8)val);
  m.sveglio = 1;
  m.dall_ultima = 0;
  if (val != 0) {
    m.azzerati = 0;
  } else if (reg == 0) {
    m.azzerati = 1;
  } else if (reg == m.azzerati) {
    m.azzerati++;
    if (reg == 0x18) {
      m.mai_suonato = 1;
    }
  } else {
    m.azzerati = 0;
  }
  if (reg == 0x18) {
    if (m.dal_volume > m.frequenza / 50) {
      m.volumi = 0;
    }
    if (m.mai_suonato && m.volumi < 4 && m.modello >= 0) {
      m.s->assesta();
    }
    if (m.volumi < 4) {
      m.volumi++;
    }
    m.dal_volume = 0;
  } else if ((reg == 4 || reg == 11 || reg == 18) && (val & 0xF0) != 0) {
    m.mai_suonato = 0;
  }
}

void SidSubito::assesta() {
  clock(2000);
  extfilt.*FiltroEsterno::alto() = extfilt.*FiltroEsterno::basso();
}


extern "C" void bmc_m65_resid_rendi(int i, short *buf, int n, int modello8580) {
  if (n <= 0) {
    return;
  }
  if (i < 0 || i > 3 || m65[i].s == NULL) {
    memset(buf, 0, n * sizeof(short));
    return;
  }
  M65Sid &m = m65[i];
  modello8580 = modello8580 ? 1 : 0;
  if (m.modello != modello8580) {

    m.s->set_chip_model(modello8580 ? reSID::MOS8580 : reSID::MOS6581);
    m.s->adjust_filter_bias(modello8580 ? 0.0 : 0.5);
    m.modello = modello8580;
    m.s->assesta();
  }
  m.dall_ultima += n;
  m.dal_volume += n;
  if (!m.sveglio) {
    memset(buf, 0, n * sizeof(short));
    return;
  }

  reSID::cycle_count dt = (reSID::cycle_count)(n * (m.cicli / m.frequenza + 1) + 16);
  int fatti = m.s->clock(dt, buf, n, 1);
  if (fatti < n) {
    memset(buf + fatti, 0, (n - fatti) * sizeof(short));
  }
  int picco = 0;
  for (int k = 0; k < n; k++) {
    int v = (buf[k] * 435) / 256;
    if (v > 32767) {
      v = 32767;
    } else if (v < -32768) {
      v = -32768;
    }
    buf[k] = (short)v;
    if (v < 0) {
      v = -v;
    }
    if (v > picco) {
      picco = v;
    }
  }
  if (m.dall_ultima > m.frequenza && picco < 64) {
    reSID::SID::State st = m.s->read_state();
    int zitto = 1;
    for (int v = 0; v < 3; v++) {
      if (st.envelope_counter[v] != 0 || (st.sid_register[v * 7 + 4] & 1)) {
        zitto = 0;
      }
    }
    if (zitto) {
      m.sveglio = 0;
    }
  }
}



extern "C" void bmc_m65_resid_imposta(int i, int filtro, int campionamento) {
  (void)i;
  __atomic_store_n(&voluto_filtro, filtro ? 1 : 0, __ATOMIC_RELEASE);
  __atomic_store_n(&voluto_campionamento, (campionamento >= 0 && campionamento <= 3) ? campionamento : 0, __ATOMIC_RELEASE);
  chiedi();
}


extern "C" unsigned bmc_m65_resid_richiesta(void) {
  return __atomic_load_n(&richiesta, __ATOMIC_ACQUIRE);
}


extern "C" int bmc_m65_resid_voluto(void) {
  return leggi(voluto_campionamento);
}
extern "C" int bmc_m65_resid_voluto_filtro(void) {
  return leggi(voluto_filtro);
}




extern "C" int bmc_m65_resid_prepara(int c) {
  SidSubito *sc = __atomic_load_n(&scorta, __ATOMIC_ACQUIRE);
  const unsigned long cicli = __atomic_load_n(&voluti_cicli, __ATOMIC_ACQUIRE);
  const unsigned long frequenza = __atomic_load_n(&voluta_frequenza, __ATOMIC_ACQUIRE);
  if (sc == NULL || cicli == 0 || frequenza == 0 || (c != 2 && c != 3)) {
    return 0;
  }
  if (scorta_campionamento == c && scorta_cicli == cicli && scorta_frequenza == frequenza) {
    return 0;
  }
  const bool fatto = sc->set_sampling_parameters((double)cicli, metodo(c), (double)frequenza, frequenza * 90 / 200.0, 0.97);
  scorta_campionamento = fatto ? c : -1;
  scorta_cicli = cicli;
  scorta_frequenza = frequenza;
  return fatto ? 1 : 0;
}



extern "C" void bmc_m65_resid_applica(int i, int c, int f) {
  if (i < 0 || i > 3 || m65[i].s == NULL) {
    return;
  }
  M65Sid &m = m65[i];
  c = (c >= 0 && c <= 3) ? c : 0;
  f = f ? 1 : 0;
  if (m.filtro != f || m.campionamento != c || m.cicli_fatti != m.cicli || m.frequenza_fatta != m.frequenza) {
    configura(m, c, f);
  }
}


extern "C" void bmc_m65_resid_dopo(int i, const short *buf, int n) {


















  (void)i;
  (void)buf;
  (void)n;

}



















