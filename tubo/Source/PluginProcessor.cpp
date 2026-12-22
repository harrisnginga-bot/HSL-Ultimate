#include "PluginProcessor.h"
#include "PluginEditor.h"

TuboAudioProcessor::TuboAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
TuboAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "gain", "Gain", juce::StringArray { "40", "45", "50", "55", "60" }, 2));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "input", "Input", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "warmth", "Warmth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "xfmr", "Transformers", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 70.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "lowCut", "Low Cut", juce::StringArray { "Off", "80", "120" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("pad", "Pad -20", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "output", "Output", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));
    return { params.begin(), params.end() };
}

void TuboAudioProcessor::prepareToPlay (double sr, int)
{
    for (auto& e : engines) e.prepare (sr);
    setLatencySamples (0);
}

bool TuboAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == in;
}

void TuboAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                       juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    static const double cuts[] = { 0.0, 80.0, 120.0 };
    for (auto& e : engines)
        e.setParameters (static_cast<int> (rawValue ("gain")),
                         rawValue ("input"), rawValue ("xfmr") / 100.0,
                         cuts[juce::jlimit (0, 2,
                             static_cast<int> (rawValue ("lowCut")))],
                         rawValue ("warmth") / 100.0);
    const float padGain = rawValue ("pad") > 0.5f ? 0.1f : 1.0f;
    const float mix = rawValue ("mix") / 100.0f;
    const float outGain = juce::Decibels::decibelsToGain (rawValue ("output"));
    for (int n = 0; n < numSamples; ++n)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, n);
            const float wet = engines[ch].processSample (dry * padGain, ch);
            buffer.setSample (ch, n,
                (dry * (1.0f - mix) + wet * mix) * outGain);
        }
    }
}

juce::AudioProcessorEditor* TuboAudioProcessor::createEditor()
{
    return new TuboAudioProcessorEditor (*this);
}

void TuboAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TuboAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TuboAudioProcessor();
}
