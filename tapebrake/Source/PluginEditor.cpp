#include "PluginEditor.h"

namespace ColoursTB
{
    static const juce::Colour backgroundTop    { 0xff1a1d27 };
    static const juce::Colour backgroundBottom { 0xff0e1016 };
    static const juce::Colour panel            { 0xff1e212b };
    static const juce::Colour panelEdge        { 0xff2c303f };
    static const juce::Colour accent           { 0xffff5a3c };  // orange "record"
    static const juce::Colour accentDark       { 0xffc93a22 };
    static const juce::Colour accent2          { 0xff2dd4bf };  // turquoise
    static const juce::Colour text             { 0xfff2f3f7 };
    static const juce::Colour muted            { 0xff9aa1b5 };
}

// ---------------------------------------------------------- LookAndFeel
TapeBrakeLookAndFeel::TapeBrakeLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, ColoursTB::muted);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, ColoursTB::text);
    setColour (juce::ComboBox::backgroundColourId, ColoursTB::panel);
    setColour (juce::ComboBox::textColourId, ColoursTB::text);
    setColour (juce::ComboBox::outlineColourId, ColoursTB::panelEdge);
    setColour (juce::ComboBox::arrowColourId, ColoursTB::muted);
    setColour (juce::PopupMenu::backgroundColourId, ColoursTB::panel);
    setColour (juce::PopupMenu::textColourId, ColoursTB::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ColoursTB::accent);
}

void TapeBrakeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y,
                                             int width, int height,
                                             float sliderPosProportional,
                                             float rotaryStartAngle,
                                             float rotaryEndAngle,
                                             juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x),
                                                static_cast<float> (y),
                                                static_cast<float> (width),
                                                static_cast<float> (height))
                            .reduced (6.0f);
    const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto centre = bounds.getCentre();
    const float radius = diameter * 0.5f;
    const float arcRadius = radius - 3.0f;
    const float angle = rotaryStartAngle
                      + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Arc de fond
    juce::Path backgroundArc;
    backgroundArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                 rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (ColoursTB::panelEdge);
    g.strokePath (backgroundArc, juce::PathStrokeType (3.5f,
                  juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Arc de valeur
    if (sliderPosProportional > 0.001f)
    {
        juce::Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                rotaryStartAngle, angle, true);
        juce::ColourGradient gradient (ColoursTB::accent2, centre.x - radius,
                                       centre.y + radius, ColoursTB::accent,
                                       centre.x + radius, centre.y - radius, false);
        g.setGradientFill (gradient);
        g.strokePath (valueArc, juce::PathStrokeType (3.5f,
                      juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Corps du knob, dégradé + ombre portée
    const float bodyRadius = radius - 10.0f;
    auto body = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f)
                    .withCentre (centre);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (body.translated (0.0f, 2.5f));

    juce::ColourGradient bodyGradient (juce::Colour (0xff343947), centre.x,
                                       centre.y - bodyRadius,
                                       juce::Colour (0xff171a22), centre.x,
                                       centre.y + bodyRadius, false);
    g.setGradientFill (bodyGradient);
    g.fillEllipse (body);
    g.setColour (ColoursTB::panelEdge);
    g.drawEllipse (body, 1.0f);

    // Repère de position
    const auto pointerStart = centre + juce::Point<float> (
        std::sin (angle) * bodyRadius * 0.45f,
        -std::cos (angle) * bodyRadius * 0.45f);
    const auto pointerEnd = centre + juce::Point<float> (
        std::sin (angle) * bodyRadius * 0.82f,
        -std::cos (angle) * bodyRadius * 0.82f);
    g.setColour (ColoursTB::text);
    g.drawLine ({ pointerStart, pointerEnd }, 2.5f);
}

void TapeBrakeLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                 juce::Button& button,
                                                 const juce::Colour& backgroundColour,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const float corner = juce::jmin (10.0f, bounds.getHeight() * 0.28f);

    auto colour = backgroundColour;
    if (shouldDrawButtonAsDown)
        colour = colour.darker (0.25f);
    else if (shouldDrawButtonAsHighlighted)
        colour = colour.brighter (0.12f);

    // Ombre + dégradé vertical pour le relief
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f), corner);

    juce::ColourGradient gradient (colour.brighter (0.14f), bounds.getX(),
                                   bounds.getY(), colour.darker (0.14f),
                                   bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (gradient);
    g.fillRoundedRectangle (bounds, corner);

    g.setColour (button.getToggleState() ? ColoursTB::accent.brighter (0.3f)
                                         : ColoursTB::panelEdge);
    g.drawRoundedRectangle (bounds, corner, 1.2f);
}

