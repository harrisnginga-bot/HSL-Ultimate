#include "PluginProcessor.h"
#include "PluginEditor.h"

AzulAudioProcessor::AzulAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
AzulAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "threshold", "Threshold", juce::NormalisableRange<float> (-40.0f, 10.0f, 0.1f), -16.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "ratio", "Ratio", juce::NormalisableRange<float> (2.0f, 10.0f, 0.1f), 4.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "mode", "Mode",
        juce::StringArray { "Fixed", "Manual", "Fix/Man" }, 2));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "attack", "Attack", juce::NormalisableRange<float> (0.5f, 300.0f, 0.1f), 60.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "release", "Release", juce::NormalisableRange<float> (50.0f, 10000.0f, 1.0f), 500.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "gain", "Gain", juce::NormalisableRange<float> (0.0f, 30.0f, 0.1f), 3.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "scFilter", "SC Low Cut", juce::NormalisableRange<float> (20.0f, 400.0f, 1.0f), 80.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "color", "Color", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    return { params.begin(), params.end() };
}

void AzulAudioProcessor::prepareToPlay (double sr, int)
{
    for (auto& e : engines) e.prepare (sr);
    setLatencySamples (0);
}

bool AzulAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == in;
}

void AzulAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    for (auto& e : engines)
        e.setParameters (rawValue ("threshold"), rawValue ("ratio"),
                         static_cast<int> (rawValue ("mode")),
                         rawValue ("attack"), rawValue ("release"),
                         rawValue ("gain"), rawValue ("scFilter"),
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

juce::AudioProcessorEditor* AzulAudioProcessor::createEditor()
{
    return new AzulAudioProcessorEditor (*this);
}

void AzulAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AzulAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AzulAudioProcessor();
}
