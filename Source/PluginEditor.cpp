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

    rebuildPresetMenu();
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1 && id < 1000)
            processor.setCurrentProgram (id - 1);
        else if (id >= 1000)
            processor.setCurrentProgram (processor.getNumFactoryPresets() + (id - 1000));
        refreshPresetBox();
    };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevPreset);
    addAndMakeVisible (nextPreset);
    addAndMakeVisible (savePreset);
    addAndMakeVisible (loadPreset);
    prevPreset.onClick = [this] { stepPreset (-1); };
    nextPreset.onClick = [this] { stepPreset (1); };
    savePreset.onClick = [this] { savePresetClicked(); };
    loadPreset.onClick = [this] { loadPresetClicked(); };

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

void BFKAudioProcessorEditor::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& factory = bfk::getFactoryPresets();
    juce::String lastCategory;
    for (int i = 0; i < static_cast<int> (factory.size()); ++i)
    {
        const juce::String category (factory[static_cast<size_t> (i)].category);
        if (category != lastCategory)
        {
            presetBox.addSectionHeading (category == "Factory" ? "Factory Presets" : category);
            lastCategory = category;
        }
        presetBox.addItem (factory[static_cast<size_t> (i)].name, i + 1);
    }

    processor.refreshUserPresets();
    presetBox.addSectionHeading ("User Presets");
    const auto& users = processor.getUserPresets();
    for (int i = 0; i < static_cast<int> (users.size()); ++i)
        presetBox.addItem (users[static_cast<size_t> (i)].name, 1000 + i);
}

void BFKAudioProcessorEditor::stepPreset (int delta)
{
    const int n = processor.getNumPrograms();
    if (n <= 0)
        return;
    int current = processor.getCurrentProgram();
    if (current < 0)
        current = 0;
    processor.setCurrentProgram ((current + delta + n) % n);
    rebuildPresetMenu();
    refreshPresetBox();
}

void BFKAudioProcessorEditor::savePresetClicked()
{
    auto dir = bfk::getUserPresetDirectory();
    dir.createDirectory();
    fileChooser = std::make_shared<juce::FileChooser> (
        "Save BFK-3000 Preset",
        dir.getChildFile ("Untitled.bfkpreset"),
        "*.bfkpreset");

    constexpr auto browserFlags = juce::FileBrowserComponent::saveMode
                                | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser->launchAsync (browserFlags, [this] (const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file == juce::File())
            return;
        if (processor.saveUserPreset (file))
        {
            rebuildPresetMenu();
            refreshPresetBox();
        }
    });
}

void BFKAudioProcessorEditor::loadPresetClicked()
{
    auto dir = bfk::getUserPresetDirectory();
    dir.createDirectory();
    fileChooser = std::make_shared<juce::FileChooser> (
        "Load BFK-3000 Preset",
        dir,
        "*.bfkpreset");

    constexpr auto browserFlags = juce::FileBrowserComponent::openMode
                                | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync (browserFlags, [this] (const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file == juce::File())
            return;
        if (processor.loadUserPreset (file))
        {
            rebuildPresetMenu();
            refreshPresetBox();
        }
    });
}

void BFKAudioProcessorEditor::refreshPresetBox()
{
    const int program = processor.getCurrentProgram();
    if (program >= 0 && program < processor.getNumFactoryPresets())
        presetBox.setSelectedId (program + 1, juce::dontSendNotification);
    else if (program >= processor.getNumFactoryPresets())
        presetBox.setSelectedId (1000 + (program - processor.getNumFactoryPresets()), juce::dontSendNotification);
    else
        presetBox.setText (processor.getCurrentPresetName(), juce::dontSendNotification);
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
    brand.setBounds (top.removeFromLeft (132));
    vendor.setBounds (top.removeFromLeft (64));
    prevPreset.setBounds (top.removeFromLeft (26));
    presetBox.setBounds (top.removeFromLeft (188).reduced (3, 2));
    nextPreset.setBounds (top.removeFromLeft (26));
    savePreset.setBounds (top.removeFromLeft (50).reduced (2, 1));
    loadPreset.setBounds (top.removeFromLeft (50).reduced (2, 1));
    top.removeFromLeft (8);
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
