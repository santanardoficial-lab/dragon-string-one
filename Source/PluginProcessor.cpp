#include "PluginProcessor.h"
#include "PluginEditor.h"

DragonAudioProcessor::DragonAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "DRAGON", Param::createLayout())
{
    for (int i = 0; i < Param::count; ++i)
        raw[(size_t) i] = state.getRawParameterValue (Param::info (i).id);

    presets.apply (0);
}

void DragonAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlockSize = juce::jmax (1, samplesPerBlock);
    chunkMidi.ensureSize (4096);
    engine.prepare (sampleRate);
    effects.prepare (sampleRate, maxBlockSize);
    keyboard.reset();
}

void DragonAudioProcessor::reset()
{
    engine.reset();
    effects.reset();
}

bool DragonAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void DragonAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int total = buffer.getNumSamples();
    keyboard.processNextMidiBuffer (midi, 0, total, true);

    // Algunos hosts envian bloques mayores que el anunciado: se procesan por partes
    for (int start = 0; start < total; start += maxBlockSize)
    {
        const int n = juce::jmin (maxBlockSize, total - start);
        juce::AudioBuffer<float> chunk (buffer.getArrayOfWritePointers(), 2, start, n);
        chunkMidi.clear();
        chunkMidi.addEvents (midi, start, n, -start);
        processChunk (chunk, chunkMidi);
    }

    levelLeft.store  (juce::jmax (levelLeft.load(),  buffer.getMagnitude (0, 0, total)));
    levelRight.store (juce::jmax (levelRight.load(), buffer.getMagnitude (1, 0, total)));
}

void DragonAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    ParamValues values;
    for (size_t i = 0; i < values.size(); ++i)
        values[i] = raw[i]->load();

    engine.render (buffer, midi, values);
    effects.process (buffer, values);
}

void DragonAudioProcessor::setCurrentProgram (int index)
{
    // Ignorar el mismo indice evita que el host pise el estado recien cargado
    if (index < 0 || index >= getNumPrograms() || index == program.load())
        return;

    program.store (index);
    presets.apply (index);
}

void DragonAudioProcessor::getStateInformation (juce::MemoryBlock& data)
{
    auto copy = state.copyState();
    copy.setProperty ("program", program.load(), nullptr);
    copy.setProperty ("width", editorWidth.load(), nullptr);

    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, data);
}

void DragonAudioProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;

    const auto tree = juce::ValueTree::fromXml (*xml);
    program.store (juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0)));
    editorWidth.store ((int) tree.getProperty ("width", 1600));
    state.replaceState (tree);
}

juce::AudioProcessorEditor* DragonAudioProcessor::createEditor() { return new DragonAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()         { return new DragonAudioProcessor(); }
