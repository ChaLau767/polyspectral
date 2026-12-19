// Polyspectral — analysis engine (no JUCE: tested on its own)
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Everything here works on plain arrays:
//  - LoudnessMeter: ITU-R BS.1770 / EBU R128 momentary and short-term loudness.
//  - Peaks and deharmonization: finds the spectral peaks, groups them into harmonic series
//    and lowers every harmonic down to the floor around it, so that only fundamentals remain.
//  - LogGrid: turns a linear FFT power spectrum into a curve on a logarithmic frequency axis,
//    with optional fractional-octave smoothing.
//  - Collisions: where two or more tracks are strong and close in level at the same frequency.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace polyspectral
{

constexpr int fftOrder = 13;
constexpr int fftSize = 1 << fftOrder;   // 8192: 5.9 Hz per bin at 48 kHz
constexpr int numBins = fftSize / 2 + 1;
constexpr int hopSize = fftSize / 4;     // 75 % overlap
constexpr float silenceDb = -200.0f;

inline float toDb (float power) { return power > 1.0e-20f ? 10.0f * std::log10 (power) : silenceDb; }
inline float fromDb (float db)  { return std::pow (10.0f, db * 0.1f); }

// Hann window and the scale that makes a full-scale sine read 0 dB at its peak bin.
inline const std::vector<float>& hannWindow()
{
    static const std::vector<float> w = [] {
        std::vector<float> v ((size_t) fftSize);
        for (int i = 0; i < fftSize; ++i)
            v[(size_t) i] = 0.5f - 0.5f * (float) std::cos (2.0 * 3.14159265358979323846 * i / fftSize);
        return v;
    }();
    return w;
}
inline float magnitudeToPower (float magnitude)
{
    const float a = magnitude / (fftSize * 0.25f);   // Hann coherent gain is 0.5, one-sided spectrum ×2
    return a * a;
}

//==============================================================================
// Loudness (BS.1770-4): K-weighting, 100 ms blocks, momentary (400 ms) and short-term (3 s).
class LoudnessMeter
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const double pi = 3.14159265358979323846;
        {   // high shelf (head), as in libebur128
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (pi * f0 / sr), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            shelf = { (Vh + Vb * K / Q + K * K) / a0, 2.0 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0,
                      2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0 };
        }
        {   // high pass (RLB)
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (pi * f0 / sr), a0 = 1.0 + K / Q + K * K;
            highPass = { 1.0, -2.0, 1.0, 2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0 };
        }
        blockLength = std::max (1, (int) std::lround (sr * 0.1));
        reset();
    }

    void reset()
    {
        for (auto& c : state) c = {};
        blockSum = 0.0; blockCount = 0; blocksFilled = 0; blockIndex = 0;
        blocks.fill (0.0);
    }

    // channels: 1 or 2 (a mono track counts once, as the standard asks)
    void process (const float* left, const float* right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            double e = weigh (0, left[i]);
            if (right != nullptr) e += weigh (1, right[i]);
            blockSum += e;
            if (++blockCount >= blockLength)
            {
                blocks[(size_t) blockIndex] = blockSum / blockLength;
                blockIndex = (blockIndex + 1) % (int) blocks.size();
                blocksFilled = std::min (blocksFilled + 1, (int) blocks.size());
                blockSum = 0.0; blockCount = 0;
            }
        }
    }

    float momentary() const { return over (4); }
    float shortTerm() const { return over (30); }

private:
    struct Biquad { double b0, b1, b2, a1, a2; };
    struct State { double x1 = 0, x2 = 0, y1 = 0, y2 = 0, u1 = 0, u2 = 0, z1 = 0, z2 = 0; };

    double weigh (int ch, float in)
    {
        auto& s = state[(size_t) ch];
        const double x = in;
        const double y = shelf.b0 * x + shelf.b1 * s.x1 + shelf.b2 * s.x2 - shelf.a1 * s.y1 - shelf.a2 * s.y2;
        s.x2 = s.x1; s.x1 = x; s.y2 = s.y1; s.y1 = y;
        const double z = highPass.b0 * y + highPass.b1 * s.u1 + highPass.b2 * s.u2 - highPass.a1 * s.z1 - highPass.a2 * s.z2;
        s.u2 = s.u1; s.u1 = y; s.z2 = s.z1; s.z1 = z;
        return z * z;
    }

    float over (int count) const
    {
        if (blocksFilled == 0) return silenceDb;
        count = std::min (count, blocksFilled);
        double sum = 0.0;
        for (int k = 1; k <= count; ++k)
            sum += blocks[(size_t) ((blockIndex - k + (int) blocks.size()) % (int) blocks.size())];
        const double mean = sum / count;
        return mean > 1.0e-15 ? (float) (-0.691 + 10.0 * std::log10 (mean)) : silenceDb;
    }

    double sr = 48000.0;
    Biquad shelf {}, highPass {};
    std::array<State, 2> state {};
    std::array<double, 30> blocks {};
    double blockSum = 0.0;
    int blockLength = 4800, blockCount = 0, blocksFilled = 0, blockIndex = 0;
};

