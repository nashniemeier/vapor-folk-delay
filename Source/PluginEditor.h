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

    // Order matches: mix, smear, feedback, delayTime, warp, warmth
    std::array<ParameterControl, 10> controls;

    juce::Label stereoModeLabel;
    juce::ComboBox stereoModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> stereoModeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VaporFolkDelayAudioProcessorEditor)
};
