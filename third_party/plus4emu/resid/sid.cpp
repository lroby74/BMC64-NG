//  ---------------------------------------------------------------------------
//  This file is part of reSID, a MOS6581 SID emulator engine.
//  Copyright (C) 2010  Dag Lem <resid@nimrod.no>
//
//  This program is free software; you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation; either version 2 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program; if not, write to the Free Software
//  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
//  ---------------------------------------------------------------------------

#include "plus4emu.hpp"
#include "sid.hpp"
#include <cmath>

namespace Plus4 {

  // --------------------------------------------------------------------------
  // Constructor.
  // --------------------------------------------------------------------------
  SID::SID()
    : sospesi(0),
      doppi_n(0),
      campioni(0),
      pronti(0)
  {
    somma[0] = 0;
    sid_model = MOS6581;
    voice[0].set_sync_source(&voice[2]);
    voice[1].set_sync_source(&voice[0]);
    voice[2].set_sync_source(&voice[1]);

    bus_value = 0;
    bus_value_ttl = 0;
    write_pipeline = 0;

    databus_ttl = 0;
  }

  // --------------------------------------------------------------------------
  // Destructor.
  // --------------------------------------------------------------------------
  SID::~SID()
  {
  }

  // --------------------------------------------------------------------------
  // Set chip model.
  // --------------------------------------------------------------------------
  void SID::set_chip_model(chip_model model)
  {
    porta();
    sid_model = model;

    /*
      results from real C64 (testprogs/SID/bitfade/delayfrq0.prg):

      (new SID) (250469/8580R5) (250469/8580R5)
      delayfrq0    ~7a000        ~108000

      (old SID) (250407/6581)
      delayfrq0    ~01d00

     */
#if 0
    databus_ttl = sid_model == MOS8580 ? 0xa2000 : 0x1d00;
#else
    // corrected values for TED clock frequency
    databus_ttl = sid_model == MOS8580 ?
                  int(0.663552 * RESID_CLOCK_FREQUENCY + 0.5)
                  : int(0.007424 * RESID_CLOCK_FREQUENCY + 0.5);
#endif

    for (int i = 0; i < 3; i++) {
      voice[i].set_chip_model(model);
    }

    filter.set_chip_model(model);
  }

  // --------------------------------------------------------------------------
  // SID reset.
  // --------------------------------------------------------------------------
  void SID::reset()
  {
    porta();
    for (int i = 0; i < 3; i++) {
      voice[i].reset();
    }
    filter.reset();
    extfilt.reset();

    bus_value = 0;
    bus_value_ttl = 0;
  }

  // --------------------------------------------------------------------------
  // Write 16-bit sample to audio input.
  // Note that to mix in an external audio signal, the signal should be
  // resampled to 1MHz first to avoid sampling noise.
  // --------------------------------------------------------------------------
  void SID::input(short sample)
  {
    porta();
    // The input can be used to simulate the MOS8580 "digi boost" hardware hack.
    filter.input(sample);
  }

  // --------------------------------------------------------------------------
  // Read registers.
  //
  // Reading a write only register returns the last byte written to any SID
  // register. The individual bits in this value start to fade down towards
  // zero after a few cycles. All bits reach zero within approximately
  // $2000 - $4000 cycles.
  // It has been claimed that this fading happens in an orderly fashion,
  // however sampling of write only registers reveals that this is not the
  // case.
  // NB! This is not correctly modeled.
  // The actual use of write only registers has largely been made in the belief
  // that all SID registers are readable. To support this belief the read
  // would have to be done immediately after a write to the same register
  // (remember that an intermediate write to another register would yield that
  // value instead). With this in mind we return the last value written to
  // any SID register for $4000 cycles without modeling the bit fading.
  // --------------------------------------------------------------------------
  reg8 SID::read(reg8 offset)
  {
    porta();
    switch (offset) {
    case 0x19:
      bus_value = potx.readPOT();
      bus_value_ttl = databus_ttl;
      break;
    case 0x1a:
      bus_value = poty.readPOT();
      bus_value_ttl = databus_ttl;
      break;
    case 0x1b:
      bus_value = voice[2].wave.readOSC();
      bus_value_ttl = databus_ttl;
      break;
    case 0x1c:
      bus_value = voice[2].envelope.readENV();
      bus_value_ttl = databus_ttl;
      break;
    }
    return bus_value;
  }

  reg8 SID::readDebug(reg8 offset) const
  {
    switch (offset & 0x1f) {
    case 0x19:
      return potx.readPOT();
    case 0x1a:
      return poty.readPOT();
    case 0x1b:
      return voice[2].wave.readOSC();
    case 0x1c:
      return voice[2].envelope.readENV();
    }
    return bus_value;
  }

  // --------------------------------------------------------------------------
  // Write registers.
  // Writes are one cycle delayed on the MOS8580. This is only modeled for
  // single cycle clocking.
  // --------------------------------------------------------------------------
  void SID::write(reg8 offset, reg8 value)
  {
    porta();
    // if there is already a pending write, complete it first
    if (PLUS4EMU_UNLIKELY(write_pipeline))
      write();

    write_address = offset;
    bus_value = value;
    bus_value_ttl = databus_ttl;

    if (sid_model == MOS8580) {
      write_pipeline = 1;
    }
    else {
      write();
    }
  }

