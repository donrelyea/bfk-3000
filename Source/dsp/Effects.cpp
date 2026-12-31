#include "Effects.h"
#include "../Parameters.h"
#include <cmath>

namespace bfk
{
namespace
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }

float blockAmount (float start, float end, int i, int n) noexcept
{
    if (n <= 1)
        return end;
    return start + (end - start) * (static_cast<float> (i) / static_cast<float> (n - 1));
}

float smoothToward (float current, float target, float coeff) noexcept
{
    return target + coeff * (current - target);
}
} // namespace

void FxBank::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    maxBlock = maxBlockSize;
    const int maxDelay = static_cast<int> (sr * 4.0) + 64;
    const int shortDelay = static_cast<int> (sr * 0.08) + 32;

    ladderL.setSampleRate (static_cast<float> (sr));
    ladderR.setSampleRate (static_cast<float> (sr));

    grainL.prepare (maxDelay);
    grainR.prepare (maxDelay);
    distOsL.prepare (8);
    distOsR.prepare (8);

    const int combTune[kNumCombs] { 1557, 1617, 1491, 1422, 1277, 1356 };
    const int apTune[kNumAllpass] { 225, 556, 441 };
    const float srScale = static_cast<float> (sr / 44100.0);

    for (int i = 0; i < kNumCombs; ++i)
    {
        combL[i].prepare (static_cast<int> (combTune[i] * srScale) + 32);
        combR[i].prepare (static_cast<int> ((combTune[i] + 23) * srScale) + 32);
    }
    for (int i = 0; i < kNumAllpass; ++i)
    {
        apL[i].prepare (static_cast<int> (apTune[i] * srScale) + 16);
        apR[i].prepare (static_cast<int> ((apTune[i] + 23) * srScale) + 16);
    }

    delayL.prepare (maxDelay);
    delayR.prepare (maxDelay);
    flangerL.prepare (shortDelay);
    flangerR.prepare (shortDelay);
    tapeL.prepare (shortDelay);
    tapeR.prepare (shortDelay);
    pitchL.prepare (static_cast<int> (sr * 0.12) + 32);
    pitchR.prepare (static_cast<int> (sr * 0.12) + 32);
    haasL.prepare (static_cast<int> (sr * 0.04) + 16);
    haasR.prepare (static_cast<int> (sr * 0.04) + 16);
    stutterL.prepare (maxDelay);
    stutterR.prepare (maxDelay);

    dubLpL.setCutoff (1800.0f, static_cast<float> (sr));
    dubLpR.setCutoff (1800.0f, static_cast<float> (sr));
    tapeLpL.setCutoff (6500.0f, static_cast<float> (sr));
    tapeLpR.setCutoff (6500.0f, static_cast<float> (sr));

    reset();
}

void FxBank::reset()
{
    ladderL.reset(); ladderR.reset();
    svfL.reset(); svfR.reset();
    bpL.reset(); bpR.reset();
    crushHoldL = crushHoldR = 0.0f;
    crushCounter = 0;
    grainL.reset(); grainR.reset();
    grainPhase = 0.0f;
    distOsL.reset(); distOsR.reset();
    distPrevL = distPrevR = 0.0f;
    for (int i = 0; i < kNumCombs; ++i)
    {
        combL[i].reset(); combR[i].reset();
        combDampL[i] = combDampR[i] = 0.0f;
    }
    for (int i = 0; i < kNumAllpass; ++i)
    {
        apL[i].reset(); apR[i].reset();
    }
    delayL.reset(); delayR.reset();
    dubLpL.reset(); dubLpR.reset();
    dubBpL.reset(); dubBpR.reset();
    delayFbL = delayFbR = 0.0f;
    for (int i = 0; i < kPhaserStages; ++i)
        phaserL[i] = phaserR[i] = 0.0f;
    phaserPhase = 0.0f;
    flangerL.reset(); flangerR.reset();
    flangerPhase = 0.0f;
    flangerFbL = flangerFbR = 0.0f;
    hilbertL.reset(); hilbertR.reset();
    shiftPhase = 0.0f;
    tapeL.reset(); tapeR.reset();
    wowPhase = flutterPhase = 0.0f;
    tapeLpL.reset(); tapeLpR.reset();
    pitchL.reset(); pitchR.reset();
    pitchPhase = 0.0f;
    tremPhase = 0.0f;
    haasL.reset(); haasR.reset();
    stutterL.reset(); stutterR.reset();
    stutterLen = 1;
    stutterPos = 0;
    stuttering = false;
    lastAmount = 0.0f;
    delaySmooth = 0.0f;
    grainDelaySmooth = 0.0f;
    grainJitter = 0.0f;
    haasSmooth = 0.0f;
    crushAmtSmooth = 0.0f;
    stutterFade = 0.0f;
    lastFxType = 0;
    typeFade = 1.0f;
}

