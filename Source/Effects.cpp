#include "Effects.h"

void Effects::prepare (double sampleRate, int maxBlock)
{
    rate = sampleRate;
    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };

    // Resonancias principales de la caja de un violin
    const float freq[numPeaks] = { 290.0f, 480.0f, 1100.0f, 2800.0f };
    const float q[numPeaks]    = { 3.0f, 2.5f, 1.8f, 1.5f };
    const float db[numPeaks]   = { 7.0f, 6.0f, 3.0f, 6.0f };

    for (int i = 0; i < numPeaks; ++i)
    {
        *peaks[i].state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            sampleRate, freq[i], q[i], juce::Decibels::decibelsToGain (db[i]));
        peaks[i].prepare (spec);
    }

    lowpass.prepare (spec);
    lowpass.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    reverb.setSampleRate (sampleRate);
    dry.setSize (2, maxBlock);

    for (auto* s : { &gain, &left, &right, &bodyMix })
        s->reset (sampleRate, 0.03);
    cutoff.reset (sampleRate, 0.03);
    cutoff.setCurrentAndTargetValue (9000.0f);
    reset();
}

void Effects::reset()
{
    for (auto& p : peaks) p.reset();
    lowpass.reset();
    reverb.reset();
}

void Effects::process (juce::AudioBuffer<float>& buffer, const ParamValues& v)
{
    const int n = buffer.getNumSamples();

    // Mezcla entre la senal directa y la resonada
    for (int ch = 0; ch < 2; ++ch)
        dry.copyFrom (ch, 0, buffer, ch, 0, n);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    for (auto& p : peaks) p.process (context);

    bodyMix.setTargetValue (v[Param::body] * 0.01f);
    gain.setTargetValue (juce::Decibels::decibelsToGain (v[Param::gain]));
    cutoff.setTargetValue (juce::jmin (v[Param::filter], (float) rate * 0.45f));

    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        const float mix = bodyMix.getNextValue();
        const float g = gain.getNextValue();
        lowpass.setCutoffFrequency (cutoff.getNextValue());

        for (int ch = 0; ch < 2; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            float x = dry.getSample (ch, i) * (1.0f - mix) + d[i] * mix * 0.6f;
            x = std::tanh (x * g);                 // saturacion suave
            d[i] = lowpass.processSample (ch, x);
        }
    }

    const float wet = v[Param::reverb] * 0.01f;
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.55f + 0.38f * wet;
    rp.damping  = 0.4f;
    rp.wetLevel = wet * 0.35f;
    rp.dryLevel = 0.5f * (1.0f - 0.35f * wet);     // juce::Reverb multiplica el seco por 2
    rp.width    = 1.0f;
    reverb.setParameters (rp);
    reverb.processStereo (l, r, n);

    const float volume = v[Param::volume] <= -59.9f ? 0.0f
                                                    : juce::Decibels::decibelsToGain (v[Param::volume]);
    const float pan = v[Param::pan] * 0.01f;
    left.setTargetValue  (volume * juce::jmin (1.0f, 1.0f - pan));
    right.setTargetValue (volume * juce::jmin (1.0f, 1.0f + pan));

    for (int i = 0; i < n; ++i)
    {
        l[i] *= left.getNextValue();
        r[i] *= right.getNextValue();
    }
}
