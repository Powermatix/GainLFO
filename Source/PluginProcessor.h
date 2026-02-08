/*
  ==============================================================================

    Gain LFO (Tremolo) Plugin - Processor Header

    A simple tremolo effect plugin that modulates gain using a sine wave LFO.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
 * GainLFOAudioProcessor
 *
 * Implements a tremolo effect by modulating the audio gain with a sine wave LFO.
 *
 * Parameters:
 * - Rate (Hz): LFO frequency (0.1 - 20.0 Hz)
 * - Depth: Modulation depth (0.0 - 1.0)
 * - Mix: Dry/Wet mix (0.0 - 1.0)
 */
class GainLFOAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    GainLFOAudioProcessor();
    ~GainLFOAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Public access to parameters for the editor
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

private:
    //==============================================================================
    // Parameter IDs
    static constexpr const char* RATE_ID = "rate";
    static constexpr const char* DEPTH_ID = "depth";
    static constexpr const char* MIX_ID = "mix";

    // Creates the parameter layout for APVTS
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // AudioProcessorValueTreeState for parameter management
    juce::AudioProcessorValueTreeState apvts;

    // LFO state
    double currentSampleRate = 44100.0;
    double lfoPhase = 0.0;           // Current LFO phase [0, 2π)

    // SmoothedValue for depth to avoid zipper noise
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDepth;

    // Atomic pointers to parameters for real-time safe access
    std::atomic<float>* rateParam = nullptr;
    std::atomic<float>* depthParam = nullptr;
    std::atomic<float>* mixParam = nullptr;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainLFOAudioProcessor)
};
