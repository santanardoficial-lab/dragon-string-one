#pragma once
#include "Voice.h"

class SynthEngine
{
public:
    SynthEngine();
    void prepare (double sampleRate);
    void render (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, const ParamValues& v);
    void reset();

private:
    ParamValues values {};
    juce::Synthesiser synth;
};
