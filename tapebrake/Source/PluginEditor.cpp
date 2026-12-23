#include "PluginEditor.h"

// Tape Brake -- interface moderne et intuitive (exception du bundle,
// pas d'original hardware), finition 3D HSL : vinyle realiste avec
// reflets tournants et reflet fixe, gros bouton STOP, knobs cylindriques.

namespace
{
    const juce::Colour bgTop    { 0xff1d2029 };
    const juce::Colour bgBottom { 0xff0d0f14 };
    const juce::Colour panelIn  { 0xff1e212b };
    const juce::Colour edge     { 0xff333949 };
    const juce::Colour accent   { 0xffff5a3c };  // record orange
    const juce::Colour accentDk { 0xffc93a22 };
    const juce::Colour turq     { 0xff2dd4bf };
    const juce::Colour ink      { 0xfff2f3f7 };
    const juce::Colour muted    { 0xff9aa1b5 };

    hsl::Palette tapePalette()
    {
        hsl::Palette p;
        p.panelTop = juce::Colour (0xff262a38);
        p.panelBottom = juce::Colour (0xff14161d);
        p.well = juce::Colour (0xff0b0d12);
        p.text = ink;          p.muted = muted;
        p.accent = accent;     p.accent2 = turq;
        p.knobTop = juce::Colour (0xff3d4356);
        p.knobBottom = juce::Colour (0xff13151d);
        p.knobEdge = juce::Colour (0xff49536e);
        p.pointer = ink;
        p.capTop = juce::Colour (0xff3d4356);
        p.capBottom = juce::Colour (0xff1a1d26);
        return p;
    }
}

