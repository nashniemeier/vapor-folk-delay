/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

//==============================================================================
VaporFolkDelayAudioProcessor::VaporFolkDelayAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#else
    :
#endif
        apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    mixParam = apvts.getRawParameterValue("mix");
    smearParam = apvts.getRawParameterValue("smear");
    feedbackParam = apvts.getRawParameterValue("feedback");
    delayTimeParam = apvts.getRawParameterValue("delayTime");
	warpParam = apvts.getRawParameterValue("warp");
	warpRateParam = apvts.getRawParameterValue("warpRate");
	warpLfoTypeParam = apvts.getRawParameterValue("warpLfoType");
	warmthParam = apvts.getRawParameterValue("warmth");
	stereoModeParam = apvts.getRawParameterValue("stereoMode");
	grainSizeParam = apvts.getRawParameterValue("grainSize");
	grainDensityParam = apvts.getRawParameterValue("grainDensity");
	timeRateParam = apvts.getRawParameterValue("timeRate");
	textureJitterParam = apvts.getRawParameterValue("textureJitter");
	pitchStepsParam = apvts.getRawParameterValue("pitchSteps");
	dryMixParam = apvts.getRawParameterValue("dryMix");
}



VaporFolkDelayAudioProcessor::~VaporFolkDelayAudioProcessor()
{
}

//==============================================================================
const juce::String VaporFolkDelayAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool VaporFolkDelayAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool VaporFolkDelayAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool VaporFolkDelayAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double VaporFolkDelayAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int VaporFolkDelayAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int VaporFolkDelayAudioProcessor::getCurrentProgram()
{
    return 0;
}

void VaporFolkDelayAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String VaporFolkDelayAudioProcessor::getProgramName (int index)
{
    return {};
}

void VaporFolkDelayAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void VaporFolkDelayAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int pitchBufLen = juce::jmax(256, static_cast<int> (sampleRate * 0.2));
    pitchBufferL.assign(static_cast<size_t> (pitchBufLen), 0.0f);
    pitchBufferR.assign(static_cast<size_t> (pitchBufLen), 0.0f);
    pitchWriteIndex = 0;

	const double initialLag = static_cast<double> (pitchBufLen) * 0.25;
    pitchReadPosA = std::fmod(static_cast<double> (pitchWriteIndex) - initialLag + static_cast<double> (pitchBufLen), static_cast<double> (pitchBufLen));    pitchReadPosB = static_cast<double> (pitchBufLen / 2);
    pitchReadPosB = pitchReadPosA;
    pitchCrossfade = 0.0f;
    usingHeadA = true;

    // Use this method as the place to do any pre-playback
    // initialisation that you need..
	currentSampleRate = sampleRate;

    mixSmoothed.reset(sampleRate, 0.02);
	smearSmoothed.reset(sampleRate, 0.02);
	delayTimeSmoothed.reset(sampleRate, 0.02);
	warmthSmoothed.reset(sampleRate, 0.02);
	warpSmoothed.reset(sampleRate, 0.02);
	warpRateSmoothed.reset(sampleRate, 0.02);
	feedbackSmoothed.reset(sampleRate, 0.02);
	grainSizeSmoothed.reset(sampleRate, 0.02);
	grainDensitySmoothed.reset(sampleRate, 0.02);
	timeRateSmoothed.reset(sampleRate, 0.02);
	textureJitterSmoothed.reset(sampleRate, 0.02);
	pitchStepsSmoothed.reset(sampleRate, 0.03);
	dryMixSmoothed.reset(sampleRate, 0.02);


    mixSmoothed.setCurrentAndTargetValue(mixParam->load());
    smearSmoothed.setCurrentAndTargetValue(smearParam->load());
	delayTimeSmoothed.setCurrentAndTargetValue(delayTimeParam->load());
	warmthSmoothed.setCurrentAndTargetValue(warmthParam->load());
	warpSmoothed.setCurrentAndTargetValue(warpParam->load());
	warpRateSmoothed.setCurrentAndTargetValue(warpRateParam->load());
	feedbackSmoothed.setCurrentAndTargetValue(feedbackParam->load());
	grainSizeSmoothed.setCurrentAndTargetValue(grainSizeParam->load());
	grainDensitySmoothed.setCurrentAndTargetValue(grainDensityParam->load());
	timeRateSmoothed.setCurrentAndTargetValue(timeRateParam->load());
	textureJitterSmoothed.setCurrentAndTargetValue(textureJitterParam->load());
	pitchStepsSmoothed.setCurrentAndTargetValue(pitchStepsParam->load());
	dryMixSmoothed.setCurrentAndTargetValue(dryMixParam->load());

	// Initialize delay buffer
	int maxDelaySamples = static_cast<int>(std::ceil (2.1 * sampleRate)) + 4;
	delayBufferL.resize(maxDelaySamples, 0.0f);
	std::fill(delayBufferL.begin(), delayBufferL.end(), 0.0f);
	delayBufferR.resize(maxDelaySamples, 0.0f);
	std::fill(delayBufferR.begin(), delayBufferR.end(), 0.0f);
	delayWriteIndex = 0;

	// Initialize warmth filter
	warpPhase = 0.0;
	warpRandomHalfCycle = -1;
	warpRandomSineAmount = 1.0f;
	warpRandomSquareValue = 1.0f;
	warpRngState = 0x87654321u;

	juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
	spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
	spec.numChannels = 1; // We'll process each channel separately
	
	warmthFilterL.prepare(spec);
	warmthFilterR.prepare(spec);
	warmthFilterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
	warmthFilterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    warmthFilterL.reset();
	warmthFilterR.reset();

    // Initialize smear
	const int grainBufSize = static_cast<int> (std::ceil(1.5 * sampleRate)) + 4;
	grainBufferL.assign(static_cast<size_t> (grainBufSize), 0.0f);
	grainBufferR.assign(static_cast<size_t> (grainBufSize), 0.0f);
	grainWriteIndex = 0;
	grainSpawnCounter = 0;
	grainCaptureLag = 0.020 * sampleRate;
	grainRngState = 0x12345678u;

	for (int g = 0; g < numGrains; ++g) {
		grainsL[static_cast<size_t>(g)].active = false;
		grainsR[static_cast<size_t>(g)].active = false;
	}

}

void VaporFolkDelayAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool VaporFolkDelayAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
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

void VaporFolkDelayAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int totalNumInputChannels = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear(ch, 0, numSamples);

    mixSmoothed.setTargetValue(mixParam->load());
    smearSmoothed.setTargetValue(smearParam->load());
    feedbackSmoothed.setTargetValue(feedbackParam->load());
    delayTimeSmoothed.setTargetValue(delayTimeParam->load());
	warpSmoothed.setTargetValue(warpParam->load());
	warpRateSmoothed.setTargetValue(warpRateParam->load());
	warmthSmoothed.setTargetValue(warmthParam->load());
	grainSizeSmoothed.setTargetValue(grainSizeParam->load());
	grainDensitySmoothed.setTargetValue(grainDensityParam->load());
	timeRateSmoothed.setTargetValue(timeRateParam->load());
	textureJitterSmoothed.setTargetValue(textureJitterParam->load());
	pitchStepsSmoothed.setTargetValue(pitchStepsParam != nullptr ? pitchStepsParam->load() : 0.0f);
    dryMixSmoothed.setTargetValue(dryMixParam != nullptr ? dryMixParam->load() : 1.0f);

    const int stereoMode = (stereoModeParam != nullptr)
        ? static_cast<int> (std::lround(stereoModeParam->load()))
        : 0;

    auto nextJitter = [this]() -> float
        {
            grainRngState = grainRngState * 1664525u + 1013904223u;
            const float norm = static_cast<float> ((grainRngState >> 8) & 0x00FFFFFFu) / 16777216.0f;
            return norm * 2.0f - 1.0f;
        };

    auto nextWarpRandom = [this]() -> float
        {
            warpRngState = warpRngState * 1664525u + 1013904223u;
            const float norm = static_cast<float> ((warpRngState >> 8) & 0x00FFFFFFu) / 16777216.0f;
            return norm * 2.0f - 1.0f;
        };

    auto readInterpolated = [](const std::vector<float>& buf, double pos) -> float
        {
            const int size = static_cast<int> (buf.size());
            if (size <= 2)
                return 0.0f;

            const double dSize = static_cast<double> (size);
            while (pos < 0.0)
                pos += dSize;
            while (pos >= dSize)
                pos -= dSize;

            const int idx0 = static_cast<int>(pos) % size;
            const int idx1 = (idx0 + 1) % size;
            const float frac = static_cast<float>(pos - std::floor(pos));
            return buf[static_cast<size_t>(idx0)] + frac * (buf[static_cast<size_t>(idx1)] - buf[static_cast<size_t>(idx0)]);
        };

    for (int i = 0; i < numSamples; ++i)
    {
        const float mix = mixSmoothed.getNextValue();
        const float smear = smearSmoothed.getNextValue();
        const float feedback = feedbackSmoothed.getNextValue();
        const float delayTime = delayTimeSmoothed.getNextValue();
        const float warp = warpSmoothed.getNextValue();
        const float warpRate = warpRateSmoothed.getNextValue();
        const float warmth = warmthSmoothed.getNextValue();
        const float grainSizeMs = grainSizeSmoothed.getNextValue();
        const float grainDensity = grainDensitySmoothed.getNextValue();
        const float timeRate = timeRateSmoothed.getNextValue();
        const float textureJitter = textureJitterSmoothed.getNextValue();

        const int bufSize = static_cast<int> (delayBufferL.size());
        const float safeFeedback = juce::jlimit(0.0f, 0.95f, feedback);

        warpPhase += static_cast<double> (warpRate) / currentSampleRate;
        if (warpPhase >= 1.0)
        {
            warpPhase -= 1.0;
            warpRandomSineAmount = 0.25f + 0.75f * (nextWarpRandom() + 1.0f) * 0.5f;
        }

        const int randomSquareHalfCycle = warpPhase < 0.5 ? 0 : 1;
        if (randomSquareHalfCycle != warpRandomHalfCycle)
        {
            warpRandomHalfCycle = randomSquareHalfCycle;
            warpRandomSquareValue = nextWarpRandom() >= 0.0f ? 1.0f : -1.0f;
        }

        float lfo = 0.0f;
        switch (static_cast<int> (std::lround(warpLfoTypeParam->load())))
        {
            case 0: lfo = 1.0f - 4.0f * std::abs(static_cast<float> (warpPhase) - 0.5f); break;
            case 1: lfo = 2.0f * static_cast<float> (warpPhase) - 1.0f; break;
            case 2: lfo = warpPhase < 0.5 ? 1.0f : -1.0f; break;
            case 3: lfo = std::sin(static_cast<float> (warpPhase * juce::MathConstants<double>::twoPi)) * warpRandomSineAmount; break;
            case 4: lfo = warpRandomSquareValue; break;
            default: lfo = std::sin(static_cast<float> (warpPhase * juce::MathConstants<double>::twoPi)); break;
        }
        const float warpOffsetSamples = lfo * warp * static_cast<float> (0.006 * currentSampleRate);

        float delayedL = 0.0f;
        float delayedR = 0.0f;

        if (bufSize > 2)
        {
            const float maxDelay = static_cast<float> (bufSize - 2);
            const float rawDelaySamples = static_cast<float> ((delayTime * 0.001) * currentSampleRate);
            const float delaySamples = juce::jlimit(1.0f, maxDelay, rawDelaySamples + warpOffsetSamples);

            float readPos = static_cast<float> (delayWriteIndex) - delaySamples;
            while (readPos < 0.0f)
                readPos += static_cast<float>(bufSize);

            const int idx0 = static_cast<int>(readPos) % bufSize;
            const int idx1 = (idx0 + 1) % bufSize;
            const float frac = readPos - std::floor(readPos);

            delayedL = delayBufferL[static_cast<size_t>(idx0)] + frac * (delayBufferL[static_cast<size_t>(idx1)] - delayBufferL[static_cast<size_t>(idx0)]);
            delayedR = delayBufferR[static_cast<size_t>(idx0)] + frac * (delayBufferR[static_cast<size_t>(idx1)] - delayBufferR[static_cast<size_t>(idx0)]);
        }

        const float clampedWarmth = juce::jlimit(120.0f, 16000.0f, warmth);
        warmthFilterL.setCutoffFrequency(clampedWarmth);
        warmthFilterR.setCutoffFrequency(clampedWarmth);

        const float filteredL = warmthFilterL.processSample(0, delayedL);
        const float filteredR = warmthFilterR.processSample(0, delayedR);

        const float dryL = (totalNumInputChannels > 0) ? buffer.getSample(0, i) : 0.0f;
        const float dryR = (totalNumInputChannels > 1) ? buffer.getSample(1, i) : dryL;

        // Granular smear + Paul stretch stage
        const int grainBufSize = static_cast<int> (grainBufferL.size());
        float smearedL = 0.0f;
        float smearedR = 0.0f;

        if (grainBufSize > 4)
        {
            grainBufferL[static_cast<size_t> (grainWriteIndex)] = dryL + filteredL * 0.35f;
            grainBufferR[static_cast<size_t> (grainWriteIndex)] = dryR + filteredR * 0.35f;

            const int grainLengthSamples = juce::jmax(2, static_cast<int> (std::round(grainSizeMs * 0.001f * static_cast<float> (currentSampleRate))));
            const float safeDensity = juce::jlimit(1.0f, 4.0f, grainDensity);
            const int hopIntervalSamples = juce::jmax(1, static_cast<int> (std::round(static_cast<float> (grainLengthSamples) / safeDensity)));
            const double minCaptureLag = 0.020 * currentSampleRate;
            const double maxCaptureLag = 0.350 * currentSampleRate;

            grainCaptureLag += 1.0 - juce::jlimit(0.1, 1.0, static_cast<double> (timeRate));
            if (grainCaptureLag >= maxCaptureLag)
                grainCaptureLag = minCaptureLag + std::fmod(grainCaptureLag - minCaptureLag, maxCaptureLag - minCaptureLag);

            if (grainSpawnCounter <= 0)
            {
                int slot = 0;
                for (int g = 0; g < numGrains; ++g)
                {
                    if (!grainsL[static_cast<size_t>(g)].active)
                    {
                        slot = g;
                        break;
                    }
                }

                const double scatterSamples = static_cast<double> (textureJitter) * 0.010 * currentSampleRate * nextJitter();
                double startPos = static_cast<double>(grainWriteIndex) - grainCaptureLag + scatterSamples;
                while (startPos < 0.0)
                    startPos += static_cast<double> (grainBufSize);
                while (startPos >= grainBufSize)
                    startPos -= static_cast<double> (grainBufSize);

                Grain& gL = grainsL[static_cast<size_t> (slot)];
                Grain& gR = grainsR[static_cast<size_t> (slot)];

                gL.active = true;
                gL.age = 0;
                gL.length = grainLengthSamples;
                gL.readPos = startPos;
                gL.playbackRate = 1.0 + 0.02 * static_cast<double> (textureJitter) * nextJitter();

                gR.active = true;
                gR.age = 0;
                gR.length = grainLengthSamples;
                gR.readPos = startPos + static_cast<double> (textureJitter) * 0.002 * currentSampleRate;
                gR.playbackRate = 1.0 + 0.02 * static_cast<double> (textureJitter) * nextJitter();

                grainSpawnCounter = hopIntervalSamples;
            }
            else
            {
                --grainSpawnCounter;
            }

            for (int g = 0; g < numGrains; ++g)
            {
                Grain& gL = grainsL[static_cast<size_t>(g)];
                Grain& gR = grainsR[static_cast<size_t>(g)];

                if (gL.active)
                {
                    const float progress = static_cast<float> (gL.age) / static_cast<float> (juce::jmax(1, gL.length - 1));
                    const float window = 0.5f * (1.0f - std::cos(juce::MathConstants<float>::twoPi * progress));

                    smearedL += readInterpolated(grainBufferL, gL.readPos) * window;
                    gL.readPos += gL.playbackRate;
                    if (++gL.age >= gL.length)
                        gL.active = false;
                }

                if (gR.active)
                {
                    const float progress = static_cast<float> (gR.age) / static_cast<float> (juce::jmax(1, gR.length - 1));
                    const float window = 0.5f * (1.0f - std::cos(juce::MathConstants<float>::twoPi * progress));

                    smearedR += readInterpolated(grainBufferR, gR.readPos) * window;
                    gR.readPos += gR.playbackRate;
                    if (++gR.age >= gR.length)
                        gR.active = false;
                }
            }

            const float grainNormGain = 1.0f / std::sqrt(safeDensity);
            smearedL *= smear * grainNormGain;
            smearedR *= smear * grainNormGain;
            grainWriteIndex = (grainWriteIndex + 1) % grainBufSize;
        }

        const float wetL = filteredL + smearedL;
        const float wetR = filteredR + smearedR;

        float nextInL = dryL;
        float nextInR = dryR;

        if (stereoMode == 2 && totalNumInputChannels >= 2)
        {
            nextInL = dryL + wetR * safeFeedback;
            nextInR = dryR + wetL * safeFeedback;
        }
        else
        {
            nextInL = dryL + wetL * safeFeedback;
            nextInR = dryR + wetR * safeFeedback;
        }

        if (bufSize > 0)
        {
            delayBufferL[static_cast<size_t> (delayWriteIndex)] = nextInL;
            delayBufferR[static_cast<size_t> (delayWriteIndex)] = nextInR;
            delayWriteIndex = (delayWriteIndex + 1) % bufSize;
        }

        const float pitchSemitones = pitchStepsSmoothed.getNextValue();
        const float dryLevel = dryMixSmoothed.getNextValue();

        // Quarter-step pitch ratio: each 0.5 step is half a semitone
        const double pitchRatio = std::pow(2.0, static_cast<double> (pitchSemitones) / 12.0);
        const int pBufSize = static_cast<int> (pitchBufferL.size());

        float pitchedL = wetL;
        float pitchedR = wetR;

        if (pBufSize > 8 && pitchSemitones < -0.001f)
        {
            pitchBufferL[static_cast<size_t>(pitchWriteIndex)] = wetL;
            pitchBufferR[static_cast<size_t>(pitchWriteIndex)] = wetR;

            const double activeReadPos = usingHeadA ? pitchReadPosA : pitchReadPosB;
            const double distance = std::fmod(
                static_cast<double>(pitchWriteIndex) - activeReadPos + static_cast<double>(pBufSize),
                static_cast<double>(pBufSize));

            // Swap to the standby head before the active head collides with the write pointer
            if (distance < static_cast<double>(pBufSize) * 0.05 || distance > static_cast<double>(pBufSize) * 0.90)
            {
                usingHeadA = !usingHeadA;
                pitchCrossfade = 1.0f;

                const double safeLag = juce::jmin(static_cast<double> (pBufSize) * 0.5, currentSampleRate * 0.04);
                double newPos = static_cast<double> (pitchWriteIndex) - safeLag;
                while (newPos < 0.0)
                    newPos += static_cast<double>(pBufSize);

                if (usingHeadA)
                    pitchReadPosA = newPos;
                else
                    pitchReadPosB = newPos;
            }

            const float sampleAL = readInterpolated(pitchBufferL, pitchReadPosA);
            const float sampleAR = readInterpolated(pitchBufferR, pitchReadPosA);
            const float sampleBL = readInterpolated(pitchBufferL, pitchReadPosB);
            const float sampleBR = readInterpolated(pitchBufferR, pitchReadPosB);

            if (pitchCrossfade > 0.0f)
            {
                const float step = 1.0f / static_cast<float>(juce::jmax(1, static_cast<int>(currentSampleRate * 0.025)));
                pitchCrossfade = juce::jmax(0.0f, pitchCrossfade - step);
            }

            // pitchCrossfade == 1.0f right after a swap -> 100% on the newly activated head; decays to 0.0f
            const float weightNew = 1.0f - pitchCrossfade * 0.0f; // when active is already chosen below:
            const float activeWeight = 1.0f - pitchCrossfade * 0.5f;
            const float standbyWeight = pitchCrossfade * 0.5f;

            if (usingHeadA)
            {
                pitchedL = sampleAL * activeWeight + sampleBL * standbyWeight;
                pitchedR = sampleAR * activeWeight + sampleBR * standbyWeight;
            }
            else
            {
                pitchedL = sampleBL * activeWeight + sampleAL * standbyWeight;
                pitchedR = sampleBR * activeWeight + sampleAR * standbyWeight;
            }

            pitchReadPosA += pitchRatio;
            while (pitchReadPosA >= static_cast<double>(pBufSize))
                pitchReadPosA -= static_cast<double>(pBufSize);
            while (pitchReadPosA < 0.0)
                pitchReadPosA += static_cast<double>(pBufSize);

            pitchReadPosB += pitchRatio;
            while (pitchReadPosB >= static_cast<double>(pBufSize))
                pitchReadPosB -= static_cast<double>(pBufSize);
            while (pitchReadPosB < 0.0)
                pitchReadPosB += static_cast<double>(pBufSize);

            pitchWriteIndex = (pitchWriteIndex + 1) % pBufSize;
        }

        if (totalNumInputChannels > 0)
        {
            const float outL = dryL * dryLevel + pitchedL * mix;
            buffer.setSample(0, i, outL);
        }

        if (totalNumInputChannels > 1)
        {
            const float outR = dryR * dryLevel + pitchedR * mix;
            buffer.setSample(1, i, outR);
        }
    }
}