//==============================================================================
// Spectral peaks
struct Peak
{
    int bin = 0;
    double freq = 0.0;          // refined by parabolic interpolation
    float db = silenceDb;
    int left = 0, right = 0;    // the slopes around the peak go down to these bins
    float floorDb = silenceDb;  // the higher of the two edges
    float salience = 0.0f;      // dB above the mean level around it (about a quarter of an octave)
    int harmonicOf = -1;        // index of its fundamental; -1 not a harmonic, -2 beyond the harmonics searched
    int harmonicNumber = 0;
    int harmonics = 0;          // as a fundamental: how many of its harmonics were found
};

// dB: one value per bin (numBins values). Peaks come out sorted by frequency.
inline std::vector<Peak> findPeaks (const float* dB, int bins, double binHz, double minFreq = 20.0,
                                    float rangeDb = 90.0f, float minProminence = 6.0f, int maxPeaks = 400)
{
    std::vector<Peak> peaks;
    float top = silenceDb;
    for (int k = 1; k < bins - 1; ++k) top = std::max (top, dB[k]);
    if (top <= silenceDb + 1.0f) return peaks;
    const int first = std::max (2, (int) std::ceil (minFreq / binHz));

    for (int k = first; k < bins - 2; ++k)
    {
        const float v = dB[k];
        if (v < top - rangeDb || ! (v > dB[k - 1] && v >= dB[k + 1])) continue;
        int l = k; while (l > 1 && dB[l - 1] <= dB[l]) --l;
        int r = k; while (r < bins - 2 && dB[r + 1] <= dB[r]) ++r;
        const float edge = std::max (dB[l], dB[r]);
        if (v - edge < minProminence) continue;

        Peak p;
        p.bin = k; p.db = v; p.left = l; p.right = r; p.floorDb = edge;
        const float a = dB[k - 1], b = v, c = dB[k + 1];
        const float den = a - 2.0f * b + c;
        const float delta = std::abs (den) > 1.0e-9f ? std::clamp (0.5f * (a - c) / den, -0.5f, 0.5f) : 0.0f;
        p.freq = (k + delta) * binHz;
        p.db = b - 0.25f * (a - c) * delta;
        peaks.push_back (p);
    }

    // how much each peak stands out from what surrounds it (noise has many small peaks):
    // its height above the mean level in dB of the bins around it
    std::vector<double> sum ((size_t) bins + 1, 0.0);
    for (int k = 0; k < bins; ++k) sum[(size_t) k + 1] = sum[(size_t) k] + std::max (dB[k], top - 160.0f);
    for (auto& p : peaks)
    {
        const int w = std::max (8, (int) (p.bin * 0.12));
        const int a = std::max (1, p.bin - w), b = std::min (bins - 1, p.bin + w);
        p.salience = p.db - (float) ((sum[(size_t) b + 1] - sum[(size_t) a]) / (b - a + 1));
    }
    if ((int) peaks.size() > maxPeaks)
    {
        std::nth_element (peaks.begin(), peaks.begin() + maxPeaks, peaks.end(), [] (const Peak& x, const Peak& y) { return x.db > y.db; });
        peaks.resize ((size_t) maxPeaks);
        std::sort (peaks.begin(), peaks.end(), [] (const Peak& x, const Peak& y) { return x.freq < y.freq; });
    }
    return peaks;
}

struct DeharmSettings
{
    float amount = 1.0f;         // 0: nothing changes, 1: harmonics go down to the floor around them
    float toleranceCents = 25.0f;
    int maxHarmonic = 32;
    float maxAboveFundamental = 20.0f;   // a harmonic may be this much louder than its fundamental
    double minFundamental = 25.0;
    float fundamentalSalience = 15.0f;   // how much a fundamental must stand out from its surroundings
    float harmonicSalience = 8.0f;       // and a harmonic
};

