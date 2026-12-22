#include "PluginProcessor.h"
#include "PluginEditor.h"

DensidadAudioProcessor::DensidadAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
DensidadAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "input", "Input", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "effect", "Effect", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "curve", "Curve", juce::NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "symmetry", "Symmetry", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("clip", "Clip 0dBr", true));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("bandSplit", "Band Split", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "output", "Output", juce::NormalisableRange<float> (-12.0f, 0.0f, 0.1f), 0.0f));
    return { params.begin(), params.end() };
}

void DensidadAudioProcessor::prepareToPlay (double sr, int)
{
    for (auto& perChannel : engines)
        for (auto& e : perChannel) e.prepare (sr);
    for (int ch = 0; ch < 2; ++ch)
    {
        lp1[ch].setLowPass (240.0, sr);   hp1[ch].setHighPass (240.0, sr);
        lp2[ch].setLowPass (2400.0, sr);  hp2[ch].setHighPass (2400.0, sr);
        lp1[ch].reset(); hp1[ch].reset(); lp2[ch].reset(); hp2[ch].reset();
    }
    setLatencySamples (0);
}

bool DensidadAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == in;
}

void DensidadAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                           juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    const float inGain = juce::Decibels::decibelsToGain (rawValue ("input"));
    const float effect = rawValue ("effect") / 100.0f;
    const float outGain = juce::Decibels::decibelsToGain (rawValue ("output"));
    const bool bandSplit = rawValue ("bandSplit") > 0.5f;

    for (auto& perChannel : engines)
        for (auto& e : perChannel)
            e.setParameters (rawValue ("curve"), rawValue ("symmetry") / 100.0,
                             rawValue ("clip") > 0.5f, true);

    float inPeak = 0.0f, outPeak = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int n = 0; n < numSamples; ++n)
        {
            const float dry = data[n];
            inPeak = std::max (inPeak, std::abs (dry * inGain));
            const float driven = dry * inGain;
            float wet;
            if (bandSplit)
            {
                const double lf = lp1[ch].process (driven);
                const double rest = hp1[ch].process (driven);
                const double mf = lp2[ch].process (rest);
                const double hf = hp2[ch].process (rest);
                wet = engines[ch][0].processSample (static_cast<float> (lf), ch)
                    + engines[ch][1].processSample (static_cast<float> (mf), ch)
                    + engines[ch][2].processSample (static_cast<float> (hf), ch);
            }
            else
            {
                wet = engines[ch][0].processSample (driven, ch);
            }
            const float y = (dry * (1.0f - effect) + wet * effect) * outGain;
            data[n] = y;
            outPeak = std::max (outPeak, std::abs (y));
        }
    }
    inputLevel.store (inPeak);
    outputLevel.store (outPeak);
}

juce::AudioProcessorEditor* DensidadAudioProcessor::createEditor()
{
    return new DensidadAudioProcessorEditor (*this);
}

void DensidadAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DensidadAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DensidadAudioProcessor();
}
