#include <complex>
#include "PluginEditor.h"

// VOZ -- face noire et orange esprit rack 500, fidele au Voice Of God :
// gros bouton Amplitude, selecteur de centre, switch Flat. Rendu 3D HSL.

namespace
{
    const juce::Colour faceTop    { 0xff2a2a2e };
    const juce::Colour faceBottom { 0xff121214 };
    const juce::Colour panelIn    { 0xff1b1b1e };
    const juce::Colour well       { 0xff0a0a0c };
    const juce::Colour ink        { 0xfff5f1e8 };
    const juce::Colour muted      { 0xffa89c8d };
    const juce::Colour orange     { 0xffff6a1a };
    const juce::Colour amber      { 0xffffb347 };

    hsl::Palette vozPalette()
    {
        hsl::Palette p;
        p.panelTop = faceTop;  p.panelBottom = faceBottom;
        p.well = well;
        p.text = ink;          p.muted = muted;
        p.accent = orange;     p.accent2 = amber;
        p.knobTop = juce::Colour (0xff414147);
        p.knobBottom = juce::Colour (0xff0e0e10);
        p.knobEdge = juce::Colour (0xff5a5a62);
        p.pointer = orange;
        p.capTop = juce::Colour (0xff414147);
        p.capBottom = juce::Colour (0xff17171a);
        return p;
    }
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

    g.setFont (juce::FontOptions (10.0f));
    for (double f : { 20.0, 40.0, 60.0, 100.0, 200.0, 400.0 })
    {
        g.setColour (juce::Colour (0xff3a3a40).withAlpha (0.7f));
        g.drawVerticalLine (juce::roundToInt (xFor (f)), bounds.getY(), bounds.getBottom());
        g.setColour (muted);
        g.drawText (juce::String (juce::roundToInt (f)),
                    juce::Rectangle<float> (xFor (f) - 14.0f, bounds.getBottom() - 14.0f, 28.0f, 12.0f),
                    juce::Justification::centred);
    }
    for (double db : { -24.0, -12.0, 0.0, 12.0 })
    {
        g.setColour (db == 0.0 ? muted.withAlpha (0.7f)
                               : juce::Colour (0xff3a3a40).withAlpha (0.7f));
        g.drawHorizontalLine (juce::roundToInt (yFor (db)), bounds.getX(), bounds.getRight());
        g.setColour (muted);
        g.drawText ((db > 0 ? "+" : "") + juce::String (juce::roundToInt (db)),
                    juce::Rectangle<float> (bounds.getX() + 2.0f, yFor (db) - 6.0f, 30.0f, 12.0f),
                    juce::Justification::centredLeft);
    }

    // Same model as the engine: two cascaded RBJ high-pass biquads at 48 kHz.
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
    g.setColour (orange.withAlpha (0.15f));
    g.fillPath (fill);
    g.setColour (orange.withAlpha (0.25f));
    g.strokePath (path, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
    g.setColour (orange);
    g.strokePath (path, juce::PathStrokeType (2.4f));

    g.setColour (amber);
    g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f)
                       .withCentre ({ xFor (hz_), yFor (std::min (peakDb_, dbMax)) }));
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.fillEllipse (juce::Rectangle<float> (3.5f, 3.5f)
                       .withCentre ({ xFor (hz_) - 1.5f, yFor (std::min (peakDb_, dbMax)) - 1.5f }));
}

