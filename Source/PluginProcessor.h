#pragma once

#include "Parameters.h"
#include "Presets.h"
#include "UserPresets.h"
#include "dsp/Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

class BFKAudioProcessor : public juce::AudioProcessor
{
public:
    BFKAudioProcessor();
    ~BFKAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    bfk::Engine engine;

    float getHostBpm() const noexcept { return hostBpm.load(); }
    int getCurrentProgramIndex() const noexcept { return currentProgram; }

    void loadFactoryPreset (int index);
    void refreshUserPresets();
    int getNumFactoryPresets() const;
    bool saveUserPreset (const juce::File& file);
    bool loadUserPreset (const juce::File& file);
    juce::String getCurrentPresetName() const;
    const std::vector<bfk::UserPresetInfo>& getUserPresets() const noexcept { return userPresets; }

private:
    struct BankParamPtrs
    {
        std::atomic<float>* on = nullptr;
        std::atomic<float>* type = nullptr;
        std::atomic<float>* minV = nullptr;
        std::atomic<float>* maxV = nullptr;
        std::atomic<float>* invert = nullptr;
        std::atomic<float>* sync = nullptr;
        std::atomic<float>* div = nullptr;
    };

    void cacheParameterPointers();
    bfk::EngineParams readParams() const;
    float readHostBpm() const;

    std::atomic<float>* inputTrimParam = nullptr;
    std::atomic<float>* outputTrimParam = nullptr;
    std::atomic<float>* macroParam = nullptr;
    std::atomic<float>* routingParam = nullptr;
    std::atomic<float>* eqOnParam = nullptr;
    std::atomic<float>* limiterOnParam = nullptr;
    std::atomic<float>* limiterCeilingParam = nullptr;
    std::array<std::atomic<float>*, bfk::kNumEqBands> eqParams {};
    std::array<BankParamPtrs, bfk::kNumBanks> bankParams {};

    std::atomic<float> hostBpm { bfk::kDefaultBpm };
    int currentProgram = 0;
    juce::String currentPresetName { "Init" };
    std::vector<bfk::UserPresetInfo> userPresets;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BFKAudioProcessor)
};
