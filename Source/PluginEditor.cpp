#include "PluginEditor.h"

using namespace juce;

namespace dvui
{
Colour laneColour (int lane)
{
    static const uint32 c[] = { 0xffe8743b, 0xffd9a441, 0xff8fb3d9, 0xffa99be0, 0xff9a9890, 0xff5fc28a };
    return Colour (c[jlimit (0, 5, lane)]);
}

static Font uiFont (float size, bool bold = false)
{
    auto o = FontOptions (size);
    return Font (bold ? o.withStyle ("Bold") : o);
}

static Font monoFont (float size)
{
    return Font (FontOptions (Font::getDefaultMonospacedFontName(), size, Font::plain));
}

LookAndFeel::LookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, bg);
    setColour (TextButton::buttonColourId, raised);
    setColour (TextButton::buttonOnColourId, accent);
    setColour (TextButton::textColourOffId, text);
    setColour (TextButton::textColourOnId, Colour (0xff1a0f08));
    setColour (ComboBox::backgroundColourId, raised);
    setColour (ComboBox::outlineColourId, Colour (0xff3a3c42));
    setColour (ComboBox::textColourId, text);
    setColour (ComboBox::arrowColourId, textDim);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::textColourId, text);
    setColour (PopupMenu::highlightedBackgroundColourId, selected);
    setColour (PopupMenu::highlightedTextColourId, accent);
    setColour (ListBox::backgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxTextColourId, text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, raised);
    setColour (TextEditor::textColourId, text);
    setColour (TextEditor::highlightColourId, selected);
    setColour (ToggleButton::textColourId, textDim);
    setColour (ToggleButton::tickColourId, accent);
    setColour (ToggleButton::tickDisabledColourId, textFaint);
    setColour (ScrollBar::thumbColourId, Colour (0xff3a3c42));
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    g.setColour (on ? accent : (down ? selected : (over ? Colour (0xff2b2c32) : raised)));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (on ? accent : Colour (0xff3a3c42));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

Font LookAndFeel::getTextButtonFont (TextButton&, int h)
{
    return uiFont (jmin (13.0f, h * 0.5f));
}

void LookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                    Slider::SliderStyle, Slider&)
{
    auto track = Rectangle<float> ((float) x, y + h * 0.5f - 3.0f, (float) w, 6.0f);
    g.setColour (line);
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (accent);
    g.fillRoundedRectangle (track.withRight (pos), 3.0f);
    g.setColour (text);
    g.fillEllipse (pos - 6.0f, y + h * 0.5f - 6.0f, 12.0f, 12.0f);
}

//==============================================================================
void DragTile::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);

    if (solid)
    {
        g.setColour (accent);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (Colour (0xff1a0f08));
        g.setFont (uiFont (14.0f, true));
        g.drawText (title, getLocalBounds(), Justification::centred);
        return;
    }

    g.setColour (isSelected ? selected : panel);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (isSelected ? accent : line);
    g.drawRoundedRectangle (r, 10.0f, 1.0f);

    auto area = getLocalBounds().reduced (10, 8);
    auto top = area.removeFromTop (18);
    g.setColour (text);
    g.setFont (uiFont (13.0f, true));
    g.drawText (title, top, Justification::centredLeft);
    if (badge.isNotEmpty())
    {
        g.setColour (textDim);
        g.setFont (monoFont (11.0f));
        g.drawText (badge, top, Justification::centredRight);
    }

    if (subtitle.isNotEmpty())
    {
        g.setColour (textDim);
        g.setFont (uiFont (12.0f));
        g.drawFittedText (subtitle, area.removeFromTop (30), Justification::topLeft, 2);
    }

    if (! shape.empty())
    {
        auto bars = area.removeFromTop (jmin (24, area.getHeight() - (getHeight() > 70 ? 18 : 0))).toFloat();
        const float bw = bars.getWidth() / (float) shape.size();
        for (size_t i = 0; i < shape.size(); ++i)
        {
            const float hgt = jmax (2.0f, shape[i] * bars.getHeight());
            g.setColour (isSelected ? accent : Colour (0xff4a4c52));
            g.fillRoundedRectangle (bars.getX() + i * bw + 1.0f, bars.getBottom() - hgt, bw - 2.0f, hgt, 1.5f);
        }
    }

    if (getHeight() > 70)
    {
        g.setColour (accent);
        g.setFont (uiFont (12.0f));
        g.drawText (CharPointer_UTF8 ("\xe2\xa0\xbf  Drag MIDI"), area.removeFromBottom (16), Justification::centredLeft);
    }
}

