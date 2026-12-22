#include <complex>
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
VozLookAndFeel::VozLookAndFeel()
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

void VozLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y,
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

void VozLookAndFeel::drawButtonBackground (juce::Graphics& g,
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

juce::Font VozLookAndFeel::getTextButtonFont (juce::TextButton& button,
                                                    int buttonHeight)
{
    const bool isStop = button.getButtonText() == "FLAT"
                     || false;
    return juce::FontOptions (isStop ? 24.0f
                                     : juce::jmin (15.0f, buttonHeight * 0.42f),
                              juce::Font::bold);
}

juce::Font VozLookAndFeel::getLabelFont (juce::Label& label)
{
    return label.getFont();
}

juce::Font VozLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::FontOptions (14.0f);
}

// ------------------------------------------------------------- ResponseCurve
void ResponseCurve::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (4.0f);
    const double fMin = 15.0, fMax = 600.0;
    const double dbMin = -30.0, dbMax = 21.0;
    auto xFor = [&] (double f)
    {
        return bounds.getX() + bounds.getWidth()
             * static_cast<float> ((std::log (f) - std::log (fMin))
                                   / (std::log (fMax) - std::log (fMin)));
    };
    auto yFor = [&] (double db)
    {
        return bounds.getBottom() - bounds.getHeight()
             * static_cast<float> ((db - dbMin) / (dbMax - dbMin));
    };

    // Grille
    g.setFont (juce::FontOptions (10.0f));
    for (double f : { 20.0, 40.0, 60.0, 100.0, 200.0, 400.0 })
    {
        g.setColour (ColoursTB::panelEdge.withAlpha (0.6f));
        g.drawVerticalLine (juce::roundToInt (xFor (f)), bounds.getY(), bounds.getBottom());
        g.setColour (ColoursTB::muted);
        g.drawText (juce::String (juce::roundToInt (f)),
                    juce::Rectangle<float> (xFor (f) - 14.0f, bounds.getBottom() - 14.0f, 28.0f, 12.0f),
                    juce::Justification::centred);
    }
    for (double db : { -24.0, -12.0, 0.0, 12.0 })
    {
        g.setColour (db == 0.0 ? ColoursTB::muted.withAlpha (0.7f)
                               : ColoursTB::panelEdge.withAlpha (0.6f));
        g.drawHorizontalLine (juce::roundToInt (yFor (db)), bounds.getX(), bounds.getRight());
        g.setColour (ColoursTB::muted);
        g.drawText ((db > 0 ? "+" : "") + juce::String (juce::roundToInt (db)),
                    juce::Rectangle<float> (bounds.getX() + 2.0f, yFor (db) - 6.0f, 30.0f, 12.0f),
                    juce::Justification::centredLeft);
    }

    // Courbe : même modèle que le moteur (2 biquads passe-haut, 48 kHz)
    voz::Biquad b1, b2;
    const double q = std::max (0.71, std::pow (10.0, peakDb_ / 20.0));
    b1.setHighPass (hz_, q, 48000.0);
    b2.setHighPass (hz_ * 0.94, 0.85, 48000.0);
    const double wet = flat_ ? 0.0 : 1.0;

    juce::Path path;
    for (int i = 0; i <= 160; ++i)
    {
        const double f = std::exp (std::log (fMin)
                                   + (std::log (fMax) - std::log (fMin)) * i / 160.0);
        const double w = 2.0 * 3.141592653589793 * f / 48000.0;
        auto mag = [w] (const voz::Biquad& b)
        {
            const std::complex<double> z = std::exp (std::complex<double> (0.0, -w));
            const auto num = b.b0 + b.b1 * z + b.b2 * z * z;
            const auto den = 1.0 + b.a1 * z + b.a2 * z * z;
            return num / den;
        };
        const std::complex<double> h = (1.0 - wet) + wet * mag (b1) * mag (b2);
        const double db = std::clamp (20.0 * std::log10 (std::abs (h) + 1e-9), dbMin, dbMax);
        const float x = xFor (f), y = yFor (db);
        if (i == 0) path.startNewSubPath (x, y);
        else        path.lineTo (x, y);
    }
    juce::Path fill = path;
    fill.lineTo (bounds.getRight(), yFor (0.0));
    fill.lineTo (bounds.getX(), yFor (0.0));
    fill.closeSubPath();
    g.setColour (ColoursTB::accent.withAlpha (0.16f));
    g.fillPath (fill);
    g.setColour (ColoursTB::accent);
    g.strokePath (path, juce::PathStrokeType (2.4f));

    // Marqueur du pic
    g.setColour (ColoursTB::accent2);
    g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f)
                       .withCentre ({ xFor (hz_), yFor (std::min (peakDb_, dbMax)) }));
}

