#pragma once
#include "Common.h"
#include "Parameters.h"
#include "DSP.h"
#include <atomic>
#include <vector>

class BonkAudioProcessor : public juce::AudioProcessor
{
public:
    BonkAudioProcessor();
    ~BonkAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BONK"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Message-thread only. Randomises PUNCH / CRUNCH / CLIP (levels stay untouched).
    void randomize();

    juce::AudioProcessorValueTreeState apvts;

    // Peak meters, written by the audio thread, consumed (exchange(0)) by the GUI.
    std::atomic<float> inPeak { 0.f }, outPeak { 0.f };

private:
    void processChunk (float* L, float* R, int n);

    struct Params
    {
        std::atomic<float> *inGain, *outGain, *mix,
                           *punchAttack, *punchSustain, *punchAmount, *punchDetect,
                           *crunchDrive, *crunchAmount, *crunchTone, *crunchMode,
                           *clipIntensity, *clipCeiling, *clipMode;
    } p {};

    double sampleRate = 44100.0;
    int maxBlock = 512;

    bonk::dsp::TransientShaper shaper;
    bonk::dsp::Smoother inGainSm, outGainSm, mixSm;            // base rate
    bonk::dsp::Smoother driveSm, crunchAmtSm, clipPreSm, ceilSm; // oversampled rate

    juce::dsp::Oversampling<float> oversampling { 2, 1,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true };

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 4096 };
    std::vector<float> dryBuf;       // preallocated: 2 * maxBlock
    float toneState[2] { 0.f, 0.f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BonkAudioProcessor)
};
