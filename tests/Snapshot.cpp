// Polyspectral — development tool and tests of several instances together.
//   polyspectral_snapshot --check            runs the checks (used by the automatic build)
//   polyspectral_snapshot --png out.png [--en] [--deharm 70] [--notes-axis] [--any] [--size 1180x700]
// Five instances play synthetic tracks (kick, bass, piano chord, voice, cymbals) as if they were
// tracks in a session, and the window of the bass shows them all.
// Only built with -DPOLY_SNAPSHOT=ON.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>
#include <random>

using namespace polyspectral;

static int failures = 0;
static const bool unbuffered = [] { std::setvbuf (stdout, nullptr, _IONBF, 0); return true; }();
static void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8());
    if (! ok) ++failures;
}

struct PlayHead : juce::AudioPlayHead
{
    std::int64_t samples = 0;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (playing);
        p.setTimeInSamples (samples);
        p.setTimeInSeconds (samples / 48000.0);
        return p;
    }
};

static constexpr double sr = 48000.0;
static constexpr double twoPi = 6.28318530717958647692;

struct Voice
{
    juce::String name;
    juce::Colour colour;   // transparent: none, as an unnamed colour in a DAW
    std::function<float (std::int64_t, int)> sample;   // (sample index, channel)
};

static double hz (int midi) { return 440.0 * std::pow (2.0, (midi - 69) / 12.0); }

static std::vector<Voice> voices()
{
    auto harmonic = [] (double f0, int count, double rolloff, double t, double phase) {
        double v = 0.0;
        for (int h = 1; h <= count && f0 * h < 20000.0; ++h) v += std::sin (twoPi * f0 * h * t + phase * h) / std::pow (h, rolloff);
        return v;
    };
    std::vector<Voice> v;
    v.push_back ({ u8 ("Bombo"), juce::Colour (0xffc8473a), [] (std::int64_t i, int) {
        const double t = std::fmod (i / sr, 0.5);
        const double f = 48.0 + 70.0 * std::exp (-t * 30.0);
        const double phase = twoPi * (48.0 * t + 70.0 / 30.0 * (1.0 - std::exp (-t * 30.0)));
        juce::ignoreUnused (f);
        return (float) (0.8 * std::exp (-t * 7.0) * std::sin (phase));
    } });
    v.push_back ({ u8 ("Bajo"), {}, [harmonic] (std::int64_t i, int) {
        const double t = i / sr;
        return (float) (0.32 * (0.85 + 0.15 * std::sin (twoPi * 0.5 * t)) * harmonic (hz (33), 30, 1.1, t, 0.4));   // A1
    } });
    v.push_back ({ u8 ("Piano"), juce::Colour (0xff3a7bd5), [harmonic] (std::int64_t i, int ch) {
        const double t = i / sr;
        const double env = 0.35 + 0.65 * std::exp (-std::fmod (t, 2.0) * 1.5);
        return (float) (0.09 * env * (harmonic (hz (60), 14, 1.6, t, 0.1) + harmonic (hz (64), 14, 1.6, t, 0.7)
                                      + harmonic (hz (67), 14, 1.6, t, 1.3)) * (ch == 0 ? 1.0 : 0.92));
    } });
    v.push_back ({ u8 ("Voz"), {}, [] (std::int64_t i, int) {
        const double t = i / sr;
        const double f0 = hz (62) * (1.0 + 0.004 * std::sin (twoPi * 5.2 * t));   // D4, a little vibrato
        double s = 0.0;
        for (int h = 1; h <= 30 && f0 * h < 16000.0; ++h)
        {
            const double f = f0 * h;
            const double formant = std::exp (-std::pow ((f - 700.0) / 260.0, 2.0)) + 0.6 * std::exp (-std::pow ((f - 1150.0) / 300.0, 2.0))
                                 + 0.25 * std::exp (-std::pow ((f - 2800.0) / 500.0, 2.0)) + 0.03;
            s += formant * std::sin (twoPi * f0 * h * t + 0.5 * h) / h;
        }
        return (float) (0.22 * s);
    } });
    v.push_back ({ u8 ("Platillos"), juce::Colour (0xffd5b33a), [] (std::int64_t i, int ch) {
        static thread_local std::mt19937 rng (11);
        static thread_local std::normal_distribution<float> n (0.0f, 1.0f);
        static thread_local float hp[2] {};
        static thread_local float prev[2] {};
        const double t = std::fmod (i / sr, 0.25);
        const float x = n (rng);
        const float y = 0.6f * (hp[ch] + x - prev[ch]);   // a simple high-pass
        hp[ch] = y; prev[ch] = x;
        return (float) (0.25 * std::exp (-t * 14.0) * y);
    } });
    return v;
}

