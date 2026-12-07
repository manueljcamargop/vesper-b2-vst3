#include "PresetKeysComponent.h"
#include "HammondLookAndFeel.h"
#include <cmath>

namespace vesper::ui
{

PresetKeysComponent::PresetKeysComponent (juce::RangedAudioParameter& presetParam, bool isUpperManual)
    : attachment (presetParam, [this] (float v)
                  {
                      selectedKey = juce::jlimit (0, 11, static_cast<int> (std::lround (v)));
                      repaint();
                  }),
      upper (isUpperManual)
{
    attachment.sendInitialUpdate();
}

void PresetKeysComponent::computeKeyRects (std::array<KeyRect, 12>& out) const
{
    const auto b = getLocalBounds().toFloat();
    const float topLabelH = 16.0f;
    const auto kb = b.withTrimmedTop (topLabelH).reduced (2.0f, 1.0f);

    // 7 natural keys (C, D, E, F, G, A, B) -> Ebony black on reverse-color preset octave
    const float whiteW = kb.getWidth() / 7.0f;
    const int naturalIndices[7] = { 0, 2, 4, 5, 7, 9, 11 };

    for (int i = 0; i < 7; ++i)
    {
        const int idx = naturalIndices[i];
        out[static_cast<size_t> (idx)] = {
            idx, false,
            juce::Rectangle<float> (kb.getX() + i * whiteW + 0.5f, kb.getY(), whiteW - 1.0f, kb.getHeight())
        };
    }

    // 5 sharp keys (C#, D#, F#, G#, A#) -> Ivory white on reverse-color preset octave
    const float blackW = whiteW * 0.64f;
    const float blackH = kb.getHeight() * 0.62f;
    const struct { int idx; float pos; } sharps[5] = {
        { 1, 0.72f }, { 3, 1.78f }, { 6, 3.70f }, { 8, 4.74f }, { 10, 5.78f }
    };

    for (const auto& s : sharps)
    {
        out[static_cast<size_t> (s.idx)] = {
            s.idx, true,
            juce::Rectangle<float> (kb.getX() + s.pos * whiteW - blackW * 0.5f + whiteW * 0.25f, kb.getY(), blackW, blackH)
        };
    }
}

void PresetKeysComponent::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto& defs = upper ? presets::getUpperManualPresetKeys() : presets::getLowerManualPresetKeys();
    const auto& activeDef = defs[static_cast<size_t> (selectedKey)];

    // Top engraved brass strip showing current preset name
    g.setColour (Palette::drawbarRecess);
    g.fillRoundedRectangle (b.withHeight (15.0f), 2.5f);
    g.setColour (Palette::brassBright);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    const juce::String text = juce::String (activeDef.keyName) + ": " + activeDef.label;
    g.drawText (text, b.withHeight (15.0f).reduced (3.0f, 0.0f), juce::Justification::centred, true);

    std::array<KeyRect, 12> keys;
    computeKeyRects (keys);

    // Draw natural (ebony black) keys first
    for (const auto& k : keys)
    {
        if (k.isSharp) continue;
        const bool isLatched = (k.index == selectedKey);
        auto r = k.rect;
        if (isLatched) r = r.translated (0.0f, 2.5f);

        g.setColour (isLatched ? juce::Colour (0xff3a3128) : juce::Colour (0xff23201d));
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (isLatched ? Palette::amberLamp : juce::Colour (0xff4a433b));
        g.drawRoundedRectangle (r, 2.0f, isLatched ? 1.5f : 0.9f);

        g.setColour (isLatched ? Palette::amberLamp : Palette::ivoryShadow.withAlpha (0.7f));
        g.setFont (juce::FontOptions (8.0f, juce::Font::bold));
        g.drawText (defs[static_cast<size_t> (k.index)].keyName,
                    r.withTop (r.getBottom() - 14.0f), juce::Justification::centred, false);
    }

    // Draw sharp (ivory white) keys on top
    for (const auto& k : keys)
    {
        if (! k.isSharp) continue;
        const bool isLatched = (k.index == selectedKey);
        auto r = k.rect;
        if (isLatched) r = r.translated (0.0f, 2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0.8f, 1.5f), 2.0f);

        g.setColour (isLatched ? Palette::brassBright : Palette::ivory);
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (isLatched ? Palette::amberLamp : Palette::ebony);
        g.drawRoundedRectangle (r, 2.0f, isLatched ? 1.5f : 0.8f);

        g.setColour (Palette::ebony);
        g.setFont (juce::FontOptions (7.5f, juce::Font::bold));
        g.drawText (defs[static_cast<size_t> (k.index)].keyName,
                    r.withTop (r.getBottom() - 12.0f), juce::Justification::centred, false);
    }
}

void PresetKeysComponent::mouseDown (const juce::MouseEvent& e)
{
    std::array<KeyRect, 12> keys;
    computeKeyRects (keys);

    // Check sharps first (on top)
    for (const auto& k : keys)
    {
        if (k.isSharp && k.rect.contains (e.position))
        {
            attachment.setValueAsCompleteGesture (static_cast<float> (k.index));
            return;
        }
    }
    for (const auto& k : keys)
    {
        if (! k.isSharp && k.rect.contains (e.position))
        {
            attachment.setValueAsCompleteGesture (static_cast<float> (k.index));
            return;
        }
    }
}

} // namespace vesper::ui
