// Polyspectral — the plugin
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace polyspectral;

PolyspectralProcessor::PolyspectralProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "Polyspectral", createLayout())
{
    feed = hub->join();
    startTimer (700);
}

PolyspectralProcessor::~PolyspectralProcessor()
{
    stopTimer();
    hub->leave (feed);
}

bool PolyspectralProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto in = layout.getMainInputChannelSet(), out = layout.getMainOutputChannelSet();
    if (in.isDisabled() || out.isDisabled() || in.size() != out.size()) return false;
    return out.size() >= 1 && out.size() <= 64;
}

void PolyspectralProcessor::prepareToPlay (double sampleRate, int)
{
    feed->prepare (sampleRate, getTotalNumInputChannels());
}

void PolyspectralProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int inputs = getTotalNumInputChannels();
    for (int ch = inputs; ch < getTotalNumOutputChannels(); ++ch) buffer.clear (ch, 0, n);
    if (n == 0 || inputs == 0) return;

    std::int64_t position = -1;
    bool playing = false;
    if (auto* head = getPlayHead())
        if (auto info = head->getPosition())
        {
            playing = info->getIsPlaying() || info->getIsRecording();
            if (auto t = info->getTimeInSamples()) position = *t;
        }
    // the audio goes through untouched: only a copy is analysed (the first two channels)
    feed->push (buffer.getReadPointer (0), inputs > 1 ? buffer.getReadPointer (1) : nullptr, n, position, playing);
}

void PolyspectralProcessor::updateTrackProperties (const TrackProperties& p)
{
    const juce::SpinLock::ScopedLockType sl (trackLock);
    hostTrack = p;
}

void PolyspectralProcessor::timerCallback()
{
    Identity id;
    if (reaper.available())
    {
        id.name = reaper.trackName();
        id.colour = reaper.trackColour();
        id.trackNumber = reaper.trackNumber();
        if (id.trackNumber < 0 && id.name.isEmpty()) id.name = "MASTER";
    }
    if (id.name.isEmpty() || id.colour.isTransparent())
    {
        const juce::SpinLock::ScopedLockType sl (trackLock);
        if (id.name.isEmpty() && hostTrack.name.has_value()) id.name = *hostTrack.name;
        if (id.colour.isTransparent() && hostTrack.colour.has_value()) id.colour = *hostTrack.colour;
    }
    feed->setIdentity (id);
}

float PolyspectralProcessor::value (const char* id) const
{
    if (auto* p = params.getRawParameterValue (id)) return p->load();
    return 0.0f;
}

ViewSettings PolyspectralProcessor::viewSettings() const
{
    ViewSettings s;
    s.responseMs = value ("response");
    s.tilt = value ("tilt");
    s.smoothing = juce::roundToInt (value ("smoothing"));
    s.deharm = value ("deharm") * 0.01f;
    s.toleranceCents = value ("tolerance");
    s.harmonics = juce::roundToInt (value ("harmonics"));
    s.collisionMode = juce::roundToInt (value ("collisions"));
    s.threshold = value ("threshold");
    s.closeness = value ("closeness");
    s.normalize = value ("normalize") > 0.5f;
    s.peaks = value ("peaks") > 0.5f;
    s.infinite = value ("infinite") > 0.5f;
    s.freeze = value ("freeze") > 0.5f;
    s.notes = value ("notes") > 0.5f;
    return s;
}

void PolyspectralProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = params.copyState();
    state.setProperty ("language", language == Lang::es ? "es" : "en", nullptr);
    state.setProperty ("noteAxis", noteAxis, nullptr);
    state.setProperty ("version", JucePlugin_VersionString, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void PolyspectralProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.hasType (params.state.getType())) return;
        language = state.getProperty ("language", "es").toString() == "en" ? Lang::en : Lang::es;
        noteAxis = (bool) state.getProperty ("noteAxis", false);
        params.replaceState (state);
    }
}

juce::AudioProcessorEditor* PolyspectralProcessor::createEditor()
{
    return new PolyspectralEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PolyspectralProcessor();
}
