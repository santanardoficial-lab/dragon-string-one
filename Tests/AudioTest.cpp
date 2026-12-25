// Prueba sin DAW: sonido de cada preset, efecto de cada parametro, MIDI, estado e interfaz
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    if (! ok) { ++failures; std::printf ("FALLO: %s\n", what.toRawUTF8()); }
}

static std::vector<float> render (DragonAudioProcessor& p, float& tail)
{
    p.prepareToPlay (44100.0, 512);
    p.reset();
    std::vector<float> out;
    for (int b = 0; b < 260; ++b)
    {
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        if (b == 0)   for (int n : { 55, 62, 71 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
        if (b == 130) for (int n : { 55, 62, 71 }) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        p.processBlock (buffer, midi);
        for (int i = 0; i < 512; ++i)
            for (int ch = 0; ch < 2; ++ch) out.push_back (buffer.getSample (ch, i));
    }
    tail = std::abs (out.back());
    return out;
}

static double difference (const std::vector<float>& a, const std::vector<float>& b)
{
    double d = 0, e = 1e-12;
    for (size_t i = 0; i < a.size(); ++i) { d += std::pow (a[i] - b[i], 2.0); e += a[i] * a[i]; }
    return std::sqrt (d / e);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    DragonAudioProcessor p;
    float tail = 0;

    std::vector<std::vector<float>> all;
    for (int i = 0; i < p.getNumPrograms(); ++i)
    {
        p.presets.apply (i);
        auto x = render (p, tail);
        float peak = 0; double sum = 0; bool finite = true;
        for (float s : x) { peak = juce::jmax (peak, std::abs (s)); sum += s * s; finite &= std::isfinite (s); }
        std::printf ("%-18s pico %.3f  rms %.4f\n", p.getProgramName (i).toRawUTF8(), peak, std::sqrt (sum / (double) x.size()));
        check (finite && peak > 0.02f && peak < 1.0f, p.getProgramName (i));
        for (auto& other : all) check (difference (other, x) > 0.05, "preset repetido");
        all.push_back (std::move (x));
    }

    // Cada parametro, llevado de un extremo al otro, debe cambiar el audio
    for (int i = 0; i < Param::count; ++i)
    {
        p.presets.apply (0);
        auto* param = p.state.getParameter (Param::info (i).id);
        param->setValueNotifyingHost (0.1f);
        auto low = render (p, tail);
        param->setValueNotifyingHost (0.9f);
        check (difference (low, render (p, tail)) > 0.01, juce::String ("sin efecto: ") + Param::info (i).id);
    }

    p.presets.apply (0);
    render (p, tail);
    check (tail < 0.001f, "nota colgada");

    p.setCurrentProgram (5);
    p.state.getParameter ("filter")->setValueNotifyingHost (0.33f);
    juce::MemoryBlock saved;
    p.getStateInformation (saved);
    DragonAudioProcessor restored;
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    check (restored.getCurrentProgram() == 5, "programa guardado");
    check (std::abs (restored.state.getParameter ("filter")->getValue() - 0.33f) < 0.001f, "estado guardado");

    auto file = juce::File::createTempFile (".xml");
    check (p.presets.saveToFile (file) && restored.presets.loadFromFile (file), "preset en archivo");
    file.deleteFile();

    if (argc > 1)
    {
        p.setCurrentProgram (0);
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        editor->setSize (1600, 901);
        auto image = editor->createComponentSnapshot (editor->getLocalBounds());
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        out.deleteFile();
        juce::FileOutputStream stream (out);
        juce::PNGImageFormat().writeImageToStream (image, stream);
    }

    std::printf (failures == 0 ? "TODAS LAS PRUEBAS PASARON\n" : "%d FALLOS\n", failures);
    return failures == 0 ? 0 : 1;
}
