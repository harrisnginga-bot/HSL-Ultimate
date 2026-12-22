#include "PluginEditor.h"

// Interface fidèle à la pédale CE-1 : boîtier bleu-gris, gros knobs,
// switch Chorus/Vibrato, LED. Ajouts HSL : mix, width, wet tone.
namespace ColoursB
{
    const juce::Colour body    { 0xff5b7a99 };
    const juce::Colour bodyTop { 0xff6d8cae };
    const juce::Colour panel   { 0xff48637e };
    const juce::Colour text    { 0xfff2f5f8 };
    const juce::Colour muted   { 0xffc3d2e0 };
    const juce::Colour accent  { 0xffff8c42 };
    const juce::Colour led     { 0xffff4040 };
}

BrigadaAudioProcessorEditor::BrigadaAudioProcessorEditor (BrigadaAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (700, 470);
    setResizable (true, true);
    setResizeLimits (620, 420, 1000, 660);
    initKnob (levelKnob,  "level",   "Level",     "");
    initKnob (mainKnob,   "knob",    "Intensity", "");
    initKnob (mixKnob,    "mix",     "Mix",       " %");
    initKnob (widthKnob,  "width",   "Width",     " %");
    initKnob (toneKnob,   "wetTone", "Wet Tone",  " %");
    initKnob (outputKnob, "output",  "Sortie",    " dB");

    auto setupMode = [this] (juce::TextButton& b, int mode)
    {
        b.setClickingTogglesState (true);
        b.setRadioGroupId (55);
        b.setColour (juce::TextButton::buttonColourId, ColoursB::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursB::accent.darker (0.2f));
        b.setColour (juce::TextButton::textColourOffId, ColoursB::text);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, mode]
        {
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                    processor.apvts.getParameter ("mode")))
                *param = mode;
            mainKnob.label.setText (mode == 0 ? "Intensity" : "Depth",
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
        b.setColour (juce::TextButton::buttonColourId, ColoursB::panel);
        b.setColour (juce::TextButton::textColourOffId, ColoursB::text);
        b.onClick = [this, mode, knob, mix, width]
        { applyPreset (mode, knob, mix, width); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice,  0, 4.0f, 25.0f, 60.0f);
    setupPreset (presetFunk,   0, 7.0f, 50.0f, 40.0f);
    setupPreset (presetRhodes, 0, 3.0f, 45.0f, 70.0f);
    setupPreset (presetWide,   0, 5.0f, 40.0f, 100.0f);

    rateReadout.setColour (juce::Label::textColourId, ColoursB::text);
    rateReadout.setJustificationType (juce::Justification::centred);
    rateReadout.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    addAndMakeVisible (rateReadout);
    startTimerHz (10);
}

void BrigadaAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
                                            const juce::String& name,
                                            const juce::String& suffix)
{
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    knob.slider.setTextValueSuffix (suffix);
    knob.slider.setColour (juce::Slider::rotarySliderFillColourId, ColoursB::accent);
    knob.slider.setColour (juce::Slider::thumbColourId, ColoursB::text);
    knob.slider.setColour (juce::Slider::textBoxTextColourId, ColoursB::text);
    addAndMakeVisible (knob.slider);
    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setColour (juce::Label::textColourId, ColoursB::text);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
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
    juce::ColourGradient body (ColoursB::bodyTop, 0.0f, 0.0f,
                               ColoursB::body, 0.0f,
                               static_cast<float> (getHeight()), false);
    g.setGradientFill (body);
    g.fillAll();
    // Vis du boîtier, comme la pédale
    g.setColour (ColoursB::panel);
    for (auto pos : { juce::Point<int> (22, 22), { getWidth() - 22, 22 },
                      { 22, getHeight() - 22 }, { getWidth() - 22, getHeight() - 22 } })
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f)
                           .withCentre (pos.toFloat()));
    // LED
    g.setColour (ColoursB::led);
    g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f)
                       .withCentre ({ static_cast<float> (getWidth() - 60), 42.0f }));
    g.setColour (ColoursB::text);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("BRIGADA", 40, 14, 300, 42, juce::Justification::centredLeft);
    g.setColour (ColoursB::muted);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Chorus Ensemble — HSL Ultimate", 40, 54, 420, 22,
                juce::Justification::centredLeft);

    const int mode = static_cast<int> (
        processor.apvts.getRawParameterValue ("mode")->load());
    const double knob = processor.apvts.getRawParameterValue ("knob")->load();
    brigada::Engine probe;
    probe.setParameters (mode, knob, 0.5, 0.0, 0.5, 0.5);
    rateReadout.setText (juce::String (probe.lfoRateHz(), 2) + " Hz",
                         juce::dontSendNotification);
}

void BrigadaAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (64);
    auto modeRow = area.removeFromTop (52);
    chorusButton.setBounds (modeRow.removeFromLeft (180).reduced (4));
    vibratoButton.setBounds (modeRow.removeFromLeft (180).reduced (4));
    rateReadout.setBounds (modeRow.removeFromLeft (160));
    auto presetRow = area.removeFromBottom (50);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetFunk.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetRhodes.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetWide.setBounds   (presetRow.reduced (3, 5));
    Knob* knobs[] = { &levelKnob, &mainKnob, &mixKnob,
                      &widthKnob, &toneKnob, &outputKnob };
    const int knobW = area.getWidth() / 6;
    for (auto* knob : knobs)
    {
        auto cell = area.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (22));
        knob->slider.setBounds (cell);
    }
}
