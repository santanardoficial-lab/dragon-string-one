#pragma once
#include "Parameters.h"

class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& s) : state (s) {}

    static int getNumPresets();
    static juce::String getName (int index);
    void apply (int index);
    bool saveToFile (const juce::File& file);
    bool loadFromFile (const juce::File& file);

private:
    void set (int param, float value);
    juce::AudioProcessorValueTreeState& state;
};
