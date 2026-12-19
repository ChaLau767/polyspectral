// Polyspectral — the window
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PluginEditor.h"
#include "BinaryData.h"

namespace polyspectral
{

Fonts::Fonts()
{
    auto load = [] (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); };
    heavy = load (BinaryData::ArchivoExtraBold_ttf, BinaryData::ArchivoExtraBold_ttfSize);
    semi = load (BinaryData::ArchivoSemiBold_ttf, BinaryData::ArchivoSemiBold_ttfSize);
    regular = load (BinaryData::ArchivoRegular_ttf, BinaryData::ArchivoRegular_ttfSize);
    monoRegular = load (BinaryData::IBMPlexMonoRegular_ttf, BinaryData::IBMPlexMonoRegular_ttfSize);
    monoMedium = load (BinaryData::IBMPlexMonoMedium_ttf, BinaryData::IBMPlexMonoMedium_ttfSize);
}

//==============================================================================
PhosphorLook::PhosphorLook (const Fonts& f) : fonts (f)
{
    using namespace colours;
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, panelEdge);
    setColour (juce::ComboBox::arrowColourId, dim);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff07120c));
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, gridStrong);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::buttonOnColourId, gridStrong);
    setColour (juce::TextButton::textColourOffId, dim);
    setColour (juce::TextButton::textColourOnId, text);
    setColour (juce::ToggleButton::textColourId, text);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf0061009));
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::TooltipWindow::outlineColourId, panelEdge);
}

void PhosphorLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    using namespace colours;
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);
    const auto on = s.isEnabled() ? phosphor : dim;

    g.setColour (juce::Colour (0xff0b1a12));
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r - 3.0f, r - 3.0f, 0.0f, start, end, true);
    value.addCentredArc (c.x, c.y, r - 3.0f, r - 3.0f, 0.0f, start, angle, true);
    g.setColour (faint);
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (on.withAlpha (0.18f));
    g.strokePath (value, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (on);
    g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const auto tip = c.getPointOnCircumference (r - 9.0f, angle), inner = c.getPointOnCircumference (r * 0.25f, angle);
    g.setColour (text);
    g.drawLine ({ inner, tip }, 2.0f);
}

void PhosphorLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    using namespace colours;
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? gridStrong.withAlpha (0.55f) : panel);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? phosphor.withAlpha (0.8f) : (highlighted ? dim : panelEdge));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    const auto led = juce::Rectangle<float> (r.getX() + 8.0f, r.getCentreY() - 3.5f, 7.0f, 7.0f);
    if (on) { g.setColour (phosphor.withAlpha (0.3f)); g.fillEllipse (led.expanded (3.0f)); }
    g.setColour (on ? phosphor : faint);
    g.fillEllipse (led);
    g.setColour (on ? text : dim);
    g.setFont (fonts.label (13.0f));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (21.0f), juce::Justification::centredLeft, true);
}

void PhosphorLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool)
{
    using namespace colours;
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? gridStrong : panel);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? phosphor.withAlpha (0.7f) : (highlighted ? dim : panelEdge));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void PhosphorLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (fonts.label (13.0f));
    g.setColour (b.getToggleState() ? colours::text : colours::dim);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}

void PhosphorLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace colours;
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (panel);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.isMouseOver (true) ? dim : panelEdge);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (dim);
    g.fillPath (arrow);
}

juce::Font PhosphorLook::getComboBoxFont (juce::ComboBox&) { return fonts.label (13.0f); }
juce::Font PhosphorLook::getPopupMenuFont() { return fonts.label (14.0f); }
void PhosphorLook::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 0, box.getWidth() - 26, box.getHeight());
    label.setFont (getComboBoxFont (box));
}

void PhosphorLook::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h)
{
    g.setColour (findColour (juce::TooltipWindow::backgroundColourId));
    g.fillRect (0, 0, w, h);
    g.setColour (colours::panelEdge);
    g.drawRect (0, 0, w, h);
    juce::AttributedString a;
    a.append (t, fonts.body (13.5f), colours::text);
    a.setWordWrap (juce::AttributedString::byWord);
    juce::TextLayout l;
    l.createLayout (a, (float) w - 16.0f);
    l.draw (g, { 8.0f, 6.0f, (float) w - 16.0f, (float) h - 12.0f });
}

juce::Rectangle<int> PhosphorLook::getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> parent)
{
    juce::AttributedString a;
    a.append (t, fonts.body (13.5f), colours::text);
    a.setWordWrap (juce::AttributedString::byWord);
    juce::TextLayout l;
    l.createLayout (a, 300.0f);
    const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 14;
    return juce::Rectangle<int> (p.x - w / 2, p.y + 18, w, h).constrainedWithin (parent);
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const FloatSpec& s, const Fonts& f)
    : spec (s), fonts (f), attachment (state, s.id, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setDoubleClickReturnValue (true, s.def);
    slider.setMouseDragSensitivity (220);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
}