  // --------------------------------------------------------------------------
  // Write registers.
  // --------------------------------------------------------------------------
  void SID::write()
  {
    switch (write_address) {
    case 0x00:
      voice[0].wave.writeFREQ_LO(bus_value);
      break;
    case 0x01:
      voice[0].wave.writeFREQ_HI(bus_value);
      break;
    case 0x02:
      voice[0].wave.writePW_LO(bus_value);
      break;
    case 0x03:
      voice[0].wave.writePW_HI(bus_value);
      break;
    case 0x04:
      voice[0].writeCONTROL_REG(bus_value);
      break;
    case 0x05:
      voice[0].envelope.writeATTACK_DECAY(bus_value);
      break;
    case 0x06:
      voice[0].envelope.writeSUSTAIN_RELEASE(bus_value);
      break;
    case 0x07:
      voice[1].wave.writeFREQ_LO(bus_value);
      break;
    case 0x08:
      voice[1].wave.writeFREQ_HI(bus_value);
      break;
    case 0x09:
      voice[1].wave.writePW_LO(bus_value);
      break;
    case 0x0a:
      voice[1].wave.writePW_HI(bus_value);
      break;
    case 0x0b:
      voice[1].writeCONTROL_REG(bus_value);
      break;
    case 0x0c:
      voice[1].envelope.writeATTACK_DECAY(bus_value);
      break;
    case 0x0d:
      voice[1].envelope.writeSUSTAIN_RELEASE(bus_value);
      break;
    case 0x0e:
      voice[2].wave.writeFREQ_LO(bus_value);
      break;
    case 0x0f:
      voice[2].wave.writeFREQ_HI(bus_value);
      break;
    case 0x10:
      voice[2].wave.writePW_LO(bus_value);
      break;
    case 0x11:
      voice[2].wave.writePW_HI(bus_value);
      break;
    case 0x12:
      voice[2].writeCONTROL_REG(bus_value);
      break;
    case 0x13:
      voice[2].envelope.writeATTACK_DECAY(bus_value);
      break;
    case 0x14:
      voice[2].envelope.writeSUSTAIN_RELEASE(bus_value);
      break;
    case 0x15:
      filter.writeFC_LO(bus_value);
      break;
    case 0x16:
      filter.writeFC_HI(bus_value);
      break;
    case 0x17:
      filter.writeRES_FILT(bus_value);
      break;
    case 0x18:
      filter.writeMODE_VOL(bus_value);
      break;
    default:
      break;
    }

    // Tell clock() that the pipeline is empty.
    write_pipeline = 0;
  }

  // --------------------------------------------------------------------------
  // Mask for voices routed into the filter / audio output stage.
  // Used to physically connect/disconnect EXT IN, and for test purposed
  // (voice muting).
  // --------------------------------------------------------------------------
  void SID::set_voice_mask(reg4 mask)
  {
    porta();
    filter.set_voice_mask(mask);
  }

  // --------------------------------------------------------------------------
  // Enable filter.
  // --------------------------------------------------------------------------
  void SID::enable_filter(bool enable)
  {
    porta();
    filter.enable_filter(enable);
  }

  // --------------------------------------------------------------------------
  // Adjust the DAC bias parameter of the filter.
  // This gives user variable control of the exact CF -> center frequency
  // mapping used by the filter.
  // The setting is currently only effective for 6581.
  // --------------------------------------------------------------------------
  void SID::adjust_filter_bias(double dac_bias)
  {
    porta();
    filter.adjust_filter_bias(dac_bias);
  }

  // --------------------------------------------------------------------------
  // Enable external filter.
  // --------------------------------------------------------------------------
  void SID::enable_external_filter(bool enable)
  {
    extfilt.enable_filter(enable);
  }

  // --------------------------------------------------------------------------
  // SID clocking - 1 cycle.
  // --------------------------------------------------------------------------
  PLUS4EMU_INLINE int SID::clock_fast()
  {
    int i;

    // Clock amplitude modulators.
    for (i = 0; i < 3; i++) {
      voice[i].envelope.clock();
    }

    // Clock oscillators.
    for (i = 0; i < 3; i++) {
      voice[i].wave.clock();
    }

    // Synchronize oscillators.
    for (i = 0; i < 3; i++) {
      voice[i].wave.synchronize();
    }

    // Calculate waveform output.
    for (i = 0; i < 3; i++) {
      voice[i].wave.set_waveform_output();
    }

    // Clock filter.
    filter.clock(voice[0].output(), voice[1].output(), voice[2].output());

    const int uscita = filter.output();

    // Pipelined writes on the MOS8580.
    if (PLUS4EMU_UNLIKELY(write_pipeline)) {
      write();
    }

    // Age bus value.
    if (PLUS4EMU_UNLIKELY(!--bus_value_ttl)) {
      bus_value = 0;
    }
    return uscita;
  }

  // --------------------------------------------------------------------------
  // SID clocking - 1 cycle.
  // --------------------------------------------------------------------------
  PLUS4EMU_REGPARM1 void SID::clockCallback(void *userData)
  {
    SID& s = *(reinterpret_cast< SID * >(userData));
    if (PLUS4EMU_UNLIKELY(++s.sospesi >= BLOCCO))
      s.porta();
  }