float FxBank::timeSeconds (const FxContext& ctx, float unsyncedMin, float unsyncedMax) const noexcept
{
    if (ctx.sync)
        return syncedSeconds (ctx.bpm, ctx.division);
    return lerp (unsyncedMin, unsyncedMax, ctx.amount);
}

void FxBank::process (juce::AudioBuffer<float>& buffer, int fxType, const FxContext& ctx)
{
    if (fxType <= Off || buffer.getNumChannels() < 1)
        return;

    if (fxType != lastFxType)
    {
        typeFade = 0.0f;
        lastFxType = fxType;
    }

    juce::AudioBuffer<float> dry;
    dry.makeCopyOf (buffer, true);

    switch (fxType)
    {
        case LPFilter:      processLp (buffer, ctx); break;
        case HPFilter:      processHp (buffer, ctx); break;
        case BandPass:      processBp (buffer, ctx); break;
        case Bitcrush:      processBitcrush (buffer, ctx); break;
        case GrainDelay:    processGrain (buffer, ctx); break;
        case Distortion:    processDistortion (buffer, ctx); break;
        case Reverb:        processReverb (buffer, ctx); break;
        case RegularDelay:  processDelay (buffer, ctx, false); break;
        case DubDelay:      processDelay (buffer, ctx, true); break;
        case Phaser:        processPhaser (buffer, ctx); break;
        case Flanger:       processFlanger (buffer, ctx); break;
        case FreqShifter:   processFreqShift (buffer, ctx); break;
        case TapeLoFi:      processTape (buffer, ctx); break;
        case PitchShifter:  processPitch (buffer, ctx); break;
        case Tremolo:       processTremolo (buffer, ctx); break;
        case StereoWidener: processWidener (buffer, ctx); break;
        case BeatRepeat:    processBeatRepeat (buffer, ctx); break;
        default: break;
    }

    if (typeFade < 1.0f)
    {
        const int n = buffer.getNumSamples();
        const float fadeInc = 1.0f / std::max (1.0f, 0.012f * static_cast<float> (sr));
        auto* l = buffer.getWritePointer (0);
        auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
        const auto* dL = dry.getReadPointer (0);
        const auto* dR = dry.getNumChannels() > 1 ? dry.getReadPointer (1) : dL;
        for (int i = 0; i < n; ++i)
        {
            typeFade = std::min (1.0f, typeFade + fadeInc);
            l[i] = lerp (dL[i], l[i], typeFade);
            if (r != l) r[i] = lerp (dR[i], r[i], typeFade);
        }
    }

    lastAmount = ctx.amount;
}

void FxBank::processLp (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float cutoff = 18000.0f * std::pow (0.012f, amt);
        const float reso = 0.12f + amt * 0.68f;
        ladderL.set (cutoff, reso);
        const float dryL = l[i];
        const float wetL = ladderL.processLP (dryL);
        l[i] = lerp (dryL, wetL, amt);
        if (r != l)
        {
            ladderR.set (cutoff, reso);
            const float dryR = r[i];
            r[i] = lerp (dryR, ladderR.processLP (dryR), amt);
        }
    }
}

