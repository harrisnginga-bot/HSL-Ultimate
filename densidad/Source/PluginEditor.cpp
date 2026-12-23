#include "PluginEditor.h"

// DENSIDAD -- disposition Sonnox Oxford Inflator (faders verticaux,
// Clip 0dBr, Band Split, courbe de transfert), metal brosse clair,
// capuchons 3D, vu-metres sous verre. Symmetry (ajout HSL) en fader plein.

namespace
{
    const juce::Colour steel      { 0xffb9c7d4 };  // brushed face
    const juce::Colour steelPanel { 0xffa7b8c7 };
    const juce::Colour inkDark    { 0xff1d2836 };
    const juce::Colour inkMuted   { 0xff54687c };
    const juce::Colour sonnoxBlue { 0xff1f6fc4 };
    const juce::Colour teal       { 0xff17b3a6 };
    const juce::Colour navyWell   { 0xff101c2a };
    const juce::Colour creamText  { 0xffe9eef4 };

    hsl::Palette densidadPalette()
    {
        hsl::Palette p;
        p.panelTop = steel.brighter (0.05f); p.panelBottom = steel.darker (0.08f);
        p.well = juce::Colour (0xffe7edf3);
        p.text = inkDark;      p.muted = inkMuted;
        p.accent = sonnoxBlue; p.accent2 = teal;
        p.knobTop = juce::Colour (0xffe8edf2);
        p.knobBottom = juce::Colour (0xff9fb0c0);
        p.knobEdge = juce::Colour (0xff6d8093);
        p.pointer = inkDark;
        p.capTop = juce::Colour (0xfff2f5f8);
        p.capBottom = juce::Colour (0xffaebccb);
        return p;
    }
}

void TransferCurve::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (8.0f);
    g.setColour (creamText.withAlpha (0.35f));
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
    g.setColour (teal.withAlpha (0.25f));
    g.strokePath (path, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
    g.setColour (teal.brighter (0.2f));
    g.strokePath (path, juce::PathStrokeType (2.4f));
    g.setColour (creamText.withAlpha (0.8f));
    g.setFont (juce::FontOptions (10.0f));
    g.drawText ("0 dB", bounds.getRight() - 34.0f, bounds.getY() + 2.0f, 32.0f, 12.0f,
                juce::Justification::centredRight);
}

DensidadAudioProcessorEditor::DensidadAudioProcessorEditor (DensidadAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lookAndFeel (densidadPalette())
{
    setLookAndFeel (&lookAndFeel);
    setSize (700, 470);
    setResizable (true, true);
    setResizeLimits (620, 420, 1000, 660);
    addAndMakeVisible (curveDisplay);
    initFader (inputFader,    "input",    "INPUT",    " dB");
    initFader (effectFader,   "effect",   "EFFECT",   " %");
    initFader (curveFader,    "curve",    "CURVE",    "");
    initFader (symmetryFader, "symmetry", "SYMMETRY", " %");
    initFader (outputFader,   "output",   "OUTPUT",   " dB");

    auto setupToggle = [this] (juce::TextButton& b, const char* id,
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att)
    {
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonColourId, steelPanel);
        b.setColour (juce::TextButton::buttonOnColourId, sonnoxBlue.darker (0.1f));
        b.setColour (juce::TextButton::textColourOffId, inkDark);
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
        b.setColour (juce::TextButton::buttonColourId, steelPanel);
        b.setColour (juce::TextButton::textColourOffId, inkDark);
        b.onClick = [this, in, eff, curve, band] { applyPreset (in, eff, curve, band); };
        addAndMakeVisible (b);
    };
    // Procedure du guide Sonnox : Effect a 100 % (reference de la
    // protection anti-surcharge), Clip 0dBr actif, Curve a l'oreille.
    setupPreset (presetVoice,  2.0f, 100.0f, 10.0f, false);
    setupPreset (presetBus,    0.0f, 30.0f, 10.0f, false);
    setupPreset (presetDrums,  2.0f, 60.0f, -20.0f, false);
    setupPreset (presetMaster, 0.0f, 100.0f, 0.0f, true);
    startTimerHz (15);
}

DensidadAudioProcessorEditor::~DensidadAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void DensidadAudioProcessorEditor::timerCallback()
{
    curveDisplay.setState (processor.apvts.getRawParameterValue ("curve")->load(),
                           processor.apvts.getRawParameterValue ("symmetry")->load());
    repaint (inMeter);
    repaint (outMeter);
}

