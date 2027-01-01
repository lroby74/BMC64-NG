/*
 * This file is part of libsidplayfp, a SID player engine.
 *
 * Copyright 2011-2026 Leandro Nini <drfiemost@users.sourceforge.net>
 * Copyright 2007-2010 Antti Lankila
 * Copyright 2004 Dag Lem <resid@nimrod.no>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#define SID_CPP

#include "SID.h"

#include <algorithm>
#include <limits>

#include "array.h"
#include "Dac.h"
#include "Filter6581.h"
#include "Filter8580.h"
#include "WaveformCalculator.h"
#include "resample/TwoPassSincResampler.h"
#include "resample/ZeroOrderResampler.h"
#include "resample/PassThrough.h"

namespace reSIDfp
{

constexpr unsigned int ENV_DAC_BITS = 8;
constexpr unsigned int OSC_DAC_BITS = 12;

/**
 * The waveform D/A converter introduces a DC offset in the signal
 * to the envelope multiplying D/A converter. The "zero" level of
 * the waveform D/A converter can be found as follows:
 *
 * Measure the "zero" voltage of voice 3 on the SID audio output
 * pin, routing only voice 3 to the mixer ($d417 = $0b, $d418 =
 * $0f, all other registers zeroed).
 *
 * Then set the sustain level for voice 3 to maximum and search for
 * the waveform output value yielding the same voltage as found
 * above. This is done by trying out different waveform output
 * values until the correct value is found, e.g. with the following
 * program:
 *
 *        lda #$08
 *        sta $d412
 *        lda #$0b
 *        sta $d417
 *        lda #$0f
 *        sta $d418
 *        lda #$f0
 *        sta $d414
 *        lda #$21
 *        sta $d412
 *        lda #$01
 *        sta $d40e
 *
 *        ldx #$00
 *        lda #$38        ; Tweak this to find the "zero" level
 * l      cmp $d41b
 *        bne l
 *        stx $d40e        ; Stop frequency counter - freeze waveform output
 *        brk
 *
 * The waveform output range is 0x000 to 0xfff, so the "zero"
 * level should ideally have been 0x800. In the measured chip, the
 * waveform output "zero" level was found to be 0x380 (i.e. $d41b
 * = 0x38) at an audio output voltage of 5.94V.
 *
 * With knowledge of the mixer op-amp characteristics, further estimates
 * of waveform voltages can be obtained by sampling the EXT IN pin.
 * From EXT IN samples, the corresponding waveform output can be found by
 * using the model for the mixer.
 *
 * Such measurements have been done on a chip marked MOS 6581R4AR
 * 0687 14, and the following results have been obtained:
 * * The full range of one voice is approximately 1.5V.
 * * The "zero" level rides at approximately 5.0V.
 *
 *
 * zero-x did the measuring on the 8580 (https://sourceforge.net/p/vice-emu/bugs/1036/#c5b3):
 * When it sits on basic from powerup it's at 4.72
 * Run 1.prg and check the output pin level.
 * Then run 2.prg and adjust it until the output level is the same...
 * 0x94-0xA8 gives me the same 4.72 1.prg shows.
 * On another 8580 it's 0x90-0x9C
 * Third chip 0x94-0xA8
 * Fourth chip 0x90-0xA4
 * On the 8580 that plays digis the output is 4.66 and 0x93 is the only value to reach that.
 * To me that seems as regular 8580s have somewhat wide 0-level range,
 * whereas that digi-compatible 8580 has it very narrow.
 * On my 6581R4AR has 0x3A as the only value giving the same output level as 1.prg
 *
 * NOTE: this needs more in-depth analysis.
 * There is no evidence in the schematics for a DC offset in the 8580
 * and it would make digis too loud.
 */
//@{
constexpr unsigned int OFFSET_6581 = 0x380;
constexpr unsigned int OFFSET_8580 = 0x9c0;
//@}


/**
 * Bus value stays alive for some time after each operation.
 * Values differs between chip models, the timings used here
 * are taken from VICE [1].
 * See also the discussion "How do I reliably detect 6581/8580 sid?" on CSDb [2].
 *
 *   Results from real C64 (testprogs/SID/bitfade/delayfrq0.prg):
 *
 *   (new SID) (250469/8580R5) (250469/8580R5)
 *   delayfrq0    ~7a000        ~108000
 *
 *   (old SID) (250407/6581)
 *   delayfrq0    ~01d00
 *
 * [1]: http://sourceforge.net/p/vice-emu/patches/99/
 * [2]: http://noname.c64.org/csdb/forums/?roomid=11&topicid=29025&showallposts=1
 */
//@{
constexpr int BUS_TTL_6581 = 0x01d00;
constexpr int BUS_TTL_8580 = 0xa2000;
//@}

// Clamp parameter in defined range
template<typename T, int min, int max>
T clamp(T param)
{
#ifdef HAVE_CXX17
     return std::clamp(param, (T)min, (T)max);
#else
     return std::max(std::min(param, (T)max), (T)min);
#endif
}

SID::SID() :
    filter6581(new Filter6581()),
    filter8580(new Filter8580()),
    resampler(nullptr),
    offset_6581(OFFSET_6581),
    cws(AVERAGE),
    dacLeakage(1.0),
    p(new Params)
{
    Veloce::prepara();
    voice[0].setOtherVoices(voice[2], voice[1]);
    voice[1].setOtherVoices(voice[0], voice[2]);
    voice[2].setOtherVoices(voice[1], voice[0]);

    setChipModel(CSG8580);
    reset();
}