// ---------------------------------------------------------------- VinylDisc
void VinylDisc::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (6.0f);
    const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto discBounds = juce::Rectangle<float> (diameter, diameter)
                          .withCentre (bounds.getCentre());
    const auto centre = discBounds.getCentre();

    // platter shadow + metal rim under the record
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (discBounds.translated (0.0f, 5.0f));
    juce::ColourGradient rim (juce::Colour (0xff4a4f5a), centre.x - diameter * 0.5f,
                              centre.y - diameter * 0.5f,
                              juce::Colour (0xff1c1e24), centre.x + diameter * 0.5f,
                              centre.y + diameter * 0.5f, false);
    g.setGradientFill (rim);
    g.fillEllipse (discBounds.expanded (3.0f));

    // record body: radial shading, slightly lit toward the top-left
    auto body = discBounds.reduced (1.5f);
    juce::ColourGradient vinylGrad (juce::Colour (0xff1e2026),
                                    centre.x - diameter * 0.18f,
                                    centre.y - diameter * 0.18f,
                                    juce::Colour (0xff060708),
                                    centre.x + diameter * 0.30f,
                                    centre.y + diameter * 0.30f, true);
    g.setGradientFill (vinylGrad);
    g.fillEllipse (body);

    // grooves: fine concentric rings with alternating faint light
    for (float r = diameter * 0.478f; r > diameter * 0.205f; r -= diameter * 0.0165f)
    {
        const int ringIndex = static_cast<int> ((diameter * 0.478f - r)
                                                / (diameter * 0.0165f));
        g.setColour (juce::Colours::white.withAlpha (ringIndex % 2 == 0 ? 0.045f : 0.018f));
        g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre), 0.8f);
    }
    // track separators (wider dark bands)
    for (float r : { diameter * 0.44f, diameter * 0.365f, diameter * 0.29f })
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre), 2.2f);
    }

    // rotating light play: two broad sheen arcs turning with the record
    for (int i = 0; i < 2; ++i)
    {
        const float start = static_cast<float> (angle) + i * juce::MathConstants<float>::pi;
        juce::Path sheen;
        sheen.addCentredArc (centre.x, centre.y, diameter * 0.40f,
                             diameter * 0.40f, 0.0f, start, start + 0.85f, true);
        g.setColour (juce::Colours::white.withAlpha (0.09f));
        g.strokePath (sheen, juce::PathStrokeType (diameter * 0.075f,
                      juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // fixed room reflection (does not rotate), clipped to the disc
    {
        g.saveState();
        juce::Path clip; clip.addEllipse (body);
        g.reduceClipRegion (clip);
        juce::Path fixed;
        fixed.startNewSubPath (centre.x - diameter * 0.52f, centre.y - diameter * 0.52f);
        fixed.lineTo (centre.x - diameter * 0.05f, centre.y - diameter * 0.52f);
        fixed.lineTo (centre.x - diameter * 0.38f, centre.y + diameter * 0.52f);
        fixed.lineTo (centre.x - diameter * 0.52f, centre.y + diameter * 0.30f);
        fixed.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillPath (fixed);
        g.restoreState();
    }

    // centre label: radial gradient, ring, texts
    const float labelD = diameter * 0.37f;
    auto labelBounds = juce::Rectangle<float> (labelD, labelD).withCentre (centre);
    juce::ColourGradient labelGrad (stopped ? muted.brighter (0.1f)
                                            : accent.brighter (0.18f),
                                    centre.x - labelD * 0.2f, centre.y - labelD * 0.2f,
                                    stopped ? muted.darker (0.35f) : accentDk,
                                    centre.x + labelD * 0.3f, centre.y + labelD * 0.3f,
                                    true);
    g.setGradientFill (labelGrad);
    g.fillEllipse (labelBounds);
    g.setColour (juce::Colours::white.withAlpha (0.30f));
    g.drawEllipse (labelBounds, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.drawEllipse (labelBounds.reduced (labelD * 0.10f), 0.8f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (diameter * 0.060f, juce::Font::bold));
    g.drawText ("VARI", labelBounds.withY (centre.y - labelD * 0.30f)
                                     .withHeight (labelD * 0.24f),
                juce::Justification::centred);
    g.drawText ("STOP", labelBounds.withY (centre.y - labelD * 0.08f)
                                      .withHeight (labelD * 0.24f),
                juce::Justification::centred);
    g.setFont (juce::FontOptions (diameter * 0.040f));
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.drawText ("33 1/3", labelBounds.withY (centre.y + labelD * 0.16f)
                                       .withHeight (labelD * 0.2f),
                juce::Justification::centred);

    // rotation marker dot on the label edge
    const float markerR = diameter * 0.435f;
    const auto marker = centre + juce::Point<float> (
        std::cos (static_cast<float> (angle)) * markerR,
        std::sin (static_cast<float> (angle)) * markerR);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillEllipse (juce::Rectangle<float> (11.0f, 11.0f)
                       .withCentre (marker.translated (0.8f, 1.2f)));
    g.setColour (turq);
    g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (marker));
    g.setColour (juce::Colours::white.withAlpha (0.75f));
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f)
                       .withCentre (marker.translated (-1.5f, -1.5f)));

    // spindle: metal radial gradient + centre hole
    juce::ColourGradient spindle (juce::Colour (0xffd7dae2), centre.x - 5.0f,
                                  centre.y - 5.0f, juce::Colour (0xff565a64),
                                  centre.x + 5.0f, centre.y + 5.0f, true);
    g.setGradientFill (spindle);
    g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (centre));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (centre));
}

