#include "PresetManager.h"

namespace
{
    struct Preset { const char* name; float values[Param::count]; };
    const Preset presets[] = {
        #include "FactoryPresets.inc"
    };
}

int PresetManager::getNumPresets()          { return (int) std::size (presets); }
juce::String PresetManager::getName (int i) { return presets[juce::jlimit (0, getNumPresets() - 1, i)].name; }

void PresetManager::set (int param, float value)
{
    if (auto* p = state.getParameter (Param::info (param).id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void PresetManager::apply (int index)
{
    const auto& preset = presets[juce::jlimit (0, getNumPresets() - 1, index)];
    for (int i = 0; i < Param::count; ++i)
        set (i, preset.values[i]);
}

bool PresetManager::saveToFile (const juce::File& file)
{
    juce::XmlElement root ("DRAGON");
    root.setAttribute ("preset", file.getFileNameWithoutExtension());

    for (int i = 0; i < Param::count; ++i)
    {
        auto* e = root.createNewChildElement ("PARAM");
        e->setAttribute ("id", Param::info (i).id);
        e->setAttribute ("value", (double) state.getRawParameterValue (Param::info (i).id)->load());
    }
    return root.writeTo (file);
}

bool PresetManager::loadFromFile (const juce::File& file)
{
    const auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("DRAGON"))
        return false;

    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
        for (int i = 0; i < Param::count; ++i)
            if (e->getStringAttribute ("id") == Param::info (i).id)
                set (i, (float) e->getDoubleAttribute ("value", Param::info (i).def));
    return true;
}
