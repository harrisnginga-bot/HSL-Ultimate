#include "PluginProcessor.h"
#include "PluginEditor.h"

ResorteAudioProcessor::ResorteAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
ResorteAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "tank", "Tank", juce::StringArray { "A", "B", "A+B" }, 2));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "decay", "Decay", juce::NormalisableRange<float> (0.3f, 8.0f, 0.01f), 3.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("freeze", "Freeze", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "predelay", "Predelay", juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "bass", "Bass", juce::NormalisableRange<float> (-8.0f, 8.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "treble", "Treble", juce::NormalisableRange<float> (-4.0f, 4.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("lowCut", "Low Cut", true));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "drive", "Drive", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "boing", "Boing", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 15.0f));
    return { params.begin(), params.end() };
}

void ResorteAudioProcessor::prepareToPlay (double sr, int)
{
    for (auto& e : engines) e.prepare (sr);
    setLatencySamples (0);
}

bool ResorteAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == in;
}

void ResorteAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    const double decay = rawValue ("freeze") > 0.5f ? 99.0 : rawValue ("decay");
    for (auto& e : engines)
        e.setParameters (static_cast<int> (rawValue ("tank")), decay,
                         rawValue ("predelay"), rawValue ("bass"),
                         rawValue ("treble"), rawValue ("lowCut") > 0.5f,
                         rawValue ("drive") / 100.0, rawValue ("boing") / 100.0);
    const float mix = rawValue ("mix") / 100.0f;
    for (int n = 0; n < numSamples; ++n)
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, n);
            const float wet = engines[ch].processSample (dry, ch);
            buffer.setSample (ch, n, dry * (1.0f - mix) + wet * mix);
        }
}

juce::AudioProcessorEditor* ResorteAudioProcessor::createEditor()
{
    return new ResorteAudioProcessorEditor (*this);
}

void ResorteAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ResorteAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResorteAudioProcessor();
}
