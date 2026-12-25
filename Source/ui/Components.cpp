#include "Components.h"
#include <cmath>

void VuMeter::setLevels (float newRmsL, float newRmsR, float newPeakL, float newPeakR, bool clip)
{
    rmsL = newRmsL; rmsR = newRmsR; peakL = newPeakL; peakR = newPeakR;
    if (clip) clipped = true;
    repaint();
}

void VuMeter::mouseDown (const juce::MouseEvent&)
{
    clipped = false;
    repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (BFKLookAndFeel::panel());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (BFKLookAndFeel::steel());
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

    g.setColour (BFKLookAndFeel::muted());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (title, getLocalBounds().removeFromTop (18), juce::Justification::centred);

    auto meterArea = getLocalBounds().reduced (10, 22);
    auto clipLed = meterArea.removeFromBottom (12);
    meterArea.removeFromBottom (4);
    const int gap = 6;
    auto left = meterArea.removeFromLeft ((meterArea.getWidth() - gap) / 2);
    meterArea.removeFromLeft (gap);
    auto right = meterArea;

    auto drawBar = [&] (juce::Rectangle<int> area, float rms, float peak)
    {
        g.setColour (juce::Colour (0xff0d1012));
        g.fillRoundedRectangle (area.toFloat(), 3.0f);
        const float rmsN = juce::jlimit (0.0f, 1.0f, std::pow (rms, 0.5f));
        const float peakN = juce::jlimit (0.0f, 1.0f, std::pow (peak, 0.5f));
        auto fill = area.toFloat().reduced (2.0f);
        const float h = fill.getHeight() * rmsN;
        auto bar = fill.removeFromBottom (h);
        juce::ColourGradient grad (BFKLookAndFeel::emerald(), bar.getBottomLeft(),
                                   BFKLookAndFeel::amber(), bar.getTopLeft(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bar, 2.0f);
        const float py = fill.getBottom() - fill.getHeight() * peakN;
        g.setColour (BFKLookAndFeel::cyan());
        g.fillRect (area.getX() + 2.0f, py, static_cast<float> (area.getWidth() - 4), 2.0f);
    };

    drawBar (left, rmsL, peakL);
    drawBar (right, rmsR, peakR);

    g.setColour (clipped ? BFKLookAndFeel::danger() : BFKLookAndFeel::steel());
    g.fillEllipse (clipLed.toFloat().withSizeKeepingCentre (10.0f, 10.0f));
}

BigMacroKnob::BigMacroKnob (juce::AudioProcessorValueTreeState& state)
{
    slider.setName ("macro");
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.15f,
                                juce::MathConstants<float>::pi * 2.85f, true);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, bfk::ParameterIds::macro, slider);
}

void BigMacroKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (BFKLookAndFeel::panel());
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (BFKLookAndFeel::steel());
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.2f);

    g.setColour (BFKLookAndFeel::amber());
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText ("BFK-3000", getLocalBounds().removeFromTop (24), juce::Justification::centred);

    const float value = static_cast<float> (slider.getValue());
    const int pct = juce::roundToInt (value * 100.0f);
    g.setColour (BFKLookAndFeel::text());
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
    g.drawText (juce::String (pct) + "%", getLocalBounds().removeFromBottom (36), juce::Justification::centred);

    auto ring = getLocalBounds().reduced (18, 40).toFloat();
    const float radius = juce::jmin (ring.getWidth(), ring.getHeight()) * 0.5f;
    const auto c = ring.getCentre();
    const int segs = 24;
    for (int i = 0; i < segs; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (segs - 1);
        const float ang = juce::MathConstants<float>::pi * 1.15f
                        + t * (juce::MathConstants<float>::pi * 1.70f);
        const bool lit = t <= value + 0.001f;
        const float x1 = c.x + std::cos (ang - juce::MathConstants<float>::halfPi) * (radius - 2.0f);
        const float y1 = c.y + std::sin (ang - juce::MathConstants<float>::halfPi) * (radius - 2.0f);
        g.setColour (lit ? BFKLookAndFeel::amber() : BFKLookAndFeel::steel().withAlpha (0.7f));
        g.fillEllipse (x1 - 3.2f, y1 - 3.2f, 6.4f, 6.4f);
    }
}

void BigMacroKnob::resized()
{
    slider.setBounds (getLocalBounds().reduced (28, 44));
}

