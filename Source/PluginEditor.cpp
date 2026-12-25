#include "PluginEditor.h"

BFKAudioProcessorEditor::BFKAudioProcessorEditor (BFKAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      macroKnob (p.apvts),
      eqPanel (p.apvts),
      limiterPanel (p.apvts)
{
    setLookAndFeel (&lookAndFeel);

    brand.setText ("BFK-3000", juce::dontSendNotification);
    brand.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    brand.setColour (juce::Label::textColourId, BFKLookAndFeel::amber());
    addAndMakeVisible (brand);

    vendor.setText ("Relyea", juce::dontSendNotification);
    vendor.setColour (juce::Label::textColourId, BFKLookAndFeel::muted());
    addAndMakeVisible (vendor);

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0)
            processor.loadFactoryPreset (idx);
    };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevPreset);
    addAndMakeVisible (nextPreset);
    prevPreset.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        processor.loadFactoryPreset ((processor.getCurrentProgram() + n - 1) % n);
        refreshPresetBox();
    };
    nextPreset.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        processor.loadFactoryPreset ((processor.getCurrentProgram() + 1) % n);
        refreshPresetBox();
    };

    seriesButton.setClickingTogglesState (true);
    parallelButton.setClickingTogglesState (true);
    seriesButton.setRadioGroupId (1001);
    parallelButton.setRadioGroupId (1001);
    addAndMakeVisible (seriesButton);
    addAndMakeVisible (parallelButton);
    seriesButton.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter (bfk::ParameterIds::routing))
            param->setValueNotifyingHost (param->convertTo0to1 (0.0f));
    };
    parallelButton.onClick = [this]
    {
        if (auto* param = processor.apvts.getParameter (bfk::ParameterIds::routing))
            param->setValueNotifyingHost (param->convertTo0to1 (1.0f));
    };

    bpmLabel.setJustificationType (juce::Justification::centredRight);
    bpmLabel.setColour (juce::Label::textColourId, BFKLookAndFeel::cyan());
    bpmLabel.setText ("120.0 BPM", juce::dontSendNotification);
    addAndMakeVisible (bpmLabel);

    inputMeter.title = "IN";
    outputMeter.title = "OUT";
    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);

    auto setupTrim = [this] (juce::Slider& s, juce::Label& lab, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 54, 14);
        addAndMakeVisible (s);
        lab.setText (text, juce::dontSendNotification);
        lab.setJustificationType (juce::Justification::centred);
        lab.setColour (juce::Label::textColourId, BFKLookAndFeel::muted());
        addAndMakeVisible (lab);
    };
    setupTrim (inputTrim, inputTrimLabel, "TRIM");
    setupTrim (outputTrim, outputTrimLabel, "TRIM");
    inputTrimAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, bfk::ParameterIds::inputTrim, inputTrim);
    outputTrimAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, bfk::ParameterIds::outputTrim, outputTrim);

    for (int i = 0; i < bfk::kNumBanks; ++i)
    {
        banks[i] = new BankStrip (processor.apvts, i);
        addAndMakeVisible (banks[i]);
    }

    addAndMakeVisible (macroKnob);
    addAndMakeVisible (eqPanel);
    addAndMakeVisible (limiterPanel);

    refreshPresetBox();
    setResizable (true, true);
    setResizeLimits (1100, 620, 1800, 1000);
    setSize (1220, 680);
    startTimerHz (30);
}

BFKAudioProcessorEditor::~BFKAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
    for (auto*& bank : banks)
    {
        delete bank;
        bank = nullptr;
    }
}

void BFKAudioProcessorEditor::refreshPresetBox()
{
    presetBox.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
    const int routing = static_cast<int> (processor.apvts.getRawParameterValue (bfk::ParameterIds::routing)->load());
    seriesButton.setToggleState (routing == 0, juce::dontSendNotification);
    parallelButton.setToggleState (routing == 1, juce::dontSendNotification);
}

void BFKAudioProcessorEditor::timerCallback()
{
    inputMeter.setLevels (processor.engine.inputMeter.rmsL.load(),
                          processor.engine.inputMeter.rmsR.load(),
                          processor.engine.inputMeter.peakL.load(),
                          processor.engine.inputMeter.peakR.load(),
                          processor.engine.inputMeter.clip.load());
    outputMeter.setLevels (processor.engine.outputMeter.rmsL.load(),
                           processor.engine.outputMeter.rmsR.load(),
                           processor.engine.outputMeter.peakL.load(),
                           processor.engine.outputMeter.peakR.load(),
                           processor.engine.outputMeter.clip.load());
    limiterPanel.setGainReduction (processor.engine.gainReductionDb.load());
    for (int i = 0; i < bfk::kNumBanks; ++i)
        banks[i]->setActiveValue (processor.engine.bankActive[static_cast<size_t> (i)].load());
    bpmLabel.setText (juce::String (processor.getHostBpm(), 1) + " BPM", juce::dontSendNotification);
    refreshPresetBox();
    macroKnob.repaint();
}

void BFKAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (BFKLookAndFeel::bg());
    juce::ColourGradient steel (juce::Colour (0xff2a3138), 0.0f, 0.0f,
                                juce::Colour (0xff14171a), 0.0f, 70.0f, false);
    g.setGradientFill (steel);
    g.fillRect (0, 0, getWidth(), 56);
    g.setColour (BFKLookAndFeel::steel());
    g.drawLine (0.0f, 56.0f, static_cast<float> (getWidth()), 56.0f, 1.0f);
}

void BFKAudioProcessorEditor::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (56).reduced (12, 10);
    brand.setBounds (top.removeFromLeft (148));
    vendor.setBounds (top.removeFromLeft (72));
    prevPreset.setBounds (top.removeFromLeft (28));
    presetBox.setBounds (top.removeFromLeft (200).reduced (4, 2));
    nextPreset.setBounds (top.removeFromLeft (28));
    top.removeFromLeft (10);
    seriesButton.setBounds (top.removeFromLeft (82).reduced (2));
    parallelButton.setBounds (top.removeFromLeft (96).reduced (2));
    bpmLabel.setBounds (top.removeFromRight (120));

    r.reduce (10, 10);
    auto left = r.removeFromLeft (86);
    inputMeter.setBounds (left.removeFromTop (left.getHeight() - 92));
    inputTrimLabel.setBounds (left.removeFromTop (16));
    inputTrim.setBounds (left);

    auto right = r.removeFromRight (250);
    eqPanel.setBounds (right.removeFromTop (210));
    right.removeFromTop (8);
    auto outRow = right.removeFromTop (right.getHeight() - 8);
    auto outMeterArea = outRow.removeFromRight (78);
    outputMeter.setBounds (outMeterArea.removeFromTop (outMeterArea.getHeight() - 86));
    outputTrimLabel.setBounds (outMeterArea.removeFromTop (16));
    outputTrim.setBounds (outMeterArea);
    outRow.removeFromRight (8);
    limiterPanel.setBounds (outRow);

    auto knobArea = r.removeFromRight (250);
    macroKnob.setBounds (knobArea.reduced (4));

    r.removeFromRight (8);
    const int gap = 5;
    const int bh = (r.getHeight() - gap * (bfk::kNumBanks - 1)) / bfk::kNumBanks;
    for (int i = 0; i < bfk::kNumBanks; ++i)
        banks[i]->setBounds (r.getX(), r.getY() + i * (bh + gap), r.getWidth(), bh);
}
