#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResorteAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit ResorteAudioProcessorEditor (ResorteAudioProcessor&);
    ~ResorteAudioProcessorEditor() override = default;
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
    void applyPreset (int tank, float decay, float predelay, float mix);

    ResorteAudioProcessor& processor;
    Knob decayKnob, predelayKnob, bassKnob, trebleKnob, driveKnob,
         boingKnob, mixKnob;
    juce::TextButton tankButtons[3];
    juce::TextButton freezeButton { "FREEZE" }, lowCutButton { "Low Cut" };
    juce::TextButton presetVoice { "Voix" }, presetThrow { "Adlib throw" },
                     presetSnare { "Snare" }, presetDub { "Dub" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResorteAudioProcessorEditor)
};
