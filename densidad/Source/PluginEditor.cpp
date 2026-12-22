#include "PluginEditor.h"

namespace ColoursD
{
    const juce::Colour background { 0xff23272e };
    const juce::Colour panel      { 0xff2e333b };
    const juce::Colour panelEdge  { 0xff454c57 };
    const juce::Colour text       { 0xffe8ecf1 };
    const juce::Colour muted      { 0xff9aa4b2 };
    const juce::Colour accent     { 0xff4fc3d9 };
    const juce::Colour accent2    { 0xffff8c42 };
}

void TransferCurve::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (6.0f);
    g.setColour (ColoursD::panelEdge.withAlpha (0.7f));
    g.drawRect (bounds, 1.0f);
    g.drawLine (bounds.getX(), bounds.getBottom(), bounds.getRight(), bounds.getY(), 1.0f);
    densidad::Engine engine;
    engine.prepare (48000.0);
    engine.setParameters (curve_, symmetry_, true, false);
    juce::Path path;
    for (int i = 0; i <= 100; ++i)
    {
        const double x = i / 100.0;
        const double y = engine.shapeSigned (x);
        const float px = bounds.getX() + bounds.getWidth() * static_cast<float> (x);
        const float py = bounds.getBottom() - bounds.getHeight() * static_cast<float> (y);
        if (i == 0) path.startNewSubPath (px, py); else path.lineTo (px, py);
    }
    g.setColour (ColoursD::accent);
    g.strokePath (path, juce::PathStrokeType (2.4f));
    g.setColour (ColoursD::muted);
    g.setFont (juce::FontOptions (10.0f));
    g.drawText ("0 dB", bounds.getRight() - 34.0f, bounds.getY() + 2.0f, 32.0f, 12.0f,
                juce::Justification::centredRight);
}

DensidadAudioProcessorEditor::DensidadAudioProcessorEditor (DensidadAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (700, 470);
    setResizable (true, true);
    setResizeLimits (620, 420, 1000, 660);
    addAndMakeVisible (curveDisplay);
    initFader (inputFader,    "input",    "Input",    " dB");
    initFader (effectFader,   "effect",   "Effect",   " %");
    initFader (curveFader,    "curve",    "Curve",    "");
    initFader (symmetryFader, "symmetry", "Symmetry", " %");
    initFader (outputFader,   "output",   "Output",   " dB");

    auto setupToggle = [this] (juce::TextButton& b, const char* id,
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att)
    {
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonColourId, ColoursD::panel);
        b.setColour (juce::TextButton::buttonOnColourId, ColoursD::accent.darker (0.3f));
        b.setColour (juce::TextButton::textColourOffId, ColoursD::text);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (b);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, id, b);
    };
    setupToggle (clipButton, "clip", clipAttachment);
    setupToggle (bandButton, "bandSplit", bandAttachment);

    auto setupPreset = [this] (juce::TextButton& b, float in, float eff,
                               float curve, bool band)
    {
        b.setColour (juce::TextButton::buttonColourId, ColoursD::panel);
        b.setColour (juce::TextButton::textColourOffId, ColoursD::text);
        b.onClick = [this, in, eff, curve, band] { applyPreset (in, eff, curve, band); };
        addAndMakeVisible (b);
    };
    setupPreset (presetVoice,  2.0f, 40.0f, 10.0f, false);
    setupPreset (presetBus,    0.0f, 30.0f, 10.0f, false);
    setupPreset (presetDrums,  2.0f, 60.0f, -20.0f, false);
    setupPreset (presetMaster, 0.0f, 100.0f, 0.0f, true);
    startTimerHz (15);
}

void DensidadAudioProcessorEditor::initFader (Fader& fader, const char* paramID,
                                              const juce::String& name,
                                              const juce::String& suffix)
{
    fader.slider.setSliderStyle (juce::Slider::LinearVertical);
    fader.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    fader.slider.setTextValueSuffix (suffix);
    fader.slider.setColour (juce::Slider::trackColourId, ColoursD::accent);
    fader.slider.setColour (juce::Slider::thumbColourId, ColoursD::accent2);
    fader.slider.setColour (juce::Slider::textBoxTextColourId, ColoursD::text);
    addAndMakeVisible (fader.slider);
    fader.label.setText (name, juce::dontSendNotification);
    fader.label.setColour (juce::Label::textColourId, ColoursD::text);
    fader.label.setJustificationType (juce::Justification::centred);
    fader.label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (fader.label);
    fader.attachment = std::make_unique<
        juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, fader.slider);
}

void DensidadAudioProcessorEditor::applyPreset (float input, float effect,
                                                float curve, bool bandSplit)
{
    auto setFloat = [this] (const char* id, float v)
    {
        if (auto* param = dynamic_cast<juce::AudioParameterFloat*> (
                processor.apvts.getParameter (id)))
            *param = v;
    };
    setFloat ("input", input);
    setFloat ("effect", effect);
    setFloat ("curve", curve);
    if (auto* param = dynamic_cast<juce::AudioParameterBool*> (
            processor.apvts.getParameter ("bandSplit")))
        *param = bandSplit;
}

void DensidadAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (ColoursD::background);
    g.setColour (ColoursD::accent);
    g.fillRoundedRectangle (24.0f, 22.0f, 5.0f, 44.0f, 2.5f);
    g.setColour (ColoursD::text);
    g.setFont (juce::FontOptions (32.0f, juce::Font::bold));
    g.drawText ("DENSIDAD", 40, 14, 300, 40, juce::Justification::centredLeft);
    g.setColour (ColoursD::muted);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Densité sans compression — HSL Ultimate",
                40, 52, 460, 22, juce::Justification::centredLeft);

    // Vu-mètres entrée/sortie
    auto meter = [&g] (juce::Rectangle<int> area, float level, const char* name)
    {
        g.setColour (ColoursD::panel);
        g.fillRoundedRectangle (area.toFloat(), 6.0f);
        const float db = juce::Decibels::gainToDecibels (level, -60.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
        auto fill = area.reduced (4).withWidth (
            juce::roundToInt (area.reduced (4).getWidth() * frac));
        g.setColour (db > -0.3f ? juce::Colours::red : ColoursD::accent);
        g.fillRoundedRectangle (fill.toFloat(), 4.0f);
        g.setColour (ColoursD::muted);
        g.setFont (juce::FontOptions (10.0f));
        g.drawText (name, area, juce::Justification::centred);
    };
    meter ({ getWidth() - 270, 22, 110, 20 }, processor.inputLevel.load(), "IN");
    meter ({ getWidth() - 150, 22, 110, 20 }, processor.outputLevel.load(), "OUT");
}

void DensidadAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (18);
    area.removeFromTop (62);
    auto left = area.removeFromLeft (230);
    curveDisplay.setBounds (left.removeFromTop (210));
    clipButton.setBounds (left.removeFromTop (44).reduced (4));
    bandButton.setBounds (left.removeFromTop (44).reduced (4));
    area.removeFromLeft (10);
    auto presetRow = area.removeFromBottom (46);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 4));
    presetBus.setBounds    (presetRow.removeFromLeft (presetW).reduced (3, 4));
    presetDrums.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 4));
    presetMaster.setBounds (presetRow.reduced (3, 4));
    Fader* faders[] = { &inputFader, &effectFader, &curveFader,
                        &symmetryFader, &outputFader };
    const int faderW = area.getWidth() / 5;
    for (auto* fader : faders)
    {
        auto cell = area.removeFromLeft (faderW);
        fader->label.setBounds (cell.removeFromTop (22));
        fader->slider.setBounds (cell.reduced (8, 0));
    }
}
