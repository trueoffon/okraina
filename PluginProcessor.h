#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
#include <atomic>

struct HaasPreset
{
    juce::String name;
    int rateIndex;
    float glideMs;
    float macroAmount;
    std::array<int, 8> channels;
    std::array<float, 8> delays;
};

class HaasSequencerAudioProcessor : public juce::AudioProcessor
{
public:
    HaasSequencerAudioProcessor();
    ~HaasSequencerAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void randomizePattern();
    void mutatePattern();
    void mirrorPattern();
    void shiftPattern (int dir);
    void resetPattern();

    juce::AudioProcessorValueTreeState apvts;
    std::vector<HaasPreset> presets;

    std::atomic<int> activeStep { 0 };
    std::atomic<float> currentDelayMsL { 0.0f };
    std::atomic<float> currentDelayMsR { 0.0f };
    std::atomic<float> phaseCorrelation { 1.0f };

    static constexpr int scopeSize = 128;
    std::array<std::atomic<float>, scopeSize> scopeL;
    std::array<std::atomic<float>, scopeSize> scopeR;
    std::atomic<int> scopeWritePos { 0 };

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void initPresets();
    float hermiteInterpolate (const std::vector<float>& buf, int mask, float readPos) const;

    static constexpr int bufferSize = 32768;
    static constexpr int bufferMask = bufferSize - 1;
    std::vector<float> delayBufferL;
    std::vector<float> delayBufferR;
    int writeIndex = 0;

    std::atomic<bool> isPrepared { false };
    double currentSampleRate = 44100.0;

    // Кэшированные указатели параметров
    std::atomic<float>* pMacro     = nullptr;
    std::atomic<float>* pWidth     = nullptr;
    std::atomic<float>* pSat       = nullptr;
    std::atomic<float>* pDirt      = nullptr;
    std::atomic<float>* pFlutter   = nullptr;
    std::atomic<float>* pCrossfeed = nullptr;
    std::atomic<float>* pInvertR   = nullptr;
    std::atomic<float>* pMonoTest  = nullptr;
    std::atomic<float>* pDelta     = nullptr;
    std::atomic<float>* pLimiter   = nullptr;

    std::array<std::atomic<float>*, 8> pStepCh;
    std::array<std::atomic<float>*, 8> pStepDel;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothDelayL;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothDelayR;

    float dcInL = 0.0f, dcOutL = 0.0f, dcInR = 0.0f, dcOutR = 0.0f;
    float holdL = 0.0f, holdR = 0.0f;
    int crushCounter = 0;
    double flutterPhase = 0.0;

    double internalPhase = 0.0;
    int currentPresetIndex = 0;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HaasSequencerAudioProcessor)
};
