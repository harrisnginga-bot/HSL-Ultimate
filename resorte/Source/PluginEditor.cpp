#include "PluginEditor.h"

// Interface fidèle BX 20 : caisse bois, plaque métal, tanks A/B.
// Ajouts HSL : decay étendu, freeze, drive, boing/dispersion.
namespace ColoursR
{
    const juce::Colour wood    { 0xff6b4a2f };
    const juce::Colour woodTop { 0xff7d5838 };
    const juce::Colour plate   { 0xff2b2b2e };
    const juce::Colour panel   { 0xff3a3a3e };
    const juce::Colour text    { 0xfff5efe4 };
    const juce::Colour muted   { 0xffd8c9ae };
    const juce::Colour accent  { 0xffff8c42 };
}

ResorteAudioProcessorEditor::ResorteAudioProcessorEditor (ResorteAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (720, 480);
    setResizable (true, true);
    setResizeLimits (640, 430, 1020, 670);
    initKnob (decayKnob,    "decay",    "Decay",    " s");
    initKnob (predelayKnob, "predelay", "Predelay", " ms");
    initKnob (bassKnob,     "bass",     "Bass",     " dB");
    initKnob (trebleKnob,   "treble",   "Treble",   " dB");
    initKnob (driveKnob,    "drive",    "Drive",    " %");
    initKnob (boingKnob,    "boing",    "Boing",    " %");
    initKnob (mixKnob,      "mix",      "Mix",      " %");

    const char* tankNames[] = { "Tank A", "Tank B", "A + B" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = tankButtons[i];
        b.setButtonText (tankNames[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (81);
        b.setColour (juce::TextButton::buttonColourId, ColoursR::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursR::accent.darker (0.25f));
        b.setColour (juce::TextButton::textColourOffId, ColoursR::text);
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
        b.setColour (juce::TextButton::buttonColourId, ColoursR::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursR::accent.darker (0.25f));
        b.setColour (juce::TextButton::textColourOffId, ColoursR::text);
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
        b.setColour (juce::TextButton::buttonColourId, ColoursR::panel);
        b.setColour (juce::TextButton::textColourOffId, ColoursR::text);
        b.onClick = [this, tank, decay, predelay, mix]
        { applyPreset (tank, decay, predelay, mix); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice, 2, 2.5f, 50.0f, 15.0f);
    setupPreset (presetThrow, 1, 3.5f, 120.0f, 35.0f);
    setupPreset (presetSnare, 0, 1.2f, 20.0f, 20.0f);
    setupPreset (presetDub,   2, 5.0f, 80.0f, 40.0f);
    startTimerHz (10);
}

void ResorteAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
                                            const juce::String& name,
                                            const juce::String& suffix)
{
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    knob.slider.setTextValueSuffix (suffix);
    knob.slider.setColour (juce::Slider::rotarySliderFillColourId, ColoursR::accent);
    knob.slider.setColour (juce::Slider::thumbColourId, ColoursR::text);
    knob.slider.setColour (juce::Slider::textBoxTextColourId, ColoursR::text);
    addAndMakeVisible (knob.slider);
    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setColour (juce::Label::textColourId, ColoursR::text);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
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
    // Caisse bois
    juce::ColourGradient wood (ColoursR::woodTop, 0.0f, 0.0f,
                               ColoursR::wood, 0.0f,
                               static_cast<float> (getHeight()), false);
    g.setGradientFill (wood);
    g.fillAll();
    g.setColour (ColoursR::wood.darker (0.35f));
    for (int y = 30; y < getHeight(); y += 46)
        g.drawHorizontalLine (y, 0.0f, static_cast<float> (getWidth()));
    // Plaque métal centrale
    auto plate = getLocalBounds().reduced (18, 84).toFloat();
    g.setColour (ColoursR::plate.withAlpha (0.92f));
    g.fillRoundedRectangle (plate, 14.0f);
    g.setColour (ColoursR::accent);
    g.fillRoundedRectangle (24.0f, 22.0f, 5.0f, 44.0f, 2.5f);
    g.setColour (ColoursR::text);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("RESORTE", 40, 14, 300, 42, juce::Justification::centredLeft);
    g.setColour (ColoursR::muted);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Spring reverb — HSL Ultimate", 40, 54, 440, 22,
                juce::Justification::centredLeft);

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

void ResorteAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (36, 24);
    area.removeFromTop (64);
    auto tankRow = area.removeFromTop (50);
    for (auto& b : tankButtons)
        b.setBounds (tankRow.removeFromLeft (110).reduced (3, 6));
    freezeButton.setBounds (tankRow.removeFromLeft (110).reduced (3, 6));
    lowCutButton.setBounds (tankRow.removeFromLeft (110).reduced (3, 6));
    auto presetRow = area.removeFromBottom (50);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetThrow.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetSnare.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetDub.setBounds   (presetRow.reduced (3, 5));
    Knob* knobs[] = { &decayKnob, &predelayKnob, &bassKnob, &trebleKnob,
                      &driveKnob, &boingKnob, &mixKnob };
    const int knobW = area.getWidth() / 7;
    for (auto* knob : knobs)
    {
        auto cell = area.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (22));
        knob->slider.setBounds (cell);
    }
}
