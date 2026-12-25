#include "PluginEditor.h"
#include <BinaryData.h>

namespace
{
    const juce::Colour red { 0xffe31b12 };
    // Centros de las perillas sobre el arte, en el orden de Param::Id
    const juce::Point<int> knobCentres[Param::numKnobs] = {
        { 135, 508 }, { 322, 508 }, { 511, 508 },
        { 708, 508 }, { 858, 508 }, { 1006, 508 }, { 1156, 508 },
        { 1397, 372 }, { 1531, 372 }, { 1397, 514 }, { 1531, 514 } };
}

DragonLookAndFeel::DragonLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff070707));
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId, red);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0c0c0c));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff8c0d08));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff140303));
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
}

juce::Font DragonLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), 25.0f, juce::Font::plain));
}

void DragonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, juce::Slider&)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto c = area.getCentre();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    auto circle = [&] (float radius) { return juce::Rectangle<float> (radius * 2, radius * 2).withCentre (c); };

    g.setColour (juce::Colour (0xff050303));
    g.fillEllipse (circle (r + 2.0f));

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, angle, true);
    g.setColour (juce::Colour (0xff3a0a08));
    g.strokePath (track, juce::PathStrokeType (4.0f));
    g.setColour (red);
    g.strokePath (value, juce::PathStrokeType (4.0f));

    g.setGradientFill ({ juce::Colour (0xff4a4a4a), c.x - r * 0.5f, c.y - r * 0.6f,
                         juce::Colour (0xff0d0d0d), c.x + r * 0.5f, c.y + r * 0.7f, false });
    g.fillEllipse (circle (r - 7.0f));
    g.setColour (juce::Colour (0xff8a120d));
    g.drawEllipse (circle (r - 7.0f), 2.0f);

    g.setColour (juce::Colours::white);
    g.drawLine ({ c.getPointOnCircumference (r * 0.32f, angle),
                  c.getPointOnCircumference (r - 10.0f, angle) }, 3.5f);
}

DragonPanel::DragonPanel (DragonAudioProcessor& p)
    : processor (p),
      background (juce::ImageCache::getFromMemory (BinaryData::Background_png, BinaryData::Background_pngSize)),
      keys (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    for (int i = 0; i < Param::numKnobs; ++i)
    {
        const juce::String id (Param::info (i).id);
        auto& k = knobs[i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        k.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (k);
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.state, id, k);
        k.setDoubleClickReturnValue (true, Param::info (i).def);
        k.setTitle (processor.state.getParameter (id)->getName (64));

        auto& label = valueLabels[i];
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colours::white);
        label.setColour (juce::Label::backgroundColourId, juce::Colour (0xd0000000));
        label.setFont (juce::Font (juce::FontOptions (16.0f)));
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);
        k.onValueChange = [this, i]
        {
            valueLabels[i].setText (Param::toText (i, (float) knobs[i].getValue()), juce::dontSendNotification);
        };
        k.onValueChange();
    }

    for (int i = 0; i < PresetManager::getNumPresets(); ++i)
        presetBox.addItem (PresetManager::getName (i), i + 1);
    presetBox.setJustificationType (juce::Justification::centred);
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
            selectPreset (presetBox.getSelectedId() - 1);
    };
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    shownProgram = processor.getCurrentProgram();
    addAndMakeVisible (presetBox);

    // Botones invisibles colocados sobre las flechas y el texto del arte
    for (auto* b : { &previous, &next, &about })
    {
        b->setAlpha (0.0f);
        b->setMouseCursor (juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible (b);
    }
    const int total = PresetManager::getNumPresets();
    previous.onClick = [this, total] { selectPreset ((processor.getCurrentProgram() + total - 1) % total); };
    next.onClick     = [this, total] { selectPreset ((processor.getCurrentProgram() + 1) % total); };
    about.onClick = [this]
    {
        juce::AlertWindow::showAsync (juce::MessageBoxOptions()
            .withIconType (juce::MessageBoxIconType::InfoIcon)
            .withTitle ("Dragon String One")
            .withMessage (juce::String::fromUTF8 ("by Dragon\nVersi\xc3\xb3n 1.0.0\nInstrumento de cuerdas por s\xc3\xadntesis"))
            .withButton ("Cerrar")
            .withAssociatedComponent (this), nullptr);
    };

    save.onClick = [this] { chooseFile (true); };
    load.onClick = [this] { chooseFile (false); };
    addAndMakeVisible (save);
    addAndMakeVisible (load);

    keys.setAvailableRange (21, 108);             // 88 teclas, La0 a Do8
    keys.setLowestVisibleKey (21);
    keys.setScrollButtonsVisible (false);
    keys.setOctaveForMiddleC (5);               // igual que FL Studio
    keys.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, red.withAlpha (0.85f));
    keys.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, red.withAlpha (0.3f));
    addAndMakeVisible (keys);

    setSize (width, height);
    startTimerHz (30);
}