  // --------------------------------------------------------------------------






  // --------------------------------------------------------------------------


  int SID::veloce_inviluppo(EnvelopeGenerator& g, int n, tratto_t *t)
  {
    int k = 1, i = 0;

    t[0].da = 0;
    t[0].val = (unsigned short) g.envelope_counter;
    while (i < n) {
      int c = i;
      if (PLUS4EMU_EXPECT(!g.envelope_pipeline && g.rate_period - 1U < 0x7fffU && g.rate_counter < 0x8000U)) {

        int d = int(g.rate_period) - int(g.rate_counter);
        if (d <= 0)
          d += 0x7fff;
        if (d > n - i) {
          const int r = int(g.rate_counter) + (n - i);
          g.rate_counter = reg16(r > 0x7fff ? r - 0x7fff : r);
          break;
        }
        g.rate_counter = g.rate_period - 1;
        c = i + d - 1;
      }
      g.clock();
      i = c + 1;
      if (g.envelope_counter != t[k - 1].val) {
        if (t[k - 1].da != c)
          t[k++].da = (unsigned short) c;
        t[k - 1].val = (unsigned short) g.envelope_counter;
      }
    }
    return k;
  }


  void SID::veloce_rumore(WaveformGenerator& g, int n, onda_t *o)
  {
    const reg24 f = g.freq;

    if (o) {
      o->tratti = 1;
      o->t[0].da = 0;
      o->t[0].val = g.noise_output;
    }
#define PASSO_RUMORE(c) \
    { \
      g.shift_pipeline = 0; \
      g.clock_shift_register(); \
      if (o) { \
        if (o->t[o->tratti - 1].da == (c)) { \
          o->t[o->tratti - 1].val = g.noise_output; \
        } \
        else if (o->t[o->tratti - 1].val != g.noise_output) { \
          o->t[o->tratti].da = (unsigned short) (c); \
          o->t[o->tratti++].val = g.noise_output; \
        } \
      } \
    }
    if (g.shift_pipeline == 2) {
      g.shift_pipeline = 1;
      if (n > 1)
        PASSO_RUMORE(1)
    }
    else if (g.shift_pipeline == 1) {
      PASSO_RUMORE(0)
    }
    if (f) {
      reg24 d = (0x80000 - g.accumulator) & 0xfffff;
      if (!d)
        d = 0x100000;
      for (reg24 m = (d + f - 1) / f; m <= reg24(n); m = (d + f - 1) / f) {
        const int c = int(m) - 1;
        g.shift_pipeline = c + 1 < n ? 1 : 2;
        if (c + 2 < n)
          PASSO_RUMORE(c + 2)
        d += 0x100000;
      }
    }
#undef PASSO_RUMORE
  }

  template<bool ANELLO, bool IMPULSO>
  static void veloce_campioni(const unsigned short *wave, reg24 a, reg24 f, reg24 altra, reg24 altra_passo, reg24 anello, reg24 larga, reg24 p,
                              int n, unsigned short *w)
  {
    for (int i = 0; i < n; i++) {
      a = (a + f) & 0xffffff;
      reg24 ix = a;
      if (ANELLO) {
        altra += altra_passo;
        ix ^= ~altra & anello;
      }
      reg24 v = wave[ix >> 12];
      if (IMPULSO) {
        v &= p;
        p = a >= larga ? 0xfff : 0;
      }
      w[i] = (unsigned short) v;
    }
  }


