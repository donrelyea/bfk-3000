#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class BFKLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BFKLookAndFeel();

    static juce::Colour bg()        { return juce::Colour (0xff14171a); }
    static juce::Colour panel()     { return juce::Colour (0xff1e2328); }
    static juce::Colour panelAlt()  { return juce::Colour (0xff252b31); }
    static juce::Colour steel()     { return juce::Colour (0xff3b444c); }
    static juce::Colour amber()     { return juce::Colour (0xffe0a23a); }
    static juce::Colour cyan()      { return juce::Colour (0xff3ecfcf); }
    static juce::Colour emerald()   { return juce::Colour (0xff3dcc7a); }
    static juce::Colour text()      { return juce::Colour (0xffe8eaed); }
    static juce::Colour muted()     { return juce::Colour (0xff8b939c); }
    static juce::Colour danger()    { return juce::Colour (0xffe2554a); }

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getLabelFont (juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
};
