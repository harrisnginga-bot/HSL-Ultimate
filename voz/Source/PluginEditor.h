#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class VozLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    VozLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
};

class ResponseCurve final : public juce::Component
{
public:
    void setState (double hz, double peakDb, bool flat)
    {
        if (hz != hz_ || peakDb != peakDb_ || flat != flat_)
        {
            hz_ = hz; peakDb_ = peakDb; flat_ = flat; repaint();
        }
    }
    void paint (juce::Graphics&) override;
private:
    double hz_ = 40.0, peakDb_ = 0.0;
    bool flat_ = false;
};

class VozAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit VozAudioProcessorEditor (VozAudioProcessor&);
    ~VozAudioProcessorEditor() override;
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
    void setFloatParam (const char*, float);
    void applyPreset (float amp, float freq, int center);

    VozAudioProcessor& processor;
    VozLookAndFeel lookAndFeel;
    ResponseCurve curve;
    juce::Label hzReadout;
    Knob amplitudeKnob, frequencyKnob, mixKnob, outputKnob;
    juce::TextButton center40 { "40" }, center42 { "42" },
                     center100 { "100" }, center200 { "200" };
    juce::TextButton flatButton { "FLAT" }, snapButton { "Snap note" },
                     monoButton { "Mono bass" };
    juce::TextButton presetKick { "Kick" }, preset808 { "808" },
                     presetVoice { "Voix" }, presetBass { "Basse" };
    juce::Label centerLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        flatAttachment, snapAttachment, monoAttachment;
    juce::Rectangle<int> curvePanel, knobPanel, presetPanel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VozAudioProcessorEditor)
};
