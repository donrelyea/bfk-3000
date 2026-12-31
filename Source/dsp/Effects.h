#pragma once

#include "DspUtils.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace bfk
{
struct FxContext
{
    float amount = 0.0f;
    bool sync = true;
    int division = 4;
    float bpm = 120.0f;
    float sampleRate = 44100.0f;
};

class FxBank
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer, int fxType, const FxContext& ctx);

private:
    void processLp (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processHp (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processBp (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processBitcrush (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processGrain (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processDistortion (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processReverb (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processDelay (juce::AudioBuffer<float>& buffer, const FxContext& ctx, bool dub);
    void processPhaser (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processFlanger (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processFreqShift (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processTape (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processPitch (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processTremolo (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processWidener (juce::AudioBuffer<float>& buffer, const FxContext& ctx);
    void processBeatRepeat (juce::AudioBuffer<float>& buffer, const FxContext& ctx);

    float timeSeconds (const FxContext& ctx, float unsyncedMin, float unsyncedMax) const noexcept;

    double sr = 44100.0;
    int maxBlock = 512;

    LadderFilter ladderL, ladderR;
    Svf svfL, svfR;
    Biquad bpL, bpR;

    float crushHoldL = 0, crushHoldR = 0;
    int crushCounter = 0;

    DelayLine grainL, grainR;
    float grainPhase = 0.0f;
    Noise noise;

    DelayLine distOsL, distOsR;
    float distPrevL = 0, distPrevR = 0;

    static constexpr int kNumCombs = 6;
    static constexpr int kNumAllpass = 3;
    DelayLine combL[kNumCombs], combR[kNumCombs];
    float combDampL[kNumCombs] {}, combDampR[kNumCombs] {};
    DelayLine apL[kNumAllpass], apR[kNumAllpass];

    DelayLine delayL, delayR;
    OnePole dubLpL, dubLpR;
    Biquad dubBpL, dubBpR;
    float delayFbL = 0, delayFbR = 0;

    static constexpr int kPhaserStages = 6;
    float phaserL[kPhaserStages] {}, phaserR[kPhaserStages] {};
    float phaserPhase = 0.0f;

    DelayLine flangerL, flangerR;
    float flangerPhase = 0.0f;
    float flangerFbL = 0, flangerFbR = 0;

    Hilbert hilbertL, hilbertR;
    float shiftPhase = 0.0f;

    DelayLine tapeL, tapeR;
    float wowPhase = 0.0f, flutterPhase = 0.0f;
    OnePole tapeLpL, tapeLpR;
    Noise tapeNoise;

    DelayLine pitchL, pitchR;
    float pitchPhase = 0.0f;

    float tremPhase = 0.0f;

    DelayLine haasL, haasR;

    DelayLine stutterL, stutterR;
    int stutterLen = 1;
    int stutterPos = 0;
    bool stuttering = false;
    float lastAmount = 0.0f;
    float delaySmooth = 0.0f;
    float grainDelaySmooth = 0.0f;
    float grainJitter = 0.0f;
    float haasSmooth = 0.0f;
    float crushAmtSmooth = 0.0f;
    float stutterFade = 0.0f;
    int lastFxType = 0;
    float typeFade = 1.0f;
};
} // namespace bfk
