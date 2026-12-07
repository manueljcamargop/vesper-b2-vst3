#include "DrawbarComponent.h"
#include "HammondLookAndFeel.h"
#include <cmath>

namespace vesper::ui
{

DrawbarControl::DrawbarControl (juce::RangedAudioParameter& param,
                                const juce::String& footageLabel,
                                DrawbarCapColor capColor)
    : attachment (param, [this] (float newVal)
                  {
                      currentStep = juce::jlimit (0, 8, static_cast<int> (std::lround (newVal)));
                      repaint();
                  }),
      footage (footageLabel),
      cap (capColor)
{
    attachment.sendInitialUpdate();
    setRepaintsOnMouseActivity (true);
}

void DrawbarControl::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float cx = b.getCentreX();

    const float capH = 22.0f;
    const float topPad = 4.0f;
    const float bottomPad = 4.0f;
    const float travelTop = b.getY() + topPad;
    const float travelBottom = b.getBottom() - bottomPad - capH;
    const float travelSpan = juce::jmax (24.0f, travelBottom - travelTop);

    // Recessed dark track slot
    const float slotW = 10.0f;
    const auto slotRect = juce::Rectangle<float> (cx - slotW * 0.5f, travelTop, slotW, travelSpan + capH * 0.5f);
    g.setColour (Palette::drawbarRecess);
    g.fillRoundedRectangle (slotRect, 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (slotRect, 2.0f, 1.0f);

    const float t = static_cast<float> (currentStep) / 8.0f;
    const float capY = travelTop + t * travelSpan;

    // Brushed steel/aluminum drawbar stem with engraved numbers 1..8
    const float stemW = 12.0f;
    if (capY > travelTop + 2.0f)
    {
        const auto stemRect = juce::Rectangle<float> (cx - stemW * 0.5f, travelTop, stemW, capY - travelTop + 2.0f);
        juce::ColourGradient stemGrad (juce::Colour (0xffcfd3d6), stemRect.getX(), 0.0f,
                                       juce::Colour (0xff888e92), stemRect.getRight(), 0.0f, false);
        g.setGradientFill (stemGrad);
        g.fillRect (stemRect);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawRect (stemRect, 0.8f);

        // Engraved step numbers 1..8
        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        for (int s = 1; s <= currentStep; ++s)
        {
            const float stepY = capY - (static_cast<float> (currentStep - s + 0.5f) / 8.0f) * travelSpan;
            if (stepY >= travelTop + 1.0f && stepY <= capY - 6.0f)
            {
                g.setColour (juce::Colour (0xff202020));
                g.drawText (juce::String (s), static_cast<int> (cx - stemW * 0.5f), static_cast<int> (stepY - 4.0f),
                            static_cast<int> (stemW), 9, juce::Justification::centred, false);
            }
        }
    }

    // Beveled T-bar drawbar handle
    const float capW = juce::jmin (b.getWidth() - 3.0f, 24.0f);
    const auto capRect = juce::Rectangle<float> (cx - capW * 0.5f, capY, capW, capH);

    // Drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillRoundedRectangle (capRect.translated (1.0f, 2.0f), 3.0f);

    juce::Colour mainCol = Palette::drawbarWhite;
    juce::Colour textCol = Palette::ebony;
    if (cap == DrawbarCapColor::Brown)
    {
        mainCol = Palette::drawbarBrown;
        textCol = Palette::ivory;
    }
    else if (cap == DrawbarCapColor::Black)
    {
        mainCol = Palette::drawbarBlack;
        textCol = Palette::ivory;
    }

    if (isMouseOverOrDragging())
        mainCol = mainCol.brighter (0.1f);

    juce::ColourGradient capGrad (mainCol.brighter (0.18f), capRect.getTopLeft(),
                                  mainCol.darker (0.25f), capRect.getBottomLeft(), false);
    g.setGradientFill (capGrad);
    g.fillRoundedRectangle (capRect, 3.0f);

    // Top bevel highlight
    g.setColour (juce::Colours::white.withAlpha (cap == DrawbarCapColor::White ? 0.55f : 0.18f));
    g.drawLine (capRect.getX() + 2.0f, capRect.getY() + 1.5f, capRect.getRight() - 2.0f, capRect.getY() + 1.5f, 1.2f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (capRect, 3.0f, 1.0f);

    // Engraved footage label & current step badge
    g.setColour (textCol);
    g.setFont (juce::FontOptions (footage.containsChar ('\n') ? 7.2f : 8.5f, juce::Font::bold));
    g.drawFittedText (footage, capRect.reduced (1.0f).toNearestInt(), juce::Justification::centred, 2);
}

void DrawbarControl::setStepFromY (float y)
{
    const float capH = 22.0f;
    const float travelTop = 4.0f;
    const float travelSpan = juce::jmax (24.0f, static_cast<float> (getHeight()) - 8.0f - capH);
    const float norm = juce::jlimit (0.0f, 1.0f, (y - travelTop - capH * 0.5f) / travelSpan);
    const int newStep = juce::jlimit (0, 8, static_cast<int> (std::lround (norm * 8.0f)));
    if (newStep != currentStep)
        attachment.setValueAsPartOfGesture (static_cast<float> (newStep));
}

void DrawbarControl::mouseDown (const juce::MouseEvent& e)
{
    attachment.beginGesture();
    dragStartStep = currentStep;
    dragStartY = e.position.y;
    setStepFromY (e.position.y);
}

void DrawbarControl::mouseDrag (const juce::MouseEvent& e)
{
    const float capH = 22.0f;
    const float travelSpan = juce::jmax (24.0f, static_cast<float> (getHeight()) - 8.0f - capH);
    const float deltaSteps = ((e.position.y - dragStartY) / travelSpan) * 8.0f;
    if (std::abs (e.position.y - dragStartY) > 3.0f)
    {
        const int newStep = juce::jlimit (0, 8, static_cast<int> (std::lround (static_cast<float> (dragStartStep) + deltaSteps)));
        if (newStep != currentStep)
            attachment.setValueAsPartOfGesture (static_cast<float> (newStep));
    }
}

void DrawbarControl::mouseUp (const juce::MouseEvent&)
{
    attachment.endGesture();
}

void DrawbarControl::mouseDoubleClick (const juce::MouseEvent&)
{
    attachment.setValueAsCompleteGesture (0.0f);
}

void DrawbarControl::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    const int delta = (wheel.deltaY > 0.0f) ? -1 : 1; // Scroll up pushes drawbar in (toward 0)
    const int next = juce::jlimit (0, 8, currentStep + delta);
    if (next != currentStep)
        attachment.setValueAsCompleteGesture (static_cast<float> (next));
}

} // namespace vesper::ui
