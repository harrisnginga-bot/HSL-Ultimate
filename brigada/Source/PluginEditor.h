#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HSLKit.h"

// BRIGADA editor: Boss CE-1 pedal tribute -- hammered blue-grey metal
// body, big top knobs, Chorus/Vibrato switches, red LED, HSL extras
// (Mix, Width, Wet Tone, Output) on a darker lower plate.

class BrigadaAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit BrigadaAudioProcessorEditor (BrigadaAudioProcessor&);
    ~BrigadaAudioProcessorEditor() override;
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
    void applyPreset (int mode, float knob, float mix, float width);

    BrigadaAudioProcessor& processor;
    hsl::LookAndFeel lookAndFeel;
    Knob levelKnob, mainKnob, mixKnob, widthKnob, toneKnob, outputKnob;
    juce::TextButton chorusButton { "CHORUS" }, vibratoButton { "VIBRATO" };
    juce::TextButton presetVoice { "Adlibs" }, presetFunk { "Funk" },
                     presetRhodes { "Rhodes" }, presetWide { "Wide" };
    juce::Label rateReadout;
    juce::Rectangle<int> lowerPlate, presetPanel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrigadaAudioProcessorEditor)
};
