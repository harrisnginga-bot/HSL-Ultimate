#include "PluginEditor.h"

// Interface fidèle El Rey : noir et or, VU de réduction, positions
// attack/release. Ajouts HSL : constantes en ms affichées, GR chiffrée,
// filtre sidechain continu, bump dosable.
namespace ColoursJ
{
    const juce::Colour body    { 0xff17181c };
    const juce::Colour bodyTop { 0xff22242a };
    const juce::Colour panel   { 0xff2a2c33 };
    const juce::Colour text    { 0xfff2ead8 };
    const juce::Colour muted   { 0xffb8ad94 };
    const juce::Colour gold    { 0xffd4af37 };
    const juce::Colour vu      { 0xfff7e8c3 };
}

ElJefeAudioProcessorEditor::ElJefeAudioProcessorEditor (ElJefeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (720, 480);
    setResizable (true, true);
    setResizeLimits (640, 430, 1020, 670);
    initKnob (inputKnob,     "input",     "Input",     " dB");
    initKnob (thresholdKnob, "threshold", "Threshold", "");
    initKnob (scKnob,        "scFilter",  "SC Filter", " Hz");
    initKnob (makeupKnob,    "makeup",    "Make Up",   " dB");
    initKnob (bumpKnob,      "bump",      "Bump",      " %");
    initKnob (mixKnob,       "mix",       "Mix",       " %");

    auto setupSteps = [this] (juce::TextButton* buttons, const char* paramID,
                              int groupId)
    {
        const char* names[] = { "Slow", "M-S", "Med", "M-F", "Fast" };
        for (int i = 0; i < 5; ++i)
        {
            auto& b = buttons[i];
            b.setButtonText (names[i]);
            b.setClickingTogglesState (true);
            b.setRadioGroupId (groupId);
            b.setColour (juce::TextButton::buttonColourId, ColoursJ::panel);
            b.setColour (juce::TextButton::buttonOnColourId, ColoursJ::gold.darker (0.3f));
            b.setColour (juce::TextButton::textColourOffId, ColoursJ::text);
            b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
            b.onClick = [this, paramID, i]
            {
                if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                        processor.apvts.getParameter (paramID)))
                    *param = i;
            };
            addAndMakeVisible (b);
        }
    };
    setupSteps (attackButtons, "attack", 71);
    setupSteps (releaseButtons, "release", 72);

    dualButton.setClickingTogglesState (true);
    dualButton.setColour (juce::TextButton::buttonColourId, ColoursJ::panel);
    dualButton.setColour (juce::TextButton::buttonOnColourId, ColoursJ::gold.darker (0.3f));
    dualButton.setColour (juce::TextButton::textColourOffId, ColoursJ::text);
    dualButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    dualButton.onClick = [this]
    {
        if (auto* param = dynamic_cast<juce::AudioParameterBool*> (
                processor.apvts.getParameter ("dual")))
            *param = dualButton.getToggleState();
    };
    addAndMakeVisible (dualButton);

    auto setupPreset = [this] (juce::TextButton& b, float in, float thr,
                               int atk, int rel, float sc, float makeup)
    {
        b.setColour (juce::TextButton::buttonColourId, ColoursJ::panel);
        b.setColour (juce::TextButton::textColourOffId, ColoursJ::text);
        b.onClick = [this, in, thr, atk, rel, sc, makeup]
        { applyPreset (in, thr, atk, rel, sc, makeup); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice, 6.0f, 26.0f, 3, 1, 80.0f, 4.0f);
    setupPreset (presetBus,   0.0f, 16.0f, 2, 2, 180.0f, 1.0f);
    setupPreset (presetDrums, 2.0f, 18.0f, 2, 3, 100.0f, 1.5f);
    setupPreset (presetFinal, 0.0f, 12.0f, 2, 2, 80.0f, 0.5f);

    timeReadout.setColour (juce::Label::textColourId, ColoursJ::gold);
    timeReadout.setJustificationType (juce::Justification::centred);
    timeReadout.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    addAndMakeVisible (timeReadout);
    startTimerHz (15);
}

void ElJefeAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
                                           const juce::String& name,
                                           const juce::String& suffix)
{
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    knob.slider.setTextValueSuffix (suffix);
    knob.slider.setColour (juce::Slider::rotarySliderFillColourId, ColoursJ::gold);
    knob.slider.setColour (juce::Slider::thumbColourId, ColoursJ::text);
    knob.slider.setColour (juce::Slider::textBoxTextColourId, ColoursJ::text);
    addAndMakeVisible (knob.slider);
    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setColour (juce::Label::textColourId, ColoursJ::text);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (knob.label);
    knob.attachment = std::make_unique<
        juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, knob.slider);
}

