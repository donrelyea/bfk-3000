#include "../Source/PluginProcessor.h"
#include "../Source/Parameters.h"
#include "../Source/Presets.h"
#include "../Source/dsp/DspUtils.h"

#include <cmath>
#include <iostream>
#include <tuple>

namespace
{
int gFails = 0;

void expect (bool cond, const juce::String& msg)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << msg << std::endl;
        ++gFails;
    }
    else
    {
        std::cout << "PASS: " << msg << std::endl;
    }
}

bool bufferFinite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)))
                return false;
    return true;
}

void fillSine (juce::AudioBuffer<float>& b, double sr, float hz, float amp)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float s = amp * std::sin (2.0f * juce::MathConstants<float>::pi * hz * static_cast<float> (i) / static_cast<float> (sr));
        for (int c = 0; c < b.getNumChannels(); ++c)
            b.setSample (c, i, s * (c == 0 ? 1.0f : 0.85f));
    }
}

void fillIndependentStereo (juce::AudioBuffer<float>& b, double sr, int startSample)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float t = static_cast<float> (startSample + i) / static_cast<float> (sr);
        b.setSample (0, i, 0.37f * std::sin (2.0f * juce::MathConstants<float>::pi * 220.0f * t));
        if (b.getNumChannels() > 1)
            b.setSample (1, i, 0.29f * std::sin (2.0f * juce::MathConstants<float>::pi * 330.0f * t + 0.7f));
    }
}

float maxAdjacentJump (const juce::AudioBuffer<float>& b)
{
    float jump = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 1; i < b.getNumSamples(); ++i)
            jump = std::max (jump, std::abs (b.getSample (c, i) - b.getSample (c, i - 1)));
    return jump;
}

int countClicks (const juce::AudioBuffer<float>& b, float jumpThreshold)
{
    int clicks = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
    {
        for (int i = 2; i < b.getNumSamples(); ++i)
        {
            const float d1 = b.getSample (c, i) - b.getSample (c, i - 1);
            const float d0 = b.getSample (c, i - 1) - b.getSample (c, i - 2);
            if (std::abs (d1) > jumpThreshold && std::abs (d1) > 6.0f * std::abs (d0) + 0.02f)
                ++clicks;
        }
    }
    return clicks;
}

void setParam (BFKAudioProcessor& proc, const juce::String& id, float denorm)
{
    if (auto* p = proc.apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (denorm));
}

