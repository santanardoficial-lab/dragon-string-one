#include "Voice.h"

namespace
{
    constexpr int controlStep = 32;

    // Diente de sierra con correccion PolyBLEP para reducir aliasing
    inline float saw (double phase, double inc)
    {
        double v = 2.0 * phase - 1.0;
        if (phase < inc)            { const double t = phase / inc;          v -= t + t - t * t - 1.0; }
        else if (phase > 1.0 - inc) { const double t = (phase - 1.0) / inc;  v -= t * t + t + t + 1.0; }
        return (float) v;
    }
}

void StringVoice::startNote (int, float vel, juce::SynthesiserSound*, int wheel)
{
    velocity = vel;
    age = lfoPhase = 0.0f;
    controlCounter = 0;
    noiseState = 0.0f;
    pitchWheelMoved (wheel);

    for (int i = 0; i < numPlayers; ++i)
    {
        phase[(size_t) i] = random.nextDouble();
        drift[(size_t) i] = driftTarget[(size_t) i] = random.nextFloat() * 2.0f - 1.0f;
    }

    tone.prepare ({ getSampleRate(), 512, 1 });
    tone.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    tone.setResonance (0.8f);
    tone.reset();

    env.setSampleRate (getSampleRate());
    env.reset();
    updateEnvelope();
    env.noteOn();
}

void StringVoice::updateEnvelope()
{
    env.setParameters ({ values[Param::attack], 0.25f,
                         values[Param::sustain] * 0.01f, values[Param::release] });
}

void StringVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff) { env.noteOff(); return; }
    env.reset();
    clearCurrentNote();
}

void StringVoice::pitchWheelMoved (int v)        { bend = (float) (v - 8192) / 8192.0f * 2.0f; }
void StringVoice::controllerMoved (int c, int v) { if (c == 1) modWheel = (float) v / 127.0f; }

void StringVoice::updateControl()
{
    const double sr = getSampleRate();
    const float dt = (float) (controlStep / sr);
    age += dt;
    updateEnvelope();

    lfoPhase = std::fmod (lfoPhase + values[Param::lfoRate] * dt, 1.0);
    const float lfo = (float) std::sin (lfoPhase * juce::MathConstants<double>::twoPi);

    // El vibrato entra poco a poco, como en un violinista real
    const float fade = juce::jlimit (0.0f, 1.0f, (age - 0.12f) / 0.45f);
    const float depth = juce::jlimit (0.0f, 1.0f, values[Param::lfoDepth] * 0.01f + modWheel * 0.5f);
    const float vibrato = lfo * depth * 0.6f * fade;           // semitonos
    tremolo = 1.0f + lfo * depth * 0.18f * fade;

    const float note = (float) getCurrentlyPlayingNote() + bend + vibrato
                       + values[Param::tune] * 0.01f;
    const float spread = values[Param::ensemble] * 0.01f * 0.22f;
    const float offsets[numPlayers] = { 0.0f, -spread, spread, -12.0f, 12.0f };
    const bool newTarget = random.nextFloat() < 0.01f;

    for (int i = 0; i < numPlayers; ++i)
    {
        const auto k = (size_t) i;
        if (newTarget) driftTarget[k] = random.nextFloat() * 2.0f - 1.0f;
        drift[k] += (driftTarget[k] - drift[k]) * 0.02f;

        const float n = note + offsets[i] + drift[k] * 0.04f;
        const double hz = 440.0 * std::pow (2.0, (n - 69.0f) / 12.0);
        increment[k] = juce::jmin (0.45, hz / sr);
    }

    // El filtro sigue la altura de la nota y la fuerza del arco
    const double base = 440.0 * std::pow (2.0, (note - 69.0f) / 12.0);
    const double cutoff = base * (3.0 + 9.0 * velocity) + 900.0;
    tone.setCutoffFrequency ((float) juce::jmin (cutoff, sr * 0.45));
}

void StringVoice::renderNextBlock (juce::AudioBuffer<float>& out, int start, int num)
{
    if (! isVoiceActive())
        return;

    for (int s = 0; s < num; ++s)
    {
        if (controlCounter == 0) updateControl();
        controlCounter = (controlCounter + 1) % controlStep;

        const float octaveMix = values[Param::octave] * 0.01f;
        const float levels[numPlayers] = { 0.5f, 0.35f, 0.35f,
                                           juce::jmax (0.0f, -octaveMix) * 0.6f,
                                           juce::jmax (0.0f, octaveMix) * 0.45f };
        float mix = 0.0f;
        for (int i = 0; i < numPlayers; ++i)
        {
            const auto k = (size_t) i;
            mix += saw (phase[k], increment[k]) * levels[i];
            phase[k] += increment[k];
            if (phase[k] >= 1.0) phase[k] -= 1.0;
        }

        // Ruido de arco: mas fuerte al atacar la nota
        noiseState += 0.35f * ((random.nextFloat() * 2.0f - 1.0f) - noiseState);
        const float scrape = 1.0f + 3.0f * std::exp (-age * 14.0f);
        mix += noiseState * values[Param::bowNoise] * 0.0022f * scrape;

        const float sample = tone.processSample (0, mix) * env.getNextSample()
                             * tremolo * (0.12f + 0.2f * velocity);

        for (int ch = 0; ch < out.getNumChannels(); ++ch)
            out.addSample (ch, start + s, sample);

        if (! env.isActive())
        {
            clearCurrentNote();
            break;
        }
    }
}
