// Polyspectral — how the instances find each other
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Hub.h"

namespace polyspectral
{

Feed::Feed (int i) : id (i)
{
    loudness.prepare (48000.0);
}

void Feed::prepare (double sampleRate, int channels)
{
    rate.store (sampleRate > 0.0 ? sampleRate : 48000.0);
    stereo.store (channels > 1);
    generation.fetch_add (1);   // the analysis thread drops what was waiting and starts over
}

void Feed::push (const float* left, const float* right, int n, std::int64_t position, bool playing) noexcept
{
    int s1, n1, s2, n2;
    fifo.prepareToWrite (n, s1, n1, s2, n2);   // when the analysis falls behind, the newest samples are dropped
    auto copy = [&] (int start, int count, int offset) {
        if (count <= 0) return;
        std::memcpy (fifoAudio.getWritePointer (0, start), left + offset, sizeof (float) * (size_t) count);
        std::memcpy (fifoAudio.getWritePointer (1, start), (right != nullptr ? right : left) + offset, sizeof (float) * (size_t) count);
        for (int i = 0; i < count; ++i)
            fifoPosition[(size_t) (start + i)] = playing && position >= 0 ? position + offset + i : -1;
    };
    copy (s1, n1, 0);
    copy (s2, n2, n1);
    fifo.finishedWrite (n1 + n2);
}

void Feed::setIdentity (const Identity& i)
{
    const juce::SpinLock::ScopedLockType sl (identityLock);
    ident = i;
}

Identity Feed::identity() const
{
    const juce::SpinLock::ScopedLockType sl (identityLock);
    return ident;
}

std::int64_t Feed::latestSeq() const
{
    const juce::SpinLock::ScopedLockType sl (frameLock);
    return nextSeq - 1;
}

std::int64_t Feed::oldestSeq() const
{
    const juce::SpinLock::ScopedLockType sl (frameLock);
    return std::max<std::int64_t> (0, nextSeq - ringSize);
}

bool Feed::frameInfo (std::int64_t seq, std::int64_t& position, double& wallTime) const
{
    const juce::SpinLock::ScopedLockType sl (frameLock);
    const auto& f = ring[(size_t) (seq % ringSize)];
    if (seq < 0 || f.seq != seq) return false;
    position = f.position;
    wallTime = f.wallTime;
    return true;
}

bool Feed::readFrame (std::int64_t seq, Frame& out) const
{
    const juce::SpinLock::ScopedLockType sl (frameLock);
    const auto& f = ring[(size_t) (seq % ringSize)];
    if (seq < 0 || f.seq != seq) return false;
    out = f;
    return true;
}

void Feed::analyse (juce::dsp::FFT& fft, std::vector<float>& scratch)
{
    const int gen = generation.load();
    const double sr = rate.load();
    if (gen != seenGeneration)
    {
        seenGeneration = gen;
        std::fill (history.begin(), history.end(), 0.0f);
        historyPos = 0; sinceLastFrame = 0; peakSinceFrame = 0.0f;
        loudness.prepare (sr);
        fifo.finishedRead (fifo.getNumReady());
        return;
    }
    const bool twoChannels = stereo.load();
    const auto& window = hannWindow();

    int s1, n1, s2, n2;
    fifo.prepareToRead (fifo.getNumReady(), s1, n1, s2, n2);
    auto consume = [&] (int start, int count) {
        if (count <= 0) return;
        const float* l = fifoAudio.getReadPointer (0, start);
        const float* r = fifoAudio.getReadPointer (1, start);
        loudness.process (l, twoChannels ? r : nullptr, count);
        int done = 0;
        while (done < count)
        {
            const int chunk = std::min (count - done, hopSize - sinceLastFrame);
            for (int i = 0; i < chunk; ++i)
            {
                const float m = twoChannels ? 0.5f * (l[done + i] + r[done + i]) : l[done + i];
                history[(size_t) historyPos] = m;
                historyPos = (historyPos + 1) & (fftSize - 1);
                peakSinceFrame = std::max (peakSinceFrame, std::max (std::abs (l[done + i]), std::abs (r[done + i])));
            }
            done += chunk;
            sinceLastFrame += chunk;
            lastPosition = fifoPosition[(size_t) (start + done - 1)];
            if (sinceLastFrame < hopSize) break;
            sinceLastFrame = 0;

            // one frame: window the last fftSize samples, oldest first
            for (int i = 0; i < fftSize; ++i)
                scratch[(size_t) i] = history[(size_t) ((historyPos + i) & (fftSize - 1))] * window[(size_t) i];
            std::fill (scratch.begin() + fftSize, scratch.end(), 0.0f);
            fft.performFrequencyOnlyForwardTransform (scratch.data(), true);

            const juce::SpinLock::ScopedLockType sl (frameLock);
            auto& f = ring[(size_t) (nextSeq % ringSize)];
            f.seq = nextSeq++;
            f.position = lastPosition;
            f.wallTime = juce::Time::getMillisecondCounterHiRes();
            f.sampleRate = sr;
            f.momentary = loudness.momentary();
            f.shortTerm = loudness.shortTerm();
            f.peakDb = peakSinceFrame > 0.0f ? 20.0f * std::log10 (peakSinceFrame) : silenceDb;
            for (int k = 0; k < numBins; ++k) f.power[(size_t) k] = magnitudeToPower (scratch[(size_t) k]);
            peakSinceFrame = 0.0f;
        }
    };
    consume (s1, n1);
    consume (s2, n2);
    fifo.finishedRead (n1 + n2);
}

//==============================================================================
Hub::Hub() : juce::Thread ("Polyspectral analysis")
{
    startThread (juce::Thread::Priority::low);
}

Hub::~Hub()
{
    stopThread (2000);
}

std::shared_ptr<Feed> Hub::join()
{
    const juce::ScopedLock sl (lock);
    auto f = std::make_shared<Feed> (nextId++);
    list.push_back (f);
    return f;
}

void Hub::leave (const std::shared_ptr<Feed>& f)
{
    const juce::ScopedLock sl (lock);
    list.erase (std::remove (list.begin(), list.end(), f), list.end());
}

int Hub::count() const
{
    const juce::ScopedLock sl (lock);
    return (int) list.size();
}

std::vector<std::shared_ptr<Feed>> Hub::feeds() const
{
    std::vector<std::shared_ptr<Feed>> out;
    {
        const juce::ScopedLock sl (lock);
        out = list;
    }
    std::vector<std::pair<Identity, std::shared_ptr<Feed>>> keyed;
    for (auto& f : out) keyed.push_back ({ f->identity(), f });
    std::stable_sort (keyed.begin(), keyed.end(), [] (const auto& a, const auto& b) {
        const int ta = a.first.trackNumber > 0 ? a.first.trackNumber : 1 << 30;
        const int tb = b.first.trackNumber > 0 ? b.first.trackNumber : 1 << 30;
        return ta != tb ? ta < tb : a.second->id < b.second->id;
    });
    out.clear();
    for (auto& k : keyed) out.push_back (k.second);
    return out;
}

void Hub::run()
{
    juce::dsp::FFT fft (fftOrder);
    std::vector<float> scratch ((size_t) fftSize * 2, 0.0f);
    while (! threadShouldExit())
    {
        std::vector<std::shared_ptr<Feed>> now;
        {
            const juce::ScopedLock sl (lock);
            now = list;
        }
        for (auto& f : now)
        {
            if (threadShouldExit()) return;
            f->analyse (fft, scratch);
        }
        wait (8);
    }
}

} // namespace polyspectral
