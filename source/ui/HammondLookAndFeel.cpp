#include "HammondLookAndFeel.h"
#include <cmath>

namespace vesper::ui
{

HammondLookAndFeel::HammondLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, Palette::ebony);
    setColour (juce::ComboBox::textColourId, Palette::ivory);
    setColour (juce::ComboBox::outlineColourId, Palette::brassDark);
    setColour (juce::ComboBox::arrowColourId, Palette::brassBright);

    setColour (juce::PopupMenu::backgroundColourId, Palette::walnutDark);
    setColour (juce::PopupMenu::textColourId, Palette::ivory);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Palette::brassMid);
    setColour (juce::PopupMenu::highlightedTextColourId, Palette::ebony);

    setColour (juce::Label::textColourId, Palette::ivory);
}

void HammondLookAndFeel::paintWalnutWood (juce::Graphics& g, juce::Rectangle<float> area, float cornerRadius)
{
    // Warm satin mahogany/walnut finish matching vintage console wood
    juce::ColourGradient grad (juce::Colour (0xff7a4120), area.getTopLeft(),
                               juce::Colour (0xff3a1c0b), area.getBottomRight(), false);
    grad.addColour (0.45, juce::Colour (0xff582c14));
    g.setGradientFill (grad);
    g.fillRoundedRectangle (area, cornerRadius);

    // Subtle horizontal woodgrain lines
    g.saveState();
    juce::Path clip;
    clip.addRoundedRectangle (area, cornerRadius);
    g.reduceClipRegion (clip);

    g.setColour (juce::Colours::black.withAlpha (0.16f));
    const float step = 5.0f;
    for (float y = area.getY() + 2.0f; y < area.getBottom(); y += step)
    {
        const float wave = std::sin (y * 0.14f) * 1.6f;
        g.drawLine (area.getX(), y + wave, area.getRight(), y - wave, 1.0f);
    }
    g.restoreState();

    // Inner bevel highlight
    g.setColour (Palette::brassMid.withAlpha (0.28f));
    g.drawRoundedRectangle (area.reduced (0.5f), cornerRadius, 1.0f);
}

void HammondLookAndFeel::paintBrassPlate (juce::Graphics& g, juce::Rectangle<float> area, float cornerRadius)
{
    // Matte charcoal recessed control panel (#1f1f22) with thin metallic bezel
    juce::ColourGradient grad (juce::Colour (0xff262629), area.getTopLeft(),
                               juce::Colour (0xff171719), area.getBottomLeft(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (area, cornerRadius);
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawRoundedRectangle (area.reduced (0.5f), cornerRadius, 1.2f);
}

void HammondLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPosProportional, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height)).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Dotted vintage tick ring around the knob (matching reference)
    constexpr int kTicks = 11;
    for (int i = 0; i < kTicks; ++i)
    {
        const float frac = static_cast<float> (i) / static_cast<float> (kTicks - 1);
        const float a = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        const float tx = centre.x + std::cos (a) * (radius - 1.0f);
        const float ty = centre.y + std::sin (a) * (radius - 1.0f);
        const bool lit = frac <= sliderPosProportional + 0.01f;
        g.setColour (lit ? Palette::ivory : Palette::ivoryShadow.withAlpha (0.35f));
        g.fillEllipse (tx - 1.3f, ty - 1.3f, 2.6f, 2.6f);
    }

    // Matte-black fluted vintage knob body
    const float knobR = radius * 0.76f;
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - knobR + 1.5f, centre.y - knobR + 2.5f, knobR * 2.0f, knobR * 2.0f);

    juce::ColourGradient knobGrad (juce::Colour (0xff353538), centre.x - knobR * 0.4f, centre.y - knobR * 0.5f,
                                   juce::Colour (0xff151517), centre.x + knobR * 0.6f, centre.y + knobR * 0.6f, true);
    g.setGradientFill (knobGrad);
    g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    g.setColour (juce::Colour (0xff48484c));
    g.drawEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

    // Crisp white pointer line
    juce::Path ptr;
    ptr.addRoundedRectangle (-1.4f, -knobR + 2.5f, 2.8f, knobR * 0.45f, 1.0f);
    ptr.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (Palette::ivory);
    g.fillPath (ptr);
}

void HammondLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox&)
{
    const auto area = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
    g.setColour (Palette::ebony);
    g.fillRoundedRectangle (area, 4.0f);
    g.setColour (Palette::brassMid.withAlpha (0.75f));
    g.drawRoundedRectangle (area.reduced (0.5f), 4.0f, 1.1f);

    // Down arrow
    juce::Path arrow;
    const float ax = static_cast<float> (width) - 16.0f;
    const float ay = static_cast<float> (height) * 0.5f - 2.5f;
    arrow.addTriangle (ax, ay, ax + 9.0f, ay, ax + 4.5f, ay + 5.5f);
    g.setColour (Palette::brassBright);
    g.fillPath (arrow);
}

void HammondLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool shouldDrawButtonAsDown)
{
    const auto area = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    auto base = on ? Palette::brassMid : Palette::ebonyHighlight;
    if (shouldDrawButtonAsDown) base = base.darker (0.2f);
    else if (shouldDrawButtonAsHighlighted) base = base.brighter (0.12f);

    g.setColour (base);
    g.fillRoundedRectangle (area, 3.5f);
    g.setColour (Palette::brassBright.withAlpha (on ? 0.9f : 0.45f));
    g.drawRoundedRectangle (area, 3.5f, 1.0f);
}

} // namespace vesper::ui