// ------------------------------------------------------------------- Editor
TapeBrakeAudioProcessorEditor::TapeBrakeAudioProcessorEditor (
    TapeBrakeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lookAndFeel (tapePalette())
{
    lookAndFeel.heroTexts.addArray ({ "STOP", "START" });
    lookAndFeel.heroFontPx = 25.0f;
    setLookAndFeel (&lookAndFeel);
    setSize (700, 450);
    setResizable (true, true);
    setResizeLimits (620, 400, 1000, 640);

    addAndMakeVisible (disc);

    stopButton.setClickingTogglesState (true);
    stopButton.setColour (juce::TextButton::buttonColourId, panelIn);
    stopButton.setColour (juce::TextButton::buttonOnColourId, accent);
    stopButton.setColour (juce::TextButton::textColourOffId, ink);
    stopButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    addAndMakeVisible (stopButton);
    stopAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "stop", stopButton);

    resyncButton.setColour (juce::TextButton::buttonColourId, panelIn);
    resyncButton.setColour (juce::TextButton::textColourOffId, ink);
    resyncButton.onClick = [this]
    {
        if (auto* param = dynamic_cast<juce::AudioParameterBool*> (
                processor.apvts.getParameter ("resyncNow")))
        {
            *param = true;
            juce::Timer::callAfterDelay (120, [this]
            {
                if (auto* prm = dynamic_cast<juce::AudioParameterBool*> (
                        processor.apvts.getParameter ("resyncNow")))
                    *prm = false;
            });
        }
    };
    addAndMakeVisible (resyncButton);

    resyncLabel.setText ("Apr\xc3\xa8s red\xc3\xa9marrage", juce::dontSendNotification);
    resyncLabel.setColour (juce::Label::textColourId, muted);
    resyncLabel.setFont (juce::FontOptions (13.0f));
    resyncLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (resyncLabel);

    resyncBox.addItemList ({ "Crossfade direct", "Rattrapage pitch-up",
                             "Rester d\xc3\xa9" "cal\xc3\xa9" }, 1);
    addAndMakeVisible (resyncBox);
    resyncAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, "resync", resyncBox);

    speedReadout.setColour (juce::Label::textColourId, turq);
    speedReadout.setJustificationType (juce::Justification::centred);
    speedReadout.setFont (juce::FontOptions (30.0f, juce::Font::bold));
    addAndMakeVisible (speedReadout);

    statusLabel.setColour (juce::Label::textColourId, muted);
    statusLabel.setJustificationType (juce::Justification::centred);
    statusLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (statusLabel);

    initKnob (stopTimeKnob,  "stopTime",  "Freinage",     " s");
    initKnob (startTimeKnob, "startTime", "Red\xc3\xa9marrage", " s");
    initKnob (curveKnob,     "curve",     "Courbe",       "");
    initKnob (speedKnob,     "speed",     "Vitesse",      " %");
    initKnob (darkenKnob,    "darken",    "Sombre",       " %");
    initKnob (mixKnob,       "mix",       "Mix",          " %");
    initKnob (outputKnob,    "output",    "Sortie",       " dB");

    auto setupPreset = [this] (juce::TextButton& b, float stop, float start,
                               float curve, float darken)
    {
        b.setColour (juce::TextButton::buttonColourId, panelIn);
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.onClick = [this, stop, start, curve, darken]
        {
            applyPreset (stop, start, curve, darken);
        };
        addAndMakeVisible (b);
    };
    setupPreset (presetVinyl,   0.8f, 0.8f, -0.67f, 30.0f);  // Vari-Fi
    setupPreset (presetTape,    2.5f, 2.0f,  0.7f, 80.0f);
    setupPreset (presetScratch, 0.18f, 0.25f, -0.4f, 30.0f);
    setupPreset (presetPower,   4.0f, 3.0f,  1.0f, 100.0f);

    lastTimerMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (30);
}

TapeBrakeAudioProcessorEditor::~TapeBrakeAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void TapeBrakeAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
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

void TapeBrakeAudioProcessorEditor::setFloatParam (const char* id, float value)
{
    if (auto* param = dynamic_cast<juce::AudioParameterFloat*> (
            processor.apvts.getParameter (id)))
        *param = value;
}

void TapeBrakeAudioProcessorEditor::applyPreset (float stopTime, float startTime,
                                                 float curve, float darken)
{
    setFloatParam ("stopTime", stopTime);
    setFloatParam ("startTime", startTime);
    setFloatParam ("curve", curve);
    setFloatParam ("darken", darken);
}

