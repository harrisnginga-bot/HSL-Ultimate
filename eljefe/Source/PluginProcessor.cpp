#include "PluginProcessor.h"
#include "PluginEditor.h"

ElJefeAudioProcessor::ElJefeAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
ElJefeAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "input", "Input", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "threshold", "Threshold", juce::NormalisableRange<float> (0.0f, 40.0f, 0.1f), 20.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "attack", "Attack",
        juce::StringArray { "Slow", "Med-Slow", "Med", "Med-Fast", "Fast" }, 3));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "release", "Release",
        juce::StringArray { "Slow", "Med-Slow", "Med", "Med-Fast", "Fast" }, 2));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("dual", "Dual Release", true));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "scFilter", "SC Filter", juce::NormalisableRange<float> (20.0f, 400.0f, 1.0f), 80.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "makeup", "Make Up", juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "bump", "Bump", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "color", "Color", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    return { params.begin(), params.end() };
}

void ElJefeAudioProcessor::prepareToPlay (double sr, int)
{
    for (auto& e : engines) e.prepare (sr);
    setLatencySamples (0);
}

bool ElJefeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == in;
}

void ElJefeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    for (auto& e : engines)
        e.setParameters (rawValue ("input"), rawValue ("threshold"),
                         static_cast<int> (rawValue ("attack")),
                         static_cast<int> (rawValue ("release")),
                         rawValue ("dual") > 0.5f, rawValue ("scFilter"),
                         rawValue ("makeup"), rawValue ("bump") / 100.0,
                         rawValue ("color") / 100.0);
    const float mix = rawValue ("mix") / 100.0f;
    for (int n = 0; n < numSamples; ++n)
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, n);
            const float wet = engines[ch].processSample (dry, ch);
            buffer.setSample (ch, n, dry * (1.0f - mix) + wet * mix);
        }
    grLevel.store (static_cast<float> (engines[0].gainReductionDb()));
}

juce::AudioProcessorEditor* ElJefeAudioProcessor::createEditor()
{
    return new ElJefeAudioProcessorEditor (*this);
}

void ElJefeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ElJefeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ElJefeAudioProcessor();
}