void FxBank::processHp (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float cutoff = 30.0f * std::pow (180.0f, amt);
        const float q = 0.7f + amt * 3.6f;
        svfL.set (cutoff, q, static_cast<float> (sr));
        float lp, bp, hp;
        const float dryL = l[i];
        svfL.process (dryL, lp, bp, hp);
        l[i] = lerp (dryL, hp, amt);
        if (r != l)
        {
            svfR.set (cutoff, q, static_cast<float> (sr));
            const float dryR = r[i];
            svfR.process (dryR, lp, bp, hp);
            r[i] = lerp (dryR, hp, amt);
        }
    }
}

void FxBank::processBp (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float center = 80.0f * std::pow (80.0f, amt);
        const float q = 1.2f + amt * 6.5f;
        bpL.setBandpass (center, q, static_cast<float> (sr));
        const float dryL = l[i];
        l[i] = lerp (dryL, bpL.process (dryL), amt);
        if (r != l)
        {
            bpR.setBandpass (center, q, static_cast<float> (sr));
            const float dryR = r[i];
            r[i] = lerp (dryR, bpR.process (dryR), amt);
        }
    }
}

void FxBank::processBitcrush (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    const float coeff = std::exp (-1.0f / (0.008f * static_cast<float> (sr)));
    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        crushAmtSmooth = smoothToward (crushAmtSmooth, amt, coeff);
        const int hold = 1 + static_cast<int> (crushAmtSmooth * crushAmtSmooth * 48.0f);
        const float bits = lerp (16.0f, 3.0f, crushAmtSmooth);
        const float levels = std::pow (2.0f, bits);
        if (crushCounter <= 0)
        {
            crushHoldL = std::round (l[i] * levels) / levels;
            crushHoldR = std::round (r[i] * levels) / levels;
            crushCounter = hold;
        }
        --crushCounter;
        l[i] = lerp (l[i], crushHoldL, amt);
        if (r != l) r[i] = lerp (r[i], crushHoldR, amt);
    }
}

void FxBank::processGrain (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    const float delayCoeff = std::exp (-1.0f / (0.03f * static_cast<float> (sr)));
    const float jitterCoeff = std::exp (-1.0f / (0.012f * static_cast<float> (sr)));
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float delaySec = timeSeconds (ctx, 0.04f, 0.55f);
        const float delaySamp = delaySec * static_cast<float> (sr);
        if (grainDelaySmooth <= 1.0f)
            grainDelaySmooth = delaySamp;
        grainDelaySmooth = smoothToward (grainDelaySmooth, delaySamp, delayCoeff);
        const float grainSize = lerp (0.08f, 0.025f, amt) * static_cast<float> (sr);
        const float pitch = std::pow (2.0f, lerp (0.0f, amt > 0.5f ? 7.0f : -5.0f, amt) / 12.0f);
        const float scatter = amt * 0.22f * grainDelaySmooth;

        grainL.write (l[i]);
        grainR.write (r[i]);
        grainPhase += pitch;
        if (grainPhase >= grainSize)
            grainPhase -= grainSize;

        const float window = 0.5f - 0.5f * std::cos (kTwoPi * (grainPhase / std::max (grainSize, 1.0f)));
        grainJitter = smoothToward (grainJitter, scatter * noise.next(), jitterCoeff);
        const float wetL = grainL.read (grainDelaySmooth + grainPhase + grainJitter) * window;
        const float wetR = grainR.read (grainDelaySmooth * 1.03f + grainPhase - grainJitter * 0.7f) * window;
        l[i] = lerp (l[i], wetL + l[i] * 0.25f, amt);
        if (r != l) r[i] = lerp (r[i], wetR + r[i] * 0.25f, amt);
    }
}

