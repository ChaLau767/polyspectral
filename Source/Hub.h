// Polyspectral — how the instances find each other
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Every Polyspectral the host loads lives in the same plugin binary, so they can share one Hub
// (a SharedResourcePointer: made with the first instance, gone with the last). Each instance
// registers a Feed there:
//  - its audio thread only copies samples into the Feed's lock-free buffer (real-time safe);
//  - the Hub's single analysis thread turns them into spectra and loudness, every 2048 samples,
//    and keeps the last frames of every Feed, stamped with their place on the timeline;
//  - any open window reads the frames of all the Feeds and draws them together.
// Only instances of the same format (all VST3, or all CLAP) and in the same process see each other.

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_graphics/juce_graphics.h>
#include "Engine.h"

namespace polyspectral
{

struct Frame
{
    std::int64_t seq = -1;
    std::int64_t position = -1;   // the timeline position of its last sample, -1 when stopped
    double wallTime = 0.0;        // when it was made (ms, Time::getMillisecondCounterHiRes)
    double sampleRate = 48000.0;
    float momentary = silenceDb, shortTerm = silenceDb, peakDb = silenceDb;
    std::array<float, numBins> power {};
};

struct Identity
{
    juce::String name;            // from the host; empty: the window names it "Track n"
    juce::Colour colour;          // from the host; transparent: the window picks one
    int trackNumber = 0;          // from REAPER, to list the tracks in its order (0 unknown)
};

class Feed
{
public:
    explicit Feed (int id);

    const int id;

    // audio thread
    void prepare (double sampleRate, int channels);
    void push (const float* left, const float* right, int n, std::int64_t position, bool playing) noexcept;

    // message thread
    void setIdentity (const Identity&);
    Identity identity() const;
    std::int64_t latestSeq() const;
    bool frameInfo (std::int64_t seq, std::int64_t& position, double& wallTime) const;   // false: gone or not yet
    bool readFrame (std::int64_t seq, Frame& out) const;
    std::int64_t oldestSeq() const;

    // analysis thread
    void analyse (juce::dsp::FFT&, std::vector<float>& scratch);

    static constexpr int ringSize = 24;   // about a second of frames at 48 kHz

private:
    static constexpr int fifoSize = 1 << 16;
    juce::AbstractFifo fifo { fifoSize };
    juce::AudioBuffer<float> fifoAudio { 2, fifoSize };
    std::vector<std::int64_t> fifoPosition = std::vector<std::int64_t> ((size_t) fifoSize, -1);
    std::atomic<double> rate { 48000.0 };
    std::atomic<bool> stereo { true };
    std::atomic<int> generation { 0 };    // changes on prepare: the analysis starts over

    // analysis thread only
    int seenGeneration = -1;
    std::vector<float> history = std::vector<float> ((size_t) fftSize, 0.0f);   // mono, circular
    int historyPos = 0, sinceLastFrame = 0;
    std::int64_t lastPosition = -1;
    float peakSinceFrame = 0.0f;
    LoudnessMeter loudness;

    mutable juce::SpinLock frameLock;
    std::vector<Frame> ring = std::vector<Frame> ((size_t) ringSize);
    std::int64_t nextSeq = 0;

    mutable juce::SpinLock identityLock;
    Identity ident;
};

class Hub : private juce::Thread
{
public:
    Hub();
    ~Hub() override;

    std::shared_ptr<Feed> join();
    void leave (const std::shared_ptr<Feed>&);
    std::vector<std::shared_ptr<Feed>> feeds() const;   // in track order
    int count() const;

private:
    void run() override;

    mutable juce::CriticalSection lock;
    std::vector<std::shared_ptr<Feed>> list;
    int nextId = 1;
};

} // namespace polyspectral
