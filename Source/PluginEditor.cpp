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
        g.drawRoundedRectangle (r.reduced (3.2f - 0.5f * (float) i), radius, 2.0f);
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
        neonOutline (g, r, 6.0f, on ? accent : accent.withAlpha (0.5f), on ? 1.0f : 0.5f);
    else
    {
        g.setColour (line);
        g.drawRoundedRectangle (r.reduced (2.0f), 6.0f, 1.0f);
    }
}

Font LookAndFeel::getComboBoxFont (ComboBox&)
{
    return uiFont (13.0f);
}

void LookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (2.0f);
    g.setColour (raised);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.isMouseOver (true) ? accent.withAlpha (0.6f) : line);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
    Path a;
    const float x = (float) w - 16.0f, y = (float) h * 0.5f;
    a.startNewSubPath (x - 4.0f, y - 2.0f);
    a.lineTo (x, y + 2.0f);
    a.lineTo (x + 4.0f, y - 2.0f);
    g.setColour (textDim);
    g.strokePath (a, PathStrokeType (1.5f));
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
    addChildComponent (picker);
    lessButton.onClick = [this] { if (onLengthChange) onLengthChange (-1); };
    moreButton.onClick = [this] { if (onLengthChange) onLengthChange (+1); };
    lessButton.setTooltip ("Shorter");
    moreButton.setTooltip ("Longer");
}