void TapeBrakeAudioProcessorEditor::timerCallback()
{
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    const double dt = juce::jlimit (0.0, 0.1, (nowMs - lastTimerMs) / 1000.0);
    lastTimerMs = nowMs;

    const double rate = processor.currentRate.load();
    const bool stopped = processor.currentlyStopped.load();
    discAngle += rate * (33.333 / 60.0) * juce::MathConstants<double>::twoPi * dt;
    disc.setStopped (stopped);
    disc.setRate (rate);
    disc.setAngle (discAngle);

    speedReadout.setText (juce::String (juce::roundToInt (rate * 100.0)) + " %",
                          juce::dontSendNotification);
    speedReadout.setColour (juce::Label::textColourId,
                            stopped ? muted
                                    : (rate > 1.02 ? accent : turq));

    const bool stopEngaged = stopButton.getToggleState();
    statusLabel.setText (stopped ? "ARR\xc3\x8aT\xc3\x89"
                                 : (stopEngaged ? "FREINAGE..."
                                                : (rate > 1.02 ? "RATTRAPAGE"
                                                               : "EN MARCHE")),
                         juce::dontSendNotification);
    stopButton.setButtonText (stopEngaged ? "START" : "STOP");
}

void TapeBrakeAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient background (bgTop, 0.0f, 0.0f, bgBottom, 0.0f,
                                     static_cast<float> (getHeight()), false);
    g.setGradientFill (background);
    g.fillAll();
    hsl::drawPanelScrews (g, getLocalBounds().toFloat().reduced (2.0f), 14.0f);

    auto drawPanel = [&g] (juce::Rectangle<int> area)
    {
        if (! area.isEmpty())
            hsl::paintPanel (g, area.toFloat(), panelIn.brighter (0.05f),
                             panelIn.darker (0.12f), 14.0f);
    };
    drawPanel (discPanelBounds);
    drawPanel (controlPanelBounds);
    drawPanel (presetPanelBounds);
    drawPanel (knobPanelBounds);
    juce::ignoreUnused (edge);

    g.setColour (accent);
    g.fillRoundedRectangle (26.0f, 20.0f, 5.0f, 42.0f, 2.5f);
    hsl::drawEngravedText (g, "VARI-STOP", { 42, 12, 380, 40 },
                           juce::FontOptions (31.0f, juce::Font::bold), ink,
                           juce::Justification::centredLeft);
    hsl::drawEngravedText (g, "Slow Down / Speed Up \xe2\x80\x94 style Vari-Fi, automatise STOP dans Ableton",
                           { 42, 50, 520, 22 }, juce::FontOptions (13.5f), muted,
                           juce::Justification::centredLeft);
    g.setColour (muted.withAlpha (0.75f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("v1.0", getWidth() - 66, 18, 44, 18,
                juce::Justification::centredRight);
}

void TapeBrakeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (18);
    headerBounds = area.removeFromTop (62);

    auto topRow = area.removeFromTop (198);
    discPanelBounds = topRow.removeFromLeft (228);
    disc.setBounds (discPanelBounds.reduced (8));
    topRow.removeFromLeft (12);

    controlPanelBounds = topRow;
    auto controls = controlPanelBounds.reduced (14, 10);
    auto readoutRow = controls.removeFromTop (58);
    speedReadout.setBounds (readoutRow.removeFromTop (38));
    statusLabel.setBounds (readoutRow);

    auto buttons = controls.removeFromTop (66);
    stopButton.setBounds (buttons.removeFromLeft (196).reduced (4));
    resyncButton.setBounds (buttons.removeFromLeft (116).reduced (4));

    controls.removeFromTop (6);
    resyncLabel.setBounds (controls.removeFromTop (20));
    resyncBox.setBounds (controls.removeFromTop (34).removeFromLeft (270));

    area.removeFromTop (12);
    presetPanelBounds = area.removeFromTop (46);
    auto presetRow = presetPanelBounds.reduced (8, 7);
    const int presetW = presetRow.getWidth() / 4;
    presetVinyl.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetTape.setBounds    (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetScratch.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetPower.setBounds   (presetRow.reduced (3, 0));

    area.removeFromTop (12);
    knobPanelBounds = area;
    auto knobArea = knobPanelBounds.reduced (10, 8);
    Knob* knobs[] = { &stopTimeKnob, &startTimeKnob, &curveKnob, &speedKnob,
                      &darkenKnob, &mixKnob, &outputKnob };
    const int knobW = knobArea.getWidth() / 7;
    for (auto* knob : knobs)
    {
        auto cell = knobArea.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (20));
        knob->slider.setBounds (cell);
    }
}
