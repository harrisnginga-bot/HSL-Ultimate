#include "PluginEditor.h"

// Interface fidèle Manley : face violette, VU, gain par pas, low cut, pad.
namespace ColoursT
{
    const juce::Colour body    { 0xff4b2e63 };
    const juce::Colour bodyTop { 0xff5d3a78 };
    const juce::Colour panel   { 0xff3a234d };
    const juce::Colour text    { 0xfff4eef9 };
    const juce::Colour muted   { 0xffcbb8dd };
    const juce::Colour accent  { 0xffffb347 };
    const juce::Colour vu      { 0xfff7e8c3 };
}

TuboAudioProcessorEditor::TuboAudioProcessorEditor (TuboAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (700, 470);
    setResizable (true, true);
    setResizeLimits (620, 420, 1000, 660);
    initKnob (inputKnob,  "input",  "Input",  "");
    initKnob (warmthKnob, "warmth", "Warmth", " %");
    initKnob (xfmrKnob,   "xfmr",   "Transfos", " %");
    initKnob (mixKnob,    "mix",    "Mix",    " %");
    initKnob (outputKnob, "output", "Output", " dB");

    const char* gainNames[] = { "40", "45", "50", "55", "60" };
    for (int i = 0; i < 5; ++i)
    {
        auto& b = gainButtons[i];
        b.setButtonText (gainNames[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (61);
        b.setColour (juce::TextButton::buttonColourId, ColoursT::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursT::accent.darker (0.25f));
        b.setColour (juce::TextButton::textColourOffId, ColoursT::text);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, i]
        {
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                    processor.apvts.getParameter ("gain")))
                *param = i;
        };
        addAndMakeVisible (b);
    }
    const char* cutNames[] = { "Off", "80", "120" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = lowCutButtons[i];
        b.setButtonText (cutNames[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (62);
        b.setColour (juce::TextButton::buttonColourId, ColoursT::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursT::accent.darker (0.25f));
        b.setColour (juce::TextButton::textColourOffId, ColoursT::text);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, i]
        {
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                    processor.apvts.getParameter ("lowCut")))
                *param = i;
        };
        addAndMakeVisible (b);
    }
    padButton.setClickingTogglesState (true);
    padButton.setColour (juce::TextButton::buttonColourId, ColoursT::panel);
    padButton.setColour (juce::TextButton::buttonOnColourId, ColoursT::accent.darker (0.25f));
    padButton.setColour (juce::TextButton::textColourOffId, ColoursT::text);
    padButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    addAndMakeVisible (padButton);
    // Attachment pad via bouton manuel
    padButton.onClick = [this]
    {
        if (auto* param = dynamic_cast<juce::AudioParameterBool*> (
                processor.apvts.getParameter ("pad")))
            *param = padButton.getToggleState();
    };

    auto setupPreset = [this] (juce::TextButton& b, int gain, float input,
                               float warmth)
    {
        b.setColour (juce::TextButton::buttonColourId, ColoursT::panel);
        b.setColour (juce::TextButton::textColourOffId, ColoursT::text);
        b.onClick = [this, gain, input, warmth]
        { applyPreset (gain, input, warmth); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice, 4, 3.0f, 70.0f);   // Warm Male Vox : 60 dB, input bas
    setupPreset (presetClean, 0, 5.0f, 30.0f);
    setupPreset (presetDrive, 4, 8.0f, 80.0f);
    setupPreset (presetBass,  2, 5.0f, 60.0f);

    rateReadout.setColour (juce::Label::textColourId, ColoursT::accent);
    rateReadout.setJustificationType (juce::Justification::centred);
    rateReadout.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    addAndMakeVisible (rateReadout);
    startTimerHz (10);
}

void TuboAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
                                         const juce::String& name,
                                         const juce::String& suffix)
{
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    knob.slider.setTextValueSuffix (suffix);
    knob.slider.setColour (juce::Slider::rotarySliderFillColourId, ColoursT::accent);
    knob.slider.setColour (juce::Slider::thumbColourId, ColoursT::text);
    knob.slider.setColour (juce::Slider::textBoxTextColourId, ColoursT::text);
    addAndMakeVisible (knob.slider);
    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setColour (juce::Label::textColourId, ColoursT::text);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (knob.label);
    knob.attachment = std::make_unique<
        juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, knob.slider);
}

void TuboAudioProcessorEditor::applyPreset (int gain, float input, float warmth)
{
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
            processor.apvts.getParameter ("gain")))
        *param = gain;
    auto setFloat = [this] (const char* id, float v)
    {
        if (auto* param = dynamic_cast<juce::AudioParameterFloat*> (
                processor.apvts.getParameter (id)))
            *param = v;
    };
    setFloat ("input", input);
    setFloat ("warmth", warmth);
}

void TuboAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient body (ColoursT::bodyTop, 0.0f, 0.0f,
                               ColoursT::body, 0.0f,
                               static_cast<float> (getHeight()), false);
    g.setGradientFill (body);
    g.fillAll();
    g.setColour (ColoursT::text);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("TUBO", 40, 14, 240, 42, juce::Justification::centredLeft);
    g.setColour (ColoursT::muted);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Préampli tube — HSL Ultimate", 40, 54, 420, 22,
                juce::Justification::centredLeft);
    // Fenêtre VU crème, comme l'original
    auto vuArea = juce::Rectangle<float> (static_cast<float> (getWidth() - 210),
                                          18.0f, 170.0f, 58.0f);
    g.setColour (ColoursT::vu);
    g.fillRoundedRectangle (vuArea, 8.0f);
    g.setColour (ColoursT::panel);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("VU", vuArea.removeFromTop (18.0f), juce::Justification::centred);
    g.setColour (juce::Colours::red);
    g.drawLine (vuArea.getCentreX(), vuArea.getBottom(),
                vuArea.getCentreX() + 34.0f, vuArea.getY() + 6.0f, 2.0f);

    const int gain = static_cast<int> (
        processor.apvts.getRawParameterValue ("gain")->load());
    const int cut = static_cast<int> (
        processor.apvts.getRawParameterValue ("lowCut")->load());
    for (int i = 0; i < 5; ++i)
        gainButtons[i].setToggleState (i == gain, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i)
        lowCutButtons[i].setToggleState (i == cut, juce::dontSendNotification);
    rateReadout.setText ("Gain " + juce::String (40 + gain * 5) + " dB",
                         juce::dontSendNotification);
}

void TuboAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (64);
    auto gainRow = area.removeFromTop (52);
    for (auto& b : gainButtons)
        b.setBounds (gainRow.removeFromLeft (74).reduced (3, 6));
    rateReadout.setBounds (gainRow.removeFromLeft (150));
    auto cutRow = area.removeFromTop (48);
    for (auto& b : lowCutButtons)
        b.setBounds (cutRow.removeFromLeft (74).reduced (3, 6));
    padButton.setBounds (cutRow.removeFromLeft (110).reduced (3, 6));
    auto presetRow = area.removeFromBottom (50);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetClean.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetDrive.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetBass.setBounds  (presetRow.reduced (3, 5));
    Knob* knobs[] = { &inputKnob, &warmthKnob, &xfmrKnob, &mixKnob, &outputKnob };
    const int knobW = area.getWidth() / 5;
    for (auto* knob : knobs)
    {
        auto cell = area.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (22));
        knob->slider.setBounds (cell);
    }
}