  void SID::veloce_onda(WaveformGenerator& g, reg24 altra, reg24 altra_passo, int n, onda_t& o, bool serve)
  {
    const reg24 f = g.test ? 0 : g.freq;
    const reg24 a0 = g.accumulator;
    const reg24 larga = g.pw << 12;
    const reg24 p0 = g.test ? 0xfff : g.pulse_output;
    const reg24 ultimo = (a0 + n * f) & 0xffffff;
    const reg24 penultimo = (ultimo - f) & 0xffffff;
    const reg24 pn = (g.test || n == 1) ? p0 : (penultimo >= larga ? 0xfff : 0);

    o.tratti = 1;
    o.t[0].da = 0;
    if (!g.waveform) {
      o.t[0].val = (unsigned short) g.waveform_output;
      g.floating_output_ttl = cycle_count(unsigned(g.floating_output_ttl) - unsigned(n));
    }
    else if (serve && g.waveform == 4) {

      int i = 1;
      reg24 a = (a0 + f) & 0xffffff;

      o.t[0].val = (unsigned short) p0;
      if (!g.test) {
        while (i < n) {
          const reg24 l = a >= larga ? 0xfff : 0;
          if (l != o.t[o.tratti - 1].val) {
            o.t[o.tratti].da = (unsigned short) i;
            o.t[o.tratti++].val = (unsigned short) l;
          }
          if (!f || !larga)
            break;
          const reg24 k = ((l ? 0x1000000 : larga) - a + f - 1) / f;
          if (k >= reg24(n - i))
            break;
          i += int(k);
          a = (a + k * f) & 0xffffff;
        }
      }
    }
    else if (serve && g.waveform < 8 && !g.test && (f || g.ring_msb_mask)) {
      o.tratti = 0;
      if (g.ring_msb_mask) {
        if (g.waveform & 4)
          veloce_campioni<true, true>(g.wave, a0, f, altra, altra_passo, g.ring_msb_mask, larga, p0, n, o.w);
        else
          veloce_campioni<true, false>(g.wave, a0, f, altra, altra_passo, g.ring_msb_mask, larga, p0, n, o.w);
      }
      else if (g.waveform & 4)
        veloce_campioni<false, true>(g.wave, a0, f, altra, altra_passo, 0, larga, p0, n, o.w);
      else
        veloce_campioni<false, false>(g.wave, a0, f, altra, altra_passo, 0, larga, p0, n, o.w);
    }
    else if (g.waveform < 8 && !g.test && !f) {

      const reg24 x = g.wave[a0 >> 12] & (g.no_pulse | p0), y = g.wave[a0 >> 12] & (g.no_pulse | (a0 >= larga ? 0xfff : 0));
      o.t[0].val = (unsigned short) x;
      if (x != y && n > 1) {
        o.t[1].da = 1;
        o.t[1].val = (unsigned short) y;
        o.tratti = 2;
      }
    }

    if (g.test) {
      if (g.shift_register_reset)
        g.shift_register_reset -= n;
    }
    else {
      veloce_rumore(g, n, g.waveform == 8 ? &o : (onda_t *) 0);
    }

    if (g.waveform) {

      const reg24 altra_n = altra + n * altra_passo;
      const reg24 w1 = g.wave[(ultimo ^ (~altra_n & g.ring_msb_mask)) >> 12];
      g.waveform_output = w1 & (g.no_pulse | pn) & g.no_noise_or_noise_output;
      if (g.test)
        o.t[0].val = (unsigned short) g.waveform_output;
      if ((g.waveform & 3) && g.sid_model == MOS8580) {
        const reg24 w0 = n > 1 ? reg24(g.wave[(penultimo ^ (~(altra_n - altra_passo) & g.ring_msb_mask)) >> 12]) : g.tri_saw_pipeline;
        g.osc3 = w0 & (g.no_pulse | pn) & g.no_noise_or_noise_output;
        g.tri_saw_pipeline = w1;
      }
      else {
        g.osc3 = g.waveform_output;
      }
    }

    if (!g.test) {
      g.accumulator = ultimo;
      g.msb_rising = (~penultimo & ultimo & 0x800000) ? true : false;
    }
    g.pulse_output = g.accumulator >= larga ? 0xfff : 0;
  }


  template<bool MOS6581_>
  void SID::veloce_filtro(int n, const int *in, int in0, const int *mx, int mx0, int *fuori)
  {
    Filter& g = filter;
    Filter::model_filter_t& f = *Filter::model_filter[g.sid_model];
    int Vhp = g.Vhp, Vbp = g.Vbp, Vlp = g.Vlp, x1 = g.Vlp_x, c1 = g.Vlp_vc, x2 = g.Vbp_x, c2 = g.Vbp_vc;
    const int ml = g.mix & 0x10 ? -1 : 0, mb = g.mix & 0x20 ? -1 : 0, mh = g.mix & 0x40 ? -1 : 0;
    const unsigned short *const summer = f.summer, *const ritorno = f.gain[g._8_div_Q], *const volume = f.gain[g.vol], *const mixer = f.mixer;
    const unsigned short *const rev = f.opamp_rev + (1 << 15), *const kvg = Filter::vcr_kVg, *const ids = Filter::vcr_n_Ids_term;
    const int kVddt = f.kVddt, vw2 = g.Vddt_Vw_2, snake = f.n_snake, w0 = g.w0, q = g._1024_div_Q, vol = int(g.vol);

#define INTEGRA(vi, vx, vc, vo) \
    { \
      const unsigned int Vgst = kVddt - vx, Vgdt = kVddt - vi, Vgdt_2 = Vgdt * Vgdt; \
      const int kVg = kvg[(vw2 + (Vgdt_2 >> 1)) >> 16]; \
      const int Vgs = kVg - vx, Vgd = kVg - vi; \
      vc -= snake * (int(Vgst * Vgst - Vgdt_2) >> 15) + int(unsigned(ids[Vgs < 0 ? 0 : Vgs] - ids[Vgd < 0 ? 0 : Vgd]) << 15); \
      vx = rev[vc >> 15]; \
      vo = vx + (vc >> 14); \
    }
#define FILTRO(ingresso) \
    { \
      if (MOS6581_) { \
        int nuovo; \
        INTEGRA(Vbp, x1, c1, Vlp) \
        INTEGRA(Vhp, x2, c2, nuovo) \
        Vbp = nuovo; \
        Vhp = summer[(ingresso) + ritorno[Vbp] + Vlp]; \
      } \
      else { \
        const int dVbp = w0 * (Vhp >> 4) >> 16, dVlp = w0 * (Vbp >> 4) >> 16; \
        Vbp -= dVbp; \
        Vlp -= dVlp; \
        Vhp = (Vbp * q >> 10) - Vlp - (ingresso); \
      } \
    }
#define DAL_FILTRO ((Vlp & ml) + (Vbp & mb) + (Vhp & mh))
#define USCITA(vi) (MOS6581_ ? int(volume[mixer[vi]]) - (1 << 15) : (vi) * vol >> 4)

    int k = 0;
    if (!in) {


      bool fermo = false;
      while (k < n) {
        const int p1 = c1, p2 = c2, q1 = x1, q2 = x2, h = Vhp, b = Vbp, l = Vlp;
        FILTRO(in0)
        fuori[k] = USCITA(mx0 + (mx ? mx[k] : 0) + DAL_FILTRO);
        k++;
        if (((p1 ^ c1) | (p2 ^ c2) | (q1 ^ x1) | (q2 ^ x2) | (h ^ Vhp) | (b ^ Vbp) | (l ^ Vlp)) == 0) {
          fermo = true;
          break;
        }
        const int fino = n < k + 15 ? n : k + 15;
        for (; k < fino; k++) {
          FILTRO(in0)
          fuori[k] = USCITA(mx0 + (mx ? mx[k] : 0) + DAL_FILTRO);
        }
      }
      if (fermo) {
        const int v = mx0 + DAL_FILTRO;
        if (mx) {
          for (; k < n; k++)
            fuori[k] = USCITA(v + mx[k]);
        }
        else {
          const int u = USCITA(v);
          for (; k < n; k++)
            fuori[k] = u;
        }
      }
    }
    else if (mx) {
      for (; k < n; k++) {
        FILTRO(in0 + in[k])
        fuori[k] = USCITA(mx0 + mx[k] + DAL_FILTRO);
      }
    }
    else {
      for (; k < n; k++) {
        FILTRO(in0 + in[k])
        fuori[k] = USCITA(mx0 + DAL_FILTRO);
      }
    }
#undef INTEGRA
#undef FILTRO
#undef DAL_FILTRO
#undef USCITA

    g.Vhp = Vhp;
    g.Vbp = Vbp;
    g.Vlp = Vlp;
    if (MOS6581_) {
      g.Vlp_x = x1;
      g.Vlp_vc = c1;
      g.Vbp_x = x2;
      g.Vbp_vc = c2;
    }
  }


