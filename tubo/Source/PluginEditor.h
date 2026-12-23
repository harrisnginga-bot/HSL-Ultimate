#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HSLKit.h"

// TUBO editor: Manley violet faceplate, cream VU meter, stepped gain
// selector, toggle switches -- rebuilt with the shared HSL 3D kit.

class TuboAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit TuboAudioProcessorEditor (TuboAudioProcessor&);
    ~TuboAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    void initKnob (Knob&, const char*, const juce::String&, const juce::String&);
    void applyPreset (int gain, float input, float warmth);

    TuboAudioProcessor& processor;
    hsl::LookAndFeel lookAndFeel;
    hsl::VUMeter vuMeter;
    Knob inputKnob, warmthKnob, xfmrKnob, mixKnob, outputKnob;
    juce::TextButton gainButtons[5];
    juce::TextButton lowCutButtons[3];
    juce::TextButton padButton { "PAD -20" };
    juce::TextButton presetVoice { "Voix chaude" }, presetClean { "Clean 40" },
                     presetDrive { "Drive 60" }, presetBass { "Basse" };
    juce::Label rateReadout;
    juce::Rectangle<int> switchPanel, knobPanel, presetPanel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuboAudioProcessorEditor)
};