SID::~SID()
{
    delete filter6581;
    delete filter8580;
    delete p;
}

void SID::setFilter6581Curve(double filterCurve)
{
    p->filterCurve6581 = clamp<double, 0, 1>(filterCurve);
    filter6581->setFilterCurve(filterCurve);
}

void SID::setFilter6581Range(double adjustment)
{
    p->filterRange6581 = clamp<double, 0, 1>(adjustment);
    filter6581->setFilterRange(adjustment);
}

void SID::setFilter8580Curve(double filterCurve)
{
    p->filterCurve8580 = clamp<double, 0, 1>(filterCurve);
    filter8580->setFilterCurve(filterCurve);
}

void SID::enableFilter(bool enable)
{
    filter6581->enable(enable);
    filter8580->enable(enable);
}

#ifdef RESIDFP_MASCHERA_VOCI
void SID::setVoiceMask(uint8_t mask)
{
    filter6581->setVoiceMask(mask);
    filter8580->setVoiceMask(mask);
}
#endif

void SID::voiceSync(bool sync)
{
    if (sync)
    {
        // Synchronize the 3 waveform generators.
        for (int i = 0; i < 3; i++)
        {
            voice[i].wave()->synchronize();
        }
    }

    // Calculate the time to next voice sync
    nextVoiceSync = std::numeric_limits<int>::max();

    for (int i = 0; i < 3; i++)
    {
        WaveformGenerator* const wave = voice[i].wave();
        const unsigned int freq = wave->readFreq();

        if (wave->readTest() || freq == 0 || !voice[i].wave()->readFollowingVoiceSync())
        {
            continue;
        }

        const unsigned int accumulator = wave->readAccumulator();
        const unsigned int thisVoiceSync = ((0x7fffff - accumulator) & 0xffffff) / freq + 1;

        if (thisVoiceSync < nextVoiceSync)
        {
            nextVoiceSync = thisVoiceSync;
        }
    }
}

void SID::setChipModel(ChipModel new_model)
{
    switch (new_model)
    {
    case MOS6581:
        filter = filter6581;
        scaleFactor = 3;
        modelTTL = BUS_TTL_6581;
        break;

    case CSG8580:
        filter = filter8580;
        scaleFactor = 5;
        modelTTL = BUS_TTL_8580;
        break;

    default:
#ifdef RESIDFP_SENZA_ECCEZIONI
        return;
#else
        throw SIDError("Unknown chip type");
#endif
    }

    model = new_model;

    // calculate waveform-related tables
    rc_matrix_t wavetables = WaveformCalculator::getInstance()->getWaveTable();
    rc_matrix_t pulldowntables = WaveformCalculator::getInstance()->buildPulldownTable(model, cws);

    // calculate envelope DAC table
    {
        Dac dacBuilder(ENV_DAC_BITS);
        dacBuilder.kinkedDac(model, dacLeakage);

        for (unsigned int i = 0; i < (1 << ENV_DAC_BITS); i++)
        {
            envDAC[i] = static_cast<float>(dacBuilder.getOutput(i));
        }
    }

    // calculate oscillator DAC table
    const bool is6581 = model == MOS6581;

    {
        Dac dacBuilder(OSC_DAC_BITS);
        dacBuilder.kinkedDac(model, dacLeakage);

        const double offset = dacBuilder.getOutput(is6581 ? offset_6581 : 0x800, is6581);

        for (unsigned int i = 0; i < (1 << OSC_DAC_BITS); i++)
        {
            const double dacValue = dacBuilder.getOutput(i, is6581);
            oscDAC[i] = static_cast<float>(dacValue - offset);
        }
    }

    // set voice tables
    for (int i = 0; i < 3; i++)
    {
        voice[i].setEnvDAC(envDAC);
        voice[i].setWavDAC(oscDAC);
        voice[i].wave()->setModel(is6581);
        voice[i].wave()->setWaveformModels(wavetables);
        voice[i].wave()->setPulldownModels(pulldowntables);
    }

    filter->restart();
}

void SID::setCombinedWaveforms(CombinedWaveforms new_cws)
{
    switch (new_cws)
    {
    case AVERAGE:
    case WEAK:
    case STRONG:
        break;

    default:
#ifdef RESIDFP_SENZA_ECCEZIONI
        return;
#else
        throw SIDError("Unknown combined waveforms type");
#endif
    }

    cws = new_cws;

    // rebuild waveform-related tables
    rc_matrix_t pulldowntables = WaveformCalculator::getInstance()->buildPulldownTable(model, cws);

    for (int i = 0; i < 3; i++)
    {
        voice[i].wave()->setPulldownModels(pulldowntables);
    }
}

void SID::reset()
{
    for (int i = 0; i < 3; i++)
    {
        voice[i].reset();
    }

    filter6581->reset();
    filter8580->reset();
    externalFilter.reset();

    if (resampler.get())
    {
        resampler->reset();
    }

    busValue = 0;
    busValueTtl = 0;
    voiceSync(false);
}

void SID::input(int value)
{
    filter6581->input(value);
    filter8580->input(value);
}

uint8_t SID::peek(int offset) const
{
    switch (offset)
    {
    case 0x19: // X value of paddle
        return paddleX;

    case 0x1a: // Y value of paddle
        return paddleY;

    case 0x1b: // Voice #3 waveform output
        return voice[2].wave()->readOSC();

    case 0x1c: // Voice #3 ADSR output
        return voice[2].envelope()->readENV();

    default:
        return busValue;
    }
}

