#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "HSLKit.h"

// Tape Brake editor: the exception of the bundle -- no hardware original.
// Modern, intuitive dark interface (explicit request), finished with the
// shared HSL 3D kit: realistic vinyl with light play, big STOP button,
// cylindrical knobs with a turquoise-to-orange value arc.

// Animated vinyl disc: spins at the engine's real rate, slows down while
// braking and freezes at a stop.
class VinylDisc final : public juce::Component
{
public:
    void setAngle (double newAngle) { angle = newAngle; repaint(); }
    void setStopped (bool s) { stopped = s; }
    void setRate (double r) { rate = r; }
    void paint (juce::Graphics& g) override;

private:
    double angle = 0.0;
    double rate = 1.0;
    bool stopped = false;
};

class TapeBrakeAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                            private juce::Timer
{
public:
    explicit TapeBrakeAudioProcessorEditor (TapeBrakeAudioProcessor&);
    ~TapeBrakeAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyPreset (float stopTime, float startTime, float curve, float darken);
    void setFloatParam (const char* id, float value);

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void initKnob (Knob& knob, const char* paramID, const juce::String& name,
                   const juce::String& suffix);

    TapeBrakeAudioProcessor& processor;
    hsl::LookAndFeel lookAndFeel;

    VinylDisc disc;
    juce::TextButton stopButton { "STOP" };
    juce::TextButton resyncButton { "Resync" };
    juce::ComboBox resyncBox;
    juce::Label resyncLabel;
    juce::Label speedReadout;
    juce::Label statusLabel;

    Knob stopTimeKnob, startTimeKnob, curveKnob, speedKnob,
         darkenKnob, mixKnob, outputKnob;

    juce::TextButton presetVinyl  { "Vari-Fi" };
    juce::TextButton presetTape   { "Tape long" };
    juce::TextButton presetScratch{ "Scratch" };
    juce::TextButton presetPower  { "Power down" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> stopAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> resyncAttachment;

    // Panel zones drawn in paint(), computed in resized().
    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> discPanelBounds;
    juce::Rectangle<int> controlPanelBounds;
    juce::Rectangle<int> presetPanelBounds;
    juce::Rectangle<int> knobPanelBounds;

    double discAngle = 0.0;
    double lastTimerMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeBrakeAudioProcessorEditor)
};