BankStrip::BankStrip (juce::AudioProcessorValueTreeState& state, int bankIndex)
    : index (bankIndex)
{
    title.setText ("BANK " + juce::String (index + 1), juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centredLeft);
    title.setColour (juce::Label::textColourId, BFKLookAndFeel::cyan());
    addAndMakeVisible (title);

    onButton.setClickingTogglesState (true);
    invertButton.setClickingTogglesState (true);
    syncButton.setClickingTogglesState (true);
    addAndMakeVisible (onButton);
    addAndMakeVisible (invertButton);
    addAndMakeVisible (syncButton);

    for (int i = 0; i < bfk::kNumFxTypes; ++i)
        typeBox.addItem (bfk::kFxTypeNames[static_cast<size_t> (i)], i + 1);
    for (int i = 0; i < bfk::kNumDivisions; ++i)
        divBox.addItem (bfk::kDivisionNames[static_cast<size_t> (i)], i + 1);
    addAndMakeVisible (typeBox);
    addAndMakeVisible (divBox);

    auto setupMini = [this] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                               juce::MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible (s);
    };
    setupMini (minSlider);
    setupMini (maxSlider);

    minLabel.setText ("MIN", juce::dontSendNotification);
    maxLabel.setText ("MAX", juce::dontSendNotification);
    minLabel.setJustificationType (juce::Justification::centred);
    maxLabel.setJustificationType (juce::Justification::centred);
    minLabel.setColour (juce::Label::textColourId, BFKLookAndFeel::muted());
    maxLabel.setColour (juce::Label::textColourId, BFKLookAndFeel::muted());
    addAndMakeVisible (minLabel);
    addAndMakeVisible (maxLabel);

    onAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, bfk::bankParamId (index, "On"), onButton);
    invAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, bfk::bankParamId (index, "Invert"), invertButton);
    syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, bfk::bankParamId (index, "Sync"), syncButton);
    typeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, bfk::bankParamId (index, "Type"), typeBox);
    divAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, bfk::bankParamId (index, "Div"), divBox);
    minAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, bfk::bankParamId (index, "Min"), minSlider);
    maxAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, bfk::bankParamId (index, "Max"), maxSlider);
}

void BankStrip::setActiveValue (float value01)
{
    active = juce::jlimit (0.0f, 1.0f, value01);
    repaint();
}

void BankStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (BFKLookAndFeel::panelAlt());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (onButton.getToggleState() ? BFKLookAndFeel::steel() : BFKLookAndFeel::steel().withAlpha (0.4f));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

    auto bar = juce::Rectangle<float> (86.0f, static_cast<float> (getHeight()) * 0.62f,
                                       static_cast<float> (getWidth()) - 96.0f, 10.0f);
    g.setColour (juce::Colour (0xff0d1012));
    g.fillRoundedRectangle (bar, 3.0f);
    const float minV = static_cast<float> (minSlider.getValue());
    const float maxV = static_cast<float> (maxSlider.getValue());
    const float x0 = bar.getX() + bar.getWidth() * juce::jmin (minV, maxV);
    const float x1 = bar.getX() + bar.getWidth() * juce::jmax (minV, maxV);
    g.setColour (BFKLookAndFeel::cyan().withAlpha (0.35f));
    g.fillRoundedRectangle (x0, bar.getY(), juce::jmax (2.0f, x1 - x0), bar.getHeight(), 3.0f);
    const float ax = bar.getX() + bar.getWidth() * active;
    g.setColour (BFKLookAndFeel::amber());
    g.fillRect (ax - 1.0f, bar.getY() - 1.0f, 2.0f, bar.getHeight() + 2.0f);
}

void BankStrip::resized()
{
    auto r = getLocalBounds().reduced (6, 4);
    auto top = r.removeFromTop (24);
    title.setBounds (top.removeFromLeft (62));
    onButton.setBounds (top.removeFromRight (34).reduced (1));
    invertButton.setBounds (top.removeFromRight (36).reduced (1));
    syncButton.setBounds (top.removeFromRight (46).reduced (1));
    divBox.setBounds (top.removeFromRight (64).reduced (1, 1));
    typeBox.setBounds (top.reduced (4, 1));

    auto bottom = r;
    auto minA = bottom.removeFromLeft (36);
    minSlider.setBounds (minA.removeFromTop (26));
    minLabel.setBounds (minA);
    auto maxA = bottom.removeFromLeft (36);
    maxSlider.setBounds (maxA.removeFromTop (26));
    maxLabel.setBounds (maxA);
}

