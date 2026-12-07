#include "OrganKeyboardComponent.h"
#include "HammondLookAndFeel.h"

namespace vesper::ui
{

namespace
{
bool isBlackKeyNote (int midi) noexcept
{
    const int n = midi % 12;
    return n == 1 || n == 3 || n == 6 || n == 8 || n == 10;
}
} // namespace

OrganKeyboardComponent::OrganKeyboardComponent (VesperB2AudioProcessor& proc, dsp::ManualId manualId)
    : processor (proc), manual (manualId)
{
}

void OrganKeyboardComponent::buildLayout (std::vector<NoteBox>& boxes) const
{
    boxes.clear();
    const auto b = getLocalBounds().toFloat().reduced (1.0f);
    const int totalKeys = (manual == dsp::ManualId::Pedal) ? dsp::kNumPedalKeys : dsp::kNumManualKeys;

    int whiteCount = 0;
    for (int i = 0; i < totalKeys; ++i)
        if (! isBlackKeyNote (36 + i))
            ++whiteCount;

    const float whiteW = b.getWidth() / static_cast<float> (whiteCount);
    const float blackW = whiteW * 0.62f;
    const float blackH = b.getHeight() * (manual == dsp::ManualId::Pedal ? 0.56f : 0.62f);

    int wIdx = 0;
    for (int i = 0; i < totalKeys; ++i)
    {
        const int midi = 36 + i;
        if (! isBlackKeyNote (midi))
        {
            boxes.push_back ({ midi, false,
                               juce::Rectangle<float> (b.getX() + static_cast<float> (wIdx) * whiteW,
                                                       b.getY(), whiteW - 0.8f, b.getHeight()) });
            ++wIdx;
        }
    }

    wIdx = 0;
    for (int i = 0; i < totalKeys; ++i)
    {
        const int midi = 36 + i;
        if (! isBlackKeyNote (midi))
        {
            ++wIdx;
        }
        else
        {
            const float xCenter = b.getX() + static_cast<float> (wIdx) * whiteW;
            boxes.push_back ({ midi, true,
                               juce::Rectangle<float> (xCenter - blackW * 0.5f, b.getY(), blackW, blackH) });
        }
    }
}

void OrganKeyboardComponent::paint (juce::Graphics& g)
{
    std::vector<NoteBox> boxes;
    buildLayout (boxes);
    const auto& eng = processor.getEngine();

    // Piano-style ivory keys
    for (const auto& nb : boxes)
    {
        if (nb.isBlack) continue;
        const bool down = eng.isKeyDown (manual, nb.midiNote - 36);
        auto r = nb.rect;
        if (down) r = r.translated (0.0f, 2.0f);

        juce::ColourGradient keyGrad (down ? Palette::brassBright : juce::Colour (0xfffaf6ec),
                                      r.getTopLeft(),
                                      down ? Palette::brassMid : juce::Colour (0xffe5dcc6),
                                      r.getBottomLeft(), false);
        g.setGradientFill (keyGrad);
        g.fillRoundedRectangle (r, 2.5f);
        g.setColour (juce::Colour (0xff2c1a0e).withAlpha (0.85f));
        g.drawRoundedRectangle (r, 2.5f, 0.9f);

        if (nb.midiNote % 12 == 0)
        {
            const int oct = (nb.midiNote / 12) - 1;
            g.setColour (Palette::walnutDark.withAlpha (0.55f));
            g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
            g.drawText ("C" + juce::String (oct), r.withTop (r.getBottom() - 16.0f),
                        juce::Justification::centred, false);
        }
    }

    // Piano-style glossy ebony sharp keys
    for (const auto& nb : boxes)
    {
        if (! nb.isBlack) continue;
        const bool down = eng.isKeyDown (manual, nb.midiNote - 36);
        auto r = nb.rect;
        if (down) r = r.translated (0.0f, 1.5f);

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r.translated (1.0f, 2.0f), 2.0f);

        juce::ColourGradient blkGrad (down ? Palette::amberLamp : juce::Colour (0xff343230),
                                      r.getTopLeft(),
                                      down ? Palette::brassMid : juce::Colour (0xff121110),
                                      r.getBottomLeft(), false);
        g.setGradientFill (blkGrad);
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.drawLine (r.getX() + 2.0f, r.getY() + 2.0f, r.getX() + 2.0f, r.getBottom() - 6.0f, 1.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (r, 2.0f, 0.8f);
    }
}

int OrganKeyboardComponent::findNoteAt (juce::Point<float> p) const
{
    std::vector<NoteBox> boxes;
    buildLayout (boxes);

    for (const auto& nb : boxes)
        if (nb.isBlack && nb.rect.contains (p))
            return nb.midiNote;

    for (const auto& nb : boxes)
        if (! nb.isBlack && nb.rect.contains (p))
            return nb.midiNote;

    return -1;
}

void OrganKeyboardComponent::mouseDown (const juce::MouseEvent& e)
{
    const int midi = findNoteAt (e.position);
    if (midi >= 0)
    {
        mouseHeldMidi = midi;
        processor.sendVirtualNote (manual, midi, true);
        repaint();
    }
}

void OrganKeyboardComponent::mouseDrag (const juce::MouseEvent& e)
{
    const int midi = findNoteAt (e.position);
    if (midi != mouseHeldMidi)
    {
        if (mouseHeldMidi >= 0)
            processor.sendVirtualNote (manual, mouseHeldMidi, false);
        mouseHeldMidi = midi;
        if (mouseHeldMidi >= 0)
            processor.sendVirtualNote (manual, mouseHeldMidi, true);
        repaint();
    }
}

void OrganKeyboardComponent::mouseUp (const juce::MouseEvent&)
{
    if (mouseHeldMidi >= 0)
    {
        processor.sendVirtualNote (manual, mouseHeldMidi, false);
        mouseHeldMidi = -1;
        repaint();
    }
}

} // namespace vesper::ui
