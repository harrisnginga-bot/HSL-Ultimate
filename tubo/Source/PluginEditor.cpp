#include "PluginEditor.h"

// TUBO -- face violette Manley, VU creme, gain par pas 40-60 dB,
// low cut et pad en switchs. Rendu 3D HSL (metal brosse violet).

namespace
{
    const juce::Colour violetTop { 0xff65407f };
    const juce::Colour violet    { 0xff452a5e };
    const juce::Colour plate     { 0xff33204a };
    const juce::Colour ink       { 0xfff7f1fc };
    const juce::Colour muted     { 0xffd6c2e6 };
    const juce::Colour amber     { 0xffffb347 };
    const juce::Colour lilac     { 0xffcf9fff };

    hsl::Palette tuboPalette()
    {
        hsl::Palette p;
        p.panelTop = violetTop; p.panelBottom = violet;
        p.well = juce::Colour (0xff241335);
        p.text = ink;           p.muted = muted;
        p.accent = amber;       p.accent2 = lilac;
        p.knobTop = juce::Colour (0xff33333a);
        p.knobBottom = juce::Colour (0xff0d0d10);
        p.knobEdge = juce::Colour (0xff1b1b20);
        p.pointer = juce::Colour (0xfff7e8c3);
        p.capTop = juce::Colour (0xff33333a);
        p.capBottom = juce::Colour (0xff17171b);
        return p;
    }
}