float maxAbs (const juce::AudioBuffer<float>& b)
{
    float m = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        m = std::max (m, b.getMagnitude (c, 0, b.getNumSamples()));
    return m;
}
} // namespace

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    juce::ignoreUnused (argc, argv);

    expect (std::abs (bfk::mapBankSweep (0.0f, 0.2f, 0.8f, false) - 0.2f) < 1.0e-5f, "sweep min at macro 0");
    expect (std::abs (bfk::mapBankSweep (1.0f, 0.2f, 0.8f, false) - 0.8f) < 1.0e-5f, "sweep max at macro 1");
    expect (std::abs (bfk::mapBankSweep (0.0f, 0.2f, 0.8f, true) - 0.8f) < 1.0e-5f, "invert sweep starts at max");
    expect (std::abs (bfk::mapBankSweep (1.0f, 0.2f, 0.8f, true) - 0.2f) < 1.0e-5f, "invert sweep ends at min");
    expect (std::abs (bfk::mapBankSweep (0.5f, 0.0f, 1.0f, false) - 0.5f) < 1.0e-5f, "mid sweep");

    expect (std::abs (bfk::divisionToBeats (0) - 4.0f) < 1.0e-6f, "1/1 beats");
    expect (std::abs (bfk::divisionToBeats (4) - 0.5f) < 1.0e-6f, "1/8 beats");
    expect (std::abs (bfk::divisionToBeats (6) - (1.0f / 3.0f)) < 1.0e-6f, "1/8T beats");
    expect (std::abs (bfk::syncedSeconds (120.0f, 2) - 0.5f) < 1.0e-5f, "1/4 at 120 BPM is 0.5s");
    expect (std::abs (bfk::syncedSeconds (60.0f, 4) - 0.5f) < 1.0e-5f, "1/8 at 60 BPM is 0.5s");
    expect (std::abs (bfk::syncedSeconds (0.0f, 2) - 0.5f) < 1.0e-5f, "BPM fallback uses 120");
    expect (bfk::fxUsesTempo (bfk::RegularDelay) && bfk::fxUsesTempo (bfk::BeatRepeat), "tempo FX flagged");
    expect (! bfk::fxUsesTempo (bfk::Distortion), "non-tempo FX not flagged");

    BFKAudioProcessor proc;
    proc.prepareToPlay (48000.0, 512);
    juce::MidiBuffer midi;

    for (int type = 1; type < bfk::kNumFxTypes; ++type)
    {
        bfk::resetToDefaults (proc.apvts);
        setParam (proc, bfk::ParameterIds::macro, 0.75f);
        setParam (proc, bfk::bankParamId (0, "Type"), static_cast<float> (type));
        setParam (proc, bfk::bankParamId (0, "On"), 1.0f);
        setParam (proc, bfk::ParameterIds::limiterOn, 0.0f);

        juce::AudioBuffer<float> buf (2, 512);
        bool finite = true;
        for (int block = 0; block < 8; ++block)
        {
            fillSine (buf, 48000.0, 220.0f, 0.4f);
            proc.processBlock (buf, midi);
            finite = finite && bufferFinite (buf);
        }
        expect (finite, juce::String ("FX finite: ") + bfk::kFxTypeNames[static_cast<size_t> (type)]);
    }

    auto renderOnce = [&] (int routing) -> juce::AudioBuffer<float>
    {
        bfk::resetToDefaults (proc.apvts);
        setParam (proc, bfk::ParameterIds::macro, 0.8f);
        setParam (proc, bfk::ParameterIds::routing, static_cast<float> (routing));
        setParam (proc, bfk::ParameterIds::limiterOn, 0.0f);
        setParam (proc, bfk::bankParamId (0, "Type"), static_cast<float> (bfk::Distortion));
        setParam (proc, bfk::bankParamId (1, "Type"), static_cast<float> (bfk::HPFilter));
        juce::AudioBuffer<float> buf (2, 512);
        for (int i = 0; i < 6; ++i)
        {
            fillSine (buf, 48000.0, 330.0f, 0.35f);
            proc.processBlock (buf, midi);
        }
        return buf;
    };

    auto series = renderOnce (0);
    auto parallel = renderOnce (1);
    float diff = 0.0f;
    for (int i = 0; i < series.getNumSamples(); ++i)
        diff += std::abs (series.getSample (0, i) - parallel.getSample (0, i));
    expect (bufferFinite (series) && bufferFinite (parallel), "series/parallel finite");
    expect (diff > 0.01f, "series and parallel routing differ");

    bfk::resetToDefaults (proc.apvts);
    setParam (proc, bfk::ParameterIds::macro, 0.75f);
    setParam (proc, bfk::ParameterIds::eqOn, 1.0f);
    setParam (proc, "eq1k", 12.0f);
    setParam (proc, bfk::ParameterIds::limiterOn, 0.0f);
    juce::AudioBuffer<float> eqBuf (2, 512);
    fillSine (eqBuf, 48000.0, 1000.0f, 0.2f);
    const float before = maxAbs (eqBuf);
    for (int i = 0; i < 12; ++i)
    {
        fillSine (eqBuf, 48000.0, 1000.0f, 0.2f);
        proc.processBlock (eqBuf, midi);
    }
    expect (bufferFinite (eqBuf), "EQ finite");
    expect (maxAbs (eqBuf) > before * 1.5f, "EQ boost raises 1 kHz level");

    bfk::resetToDefaults (proc.apvts);
    setParam (proc, bfk::ParameterIds::macro, 0.75f);
    setParam (proc, bfk::ParameterIds::limiterOn, 1.0f);
    setParam (proc, bfk::ParameterIds::limiterCeiling, -6.0f);
    setParam (proc, bfk::ParameterIds::outputTrim, 12.0f);
    juce::AudioBuffer<float> limBuf (2, 512);
    float peak = 0.0f;
    for (int i = 0; i < 20; ++i)
    {
        fillSine (limBuf, 48000.0, 180.0f, 0.95f);
        proc.processBlock (limBuf, midi);
        if (i >= 4)
            peak = std::max (peak, maxAbs (limBuf));
    }
    const float ceiling = bfk::dbToGain (-6.0f);
    expect (bufferFinite (limBuf), "limiter finite");
    expect (peak <= ceiling + 0.02f, "limiter ceiling enforcement");

    static constexpr const char* kOriginalFactoryNames[] {
        "Init", "DJ Washout", "Dub Space Throw", "Industrial Crush", "Lo-Fi Tape Melt",
        "Riser To Drop", "Stereo Collapse & Bloom", "Glitch Breakdown", "Sci-Fi Frequency Warp",
        "Shimmer Cathedral", "Acid Filter Sweep", "Parallel Chaos",
        "Glass Nave", "Halo Drift", "Wide Chapel Air", "Octave Mist", "Falling Halo",
        "Resonant Morph", "Bandpass Chase", "Filter Crossfade", "Phaser Drive Rise", "Notch To Open",
        "Tape Echo Lane", "Dotted Dub Ride", "Grain Pocket", "Night Bus Delay", "Filter Dub Chop",
        "Drum Build Washout", "Drum Crush Drop",
        "Guitar Shoegaze Bloom", "Guitar Fuzz Phase Swell",
        "Synth Pad Cathedral", "Synth Riser Morph",
        "Mono Ladder Sweep", "Mono Acid Morph",
        "Vocal Radio to Hall", "Vocal Dub Throw", "Vocal Angelic Halo"
    };
    static constexpr const char* kBassFactoryNames[] {
        "Bass Guitar Grit Swell", "Bass Guitar Dub Sub",
        "DnB Reese Morph", "DnB Neuro Filter Rip", "DnB Tempo Wobble",
        "Acid Squelch Arp", "Acid Phase Runner", "Acid Sub Transition"
    };
    constexpr int kOriginalFactoryCount = 38;
    constexpr int kBassFactoryCount = 8;

    expect (proc.getNumFactoryPresets() == kOriginalFactoryCount + kBassFactoryCount, "factory bank is original 38 plus 8 Bass presets");
    expect (juce::String (bfk::getFactoryPresets().front().name) == "Init", "original Init preset kept");
    expect (juce::String (bfk::getFactoryPresets()[11].name) == "Parallel Chaos", "original 12 presets kept");
    expect (static_cast<int> (bfk::getFactoryPresets().size()) == proc.getNumFactoryPresets(), "processor factory count matches bank");

    bool originalsIntact = static_cast<int> (bfk::getFactoryPresets().size()) >= kOriginalFactoryCount;
    for (int i = 0; i < kOriginalFactoryCount && originalsIntact; ++i)
        originalsIntact = juce::String (bfk::getFactoryPresets()[static_cast<size_t> (i)].name) == kOriginalFactoryNames[i];
    expect (originalsIntact, "all 38 original factory presets kept in order");
    bool originalCategoriesIntact = true;
    for (int i = 0; i < kOriginalFactoryCount; ++i)
        originalCategoriesIntact = originalCategoriesIntact
            && juce::String (bfk::getFactoryPresets()[static_cast<size_t> (i)].category) != "Bass";
    expect (originalCategoriesIntact, "original factory presets stay outside the Bass category");

    int bassCount = 0;
    bool bassNamesMatch = true;
    for (int i = 0; i < proc.getNumFactoryPresets(); ++i)
    {
        const auto& preset = bfk::getFactoryPresets()[static_cast<size_t> (i)];
        if (juce::String (preset.category) == "Bass")
        {
            if (bassCount >= kBassFactoryCount
                || juce::String (preset.name) != kBassFactoryNames[bassCount])
                bassNamesMatch = false;
            ++bassCount;
        }
    }
    expect (bassCount == kBassFactoryCount, "Bass category contains 8 factory presets");
    expect (bassNamesMatch, "Bass preset names match the factory bank");

    for (int i = 0; i < proc.getNumFactoryPresets(); ++i)
    {
        proc.setCurrentProgram (i);
        expect (proc.getCurrentProgram() == i, juce::String ("factory preset index: ") + juce::String (i));
        expect (proc.getProgramName (i) == juce::String (bfk::getFactoryPresets()[static_cast<size_t> (i)].name),
                juce::String ("factory preset name at index ") + juce::String (i));
        expect (proc.getCurrentPresetName() == proc.getProgramName (i),
                juce::String ("loaded factory preset name: ") + proc.getProgramName (i));

        std::vector<float> loaded;
        for (auto* param : proc.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
                loaded.push_back (rp->getValue());

        proc.loadFactoryPreset ((i + 1) % proc.getNumFactoryPresets());
        proc.loadFactoryPreset (i);

        bool roundTrip = true;
        int idx = 0;
        for (auto* param : proc.getParameters())
        {
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            {
                if (std::abs (rp->getValue() - loaded[static_cast<size_t> (idx)]) > 1.0e-4f)
                    roundTrip = false;
                ++idx;
            }
        }
        expect (roundTrip, juce::String ("factory preset round-trip: ") + proc.getProgramName (i));

        bool finite = true;
        for (float macro : { 0.0f, 0.5f, 1.0f })
        {
            setParam (proc, bfk::ParameterIds::macro, macro);
            juce::AudioBuffer<float> buf (2, 256);
            fillSine (buf, 48000.0, 196.0f, 0.3f);
            proc.processBlock (buf, midi);
            finite = finite && bufferFinite (buf);
        }
        expect (finite, juce::String ("preset loads: ") + proc.getProgramName (i));
    }

    {
        auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                           .getChildFile ("bfk-3000-preset-test");
        tempDir.deleteRecursively();
        tempDir.createDirectory();
        bfk::setUserPresetDirectoryOverride (tempDir);

        proc.loadFactoryPreset (9); // Shimmer Cathedral
        setParam (proc, bfk::ParameterIds::macro, 0.77f);
        setParam (proc, bfk::ParameterIds::inputTrim, 3.5f);
        setParam (proc, bfk::bankParamId (0, "Min"), 0.22f);
        setParam (proc, bfk::bankParamId (1, "Invert"), 1.0f);

        std::vector<float> saved;
        for (auto* param : proc.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
                saved.push_back (rp->getValue());

        auto presetFile = tempDir.getChildFile ("RoundTrip.bfkpreset");
        expect (proc.saveUserPreset (presetFile), "user preset saved");
        expect (presetFile.existsAsFile(), "user preset file exists");

        proc.loadFactoryPreset (0);
        expect (proc.loadUserPreset (presetFile), "user preset loaded");

        bool match = true;
        int idx = 0;
        for (auto* param : proc.getParameters())
        {
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            {
                if (std::abs (rp->getValue() - saved[static_cast<size_t> (idx)]) > 1.0e-4f)
                    match = false;
                ++idx;
            }
        }
        expect (match, "user preset round-trip restores every parameter");
        expect (proc.getUserPresets().size() == 1, "saved user preset appears in scan");

        bfk::setUserPresetDirectoryOverride ({});
        tempDir.deleteRecursively();
    }

    {
        constexpr double sr = 48000.0;
        constexpr int block = 256;
        constexpr int warmupBlocks = 24;
        constexpr int measureBlocks = 24;
        juce::AudioBuffer<float> dry (2, block), wet (2, block);

        auto settleAndNull = [&] (const juce::String& label)
        {
            setParam (proc, bfk::ParameterIds::macro, 0.0f);
            setParam (proc, bfk::ParameterIds::inputTrim, 0.0f);
            setParam (proc, bfk::ParameterIds::outputTrim, 0.0f);

            int samplePos = 0;
            float maxDiffL = 0.0f, maxDiffR = 0.0f;
            double sumIn = 0.0, sumOut = 0.0;
            float peakIn = 0.0f, peakOut = 0.0f;
            int counted = 0;
            bool finite = true;
            bool channelsIndependent = true;

            for (int b = 0; b < warmupBlocks + measureBlocks; ++b)
            {
                fillIndependentStereo (dry, sr, samplePos);
                wet.makeCopyOf (dry);
                proc.processBlock (wet, midi);
                finite = finite && bufferFinite (wet);
                if (b >= warmupBlocks)
                {
                    for (int i = 0; i < block; ++i)
                    {
                        const float inL = dry.getSample (0, i);
                        const float inR = dry.getSample (1, i);
                        const float outL = wet.getSample (0, i);
                        const float outR = wet.getSample (1, i);
                        maxDiffL = std::max (maxDiffL, std::abs (outL - inL));
                        maxDiffR = std::max (maxDiffR, std::abs (outR - inR));
                        sumIn += 0.5 * (inL * inL + inR * inR);
                        sumOut += 0.5 * (outL * outL + outR * outR);
                        peakIn = std::max (peakIn, std::max (std::abs (inL), std::abs (inR)));
                        peakOut = std::max (peakOut, std::max (std::abs (outL), std::abs (outR)));
                        ++counted;
                        // Independent L/R: a width/M-S leak would put 220 Hz energy on the right
                        // or 330 Hz energy on the left.
                        if (std::abs (outL - inL) > 1.0e-5f || std::abs (outR - inR) > 1.0e-5f)
                            channelsIndependent = false;
                    }
                }
                samplePos += block;
            }

            const float rmsIn = counted > 0 ? std::sqrt (static_cast<float> (sumIn / counted)) : 0.0f;
            const float rmsOut = counted > 0 ? std::sqrt (static_cast<float> (sumOut / counted)) : 0.0f;
            const float rmsDb = 20.0f * std::log10 (std::max (rmsOut, 1.0e-12f) / std::max (rmsIn, 1.0e-12f));
            const float peakDb = 20.0f * std::log10 (std::max (peakOut, 1.0e-12f) / std::max (peakIn, 1.0e-12f));

            expect (finite, label + " passthrough finite");
            expect (maxDiffL < 1.0e-5f && maxDiffR < 1.0e-5f,
                    label + " null L/R maxDiff L=" + juce::String (maxDiffL, 8) + " R=" + juce::String (maxDiffR, 8));
            expect (channelsIndependent, label + " stereo channels remain independent");
            expect (std::abs (rmsDb) < 0.1f, label + " RMS delta " + juce::String (rmsDb, 4) + " dB");
            expect (std::abs (peakDb) < 0.1f, label + " peak delta " + juce::String (peakDb, 4) + " dB");
        };

        bfk::resetToDefaults (proc.apvts);
        settleAndNull ("default Init state");

        for (int i = 0; i < proc.getNumFactoryPresets(); ++i)
        {
            proc.loadFactoryPreset (i);
            settleAndNull (juce::String ("preset ") + proc.getProgramName (i));
        }

        proc.loadFactoryPreset (1); // DJ Washout, includes stereo widener
        setParam (proc, bfk::ParameterIds::macro, 0.65f);
        for (int b = 0; b < 12; ++b)
        {
            fillIndependentStereo (wet, sr, b * block);
            proc.processBlock (wet, midi);
        }
        settleAndNull ("return to macro 0 after DJ Washout sweep");
    }

    {
        constexpr double sr = 48000.0;
        constexpr int block = 256;
        juce::AudioBuffer<float> buf (2, block);

        auto renderBlocks = [&] (int count, int& samplePos)
        {
            float worstJump = 0.0f;
            int clicks = 0;
            bool finite = true;
            float blockPeak = 0.0f;
            for (int b = 0; b < count; ++b)
            {
                fillIndependentStereo (buf, sr, samplePos);
                proc.processBlock (buf, midi);
                samplePos += block;
                finite = finite && bufferFinite (buf);
                worstJump = std::max (worstJump, maxAdjacentJump (buf));
                clicks += countClicks (buf, 0.45f);
                blockPeak = std::max (blockPeak, maxAbs (buf));
            }
            return std::tuple<bool, float, int, float> { finite, worstJump, clicks, blockPeak };
        };

        for (int i = 0; i < proc.getNumFactoryPresets(); ++i)
        {
            proc.loadFactoryPreset (i);
            int samplePos = 0;
            auto steady = renderBlocks (16, samplePos);
            expect (std::get<0> (steady), juce::String ("steady finite: ") + proc.getProgramName (i));
            expect (std::get<3> (steady) < 1.6f, juce::String ("steady peak bounded: ") + proc.getProgramName (i));
            expect (std::get<2> (steady) == 0, juce::String ("steady no clicks: ") + proc.getProgramName (i)
                    + " clicks=" + juce::String (std::get<2> (steady))
                    + " jump=" + juce::String (std::get<1> (steady), 4));

            float sweepJump = 0.0f;
            int sweepClicks = 0;
            bool sweepFinite = true;
            float sweepPeak = 0.0f;
            for (int step = 0; step <= 20; ++step)
            {
                setParam (proc, bfk::ParameterIds::macro, static_cast<float> (step) / 20.0f);
                auto chunk = renderBlocks (2, samplePos);
                sweepFinite = sweepFinite && std::get<0> (chunk);
                sweepJump = std::max (sweepJump, std::get<1> (chunk));
                sweepClicks += std::get<2> (chunk);
                sweepPeak = std::max (sweepPeak, std::get<3> (chunk));
            }
            for (int step = 20; step >= 0; --step)
            {
                setParam (proc, bfk::ParameterIds::macro, static_cast<float> (step) / 20.0f);
                auto chunk = renderBlocks (2, samplePos);
                sweepFinite = sweepFinite && std::get<0> (chunk);
                sweepJump = std::max (sweepJump, std::get<1> (chunk));
                sweepClicks += std::get<2> (chunk);
                sweepPeak = std::max (sweepPeak, std::get<3> (chunk));
            }
            expect (sweepFinite, juce::String ("sweep finite: ") + proc.getProgramName (i));
            expect (sweepPeak < 1.8f, juce::String ("sweep peak bounded: ") + proc.getProgramName (i));
            expect (sweepClicks == 0, juce::String ("sweep no clicks: ") + proc.getProgramName (i)
                    + " clicks=" + juce::String (sweepClicks)
                    + " jump=" + juce::String (sweepJump, 4));
        }

        int samplePos = 0;
        proc.loadFactoryPreset (0);
        renderBlocks (8, samplePos);
        int changeClicks = 0;
        bool changeFinite = true;
        float changePeak = 0.0f;
        float changeJump = 0.0f;
        for (int i = 0; i < proc.getNumFactoryPresets(); ++i)
        {
            proc.setCurrentProgram (i);
            auto chunk = renderBlocks (4, samplePos);
            changeFinite = changeFinite && std::get<0> (chunk);
            changeClicks += std::get<2> (chunk);
            changePeak = std::max (changePeak, std::get<3> (chunk));
            changeJump = std::max (changeJump, std::get<1> (chunk));
        }
        expect (changeFinite, "preset changes finite");
        expect (changePeak < 1.8f, "preset changes peak bounded");
        expect (changeClicks == 0, juce::String ("preset changes no clicks clicks=") + juce::String (changeClicks)
                + " jump=" + juce::String (changeJump, 4));
    }

    juce::MemoryBlock state;
    proc.getStateInformation (state);
    BFKAudioProcessor restored;
    restored.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
    expect (restored.apvts.state.isValid(), "state restore valid");

    {
        proc.loadFactoryPreset (11); // Parallel Chaos
        setParam (proc, bfk::ParameterIds::macro, 0.68f);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        expect (editor != nullptr, "editor created");
        editor->setSize (1220, 680);
        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        expect (image.isValid() && image.getWidth() > 0, "UI snapshot valid");
        juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile ("bfk-3000-ui.png");
        if (argc > 1)
            out = juce::File (juce::String (argv[1]));
        juce::PNGImageFormat png;
        juce::FileOutputStream stream (out);
        expect (stream.openedOk() && png.writeImageToStream (image, stream), "wrote bfk-3000-ui.png");
        std::cout << "UI snapshot: " << out.getFullPathName() << std::endl;
    }

    proc.releaseResources();

    if (gFails > 0)
    {
        std::cerr << gFails << " test(s) failed" << std::endl;
        return 1;
    }

    std::cout << "All tests passed" << std::endl;
    return 0;
}