void FxBank::processDistortion (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    auto shape = [] (float x, float drive, float makeup) noexcept
    {
        const float driven = x * drive;
        const float asym = driven + 0.18f * driven * driven;
        return fastTanh (asym) * makeup;
    };

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float drive = 1.0f + amt * 18.0f;
        const float makeup = 1.0f / (1.0f + amt * 2.4f);
        const float dryL = l[i];
        const float midL = 0.5f * (distPrevL + dryL);
        const float y0 = shape (midL, drive, makeup);
        const float y1 = shape (dryL, drive, makeup);
        distPrevL = dryL;
        l[i] = lerp (dryL, 0.5f * (y0 + y1), amt);

        if (r != l)
        {
            const float dryR = r[i];
            const float midR = 0.5f * (distPrevR + dryR);
            const float z0 = shape (midR, drive, makeup);
            const float z1 = shape (dryR, drive, makeup);
            distPrevR = dryR;
            r[i] = lerp (dryR, 0.5f * (z0 + z1), amt);
        }
    }
}

void FxBank::processReverb (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    const float combDelay[kNumCombs] {
        1557.0f * static_cast<float> (sr / 44100.0),
        1617.0f * static_cast<float> (sr / 44100.0),
        1491.0f * static_cast<float> (sr / 44100.0),
        1422.0f * static_cast<float> (sr / 44100.0),
        1277.0f * static_cast<float> (sr / 44100.0),
        1356.0f * static_cast<float> (sr / 44100.0)
    };
    const float apDelay[kNumAllpass] {
        225.0f * static_cast<float> (sr / 44100.0),
        556.0f * static_cast<float> (sr / 44100.0),
        441.0f * static_cast<float> (sr / 44100.0)
    };

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float feedback = 0.72f + amt * 0.22f;
        const float damp = 0.25f + amt * 0.35f;
        const float inL = l[i];
        const float inR = r[i];
        float accL = 0.0f, accR = 0.0f;
        for (int c = 0; c < kNumCombs; ++c)
        {
            const float yL = combL[c].read (combDelay[c]);
            const float yR = combR[c].read (combDelay[c] + 23.0f);
            combDampL[c] = flushDenormal (yL * (1.0f - damp) + combDampL[c] * damp);
            combDampR[c] = flushDenormal (yR * (1.0f - damp) + combDampR[c] * damp);
            combL[c].write (inL + combDampL[c] * feedback);
            combR[c].write (inR + combDampR[c] * feedback);
            accL += yL;
            accR += yR;
        }
        accL *= 0.18f;
        accR *= 0.18f;
        for (int a = 0; a < kNumAllpass; ++a)
        {
            const float bufL = apL[a].read (apDelay[a]);
            const float bufR = apR[a].read (apDelay[a] + 23.0f);
            const float yL = -accL + bufL;
            const float yR = -accR + bufR;
            apL[a].write (accL + bufL * 0.5f);
            apR[a].write (accR + bufR * 0.5f);
            accL = yL;
            accR = yR;
        }
        l[i] = lerp (inL, accL, amt);
        if (r != l) r[i] = lerp (inR, accR, amt);
    }
}

