#include "PluginEditor.h"

// RESORTE -- reverb a ressorts esprit AKG BX 20 : caisse en bois,
// plaque metallique sombre vissee, selecteur de tanks. Rendu 3D HSL.

namespace
{
    const juce::Colour woodLight { 0xff86603c };
    const juce::Colour woodDark  { 0xff5d3f24 };
    const juce::Colour plateTop  { 0xff3d3d42 };
    const juce::Colour plate     { 0xff26262a };
    const juce::Colour ink       { 0xfff6f0e2 };
    const juce::Colour muted     { 0xffd9c9a8 };
    const juce::Colour orange    { 0xffff8c42 };
    const juce::Colour amber     { 0xffffc46b };

    hsl::Palette resortePalette()
    {
        hsl::Palette p;
        p.panelTop = plateTop; p.panelBottom = plate;
        p.well = juce::Colour (0xff141416);
        p.text = ink;          p.muted = muted;
        p.accent = orange;     p.accent2 = amber;
        p.knobTop = juce::Colour (0xff3a3630);
        p.knobBottom = juce::Colour (0xff100e0c);
        p.knobEdge = juce::Colour (0xff5a544a);
        p.pointer = ink;
        p.capTop = juce::Colour (0xff3a3630);
        p.capBottom = juce::Colour (0xff17140f);
        return p;
    }
}

ResorteAudioProcessorEditor::ResorteAudioProcessorEditor (ResorteAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lookAndFeel (resortePalette())
{
    setLookAndFeel (&lookAndFeel);
    setSize (720, 480);
    setResizable (true, true);
    setResizeLimits (640, 430, 1020, 670);
    initKnob (decayKnob,    "decay",    "DECAY",    " s");
    initKnob (predelayKnob, "predelay", "PREDELAY", " ms");
    initKnob (bassKnob,     "bass",     "BASS",     " dB");
    initKnob (trebleKnob,   "treble",   "TREBLE",   " dB");
    initKnob (driveKnob,    "drive",    "DRIVE",    " %");
    initKnob (boingKnob,    "boing",    "BOING",    " %");
    initKnob (mixKnob,      "mix",      "MIX",      " %");

    const char* tankNames[] = { "Tank A", "Tank B", "A + B" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = tankButtons[i];
        b.setButtonText (tankNames[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (81);
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::buttonOnColourId, orange.darker (0.3f));
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, i]
        {
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                    processor.apvts.getParameter ("tank")))
                *param = i;
        };
        addAndMakeVisible (b);
    }
    auto setupToggle = [this] (juce::TextButton& b, const char* paramID)
    {
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::buttonOnColourId, orange.darker (0.3f));
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, &b, paramID]
        {
            if (auto* param = dynamic_cast<juce::AudioParameterBool*> (
                    processor.apvts.getParameter (paramID)))
                *param = b.getToggleState();
        };
        addAndMakeVisible (b);
    };
    setupToggle (freezeButton, "freeze");
    setupToggle (lowCutButton, "lowCut");

    auto setupPreset = [this] (juce::TextButton& b, int tank, float decay,
                               float predelay, float mix)
    {
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.onClick = [this, tank, decay, predelay, mix]
        { applyPreset (tank, decay, predelay, mix); };
        addAndMakeVisible (b);
    };
    // Doc UA BX 20 : Tank A (sombre) recommande pour les voix ;
    // predelay pour separer la source de la queue.
    setupPreset (presetVoice, 0, 2.8f, 60.0f, 15.0f);
    setupPreset (presetThrow, 1, 3.5f, 120.0f, 35.0f);
    setupPreset (presetSnare, 0, 1.2f, 20.0f, 20.0f);
    setupPreset (presetDub,   2, 5.0f, 80.0f, 40.0f);
    startTimerHz (10);
}

ResorteAudioProcessorEditor::~ResorteAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void ResorteAudioProcessorEditor::timerCallback()
{
    const int tank = static_cast<int> (
        processor.apvts.getRawParameterValue ("tank")->load());
    for (int i = 0; i < 3; ++i)
        tankButtons[i].setToggleState (i == tank, juce::dontSendNotification);
    freezeButton.setToggleState (
        processor.apvts.getRawParameterValue ("freeze")->load() > 0.5f,
        juce::dontSendNotification);
    lowCutButton.setToggleState (
        processor.apvts.getRawParameterValue ("lowCut")->load() > 0.5f,
        juce::dontSendNotification);
}

void ResorteAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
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

void ResorteAudioProcessorEditor::applyPreset (int tank, float decay,
                                               float predelay, float mix)
{
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
            processor.apvts.getParameter ("tank")))
        *param = tank;
    auto setFloat = [this] (const char* id, float v)
    {
        if (auto* param = dynamic_cast<juce::AudioParameterFloat*> (
                processor.apvts.getParameter (id)))
            *param = v;
    };
    setFloat ("decay", decay);
    setFloat ("predelay", predelay);
    setFloat ("mix", mix);
}

void ResorteAudioProcessorEditor::paint (juce::Graphics& g)
{
    // wooden cabinet
    hsl::paintWood (g, getLocalBounds().toFloat(), woodLight, woodDark, 0.0f);
    // top metal plate with its own screws
    hsl::paintBrushedMetal (g, platePanel.toFloat(), plate, 12.0f);
    hsl::drawPanelScrews (g, platePanel.toFloat(), 13.0f);

    g.setColour (orange);
    g.fillRoundedRectangle (26.0f, 18.0f, 5.0f, 42.0f, 2.5f);
    hsl::drawEngravedText (g, "RESORTE BX20", { 42, 10, 360, 40 },
                           juce::FontOptions (32.0f, juce::Font::bold), ink,
                           juce::Justification::centredLeft);
    hsl::drawEngravedText (g, "Spring reverb \xe2\x80\x94 HSL Ultimate",
                           { 42, 48, 460, 22 }, juce::FontOptions (13.5f),
                           juce::Colour (0xfff0dfba), juce::Justification::centredLeft);
}

void ResorteAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (18);
    area.removeFromTop (62);
    platePanel = area;

    auto plate = platePanel.reduced (16, 14);
    auto tankRow = plate.removeFromTop (46);
    for (auto& b : tankButtons)
        b.setBounds (tankRow.removeFromLeft (104).reduced (3, 4));
    tankRow.removeFromLeft (16);
    freezeButton.setBounds (tankRow.removeFromLeft (104).reduced (3, 4));
    lowCutButton.setBounds (tankRow.removeFromLeft (104).reduced (3, 4));

    auto presetRow = plate.removeFromBottom (44);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 3));
    presetThrow.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 3));
    presetSnare.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 3));
    presetDub.setBounds   (presetRow.reduced (3, 3));

    plate.removeFromTop (10);
    plate.removeFromBottom (10);
    Knob* knobs[] = { &decayKnob, &predelayKnob, &bassKnob, &trebleKnob,
                      &driveKnob, &boingKnob, &mixKnob };
    const int knobW = plate.getWidth() / 7;
    for (auto* knob : knobs)
    {
        auto cell = plate.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (20));
        knob->slider.setBounds (cell.reduced (3, 2));
    }
}