void DragTile::mouseDown (const MouseEvent&) { dragStarted = false; }

void DragTile::mouseDrag (const MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() < 6 || ! makeFile)
        return;

    dragStarted = true;
    auto f = makeFile();
    if (f.existsAsFile())
        DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

void DragTile::mouseUp (const MouseEvent&)
{
    if (! dragStarted && onClick)
        onClick();
    dragStarted = false;
}

//==============================================================================
Rectangle<float> StepGrid::cellBounds (int lane, int step) const
{
    const float labelW = 52.0f, headerH = 16.0f, gap = 3.0f;
    const float cw = (getWidth() - labelW) / (float) dv::stepsPerBar;
    const float ch = (getHeight() - headerH) / (float) dv::numLanes;
    return { labelW + step * cw + gap * 0.5f, headerH + lane * ch + gap * 0.5f, cw - gap, ch - gap };
}

void StepGrid::paint (Graphics& g)
{
    const auto groove = proc.currentGroove();
    const int level = (int) proc.params.getRawParameterValue ("level")->load();
    const double beat = proc.loopBeat.load();
    const int playStep = (beat >= 0.0 && proc.playingSection == dv::Section::Groove) ? ((int) (beat * 4.0)) % dv::stepsPerBar : -1;

    g.setFont (monoFont (10.0f));
    for (int s = 0; s < dv::stepsPerBar; s += 4)
    {
        g.setColour (textFaint);
        auto c = cellBounds (0, s);
        g.drawText (String (s / 4 + 1), (int) c.getX(), 0, 20, 14, Justification::centredLeft);
    }

    for (int lane = 0; lane < dv::numLanes; ++lane)
    {
        auto first = cellBounds (lane, 0);
        g.setColour (textDim);
        g.setFont (uiFont (12.0f));
        g.drawText (dv::laneName (lane), 0, (int) first.getY(), 50, (int) first.getHeight(), Justification::centredLeft);

        const auto& row = groove.lanes[(size_t) lane];
        for (int step = 0; step < dv::stepsPerBar; ++step)
        {
            const char raw = step < row.length() ? (char) row[step] : '.';
            const char ch = dv::applyLevel (level, lane, raw, step);
            auto c = cellBounds (lane, step);

            Colour fill = (step % 4 == 0) ? Colour (0xff26282d) : Colour (0xff202226);
            if (ch == 'X')      fill = laneColour (lane);
            else if (ch == 'x') fill = laneColour (lane).withAlpha (0.5f);
            else if (raw != '.') fill = fill.brighter (0.08f); // hidden by the current intensity

            g.setColour (fill);
            g.fillRoundedRectangle (c, 3.0f);

            if (step == playStep)
            {
                g.setColour (text);
                g.drawRoundedRectangle (c, 3.0f, 1.5f);
            }
        }
    }
}

void StepGrid::mouseDown (const MouseEvent& e)
{
    for (int lane = 0; lane < dv::numLanes; ++lane)
        for (int step = 0; step < dv::stepsPerBar; ++step)
            if (cellBounds (lane, step).expanded (1.5f).contains (e.position))
            {
                proc.toggleStep (lane, step);
                return;
            }
}

