#pragma once

#include "Effects.h"
#include "../Parameters.h"
#include <array>
#include <atomic>

namespace bfk
{
struct MeterState
{
    std::atomic<float> rmsL { 0.0f };
    std::atomic<float> rmsR { 0.0f };
    std::atomic<float> peakL { 0.0f };
    std::atomic<float> peakR { 0.0f };
    std::atomic<bool> clip { false };
};

struct BankRuntime
{
    bool on = true;
    int type = 0;
    float minV = 0.0f;
    float maxV = 1.0f;
    bool invert = false;
    bool sync = true;
    int division = 4;
};

struct EngineParams
{
    float inputTrimDb = 0.0f;
    float outputTrimDb = 0.0f;
    float macro = 0.0f;
    int routing = 0; // 0 series, 1 parallel
    bool eqOn = true;
    std::array<float, kNumEqBands> eqDb {};
    bool limiterOn = true;
    float limiterCeilingDb = -0.3f;
    float bpm = kDefaultBpm;
    std::array<BankRuntime, kNumBanks> banks {};
};

class Engine
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, const EngineParams& params);

    MeterState inputMeter;
    MeterState outputMeter;
    std::atomic<float> gainReductionDb { 0.0f };
    std::array<std::atomic<float>, kNumBanks> bankActive {};

private:
    void updateMeters (MeterState& meter, const juce::AudioBuffer<float>& buffer, float& rmsEnvL, float& rmsEnvR, float& peakHoldL, float& peakHoldR, int& peakHoldCountL, int& peakHoldCountR);
    void processEq (juce::AudioBuffer<float>& buffer, const EngineParams& params);
    void processLimiter (juce::AudioBuffer<float>& buffer, const EngineParams& params);
    void processBanksSeries (juce::AudioBuffer<float>& buffer, const EngineParams& params, float macro);
    void processBanksParallel (juce::AudioBuffer<float>& buffer, const EngineParams& params, float macro);

    double sr = 44100.0;
    int maxBlock = 512;
    std::array<FxBank, kNumBanks> banks;
    juce::AudioBuffer<float> dryCopy;
    juce::AudioBuffer<float> parallelSum;
    juce::AudioBuffer<float> bankScratch;
    juce::AudioBuffer<float> seriesOut;
    juce::AudioBuffer<float> parallelOut;
    juce::AudioBuffer<float> previousOut;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> macroSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> routingFade;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> ceilingGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> topologyFade;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> parallelNorm;

    std::array<Biquad, kNumEqBands> eqL, eqR;
    std::array<float, kNumEqBands> lastEqDb {};
    bool lastEqOn = true;

    DelayLine lookL, lookR;
    int lookahead = 64;
    float limEnv = 1.0f;
    float lastCeilingDb = -0.3f;

    float inRmsL = 0, inRmsR = 0, inPeakL = 0, inPeakR = 0;
    float outRmsL = 0, outRmsR = 0, outPeakL = 0, outPeakR = 0;
    int inHoldL = 0, inHoldR = 0, outHoldL = 0, outHoldR = 0;
    int lastRouting = 0;
    std::array<int, kNumBanks> lastBankType {};
    std::array<bool, kNumBanks> lastBankOn {};
    bool topologyPrimed = false;
    juce::AudioBuffer<float> dryOut;
};
} // namespace bfk
