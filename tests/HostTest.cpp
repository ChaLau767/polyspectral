// Polyspectral — loads the built VST3 the way a DAW does: two instances, the layouts,
// the audio going through untouched, the window and the session.
// Only built with -DPOLY_SNAPSHOT=ON.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>
#include <cstdio>

static int failures = 0;
static const bool unbuffered = [] { std::setvbuf (stdout, nullptr, _IONBF, 0); return true; }();
static void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8());
    if (! ok) ++failures;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2) { std::printf ("usage: polyspectral_hosttest <path to Polyspectral.vst3>\n"); return 2; }

    juce::AudioPluginFormatManager formats;
    formats.addFormat (new juce::VST3PluginFormat());
    juce::OwnedArray<juce::PluginDescription> found;
    juce::VST3PluginFormat vst3;
    vst3.findAllTypesForFile (found, argv[1]);
    check (found.size() == 1, "plugin found in the VST3 bundle");
    if (found.isEmpty()) return 1;
    check (! found[0]->isInstrument, "it is an effect");

    juce::String error;
    auto a = formats.createPluginInstance (*found[0], 48000.0, 512, error);
    auto b = formats.createPluginInstance (*found[0], 48000.0, 512, error);
    check (a != nullptr && b != nullptr, "two instances created " + error);
    if (a == nullptr || b == nullptr) return 1;

    // named speaker sets, and 64 channels as a 7th-order ambisonic arrangement (what VST3 can describe)
    juce::Array<juce::AudioChannelSet::ChannelType> namedTypes;
    for (int t = juce::AudioChannelSet::left; t < juce::AudioChannelSet::discreteChannel0; ++t)
    {
        const auto type = (juce::AudioChannelSet::ChannelType) t;
        if (type >= juce::AudioChannelSet::ambisonicACN0 && type <= juce::AudioChannelSet::ambisonicACN35) continue;
        if (juce::AudioChannelSet::getAbbreviatedChannelTypeName (type).isNotEmpty()) namedTypes.add (type);
    }
    for (int ch : { 1, 2, 6, 16, 64 })
    {
        juce::AudioChannelSet set;
        if (ch == 1) set = juce::AudioChannelSet::mono();
        else if (ch == 2) set = juce::AudioChannelSet::stereo();
        else if (ch == 64) set = juce::AudioChannelSet::ambisonic (7);
        else for (int i = 0; i < ch; ++i) set.addChannel (namedTypes[i]);
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (set);
        layout.outputBuses.add (set);
        check (a->setBusesLayout (layout) && a->getTotalNumOutputChannels() == ch, "layout with " + juce::String (ch) + " channels accepted");
    }
    {
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add (juce::AudioChannelSet::stereo());
        layout.outputBuses.add (juce::AudioChannelSet::stereo());
        check (a->setBusesLayout (layout), "back to stereo");
    }
    check (a->getParameters().size() >= 16, "its settings are host parameters (" + juce::String (a->getParameters().size()) + ")");

    a->prepareToPlay (48000.0, 512);
    b->prepareToPlay (48000.0, 512);
    bool same = true, finite = true;
    juce::MidiBuffer midi;
    for (int blk = 0; blk < 200; ++blk)
    {
        juce::AudioBuffer<float> buf (2, 512), copy (2, 512);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
                buf.setSample (ch, i, 0.5f * std::sin (0.031f * (float) (blk * 512 + i)) * (ch == 0 ? 1.0f : 0.7f));
        copy.makeCopyOf (buf);
        a->processBlock (buf, midi);
        b->processBlock (copy, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
            {
                const float v = buf.getSample (ch, i);
                if (! std::isfinite (v)) finite = false;
                if (std::abs (v - 0.5f * std::sin (0.031f * (float) (blk * 512 + i)) * (ch == 0 ? 1.0f : 0.7f)) > 1.0e-6f) same = false;
            }
    }
    check (finite && same, "the audio goes through untouched");

    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (a->createEditorIfNeeded());
        check (editor != nullptr && editor->getWidth() > 800, "the window opens");
        juce::MessageManager::getInstance()->runDispatchLoopUntil (400);
        editor.reset();
    }
    {
        juce::MemoryBlock saved;
        a->getStateInformation (saved);
        b->setStateInformation (saved.getData(), (int) saved.getSize());
        check (saved.getSize() > 100, "the session saves and reloads (" + juce::String ((int) saved.getSize()) + " bytes)");
    }

    a->releaseResources(); b->releaseResources();
    a.reset(); b.reset();
    std::printf (failures == 0 ? "\nall host tests passed\n" : "\n%d host tests failed\n", failures);
    return failures == 0 ? 0 : 1;
}
