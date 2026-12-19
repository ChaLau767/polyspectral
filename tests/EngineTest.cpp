// Polyspectral — tests of the analysis engine, without JUCE (run by the automatic build)
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Engine.h"
#include <complex>
#include <cstdio>
#include <random>

using namespace polyspectral;

static int failures = 0;
static void check (bool ok, const char* what, double value)
{
    std::printf ("%s  %s (%.2f)\n", ok ? "ok  " : "FAIL", what, value);
    if (! ok) ++failures;
}

// A plain radix-2 FFT, only for the tests (the plugin uses JUCE's).
static void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2.0 * 3.14159265358979323846 / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

static std::vector<float> spectrumOf (const std::vector<float>& x)
{
    std::vector<std::complex<double>> a ((size_t) fftSize);
    const auto& w = hannWindow();
    for (int i = 0; i < fftSize; ++i) a[(size_t) i] = x[(size_t) i] * w[(size_t) i];
    fft (a);
    std::vector<float> p ((size_t) numBins);
    for (int k = 0; k < numBins; ++k) p[(size_t) k] = magnitudeToPower ((float) std::abs (a[(size_t) k]));
    return p;
}

static constexpr double sr = 48000.0;
static constexpr double binHz = sr / fftSize;
static constexpr double twoPi = 6.28318530717958647692;

// a harmonic tone: amplitudes 1/h, a little noise underneath
static void addTone (std::vector<float>& x, double f0, int harmonics, double level)
{
    for (int h = 1; h <= harmonics && f0 * h < sr / 2.2; ++h)
        for (int i = 0; i < fftSize; ++i)
            x[(size_t) i] += (float) (level / h * std::sin (twoPi * f0 * h * i / sr + 0.3 * h));
}
static void addNoise (std::vector<float>& x, double level)
{
    std::mt19937 rng (7);
    std::normal_distribution<float> n (0.0f, 1.0f);
    for (auto& v : x) v += (float) level * n (rng);
}
static float dbAt (const std::vector<float>& p, double f)
{
    const int k = (int) std::lround (f / binHz);
    float m = 0.0f;
    for (int j = k - 2; j <= k + 2; ++j) m = std::max (m, p[(size_t) j]);
    return toDb (m);
}

