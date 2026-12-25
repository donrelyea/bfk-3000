#pragma once

#include "Parameters.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace bfk
{
struct PresetValue
{
    const char* id;
    float value;
};

struct FactoryPreset
{
    const char* name;
    const char* category;
    std::vector<PresetValue> values;
};

const std::vector<FactoryPreset>& getFactoryPresets();
void applyFactoryPreset (juce::AudioProcessorValueTreeState& apvts, int index);
void resetToDefaults (juce::AudioProcessorValueTreeState& apvts);
} // namespace bfk
