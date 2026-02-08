/*
  ==============================================================================

    Gain LFO (Tremolo) Plugin - Editor Header

    Basic GUI with sliders for Rate, Depth, and Mix parameters.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
 * GainLFOAudioProcessorEditor
 *
 * Simple editor with three sliders for controlling the tremolo effect.
 */
class GainLFOAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    GainLFOAudioProcessorEditor (GainLFOAudioProcessor&);
    ~GainLFOAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Reference to the processor
    GainLFOAudioProcessor& audioProcessor;

    // Sliders for parameters
    juce::Slider rateSlider;
    juce::Slider depthSlider;
    juce::Slider mixSlider;

    // Labels for sliders
    juce::Label rateLabel;
    juce::Label depthLabel;
    juce::Label mixLabel;

    // Slider attachments (connect sliders to APVTS parameters)
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> depthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GainLFOAudioProcessorEditor)
};