void FxBank::processDelay (juce::AudioBuffer<float>& buffer, const FxContext& ctx, bool dub)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    const float delayCoeff = std::exp (-1.0f / (0.04f * static_cast<float> (sr)));
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float delaySec = std::min (timeSeconds (ctx, 0.08f, 0.75f), 3.8f);
        const float delaySamp = delaySec * static_cast<float> (sr);
        if (delaySmooth <= 1.0f)
            delaySmooth = delaySamp;
        delaySmooth = smoothToward (delaySmooth, delaySamp, delayCoeff);
        const float fb = dub ? (0.25f + amt * 0.68f) : (0.12f + amt * 0.62f);
        dubBpL.setBandpass (900.0f + amt * 700.0f, 1.4f, static_cast<float> (sr));
        dubBpR.setBandpass (980.0f + amt * 700.0f, 1.4f, static_cast<float> (sr));

        const float inL = l[i];
        const float inR = r[i];
        float tapL = delayL.read (delaySmooth);
        float tapR = delayR.read (delaySmooth * (dub ? 1.0f : 1.01f));
        if (dub)
        {
            tapL = dubLpL.lp (dubBpL.process (tapL));
            tapR = dubLpR.lp (dubBpR.process (tapR));
            tapL = fastTanh (tapL * 1.35f);
            tapR = fastTanh (tapR * 1.35f);
        }
        delayL.write (inL + tapL * fb);
        delayR.write (inR + tapR * fb);
        l[i] = lerp (inL, tapL, amt);
        if (r != l) r[i] = lerp (inR, tapR, amt);
    }
}

void FxBank::processPhaser (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float rateHz = ctx.sync ? (1.0f / std::max (timeSeconds (ctx, 0.2f, 2.0f), 0.05f))
                                      : lerp (0.08f, 2.4f, amt);
        const float inc = kTwoPi * rateHz / static_cast<float> (sr);
        phaserPhase += inc;
        if (phaserPhase > kTwoPi) phaserPhase -= kTwoPi;
        const float lfoL = 0.5f + 0.5f * std::sin (phaserPhase);
        const float lfoR = 0.5f + 0.5f * std::sin (phaserPhase + 1.2f);
        const float coeffL = 0.15f + lfoL * (0.2f + amt * 0.7f);
        const float coeffR = 0.15f + lfoR * (0.2f + amt * 0.7f);

        float xL = l[i];
        float xR = r[i];
        const float dryL = xL;
        const float dryR = xR;
        for (int s = 0; s < kPhaserStages; ++s)
        {
            const float yL = -coeffL * xL + phaserL[s];
            phaserL[s] = flushDenormal (xL + coeffL * yL);
            xL = yL;
            const float yR = -coeffR * xR + phaserR[s];
            phaserR[s] = flushDenormal (xR + coeffR * yR);
            xR = yR;
        }
        l[i] = lerp (dryL, 0.5f * (dryL + xL), amt);
        if (r != l) r[i] = lerp (dryR, 0.5f * (dryR + xR), amt);
    }
}

void FxBank::processFlanger (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float rateHz = ctx.sync ? (1.0f / std::max (timeSeconds (ctx, 0.15f, 1.5f), 0.05f))
                                      : lerp (0.05f, 1.8f, amt);
        const float inc = kTwoPi * rateHz / static_cast<float> (sr);
        const float base = 0.0015f * static_cast<float> (sr);
        const float depth = (0.0008f + amt * 0.0045f) * static_cast<float> (sr);
        const float fb = amt * 0.72f;
        flangerPhase += inc;
        if (flangerPhase > kTwoPi) flangerPhase -= kTwoPi;
        const float dL = base + depth * (0.5f + 0.5f * std::sin (flangerPhase));
        const float dR = base + depth * (0.5f + 0.5f * std::sin (flangerPhase + 1.7f));
        const float dryL = l[i];
        const float dryR = r[i];
        flangerL.write (dryL + flangerFbL * fb);
        flangerR.write (dryR + flangerFbR * fb);
        flangerFbL = flangerL.read (dL);
        flangerFbR = flangerR.read (dR);
        l[i] = lerp (dryL, 0.5f * (dryL + flangerFbL), amt);
        if (r != l) r[i] = lerp (dryR, 0.5f * (dryR + flangerFbR), amt);
    }
}

