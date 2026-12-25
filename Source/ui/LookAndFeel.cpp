#include "LookAndFeel.h"

BFKLookAndFeel::BFKLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, bg());
    setColour (juce::ComboBox::backgroundColourId, panelAlt());
    setColour (juce::ComboBox::outlineColourId, steel());
    setColour (juce::ComboBox::textColourId, text());
    setColour (juce::ComboBox::arrowColourId, amber());
    setColour (juce::PopupMenu::backgroundColourId, panel());
    setColour (juce::PopupMenu::textColourId, text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, steel());
    setColour (juce::PopupMenu::highlightedTextColourId, amber());
    setColour (juce::Slider::textBoxTextColourId, text());
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, text());
    setColour (juce::TextButton::textColourOffId, text());
    setColour (juce::TextButton::textColourOnId, bg());
}

void BFKLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                       juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height)).reduced (3.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool big = slider.getName() == "macro";

    juce::ColourGradient metal (juce::Colour (0xff5a636c), centre.x - radius, centre.y - radius,
                                juce::Colour (0xff1a1e22), centre.x + radius, centre.y + radius, false);
    g.setGradientFill (metal);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xff0d0f11));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, big ? 3.0f : 1.4f);

    const float inner = radius * (big ? 0.72f : 0.68f);
    juce::ColourGradient face (juce::Colour (0xff2c3339), centre.x, centre.y - inner,
                               juce::Colour (0xff171b1e), centre.x, centre.y + inner, false);
    g.setGradientFill (face);
    g.fillEllipse (centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);

    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f,
                       rotaryStartAngle, angle, true);
    g.setColour (big ? amber() : cyan());
    g.strokePath (arc, juce::PathStrokeType (big ? 4.0f : 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    const float pointerLen = inner * 0.78f;
    pointer.addRoundedRectangle (-1.4f, -pointerLen, 2.8f, pointerLen * 0.55f, 1.0f);
    g.setColour (big ? amber() : text());
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void BFKLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float, float,
                                       const juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style == juce::Slider::LinearVertical)
    {
        const float trackX = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        g.setColour (juce::Colour (0xff0f1214));
        g.fillRoundedRectangle (trackX - 3.0f, static_cast<float> (y), 6.0f, static_cast<float> (height), 3.0f);
        g.setColour (steel());
        g.drawRoundedRectangle (trackX - 3.0f, static_cast<float> (y), 6.0f, static_cast<float> (height), 3.0f, 1.0f);

        const float zeroY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        g.setColour (muted().withAlpha (0.5f));
        g.drawLine (trackX - 7.0f, zeroY, trackX + 7.0f, zeroY, 1.0f);

        const float top = juce::jmin (sliderPos, zeroY);
        const float bot = juce::jmax (sliderPos, zeroY);
        g.setColour (slider.getValue() >= 0.0 ? amber() : cyan());
        g.fillRoundedRectangle (trackX - 2.0f, top, 4.0f, juce::jmax (2.0f, bot - top), 2.0f);

        g.setColour (text());
        g.fillRoundedRectangle (trackX - 8.0f, sliderPos - 5.0f, 16.0f, 10.0f, 2.0f);
        g.setColour (bg());
        g.drawRoundedRectangle (trackX - 8.0f, sliderPos - 5.0f, 16.0f, 10.0f, 2.0f, 1.0f);
        return;
    }

    LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, 0, 0, style, slider);
}

void BFKLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                   int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.5f);
    g.setColour (panelAlt());
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.hasKeyboardFocus (true) ? amber() : steel());
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    juce::Path arrow;
    const float cx = static_cast<float> (width) - 12.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.5f);
    g.setColour (amber());
    g.fillPath (arrow);
}

void BFKLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (4, 1, box.getWidth() - 22, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void BFKLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                           bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = button.getToggleState() ? amber() : panelAlt();
    if (down) fill = fill.brighter (0.1f);
    else if (highlighted) fill = fill.brighter (0.06f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (button.getToggleState() ? amber().darker (0.3f) : steel());
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void BFKLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                       bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = button.getToggleState();
    auto fill = on ? emerald().darker (0.25f) : panelAlt();
    if (highlighted || down)
        fill = fill.brighter (0.08f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (on ? emerald() : steel());
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    g.setColour (on ? juce::Colour (0xff08110c) : muted());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

juce::Font BFKLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (12.0f));
}

juce::Font BFKLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (12.0f, juce::Font::bold));
}

juce::Font BFKLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (12.0f));
}

void BFKLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (panel());
    g.setColour (steel());
    g.drawRect (0, 0, width, height);
}
