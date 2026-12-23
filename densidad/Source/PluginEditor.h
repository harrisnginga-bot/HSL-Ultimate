#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HSLKit.h"

// DENSIDAD editor: Sonnox Oxford Inflator layout (vertical faders,
// Clip 0dBr / Band Split sections, transfer curve) rebuilt with the
// shared HSL 3D kit: brushed steel face, realistic fader caps, glass
// meter wells. The HSL Symmetry control is integrated as a full fader.

class TransferCurve final : public juce::Component
{
public:
    void setState (double curve, double symmetry)
    {
        if (curve != curve_ || symmetry != symmetry_)
        { curve_ = curve; symmetry_ = symmetry; repaint(); }
    }
    void paint (juce::Graphics&) override;
private:
    double curve_ = 0.0, symmetry_ = 0.0;
};

class DensidadAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit DensidadAudioProcessorEditor (DensidadAudioProcessor&);
    ~DensidadAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    struct Fader
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    void initFader (Fader&, const char*, const juce::String&, const juce::String&);
    void applyPreset (float input, float effect, float curve, bool bandSplit);

    DensidadAudioProcessor& processor;
    hsl::LookAndFeel lookAndFeel;
    TransferCurve curveDisplay;
    Fader inputFader, effectFader, curveFader, symmetryFader, outputFader;
    juce::TextButton clipButton { "Clip 0dBr" }, bandButton { "Band Split" };
    juce::TextButton presetVoice { "Voix" }, presetBus { "Mix bus" },
                     presetDrums { "Drums" }, presetMaster { "Master" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        clipAttachment, bandAttachment;
    juce::Rectangle<int> curvePanel, faderPanel, presetPanel;
    juce::Rectangle<int> inMeter, outMeter;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DensidadAudioProcessorEditor)
};
