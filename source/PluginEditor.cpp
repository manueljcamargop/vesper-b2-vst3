#include "PluginEditor.h"
#include "BinaryData.h"
#include "presets/Presets.h"
#include <cmath>

namespace vesper
{

namespace
{
constexpr const char* kFootLabels[9] = { "16'", "5\n1/3'", "8'", "4'", "2\n2/3'", "2'", "1\n3/5'", "1\n1/3'", "1'" };
constexpr ui::DrawbarCapColor kCapColors[9] = {
    ui::DrawbarCapColor::Brown,
    ui::DrawbarCapColor::Brown,
    ui::DrawbarCapColor::White,
    ui::DrawbarCapColor::White,
    ui::DrawbarCapColor::Black,
    ui::DrawbarCapColor::White,
    ui::DrawbarCapColor::Black,
    ui::DrawbarCapColor::Black,
    ui::DrawbarCapColor::White
};
constexpr const char* kVibNames[6] = { "V1", "C1", "V2", "C2", "V3", "C3" };
} // namespace

VesperB2AudioProcessorEditor::VesperB2AudioProcessorEditor (VesperB2AudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      upperPresetAttach (*p.getAPVTS().getParameter ("upperPreset"), [this] (float v)
                         {
                             upperPresetVal = juce::jlimit (0, 11, static_cast<int> (std::lround (v)));
                             updateDrawbarBankVisibility();
                             repaint();
                         }),
      vibUpperAttach (*p.getAPVTS().getParameter ("vibratoUpper"), [this] (float v)
                      {
                          vibUpperOn = (v >= 0.5f);
                          repaint();
                      }),
      leslieOnAttach (*p.getAPVTS().getParameter ("leslieOn"), [this] (float v)
                      {
                          leslieOn = (v >= 0.5f);
                          repaint();
                      }),
      leslieSpeedAttach (*p.getAPVTS().getParameter ("leslieSpeed"), [this] (float v)
                         {
                             leslieSpeed = juce::jlimit (0, 2, static_cast<int> (std::lround (v)));
                             repaint();
                         }),
      swellAttach (*p.getAPVTS().getParameter ("swell"), [this] (float v)
                   {
                       swellValue = juce::jlimit (0.0f, 1.0f, v);
                       repaint();
                   }),
      pianoKeyboard (p, dsp::ManualId::Upper)
{
    setLookAndFeel (&lookAndFeel);

    for (int i = 0; i < VesperSamples::namedResourceListSize; ++i)
    {
        if (juce::String (VesperSamples::originalFilenames[i]) == "don-key-icon-256.png")
        {
            int sz = 0;
            if (const char* data = VesperSamples::getNamedResource (VesperSamples::namedResourceList[i], sz))
                logoImage = juce::ImageCache::getFromMemory (data, sz);
            break;
        }
    }

    auto& apvts = p.getAPVTS();

    // Header: Factory Presets
    const auto& presets = presets::getFactoryPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        presetBox.addItem (juce::String (presets[static_cast<size_t> (i)].name), i + 1);

    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != audioProcessor.getCurrentPresetIndex())
            audioProcessor.applyFactoryPreset (idx);
    };
    addAndMakeVisible (presetBox);

    prevPresetBtn.onClick = [this]
    {
        const int count = audioProcessor.getNumPrograms();
        const int next = (audioProcessor.getCurrentPresetIndex() - 1 + count) % count;
        audioProcessor.applyFactoryPreset (next);
        refreshPresetCombo();
    };
    nextPresetBtn.onClick = [this]
    {
        const int count = audioProcessor.getNumPrograms();
        const int next = (audioProcessor.getCurrentPresetIndex() + 1) % count;
        audioProcessor.applyFactoryPreset (next);
        refreshPresetCombo();
    };
    creditsBtn.onClick = [this] { showCreditsDialog(); };
    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (creditsBtn);

    masterVolSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    masterVolSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (masterVolSlider);
    masterVolAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "masterVolume", masterVolSlider);

    masterVolLabel.setText ("OUT", juce::dontSendNotification);
    masterVolLabel.setJustificationType (juce::Justification::centred);
    masterVolLabel.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    masterVolLabel.setColour (juce::Label::textColourId, ui::Palette::brassBright);
    addAndMakeVisible (masterVolLabel);

    // 9 Upper Drawbars (Bank A# / Bank B) + 2 Pedal Drawbars
    for (int i = 0; i < dsp::kNumDrawbars; ++i)
    {
        upperADrawbars[static_cast<size_t> (i)] = std::make_unique<ui::DrawbarControl> (
            *apvts.getParameter ("upperA_" + juce::String (i)), kFootLabels[i], kCapColors[i]);
        upperBDrawbars[static_cast<size_t> (i)] = std::make_unique<ui::DrawbarControl> (
            *apvts.getParameter ("upperB_" + juce::String (i)), kFootLabels[i], kCapColors[i]);

        addAndMakeVisible (*upperADrawbars[static_cast<size_t> (i)]);
        addAndMakeVisible (*upperBDrawbars[static_cast<size_t> (i)]);
    }

    pedalDrawbars[0] = std::make_unique<ui::DrawbarControl> (*apvts.getParameter ("pedal_0"), "16'", ui::DrawbarCapColor::Brown);
    pedalDrawbars[1] = std::make_unique<ui::DrawbarControl> (*apvts.getParameter ("pedal_1"), "8'",  ui::DrawbarCapColor::Brown);
    addAndMakeVisible (*pedalDrawbars[0]);
    addAndMakeVisible (*pedalDrawbars[1]);

    // 4 Minimalist Fluted Knobs
    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (s);

        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        l.setColour (juce::Label::textColourId, ui::Palette::ivoryShadow);
        addAndMakeVisible (l);
    };

    setupKnob (vibModeKnob, vibModeLabel, "VIBRATO: C3");
    setupKnob (driveKnob,   driveLabel,   "DRIVE");
    setupKnob (clickKnob,   clickLabel,   "CLICK");
    setupKnob (reverbKnob,  reverbLabel,  "REVERB");

    vibModeAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "vibratoMode", vibModeKnob);
    driveAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "tubeDrive",   driveKnob);
    clickAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "keyClick",    clickKnob);
    reverbAttach  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "reverb",      reverbKnob);

    vibModeKnob.onValueChange = [this]
    {
        const int idx = juce::jlimit (0, 5, static_cast<int> (std::lround (vibModeKnob.getValue())));
        vibModeLabel.setText (juce::String ("VIBRATO: ") + kVibNames[idx], juce::dontSendNotification);
    };

    addAndMakeVisible (pianoKeyboard);

    upperPresetAttach.sendInitialUpdate();
    vibUpperAttach.sendInitialUpdate();
    leslieOnAttach.sendInitialUpdate();
    leslieSpeedAttach.sendInitialUpdate();
    swellAttach.sendInitialUpdate();
    vibModeKnob.onValueChange();

    refreshPresetCombo();
    setResizable (true, true);
    setResizeLimits (780, 480, 1400, 880);
    setSize (940, 560);

    startTimerHz (24);
}

VesperB2AudioProcessorEditor::~VesperB2AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VesperB2AudioProcessorEditor::updateDrawbarBankVisibility()
{
    const bool showA = (upperPresetVal == 10);
    for (int i = 0; i < dsp::kNumDrawbars; ++i)
    {
        upperADrawbars[static_cast<size_t> (i)]->setVisible (showA);
        upperBDrawbars[static_cast<size_t> (i)]->setVisible (! showA);
    }
}

void VesperB2AudioProcessorEditor::refreshPresetCombo()
{
    const int idx = audioProcessor.getCurrentPresetIndex();
    presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
}

void VesperB2AudioProcessorEditor::timerCallback()
{
    refreshPresetCombo();
    pianoKeyboard.repaint();
    repaint (walnutRailBounds.toNearestInt());
}