uint8_t SID::read(int offset)
{
    switch (offset)
    {
    case 0x19: // X value of paddle
        busValue = paddleX;
        busValueTtl = modelTTL;
        break;

    case 0x1a: // Y value of paddle
        busValue = paddleY;
        busValueTtl = modelTTL;
        break;

    case 0x1b: // Voice #3 waveform output
        busValue = voice[2].wave()->readOSC();
        busValueTtl = modelTTL;
        break;

    case 0x1c: // Voice #3 ADSR output
        busValue = voice[2].envelope()->readENV();
        busValueTtl = modelTTL;
        break;

    default:
        // Reading from a write-only or non-existing register
        // makes the bus discharge faster.
        // Emulate this by halving the residual TTL.
        busValueTtl /= 2;
        break;
    }

    return busValue;
}

void SID::write(int offset, uint8_t value)
{
    busValue = value;
    busValueTtl = modelTTL;

    switch (offset)
    {
    case 0x00: // Voice #1 frequency (Low-byte)
        voice[0].wave()->writeFREQ_LO(value);
        break;

    case 0x01: // Voice #1 frequency (High-byte)
        voice[0].wave()->writeFREQ_HI(value);
        break;

    case 0x02: // Voice #1 pulse width (Low-byte)
        voice[0].wave()->writePW_LO(value);
        break;

    case 0x03: // Voice #1 pulse width (bits #8-#15)
        voice[0].wave()->writePW_HI(value);
        break;

    case 0x04: // Voice #1 control register
        voice[0].writeCONTROL_REG(value);
        break;

    case 0x05: // Voice #1 Attack and Decay length
        voice[0].envelope()->writeATTACK_DECAY(value);
        break;

    case 0x06: // Voice #1 Sustain volume and Release length
        voice[0].envelope()->writeSUSTAIN_RELEASE(value);
        break;

    case 0x07: // Voice #2 frequency (Low-byte)
        voice[1].wave()->writeFREQ_LO(value);
        break;

    case 0x08: // Voice #2 frequency (High-byte)
        voice[1].wave()->writeFREQ_HI(value);
        break;

    case 0x09: // Voice #2 pulse width (Low-byte)
        voice[1].wave()->writePW_LO(value);
        break;

    case 0x0a: // Voice #2 pulse width (bits #8-#15)
        voice[1].wave()->writePW_HI(value);
        break;

    case 0x0b: // Voice #2 control register
        voice[1].writeCONTROL_REG(value);
        break;

    case 0x0c: // Voice #2 Attack and Decay length
        voice[1].envelope()->writeATTACK_DECAY(value);
        break;

    case 0x0d: // Voice #2 Sustain volume and Release length
        voice[1].envelope()->writeSUSTAIN_RELEASE(value);
        break;

    case 0x0e: // Voice #3 frequency (Low-byte)
        voice[2].wave()->writeFREQ_LO(value);
        break;

    case 0x0f: // Voice #3 frequency (High-byte)
        voice[2].wave()->writeFREQ_HI(value);
        break;

    case 0x10: // Voice #3 pulse width (Low-byte)
        voice[2].wave()->writePW_LO(value);
        break;

    case 0x11: // Voice #3 pulse width (bits #8-#15)
        voice[2].wave()->writePW_HI(value);
        break;

    case 0x12: // Voice #3 control register
        voice[2].writeCONTROL_REG(value);
        break;

    case 0x13: // Voice #3 Attack and Decay length
        voice[2].envelope()->writeATTACK_DECAY(value);
        break;

    case 0x14: // Voice #3 Sustain volume and Release length
        voice[2].envelope()->writeSUSTAIN_RELEASE(value);
        break;

    case 0x15: // Filter cut off frequency (bits #0-#2)
        filter6581->writeFC_LO(value);
        filter8580->writeFC_LO(value);
        break;

    case 0x16: // Filter cut off frequency (bits #3-#10)
        filter6581->writeFC_HI(value);
        filter8580->writeFC_HI(value);
        break;

    case 0x17: // Filter control
        filter6581->writeRES_FILT(value);
        filter8580->writeRES_FILT(value);
        break;

    case 0x18: // Volume and filter modes
        filter6581->writeMODE_VOL(value);
        filter8580->writeMODE_VOL(value);
        break;

    default:
        break;
    }

    // Update voicesync just in case.
    voiceSync(false);
}

void SID::setSamplingParameters(double clockFrequency, SamplingMethod method, double samplingFrequency)
{
    externalFilter.setClockFrequency(clockFrequency);

    switch (method)
    {
    case DECIMATE:
        resampler.reset(new ZeroOrderResampler(clockFrequency, samplingFrequency));
        break;

    case RESAMPLE:
        resampler.reset(TwoPassSincResampler::create(clockFrequency, samplingFrequency));
        break;

    case NONE:
        resampler.reset(new PassThrough());
        break;

    default:
#ifdef RESIDFP_SENZA_ECCEZIONI
        return;
#else
        throw SIDError("Unknown sampling method");
#endif
    }

    p->method = method;
    p->samplingFrequency = samplingFrequency;
}

#ifdef RESIDFP_RUMORE_REGOLABILE
void SID::setBackgroundNoise(int percento)
{
    rumorePercento = clamp<int, 0, 200>(percento);
}

void SID::setNoiseSeed(uint32_t seme)
{
    semeRumore = seme;
    m_noise.setSeed(semeRumore);
}
#endif