  int SID::veloce_quanti(int n) const
  {
    if (write_pipeline)
      return 0;
    for (int v = 0; v < 3; v++) {
      const WaveformGenerator& g = voice[v].wave;
      if (g.waveform > 8 || (g.waveform < 8 && g.no_noise_or_noise_output != 0xfff))
        return -1;
      if (g.test) {
        if (g.ring_msb_mask || (g.msb_rising && g.sync_dest->sync))
          return -1;
        if (g.shift_register_reset && g.shift_register_reset <= n)
          return 0;
      }
      else if (g.sync_dest->sync && g.freq) {

        reg24 d = (0x800000 - g.accumulator) & 0xffffff;
        if (!d)
          d = 0x1000000;
        const int m = int((d + g.freq - 1) / g.freq) - 1;
        if (m < n)
          n = m;
      }
      if (!g.waveform && g.floating_output_ttl > 0 && g.floating_output_ttl <= n)
        return 0;
    }
    return n;
  }

  void SID::veloce_blocco(int n, int *fuori)
  {
    Filter& g = filter;
    const Filter::model_filter_t& f = *Filter::model_filter[g.sid_model];
    int in[BLOCCO], mx[BLOCCO], in0 = 0, mx0 = 0;
    bool in_c = false, mx_c = false;
    reg24 acc[3], passo[3];
    onda_t o;
    tratto_t e[BLOCCO + 1];

    if (g.sid_model == MOS6581) {

      static const int posto_sum[5] = { summer_offset<0>::value, summer_offset<1>::value, summer_offset<2>::value, summer_offset<3>::value,
                                        summer_offset<4>::value };
      static const int posto_mix[8] = { mixer_offset<0>::value, mixer_offset<1>::value, mixer_offset<2>::value, mixer_offset<3>::value,
                                        mixer_offset<4>::value, mixer_offset<5>::value, mixer_offset<6>::value, mixer_offset<7>::value };
      int s = 0, m = 0;
      for (int i = 0; i < 4; i++)
        s += int(g.sum >> i & 1);
      for (int i = 0; i < 7; i++)
        m += int(g.mix >> i & 1);
      in0 = posto_sum[s];
      mx0 = posto_mix[m];
    }
    if (g.sum & 8)
      in0 += g.ve;
    if (g.mix & 8)
      mx0 += g.ve;

    for (int v = 0; v < 3; v++) {
      acc[v] = voice[v].wave.accumulator;
      passo[v] = voice[v].wave.test ? 0 : voice[v].wave.freq;
    }
    for (int v = 0; v < 3; v++) {
      const bool nel_filtro = (g.sum >> v & 1) != 0;
      const bool fuori_ = (g.mix >> v & 1) != 0;
      const bool serve = nel_filtro || fuori_;
      const int prima = v ? v - 1 : 2;

      veloce_onda(voice[v].wave, acc[prima], passo[prima], n, o, serve);
      const int ne = veloce_inviluppo(voice[v].envelope, n, e);
      if (!serve)
        continue;

      const unsigned short *const onde = WaveformGenerator::model_dac[voice[v].wave.sid_model];
      const unsigned short *const livelli = EnvelopeGenerator::model_dac[voice[v].envelope.sid_model];
      const int scala = f.voice_scale_s14, zero = voice[v].wave_zero;
      int *__restrict d = nel_filtro ? in : mx;
      bool& c_e = nel_filtro ? in_c : mx_c;
      (nel_filtro ? in0 : mx0) += f.voice_DC;
      const bool prima_volta = !c_e;
      c_e = true;
      if (o.tratti) {
        int a = 0, b = 0, da = 0;
        while (da < n) {
          const int fino_a = a + 1 < o.tratti ? o.t[a + 1].da : n, fino_b = b + 1 < ne ? e[b + 1].da : n;
          const int fino = fino_a < fino_b ? fino_a : fino_b;
          const int x = (int(short(onde[o.t[a].val])) - zero) * int(short(livelli[e[b].val])) * scala >> 18;
          if (prima_volta) {
            for (int i = da; i < fino; i++)
              d[i] = x;
          }
          else {
            for (int i = da; i < fino; i++)
              d[i] += x;
          }
          da = fino;
          if (fino == fino_a)
            a++;
          if (fino == fino_b)
            b++;
        }
      }
      else {
        int y[BLOCCO];
        for (int i = 0; i < n; i++)
          y[i] = int(short(onde[o.w[i]])) - zero;
        for (int b = 0; b < ne; b++) {
          const int da = e[b].da, fino = b + 1 < ne ? e[b + 1].da : n;
          const int m = int(short(livelli[e[b].val])) * scala;
          if (prima_volta) {
            for (int i = da; i < fino; i++)
              d[i] = y[i] * m >> 18;
          }
          else {
            for (int i = da; i < fino; i++)
              d[i] += y[i] * m >> 18;
          }
        }
      }
    }

    if (g.sid_model == MOS6581)
      veloce_filtro<true>(n, in_c ? in : (const int *) 0, in0, mx_c ? mx : (const int *) 0, mx0, fuori);
    else
      veloce_filtro<false>(n, in_c ? in : (const int *) 0, in0, mx_c ? mx : (const int *) 0, mx0, fuori);

    if (bus_value_ttl > 0 && bus_value_ttl <= n)
      bus_value = 0;
    bus_value_ttl = cycle_count(unsigned(bus_value_ttl) - unsigned(n));
  }