void VesperB2AudioProcessorEditor::resized()
{
    const auto b = getLocalBounds();
    const int w = b.getWidth();
    const int h = b.getHeight();

    // 1. Minimalist Header Bar (48px)
    const int headerH = 48;
    prevPresetBtn.setBounds   (268, 10, 26, 28);
    presetBox.setBounds       (298, 10, juce::jmax (170, w - 500), 28);
    nextPresetBtn.setBounds   (presetBox.getRight() + 4, 10, 26, 28);
    creditsBtn.setBounds      (w - 146, 10, 74, 28);
    masterVolLabel.setBounds  (w - 64, 3, 52, 11);
    masterVolSlider.setBounds (w - 58, 13, 40, 32);

    // 2. Matte-Black Drawbar Deck (184px)
    const int deckTop = headerH + 14;
    const int deckH = 182;
    drawbarDeckBounds = juce::Rectangle<float> (14.0f, static_cast<float> (deckTop),
                                                static_cast<float> (w - 28), static_cast<float> (deckH));

    // Left bank selector pills inside deck
    bankAButtonRect  = juce::Rectangle<float> (26.0f, static_cast<float> (deckTop + 26),  92.0f, 36.0f);
    bankBButtonRect  = juce::Rectangle<float> (26.0f, static_cast<float> (deckTop + 70),  92.0f, 36.0f);
    cancelButtonRect = juce::Rectangle<float> (26.0f, static_cast<float> (deckTop + 124), 92.0f, 30.0f);

    // 9 Wide Upper Drawbars + 2 Pedal Drawbars
    const float dbStartX = 142.0f;
    const float pedalAreaW = 110.0f;
    const float upperAreaW = static_cast<float> (w) - dbStartX - pedalAreaW - 36.0f;
    const float unitW = upperAreaW / 9.0f;
    const int dbY = deckTop + 22;
    const int dbH = deckH - 30;

    for (int i = 0; i < dsp::kNumDrawbars; ++i)
    {
        const int x = static_cast<int> (dbStartX + static_cast<float> (i) * unitW);
        const int dw = juce::jmin (44, static_cast<int> (unitW - 6.0f));
        const int cx = x + (static_cast<int> (unitW) - dw) / 2;
        upperADrawbars[static_cast<size_t> (i)]->setBounds (cx, dbY, dw, dbH);
        upperBDrawbars[static_cast<size_t> (i)]->setBounds (cx, dbY, dw, dbH);
    }

    const float pedalStartX = static_cast<float> (w) - pedalAreaW - 22.0f;
    pedalDrawbars[0]->setBounds (static_cast<int> (pedalStartX),      dbY, 38, dbH);
    pedalDrawbars[1]->setBounds (static_cast<int> (pedalStartX + 46), dbY, 38, dbH);

    // 3. Matte-Charcoal Control Strip (108px)
    const int stripTop = deckTop + deckH + 8;
    const int stripH = 104;
    controlStripBounds = juce::Rectangle<float> (14.0f, static_cast<float> (stripTop),
                                                 static_cast<float> (w - 28), static_cast<float> (stripH));

    // 2 Tall Ivory Rocker Tablets on left
    vibTabletRect    = juce::Rectangle<float> (26.0f,  static_cast<float> (stripTop + 14), 68.0f, 76.0f);
    leslieTabletRect = juce::Rectangle<float> (102.0f, static_cast<float> (stripTop + 14), 68.0f, 76.0f);

    // 4 Fluted Knobs in center
    const int knobAreaStart = 190;
    const int knobAreaEnd   = w - 98;
    const int colW = (knobAreaEnd - knobAreaStart) / 4;
    const int knobSize = 62;

    auto placeKnob = [&] (int idx, juce::Slider& s, juce::Label& l)
    {
        const int cx = knobAreaStart + idx * colW + colW / 2;
        s.setBounds (cx - knobSize / 2, stripTop + 10, knobSize, knobSize);
        l.setBounds (cx - colW / 2, stripTop + 14 + knobSize, colW, 16);
    };

    placeKnob (0, vibModeKnob, vibModeLabel);
    placeKnob (1, driveKnob,   driveLabel);
    placeKnob (2, clickKnob,   clickLabel);
    placeKnob (3, reverbKnob,  reverbLabel);

    // Swell Pedal on right (aligned with knobs)
    swellPedalRect = juce::Rectangle<float> (static_cast<float> (w - 78), static_cast<float> (stripTop + 12), 50.0f, 62.0f);

    // 4. Lower Walnut Rail (Half-Moon Leslie Switch + Credit Plaque)
    const int railTop = stripTop + stripH + 6;
    const int railH = 38;
    walnutRailBounds = juce::Rectangle<float> (14.0f, static_cast<float> (railTop),
                                               static_cast<float> (w - 28), static_cast<float> (railH));

    halfMoonRect = juce::Rectangle<float> (22.0f, static_cast<float> (railTop + 3), 150.0f, 32.0f);
    slowRect     = juce::Rectangle<float> (25.0f, static_cast<float> (railTop + 5), 46.0f, 28.0f);
    stopRect     = juce::Rectangle<float> (74.0f, static_cast<float> (railTop + 5), 46.0f, 28.0f);
    fastRect     = juce::Rectangle<float> (123.0f, static_cast<float> (railTop + 5), 46.0f, 28.0f);

    // 5. Single Clean 61-Key Piano-Style Keyboard
    const int kbTop = railTop + railH + 6;
    const int kbH = juce::jmax (100, h - kbTop - 12);
    pianoKeyboard.setBounds (14, kbTop, w - 28, kbH);
}

