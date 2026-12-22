#include "PluginProcessor.h"
#include "PluginEditor.h"

VozAudioProcessor::VozAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
VozAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "amplitude", "Amplitude", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "frequency", "Frequency", juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "center", "Center", juce::StringArray { "40", "42", "100", "200" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("flat", "Flat", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("snap", "Snap note", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("monoBass", "Mono bass", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "mix", "Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "output", "Output", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));
    return { params.begin(), params.end() };
}

void VozAudioProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    engine.prepare (sr);
    sideLpState = 0.0;
    setLatencySamples (0);
}

bool VozAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == in;
}

void VozAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                      juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    const double amplitude = rawValue ("amplitude");
    const double freqKnob = rawValue ("frequency");
    const int center = static_cast<int> (rawValue ("center"));
    const bool flat = rawValue ("flat") > 0.5f;
    const bool snap = rawValue ("snap") > 0.5f;
    const bool monoBass = rawValue ("monoBass") > 0.5f;
    const float mix = rawValue ("mix") / 100.0f;
    const float outGain = juce::Decibels::decibelsToGain (rawValue ("output"));

    double hz = voz::knobToHz (freqKnob, center);
    if (snap)
    {
        const double midi = std::round (69.0 + 12.0 * std::log2 (hz / 440.0));
        hz = 440.0 * std::pow (2.0, (midi - 69.0) / 12.0);
    }
    displayHz.store (hz);
    engine.setParametersHz (amplitude, hz, flat);

    // Mono-isation du bas : on retire la composante side sous ~110 Hz.
    const double sideCoeff = 1.0 - std::exp (-2.0 * 3.141592653589793 * 110.0 / sampleRate);

    for (int n = 0; n < numSamples; ++n)
    {
        float wetL = engine.processSample (buffer.getSample (0, n), 0);
        float wetR = numChannels > 1
            ? engine.processSample (buffer.getSample (1, n), 1) : wetL;

        if (monoBass && numChannels > 1)
        {
            const float side = (wetL - wetR) * 0.5f;
            sideLpState += sideCoeff * (side - sideLpState);
            wetL -= static_cast<float> (sideLpState);
            wetR += static_cast<float> (sideLpState);
        }

        buffer.setSample (0, n, (buffer.getSample (0, n) * (1.0f - mix) + wetL * mix) * outGain);
        if (numChannels > 1)
            buffer.setSample (1, n, (buffer.getSample (1, n) * (1.0f - mix) + wetR * mix) * outGain);
    }
}

juce::AudioProcessorEditor* VozAudioProcessor::createEditor()
{
    return new VozAudioProcessorEditor (*this);
}

void VozAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VozAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VozAudioProcessor();
}