void Knob::setLanguage (Lang l)
{
    lang = l;
    slider.setTooltip (tr (l, spec.noteEn, spec.noteEs));
    repaint();
}

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (16);
    r.removeFromBottom (16);
    slider.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight())));
}

void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (colours::dim);
    g.setFont (fonts.label (11.0f));
    g.drawText (caps (tr (lang, shownEn != nullptr ? shownEn : spec.en, shownEs != nullptr ? shownEs : spec.es)),
                r.removeFromTop (16), juce::Justification::centred, false);
    const float v = (float) slider.getValue();
    juce::String t = localNumber (juce::String (v, spec.decimals), lang);
    if (juce::String (spec.unit) == "cents") t << u8 ("¢");
    else if (juce::String (spec.unit).isNotEmpty()) t << " " << spec.unit;
    g.setColour (colours::text);
    g.setFont (fonts.mono (12.0f));
    g.drawText (t, r.removeFromBottom (16), juce::Justification::centred, false);
}

Choice::Choice (juce::AudioProcessorValueTreeState& state, const ChoiceSpec& s, const Fonts& f)
    : spec (s), fonts (f)
{
    for (int i = 0; i < (int) s.itemsEn.size(); ++i) box.addItem (u8 (s.itemsEs[(size_t) i]), i + 1);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, s.id, box);
    addAndMakeVisible (box);
}

void Choice::setLanguage (Lang l)
{
    lang = l;
    const int selected = box.getSelectedId();
    box.clear (juce::dontSendNotification);
    for (int i = 0; i < (int) spec.itemsEn.size(); ++i)
        box.addItem (u8 (l == Lang::es ? spec.itemsEs[(size_t) i] : spec.itemsEn[(size_t) i]), i + 1);
    box.setSelectedId (selected, juce::dontSendNotification);
    box.setTooltip (tr (l, spec.noteEn, spec.noteEs));
    repaint();
}

void Choice::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (16);
    box.setBounds (r.removeFromTop (26));
}

void Choice::paint (juce::Graphics& g)
{
    g.setColour (colours::dim);
    g.setFont (fonts.label (12.0f));
    g.drawText (caps (tr (lang, spec.en, spec.es)), getLocalBounds().removeFromTop (16), juce::Justification::centredLeft, false);
}

Toggle::Toggle (juce::AudioProcessorValueTreeState& state, const BoolSpec& s)
    : spec (s), attachment (state, s.id, button)
{
    addAndMakeVisible (button);
}

void Toggle::setLanguage (Lang l)
{
    button.setButtonText (tr (l, spec.en, spec.es));
    button.setTooltip (tr (l, spec.noteEn, spec.noteEs));
}

//==============================================================================
static juce::String frequencyText (double f, Lang lang)
{
    if (f >= 1000.0) return localNumber (juce::String (f / 1000.0, f >= 10000.0 ? 1 : 2), lang) + " kHz";
    return juce::String (juce::roundToInt (f)) + " Hz";
}

static juce::String noteText (double f, Lang lang)
{
    const double m = frequencyToMidi (f);
    const int n = juce::roundToInt (m);
    const int cents = juce::roundToInt ((m - n) * 100.0);
    juce::String t = noteName (n, lang);
    if (cents != 0) t << " " << (cents > 0 ? "+" : u8 ("−")) << std::abs (cents) << u8 ("¢");
    return t;
}

SpectrumView::SpectrumView (const Viewer& v, const Fonts& f) : viewer (v), fonts (f)
{
    setOpaque (true);
}

void SpectrumView::setState (Lang l, const ViewSettings& s, float floorDb, float topDb, bool noteAxis,
                             const std::vector<juce::Colour>& c, const juce::StringArray& n)
{
    lang = l; settings = s; floor = floorDb; top = juce::jmax (topDb, floorDb + 6.0f); notes = noteAxis;
    trackColours = c; trackNames = n;
}

void SpectrumView::resized()
{
    scanlines = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);
    juce::Graphics g (scanlines);
    g.setColour (juce::Colours::black.withAlpha (0.16f));
    for (int y = 0; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1);
}

juce::Rectangle<float> SpectrumView::plotArea() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (46.0f).withTrimmedRight (12.0f).withTrimmedTop (12.0f).withTrimmedBottom (44.0f);
}

float SpectrumView::xFor (double f) const
{
    const auto p = plotArea();
    return p.getX() + (float) viewer.grid().position (f) * p.getWidth();
}

float SpectrumView::yFor (float db) const
{
    const auto p = plotArea();
    return juce::jlimit (p.getY() - 2.0f, p.getBottom() + 2.0f, juce::jmap (db, floor, top, p.getBottom(), p.getY()));
}