DragonPanel::~DragonPanel() { stopTimer(); }

void DragonPanel::selectPreset (int index)
{
    if (index == processor.getCurrentProgram())
        processor.presets.apply (index);          // recarga el preset ya elegido
    else
        processor.setCurrentProgram (index);

    processor.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
    shownProgram = -1;
}

void DragonPanel::chooseFile (bool saving)
{
    chooser = std::make_unique<juce::FileChooser> (saving ? "Guardar preset" : "Abrir preset",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.xml");

    const int flags = juce::FileBrowserComponent::canSelectFiles
                      | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                                : juce::FileBrowserComponent::openMode);

    chooser->launchAsync (flags, [safe = juce::Component::SafePointer<DragonPanel> (this), saving] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (safe == nullptr || file == juce::File())
            return;

        const bool ok = saving ? safe->processor.presets.saveToFile (file.withFileExtension ("xml"))
                               : safe->processor.presets.loadFromFile (file);
        if (ok)
        {
            safe->presetBox.setSelectedId (0, juce::dontSendNotification);
            safe->presetBox.setText (file.getFileNameWithoutExtension(), juce::dontSendNotification);
        }
        else
            juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                .withIconType (juce::MessageBoxIconType::WarningIcon)
                .withTitle ("Preset")
                .withMessage (saving ? "No se pudo guardar el archivo." : "El archivo no es un preset de Dragon String One.")
                .withButton ("Cerrar"), nullptr);
    });
}

void DragonPanel::timerCallback()
{
    meterLeft  = juce::jmax (processor.levelLeft.exchange (0.0f),  meterLeft * 0.82f);
    meterRight = juce::jmax (processor.levelRight.exchange (0.0f), meterRight * 0.82f);
    repaint (1598, 34, 48, 424);

    if (shownProgram != processor.getCurrentProgram())
    {
        shownProgram = processor.getCurrentProgram();
        presetBox.setSelectedId (shownProgram + 1, juce::dontSendNotification);
    }
}

void DragonPanel::paint (juce::Graphics& g)
{
    g.drawImage (background, getLocalBounds().toFloat());

    // Medidores LED reales: 24 segmentos, de -48 a 0 dB
    g.setColour (juce::Colour (0xff060202));
    g.fillRect (1600, 36, 44, 420);

    for (int ch = 0; ch < 2; ++ch)
    {
        const float db = juce::Decibels::gainToDecibels (ch == 0 ? meterLeft : meterRight, -60.0f);
        const int lit = juce::roundToInt (juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f) * 24.0f);

        for (int i = 0; i < 24; ++i)
        {
            g.setColour (i < lit ? (i >= 21 ? juce::Colour (0xffffc04a) : juce::Colour (0xffff2a1c))
                                 : juce::Colour (0xff350806));
            g.fillEllipse (1605.0f + (float) ch * 20.0f, 438.0f - (float) i * 17.0f, 13.0f, 13.0f);
        }
    }
}

void DragonPanel::resized()
{
    for (int i = 0; i < Param::numKnobs; ++i)
    {
        const auto c = knobCentres[i];
        const bool small = i >= 7;                // perillas del bloque derecho
        const int size = small ? 84 : 100;
        knobs[i].setBounds (juce::Rectangle<int> (size, size).withCentre (c));
        valueLabels[i].setBounds (c.x - 46, c.y + (small ? 34 : 50), 92, small ? 17 : 19);
    }

    presetBox.setBounds (600, 22, 450, 36);
    previous.setBounds (514, 22, 40, 40);
    next.setBounds (1117, 22, 40, 40);
    about.setBounds (40, 24, 115, 30);
    save.setBounds (1190, 26, 92, 30);
    load.setBounds (1290, 26, 92, 30);
    keys.setBounds (40, 674, 1590, 214);
    keys.setKeyWidth (1590.0f / 52.0f);
}

DragonAudioProcessorEditor::DragonAudioProcessorEditor (DragonAudioProcessor& p)
    : AudioProcessorEditor (p), processor (p), panel (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);

    int w = processor.editorWidth.load();
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        w = juce::jmin (w, display->userArea.getWidth() - 60,
                        (display->userArea.getHeight() - 120) * DragonPanel::width / DragonPanel::height);
    w = juce::jlimit (836, 2508, w);

    setResizable (true, true);
    setResizeLimits (836, 470, 2508, 1412);
    getConstrainer()->setFixedAspectRatio ((double) DragonPanel::width / DragonPanel::height);
    setSize (w, juce::roundToInt (w * (double) DragonPanel::height / DragonPanel::width));
}

DragonAudioProcessorEditor::~DragonAudioProcessorEditor() { setLookAndFeel (nullptr); }

void DragonAudioProcessorEditor::resized()
{
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / DragonPanel::width));
    processor.editorWidth.store (getWidth());
}
