#pragma once

#include <JuceHeader.h>
#include "TapeStopEngine.h"

#include <atomic>

class TapeBrakeAudioProcessor final : public juce::AudioProcessor
{
public:
    TapeBrakeAudioProcessor();
    ~TapeBrakeAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Lu par l'interface (thread GUI), écrit par le thread audio.
    std::atomic<double> currentRate { 1.0 };
    std::atomic<bool>   currentlyStopped { false };

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float rawValue (const char* id) const
    {
        return apvts.getRawParameterValue (id)->load();
    }

    tapebrake::TapeStopEngine engine;
    bool lastResyncParam = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeBrakeAudioProcessor)
};
