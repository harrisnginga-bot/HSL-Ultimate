#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class TuboAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit TuboAudioProcessorEditor (TuboAudioProcessor&);
    ~TuboAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    void initKnob (Knob&, const char*, const juce::String&, const juce::String&);
    void applyPreset (int gain, float input, float warmth);

    TuboAudioProcessor& processor;
    Knob inputKnob, warmthKnob, xfmrKnob, mixKnob, outputKnob;
    juce::TextButton gainButtons[5];
    juce::TextButton lowCutButtons[3];
    juce::TextButton padButton { "PAD -20" };
    juce::TextButton presetVoice { "Voix chaude" }, presetClean { "Clean 40" },
                     presetDrive { "Drive 60" }, presetBass { "Basse" };
    juce::Label rateReadout;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuboAudioProcessorEditor)
};