TuboAudioProcessorEditor::TuboAudioProcessorEditor (TuboAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lookAndFeel (tuboPalette())
{
    setLookAndFeel (&lookAndFeel);
    setSize (700, 470);
    setResizable (true, true);
    setResizeLimits (620, 420, 1000, 660);

    vuMeter.setMode (hsl::VUMeter::Mode::level);
    vuMeter.setLevelRange (-20.0f, 3.0f);
    vuMeter.setValueDb (-20.0f);   // no level tap in the processor: needle at rest
    vuMeter.setTitle ("VU");
    vuMeter.setScaleLabels ({ { 0.0f, "-20" }, { 0.435f, "-10" }, { 0.652f, "-5" },
                              { 0.87f, "0" }, { 1.0f, "+3" } });
    addAndMakeVisible (vuMeter);

    initKnob (inputKnob,  "input",  "INPUT",  "");
    initKnob (warmthKnob, "warmth", "WARMTH", " %");
    initKnob (xfmrKnob,   "xfmr",   "TRANSFOS", " %");
    initKnob (mixKnob,    "mix",    "MIX",    " %");
    initKnob (outputKnob, "output", "OUTPUT", " dB");

    const char* gainNames[] = { "40", "45", "50", "55", "60" };
    for (int i = 0; i < 5; ++i)
    {
        auto& b = gainButtons[i];
        b.setButtonText (gainNames[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (61);
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::buttonOnColourId, amber.darker (0.3f));
        b.setColour (juce::TextButton::textColourOffId, ink);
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
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::buttonOnColourId, amber.darker (0.3f));
        b.setColour (juce::TextButton::textColourOffId, ink);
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
    padButton.setColour (juce::TextButton::buttonColourId, plate);
    padButton.setColour (juce::TextButton::buttonOnColourId, amber.darker (0.3f));
    padButton.setColour (juce::TextButton::textColourOffId, ink);
    padButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    padButton.onClick = [this]
    {
        if (auto* param = dynamic_cast<juce::AudioParameterBool*> (
                processor.apvts.getParameter ("pad")))
            *param = padButton.getToggleState();
    };
    addAndMakeVisible (padButton);

    auto setupPreset = [this] (juce::TextButton& b, int gain, float input,
                               float warmth)
    {
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.onClick = [this, gain, input, warmth]
        { applyPreset (gain, input, warmth); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice, 4, 3.0f, 70.0f);   // Warm Male Vox: 60 dB, low input
    setupPreset (presetClean, 0, 5.0f, 30.0f);
    setupPreset (presetDrive, 4, 8.0f, 80.0f);
    setupPreset (presetBass,  2, 5.0f, 60.0f);

    rateReadout.setColour (juce::Label::textColourId, amber);
    rateReadout.setJustificationType (juce::Justification::centredLeft);
    rateReadout.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    addAndMakeVisible (rateReadout);
    startTimerHz (10);
}

TuboAudioProcessorEditor::~TuboAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void TuboAudioProcessorEditor::timerCallback()
{
    const int gain = static_cast<int> (
        processor.apvts.getRawParameterValue ("gain")->load());
    const int cut = static_cast<int> (
        processor.apvts.getRawParameterValue ("lowCut")->load());
    for (int i = 0; i < 5; ++i)
        gainButtons[i].setToggleState (i == gain, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i)
        lowCutButtons[i].setToggleState (i == cut, juce::dontSendNotification);
    padButton.setToggleState (
        processor.apvts.getRawParameterValue ("pad")->load() > 0.5f,
        juce::dontSendNotification);
    rateReadout.setText ("Gain " + juce::String (40 + gain * 5) + " dB",
                         juce::dontSendNotification);
}

void TuboAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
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
    hsl::paintBrushedMetal (g, getLocalBounds().toFloat(), violet, 0.0f);
    hsl::drawPanelScrews (g, getLocalBounds().toFloat().reduced (2.0f), 14.0f);
    hsl::paintPanel (g, switchPanel.toFloat(), plate.brighter (0.05f),
                     plate.darker (0.08f), 12.0f);
    hsl::paintPanel (g, knobPanel.toFloat(), plate.brighter (0.05f),
                     plate.darker (0.08f), 12.0f);
    hsl::paintPanel (g, presetPanel.toFloat(), plate.brighter (0.05f),
                     plate.darker (0.08f), 12.0f);

    hsl::drawEngravedText (g, "TUBO VOXBOX", { 40, 14, 340, 42 },
                           juce::FontOptions (33.0f, juce::Font::bold), ink,
                           juce::Justification::centredLeft);
    hsl::drawEngravedText (g, "Pr\xc3\xa9" "ampli tube \xe2\x80\x94 HSL Ultimate",
                           { 40, 54, 440, 22 }, juce::FontOptions (13.5f), muted,
                           juce::Justification::centredLeft);
    // section labels on the switch panel
    g.setColour (muted);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("GAIN dB", switchPanel.getX() + 16, switchPanel.getY() + 8, 90, 16,
                juce::Justification::centredLeft);
    g.drawText ("LOW CUT Hz", switchPanel.getX() + 16, switchPanel.getY() + 62, 120, 16,
                juce::Justification::centredLeft);
}

void TuboAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    auto header = area.removeFromTop (86);
    vuMeter.setBounds (header.removeFromRight (196).withHeight (86));
    area.removeFromTop (10);

    switchPanel = area.removeFromTop (104);
    auto sw = switchPanel.reduced (14, 8);
    sw.removeFromTop (20);
    auto gainRow = sw.removeFromTop (34);
    gainRow.removeFromLeft (96);
    for (auto& b : gainButtons)
        b.setBounds (gainRow.removeFromLeft (62).reduced (3, 2));
    rateReadout.setBounds (gainRow.removeFromLeft (150).reduced (6, 0));
    sw.removeFromTop (8);
    auto cutRow = sw.removeFromTop (34);
    cutRow.removeFromLeft (96);
    for (auto& b : lowCutButtons)
        b.setBounds (cutRow.removeFromLeft (62).reduced (3, 2));
    padButton.setBounds (cutRow.removeFromLeft (104).reduced (3, 2));

    area.removeFromTop (12);
    presetPanel = area.removeFromBottom (48);
    area.removeFromBottom (12);
    knobPanel = area;
    auto knobArea = knobPanel.reduced (12, 10);
    Knob* knobs[] = { &inputKnob, &warmthKnob, &xfmrKnob, &mixKnob, &outputKnob };
    const int knobW = knobArea.getWidth() / 5;
    for (auto* knob : knobs)
    {
        auto cell = knobArea.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (20));
        knob->slider.setBounds (cell.reduced (4, 2));
    }

    auto presetRow = presetPanel.reduced (10, 8);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetClean.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetDrive.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetBass.setBounds  (presetRow.reduced (3, 0));
}
