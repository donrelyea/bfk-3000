#include "Engine.h"
#include <cmath>

namespace bfk
{
void Engine::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    maxBlock = std::max (maxBlockSize, 16);
    lookahead = std::max (32, static_cast<int> (sr * 0.0015));

    for (auto& bank : banks)
        bank.prepare (sr, maxBlock);

    dryCopy.setSize (2, maxBlock, false, false, true);
    parallelSum.setSize (2, maxBlock, false, false, true);
    bankScratch.setSize (2, maxBlock, false, false, true);
    seriesOut.setSize (2, maxBlock, false, false, true);
    parallelOut.setSize (2, maxBlock, false, false, true);
    previousOut.setSize (2, maxBlock, false, false, true);

    inputGain.reset (sr, 0.02);
    outputGain.reset (sr, 0.02);
    macroSmooth.reset (sr, 0.03);
    routingFade.reset (sr, 0.02);
    ceilingGain.reset (sr, 0.02);
    inputGain.setCurrentAndTargetValue (1.0f);
    outputGain.setCurrentAndTargetValue (1.0f);
    macroSmooth.setCurrentAndTargetValue (0.0f);
    routingFade.setCurrentAndTargetValue (0.0f);
    ceilingGain.setCurrentAndTargetValue (dbToGain (-0.3f));

    lookL.prepare (lookahead + 8);
    lookR.prepare (lookahead + 8);
    reset();
}

void Engine::reset()
{
    for (auto& bank : banks)
        bank.reset();
    for (int i = 0; i < kNumEqBands; ++i)
    {
        eqL[static_cast<size_t> (i)].reset();
        eqR[static_cast<size_t> (i)].reset();
        lastEqDb[static_cast<size_t> (i)] = 999.0f;
    }
    lookL.reset();
    lookR.reset();
    limEnv = 1.0f;
    dryCopy.clear();
    parallelSum.clear();
    previousOut.clear();
    inRmsL = inRmsR = inPeakL = inPeakR = 0.0f;
    outRmsL = outRmsR = outPeakL = outPeakR = 0.0f;
    inputMeter.clip.store (false);
    outputMeter.clip.store (false);
    gainReductionDb.store (0.0f);
}

void Engine::updateMeters (MeterState& meter, const juce::AudioBuffer<float>& buffer,
                           float& rmsEnvL, float& rmsEnvR, float& peakHoldL, float& peakHoldR,
                           int& peakHoldCountL, int& peakHoldCountR)
{
    const int n = buffer.getNumSamples();
    const auto* l = buffer.getReadPointer (0);
    const auto* r = buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : l;
    float sumL = 0.0f, sumR = 0.0f, pkL = 0.0f, pkR = 0.0f;
    bool clipped = false;
    for (int i = 0; i < n; ++i)
    {
        const float a = l[i];
        const float b = r[i];
        sumL += a * a;
        sumR += b * b;
        pkL = std::max (pkL, std::abs (a));
        pkR = std::max (pkR, std::abs (b));
        if (std::abs (a) >= 0.999f || std::abs (b) >= 0.999f)
            clipped = true;
    }
    const float rmsL = std::sqrt (sumL / static_cast<float> (std::max (n, 1)));
    const float rmsR = std::sqrt (sumR / static_cast<float> (std::max (n, 1)));
    const float coeff = std::exp (-static_cast<float> (n) / (0.30f * static_cast<float> (sr)));
    rmsEnvL = rmsL + coeff * (rmsEnvL - rmsL);
    rmsEnvR = rmsR + coeff * (rmsEnvR - rmsR);

    const int holdSamples = static_cast<int> (sr * 1.0);
    if (pkL >= peakHoldL) { peakHoldL = pkL; peakHoldCountL = holdSamples; }
    else
    {
        peakHoldCountL -= n;
        if (peakHoldCountL <= 0)
            peakHoldL *= 0.92f;
    }
    if (pkR >= peakHoldR) { peakHoldR = pkR; peakHoldCountR = holdSamples; }
    else
    {
        peakHoldCountR -= n;
        if (peakHoldCountR <= 0)
            peakHoldR *= 0.92f;
    }

    meter.rmsL.store (rmsEnvL);
    meter.rmsR.store (rmsEnvR);
    meter.peakL.store (peakHoldL);
    meter.peakR.store (peakHoldR);
    if (clipped)
        meter.clip.store (true);
}

