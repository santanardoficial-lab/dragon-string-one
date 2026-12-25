#pragma once
#include "SynthEngine.h"
#include "Effects.h"
#include "PresetManager.h"

class DragonAudioProcessor : public juce::AudioProcessor
{
public:
    DragonAudioProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                { return true; }
    const juce::String getName() const override    { return "DragonStringOne"; }
    bool acceptsMidi() const override              { return true; }
    bool producesMidi() const override             { return false; }
    double getTailLengthSeconds() const override   { return 8.0; }

    int getNumPrograms() override                  { return PresetManager::getNumPresets(); }
    int getCurrentProgram() override               { return program.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int i) override { return PresetManager::getName (i); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;
    PresetManager presets { state };
    juce::MidiKeyboardState keyboard;
    std::atomic<float> levelLeft { 0.0f }, levelRight { 0.0f };
    std::atomic<int> editorWidth { 1600 };

private:
    void processChunk (juce::AudioBuffer<float>&, juce::MidiBuffer&);

    std::array<std::atomic<float>*, Param::count> raw {};
    std::atomic<int> program { 0 };
    SynthEngine engine;
    Effects effects;
    juce::MidiBuffer chunkMidi;
    int maxBlockSize = 512;
};