void VesperB2AudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    if (bankAButtonRect.contains (e.position))
    {
        upperPresetAttach.setValueAsCompleteGesture (10.0f);
        return;
    }
    if (bankBButtonRect.contains (e.position))
    {
        upperPresetAttach.setValueAsCompleteGesture (11.0f);
        return;
    }
    if (cancelButtonRect.contains (e.position))
    {
        upperPresetAttach.setValueAsCompleteGesture (0.0f);
        return;
    }
    if (vibTabletRect.contains (e.position))
    {
        vibUpperAttach.setValueAsCompleteGesture (vibUpperOn ? 0.0f : 1.0f);
        return;
    }
    if (leslieTabletRect.contains (e.position))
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

void VesperB2AudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (draggingSwell)
    {
        const float norm = juce::jlimit (0.0f, 1.0f,
            (swellPedalRect.getBottom() - e.position.y) / juce::jmax (1.0f, swellPedalRect.getHeight()));
        swellAttach.setValueAsPartOfGesture (norm);
    }
}

void VesperB2AudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    if (draggingSwell)
    {
        draggingSwell = false;
        swellAttach.endGesture();
    }
}

void VesperB2AudioProcessorEditor::showCreditsDialog()
{
    class CreditsContent : public juce::Component
    {
    public:
        explicit CreditsContent (const juce::Image& img) : badge (img)
        {
            for (int i = 0; i < VesperSamples::namedResourceListSize; ++i)
            {
                if (juce::String (VesperSamples::originalFilenames[i]) == "CREDITS.txt")
                {
                    int sz = 0;
                    if (const char* data = VesperSamples::getNamedResource (VesperSamples::namedResourceList[i], sz))
                        creditsText = juce::String::fromUTF8 (data, sz);
                    break;
                }
            }

            textEditor.setMultiLine (true, true);
            textEditor.setReadOnly (true);
            textEditor.setScrollbarsShown (true);
            textEditor.setCaretVisible (false);
            textEditor.setColour (juce::TextEditor::backgroundColourId, ui::Palette::drawbarRecess);
            textEditor.setColour (juce::TextEditor::textColourId, ui::Palette::ivory);
            textEditor.setColour (juce::TextEditor::outlineColourId, ui::Palette::brassDark);
            textEditor.setFont (juce::FontOptions (12.0f));
            textEditor.setText (creditsText, false);
            addAndMakeVisible (textEditor);

            setSize (520, 420);
        }

        void resized() override
        {
            textEditor.setBounds (18, 154, getWidth() - 36, getHeight() - 170);
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            ui::HammondLookAndFeel::paintWalnutWood (g, b, 0.0f);

            if (badge.isValid())
            {
                const auto iconRect = juce::Rectangle<float> (b.getCentreX() - 48.0f, 12.0f, 96.0f, 96.0f);
                g.drawImage (badge, iconRect, juce::RectanglePlacement::centred);
            }

            g.setColour (ui::Palette::brassBright);
            g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
            g.drawText ("DON-KEY ORGAN B-2  (HAMMOND B-2)", 16, 112, getWidth() - 32, 22, juce::Justification::centred, false);

            g.setColour (ui::Palette::ivoryShadow);
            g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
            g.drawText (juce::String (juce::CharPointer_UTF8 ("\xC2\xA9 2026 Manuel Camargo \xE2\x80\x94 Don-Key Plugins (GPLv3 / CC0-1.0)")),
                        16, 132, getWidth() - 32, 18, juce::Justification::centred, false);
        }

    private:
        juce::Image badge;
        juce::String creditsText;
        juce::TextEditor textEditor;
    };

    juce::DialogWindow::LaunchOptions opts;
    opts.content.setOwned (new CreditsContent (logoImage));
    opts.dialogTitle = juce::String (juce::CharPointer_UTF8 ("Don-Key Organ B-2 \xE2\x80\x94 Cr\xC3\xA9" "ditos y Licencia"));
    opts.dialogBackgroundColour = ui::Palette::walnutDark;
    opts.escapeKeyTriggersCloseButton = true;
    opts.useNativeTitleBar = true;
    opts.resizable = false;
    opts.launchAsync();
}