//==============================================================================
bool VaporFolkDelayAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* VaporFolkDelayAudioProcessor::createEditor()
{
    return new VaporFolkDelayAudioProcessorEditor (*this);
}

//==============================================================================
void VaporFolkDelayAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
	auto state = apvts.copyState();
	std::unique_ptr<juce::XmlElement> xml(state.createXml());
	if (xml != nullptr)
	{
		copyXmlToBinary(*xml, destData);
	}
}

void VaporFolkDelayAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
	std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
	if (xmlState != nullptr)
	{
		if (xmlState->hasTagName(apvts.state.getType()))
		{
			apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
		}
	}
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VaporFolkDelayAudioProcessor();
}

//==============================================================================
// This creates a new parameter layout for the AudioProcessorValueTreeState
juce::AudioProcessorValueTreeState::ParameterLayout VaporFolkDelayAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
	// Add parameters here

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mix", 1 },
        "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f, 1.0f),
        0.5f));
    
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "smear", 1 },
        "Smear",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f, 1.0f),
        0.35f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "feedback", 1 },
        "Feedback",
        juce::NormalisableRange<float>(0.0f, 0.95f, 0.001f, 1.0f),
        0.4f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "delayTime", 1 },
        "Delay Time",
        juce::NormalisableRange<float>(20.0f, 2000.0f, 1.0f, 0.5f),
        350.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "warp", 1 },
        "Warp",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
        0.25f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "warmth", 1 },
        "Warmth",
        juce::NormalisableRange<float>(120.0f, 16000.0f, 1.0f, 0.25f),
        4500.0f));

	layout.add(std::make_unique<juce::AudioParameterChoice>(
		juce::ParameterID{ "stereoMode", 1 },
		"Stereo Mode",
		juce::StringArray{ "Mono", "Stereo", "Ping Pong" },
		0));
	layout.add(std::make_unique<juce::AudioParameterFloat>(
		juce::ParameterID{ "warpRate", 1 },
		"Warp Rate",
		juce::NormalisableRange<float>(0.05f, 8.0f, 0.01f, 0.5f),
		0.85f));
	layout.add(std::make_unique<juce::AudioParameterChoice>(
		juce::ParameterID{ "warpLfoType", 1 },
		"Warp LFO Shape",
		juce::StringArray{ "Triangle", "Saw", "Square", "Random Sine", "Random Square" },
		0));
	layout.add(std::make_unique<juce::AudioParameterFloat>(
		juce::ParameterID{ "grainSize", 1 },
		"Grain Size",
		juce::NormalisableRange<float>(15.0f, 150.0f, 0.1f, 0.6f),
		55.0f));
	layout.add(std::make_unique<juce::AudioParameterFloat>(
		juce::ParameterID{ "grainDensity", 1 },
		"Density",
		juce::NormalisableRange<float>(1.0f, 4.0f, 0.01f, 1.0f),
		2.5f));
	layout.add(std::make_unique<juce::AudioParameterFloat>(
		juce::ParameterID{ "timeRate", 1 },
		"Time Flow",
		juce::NormalisableRange<float>(0.1f, 1.0f, 0.01f, 1.0f),
		1.0f));
	layout.add(std::make_unique<juce::AudioParameterFloat>(
		juce::ParameterID{ "textureJitter", 1 },
		"Scatter",
		juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
		0.15f));
	layout.add(std::make_unique<juce::AudioParameterFloat>(
		juce::ParameterID{ "pitchSteps", 1 },
		"Pitch Steps",
		juce::NormalisableRange<float>(-24.0f, 0.0f, 0.5f, 1.0f),
		0.0f));
	layout.add(std::make_unique<juce::AudioParameterFloat>(
		juce::ParameterID{ "dryMix", 1 },
		"Dry Mix",
		juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f, 1.0f),
		1.0f));
    
	return layout;
}
