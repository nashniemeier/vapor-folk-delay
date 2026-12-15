/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

//==============================================================================
/**
*/
class VaporFolkDelayAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    explicit VaporFolkDelayAudioProcessorEditor (VaporFolkDelayAudioProcessor&);
    ~VaporFolkDelayAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    VaporFolkDelayAudioProcessor& audioProcessor;

    struct ParameterControl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    std::array<ParameterControl, 13> controls;

    juce::GroupComponent delayGroup;
    juce::GroupComponent warpGroup;
    juce::GroupComponent grainGroup;
    juce::GroupComponent outputGroup;

    juce::Label stereoModeLabel;
    juce::ComboBox stereoModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> stereoModeAttachment;

    juce::Label warpLfoTypeLabel;
    juce::ComboBox warpLfoTypeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> warpLfoTypeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VaporFolkDelayAudioProcessorEditor)
};