void Engine::processBanksSeries (juce::AudioBuffer<float>& buffer, const EngineParams& params, float macro)
{
    for (int b = 0; b < kNumBanks; ++b)
    {
        const auto& bank = params.banks[static_cast<size_t> (b)];
        const float mapped = mapBankSweep (macro, bank.minV, bank.maxV, bank.invert);
        bankActive[static_cast<size_t> (b)].store (bank.on && bank.type != Off ? mapped : 0.0f);
        if (! bank.on || bank.type == Off)
            continue;

        FxContext ctx;
        ctx.amount = mapped;
        ctx.sync = bank.sync;
        ctx.division = bank.division;
        ctx.bpm = params.bpm;
        ctx.sampleRate = static_cast<float> (sr);
        banks[static_cast<size_t> (b)].process (buffer, bank.type, ctx);
    }
}

void Engine::processBanksParallel (juce::AudioBuffer<float>& buffer, const EngineParams& params, float macro)
{
    const int n = buffer.getNumSamples();
    parallelSum.clear();
    int active = 0;

    for (int b = 0; b < kNumBanks; ++b)
    {
        const auto& bank = params.banks[static_cast<size_t> (b)];
        const float mapped = mapBankSweep (macro, bank.minV, bank.maxV, bank.invert);
        bankActive[static_cast<size_t> (b)].store (bank.on && bank.type != Off ? mapped : 0.0f);
        if (! bank.on || bank.type == Off)
            continue;

        bankScratch.makeCopyOf (buffer, true);
        FxContext ctx;
        ctx.amount = mapped;
        ctx.sync = bank.sync;
        ctx.division = bank.division;
        ctx.bpm = params.bpm;
        ctx.sampleRate = static_cast<float> (sr);
        banks[static_cast<size_t> (b)].process (bankScratch, bank.type, ctx);
        for (int c = 0; c < 2; ++c)
            parallelSum.addFrom (c, 0, bankScratch, c, 0, n);
        ++active;
    }

    if (active == 0)
        return;

    const float norm = 1.0f / static_cast<float> (active);
    for (int c = 0; c < buffer.getNumChannels(); ++c)
        buffer.copyFrom (c, 0, parallelSum, std::min (c, 1), 0, n);
    buffer.applyGain (norm);
}

void Engine::processEq (juce::AudioBuffer<float>& buffer, const EngineParams& params)
{
    if (! params.eqOn)
        return;

    bool changed = params.eqOn != lastEqOn;
    for (int i = 0; i < kNumEqBands; ++i)
        if (std::abs (params.eqDb[static_cast<size_t> (i)] - lastEqDb[static_cast<size_t> (i)]) > 0.001f)
            changed = true;

    if (changed)
    {
        for (int i = 0; i < kNumEqBands; ++i)
        {
            const float g = params.eqDb[static_cast<size_t> (i)];
            eqL[static_cast<size_t> (i)].setPeaking (kEqFrequencies[static_cast<size_t> (i)], 1.4f, g, static_cast<float> (sr));
            eqR[static_cast<size_t> (i)].setPeaking (kEqFrequencies[static_cast<size_t> (i)], 1.4f, g, static_cast<float> (sr));
            lastEqDb[static_cast<size_t> (i)] = g;
        }
        lastEqOn = params.eqOn;
    }

    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float xL = l[i];
        float xR = r[i];
        for (int b = 0; b < kNumEqBands; ++b)
        {
            xL = eqL[static_cast<size_t> (b)].process (xL);
            xR = eqR[static_cast<size_t> (b)].process (xR);
        }
        l[i] = xL;
        if (r != l) r[i] = xR;
    }
}

