#pragma once

#include "PluginProcessor.h"
#include "ui/LookAndFeel.h"
#include "ui/Components.h"

class BFKAudioProcessorEditor : public juce::AudioProcessorEditor,
                                private juce::Timer
{
public:
    explicit BFKAudioProcessorEditor (BFKAudioProcessor&);
    ~BFKAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildPresetMenu();
    void refreshPresetBox();
    void stepPreset (int delta);
    void savePresetClicked();
    void loadPresetClicked();

    BFKAudioProcessor& processor;
    BFKLookAndFeel lookAndFeel;

    juce::Label brand;
    juce::Label vendor;
    juce::ComboBox presetBox;
    juce::TextButton prevPreset { "<" };
    juce::TextButton nextPreset { ">" };
    juce::TextButton savePreset { "SAVE" };
    juce::TextButton loadPreset { "LOAD" };
    juce::TextButton seriesButton { "SERIES" };
    juce::TextButton parallelButton { "PARALLEL" };
    juce::Label bpmLabel;

    VuMeter inputMeter;
    juce::Slider inputTrim;
    juce::Label inputTrimLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputTrimAtt;

    BankStrip* banks[bfk::kNumBanks] {};
    BigMacroKnob macroKnob;

    EqPanel eqPanel;
    VuMeter outputMeter;
    juce::Slider outputTrim;
    juce::Label outputTrimLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputTrimAtt;
    LimiterPanel limiterPanel;
    std::shared_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BFKAudioProcessorEditor)
};
