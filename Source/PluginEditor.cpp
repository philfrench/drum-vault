#include "PluginEditor.h"

using namespace juce;

namespace dvui
{
Colour laneColour (int lane)
{
    static const uint32 c[] = { 0xffff4fd8, 0xffb06bff, 0xff3ee8ff, 0xff4f8bff, 0xff9aa3d6, 0xff5bffb0 };
    return Colour (c[jlimit (0, 5, lane)]);
}

void neonOutline (Graphics& g, Rectangle<float> r, float radius, Colour c, float strength)
{
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (c.withAlpha (0.07f * (float) i * strength));
        g.drawRoundedRectangle (r.reduced (3.0f - (float) i), radius, 2.5f);
    }
    g.setColour (c.withAlpha (jmin (1.0f, 0.9f * strength)));
    g.drawRoundedRectangle (r.reduced (3.0f), radius, 1.2f);
}

ColourGradient neonGradient (Rectangle<float> r)
{
    return ColourGradient (accent, r.getX(), r.getY(), accent2, r.getRight(), r.getBottom(), false);
}

static void glowText (Graphics& g, const String& t, Rectangle<int> r, Justification j, Colour c)
{
    g.setColour (c.withAlpha (0.18f));
    for (auto d : { Point<int> (-1, 0), Point<int> (1, 0), Point<int> (0, -1), Point<int> (0, 1) })
        g.drawText (t, r + d, j, false);
    g.setColour (c);
    g.drawText (t, r, j, false);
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
    setColour (TextButton::textColourOnId, accent);
    setColour (ComboBox::backgroundColourId, raised);
    setColour (ComboBox::outlineColourId, line);
    setColour (ComboBox::textColourId, text);
    setColour (ComboBox::arrowColourId, textDim);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::textColourId, text);
    setColour (PopupMenu::highlightedBackgroundColourId, selected);
    setColour (PopupMenu::highlightedTextColourId, accent);
    setColour (PopupMenu::headerTextColourId, accent2);
    setColour (AlertWindow::backgroundColourId, panel);
    setColour (AlertWindow::textColourId, text);
    setColour (AlertWindow::outlineColourId, accent);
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
    setColour (ScrollBar::thumbColourId, line);
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    g.setColour (on ? accent.withAlpha (0.12f) : (down ? selected : (over ? Colour (0xff23234a) : raised)));
    g.fillRoundedRectangle (r.reduced (2.0f), 6.0f);
    if (on || over)
        neonOutline (g, r.expanded (1.0f), 6.0f, on ? accent : accent.withAlpha (0.5f), on ? 1.0f : 0.5f);
    else
    {
        g.setColour (line);
        g.drawRoundedRectangle (r.reduced (2.0f), 6.0f, 1.0f);
    }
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
    g.setGradientFill (neonGradient (track));
    g.fillRoundedRectangle (track.withRight (pos), 3.0f);
    g.setColour (accent.withAlpha (0.25f));
    g.fillEllipse (pos - 9.0f, y + h * 0.5f - 9.0f, 18.0f, 18.0f);
    g.setColour (text);
    g.fillEllipse (pos - 6.0f, y + h * 0.5f - 6.0f, 12.0f, 12.0f);
}

//==============================================================================
DragTile::DragTile()
{
    for (auto* b : { &lessButton, &moreButton })
        addChildComponent (*b);
    lessButton.onClick = [this] { if (onLengthChange) onLengthChange (-1); };
    moreButton.onClick = [this] { if (onLengthChange) onLengthChange (+1); };
    lessButton.setTooltip ("Shorter");
    moreButton.setTooltip ("Longer");
}

void DragTile::resized()
{
    const bool show = onLengthChange != nullptr;
    lessButton.setVisible (show);
    moreButton.setVisible (show);
    moreButton.setBounds (getWidth() - 12 - 24, 7, 24, 22);
    lessButton.setBounds (getWidth() - 12 - 24 - 4 - 24, 7, 24, 22);
}

