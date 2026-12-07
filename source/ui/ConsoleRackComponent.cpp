#include "ConsoleRackComponent.h"
#include "HammondLookAndFeel.h"
#include <cmath>

namespace vesper::ui
{

ConsoleRackComponent::ConsoleRackComponent (VesperB2AudioProcessor& proc)
    : processor (proc),
      leslieOnAttach (*proc.getAPVTS().getParameter ("leslieOn"), [this] (float v)
                      {
                          leslieOn = (v >= 0.5f);
                          repaint();
                      }),
      leslieSpeedAttach (*proc.getAPVTS().getParameter ("leslieSpeed"), [this] (float v)
                         {
                             leslieSpeed = juce::jlimit (0, 2, static_cast<int> (std::lround (v)));
                             repaint();
                         }),
      swellAttach (*proc.getAPVTS().getParameter ("swell"), [this] (float v)
                   {
                       swellValue = juce::jlimit (0.0f, 1.0f, v);
                       repaint();
                   })
{
    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (s);

        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        l.setColour (juce::Label::textColourId, Palette::ivoryShadow);
        addAndMakeVisible (l);
    };

    auto& apvts = processor.getAPVTS();
    setupKnob (driveKnob,     driveLabel,     "TUBE DRIVE");
    setupKnob (clickKnob,     clickLabel,     "KEY CLICK");
    setupKnob (crosstalkKnob, crosstalkLabel, "CROSSTALK");
    setupKnob (reverbKnob,    reverbLabel,    "SPRING REV");

    driveAttach     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "tubeDrive", driveKnob);
    clickAttach     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "keyClick",  clickKnob);
    crosstalkAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "crosstalk", crosstalkKnob);
    reverbAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "reverb",    reverbKnob);

    leslieOnAttach.sendInitialUpdate();
    leslieSpeedAttach.sendInitialUpdate();
    swellAttach.sendInitialUpdate();
}

void ConsoleRackComponent::resized()
{
    const auto b = getLocalBounds();
    const int w = b.getWidth();
    const int h = b.getHeight();

    // Left section: Leslie 122 (~220px)
    lesliePowerRect = juce::Rectangle<float> (12.0f, 26.0f, 60.0f, 22.0f);
    rotorGaugeRect  = juce::Rectangle<float> (82.0f, 24.0f, 34.0f, 34.0f);

    const float swY = static_cast<float> (h) - 42.0f;
    slowRect = juce::Rectangle<float> (12.0f,  swY, 44.0f, 28.0f);
    stopRect = juce::Rectangle<float> (58.0f,  swY, 44.0f, 28.0f);
    fastRect = juce::Rectangle<float> (104.0f, swY, 44.0f, 28.0f);

    // Middle: 4 vintage knobs
    const int knobStartX = 166;
    const int knobAreaW = juce::jmax (180, w - knobStartX - 78);
    const int colW = knobAreaW / 4;
    const int knobSize = juce::jmin (56, colW - 8);

    auto placeKnob = [&] (int idx, juce::Slider& s, juce::Label& l)
    {
        const int cx = knobStartX + idx * colW + colW / 2;
        s.setBounds (cx - knobSize / 2, 26, knobSize, knobSize);
        l.setBounds (cx - colW / 2, 26 + knobSize, colW, 16);
    };

    placeKnob (0, driveKnob,     driveLabel);
    placeKnob (1, clickKnob,     clickLabel);
    placeKnob (2, crosstalkKnob, crosstalkLabel);
    placeKnob (3, reverbKnob,    reverbLabel);

    // Right: Swell expression pedal
    swellPedalRect = juce::Rectangle<float> (static_cast<float> (w - 64), 24.0f, 50.0f, static_cast<float> (h - 34));
}

