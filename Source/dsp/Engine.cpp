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
    dryOut.setSize (2, maxBlock, false, false, true);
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
    wetMix.reset (sr, 0.02);
    topologyFade.reset (sr, 0.018);
    parallelNorm.reset (sr, 0.02);
    inputGain.setCurrentAndTargetValue (1.0f);
    outputGain.setCurrentAndTargetValue (1.0f);
    macroSmooth.setCurrentAndTargetValue (0.0f);
    routingFade.setCurrentAndTargetValue (0.0f);
    ceilingGain.setCurrentAndTargetValue (dbToGain (-0.3f));
    wetMix.setCurrentAndTargetValue (0.0f);
    topologyFade.setCurrentAndTargetValue (1.0f);
    parallelNorm.setCurrentAndTargetValue (1.0f);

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
    dryOut.clear();
    parallelSum.clear();
    previousOut.clear();
    inRmsL = inRmsR = inPeakL = inPeakR = 0.0f;
    outRmsL = outRmsR = outPeakL = outPeakR = 0.0f;
    inputMeter.clip.store (false);
    outputMeter.clip.store (false);
    gainReductionDb.store (0.0f);
    topologyPrimed = false;
    lastEqOn = false;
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

    parallelNorm.setTargetValue (1.0f / static_cast<float> (active));
    for (int c = 0; c < buffer.getNumChannels(); ++c)
        buffer.copyFrom (c, 0, parallelSum, std::min (c, 1), 0, n);
    for (int i = 0; i < n; ++i)
    {
        const float norm = parallelNorm.getNextValue();
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            buffer.getWritePointer (c)[i] *= norm;
    }
}