//==============================================================================
PluginWindow::PluginWindow (AudioPluginInstance& inst, std::function<void()> onClose)
    : DocumentWindow (inst.getName(), bg, DocumentWindow::closeButton), closed (std::move (onClose))
{
    setUsingNativeTitleBar (true);
    AudioProcessorEditor* ed = inst.hasEditor() ? inst.createEditorIfNeeded() : nullptr;
    if (ed == nullptr)
        ed = new GenericAudioProcessorEditor (inst);
    setContentOwned (ed, true);
    setResizable (ed->isResizable(), false);
    centreWithSize (getWidth(), getHeight());
    setVisible (true);
    toFront (true);
}

ScanWindow::ScanWindow (DrumVaultProcessor& p, std::function<void()> onClose)
    : DocumentWindow ("Drum Vault - find your drum plugins", bg, DocumentWindow::closeButton), proc (p), closed (std::move (onClose))
{
    setUsingNativeTitleBar (true);
    auto* list = new PluginListComponent (p.formatManager, p.knownPlugins,
                                          p.getSettingsFolder().getChildFile ("ScanCrashCheck.txt"), nullptr, true);
    list->setSize (760, 520);
    setContentOwned (list, true);
    setResizable (true, false);
    centreWithSize (760, 520);
    setVisible (true);
    toFront (true);
}

void ScanWindow::closeButtonPressed()
{
    proc.saveKnownPlugins();
    if (closed) closed();
}
} // namespace dvui

//==============================================================================
DrumVaultEditor::KitPanel::KitPanel()
{
    addAndMakeVisible (loadButton);
    addAndMakeVisible (openButton);
}

void DrumVaultEditor::KitPanel::paint (Graphics& g)
{
    using namespace dvui;
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (isSelected ? selected : Colour (0xff1e1f23));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (isSelected ? accent : line);
    g.drawRoundedRectangle (r, 10.0f, 1.0f);

    auto a = getLocalBounds().reduced (12, 10);
    auto top = a.removeFromTop (14);
    g.setFont (monoFont (11.0f));
    g.setColour (textDim);
    g.drawText (title, top, Justification::centredLeft);
    if (isSelected)
    {
        g.setColour (accent);
        g.setFont (uiFont (11.0f));
        g.drawText (CharPointer_UTF8 ("\xe2\x97\x8f Playing"), top, Justification::centredRight);
    }

    g.setColour (text);
    g.setFont (uiFont (14.0f, true));
    g.drawText (name, a.removeFromTop (26).withTrimmedRight (126), Justification::centredLeft, true);
    a.removeFromTop (4);

    g.setColour (status.startsWith ("Couldn't") ? Colour (0xffe06c6c) : textDim);
    g.setFont (uiFont (11.5f));
    g.drawText (status, a.removeFromTop (18), Justification::centredLeft, true);
}

void DrumVaultEditor::KitPanel::resized()
{
    auto a = getLocalBounds().reduced (12, 10).withTrimmedTop (15).removeFromTop (26);
    openButton.setBounds (a.removeFromRight (56));
    a.removeFromRight (6);
    loadButton.setBounds (a.removeFromRight (56));
}

DrumVaultEditor::LaneRow::LaneRow() { addAndMakeVisible (learnButton); }

void DrumVaultEditor::LaneRow::paint (Graphics& g)
{
    using namespace dvui;
    g.setColour (learning ? selected : Colour (0xff1e1f23));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);

    auto a = getLocalBounds().reduced (10, 0);
    g.setColour (laneColour (lane));
    g.fillEllipse ((float) a.getX(), getHeight() * 0.5f - 4.0f, 8.0f, 8.0f);
    a.removeFromLeft (16);

    g.setColour (text);
    g.setFont (uiFont (13.0f));
    g.drawText (dv::laneName (lane), a.removeFromLeft (48), Justification::centredLeft);

    a.removeFromRight (66);
    g.setColour (learning ? accent : textDim);
    g.setFont (learning ? uiFont (12.0f) : monoFont (12.0f));
    g.drawText (learning ? String ("Hit a drum...") : noteText, a, Justification::centredLeft, true);
}

