// Polyspectral — parameters and interface texts
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace polyspectral
{

// Source texts are UTF-8: always convert them with this.
inline juce::String u8 (const char* text) { return juce::String::fromUTF8 (text); }

enum class Lang { en = 0, es = 1 };
inline juce::String tr (Lang l, const char* en, const char* es) { return u8 (l == Lang::es ? es : en); }
inline juce::String localNumber (juce::String t, Lang lang) { return lang == Lang::es ? t.replaceCharacter ('.', ',') : t; }

// toUpperCase() does not change accented letters: finish the job for Spanish.
inline juce::String caps (const juce::String& t)
{
    auto r = t.toUpperCase();
    const char* pairs[][2] { { "á", "Á" }, { "é", "É" }, { "í", "Í" }, { "ó", "Ó" }, { "ú", "Ú" }, { "ñ", "Ñ" }, { "ü", "Ü" } };
    for (auto& pr : pairs) r = r.replace (juce::String::fromUTF8 (pr[0]), juce::String::fromUTF8 (pr[1]));
    return r;
}

//==============================================================================
struct FloatSpec
{
    const char* id;
    const char* en;
    const char* es;
    float min, max, def, centre, step;
    const char* unit;
    int decimals;
    const char* noteEn;
    const char* noteEs;
};

inline const std::vector<FloatSpec>& floatSpecs()
{
    static const std::vector<FloatSpec> specs {
        { "response",  "Response",  "Respuesta",   20.0f, 5000.0f, 300.0f, 300.0f, 1.0f, "ms", 0,
          "How quickly the curves follow the sound: short for detail, long for the overall balance",
          "Qué tan rápido siguen las curvas al sonido: corto para el detalle, largo para el balance general" },
        { "tilt",      "Slope",     "Pendiente",   0.0f, 6.0f, 3.0f, 3.0f, 0.5f, "dB/oct", 1,
          "Raises the highs and lowers the lows around 1 kHz. 3 dB/oct shows pink noise as a flat line, closer to how we hear a mix",
          "Sube los agudos y baja los graves alrededor de 1 kHz. Con 3 dB/oct el ruido rosa se ve plano, más cerca de cómo oímos una mezcla" },
        { "floor",     "Floor",     "Piso",        -140.0f, -30.0f, -96.0f, -85.0f, 1.0f, "dB", 0,
          "The lowest level shown", "El nivel más bajo que se muestra" },
        { "top",       "Top",       "Techo",       -40.0f, 24.0f, 0.0f, -8.0f, 1.0f, "dB", 0,
          "The highest level shown", "El nivel más alto que se muestra" },
        { "deharm",    "Deharmonize", "Deharmonizar", 0.0f, 100.0f, 0.0f, 50.0f, 1.0f, "%", 0,
          "Lowers the harmonics of every harmonic sound, leaving its fundamentals. At 100 % each harmonic goes down to the level around it",
          "Baja los armónicos de cada sonido armónico y deja sus fundamentales. Al 100 % cada armónico baja hasta el nivel que lo rodea" },
        { "tolerance", "Tolerance", "Tolerancia",  5.0f, 100.0f, 25.0f, 30.0f, 1.0f, "cents", 0,
          "How far from an exact multiple a peak can be and still count as a harmonic. Raise it for inharmonic sounds (piano, bells, strings)",
          "Cuánto puede alejarse un pico de un múltiplo exacto y seguir contando como armónico. Subila para sonidos poco armónicos (piano, campanas, cuerdas)" },
        { "harmonics", "Harmonics", "Armónicos",   2.0f, 64.0f, 32.0f, 20.0f, 1.0f, "", 0,
          "How many harmonics of each fundamental are lowered", "Cuántos armónicos de cada fundamental se bajan" },
        { "threshold", "Threshold", "Umbral",      -100.0f, 0.0f, -60.0f, -50.0f, 1.0f, "dB", 0,
          "Below this level a track does not count for collisions", "Por debajo de este nivel una pista no cuenta para las colisiones" },
        { "closeness", "Closeness", "Cercanía",    1.0f, 30.0f, 9.0f, 9.0f, 0.5f, "dB", 1,
          "Two tracks collide where they are this close in level", "Dos pistas chocan donde están así de cerca en nivel" },
    };
    return specs;
}

struct ChoiceSpec
{
    const char* id;
    const char* en;
    const char* es;
    std::vector<const char*> itemsEn, itemsEs;
    int def;
    const char* noteEn;
    const char* noteEs;
};

inline const std::vector<ChoiceSpec>& choiceSpecs()
{
    static const std::vector<ChoiceSpec> specs {
        { "smoothing", "Smoothing", "Suavizado",
          { "Off", "1/48 oct", "1/24 oct", "1/12 oct", "1/6 oct", "1/3 oct" },
          { "No", "1/48 oct", "1/24 oct", "1/12 oct", "1/6 oct", "1/3 oct" }, 2,
          "Averages the spectrum over a fraction of an octave. Off keeps every peak at its height",
          "Promedia el espectro en una fracción de octava. Sin suavizado cada pico conserva su altura" },
        { "collisions", "Collisions", "Colisiones",
          { "Off", "This track", "Any two" },
          { "No", "Esta pista", "Cualquier par" }, 1,
          "This track: where the track of this window competes with another one. Any two: wherever two tracks compete",
          "Esta pista: donde la pista de esta ventana compite con otra. Cualquier par: donde sea que dos pistas compitan" },
    };
    return specs;
}
inline double smoothingOctaves (int index)
{
    static const double v[] { 0.0, 1.0 / 48, 1.0 / 24, 1.0 / 12, 1.0 / 6, 1.0 / 3 };
    return v[juce::jlimit (0, 5, index)];
}

struct BoolSpec
{
    const char* id;
    const char* en;
    const char* es;
    bool def;
    const char* noteEn;
    const char* noteEs;
};

inline const std::vector<BoolSpec>& boolSpecs()
{
    static const std::vector<BoolSpec> specs {
        { "normalize", "Normalize", "Normalizar", false,
          "Each curve with its loudest point at the top: compares shapes, not levels",
          "Cada curva con su punto más fuerte arriba: compara formas, no niveles" },
        { "peaks",     "Peaks",     "Máximos",    false,
          "Keeps the highest level each frequency reached (a click on the graph clears it)",
          "Guarda el nivel más alto que alcanzó cada frecuencia (un clic en el gráfico lo borra)" },
        { "infinite",  "Infinite",  "Infinito",   false,
          "Averages everything since it was turned on: the overall spectrum of a whole passage",
          "Promedia todo desde que se encendió: el espectro de conjunto de un pasaje entero" },
        { "freeze",    "Freeze",    "Congelar",   false,
          "Stops the curves where they are", "Detiene las curvas donde están" },
        { "notes",     "Notes",     "Notas",      true,
          "Names the fundamentals found by deharmonization, on the track in focus",
          "Nombra las fundamentales que encuentra la deharmonización, en la pista en foco" },
    };
    return specs;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : floatSpecs())
    {
        juce::NormalisableRange<float> range (s.min, s.max, s.step);
        if (s.centre > s.min && s.centre < s.max && std::abs (s.centre - 0.5f * (s.min + s.max)) > 0.01f * (s.max - s.min))
            range.setSkewForCentre (s.centre);
        const auto unit = juce::String (s.unit);
        const int decimals = s.decimals;
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { s.id, 1 }, s.en, range, s.def,
            juce::AudioParameterFloatAttributes()
                .withLabel (unit)
                .withStringFromValueFunction ([decimals] (float v, int) { return juce::String (v, decimals); })));
    }
    for (const auto& s : choiceSpecs())
    {
        juce::StringArray items;
        for (auto* i : s.itemsEn) items.add (i);
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { s.id, 1 }, s.en, items, s.def));
    }
    for (const auto& s : boolSpecs())
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { s.id, 1 }, s.en, s.def));
    return layout;
}

inline juce::String noteName (int midi, Lang lang)
{
    static const char* en[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* es[] { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    const int pc = ((midi % 12) + 12) % 12;
    const int octave = midi / 12 - 1 - (midi < 0 && midi % 12 != 0 ? 1 : 0);
    return u8 (lang == Lang::es ? es[pc] : en[pc]) + juce::String (octave);
}

} // namespace polyspectral