void DragTile::resized()
{
    const bool lengths = onLengthChange != nullptr;
    lessButton.setVisible (lengths);
    moreButton.setVisible (lengths);
    moreButton.setBounds (getWidth() - 12 - 24, 7, 24, 22);
    lessButton.setBounds (getWidth() - 12 - 24 - 4 - 24, 7, 24, 22);
    picker.setVisible (hasPicker);
    picker.setBounds (12, 34, getWidth() - 24, 24);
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
        neonOutline (g, r, 10.0f, accent);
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

    if (hasPicker)
        area.removeFromTop (30);
    else if (subtitle.isNotEmpty())
    {
        area.removeFromTop (onLengthChange ? 4 : 0);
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
Rectangle<float> StepGrid::cellBounds (int row, int step, int rowsCount, int spb) const
{
    const float labelW = 72.0f, headerH = 16.0f, gap = 3.0f;
    const float cw = (getWidth() - labelW) / (float) spb;
    const float ch = (getHeight() - headerH) / (float) rowsCount;
    return { labelW + step * cw + gap * 0.5f, headerH + row * ch + gap * 0.5f, cw - gap, ch - gap };
}

void StepGrid::paint (Graphics& g)
{
    const auto groove = proc.currentGroove();
    const int bars = groove.bars();
    page = jlimit (0, bars - 1, page);
    const int level = (int) proc.params.getRawParameterValue ("level")->load();
    const double beat = proc.loopBeat.load();
    const int spb = groove.isMidi() ? 16 : groove.stepsPerBar;

    int playStep = -1;
    if (beat >= 0.0 && proc.playingSection == dv::Section::Groove && proc.getFeel() == dv::Feel::Normal)
    {
        const int absStep = (int) (beat / 4.0 * spb);
        if ((absStep / spb) % bars == page)
            playStep = absStep % spb;
    }

    // Beat numbers
    g.setFont (monoFont (10.0f));
    for (int s = 0; s < spb; s += spb / 4)
    {
        g.setColour (textFaint);
        auto c = cellBounds (0, s, 6, spb);
        g.drawText (bars > 1 ? String (page + 1) + "." + String (s / (spb / 4) + 1) : String (s / (spb / 4) + 1),
                    (int) c.getX(), 0, 30, 14, Justification::centredLeft);
    }

    auto emptyCell = [&] (int s) { return (s % (spb / 4) == 0) ? Colour (0xff1d1d3d) : Colour (0xff16162f); };

    if (groove.isMidi())
    {
        // A MIDI groove: one row per drum it uses (the busiest eight), named by lane where they match.
        std::map<int, int> counts;
        for (auto& n : groove.midi) counts[n.note]++;
        std::vector<std::pair<int, int>> byCount (counts.begin(), counts.end());
        std::sort (byCount.begin(), byCount.end(), [] (auto& a, auto& b) { return a.second > b.second; });
        std::vector<int> notes;
        for (size_t i = 0; i < byCount.size() && i < 8; ++i) notes.push_back (byCount[i].first);
        std::sort (notes.begin(), notes.end());
        const int rowsCount = jmax (1, (int) notes.size());

        const int owner = proc.grooveOwner();
        for (int r = 0; r < (int) notes.size(); ++r)
        {
            String label = MidiMessage::getMidiNoteName (notes[(size_t) r], true, true, 3);
            for (int lane = 0; lane < dv::numLanes; ++lane)
                if (proc.getLaneNote (owner, lane) == notes[(size_t) r])
                    label = dv::laneName (proc.layer (owner).style, lane);

            auto first = cellBounds (r, 0, rowsCount, spb);
            g.setColour (textDim);
            g.setFont (uiFont (11.5f));
            g.drawFittedText (label, 0, (int) first.getY(), 70, (int) first.getHeight(), Justification::centredLeft, 1, 0.8f);
            for (int s = 0; s < spb; ++s)
            {
                g.setColour (emptyCell (s));
                g.fillRoundedRectangle (cellBounds (r, s, rowsCount, spb), 3.0f);
            }
        }

        for (auto& n : groove.midi)
        {
            const double b = n.beat - page * 4.0;
            if (b < 0.0 || b >= 4.0) continue;
            const int r = (int) (std::find (notes.begin(), notes.end(), n.note) - notes.begin());
            if (r >= (int) notes.size()) continue;
            const int s = jlimit (0, spb - 1, (int) std::round (b * 4.0));
            g.setColour (laneColour (r % dv::numLanes).withAlpha (0.35f + 0.65f * n.velocity));
            g.fillRoundedRectangle (cellBounds (r, s, rowsCount, spb), 3.0f);
        }

        if (playStep >= 0)
            for (int r = 0; r < rowsCount; ++r)
            {
                g.setColour (text);
                g.drawRoundedRectangle (cellBounds (r, playStep, rowsCount, spb), 3.0f, 1.5f);
            }
        return;
    }

    const int base = page * spb;
    for (int lane = 0; lane < dv::numLanes; ++lane)
    {
        auto first = cellBounds (lane, 0, dv::numLanes, spb);
        g.setColour (textDim);
        g.setFont (uiFont (12.0f));
        g.drawFittedText (dv::laneName (groove.style, lane), 0, (int) first.getY(), 70, (int) first.getHeight(), Justification::centredLeft, 1, 0.8f);

        for (int step = 0; step < spb; ++step)
        {
            const char raw = groove.at (lane, base + step);
            const char ch = dv::applyLevel (groove.style, level, lane, raw, step, spb);
            auto c = cellBounds (lane, step, dv::numLanes, spb);

            Colour fill = emptyCell (step);
            if (ch == 'X')       fill = laneColour (lane);
            else if (ch == 'x')  fill = laneColour (lane).withAlpha (0.5f);
            else if (raw != '.') fill = fill.brighter (0.08f);   // hidden at this intensity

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
    const auto groove = proc.currentGroove();
    if (groove.isMidi())
        return;
    const int spb = groove.stepsPerBar;
    for (int lane = 0; lane < dv::numLanes; ++lane)
        for (int step = 0; step < spb; ++step)
            if (cellBounds (lane, step, dv::numLanes, spb).expanded (1.5f).contains (e.position))
            {
                proc.toggleStep (lane, page * spb + step);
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
DrumVaultEditor::LayerRow::LayerRow()
{
    addAndMakeVisible (muteButton);
    muteButton.setClickingTogglesState (true);
    muteButton.setTooltip ("Mute this layer");
    addAndMakeVisible (removeButton);
    removeButton.setTooltip ("Take this layer out of the stack");
}

void DrumVaultEditor::LayerRow::paint (Graphics& g)
{
    using namespace dvui;
    auto r = getLocalBounds().toFloat();
    g.setColour (isSelected ? selected : panel);
    g.fillRoundedRectangle (r.reduced (2.0f), 8.0f);
    if (isSelected)
        neonOutline (g, r, 8.0f, accent);

    auto a = getLocalBounds().reduced (10, 0);
    g.setColour (isSelected ? accent : textFaint);
    g.setFont (monoFont (11.0f));
    g.drawText (String (index + 1), a.removeFromLeft (14), Justification::centredLeft);

    a.removeFromRight (56);
    g.setColour (missing ? Colour (0xffe06c6c) : (muted ? textFaint : (loaded ? text : textDim)));
    g.setFont (uiFont (13.0f, isSelected));
    g.drawText (name, a.removeFromLeft (a.getWidth() * 3 / 5), Justification::centredLeft, true);
    g.setColour (textFaint);
    g.setFont (uiFont (11.0f));
    g.drawText (info, a, Justification::centredRight, true);
}

void DrumVaultEditor::LayerRow::resized()
{
    muteButton.setBounds (getWidth() - 58, 5, 26, getHeight() - 10);
    removeButton.setBounds (getWidth() - 32, 5, 26, getHeight() - 10);
}

DrumVaultEditor::LaneRow::LaneRow()
{
    addAndMakeVisible (learnButton);
    addAndMakeVisible (offButton);
    offButton.setTooltip ("Turn this lane off for this layer");
}

void DrumVaultEditor::LaneRow::paint (Graphics& g)
{
    using namespace dvui;
    g.setColour (learning ? selected : panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    if (learning)
        neonOutline (g, getLocalBounds().toFloat(), 6.0f, accent2);

    auto a = getLocalBounds().reduced (10, 0);
    const auto c = off ? textFaint : laneColour (lane);
    g.setColour (c.withAlpha (0.3f));
    g.fillEllipse ((float) a.getX() - 2.0f, getHeight() * 0.5f - 6.0f, 12.0f, 12.0f);
    g.setColour (c);
    g.fillEllipse ((float) a.getX(), getHeight() * 0.5f - 4.0f, 8.0f, 8.0f);
    a.removeFromLeft (16);

    g.setColour (off ? textFaint : text);
    g.setFont (uiFont (13.0f));
    g.drawFittedText (laneText, a.removeFromLeft (70), Justification::centredLeft, 1, 0.85f);

    a.removeFromRight (80);
    g.setColour (learning ? accent2 : textDim);
    g.setFont (learning || off ? uiFont (12.0f) : monoFont (12.0f));
    g.drawText (learning ? String ("Hit a drum...") : (off ? String ("Off") : noteText), a, Justification::centredLeft, true);
}

void DrumVaultEditor::LaneRow::resized()
{
    learnButton.setBounds (getWidth() - 54, 4, 50, getHeight() - 8);
    offButton.setBounds (getWidth() - 78, 4, 22, getHeight() - 8);
}

//==============================================================================
static const dv::Section combatSections[] = { dv::Section::Explore, dv::Section::IntoCombat, dv::Section::CombatLoop, dv::Section::OutOfCombat };

DrumVaultEditor::DrumVaultEditor (DrumVaultProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);

    // ---- Top bar ----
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

    // ---- Kit stack ----
    for (int i = 0; i < DrumVaultProcessor::maxLayers; ++i)
    {
        auto& r = layerRows[(size_t) i];
        r.index = i;
        r.onSelect = [this, i] { proc.selectLayer (i); };
        r.muteButton.onClick = [this, i] { proc.setLayerMuted (i, layerRows[(size_t) i].muteButton.getToggleState()); };
        r.removeButton.onClick = [this, i] { MessageManager::callAsync ([sp = Component::SafePointer<DrumVaultEditor> (this), i] { if (sp != nullptr) sp->proc.removeLayer (i); }); };
        addChildComponent (r);
    }

    addLayerButton.setTooltip ("Add another plugin to the stack, e.g. a triangle or bongos on top of your kit");
    addLayerButton.onClick = [this] { proc.addLayer(); };
    addAndMakeVisible (addLayerButton);

    loadButton.setTooltip ("Pick a saved kit or a drum plugin for this layer");
    openButton.setTooltip ("Open the plugin's own window, e.g. to choose a kit inside Kontakt");
    saveButton.setTooltip ("Save this plugin, its kit and your lanes, so it's one click next time");
    typeButton.setTooltip ("Orchestral, drum kit or percussion: changes what the lanes mean and which grooves you see");
    partButton.setTooltip ("Play the main groove, or a groove of its own");
    loadButton.onClick = [this] { showLoadMenu (proc.selectedLayer); };
    openButton.onClick = [this] { openPluginWindow (proc.selectedLayer); };
    saveButton.onClick = [this] { askToSaveKit (proc.selectedLayer); };
    typeButton.onClick = [this] { showTypeMenu (proc.selectedLayer); };
    partButton.onClick = [this] { showPartMenu (proc.selectedLayer); };
    for (auto* b : { &loadButton, &openButton, &saveButton, &typeButton, &partButton })
        addAndMakeVisible (*b);

    // ---- Lanes ----
    for (int l = 0; l < dv::numLanes; ++l)
    {
        auto& row = laneRows[(size_t) l];
        row.lane = l;
        row.learnButton.setTooltip ("Then hit the drum you want on your keyboard");
        row.onPreview = [this, l] { proc.previewLane (proc.selectedLayer, l); };
        row.learnButton.onClick = [this, l]
        {
            proc.learnLane = (proc.learnLane.load() == l) ? -1 : l;
            refreshAll();
        };
        row.offButton.onClick = [this, l]
        {
            const int layerIndex = proc.selectedLayer;
            const bool isOff = proc.getLaneNote (layerIndex, l) < 0;
            proc.setLaneNote (layerIndex, l, isOff ? dv::defaultNotes (proc.layer (layerIndex).style)[(size_t) l] : -1);
            proc.setLayerMuted (layerIndex, proc.layer (layerIndex).muted); // rebuilds what plays
            refreshAll();
        };
        addAndMakeVisible (row);
    }

    // ---- Grooves ----
    sourceBox.addItem ("Drum Vault grooves", 1);
    sourceBox.addItem ("My MIDI grooves", 2);
    sourceBox.setSelectedId (1, dontSendNotification);
    sourceBox.onChange = [this]
    {
        showingMidi = sourceBox.getSelectedId() == 2;
        folderBox.setSelectedId (1, dontSendNotification);
        if (showingMidi && proc.midiLibrary->getEntries().empty() && proc.midiLibrary->getRoots().isEmpty())
            showFoldersMenu();
        refreshAll();
    };
    folderBox.onChange = [this] { rebuildGrooveList(); };
    foldersButton.setTooltip ("Choose which folders your MIDI grooves come from");
    foldersButton.onClick = [this] { showFoldersMenu(); };
    for (auto* c : { (Component*) &sourceBox, (Component*) &folderBox, (Component*) &foldersButton })
        addAndMakeVisible (*c);

    grooveList.setModel (this);
    grooveList.setRowHeight (32);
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
                grid.followPlayhead = false;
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
        t.onClick = [this, i] { setParam ("level", i); };
        t.makeFile = [this, i] { return proc.writeMidiFile (dv::Section::Groove, i); };
        t.setTooltip ("Click to choose this intensity, or drag it into Logic as MIDI");
        addAndMakeVisible (t);
    }

    addAndMakeVisible (grid);

    for (auto* s : { &humaniseSlider, &swingSlider })
    {
        s->setSliderStyle (Slider::LinearHorizontal);
        s->setTextBoxStyle (Slider::TextBoxRight, false, 44, 20);
        s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        s->setColour (Slider::textBoxTextColourId, dvui::accent);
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

    // ---- Combat flow ----
    const char* descs[] = { "Your groove, two levels quieter", "", "Your groove exactly as picked, with fills", "" };
    const std::vector<std::vector<float>> shapes = {
        { .2f, 0, 0, .1f, 0, 0, .2f, 0, 0, .1f, 0, 0, .2f, 0, .1f, 0 },
        { .1f, .1f, .2f, .2f, .2f, .3f, .3f, .3f, .4f, .4f, .5f, .5f, .6f, .7f, .8f, 1 },
        { .8f, .4f, .6f, .4f, .8f, .4f, .6f, .5f, .8f, .4f, .6f, .4f, .8f, .5f, .7f, .6f },
        { 1, .2f, .1f, .6f, .1f, .1f, .4f, .1f, .1f, .2f, .1f, 0, .1f, 0, 0, 0 } };

    for (int i = 0; i < 4; ++i)
    {
        auto& t = sectionTiles[(size_t) i];
        const auto sec = combatSections[i];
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

        if (sec == dv::Section::IntoCombat || sec == dv::Section::OutOfCombat)
        {
            t.hasPicker = true;
            t.picker.addItemList (sec == dv::Section::IntoCombat ? dv::intoStyleNames() : dv::outStyleNames(), 1);
            t.picker.onChange = [this, sec, &t]
            {
                const int s = t.picker.getSelectedId() - 1;
                if (sec == dv::Section::IntoCombat) proc.setIntoStyle (s); else proc.setOutStyle (s);
            };
        }
        t.setTooltip ("Click to hear it. Drag it onto this track in Logic with grooves off. Cmd+D in Logic copies the whole stack to a new track.");
        addAndMakeVisible (t);
    }

    // ---- Footer ----
    const char* lengths[] = { "1", "2", "4", "8", "16 bars" };
    for (int i = 0; i < 5; ++i)
    {
        auto& b = lengthButtons[(size_t) i];
        b.setButtonText (lengths[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (1001);
        b.onClick = [this, i] { if (lengthButtons[(size_t) i].getToggleState()) setParam ("length", i); };
        addAndMakeVisible (b);
    }

    const char* feels[] = { "Half time", "Normal", "Double time" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = feelButtons[(size_t) i];
        b.setButtonText (feels[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (1003);
        b.onClick = [this, i] { if (feelButtons[(size_t) i].getToggleState()) setParam ("feel", i); };
        addAndMakeVisible (b);
    }

    dragGrooveTile.solid = true;
    dragGrooveTile.title = "Drag groove to Logic";
    dragGrooveTile.makeFile = [this] { return proc.writeMidiFile (dv::Section::Groove); };
    addAndMakeVisible (dragGrooveTile);

    proc.onLayerAboutToChange = [this] (int layerIndex) { closePluginWindow (layerIndex); };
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
    proc.onLayerAboutToChange = nullptr;
    for (int i = 0; i < DrumVaultProcessor::maxLayers; ++i)
        closePluginWindow (i);
    scanWindow.reset();
    setLookAndFeel (nullptr);
}

void DrumVaultEditor::setParam (const char* id, int index)
{
    if (auto* prm = proc.params.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) index));
}

//==============================================================================
void DrumVaultEditor::paint (Graphics& g)
{
    using namespace dvui;
    g.fillAll (bg);

    // ---- Top bar ----
    g.setColour (panel);
    g.fillRect (0, 0, getWidth(), 56);
    g.setGradientFill (neonGradient (Rectangle<float> (0.0f, 55.0f, (float) getWidth(), 1.0f)));
    g.fillRect (0, 55, getWidth(), 1);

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
    g.drawText (grooves ? (playing ? "In time with Logic" : "At Logic's tempo")
                        : "Playing MIDI from this track",
                424, 0, 330, 56, Justification::centredLeft);

    // ---- Left column ----
    g.setColour (panelDark);
    g.fillRect (0, 57, 270, getHeight() - 57 - 52);
    g.setColour (line);
    g.drawVerticalLine (270, 57.0f, (float) getHeight() - 52);

    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText ("KIT STACK", 16, 66, 120, 16, Justification::centredLeft);

    // Selected layer details
    const int sel = proc.selectedLayer;
    const int detailY = 92 + proc.getNumLayers() * 36 + 6;
    auto detail = Rectangle<float> (14.0f, (float) detailY, 242.0f, 128.0f);
    g.setColour (panel);
    g.fillRoundedRectangle (detail, 10.0f);
    g.setColour (line);
    g.drawRoundedRectangle (detail, 10.0f, 1.0f);
    g.setColour (textDim);
    g.setFont (monoFont (11.0f));
    g.drawText ("LAYER " + String (sel + 1) + (sel == 0 ? "  MAIN" : ""), 26, detailY + 8, 120, 18, Justification::centredLeft);
    g.setColour (text);
    g.setFont (uiFont (14.0f, true));
    g.drawText (proc.getLayerName (sel), 26, detailY + 28, 218, 20, Justification::centredLeft, true);
    auto status = proc.getLayerStatus (sel);
    if (status.isEmpty())
        status = proc.getLayerInstance (sel) != nullptr ? proc.layer (sel).description.name
                                                        : String ("No plugin yet - press Load");
    g.setColour (status.startsWith ("Couldn't") ? Colour (0xffe06c6c) : textDim);
    g.setFont (uiFont (11.5f));
    g.drawText (status, 26, detailY + 48, 218, 16, Justification::centredLeft, true);

    const int lanesY = detailY + 136;
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText ("LANES", 16, lanesY, 60, 16, Justification::centredLeft);
    g.setColour (textFaint);
    g.drawText ("click a name to hear it", 76, lanesY, 178, 16, Justification::centredRight);

    // ---- Grooves ----
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText (showingMidi ? String ("GROOVES  MIDI  ") + String ((int) rows.size())
                            : String ("GROOVES  ") + String (dv::styleName (proc.activeStyle())).toUpperCase() + "  " + String ((int) rows.size()),
                290, 66, 240, 16, Justification::centredLeft);

    auto panelArea = Rectangle<int> (534, 72, getWidth() - 534 - 20, 518).toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (panelArea, 12.0f);
    g.setColour (line);
    g.drawRoundedRectangle (panelArea, 12.0f, 1.0f);
    g.setColour (accent2.withAlpha (0.7f));
    g.fillRoundedRectangle (panelArea.getX() + 16.0f, panelArea.getY() - 1.0f, 60.0f, 2.0f, 1.0f);

    const auto groove = proc.currentGroove();
    g.setColour (text);
    g.setFont (uiFont (18.0f, true));
    g.drawText (groove.name, 550, 82, 380, 26, Justification::centredLeft, true);

    String sub = groove.folder;
    if (groove.isTriplet()) sub << String (CharPointer_UTF8 ("  \xc2\xb7  ")) + "triplet feel";
    if (groove.bars() > 1)  sub << String (CharPointer_UTF8 ("  \xc2\xb7  ")) << groove.bars() << " bars";
    if (groove.isMidi())    sub << String (CharPointer_UTF8 ("  \xc2\xb7  ")) + "MIDI file";
    if (sel > 0)            sub << (proc.layer (sel).followMain ? String (CharPointer_UTF8 ("  \xc2\xb7  ")) + "follows the main groove"
                                                                : String (CharPointer_UTF8 ("  \xc2\xb7  ")) + "layer " + String (sel + 1) + "'s own groove");
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawText (sub, 550, 106, 440, 16, Justification::centredLeft, true);

    g.drawText ("Humanise", 550, 552, 80, 20, Justification::centredLeft);
    g.drawText ("Swing", 800, 552, 60, 20, Justification::centredLeft);
    g.drawText ("Fill every", 1030, 552, 70, 20, Justification::centredLeft);

    // ---- Combat flow ----
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText ("COMBAT FLOW", 290, 604, 120, 16, Justification::centredLeft);
    g.setColour (textFaint);
    g.setFont (uiFont (12.0f));
    g.drawText ("Click to hear, drag into Logic", 390, 604, 400, 16, Justification::centredLeft);

    // ---- Footer ----
    g.setColour (panel);
    g.fillRect (0, getHeight() - 52, getWidth(), 52);
    g.setGradientFill (neonGradient (Rectangle<float> (0.0f, (float) getHeight() - 52, (float) getWidth(), 1.0f)));
    g.fillRect (0, getHeight() - 52, getWidth(), 1);
    g.setColour (textDim);
    g.setFont (uiFont (12.0f));
    g.drawText ("Length", 20, getHeight() - 52, 60, 52, Justification::centredLeft);
    g.drawText ("Feel", 404, getHeight() - 52, 40, 52, Justification::centredLeft);
}

void DrumVaultEditor::resized()
{
    auditionButton.setBounds (getWidth() - 20 - 170, 11, 170, 34);
    updateButton.setBounds (getWidth() - 20 - 170 - 10 - 200, 11, 200, 34);

    // Kit stack: rows, then the selected layer's details, then its lanes.
    const int n = proc.getNumLayers();
    addLayerButton.setBounds (156, 62, 98, 24);
    for (int i = 0; i < DrumVaultProcessor::maxLayers; ++i)
    {
        layerRows[(size_t) i].setVisible (i < n);
        layerRows[(size_t) i].setBounds (14, 92 + i * 36, 242, 32);
    }

    const int detailY = 92 + n * 36 + 6;
    const int w3 = (218 - 12) / 3;
    loadButton.setBounds (26, detailY + 68, w3, 24);
    openButton.setBounds (26 + w3 + 6, detailY + 68, w3, 24);
    saveButton.setBounds (26 + 2 * (w3 + 6), detailY + 68, w3, 24);
    typeButton.setBounds (26, detailY + 96, 106, 24);
    partButton.setBounds (138, detailY + 96, 106, 24);

    const int lanesY = detailY + 136 + 24;
    const int laneGap = jmax (30, jmin (36, (getHeight() - 60 - lanesY) / dv::numLanes));
    for (int l = 0; l < dv::numLanes; ++l)
        laneRows[(size_t) l].setBounds (16, lanesY + l * laneGap, 238, laneGap - 4);

    // Grooves
    sourceBox.setBounds (290, 88, showingMidi ? 160 : 230, 26);
    foldersButton.setBounds (456, 88, 64, 26);
    folderBox.setBounds (290, 118, 230, 26);
    grooveList.setBounds (290, 150, 230, 440);

    variationButton.setBounds (getWidth() - 20 - 16 - 70 - 8 - 110, 84, 110, 30);
    resetButton.setBounds (getWidth() - 20 - 16 - 70, 84, 70, 30);

    const int ladderX = 550, ladderW = getWidth() - 20 - 16 - ladderX;
    for (int i = 0; i < dv::numLevels; ++i)
    {
        const int w = (ladderW - 4 * 8) / dv::numLevels;
        levelTiles[(size_t) i].setBounds (ladderX + i * (w + 8), 132, w, 54);
    }
    for (int i = 0; i < 4; ++i)
        pageButtons[(size_t) i].setBounds (getWidth() - 20 - 16 - (4 - i) * 58, 194, 54, 22);

    const int gridY = pageButtons[0].isVisible() ? 222 : 202;
    grid.setBounds (550, gridY, ladderW, 536 - gridY);
    humaniseSlider.setBounds (620, 552, 160, 20);
    swingSlider.setBounds (850, 552, 160, 20);
    fillBox.setBounds (1100, 549, getWidth() - 20 - 16 - 1100, 26);

    const int flowX = 290, flowW = getWidth() - 20 - flowX;
    for (int i = 0; i < 4; ++i)
    {
        const int w = (flowW - 3 * 12) / 4;
        sectionTiles[(size_t) i].setBounds (flowX + i * (w + 12), 626, w, 124);
    }

    for (int i = 0; i < 5; ++i)
        lengthButtons[(size_t) i].setBounds (70 + i * 50, getHeight() - 40, i == 4 ? 66 : 44, 28);
    for (int i = 0; i < 3; ++i)
        feelButtons[(size_t) i].setBounds (444 + i * 98, getHeight() - 40, 92, 28);

    dragGrooveTile.setBounds (getWidth() - 20 - 240, getHeight() - 45, 240, 38);
}

//==============================================================================
void DrumVaultEditor::rebuildGrooveList()
{
    const ScopedValueSetter<bool> filling (fillingList, true);
    rows.clear();
    const auto folder = folderBox.getSelectedId() > 1 ? folderBox.getText() : String();

    if (showingMidi)
    {
        for (auto& e : proc.midiLibrary->getEntries())
            if (folder.isEmpty() || e.folder == folder)
                rows.push_back ({ true, 0, e.file, e.name, e.folder.fromLastOccurrenceOf (" / ", false, false) });
    }
    else
    {
        const auto& lib = dv::grooveLibrary();
        for (int i = 0; i < (int) lib.size(); ++i)
        {
            const auto& g = lib[(size_t) i];
            if (g.style != proc.activeStyle() || (folder.isNotEmpty() && g.folder != folder))
                continue;
            String tag = g.isTriplet() ? "12/8" : "";
            if (g.bars() > 1) tag = (tag.isEmpty() ? "" : tag + " ") + String (g.bars()) + " bars";
            rows.push_back ({ false, i, {}, g.name, tag.isEmpty() ? g.folder : tag });
        }
    }

    grooveList.updateContent();
    grooveList.deselectAllRows();
    const auto ref = proc.currentGrooveRef();
    for (int r = 0; r < (int) rows.size(); ++r)
    {
        const auto& row = rows[(size_t) r];
        const bool match = row.midi ? (ref.isMidi() && row.file == ref.midiFile) : (! ref.isMidi() && row.builtin == ref.builtin);
        if (match)
        {
            grooveList.selectRow (r, false, true);
            break;
        }
    }
    grooveList.repaint();
    repaint (290, 60, 240, 26);
}

void DrumVaultEditor::refreshAll()
{
    const int n = proc.getNumLayers();
    const int sel = proc.selectedLayer;

    for (int i = 0; i < n; ++i)
    {
        auto& r = layerRows[(size_t) i];
        const auto& l = proc.layer (i);
        r.isSelected = i == sel;
        r.loaded = proc.getLayerInstance (i) != nullptr;
        r.muted = l.muted;
        r.missing = proc.canRetryLoad (i);
        r.removeButton.setVisible (n > 1);
        r.name = proc.getLayerName (i);
        r.info = r.missing ? String ("not loaded") : i == 0 ? String ("main") : (l.followMain ? String ("follows") : String ("own groove"));
        r.muteButton.setToggleState (l.muted, dontSendNotification);
        r.repaint();
    }
    addLayerButton.setEnabled (n < DrumVaultProcessor::maxLayers);

    const bool loaded = proc.getLayerInstance (sel) != nullptr;
    openButton.setEnabled (loaded);
    saveButton.setEnabled (loaded);
    typeButton.setButtonText (String (dv::styleName (proc.layer (sel).style)) + String (CharPointer_UTF8 (" \xe2\x96\xbe")));
    partButton.setButtonText (sel == 0 ? String ("Main groove") : (proc.layer (sel).followMain ? String ("Follows main") : String ("Own groove")));
    partButton.setEnabled (sel > 0);

    const int learning = proc.learnLane.load();
    const auto laneStyle = proc.activeStyle();
    for (int l = 0; l < dv::numLanes; ++l)
    {
        auto& row = laneRows[(size_t) l];
        const int note = proc.getLaneNote (sel, l);
        row.off = note < 0;
        row.noteText = row.off ? String() : MidiMessage::getMidiNoteName (note, true, true, 3) + " " + String (note);
        row.laneText = dv::laneName (laneStyle, l);
        row.setTooltip (dv::laneHint (laneStyle, l));
        row.learning = learning == l;
        row.learnButton.setButtonText (row.learning ? "Cancel" : "Learn");
        row.offButton.setButtonText (row.off ? "+" : "x");
        row.offButton.setTooltip (row.off ? "Turn this lane back on" : "Turn this lane off for this layer");
        row.repaint();
    }

    // Groove source and folder menus
    sourceBox.setSelectedId (showingMidi ? 2 : 1, dontSendNotification);
    const auto previous = folderBox.getText();
    folderBox.clear (dontSendNotification);
    folderBox.addItem ("All folders", 1);
    auto folders = showingMidi ? proc.midiLibrary->getFolders() : dv::foldersForStyle (proc.activeStyle());
    for (int i = 0; i < folders.size(); ++i)
        folderBox.addItem (folders[i], i + 2);
    const int keep = folders.indexOf (previous);
    folderBox.setSelectedId (keep >= 0 ? keep + 2 : 1, dontSendNotification);
    foldersButton.setVisible (showingMidi);
    rebuildGrooveList();

    const auto groove = proc.currentGroove();
    const int bars = groove.bars();
    grid.page = jlimit (0, bars - 1, grid.page);
    for (int i = 0; i < 4; ++i)
    {
        pageButtons[(size_t) i].setVisible (bars > 1 && i < jmin (4, bars));
        pageButtons[(size_t) i].setToggleState (i == grid.page, dontSendNotification);
    }
    variationButton.setEnabled (! groove.isMidi());

    const int level = (int) proc.params.getRawParameterValue ("level")->load();
    for (int i = 0; i < dv::numLevels; ++i)
    {
        levelTiles[(size_t) i].isSelected = i == level;
        levelTiles[(size_t) i].repaint();
    }

    for (int i = 0; i < 4; ++i)
    {
        auto& t = sectionTiles[(size_t) i];
        t.isSelected = proc.playingSection == combatSections[i];
        const int sb = proc.getSectionBars (combatSections[i]);
        t.badge = String (sb) + (sb == 1 ? " bar" : " bars");
        if (combatSections[i] == dv::Section::IntoCombat) t.picker.setSelectedId (proc.intoStyle + 1, dontSendNotification);
        if (combatSections[i] == dv::Section::OutOfCombat) t.picker.setSelectedId (proc.outStyle + 1, dontSendNotification);
        t.repaint();
    }

    const int lengthIndex = (int) proc.params.getRawParameterValue ("length")->load();
    lengthButtons[(size_t) jlimit (0, 4, lengthIndex)].setToggleState (true, dontSendNotification);
    feelButtons[(size_t) proc.getFeel()].setToggleState (true, dontSendNotification);

    auditionButton.setToggleState (proc.auditioning.load(), dontSendNotification);
    auditionButton.setButtonText (proc.auditioning.load() ? CharPointer_UTF8 ("\xe2\x96\xa0  Stop grooves") : CharPointer_UTF8 ("\xe2\x96\xb6  Audition grooves"));

    resized();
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

    if (proc.auditioning.load() != auditionButton.getToggleState())
        refreshAll();

    const double b = proc.loopBeat.load();
    if (b >= 0.0 && grid.followPlayhead && proc.playingSection == dv::Section::Groove && proc.getFeel() == dv::Feel::Normal)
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
        repaint (290, 0, 480, 56);
    }
}

//==============================================================================
int DrumVaultEditor::getNumRows() { return (int) rows.size(); }

void DrumVaultEditor::paintListBoxItem (int row, Graphics& g, int w, int h, bool isSel)
{
    using namespace dvui;
    if (! isPositiveAndBelow (row, (int) rows.size()))
        return;
    const auto& r = rows[(size_t) row];

    auto area = Rectangle<float> (0.0f, 2.0f, (float) w - 6.0f, (float) h - 4.0f);
    g.setColour (isSel ? selected : panel);
    g.fillRoundedRectangle (area, 8.0f);
    if (isSel)
        neonOutline (g, area.expanded (1.0f), 8.0f, accent);

    g.setColour (text);
    g.setFont (uiFont (13.0f));
    g.drawText (r.name, 12, 0, w - 86, h, Justification::centredLeft, true);
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (uiFont (11.0f));
    g.drawText (r.tag, w - 82, 0, 70, h, Justification::centredRight, true);
}

void DrumVaultEditor::selectedRowsChanged (int lastRowSelected)
{
    if (fillingList || ! isPositiveAndBelow (lastRowSelected, (int) rows.size()))
        return;
    const auto& r = rows[(size_t) lastRowSelected];
    const auto ref = proc.currentGrooveRef();
    const bool same = r.midi ? (ref.isMidi() && ref.midiFile == r.file) : (! ref.isMidi() && ref.builtin == r.builtin);
    if (same && (proc.selectedLayer == 0 || ! proc.layer (proc.selectedLayer).followMain))
        return;

    grid.page = 0;
    grid.followPlayhead = true;
    if (r.midi) proc.chooseMidiGroove (r.file);
    else        proc.chooseBuiltinGroove (r.builtin);
}

//==============================================================================
void DrumVaultEditor::showLoadMenu (int layerIndex)
{
    auto instruments = proc.getInstrumentPlugins();
    auto savedKits = proc.getSavedKits();
    PopupMenu m;

    // Your saved kits, grouped by kit type
    m.addSectionHeader ("Your saved kits");
    if (savedKits.isEmpty())
        m.addItem (-1, "None yet - load a plugin, pick its kit, then press Save", false);
    for (int st = 0; st < dv::numStyles; ++st)
    {
        PopupMenu sub;
        for (int i = 0; i < savedKits.size(); ++i)
            if ((int) DrumVaultProcessor::savedKitStyle (savedKits[i]) == st)
                sub.addItem (800000 + i, savedKits[i].getFileNameWithoutExtension(), true,
                             proc.layer (layerIndex).kitName == savedKits[i].getFileNameWithoutExtension());
        if (sub.getNumItems() > 0)
            m.addSubMenu (dv::styleName ((dv::Style) st), sub);
    }

    // Plugins: drum and percussion ones first, grouped by maker; the rest tucked away.
    auto addGrouped = [&] (PopupMenu& menu, bool drums)
    {
        std::map<String, PopupMenu> byMaker;
        for (int i = 0; i < instruments.size(); ++i)
            if (DrumVaultProcessor::looksLikeDrumPlugin (instruments[i]) == drums)
                byMaker[instruments[i].manufacturerName.isEmpty() ? String ("Other") : instruments[i].manufacturerName]
                    .addItem (100000 + i, instruments[i].name);
        for (auto& [maker, sub] : byMaker)
            menu.addSubMenu (maker, sub);
    };

    m.addSectionHeader ("Plugins");
    PopupMenu drums, others;
    addGrouped (drums, true);
    addGrouped (others, false);
    if (drums.getNumItems() > 0) m.addSubMenu ("Drum and percussion plugins", drums);
    if (others.getNumItems() > 0) m.addSubMenu ("Other instruments", others);
    if (instruments.isEmpty()) m.addItem (-1, "No instrument plugins found", false);
   #if ! JUCE_MAC
    m.addItem (900001, "Scan for plugins...");
   #endif
    if (proc.canRetryLoad (layerIndex))
        m.addItem (900003, "Try loading " + proc.getLayerName (layerIndex) + " again");
    if (proc.getLayerInstance (layerIndex) != nullptr || proc.canRetryLoad (layerIndex))
        m.addItem (900002, "Empty this layer");

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&loadButton),
        [this, layerIndex, instruments, savedKits] (int result)
        {
            if (result == 900001) { openScanWindow(); return; }
            if (result == 900002) { proc.clearLayer (layerIndex); return; }
            if (result == 900003) { proc.retryLoad (layerIndex); return; }
            if (result >= 800000 && result < 800000 + savedKits.size())
            {
                proc.loadKit (layerIndex, savedKits[result - 800000]);
                return;
            }
            if (result >= 100000 && result < 100000 + instruments.size())
            {
                proc.setLayerKitName (layerIndex, {});
                proc.loadPluginIntoLayer (layerIndex, instruments[result - 100000]);
            }
        });
}

void DrumVaultEditor::showTypeMenu (int layerIndex)
{
    PopupMenu m;
    m.addSectionHeader ("What kind of kit is this?");
    const auto cur = proc.layer (layerIndex).style;
    m.addItem (1, "Orchestral / combat  (big drums, toms, snares, metal)", true, cur == dv::Style::Orchestral);
    m.addItem (2, "Drum kit  (kick, snare, hi-hat, crash, toms)", true, cur == dv::Style::DrumKit);
    m.addItem (3, "Percussion  (congas, bongos, clave, shaker, bells)", true, cur == dv::Style::Percussion);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&typeButton),
        [this, layerIndex] (int r)
        {
            if (r >= 1 && r <= 3)
                proc.setLayerStyle (layerIndex, (dv::Style) (r - 1));
        });
}

void DrumVaultEditor::showPartMenu (int layerIndex)
{
    if (layerIndex == 0)
        return;
    PopupMenu m;
    m.addItem (1, "Follow the main groove  (Learn which lanes this layer plays)", true, proc.layer (layerIndex).followMain);
    m.addItem (2, "Its own groove  (pick one from the list)", true, ! proc.layer (layerIndex).followMain);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&partButton),
        [this, layerIndex] (int r)
        {
            if (r == 1 || r == 2)
                proc.setLayerFollowMain (layerIndex, r == 1);
        });
}

void DrumVaultEditor::showFoldersMenu()
{
    auto& lib = *proc.midiLibrary;
    PopupMenu m;
    m.addSectionHeader (lib.isScanning() ? String ("Looking for grooves...") : lib.getStatus());
    m.addItem (1, "Add a folder of MIDI grooves...");
    m.addItem (2, "Find them automatically (looks where libraries are usually installed)");
    m.addItem (3, "Look again (rescan)");

    const auto roots = lib.getRoots();
    if (! roots.isEmpty())
    {
        PopupMenu remove;
        for (int i = 0; i < roots.size(); ++i)
            remove.addItem (1000 + i, roots[i]);
        m.addSubMenu ("Remove a folder", remove);
    }

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&foldersButton),
        [this] (int r)
        {
            auto& library = *proc.midiLibrary;
            if (r == 1)
            {
                chooser = std::make_unique<FileChooser> ("Choose a folder with MIDI grooves in it (for example your drum library's MIDI folder)",
                                                         File ("/Users/Shared"));
                chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                    [this] (const FileChooser& fc)
                    {
                        if (fc.getResult().isDirectory())
                            proc.midiLibrary->addRoot (fc.getResult());
                    });
            }
            else if (r == 2) library.findAutomatically();
            else if (r == 3) library.rescan();
            else if (r >= 1000) library.removeRoot (r - 1000);
        });
}