void VesperB2AudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // Warm satin walnut cabinet
    ui::HammondLookAndFeel::paintWalnutWood (g, b, 0.0f);

    // Header Bar
    const auto headerRect = b.withHeight (48.0f);
    g.setColour (juce::Colour (0xff161412).withAlpha (0.90f));
    g.fillRect (headerRect);
    g.setColour (ui::Palette::brassMid.withAlpha (0.55f));
    g.drawLine (0.0f, 48.0f, b.getRight(), 48.0f, 1.2f);

    if (logoImage.isValid())
        g.drawImage (logoImage, juce::Rectangle<float> (10.0f, 4.0f, 40.0f, 40.0f), juce::RectanglePlacement::centred);

    g.setColour (ui::Palette::brassBright);
    g.setFont (juce::FontOptions (16.5f, juce::Font::bold));
    g.drawText ("DON-KEY ORGAN B-2", 58, 5, 205, 22, juce::Justification::centredLeft, false);

    g.setColour (ui::Palette::ivoryShadow);
    g.setFont (juce::FontOptions (9.0f, juce::Font::plain));
    g.drawText ("HAMMOND B-2 CONSOLE", 58, 27, 205, 13, juce::Justification::centredLeft, false);

    // Carved Walnut Speaker Louver Vents above Drawbar Deck (matching reference)
    for (int v = 0; v < 2; ++v)
    {
        const float vy = drawbarDeckBounds.getY() - 9.0f + static_cast<float> (v) * 4.0f;
        g.setColour (juce::Colour (0xff1a0c05));
        g.fillRoundedRectangle (drawbarDeckBounds.getCentreX() - 110.0f, vy, 220.0f, 2.2f, 1.0f);
    }

    // Matte-Black Drawbar Deck
    ui::HammondLookAndFeel::paintBrassPlate (g, drawbarDeckBounds, 5.0f);
    g.setColour (juce::Colour (0xff121214));
    g.fillRoundedRectangle (drawbarDeckBounds.reduced (2.5f), 4.0f);

    // Deck section labels
    g.setColour (ui::Palette::ivoryShadow.withAlpha (0.75f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("DRAWBARS  (9-HARMONIC B-2)", 142, static_cast<int> (drawbarDeckBounds.getY()) + 4, 240, 15,
                juce::Justification::centredLeft, false);
    g.drawText ("PEDAL", static_cast<int> (drawbarDeckBounds.getRight()) - 118, static_cast<int> (drawbarDeckBounds.getY()) + 4,
                96, 15, juce::Justification::centred, false);

    // Bank A# / B / Cancel Selector Pills
    auto drawPill = [&] (juce::Rectangle<float> r, const juce::String& title, bool active)
    {
        g.setColour (active ? ui::Palette::ivory : juce::Colour (0xff232225));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (active ? ui::Palette::amberLamp : juce::Colour (0xff48464c));
        g.drawRoundedRectangle (r, 4.0f, active ? 1.5f : 1.0f);
        g.setColour (active ? ui::Palette::ebony : ui::Palette::ivoryShadow);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText (title, r, juce::Justification::centred, false);
    };
    drawPill (bankAButtonRect,  "BANK  A#", upperPresetVal == 10);
    drawPill (bankBButtonRect,  "BANK  B",  upperPresetVal == 11);
    drawPill (cancelButtonRect, "CANCEL",   upperPresetVal == 0);

    // Matte-Charcoal Control Strip
    ui::HammondLookAndFeel::paintBrassPlate (g, controlStripBounds, 5.0f);

    // Tall Ivory Rocker Tablets (Vibrato & Leslie Cab)
    auto drawTablet = [&] (juce::Rectangle<float> r, const juce::String& title, bool on)
    {
        g.setColour (juce::Colour (0xff0d0d0f));
        g.fillRoundedRectangle (r, 3.5f);
        const auto tab = r.reduced (2.5f);
        juce::ColourGradient grad (on ? juce::Colour (0xfff6efe0) : juce::Colour (0xffd5ccb6), tab.getTopLeft(),
                                   on ? juce::Colour (0xffd4cbb6) : juce::Colour (0xffa49b87), tab.getBottomLeft(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (tab, 2.5f);

        g.setColour (on ? ui::Palette::amberLamp : juce::Colour (0xff70695b));
        g.fillRoundedRectangle (tab.withHeight (4.5f).reduced (2.0f, 0.5f), 1.5f);

        g.setColour (ui::Palette::ebony);
        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.drawText (on ? "ON" : "OFF", tab.withHeight (16.0f).translated (0.0f, 4.0f), juce::Justification::centred, false);
        g.drawFittedText (title, tab.withTrimmedTop (18.0f).reduced (2.0f, 4.0f).toNearestInt(),
                          juce::Justification::centred, 2);
    };
    drawTablet (vibTabletRect,    "VIBRATO", vibUpperOn);
    drawTablet (leslieTabletRect, "LESLIE\n122", leslieOn);

    // Minimalist Swell Treadle
    g.setColour (ui::Palette::ebony);
    g.fillRoundedRectangle (swellPedalRect, 4.0f);
    g.setColour (juce::Colour (0xff48484c));
    g.drawRoundedRectangle (swellPedalRect, 4.0f, 1.0f);
    const float fillH = (swellPedalRect.getHeight() - 8.0f) * swellValue;
    const auto fillRect = juce::Rectangle<float> (swellPedalRect.getX() + 4.0f,
                                                  swellPedalRect.getBottom() - 4.0f - fillH,
                                                  swellPedalRect.getWidth() - 8.0f,
                                                  fillH);
    g.setColour (ui::Palette::amberLamp.withAlpha (0.85f));
    g.fillRoundedRectangle (fillRect, 2.5f);
    g.setColour (ui::Palette::ivory);
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.drawText (juce::String (static_cast<int> (std::lround (swellValue * 100.0f))) + "%",
                swellPedalRect, juce::Justification::centred, false);

    g.setColour (ui::Palette::ivoryShadow);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("SWELL", swellPedalRect.getX() - 4.0f, swellPedalRect.getBottom() + 2.0f,
                swellPedalRect.getWidth() + 8.0f, 16.0f, juce::Justification::centred, false);

    // Lower Walnut Rail: Curved Half-Moon Leslie Switch + Minimal Don-Key Credit
    g.setColour (juce::Colour (0xff121214));
    g.fillRoundedRectangle (halfMoonRect, 16.0f);
    g.setColour (juce::Colour (0xff4c4a48));
    g.drawRoundedRectangle (halfMoonRect, 16.0f, 1.0f);

    auto drawHm = [&] (juce::Rectangle<float> r, const juce::String& txt, bool active)
    {
        if (active)
        {
            g.setColour (ui::Palette::ivory);
            g.fillRoundedRectangle (r.reduced (2.0f), 10.0f);
        }
        g.setColour (active ? ui::Palette::ebony : ui::Palette::ivoryShadow.withAlpha (0.85f));
        g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
        g.drawText (txt, r, juce::Justification::centred, false);
    };
    drawHm (slowRect, "SLOW", leslieSpeed == 0);
    drawHm (stopRect, "STOP", leslieSpeed == 1);
    drawHm (fastRect, "FAST", leslieSpeed == 2);

    // Spinning rotor indicator dot beside Half-Moon switch
    const float hornAng = audioProcessor.getLeslie().getHornAngleRad();
    const auto dotCenter = juce::Point<float> (halfMoonRect.getRight() + 18.0f, halfMoonRect.getCentreY());
    g.setColour (juce::Colour (0xff161412));
    g.fillEllipse (dotCenter.x - 10.0f, dotCenter.y - 10.0f, 20.0f, 20.0f);
    g.setColour (leslieOn ? ui::Palette::amberLamp : ui::Palette::ivoryShadow.withAlpha (0.3f));
    g.drawLine (dotCenter.x - std::cos (hornAng) * 6.0f, dotCenter.y - std::sin (hornAng) * 6.0f,
                dotCenter.x + std::cos (hornAng) * 6.0f, dotCenter.y + std::sin (hornAng) * 6.0f, 2.0f);

    // Minimalist Engraved Vintage B-2 Signature + Don-Key Plugins Credit
    g.setColour (ui::Palette::ivory.withAlpha (0.85f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("HAMMOND B-2 EMULATION", walnutRailBounds.reduced (210.0f, 0.0f), juce::Justification::centred, false);

    g.setColour (ui::Palette::ivoryShadow.withAlpha (0.75f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("\xC2\xA9 2026 Manuel Camargo \xE2\x80\x94 Don-Key Plugins")),
                walnutRailBounds.withLeft (walnutRailBounds.getRight() - 250.0f).reduced (6.0f, 0.0f),
                juce::Justification::centredRight, false);
}

} // namespace vesper
