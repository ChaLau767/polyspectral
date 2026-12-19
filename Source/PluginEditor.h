// Polyspectral — the window
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace polyspectral
{

namespace colours
{
    const juce::Colour background { 0xff040a07 }, panel { 0xff08130d }, panelEdge { 0xff143222 };
    const juce::Colour grid { 0xff10271a }, gridStrong { 0xff1c4a30 };
    const juce::Colour text { 0xff9affc2 }, dim { 0xff4c8a64 }, faint { 0xff2b5a3e };
    const juce::Colour phosphor { 0xff3dff8f }, amber { 0xffffb347 }, collision { 0xffff4a3a };
}

struct Fonts
{
    Fonts();
    juce::Font title (float h) const   { return juce::Font (juce::FontOptions (heavy).withHeight (h)); }
    juce::Font label (float h) const   { return juce::Font (juce::FontOptions (semi).withHeight (h)); }
    juce::Font body (float h) const    { return juce::Font (juce::FontOptions (regular).withHeight (h)); }
    juce::Font mono (float h) const    { return juce::Font (juce::FontOptions (monoRegular).withHeight (h)); }
    juce::Font monoBold (float h) const { return juce::Font (juce::FontOptions (monoMedium).withHeight (h)); }
    juce::Typeface::Ptr heavy, semi, regular, monoRegular, monoMedium;
};

class PhosphorLook : public juce::LookAndFeel_V4
{
public:
    explicit PhosphorLook (const Fonts&);
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
private:
    const Fonts& fonts;
};

// A knob with its name above and its value below.
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const FloatSpec&, const Fonts&);
    void setLanguage (Lang);
    void setDisplayName (const char* en, const char* es) { shownEn = en; shownEs = es; repaint(); }
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    const FloatSpec& spec;
    const char* shownEn = nullptr;
    const char* shownEs = nullptr;
    const Fonts& fonts;
    Lang lang = Lang::es;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

class Choice : public juce::Component
{
public:
    Choice (juce::AudioProcessorValueTreeState&, const ChoiceSpec&, const Fonts&);
    void setLanguage (Lang);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::ComboBox box;
private:
    const ChoiceSpec& spec;
    const Fonts& fonts;
    Lang lang = Lang::es;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class Toggle : public juce::Component
{
public:
    Toggle (juce::AudioProcessorValueTreeState&, const BoolSpec&);
    void setLanguage (Lang);
    void resized() override { button.setBounds (getLocalBounds()); }
    juce::ToggleButton button;
private:
    const BoolSpec& spec;
    juce::AudioProcessorValueTreeState::ButtonAttachment attachment;
};

//==============================================================================
class SpectrumView : public juce::Component
{
public:
    SpectrumView (const Viewer&, const Fonts&);
    void setState (Lang, const ViewSettings&, float floorDb, float topDb, bool noteAxis, const std::vector<juce::Colour>&, const juce::StringArray& names);
    std::function<void()> onClearPeaks;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> plotArea() const;
    float xFor (double freq) const;
    float yFor (float db) const;
    void paintGrid (juce::Graphics&, juce::Rectangle<float>);
    void paintReadout (juce::Graphics&, juce::Rectangle<float>);

    const Viewer& viewer;
    const Fonts& fonts;
    Lang lang = Lang::es;
    ViewSettings settings;
    float floor = -96.0f, top = 0.0f;
    bool notes = false;
    std::vector<juce::Colour> trackColours;
    juce::StringArray trackNames;
    juce::Image scanlines;
    juce::Point<float> mouse { -1.0f, -1.0f };
};

class TrackList : public juce::Component
{
public:
    TrackList (Viewer&, const Fonts&);
    void setState (Lang, int collisionMode, const std::vector<juce::Colour>&, const juce::StringArray& names);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onChange;
private:
    int rowHeight() const;
    Viewer& viewer;
    const Fonts& fonts;
    Lang lang = Lang::es;
    int mode = 1;
    std::vector<juce::Colour> colours;
    juce::StringArray names;
};

} // namespace polyspectral

class PolyspectralEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PolyspectralEditor (PolyspectralProcessor&);
    ~PolyspectralEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void refresh();   // one update of the curves (also used by the tests)
    polyspectral::Viewer& getViewer() { return viewer; }

private:
    void timerCallback() override;
    void setLanguage (polyspectral::Lang);
    void updateTexts();

    PolyspectralProcessor& processor;
    polyspectral::Fonts fonts;
    polyspectral::PhosphorLook look { fonts };
    polyspectral::Viewer viewer;
    polyspectral::SpectrumView spectrum { viewer, fonts };
    polyspectral::TrackList trackList { viewer, fonts };

    juce::OwnedArray<polyspectral::Knob> knobs;
    juce::OwnedArray<polyspectral::Choice> choices;
    juce::OwnedArray<polyspectral::Toggle> toggles;
    juce::TextButton langEn { "EN" }, langEs { "ES" }, axisButton;
    juce::TooltipWindow tooltips { this, 600 };
    juce::Rectangle<int> groupView, groupDeharm, groupCollisions, header;

    polyspectral::Knob* knob (const char* id);
    polyspectral::Choice* choice (const char* id);
    polyspectral::Toggle* toggle (const char* id);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PolyspectralEditor)
};
