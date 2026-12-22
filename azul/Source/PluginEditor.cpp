#include "PluginEditor.h"

// Interface fidèle CL 1B : face bleue, VU, gros knobs, switch
// Fixed/Manual/Fix-Man. Ajouts HSL : GR chiffrée, SC continu, mix parallèle.
namespace ColoursA
{
    const juce::Colour body    { 0xff1d4e89 };
    const juce::Colour bodyTop { 0xff27629f };
    const juce::Colour panel   { 0xff173d6b };
    const juce::Colour text    { 0xfff2f7fc };
    const juce::Colour muted   { 0xffbcd4ea };
    const juce::Colour accent  { 0xffffb347 };
    const juce::Colour vu      { 0xfff7e8c3 };
}

AzulAudioProcessorEditor::AzulAudioProcessorEditor (AzulAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (720, 480);
    setResizable (true, true);
    setResizeLimits (640, 430, 1020, 670);
    initKnob (thresholdKnob, "threshold", "Threshold", " dB");
    initKnob (ratioKnob,     "ratio",     "Ratio",     " :1");
    initKnob (attackKnob,    "attack",    "Attack",    " ms");
    initKnob (releaseKnob,   "release",   "Release",   " ms");
    initKnob (gainKnob,      "gain",      "Gain",      " dB");
    initKnob (scKnob,        "scFilter",  "SC Cut",    " Hz");
    initKnob (mixKnob,       "mix",       "Mix",       " %");

    const char* modeNames[] = { "Fixed", "Manual", "Fix/Man" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = modeButtons[i];
        b.setButtonText (modeNames[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (91);
        b.setColour (juce::TextButton::buttonColourId, ColoursA::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursA::accent.darker (0.25f));
        b.setColour (juce::TextButton::textColourOffId, ColoursA::text);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, i]
        {
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                    processor.apvts.getParameter ("mode")))
                *param = i;
        };
        addAndMakeVisible (b);
    }
    auto setupPreset = [this] (juce::TextButton& b, float thr, float ratio,
                               int mode, float atk, float rel, float gain)
    {
        b.setColour (juce::TextButton::buttonColourId, ColoursA::panel);
        b.setColour (juce::TextButton::textColourOffId, ColoursA::text);
        b.onClick = [this, thr, ratio, mode, atk, rel, gain]
        { applyPreset (thr, ratio, mode, atk, rel, gain); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice, -14.0f, 4.0f, 2, 60.0f, 500.0f, 3.0f);
    setupPreset (presetRap,   -18.0f, 4.0f, 0, 1.0f, 50.0f, 5.0f);
    setupPreset (presetBass,  -16.0f, 4.0f, 2, 80.0f, 600.0f, 3.0f);
    setupPreset (presetGlue,  -12.0f, 2.0f, 2, 100.0f, 800.0f, 1.0f);
    startTimerHz (15);
}

void AzulAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
                                         const juce::String& name,
                                         const juce::String& suffix)
{
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    knob.slider.setTextValueSuffix (suffix);
    knob.slider.setColour (juce::Slider::rotarySliderFillColourId, ColoursA::accent);
    knob.slider.setColour (juce::Slider::thumbColourId, ColoursA::text);
    knob.slider.setColour (juce::Slider::textBoxTextColourId, ColoursA::text);
    addAndMakeVisible (knob.slider);
    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setColour (juce::Label::textColourId, ColoursA::text);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (knob.label);
    knob.attachment = std::make_unique<
        juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, knob.slider);
}

void AzulAudioProcessorEditor::applyPreset (float threshold, float ratio,
                                            int mode, float attack,
                                            float release, float gain)
{
    auto setFloat = [this] (const char* id, float v)
    {
        if (auto* param = dynamic_cast<juce::AudioParameterFloat*> (
                processor.apvts.getParameter (id)))
            *param = v;
    };
    setFloat ("threshold", threshold);
    setFloat ("ratio", ratio);
    setFloat ("attack", attack);
    setFloat ("release", release);
    setFloat ("gain", gain);
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
            processor.apvts.getParameter ("mode")))
        *param = mode;
}

void AzulAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient body (ColoursA::bodyTop, 0.0f, 0.0f,
                               ColoursA::body, 0.0f,
                               static_cast<float> (getHeight()), false);
    g.setGradientFill (body);
    g.fillAll();
    g.setColour (ColoursA::accent);
    g.fillRoundedRectangle (24.0f, 22.0f, 5.0f, 44.0f, 2.5f);
    g.setColour (ColoursA::text);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("AZUL", 40, 14, 240, 42, juce::Justification::centredLeft);
    g.setColour (ColoursA::muted);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Compresseur optique — HSL Ultimate", 40, 54, 460, 22,
                juce::Justification::centredLeft);

    auto vuArea = juce::Rectangle<float> (static_cast<float> (getWidth() - 230),
                                          18.0f, 190.0f, 58.0f);
    g.setColour (ColoursA::vu);
    g.fillRoundedRectangle (vuArea, 8.0f);
    const float gr = processor.grLevel.load();
    g.setColour (ColoursA::panel);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("GR  -" + juce::String (gr, 1) + " dB",
                vuArea.removeFromTop (18.0f), juce::Justification::centred);
    const float frac = juce::jlimit (0.0f, 1.0f, gr / 20.0f);
    g.setColour (juce::Colours::red);
    g.drawLine (vuArea.getCentreX(), vuArea.getBottom(),
                vuArea.getCentreX() - 60.0f + frac * 120.0f,
                vuArea.getY() + 6.0f, 2.0f);

    const int mode = static_cast<int> (
        processor.apvts.getRawParameterValue ("mode")->load());
    for (int i = 0; i < 3; ++i)
        modeButtons[i].setToggleState (i == mode, juce::dontSendNotification);
}

void AzulAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (64);
    auto modeRow = area.removeFromTop (52);
    for (auto& b : modeButtons)
        b.setBounds (modeRow.removeFromLeft (120).reduced (3, 6));
    auto presetRow = area.removeFromBottom (50);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetRap.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetBass.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetGlue.setBounds  (presetRow.reduced (3, 5));
    Knob* knobs[] = { &thresholdKnob, &ratioKnob, &attackKnob, &releaseKnob,
                      &gainKnob, &scKnob, &mixKnob };
    const int knobW = area.getWidth() / 7;
    for (auto* knob : knobs)
    {
        auto cell = area.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (22));
        knob->slider.setBounds (cell);
    }
}