void DrumVaultEditor::askToSaveKit (int layerIndex)
{
    auto* aw = new AlertWindow ("Save this kit",
                                "Saves the plugin, the kit you've picked inside it, the kit type and your lanes, so you can load it in one click.",
                                MessageBoxIconType::NoIcon, this);
    aw->setLookAndFeel (&lnf);
    const auto suggested = proc.layer (layerIndex).kitName;
    aw->addTextEditor ("name", suggested.isNotEmpty() ? suggested : proc.getLayerName (layerIndex) + " kit", "Name");
    aw->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    aw->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));

    aw->enterModalState (true, ModalCallbackFunction::create ([this, layerIndex, aw] (int r)
    {
        if (r == 1)
        {
            const auto name = aw->getTextEditorContents ("name").trim();
            if (name.isNotEmpty())
                proc.saveKit (layerIndex, name);
        }
    }), true);
}

void DrumVaultEditor::openPluginWindow (int layerIndex)
{
    auto* inst = proc.getLayerInstance (layerIndex);
    if (inst == nullptr)
        return;

    if (pluginWindows[(size_t) layerIndex] != nullptr)
    {
        pluginWindows[(size_t) layerIndex]->toFront (true);
        return;
    }

    pluginWindows[(size_t) layerIndex] = std::make_unique<dvui::PluginWindow> (*inst, [this, layerIndex]
    {
        MessageManager::callAsync ([sp = Component::SafePointer<DrumVaultEditor> (this), layerIndex]
        {
            if (sp != nullptr)
                sp->closePluginWindow (layerIndex);
        });
    });
}

void DrumVaultEditor::closePluginWindow (int layerIndex)
{
    if (pluginWindows[(size_t) layerIndex] != nullptr)
    {
        dvLog ("Closing plugin window for layer " + String (layerIndex + 1));
        pluginWindows[(size_t) layerIndex].reset();
        dvLog ("... closed");
    }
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
