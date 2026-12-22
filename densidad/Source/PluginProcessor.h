#pragma once
#include <JuceHeader.h>
#include "DensidadEngine.h"

struct BiquadState
{
    double b0=1,b1=0,b2=0,a1=0,a2=0, x1=0,x2=0,y1=0,y2=0;
    void setLowPass (double f, double sr)
    {
        const double w = 2.0*3.141592653589793*f/sr, c = std::cos(w), s = std::sin(w);
        const double alpha = s/(2.0*0.70710678);
        const double a0 = 1.0+alpha;
        b0 = ((1.0-c)/2.0)/a0; b1 = (1.0-c)/a0; b2 = b0;
        a1 = (-2.0*c)/a0; a2 = (1.0-alpha)/a0;
    }
    void setHighPass (double f, double sr)
    {
        const double w = 2.0*3.141592653589793*f/sr, c = std::cos(w), s = std::sin(w);
        const double alpha = s/(2.0*0.70710678);
        const double a0 = 1.0+alpha;
        b0 = ((1.0+c)/2.0)/a0; b1 = -(1.0+c)/a0; b2 = b0;
        a1 = (-2.0*c)/a0; a2 = (1.0-alpha)/a0;
    }
    double process (double x)
    {
        const double y = b0*x + b1*x1 + b2*x2 - a1*y1 - a2*y2;
        x2=x1; x1=x; y2=y1; y1=y; return y;
    }
    void reset() { x1=x2=y1=y2=0; }
};

class DensidadAudioProcessor final : public juce::AudioProcessor
{
public:
    DensidadAudioProcessor();
    ~DensidadAudioProcessor() override = default;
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
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    std::atomic<float> inputLevel { 0.0f }, outputLevel { 0.0f };
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float rawValue (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    densidad::Engine engines[2][3];   // canal x bande (LF/MF/HF ou direct)
    BiquadState lp1[2], hp1[2], lp2[2], hp2[2];
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DensidadAudioProcessor)
};
