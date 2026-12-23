#include "PluginEditor.h"

// AZUL -- face bleue Tube-Tech CL 1B : VU creme de reduction a droite,
// knobs noirs, selecteur Fixed / Manual / Fix-Man. Rendu 3D HSL.

namespace
{
    const juce::Colour blueTop { 0xff2a67a8 };
    const juce::Colour blue    { 0xff1c4a7d };
    const juce::Colour plate   { 0xff14365e };
    const juce::Colour ink     { 0xfff3f8fd };
    const juce::Colour muted   { 0xffc0d8ef };
    const juce::Colour amber   { 0xffffb347 };
    const juce::Colour sky     { 0xff82c6ff };

    hsl::Palette azulPalette()
    {
        hsl::Palette p;
        p.panelTop = blueTop; p.panelBottom = blue;
        p.well = juce::Colour (0xff0d2a49);
        p.text = ink;         p.muted = muted;
        p.accent = amber;     p.accent2 = sky;
        p.knobTop = juce::Colour (0xff333338);
        p.knobBottom = juce::Colour (0xff0b0b0d);
        p.knobEdge = juce::Colour (0xff131318);
        p.pointer = ink;
        p.capTop = juce::Colour (0xff333338);
        p.capBottom = juce::Colour (0xff141419);
        return p;
    }
}

AzulAudioProcessorEditor::AzulAudioProcessorEditor (AzulAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lookAndFeel (azulPalette())
{
    setLookAndFeel (&lookAndFeel);
    setSize (720, 480);
    setResizable (true, true);
    setResizeLimits (640, 430, 1020, 670);

    vuMeter.setMode (hsl::VUMeter::Mode::gainReduction);
    vuMeter.setTitle ("GAIN REDUCTION");
    vuMeter.setScaleLabels ({ { 1.0f, "0" }, { 0.75f, "5" }, { 0.5f, "10" },
                              { 0.25f, "15" }, { 0.0f, "20" } });
    addAndMakeVisible (vuMeter);

    initKnob (thresholdKnob, "threshold", "THRESHOLD", " dB");
    initKnob (ratioKnob,     "ratio",     "RATIO",     " :1");
    initKnob (attackKnob,    "attack",    "ATTACK",    " ms");
    initKnob (releaseKnob,   "release",   "RELEASE",   " ms");
    initKnob (gainKnob,      "gain",      "GAIN",      " dB");
    initKnob (scKnob,        "scFilter",  "SC CUT",    " Hz");
    initKnob (mixKnob,       "mix",       "MIX",       " %");

    const char* modeNames[] = { "Fixed", "Manual", "Fix/Man" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = modeButtons[i];
        b.setButtonText (modeNames[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (91);
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::buttonOnColourId, amber.darker (0.3f));
        b.setColour (juce::TextButton::textColourOffId, ink);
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
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.onClick = [this, thr, ratio, mode, atk, rel, gain]
        { applyPreset (thr, ratio, mode, atk, rel, gain); };
        addAndMakeVisible (b);
    };
    // Preset voix officiel du manuel Tube-Tech (Standard Compression,
    // bass/piano/guitar/keyboards and vocals) : Manual, Attack 2h (~23 ms),
    // Release 10h (~0,42 s), Ratio 10h-2h (~4,5:1), GR visee 4-5 dB.
    setupPreset (presetVoice, -16.0f, 4.5f, 1, 23.0f, 420.0f, 3.0f);
    setupPreset (presetRap,   -18.0f, 4.0f, 0, 1.0f, 50.0f, 5.0f);
    setupPreset (presetBass,  -16.0f, 4.0f, 2, 80.0f, 600.0f, 3.0f);
    setupPreset (presetGlue,  -12.0f, 2.0f, 2, 100.0f, 800.0f, 1.0f);
    startTimerHz (15);
}

AzulAudioProcessorEditor::~AzulAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void AzulAudioProcessorEditor::timerCallback()
{
    const int mode = static_cast<int> (
        processor.apvts.getRawParameterValue ("mode")->load());
    for (int i = 0; i < 3; ++i)
        modeButtons[i].setToggleState (i == mode, juce::dontSendNotification);
    const float gr = processor.grLevel.load();
    vuMeter.setValueDb (gr);
    vuMeter.setReadout ("GR  -" + juce::String (gr, 1) + " dB");
}

void AzulAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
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
    hsl::paintBrushedMetal (g, getLocalBounds().toFloat(), blue, 0.0f);
    hsl::drawPanelScrews (g, getLocalBounds().toFloat().reduced (2.0f), 14.0f);
    hsl::paintPanel (g, modePanel.toFloat(), plate.brighter (0.05f),
                     plate.darker (0.08f), 12.0f);
    hsl::paintPanel (g, knobPanel.toFloat(), plate.brighter (0.05f),
                     plate.darker (0.08f), 12.0f);
    hsl::paintPanel (g, presetPanel.toFloat(), plate.brighter (0.05f),
                     plate.darker (0.08f), 12.0f);

    g.setColour (amber);
    g.fillRoundedRectangle (26.0f, 20.0f, 5.0f, 42.0f, 2.5f);
    hsl::drawEngravedText (g, "AZUL CL-1B", { 42, 12, 330, 40 },
                           juce::FontOptions (32.0f, juce::Font::bold), ink,
                           juce::Justification::centredLeft);
    hsl::drawEngravedText (g, "Compresseur optique \xe2\x80\x94 HSL Ultimate",
                           { 42, 50, 460, 22 }, juce::FontOptions (13.5f), muted,
                           juce::Justification::centredLeft);
    g.setColour (muted);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("MODE", modePanel.getX() + 16, modePanel.getY() + 8, 70, 15,
                juce::Justification::centredLeft);
}

void AzulAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    auto header = area.removeFromTop (92);
    vuMeter.setBounds (header.removeFromRight (216).withHeight (92));
    area.removeFromTop (10);

    modePanel = area.removeFromTop (58);
    auto modeRow = modePanel.reduced (14, 6);
    modeRow.removeFromTop (16);
    modeRow.removeFromLeft (70);
    for (auto& b : modeButtons)
        b.setBounds (modeRow.removeFromLeft (118).reduced (3, 2));

    area.removeFromTop (12);
    presetPanel = area.removeFromBottom (48);
    area.removeFromBottom (12);
    knobPanel = area;
    auto knobArea = knobPanel.reduced (10, 10);
    Knob* knobs[] = { &thresholdKnob, &ratioKnob, &attackKnob, &releaseKnob,
                      &gainKnob, &scKnob, &mixKnob };
    const int knobW = knobArea.getWidth() / 7;
    for (auto* knob : knobs)
    {
        auto cell = knobArea.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (20));
        knob->slider.setBounds (cell.reduced (3, 2));
    }

    auto presetRow = presetPanel.reduced (10, 8);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetRap.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetBass.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetGlue.setBounds  (presetRow.reduced (3, 0));
}
