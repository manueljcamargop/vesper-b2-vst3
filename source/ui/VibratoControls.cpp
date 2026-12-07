#include "VibratoControls.h"
#include "HammondLookAndFeel.h"
#include <cmath>

namespace vesper::ui
{

VibratoControls::RockerTablet::RockerTablet (juce::RangedAudioParameter& param, const juce::String& title)
    : attachment (param, [this] (float v) { state = (v >= 0.5f); repaint(); }),
      label (title)
{
    attachment.sendInitialUpdate();
}

void VibratoControls::RockerTablet::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (2.0f);

    // Recessed bezel
    g.setColour (juce::Colour (0xff0d0d0f));
    g.fillRoundedRectangle (b, 3.5f);
    g.setColour (juce::Colour (0xff404044));
    g.drawRoundedRectangle (b, 3.5f, 1.0f);

    // Tall classic ivory/cream Hammond rocker tablet (like reference image)
    const auto tablet = b.reduced (2.5f);
    juce::ColourGradient grad (state ? juce::Colour (0xfff6efe0) : juce::Colour (0xffd5ccb6),
                               tablet.getTopLeft(),
                               state ? juce::Colour (0xffd4cbb6) : juce::Colour (0xffa89f8b),
                               tablet.getBottomLeft(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (tablet, 2.5f);

    // Subtle 3D tilt lip
    g.setColour (state ? Palette::amberLamp : juce::Colour (0xff787060));
    g.fillRoundedRectangle (tablet.withHeight (4.0f).reduced (2.0f, 0.5f), 1.5f);

    g.setColour (Palette::ebony);
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawText (state ? "ON" : "OFF", tablet.withHeight (16.0f).translated (0.0f, 3.0f), juce::Justification::centred, false);

    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawFittedText (label, tablet.withTrimmedTop (14.0f).reduced (2.0f, 2.0f).toNearestInt(),
                      juce::Justification::centred, 2);
}

void VibratoControls::RockerTablet::mouseDown (const juce::MouseEvent&)
{
    attachment.setValueAsCompleteGesture (state ? 0.0f : 1.0f);
}

VibratoControls::VibratoControls (juce::AudioProcessorValueTreeState& apvts)
    : vibModeAttachment (*apvts.getParameter ("vibratoMode"), [this] (float v)
                         {
                             currentVibMode = juce::jlimit (0, 5, static_cast<int> (std::lround (v)));
                             repaint();
                         }),
      motorRunAttachment (*apvts.getParameter ("motorRun"), [this] (float v)
                          {
                              motorRunning = (v >= 0.5f);
                              repaint();
                          }),
      upperTablet (*apvts.getParameter ("vibratoUpper"), "VIBRATO\nSWELL"),
      lowerTablet (*apvts.getParameter ("vibratoLower"), "VIBRATO\nGREAT")
{
    vibModeAttachment.sendInitialUpdate();
    motorRunAttachment.sendInitialUpdate();
    addAndMakeVisible (upperTablet);
    addAndMakeVisible (lowerTablet);
}

void VibratoControls::resized()
{
    const auto b = getLocalBounds().toFloat();
    const float w = b.getWidth();

    // Left: Start / Run toggles
    startSwitchBounds = juce::Rectangle<float> (12.0f, 26.0f, 38.0f, 44.0f);
    runSwitchBounds   = juce::Rectangle<float> (54.0f, 26.0f, 38.0f, 44.0f);

    // Middle-Right: Vibrato/Chorus 6-way dial
    dialBounds = juce::Rectangle<float> (w * 0.5f + 8.0f, 26.0f, 74.0f, 74.0f);

    // Bottom: Upper & Lower Vibrato Rocker Tablets
    const float tabW = (w - 28.0f) * 0.5f;
    upperTablet.setBounds (10, static_cast<int> (b.getHeight() - 56.0f), static_cast<int> (tabW), 46);
    lowerTablet.setBounds (18 + static_cast<int> (tabW), static_cast<int> (b.getHeight() - 56.0f), static_cast<int> (tabW), 46);
}

void VibratoControls::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    HammondLookAndFeel::paintBrassPlate (g, b, 5.0f);

    g.setColour (Palette::brassBright);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("TONE GENERATOR & VIBRATO", b.withHeight (20.0f).reduced (6.0f, 0.0f),
                juce::Justification::centred, false);

    // Pilot lamp above Run switch
    const auto lampCentre = juce::Point<float> (52.0f, 84.0f);
    if (motorRunning)
    {
        g.setColour (Palette::amberLamp.withAlpha (0.30f));
        g.fillEllipse (lampCentre.x - 11.0f, lampCentre.y - 11.0f, 22.0f, 22.0f);
    }
    g.setColour (motorRunning ? Palette::amberLamp : Palette::walnutDark);
    g.fillEllipse (lampCentre.x - 5.5f, lampCentre.y - 5.5f, 11.0f, 11.0f);
    g.setColour (Palette::brassMid);
    g.drawEllipse (lampCentre.x - 6.0f, lampCentre.y - 6.0f, 12.0f, 12.0f, 1.1f);

    // Chrome toggle switches helper
    auto drawToggle = [&] (juce::Rectangle<float> r, const juce::String& title, bool isUp)
    {
        g.setColour (Palette::ivoryShadow);
        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.drawText (title, r.withHeight (12.0f), juce::Justification::centred, false);

        const auto cx = r.getCentreX();
        const auto cy = r.getCentreY() + 6.0f;
        g.setColour (Palette::ebony);
        g.fillEllipse (cx - 10.0f, cy - 10.0f, 20.0f, 20.0f);
        g.setColour (Palette::brassMid);
        g.drawEllipse (cx - 10.0f, cy - 10.0f, 20.0f, 20.0f, 1.2f);

        // Chrome bat handle
        const float tipY = isUp ? (cy - 13.0f) : (cy + 13.0f);
        g.setColour (juce::Colour (0xffd9dee2));
        g.drawLine (cx, cy, cx, tipY, 4.2f);
        g.fillEllipse (cx - 3.5f, tipY - 3.5f, 7.0f, 7.0f);
    };

    drawToggle (startSwitchBounds, "START", startMomentary);
    drawToggle (runSwitchBounds,   "RUN",   motorRunning);

    // Vibrato / Chorus 6-position rotary selector (V1, C1, V2, C2, V3, C3)
    const char* labels[6] = { "V1", "C1", "V2", "C2", "V3", "C3" };
    const auto centre = dialBounds.getCentre();
    const float r = dialBounds.getWidth() * 0.34f;

    // 6 clickable position labels in an arc
    const float startAng = -2.25f;
    const float endAng   = +2.25f;
    for (int i = 0; i < 6; ++i)
    {
        const float frac = static_cast<float> (i) / 5.0f;
        const float ang = startAng + frac * (endAng - startAng) - juce::MathConstants<float>::halfPi;
        const float lx = centre.x + std::cos (ang) * (r + 18.0f);
        const float ly = centre.y + std::sin (ang) * (r + 18.0f);
        vibLabelBounds[static_cast<size_t> (i)] = juce::Rectangle<float> (lx - 11.0f, ly - 8.0f, 22.0f, 16.0f);

        const bool active = (i == currentVibMode);
        g.setColour (active ? Palette::amberLamp : Palette::ivoryShadow);
        g.setFont (juce::FontOptions (active ? 10.0f : 9.0f, juce::Font::bold));
        g.drawText (labels[i], vibLabelBounds[static_cast<size_t> (i)], juce::Justification::centred, false);
    }

    // Fluted chicken-head / bakelite pointer knob
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (centre.x - r + 1.5f, centre.y - r + 2.5f, r * 2.0f, r * 2.0f);
    g.setColour (Palette::ebony);
    g.fillEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
    g.setColour (Palette::brassMid);
    g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.3f);