void SID::clockDigital(unsigned int cycles)
{
    ageBusValue(cycles);

    while (cycles != 0)
    {
        int delta_t = std::min(nextVoiceSync, cycles);

        if (delta_t > 0)
        {
            for (int i = 0; i < delta_t; i++)
            {
                clockWaveGen();
                clockEnvGen();

                voice[0].wave()->output();
                voice[1].wave()->output();
                voice[2].wave()->output();
            }

            cycles -= delta_t;
            nextVoiceSync -= delta_t;
        }

        if (nextVoiceSync == 0)
        {
            voiceSync(true);
        }
    }
}

void SID::clockSilent(unsigned int cycles)
{
    ageBusValue(cycles);

    while (cycles != 0)
    {
        int delta_t = std::min(nextVoiceSync, cycles);

        if (delta_t > 0)
        {
            for (int i = 0; i < delta_t; i++)
            {
                // clock waveform generators (can affect OSC3)
                clockWaveGen();

                voice[0].wave()->output();
                voice[1].wave()->output();
                voice[2].wave()->output();

                // clock ENV3 only
                voice[2].envelope()->clock();
            }

            cycles -= delta_t;
            nextVoiceSync -= delta_t;
        }

        if (nextVoiceSync == 0)
        {
            voiceSync(true);
        }
    }
}

void SID::setPaddle(uint8_t x, uint8_t y)
{
    paddleX = x;
    paddleY = y;
}

void SID::setDacLeakage(double level)
{
    dacLeakage = clamp<double, 0, 1>(level);
    setChipModel(model);
}

void SID::setOffset6581(double offset)
{
    // TODO determine a reasonable range
    offset_6581 = 0x380 + static_cast<unsigned int>((1. - clamp<double, 0, 1>(offset)) * 0x200);
    setChipModel(model);
}

void SID::setDCBRes(double res)
{
    externalFilter.setExtResistance(clamp<double, 0, 1>(res));
}

void SID::set6581caps(CapsType type)
{
    p->caps6581 = type;
    filter6581->setCaps(type);
}

void SID::enableStrongPS(bool enable)
{
    for (int i = 0; i < 3; i++)
        voice[i].wave()->setStrongPS(enable);
}

void SID::setNoiseLevel(int level)
{
    m_noise.setLevel(clamp<int, 0, 8>(level));
}

} // namespace reSIDfp





#include <cstring>
#include "FilterModelConfig6581.h"
#include "FilterModelConfig8580.h"

