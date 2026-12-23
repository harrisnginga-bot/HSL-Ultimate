#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HSLKit.h"

// AZUL editor: Tube-Tech CL 1B tribute -- characteristic blue face,
// cream GR meter on the right, black knobs, Fixed / Manual / Fix-Man
// selector; rebuilt with the shared HSL 3D kit.

class AzulAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit AzulAudioProcessorEditor (AzulAudioProcessor&);
    ~AzulAudioProcessorEditor() override;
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
    void applyPreset (float threshold, float ratio, int mode,
                      float attack, float release, float gain);

    AzulAudioProcessor& processor;
    hsl::LookAndFeel lookAndFeel;
    hsl::VUMeter vuMeter;
    Knob thresholdKnob, ratioKnob, attackKnob, releaseKnob, gainKnob,
         scKnob, mixKnob;
    juce::TextButton modeButtons[3];
    juce::TextButton presetVoice { "Voix (manuel)" }, presetRap { "Voix rap" },
                     presetBass { "Basse" }, presetGlue { "Mix glue" };
    juce::Rectangle<int> modePanel, knobPanel, presetPanel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AzulAudioProcessorEditor)
};
