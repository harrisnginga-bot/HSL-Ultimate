#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// Look maison : knobs rotatifs avec arc de valeur, boutons arrondis,
// typographie nette. Inspiré des plugins de transition type HalfTime /
// Kilohearts Tape Stop : un gros contrôle central, le reste en soutien.
class TapeBrakeLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    TapeBrakeLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getLabelFont (juce::Label& label) override;
    juce::Font getComboBoxFont (juce::ComboBox& box) override;
};

// Disque vinyle animé : il tourne à la vitesse réelle du moteur,
// ralentit pendant le freinage et se fige à l'arrêt.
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
    TapeBrakeLookAndFeel lookAndFeel;

    VinylDisc disc;
    juce::TextButton stopButton { "STOP" };
    juce::TextButton resyncButton { "Resync" };
    juce::ComboBox resyncBox;
    juce::Label resyncLabel;
    juce::Label speedReadout;
    juce::Label statusLabel;

    Knob stopTimeKnob, startTimeKnob, curveKnob, speedKnob,
         darkenKnob, mixKnob, outputKnob;

    juce::TextButton presetVinyl  { "Vinyl" };
    juce::TextButton presetTape   { "Tape long" };
    juce::TextButton presetScratch{ "Scratch" };
    juce::TextButton presetPower  { "Power down" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> stopAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> resyncAttachment;

    // Zones de panneaux dessinées dans paint(), calculées dans resized().
    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> discPanelBounds;
    juce::Rectangle<int> controlPanelBounds;
    juce::Rectangle<int> presetPanelBounds;
    juce::Rectangle<int> knobPanelBounds;

    double discAngle = 0.0;
    double lastTimerMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeBrakeAudioProcessorEditor)
};
