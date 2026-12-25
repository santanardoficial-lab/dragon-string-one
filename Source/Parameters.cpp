#include "Parameters.h"

namespace Param
{
    static const Info table[count] = {
        { "lfoRate",  "Tasa de LFO",          0.1f,   12.0f,    5.0f,  5.4f },
        { "lfoDepth", "Profundidad de LFO",   0.0f,  100.0f,   50.0f, 25.0f },
        { "tune",     "Afinacion",         -100.0f,  100.0f,    0.0f,  0.0f },
        { "attack",   "Ataque",               0.005f,  4.0f,    0.5f,  0.15f },
        { "sustain",  "Sostenido",            0.0f,  100.0f,   50.0f, 85.0f },
        { "release",  "Liberacion",           0.02f,   6.0f,    1.0f,  0.6f },
        { "gain",     "Ganancia",           -12.0f,   12.0f,    0.0f,  0.0f },
        { "pan",      "Panoramica",        -100.0f,  100.0f,    0.0f,  0.0f },
        { "volume",   "Volumen",            -60.0f,    6.0f,  -12.0f, -6.0f },
        { "reverb",   "Reverberacion",        0.0f,  100.0f,   50.0f, 30.0f },
        { "filter",   "Filtro",             200.0f, 20000.0f, 3000.0f, 9000.0f },
        { "ensemble", "Conjunto",             0.0f,  100.0f,   50.0f, 25.0f },
        { "bowNoise", "Ruido de arco",        0.0f,  100.0f,   50.0f, 25.0f },
        { "octave",   "Capa de octava",    -100.0f,  100.0f,    0.0f,  0.0f },
        { "body",     "Cuerpo de violin",     0.0f,  100.0f,   50.0f, 70.0f } };

    const Info& info (int index) { return table[index]; }

    juce::String toText (int i, float v)
    {
        switch (i)
        {
            case lfoRate:  return juce::String (v, 2) + " Hz";
            case tune:     return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " cent";
            case attack:
            case release:  return v < 1.0f ? juce::String (juce::roundToInt (v * 1000)) + " ms"
                                           : juce::String (v, 2) + " s";
            case gain:
            case volume:   return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
            case pan:
            {
                const int p = juce::roundToInt (v);
                return p == 0 ? "Centro" : juce::String (std::abs (p)) + (p < 0 ? " I" : " D");
            }
            case filter:   return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                               : juce::String (juce::roundToInt (v)) + " Hz";
            default:       return juce::String (juce::roundToInt (v)) + " %";
        }
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        for (int i = 0; i < count; ++i)
        {
            const auto& p = table[i];
            juce::NormalisableRange<float> range (p.min, p.max);
            const float centre = (p.min + p.max) * 0.5f;

            if (std::abs (p.mid - centre) > 0.001f)
                range.setSkewForCentre (p.mid);

            const juce::String name = juce::String (p.name)
                .replace ("Afinacion", juce::String::fromUTF8 ("Afinaci\xc3\xb3n"))
                .replace ("Liberacion", juce::String::fromUTF8 ("Liberaci\xc3\xb3n"))
                .replace ("Panoramica", juce::String::fromUTF8 ("Panor\xc3\xa1mica"))
                .replace ("Reverberacion", juce::String::fromUTF8 ("Reverberaci\xc3\xb3n"))
                .replace ("violin", juce::String::fromUTF8 ("viol\xc3\xadn"));

            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { p.id, 1 }, name, range, p.def,
                juce::AudioParameterFloatAttributes()
                    .withStringFromValueFunction ([i] (float v, int) { return toText (i, v); })
                    .withValueFromStringFunction ([i] (const juce::String& s)
                    {
                        float v = s.getFloatValue();
                        if ((i == attack || i == release) && s.containsIgnoreCase ("ms")) v *= 0.001f;
                        if (i == filter && s.containsIgnoreCase ("k")) v *= 1000.0f;
                        if (i == pan && s.containsIgnoreCase ("I")) v = -std::abs (v);
                        return v;
                    })));
        }
        return layout;
    }
}
