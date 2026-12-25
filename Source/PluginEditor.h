#pragma once
#include "PluginProcessor.h"

class DragonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DragonLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
};

// Lienzo de diseno fijo (1672 x 941) que el editor escala al tamano de la ventana
class DragonPanel : public juce::Component, private juce::Timer
{
public:
    explicit DragonPanel (DragonAudioProcessor&);
    ~DragonPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int width = 1672, height = 941;

private:
    void timerCallback() override;
    void selectPreset (int index);
    void chooseFile (bool saving);

    DragonAudioProcessor& processor;
    juce::Image background;
    juce::Slider knobs[Param::numKnobs];
    juce::Label valueLabels[Param::numKnobs];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachments[Param::numKnobs];
    juce::ComboBox presetBox;
    juce::TextButton previous, next, about, save { "Guardar" }, load { "Abrir" };
    juce::MidiKeyboardComponent keys;
    std::unique_ptr<juce::FileChooser> chooser;
    float meterLeft = 0.0f, meterRight = 0.0f;
    int shownProgram = -1;
};

class DragonAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit DragonAudioProcessorEditor (DragonAudioProcessor&);
    ~DragonAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    void resized() override;

private:
    DragonAudioProcessor& processor;
    DragonLookAndFeel look;
    DragonPanel panel;
};
