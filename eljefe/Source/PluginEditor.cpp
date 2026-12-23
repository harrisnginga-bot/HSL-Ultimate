#include "PluginEditor.h"

// EL JEFE -- noir et or, esprit broadcast annees 50 (RCA BA-6B) :
// grand VU creme de reduction de gain, knobs bakelite, selecteurs
// attack/release a positions, constantes en ms affichees. Rendu 3D HSL.

namespace
{
    const juce::Colour bodyTop { 0xff24262c };
    const juce::Colour body    { 0xff131418 };
    const juce::Colour plate   { 0xff1e2026 };
    const juce::Colour ink     { 0xfff4ecd9 };
    const juce::Colour muted   { 0xffbcb096 };
    const juce::Colour gold    { 0xffd4af37 };
    const juce::Colour amber   { 0xfff0c75e };

    hsl::Palette jefePalette()
    {
        hsl::Palette p;
        p.panelTop = bodyTop; p.panelBottom = body;
        p.well = juce::Colour (0xff0a0a0c);
        p.text = ink;         p.muted = muted;
        p.accent = gold;      p.accent2 = amber;
        p.knobTop = juce::Colour (0xff40382c);
        p.knobBottom = juce::Colour (0xff0f0d0a);
        p.knobEdge = juce::Colour (0xff5c5340);
        p.pointer = gold;
        p.capTop = juce::Colour (0xff40382c);
        p.capBottom = juce::Colour (0xff171410);
        return p;
    }
}

ElJefeAudioProcessorEditor::ElJefeAudioProcessorEditor (ElJefeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lookAndFeel (jefePalette())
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

    initKnob (inputKnob,     "input",     "INPUT",     " dB");
    initKnob (thresholdKnob, "threshold", "THRESHOLD", "");
    initKnob (scKnob,        "scFilter",  "SC FILTER", " Hz");
    initKnob (makeupKnob,    "makeup",    "MAKE UP",   " dB");
    initKnob (bumpKnob,      "bump",      "BUMP",      " %");
    initKnob (mixKnob,       "mix",       "MIX",       " %");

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
            b.setColour (juce::TextButton::buttonColourId, plate);
            b.setColour (juce::TextButton::buttonOnColourId, gold.darker (0.35f));
            b.setColour (juce::TextButton::textColourOffId, ink);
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
    dualButton.setColour (juce::TextButton::buttonColourId, plate);
    dualButton.setColour (juce::TextButton::buttonOnColourId, gold.darker (0.35f));
    dualButton.setColour (juce::TextButton::textColourOffId, ink);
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
        b.setColour (juce::TextButton::buttonColourId, plate);
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.onClick = [this, in, thr, atk, rel, sc, makeup]
        { applyPreset (in, thr, atk, rel, sc, makeup); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice, 6.0f, 26.0f, 3, 1, 80.0f, 4.0f);
    setupPreset (presetBus,   0.0f, 16.0f, 2, 2, 180.0f, 1.0f);
    setupPreset (presetDrums, 2.0f, 18.0f, 2, 3, 100.0f, 1.5f);
    setupPreset (presetFinal, 0.0f, 12.0f, 2, 2, 80.0f, 0.5f);

    timeReadout.setColour (juce::Label::textColourId, gold);
    timeReadout.setJustificationType (juce::Justification::centred);
    timeReadout.setFont (juce::FontOptions (14.5f, juce::Font::bold));
    addAndMakeVisible (timeReadout);
    startTimerHz (15);
}

ElJefeAudioProcessorEditor::~ElJefeAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void ElJefeAudioProcessorEditor::timerCallback()
{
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
    const float gr = processor.grLevel.load();
    vuMeter.setValueDb (gr);
    vuMeter.setReadout ("GR  -" + juce::String (gr, 1) + " dB");
    eljefe::Engine probe;
    probe.setParameters (0, 20, atk, rel, true, 80, 0, 0.5, 0.5);
    timeReadout.setText ("Attaque " + juce::String (probe.attackMs(), 1)
                             + " ms \xc2\xb7 Release "
                             + juce::String (probe.releaseMs(), 0) + " ms",
                         juce::dontSendNotification);
}

void ElJefeAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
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
    hsl::paintBrushedMetal (g, getLocalBounds().toFloat(), juce::Colour (0xff1a1b1f), 0.0f);
    hsl::drawPanelScrews (g, getLocalBounds().toFloat().reduced (2.0f), 14.0f);
    hsl::paintPanel (g, stepsPanel.toFloat(), plate.brighter (0.04f),
                     plate.darker (0.08f), 12.0f);
    hsl::paintPanel (g, knobPanel.toFloat(), plate.brighter (0.04f),
                     plate.darker (0.08f), 12.0f);
    hsl::paintPanel (g, presetPanel.toFloat(), plate.brighter (0.04f),
                     plate.darker (0.08f), 12.0f);

    g.setColour (gold);
    g.fillRoundedRectangle (26.0f, 20.0f, 5.0f, 42.0f, 2.5f);
    hsl::drawEngravedText (g, "EL REY", { 42, 12, 300, 40 },
                           juce::FontOptions (32.0f, juce::Font::bold), ink,
                           juce::Justification::centredLeft);
    hsl::drawEngravedText (g, "Vari-mu \xe2\x80\x94 HSL Ultimate",
                           { 42, 50, 440, 22 }, juce::FontOptions (13.5f), muted,
                           juce::Justification::centredLeft);
    g.setColour (muted);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("ATTACK", stepsPanel.getX() + 16, stepsPanel.getY() + 7, 90, 15,
                juce::Justification::centredLeft);
    g.drawText ("RELEASE", stepsPanel.getX() + 16, stepsPanel.getY() + 53, 90, 15,
                juce::Justification::centredLeft);
}

void ElJefeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    auto header = area.removeFromTop (92);
    vuMeter.setBounds (header.removeFromRight (216).withHeight (92));
    area.removeFromTop (10);

    stepsPanel = area.removeFromTop (96);
    auto sw = stepsPanel.reduced (14, 6);
    auto atkRow = sw.removeFromTop (38);
    atkRow.removeFromLeft (86);
    for (auto& b : attackButtons)
        b.setBounds (atkRow.removeFromLeft (64).reduced (3, 3));
    timeReadout.setBounds (atkRow.reduced (6, 0));
    sw.removeFromTop (6);
    auto relRow = sw.removeFromTop (38);
    relRow.removeFromLeft (86);
    for (auto& b : releaseButtons)
        b.setBounds (relRow.removeFromLeft (64).reduced (3, 3));
    dualButton.setBounds (relRow.removeFromLeft (92).reduced (3, 3));

    area.removeFromTop (12);
    presetPanel = area.removeFromBottom (48);
    area.removeFromBottom (12);
    knobPanel = area;
    auto knobArea = knobPanel.reduced (12, 10);
    Knob* knobs[] = { &inputKnob, &thresholdKnob, &scKnob,
                      &makeupKnob, &bumpKnob, &mixKnob };
    const int knobW = knobArea.getWidth() / 6;
    for (auto* knob : knobs)
    {
        auto cell = knobArea.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (20));
        knob->slider.setBounds (cell.reduced (4, 2));
    }

    auto presetRow = presetPanel.reduced (10, 8);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetBus.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetDrums.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetFinal.setBounds (presetRow.reduced (3, 0));
}