void DragTile::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);

    if (solid)
    {
        g.setGradientFill (neonGradient (r));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (Colour (0xff0a0a18));
        g.setFont (uiFont (14.0f, true));
        g.drawText (title, getLocalBounds(), Justification::centred);
        return;
    }

    g.setColour (isSelected ? selected : panel);
    g.fillRoundedRectangle (r.reduced (2.0f), 10.0f);
    if (isSelected)
        neonOutline (g, r.expanded (0.5f), 10.0f, accent);
    else
    {
        g.setColour (line);
        g.drawRoundedRectangle (r.reduced (2.0f), 10.0f, 1.0f);
    }

    auto area = getLocalBounds().reduced (12, 9);
    auto top = area.removeFromTop (onLengthChange ? 22 : 18);
    g.setColour (text);
    g.setFont (uiFont (13.0f, true));
    g.drawText (title, top, Justification::centredLeft);
    if (badge.isNotEmpty())
    {
        g.setColour (onLengthChange ? accent : textDim);
        g.setFont (monoFont (11.5f));
        g.drawText (badge, top.withTrimmedRight (onLengthChange ? 58 : 0), Justification::centredRight);
    }
    if (onLengthChange)
        area.removeFromTop (4);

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
            g.setColour (isSelected ? accent.interpolatedWith (accent2, (float) i / (float) jmax<size_t> (1, shape.size() - 1))
                                    : Colour (0xff34345f));
            g.fillRoundedRectangle (bars.getX() + i * bw + 1.0f, bars.getBottom() - hgt, bw - 2.0f, hgt, 1.5f);
        }
    }

    if (getHeight() > 70)
    {
        g.setColour (accent2);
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
    const float labelW = 68.0f, headerH = 16.0f, gap = 3.0f;
    const float cw = (getWidth() - labelW) / (float) dv::stepsPerBar;
    const float ch = (getHeight() - headerH) / (float) dv::numLanes;
    return { labelW + step * cw + gap * 0.5f, headerH + lane * ch + gap * 0.5f, cw - gap, ch - gap };
}