// ------------------------------------------------------------------- Editor
VozAudioProcessorEditor::VozAudioProcessorEditor (VozAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (700, 470);
    setResizable (true, true);
    setResizeLimits (620, 420, 1000, 660);

    addAndMakeVisible (curve);

    hzReadout.setColour (juce::Label::textColourId, ColoursTB::accent2);
    hzReadout.setJustificationType (juce::Justification::centred);
    hzReadout.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    addAndMakeVisible (hzReadout);

    initKnob (amplitudeKnob, "amplitude", "Amplitude", "");
    initKnob (frequencyKnob, "frequency", "Fréquence", "");
    initKnob (mixKnob,       "mix",       "Mix",       " %");
    initKnob (outputKnob,    "output",    "Sortie",    " dB");

    centerLabel.setText ("Centre Hz", juce::dontSendNotification);
    centerLabel.setColour (juce::Label::textColourId, ColoursTB::muted);
    centerLabel.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    centerLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (centerLabel);

    auto setupCenter = [this] (juce::TextButton& b, int index)
    {
        b.setClickingTogglesState (true);
        b.setRadioGroupId (77);
        b.setColour (juce::TextButton::buttonColourId, ColoursTB::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursTB::accent);
        b.setColour (juce::TextButton::textColourOffId, ColoursTB::text);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, index]
        {
            if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
                    processor.apvts.getParameter ("center")))
                *param = index;
        };
        addAndMakeVisible (b);
    };
    setupCenter (center40, 0);
    setupCenter (center42, 1);
    setupCenter (center100, 2);
    setupCenter (center200, 3);

    auto setupToggle = [this] (juce::TextButton& b, const char* id,
                               std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att)
    {
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonColourId, ColoursTB::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursTB::accent2.darker (0.25f));
        b.setColour (juce::TextButton::textColourOffId, ColoursTB::text);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (b);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, id, b);
    };
    setupToggle (flatButton, "flat", flatAttachment);
    setupToggle (snapButton, "snap", snapAttachment);
    setupToggle (monoButton, "monoBass", monoAttachment);

    auto setupPreset = [this] (juce::TextButton& b, float amp, float freq, int center)
    {
        b.setColour (juce::TextButton::buttonColourId, ColoursTB::panel);
        b.setColour (juce::TextButton::textColourOffId, ColoursTB::text);
        b.onClick = [this, amp, freq, center] { applyPreset (amp, freq, center); };
        addAndMakeVisible (b);
    };
    // Réglages rapportés par les ingénieurs : on vit à Amplitude 2-3,
    // centre 40, kick sous la 808.
    setupPreset (presetKick,  3.0f, 8.0f, 1);
    setupPreset (preset808,   3.0f, 7.0f, 1);
    setupPreset (presetVoice, 4.0f, 5.0f, 2);
    setupPreset (presetBass,  4.0f, 6.0f, 2);

    startTimerHz (20);
}

VozAudioProcessorEditor::~VozAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void VozAudioProcessorEditor::initKnob (Knob& knob, const char* paramID,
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

void VozAudioProcessorEditor::setFloatParam (const char* id, float value)
{
    if (auto* param = dynamic_cast<juce::AudioParameterFloat*> (
            processor.apvts.getParameter (id)))
        *param = value;
}

void VozAudioProcessorEditor::applyPreset (float amp, float freq, int center)
{
    setFloatParam ("amplitude", amp);
    setFloatParam ("frequency", freq);
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (
            processor.apvts.getParameter ("center")))
        *param = center;
}