juce::Font TapeBrakeLookAndFeel::getTextButtonFont (juce::TextButton& button,
                                                    int buttonHeight)
{
    const bool isStop = button.getButtonText() == "STOP"
                     || button.getButtonText() == "START";
    return juce::FontOptions (isStop ? 24.0f
                                     : juce::jmin (15.0f, buttonHeight * 0.42f),
                              juce::Font::bold);
}

juce::Font TapeBrakeLookAndFeel::getLabelFont (juce::Label& label)
{
    return label.getFont();
}

juce::Font TapeBrakeLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::FontOptions (14.0f);
}

// ---------------------------------------------------------------- VinylDisc
void VinylDisc::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (6.0f);
    const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto discBounds = juce::Rectangle<float> (diameter, diameter)
                          .withCentre (bounds.getCentre());
    const auto centre = discBounds.getCentre();

    // Ombre portée
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (discBounds.translated (0.0f, 5.0f));

    // Corps du disque, léger dégradé radial simulé en deux ellipses
    g.setColour (juce::Colour (0xff0a0b0e));
    g.fillEllipse (discBounds);
    g.setColour (juce::Colour (0xff14161d));
    g.fillEllipse (discBounds.reduced (diameter * 0.06f));

    // Sillons
    for (float r = diameter * 0.475f; r > diameter * 0.20f; r -= diameter * 0.032f)
    {
        g.setColour (juce::Colour (0x16ffffff));
        g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre),
                       1.0f);
    }

    // Reflets de lumière, deux arcs opposés qui tournent avec le disque
    for (int i = 0; i < 2; ++i)
    {
        const float start = static_cast<float> (angle) + i * juce::MathConstants<float>::pi;
        juce::Path sheen;
        sheen.addCentredArc (centre.x, centre.y, diameter * 0.40f,
                             diameter * 0.40f, 0.0f, start, start + 0.9f, true);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.strokePath (sheen, juce::PathStrokeType (diameter * 0.07f,
                      juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Étiquette centrale
    const float labelD = diameter * 0.37f;
    auto labelBounds = juce::Rectangle<float> (labelD, labelD).withCentre (centre);
    juce::ColourGradient labelGradient (
        stopped ? ColoursTB::muted : ColoursTB::accent.brighter (0.15f),
        centre.x, centre.y - labelD * 0.5f,
        stopped ? ColoursTB::muted.darker (0.3f) : ColoursTB::accentDark,
        centre.x, centre.y + labelD * 0.5f, false);
    g.setGradientFill (labelGradient);
    g.fillEllipse (labelBounds);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawEllipse (labelBounds, 1.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (diameter * 0.062f, juce::Font::bold));
    g.drawText ("TAPE", labelBounds.withY (centre.y - labelD * 0.30f)
                                     .withHeight (labelD * 0.24f),
                juce::Justification::centred);
    g.drawText ("BRAKE", labelBounds.withY (centre.y - labelD * 0.08f)
                                      .withHeight (labelD * 0.24f),
                juce::Justification::centred);
    g.setFont (juce::FontOptions (diameter * 0.042f));
    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.drawText ("33 1/3", labelBounds.withY (centre.y + labelD * 0.16f)
                                       .withHeight (labelD * 0.2f),
                juce::Justification::centred);

    // Repère de rotation
    const float markerR = diameter * 0.435f;
    const auto marker = centre + juce::Point<float> (
        std::cos (static_cast<float> (angle)) * markerR,
        std::sin (static_cast<float> (angle)) * markerR);
    g.setColour (ColoursTB::accent2);
    g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (marker));
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f)
                       .withCentre (marker.translated (-1.5f, -1.5f)));

    // Axe central
    g.setColour (ColoursTB::backgroundBottom);
    g.fillEllipse (juce::Rectangle<float> (11.0f, 11.0f).withCentre (centre));
    g.setColour (ColoursTB::muted);
    g.drawEllipse (juce::Rectangle<float> (11.0f, 11.0f).withCentre (centre), 1.0f);
}

