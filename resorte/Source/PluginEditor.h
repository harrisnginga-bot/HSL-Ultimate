#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HSLKit.h"

// RESORTE editor: AKG BX 20 tribute -- wooden cabinet, dark metal top
// plate with screws, tank selector; rebuilt with the shared HSL 3D kit.

class ResorteAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit ResorteAudioProcessorEditor (ResorteAudioProcessor&);
    ~ResorteAudioProcessorEditor() override;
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
    void applyPreset (int tank, float decay, float predelay, float mix);

    ResorteAudioProcessor& processor;
    hsl::LookAndFeel lookAndFeel;
    Knob decayKnob, predelayKnob, bassKnob, trebleKnob, driveKnob,
         boingKnob, mixKnob;
    juce::TextButton tankButtons[3];
    juce::TextButton freezeButton { "FREEZE" }, lowCutButton { "Low Cut" };
    juce::TextButton presetVoice { "Voix" }, presetThrow { "Adlib throw" },
                     presetSnare { "Snare" }, presetDub { "Dub" };
    juce::Rectangle<int> platePanel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResorteAudioProcessorEditor)
};
