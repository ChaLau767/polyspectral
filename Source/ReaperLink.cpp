// Polyspectral — knowing its track in REAPER (VST3 only)
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The interface below has the same layout as IReaperHostApplication in the REAPER SDK
// (reaper_vst3_interfaces.h, by Cockos, zlib licence), declared here so that nothing
// else from the VST3 SDK is needed. The function names and signatures are those of
// reaper_plugin_functions.h.

#include "ReaperLink.h"

JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wshadow", "-Wshadow-field-in-constructor", "-Wnon-virtual-dtor", "-Wzero-as-null-pointer-constant", "-Wunused-parameter")
JUCE_BEGIN_IGNORE_WARNINGS_MSVC (4100)
#include <pluginterfaces/base/funknown.h>
JUCE_END_IGNORE_WARNINGS_MSVC
JUCE_END_IGNORE_WARNINGS_GCC_LIKE

JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wnon-virtual-dtor")
struct ReaperLink::Host : public Steinberg::FUnknown
{
    virtual void* PLUGIN_API getReaperApi (const char* funcname) = 0;
    virtual void* PLUGIN_API getReaperParent (Steinberg::uint32 w) = 0;   // 1 track, 3 project
    virtual void* PLUGIN_API reaperExtended (Steinberg::uint32 call, void* a, void* b, void* c) = 0;
};
JUCE_END_IGNORE_WARNINGS_GCC_LIKE

namespace
{
    const Steinberg::TUID reaperHostIid = INLINE_UID (0x79655E36, 0x77EE4267, 0xA573FEF7, 0x4912C27C);
    template <typename F> F fn (void* p) { return reinterpret_cast<F> (p); }
}

ReaperLink::~ReaperLink()
{
    if (host != nullptr) host->release();
}

void ReaperLink::setIHostApplication (Steinberg::FUnknown* ptr)
{
    if (ptr == nullptr || host != nullptr) return;
    void* obj = nullptr;
    if (ptr->queryInterface (reaperHostIid, &obj) == Steinberg::kResultOk && obj != nullptr)
    {
        host = static_cast<Host*> (obj);
        if (host->getReaperApi ("GetMediaTrackInfo_Value") == nullptr) { host->release(); host = nullptr; }
    }
}

void* ReaperLink::api (const char* name) { return host != nullptr ? host->getReaperApi (name) : nullptr; }
void* ReaperLink::parentTrack()          { return host != nullptr ? host->getReaperParent (1) : nullptr; }

juce::String ReaperLink::trackName()
{
    auto* tr = parentTrack();
    auto s = fn<bool (*) (void*, const char*, char*, bool)> (api ("GetSetMediaTrackInfo_String"));
    if (tr == nullptr || s == nullptr) return {};
    char buf[1024] {};
    return s (tr, "P_NAME", buf, false) ? juce::String::fromUTF8 (buf) : juce::String();
}

juce::Colour ReaperLink::trackColour()
{
    auto* tr = parentTrack();
    auto get = fn<double (*) (void*, const char*)> (api ("GetMediaTrackInfo_Value"));
    auto fromNative = fn<void (*) (int, int*, int*, int*)> (api ("ColorFromNative"));
    if (tr == nullptr || get == nullptr || fromNative == nullptr) return {};
    const int c = (int) get (tr, "I_CUSTOMCOLOR");
    if ((c & 0x1000000) == 0) return {};
    int r = 0, g = 0, b = 0;
    fromNative (c & 0xffffff, &r, &g, &b);
    return juce::Colour ((juce::uint8) r, (juce::uint8) g, (juce::uint8) b);
}

int ReaperLink::trackNumber()
{
    auto* tr = parentTrack();
    auto get = fn<double (*) (void*, const char*)> (api ("GetMediaTrackInfo_Value"));
    if (tr == nullptr || get == nullptr) return 0;
    return juce::roundToInt (get (tr, "IP_TRACKNUMBER"));
}
