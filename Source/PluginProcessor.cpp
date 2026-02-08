/*
  ==============================================================================

    Gain LFO (Tremolo) Plugin - Processor Implementation

    A simple tremolo effect plugin that modulates gain using a sine wave LFO.

    DSP Overview:
    - LFO generates a sine wave at the specified rate
    - LFO output is mapped from [-1, 1] to [0, 1]
    - Gain = (1 - depth) + depth * lfo
    - Mix blends between dry and wet signal

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
GainLFOAudioProcessor::GainLFOAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
    // Get raw parameter pointers for real-time safe access in processBlock
    rateParam = apvts.getRawParameterValue(RATE_ID);
    depthParam = apvts.getRawParameterValue(DEPTH_ID);
    mixParam = apvts.getRawParameterValue(MIX_ID);
}

GainLFOAudioProcessor::~GainLFOAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout GainLFOAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Rate parameter: LFO frequency in Hz (0.1 - 20.0 Hz)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(RATE_ID, 1),
        "Rate",
        juce::NormalisableRange<float>(0.1f, 20.0f, 0.01f, 0.5f), // skew factor 0.5 for more control at low frequencies
        1.0f,    // default value
        "Hz"
    ));

    // Depth parameter: modulation depth (0.0 - 1.0)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(DEPTH_ID, 1),
        "Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f     // default value
    ));

    // Mix parameter: dry/wet mix (0.0 - 1.0)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID(MIX_ID, 1),
        "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        1.0f     // default value (100% wet)
    ));

    return layout;
}

//==============================================================================
const juce::String GainLFOAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool GainLFOAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool GainLFOAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool GainLFOAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double GainLFOAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int GainLFOAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int GainLFOAudioProcessor::getCurrentProgram()
{
    return 0;
}

void GainLFOAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused(index);
}

const juce::String GainLFOAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused(index);
    return {};
}

void GainLFOAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void GainLFOAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    // Store sample rate for LFO phase increment calculation
    currentSampleRate = sampleRate;

    // Reset LFO phase
    lfoPhase = 0.0;

    // Configure smoothed depth value
    // Use a smoothing time of ~20ms to avoid zipper noise when depth changes
    smoothedDepth.reset(sampleRate, 0.02);
    smoothedDepth.setCurrentAndTargetValue(depthParam->load());
}

void GainLFOAudioProcessor::releaseResources()
{
    // Nothing to release
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool GainLFOAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void GainLFOAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Clear any unused output channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    // Get current parameter values (atomic read - real-time safe)
    const float rate = rateParam->load();
    const float mix = mixParam->load();

    // Set target for smoothed depth
    smoothedDepth.setTargetValue(depthParam->load());

    // Calculate LFO phase increment per sample
    // phaseIncrement = 2π * rate / sampleRate
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double phaseIncrement = twoPi * static_cast<double>(rate) / currentSampleRate;

    // Process each sample
    for (int sample = 0; sample < numSamples; ++sample)
    {
        // Get smoothed depth value for this sample
        const float depth = smoothedDepth.getNextValue();

        // Calculate LFO output using sine wave
        // sin() returns [-1, 1], we map to [0, 1] using (sin + 1) / 2
        const float lfoValue = static_cast<float>((std::sin(lfoPhase) + 1.0) * 0.5);

        // Calculate gain modulation
        // At depth = 0: gain = 1 (no modulation)
        // At depth = 1: gain = lfoValue (full modulation from 0 to 1)
        const float gain = (1.0f - depth) + depth * lfoValue;

        // Apply gain to all channels
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            float* channelData = buffer.getWritePointer(channel);

            // Store dry sample for mix
            const float drySample = channelData[sample];

            // Apply tremolo (wet signal)
            const float wetSample = drySample * gain;

            // Mix dry and wet signals
            // mix = 0: fully dry, mix = 1: fully wet
            channelData[sample] = drySample * (1.0f - mix) + wetSample * mix;
        }

        // Advance LFO phase and wrap at 2π to prevent overflow
        lfoPhase += phaseIncrement;
        if (lfoPhase >= twoPi)
            lfoPhase -= twoPi;
    }
}

//==============================================================================
bool GainLFOAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* GainLFOAudioProcessor::createEditor()
{
    return new GainLFOAudioProcessorEditor (*this);
}

//==============================================================================
void GainLFOAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Save parameter state to XML
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void GainLFOAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Restore parameter state from XML
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GainLFOAudioProcessor();
}