void FxBank::processFreqShift (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float shiftHz = amt * 180.0f;
        const float ringHz = 40.0f + amt * 420.0f;
        shiftPhase += kTwoPi * shiftHz / static_cast<float> (sr);
        if (shiftPhase > kTwoPi) shiftPhase -= kTwoPi;
        const float c = std::cos (shiftPhase);
        const float s = std::sin (shiftPhase);
        const float dryL = l[i];
        const float dryR = r[i];
        float iL, qL, iR, qR;
        hilbertL.process (dryL, iL, qL);
        hilbertR.process (dryR, iR, qR);
        const float shiftedL = iL * c - qL * s;
        const float shiftedR = iR * c - qR * s;
        const float ring = std::sin (shiftPhase * (ringHz / std::max (shiftHz, 1.0f)));
        const float wetL = lerp (shiftedL, dryL * ring, 0.35f);
        const float wetR = lerp (shiftedR, dryR * ring, 0.35f);
        l[i] = lerp (dryL, wetL, amt);
        if (r != l) r[i] = lerp (dryR, wetR, amt);
    }
}

void FxBank::processTape (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    const float wowInc = kTwoPi * 0.45f / static_cast<float> (sr);
    const float flutInc = kTwoPi * 6.2f / static_cast<float> (sr);
    const float base = 0.008f * static_cast<float> (sr);
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        tapeLpL.setCutoff (lerp (12000.0f, 2800.0f, amt), static_cast<float> (sr));
        tapeLpR.setCutoff (lerp (12000.0f, 2800.0f, amt), static_cast<float> (sr));
        wowPhase += wowInc;
        flutterPhase += flutInc;
        if (wowPhase > kTwoPi) wowPhase -= kTwoPi;
        if (flutterPhase > kTwoPi) flutterPhase -= kTwoPi;
        const float mod = (std::sin (wowPhase) * 0.0035f + std::sin (flutterPhase) * 0.0007f) * amt * static_cast<float> (sr);
        const float dryL = l[i];
        const float dryR = r[i];
        tapeL.write (dryL);
        tapeR.write (dryR);
        float yL = tapeL.read (base + mod);
        float yR = tapeR.read (base + mod * 0.92f);
        yL = tapeLpL.lp (fastTanh (yL * (1.0f + amt * 1.4f)));
        yR = tapeLpR.lp (fastTanh (yR * (1.0f + amt * 1.4f)));
        yL += tapeNoise.next() * amt * 0.004f;
        yR += tapeNoise.next() * amt * 0.004f;
        l[i] = lerp (dryL, yL, amt);
        if (r != l) r[i] = lerp (dryR, yR, amt);
    }
}

void FxBank::processPitch (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    const float window = 0.045f * static_cast<float> (sr);
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float semis = lerp (-12.0f, 12.0f, amt);
        const float ratio = std::pow (2.0f, semis / 12.0f);
        const float dryL = l[i];
        const float dryR = r[i];
        pitchL.write (dryL);
        pitchR.write (dryR);
        pitchPhase += (1.0f - ratio);
        if (pitchPhase >= window) pitchPhase -= window;
        if (pitchPhase < 0.0f) pitchPhase += window;
        const float p2 = pitchPhase + window * 0.5f >= window ? pitchPhase - window * 0.5f : pitchPhase + window * 0.5f;
        const float w1 = 0.5f - 0.5f * std::cos (kTwoPi * pitchPhase / window);
        const float w2 = 1.0f - w1;
        const float wetL = pitchL.read (pitchPhase + 2.0f) * w1 + pitchL.read (p2 + 2.0f) * w2;
        const float wetR = pitchR.read (pitchPhase + 2.0f) * w1 + pitchR.read (p2 + 2.0f) * w2;
        const float mix = std::abs (amt - 0.5f) * 2.0f;
        l[i] = lerp (dryL, wetL, mix);
        if (r != l) r[i] = lerp (dryR, wetR, mix);
    }
}