void Engine::processLimiter (juce::AudioBuffer<float>& buffer, const EngineParams& params)
{
    if (! params.limiterOn)
    {
        gainReductionDb.store (0.0f);
        return;
    }

    const float targetCeiling = dbToGain (params.limiterCeilingDb);
    if (targetCeiling < ceilingGain.getCurrentValue())
        ceilingGain.setCurrentAndTargetValue (targetCeiling);
    else
        ceilingGain.setTargetValue (targetCeiling);
    lastCeilingDb = params.limiterCeilingDb;
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    const float release = std::exp (-1.0f / (0.05f * static_cast<float> (sr)));
    float maxGr = 1.0f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float ceiling = std::min (ceilingGain.getNextValue(), targetCeiling);
        lookL.write (l[i]);
        lookR.write (r[i]);
        const float delayedL = lookL.read (static_cast<float> (lookahead));
        const float delayedR = lookR.read (static_cast<float> (lookahead));

        const float peak = std::max (std::abs (l[i]), std::abs (r[i]));
        const float truePeak = std::max (peak, 0.5f * (std::abs (l[i]) + std::abs (delayedL)));
        const float needed = truePeak > ceiling ? (ceiling / std::max (truePeak, 1.0e-8f)) : 1.0f;
        if (needed < limEnv)
            limEnv = needed;
        else
            limEnv = needed + release * (limEnv - needed);

        l[i] = delayedL * limEnv;
        if (r != l) r[i] = delayedR * limEnv;
        maxGr = std::min (maxGr, limEnv);

        if (std::abs (l[i]) > ceiling)
            l[i] = std::copysign (ceiling, l[i]);
        if (r != l && std::abs (r[i]) > ceiling)
            r[i] = std::copysign (ceiling, r[i]);
    }

    gainReductionDb.store (gainToDb (maxGr));
}

void Engine::process (juce::AudioBuffer<float>& buffer, const EngineParams& params)
{
    const int n = buffer.getNumSamples();
    if (n <= 0)
        return;

    if (buffer.getNumChannels() == 1)
    {
        // Engine expects stereo work buffers; duplicate mono into channel 1 if present.
    }

    inputGain.setTargetValue (dbToGain (params.inputTrimDb));
    outputGain.setTargetValue (dbToGain (params.outputTrimDb));
    macroSmooth.setTargetValue (clamp01 (params.macro));
    routingFade.setTargetValue (params.routing == 1 ? 1.0f : 0.0f);

    for (int i = 0; i < n; ++i)
    {
        const float g = inputGain.getNextValue();
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            buffer.getWritePointer (c)[i] *= g;
    }

    updateMeters (inputMeter, buffer, inRmsL, inRmsR, inPeakL, inPeakR, inHoldL, inHoldR);

    dryCopy.makeCopyOf (buffer, true);

    const float macroNow = macroSmooth.getCurrentValue();
    // Advance smoother across the block after capturing a representative value.
    for (int i = 0; i < n; ++i)
        macroSmooth.getNextValue();
    const float macroEnd = macroSmooth.getCurrentValue();
    const float macro = 0.5f * (macroNow + macroEnd);

    const bool fading = routingFade.isSmoothing() || params.routing != lastRouting;
    if (fading)
    {
        seriesOut.makeCopyOf (dryCopy, true);
        parallelOut.makeCopyOf (dryCopy, true);
        processBanksSeries (seriesOut, params, macro);
        processBanksParallel (parallelOut, params, macro);
        for (int i = 0; i < n; ++i)
        {
            const float fade = routingFade.getNextValue();
            for (int c = 0; c < buffer.getNumChannels(); ++c)
            {
                const int src = std::min (c, 1);
                buffer.getWritePointer (c)[i] = seriesOut.getSample (src, i) * (1.0f - fade)
                                              + parallelOut.getSample (src, i) * fade;
            }
        }
    }
    else if (params.routing == 1)
    {
        processBanksParallel (buffer, params, macro);
        routingFade.setCurrentAndTargetValue (1.0f);
    }
    else
    {
        processBanksSeries (buffer, params, macro);
        routingFade.setCurrentAndTargetValue (0.0f);
    }
    lastRouting = params.routing;

    processEq (buffer, params);

    for (int i = 0; i < n; ++i)
    {
        const float g = outputGain.getNextValue();
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            buffer.getWritePointer (c)[i] *= g;
    }

    processLimiter (buffer, params);
    updateMeters (outputMeter, buffer, outRmsL, outRmsR, outPeakL, outPeakR, outHoldL, outHoldR);

    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        auto* x = buffer.getWritePointer (c);
        for (int i = 0; i < n; ++i)
        {
            if (! std::isfinite (x[i]))
                x[i] = 0.0f;
        }
    }
}
} // namespace bfk
