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

#define RESID_SID_CC

#ifdef _M_ARM
#undef _ARM_WINAPI_PARTITION_DESKTOP_SDK_AVAILABLE
#define _ARM_WINAPI_PARTITION_DESKTOP_SDK_AVAILABLE 1
#endif

#include "sid.h"
#include <cmath>
#include <cassert>



#ifdef RESID_RAW_DEBUG_OUTPUT
#include <iostream>
#include <fstream>
using namespace std;
#endif

#include <string.h>
#include <stdio.h>

#ifndef round
#define round(x) (x>=0.0?floor(x+0.5):ceil(x-0.5))
#endif

namespace reSID
{







#define FIR_CACHE_POSTI 4
struct fir_cache_posto {
  short* tabella;
  int res;
  int n;
  double beta;
  double f_cycles_per_sample;
  double filter_scale;
  int utenti;
};
static fir_cache_posto fir_cache[FIR_CACHE_POSTI];

static int fir_cerca(int res, int n, double beta, double f_cycles_per_sample, double filter_scale)
{
  for (int i = 0; i < FIR_CACHE_POSTI; i++) {
    if (fir_cache[i].tabella && fir_cache[i].res == res && fir_cache[i].n == n && fir_cache[i].beta == beta &&
        fir_cache[i].f_cycles_per_sample == f_cycles_per_sample && fir_cache[i].filter_scale == filter_scale) {
      return i;
    }
  }
  return -1;
}


static int fir_metti(short* tabella, int res, int n, double beta, double f_cycles_per_sample, double filter_scale)
{
  int i;

  for (i = 0; i < FIR_CACHE_POSTI && fir_cache[i].tabella; i++) {
  }
  if (i == FIR_CACHE_POSTI) {
    for (i = 0; i < FIR_CACHE_POSTI && fir_cache[i].utenti > 0; i++) {
    }
    if (i == FIR_CACHE_POSTI) {
      return -1;
    }
    printf("[RESID] cache piena: liberata la tabella FIR %dx%d (posto %d)\n", fir_cache[i].res, fir_cache[i].n, i);
    delete[] fir_cache[i].tabella;
  }
  fir_cache[i].tabella = tabella;
  fir_cache[i].res = res;
  fir_cache[i].n = n;
  fir_cache[i].beta = beta;
  fir_cache[i].f_cycles_per_sample = f_cycles_per_sample;
  fir_cache[i].filter_scale = filter_scale;
  fir_cache[i].utenti = 1;
  return i;
}


static void fir_lascia(int i)
{
  if (i >= 0 && i < FIR_CACHE_POSTI && fir_cache[i].utenti > 0) {
    fir_cache[i].utenti--;
  }
}

inline short clip(int input)
{
    // Saturated arithmetics to guard against 16 bit sample overflow.
    if (unlikely(input > 32767)) {
      return 32767;
    }
    if (unlikely(input < -32768)) {
      return -32768;
    }
    return (short)input;
}

inline short amplify(int input, int scaleFactor)
{
    return clip((scaleFactor * input) / 2);
}

// ----------------------------------------------------------------------------
// Constructor.
// ----------------------------------------------------------------------------
SID::SID()
{
  // Initialize pointers.
  sample = 0;
  fir = 0;
  fir_condivisa = -1;
  fir_N = 0;
  fir_RES = 0;
  fir_beta = 0;
  fir_f_cycles_per_sample = 0;
  fir_filter_scale = 0;

  sid_model = MOS6581;
  voice[0].set_sync_source(&voice[2]);
  voice[1].set_sync_source(&voice[0]);
  voice[2].set_sync_source(&voice[1]);

  set_sampling_parameters(985248, SAMPLE_FAST, 44100);

  bus_value = 0;
  bus_value_ttl = 0;
  write_pipeline = 0;

  databus_ttl = 0;

  scaleFactor = 3;

  raw_debug_output = false;
}


// ----------------------------------------------------------------------------
// Destructor.
// ----------------------------------------------------------------------------
SID::~SID()
{
  if (fir_condivisa >= 0) {
    fir_lascia(fir_condivisa);
    fir_condivisa = -1;
    fir = 0;
  }
  delete[] sample;
  delete[] fir;
}


// ----------------------------------------------------------------------------
// Set chip model.
// ----------------------------------------------------------------------------
void SID::set_chip_model(chip_model model)
{
  sid_model = model;

  /*
    results from real C64 (testprogs/SID/bitfade/delayfrq0.prg):

    (new SID) (250469/8580R5) (250469/8580R5)
    delayfrq0    ~7a000        ~108000

    (old SID) (250407/6581)
    delayfrq0    ~01d00

   */
  databus_ttl = sid_model == MOS8580 ? 0xa2000 : 0x1d00;

  scaleFactor = sid_model == MOS8580 ? 5 : 3;

  for (int i = 0; i < 3; i++) {
    voice[i].set_chip_model(model);
  }

  filter.set_chip_model(model);
}


// ----------------------------------------------------------------------------
// SID reset.
// ----------------------------------------------------------------------------
void SID::reset()
{
  for (int i = 0; i < 3; i++) {
    voice[i].reset();
  }
  filter.reset();
  extfilt.reset();

  bus_value = 0;
  bus_value_ttl = 0;
}


// ----------------------------------------------------------------------------
// Write 16-bit sample to audio input.
// Note that to mix in an external audio signal, the signal should be
// resampled to 1MHz first to avoid sampling noise.
// ----------------------------------------------------------------------------
void SID::input(short sample)
{
  // The input can be used to simulate the MOS8580 "digi boost" hardware hack.
  filter.input(sample);
}


// ----------------------------------------------------------------------------
// Read registers.
//
// Reading a write only register returns the last byte written to any SID
// register. The individual bits in this value start to fade down towards
// zero after a few cycles. All bits reach zero within approximately
// $2000 - $4000 cycles.
// It has been claimed that this fading happens in an orderly fashion, however
// sampling of write only registers reveals that this is not the case.
// NB! This is not correctly modeled.
// The actual use of write only registers has largely been made in the belief
// that all SID registers are readable. To support this belief the read
// would have to be done immediately after a write to the same register
// (remember that an intermediate write to another register would yield that
// value instead). With this in mind we return the last value written to
// any SID register for $4000 cycles without modeling the bit fading.
// ----------------------------------------------------------------------------
reg8 SID::read(reg8 offset)
{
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


// ----------------------------------------------------------------------------
// Write registers.
// Writes are one cycle delayed on the MOS8580. This is only modeled for
// single cycle clocking.
// ----------------------------------------------------------------------------
void SID::write(reg8 offset, reg8 value)
{
  write_address = offset;
  bus_value = value;
  bus_value_ttl = databus_ttl;

  if (unlikely(sampling == SAMPLE_FAST) && (sid_model == MOS8580)) {
    // Fake one cycle pipeline delay on the MOS8580
    // when using non cycle accurate emulation.
    // This will make the SID detection method work.
    write_pipeline = 1;
  }
  else {
    write();
  }
}


// ----------------------------------------------------------------------------
// Write registers.
// ----------------------------------------------------------------------------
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


// ----------------------------------------------------------------------------
// Constructor.
// ----------------------------------------------------------------------------
SID::State::State()
{
  int i;

  for (i = 0; i < 0x20; i++) {
    sid_register[i] = 0;
  }

  bus_value = 0;
  bus_value_ttl = 0;
  write_pipeline = 0;
  write_address = 0;
  voice_mask = 0xff;

  for (i = 0; i < 3; i++) {
    accumulator[i] = 0;
    shift_register[i] = 0x7fffff;
    shift_register_reset[i] = 0;
    shift_pipeline[i] = 0;
    pulse_output[i] = 0;
    floating_output_ttl[i] = 0;

    rate_counter[i] = 0;
    rate_counter_period[i] = 9;
    exponential_counter[i] = 0;
    exponential_counter_period[i] = 1;
    envelope_counter[i] = 0;
    envelope_state[i] = EnvelopeGenerator::RELEASE;
    hold_zero[i] = true;
    envelope_pipeline[i] = 0;
  }
}


// ----------------------------------------------------------------------------
// Read state.
// ----------------------------------------------------------------------------
SID::State SID::read_state()
{
  State state;
  int i, j;

  for (i = 0, j = 0; i < 3; i++, j += 7) {
    WaveformGenerator& wave = voice[i].wave;
    EnvelopeGenerator& envelope = voice[i].envelope;
    state.sid_register[j + 0] = wave.freq & 0xff;
    state.sid_register[j + 1] = wave.freq >> 8;
    state.sid_register[j + 2] = wave.pw & 0xff;
    state.sid_register[j + 3] = wave.pw >> 8;
    state.sid_register[j + 4] =
      (wave.waveform << 4)
      | (wave.test ? 0x08 : 0)
      | (wave.ring_mod ? 0x04 : 0)
      | (wave.sync ? 0x02 : 0)
      | (envelope.gate ? 0x01 : 0);
    state.sid_register[j + 5] = (envelope.attack << 4) | envelope.decay;
    state.sid_register[j + 6] = (envelope.sustain << 4) | envelope.release;
  }

  state.sid_register[j++] = filter.fc & 0x007;
  state.sid_register[j++] = filter.fc >> 3;
  state.sid_register[j++] = (filter.res << 4) | filter.filt;
  state.sid_register[j++] = filter.mode | filter.vol;

  // These registers are superfluous, but are included for completeness.
  for (; j < 0x1d; j++) {
    state.sid_register[j] = read(j);
  }
  for (; j < 0x20; j++) {
    state.sid_register[j] = 0;
  }

  state.bus_value = bus_value;
  state.bus_value_ttl = bus_value_ttl;
  state.write_pipeline = write_pipeline;
  state.write_address = write_address;
  state.voice_mask = filter.voice_mask;

  for (i = 0; i < 3; i++) {
    state.accumulator[i] = voice[i].wave.accumulator;
    state.shift_register[i] = voice[i].wave.shift_register;
    state.shift_register_reset[i] = voice[i].wave.shift_register_reset;
    state.shift_pipeline[i] = voice[i].wave.shift_pipeline;
    state.pulse_output[i] = voice[i].wave.pulse_output;
    state.floating_output_ttl[i] = voice[i].wave.floating_output_ttl;

    state.rate_counter[i] = voice[i].envelope.rate_counter;
    state.rate_counter_period[i] = voice[i].envelope.rate_period;
    state.exponential_counter[i] = voice[i].envelope.exponential_counter;
    state.exponential_counter_period[i] = voice[i].envelope.exponential_counter_period;
    state.envelope_counter[i] = voice[i].envelope.envelope_counter;
    state.envelope_state[i] = voice[i].envelope.state;
    state.hold_zero[i] = voice[i].envelope.hold_zero;
    state.envelope_pipeline[i] = voice[i].envelope.envelope_pipeline;
  }

  return state;
}


// ----------------------------------------------------------------------------
// Write state.
// ----------------------------------------------------------------------------
void SID::write_state(const State& state)
{
  int i;
  sampling_method tmp;

  /* HACK: remember sampling mode and set it to resampling incase it was fast,
           else the write() call will not work correctly */
  tmp = sampling;
  if (unlikely(sampling == SAMPLE_FAST) && (sid_model == MOS8580)) {
    sampling = SAMPLE_RESAMPLE;
  }
  for (i = 0; i <= 0x18; i++) {
    write(i, state.sid_register[i]);
  }
  sampling = tmp;   /* restore original mode */

  bus_value = state.bus_value;
  bus_value_ttl = state.bus_value_ttl;
  write_pipeline = state.write_pipeline;
  write_address = state.write_address;
  filter.set_voice_mask(state.voice_mask);

  for (i = 0; i < 3; i++) {
    voice[i].wave.accumulator = state.accumulator[i];
    voice[i].wave.shift_register = state.shift_register[i];
    voice[i].wave.shift_register_reset = state.shift_register_reset[i];
    voice[i].wave.shift_pipeline = state.shift_pipeline[i];
    voice[i].wave.pulse_output = state.pulse_output[i];
    voice[i].wave.floating_output_ttl = state.floating_output_ttl[i];

    voice[i].envelope.rate_counter = state.rate_counter[i];
    voice[i].envelope.rate_period = state.rate_counter_period[i];
    voice[i].envelope.exponential_counter = state.exponential_counter[i];
    voice[i].envelope.exponential_counter_period = state.exponential_counter_period[i];
    voice[i].envelope.envelope_counter = state.envelope_counter[i];
    voice[i].envelope.state = state.envelope_state[i];
    voice[i].envelope.hold_zero = state.hold_zero[i];
    voice[i].envelope.envelope_pipeline = state.envelope_pipeline[i];
  }
}


// ----------------------------------------------------------------------------
// Mask for voices routed into the filter / audio output stage.
// Used to physically connect/disconnect EXT IN, and for test purposed
// (voice muting).
// ----------------------------------------------------------------------------
void SID::set_voice_mask(reg4 mask)
{
  filter.set_voice_mask(mask);
}


// ----------------------------------------------------------------------------
// Enable filter.
// ----------------------------------------------------------------------------
void SID::enable_filter(bool enable)
{
  filter.enable_filter(enable);
}


// ----------------------------------------------------------------------------
// Adjust the DAC bias parameter of the filter.
// This gives user variable control of the exact CF -> center frequency
// mapping used by the filter.
// The setting is currently only effective for 6581.
// ----------------------------------------------------------------------------
void SID::adjust_filter_bias(double dac_bias) {
  filter.adjust_filter_bias(dac_bias);
}


// ----------------------------------------------------------------------------
// Enable external filter.
// ----------------------------------------------------------------------------
void SID::enable_external_filter(bool enable)
{
  extfilt.enable_filter(enable);
}

// ----------------------------------------------------------------------------
// write raw output to a file
// ----------------------------------------------------------------------------
#ifdef RESID_RAW_DEBUG_OUTPUT
void SID::debugoutput(void)
{
    static int recording = -1;
    static ofstream myFile;
    static int lastn;
    int n = filter.output();
    if (recording == -1) {
        /* the first call opens the file */
        recording = 0;
        myFile.open ("resid.raw", ios::out | ios::binary);
        lastn = n;
        std::cout << "reSID: waiting for output to change..." << std::endl;
    } else if ((recording == 0) && (lastn != n)) {
        /* start recording when the reSID output changes */
        recording = 1;
        std::cout << "reSID: starting recording..." << std::endl;
    }
    /* write 16bit little endian signed data */
    if (recording) {
        myFile.put(n & 0xff);
        myFile.put((n >> 8) & 0xff);
    }
}
#else
void SID::debugoutput(void)
{
}
#endif

// ----------------------------------------------------------------------------
// Enable raw debug output
// ----------------------------------------------------------------------------
void SID::enable_raw_debug_output(bool enable)
{
    raw_debug_output = enable;
#ifdef RESID_RAW_DEBUG_OUTPUT
    if (enable) {
        std::cout << "reSID: raw output enabled." << std::endl;
    }
#endif
}

// ----------------------------------------------------------------------------
// I0() computes the 0th order modified Bessel function of the first kind.
// This function is originally from resample-1.5/filterkit.c by J. O. Smith.
// ----------------------------------------------------------------------------
double SID::I0(double x)
{
  // Max error acceptable in I0.
  const double I0e = 1e-6;

  double sum, u, halfx, temp;
  int n;

  sum = u = n = 1;
  halfx = x/2.0;

  do {
    temp = halfx/n++;
    u *= temp*temp;
    sum += u;
  } while (u >= I0e*sum);

  return sum;
}


// ----------------------------------------------------------------------------
// Setting of SID sampling parameters.
//
// Use a clock freqency of 985248Hz for PAL C64, 1022730Hz for NTSC C64.
// The default end of passband frequency is pass_freq = 0.9*sample_freq/2
// for sample frequencies up to ~ 44.1kHz, and 20kHz for higher sample
// frequencies.
//
// For resampling, the ratio between the clock frequency and the sample
// frequency is limited as follows:
//   125*clock_freq/sample_freq < 16384
// E.g. provided a clock frequency of ~ 1MHz, the sample frequency can not
// be set lower than ~ 8kHz. A lower sample frequency would make the
// resampling code overfill its 16k sample ring buffer.
//
// The end of passband frequency is also limited:
//   pass_freq <= 0.9*sample_freq/2

// E.g. for a 44.1kHz sampling rate the end of passband frequency is limited
// to slightly below 20kHz. This constraint ensures that the FIR table is
// not overfilled.
// ----------------------------------------------------------------------------
bool SID::set_sampling_parameters(double clock_freq, sampling_method method,
                        double sample_freq, double pass_freq, double filter_scale)
{
  // Check resampling constraints.
  if (method == SAMPLE_RESAMPLE || method == SAMPLE_RESAMPLE_FASTMEM)
  {
    // Check whether the sample ring buffer would overfill.
    if (static_cast<int>(static_cast<double>(FIR_N)*clock_freq/sample_freq) >= RINGSIZE) {
      return false;
    }

    // The default passband limit is 0.9*sample_freq/2 for sample
    // frequencies below ~ 44.1kHz, and 20kHz for higher sample frequencies.
    if (pass_freq < 0) {
      pass_freq = 20000;
      if (2*pass_freq/sample_freq >= 0.9) {
        pass_freq = 0.9*sample_freq/2;
      }
    }
    // Check whether the FIR table would overfill.
    else if (pass_freq > 0.9*sample_freq/2) {
      return false;
    }

    // The filter scaling is only included to avoid clipping, so keep
    // it sane.
    if (filter_scale < 0.9 || filter_scale > 1.0) {
      return false;
    }
  }

  clock_frequency = clock_freq;
  sampling = method;

  cycles_per_sample =
    cycle_count(clock_freq/sample_freq*(1 << FIXP_SHIFT) + 0.5);

  sample_offset = 0;
  sample_prev = 0;
  sample_now = 0;

  // FIR initialization is only necessary for resampling.
  if (method != SAMPLE_RESAMPLE && method != SAMPLE_RESAMPLE_FASTMEM)
  {
    if (fir_condivisa >= 0) {
      fir_lascia(fir_condivisa);
      fir_condivisa = -1;
      fir = 0;
    }
    delete[] sample;
    delete[] fir;
    sample = 0;
    fir = 0;
    return true;
  }

  // Allocate sample buffer.
  if (!sample) {
    sample = new short[RINGSIZE*2];
  }
  // Clear sample buffer.
  for (int j = 0; j < RINGSIZE*2; j++) {
    sample[j] = 0;
  }
  sample_index = 0;

  const double pi = 3.1415926535897932385;

  // 16 bits -> -96dB stopband attenuation.
  const double A = -20*log10(1.0/(1 << 16));
  // A fraction of the bandwidth is allocated to the transition band,
  double dw = (1 - 2*pass_freq/sample_freq)*pi*2;
  // The cutoff frequency is midway through the transition band (nyquist)
  double wc = pi;

  // For calculation of beta and N see the reference for the kaiserord
  // function in the MATLAB Signal Processing Toolbox:
  // http://www.mathworks.com/access/helpdesk/help/toolbox/signal/kaiserord.html
  const double beta = 0.1102*(A - 8.7);
  const double I0beta = I0(beta);

  // The filter order will maximally be 124 with the current constraints.
  // N >= (96.33 - 7.95)/(2.285*0.1*pi) -> N >= 123
  // The filter order is equal to the number of zero crossings, i.e.
  // it should be an even number (sinc is symmetric about x = 0).
  int N = int((A - 7.95)/(2.285*dw) + 0.5);
  N += N & 1;

  double f_samples_per_cycle = sample_freq/clock_freq;
  double f_cycles_per_sample = clock_freq/sample_freq;

  // The filter length is equal to the filter order + 1.
  // The filter length must be an odd number (sinc is symmetric about x = 0).
  int fir_N_new = int(N*f_cycles_per_sample) + 1;
  fir_N_new |= 1;

  // Check whether the sample ring buffer would overflow.
  assert(fir_N_new < RINGSIZE);

  // We clamp the filter table resolution to 2^n, making the fixed point
  // sample_offset a whole multiple of the filter table resolution.
  int res = method == SAMPLE_RESAMPLE ?
    FIR_RES : FIR_RES_FASTMEM;
  int n = (int)ceil(log(res/f_cycles_per_sample)/log(2.0f));
  int fir_RES_new = 1 << n;

  /* Determine if we need to recalculate table, or whether we can reuse earlier cached copy.
   * This pays off on slow hardware such as current Android devices.
   */
  if (fir && fir_RES_new == fir_RES && fir_N_new == fir_N && beta == fir_beta && f_cycles_per_sample == fir_f_cycles_per_sample && fir_filter_scale == filter_scale) {
      return true;
  }
  fir_RES = fir_RES_new;
  fir_N = fir_N_new;
  fir_beta = beta;
  fir_f_cycles_per_sample = f_cycles_per_sample;
  fir_filter_scale = filter_scale;



  if (fir_condivisa >= 0) {
    fir_lascia(fir_condivisa);
    fir_condivisa = -1;
    fir = 0;
  }
  {
    int c = fir_cerca(fir_RES, fir_N, fir_beta, fir_f_cycles_per_sample, fir_filter_scale);
    if (c >= 0) {
      delete[] fir;
      fir = fir_cache[c].tabella;
      fir_cache[c].utenti++;
      fir_condivisa = c;
      printf("[RESID] tabella FIR %dx%d dalla cache (posto %d, %d SID)\n", fir_RES, fir_N, c, fir_cache[c].utenti);
      veloce_bordi();
      return true;
    }
  }

  // Allocate memory for FIR tables.
  delete[] fir;
  fir = new short[fir_N*fir_RES];

  // Calculate fir_RES FIR tables for linear interpolation.
  for (int i = 0; i < fir_RES; i++) {
    int fir_offset = i*fir_N + fir_N/2;
    double j_offset = double(i)/fir_RES;
    // Calculate FIR table. This is the sinc function, weighted by the
    // Kaiser window.
    for (int j = -fir_N/2; j <= fir_N/2; j++) {
      double jx = j - j_offset;
      double wt = wc*jx/f_cycles_per_sample;
      double temp = jx/(fir_N/2);
      double Kaiser = fabs(temp) <= 1 ? I0(beta*sqrt(1 - temp*temp))/I0beta : 0;
      double sincwt = fabs(wt) >= 1e-6 ? sin(wt)/wt : 1;
      double val = (1 << FIR_SHIFT)*filter_scale*f_samples_per_cycle*wc/pi*sincwt*Kaiser;
      fir[fir_offset + j] = (short)round(val);
    }
  }


  fir_condivisa = fir_metti(fir, fir_RES, fir_N, fir_beta, fir_f_cycles_per_sample, fir_filter_scale);
  printf("[RESID] tabella FIR %dx%d calcolata%s\n", fir_RES, fir_N,
         fir_condivisa >= 0 ? " e messa nella cache" : " (cache piena: resta di questo SID)");
  veloce_bordi();

  return true;
}


// ----------------------------------------------------------------------------
// Adjustment of SID sampling frequency.
//
// In some applications, e.g. a C64 emulator, it can be desirable to
// synchronize sound with a timer source. This is supported by adjustment of
// the SID sampling frequency.
//
// NB! Adjustment of the sampling frequency may lead to noticeable shifts in
// frequency, and should only be used for interactive applications. Note also
// that any adjustment of the sampling frequency will change the
// characteristics of the resampling filter, since the filter is not rebuilt.
// ----------------------------------------------------------------------------
void SID::adjust_sampling_frequency(double sample_freq)
{
  cycles_per_sample =
    cycle_count(clock_frequency/sample_freq*(1 << FIXP_SHIFT) + 0.5);
}


// ----------------------------------------------------------------------------
// SID clocking - delta_t cycles.
// ----------------------------------------------------------------------------
void SID::clock(cycle_count delta_t)
{
  int i;

  // Pipelined writes on the MOS8580.
  if (unlikely(write_pipeline) && likely(delta_t > 0)) {
    // Step one cycle by a recursive call to ourselves.
    write_pipeline = 0;
    clock(1);
    write();
    delta_t -= 1;
  }

  if (unlikely(delta_t <= 0)) {
    return;
  }

  // Age bus value.
  bus_value_ttl -= delta_t;
  if (unlikely(bus_value_ttl <= 0)) {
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
      if (likely(!(wave.sync_dest->sync && wave.freq))) {
        continue;
      }

      reg16 freq = wave.freq;
      reg24 accumulator = wave.accumulator;

      // Clock on MSB off if MSB is on, clock on MSB on if MSB is off.
      reg24 delta_accumulator =
        (accumulator & 0x800000 ? 0x1000000 : 0x800000) - accumulator;

      cycle_count delta_t_next = delta_accumulator/freq;
      if (likely(delta_accumulator%freq)) {
        ++delta_t_next;
      }

      if (unlikely(delta_t_next < delta_t_min)) {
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
  filter.clock(delta_t, voice[0].output(), voice[1].output(), voice[2].output());

  // Clock external filter.
  extfilt.clock(delta_t, filter.output());
}


// ----------------------------------------------------------------------------
// SID clocking with audio sampling.
// Fixed point arithmetics are used.
//
// The example below shows how to clock the SID a specified amount of cycles
// while producing audio output:
//
// while (delta_t) {
//   bufindex += sid.clock(delta_t, buf + bufindex, buflength - bufindex);
//   write(dsp, buf, bufindex*2);
//   bufindex = 0;
// }
//
// ----------------------------------------------------------------------------
int SID::clock(cycle_count& delta_t, short* buf, int n, int interleave)
{
  switch (sampling) {
  default:
  case SAMPLE_FAST:
    return clock_fast(delta_t, buf, n, interleave);
  case SAMPLE_INTERPOLATE:
    return clock_veloce(delta_t, buf, n, interleave);
  case SAMPLE_RESAMPLE:
    return clock_veloce(delta_t, buf, n, interleave);
  case SAMPLE_RESAMPLE_FASTMEM:
    return clock_veloce(delta_t, buf, n, interleave);
  }
}


// ----------------------------------------------------------------------------
// SID clocking with audio sampling - delta clocking picking nearest sample.
// ----------------------------------------------------------------------------
int SID::clock_fast(cycle_count& delta_t, short* buf, int n, int interleave)
{
  int s;

  for (s = 0; s < n; s++) {
    cycle_count next_sample_offset = sample_offset + cycles_per_sample + (1 << (FIXP_SHIFT - 1));
    cycle_count delta_t_sample = next_sample_offset >> FIXP_SHIFT;

    if (delta_t_sample > delta_t) {
      delta_t_sample = delta_t;
    }

    clock(delta_t_sample);

    if ((delta_t -= delta_t_sample) == 0) {
      sample_offset -= delta_t_sample << FIXP_SHIFT;
      break;
    }

    sample_offset = (next_sample_offset & FIXP_MASK) - (1 << (FIXP_SHIFT - 1));
    buf[s*interleave] = amplify(output(), scaleFactor);
  }

  return s;
}


// ----------------------------------------------------------------------------
// SID clocking with audio sampling - cycle based with linear sample
// interpolation.
//
// Here the chip is clocked every cycle. This yields higher quality
// sound since the samples are linearly interpolated, and since the
// external filter attenuates frequencies above 16kHz, thus reducing
// sampling noise.
// ----------------------------------------------------------------------------
int SID::clock_interpolate(cycle_count& delta_t, short* buf, int n, int interleave)
{
  int s;

  for (s = 0; s < n; s++) {
    cycle_count next_sample_offset = sample_offset + cycles_per_sample;
    cycle_count delta_t_sample = next_sample_offset >> FIXP_SHIFT;

    if (delta_t_sample > delta_t) {
      delta_t_sample = delta_t;
    }

    for (int i = delta_t_sample; i > 0; i--) {
      clock();
      if (unlikely(i <= 2)) {
        sample_prev = sample_now;
        sample_now = clip(output());
      }
    }

    if ((delta_t -= delta_t_sample) == 0) {
      sample_offset -= delta_t_sample << FIXP_SHIFT;
      break;
    }

    sample_offset = next_sample_offset & FIXP_MASK;

    buf[s*interleave] = amplify(
      sample_prev + (sample_offset*(sample_now - sample_prev) >> FIXP_SHIFT),
      scaleFactor
    );
  }

  return s;
}


// ----------------------------------------------------------------------------
// SID clocking with audio sampling - cycle based with audio resampling.
//
// This is the theoretically correct (and computationally intensive) audio
// sample generation. The samples are generated by resampling to the specified
// sampling frequency. The work rate is inversely proportional to the
// percentage of the bandwidth allocated to the filter transition band.
//
// This implementation is based on the paper "A Flexible Sampling-Rate
// Conversion Method", by J. O. Smith and P. Gosset, or rather on the
// expanded tutorial on the "Digital Audio Resampling Home Page":
// http://www-ccrma.stanford.edu/~jos/resample/
//
// By building shifted FIR tables with samples according to the
// sampling frequency, the implementation below dramatically reduces the
// computational effort in the filter convolutions, without any loss
// of accuracy. The filter convolutions are also vectorizable on
// current hardware.
//
// Further possible optimizations are:
// * An equiripple filter design could yield a lower filter order, see
//   http://www.mwrf.com/Articles/ArticleID/7229/7229.html
// * The Convolution Theorem could be used to bring the complexity of
//   convolution down from O(n*n) to O(n*log(n)) using the Fast Fourier
//   Transform, see http://en.wikipedia.org/wiki/Convolution_theorem
// * Simply resampling in two steps can also yield computational
//   savings, since the transition band will be wider in the first step
//   and the required filter order is thus lower in this step.
//   Laurent Ganier has found the optimal intermediate sampling frequency
//   to be (via derivation of sum of two steps):
//     2 * pass_freq + sqrt [ 2 * pass_freq * orig_sample_freq
//       * (dest_sample_freq - 2 * pass_freq) / dest_sample_freq ]
//
// NB! the result of right shifting negative numbers is really
// implementation dependent in the C++ standard.
// ----------------------------------------------------------------------------
int SID::clock_resample(cycle_count& delta_t, short* buf, int n, int interleave)
{
  int s;

  for (s = 0; s < n; s++) {
    cycle_count next_sample_offset = sample_offset + cycles_per_sample;
    cycle_count delta_t_sample = next_sample_offset >> FIXP_SHIFT;

    if (delta_t_sample > delta_t) {
      delta_t_sample = delta_t;
    }

    for (int i = 0; i < delta_t_sample; i++) {
      clock();
      sample[sample_index] = sample[sample_index + RINGSIZE] = clip(output());
      ++sample_index &= RINGMASK;
    }

    if ((delta_t -= delta_t_sample) == 0) {
      sample_offset -= delta_t_sample << FIXP_SHIFT;
      break;
    }

    sample_offset = next_sample_offset & FIXP_MASK;

    int fir_offset = sample_offset*fir_RES >> FIXP_SHIFT;
    int fir_offset_rmd = sample_offset*fir_RES & FIXP_MASK;
    short* fir_start = fir + fir_offset*fir_N;
    short* sample_start = sample + sample_index - fir_N - 1 + RINGSIZE;

    // Convolution with filter impulse response.
    int v1 = 0;
    for (int j = 0; j < fir_N; j++) {
      v1 += sample_start[j]*fir_start[j];
    }

    // Use next FIR table, wrap around to first FIR table using
    // next sample.
    if (unlikely(++fir_offset == fir_RES)) {
      fir_offset = 0;
      ++sample_start;
    }
    fir_start = fir + fir_offset*fir_N;

    // Convolution with filter impulse response.
    int v2 = 0;
    for (int k = 0; k < fir_N; k++) {
      v2 += sample_start[k]*fir_start[k];
    }

    // Linear interpolation.
    // fir_offset_rmd is equal for all samples, it can thus be factorized out:
    // sum(v1 + rmd*(v2 - v1)) = sum(v1) + rmd*(sum(v2) - sum(v1))
    int v = v1 + int((unsigned(fir_offset_rmd)*unsigned(v2 - v1)) >> FIXP_SHIFT);

    v >>= FIR_SHIFT;

    buf[s*interleave] = amplify(v, scaleFactor);
  }

  return s;
}


// ----------------------------------------------------------------------------
// SID clocking with audio sampling - cycle based with audio resampling.
// ----------------------------------------------------------------------------
int SID::clock_resample_fastmem(cycle_count& delta_t, short* buf, int n, int interleave)
{
  int s;

  for (s = 0; s < n; s++) {
    cycle_count next_sample_offset = sample_offset + cycles_per_sample;
    cycle_count delta_t_sample = next_sample_offset >> FIXP_SHIFT;

    if (delta_t_sample > delta_t) {
      delta_t_sample = delta_t;
    }

    for (int i = 0; i < delta_t_sample; i++) {
      clock();
      sample[sample_index] = sample[sample_index + RINGSIZE] = clip(output());
      ++sample_index &= RINGMASK;
    }

    if ((delta_t -= delta_t_sample) == 0) {
      sample_offset -= delta_t_sample << FIXP_SHIFT;
      break;
    }

    sample_offset = next_sample_offset & FIXP_MASK;

    int fir_offset = sample_offset*fir_RES >> FIXP_SHIFT;
    short* fir_start = fir + fir_offset*fir_N;
    short* sample_start = sample + sample_index - fir_N + RINGSIZE;

    // Convolution with filter impulse response.
    int v = 0;
    for (int j = 0; j < fir_N; j++) {
      v += sample_start[j]*fir_start[j];
    }

    v >>= FIR_SHIFT;

    buf[s*interleave] = amplify(v, scaleFactor);
  }

  return s;
}

} // namespace reSID







#if defined(__aarch64__)
#include <arm_neon.h>
#elif defined(__SSE2__)
#include <emmintrin.h>
#endif
#include <string.h>

namespace reSID
{




int SID::veloce_inviluppo(EnvelopeGenerator& g, int n, tratto_t* t)
{
  int k = 0, i = 0;
  reg8 v = g.envelope_counter;

  while (i < n) {
    if (unlikely((g.state_pipeline | g.envelope_pipeline | g.exponential_pipeline | int(g.reset_rate_counter)) != 0)) {
      g.clock();
      if (k == 0 || g.envelope_counter != v) {
        v = g.envelope_counter;
        t[k].da = i;
        t[k++].val = v;
      }
      i++;
      continue;
    }
    if (k == 0) {
      t[0].da = 0;
      t[0].val = v;
      k = 1;
    }

    int d = int(g.rate_period) - int(g.rate_counter);
    if (d < 0) {
      d += 0x7fff;
    }
    const int m = d < n - i ? d : n - i;
    int c = int(g.rate_counter) + m;
    if (c > 0x7fff) {
      c -= 0x7fff;
    }
    g.rate_counter = c;
    g.env3 = g.envelope_counter;
    i += m;
    if (m == d && i < n) {
      g.reset_rate_counter = true;
      i++;
    }
  }
  return k;
}




void SID::veloce_rumore(WaveformGenerator& g, int n, onda_t* o)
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
        o->t[o->tratti].da = (c); \
        o->t[o->tratti++].val = g.noise_output; \
      } \
    } \
  }
  if (g.shift_pipeline == 2) {
    g.shift_pipeline = 1;
    if (n > 1) {
      PASSO_RUMORE(1)
    }
  }
  else if (g.shift_pipeline == 1) {
    PASSO_RUMORE(0)
  }
  if (f) {
    reg24 d = (0x80000 - g.accumulator) & 0xfffff;
    if (!d) {
      d = 0x100000;
    }
    for (reg24 m = (d + f - 1)/f; m <= reg24(n); m = (d + f - 1)/f) {
      const int c = int(m) - 1;
      g.shift_pipeline = c + 1 < n ? 1 : 2;
      if (c + 2 < n) {
        PASSO_RUMORE(c + 2)
      }
      d += 0x100000;
    }
  }
#undef PASSO_RUMORE
}

