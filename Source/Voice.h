#pragma once
#include <JuceHeader.h>
#include <array>
#include "Parameters.h"

// Valores del bloque actual, compartidos por todas las voces
using ParamValues = std::array<float, Param::count>;

struct StringSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override     { return true; }
    bool appliesToChannel (int) override  { return true; }
};

class StringVoice : public juce::SynthesiserVoice
{
public:
    explicit StringVoice (const ParamValues& v) : values (v) {}

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<StringSound*> (s) != nullptr; }
    void startNote (int note, float velocity, juce::SynthesiserSound*, int wheel) override;
    void stopNote (float velocity, bool allowTailOff) override;
    void pitchWheelMoved (int value) override;
    void controllerMoved (int controller, int value) override;
    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override;

private:
    static constexpr int numPlayers = 5;   // 3 instrumentistas + octava inferior y superior
    void updateControl();
    void updateEnvelope();

    const ParamValues& values;
    juce::ADSR env;
    juce::dsp::StateVariableTPTFilter<float> tone;
    juce::Random random;
    std::array<double, numPlayers> phase {}, increment {};
    std::array<float, numPlayers> drift {}, driftTarget {};
    double lfoPhase = 0.0;
    float velocity = 0.0f, bend = 0.0f, modWheel = 0.0f, age = 0.0f,
          tremolo = 1.0f, noiseState = 0.0f;
    int controlCounter = 0;
};