// Groups the peaks into harmonic series, lowest first: every salient peak that is not yet explained
// by a lower one is tried as a fundamental, and the peaks near its multiples become its harmonics.
// A series needs one of the 2nd to 4th harmonics and a second one, or a very well tuned 2nd or
// 3rd, to count. Peaks on the series beyond maxHarmonic are left as they are, but they are not
// taken for fundamentals either (harmonicOf = -2).
inline void groupHarmonics (std::vector<Peak>& peaks, double binHz, const DeharmSettings& s)
{
    if (peaks.empty()) return;
    const double ratio = std::pow (2.0, s.toleranceCents / 1200.0) - 1.0;
    const double top = peaks.back().freq + binHz;
    auto nearest = [&] (size_t from, double target, float maxDb, bool needSalient) {
        const double tol = std::max (target * ratio, binHz);
        auto it = std::lower_bound (peaks.begin() + (long) from, peaks.end(), target - tol,
                                    [] (const Peak& p, double v) { return p.freq < v; });
        int best = -1; double bestDist = tol;
        for (; it != peaks.end() && it->freq <= target + tol; ++it)
        {
            const double d = std::abs (it->freq - target);
            if (d <= bestDist && it->harmonicOf == -1 && it->db <= maxDb
                && (! needSalient || it->salience >= s.harmonicSalience))
            { best = (int) (it - peaks.begin()); bestDist = d; }
        }
        return best;
    };

    std::vector<std::pair<int, int>> found;   // peak, harmonic number
    for (size_t i = 0; i < peaks.size(); ++i)
    {
        auto& f = peaks[i];
        if (f.harmonicOf != -1 || f.freq < s.minFundamental || f.salience < s.fundamentalSalience) continue;
        found.clear();
        bool low = false;
        float bestLowCents = 1.0e9f;
        for (int h = 2; h <= s.maxHarmonic && f.freq * h <= top; ++h)
        {
            const int best = nearest (i + 1, f.freq * h, f.db + s.maxAboveFundamental, true);
            if (best < 0) continue;
            found.push_back ({ best, h });
            if (h <= 4) low = true;
            if (h <= 3)
                bestLowCents = std::min (bestLowCents, (float) std::abs (1200.0 * std::log2 (peaks[(size_t) best].freq / (f.freq * h))));
        }
        const bool series = (low && found.size() >= 2) || (found.size() == 1 && bestLowCents < 10.0f);
        if (! series) continue;
        for (auto [j, h] : found) { peaks[(size_t) j].harmonicOf = (int) i; peaks[(size_t) j].harmonicNumber = h; }
        f.harmonics = (int) found.size();
        for (int h = s.maxHarmonic + 1; h <= 96 && f.freq * h <= top; ++h)
        {
            const int j = nearest (i + 1, f.freq * h, f.db + s.maxAboveFundamental, false);
            if (j >= 0) peaks[(size_t) j].harmonicOf = -2;
        }
    }
}

// Lowers every harmonic (in power, bin by bin) toward the floor around it. Returns the peaks,
// with harmonicOf / harmonics filled in, so the caller can show the fundamentals.
inline std::vector<Peak> deharmonize (std::vector<float>& power, double binHz, const DeharmSettings& s)
{
    const int bins = (int) power.size();
    std::vector<float> dB ((size_t) bins);
    for (int k = 0; k < bins; ++k) dB[(size_t) k] = toDb (power[(size_t) k]);
    auto peaks = findPeaks (dB.data(), bins, binHz);
    if (peaks.size() < 2) return peaks;
    groupHarmonics (peaks, binHz, s);
    if (s.amount <= 0.0f) return peaks;

    for (const auto& p : peaks)
    {
        if (p.harmonicOf < 0) continue;
        for (int k = p.left; k <= p.right; ++k)
        {
            const float above = dB[(size_t) k] - p.floorDb;
            if (above <= 0.0f) continue;
            power[(size_t) k] = fromDb (dB[(size_t) k] - s.amount * above);
        }
    }
    return peaks;
}

//==============================================================================
// From linear bins to a logarithmic frequency axis.
class LogGrid
{
public:
    void build (int points, double fMin, double fMax)
    {
        n = std::max (2, points); lo = fMin; hi = fMax;
        freqs.resize ((size_t) n);
        for (int i = 0; i < n; ++i) freqs[(size_t) i] = lo * std::pow (hi / lo, (double) i / (n - 1));
    }

    int size() const { return n; }
    double frequency (int i) const { return freqs[(size_t) i]; }
    double minFreq() const { return lo; }
    double maxFreq() const { return hi; }
    double position (double f) const { return std::log (f / lo) / std::log (hi / lo); }   // 0..1

