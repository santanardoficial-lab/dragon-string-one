#include "SynthEngine.h"

SynthEngine::SynthEngine()
{
    for (int i = 0; i < 16; ++i)
        synth.addVoice (new StringVoice (values));

    synth.addSound (new StringSound());
}

void SynthEngine::prepare (double sampleRate) { synth.setCurrentPlaybackSampleRate (sampleRate); }
void SynthEngine::reset()                     { synth.allNotesOff (0, false); }

void SynthEngine::render (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, const ParamValues& v)
{
    values = v;
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());
}
