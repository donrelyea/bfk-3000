#include "Presets.h"

namespace bfk
{
namespace
{
FactoryPreset makeInit()
{
    FactoryPreset p { "Init", "Factory", {} };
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
        FactoryPreset p { "DJ Washout", "Factory", {} };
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
        FactoryPreset p { "Dub Space Throw", "Factory", {} };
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
        FactoryPreset p { "Industrial Crush", "Factory", {} };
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
        FactoryPreset p { "Lo-Fi Tape Melt", "Factory", {} };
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
        FactoryPreset p { "Riser To Drop", "Factory", {} };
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
        FactoryPreset p { "Stereo Collapse & Bloom", "Factory", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, StereoWidener, 0.00f, 1.00f, false, true, 4);
        setBank (p, 1, Flanger, 0.00f, 0.55f, false, true, 3);
        setBank (p, 2, Reverb, 0.00f, 0.50f, false, true, 4);
        for (int b = 3; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Glitch Breakdown", "Factory", {} };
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
        FactoryPreset p { "Sci-Fi Frequency Warp", "Factory", {} };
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
        FactoryPreset p { "Shimmer Cathedral", "Factory", {} };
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
        FactoryPreset p { "Acid Filter Sweep", "Factory", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, LPFilter, 0.05f, 0.92f, false, true, 4);
        setBank (p, 1, Distortion, 0.10f, 0.55f, false, true, 4);
        setBank (p, 2, RegularDelay, 0.00f, 0.35f, false, true, 7);
        for (int b = 3; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
        presets.push_back (std::move (p));
    }

    {
        FactoryPreset p { "Parallel Chaos", "Factory", {} };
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

    auto finishBanks = [] (FactoryPreset& p, int firstOff)
    {
        for (int b = firstOff; b < kNumBanks; ++b)
            setBank (p, b, Off, 0.0f, 1.0f, false, true, 4);
    };

    // Cathedral / shimmer ambience
    {
        FactoryPreset p { "Glass Nave", "Shimmer", {} };
        p.values.push_back ({ ParameterIds::macro, 0.25f });
        setBank (p, 0, Reverb, 0.25f, 0.95f, false, true, 4);
        setBank (p, 1, PitchShifter, 0.50f, 1.00f, false, true, 4);
        setBank (p, 2, GrainDelay, 0.05f, 0.55f, false, true, 3);
        setBank (p, 3, Flanger, 0.05f, 0.40f, false, true, 2);
        setBank (p, 4, StereoWidener, 0.55f, 1.00f, false, true, 4);
        p.values.push_back ({ "eq6k3", 2.0f });
        p.values.push_back ({ "eq12k", 3.0f });
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Halo Drift", "Shimmer", {} };
        p.values.push_back ({ ParameterIds::macro, 0.15f });
        p.values.push_back ({ ParameterIds::routing, 1.0f });
        setBank (p, 0, Reverb, 0.30f, 0.90f, false, true, 4);
        setBank (p, 1, PitchShifter, 0.50f, 0.92f, false, true, 4);
        setBank (p, 2, GrainDelay, 0.00f, 0.60f, false, true, 5);
        setBank (p, 3, Phaser, 0.05f, 0.45f, false, true, 1);
        setBank (p, 4, StereoWidener, 0.50f, 0.95f, false, true, 4);
        setBank (p, 5, LPFilter, 0.00f, 0.25f, true, true, 4);
        finishBanks (p, 6);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Wide Chapel Air", "Shimmer", {} };
        p.values.push_back ({ ParameterIds::macro, 0.10f });
        setBank (p, 0, StereoWidener, 0.45f, 1.00f, false, true, 4);
        setBank (p, 1, Reverb, 0.20f, 0.88f, false, true, 4);
        setBank (p, 2, Flanger, 0.00f, 0.38f, false, true, 3);
        setBank (p, 3, PitchShifter, 0.50f, 0.78f, false, true, 4);
        setBank (p, 4, HPFilter, 0.00f, 0.22f, false, true, 4);
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Octave Mist", "Shimmer", {} };
        p.values.push_back ({ ParameterIds::macro, 0.20f });
        setBank (p, 0, PitchShifter, 0.50f, 1.00f, false, true, 4);
        setBank (p, 1, Reverb, 0.35f, 0.95f, false, true, 4);
        setBank (p, 2, GrainDelay, 0.10f, 0.70f, false, true, 4);
        setBank (p, 3, RegularDelay, 0.00f, 0.40f, false, true, 3);
        setBank (p, 4, StereoWidener, 0.60f, 1.00f, false, true, 4);
        p.values.push_back ({ "eq12k", 2.5f });
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Falling Halo", "Shimmer", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, Reverb, 0.15f, 0.92f, false, true, 4);
        setBank (p, 1, PitchShifter, 0.50f, 0.88f, false, true, 4);
        setBank (p, 2, LPFilter, 0.05f, 0.55f, true, true, 4);
        setBank (p, 3, GrainDelay, 0.55f, 0.10f, true, true, 5);
        setBank (p, 4, StereoWidener, 0.50f, 0.95f, false, true, 4);
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }

    // Filtering and resonant movement
    {
        FactoryPreset p { "Resonant Morph", "Filters", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, LPFilter, 0.08f, 0.90f, false, true, 4);
        setBank (p, 1, HPFilter, 0.75f, 0.10f, true, true, 4);
        setBank (p, 2, Distortion, 0.05f, 0.45f, false, true, 4);
        setBank (p, 3, Phaser, 0.00f, 0.55f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Bandpass Chase", "Filters", {} };
        p.values.push_back ({ ParameterIds::macro, 0.15f });
        setBank (p, 0, BandPass, 0.10f, 0.88f, false, true, 4);
        setBank (p, 1, Flanger, 0.00f, 0.50f, false, true, 5);
        setBank (p, 2, Distortion, 0.00f, 0.40f, false, true, 4);
        setBank (p, 3, StereoWidener, 0.45f, 0.80f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Filter Crossfade", "Filters", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, LPFilter, 0.05f, 0.85f, false, true, 4);
        setBank (p, 1, HPFilter, 0.85f, 0.05f, true, true, 4);
        setBank (p, 2, BandPass, 0.20f, 0.70f, false, true, 4);
        finishBanks (p, 3);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Phaser Drive Rise", "Filters", {} };
        p.values.push_back ({ ParameterIds::macro, 0.10f });
        setBank (p, 0, Phaser, 0.10f, 0.90f, false, true, 2);
        setBank (p, 1, Distortion, 0.05f, 0.70f, false, true, 4);
        setBank (p, 2, LPFilter, 0.00f, 0.50f, false, true, 4);
        setBank (p, 3, Flanger, 0.00f, 0.45f, true, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Notch To Open", "Filters", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, BandPass, 0.75f, 0.15f, true, true, 4);
        setBank (p, 1, HPFilter, 0.40f, 0.00f, true, true, 4);
        setBank (p, 2, Distortion, 0.00f, 0.35f, false, true, 4);
        setBank (p, 3, Reverb, 0.00f, 0.30f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }

    // Dubby and rhythmic delays
    {
        FactoryPreset p { "Tape Echo Lane", "Dub", {} };
        p.values.push_back ({ ParameterIds::macro, 0.20f });
        setBank (p, 0, DubDelay, 0.15f, 0.90f, false, true, 5);
        setBank (p, 1, TapeLoFi, 0.05f, 0.45f, false, true, 4);
        setBank (p, 2, LPFilter, 0.00f, 0.40f, false, true, 4);
        setBank (p, 3, Reverb, 0.05f, 0.45f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Dotted Dub Ride", "Dub", {} };
        p.values.push_back ({ ParameterIds::macro, 0.25f });
        setBank (p, 0, DubDelay, 0.20f, 0.95f, false, true, 3);
        setBank (p, 1, RegularDelay, 0.00f, 0.50f, false, true, 5);
        setBank (p, 2, Tremolo, 0.00f, 0.55f, false, true, 4);
        setBank (p, 3, HPFilter, 0.00f, 0.30f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Grain Pocket", "Dub", {} };
        p.values.push_back ({ ParameterIds::macro, 0.18f });
        setBank (p, 0, GrainDelay, 0.10f, 0.80f, false, true, 6);
        setBank (p, 1, DubDelay, 0.05f, 0.60f, false, true, 7);
        setBank (p, 2, Bitcrush, 0.00f, 0.35f, false, true, 4);
        setBank (p, 3, Reverb, 0.10f, 0.50f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Night Bus Delay", "Dub", {} };
        p.values.push_back ({ ParameterIds::macro, 0.22f });
        setBank (p, 0, RegularDelay, 0.10f, 0.75f, false, true, 4);
        setBank (p, 1, DubDelay, 0.00f, 0.70f, false, true, 5);
        setBank (p, 2, TapeLoFi, 0.00f, 0.40f, false, true, 4);
        setBank (p, 3, Tremolo, 0.00f, 0.50f, false, true, 7);
        setBank (p, 4, LPFilter, 0.00f, 0.35f, false, true, 4);
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Filter Dub Chop", "Dub", {} };
        p.values.push_back ({ ParameterIds::macro, 0.30f });
        setBank (p, 0, DubDelay, 0.15f, 0.88f, false, true, 4);
        setBank (p, 1, HPFilter, 0.00f, 0.55f, false, true, 4);
        setBank (p, 2, LPFilter, 0.45f, 0.05f, true, true, 4);
        setBank (p, 3, Bitcrush, 0.00f, 0.40f, false, true, 4);
        setBank (p, 4, Tremolo, 0.00f, 0.65f, false, true, 7);
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }


    // Source-specific filtering and transitions
    {
        FactoryPreset p { "Drum Build Washout", "Drums", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, HPFilter, 0.00f, 0.82f, false, true, 4);
        setBank (p, 1, DubDelay, 0.00f, 0.70f, false, true, 7);
        setBank (p, 2, Reverb, 0.05f, 0.75f, false, true, 4);
        setBank (p, 3, StereoWidener, 0.45f, 0.85f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Drum Crush Drop", "Drums", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, LPFilter, 0.05f, 0.88f, false, true, 4);
        setBank (p, 1, Bitcrush, 0.00f, 0.70f, false, true, 4);
        setBank (p, 2, Distortion, 0.05f, 0.60f, false, true, 4);
        setBank (p, 3, StereoWidener, 0.20f, 0.95f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Guitar Shoegaze Bloom", "Guitars", {} };
        p.values.push_back ({ ParameterIds::macro, 0.15f });
        setBank (p, 0, Reverb, 0.20f, 0.92f, false, true, 4);
        setBank (p, 1, PitchShifter, 0.50f, 0.85f, false, true, 4);
        setBank (p, 2, Flanger, 0.05f, 0.42f, false, true, 2);
        setBank (p, 3, StereoWidener, 0.50f, 1.00f, false, true, 4);
        setBank (p, 4, LPFilter, 0.00f, 0.28f, false, true, 4);
        setBank (p, 5, HPFilter, 0.18f, 0.00f, true, true, 4);
        finishBanks (p, 6);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Guitar Fuzz Phase Swell", "Guitars", {} };
        p.values.push_back ({ ParameterIds::macro, 0.10f });
        setBank (p, 0, Distortion, 0.15f, 0.85f, false, true, 4);
        setBank (p, 1, Phaser, 0.05f, 0.80f, false, true, 3);
        setBank (p, 2, BandPass, 0.15f, 0.75f, false, true, 4);
        setBank (p, 3, Reverb, 0.00f, 0.35f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Synth Pad Cathedral", "Synths", {} };
        p.values.push_back ({ ParameterIds::macro, 0.20f });
        setBank (p, 0, Reverb, 0.25f, 0.95f, false, true, 4);
        setBank (p, 1, PitchShifter, 0.50f, 0.95f, false, true, 4);
        setBank (p, 2, GrainDelay, 0.05f, 0.65f, false, true, 3);
        setBank (p, 3, StereoWidener, 0.55f, 1.00f, false, true, 4);
        p.values.push_back ({ "eq12k", 2.5f });
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Synth Riser Morph", "Synths", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, LPFilter, 0.10f, 0.80f, true, true, 4);
        setBank (p, 1, HPFilter, 0.00f, 0.78f, false, true, 4);
        setBank (p, 2, Flanger, 0.00f, 0.55f, false, true, 2);
        setBank (p, 3, StereoWidener, 0.40f, 1.00f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Mono Ladder Sweep", "Mono", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, LPFilter, 0.08f, 0.92f, false, true, 4);
        setBank (p, 1, Distortion, 0.10f, 0.55f, false, true, 4);
        setBank (p, 2, DubDelay, 0.00f, 0.40f, false, true, 5);
        setBank (p, 3, TapeLoFi, 0.00f, 0.30f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Mono Acid Morph", "Mono", {} };
        p.values.push_back ({ ParameterIds::macro, 0.12f });
        setBank (p, 0, LPFilter, 0.10f, 0.90f, false, true, 4);
        setBank (p, 1, BandPass, 0.20f, 0.70f, false, true, 4);
        setBank (p, 2, PitchShifter, 0.50f, 0.72f, false, true, 4);
        setBank (p, 3, Distortion, 0.08f, 0.55f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Vocal Radio to Hall", "Vocals", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        setBank (p, 0, BandPass, 0.70f, 0.15f, true, true, 4);
        setBank (p, 1, Reverb, 0.00f, 0.85f, false, true, 4);
        setBank (p, 2, PitchShifter, 0.50f, 0.80f, false, true, 4);
        setBank (p, 3, StereoWidener, 0.35f, 0.95f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Vocal Dub Throw", "Vocals", {} };
        p.values.push_back ({ ParameterIds::macro, 0.18f });
        setBank (p, 0, HPFilter, 0.05f, 0.45f, false, true, 4);
        setBank (p, 1, DubDelay, 0.10f, 0.85f, false, true, 5);
        setBank (p, 2, Reverb, 0.05f, 0.70f, false, true, 4);
        setBank (p, 3, StereoWidener, 0.45f, 0.80f, false, true, 4);
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Vocal Angelic Halo", "Vocals", {} };
        p.values.push_back ({ ParameterIds::macro, 0.22f });
        setBank (p, 0, PitchShifter, 0.50f, 1.00f, false, true, 4);
        setBank (p, 1, Reverb, 0.20f, 0.90f, false, true, 4);
        setBank (p, 2, StereoWidener, 0.50f, 1.00f, false, true, 4);
        setBank (p, 3, GrainDelay, 0.00f, 0.40f, false, true, 4);
        p.values.push_back ({ "eq12k", 2.0f });
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }

    // Bass guitar, drum-and-bass, and acid/arpeggiated bass macros
    {
        FactoryPreset p { "Bass Guitar Grit Swell", "Bass", {} };
        p.values.push_back ({ ParameterIds::macro, 0.12f });
        p.values.push_back ({ ParameterIds::routing, 1.0f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        setBank (p, 0, Distortion, 0.08f, 0.52f, false, true, 4);
        setBank (p, 1, Flanger, 0.04f, 0.34f, false, true, 2);
        setBank (p, 2, LPFilter, 0.00f, 0.36f, false, true, 4);
        setBank (p, 3, BandPass, 0.10f, 0.40f, false, true, 4);
        setBank (p, 4, TapeLoFi, 0.00f, 0.26f, false, true, 4);
        p.values.push_back ({ "eq63", 2.6f });
        p.values.push_back ({ "eq160", 1.4f });
        p.values.push_back ({ "eq6k3", -1.2f });
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Bass Guitar Dub Sub", "Bass", {} };
        p.values.push_back ({ ParameterIds::macro, 0.18f });
        p.values.push_back ({ ParameterIds::routing, 1.0f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        setBank (p, 0, LPFilter, 0.10f, 0.86f, false, true, 4);
        setBank (p, 1, DubDelay, 0.08f, 0.70f, false, true, 5);
        setBank (p, 2, Distortion, 0.04f, 0.30f, false, true, 4);
        setBank (p, 3, TapeLoFi, 0.00f, 0.34f, false, true, 4);
        setBank (p, 4, HPFilter, 0.00f, 0.18f, false, true, 4);
        p.values.push_back ({ "eq63", 3.2f });
        p.values.push_back ({ "eq160", 2.0f });
        p.values.push_back ({ "eq6k3", -1.8f });
        p.values.push_back ({ "eq12k", -2.6f });
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "DnB Reese Morph", "Bass", {} };
        p.values.push_back ({ ParameterIds::macro, 0.20f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        setBank (p, 0, Flanger, 0.12f, 0.58f, false, true, 1);
        setBank (p, 1, Phaser, 0.08f, 0.68f, false, true, 3);
        setBank (p, 2, BandPass, 0.16f, 0.58f, false, true, 4);
        setBank (p, 3, LPFilter, 0.08f, 0.70f, false, true, 4);
        setBank (p, 4, Distortion, 0.10f, 0.56f, false, true, 4);
        setBank (p, 5, StereoWidener, 0.42f, 0.86f, false, true, 4);
        p.values.push_back ({ "eq63", 1.8f });
        p.values.push_back ({ "eq400", 1.6f });
        p.values.push_back ({ "eq12k", -1.0f });
        finishBanks (p, 6);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "DnB Neuro Filter Rip", "Bass", {} };
        p.values.push_back ({ ParameterIds::macro, 0.15f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        p.values.push_back ({ ParameterIds::limiterCeiling, -1.4f });
        setBank (p, 0, Distortion, 0.22f, 0.92f, false, true, 4);
        setBank (p, 1, FreqShifter, 0.00f, 0.52f, false, true, 4);
        setBank (p, 2, Phaser, 0.10f, 0.74f, false, true, 4);
        setBank (p, 3, LPFilter, 0.06f, 0.88f, false, true, 4);
        setBank (p, 4, HPFilter, 0.58f, 0.04f, true, true, 4);
        p.values.push_back ({ "eq63", 2.2f });
        p.values.push_back ({ "eq1k", 1.4f });
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "DnB Tempo Wobble", "Bass", {} };
        p.values.push_back ({ ParameterIds::macro, 0.25f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        setBank (p, 0, Tremolo, 0.18f, 0.82f, false, true, 4);
        setBank (p, 1, LPFilter, 0.10f, 0.78f, false, true, 4);
        setBank (p, 2, Distortion, 0.08f, 0.50f, false, true, 4);
        setBank (p, 3, Bitcrush, 0.00f, 0.40f, false, true, 4);
        setBank (p, 4, HPFilter, 0.00f, 0.16f, false, true, 4);
        p.values.push_back ({ "eq63", 2.4f });
        p.values.push_back ({ "eq160", 1.2f });
        finishBanks (p, 5);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Acid Squelch Arp", "Bass", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        setBank (p, 0, LPFilter, 0.06f, 0.78f, true, true, 4);
        setBank (p, 1, Distortion, 0.12f, 0.62f, false, true, 4);
        setBank (p, 2, RegularDelay, 0.00f, 0.40f, false, true, 7);
        setBank (p, 3, BandPass, 0.18f, 0.52f, false, true, 4);
        p.values.push_back ({ "eq160", 1.2f });
        p.values.push_back ({ "eq1k", 2.2f });
        finishBanks (p, 4);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Acid Phase Runner", "Bass", {} };
        p.values.push_back ({ ParameterIds::macro, 0.10f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        setBank (p, 0, Phaser, 0.10f, 0.84f, false, true, 7);
        setBank (p, 1, BandPass, 0.20f, 0.66f, false, true, 4);
        setBank (p, 2, LPFilter, 0.12f, 0.68f, false, true, 4);
        setBank (p, 3, GrainDelay, 0.00f, 0.30f, false, true, 6);
        setBank (p, 4, DubDelay, 0.00f, 0.36f, false, true, 5);
        setBank (p, 5, Distortion, 0.08f, 0.46f, false, true, 4);
        p.values.push_back ({ "eq400", 1.4f });
        p.values.push_back ({ "eq2k5", 1.2f });
        finishBanks (p, 6);
        presets.push_back (std::move (p));
    }
    {
        FactoryPreset p { "Acid Sub Transition", "Bass", {} };
        p.values.push_back ({ ParameterIds::macro, 0.0f });
        p.values.push_back ({ ParameterIds::limiterOn, 1.0f });
        setBank (p, 0, HPFilter, 0.00f, 0.80f, false, true, 4);
        setBank (p, 1, LPFilter, 0.08f, 0.72f, true, true, 4);
        setBank (p, 2, DubDelay, 0.06f, 0.74f, false, true, 5);
        setBank (p, 3, Reverb, 0.04f, 0.68f, false, true, 4);
        setBank (p, 4, Distortion, 0.04f, 0.38f, false, true, 4);
        p.values.push_back ({ "eq63", 2.0f });
        p.values.push_back ({ "eq12k", 1.4f });
        finishBanks (p, 5);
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
