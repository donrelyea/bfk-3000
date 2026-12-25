#include "PluginProcessor.h"
#include "PluginEditor.h"

BFKAudioProcessor::BFKAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BFK3000", bfk::createParameterLayout())
{
    cacheParameterPointers();
}

void BFKAudioProcessor::cacheParameterPointers()
{
    inputTrimParam = apvts.getRawParameterValue (bfk::ParameterIds::inputTrim);
    outputTrimParam = apvts.getRawParameterValue (bfk::ParameterIds::outputTrim);
    macroParam = apvts.getRawParameterValue (bfk::ParameterIds::macro);
    routingParam = apvts.getRawParameterValue (bfk::ParameterIds::routing);
    eqOnParam = apvts.getRawParameterValue (bfk::ParameterIds::eqOn);
    limiterOnParam = apvts.getRawParameterValue (bfk::ParameterIds::limiterOn);
    limiterCeilingParam = apvts.getRawParameterValue (bfk::ParameterIds::limiterCeiling);
    for (int i = 0; i < bfk::kNumEqBands; ++i)
        eqParams[static_cast<size_t> (i)] = apvts.getRawParameterValue (bfk::kEqBandIds[static_cast<size_t> (i)]);

    for (int b = 0; b < bfk::kNumBanks; ++b)
    {
        auto& ptrs = bankParams[static_cast<size_t> (b)];
        ptrs.on = apvts.getRawParameterValue (bfk::bankParamId (b, "On"));
        ptrs.type = apvts.getRawParameterValue (bfk::bankParamId (b, "Type"));
        ptrs.minV = apvts.getRawParameterValue (bfk::bankParamId (b, "Min"));
        ptrs.maxV = apvts.getRawParameterValue (bfk::bankParamId (b, "Max"));
        ptrs.invert = apvts.getRawParameterValue (bfk::bankParamId (b, "Invert"));
        ptrs.sync = apvts.getRawParameterValue (bfk::bankParamId (b, "Sync"));
        ptrs.div = apvts.getRawParameterValue (bfk::bankParamId (b, "Div"));
    }
}

void BFKAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
}

void BFKAudioProcessor::releaseResources()
{
    engine.reset();
}

bool BFKAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    const auto& in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return in == out;
}

float BFKAudioProcessor::readHostBpm() const
{
    if (auto* head = getPlayHead())
    {
        if (auto pos = head->getPosition())
        {
            if (auto bpm = pos->getBpm())
            {
                if (*bpm > 1.0)
                    return static_cast<float> (*bpm);
            }
        }
    }
    return bfk::kDefaultBpm;
}

bfk::EngineParams BFKAudioProcessor::readParams() const
{
    bfk::EngineParams p;
    auto load = [] (std::atomic<float>* v) -> float { return v != nullptr ? v->load() : 0.0f; };

    p.inputTrimDb = load (inputTrimParam);
    p.outputTrimDb = load (outputTrimParam);
    p.macro = load (macroParam);
    p.routing = static_cast<int> (load (routingParam));
    p.eqOn = load (eqOnParam) >= 0.5f;
    for (int i = 0; i < bfk::kNumEqBands; ++i)
        p.eqDb[static_cast<size_t> (i)] = load (eqParams[static_cast<size_t> (i)]);
    p.limiterOn = load (limiterOnParam) >= 0.5f;
    p.limiterCeilingDb = load (limiterCeilingParam);
    p.bpm = hostBpm.load();

    for (int b = 0; b < bfk::kNumBanks; ++b)
    {
        auto& bank = p.banks[static_cast<size_t> (b)];
        const auto& ptrs = bankParams[static_cast<size_t> (b)];
        bank.on = load (ptrs.on) >= 0.5f;
        bank.type = static_cast<int> (load (ptrs.type));
        bank.minV = load (ptrs.minV);
        bank.maxV = load (ptrs.maxV);
        bank.invert = load (ptrs.invert) >= 0.5f;
        bank.sync = load (ptrs.sync) >= 0.5f;
        bank.division = static_cast<int> (load (ptrs.div));
    }
    return p;
}

void BFKAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int c = numIn; c < numOut; ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    hostBpm.store (readHostBpm());
    engine.process (buffer, readParams());
}

juce::AudioProcessorEditor* BFKAudioProcessor::createEditor()
{
    return new BFKAudioProcessorEditor (*this);
}

int BFKAudioProcessor::getNumPrograms()
{
    return static_cast<int> (bfk::getFactoryPresets().size());
}

void BFKAudioProcessor::setCurrentProgram (int index)
{
    loadFactoryPreset (index);
}

const juce::String BFKAudioProcessor::getProgramName (int index)
{
    const auto& presets = bfk::getFactoryPresets();
    if (juce::isPositiveAndBelow (index, static_cast<int> (presets.size())))
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void BFKAudioProcessor::loadFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms()))
        return;
    currentProgram = index;
    bfk::applyFactoryPreset (apvts, index);
}

void BFKAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BFKAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            currentProgram = static_cast<int> (tree.getProperty ("currentProgram", 0));
            apvts.replaceState (tree);
        }
    }
}

#if ! BFK_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BFKAudioProcessor();
}
#endif