void StepGrid::paint (Graphics& g)
{
    const auto groove = proc.currentGroove();
    const int bars = groove.bars();
    page = jlimit (0, bars - 1, page);
    const int base = page * dv::stepsPerBar;
    const int level = (int) proc.params.getRawParameterValue ("level")->load();
    const double beat = proc.loopBeat.load();

    int playStep = -1;
    if (beat >= 0.0 && proc.playingSection == dv::Section::Groove)
    {
        const int absStep = (int) (beat * 4.0);
        if ((absStep / dv::stepsPerBar) % bars == page)
            playStep = absStep % dv::stepsPerBar;
    }

    g.setFont (monoFont (10.0f));
    for (int s = 0; s < dv::stepsPerBar; s += 4)
    {
        g.setColour (textFaint);
        auto c = cellBounds (0, s);
        g.drawText (bars > 1 ? String (page + 1) + "." + String (s / 4 + 1) : String (s / 4 + 1),
                    (int) c.getX(), 0, 30, 14, Justification::centredLeft);
    }

    for (int lane = 0; lane < dv::numLanes; ++lane)
    {
        auto first = cellBounds (lane, 0);
        g.setColour (textDim);
        g.setFont (uiFont (12.0f));
        g.drawFittedText (dv::laneName (groove.style, lane), 0, (int) first.getY(), 64, (int) first.getHeight(), Justification::centredLeft, 1, 0.8f);

        for (int step = 0; step < dv::stepsPerBar; ++step)
        {
            const char raw = groove.at (lane, base + step);
            const char ch = dv::applyLevel (groove.style, level, lane, raw, step);
            auto c = cellBounds (lane, step);

            Colour fill = (step % 4 == 0) ? Colour (0xff1d1d3d) : Colour (0xff16162f);
            if (ch == 'X')      fill = laneColour (lane);
            else if (ch == 'x') fill = laneColour (lane).withAlpha (0.5f);
            else if (raw != '.') fill = fill.brighter (0.08f); // hidden by the current intensity

            if (ch == 'X')
            {
                g.setColour (fill.withAlpha (0.22f));
                g.fillRoundedRectangle (c.expanded (1.5f), 4.0f);
            }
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
                proc.toggleStep (lane, page * dv::stepsPerBar + step);
                return;
            }
}

//==============================================================================
PluginWindow::PluginWindow (AudioPluginInstance& inst, std::function<void()> onClose)
    : DocumentWindow (inst.getName(), bg, DocumentWindow::closeButton), closed (std::move (onClose))
{
    setUsingNativeTitleBar (true);
    dvLog ("Opening window for " + inst.getName());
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
    for (auto* b : { &loadButton, &openButton, &saveButton, &typeButton })
        addAndMakeVisible (*b);
    loadButton.setTooltip ("Pick a drum plugin or one of your saved kits");
    openButton.setTooltip ("Open the plugin's own window, e.g. to choose a kit inside Kontakt");
    saveButton.setTooltip ("Save this plugin, its kit and your lanes so you can recall them in one click");
    typeButton.setTooltip ("Orchestral or drum kit: changes what the lanes mean and which grooves you see");
}

void DrumVaultEditor::KitPanel::paint (Graphics& g)
{
    using namespace dvui;
    auto r = getLocalBounds().toFloat();
    g.setColour (isSelected ? selected : panel);
    g.fillRoundedRectangle (r.reduced (2.0f), 10.0f);
    if (isSelected)
        neonOutline (g, r.expanded (0.5f), 10.0f, accent);
    else
    {
        g.setColour (line);
        g.drawRoundedRectangle (r.reduced (2.0f), 10.0f, 1.0f);
    }

    auto a = getLocalBounds().reduced (12, 10);
    auto top = a.removeFromTop (20);
    g.setFont (monoFont (11.0f));
    g.setColour (textDim);
    g.drawText (title, top, Justification::centredLeft);
    if (isSelected)
    {
        g.setColour (accent2);
        g.setFont (uiFont (11.0f));
        g.drawText (CharPointer_UTF8 ("\xe2\x97\x8f Selected"), top.withTrimmedLeft (44), Justification::centredLeft);
    }

    g.setColour (text);
    g.setFont (uiFont (14.0f, true));
    g.drawText (name, a.removeFromTop (22), Justification::centredLeft, true);

    g.setColour (status.startsWith ("Couldn't") ? Colour (0xffe06c6c) : textDim);
    g.setFont (uiFont (11.5f));
    g.drawText (status, a.removeFromTop (16), Justification::centredLeft, true);
}

void DrumVaultEditor::KitPanel::resized()
{
    auto a = getLocalBounds().reduced (12, 10);
    typeButton.setBounds (a.removeFromTop (20).removeFromRight (100));
    auto row = a.removeFromBottom (26);
    const int w = (row.getWidth() - 12) / 3;
    loadButton.setBounds (row.removeFromLeft (w));
    row.removeFromLeft (6);
    openButton.setBounds (row.removeFromLeft (w));
    row.removeFromLeft (6);
    saveButton.setBounds (row);
}

DrumVaultEditor::LaneRow::LaneRow() { addAndMakeVisible (learnButton); }

void DrumVaultEditor::LaneRow::paint (Graphics& g)
{
    using namespace dvui;
    g.setColour (learning ? selected : panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    if (learning)
        neonOutline (g, getLocalBounds().toFloat().expanded (2.0f), 6.0f, accent2);

    auto a = getLocalBounds().reduced (10, 0);
    g.setColour (laneColour (lane).withAlpha (0.3f));
    g.fillEllipse ((float) a.getX() - 2.0f, getHeight() * 0.5f - 6.0f, 12.0f, 12.0f);
    g.setColour (laneColour (lane));
    g.fillEllipse ((float) a.getX(), getHeight() * 0.5f - 4.0f, 8.0f, 8.0f);
    a.removeFromLeft (16);

    g.setColour (text);
    g.setFont (uiFont (13.0f));
    g.drawFittedText (laneText, a.removeFromLeft (74), Justification::centredLeft, 1, 0.85f);

    a.removeFromRight (66);
    g.setColour (learning ? accent2 : textDim);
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
    auditionButton.onClick = [this]
    {
        proc.auditioning = auditionButton.getToggleState();
        grid.followPlayhead = true;
        refreshAll();
    };
    addAndMakeVisible (auditionButton);

    updateButton.onClick = [this]
    {
        const auto st = updater->getState();
        if (st == Updater::State::available || st == Updater::State::failed)
            updater->install();
    };
    addChildComponent (updateButton);
    updater->addChangeListener (this);
    updater->check();

    for (int i = 0; i < DrumVaultProcessor::numSlots; ++i)
    {
        auto& k = kitPanels[(size_t) i];
        k.slot = i;
        k.title = i == 0 ? "KIT A" : "KIT B";
        k.onSelect = [this, i] { proc.selectKit (i); };
        k.loadButton.onClick = [this, i] { showLoadMenu (i); };
        k.openButton.onClick = [this, i] { openPluginWindow (i); };
        k.saveButton.onClick = [this, i] { askToSaveKit (i); };
        k.typeButton.onClick = [this, i] { showTypeMenu (i); };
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

    for (int i = 0; i < 4; ++i)
    {
        auto& b = pageButtons[(size_t) i];
        b.setButtonText ("Bar " + String (i + 1));
        b.setClickingTogglesState (true);
        b.setRadioGroupId (1002);
        b.onClick = [this, i]
        {
            if (pageButtons[(size_t) i].getToggleState())
            {
                grid.page = i;
                grid.followPlayhead = false; // you chose a bar; stop jumping with the playhead
                grid.repaint();
            }
        };
        addChildComponent (b);
    }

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
        s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        s->setColour (Slider::textBoxTextColourId, dvui::accent);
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
    const char* descs[] = { "Your groove, quiet and sparse",
                            "Climbs, builds, then lands on bar 1 of combat",
                            "Your groove at Heavy or above, with fills",
                            "Final hit, then the groove winds down to nothing" };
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
        t.onLengthChange = [this, sec] (int d) { proc.changeSectionBars (sec, d); };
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
    refreshUpdate();
    startTimerHz (30);
}

DrumVaultEditor::~DrumVaultEditor()
{
    stopTimer();
    proc.removeChangeListener (this);
    updater->removeChangeListener (this);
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
    g.setGradientFill (neonGradient (Rectangle<float> (0.0f, 55.0f, (float) getWidth(), 1.0f)));
    g.fillRect (0, 55, getWidth(), 1);

    // Vault wheel logo
    {
        const float cx = 32.0f, cy = 28.0f;
        g.setColour (accent.withAlpha (0.2f));
        g.drawEllipse (cx - 13.0f, cy - 13.0f, 26.0f, 26.0f, 4.0f);
        g.setColour (accent);
        g.drawEllipse (cx - 12.0f, cy - 12.0f, 24.0f, 24.0f, 1.6f);
        g.drawEllipse (cx - 4.5f, cy - 4.5f, 9.0f, 9.0f, 1.6f);
        for (int i = 0; i < 6; ++i)
        {
            const float a = MathConstants<float>::twoPi * (float) i / 6.0f;
            g.drawLine (cx + std::cos (a) * 4.5f, cy + std::sin (a) * 4.5f, cx + std::cos (a) * 12.0f, cy + std::sin (a) * 12.0f, 1.4f);
        }
        g.setColour (accent2);
        g.fillEllipse (cx - 1.5f, cy - 1.5f, 3.0f, 3.0f);
    }

    g.setFont (uiFont (20.0f, true));
    glowText (g, "DRUM VAULT", { 56, 0, 200, 56 }, Justification::centredLeft, accent);
    g.setColour (textFaint);
    g.setFont (monoFont (11.0f));
    g.drawText ("v" + Updater::currentVersion(), 192, 0, 80, 56, Justification::centredLeft);

    const bool playing = proc.hostPlaying.load();
    const bool grooves = proc.auditioning.load();
    g.setColour (grooves ? good : textFaint);
    g.fillEllipse (300.0f, 24.0f, 8.0f, 8.0f);
    g.setColour (text);
    g.setFont (monoFont (13.0f));
    g.drawText (String (proc.hostBpm.load(), 2) + " BPM", 314, 0, 110, 56, Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawText (grooves ? (playing ? "Grooves playing with Logic" : "Grooves playing at Logic's tempo")
                        : "Grooves off: MIDI on this track plays your kit",
                424, 0, 330, 56, Justification::centredLeft);

    // Left column
    g.setColour (panelDark);
    g.fillRect (0, 57, 270, getHeight() - 57 - 52);
    g.setColour (line);
    g.drawVerticalLine (270, 57.0f, (float) getHeight() - 52);

    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText ("KITS", 16, 66, 200, 16, Justification::centredLeft);
    g.drawText ("LANES", 16, 360, 200, 16, Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawFittedText ("The groove's parts. Choose which drum in your kit plays each one: press Learn, then hit that drum on your keyboard. Click a name to hear it.",
                      16, 378, 238, 46, Justification::topLeft, 3);

    // Grooves header
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText (String ("GROOVES  ") + String (dv::styleName (proc.activeStyle())).toUpperCase() + "  " + String ((int) visibleGrooves.size()),
                290, 66, 240, 16, Justification::centredLeft);

    auto panelArea = Rectangle<int> (534, 72, getWidth() - 534 - 20, 400).toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (panelArea, 12.0f);
    g.setColour (line);
    g.drawRoundedRectangle (panelArea, 12.0f, 1.0f);
    g.setColour (accent2.withAlpha (0.7f));
    g.fillRoundedRectangle (panelArea.getX() + 16.0f, panelArea.getY() - 1.0f, 60.0f, 2.0f, 1.0f); // neon tab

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
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText ("COMBAT FLOW", 290, 604, 120, 16, Justification::centredLeft);
    g.setColour (textFaint);
    g.setFont (uiFont (12.0f));
    g.drawText ("Click to hear it, drag into Logic as MIDI", 390, 604, 400, 16, Justification::centredLeft);
    g.drawText ("Tip: drag onto this track with Audition off, or press Cmd+D in Logic for a copy of this track and kit",
                getWidth() - 20 - 560, 604, 560, 16, Justification::centredRight);

    // Footer
    g.setColour (panel);
    g.fillRect (0, getHeight() - 52, getWidth(), 52);
    g.setGradientFill (neonGradient (Rectangle<float> (0.0f, (float) getHeight() - 52, (float) getWidth(), 1.0f)));
    g.fillRect (0, getHeight() - 52, getWidth(), 1);
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawText ("Length", 20, getHeight() - 52, 60, 52, Justification::centredLeft);
}

void DrumVaultEditor::resized()
{
    auditionButton.setBounds (getWidth() - 20 - 170, 11, 170, 34);
    updateButton.setBounds (getWidth() - 20 - 170 - 10 - 200, 11, 200, 34);

    for (int i = 0; i < DrumVaultProcessor::numSlots; ++i)
        kitPanels[(size_t) i].setBounds (16, 86 + i * 120, 238, 112);
    layerToggle.setBounds (14, 328, 238, 24);

    for (int l = 0; l < dv::numLanes; ++l)
        laneRows[(size_t) l].setBounds (16, 430 + l * 36, 238, 30);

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
    for (int i = 0; i < 4; ++i)
        pageButtons[(size_t) i].setBounds (getWidth() - 20 - 16 - (4 - i) * 58, 124, 54, 22);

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
        const auto kitName = proc.getSlotKitName (i);
        k.name = kitName.isNotEmpty() && proc.getSlotInstance (i) != nullptr ? kitName : proc.getSlotName (i);
        auto status = proc.getSlotStatus (i);
        if (status.isEmpty())
            status = proc.getSlotInstance (i) != nullptr ? (kitName.isNotEmpty() ? proc.getSlotName (i)
                                                                                 : proc.getSlotInstance (i)->getPluginDescription().manufacturerName)
                                                          : String ("No drum plugin yet");
        k.status = status;
        k.openButton.setEnabled (proc.getSlotInstance (i) != nullptr);
        k.saveButton.setEnabled (proc.getSlotInstance (i) != nullptr);
        k.typeButton.setButtonText (String (dv::styleName (proc.getSlotStyle (i))) + String (CharPointer_UTF8 (" \xe2\x96\xbe")));
        k.repaint();
    }

    layerToggle.setToggleState (proc.layerKits, dontSendNotification);

    const int learning = proc.learnLane.load();
    for (int l = 0; l < dv::numLanes; ++l)
    {
        auto& row = laneRows[(size_t) l];
        const int note = proc.getLaneNote (proc.selectedKit, l);
        row.noteText = MidiMessage::getMidiNoteName (note, true, true, 3) + "  (" + String (note) + ")";
        row.laneText = dv::laneName (proc.activeStyle(), l);
        row.setTooltip (dv::laneHint (proc.activeStyle(), l));
        row.learning = learning == l;
        row.learnButton.setButtonText (row.learning ? "Cancel" : "Learn");
        row.repaint();
    }

    visibleGrooves.clear();
    const auto& lib = dv::grooveLibrary();
    for (int i = 0; i < (int) lib.size(); ++i)
        if (lib[(size_t) i].style == proc.activeStyle())
            visibleGrooves.push_back (i);

    grooveList.updateContent();
    for (int r = 0; r < (int) visibleGrooves.size(); ++r)
        if (visibleGrooves[(size_t) r] == proc.grooveIndex)
            grooveList.selectRow (r, true, true);
    grooveList.repaint();

    const int bars = proc.currentGroove().bars();
    grid.page = jlimit (0, bars - 1, grid.page);
    for (int i = 0; i < 4; ++i)
    {
        pageButtons[(size_t) i].setVisible (bars > 1 && i < bars);
        pageButtons[(size_t) i].setToggleState (i == grid.page, dontSendNotification);
    }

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
        const int sb = proc.getSectionBars (sections[i]);
        t.badge = String (sb) + (sb == 1 ? " bar" : " bars");
        t.repaint();
    }

    const int lengthIndex = (int) proc.params.getRawParameterValue ("length")->load();
    lengthButtons[(size_t) jlimit (0, 3, lengthIndex)].setToggleState (true, dontSendNotification);

    auditionButton.setToggleState (proc.auditioning.load(), dontSendNotification);
    auditionButton.setButtonText (proc.auditioning.load() ? CharPointer_UTF8 ("\xe2\x96\xa0  Stop grooves") : CharPointer_UTF8 ("\xe2\x96\xb6  Audition grooves"));

    grid.repaint();
    repaint();
}

void DrumVaultEditor::changeListenerCallback (ChangeBroadcaster* source)
{
    if (source == &updater.get())
        refreshUpdate();
    else
        refreshAll();
}

void DrumVaultEditor::refreshUpdate()
{
    using S = Updater::State;
    const auto st = updater->getState();
    const auto v = "0." + String (updater->getLatestBuild());

    updateButton.setVisible (st == S::available || st == S::downloading || st == S::installed || st == S::failed);
    updateButton.setToggleState (st == S::available, dontSendNotification);
    updateButton.setTooltip (updater->getMessage());

    if (st == S::available)        updateButton.setButtonText (String (CharPointer_UTF8 ("\xe2\xac\x86  Update to ")) + v);
    else if (st == S::downloading) updateButton.setButtonText ("Updating...");
    else if (st == S::installed)   updateButton.setButtonText ("Updated - restart Logic");
    else if (st == S::failed)      updateButton.setButtonText ("Update failed - try again");
}

void DrumVaultEditor::timerCallback()
{
    if (proc.learnedSomething.exchange (false))
        refreshAll();

    const bool audition = proc.auditioning.load();
    if (audition != auditionButton.getToggleState())
        refreshAll();

    const double b = proc.loopBeat.load();
    if (b >= 0.0 && grid.followPlayhead && proc.playingSection == dv::Section::Groove)
    {
        const int bars = proc.currentGroove().bars();
        const int page = ((int) (b / 4.0)) % jmax (1, bars);
        if (page != grid.page)
        {
            grid.page = page;
            for (int i = 0; i < 4; ++i)
                pageButtons[(size_t) i].setToggleState (i == page, dontSendNotification);
        }
    }

    if (std::abs (b - lastBeatShown) > 0.05)
    {
        lastBeatShown = b;
        grid.repaint();
        repaint (getWidth() - 440, 0, 320, 56);
    }
}

//==============================================================================
int DrumVaultEditor::getNumRows() { return (int) visibleGrooves.size(); }

void DrumVaultEditor::paintListBoxItem (int row, Graphics& g, int w, int h, bool isSel)
{
    using namespace dvui;
    const auto& lib = dv::grooveLibrary();
    if (! isPositiveAndBelow (row, (int) visibleGrooves.size()))
        return;
    row = visibleGrooves[(size_t) row];

    auto r = Rectangle<float> (0.0f, 2.0f, (float) w - 6.0f, (float) h - 4.0f);
    g.setColour (isSel ? selected : panel);
    g.fillRoundedRectangle (r, 8.0f);
    if (isSel)
        neonOutline (g, r.expanded (2.0f), 8.0f, accent);

    g.setColour (text);
    g.setFont (uiFont (13.0f));
    g.drawText (lib[(size_t) row].name, 12, 0, w - 80, h, Justification::centredLeft, true);
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText (lib[(size_t) row].tag, w - 74, 0, 62, h, Justification::centredRight);
}

void DrumVaultEditor::selectedRowsChanged (int lastRowSelected)
{
    if (! isPositiveAndBelow (lastRowSelected, (int) visibleGrooves.size()))
        return;
    const int index = visibleGrooves[(size_t) lastRowSelected];
    if (index != proc.grooveIndex)
    {
        grid.page = 0;
        grid.followPlayhead = true;
        proc.setGrooveIndex (index);
    }
}

//==============================================================================
void DrumVaultEditor::showLoadMenu (int slot)
{
    auto instruments = proc.getInstrumentPlugins();
    auto savedKits = proc.getSavedKits();
    PopupMenu m;

    m.addSectionHeader ("Your saved kits");
    if (savedKits.isEmpty())
        m.addItem (-1, "None yet - load a plugin, choose its kit, then Save this kit", false);
    for (int i = 0; i < savedKits.size(); ++i)
        m.addItem (800000 + i, savedKits[i].getFileNameWithoutExtension(), true,
                   proc.getSlotKitName (slot) == savedKits[i].getFileNameWithoutExtension());

    m.addSeparator();
    PopupMenu plugins;
    if (instruments.isEmpty())
        plugins.addItem (-1, "No instrument plugins found", false);
    else
        KnownPluginList::addToMenu (plugins, instruments, KnownPluginList::sortByManufacturer,
                                    proc.getSlotInstance (slot) ? proc.getSlotInstance (slot)->getPluginDescription().createIdentifierString() : String());
    m.addSubMenu ("Load a drum plugin", plugins);
    m.addItem (900003, "Save this kit...", proc.getSlotInstance (slot) != nullptr);
   #if ! JUCE_MAC
    m.addItem (900001, "Scan for plugins...");   // on a Mac the list above is read straight from macOS
   #endif
    if (proc.getSlotInstance (slot) != nullptr)
        m.addItem (900002, "Remove from this slot");

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&kitPanels[(size_t) slot].loadButton),
        [this, slot, instruments, savedKits] (int result)
        {
            if (result == 900001) { openScanWindow(); return; }
            if (result == 900002) { proc.clearSlot (slot); return; }
            if (result == 900003) { askToSaveKit (slot); return; }

            if (result >= 800000 && result < 800000 + savedKits.size())
            {
                proc.selectKit (slot);
                proc.loadKit (slot, savedKits[result - 800000]);
                return;
            }

            const int index = KnownPluginList::getIndexChosenByMenu (instruments, result);
            if (isPositiveAndBelow (index, instruments.size()))
            {
                proc.selectKit (slot);
                proc.setSlotKitName (slot, {});
                proc.loadPluginIntoSlot (slot, instruments[index]);
            }
        });
}

void DrumVaultEditor::askToSaveKit (int slot)
{
    auto* aw = new AlertWindow ("Save this kit",
                                "Saves the plugin, the kit you've picked inside it and your lanes, so you can switch back to it in one click.",
                                MessageBoxIconType::NoIcon, this);
    aw->setLookAndFeel (&lnf);
    auto suggested = proc.getSlotKitName (slot);
    aw->addTextEditor ("name", suggested.isNotEmpty() ? suggested : proc.getSlotName (slot) + " kit", "Name");
    aw->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    aw->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));

    aw->enterModalState (true, ModalCallbackFunction::create ([this, slot, aw] (int r)
    {
        if (r == 1)
        {
            const auto name = aw->getTextEditorContents ("name").trim();
            if (name.isNotEmpty())
                proc.saveKit (slot, name);
        }
    }), true);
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
    if (pluginWindows[(size_t) slot] != nullptr)
    {
        dvLog ("Closing plugin window for kit " + String (slot + 1));
        pluginWindows[(size_t) slot].reset();
        dvLog ("... closed");
    }
}

void DrumVaultEditor::showTypeMenu (int slot)
{
    PopupMenu m;
    m.addSectionHeader ("What kind of kit is this?");
    m.addItem (1, "Orchestral / combat  (big drums, toms, snares, metal...)", true, proc.getSlotStyle (slot) == dv::Style::Orchestral);
    m.addItem (2, "Drum kit  (kick, snare, hi-hat, crash, toms)", true, proc.getSlotStyle (slot) == dv::Style::DrumKit);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&kitPanels[(size_t) slot].typeButton),
        [this, slot] (int r)
        {
            if (r == 1 || r == 2)
            {
                proc.selectKit (slot);
                proc.setSlotStyle (slot, r == 2 ? dv::Style::DrumKit : dv::Style::Orchestral);
            }
        });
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