int main()
{
    // a full-scale sine reads 0 dB at its peak bin
    {
        std::vector<float> x ((size_t) fftSize, 0.0f);
        for (int i = 0; i < fftSize; ++i) x[(size_t) i] = (float) std::sin (twoPi * 1000.0 * i / sr);
        const auto p = spectrumOf (x);
        auto peaks = findPeaks ([&] { static std::vector<float> d; d.resize (p.size()); for (size_t k = 0; k < p.size(); ++k) d[k] = toDb (p[k]); return d.data(); }(), numBins, binHz);
        check (peaks.size() == 1 && std::abs (peaks[0].db) < 1.6f, "full-scale 1 kHz sine near 0 dB", peaks.empty() ? -999 : peaks[0].db);
        check (! peaks.empty() && std::abs (peaks[0].freq - 1000.0) < 1.0, "its frequency refined to within 1 Hz", peaks.empty() ? 0 : peaks[0].freq);

        LogGrid g; g.build (600, 20.0, 20000.0);
        std::vector<float> c (600);
        g.map (p.data(), numBins, binHz, 0.0, c.data());
        int near = 0; for (int i = 0; i < 600; ++i) if (std::abs (g.frequency (i) - 1000.0) < std::abs (g.frequency (near) - 1000.0)) near = i;
        check (std::abs (c[(size_t) near]) < 2.0f, "the unsmoothed curve keeps the peak height", c[(size_t) near]);
        g.map (p.data(), numBins, binHz, 1.0 / 3.0, c.data());
        check (c[(size_t) near] < -6.0f, "third-octave smoothing spreads it", c[(size_t) near]);
    }

    // loudness: a 1 kHz sine at amplitude 0.1 on both channels is -20 LUFS
    {
        LoudnessMeter m; m.prepare (sr);
        std::vector<float> x (48000);
        for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (0.1 * std::sin (twoPi * 1000.0 * (double) i / sr));
        for (int r = 0; r < 4; ++r) m.process (x.data(), x.data(), (int) x.size());
        check (std::abs (m.momentary() + 20.0f) < 0.3f, "stereo 1 kHz sine at -20 dBFS: -20 LUFS momentary", m.momentary());
        check (std::abs (m.shortTerm() + 20.0f) < 0.3f, "and short-term", m.shortTerm());
        LoudnessMeter mono; mono.prepare (sr);
        for (int r = 0; r < 4; ++r) mono.process (x.data(), nullptr, (int) x.size());
        check (std::abs (mono.momentary() + 23.01f) < 0.3f, "the same sine on one channel: 3 dB less", mono.momentary());
    }

    // deharmonization of one harmonic tone
    {
        std::vector<float> x ((size_t) fftSize, 0.0f);
        addTone (x, 220.0, 20, 0.5);
        addNoise (x, 0.0005);
        auto p = spectrumOf (x);
        const float before2 = dbAt (p, 440.0), before3 = dbAt (p, 660.0), before1 = dbAt (p, 220.0);
        DeharmSettings s;
        auto peaks = deharmonize (p, binHz, s);
        const float after1 = dbAt (p, 220.0), after2 = dbAt (p, 440.0), after3 = dbAt (p, 660.0), after10 = dbAt (p, 2200.0);
        check (std::abs (after1 - before1) < 0.5f, "the fundamental stays", after1 - before1);
        check (before2 - after2 > 25.0f, "the 2nd harmonic goes down", before2 - after2);
        check (before3 - after3 > 25.0f, "the 3rd harmonic goes down", before3 - after3);
        check (after10 < after1 - 40.0f, "the 10th harmonic too", after1 - after10);
        int fundamentals = 0; double f = 0;
        for (auto& pk : peaks) if (pk.harmonics > 0) { ++fundamentals; f = pk.freq; }
        check (fundamentals == 1 && std::abs (f - 220.0) < 1.0, "one fundamental found, at 220 Hz", f);

        // half the amount: half the drop in dB
        std::vector<float> q = spectrumOf (x);
        s.amount = 0.5f;
        deharmonize (q, binHz, s);
        const float half = before2 - dbAt (q, 440.0);
        check (half > 0.35f * (before2 - after2) && half < 0.65f * (before2 - after2), "amount 50 %: about half the drop", half);
    }

    // two unrelated tones (a tritone apart) keep both fundamentals; a chord tone that is an
    // octave of the lower one becomes its harmonic (as in any deharmonizer)
    {
        std::vector<float> x ((size_t) fftSize, 0.0f);
        addTone (x, 196.0, 12, 0.3);
        addTone (x, 277.18, 12, 0.3);
        addNoise (x, 0.0005);
        auto p = spectrumOf (x);
        DeharmSettings s;
        auto peaks = deharmonize (p, binHz, s);
        std::vector<double> fs;
        for (auto& pk : peaks) if (pk.harmonics > 0) fs.push_back (pk.freq);
        const bool both = fs.size() == 2 && std::abs (fs[0] - 196.0) < 1.5 && std::abs (fs[1] - 277.18) < 1.5;
        check (both, "two tones a tritone apart: two fundamentals", (double) fs.size());
        check (dbAt (p, 196.0 * 3) < dbAt (p, 196.0) - 30.0f && dbAt (p, 277.18 * 2) < dbAt (p, 277.18) - 30.0f,
               "each loses its own harmonics", dbAt (p, 196.0) - dbAt (p, 588.0));
    }

    // noise alone: deharmonization changes little
    {
        std::vector<float> x ((size_t) fftSize, 0.0f);
        addNoise (x, 0.05);
        auto p = spectrumOf (x);
        double before = 0, after = 0;
        for (auto v : p) before += v;
        deharmonize (p, binHz, DeharmSettings {});
        for (auto v : p) after += v;
        const double change = 10.0 * std::log10 (before / after);
        check (change < 1.5, "white noise keeps its energy (dB lost)", change);
    }

    // collisions
    {
        LogGrid g; g.build (200, 20.0, 20000.0);
        std::vector<float> a (200, -100.0f), b (200, -100.0f), c (200, -100.0f);
        for (int i = 0; i < 200; ++i)
        {
            const double f = g.frequency (i);
            if (f > 60 && f < 150) { a[(size_t) i] = -20.0f; b[(size_t) i] = -22.0f; }   // kick and bass
            if (f > 2000 && f < 4000) { a[(size_t) i] = -30.0f; c[(size_t) i] = -55.0f; }   // far apart in level
        }
        std::vector<CollisionPoint> out;
        std::vector<float> pairs;
        CollisionSettings s;
        findCollisions ({ a.data(), b.data(), c.data() }, 200, s, 0, out, &pairs);
        float low = 0, high = 0;
        for (int i = 0; i < 200; ++i)
        {
            if (g.frequency (i) > 70 && g.frequency (i) < 140) low = std::max (low, out[(size_t) i].strength);
            if (g.frequency (i) > 2000 && g.frequency (i) < 4000) high = std::max (high, out[(size_t) i].strength);
        }
        check (low > 0.6f, "two tracks 2 dB apart around 100 Hz collide", low);
        check (high == 0.0f, "25 dB apart: no collision", high);
        check (pairs[1] > 0.0f && pairs[2] == 0.0f, "the pair score names track 2, not 3", pairs[1]);
        findCollisions ({ a.data(), b.data(), c.data() }, 200, s, -1, out, &pairs);
        float any = 0; for (auto& o : out) any = std::max (any, o.strength);
        check (any > 0.6f && pairs[1] == pairs[3], "any-two mode finds it too, symmetrically", any);
    }

    std::printf (failures == 0 ? "\nall engine tests passed\n" : "\n%d engine tests failed\n", failures);
    return failures == 0 ? 0 : 1;
}