void ElJefeAudioProcessorEditor::applyPreset (float input, float threshold,
                                              int attack, int release,
                                              float scFilter, float makeup)
{
    auto setFloat = [this] (const char* id, float v)
    {
        if (auto* param = dynamic_cast<juce::AudioParameterFloat*> (
                processor.apvts.getParameter (id)))
            *param = v;
    };
    auto setChoice = [this] (const char* id, int v)
    {
        if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                processor.apvts.getParameter (id)))
            *param = v;
    };
    setFloat ("input", input);
    setFloat ("threshold", threshold);
    setChoice ("attack", attack);
    setChoice ("release", release);
    setFloat ("scFilter", scFilter);
    setFloat ("makeup", makeup);
}

void ElJefeAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient body (ColoursJ::bodyTop, 0.0f, 0.0f,
                               ColoursJ::body, 0.0f,
                               static_cast<float> (getHeight()), false);
    g.setGradientFill (body);
    g.fillAll();
    g.setColour (ColoursJ::gold);
    g.fillRoundedRectangle (24.0f, 22.0f, 5.0f, 44.0f, 2.5f);
    g.setColour (ColoursJ::text);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("EL JEFE", 40, 14, 280, 42, juce::Justification::centredLeft);
    g.setColour (ColoursJ::muted);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Vari-mu — HSL Ultimate", 40, 54, 420, 22,
                juce::Justification::centredLeft);

    // VU de réduction de gain, honnête et chiffré
    auto vuArea = juce::Rectangle<float> (static_cast<float> (getWidth() - 230),
                                          18.0f, 190.0f, 58.0f);
    g.setColour (ColoursJ::vu);
    g.fillRoundedRectangle (vuArea, 8.0f);
    const float gr = processor.grLevel.load();
    g.setColour (ColoursJ::panel);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("GR  -" + juce::String (gr, 1) + " dB",
                vuArea.removeFromTop (18.0f), juce::Justification::centred);
    const float frac = juce::jlimit (0.0f, 1.0f, gr / 20.0f);
    g.setColour (juce::Colours::red);
    g.drawLine (vuArea.getCentreX(), vuArea.getBottom(),
                vuArea.getCentreX() - 60.0f + frac * 120.0f,
                vuArea.getY() + 6.0f, 2.0f);

    const int atk = static_cast<int> (
        processor.apvts.getRawParameterValue ("attack")->load());
    const int rel = static_cast<int> (
        processor.apvts.getRawParameterValue ("release")->load());
    for (int i = 0; i < 5; ++i)
    {
        attackButtons[i].setToggleState (i == atk, juce::dontSendNotification);
        releaseButtons[i].setToggleState (i == rel, juce::dontSendNotification);
    }
    dualButton.setToggleState (
        processor.apvts.getRawParameterValue ("dual")->load() > 0.5f,
        juce::dontSendNotification);
    eljefe::Engine probe;
    probe.setParameters (0, 20, atk, rel, true, 80, 0, 0.5, 0.5);
    timeReadout.setText ("Attaque " + juce::String (probe.attackMs(), 1)
                             + " ms · Release "
                             + juce::String (probe.releaseMs(), 0) + " ms",
                         juce::dontSendNotification);
}

void ElJefeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (64);
    auto atkRow = area.removeFromTop (46);
    for (auto& b : attackButtons)
        b.setBounds (atkRow.removeFromLeft (76).reduced (3, 6));
    timeReadout.setBounds (atkRow);
    auto relRow = area.removeFromTop (46);
    for (auto& b : releaseButtons)
        b.setBounds (relRow.removeFromLeft (76).reduced (3, 6));
    dualButton.setBounds (relRow.removeFromLeft (90).reduced (3, 6));
    auto presetRow = area.removeFromBottom (50);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetBus.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetDrums.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 5));
    presetFinal.setBounds (presetRow.reduced (3, 5));
    Knob* knobs[] = { &inputKnob, &thresholdKnob, &scKnob,
                      &makeupKnob, &bumpKnob, &mixKnob };
    const int knobW = area.getWidth() / 6;
    for (auto* knob : knobs)
    {
        auto cell = area.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (22));
        knob->slider.setBounds (cell);
    }
}