void DensidadAudioProcessorEditor::initFader (Fader& fader, const char* paramID,
                                              const juce::String& name,
                                              const juce::String& suffix)
{
    fader.slider.setSliderStyle (juce::Slider::LinearVertical);
    fader.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 19);
    fader.slider.setTextValueSuffix (suffix);
    addAndMakeVisible (fader.slider);
    fader.label.setText (name, juce::dontSendNotification);
    fader.label.setColour (juce::Label::textColourId, inkDark);
    fader.label.setJustificationType (juce::Justification::centred);
    fader.label.setFont (juce::FontOptions (12.5f, juce::Font::bold));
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
    hsl::paintBrushedMetal (g, getLocalBounds().toFloat(), steel, 0.0f);
    hsl::drawPanelScrews (g, getLocalBounds().toFloat().reduced (2.0f), 14.0f);
    hsl::paintPanel (g, curvePanel.toFloat(), steelPanel.brighter (0.04f),
                     steelPanel.darker (0.06f), 12.0f);
    hsl::paintPanel (g, faderPanel.toFloat(), steelPanel.brighter (0.04f),
                     steelPanel.darker (0.06f), 12.0f);
    hsl::paintPanel (g, presetPanel.toFloat(), steelPanel.brighter (0.04f),
                     steelPanel.darker (0.06f), 12.0f);
    hsl::paintWell (g, curvePanel.reduced (10, 10).toFloat(), navyWell, 9.0f);
    hsl::drawGlassSheen (g, curvePanel.reduced (10, 10).toFloat(), 9.0f, 0.07f);

    g.setColour (sonnoxBlue);
    g.fillRoundedRectangle (26.0f, 20.0f, 5.0f, 42.0f, 2.5f);
    hsl::drawEngravedText (g, "INFLADOR", { 42, 12, 320, 40 },
                           juce::FontOptions (31.0f, juce::Font::bold), inkDark,
                           juce::Justification::centredLeft);
    hsl::drawEngravedText (g, "Densit\xc3\xa9 sans compression \xe2\x80\x94 HSL Ultimate",
                           { 42, 50, 460, 22 }, juce::FontOptions (13.5f), inkMuted,
                           juce::Justification::centredLeft);

    // IN / OUT bar meters in glass wells (header, right side)
    auto meter = [&g] (juce::Rectangle<int> area, float level, const char* name)
    {
        hsl::paintWell (g, area.toFloat(), navyWell, 6.0f);
        const float db = juce::Decibels::gainToDecibels (level, -60.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
        auto inner = area.reduced (4).toFloat();
        auto fill = inner.withWidth (inner.getWidth() * frac);
        juce::ColourGradient fg (teal, fill.getX(), fill.getY(),
                                 db > -0.3f ? juce::Colour (0xffe0483a)
                                            : sonnoxBlue.brighter (0.1f),
                                 fill.getRight(), fill.getY(), false);
        g.setGradientFill (fg);
        if (frac > 0.01f)
            g.fillRoundedRectangle (fill, 3.0f);
        hsl::drawGlassSheen (g, area.toFloat(), 6.0f, 0.10f);
        g.setColour (creamText);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (name, area, juce::Justification::centred);
    };
    meter (inMeter, processor.inputLevel.load(), "IN");
    meter (outMeter, processor.outputLevel.load(), "OUT");
}

void DensidadAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (18);
    auto header = area.removeFromTop (64);
    outMeter = header.removeFromRight (118).withHeight (22).withY (header.getY() + 8);
    header.removeFromRight (10);
    inMeter = header.removeFromRight (118).withHeight (22).withY (header.getY() + 8);

    presetPanel = area.removeFromBottom (48);
    area.removeFromBottom (12);

    curvePanel = area.removeFromLeft (238);
    area.removeFromLeft (12);
    faderPanel = area;

    auto curveArea = curvePanel.reduced (10, 10);
    curveDisplay.setBounds (curveArea.removeFromTop (curveArea.getHeight() - 52));
    auto toggleRow = curveArea;
    clipButton.setBounds (toggleRow.removeFromLeft (toggleRow.getWidth() / 2).reduced (3, 4));
    bandButton.setBounds (toggleRow.reduced (3, 4));

    auto presetRow = presetPanel.reduced (10, 8);
    const int presetW = presetRow.getWidth() / 4;
    presetVoice.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetBus.setBounds    (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetDrums.setBounds  (presetRow.removeFromLeft (presetW).reduced (3, 0));
    presetMaster.setBounds (presetRow.reduced (3, 0));

    auto faderArea = faderPanel.reduced (8, 10);
    Fader* faders[] = { &inputFader, &effectFader, &curveFader,
                        &symmetryFader, &outputFader };
    const int faderW = faderArea.getWidth() / 5;
    for (auto* fader : faders)
    {
        auto cell = faderArea.removeFromLeft (faderW);
        fader->label.setBounds (cell.removeFromTop (20));
        cell.removeFromTop (2);
        fader->slider.setBounds (cell.reduced (2, 0));
    }
}