  void SID::veloce_cicli(int n, int *fuori)
  {
    while (n > 0) {
      const int m = veloce_quanti(n < BLOCCO ? n : int(BLOCCO));
      if (PLUS4EMU_EXPECT(m >= POCHI)) {
        veloce_blocco(m, fuori);
        fuori += m;
        n -= m;
      }
      else {

        int k = m < 0 ? (n < 16 ? n : 16) : m > 1 ? m : 1;
        n -= k;
        do {
          *fuori++ = clock_fast();
        } while (--k > 0);
      }
    }
  }


  void SID::porta()
  {
    const int n = sospesi, dd = doppi_n;
    if (n) {
      int uscite[BLOCCO + DOPPI];
      const int *u = uscite;
      int i = 0, d = 0, c = pronti;

      sospesi = 0;
      doppi_n = 0;
      veloce_cicli(n + dd, uscite);
      for (;;) {
        const int fino = c < campioni ? int(fine[c]) : n;
        int32_t s = 0;
        while (i < fino) {
          if (d < dd && int(doppi[d]) == i) {
            s += (u[0] + u[1]) << 2;
            u += 2;
            i++;
            d++;
          }
          else {
            const int m = d < dd && int(doppi[d]) < fino ? int(doppi[d]) : fino;
            int32_t p = 0;
            for (; i < m; i++)
              p += *u++;
            s += p << 3;
          }
        }
        somma[c] += s;
        if (c >= campioni)
          break;
        c++;
      }
    }
    pronti = campioni;
  }

  void SID::cicloDoppio()
  {
    doppi[doppi_n++] = (unsigned short) sospesi;
    if (PLUS4EMU_UNLIKELY(++sospesi >= BLOCCO))
      porta();
  }

  int SID::chiudi()
  {
    fine[campioni] = (unsigned short) sospesi;
    somma[campioni + 1] = 0;
    return campioni++;
  }

  void SID::presi()
  {
    somma[0] = somma[campioni];
    campioni = 0;
    pronti = 0;
  }

  int32_t SID::resto()
  {
    const int32_t r = somma[0];
    somma[0] = 0;
    return r;
  }