void VozAudioProcessorEditor::timerCallback()
{
    const double hz = processor.displayHz.load();
    const double amp = processor.apvts.getRawParameterValue ("amplitude")->load();
    const bool flat = processor.apvts.getRawParameterValue ("flat")->load() > 0.5f;
    const int center = static_cast<int> (
        processor.apvts.getRawParameterValue ("center")->load());

    center40.setToggleState (center == 0, juce::dontSendNotification);
    center42.setToggleState (center == 1, juce::dontSendNotification);
    center100.setToggleState (center == 2, juce::dontSendNotification);
    center200.setToggleState (center == 3, juce::dontSendNotification);

    curve.setState (hz, voz::amplitudeToDb (amp), flat);

    static const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F",
                                       "F#", "G", "G#", "A", "A#", "B" };
    const int midi = juce::roundToInt (69.0 + 12.0 * std::log2 (hz / 440.0));
    const juce::String note = juce::String (noteNames[((midi % 12) + 12) % 12])
                            + juce::String (midi / 12 - 1);
    hzReadout.setText (juce::String (hz, 1) + " Hz   " + note
                           + "   +" + juce::String (voz::amplitudeToDb (amp), 1) + " dB",
                       juce::dontSendNotification);
}

void VozAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient background (ColoursTB::backgroundTop, 0.0f, 0.0f,
                                     ColoursTB::backgroundBottom, 0.0f,
                                     static_cast<float> (getHeight()), false);
    g.setGradientFill (background);
    g.fillAll();

    auto drawPanel = [&g] (juce::Rectangle<int> area)
    {
        if (area.isEmpty()) return;
        auto bounds = area.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (bounds.translated (0.0f, 3.0f), 14.0f);
        g.setColour (ColoursTB::panel.withAlpha (0.72f));
        g.fillRoundedRectangle (bounds, 14.0f);
        g.setColour (ColoursTB::panelEdge);
        g.drawRoundedRectangle (bounds, 14.0f, 1.0f);
    };
    drawPanel (curvePanel);
    drawPanel (knobPanel);
    drawPanel (presetPanel);

    g.setColour (ColoursTB::accent);
    g.fillRoundedRectangle (24.0f, 22.0f, 5.0f, 44.0f, 2.5f);
    g.setColour (ColoursTB::text);
    g.setFont (juce::FontOptions (32.0f, juce::Font::bold));
    g.drawText ("VOZ", 40, 14, 200, 40, juce::Justification::centredLeft);
    g.setColour (ColoursTB::muted);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Résonance de basse — HSL Ultimate",
                40, 52, 420, 22, juce::Justification::centredLeft);
    g.setColour (ColoursTB::muted.withAlpha (0.7f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("v1.0", getWidth() - 64, 20, 44, 18,
                juce::Justification::centredRight);
}

void VozAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (18);
    area.removeFromTop (62);

    curvePanel = area.removeFromTop (168);
    auto curveArea = curvePanel.reduced (10, 8);
    hzReadout.setBounds (curveArea.removeFromTop (34));
    curve.setBounds (curveArea);

    area.removeFromTop (12);
    knobPanel = area.removeFromTop (150);
    auto knobArea = knobPanel.reduced (10, 8);
    Knob* knobs[] = { &amplitudeKnob, &frequencyKnob, &mixKnob, &outputKnob };
    const int knobW = knobArea.getWidth() / 6;
    for (auto* knob : knobs)
    {
        auto cell = knobArea.removeFromLeft (knobW);
        knob->label.setBounds (cell.removeFromTop (20));
        knob->slider.setBounds (cell);
    }
    auto right = knobArea;
    centerLabel.setBounds (right.removeFromTop (20));
    auto centerRow = right.removeFromTop (40);
    const int cw = centerRow.getWidth() / 4;
    center40.setBounds  (centerRow.removeFromLeft (cw).reduced (3));
    center42.setBounds  (centerRow.removeFromLeft (cw).reduced (3));
    center100.setBounds (centerRow.removeFromLeft (cw).reduced (3));
    center200.setBounds (centerRow.reduced (3));
    auto toggleRow = right.removeFromTop (44);
    const int tw = toggleRow.getWidth() / 3;
    flatButton.setBounds (toggleRow.removeFromLeft (tw).reduced (3));
    snapButton.setBounds (toggleRow.removeFromLeft (tw).reduced (3));
    monoButton.setBounds (toggleRow.reduced (3));

    area.removeFromTop (12);
    presetPanel = area.removeFromTop (46);
    auto presetRow = presetPanel.reduced (8, 7);
    const int presetW = presetRow.getWidth() / 4;
    presetKick.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 0));
    preset808.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetBass.setBounds  (presetRow.reduced (3, 0));
}
