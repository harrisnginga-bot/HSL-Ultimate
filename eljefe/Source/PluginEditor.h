#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HSLKit.h"

// EL JEFE editor: black and gold 1950s broadcast vari-mu face (RCA BA-6B
// spirit) -- big cream GR meter, bakelite knobs, stepped attack/release
// selectors, rebuilt with the shared HSL 3D kit.

class ElJefeAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit ElJefeAudioProcessorEditor (ElJefeAudioProcessor&);
    ~ElJefeAudioProcessorEditor() override;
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
    void applyPreset (float input, float threshold, int attack, int release,
                      float scFilter, float makeup);

    ElJefeAudioProcessor& processor;
    hsl::LookAndFeel lookAndFeel;
    hsl::VUMeter vuMeter;
    Knob inputKnob, thresholdKnob, scKnob, makeupKnob, bumpKnob, mixKnob;
    juce::TextButton attackButtons[5], releaseButtons[5];
    juce::TextButton dualButton { "DUAL" };
    juce::TextButton presetVoice { "Voix slam" }, presetBus { "Mix bus" },
                     presetDrums { "Bus drums" }, presetFinal { "Touche finale" };
    juce::Label timeReadout;
    juce::Rectangle<int> stepsPanel, knobPanel, presetPanel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ElJefeAudioProcessorEditor)
};
