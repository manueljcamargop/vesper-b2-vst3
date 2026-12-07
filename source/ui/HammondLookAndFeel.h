#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace vesper::ui
{

namespace Palette
{
    inline const juce::Colour walnutDark      { 0xff22130a };
    inline const juce::Colour walnutMid       { 0xff3b2112 };
    inline const juce::Colour walnutLight     { 0xff5a351e };
    inline const juce::Colour drawbarRecess   { 0xff160d08 };
    inline const juce::Colour brassBright     { 0xffe2be76 };
    inline const juce::Colour brassMid        { 0xffb38b46 };
    inline const juce::Colour brassDark       { 0xff6e5122 };
    inline const juce::Colour ivory           { 0xfff2e8cf };
    inline const juce::Colour ivoryShadow     { 0xffc8bca0 };
    inline const juce::Colour ebony           { 0xff1b1815 };
    inline const juce::Colour ebonyHighlight  { 0xff342e28 };
    inline const juce::Colour amberLamp       { 0xffffae38 };
    inline const juce::Colour drawbarBrown    { 0xff6f3a1c };
    inline const juce::Colour drawbarWhite    { 0xffefe8d6 };
    inline const juce::Colour drawbarBlack    { 0xff201e1c };
    inline const juce::Colour ledGreen        { 0xff70d868 };
}

class HammondLookAndFeel : public juce::LookAndFeel_V4
{
public:
    HammondLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    static void paintWalnutWood (juce::Graphics& g, juce::Rectangle<float> area, float cornerRadius = 6.0f);
    static void paintBrassPlate (juce::Graphics& g, juce::Rectangle<float> area, float cornerRadius = 4.0f);
};

} // namespace vesper::ui
