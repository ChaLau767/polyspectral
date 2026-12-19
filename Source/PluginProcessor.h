// Polyspectral — the plugin
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Hub.h"
#include "Parameters.h"
#include "ReaperLink.h"
#include "Viewer.h"

class PolyspectralProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    PolyspectralProcessor();
    ~PolyspectralProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Polyspectral"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void updateTrackProperties (const TrackProperties&) override;
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &reaper; }

    polyspectral::ViewSettings viewSettings() const;
    polyspectral::Hub& getHub() { return *hub; }
    int feedId() const { return feed->id; }

    juce::AudioProcessorValueTreeState params;
    polyspectral::Lang language = polyspectral::Lang::es;
    bool noteAxis = false;   // frequency axis in notes instead of Hz

private:
    void timerCallback() override;
    float value (const char* id) const;

    juce::SharedResourcePointer<polyspectral::Hub> hub;
    std::shared_ptr<polyspectral::Feed> feed;
    ReaperLink reaper;
    juce::SpinLock trackLock;
    TrackProperties hostTrack;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PolyspectralProcessor)
};
