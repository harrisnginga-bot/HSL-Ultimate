#include "PluginEditor.h"

// BRIGADA -- pedale CE-1 : boitier bleu-gris martele, gros knobs noirs,
// switch Chorus/Vibrato, LED rouge. Ajouts HSL sur plaque sombre en bas.

namespace
{
    const juce::Colour bodyTop { 0xff7492b2 };
    const juce::Colour body    { 0xff55708f };
    const juce::Colour plate   { 0xff3c546e };
    const juce::Colour ink     { 0xfff4f7fa };
    const juce::Colour muted   { 0xffc9d8e6 };
    const juce::Colour orange  { 0xffff8c42 };
    const juce::Colour sky     { 0xff8fd8ff };
    const juce::Colour ledRed  { 0xffff3b30 };

    hsl::Palette brigadaPalette()
    {
        hsl::Palette p;
        p.panelTop = bodyTop; p.panelBottom = body;
        p.well = juce::Colour (0xff2c4258);
        p.text = ink;         p.muted = muted;
        p.accent = orange;    p.accent2 = sky;
        p.knobTop = juce::Colour (0xff3a3a41);
        p.knobBottom = juce::Colour (0xff0d0d10);
        p.knobEdge = juce::Colour (0xff191920);
        p.pointer = ink;
        p.capTop = juce::Colour (0xff3a3a41);
        p.capBottom = juce::Colour (0xff17171b);
        return p;
    }
}

BrigadaAudioProcessorEditor::BrigadaAudioProcessorEditor (BrigadaAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lookAndFeel (brigadaPalette())
{
    setLookAndFeel (&lookAndFeel);
    setSize (700, 470);
    setResizable (true, true);
    setResizeLimits (620, 420, 1000, 660);
    initKnob (levelKnob,  "level",   "LEVEL",     "");
    initKnob (mainKnob,   "knob",    "INTENSITY", "");
    initKnob (mixKnob,    "mix",     "MIX",       " %");
    initKnob (widthKnob,  "width",   "WIDTH",     " %");
    initKnob (toneKnob,   "wetTone", "WET TONE",  " %");
    initKnob (outputKnob, "output",  "OUTPUT",    " dB");

    auto setupMode = [this] (juce::TextButton& b, int mode)
    {
        b.setClickingTogglesState (true);
        b.setRadioGroupId (55);
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::buttonOnColourId, orange.darker (0.25f));
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, mode]
        {
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                    processor.apvts.getParameter ("mode")))
                *param = mode;
            mainKnob.label.setText (mode == 0 ? "INTENSITY" : "DEPTH",
                                    juce::dontSendNotification);
        };
        addAndMakeVisible (b);
    };
    setupMode (chorusButton, 0);
    setupMode (vibratoButton, 1);
    chorusButton.setToggleState (true, juce::dontSendNotification);

    auto setupPreset = [this] (juce::TextButton& b, int mode, float knob,
                               float mix, float width)
    {
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.onClick = [this, mode, knob, mix, width]
        { applyPreset (mode, knob, mix, width); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice,  0, 4.0f, 25.0f, 60.0f);
    setupPreset (presetFunk,   0, 7.0f, 50.0f, 40.0f);
    setupPreset (presetRhodes, 0, 3.0f, 45.0f, 70.0f);
    setupPreset (presetWide,   0, 5.0f, 40.0f, 100.0f);

    rateReadout.setColour (juce::Label::textColourId, ink);
    rateReadout.setJustificationType (juce::Justification::centred);
    rateReadout.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    addAndMakeVisible (rateReadout);
    startTimerHz (10);
}

BrigadaAudioProcessorEditor::~BrigadaAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void BrigadaAudioProcessorEditor::timerCallback()
{
    const int mode = static_cast<int> (
        processor.apvts.getRawParameterValue ("mode")->load());
    const double knob = processor.apvts.getRawParameterValue ("knob")->load();
    brigada::Engine probe;
    probe.setParameters (mode, knob, 0.5, 0.0, 0.5, 0.5);
    rateReadout.setText (juce::String (probe.lfoRateHz(), 2) + " Hz",
                         juce::dontSendNotification);
    chorusButton.setToggleState (mode == 0, juce::dontSendNotification);
    vibratoButton.setToggleState (mode == 1, juce::dontSendNotification);
    repaint();
}

void BrigadaAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
                                            const juce::String& name,
                                            const juce::String& suffix)
{
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 19);
    knob.slider.setTextValueSuffix (suffix);
    addAndMakeVisible (knob.slider);
    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setColour (juce::Label::textColourId, ink);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    addAndMakeVisible (knob.label);
    knob.attachment = std::make_unique<
        juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, knob.slider);
}

void BrigadaAudioProcessorEditor::applyPreset (int mode, float knob,
                                               float mix, float width)
{
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
            processor.apvts.getParameter ("mode")))
        *param = mode;
    auto setFloat = [this] (const char* id, float v)
    {
        if (auto* param = dynamic_cast<juce::AudioParameterFloat*> (
                processor.apvts.getParameter (id)))
            *param = v;
    };
    setFloat ("knob", knob);
    setFloat ("mix", mix);
    setFloat ("width", width);
    chorusButton.setToggleState (mode == 0, juce::dontSendNotification);
    vibratoButton.setToggleState (mode == 1, juce::dontSendNotification);
}

void BrigadaAudioProcessorEditor::paint (juce::Graphics& g)
{
    hsl::paintHammered (g, getLocalBounds().toFloat(), body, 0.0f);
    hsl::drawPanelScrews (g, getLocalBounds().toFloat().reduced (2.0f), 15.0f);
    hsl::paintPanel (g, lowerPlate.toFloat(), plate.brighter (0.03f),
                     plate.darker (0.08f), 12.0f);
    hsl::paintPanel (g, presetPanel.toFloat(), plate.brighter (0.03f),
                     plate.darker (0.08f), 12.0f);

    hsl::drawEngravedText (g, "BRIGADE", { 42, 14, 320, 42 },
                           juce::FontOptions (33.0f, juce::Font::bold), ink,
                           juce::Justification::centredLeft);
    hsl::drawEngravedText (g, "CE-1 Chorus Ensemble \xe2\x80\x94 HSL Ultimate",
                           { 42, 54, 440, 22 }, juce::FontOptions (13.5f), muted,
                           juce::Justification::centredLeft);
    // LED + label, top right like the pedal
    hsl::drawLED (g, { static_cast<float> (getWidth() - 58), 40.0f }, 6.0f, true, ledRed);
    g.setColour (muted);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("CHECK", getWidth() - 84, 52, 52, 12, juce::Justification::centred);
    // rate readout engraved plate
    g.setColour (muted);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("LFO RATE", getWidth() - 218, 96, 150, 14, juce::Justification::centred);
}

void BrigadaAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (58);

    auto topRow = area.removeFromTop (128);
    {
        auto cell = topRow.removeFromLeft (128);
        levelKnob.label.setBounds (cell.removeFromTop (20));
        levelKnob.slider.setBounds (cell.reduced (4, 2));
    }
    {
        auto cell = topRow.removeFromLeft (128);
        mainKnob.label.setBounds (cell.removeFromTop (20));
        mainKnob.slider.setBounds (cell.reduced (4, 2));
    }
    topRow.removeFromLeft (14);
    auto modeCol = topRow.removeFromLeft (168);
    modeCol.removeFromTop (22);
    chorusButton.setBounds (modeCol.removeFromTop (42).reduced (2, 3));
    vibratoButton.setBounds (modeCol.removeFromTop (42).reduced (2, 3));
    auto rateCol = topRow;
    rateCol.removeFromTop (34);
    rateReadout.setBounds (rateCol.removeFromTop (30));

    area.removeFromTop (12);
    presetPanel = area.removeFromBottom (48);
    area.removeFromBottom (12);
    lowerPlate = area;

    auto plateArea = lowerPlate.reduced (12, 10);
    Knob* knobs[] = { &mixKnob, &widthKnob, &toneKnob, &outputKnob };
    const int knobW = plateArea.getWidth() / 4;
    for (auto* knob : knobs)
    {
        auto cell = plateArea.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (20));
        knob->slider.setBounds (cell.reduced (6, 2));
    }

    auto presetRow = presetPanel.reduced (10, 8);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetFunk.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetRhodes.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetWide.setBounds   (presetRow.reduced (3, 0));
}