  // --------------------------------------------------------------------------
  // SID clocking - delta_t cycles.
  // --------------------------------------------------------------------------
  void SID::clock(cycle_count delta_t)
  {
    int i;

    // Pipelined writes on the MOS8580.
    if (PLUS4EMU_UNLIKELY(write_pipeline) && PLUS4EMU_EXPECT(delta_t > 0)) {
      // Step one cycle by a recursive call to ourselves.
      write_pipeline = 0;
      clock(1);
      write();
      delta_t -= 1;
    }

    if (PLUS4EMU_UNLIKELY(delta_t <= 0)) {
      return;
    }

    // Age bus value.
    bus_value_ttl -= delta_t;
    if (PLUS4EMU_UNLIKELY(bus_value_ttl <= 0)) {
      bus_value = 0;
      bus_value_ttl = 0;
    }

    // Clock amplitude modulators.
    for (i = 0; i < 3; i++) {
      voice[i].envelope.clock(delta_t);
    }

    // Clock and synchronize oscillators.
    // Loop until we reach the current cycle.
    cycle_count delta_t_osc = delta_t;
    while (delta_t_osc) {
      cycle_count delta_t_min = delta_t_osc;

      // Find minimum number of cycles to an oscillator accumulator MSB toggle.
      // We have to clock on each MSB on / MSB off for hard sync to operate
      // correctly.
      for (i = 0; i < 3; i++) {
        WaveformGenerator& wave = voice[i].wave;

        // It is only necessary to clock on the MSB of an oscillator that is
        // a sync source and has freq != 0.
        if (PLUS4EMU_EXPECT(!(wave.sync_dest->sync && wave.freq))) {
          continue;
        }

        reg16 freq = wave.freq;
        reg24 accumulator = wave.accumulator;

        // Clock on MSB off if MSB is on, clock on MSB on if MSB is off.
        reg24 delta_accumulator =
          (accumulator & 0x800000 ? 0x1000000 : 0x800000) - accumulator;

        cycle_count delta_t_next = delta_accumulator/freq;
        if (PLUS4EMU_EXPECT(bool(delta_accumulator%freq))) {
          ++delta_t_next;
        }

        if (PLUS4EMU_UNLIKELY(delta_t_next < delta_t_min)) {
          delta_t_min = delta_t_next;
        }
      }

      // Clock oscillators.
      for (i = 0; i < 3; i++) {
        voice[i].wave.clock(delta_t_min);
      }

      // Synchronize oscillators.
      for (i = 0; i < 3; i++) {
        voice[i].wave.synchronize();
      }

      delta_t_osc -= delta_t_min;
    }

    // Calculate waveform output.
    for (i = 0; i < 3; i++) {
      voice[i].wave.set_waveform_output(delta_t);
    }

    // Clock filter.
    filter.clock(delta_t,
                 voice[0].output(), voice[1].output(), voice[2].output());

    // Clock external filter.
    extfilt.clock(delta_t, filter.output());
  }

  // --------------------------------------------------------------------------

  class ChunkType_SIDSnapshot : public Plus4Emu::File::ChunkTypeHandler {
   private:
    SID&    ref;
   public:
    ChunkType_SIDSnapshot(SID& ref_)
      : Plus4Emu::File::ChunkTypeHandler(),
        ref(ref_)
    {
    }
    virtual ~ChunkType_SIDSnapshot()
    {
    }
    virtual Plus4Emu::File::ChunkType getChunkType() const
    {
      return Plus4Emu::File::PLUS4EMU_CHUNKTYPE_SID_STATE;
    }
    virtual void processChunk(Plus4Emu::File::Buffer& buf)
    {
      ref.loadState(buf);
    }
  };

  void SID::saveState(Plus4Emu::File::Buffer& buf)
  {
    porta();
    buf.setPosition(0);
    buf.writeUInt32(0x01000001);        // version number
    buf.writeBoolean(sid_model == MOS6581);
    {
      int i, j;

      for (i = 0, j = 0; i < 3; i++, j += 7) {
        WaveformGenerator& wave = voice[i].wave;
        EnvelopeGenerator& envelope = voice[i].envelope;
        buf.writeByte(wave.freq & 0xff);
        buf.writeByte(wave.freq >> 8);
        buf.writeByte(wave.pw & 0xff);
        buf.writeByte(wave.pw >> 8);
        buf.writeByte((wave.waveform << 4)
                      | (wave.test ? 0x08 : 0)
                      | (wave.ring_mod ? 0x04 : 0)
                      | (wave.sync ? 0x02 : 0)
                      | (envelope.gate ? 0x01 : 0));
        buf.writeByte((envelope.attack << 4) | envelope.decay);
        buf.writeByte((envelope.sustain << 4) | envelope.release);
      }

      buf.writeByte(filter.fc & 0x007);
      buf.writeByte(filter.fc >> 3);
      buf.writeByte((filter.res << 4) | filter.filt);
      buf.writeByte(filter.mode | filter.vol);

      // These registers are superfluous, but are included for completeness.
      for (j = 0x19; j < 0x1d; j++) {
        buf.writeByte(readDebug(j));
      }
      for (; j < 0x20; j++) {
        buf.writeByte(0x00);
      }
    }
    buf.writeByte(uint8_t(bus_value));
    buf.writeInt32(int32_t(bus_value_ttl));
    buf.writeBoolean(bool(write_pipeline));
    buf.writeByte(uint8_t(write_address));
    buf.writeByte(uint8_t(filter.voice_mask));
    for (uint8_t i = 0; i < 3; i++) {
      buf.writeUInt32(voice[i].wave.accumulator);
      buf.writeUInt32(voice[i].wave.shift_register);
      buf.writeInt32(int32_t(voice[i].wave.shift_register_reset));
      buf.writeByte(uint8_t(voice[i].wave.shift_pipeline));
      buf.writeUInt32(voice[i].wave.pulse_output);
      buf.writeInt32(int32_t(voice[i].wave.floating_output_ttl));
      buf.writeUInt32(voice[i].envelope.rate_counter);
      buf.writeUInt32(voice[i].envelope.rate_period);
      buf.writeUInt32(voice[i].envelope.exponential_counter);
      buf.writeUInt32(voice[i].envelope.exponential_counter_period);
      buf.writeByte(uint8_t(voice[i].envelope.envelope_counter));
      if (voice[i].envelope.state == EnvelopeGenerator::ATTACK)
        buf.writeByte(1);
      else if (voice[i].envelope.state == EnvelopeGenerator::DECAY_SUSTAIN)
        buf.writeByte(2);
      else
        buf.writeByte(0);
      buf.writeBoolean(voice[i].envelope.hold_zero);
      buf.writeBoolean(bool(voice[i].envelope.envelope_pipeline));
    }
  }

