#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class BrigadaAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit BrigadaAudioProcessorEditor (BrigadaAudioProcessor&);
    ~BrigadaAudioProcessorEditor() override = default;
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
    void applyPreset (int mode, float knob, float mix, float width);

    BrigadaAudioProcessor& processor;
    Knob levelKnob, mainKnob, mixKnob, widthKnob, toneKnob, outputKnob;
    juce::TextButton chorusButton { "CHORUS" }, vibratoButton { "VIBRATO" };
    juce::TextButton presetVoice { "Adlibs" }, presetFunk { "Funk" },
                     presetRhodes { "Rhodes" }, presetWide { "Wide" };
    juce::Label rateReadout;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrigadaAudioProcessorEditor)
};