struct Session
{
    std::vector<std::unique_ptr<PolyspectralProcessor>> tracks;
    std::vector<std::unique_ptr<PlayHead>> heads;
    std::vector<Voice> sounds = voices();
    std::int64_t played = 0;

    Session()
    {
        for (size_t k = 0; k < sounds.size(); ++k)
        {
            auto p = std::make_unique<PolyspectralProcessor>();
            heads.push_back (std::make_unique<PlayHead>());
            p->setPlayHead (heads.back().get());
            p->prepareToPlay (sr, 512);
            juce::AudioProcessor::TrackProperties props;
            props.name = sounds[k].name;
            if (! sounds[k].colour.isTransparent()) props.colour = sounds[k].colour;
            p->updateTrackProperties (props);
            tracks.push_back (std::move (p));
        }
        settle();
    }

    // the processors' timers send their track names to the hub
    void settle() { juce::MessageManager::getInstance()->runDispatchLoopUntil (800); }

    void play (double seconds)
    {
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        const int blocks = (int) (seconds * sr / 512);
        for (int b = 0; b < blocks; ++b)
        {
            for (size_t k = 0; k < tracks.size(); ++k)
            {
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < 512; ++i) buf.setSample (ch, i, sounds[k].sample (played + i, ch));
                heads[k]->samples = played;
                tracks[k]->processBlock (buf, midi);
            }
            played += 512;
            if (b % 8 == 7) juce::Thread::sleep (12);   // as in real time, give the analysis room
        }
        juce::Thread::sleep (120);
    }
};

static int indexOf (const Viewer& v, const juce::String& name, const juce::StringArray&)
{
    for (size_t i = 0; i < v.tracks().size(); ++i) if (v.tracks()[i].identity.name == name) return (int) i;
    return -1;
}

static float curveAt (const Viewer& v, int track, double f)
{
    const auto& g = v.grid();
    const int i = juce::jlimit (0, g.size() - 1, (int) std::lround (g.position (f) * (g.size() - 1)));
    float m = silenceDb;
    for (int k = juce::jmax (0, i - 2); k <= juce::jmin (g.size() - 1, i + 2); ++k) m = juce::jmax (m, v.tracks()[(size_t) track].curve[(size_t) k]);
    return m;
}