void ConsoleRackComponent::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    HammondLookAndFeel::paintBrassPlate (g, b, 5.0f);

    // Section headers
    g.setColour (Palette::brassBright);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("LESLIE 122 ROTARY", 12, 4, 140, 16, juce::Justification::centredLeft, false);
    g.drawText ("AO-28 PREAMP & B-2 VOICING", 166, 4, 240, 16, juce::Justification::centredLeft, false);
    g.drawText ("SWELL", static_cast<int> (swellPedalRect.getX() - 4.0f), 4, 58, 16, juce::Justification::centred, false);

    // Leslie Power button
    g.setColour (leslieOn ? Palette::brassMid : Palette::ebony);
    g.fillRoundedRectangle (lesliePowerRect, 3.0f);
    g.setColour (leslieOn ? Palette::amberLamp : Palette::brassDark);
    g.drawRoundedRectangle (lesliePowerRect, 3.0f, 1.1f);
    g.setColour (leslieOn ? Palette::ebony : Palette::ivoryShadow);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText (leslieOn ? "CAB ON" : "BYPASS", lesliePowerRect, juce::Justification::centred, false);

    // Spinning rotor gauge
    const auto rc = rotorGaugeRect.getCentre();
    const float rr = rotorGaugeRect.getWidth() * 0.44f;
    g.setColour (Palette::ebony);
    g.fillEllipse (rotorGaugeRect);
    g.setColour (Palette::brassDark);
    g.drawEllipse (rotorGaugeRect, 1.2f);

    const float hornAng = processor.getLeslie().getHornAngleRad();
    const float dx = std::cos (hornAng) * rr * 0.78f;
    const float dy = std::sin (hornAng) * rr * 0.78f;
    g.setColour (leslieOn ? Palette::amberLamp : Palette::ivoryShadow.withAlpha (0.3f));
    g.drawLine (rc.x - dx, rc.y - dy, rc.x + dx, rc.y + dy, 2.5f);
    g.fillEllipse (rc.x - 2.5f, rc.y - 2.5f, 5.0f, 5.0f);

    // Half-moon curved Leslie switch bezel: SLOW / STOP / FAST (matching reference bottom-left)
    const auto hmArea = juce::Rectangle<float> (10.0f, slowRect.getY() - 2.0f, 140.0f, 34.0f);
    g.setColour (juce::Colour (0xff121214));
    g.fillRoundedRectangle (hmArea, 17.0f);
    g.setColour (juce::Colour (0xff48484c));
    g.drawRoundedRectangle (hmArea, 17.0f, 1.0f);

    auto drawSpeedBtn = [&] (juce::Rectangle<float> r, const juce::String& txt, bool active)
    {
        if (active)
        {
            g.setColour (Palette::ivory);
            g.fillRoundedRectangle (r.reduced (2.0f), 10.0f);
        }
        g.setColour (active ? Palette::ebony : Palette::ivoryShadow.withAlpha (0.85f));
        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.drawText (txt, r, juce::Justification::centred, false);
    };
    drawSpeedBtn (slowRect, "SLOW", leslieSpeed == 0);
    drawSpeedBtn (stopRect, "STOP", leslieSpeed == 1);
    drawSpeedBtn (fastRect, "FAST", leslieSpeed == 2);

    // Swell Pedal vertical cast-aluminum treadle visual
    g.setColour (Palette::ebony);
    g.fillRoundedRectangle (swellPedalRect, 4.0f);
    g.setColour (Palette::brassDark);
    g.drawRoundedRectangle (swellPedalRect, 4.0f, 1.2f);

    const float pad = 4.0f;
    const float barMaxH = swellPedalRect.getHeight() - 2.0f * pad;
    const float fillH = barMaxH * swellValue;
    const auto fillRect = juce::Rectangle<float> (swellPedalRect.getX() + pad,
                                                  swellPedalRect.getBottom() - pad - fillH,
                                                  swellPedalRect.getWidth() - 2.0f * pad,
                                                  fillH);
    juce::ColourGradient swGrad (Palette::amberLamp, fillRect.getTopLeft(),
                                 Palette::brassDark, fillRect.getBottomLeft(), false);
    g.setGradientFill (swGrad);
    g.fillRoundedRectangle (fillRect, 2.5f);

    // Ribbed pedal treadle lines
    g.setColour (Palette::ebony.withAlpha (0.45f));
    for (float y = swellPedalRect.getY() + 8.0f; y < swellPedalRect.getBottom() - 6.0f; y += 6.0f)
        g.drawLine (swellPedalRect.getX() + 6.0f, y, swellPedalRect.getRight() - 6.0f, y, 1.0f);

    g.setColour (Palette::ivory);
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.drawText (juce::String (static_cast<int> (std::lround (swellValue * 100.0f))) + "%",
                swellPedalRect, juce::Justification::centred, false);
}

void ConsoleRackComponent::mouseDown (const juce::MouseEvent& e)
{
    if (lesliePowerRect.contains (e.position))
    {
        leslieOnAttach.setValueAsCompleteGesture (leslieOn ? 0.0f : 1.0f);
        return;
    }
    if (slowRect.contains (e.position))
    {
        leslieSpeedAttach.setValueAsCompleteGesture (0.0f);
        return;
    }
    if (stopRect.contains (e.position))
    {
        leslieSpeedAttach.setValueAsCompleteGesture (1.0f);
        return;
    }
    if (fastRect.contains (e.position))
    {
        leslieSpeedAttach.setValueAsCompleteGesture (2.0f);
        return;
    }
    if (swellPedalRect.contains (e.position))
    {
        draggingSwell = true;
        swellAttach.beginGesture();
        const float norm = juce::jlimit (0.0f, 1.0f,
            (swellPedalRect.getBottom() - e.position.y) / juce::jmax (1.0f, swellPedalRect.getHeight()));
        swellAttach.setValueAsPartOfGesture (norm);
    }
}

void ConsoleRackComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (draggingSwell)
    {
        const float norm = juce::jlimit (0.0f, 1.0f,
            (swellPedalRect.getBottom() - e.position.y) / juce::jmax (1.0f, swellPedalRect.getHeight()));
        swellAttach.setValueAsPartOfGesture (norm);
    }
}

void ConsoleRackComponent::mouseUp (const juce::MouseEvent&)
{
    if (draggingSwell)
    {
        draggingSwell = false;
        swellAttach.endGesture();
    }
}

} // namespace vesper::ui
