#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ElJefeAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit ElJefeAudioProcessorEditor (ElJefeAudioProcessor&);
    ~ElJefeAudioProcessorEditor() override = default;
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
    void applyPreset (float input, float threshold, int attack, int release,
                      float scFilter, float makeup);

    ElJefeAudioProcessor& processor;
    Knob inputKnob, thresholdKnob, scKnob, makeupKnob, bumpKnob, mixKnob;
    juce::TextButton attackButtons[5], releaseButtons[5];
    juce::TextButton dualButton { "DUAL" };
    juce::TextButton presetVoice { "Voix slam" }, presetBus { "Mix bus" },
                     presetDrums { "Bus drums" }, presetFinal { "Touche finale" };
    juce::Label timeReadout;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ElJefeAudioProcessorEditor)
};