static void setParam (PolyspectralProcessor& p, const char* id, float value)
{
    auto* param = p.params.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

static void runChecks()
{
    Session s;
    s.play (2.5);
    auto& bass = *s.tracks[1];
    setParam (bass, "smoothing", 0.0f);
    std::unique_ptr<PolyspectralEditor> editor (static_cast<PolyspectralEditor*> (bass.createEditor()));
    for (int i = 0; i < 6; ++i) { editor->refresh(); juce::Thread::sleep (20); }
    auto& v = editor->getViewer();

    check (v.tracks().size() == 5, "the window of one track sees all five (" + juce::String ((int) v.tracks().size()) + ")");
    const int kick = indexOf (v, "Bombo", {}), bassIdx = indexOf (v, "Bajo", {}), piano = indexOf (v, "Piano", {}), voice = indexOf (v, "Voz", {});
    check (kick >= 0 && bassIdx >= 0 && piano >= 0 && voice >= 0, "each track arrives with its name");
    check (v.focusIndex() == bassIdx, "the focus starts on the window's own track");
    check (v.tracks()[(size_t) kick].identity.colour == juce::Colour (0xffc8473a), "and with its colour");
    bool loud = true;
    for (auto& t : v.tracks()) loud = loud && t.momentary > -40.0f && t.momentary < 0.0f;
    check (loud, "every track has a plausible momentary loudness");

    // without deharmonization, the bass shows its 2nd and 3rd harmonics
    const float h1 = curveAt (v, bassIdx, hz (33)), h2 = curveAt (v, bassIdx, hz (33) * 2), h3 = curveAt (v, bassIdx, hz (33) * 3);
    check (h2 > h1 - 12.0f && h3 > h1 - 16.0f, "bass harmonics visible: " + juce::String (h1, 1) + " / " + juce::String (h2, 1) + " / " + juce::String (h3, 1));

    // collisions: the kick is the bass's worst neighbour, and low
    float kickScore = v.tracks()[(size_t) kick].collision;
    check (kickScore > 0.5f, "the kick collides with the bass (" + juce::String (kickScore, 2) + ")");
    double lowest = 0.0, strongest = 0.0;
    for (int i = 0; i < v.grid().size(); ++i)
    {
        const auto& h = v.collisions()[(size_t) i];
        if (h.b == kick && h.strength > strongest) { strongest = h.strength; lowest = v.grid().frequency (i); }
    }
    check (lowest > 30.0 && lowest < 200.0, "where the kick and the bass collide: " + juce::String (lowest, 0) + " Hz");

    // deharmonization: the harmonics go down, the fundamental stays and is named A1
    setParam (bass, "deharm", 100.0f);
    for (int i = 0; i < 3; ++i) { editor->refresh(); juce::Thread::sleep (20); }
    const float d1 = curveAt (v, bassIdx, hz (33)), d2 = curveAt (v, bassIdx, hz (33) * 2), d3 = curveAt (v, bassIdx, hz (33) * 3);
    check (std::abs (d1 - h1) < 1.0f, "deharmonized: the fundamental stays (" + juce::String (d1 - h1, 1) + " dB)");
    check (h2 - d2 > 20.0f && h3 - d3 > 20.0f, "deharmonized: 2nd and 3rd harmonics down " + juce::String (h2 - d2, 1) + " / " + juce::String (h3 - d3, 1) + " dB");
    const auto& funds = v.tracks()[(size_t) bassIdx].fundamentals;
    bool a1 = false;
    for (auto& f : funds) a1 = a1 || std::abs (frequencyToMidi (f.freq) - 33.0) < 0.3;
    check (a1, "the bass fundamental is found and named " + noteName (33, Lang::es));

    // the piano chord: C4, E4 and G4 are three fundamentals when the piano is in focus
    v.setFocus (v.tracks()[(size_t) piano].id);
    for (int i = 0; i < 3; ++i) { editor->refresh(); juce::Thread::sleep (20); }
    juce::StringArray found;
    for (auto& f : v.tracks()[(size_t) piano].fundamentals) found.add (noteName (juce::roundToInt (frequencyToMidi (f.freq)), Lang::es));
    check (found.contains (u8 ("Do4")) && found.contains (u8 ("Mi4")) && found.contains (u8 ("Sol4")), "the piano chord: " + found.joinIntoString (", "));
    check (v.tracks()[(size_t) voice].collision > 0.0f, "the voice collides with the piano");

    // hiding a track takes it out of the collisions
    v.toggleVisible (v.tracks()[(size_t) voice].id);
    editor->refresh();
    check (v.tracks()[(size_t) voice].collision == 0.0f, "a hidden track does not collide");
    v.toggleVisible (v.tracks()[(size_t) voice].id);

    // freeze: nothing moves while new audio arrives
    setParam (bass, "freeze", 1.0f);
    editor->refresh();
    const auto frozen = v.tracks()[(size_t) bassIdx].curve;
    s.play (0.6);
    editor->refresh();
    check (frozen == v.tracks()[(size_t) bassIdx].curve, "freeze keeps the curves");
    setParam (bass, "freeze", 0.0f);

    // the session keeps the settings and the language
    {
        bass.language = Lang::en;
        bass.noteAxis = true;
        juce::MemoryBlock saved;
        bass.getStateInformation (saved);
        PolyspectralProcessor other;
        other.setStateInformation (saved.getData(), (int) saved.getSize());
        check (other.language == Lang::en && other.noteAxis && std::abs (other.params.getRawParameterValue ("deharm")->load() - 100.0f) < 0.01f,
               "a session restores language, axis and parameters");
    }
    editor.reset();

    // closing a track takes it out of the others' windows
    s.tracks.pop_back();
    std::unique_ptr<PolyspectralEditor> second (static_cast<PolyspectralEditor*> (s.tracks[0]->createEditor()));
    second->refresh();
    check (second->getViewer().tracks().size() == 4, "a removed track disappears from the others");
}

// Feeds processed ahead of time by different amounts are compared at the same moment.
static void runAlignment()
{
    juce::dsp::FFT fft (fftOrder);
    std::vector<float> scratch ((size_t) fftSize * 2);
    auto a = std::make_shared<Feed> (101), b = std::make_shared<Feed> (102);
    a->prepare (sr, 2); b->prepare (sr, 2);
    a->analyse (fft, scratch); b->analyse (fft, scratch);
    std::vector<float> block (512, 0.1f);
    auto feed = [&] (Feed& f, std::int64_t from, std::int64_t to) {
        for (auto p = from; p < to; p += 512) { f.push (block.data(), block.data(), 512, p, true); if ((p / 512) % 16 == 0) f.analyse (fft, scratch); }
        f.analyse (fft, scratch);
    };
    feed (*a, 0, 48000);
    feed (*b, 0, 48000 + 14400);   // B runs 300 ms ahead, as REAPER's anticipative processing can
    Viewer v;
    v.setOwnId (101);
    ViewSettings vs;
    v.update ({ a, b }, vs);
    const auto& t = v.tracks();
    std::int64_t posA = -1, posB = -1; double wall;
    a->frameInfo (t[0].lastSeq, posA, wall);
    b->frameInfo (t[1].lastSeq, posB, wall);
    check (posB <= posA && posB > posA - hopSize - 1, "a track ahead in time waits for the others (" + juce::String (posA) + " / " + juce::String (posB) + ")");
    juce::Thread::sleep (400);
    v.update ({ a, b }, vs);
    b->frameInfo (v.tracks()[1].lastSeq, posB, wall);
    check (posB > posA + 10000, "when the others stop, it catches up");
}

static void writePng (const juce::String& path, Lang lang, float deharm, bool notesAxis, bool any, int w, int h)
{
    Session s;
    s.play (2.6);
    auto& bass = *s.tracks[1];
    bass.language = lang;
    bass.noteAxis = notesAxis;
    setParam (bass, "deharm", deharm);
    if (any) setParam (bass, "collisions", 2.0f);
    std::unique_ptr<PolyspectralEditor> editor (static_cast<PolyspectralEditor*> (bass.createEditor()));
    editor->setSize (w, h);
    for (int i = 0; i < 6; ++i) { editor->refresh(); juce::Thread::sleep (20); }
    editor->refresh();
    auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (path));
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat png;
    check (stream.openedOk() && png.writeImageToStream (image, stream), "wrote " + out.getFullPathName());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add (argv[i]);

    if (args.contains ("--check"))
    {
        runAlignment();
        runChecks();
    }
    const int png = args.indexOf ("--png");
    if (png >= 0 && png + 1 < args.size())
    {
        const int d = args.indexOf ("--deharm");
        const int sz = args.indexOf ("--size");
        int w = 1280, h = 740;
        if (sz >= 0 && sz + 1 < args.size()) { w = args[sz + 1].upToFirstOccurrenceOf ("x", false, false).getIntValue(); h = args[sz + 1].fromFirstOccurrenceOf ("x", false, false).getIntValue(); }
        writePng (args[png + 1], args.contains ("--en") ? Lang::en : Lang::es, d >= 0 ? args[d + 1].getFloatValue() : 0.0f,
                  args.contains ("--notes-axis"), args.contains ("--any"), w, h);
    }
    std::printf (failures == 0 ? "\nall checks passed\n" : "\n%d checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
