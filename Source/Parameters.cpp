#include "Parameters.h"

namespace bfk
{
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::inputTrim, 1 },
        "Input Trim",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.01f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::outputTrim, 1 },
        "Output Trim",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.01f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::macro, 1 },
        "BFK-3000 Macro",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0001f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
            .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; })));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParameterIds::routing, 1 },
        "Routing",
        juce::StringArray { "Series", "Parallel" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIds::eqOn, 1 }, "EQ On", true));

    for (int i = 0; i < kNumEqBands; ++i)
    {
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { kEqBandIds[static_cast<size_t> (i)], 1 },
            juce::String (kEqFrequencies[static_cast<size_t> (i)], 0) + " Hz",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f),
            0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));
    }

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParameterIds::limiterOn, 1 }, "Limiter On", true));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParameterIds::limiterCeiling, 1 },
        "Limiter Ceiling",
        juce::NormalisableRange<float> (-12.0f, -0.1f, 0.01f),
        -0.3f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    juce::StringArray fxChoices;
    for (auto* name : kFxTypeNames)
        fxChoices.add (name);

    juce::StringArray divChoices;
    for (auto* name : kDivisionNames)
        divChoices.add (name);

    for (int b = 0; b < kNumBanks; ++b)
    {
        const auto n = juce::String (b + 1);
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bankParamId (b, "On"), 1 }, "Bank " + n + " On", true));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { bankParamId (b, "Type"), 1 }, "Bank " + n + " FX", fxChoices, 0));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bankParamId (b, "Min"), 1 }, "Bank " + n + " Min",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { bankParamId (b, "Max"), 1 }, "Bank " + n + " Max",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f));
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bankParamId (b, "Invert"), 1 }, "Bank " + n + " Invert", false));
        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bankParamId (b, "Sync"), 1 }, "Bank " + n + " Sync", true));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { bankParamId (b, "Div"), 1 }, "Bank " + n + " Division", divChoices, 4));
    }

    return { params.begin(), params.end() };
}
} // namespace bfk