namespace reSIDfp
{





static constexpr int GIRO = 32767;
static uint16_t lfsr_posto[GIRO + 1];
static uint16_t lfsr_stato[GIRO + 257];

void Veloce::prepara()
{
    static bool fatte = false;
    if (fatte)
        return;
    uint16_t l = 0x7fff;
    for (int i = 0; i < GIRO; i++)
    {
        lfsr_stato[i] = l;
        lfsr_posto[l] = static_cast<uint16_t>(i);
        l = static_cast<uint16_t>((l >> 1) | (((l << 14) ^ (l << 13)) & 0x4000));
    }
    for (int i = 0; i < 257; i++)
        lfsr_stato[GIRO + i] = lfsr_stato[i];
    fatte = true;
}


int Veloce::inviluppo(EnvelopeGenerator& g, int n, Tratto* t)
{
    int k = 0, i = 0;
    uint8_t v = g.envelope_counter;

    while (i < n)
    {
        if (unlikely((g.new_exponential_counter_period | g.state_pipeline | g.envelope_pipeline | g.exponential_pipeline | static_cast<unsigned int>(g.resetLfsr)) != 0))
        {
            g.clock();
            if (k == 0 || g.envelope_counter != v)
            {
                v = g.envelope_counter;
                t[k++] = { static_cast<uint16_t>(i), v };
            }
            i++;
            continue;
        }
        if (k == 0)
            t[k++] = { 0, v };

        const int p = lfsr_posto[g.lfsr];
        int d = lfsr_posto[g.rate] - p;
        if (d < 0)
            d += GIRO;
        const int m = std::min(d, n - i);
        g.lfsr = lfsr_stato[p + m];
        g.env3 = g.envelope_counter;
        i += m;
        if (m == d && i < n)
        {
            g.resetLfsr = true;
            i++;
        }
    }
    return k;
}



static constexpr uint32_t GIRO_ACC = 0x1000000;
static constexpr uint32_t MASCHERA_ACC = 0xffffff;


void Veloce::rumore(WaveformGenerator& g, int n, Onda* o)
{
    const uint32_t f = g.freq;
    bool sporco = false;

    if (o != nullptr)
    {
        o->tratti = 1;
        o->t[0] = { 0, static_cast<uint16_t>(g.noise_output) };
    }
    const auto fase1 = [&g]
    {
        g.test_or_reset = false;
        g.shift_latch = g.shift_register;
        g.shift_pipeline = 1;
    };
    const auto fase2 = [&g, &sporco, o](int c)
    {
        const uint32_t bit22 = ((g.test_or_reset ? 1 : 0) | g.shift_latch) << 22;
        const uint32_t bit0 = (bit22 ^ (g.shift_latch << 17)) & (1 << 22);
        g.shift_register = (g.shift_latch >> 1) | bit0;
        g.shift_pipeline = 0;
        sporco = true;
        if (o != nullptr)
        {
            g.set_noise_output();
            const uint16_t v = static_cast<uint16_t>(g.noise_output);
            if (o->t[o->tratti - 1].da == c)
                o->t[o->tratti - 1].val = v;
            else if (o->t[o->tratti - 1].val != v)
                o->t[o->tratti++] = { static_cast<uint16_t>(c), v };
        }
    };


    if (g.shift_pipeline == 2)
    {
        fase1();
        if (n > 1)
            fase2(1);
    }
    else if (g.shift_pipeline == 1)
        fase2(0);

    if (f != 0)
    {
        uint32_t d = (0x80000 - g.accumulator) & 0xfffff;
        if (d == 0)
            d = 0x100000;

        for (uint32_t m = (d + f - 1) / f; m <= static_cast<uint32_t>(n); m = (d + f - 1) / f)
        {
            const int c = static_cast<int>(m) - 1;
            if (c + 1 < n)
            {
                fase1();
                if (c + 2 < n)
                    fase2(c + 2);
            }
            else
                g.shift_pipeline = 2;
            d += 0x100000;
        }
    }
    if (sporco && o == nullptr)
        g.set_noise_output();
}

template<bool ANELLO, bool IMPULSO, bool COMBINATA>
static void campioni(const int16_t* wave, const int16_t* pulldown, uint32_t a, uint32_t f, uint32_t altra, uint32_t altra_passo, uint32_t anello,
                     uint32_t larga, uint32_t p, int n, uint16_t* w)
{
    for (int i = 0; i < n; i++)
    {
        a = (a + f) & MASCHERA_ACC;
        uint32_t ix = a;
        if (ANELLO)
        {
            altra += altra_passo;
            ix ^= ~altra & anello;
        }
        uint32_t v = static_cast<uint32_t>(wave[ix >> 12]);
        if (IMPULSO)
        {
            v &= p;
            p = a >= larga ? 0xfff : 0;
        }
        if (COMBINATA)
            v = static_cast<uint32_t>(pulldown[v]);
        w[i] = static_cast<uint16_t>(v);
    }
}


void Veloce::onda(WaveformGenerator& g, uint32_t altra, uint32_t altra_passo, int n, Onda& o, bool serve)
{
    const uint32_t f = g.test ? 0 : g.freq;
    const uint32_t a0 = g.accumulator;
    const uint32_t larga = g.pw << 12;
    const uint32_t p0 = g.test ? 0xfff : g.pulse_output;
    const uint32_t ultimo = (a0 + static_cast<uint32_t>(n) * f) & MASCHERA_ACC;
    const uint32_t penultimo = (ultimo - f) & MASCHERA_ACC;
    const uint32_t pn = (g.test || n == 1) ? p0 : (penultimo >= larga ? 0xfff : 0);

    o.tratti = 1;
    if (g.waveform == 0)
    {
        o.t[0] = { 0, static_cast<uint16_t>(g.waveform_output) };
        if (g.floating_output_ttl != 0)
            g.floating_output_ttl -= static_cast<unsigned int>(n);
    }
    else if (serve && g.waveform == 4)
    {

        int i = 1;
        uint32_t a = (a0 + f) & MASCHERA_ACC;

        o.t[0] = { 0, static_cast<uint16_t>(p0) };
        if (!g.test)
            while (i < n)
            {
                const uint16_t l = a >= larga ? 0xfff : 0;
                if (l != o.t[o.tratti - 1].val)
                    o.t[o.tratti++] = { static_cast<uint16_t>(i), l };
                if (f == 0 || larga == 0)
                    break;
                const uint32_t k = ((l ? GIRO_ACC : larga) - a + f - 1) / f;
                if (k >= static_cast<uint32_t>(n - i))
                    break;
                i += static_cast<int>(k);
                a = (a + k * f) & MASCHERA_ACC;
            }
    }
    else if (serve && g.waveform < 8 && !g.test && (f != 0 || g.ring_msb_mask != 0))
    {
        const int16_t* const wave = g.wave;
        const int16_t* const pd = g.pulldown;
        const uint32_t anello = g.ring_msb_mask;

        o.tratti = 0;
        switch ((anello != 0 ? 4 : 0) | ((g.waveform & 4) != 0 ? 2 : 0) | (pd != nullptr ? 1 : 0))
        {
        case 0: campioni<false, false, false>(wave, pd, a0, f, altra, altra_passo, anello, larga, p0, n, o.w); break;
        case 1: campioni<false, false, true>(wave, pd, a0, f, altra, altra_passo, anello, larga, p0, n, o.w); break;
        case 2: campioni<false, true, false>(wave, pd, a0, f, altra, altra_passo, anello, larga, p0, n, o.w); break;
        case 3: campioni<false, true, true>(wave, pd, a0, f, altra, altra_passo, anello, larga, p0, n, o.w); break;
        case 4: campioni<true, false, false>(wave, pd, a0, f, altra, altra_passo, anello, larga, p0, n, o.w); break;
        case 5: campioni<true, false, true>(wave, pd, a0, f, altra, altra_passo, anello, larga, p0, n, o.w); break;
        case 6: campioni<true, true, false>(wave, pd, a0, f, altra, altra_passo, anello, larga, p0, n, o.w); break;
        default: campioni<true, true, true>(wave, pd, a0, f, altra, altra_passo, anello, larga, p0, n, o.w); break;
        }
    }
    else if (g.waveform < 8 && !g.test && f == 0)
    {

        const uint32_t v = static_cast<uint32_t>(g.wave[a0 >> 12]);
        uint32_t x = v & (g.no_pulse | p0), y = v & (g.no_pulse | (a0 >= larga ? 0xfff : 0));
        if (g.pulldown != nullptr)
        {
            x = static_cast<uint32_t>(g.pulldown[x]);
            y = static_cast<uint32_t>(g.pulldown[y]);
        }
        o.t[0] = { 0, static_cast<uint16_t>(x) };
        if (x != y && n > 1)
            o.t[o.tratti++] = { 1, static_cast<uint16_t>(y) };
    }

    if (g.test)
    {
        if (g.shift_register_reset != 0)
            g.shift_register_reset -= static_cast<unsigned int>(n);
        g.test_or_reset = true;
    }
    else
        rumore(g, n, g.waveform == 8 ? &o : nullptr);

    if (g.waveform != 0)
    {

        const uint32_t anello = g.ring_msb_mask;
        const uint32_t nn = g.no_noise_or_noise_output;
        const uint32_t altra_n = altra + static_cast<uint32_t>(n) * altra_passo;
        const uint32_t w1 = static_cast<uint32_t>(g.wave[(ultimo ^ (~altra_n & anello)) >> 12]);
        uint32_t v = w1 & (g.no_pulse | pn) & nn;
        if (g.pulldown != nullptr)
            v = static_cast<uint32_t>(g.pulldown[v]);
        g.waveform_output = v;
        if (g.test && g.waveform != 0)
            o.t[0] = { 0, static_cast<uint16_t>(v) };
        if (!g.is6581 && (g.waveform & 3) != 0)
        {
            const uint32_t w0 = n > 1 ? static_cast<uint32_t>(g.wave[(penultimo ^ (~(altra_n - altra_passo) & anello)) >> 12]) : g.tri_saw_pipeline;
            uint32_t q = w0 & (g.no_pulse | pn) & nn;
            if (g.pulldown != nullptr)
                q = static_cast<uint32_t>(g.pulldown[q]);
            g.osc3 = q;
            g.tri_saw_pipeline = w1;
        }
        else
            g.osc3 = v;
    }

    if (!g.test)
    {
        g.accumulator = ultimo;
        g.msb_rising = (~penultimo & ultimo & 0x800000) != 0;
    }
    else if (g.msb_pulldown && (g.waveform_output & 0x800) == 0)
        g.msb_rising = false;
    g.pulse_output = g.accumulator >= larga ? 0xfff : 0;
}



template<bool M6581>
void Veloce::filtra(SID& s, int n, const int32_t* in, int32_t in0, const int32_t* mx, int32_t mx0, int32_t* fuori)
{
    Filter& f = *s.filter;
    int32_t Vhp = f.Vhp, Vbp = f.Vbp, Vlp = f.Vlp;
    const uint16_t* const summer = f.currentSummer;
    const uint16_t* const resonance = f.currentResonance;
    const uint16_t* const mixer = f.currentMixer;
    const uint16_t* const volume = f.currentVolume;
    const int32_t ml = f.lp ? -1 : 0, mb = f.bp ? -1 : 0, mh = f.hp ? -1 : 0;
    const uint16_t* const rev = f.m_fmc.opamp_rev;

    Integrator& i1 = const_cast<Integrator&>(f.m_hpIntegrator);
    Integrator& i2 = const_cast<Integrator&>(f.m_bpIntegrator);
    int32_t vx1 = i1.vx, vc1 = i1.vc, vx2 = i2.vx, vc2 = i2.vc;

    int32_t eVlp = s.externalFilter.Vlp, eVhp = s.externalFilter.Vhp;
    const int32_t wlp = s.externalFilter.w0lp_1_s7, whp = s.externalFilter.w0hp_1_s17;


    uint32_t vw2 = 0;
    int32_t nVddt = 0, nVtmin = 0, snake = 0;
    const uint16_t* nvg = nullptr;
    const uint16_t* ids = nullptr;

    int32_t nVgt = 0, dac = 0;

    if (M6581)
    {
        const FilterModelConfig6581& c = static_cast<const FilterModelConfig6581&>(f.m_fmc);
        const Integrator6581& i = static_cast<const Integrator6581&>(f.m_hpIntegrator);
        vw2 = i.nVddt_Vw_2;
        nVddt = i.nVddt;
        nVtmin = i.nVt + i.nVmin;
        snake = c.getNormalizedCurrentFactor<13>(i.wlSnake);
        nvg = c.vcr_nVg;
        ids = c.vcr_n_Ids_16;
    }
    else
    {
        const Integrator8580& i = static_cast<const Integrator8580&>(f.m_hpIntegrator);
        nVgt = i.nVgt;
        dac = i.n_dac;
    }

#define SOLVE6581(vi, vx, vc, vo) \
    { \
        const uint32_t Vgst = nVddt - vx, Vgdt = nVddt - vi; \
        const uint32_t Vgst_2 = Vgst * Vgst, Vgdt_2 = Vgdt * Vgdt; \
        const int32_t kVgt = nvg[(vw2 + (Vgdt_2 >> 1)) >> 16] - nVtmin; \
        const uint32_t If = static_cast<uint32_t>(ids[(kVgt - vx) - INT16_MIN]) << 15; \
        const uint32_t Ir = static_cast<uint32_t>(ids[(kVgt - vi) - INT16_MIN]) << 15; \
        vc += snake * (static_cast<int32_t>(Vgst_2 - Vgdt_2) >> 15) + static_cast<int32_t>(If - Ir); \
        vx = rev[(vc >> 15) - INT16_MIN]; \
        vo = vx - (vc >> 14); \
    }
#define SOLVE8580(vi, vx, vc, vo) \
    { \
        const uint32_t Vgst = nVgt - vx, Vgdt = vi < nVgt ? nVgt - vi : 0; \
        vc += (dac * (static_cast<int32_t>(Vgst * Vgst - Vgdt * Vgdt) >> 15)) >> 4; \
        vx = rev[(vc >> 15) - INT16_MIN]; \
        vo = vx - (vc >> 14); \
    }
#define FILTRO(ingresso) \
    { \
        Vhp = summer[(ingresso) + Vlp + resonance[Vbp]]; \
        if (M6581) \
        { \
            SOLVE6581(Vhp, vx1, vc1, Vbp) \
            SOLVE6581(Vbp, vx2, vc2, Vlp) \
        } \
        else \
        { \
            SOLVE8580(Vhp, vx1, vc1, Vbp) \
            SOLVE8580(Vbp, vx2, vc2, Vlp) \
        } \
    }
#define USCITA(vmix) (static_cast<int32_t>(volume[mixer[vmix]]) + INT16_MIN) * (1 << 11)
#define ESTERNO(vi) \
    { \
        const int32_t dVlp = (wlp * ((vi) - eVlp)) >> 7; \
        const int32_t dVhp = (whp * (eVlp - eVhp)) >> 17; \
        eVlp += dVlp; \
        eVhp += dVhp; \
        fuori[k] = (eVlp - eVhp) >> 11; \
    }

    int k = 0;
    if (in == nullptr)
    {



        bool fermo = false;
        while (k < n)
        {
            const int32_t p1 = vc1, p2 = vc2, q1 = vx1, q2 = vx2, h = Vhp;
            FILTRO(in0)
            ESTERNO(USCITA(mx0 + (mx != nullptr ? mx[k] : 0) + (Vlp & ml) + (Vbp & mb) + (Vhp & mh)))
            k++;
            if (((p1 ^ vc1) | (p2 ^ vc2) | (q1 ^ vx1) | (q2 ^ vx2) | (h ^ Vhp)) == 0)
            {
                fermo = true;
                break;
            }
            const int fino = std::min(n, k + 15);
            if (mx != nullptr)
                for (; k < fino; k++)
                {
                    FILTRO(in0)
                    ESTERNO(USCITA(mx0 + mx[k] + (Vlp & ml) + (Vbp & mb) + (Vhp & mh)))
                }
            else
                for (; k < fino; k++)
                {
                    FILTRO(in0)
                    ESTERNO(USCITA(mx0 + (Vlp & ml) + (Vbp & mb) + (Vhp & mh)))
                }
        }
        if (fermo)
        {
            const int32_t v = mx0 + (Vlp & ml) + (Vbp & mb) + (Vhp & mh);
            if (mx != nullptr)
                for (; k < n; k++)
                    ESTERNO(USCITA(v + mx[k]))
            else
            {
                const int32_t Vi = USCITA(v);
                for (; k < n; k++)
                    ESTERNO(Vi)
            }
        }
    }
    else if (mx != nullptr)
        for (; k < n; k++)
        {
            FILTRO(in0 + in[k])
            ESTERNO(USCITA(mx0 + mx[k] + (Vlp & ml) + (Vbp & mb) + (Vhp & mh)))
        }
    else
        for (; k < n; k++)
        {
            FILTRO(in0 + in[k])
            ESTERNO(USCITA(mx0 + (Vlp & ml) + (Vbp & mb) + (Vhp & mh)))
        }
#undef SOLVE6581
#undef SOLVE8580
#undef FILTRO
#undef USCITA
#undef ESTERNO

    f.Vhp = Vhp;
    f.Vbp = Vbp;
    f.Vlp = Vlp;
    i1.vx = vx1;
    i1.vc = vc1;
    i2.vx = vx2;
    i2.vc = vc2;
    s.externalFilter.Vlp = eVlp;
    s.externalFilter.Vhp = eVhp;
}




bool Veloce::puo(const SID& s, int n)
{
    for (int v = 0; v < 3; v++)
    {
        const WaveformGenerator& g = *s.voice[v].wave();
        if (g.waveform > 8 || (g.msb_pulldown && g.waveform != 2))
            return false;
        if (g.waveform < 8 && g.no_noise_or_noise_output != 0xfff)
            return false;
        if (g.test && ((g.shift_register_reset != 0 && g.shift_register_reset <= static_cast<unsigned int>(n)) || g.ring_msb_mask != 0))
            return false;
        if (g.waveform == 0 && g.floating_output_ttl != 0 && g.floating_output_ttl <= static_cast<unsigned int>(n))
            return false;
    }
    return true;
}

int Veloce::blocco(SID& s, int n, int16_t* buf)
{
    Filter& f = *s.filter;
    int32_t fuori[BLOCCO];

    if (likely(puo(s, n)))
    {
        const bool m6581 = s.model == MOS6581;
        const FilterModelConfig& c = f.m_fmc;
        const double range = c.voice_voltage_range, vmin = c.vmin, n16 = c.N16;
        const float ratio = m6581 ? static_cast<float>(FilterModelConfig6581::VF_TR_RATIO) : 1.f;
        const double* const voiceDC = m6581 ? static_cast<const FilterModelConfig6581&>(c).voiceDC : nullptr;
        const double dc8580 = m6581 ? 0. : c.getVoiceDC(0);
        int32_t in[BLOCCO], mx[BLOCCO], in0 = 0, mx0 = 0;
        bool in_c = false, mx_c = false;
        uint32_t acc[3], passo[3];
        Onda o;
        Tratto e[BLOCCO + 1];

        for (int v = 0; v < 3; v++)
        {
            const WaveformGenerator& g = *s.voice[v].wave();
            acc[v] = g.accumulator;
            passo[v] = g.test ? 0 : g.freq;
        }
        for (int v = 0; v < 3; v++)
        {
            const bool filtrata = v == 0 ? f.filt1 : v == 1 ? f.filt2 : f.filt3;
            const bool serve = ((f.voiceMask >> v) & 1) != 0 && (filtrata || v != 2 || !f.voice3off);
            const int prima = v == 0 ? 2 : v - 1;

            onda(*s.voice[v].wave(), acc[prima], passo[prima], n, o, serve);
            const int ne = inviluppo(*s.voice[v].envelope(), n, e);
            if (!serve)
                continue;

            const float* const wavDAC = s.voice[v].wavDAC;
            const float* const envDAC = s.voice[v].envDAC;
            int32_t* const d = filtrata ? in : mx;
            int32_t& base = filtrata ? in0 : mx0;
            bool& c_e = filtrata ? in_c : mx_c;
            const auto valore = [&](uint32_t w, uint32_t ev) -> int32_t
            {
                float x = wavDAC[w] * envDAC[ev];
                if (!filtrata && m6581)
                    x = x * ratio;
                return static_cast<int32_t>(static_cast<uint16_t>(n16 * ((x * range + (m6581 ? voiceDC[ev] : dc8580)) - vmin)));
            };

            if (o.tratti != 0)
            {

                const int32_t primo = valore(o.t[0].val, e[0].val);
                base += primo;
                int a = 0, b = 0;
                while (a + 1 < o.tratti || b + 1 < ne)
                {
                    const int da_a = a + 1 < o.tratti ? o.t[a + 1].da : n, da_b = b + 1 < ne ? e[b + 1].da : n;
                    const int da = std::min(da_a, da_b);
                    if (da >= n)
                        break;
                    if (da_a == da)
                        a++;
                    if (da_b == da)
                        b++;
                    const int fino = std::min(a + 1 < o.tratti ? static_cast<int>(o.t[a + 1].da) : n, b + 1 < ne ? static_cast<int>(e[b + 1].da) : n);
                    const int32_t x = valore(o.t[a].val, e[b].val) - primo;
                    if (x == 0)
                        continue;
                    if (!c_e)
                    {
                        std::memset(d, 0, static_cast<size_t>(n) * sizeof(int32_t));
                        c_e = true;
                    }
                    for (int i = da; i < fino; i++)
                        d[i] += x;
                }
            }
            else
            {
                if (ne == 1 && envDAC[e[0].val] == 0.f)
                {
                    base += valore(0, e[0].val);
                    continue;
                }
                if (!c_e)
                {
                    std::memset(d, 0, static_cast<size_t>(n) * sizeof(int32_t));
                    c_e = true;
                }
                float x[BLOCCO];
                for (int i = 0; i < n; i++)
                    x[i] = wavDAC[o.w[i]];
                for (int b = 0; b < ne; b++)
                {
                    const int da = e[b].da, fino = b + 1 < ne ? e[b + 1].da : n;
                    const float ev = envDAC[e[b].val];
                    const double dc = m6581 ? voiceDC[e[b].val] : dc8580;
                    if (!filtrata && m6581)
                        for (int i = da; i < fino; i++)
                            d[i] += static_cast<int32_t>(n16 * ((((x[i] * ev) * ratio) * range + dc) - vmin));
                    else
                        for (int i = da; i < fino; i++)
                            d[i] += static_cast<int32_t>(n16 * (((x[i] * ev) * range + dc) - vmin));
                }
            }
        }

        if ((f.voiceMask & 0x08) != 0)
        {
            if (f.filtE)
                in0 += f.getNormalizedVoice(f.extin, 0);
            else
                mx0 += f.getNormalizedMixerVoice(f.extin, 0);
        }
        if (m6581)
            filtra<true>(s, n, in_c ? in : nullptr, in0, mx_c ? mx : nullptr, mx0, fuori);
        else
            filtra<false>(s, n, in_c ? in : nullptr, in0, mx_c ? mx : nullptr, mx0, fuori);
    }
    else
        for (int i = 0; i < n; i++)
        {
            s.clockWaveGen();
            s.clockEnvGen();
            fuori[i] = s.clockFilt();
        }

    int32_t r[BLOCCO + 1];
    const int k = s.resampler->inputBlocco(fuori, n, r);
    for (int i = 0; i < k; i++)
        buf[i] = s.getOutput(r[i]);
    return k;
}

int Veloce::clock(SID& s, unsigned int cycles, int16_t* buf)
{
    s.ageBusValue(static_cast<int>(cycles));
    int k = 0;

    while (cycles != 0)
    {
        unsigned int n = std::min(std::min(s.nextVoiceSync, cycles), static_cast<unsigned int>(BLOCCO));
        if (likely(n > 0))
        {
            k += blocco(s, static_cast<int>(n), buf + k);
            cycles -= n;
            s.nextVoiceSync -= n;
        }
        if (unlikely(s.nextVoiceSync == 0))
            s.voiceSync(true);
    }
    return k;
}

} // namespace reSIDfp
