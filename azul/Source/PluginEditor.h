#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AzulAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit AzulAudioProcessorEditor (AzulAudioProcessor&);
    ~AzulAudioProcessorEditor() override = default;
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
    void applyPreset (float threshold, float ratio, int mode,
                      float attack, float release, float gain);

    AzulAudioProcessor& processor;
    Knob thresholdKnob, ratioKnob, attackKnob, releaseKnob, gainKnob,
         scKnob, mixKnob;
    juce::TextButton modeButtons[3];
    juce::TextButton presetVoice { "Voix lead" }, presetRap { "Voix rap" },
                     presetBass { "Basse" }, presetGlue { "Mix glue" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AzulAudioProcessorEditor)
};
