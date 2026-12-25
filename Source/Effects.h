#pragma once
#include "Voice.h"

// Cuerpo de violin -> Ganancia -> Filtro -> Reverberacion -> Panoramica y Volumen
class Effects
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, const ParamValues& v);

private:
    using Peak = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                                juce::dsp::IIR::Coefficients<float>>;
    static constexpr int numPeaks = 4;
    Peak peaks[numPeaks];
    juce::dsp::StateVariableTPTFilter<float> lowpass;
    juce::Reverb reverb;
    juce::SmoothedValue<float> gain, left, right, bodyMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> cutoff;
    juce::AudioBuffer<float> dry;
    double rate = 44100.0;
};
