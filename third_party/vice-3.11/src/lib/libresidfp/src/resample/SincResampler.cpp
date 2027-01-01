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

#include "SincResampler.h"

#include <algorithm>
#include <iterator>
#include <numeric>
#ifdef __has_include
#  if __has_include(<version>)
#    include <version>
#  endif
#endif
#include <cassert>
#include <cstring>
#include <cmath>
#include <cstdint>

#include "siddefs-fp.h"

#include <memory>
#if defined(__aarch64__)
#  include <arm_neon.h>
#elif defined(__SSE2__)
#  include <emmintrin.h>
#endif

#ifdef __cpp_lib_math_constants
#  include <numbers>
#endif

#if __cplusplus >= 201402L
#  define CONSTEXPR_FUNC  constexpr
#  define CONSTEXPR_VAR   constexpr
#else
#  define CONSTEXPR_FUNC
#  define CONSTEXPR_VAR   const
#endif

namespace reSIDfp
{

/// Maximum error acceptable in I0 is 1e-6, or ~96 dB.
constexpr double I0E = 1e-6;

constexpr int BITS = 16;

/**
 * Compute the 0th order modified Bessel function of the first kind.
 * This function is originally from resample-1.5/filterkit.c by J. O. Smith.
 * It is used to build the Kaiser window for resampling.
 *
 * @param x evaluate I0 at x
 * @return value of I0 at x.
 */
CONSTEXPR_FUNC
double I0(double x)
{
    double sum = 1.;
    double u = 1.;
    double n = 1.;
    const double halfx = x / 2.;

    do
    {
        const double temp = halfx / n;
        u *= temp * temp;
        sum += u;
        n += 1.;
    }
    while (u >= I0E * sum);

    return sum;
}

#ifdef RUNTIME_DISPATCH

// https://godbolt.org/z/hz51cTT8s

#if defined(__has_cpp_attribute)
#  if __has_cpp_attribute( assume )
#    define CONVOLVE_SIMD(simd, name) \
        __attribute__ ((__target__ (#simd))) \
        int32_t convolve_ ## name(const int32_t* a, const int16_t* b, int bLength)  \
        { \
            [[assume( bLength > 0 )]]; \
            int32_t out = std::inner_product(a, a+bLength, b, out); \
            return (out + (1 << 14)) >> 15; \
        }
#  endif
#endif

#ifndef CONVOLVE_SIMD
#  define CONVOLVE_SIMD(simd, name) \
        __attribute__ ((__target__ (#simd))) \
        int32_t convolve_ ## name(const int32_t* a, const int16_t* b, int bLength)  \
        { \
            int32_t out = std::inner_product(a, a+bLength, b, out); \
            return (out + (1 << 14)) >> 15; \
        }
#endif

CONVOLVE_SIMD(mmx, mmx)
CONVOLVE_SIMD(sse2, sse2)
CONVOLVE_SIMD(sse4.1, sse4)
CONVOLVE_SIMD(avx2, avx2)
CONVOLVE_SIMD(avx512f, avx512f)

#endif

/**
 * Calculate convolution with sample and sinc.
 *
 * @param a sample buffer input
 * @param b sinc buffer
 * @param bLength length of the sinc buffer
 * @return convolved result
 */
int32_t convolve(const int32_t* a, const int16_t* b, int bLength)
{
#if defined(__has_cpp_attribute)
#  if __has_cpp_attribute( assume )
    [[assume( bLength > 0 )]];
#  endif
#endif
    int32_t out = 0;
#ifndef __clang__
    out = std::inner_product(a, a+bLength, b, out);
#else
    // Apparently clang is unable to fully optimize the above
    // feed it some plain ol' C code
    for (int i=0; i<bLength; i++)
    {
        out += a[i] * static_cast<int32_t>(b[i]);
    }
#endif

    return (out + (1 << 14)) >> 15;
}

SincResampler::SincResampler(
        double clockFrequency,
        double samplingFrequency,
        double highestAccurateFrequency) :
    cyclesPerSample(static_cast<int>(clockFrequency / samplingFrequency * 1024.))
{
#ifdef __cpp_lib_math_constants
    constexpr double PI = std::numbers::pi;
#else
#  ifdef M_PI
        constexpr double PI = M_PI;
#else
        constexpr double PI = 3.14159265358979323846;
#  endif
#endif

    // A fraction of the bandwidth is allocated to the transition band, which we double
    // because we design the filter to transition halfway at nyquist.
    const double dw = (1. - 2.*highestAccurateFrequency / samplingFrequency) * PI * 2.;

    // 16 bits -> -96dB stopband attenuation.
#if __cplusplus >= 202306L
    constexpr double A = -20. * std::log10(1.0 / (1 << BITS));
#else
    constexpr double A = 96.3295986125;
#endif
    // For calculation of beta and N see the reference for the kaiserord
    // function in the MATLAB Signal Processing Toolbox:
    // http://www.mathworks.com/help/signal/ref/kaiserord.html
    constexpr double beta = 0.1102 * (A - 8.7);
    CONSTEXPR_VAR double I0beta = I0(beta);
    const double cyclesPerSampleD = clockFrequency / samplingFrequency;
    const double inv_cyclesPerSampleD = samplingFrequency / clockFrequency;

    {
        // The filter order will maximally be 124 with the current constraints.
        // N >= (96.33 - 7.95)/(2 * pi * 2.285 * (maxfreq - passbandfreq) >= 123
        // The filter order is equal to the number of zero crossings, i.e.
        // it should be an even number (sinc is symmetric with respect to x = 0).
        int N = static_cast<int>((A - 7.95) / (2.285 * dw) + 0.5);
        N += N & 1;

        // The filter length is equal to the filter order + 1.
        // The filter length must be an odd number (sinc is symmetric with respect to
        // x = 0).
        firN = static_cast<int>(N * cyclesPerSampleD) + 1;
        firN |= 1;

        // Check whether the sample ring buffer would overflow.
        assert(firN < RINGSIZE);

        // Error is bounded by err < 1.234 / L^2, so L = sqrt(1.234 / (2^-16)) = sqrt(1.234 * 2^16).
        firRES = static_cast<int>(std::ceil(std::sqrt(1.234 * (1 << BITS)) * inv_cyclesPerSampleD));

        // firN*firRES represent the total resolution of the sinc sampling. JOS
        // recommends a length of 2^BITS, but we don't quite use that good a filter.
        // The filter test program indicates that the filter performs well, though.
    }

    {
        // Allocate memory for FIR tables.


        static struct { double c, s, h; std::shared_ptr<matrix_t> t; } comuni[8];
        static int prossima = 0;

        passoRiga = (firN + 7) & ~7;
        posto = firN + 1;
        for (auto& x : comuni)
            if (x.t != nullptr && x.c == clockFrequency && x.s == samplingFrequency && x.h == highestAccurateFrequency)
            {
                firComune = x.t;
                firTable = firComune.get();
                bordi();
                return;
            }
        firComune = std::make_shared<matrix_t>(firRES, passoRiga);
        firTable = firComune.get();
        std::fill((*firTable)[0], (*firTable)[0] + firTable->length(), static_cast<int16_t>(0));
        comuni[prossima].c = clockFrequency;
        comuni[prossima].s = samplingFrequency;
        comuni[prossima].h = highestAccurateFrequency;
        comuni[prossima].t = firComune;
        prossima = (prossima + 1) & 7;

        // The cutoff frequency is midway through the transition band, in effect the same as nyquist.
        constexpr double wc = PI;

        // Calculate the sinc tables.
        const double scale = 32768.0 * wc * inv_cyclesPerSampleD / PI;

        // we're not interested in the fractional part
        // so use int division before converting to double
        const int tmp = firN / 2;
        const double firN_2 = static_cast<double>(tmp);

        for (int i = 0; i < firRES; i++)
        {
            const double jPhase = static_cast<double>(i) / static_cast<double>(firRES) + firN_2;

            for (int j = 0; j < firN; j++)
            {
                const double x = j - jPhase;

                const double xt = x / firN_2;
                const double kaiserXt = std::fabs(xt) < 1. ? I0(beta * std::sqrt(1. - xt * xt)) / I0beta : 0.;

                const double wt = wc * x * inv_cyclesPerSampleD;
                const double sincWt = std::fabs(wt) >= 1e-8 ? std::sin(wt) / wt : 1.;

                (*firTable)[i][j] = static_cast<int16_t>(scale * sincWt * kaiserXt);
            }
        }
    }
    bordi();

#ifdef RUNTIME_DISPATCH

#define DISPATCH(simd, name) \
    (__builtin_cpu_supports (#simd)) \
        simd_convolve = convolve_ ## name;

    if DISPATCH(avx512f, avx512f)
    else
    if DISPATCH(avx2, avx2)
    else
    if DISPATCH(sse4.1, sse4)
    else
    if DISPATCH(sse2, sse2)
    else
    if DISPATCH(mmx, mmx)
    else
        simd_convolve = convolve;
#endif
}

SincResampler::~SincResampler() = default;




#if defined(__aarch64__)
static inline void convolve2(const int16_t* a, const int16_t* b1, const int16_t* b2, int n, int32_t& v1, int32_t& v2)
{
    int32x4_t s1 = vdupq_n_s32(0), s2 = s1, s3 = s1, s4 = s1;

    for (int i = 0; i < n; i += 8)
    {
        const int16x8_t x = vld1q_s16(a + i), c1 = vld1q_s16(b1 + i), c2 = vld1q_s16(b2 + i);
        s1 = vmlal_s16(s1, vget_low_s16(x), vget_low_s16(c1));
        s2 = vmlal_s16(s2, vget_low_s16(x), vget_low_s16(c2));
        s3 = vmlal_high_s16(s3, x, c1);
        s4 = vmlal_high_s16(s4, x, c2);
    }
    v1 = (vaddvq_s32(vaddq_s32(s1, s3)) + (1 << 14)) >> 15;
    v2 = (vaddvq_s32(vaddq_s32(s2, s4)) + (1 << 14)) >> 15;
}
#elif defined(__SSE2__)
static inline void convolve2(const int16_t* a, const int16_t* b1, const int16_t* b2, int n, int32_t& v1, int32_t& v2)
{
    __m128i s1 = _mm_setzero_si128(), s2 = s1;

    for (int i = 0; i < n; i += 8)
    {
        const __m128i x = _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + i));
        s1 = _mm_add_epi32(s1, _mm_madd_epi16(x, _mm_loadu_si128(reinterpret_cast<const __m128i*>(b1 + i))));
        s2 = _mm_add_epi32(s2, _mm_madd_epi16(x, _mm_loadu_si128(reinterpret_cast<const __m128i*>(b2 + i))));
    }
    s1 = _mm_add_epi32(_mm_unpacklo_epi32(s1, s2), _mm_unpackhi_epi32(s1, s2));
    s1 = _mm_add_epi32(s1, _mm_unpackhi_epi64(s1, s1));
    v1 = (_mm_cvtsi128_si32(s1) + (1 << 14)) >> 15;
    v2 = (_mm_cvtsi128_si32(_mm_shuffle_epi32(s1, 1)) + (1 << 14)) >> 15;
}
#else
static inline void convolve2(const int16_t* a, const int16_t* b1, const int16_t* b2, int n, int32_t& v1, int32_t& v2)
{
    uint32_t s1 = 0, s2 = 0;

    for (int i = 0; i < n; i++)
    {
        s1 += static_cast<uint32_t>(a[i] * b1[i]);
        s2 += static_cast<uint32_t>(a[i] * b2[i]);
    }
    v1 = (static_cast<int32_t>(s1) + (1 << 14)) >> 15;
    v2 = (static_cast<int32_t>(s2) + (1 << 14)) >> 15;
}
#endif


void SincResampler::bordi()
{
    int da = firN - 1, a = 1;

    for (int i = 0; i < firRES; i++)
    {
        const int16_t* const r = (*firTable)[i];
        int j = 0;
        while (j < da && r[j] == 0)
            j++;
        da = std::min(da, j);
        j = firN;
        while (j > a && r[j - 1] == 0)
            j--;
        a = std::max(a, j);
    }
    firDa = da < a ? da & ~7 : 0;
    firLungo = da < a ? (a - firDa + 7) & ~7 : passoRiga;
}


int32_t SincResampler::firCorti(const int16_t* ultimo, int subcycle) const
{
    int prima = subcycle * firRES >> 10;
    const int resto = (subcycle * firRES) & 0x3ff;
    const int16_t* const a = ultimo - firN + firDa;
    const int16_t* const b1 = (*firTable)[prima] + firDa;
    int32_t v1, v2;

    if (likely(++prima != firRES))
        convolve2(a, b1, (*firTable)[prima] + firDa, firLungo, v1, v2);
    else
    {
        int32_t scarto;
        convolve2(a, b1, b1, firLungo, v1, scarto);
        convolve2(a + 1, (*firTable)[0] + firDa, (*firTable)[0] + firDa, firLungo, v2, scarto);
    }
    return v1 + (resto * (v2 - v1) >> 10);
}

int32_t SincResampler::firLunghi(const int32_t* ultimo, int subcycle) const
{
    int prima = subcycle * firRES >> 10;
    const int resto = (subcycle * firRES) & 0x3ff;
    const int32_t* a = ultimo - firN;
    const int32_t v1 = convolve(a, (*firTable)[prima], firN);

    if (unlikely(++prima == firRES))
    {
        prima = 0;
        ++a;
    }
    const int32_t v2 = convolve(a, (*firTable)[prima], firN);

    return v1 + (resto * (v2 - v1) >> 10);
}


void SincResampler::aggiungi(const int32_t* s, int n)
{
    const int storia = firN + 1;

    if (unlikely(posto + n + 8 > storia + 1024 + 256))
    {
        std::memmove(corti, corti + posto - storia, static_cast<size_t>(storia) * sizeof(int16_t));
        if (fuori != 0)
            std::memmove(sample, sample + posto - storia, static_cast<size_t>(storia) * sizeof(int32_t));
        posto = storia;
    }
    uint32_t alti = 0;
    int16_t* const c = corti + posto;
    for (int i = 0; i < n; i++)
    {
        alti |= static_cast<uint32_t>(s[i] + 32768);
        c[i] = static_cast<int16_t>(s[i]);
    }
    if (unlikely((alti >> 16) != 0 || fuori != 0))
    {
        if (fuori == 0)
            for (int i = posto - storia; i < posto; i++)
                sample[i] = corti[i];
        for (int i = 0; i < n; i++)
        {
            sample[posto + i] = s[i];
            if (s[i] != static_cast<int16_t>(s[i]))
                fuori = storia + 1;
            else if (fuori > 1)
                fuori--;
        }

    }
    posto += n;
}

int SincResampler::inputBlocco(const int32_t* s, int n, int32_t* r)
{
    int k = 0;

    if (n <= 0)
        return 0;
    if (unlikely(fuori == 1))
        fuori = 0;
    const int storia = firN + 1;
    (void)storia;
    aggiungi(s, n);
    const int inizio = posto - n;
    int i = 0;
    while (i < n)
    {
        const int attesa = sampleOffset < 1024 ? 0 : sampleOffset >> 10;
        if (attesa >= n - i)
        {
            sampleOffset -= 1024 * (n - i);
            break;
        }
        i += attesa;
        sampleOffset -= 1024 * attesa;
        outputValue = likely(fuori == 0) ? firCorti(corti + inizio + i, sampleOffset) : firLunghi(sample + inizio + i, sampleOffset);
        r[k++] = outputValue;
        sampleOffset += cyclesPerSample - 1024;
        i++;
    }
    return k;
}

bool SincResampler::input(int32_t input)
{
    int32_t r;

    return inputBlocco(&input, 1, &r) != 0;
}

void SincResampler::reset()
{
    std::fill(std::begin(sample), std::end(sample), 0);
    std::fill(std::begin(corti), std::end(corti), static_cast<int16_t>(0));
    posto = firN + 1;
    fuori = 0;
    sampleOffset = 0;
    outputValue = 0;
}

void SincResampler::perLoStato()
{
    const int storia = firN + 1;
    std::unique_ptr<int32_t[]> t(new int32_t[storia]);

    for (int i = 0; i < storia; i++)
        t[i] = fuori != 0 ? sample[posto - storia + i] : corti[posto - storia + i];
    std::fill(std::begin(sample), std::end(sample), 0);
    for (int i = 0; i < storia; i++)
        sample[i] = sample[i + RINGSIZE] = t[i];
    sampleIndex = storia & (RINGSIZE - 1);
    for (int i = 0; i < storia; i++)
        corti[i] = static_cast<int16_t>(t[i]);
    posto = storia;
}

void SincResampler::dalloStato()
{
    const int storia = firN + 1;
    std::unique_ptr<int32_t[]> t(new int32_t[storia]);

    fuori = 0;
    for (int i = 0; i < storia; i++)
        t[i] = sample[sampleIndex + RINGSIZE - storia + i];
    for (int i = 0; i < storia; i++)
    {
        sample[i] = t[i];
        corti[i] = static_cast<int16_t>(t[i]);
        if (t[i] != corti[i])
            fuori = storia + 1;
    }
    posto = storia;
}

} // namespace reSIDfp