void SpectrumView::paintGrid (juce::Graphics& g, juce::Rectangle<float> p)
{
    using namespace colours;
    // levels
    const float span = top - floor;
    const float step = span > 90.0f ? 12.0f : span > 40.0f ? 6.0f : 3.0f;
    g.setFont (fonts.mono (11.0f));
    for (float db = std::ceil (floor / step) * step; db <= top + 0.01f; db += step)
    {
        const float y = yFor (db);
        g.setColour (std::abs (db) < 0.01f ? gridStrong : grid);
        g.drawHorizontalLine ((int) y, p.getX(), p.getRight());
        g.setColour (dim);
        g.drawText (juce::String (juce::roundToInt (db)), juce::Rectangle<float> (0.0f, y - 7.0f, p.getX() - 6.0f, 14.0f), juce::Justification::centredRight, false);
    }
    // frequencies
    const float labelY = p.getBottom() + 4.0f;
    if (! notes)
    {
        for (double decade = 10.0; decade < 20000.0; decade *= 10.0)
            for (int m = 1; m <= 9; ++m)
            {
                const double f = decade * m;
                if (f < 20.0 || f > 20000.0) continue;
                const float x = xFor (f);
                const bool major = m == 1 || m == 2 || m == 5;
                g.setColour (major ? gridStrong : grid);
                g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
                if (major && f < 20000.0)
                {
                    g.setColour (dim);
                    const auto t = f >= 1000.0 ? juce::String ((int) (f / 1000.0)) + "k" : juce::String ((int) f);
                    g.drawText (t, juce::Rectangle<float> (x - 20.0f, labelY, 40.0f, 14.0f), juce::Justification::centred, false);
                }
            }
        g.setColour (dim);
        g.drawText ("20k", juce::Rectangle<float> (xFor (20000.0) - 24.0f, labelY, 24.0f, 14.0f), juce::Justification::centredRight, false);
    }
    else
    {
        for (int midi = 24; midi <= 132; ++midi)   // C1 .. C10
        {
            const double f = 440.0 * std::pow (2.0, (midi - 69) / 12.0);
            if (f < 20.0 || f > 20000.0) continue;
            const float x = xFor (f);
            const bool c = midi % 12 == 0;
            if (! c && (midi % 12) != 9) continue;   // C and A
            g.setColour (c ? gridStrong : grid);
            g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
            if (c)
            {
                g.setColour (dim);
                g.drawText (noteName (midi, lang), juce::Rectangle<float> (x - 20.0f, labelY, 40.0f, 14.0f), juce::Justification::centred, false);
            }
        }
    }
}