void FxBank::processTremolo (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float rateHz = ctx.sync ? (1.0f / std::max (timeSeconds (ctx, 0.1f, 1.0f), 0.04f))
                                      : lerp (0.4f, 12.0f, amt);
        const float inc = kTwoPi * rateHz / static_cast<float> (sr);
        tremPhase += inc;
        if (tremPhase > kTwoPi) tremPhase -= kTwoPi;
        const float lfo = 0.5f + 0.5f * std::sin (tremPhase);
        const float pan = 0.5f + 0.5f * std::sin (tremPhase);
        const float gL = lerp (1.0f, lfo * (1.0f - amt * pan), amt);
        const float gR = lerp (1.0f, lfo * (1.0f - amt * (1.0f - pan)), amt);
        l[i] *= gL;
        if (r != l) r[i] *= gR;
    }
}

void FxBank::processWidener (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    if (buffer.getNumChannels() < 2)
        return;

    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    const float haasCoeff = std::exp (-1.0f / (0.02f * static_cast<float> (sr)));
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        const float width = 1.0f + amt; // 0 => 100% (identity), 1 => 200%
        const float haasTarget = amt * 0.012f * static_cast<float> (sr);
        haasSmooth = smoothToward (haasSmooth, haasTarget, haasCoeff);
        haasL.write (l[i]);
        haasR.write (r[i]);
        const float mid = 0.5f * (l[i] + r[i]);
        const float side = 0.5f * (l[i] - r[i]) * width;
        const float bloomL = haasL.read (1.0f + haasSmooth);
        const float bloomR = haasR.read (1.0f + haasSmooth * 1.15f);
        l[i] = mid + side + (bloomL - l[i]) * amt * 0.18f;
        r[i] = mid - side + (bloomR - r[i]) * amt * 0.18f;
    }
}

void FxBank::processBeatRepeat (juce::AudioBuffer<float>& buffer, const FxContext& ctx)
{
    const float amtStart = lastAmount;
    const float amtEnd = ctx.amount;
    const int n = buffer.getNumSamples();
    const float sliceSec = std::min (timeSeconds (ctx, 0.06f, 0.35f), 2.0f);
    const int slice = std::max (32, static_cast<int> (sliceSec * static_cast<float> (sr)));
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    const float fadeInc = 1.0f / std::max (1.0f, 0.008f * static_cast<float> (sr));

    if (amtEnd > 0.08f && lastAmount <= 0.08f)
    {
        stuttering = true;
        stutterLen = slice;
        stutterPos = 0;
    }
    if (amtEnd <= 0.05f)
        stuttering = false;

    for (int i = 0; i < n; ++i)
    {
        const float amt = blockAmount (amtStart, amtEnd, i, n);
        stutterL.write (l[i]);
        stutterR.write (r[i]);
        const float targetFade = (stuttering && stutterLen > 1) ? 1.0f : 0.0f;
        if (stutterFade < targetFade)
            stutterFade = std::min (targetFade, stutterFade + fadeInc);
        else if (stutterFade > targetFade)
            stutterFade = std::max (targetFade, stutterFade - fadeInc);

        if (stutterFade > 0.0f && stutterLen > 1)
        {
            float wetL = stutterL.read (static_cast<float> (stutterLen - stutterPos));
            float wetR = stutterR.read (static_cast<float> (stutterLen - stutterPos));
            const int fadeSamps = std::max (8, stutterLen / 16);
            if (stutterPos < fadeSamps)
            {
                const float x = static_cast<float> (stutterPos) / static_cast<float> (fadeSamps);
                wetL = lerp (l[i], wetL, x);
                wetR = lerp (r[i], wetR, x);
            }
            else if (stutterPos > stutterLen - fadeSamps)
            {
                const float x = static_cast<float> (stutterLen - stutterPos) / static_cast<float> (fadeSamps);
                wetL = lerp (l[i], wetL, x);
                wetR = lerp (r[i], wetR, x);
            }
            const float mix = amt * stutterFade;
            l[i] = lerp (l[i], wetL, mix);
            if (r != l) r[i] = lerp (r[i], wetR, mix);
            stutterPos = (stutterPos + 1) % stutterLen;
        }
    }
}
} // namespace bfk
