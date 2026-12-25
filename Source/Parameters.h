#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cmath>

namespace bfk
{
inline constexpr int kNumBanks = 8;
inline constexpr int kNumFxTypes = 18;
inline constexpr int kNumDivisions = 10;
inline constexpr int kNumEqBands = 7;
inline constexpr float kDefaultBpm = 120.0f;

inline constexpr std::array<const char*, kNumFxTypes> kFxTypeNames {{
    "Off",
    "LP Filter",
    "HP Filter",
    "Band Pass",
    "Bitcrush",
    "Grain Delay",
    "Distortion",
    "Reverb",
    "Regular Delay",
    "Dub Delay",
    "Phaser",
    "Flanger",
    "Freq Shifter / Ring Mod",
    "Tape Lo-Fi",
    "Pitch Shifter / Octave",
    "Tremolo / Auto-Pan",
    "Stereo Widener",
    "Beat Repeat / Stutter"
}};

inline constexpr std::array<const char*, kNumDivisions> kDivisionNames {{
    "1/1", "1/2", "1/4", "1/4D", "1/8", "1/8D", "1/8T", "1/16", "1/16T", "1/32"
}};

inline constexpr std::array<float, kNumEqBands> kEqFrequencies {{
    63.0f, 160.0f, 400.0f, 1000.0f, 2500.0f, 6300.0f, 12000.0f
}};

inline constexpr std::array<const char*, kNumEqBands> kEqBandIds {{
    "eq63", "eq160", "eq400", "eq1k", "eq2k5", "eq6k3", "eq12k"
}};

enum FxType
{
    Off = 0,
    LPFilter,
    HPFilter,
    BandPass,
    Bitcrush,
    GrainDelay,
    Distortion,
    Reverb,
    RegularDelay,
    DubDelay,
    Phaser,
    Flanger,
    FreqShifter,
    TapeLoFi,
    PitchShifter,
    Tremolo,
    StereoWidener,
    BeatRepeat
};

inline juce::String bankParamId (int bankIndex, const char* suffix)
{
    return "bank" + juce::String (bankIndex + 1) + suffix;
}

inline float clamp01 (float v) noexcept
{
    return juce::jlimit (0.0f, 1.0f, v);
}

inline float mapBankSweep (float macro01, float min01, float max01, bool invert) noexcept
{
    const float t = invert ? (1.0f - clamp01 (macro01)) : clamp01 (macro01);
    const float lo = clamp01 (min01);
    const float hi = clamp01 (max01);
    return lo + t * (hi - lo);
}

inline float divisionToBeats (int divisionIndex) noexcept
{
    switch (juce::jlimit (0, kNumDivisions - 1, divisionIndex))
    {
        case 0:  return 4.0f;          // 1/1
        case 1:  return 2.0f;          // 1/2
        case 2:  return 1.0f;          // 1/4
        case 3:  return 1.5f;          // 1/4D
        case 4:  return 0.5f;          // 1/8
        case 5:  return 0.75f;         // 1/8D
        case 6:  return 1.0f / 3.0f;   // 1/8T
        case 7:  return 0.25f;         // 1/16
        case 8:  return 1.0f / 6.0f;   // 1/16T
        default: return 0.125f;        // 1/32
    }
}

inline float beatsToSeconds (float bpm, float beats) noexcept
{
    const float safeBpm = bpm > 1.0f ? bpm : kDefaultBpm;
    return (60.0f / safeBpm) * beats;
}

inline float syncedSeconds (float bpm, int divisionIndex) noexcept
{
    return beatsToSeconds (bpm, divisionToBeats (divisionIndex));
}

inline bool fxUsesTempo (int fxType) noexcept
{
    switch (fxType)
    {
        case GrainDelay:
        case RegularDelay:
        case DubDelay:
        case Phaser:
        case Flanger:
        case Tremolo:
        case BeatRepeat:
            return true;
        default:
            return false;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

struct ParameterIds
{
    static constexpr const char* inputTrim = "inputTrim";
    static constexpr const char* outputTrim = "outputTrim";
    static constexpr const char* macro = "macro";
    static constexpr const char* routing = "routing";
    static constexpr const char* eqOn = "eqOn";
    static constexpr const char* limiterOn = "limiterOn";
    static constexpr const char* limiterCeiling = "limiterCeiling";
};
} // namespace bfk
