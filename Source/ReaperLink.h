// Polyspectral — knowing its track in REAPER (VST3 only)
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// When Polyspectral runs as a VST3 in REAPER, REAPER hands it its extension API. With it
// every instance knows the name, colour and number of its track, so the window can list
// the tracks as REAPER shows them. Everything here runs on the message thread.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class ReaperLink : public juce::VST3ClientExtensions
{
public:
    ~ReaperLink() override;

    void setIHostApplication (Steinberg::FUnknown*) override;
    bool available() const noexcept { return host != nullptr; }

    juce::String trackName();
    juce::Colour trackColour();   // transparent: no colour of its own
    int trackNumber();            // 1-based; 0 unknown, -1 the master

private:
    void* api (const char* name);
    void* parentTrack();

    struct Host;
    Host* host = nullptr;
};
