/*
  ==============================================================================

    Gain LFO (Tremolo) Plugin - Editor Implementation

    Basic GUI with sliders for Rate, Depth, and Mix parameters.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
GainLFOAudioProcessorEditor::GainLFOAudioProcessorEditor (GainLFOAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Configure Rate slider
    rateSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    rateSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    rateSlider.setTextValueSuffix(" Hz");
    addAndMakeVisible(rateSlider);

    rateLabel.setText("Rate", juce::dontSendNotification);
    rateLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(rateLabel);

    // Configure Depth slider
    depthSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    depthSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    addAndMakeVisible(depthSlider);

    depthLabel.setText("Depth", juce::dontSendNotification);
    depthLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(depthLabel);

    // Configure Mix slider
    mixSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    mixSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    addAndMakeVisible(mixSlider);

    mixLabel.setText("Mix", juce::dontSendNotification);
    mixLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(mixLabel);

    // Create slider attachments to connect sliders to APVTS parameters
    // Must be created after sliders are configured
    rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "rate", rateSlider);
    depthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "depth", depthSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "mix", mixSlider);

    // Set editor size
    setSize (400, 200);
}

GainLFOAudioProcessorEditor::~GainLFOAudioProcessorEditor()
{
}

//==============================================================================
void GainLFOAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Fill background with dark color
    g.fillAll (juce::Colour(0xff1a1a2e));

    // Draw title
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (20.0f).withStyle("Bold"));
    g.drawFittedText ("Gain LFO (Tremolo)", getLocalBounds().removeFromTop(40),
                      juce::Justification::centred, 1);
}

void GainLFOAudioProcessorEditor::resized()
{
    // Layout: 3 sliders in a row
    const int margin = 20;
    const int labelHeight = 25;
    const int sliderSize = 100;

    auto bounds = getLocalBounds().reduced(margin);
    bounds.removeFromTop(30); // Space for title

    const int sliderAreaWidth = bounds.getWidth() / 3;

    // Rate slider area
    auto rateArea = bounds.removeFromLeft(sliderAreaWidth);
    rateLabel.setBounds(rateArea.removeFromTop(labelHeight));
    rateSlider.setBounds(rateArea.reduced(10, 0));

    // Depth slider area
    auto depthArea = bounds.removeFromLeft(sliderAreaWidth);
    depthLabel.setBounds(depthArea.removeFromTop(labelHeight));
    depthSlider.setBounds(depthArea.reduced(10, 0));

    // Mix slider area
    auto mixArea = bounds;
    mixLabel.setBounds(mixArea.removeFromTop(labelHeight));
    mixSlider.setBounds(mixArea.reduced(10, 0));
}