  void SID::saveState(Plus4Emu::File& f)
  {
    Plus4Emu::File::Buffer  buf;
    this->saveState(buf);
    f.addChunk(Plus4Emu::File::PLUS4EMU_CHUNKTYPE_SID_STATE, buf);
  }

  void SID::loadState(Plus4Emu::File::Buffer& buf)
  {
    porta();
    buf.setPosition(0);
    // check version number
    unsigned int  version = buf.readUInt32();
    if (!(version >= 0x01000000 && version <= 0x01000001)) {
      buf.setPosition(buf.getDataSize());
      throw Plus4Emu::Exception("incompatible SID snapshot format");
    }
    // set default state
    for (uint8_t i = 0; i < 0x20; i++)
      write(i, 0x00);
    bus_value = 0;
    bus_value_ttl = 0;
    write_pipeline = 0;
    write_address = 0;
    filter.set_voice_mask(0xff);
    for (int i = 0; i < 3; i++) {
      voice[i].wave.accumulator = 0;
      voice[i].wave.shift_register = 0x7fffff;
      voice[i].wave.shift_register_reset = 0;
      voice[i].wave.shift_pipeline = 0;
      voice[i].wave.pulse_output = 0;
      voice[i].wave.floating_output_ttl = 0;

      voice[i].envelope.rate_counter = 0;
      voice[i].envelope.rate_period = 9;
      voice[i].envelope.exponential_counter = 0;
      voice[i].envelope.exponential_counter_period = 1;
      voice[i].envelope.envelope_counter = 0;
      voice[i].envelope.state = EnvelopeGenerator::RELEASE;
      voice[i].envelope.hold_zero = true;
      voice[i].envelope.envelope_pipeline = 0;
    }
    try {
      // load saved state
      set_chip_model(
          (version >= 0x01000001 && buf.readBoolean()) ? MOS6581 : MOS8580);
      for (uint8_t i = 0x00; i < 0x20; i++)
        write(i, buf.readByte());
      bus_value = buf.readByte();
      bus_value_ttl = buf.readInt32();
      if (version >= 0x01000001) {
        write_pipeline = cycle_count(buf.readBoolean());
        write_address = buf.readByte() & 0x1F;
        filter.set_voice_mask(buf.readByte() & 0x0F);
      }
      for (uint8_t i = 0; i < 3; i++) {
        voice[i].wave.accumulator = buf.readUInt32() & 0x00FFFFFFU;
        voice[i].wave.shift_register = buf.readUInt32() & 0x00FFFFFFU;
        if (version >= 0x01000001) {
          voice[i].wave.shift_register_reset = buf.readInt32();
          voice[i].wave.shift_pipeline = buf.readByte() & 3;
          voice[i].wave.pulse_output = uint16_t(buf.readUInt32() & 0xFFFFU);
          voice[i].wave.floating_output_ttl = buf.readInt32();
        }
        voice[i].envelope.rate_counter = buf.readUInt32() & 0x0000FFFFU;
        voice[i].envelope.rate_period = buf.readUInt32() & 0x0000FFFFU;
        voice[i].envelope.exponential_counter = buf.readUInt32() & 0x0000FFFFU;
        voice[i].envelope.exponential_counter_period =
            buf.readUInt32() & 0x0000FFFFU;
        voice[i].envelope.envelope_counter = buf.readByte();
        uint8_t tmp = buf.readByte();
        if (tmp == 1)
          voice[i].envelope.state = EnvelopeGenerator::ATTACK;
        else if (tmp == 2)
          voice[i].envelope.state = EnvelopeGenerator::DECAY_SUSTAIN;
        else
          voice[i].envelope.state = EnvelopeGenerator::RELEASE;
        voice[i].envelope.hold_zero = buf.readBoolean();
        if (version >= 0x01000001)
          voice[i].envelope.envelope_pipeline = cycle_count(buf.readBoolean());
      }
      if (buf.getPosition() != buf.getDataSize())
        throw Plus4Emu::Exception("trailing garbage at end of "
                                  "SID snapshot data");
    }
    catch (...) {
      // reset SID
      try {
        this->reset();
      }
      catch (...) {
      }
      throw;
    }
  }

  void SID::registerChunkType(Plus4Emu::File& f)
  {
    ChunkType_SIDSnapshot   *p;
    p = new ChunkType_SIDSnapshot(*this);
    try {
      f.registerChunkType(p);
    }
    catch (...) {
      delete p;
      throw;
    }
  }

}       // namespace Plus4