    const float ptrAng = startAng + (static_cast<float> (currentVibMode) / 5.0f) * (endAng - startAng);
    juce::Path ptr;
    ptr.addRoundedRectangle (-2.0f, -r + 2.0f, 4.0f, r * 0.72f, 1.5f);
    ptr.applyTransform (juce::AffineTransform::rotation (ptrAng).translated (centre.x, centre.y));
    g.setColour (Palette::ivory);
    g.fillPath (ptr);
}

void VibratoControls::mouseDown (const juce::MouseEvent& e)
{
    if (runSwitchBounds.expanded (4.0f).contains (e.position))
    {
        motorRunAttachment.setValueAsCompleteGesture (motorRunning ? 0.0f : 1.0f);
        return;
    }

    if (startSwitchBounds.expanded (4.0f).contains (e.position))
    {
        motorRunAttachment.setValueAsCompleteGesture (1.0f);
        return;
    }

    for (int i = 0; i < 6; ++i)
    {
        if (vibLabelBounds[static_cast<size_t> (i)].expanded (3.0f).contains (e.position))
        {
            vibModeAttachment.setValueAsCompleteGesture (static_cast<float> (i));
            return;
        }
    }

    if (dialBounds.expanded (4.0f).contains (e.position))
    {
        const int next = (currentVibMode + 1) % 6;
        vibModeAttachment.setValueAsCompleteGesture (static_cast<float> (next));
    }
}

} // namespace vesper::ui
