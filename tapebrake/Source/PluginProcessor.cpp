#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace ParamID
{
    static constexpr const char* stop      = "stop";
    static constexpr const char* stopTime  = "stopTime";
    static constexpr const char* startTime = "startTime";
    static constexpr const char* curve     = "curve";
    static constexpr const char* speed     = "speed";
    static constexpr const char* resync    = "resync";
    static constexpr const char* resyncNow = "resyncNow";
    static constexpr const char* darken    = "darken";
    static constexpr const char* mix       = "mix";
    static constexpr const char* output    = "output";
}

TapeBrakeAudioProcessor::TapeBrakeAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
TapeBrakeAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // Le bouton principal : automatisable dans Ableton (c'est lui qu'on dessine
    // sur la timeline pour placer le record stop exactement sur le temps).
    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { ParamID::stop, 1 }, "STOP", false));

    auto timeRange = NormalisableRange<float> (0.03f, 4.0f, 0.001f, 0.35f);
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::stopTime, 1 }, "Freinage", timeRange, 0.8f,
        AudioParameterFloatAttributes().withLabel ("s")));
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::startTime, 1 }, "Redemarrage", timeRange, 0.8f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::curve, 1 }, "Courbe",
        NormalisableRange<float> (-1.0f, 1.0f, 0.001f), -0.67f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::speed, 1 }, "Vitesse",
        NormalisableRange<float> (0.0f, 200.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamID::resync, 1 }, "Resync",
        StringArray { "Crossfade direct", "Rattrapage pitch-up", "Rester decale" },
        0));

    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { ParamID::resyncNow, 1 }, "Resync maintenant", false));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::darken, 1 }, "Assombrissement",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 60.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::output, 1 }, "Sortie",
        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    return layout;
}

void TapeBrakeAudioProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, 2);
    setLatencySamples (engine.getLatencySamples());
    lastResyncParam = false;
}

bool TapeBrakeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && in == out;
}

void TapeBrakeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    tapebrake::Parameters p;
    p.stopEngaged  = rawValue (ParamID::stop) > 0.5f;
    p.stopTimeSec  = rawValue (ParamID::stopTime);
    p.startTimeSec = rawValue (ParamID::startTime);
    p.curve        = rawValue (ParamID::curve);
    p.speed        = rawValue (ParamID::speed) / 100.0;
    p.darken       = rawValue (ParamID::darken) / 100.0;
    p.mix          = rawValue (ParamID::mix) / 100.0;
    p.outputGain   = juce::Decibels::decibelsToGain (rawValue (ParamID::output));

    switch (static_cast<int> (rawValue (ParamID::resync)))
    {
        case 1:  p.resyncMode = tapebrake::ResyncMode::catchUp;     break;
        case 2:  p.resyncMode = tapebrake::ResyncMode::stayDelayed; break;
        default: p.resyncMode = tapebrake::ResyncMode::crossfade;   break;
    }

    const bool resyncNow = rawValue (ParamID::resyncNow) > 0.5f;
    if (resyncNow && ! lastResyncParam)
        engine.requestResync();
    lastResyncParam = resyncNow;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    auto* left  = buffer.getWritePointer (0);
    auto* right = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        float outL = 0.0f, outR = 0.0f;
        engine.processSample (left[i], right != nullptr ? right[i] : left[i],
                              outL, outR, p);
        left[i] = outL;
        if (right != nullptr)
            right[i] = outR;
    }

    currentRate.store (engine.getCurrentRate());
    currentlyStopped.store (engine.isStopped());
}

juce::AudioProcessorEditor* TapeBrakeAudioProcessor::createEditor()
{
    return new TapeBrakeAudioProcessorEditor (*this);
}

void TapeBrakeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TapeBrakeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// Point d'entrée requis par tous les formats (VST3 / AU / Standalone).
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TapeBrakeAudioProcessor();
}