void Engine::processEq (juce::AudioBuffer<float>& buffer, const EngineParams& params)
{
    if (! params.eqOn)
        return;

    bool anyBand = false;
    for (int i = 0; i < kNumEqBands; ++i)
        if (std::abs (params.eqDb[static_cast<size_t> (i)]) > 0.001f)
            anyBand = true;
    if (! anyBand)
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

        float outL = delayedL * limEnv;
        float outR = delayedR * limEnv;
        maxGr = std::min (maxGr, limEnv);

        if (std::abs (outL) > ceiling)
            outL = std::copysign (ceiling, outL);
        if (std::abs (outR) > ceiling)
            outR = std::copysign (ceiling, outR);

        l[i] = outL;
        if (r != l) r[i] = outR;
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
    wetMix.setTargetValue (params.macro > 1.0e-6f ? 1.0f : 0.0f);

    bool topologyChanged = false;
    if (topologyPrimed)
    {
        if (params.routing != lastRouting)
            topologyChanged = true;
        for (int b = 0; b < kNumBanks; ++b)
        {
            if (params.banks[static_cast<size_t> (b)].type != lastBankType[static_cast<size_t> (b)]
                || params.banks[static_cast<size_t> (b)].on != lastBankOn[static_cast<size_t> (b)])
                topologyChanged = true;
        }
    }
    if (topologyChanged)
        topologyFade.setCurrentAndTargetValue (0.0f);
    topologyFade.setTargetValue (1.0f);

    const bool inputUnity = std::abs (params.inputTrimDb) < 1.0e-6f
                            && ! inputGain.isSmoothing()
                            && std::abs (inputGain.getCurrentValue() - 1.0f) < 1.0e-7f;
    if (! inputUnity)
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = inputGain.getNextValue();
            for (int c = 0; c < buffer.getNumChannels(); ++c)
                buffer.getWritePointer (c)[i] *= g;
        }
    }
    else
    {
        inputGain.setCurrentAndTargetValue (1.0f);
    }

    updateMeters (inputMeter, buffer, inRmsL, inRmsR, inPeakL, inPeakR, inHoldL, inHoldR);

    dryCopy.makeCopyOf (buffer, true);
    dryOut.makeCopyOf (buffer, true);

    const bool fullyDry = params.macro <= 1.0e-6f
                          && ! wetMix.isSmoothing()
                          && wetMix.getCurrentValue() <= 1.0e-6f
                          && ! topologyFade.isSmoothing()
                          && topologyFade.getCurrentValue() >= 0.999f;

    auto applyOutputTrim = [&] (juce::AudioBuffer<float>& dest)
    {
        const bool outputUnity = std::abs (params.outputTrimDb) < 1.0e-6f
                                 && ! outputGain.isSmoothing()
                                 && std::abs (outputGain.getCurrentValue() - 1.0f) < 1.0e-7f;
        if (outputUnity)
        {
            outputGain.setCurrentAndTargetValue (1.0f);
            return;
        }
        for (int i = 0; i < n; ++i)
        {
            const float g = outputGain.getNextValue();
            for (int c = 0; c < dest.getNumChannels(); ++c)
                dest.getWritePointer (c)[i] *= g;
        }
    };

    if (fullyDry)
    {
        applyOutputTrim (dryOut);
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            buffer.copyFrom (c, 0, dryOut, std::min (c, dryOut.getNumChannels() - 1), 0, n);

        // Keep wet DSP warm so leaving macro 0 does not start from empty delay lines.
        const float macroNow = macroSmooth.getCurrentValue();
        for (int i = 0; i < n; ++i)
            macroSmooth.getNextValue();
        juce::ignoreUnused (macroNow);
        seriesOut.makeCopyOf (dryCopy, true);
        processBanksSeries (seriesOut, params, 0.0f);
        for (int i = 0; i < n; ++i)
        {
            wetMix.getNextValue();
            routingFade.getNextValue();
            topologyFade.getNextValue();
        }

        updateMeters (outputMeter, buffer, outRmsL, outRmsR, outPeakL, outPeakR, outHoldL, outHoldR);
        previousOut.makeCopyOf (buffer, true);
        lastRouting = params.routing;
        for (int b = 0; b < kNumBanks; ++b)
        {
            lastBankType[static_cast<size_t> (b)] = params.banks[static_cast<size_t> (b)].type;
            lastBankOn[static_cast<size_t> (b)] = params.banks[static_cast<size_t> (b)].on;
        }
        topologyPrimed = true;
        return;
    }

    const float macroNow = macroSmooth.getCurrentValue();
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

    processEq (buffer, params);

    const bool outputUnity = std::abs (params.outputTrimDb) < 1.0e-6f
                             && ! outputGain.isSmoothing()
                             && std::abs (outputGain.getCurrentValue() - 1.0f) < 1.0e-7f;
    if (outputUnity)
    {
        outputGain.setCurrentAndTargetValue (1.0f);
        dryOut.makeCopyOf (dryCopy, true);
    }
    else
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = outputGain.getNextValue();
            for (int c = 0; c < buffer.getNumChannels(); ++c)
                buffer.getWritePointer (c)[i] *= g;
            for (int c = 0; c < dryOut.getNumChannels(); ++c)
                dryOut.getWritePointer (c)[i] *= g;
        }
    }

    processLimiter (buffer, params);

    float lastL = previousOut.getNumSamples() > 0 ? previousOut.getSample (0, std::max (0, previousOut.getNumSamples() - 1)) : 0.0f;
    float lastR = previousOut.getNumSamples() > 0 ? previousOut.getSample (std::min (1, previousOut.getNumChannels() - 1), std::max (0, previousOut.getNumSamples() - 1)) : lastL;

    for (int i = 0; i < n; ++i)
    {
        const float wet = wetMix.getNextValue();
        const float topo = topologyFade.getNextValue();
        for (int c = 0; c < buffer.getNumChannels(); ++c)
        {
            const int src = std::min (c, 1);
            const float dry = dryOut.getSample (src, i);
            const float wetSample = buffer.getSample (c, i);
            float mixed = dry * (1.0f - wet) + wetSample * wet;
            if (topo < 0.999f)
            {
                const float held = (c == 0 ? lastL : lastR);
                mixed = held * (1.0f - topo) + mixed * topo;
            }
            buffer.getWritePointer (c)[i] = mixed;
        }
        lastL = buffer.getSample (0, i);
        lastR = buffer.getNumChannels() > 1 ? buffer.getSample (1, i) : lastL;
    }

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

    previousOut.makeCopyOf (buffer, true);
    lastRouting = params.routing;
    for (int b = 0; b < kNumBanks; ++b)
    {
        lastBankType[static_cast<size_t> (b)] = params.banks[static_cast<size_t> (b)].type;
        lastBankOn[static_cast<size_t> (b)] = params.banks[static_cast<size_t> (b)].on;
    }
    topologyPrimed = true;
}
} // namespace bfk
