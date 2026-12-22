#include "PluginProcessor.h"
#include "PluginEditor.h"

BrigadaAudioProcessor::BrigadaAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
BrigadaAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "mode", "Mode", juce::StringArray { "Chorus", "Vibrato" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "knob", "Intensity/Depth", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "level", "Level", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 7.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "width", "Width", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "wetTone", "Wet Tone", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "output", "Output", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));
    return { params.begin(), params.end() };
}

void BrigadaAudioProcessor::prepareToPlay (double sr, int)
{
    engine.prepare (sr);
    setLatencySamples (0);
}

bool BrigadaAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == in;
}

void BrigadaAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    const float level = rawValue ("level") / 10.0f;
    const float drive = juce::jmax (0.0f, level - 0.55f) / 0.45f;
    const float outGain = juce::Decibels::decibelsToGain (rawValue ("output"))
                        * (0.4f + level * 0.9f);
    engine.setParameters (static_cast<int> (rawValue ("mode")),
                          rawValue ("knob"), rawValue ("mix") / 100.0,
                          drive, rawValue ("width") / 100.0,
                          rawValue ("wetTone") / 100.0);
    for (int n = 0; n < numSamples; ++n)
    {
        const float inL = buffer.getSample (0, n);
        const float inR = numChannels > 1 ? buffer.getSample (1, n) : inL;
        const float monoIn = (inL + inR) * 0.5f;  // entrée sommée, comme l'original
        buffer.setSample (0, n, engine.processSample (monoIn, 0) * outGain);
        if (numChannels > 1)
            buffer.setSample (1, n, engine.processSample (monoIn, 1) * outGain);
    }
}

juce::AudioProcessorEditor* BrigadaAudioProcessor::createEditor()
{
    return new BrigadaAudioProcessorEditor (*this);
}

void BrigadaAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BrigadaAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BrigadaAudioProcessor();
}