void DrumVaultEditor::LaneRow::resized()
{
    learnButton.setBounds (getWidth() - 62, 4, 56, getHeight() - 8);
}

//==============================================================================
DrumVaultEditor::DrumVaultEditor (DrumVaultProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);

    auditionButton.setClickingTogglesState (true);
    auditionButton.onClick = [this] { proc.auditioning = auditionButton.getToggleState(); };
    addAndMakeVisible (auditionButton);

    for (int i = 0; i < DrumVaultProcessor::numSlots; ++i)
    {
        auto& k = kitPanels[(size_t) i];
        k.slot = i;
        k.title = i == 0 ? "KIT A" : "KIT B";
        k.onSelect = [this, i] { proc.selectKit (i); };
        k.loadButton.onClick = [this, i] { showLoadMenu (i); };
        k.openButton.onClick = [this, i] { openPluginWindow (i); };
        addAndMakeVisible (k);
    }

    layerToggle.onClick = [this] { proc.layerKits = layerToggle.getToggleState(); };
    addAndMakeVisible (layerToggle);

    for (int l = 0; l < dv::numLanes; ++l)
    {
        auto& row = laneRows[(size_t) l];
        row.lane = l;
        row.onPreview = [this, l] { proc.previewLane (proc.selectedKit, l); };
        row.learnButton.onClick = [this, l]
        {
            proc.learnLane = (proc.learnLane.load() == l) ? -1 : l;
            refreshAll();
        };
        addAndMakeVisible (row);
    }

    grooveList.setModel (this);
    grooveList.setRowHeight (34);
    grooveList.setColour (ListBox::outlineColourId, Colours::transparentBlack);
    addAndMakeVisible (grooveList);

    variationButton.onClick = [this] { proc.newVariation(); };
    resetButton.onClick = [this] { proc.resetGroove(); };
    addAndMakeVisible (variationButton);
    addAndMakeVisible (resetButton);

    for (int i = 0; i < dv::numLevels; ++i)
    {
        auto& t = levelTiles[(size_t) i];
        t.title = dv::levelName (i);
        for (int b = 0; b < 5; ++b)
            t.shape.push_back (b <= i ? 0.35f + b * 0.16f : 0.08f);
        t.onClick = [this, i]
        {
            if (auto* prm = proc.params.getParameter ("level"))
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
        };
        t.makeFile = [this, i] { return proc.writeMidiFile (dv::Section::Groove, i); };
        addAndMakeVisible (t);
    }

    addAndMakeVisible (grid);

    for (auto* s : { &humaniseSlider, &swingSlider })
    {
        s->setSliderStyle (Slider::LinearHorizontal);
        s->setTextBoxStyle (Slider::TextBoxRight, false, 44, 20);
        s->textFromValueFunction = [] (double v) { return String (roundToInt (v * 100.0)) + "%"; };
        addAndMakeVisible (*s);
    }
    humaniseAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.params, "humanise", humaniseSlider);
    swingAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.params, "swing", swingSlider);
    for (auto* s : { &humaniseSlider, &swingSlider })
    {
        s->textFromValueFunction = [] (double v) { return String (roundToInt (v * 100.0)) + "%"; };
        s->valueFromTextFunction = [] (const String& t) { return t.retainCharacters ("0123456789.").getDoubleValue() / 100.0; };
        s->updateText();
    }

    fillBox.addItemList ({ "Off", "1 bar", "2 bars", "4 bars", "8 bars" }, 1);
    addAndMakeVisible (fillBox);
    fillAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.params, "fillEvery", fillBox);

    const dv::Section sections[] = { dv::Section::Explore, dv::Section::IntoCombat, dv::Section::CombatLoop, dv::Section::OutOfCombat };
    const char* descs[] = { "Sparse low hits, room to breathe", "Rising roll, lands on the downbeat",
                            "Full groove, seamless loop", "Final hit, decays to silence" };
    const std::vector<std::vector<float>> shapes = {
        { .2f, 0, 0, .1f, 0, 0, .2f, 0, 0, .1f, 0, 0, .2f, 0, .1f, 0 },
        { .1f, .1f, .2f, .2f, .2f, .3f, .3f, .3f, .4f, .4f, .5f, .5f, .6f, .7f, .8f, 1 },
        { .8f, .4f, .6f, .4f, .8f, .4f, .6f, .5f, .8f, .4f, .6f, .4f, .8f, .5f, .7f, .6f },
        { 1, .2f, .1f, .6f, .1f, .1f, .4f, .1f, .1f, .2f, .1f, 0, .1f, 0, 0, 0 } };

    for (int i = 0; i < 4; ++i)
    {
        auto& t = sectionTiles[(size_t) i];
        const auto sec = sections[i];
        t.title = dv::sectionName (sec);
        t.subtitle = descs[i];
        t.shape = shapes[(size_t) i];
        t.onClick = [this, sec]
        {
            if (proc.playingSection == sec)
                proc.setPlayingSection (dv::Section::Groove);
            else
            {
                proc.setPlayingSection (sec);
                if (! proc.hostPlaying.load())
                {
                    proc.auditioning = true;
                    auditionButton.setToggleState (true, dontSendNotification);
                }
            }
        };
        t.makeFile = [this, sec] { return proc.writeMidiFile (sec); };
        addAndMakeVisible (t);
    }

    const char* lengths[] = { "1", "2", "4", "8 bars" };
    for (int i = 0; i < 4; ++i)
    {
        auto& b = lengthButtons[(size_t) i];
        b.setButtonText (lengths[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (1001);
        b.onClick = [this, i]
        {
            if (lengthButtons[(size_t) i].getToggleState())
                if (auto* prm = proc.params.getParameter ("length"))
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
        };
        addAndMakeVisible (b);
    }

    dragGrooveTile.solid = true;
    dragGrooveTile.title = "Drag groove to Logic";
    dragGrooveTile.makeFile = [this] { return proc.writeMidiFile (dv::Section::Groove); };
    addAndMakeVisible (dragGrooveTile);

    proc.onSlotAboutToChange = [this] (int slot) { closePluginWindow (slot); };
    proc.addChangeListener (this);

    setSize (1280, 820);
    refreshAll();
    startTimerHz (30);
}

DrumVaultEditor::~DrumVaultEditor()
{
    stopTimer();
    proc.removeChangeListener (this);
    proc.onSlotAboutToChange = nullptr;
    for (int i = 0; i < DrumVaultProcessor::numSlots; ++i)
        closePluginWindow (i);
    scanWindow.reset();
    setLookAndFeel (nullptr);
}

//==============================================================================
void DrumVaultEditor::paint (Graphics& g)
{
    using namespace dvui;
    g.fillAll (bg);

    // Top bar
    g.setColour (panel);
    g.fillRect (0, 0, getWidth(), 56);
    g.setColour (line);
    g.drawHorizontalLine (56, 0.0f, (float) getWidth());

    g.setColour (accent);
    g.drawEllipse (22.0f, 18.0f, 20.0f, 20.0f, 2.0f);
    g.drawHorizontalLine (25, 24.0f, 40.0f);
    g.drawHorizontalLine (31, 24.0f, 40.0f);
    g.setColour (text);
    g.setFont (uiFont (20.0f, true));
    g.drawText ("DRUM VAULT", 52, 0, 200, 56, Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawText ("Combat percussion", 196, 0, 160, 56, Justification::centredLeft);

    const bool playing = proc.hostPlaying.load();
    g.setColour (playing || proc.auditioning.load() ? good : textFaint);
    g.fillEllipse (getWidth() - 430.0f, 24.0f, 8.0f, 8.0f);
    g.setColour (text);
    g.setFont (monoFont (13.0f));
    g.drawText (String (proc.hostBpm.load(), 2) + " BPM", getWidth() - 416, 0, 110, 56, Justification::centredLeft);
    g.setColour (textDim);
    g.drawText (playing ? "following Logic" : "synced to Logic tempo", getWidth() - 310, 0, 170, 56, Justification::centredLeft);

    // Left column
    g.setColour (panelDark);
    g.fillRect (0, 57, 270, getHeight() - 57 - 52);
    g.setColour (line);
    g.drawVerticalLine (270, 57.0f, (float) getHeight() - 52);

    g.setColour (Colour (0xff8a8880));
    g.setFont (uiFont (11.0f));
    g.drawText ("KITS", 16, 66, 200, 16, Justification::centredLeft);
    g.drawText ("LANES", 16, 300, 200, 16, Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawFittedText ("Each lane plays one drum from the selected kit. Press Learn on a lane, then hit the drum on your keyboard. Click a lane to hear it.",
                      16, 318, 238, 52, Justification::topLeft, 3);

    // Grooves header
    g.setColour (Colour (0xff8a8880));
    g.setFont (uiFont (11.0f));
    g.drawText ("GROOVES  " + String ((int) dv::grooveLibrary().size()), 290, 66, 200, 16, Justification::centredLeft);

    auto panelArea = Rectangle<int> (534, 72, getWidth() - 534 - 20, 400).toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (panelArea, 12.0f);
    g.setColour (line);
    g.drawRoundedRectangle (panelArea, 12.0f, 1.0f);

    g.setColour (text);
    g.setFont (uiFont (18.0f, true));
    g.drawText (proc.currentGroove().name, 550, 82, 360, 26, Justification::centredLeft, true);
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawText (proc.getSlotInstance (proc.selectedKit) != nullptr ? "on " + proc.getSlotName (proc.selectedKit)
                                                                   : String ("No kit loaded in ") + (proc.selectedKit == 0 ? "Kit A" : "Kit B"), 550, 106, 360, 16, Justification::centredLeft, true);

    g.drawText ("Intensity  -  click to choose, drag any level into Logic as MIDI", 550, 128, 500, 16, Justification::centredLeft);
    g.drawText ("Humanise", 550, 428, 80, 20, Justification::centredLeft);
    g.drawText ("Swing", 800, 428, 60, 20, Justification::centredLeft);
    g.drawText ("Fill every", 1030, 428, 70, 20, Justification::centredLeft);

    // Combat flow
    g.setColour (Colour (0xff8a8880));
    g.setFont (uiFont (11.0f));
    g.drawText ("COMBAT FLOW", 290, 604, 120, 16, Justification::centredLeft);
    g.setColour (textFaint);
    g.setFont (uiFont (12.0f));
    g.drawText ("Click to hear it, drag into Logic as MIDI", 390, 604, 400, 16, Justification::centredLeft);

    // Footer
    g.setColour (panel);
    g.fillRect (0, getHeight() - 52, getWidth(), 52);
    g.setColour (line);
    g.drawHorizontalLine (getHeight() - 52, 0.0f, (float) getWidth());
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawText ("Length", 20, getHeight() - 52, 60, 52, Justification::centredLeft);
}

void DrumVaultEditor::resized()
{
    auditionButton.setBounds (getWidth() - 130, 11, 110, 34);

    for (int i = 0; i < DrumVaultProcessor::numSlots; ++i)
        kitPanels[(size_t) i].setBounds (16, 88 + i * 92, 238, 82);
    layerToggle.setBounds (14, 270, 238, 24);

    for (int l = 0; l < dv::numLanes; ++l)
        laneRows[(size_t) l].setBounds (16, 376 + l * 36, 238, 30);

    grooveList.setBounds (290, 88, 230, 500);

    variationButton.setBounds (getWidth() - 20 - 16 - 70 - 8 - 110, 84, 110, 30);
    resetButton.setBounds (getWidth() - 20 - 16 - 70, 84, 70, 30);

    const int ladderX = 550, ladderW = getWidth() - 20 - 16 - ladderX;
    for (int i = 0; i < dv::numLevels; ++i)
    {
        const int w = (ladderW - 4 * 8) / dv::numLevels;
        levelTiles[(size_t) i].setBounds (ladderX + i * (w + 8), 148, w, 50);
    }

    grid.setBounds (550, 212, ladderW, 200);

    humaniseSlider.setBounds (620, 428, 160, 20);
    swingSlider.setBounds (850, 428, 160, 20);
    fillBox.setBounds (1100, 425, getWidth() - 20 - 16 - 1100, 26);

    const int flowX = 290, flowW = getWidth() - 20 - flowX;
    for (int i = 0; i < 4; ++i)
    {
        const int w = (flowW - 3 * 12) / 4;
        sectionTiles[(size_t) i].setBounds (flowX + i * (w + 12), 626, w, 124);
    }

    for (int i = 0; i < 4; ++i)
        lengthButtons[(size_t) i].setBounds (76 + i * 52, getHeight() - 40, i == 3 ? 64 : 44, 28);

    dragGrooveTile.setBounds (getWidth() - 20 - 240, getHeight() - 45, 240, 38);
}

//==============================================================================
void DrumVaultEditor::refreshAll()
{
    for (int i = 0; i < DrumVaultProcessor::numSlots; ++i)
    {
        auto& k = kitPanels[(size_t) i];
        k.isSelected = proc.selectedKit == i;
        k.name = proc.getSlotName (i);
        auto status = proc.getSlotStatus (i);
        if (status.isEmpty())
            status = proc.getSlotInstance (i) != nullptr ? proc.getSlotInstance (i)->getPluginDescription().manufacturerName
                                                          : String ("No drum plugin yet");
        k.status = status;
        k.openButton.setEnabled (proc.getSlotInstance (i) != nullptr);
        k.repaint();
    }

    layerToggle.setToggleState (proc.layerKits, dontSendNotification);

    const int learning = proc.learnLane.load();
    for (int l = 0; l < dv::numLanes; ++l)
    {
        auto& row = laneRows[(size_t) l];
        const int note = proc.getLaneNote (proc.selectedKit, l);
        row.noteText = MidiMessage::getMidiNoteName (note, true, true, 3) + "  (" + String (note) + ")";
        row.learning = learning == l;
        row.learnButton.setButtonText (row.learning ? "Cancel" : "Learn");
        row.repaint();
    }

    grooveList.updateContent();
    grooveList.selectRow (proc.grooveIndex, true, true);
    grooveList.repaint();

    const int level = (int) proc.params.getRawParameterValue ("level")->load();
    for (int i = 0; i < dv::numLevels; ++i)
    {
        levelTiles[(size_t) i].isSelected = i == level;
        levelTiles[(size_t) i].repaint();
    }

    const dv::Section sections[] = { dv::Section::Explore, dv::Section::IntoCombat, dv::Section::CombatLoop, dv::Section::OutOfCombat };
    for (int i = 0; i < 4; ++i)
    {
        auto& t = sectionTiles[(size_t) i];
        t.isSelected = proc.playingSection == sections[i];
        const int bars = dv::sectionBars (sections[i], proc.getLoopBars());
        t.badge = String (bars) + (bars == 1 ? " bar" : " bars");
        t.repaint();
    }

    const int lengthIndex = (int) proc.params.getRawParameterValue ("length")->load();
    lengthButtons[(size_t) jlimit (0, 3, lengthIndex)].setToggleState (true, dontSendNotification);

    auditionButton.setToggleState (proc.auditioning.load(), dontSendNotification);
    auditionButton.setButtonText (proc.auditioning.load() ? CharPointer_UTF8 ("\xe2\x96\xa0  Stop") : CharPointer_UTF8 ("\xe2\x96\xb6  Audition"));

    grid.repaint();
    repaint();
}

void DrumVaultEditor::changeListenerCallback (ChangeBroadcaster*)
{
    refreshAll();
}

void DrumVaultEditor::timerCallback()
{
    if (proc.learnedSomething.exchange (false))
        refreshAll();

    const bool audition = proc.auditioning.load();
    if (audition != auditionButton.getToggleState())
        refreshAll();

    const double b = proc.loopBeat.load();
    if (std::abs (b - lastBeatShown) > 0.05)
    {
        lastBeatShown = b;
        grid.repaint();
        repaint (getWidth() - 440, 0, 320, 56);
    }
}

//==============================================================================
int DrumVaultEditor::getNumRows() { return (int) dv::grooveLibrary().size(); }

void DrumVaultEditor::paintListBoxItem (int row, Graphics& g, int w, int h, bool isSel)
{
    using namespace dvui;
    const auto& lib = dv::grooveLibrary();
    if (! isPositiveAndBelow (row, (int) lib.size()))
        return;

    auto r = Rectangle<float> (0.0f, 2.0f, (float) w - 6.0f, (float) h - 4.0f);
    g.setColour (isSel ? selected : panel);
    g.fillRoundedRectangle (r, 8.0f);
    if (isSel)
    {
        g.setColour (accent);
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
    }

    g.setColour (text);
    g.setFont (uiFont (13.0f));
    g.drawText (lib[(size_t) row].name, 12, 0, w - 80, h, Justification::centredLeft, true);
    g.setColour (Colour (0xff8a8880));
    g.setFont (uiFont (11.0f));
    g.drawText (lib[(size_t) row].tag, w - 74, 0, 62, h, Justification::centredRight);
}

void DrumVaultEditor::selectedRowsChanged (int lastRowSelected)
{
    if (lastRowSelected >= 0 && lastRowSelected != proc.grooveIndex)
        proc.setGrooveIndex (lastRowSelected);
}

//==============================================================================
void DrumVaultEditor::showLoadMenu (int slot)
{
    auto instruments = proc.getInstrumentPlugins();
    PopupMenu m;

    if (instruments.isEmpty())
        m.addItem (-1, "No drum plugins found yet - scan first", false);
    else
        KnownPluginList::addToMenu (m, instruments, KnownPluginList::sortByManufacturer,
                                    proc.getSlotInstance (slot) ? proc.getSlotInstance (slot)->getPluginDescription().createIdentifierString() : String());

    m.addSeparator();
    m.addItem (900001, "Scan for plugins...");
    if (proc.getSlotInstance (slot) != nullptr)
        m.addItem (900002, "Remove from this slot");

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&kitPanels[(size_t) slot].loadButton),
        [this, slot, instruments] (int result)
        {
            if (result == 900001) { openScanWindow(); return; }
            if (result == 900002) { proc.clearSlot (slot); return; }

            const int index = KnownPluginList::getIndexChosenByMenu (instruments, result);
            if (isPositiveAndBelow (index, instruments.size()))
            {
                proc.selectKit (slot);
                proc.loadPluginIntoSlot (slot, instruments[index]);
            }
        });
}

void DrumVaultEditor::openPluginWindow (int slot)
{
    auto* inst = proc.getSlotInstance (slot);
    if (inst == nullptr)
        return;

    if (pluginWindows[(size_t) slot] != nullptr)
    {
        pluginWindows[(size_t) slot]->toFront (true);
        return;
    }

    pluginWindows[(size_t) slot] = std::make_unique<dvui::PluginWindow> (*inst, [this, slot]
    {
        MessageManager::callAsync ([sp = Component::SafePointer<DrumVaultEditor> (this), slot]
        {
            if (sp != nullptr)
                sp->closePluginWindow (slot);
        });
    });
}

void DrumVaultEditor::closePluginWindow (int slot)
{
    pluginWindows[(size_t) slot].reset();
}

void DrumVaultEditor::openScanWindow()
{
    if (scanWindow != nullptr)
    {
        scanWindow->toFront (true);
        return;
    }

    scanWindow = std::make_unique<dvui::ScanWindow> (proc, [this]
    {
        MessageManager::callAsync ([sp = Component::SafePointer<DrumVaultEditor> (this)]
        {
            if (sp != nullptr)
                sp->scanWindow.reset();
        });
    });
}
