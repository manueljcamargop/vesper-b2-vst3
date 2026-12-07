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
} // namespace

VesperB2AudioProcessorEditor::VesperB2AudioProcessorEditor (VesperB2AudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      vibratoControls (p.getAPVTS()),
      consoleRack (p),
      upperPresetKeys (*p.getAPVTS().getParameter ("upperPreset"), true),
      lowerPresetKeys (*p.getAPVTS().getParameter ("lowerPreset"), false),
      upperKeyboard (p, dsp::ManualId::Upper),
      lowerKeyboard (p, dsp::ManualId::Lower),
      pedalKeyboard (p, dsp::ManualId::Pedal)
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

    // Header: Factory presets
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

    // Header: MIDI Routing & Master Volume
    midiModeBox.addItem ("MIDI: Split (C4)", 1);
    midiModeBox.addItem ("MIDI: Dual Ch 1-3", 2);
    midiModeBox.addItem ("MIDI: Upper All", 3);
    addAndMakeVisible (midiModeBox);
    midiModeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "midiMode", midiModeBox);

    masterVolSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    masterVolSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (masterVolSlider);
    masterVolAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "masterVolume", masterVolSlider);

    masterVolLabel.setText ("OUT", juce::dontSendNotification);
    masterVolLabel.setJustificationType (juce::Justification::centred);
    masterVolLabel.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    masterVolLabel.setColour (juce::Label::textColourId, ui::Palette::brassBright);
    addAndMakeVisible (masterVolLabel);

    addAndMakeVisible (vibratoControls);
    addAndMakeVisible (consoleRack);

    // Build all 38 Drawbars
    for (int i = 0; i < dsp::kNumDrawbars; ++i)
    {
        upperADrawbars[static_cast<size_t> (i)] = std::make_unique<ui::DrawbarControl> (
            *apvts.getParameter ("upperA_" + juce::String (i)), kFootLabels[i], kCapColors[i]);
        upperBDrawbars[static_cast<size_t> (i)] = std::make_unique<ui::DrawbarControl> (
            *apvts.getParameter ("upperB_" + juce::String (i)), kFootLabels[i], kCapColors[i]);
        lowerADrawbars[static_cast<size_t> (i)] = std::make_unique<ui::DrawbarControl> (
            *apvts.getParameter ("lowerA_" + juce::String (i)), kFootLabels[i], kCapColors[i]);
        lowerBDrawbars[static_cast<size_t> (i)] = std::make_unique<ui::DrawbarControl> (
            *apvts.getParameter ("lowerB_" + juce::String (i)), kFootLabels[i], kCapColors[i]);

        addAndMakeVisible (*upperADrawbars[static_cast<size_t> (i)]);
        addAndMakeVisible (*upperBDrawbars[static_cast<size_t> (i)]);
        addAndMakeVisible (*lowerADrawbars[static_cast<size_t> (i)]);
        addAndMakeVisible (*lowerBDrawbars[static_cast<size_t> (i)]);
    }

    pedalDrawbars[0] = std::make_unique<ui::DrawbarControl> (*apvts.getParameter ("pedal_0"), "16'", ui::DrawbarCapColor::Brown);
    pedalDrawbars[1] = std::make_unique<ui::DrawbarControl> (*apvts.getParameter ("pedal_1"), "8'",  ui::DrawbarCapColor::Brown);
    addAndMakeVisible (*pedalDrawbars[0]);
    addAndMakeVisible (*pedalDrawbars[1]);

    addAndMakeVisible (upperPresetKeys);
    addAndMakeVisible (lowerPresetKeys);
    addAndMakeVisible (upperKeyboard);
    addAndMakeVisible (lowerKeyboard);
    addAndMakeVisible (pedalKeyboard);

    refreshPresetCombo();
    setResizable (true, true);
    setResizeLimits (980, 640, 1600, 1080);
    setSize (1180, 740);

    startTimerHz (24);
}

VesperB2AudioProcessorEditor::~VesperB2AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VesperB2AudioProcessorEditor::refreshPresetCombo()
{
    const int idx = audioProcessor.getCurrentPresetIndex();
    presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
}

void VesperB2AudioProcessorEditor::timerCallback()
{
    refreshPresetCombo();
    consoleRack.repaint();
    upperKeyboard.repaint();
    lowerKeyboard.repaint();
    pedalKeyboard.repaint();
    repaint (drawbarDeckBounds.toNearestInt());
}

