/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>
#include <cmath>

//==============================================================================
/**
*/
class VaporFolkDelayAudioProcessor  : public juce::AudioProcessor
{
public:

    // Added Items
    juce::AudioProcessorValueTreeState apvts;

    //==============================================================================
    VaporFolkDelayAudioProcessor();
    ~VaporFolkDelayAudioProcessor() override;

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

private:

	// Parameters
	static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

	std::atomic<float>* mixParam = nullptr;
	std::atomic<float>* smearParam = nullptr;
	std::atomic<float>* feedbackParam = nullptr;
	std::atomic<float>* delayTimeParam = nullptr;
	std::atomic<float>* warpParam = nullptr;
	std::atomic<float>* warpRateParam = nullptr;
	std::atomic<float>* warpLfoTypeParam = nullptr;
	std::atomic<float>* warmthParam = nullptr;
	std::atomic<float>* stereoModeParam = nullptr;
	std::atomic<float>* grainSizeParam = nullptr;
	std::atomic<float>* grainDensityParam = nullptr;
	std::atomic<float>* timeRateParam = nullptr;
	std::atomic<float>* textureJitterParam = nullptr;
	std::atomic<float>* pitchStepsParam = nullptr;
	std::atomic<float>* dryMixParam = nullptr;

	double currentSampleRate = 44100.0;
	juce::SmoothedValue<float> mixSmoothed;
	juce::SmoothedValue<float> smearSmoothed;
	juce::SmoothedValue<float> feedbackSmoothed;
	juce::SmoothedValue<float> delayTimeSmoothed;
	juce::SmoothedValue<float> warpSmoothed;
	juce::SmoothedValue<float> warpRateSmoothed;
	juce::SmoothedValue<float> warmthSmoothed;
	juce::SmoothedValue<float> grainSizeSmoothed;
	juce::SmoothedValue<float> grainDensitySmoothed;
	juce::SmoothedValue<float> timeRateSmoothed;
	juce::SmoothedValue<float> textureJitterSmoothed;
	juce::SmoothedValue<float> pitchStepsSmoothed;
	juce::SmoothedValue<float> dryMixSmoothed;

    // Pitch shift things
    std::vector<float> pitchBufferL;
	std::vector<float> pitchBufferR;
    int pitchWriteIndex = 0;

	double pitchReadPosA = 0.0;
	double pitchReadPosB = 0.0;
	float pitchCrossfade = 0.0f;
	bool usingHeadA = true;

    // Delay States
	std::vector<float> delayBufferL;
	std::vector<float> delayBufferR;
	juce::AudioBuffer<float> delayBuffer;
	int delayWriteIndex = 0;
    
    // Tape Warp states
    double warpPhase = 0.0;
    int warpRandomHalfCycle = -1;
    float warpRandomSineAmount = 1.0f;
    float warpRandomSquareValue = 1.0f;
    uint32_t warpRngState = 0x87654321u;
    juce::dsp::StateVariableTPTFilter<float> warmthFilterL;
	juce::dsp::StateVariableTPTFilter<float> warmthFilterR;

    // Granular Smear
    struct Grain
    {
        bool active = false;
        int age = 0;
        int length = 1;
        double readPos = 0.0;
		double playbackRate = 1.0;
    };

    static constexpr int numGrains = 8;
    std::array<Grain, numGrains> grainsL;
	std::array<Grain, numGrains> grainsR;

	std::vector<float> grainBufferL;
	std::vector<float> grainBufferR;
	int grainWriteIndex = 0;
	int grainSpawnCounter = 0;
	double grainCaptureLag = 0.0;
	uint32_t grainRngState = 0x12345678u;

	//==============
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VaporFolkDelayAudioProcessor)

};
