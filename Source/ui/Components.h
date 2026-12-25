#pragma once

#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>

class VuMeter : public juce::Component
{
public:
    void setLevels (float rmsL, float rmsR, float peakL, float peakR, bool clip);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override;

    juce::String title { "IN" };

private:
    float rmsL = 0, rmsR = 0, peakL = 0, peakR = 0;
    bool clipped = false;
};

class BigMacroKnob : public juce::Component
{
public:
    explicit BigMacroKnob (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics& g) override;
    void resized() override;
    juce::Slider& getSlider() { return slider; }

private:
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class BankStrip : public juce::Component
{
public:
    BankStrip (juce::AudioProcessorValueTreeState& state, int bankIndex);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void setActiveValue (float value01);

private:
    int index = 0;
    float active = 0.0f;
    juce::ToggleButton onButton { "ON" };
    juce::ComboBox typeBox;
    juce::Slider minSlider, maxSlider;
    juce::ToggleButton invertButton { "INV" };
    juce::ToggleButton syncButton { "SYNC" };
    juce::ComboBox divBox;
    juce::Label title;
    juce::Label minLabel, maxLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt, invAtt, syncAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAtt, divAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> minAtt, maxAtt;
};

class EqPanel : public juce::Component
{
public:
    explicit EqPanel (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void resetFlat();

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::ToggleButton onButton { "EQ" };
    juce::TextButton flatButton { "FLAT" };
    juce::Slider bands[bfk::kNumEqBands];
    juce::Label freqLabels[bfk::kNumEqBands];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bandAtt[bfk::kNumEqBands];
};

class LimiterPanel : public juce::Component
{
public:
    explicit LimiterPanel (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void setGainReduction (float grDb);

private:
    juce::ToggleButton onButton { "LIMIT" };
    juce::Slider ceiling;
    juce::Label ceilingLabel;
    float grDb = 0.0f;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceilAtt;
};