    // smoothingOct = 0: each point shows the strongest bin under it (peaks keep their height);
    // otherwise the mean power over a band that wide (fractional-octave smoothing).
    void map (const float* power, int bins, double binHz, double smoothingOct, float* outDb) const
    {
        const double step = std::log2 (hi / lo) / (n - 1);
        const double half = 0.5 * std::max (smoothingOct, step);
        if (smoothingOct > 0.0)
        {
            prefix.resize ((size_t) bins + 1);
            prefix[0] = 0.0;
            for (int k = 0; k < bins; ++k) prefix[(size_t) k + 1] = prefix[(size_t) k] + power[k];
        }
        for (int i = 0; i < n; ++i)
        {
            const double f = freqs[(size_t) i];
            const double bLo = f * std::pow (2.0, -half) / binHz, bHi = f * std::pow (2.0, half) / binHz;
            int k0 = (int) std::ceil (bLo), k1 = (int) std::floor (bHi);
            k0 = std::clamp (k0, 1, bins - 1); k1 = std::clamp (k1, 1, bins - 1);
            float p;
            if (k1 < k0)
            {   // narrower than a bin: interpolate between the two bins around it
                const double b = std::clamp (f / binHz, 1.0, (double) bins - 2.0);
                const int k = (int) b;
                const double t = b - k;
                p = (float) ((1.0 - t) * power[k] + t * power[k + 1]);
            }
            else if (smoothingOct > 0.0)
                p = (float) ((prefix[(size_t) k1 + 1] - prefix[(size_t) k0]) / (k1 - k0 + 1));
            else
            {
                p = 0.0f;
                for (int k = k0; k <= k1; ++k) p = std::max (p, power[k]);
            }
            outDb[i] = toDb (p);
        }
    }

private:
    int n = 2;
    double lo = 20.0, hi = 20000.0;
    std::vector<double> freqs;
    mutable std::vector<double> prefix;
};

//==============================================================================
// Collisions: curves are dB on the same grid, one per track.
struct CollisionSettings
{
    float thresholdDb = -60.0f;   // below this a track does not count
    float rangeDb = 9.0f;         // two tracks collide when they are this close in level
};

struct CollisionPoint
{
    float strength = 0.0f;   // 0..1
    int a = -1, b = -1;      // the two tracks
};

// focus >= 0: only collisions of that track with the others. focus < 0: any two tracks.
// pairScore (optional, tracks × tracks): accumulates how much each pair collides.
inline void findCollisions (const std::vector<const float*>& curves, int points, const CollisionSettings& s,
                            int focus, std::vector<CollisionPoint>& out, std::vector<float>* pairScore = nullptr)
{
    const int t = (int) curves.size();
    out.assign ((size_t) points, {});
    if (pairScore != nullptr) pairScore->assign ((size_t) (t * t), 0.0f);
    if (t < 2) return;

    auto strength = [&] (float x, float y) {
        const float diff = std::abs (x - y);
        if (diff >= s.rangeDb) return 0.0f;
        const float presence = std::clamp ((std::min (x, y) - s.thresholdDb) / 18.0f, 0.0f, 1.0f);
        return (1.0f - diff / s.rangeDb) * presence;
    };

    for (int i = 0; i < points; ++i)
    {
        auto& o = out[(size_t) i];
        if (focus >= 0 && focus < t)
        {
            const float f = curves[(size_t) focus][i];
            if (f < s.thresholdDb) continue;
            for (int j = 0; j < t; ++j)
            {
                if (j == focus) continue;
                const float v = strength (f, curves[(size_t) j][i]);
                if (pairScore != nullptr && v > 0.0f) (*pairScore)[(size_t) (focus * t + j)] += v;
                if (v > o.strength) { o.strength = v; o.a = focus; o.b = j; }
            }
        }
        else
        {
            int first = -1, second = -1;
            for (int j = 0; j < t; ++j)
            {
                const float v = curves[(size_t) j][i];
                if (first < 0 || v > curves[(size_t) first][i]) { second = first; first = j; }
                else if (second < 0 || v > curves[(size_t) second][i]) second = j;
            }
            const float v = strength (curves[(size_t) first][i], curves[(size_t) second][i]);
            if (v > 0.0f) { o.strength = v; o.a = first; o.b = second; }
            if (pairScore != nullptr)
                for (int a = 0; a < t; ++a)
                    for (int b = a + 1; b < t; ++b)
                    {
                        const float w = strength (curves[(size_t) a][i], curves[(size_t) b][i]);
                        if (w > 0.0f) { (*pairScore)[(size_t) (a * t + b)] += w; (*pairScore)[(size_t) (b * t + a)] += w; }
                    }
        }
    }
}

//==============================================================================
// Note names: MIDI 60 is C4 / Do4, as in REAPER.
inline double frequencyToMidi (double f) { return 69.0 + 12.0 * std::log2 (f / 440.0); }

} // namespace polyspectral