// ------------------------------------------------------------------- Editor
TapeBrakeAudioProcessorEditor::TapeBrakeAudioProcessorEditor (
    TapeBrakeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (700, 450);
    setResizable (true, true);
    setResizeLimits (620, 400, 1000, 640);

    addAndMakeVisible (disc);

    stopButton.setClickingTogglesState (true);
    stopButton.setColour (juce::TextButton::buttonColourId, ColoursTB::panel);
    stopButton.setColour (juce::TextButton::buttonOnColourId, ColoursTB::accent);
    stopButton.setColour (juce::TextButton::textColourOffId, ColoursTB::text);
    stopButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    addAndMakeVisible (stopButton);
    stopAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "stop", stopButton);

    resyncButton.setColour (juce::TextButton::buttonColourId, ColoursTB::panel);
    resyncButton.setColour (juce::TextButton::textColourOffId, ColoursTB::text);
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

    resyncLabel.setText ("Après redémarrage", juce::dontSendNotification);
    resyncLabel.setColour (juce::Label::textColourId, ColoursTB::muted);
    resyncLabel.setFont (juce::FontOptions (13.0f));
    resyncLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (resyncLabel);

    resyncBox.addItemList ({ "Crossfade direct", "Rattrapage pitch-up",
                             "Rester décalé" }, 1);
    addAndMakeVisible (resyncBox);
    resyncAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, "resync", resyncBox);

    speedReadout.setColour (juce::Label::textColourId, ColoursTB::accent2);
    speedReadout.setJustificationType (juce::Justification::centred);
    speedReadout.setFont (juce::FontOptions (30.0f, juce::Font::bold));
    addAndMakeVisible (speedReadout);

    statusLabel.setColour (juce::Label::textColourId, ColoursTB::muted);
    statusLabel.setJustificationType (juce::Justification::centred);
    statusLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (statusLabel);

    initKnob (stopTimeKnob,  "stopTime",  "Freinage",     " s");
    initKnob (startTimeKnob, "startTime", "Redémarrage",  " s");
    initKnob (curveKnob,     "curve",     "Courbe",       "");
    initKnob (speedKnob,     "speed",     "Vitesse",      " %");
    initKnob (darkenKnob,    "darken",    "Sombre",       " %");
    initKnob (mixKnob,       "mix",       "Mix",          " %");
    initKnob (outputKnob,    "output",    "Sortie",       " dB");

    auto setupPreset = [this] (juce::TextButton& b, float stop, float start,
                               float curve, float darken)
    {
        b.setColour (juce::TextButton::buttonColourId, ColoursTB::panel);
        b.setColour (juce::TextButton::textColourOffId, ColoursTB::text);
        b.onClick = [this, stop, start, curve, darken]
        {
            applyPreset (stop, start, curve, darken);
        };
        addAndMakeVisible (b);
    };
    setupPreset (presetVinyl,   0.7f, 0.7f,  0.3f, 50.0f);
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
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    knob.slider.setTextValueSuffix (suffix);
    addAndMakeVisible (knob.slider);

    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setColour (juce::Label::textColourId, ColoursTB::text);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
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
                            stopped ? ColoursTB::muted
                                    : (rate > 1.02 ? ColoursTB::accent
                                                   : ColoursTB::accent2));

    const bool stopEngaged = stopButton.getToggleState();
    statusLabel.setText (stopped ? "ARRÊTÉ"
                                 : (stopEngaged ? "FREINAGE..."
                                                : (rate > 1.02 ? "RATTRAPAGE"
                                                               : "EN MARCHE")),
                         juce::dontSendNotification);
    stopButton.setButtonText (stopEngaged ? "START" : "STOP");
}

void TapeBrakeAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Fond dégradé vertical
    juce::ColourGradient background (ColoursTB::backgroundTop, 0.0f, 0.0f,
                                     ColoursTB::backgroundBottom, 0.0f,
                                     static_cast<float> (getHeight()), false);
    g.setGradientFill (background);
    g.fillAll();

    // Panneaux
    auto drawPanel = [&g] (juce::Rectangle<int> area)
    {
        if (area.isEmpty())
            return;
        auto bounds = area.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (bounds.translated (0.0f, 3.0f), 14.0f);
        g.setColour (ColoursTB::panel.withAlpha (0.72f));
        g.fillRoundedRectangle (bounds, 14.0f);
        g.setColour (ColoursTB::panelEdge);
        g.drawRoundedRectangle (bounds, 14.0f, 1.0f);
    };
    drawPanel (discPanelBounds);
    drawPanel (controlPanelBounds);
    drawPanel (presetPanelBounds);
    drawPanel (knobPanelBounds);

    // Titre + filet accent
    g.setColour (ColoursTB::accent);
    g.fillRoundedRectangle (24.0f, 22.0f, 5.0f, 44.0f, 2.5f);

    g.setColour (ColoursTB::text);
    g.setFont (juce::FontOptions (32.0f, juce::Font::bold));
    g.drawText ("TAPE BRAKE", 40, 14, 360, 40, juce::Justification::centredLeft);

    g.setColour (ColoursTB::muted);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Record stop / start — automatise STOP dans Ableton",
                40, 52, 480, 22, juce::Justification::centredLeft);

    g.setColour (ColoursTB::muted.withAlpha (0.7f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("v1.0", getWidth() - 64, 20, 44, 18,
                juce::Justification::centredRight);
}

void TapeBrakeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (18);
    headerBounds = area.removeFromTop (62);

    auto topRow = area.removeFromTop (196);
    discPanelBounds = topRow.removeFromLeft (224);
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