template<bool ANELLO, bool IMPULSO>
static void veloce_campioni(const unsigned short* wave, reg24 a, reg24 f, reg24 altra, reg24 altra_passo, reg24 anello, reg24 larga, reg24 p, int n, unsigned short* w)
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
    w[i] = v;
  }
}


void SID::veloce_onda(WaveformGenerator& g, reg24 altra, reg24 altra_passo, int n, onda_t& o, bool serve)
{
  const reg24 f = g.test ? 0 : g.freq;
  const reg24 a0 = g.accumulator;
  const reg24 larga = g.pw << 12;
  const reg24 p0 = g.test ? 0xfff : g.pulse_output;
  const reg24 ultimo = (a0 + n*f) & 0xffffff;
  const reg24 penultimo = (ultimo - f) & 0xffffff;
  const reg24 pn = (g.test || n == 1) ? p0 : (penultimo >= larga ? 0xfff : 0);

  o.tratti = 1;
  o.t[0].da = 0;
  if (!g.waveform) {
    o.t[0].val = g.waveform_output;
    if (g.floating_output_ttl) {
      g.floating_output_ttl -= n;
    }
  }
  else if (serve && g.waveform == 4) {

    int i = 1;
    reg24 a = (a0 + f) & 0xffffff;

    o.t[0].val = p0;
    if (!g.test) {
      while (i < n) {
        const reg24 l = a >= larga ? 0xfff : 0;
        if (l != o.t[o.tratti - 1].val) {
          o.t[o.tratti].da = i;
          o.t[o.tratti++].val = l;
        }
        if (!f || !larga) {
          break;
        }
        const reg24 k = ((l ? 0x1000000 : larga) - a + f - 1)/f;
        if (k >= reg24(n - i)) {
          break;
        }
        i += k;
        a = (a + k*f) & 0xffffff;
      }
    }
  }
  else if (serve && g.waveform < 8 && !g.test && (f || g.ring_msb_mask)) {
    o.tratti = 0;
    if (g.ring_msb_mask) {
      if (g.waveform & 4) {
        veloce_campioni<true, true>(g.wave, a0, f, altra, altra_passo, g.ring_msb_mask, larga, p0, n, o.w);
      }
      else {
        veloce_campioni<true, false>(g.wave, a0, f, altra, altra_passo, g.ring_msb_mask, larga, p0, n, o.w);
      }
    }
    else if (g.waveform & 4) {
      veloce_campioni<false, true>(g.wave, a0, f, altra, altra_passo, 0, larga, p0, n, o.w);
    }
    else {
      veloce_campioni<false, false>(g.wave, a0, f, altra, altra_passo, 0, larga, p0, n, o.w);
    }
  }
  else if (g.waveform < 8 && !g.test && !f) {

    const reg24 x = g.wave[a0 >> 12] & (g.no_pulse | p0), y = g.wave[a0 >> 12] & (g.no_pulse | (a0 >= larga ? 0xfff : 0));
    o.t[0].val = x;
    if (x != y && n > 1) {
      o.t[1].da = 1;
      o.t[1].val = y;
      o.tratti = 2;
    }
  }

  if (g.test) {
    if (g.shift_register_reset) {
      g.shift_register_reset -= n;
    }
  }
  else {
    veloce_rumore(g, n, g.waveform == 8 ? &o : 0);
  }

  if (g.waveform) {

    const reg24 altra_n = altra + n*altra_passo;
    const reg24 w1 = g.wave[(ultimo ^ (~altra_n & g.ring_msb_mask)) >> 12];
    g.waveform_output = w1 & (g.no_pulse | pn) & g.no_noise_or_noise_output;
    if (g.test) {
      o.t[0].val = g.waveform_output;
    }
    if ((g.waveform & 3) && g.sid_model == MOS8580) {
      const reg24 w0 = n > 1 ? reg24(g.wave[(penultimo ^ (~(altra_n - altra_passo) & g.ring_msb_mask)) >> 12]) : reg24(g.tri_saw_pipeline);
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
void SID::veloce_filtro(int n, const int* in, int in0, const int* mx, int mx0, short* fuori)
{
  Filter& g = filter;
  Filter::model_filter_t& f = Filter::model_filter[g.sid_model];
  int Vhp = g.Vhp, Vbp = g.Vbp, Vlp = g.Vlp, x1 = g.Vlp_x, c1 = g.Vlp_vc, x2 = g.Vbp_x, c2 = g.Vbp_vc;
  const unsigned short* const summer = f.summer;
  const unsigned short* const resonance = f.resonance[g.res];
  const unsigned short* const gain = f.gain[g.vol];
  const unsigned short* const rev = f.opamp_rev + (1 << 15);
  const int ml = g.mix & 0x10 ? -1 : 0, mb = g.mix & 0x20 ? -1 : 0, mh = g.mix & 0x40 ? -1 : 0;
  const bool passa = (g.mix & 0x70) != 0;
  const int fg = passa ? f.filterGain : 0, dc = passa ? 32767*((1 << 12) - f.filterGain) : 0;
  const unsigned short* const mixer = f.mixer;
  int eVlp = extfilt.Vlp, eVhp = extfilt.Vhp;
  const int wlp = extfilt.w0lp_1_s7, whp = extfilt.w0hp_1_s17;
  const bool esterno = extfilt.enabled;
  const int kVddt = f.kVddt, vw2 = g.Vddt_Vw_2, snake = Filter::n_snake, nVgt = g.nVgt, dac = g.n_dac;
  const unsigned short* const kvg = Filter::vcr_kVg;
  const unsigned short* const ids = Filter::vcr_n_Ids_term + (1 << 15);

#define INTEGRA(vi, vx, vc, vo) \
  { \
    if (MOS6581_) { \
      const unsigned int Vgst = kVddt - vx, Vgdt = kVddt - vi, Vgdt_2 = Vgdt*Vgdt; \
      const int kVg = kvg[(vw2 + (Vgdt_2 >> 1)) >> 16]; \
      vc -= snake*(int(Vgst*Vgst - Vgdt_2) >> 15) + int(unsigned(ids[kVg - vx] - ids[kVg - vi]) << 15); \
    } \
    else { \
      const unsigned int Vgst = nVgt - vx, Vgdt = vi < nVgt ? nVgt - vi : 0; \
      vc -= (dac*(int(Vgst*Vgst - Vgdt*Vgdt) >> 15)) >> 4; \
    } \
    vx = rev[vc >> 15]; \
    vo = vx + (vc >> 14); \
  }
#define FILTRO(ingresso) \
  { \
    int nuovo; \
    INTEGRA(Vbp, x1, c1, Vlp) \
    INTEGRA(Vhp, x2, c2, nuovo) \
    Vbp = nuovo; \
    Vhp = summer[(ingresso) + resonance[Vbp] + Vlp]; \
  }
#define USCITA(voci) (int(gain[mixer[(voci) + ((((Vlp & ml) + (Vbp & mb) + (Vhp & mh))*fg + dc) >> 12)]]) - (1 << 15))
#define ESTERNO(vi) \
  { \
    const int q = (vi); \
    if (esterno) { \
      const int dVlp = wlp*(q*(1 << 11) - eVlp) >> 7; \
      const int dVhp = whp*(eVlp - eVhp) >> 17; \
      eVlp += dVlp; \
      eVhp += dVhp; \
    } \
    else { \
      eVlp = q*(1 << 11); \
      eVhp = 0; \
    } \
    fuori[k] = clip((eVlp - eVhp) >> 11); \
  }

  int k = 0;
  if (!in) {


    bool fermo = false;
    while (k < n) {
      const int p1 = c1, p2 = c2, q1 = x1, q2 = x2, h = Vhp, b = Vbp, l = Vlp;
      FILTRO(in0)
      ESTERNO(USCITA(mx0 + (mx ? mx[k] : 0)))
      k++;
      if (((p1 ^ c1) | (p2 ^ c2) | (q1 ^ x1) | (q2 ^ x2) | (h ^ Vhp) | (b ^ Vbp) | (l ^ Vlp)) == 0) {
        fermo = true;
        break;
      }
      const int fino = n < k + 15 ? n : k + 15;
      for (; k < fino; k++) {
        FILTRO(in0)
        ESTERNO(USCITA(mx0 + (mx ? mx[k] : 0)))
      }
    }
    if (fermo) {
      const int v = mx0 + ((((Vlp & ml) + (Vbp & mb) + (Vhp & mh))*fg + dc) >> 12);
      if (mx) {
        for (; k < n; k++) {
          ESTERNO(int(gain[mixer[v + mx[k]]]) - (1 << 15))
        }
      }
      else {
        const int Vi = int(gain[mixer[v]]) - (1 << 15);
        for (; k < n; k++) {
          ESTERNO(Vi)
        }
      }
    }
  }
  else if (mx) {
    for (; k < n; k++) {
      FILTRO(in0 + in[k])
      ESTERNO(USCITA(mx0 + mx[k]))
    }
  }
  else {
    for (; k < n; k++) {
      FILTRO(in0 + in[k])
      ESTERNO(USCITA(mx0))
    }
  }
#undef INTEGRA
#undef FILTRO
#undef USCITA
#undef ESTERNO

  g.Vhp = Vhp;
  g.Vbp = Vbp;
  g.Vlp = Vlp;
  g.Vlp_x = x1;
  g.Vlp_vc = c1;
  g.Vbp_x = x2;
  g.Vbp_vc = c2;
  extfilt.Vlp = eVlp;
  extfilt.Vhp = eVhp;
}




int SID::veloce_quanti(int n) const
{
  if (write_pipeline || raw_debug_output) {
    return 0;
  }
  for (int v = 0; v < 3; v++) {
    const WaveformGenerator& g = voice[v].wave;
    if (g.waveform > 8 || ((g.waveform & 2) && (g.waveform & 0xd) && g.sid_model == MOS6581)) {
      return 0;
    }
    if (g.waveform < 8 && g.no_noise_or_noise_output != 0xfff) {
      return 0;
    }
    if (g.test) {
      if ((g.shift_register_reset && g.shift_register_reset <= n) || g.ring_msb_mask || (g.msb_rising && g.sync_dest->sync)) {
        return 0;
      }
    }
    else if (g.sync_dest->sync && g.freq) {

      reg24 d = (0x800000 - g.accumulator) & 0xffffff;
      if (!d) {
        d = 0x1000000;
      }
      const int m = int((d + g.freq - 1)/g.freq) - 1;
      if (m < n) {
        n = m;
      }
    }
    if (!g.waveform && g.floating_output_ttl && g.floating_output_ttl <= n) {
      return 0;
    }
  }
  return n;
}

void SID::veloce_blocco(int n, short* fuori)
{
  Filter& g = filter;
  const Filter::model_filter_t& f = Filter::model_filter[g.sid_model];
  int in[BLOCCO], mx[BLOCCO], in0 = 0, mx0 = 0;
  bool in_c = false, mx_c = false;
  reg24 acc[3], passo[3];
  onda_t o;
  tratto_t e[BLOCCO + 1];


  {
    static const int posto_sum[5] = { summer_offset<0>::value, summer_offset<1>::value, summer_offset<2>::value, summer_offset<3>::value, summer_offset<4>::value };
    static const int posto_mix[8] = { mixer_offset<0>::value, mixer_offset<1>::value, mixer_offset<2>::value, mixer_offset<3>::value, mixer_offset<4>::value,
                                      mixer_offset<5>::value, mixer_offset<6>::value, mixer_offset<7>::value };
    int s = 0, m = 0;
    for (int i = 0; i < 4; i++) {
      s += g.sum >> i & 1;
    }
    for (int i = 0; i < 7; i++) {
      m += g.mix >> i & 1;
    }
    in0 = posto_sum[s];
    mx0 = posto_mix[m];
  }
  if (g.sum & 8) {
    in0 += g.ve;
  }
  if (g.mix & 8) {
    mx0 += g.ve;
  }

  for (int v = 0; v < 3; v++) {
    acc[v] = voice[v].wave.accumulator;
    passo[v] = voice[v].wave.test ? 0 : voice[v].wave.freq;
  }
  for (int v = 0; v < 3; v++) {
    const bool filtrata = (g.sum >> v & 1) != 0;
    const bool serve = filtrata || (g.mix >> v & 1);
    const int prima = v ? v - 1 : 2;

    veloce_onda(voice[v].wave, acc[prima], passo[prima], n, o, serve);
    const int ne = veloce_inviluppo(voice[v].envelope, n, e);
    if (!serve) {
      continue;
    }

    const int* __restrict r = g.rnd.fila(v);
    const unsigned short* const onde = WaveformGenerator::model_dac[voice[v].wave.sid_model];
    const unsigned short* const livelli = EnvelopeGenerator::model_dac[voice[v].envelope.sid_model];
    const int scala = f.voice_scale_s14, zero = voice[v].wave_zero;
    int* __restrict d = filtrata ? in : mx;
    bool& c_e = filtrata ? in_c : mx_c;
    (filtrata ? in0 : mx0) += f.voice_DC;
    const bool prima_volta = !c_e;
    c_e = true;
    if (o.tratti) {
      int a = 0, b = 0, da = 0;
      while (da < n) {
        const int fino_a = a + 1 < o.tratti ? o.t[a + 1].da : n, fino_b = b + 1 < ne ? e[b + 1].da : n;
        const int fino = fino_a < fino_b ? fino_a : fino_b;
        const int x = (int(short(onde[o.t[a].val])) - zero)*int(short(livelli[e[b].val]))*scala;
        if (prima_volta) {
          for (int i = da; i < fino; i++) {
            d[i] = (x + r[i]) >> 18;
          }
        }
        else {
          for (int i = da; i < fino; i++) {
            d[i] += (x + r[i]) >> 18;
          }
        }
        da = fino;
        if (fino == fino_a) {
          a++;
        }
        if (fino == fino_b) {
          b++;
        }
      }
    }
    else {
      int y[BLOCCO];
      for (int i = 0; i < n; i++) {
        y[i] = int(short(onde[o.w[i]])) - zero;
      }
      for (int b = 0; b < ne; b++) {
        const int da = e[b].da, fino = b + 1 < ne ? e[b + 1].da : n;
        const int m = int(short(livelli[e[b].val]))*scala;
        if (prima_volta) {
          for (int i = da; i < fino; i++) {
            d[i] = (y[i]*m + r[i]) >> 18;
          }
        }
        else {
          for (int i = da; i < fino; i++) {
            d[i] += (y[i]*m + r[i]) >> 18;
          }
        }
      }
    }
  }
  g.rnd.avanti(n);

  if (g.sid_model == MOS6581) {
    veloce_filtro<true>(n, in_c ? in : 0, in0, mx_c ? mx : 0, mx0, fuori);
  }
  else {
    veloce_filtro<false>(n, in_c ? in : 0, in0, mx_c ? mx : 0, mx0, fuori);
  }

  if (bus_value_ttl > 0 && bus_value_ttl <= n) {
    bus_value = 0;
  }
  bus_value_ttl -= n;
}


void SID::veloce_cicli(int n, short* fuori)
{
  while (n > 0) {
    const int m = veloce_quanti(n);
    if (likely(m > 0)) {
      veloce_blocco(m, fuori);
      fuori += m;
      n -= m;
    }
    else {
      clock();
      *fuori++ = clip(output());
      n--;
    }
  }
}




static inline void veloce_due(const short* a, const short* b1, const short* b2, int n, int& v1, int& v2)
{
  int i = 0;
  unsigned int s1 = 0, s2 = 0;
#if defined(__aarch64__)
  int32x4_t p1 = vdupq_n_s32(0), p2 = p1, q1 = p1, q2 = p1;
  for (; i + 8 <= n; i += 8) {
    const int16x8_t x = vld1q_s16(a + i), c1 = vld1q_s16(b1 + i), c2 = vld1q_s16(b2 + i);
    p1 = vmlal_s16(p1, vget_low_s16(x), vget_low_s16(c1));
    p2 = vmlal_s16(p2, vget_low_s16(x), vget_low_s16(c2));
    q1 = vmlal_high_s16(q1, x, c1);
    q2 = vmlal_high_s16(q2, x, c2);
  }
  s1 = vaddvq_u32(vreinterpretq_u32_s32(vaddq_s32(p1, q1)));
  s2 = vaddvq_u32(vreinterpretq_u32_s32(vaddq_s32(p2, q2)));
#elif defined(__SSE2__)
  __m128i p1 = _mm_setzero_si128(), p2 = p1;
  for (; i + 8 <= n; i += 8) {
    const __m128i x = _mm_loadu_si128((const __m128i*)(a + i));
    p1 = _mm_add_epi32(p1, _mm_madd_epi16(x, _mm_loadu_si128((const __m128i*)(b1 + i))));
    p2 = _mm_add_epi32(p2, _mm_madd_epi16(x, _mm_loadu_si128((const __m128i*)(b2 + i))));
  }
  p1 = _mm_add_epi32(_mm_unpacklo_epi32(p1, p2), _mm_unpackhi_epi32(p1, p2));
  p1 = _mm_add_epi32(p1, _mm_unpackhi_epi64(p1, p1));
  s1 = _mm_cvtsi128_si32(p1);
  s2 = _mm_cvtsi128_si32(_mm_shuffle_epi32(p1, 1));
#endif
  for (; i < n; i++) {
    s1 += unsigned(a[i]*b1[i]);
    s2 += unsigned(a[i]*b2[i]);
  }
  v1 = int(s1);
  v2 = int(s2);
}

static inline int veloce_una(const short* a, const short* b, int n)
{
  int i = 0;
  unsigned int s = 0;
#if defined(__aarch64__)
  int32x4_t p = vdupq_n_s32(0), q = p, p2 = p, q2 = p;
  for (; i + 16 <= n; i += 16) {
    const int16x8_t x = vld1q_s16(a + i), c = vld1q_s16(b + i), y = vld1q_s16(a + i + 8), z = vld1q_s16(b + i + 8);
    p = vmlal_s16(p, vget_low_s16(x), vget_low_s16(c));
    q = vmlal_high_s16(q, x, c);
    p2 = vmlal_s16(p2, vget_low_s16(y), vget_low_s16(z));
    q2 = vmlal_high_s16(q2, y, z);
  }
  s = vaddvq_u32(vreinterpretq_u32_s32(vaddq_s32(vaddq_s32(p, q), vaddq_s32(p2, q2))));
#elif defined(__SSE2__)
  __m128i p = _mm_setzero_si128();
  for (; i + 8 <= n; i += 8) {
    p = _mm_add_epi32(p, _mm_madd_epi16(_mm_loadu_si128((const __m128i*)(a + i)), _mm_loadu_si128((const __m128i*)(b + i))));
  }
  p = _mm_add_epi32(p, _mm_unpackhi_epi64(p, p));
  s = _mm_cvtsi128_si32(p) + _mm_cvtsi128_si32(_mm_shuffle_epi32(p, 1));
#endif
  for (; i < n; i++) {
    s += unsigned(a[i]*b[i]);
  }
  return int(s);
}



void SID::veloce_bordi()
{
  int da = fir_N - 1, a = 1;

  for (int i = 0; i < fir_RES; i++) {
    const short* const r = fir + i*fir_N;
    int j = 0;
    while (j < da && !r[j]) {
      j++;
    }
    da = j < da ? j : da;
    j = fir_N;
    while (j > a && !r[j - 1]) {
      j--;
    }
    a = j > a ? j : a;
  }
  fir_da = da < a ? da : 0;
  fir_lungo = da < a ? a - da : fir_N;
}


inline short SID::veloce_campione(const short* ultimo)
{
  int riga = sample_offset*fir_RES >> FIXP_SHIFT;
  int v;
  const short* const t = fir + fir_da;
  if (sampling == SAMPLE_RESAMPLE) {
    const int resto = sample_offset*fir_RES & FIXP_MASK;
    const short* const a = ultimo - fir_N + fir_da;
    int v1, v2;
    if (likely(riga + 1 != fir_RES)) {
      veloce_due(a, t + riga*fir_N, t + (riga + 1)*fir_N, fir_lungo, v1, v2);
    }
    else {
      v1 = veloce_una(a, t + riga*fir_N, fir_lungo);
      v2 = veloce_una(a + 1, t, fir_lungo);
    }
    v = v1 + int((unsigned(resto)*unsigned(v2 - v1)) >> FIXP_SHIFT);
  }
  else {
    v = veloce_una(ultimo - fir_N + 1 + fir_da, t + riga*fir_N, fir_lungo);
  }
  return amplify(v >> FIR_SHIFT, scaleFactor);
}




int SID::clock_veloce(cycle_count& delta_t, short* buf, int n, int interleave)
{
  int s = 0;

  if (delta_t <= 0) {
    if (n > 0) {
      sample_offset -= delta_t << FIXP_SHIFT;
      delta_t = 0;
    }
    return 0;
  }
  const bool fila = sampling != SAMPLE_INTERPOLATE;
  const int storia = fir_N + 1;

  while (s < n) {

    int m = delta_t < BLOCCO ? delta_t : int(BLOCCO);
    const long long posto = ((long long)(sample_offset) + (long long)(n - s)*cycles_per_sample) >> FIXP_SHIFT;
    if (m > posto) {
      m = int(posto);
    }
    short qui[BLOCCO];
    short* fuori = qui;
    if (fila) {
      if (unlikely(sample_index + BLOCCO > 2048)) {
        memmove(sample, sample + sample_index, storia*sizeof(short));
        sample_index = 0;
      }
      fuori = sample + storia + sample_index;
    }
    veloce_cicli(m, fuori);

    const short penultimo = sample_prev, ultimo = sample_now;
    int i = 0;
    while (s < n) {
      const cycle_count prossimo = sample_offset + cycles_per_sample;
      const cycle_count d = prossimo >> FIXP_SHIFT;
      if (d > m - i || (d == m - i && delta_t == m)) {
        sample_offset -= (m - i) << FIXP_SHIFT;
        break;
      }
      i += d;
      sample_offset = prossimo & FIXP_MASK;
      if (fila) {
        buf[s++*interleave] = veloce_campione(fuori + i - 1);
      }
      else {
        const int x = i >= 2 ? qui[i - 2] : i == 1 ? ultimo : penultimo, y = i >= 1 ? qui[i - 1] : ultimo;
        buf[s++*interleave] = amplify(x + (sample_offset*(y - x) >> FIXP_SHIFT), scaleFactor);
      }
    }
    if (fila) {
      sample_index += m;
    }
    else if (m > 0) {
      sample_prev = m >= 2 ? qui[m - 2] : ultimo;
      sample_now = qui[m - 1];
    }
    delta_t -= m;
    if (!delta_t) {
      break;
    }
  }
  return s;
}

} // namespace reSID
