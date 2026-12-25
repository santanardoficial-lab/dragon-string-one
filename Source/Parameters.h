#pragma once
#include <JuceHeader.h>

namespace Param
{
    // Las 11 primeras son perillas visibles; las 4 ultimas definen el timbre de cada preset
    enum Id { lfoRate, lfoDepth, tune, attack, sustain, release, gain, pan, volume,
              reverb, filter, ensemble, bowNoise, octave, body, count };
    constexpr int numKnobs = 11;

    struct Info { const char* id; const char* name; float min, max, mid, def; };
    const Info& info (int index);
    juce::String toText (int index, float value);
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
}