void VesperB2AudioProcessorEditor::resized()
{
    const auto b = getLocalBounds();
    const int w = b.getWidth();
    const int h = b.getHeight();

    // 1. Header Bar (52px)
    const int headerH = 52;
    prevPresetBtn.setBounds (346, 12, 26, 28);
    presetBox.setBounds     (376, 12, juce::jmax (170, w - 768), 28);
    nextPresetBtn.setBounds (presetBox.getRight() + 4, 12, 26, 28);
    creditsBtn.setBounds    (w - 310, 12, 74, 28);
    midiModeBox.setBounds   (w - 228, 12, 150, 28);
    masterVolLabel.setBounds  (w - 72, 4, 58, 12);
    masterVolSlider.setBounds (w - 64, 15, 42, 33);

    // 2. Upper Console (Vibrato Left + 38 Drawbars Right)
    const int consoleTop = headerH + 8;
    const int consoleH   = juce::jmax (172, static_cast<int> (h * 0.27f));
    const int vibW = 224;
    vibratoControls.setBounds (12, consoleTop, vibW, consoleH);

    drawbarDeckBounds = juce::Rectangle<float> (static_cast<float> (12 + vibW + 10),
                                                static_cast<float> (consoleTop),
                                                static_cast<float> (w - (12 + vibW + 22)),
                                                static_cast<float> (consoleH));

    // Layout 38 drawbars into 5 classic Hammond groups: Upper A# (9), Upper B (9), Pedal (2), Lower A# (9), Lower B (9)
    const float deckX = drawbarDeckBounds.getX() + 8.0f;
    const float deckW = drawbarDeckBounds.getWidth() - 16.0f;
    const float unitW = deckW / 40.5f; // 38 drawbars + spacing gaps
    const int dbY = consoleTop + 24;
    const int dbH = consoleH - 32;

    auto layoutBank = [&] (auto& arr, int count, float startX, juce::Rectangle<float>& groupBox)
    {
        groupBox = juce::Rectangle<float> (startX - 2.0f, static_cast<float> (consoleTop + 4),
                                           static_cast<float> (count) * unitW + 4.0f, static_cast<float> (consoleH - 8));
        for (int i = 0; i < count; ++i)
        {
            arr[static_cast<size_t> (i)]->setBounds (static_cast<int> (startX + static_cast<float> (i) * unitW),
                                                     dbY,
                                                     static_cast<int> (unitW - 1.0f),
                                                     dbH);
        }
    };

    float curX = deckX;
    layoutBank (upperADrawbars, 9, curX, upperABounds); curX += 9.5f * unitW;
    layoutBank (upperBDrawbars, 9, curX, upperBBounds); curX += 9.6f * unitW;
    layoutBank (pedalDrawbars,  2, curX, pedalBounds);  curX += 2.6f * unitW;
    layoutBank (lowerADrawbars, 9, curX, lowerABounds); curX += 9.5f * unitW;
    layoutBank (lowerBDrawbars, 9, curX, lowerBBounds);

    // 3. Leslie / Preamp / Swell Rack (112px)
    const int rackTop = consoleTop + consoleH + 8;
    const int rackH = 112;
    consoleRack.setBounds (12, rackTop, w - 24, rackH);

    // 4. Dual 61-key Manuals + Reverse-Color Preset Keys + 25-note Pedalboard
    const int manualsTop = rackTop + rackH + 8;
    const int availH = juce::jmax (180, h - manualsTop - 10);
    const int pedalH = 44;
    const int manualH = (availH - pedalH - 12) / 2;
    const int presetKeysW = 196;

    upperPresetKeys.setBounds (12, manualsTop, presetKeysW, manualH);
    upperKeyboard.setBounds   (12 + presetKeysW + 6, manualsTop, w - 30 - presetKeysW, manualH);

    const int lowerTop = manualsTop + manualH + 6;
    lowerPresetKeys.setBounds (12, lowerTop, presetKeysW, manualH);
    lowerKeyboard.setBounds   (12 + presetKeysW + 6, lowerTop, w - 30 - presetKeysW, manualH);

    const int pedalTop = lowerTop + manualH + 6;
    pedalKeyboard.setBounds   (12 + presetKeysW + 6, pedalTop, static_cast<int> ((w - 30 - presetKeysW) * 0.56f), pedalH);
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

    // Rich 1951 Walnut Console Cabinet Backdrop
    ui::HammondLookAndFeel::paintWalnutWood (g, b, 0.0f);

    // Top Engraved Brass Nameplate Bar
    const auto headerRect = b.withHeight (52.0f);
    g.setColour (ui::Palette::drawbarRecess.withAlpha (0.88f));
    g.fillRect (headerRect);
    g.setColour (ui::Palette::brassMid.withAlpha (0.65f));
    g.drawLine (0.0f, 52.0f, b.getRight(), 52.0f, 1.5f);

    // Official Don-Key Plugins Icon
    if (logoImage.isValid())
    {
        const auto logoRect = juce::Rectangle<float> (10.0f, 4.0f, 44.0f, 44.0f);
        g.drawImage (logoImage, logoRect, juce::RectanglePlacement::centred);
    }

    // Nameplate Badge
    g.setColour (ui::Palette::brassBright);
    g.setFont (juce::FontOptions (17.5f, juce::Font::bold));
    g.drawText ("DON-KEY ORGAN B-2", 62, 5, 275, 22, juce::Justification::centredLeft, false);

    g.setColour (ui::Palette::ivoryShadow);
    g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("HAMMOND B-2 CONSOLE  \xE2\x80\xA2  MANUEL CAMARGO")),
                62, 28, 280, 14, juce::Justification::centredLeft, false);

    // Drawbar Recessed Bed (Matte Black Deck) & Carved Walnut Louver Vents (above deck, matching reference)
    for (int v = 0; v < 2; ++v)
    {
        const float vy = drawbarDeckBounds.getY() - 6.0f + static_cast<float> (v) * 3.0f;
        if (vy > 53.0f)
        {
            g.setColour (juce::Colour (0xff1a0c05));
            g.fillRoundedRectangle (drawbarDeckBounds.getCentreX() - 95.0f, vy, 190.0f, 2.0f, 1.0f);
        }
    }

    ui::HammondLookAndFeel::paintBrassPlate (g, drawbarDeckBounds, 5.0f);
    g.setColour (juce::Colour (0xff121214));
    g.fillRoundedRectangle (drawbarDeckBounds.reduced (3.0f), 4.0f);

    const int uPre = static_cast<int> (std::lround (audioProcessor.getAPVTS().getRawParameterValue ("upperPreset")->load()));
    const int lPre = static_cast<int> (std::lround (audioProcessor.getAPVTS().getRawParameterValue ("lowerPreset")->load()));

    auto drawBankHeader = [&] (juce::Rectangle<float> r, const juce::String& title, bool active, bool showLiveTag)
    {
        g.setColour (active ? ui::Palette::amberLamp : ui::Palette::ivoryShadow.withAlpha (0.75f));
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.drawText (title + ((active && showLiveTag) ? " [LIVE]" : ""), r.withHeight (17.0f), juce::Justification::centred, false);

        if (active && showLiveTag)
        {
            g.setColour (ui::Palette::amberLamp.withAlpha (0.4f));
            g.drawRoundedRectangle (r, 3.0f, 1.0f);
        }
    };

    drawBankHeader (upperABounds, "UPPER A#", uPre == 10, true);
    drawBankHeader (upperBBounds, "UPPER B",  uPre == 11, true);
    drawBankHeader (pedalBounds,  "PEDAL",    true,       false);
    drawBankHeader (lowerABounds, "LOWER A#", lPre == 10, true);
    drawBankHeader (lowerBBounds, "LOWER B",  lPre == 11, true);

    // Pedalboard label & Don-Key Plugins footer credit on bottom-left
    const auto pedLabelArea = juce::Rectangle<float> (12.0f, static_cast<float> (pedalKeyboard.getY()),
                                                      196.0f, static_cast<float> (pedalKeyboard.getHeight()));
    ui::HammondLookAndFeel::paintBrassPlate (g, pedLabelArea, 4.0f);
    g.setColour (ui::Palette::brassBright);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("25-NOTE PEDALBOARD (C2-C4)", pedLabelArea.withHeight (22.0f), juce::Justification::centred, false);
    g.setColour (ui::Palette::ivoryShadow);
    g.setFont (juce::FontOptions (8.5f, juce::Font::plain));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("\xC2\xA9 2026 Don-Key Plugins (GPLv3)")),
                pedLabelArea.withTop (pedLabelArea.getY() + 20.0f), juce::Justification::centred, false);
}

} // namespace vesper