void SpectrumView::paint (juce::Graphics& g)
{
    using namespace colours;
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff081a10), b.getCentreX(), b.getCentreY() * 0.8f,
                                             background, b.getX(), b.getBottom(), true));
    g.fillAll();
    const auto p = plotArea();
    paintGrid (g, p);

    const auto& tracks = viewer.tracks();
    const auto& grid = viewer.grid();
    const int n = grid.size();
    const int focus = viewer.focusIndex();
    auto colourOf = [&] (size_t i) { return i < trackColours.size() ? trackColours[i] : phosphor; };

    // collisions: soft columns in the graph and a strip underneath
    const auto& hits = viewer.collisions();
    const auto strip = juce::Rectangle<float> (p.getX(), p.getBottom() + 22.0f, p.getWidth(), 12.0f);
    g.setColour (panel);
    g.fillRect (strip);
    if (settings.collisionMode != 0 && (int) hits.size() == n)
        for (int i = 0; i < n - 1; ++i)
        {
            const float s = hits[(size_t) i].strength;
            if (s < 0.04f) continue;
            const float x0 = p.getX() + (float) i / (n - 1) * p.getWidth(), x1 = p.getX() + (float) (i + 1) / (n - 1) * p.getWidth() + 0.6f;
            g.setColour (collision.withAlpha (0.03f + 0.13f * s));
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (x0, p.getY(), x1, p.getBottom()));
            g.setColour (collision.withAlpha (0.25f + 0.75f * s));
            g.fillRect (juce::Rectangle<float>::leftTopRightBottom (x0, strip.getY(), x1, strip.getBottom()));
        }
    g.setColour (dim);
    g.setFont (fonts.label (10.0f));
    g.drawText (caps (tr (lang, "collisions", "colisiones")), strip.reduced (4.0f, 0.0f), juce::Justification::centredRight, false);

    // curves: the others first, the track in focus on top
    g.saveState();
    g.reduceClipRegion (p.expanded (0.0f, 2.0f).toNearestInt());
    auto pathOf = [&] (const std::vector<float>& v) {
        juce::Path path;
        for (int i = 0; i < n; ++i)
        {
            const float x = p.getX() + (float) i / (n - 1) * p.getWidth();
            const float y = yFor (v[(size_t) i]);
            if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
        }
        return path;
    };
    std::vector<size_t> order;
    for (size_t i = 0; i < tracks.size(); ++i) if ((int) i != focus) order.push_back (i);
    if (focus >= 0) order.push_back ((size_t) focus);
    for (auto i : order)
    {
        const auto& t = tracks[i];
        if (! t.visible || t.frames == 0 || (int) t.curve.size() != n) continue;
        const auto c = colourOf (i).withMultipliedAlpha (t.active ? 1.0f : 0.45f);
        const auto path = pathOf (t.curve);
        if (settings.peaks && (int) t.peak.size() == n)
        {
            g.setColour (c.withAlpha (0.4f));
            juce::Path dashed;
            const float dashes[] { 2.0f, 3.0f };
            juce::PathStrokeType (1.0f).createDashedStroke (dashed, pathOf (t.peak), dashes, 2);
            g.fillPath (dashed);
        }
        if ((int) i == focus)
        {
            juce::Path fill (path);
            fill.lineTo (p.getRight(), p.getBottom() + 2.0f);
            fill.lineTo (p.getX(), p.getBottom() + 2.0f);
            fill.closeSubPath();
            g.setGradientFill (juce::ColourGradient (c.withAlpha (0.22f), 0.0f, p.getY(), c.withAlpha (0.02f), 0.0f, p.getBottom(), false));
            g.fillPath (fill);
            g.setColour (c.withAlpha (0.16f));
            g.strokePath (path, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (c);
            g.strokePath (path, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else
        {
            g.setColour (c.withAlpha (0.12f));
            g.strokePath (path, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (c.withAlpha (0.85f));
            g.strokePath (path, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    // the fundamentals of the track in focus, named
    if (focus >= 0 && settings.notes && tracks[(size_t) focus].visible)
    {
        const auto& t = tracks[(size_t) focus];
        const auto c = colourOf ((size_t) focus);
        std::vector<juce::Rectangle<float>> placed;
        g.setFont (fonts.monoBold (11.5f));
        for (const auto& f : t.fundamentals)
        {
            if (f.freq < 20.0 || f.freq > 20000.0 || (int) t.curve.size() != n) continue;
            const double pos = grid.position (f.freq) * (n - 1);
            const int i = juce::jlimit (0, n - 1, (int) std::lround (pos));
            const float x = xFor (f.freq), y = yFor (t.curve[(size_t) i]);
            if (y >= p.getBottom() - 4.0f) continue;
            const auto label = noteText (f.freq, lang);
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (fonts.monoBold (11.5f), label) + 10.0f;
            auto box = juce::Rectangle<float> (x - w * 0.5f, y - 26.0f, w, 16.0f);
            if (box.getY() < p.getY()) box.setY (p.getY());
            bool clash = false;
            for (auto& r : placed) if (r.intersects (box.expanded (2.0f, 0.0f))) clash = true;
            if (clash) continue;
            placed.push_back (box);
            juce::Path diamond;
            diamond.addTriangle (x - 4.0f, y - 6.0f, x + 4.0f, y - 6.0f, x, y - 1.0f);
            g.setColour (c);
            g.fillPath (diamond);
            g.setColour (background.withAlpha (0.8f));
            g.fillRoundedRectangle (box, 3.0f);
            g.setColour (c);
            g.drawText (label, box, juce::Justification::centred, false);
        }
    }
    g.restoreState();

    // nothing to compare yet
    if (tracks.size() <= 1)
    {
        g.setColour (dim);
        g.setFont (fonts.body (14.0f));
        g.drawFittedText (tr (lang, "Insert Polyspectral on other tracks too: they will show up here by themselves.",
                                    "Poné Polyspectral también en otras pistas: van a aparecer acá solas."),
                          p.reduced (14.0f).removeFromTop (22.0f).toNearestInt(), juce::Justification::topLeft, 1);
    }

    g.drawImageAt (scanlines, 0, 0);
    g.setColour (panelEdge);
    g.drawRect (p.expanded (1.0f), 1.0f);
    if (p.contains (mouse)) paintReadout (g, p);
}

void SpectrumView::paintReadout (juce::Graphics& g, juce::Rectangle<float> p)
{
    using namespace colours;
    const auto& grid = viewer.grid();
    const int n = grid.size();
    const double pos = (mouse.x - p.getX()) / p.getWidth();
    const double f = grid.minFreq() * std::pow (grid.maxFreq() / grid.minFreq(), pos);
    const int i = juce::jlimit (0, n - 1, (int) std::lround (pos * (n - 1)));

    g.setColour (text.withAlpha (0.35f));
    g.drawVerticalLine ((int) mouse.x, p.getY(), p.getBottom());

    struct Row { juce::String name; float db; juce::Colour c; };
    std::vector<Row> rows;
    const auto& tracks = viewer.tracks();
    for (size_t k = 0; k < tracks.size(); ++k)
    {
        const auto& t = tracks[k];
        if (! t.visible || t.frames == 0 || (int) t.curve.size() != n) continue;
        rows.push_back ({ k < (size_t) trackNames.size() ? trackNames[(int) k] : juce::String(), t.curve[(size_t) i],
                          k < trackColours.size() ? trackColours[k] : phosphor });
    }
    std::sort (rows.begin(), rows.end(), [] (const Row& a, const Row& b) { return a.db > b.db; });
    if (rows.size() > 6) rows.resize (6);

    juce::String clash;
    const auto& hits = viewer.collisions();
    if ((int) hits.size() == n && hits[(size_t) i].strength > 0.04f && hits[(size_t) i].a >= 0 && hits[(size_t) i].b >= 0)
        clash = tr (lang, "Collision: ", "Choque: ") + trackNames[hits[(size_t) i].a] + u8 (" ↔ ") + trackNames[hits[(size_t) i].b];

    const float w = 230.0f, lh = 16.0f;
    const float h = 40.0f + lh * (float) rows.size() + (clash.isNotEmpty() ? lh + 4.0f : 0.0f);
    auto box = juce::Rectangle<float> (mouse.x + 14.0f, p.getY() + 8.0f, w, h);
    if (box.getRight() > p.getRight()) box.setX (mouse.x - 14.0f - w);
    g.setColour (juce::Colour (0xe8040a07));
    g.fillRoundedRectangle (box, 4.0f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (box, 4.0f, 1.0f);
    auto r = box.reduced (9.0f, 6.0f);
    g.setColour (text);
    g.setFont (fonts.monoBold (13.0f));
    g.drawText (frequencyText (f, lang) + "   " + noteText (f, lang), r.removeFromTop (18.0f), juce::Justification::centredLeft, false);
    r.removeFromTop (4.0f);
    g.setFont (fonts.mono (12.0f));
    for (auto& row : rows)
    {
        auto line = r.removeFromTop (lh);
        g.setColour (row.c);
        g.fillEllipse (line.getX(), line.getCentreY() - 3.5f, 7.0f, 7.0f);
        g.setColour (text);
        g.drawText (row.name, line.withTrimmedLeft (13.0f).withTrimmedRight (60.0f), juce::Justification::centredLeft, true);
        g.drawText (row.db > -150.0f ? localNumber (juce::String (row.db, 1), lang) + " dB" : u8 ("—"), line, juce::Justification::centredRight, false);
    }
    if (clash.isNotEmpty())
    {
        r.removeFromTop (4.0f);
        g.setColour (collision);
        g.drawText (clash, r.removeFromTop (lh), juce::Justification::centredLeft, true);
    }
}

void SpectrumView::mouseMove (const juce::MouseEvent& e) { mouse = e.position; repaint(); }
void SpectrumView::mouseExit (const juce::MouseEvent&) { mouse = { -1.0f, -1.0f }; repaint(); }
void SpectrumView::mouseDown (const juce::MouseEvent&) { if (onClearPeaks) onClearPeaks(); }

//==============================================================================
TrackList::TrackList (Viewer& v, const Fonts& f) : viewer (v), fonts (f) {}

void TrackList::setState (Lang l, int collisionMode, const std::vector<juce::Colour>& c, const juce::StringArray& n)
{
    lang = l; mode = collisionMode; colours = c; names = n;
}

int TrackList::rowHeight() const
{
    const int count = juce::jmax (1, (int) viewer.tracks().size());
    return juce::jlimit (24, 50, (getHeight() - 56) / count);
}

void TrackList::paint (juce::Graphics& g)
{
    using namespace colours;
    g.fillAll (panel);
    g.setColour (panelEdge);
    g.drawVerticalLine (0, 0.0f, (float) getHeight());
    auto r = getLocalBounds().reduced (12, 8);
    const auto& tracks = viewer.tracks();
    g.setColour (dim);
    g.setFont (fonts.label (12.0f));
    g.drawText (caps (tr (lang, "Tracks", "Pistas")) + "  " + juce::String ((int) tracks.size()), r.removeFromTop (18), juce::Justification::centredLeft, false);
    g.drawText ("LUFS M", r.withHeight (18).translated (0, -18), juce::Justification::centredRight, false);
    r.removeFromTop (6);

    const int rh = rowHeight();
    const bool compact = rh < 40;
    const int focus = viewer.focusIndex();
    for (size_t i = 0; i < tracks.size(); ++i)
    {
        const auto& t = tracks[i];
        auto row = r.removeFromTop (rh);
        if (row.getBottom() > getHeight() - 20) break;
        const auto c = i < colours.size() ? colours[i] : phosphor;
        const bool isFocus = (int) i == focus;
        if (isFocus)
        {
            g.setColour (gridStrong.withAlpha (0.35f));
            g.fillRoundedRectangle (row.toFloat().expanded (6.0f, 1.0f), 4.0f);
        }
        auto line = row.removeFromTop (18);
        const auto dot = line.removeFromLeft (14).toFloat().withSizeKeepingCentre (10.0f, 10.0f);
        g.setColour (c.withMultipliedAlpha (t.active ? 1.0f : 0.5f));
        if (t.visible) g.fillEllipse (dot); else g.drawEllipse (dot, 1.5f);
        line.removeFromLeft (4);
        const auto lufs = t.momentary > -150.0f ? localNumber (juce::String (t.momentary, 1), lang) : u8 ("—");
        g.setFont (fonts.mono (12.0f));
        g.setColour (t.active ? text : dim);
        g.drawText (lufs, line.removeFromRight (46), juce::Justification::centredRight, false);
        g.setFont (isFocus ? fonts.label (13.5f) : fonts.body (13.5f));
        g.setColour (t.visible ? (isFocus ? juce::Colours::white : text) : dim);
        const auto name = i < (size_t) names.size() ? names[(int) i] : juce::String();
        if (t.id == viewer.getOwnId())
        {
            const auto here = tr (lang, "here", "aquí");
            g.setFont (fonts.body (11.0f));
            g.setColour (dim);
            g.drawText (here, line.removeFromRight (juce::GlyphArrangement::getStringWidthInt (fonts.body (11.0f), here) + 8), juce::Justification::centredRight, false);
            g.setFont (isFocus ? fonts.label (13.5f) : fonts.body (13.5f));
            g.setColour (t.visible ? (isFocus ? juce::Colours::white : text) : dim);
        }
        g.drawText (name, line, juce::Justification::centredLeft, true);
        if (compact) continue;

        // loudness bar: momentary (bar) and short-term (tick), from -54 to 0 LUFS
        auto bar = row.removeFromTop (8).withTrimmedLeft (18).withTrimmedRight (2).toFloat().withSizeKeepingCentre ((float) row.getWidth() - 20.0f, 5.0f);
        g.setColour (grid);
        g.fillRoundedRectangle (bar, 2.0f);
        auto frac = [] (float lu) { return juce::jlimit (0.0f, 1.0f, (lu + 54.0f) / 54.0f); };
        g.setColour (c.withAlpha (t.active ? 0.85f : 0.35f));
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * frac (t.momentary)), 2.0f);
        if (t.shortTerm > -150.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            const float x = bar.getX() + bar.getWidth() * frac (t.shortTerm);
            g.fillRect (x - 1.0f, bar.getY() - 2.0f, 2.0f, bar.getHeight() + 4.0f);
        }
        // how much it collides with the track in focus
        if (mode == 1 && ! isFocus && t.collision > 0.0f)
        {
            auto cb = row.removeFromTop (8).withTrimmedLeft (18).toFloat().withSizeKeepingCentre ((float) row.getWidth() - 20.0f, 3.0f);
            g.setColour (collision.withAlpha (0.25f));
            g.fillRect (cb);
            g.setColour (collision);
            g.fillRect (cb.withWidth (cb.getWidth() * t.collision));
        }
    }

    g.setColour (faint);
    g.setFont (fonts.body (11.5f));
    g.drawFittedText (tr (lang, "Click: focus · dot: show/hide · white tick: short-term",
                                "Clic: foco · punto: mostrar/ocultar · raya blanca: corto plazo"),
                      getLocalBounds().reduced (10, 4).removeFromBottom (16), juce::Justification::centredLeft, 1);
}

void TrackList::mouseDown (const juce::MouseEvent& e)
{
    const int rh = rowHeight();
    const int index = (e.y - 8 - 18 - 6) / rh;
    const auto& tracks = viewer.tracks();
    if (e.y < 32 || index < 0 || index >= (int) tracks.size()) return;
    if (e.x < 12 + 18) viewer.toggleVisible (tracks[(size_t) index].id);
    else viewer.setFocus (tracks[(size_t) index].id);
    if (onChange) onChange();
    repaint();
}

} // namespace polyspectral

//==============================================================================
using namespace polyspectral;

PolyspectralEditor::PolyspectralEditor (PolyspectralProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&look);
    viewer.setOwnId (p.feedId());

    for (const auto& s : floatSpecs()) addAndMakeVisible (knobs.add (new Knob (p.params, s, fonts)));
    knob ("deharm")->setDisplayName ("Amount", "Cantidad");
    for (const auto& s : choiceSpecs())
    {
        addAndMakeVisible (choices.add (new Choice (p.params, s, fonts)));
    }
    for (const auto& s : boolSpecs()) addAndMakeVisible (toggles.add (new Toggle (p.params, s)));

    addAndMakeVisible (spectrum);
    addAndMakeVisible (trackList);
    spectrum.onClearPeaks = [this] { viewer.clearPeaks(); };
    trackList.onChange = [this] { refresh(); };

    for (auto* b : { &langEn, &langEs, &axisButton })
    {
        addAndMakeVisible (b);
        b->setClickingTogglesState (false);
    }
    langEn.onClick = [this] { setLanguage (Lang::en); };
    langEs.onClick = [this] { setLanguage (Lang::es); };
    axisButton.onClick = [this] { processor.noteAxis = ! processor.noteAxis; updateTexts(); refresh(); };

    setResizable (true, true);
    setResizeLimits (1180, 640, 2600, 1500);
    setSize (1280, 740);
    setLanguage (p.language);
    refresh();
    startTimerHz (30);
}

PolyspectralEditor::~PolyspectralEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

Knob* PolyspectralEditor::knob (const char* id)
{
    for (int i = 0; i < (int) floatSpecs().size(); ++i) if (juce::String (floatSpecs()[(size_t) i].id) == id) return knobs[i];
    return nullptr;
}
Choice* PolyspectralEditor::choice (const char* id)
{
    for (int i = 0; i < (int) choiceSpecs().size(); ++i) if (juce::String (choiceSpecs()[(size_t) i].id) == id) return choices[i];
    return nullptr;
}
Toggle* PolyspectralEditor::toggle (const char* id)
{
    for (int i = 0; i < (int) boolSpecs().size(); ++i) if (juce::String (boolSpecs()[(size_t) i].id) == id) return toggles[i];
    return nullptr;
}

void PolyspectralEditor::setLanguage (Lang l)
{
    processor.language = l;
    for (auto* k : knobs) k->setLanguage (l);
    for (auto* c : choices) c->setLanguage (l);
    for (auto* t : toggles) t->setLanguage (l);
    updateTexts();
    repaint();
}

void PolyspectralEditor::updateTexts()
{
    const auto l = processor.language;
    langEn.setToggleState (l == Lang::en, juce::dontSendNotification);
    langEs.setToggleState (l == Lang::es, juce::dontSendNotification);
    axisButton.setButtonText (processor.noteAxis ? tr (l, "Axis: notes", "Eje: notas") : tr (l, "Axis: Hz", "Eje: Hz"));
    axisButton.setTooltip (tr (l, "Frequency axis in Hz or in notes (C4 = middle C, as in REAPER)",
                                  "Eje de frecuencia en Hz o en notas (Do4 = do central, como en REAPER)"));
}

void PolyspectralEditor::refresh()
{
    const auto s = processor.viewSettings();
    viewer.update (processor.getHub(), s);

    static const juce::Colour palette[] { juce::Colour (0xff3dff8f), juce::Colour (0xffffb347), juce::Colour (0xff4fd8ff), juce::Colour (0xffff6bd5),
                                          juce::Colour (0xffe8ff5a), juce::Colour (0xffff7a6b), juce::Colour (0xffa88bff), juce::Colour (0xff7affea),
                                          juce::Colour (0xffffd27a), juce::Colour (0xffb6ff6b) };
    std::vector<juce::Colour> cols;
    juce::StringArray names;
    const auto& tracks = viewer.tracks();
    for (size_t i = 0; i < tracks.size(); ++i)
    {
        const auto& id = tracks[i].identity;
        auto c = id.colour;
        if (c.isTransparent()) c = palette[(size_t) (tracks[i].id - 1) % std::size (palette)];
        else if (c.getPerceivedBrightness() < 0.62f) c = c.withBrightness (juce::jmax (0.85f, c.getBrightness())).withSaturation (juce::jmin (c.getSaturation(), 0.75f));
        cols.push_back (c);
        auto name = id.name.trim();
        if (name.isEmpty())
            name = tr (processor.language, "Track ", "Pista ") + juce::String (id.trackNumber > 0 ? id.trackNumber : (int) i + 1);
        names.add (name);
    }
    auto value = [this] (const char* id) { return processor.params.getRawParameterValue (id)->load(); };
    spectrum.setState (processor.language, s, value ("floor"), value ("top"), processor.noteAxis, cols, names);
    trackList.setState (processor.language, s.collisionMode, cols, names);
    spectrum.repaint();
    trackList.repaint();
    // what the tracks do not use is dimmed
    const bool deharm = s.deharm > 0.0f;
    knob ("tolerance")->setAlpha (deharm || s.notes ? 1.0f : 0.5f);
    knob ("harmonics")->setAlpha (deharm ? 1.0f : 0.5f);
    knob ("threshold")->setAlpha (s.collisionMode != 0 ? 1.0f : 0.5f);
    knob ("closeness")->setAlpha (s.collisionMode != 0 ? 1.0f : 0.5f);
    knob ("response")->setAlpha (s.infinite ? 0.5f : 1.0f);
}

void PolyspectralEditor::timerCallback()
{
    refresh();
}

void PolyspectralEditor::paint (juce::Graphics& g)
{
    using namespace colours;
    g.fillAll (background);
    // header
    g.setColour (panel);
    g.fillRect (header);
    g.setColour (panelEdge);
    g.drawHorizontalLine (header.getBottom() - 1, 0.0f, (float) getWidth());
    auto h = header.reduced (16, 0);
    g.setFont (fonts.title (21.0f));
    g.setColour (phosphor.withAlpha (0.25f));
    g.drawText ("POLYSPECTRAL", h.translated (0, 1), juce::Justification::centredLeft, false);
    g.setColour (phosphor);
    g.drawText ("POLYSPECTRAL", h, juce::Justification::centredLeft, false);
    const int titleWidth = juce::GlyphArrangement::getStringWidthInt (fonts.title (21.0f), "POLYSPECTRAL");
    g.setFont (fonts.mono (12.0f));
    g.setColour (dim);
    g.drawText (JucePlugin_VersionString, h.withTrimmedLeft (titleWidth + 10), juce::Justification::centredLeft, false);
    const int count = (int) viewer.tracks().size();
    const auto l = processor.language;
    g.setFont (fonts.body (13.0f));
    g.drawText (count == 1 ? tr (l, "1 track connected", "1 pista conectada")
                           : juce::String (count) + tr (l, " tracks connected", " pistas conectadas"),
                h.withTrimmedLeft (titleWidth + 70), juce::Justification::centredLeft, false);

    // control groups
    auto group = [&] (juce::Rectangle<int> r, const juce::String& title) {
        g.setColour (panel);
        g.fillRoundedRectangle (r.toFloat(), 5.0f);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (r.toFloat(), 5.0f, 1.0f);
        g.setColour (phosphor.withAlpha (0.75f));
        g.setFont (fonts.label (12.0f));
        g.drawText (caps (title), r.reduced (12, 6).removeFromTop (14), juce::Justification::centredLeft, false);
    };
    group (groupView, tr (l, "View", "Vista"));
    group (groupDeharm, tr (l, "Deharmonization", "Deharmonización"));
    group (groupCollisions, tr (l, "Collisions", "Colisiones"));
}

void PolyspectralEditor::resized()
{
    auto r = getLocalBounds();
    header = r.removeFromTop (46);
    {
        auto h = header.reduced (14, 9);
        langEs.setBounds (h.removeFromRight (38));
        h.removeFromRight (4);
        langEn.setBounds (h.removeFromRight (38));
        h.removeFromRight (14);
        axisButton.setBounds (h.removeFromRight (112));
    }
    auto controls = r.removeFromBottom (138).reduced (10, 8);
    trackList.setBounds (r.removeFromRight (260));
    spectrum.setBounds (r);

    const int knobW = 72;
    // view: four knobs, then smoothing and the switches
    groupView = controls.removeFromLeft (4 * knobW + 2 * 112 + 36);
    controls.removeFromLeft (10);
    groupCollisions = controls.removeFromRight (136 + 2 * knobW + 28);
    controls.removeFromRight (10);
    groupDeharm = controls;

    auto inside = [] (juce::Rectangle<int> g) { return g.reduced (10, 6).withTrimmedTop (16); };
    {
        auto v = inside (groupView);
        for (auto* id : { "response", "tilt", "floor", "top" }) knob (id)->setBounds (v.removeFromLeft (knobW));
        v.removeFromLeft (8);
        auto col = v.removeFromLeft (112);
        choice ("smoothing")->setBounds (col.removeFromTop (44));
        col.removeFromTop (6);
        toggle ("normalize")->setBounds (col.removeFromTop (26));
        v.removeFromLeft (8);
        auto col2 = v.removeFromLeft (112);
        for (auto* id : { "peaks", "infinite", "freeze" }) { toggle (id)->setBounds (col2.removeFromTop (26)); col2.removeFromTop (3); }
    }
    {
        auto d = inside (groupDeharm);
        const int w = juce::jlimit (60, 84, (d.getWidth() - 104) / 3);
        for (auto* id : { "deharm", "tolerance", "harmonics" }) knob (id)->setBounds (d.removeFromLeft (w));
        d.removeFromLeft (10);
        const int tw = juce::jmin (104, d.getWidth());
        toggle ("notes")->setBounds (d.removeFromLeft (tw).withSizeKeepingCentre (tw, 26).translated (0, -8));
    }
    {
        auto c = inside (groupCollisions);
        auto col = c.removeFromLeft (136);
        choice ("collisions")->setBounds (col.removeFromTop (44));
        c.removeFromLeft (8);
        for (auto* id : { "threshold", "closeness" }) knob (id)->setBounds (c.removeFromLeft (knobW));
    }
}
