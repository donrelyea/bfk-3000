#include "Presets.h"

namespace bfk
{
namespace
{
FactoryPreset makeInit()
{
    FactoryPreset p { "Init", {} };
    p.values.push_back ({ ParameterIds::macro, 0.0f });
    p.values.push_back ({ ParameterIds::routing, 0.0f });
    p.values.push_back ({ ParameterIds::eqOn, 1.0f });
    p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
    p.values.push_back ({ ParameterIds::limiterCeiling, -0.3f });
    p.values.push_back ({ ParameterIds::inputTrim, 0.0f });
    p.values.push_back ({ ParameterIds::outputTrim, 0.0f });
    for (int i = 0; i < kNumEqBands; ++i)
        p.values.push_back ({ kEqBandIds[static_cast<size_t> (i)], 0.0f });
    p.values.clear();
    p.values.push_back ({ ParameterIds::macro, 0.0f });
    p.values.push_back ({ ParameterIds::routing, 0.0f });
    p.values.push_back ({ ParameterIds::inputTrim, 0.0f });
    p.values.push_back ({ ParameterIds::outputTrim, 0.0f });
    p.values.push_back ({ ParameterIds::eqOn, 1.0f });
    p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
    p.values.push_back ({ ParameterIds::limiterCeiling, -0.3f });
    for (int i = 0; i < kNumEqBands; ++i)
        p.values.push_back ({ kEqBandIds[static_cast<size_t> (i)], 0.0f });
    return p;
}
} // namespace

// Persistent ID storage so preset tables can point at stable C strings.
struct BankIds
{
    juce::String on, type, min, max, invert, sync, div;
};

static BankIds gBankIds[kNumBanks];
static bool gIdsReady = false;

static void ensureIds()
{
    if (gIdsReady)
        return;
    for (int b = 0; b < kNumBanks; ++b)
    {
        gBankIds[b].on = bankParamId (b, "On");
        gBankIds[b].type = bankParamId (b, "Type");
        gBankIds[b].min = bankParamId (b, "Min");
        gBankIds[b].max = bankParamId (b, "Max");
        gBankIds[b].invert = bankParamId (b, "Invert");
        gBankIds[b].sync = bankParamId (b, "Sync");
        gBankIds[b].div = bankParamId (b, "Div");
    }
    gIdsReady = true;
}

static void setBank (FactoryPreset& p, int bank, int type, float minV, float maxV, bool invert, bool sync, int div, bool enabled = true)
{
    ensureIds();
    p.values.push_back ({ gBankIds[bank].on.toRawUTF8(), enabled ? 1.0f : 0.0f });
    p.values.push_back ({ gBankIds[bank].type.toRawUTF8(), static_cast<float> (type) });
    p.values.push_back ({ gBankIds[bank].min.toRawUTF8(), minV });
    p.values.push_back ({ gBankIds[bank].max.toRawUTF8(), maxV });
    p.values.push_back ({ gBankIds[bank].invert.toRawUTF8(), invert ? 1.0f : 0.0f });
    p.values.push_back ({ gBankIds[bank].sync.toRawUTF8(), sync ? 1.0f : 0.0f });
    p.values.push_back ({ gBankIds[bank].div.toRawUTF8(), static_cast<float> (div) });
}

const std::vector<FactoryPreset>& getFactoryPresets()
{
    static std::vector<FactoryPreset> presets;
    static bool built = false;
    if (built)
        return presets;

    ensureIds();
    presets.clear();

    {
        auto p = makeInit();
        for (int b = 0; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4, true);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "DJ Washout", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        p.values.push_back ({ ParameterIds::routing, 0.0f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        setBank (p, 0, HPFilter, 0.0f, 0.85f, false, true, 4);
        setBank (p, 1, Reverb, 0.05f, 0.80f, false, true, 4);
        setBank (p, 2, RegularDelay, 0.0f, 0.55f, false, true, 4);
        setBank (p, 3, StereoWidener, 0.5f, 1.0f, false, true, 4);
        for (int b = 4; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Dub Space Throw", {} };
        p.values.push_back ({ ParameterIds::macro, 0.15f });
        p.values.push_back ({ ParameterIds::routing, 0.0f });
        setBank (p, 0, DubDelay, 0.10f, 0.90f, false, true, 5); // 1/8D
        setBank (p, 1, Reverb, 0.00f, 0.70f, false, true, 4);
        setBank (p, 2, LPFilter, 0.00f, 0.45f, false, true, 4);
        setBank (p, 3, TapeLoFi, 0.00f, 0.40f, false, true, 4);
        for (int b = 4; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Industrial Crush", {} };
        p.values.push_back ({ ParameterIds::macro, 0.2f });
        p.values.push_back ({ ParameterIds::routing, 0.0f });
        setBank (p, 0, Distortion, 0.15f, 0.95f, false, true, 4);
        setBank (p, 1, Bitcrush, 0.00f, 0.80f, false, true, 4);
        setBank (p, 2, HPFilter, 0.00f, 0.55f, false, true, 4);
        setBank (p, 3, BeatRepeat, 0.00f, 0.70f, false, true, 7);
        for (int b = 4; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Lo-Fi Tape Melt", {} };
        p.values.push_back ({ ParameterIds::macro, 0.1f });
        setBank (p, 0, TapeLoFi, 0.10f, 0.95f, false, true, 4);
        setBank (p, 1, LPFilter, 0.00f, 0.60f, false, true, 4);
        setBank (p, 2, Tremolo, 0.00f, 0.45f, false, true, 5);
        setBank (p, 3, Reverb, 0.05f, 0.40f, false, true, 4);
        for (int b = 4; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Riser To Drop", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, HPFilter, 0.00f, 0.90f, false, true, 4);
        setBank (p, 1, GrainDelay, 0.00f, 0.75f, false, true, 4);
        setBank (p, 2, Phaser, 0.00f, 0.80f, false, true, 2);
        setBank (p, 3, Distortion, 0.00f, 0.55f, false, true, 4);
        setBank (p, 4, Reverb, 0.70f, 0.10f, true, true, 4); // inverted wash drops away
        for (int b = 5; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Stereo Collapse & Bloom", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, StereoWidener, 0.00f, 1.00f, false, true, 4);
        setBank (p, 1, Flanger, 0.00f, 0.55f, false, true, 3);
        setBank (p, 2, Reverb, 0.00f, 0.50f, false, true, 4);
        for (int b = 3; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Glitch Breakdown", {} };
        p.values.push_back ({ ParameterIds::macro, 0.25f });
        p.values.push_back ({ ParameterIds::routing, 1.0f });
        setBank (p, 0, BeatRepeat, 0.10f, 0.95f, false, true, 7);
        setBank (p, 1, Bitcrush, 0.00f, 0.70f, false, true, 8);
        setBank (p, 2, GrainDelay, 0.00f, 0.80f, false, true, 6);
        setBank (p, 3, FreqShifter, 0.00f, 0.60f, false, true, 4);
        for (int b = 4; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Sci-Fi Frequency Warp", {} };
        p.values.push_back ({ ParameterIds::macro, 0.1f });
        setBank (p, 0, FreqShifter, 0.00f, 0.90f, false, true, 4);
        setBank (p, 1, Phaser, 0.10f, 0.85f, false, true, 4);
        setBank (p, 2, PitchShifter, 0.50f, 0.85f, false, true, 4);
        setBank (p, 3, BandPass, 0.20f, 0.80f, false, true, 4);
        for (int b = 4; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Shimmer Cathedral", {} };
        p.values.push_back ({ ParameterIds::macro, 0.2f });
        setBank (p, 0, Reverb, 0.20f, 0.95f, false, true, 4);
        setBank (p, 1, PitchShifter, 0.50f, 1.00f, false, true, 4);
        setBank (p, 2, RegularDelay, 0.00f, 0.45f, false, true, 3);
        setBank (p, 3, StereoWidener, 0.50f, 0.90f, false, true, 4);
        p.values.push_back ({ "eq6k3", 2.5f });
        p.values.push_back ({ "eq12k", 3.5f });
        for (int b = 4; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Acid Filter Sweep", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, LPFilter, 0.05f, 0.92f, false, true, 4);
        setBank (p, 1, Distortion, 0.10f, 0.55f, false, true, 4);
        setBank (p, 2, RegularDelay, 0.00f, 0.35f, false, true, 7);
        for (int b = 3; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Parallel Chaos", {} };
        p.values.push_back ({ ParameterIds::macro, 0.35f });
        p.values.push_back ({ ParameterIds::routing, 1.0f });
        setBank (p, 0, DubDelay, 0.20f, 0.85f, false, true, 4);
        setBank (p, 1, Phaser, 0.10f, 0.80f, true, true, 5);
        setBank (p, 2, Bitcrush, 0.00f, 0.65f, false, true, 4);
        setBank (p, 3, GrainDelay, 0.10f, 0.75f, false, true, 6);
        setBank (p, 4, Tremolo, 0.00f, 0.70f, false, true, 7);
        setBank (p, 5, FreqShifter, 0.00f, 0.50f, true, true, 4);
        setBank (p, 6, Reverb, 0.15f, 0.70f, false, true, 4);
        setBank (p, 7, StereoWidener, 0.40f, 1.00f, false, true, 4);
        presets.push_back (std::move (p));
    }

    built = true;
    return presets;
}

void resetToDefaults (juce::AudioProcessorValueTreeState& apvts)
{
    for (auto* param : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

void applyFactoryPreset (juce::AudioProcessorValueTreeState& apvts, int index)
{
    const auto& presets = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, static_cast<int> (presets.size())))
        return;

    resetToDefaults (apvts);
    for (const auto& v : presets[static_cast<size_t> (index)].values)
    {
        if (auto* p = apvts.getParameter (v.id))
            p->setValueNotifyingHost (p->convertTo0to1 (v.value));
    }
}
} // namespace bfk