EqPanel::EqPanel (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
    onButton.setClickingTogglesState (true);
    addAndMakeVisible (onButton);
    addAndMakeVisible (flatButton);
    onAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, bfk::ParameterIds::eqOn, onButton);
    flatButton.onClick = [this] { resetFlat(); };

    const char* names[bfk::kNumEqBands] { "63", "160", "400", "1k", "2.5k", "6.3k", "12k" };
    for (int i = 0; i < bfk::kNumEqBands; ++i)
    {
        bands[i].setSliderStyle (juce::Slider::LinearVertical);
        bands[i].setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (bands[i]);
        freqLabels[i].setText (names[i], juce::dontSendNotification);
        freqLabels[i].setJustificationType (juce::Justification::centred);
        freqLabels[i].setColour (juce::Label::textColourId, BFKLookAndFeel::muted());
        addAndMakeVisible (freqLabels[i]);
        bandAtt[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            state, bfk::kEqBandIds[static_cast<size_t> (i)], bands[i]);
    }
}

void EqPanel::resetFlat()
{
    for (int i = 0; i < bfk::kNumEqBands; ++i)
        if (auto* p = apvts.getParameter (bfk::kEqBandIds[static_cast<size_t> (i)]))
            p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
}

void EqPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (BFKLookAndFeel::panel());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (BFKLookAndFeel::steel());
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    g.setColour (BFKLookAndFeel::muted());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("GRAPHIC EQ", getLocalBounds().removeFromTop (18), juce::Justification::centred);
}

void EqPanel::resized()
{
    auto r = getLocalBounds().reduced (6);
    r.removeFromTop (16);
    auto top = r.removeFromTop (22);
    onButton.setBounds (top.removeFromLeft (40));
    flatButton.setBounds (top.removeFromRight (48));
    auto labels = r.removeFromBottom (16);
    const int w = r.getWidth() / bfk::kNumEqBands;
    for (int i = 0; i < bfk::kNumEqBands; ++i)
    {
        bands[i].setBounds (r.removeFromLeft (w).reduced (2, 2));
        freqLabels[i].setBounds (labels.removeFromLeft (w));
    }
}

LimiterPanel::LimiterPanel (juce::AudioProcessorValueTreeState& state)
{
    onButton.setClickingTogglesState (true);
    addAndMakeVisible (onButton);
    ceiling.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    ceiling.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 16);
    addAndMakeVisible (ceiling);
    ceilingLabel.setText ("CEILING", juce::dontSendNotification);
    ceilingLabel.setJustificationType (juce::Justification::centred);
    ceilingLabel.setColour (juce::Label::textColourId, BFKLookAndFeel::muted());
    addAndMakeVisible (ceilingLabel);
    onAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, bfk::ParameterIds::limiterOn, onButton);
    ceilAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, bfk::ParameterIds::limiterCeiling, ceiling);
}

void LimiterPanel::setGainReduction (float value)
{
    grDb = value;
    repaint();
}

void LimiterPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (BFKLookAndFeel::panel());
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (BFKLookAndFeel::steel());
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    g.setColour (BFKLookAndFeel::muted());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("LIMITER", getLocalBounds().removeFromTop (16), juce::Justification::centred);

    auto gr = getLocalBounds().reduced (8).removeFromBottom (16).toFloat();
    g.setColour (juce::Colour (0xff0d1012));
    g.fillRoundedRectangle (gr, 3.0f);
    const float amt = juce::jlimit (0.0f, 1.0f, -grDb / 12.0f);
    g.setColour (BFKLookAndFeel::amber());
    g.fillRoundedRectangle (gr.getX(), gr.getY(), gr.getWidth() * amt, gr.getHeight(), 3.0f);
    g.setColour (BFKLookAndFeel::text());
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("GR " + juce::String (grDb, 1) + " dB", gr.toNearestInt(), juce::Justification::centred);
}

void LimiterPanel::resized()
{
    auto r = getLocalBounds().reduced (6);
    r.removeFromTop (16);
    r.removeFromBottom (18);
    onButton.setBounds (r.removeFromTop (22).reduced (20, 0));
    ceilingLabel.setBounds (r.removeFromTop (14));
    ceiling.setBounds (r.reduced (8, 0));
}