// ------------------------------------------------------------------- Editor
VozAudioProcessorEditor::VozAudioProcessorEditor (VozAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lookAndFeel (vozPalette())
{
    setLookAndFeel (&lookAndFeel);
    setSize (700, 470);
    setResizable (true, true);
    setResizeLimits (620, 420, 1000, 660);

    addAndMakeVisible (curve);

    hzReadout.setColour (juce::Label::textColourId, amber);
    hzReadout.setJustificationType (juce::Justification::centred);
    hzReadout.setFont (juce::FontOptions (25.0f, juce::Font::bold));
    addAndMakeVisible (hzReadout);

    initKnob (amplitudeKnob, "amplitude", "AMPLITUDE", "");
    initKnob (frequencyKnob, "frequency", "FREQUENCY", "");
    initKnob (mixKnob,       "mix",       "MIX",       " %");
    initKnob (outputKnob,    "output",    "OUTPUT",    " dB");

    centerLabel.setText ("CENTRE", juce::dontSendNotification);
    centerLabel.setColour (juce::Label::textColourId, muted);
    centerLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    centerLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (centerLabel);

    auto setupCenter = [this] (juce::TextButton& b, int index)
    {
        b.setClickingTogglesState (true);
        b.setRadioGroupId (77);
        b.setColour (juce::TextButton::buttonColourId, panelIn);
        b.setColour (juce::TextButton::buttonOnColourId, orange.darker (0.15f));
        b.setColour (juce::TextButton::textColourOffId, ink);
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
        b.setColour (juce::TextButton::buttonColourId, panelIn);
        b.setColour (juce::TextButton::buttonOnColourId, orange.darker (0.35f));
        b.setColour (juce::TextButton::textColourOffId, ink);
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
        b.setColour (juce::TextButton::buttonColourId, panelIn);
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.onClick = [this, amp, freq, center] { applyPreset (amp, freq, center); };
        addAndMakeVisible (b);
    };
    // Settings reported by engineers: live at Amplitude 2-3, centre 40,
    // kick tucked under the 808.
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
    hsl::paintBrushedMetal (g, getLocalBounds().toFloat(), juce::Colour (0xff232326), 0.0f);
    hsl::drawPanelScrews (g, getLocalBounds().toFloat().reduced (2.0f), 14.0f);

    auto drawPanel = [&g] (juce::Rectangle<int> area, juce::Colour top, juce::Colour bottom)
    {
        if (! area.isEmpty())
            hsl::paintPanel (g, area.toFloat(), top, bottom, 12.0f);
    };
    drawPanel (curvePanel, panelIn.brighter (0.05f), panelIn.darker (0.1f));
    drawPanel (knobPanel, panelIn.brighter (0.05f), panelIn.darker (0.1f));
    drawPanel (presetPanel, panelIn.brighter (0.05f), panelIn.darker (0.1f));
    if (! curvePanel.isEmpty())
        hsl::paintWell (g, curvePanel.reduced (10, 8).withTop (curvePanel.getY() + 44).toFloat(),
                        well, 9.0f);

    // orange rack stripe + titles, engraved
    g.setColour (orange);
    g.fillRoundedRectangle (26.0f, 20.0f, 5.0f, 42.0f, 2.5f);
    hsl::drawEngravedText (g, "VOG", { 42, 12, 220, 40 },
                           juce::FontOptions (32.0f, juce::Font::bold), ink,
                           juce::Justification::centredLeft);
    hsl::drawEngravedText (g, "Voice Of God \xe2\x80\x94 HSL Ultimate",
                           { 42, 50, 460, 22 }, juce::FontOptions (13.5f), muted,
                           juce::Justification::centredLeft);
    g.setColour (muted.withAlpha (0.75f));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("v1.0", getWidth() - 66, 18, 44, 18, juce::Justification::centredRight);
}

void VozAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (18);
    area.removeFromTop (64);

    curvePanel = area.removeFromTop (172);
    auto curveArea = curvePanel.reduced (10, 8);
    hzReadout.setBounds (curveArea.removeFromTop (34));
    curve.setBounds (curveArea.reduced (2, 0));

    area.removeFromTop (12);
    knobPanel = area.removeFromTop (158);
    auto knobArea = knobPanel.reduced (12, 10);
    // Big Amplitude knob on the left, like the hardware.
    {
        auto cell = knobArea.removeFromLeft (158);
        amplitudeKnob.label.setBounds (cell.removeFromTop (20));
        amplitudeKnob.slider.setBounds (cell.reduced (6, 0));
    }
    Knob* rest[] = { &frequencyKnob, &mixKnob, &outputKnob };
    const int cellW = 108;
    for (auto* knob : rest)
    {
        auto cell = knobArea.removeFromLeft (cellW);
        knob->label.setBounds (cell.removeFromTop (20));
        knob->slider.setBounds (cell.reduced (4, 6));
    }
    auto right = knobArea;
    centerLabel.setBounds (right.removeFromTop (20));
    auto centerRow = right.removeFromTop (42);
    const int cw = centerRow.getWidth() / 4;
    center40.setBounds  (centerRow.removeFromLeft (cw).reduced (3));
    center42.setBounds  (centerRow.removeFromLeft (cw).reduced (3));
    center100.setBounds (centerRow.removeFromLeft (cw).reduced (3));
    center200.setBounds (centerRow.reduced (3));
    right.removeFromTop (8);
    auto toggleRow = right.removeFromTop (44);
    const int tw = toggleRow.getWidth() / 3;
    flatButton.setBounds (toggleRow.removeFromLeft (tw).reduced (3));
    snapButton.setBounds (toggleRow.removeFromLeft (tw).reduced (3));
    monoButton.setBounds (toggleRow.reduced (3));

    area.removeFromTop (12);
    presetPanel = area.removeFromTop (48);
    auto presetRow = presetPanel.reduced (10, 8);
    const int presetW = presetRow.getWidth() / 4;
    presetKick.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 0));
    preset808.setBounds   (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetVoice.setBounds (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetBass.setBounds  (presetRow.reduced (3, 0));
}
