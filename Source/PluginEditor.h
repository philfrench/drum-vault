#pragma once
#include "PluginProcessor.h"
#include "Updater.h"

namespace dvui
{
// Cyber neon palette.
const juce::Colour bg        { 0xff0a0a18 };
const juce::Colour panel     { 0xff12122a };
const juce::Colour panelDark { 0xff0e0e21 };
const juce::Colour raised    { 0xff1b1b38 };
const juce::Colour selected  { 0xff1a1440 };
const juce::Colour line      { 0xff26264d };
const juce::Colour text      { 0xffe8f4ff };
const juce::Colour textDim   { 0xff8f95c9 };
const juce::Colour textFaint { 0xff5a5f8f };
const juce::Colour accent    { 0xff3ee8ff };   // cyan
const juce::Colour accent2   { 0xffff4fd8 };   // magenta
const juce::Colour good      { 0xff5bffb0 };

void neonOutline (juce::Graphics&, juce::Rectangle<float> r, float radius, juce::Colour c, float strength = 1.0f);
juce::ColourGradient neonGradient (juce::Rectangle<float> r);
juce::Colour laneColour (int lane);

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float min, float max,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
};

// A tile you can click, or drag straight into Logic as a MIDI file.
class DragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<juce::File()> makeFile;
    std::function<void()> onClick;
    juce::String title, subtitle, badge;
    std::vector<float> shape;
    bool isSelected = false;
    bool solid = false;

    std::function<void (int direction)> onLengthChange;   // optional "-" / "+"
    juce::TextButton lessButton { "-" }, moreButton { "+" };
    juce::ComboBox picker;                                // optional style menu
    bool hasPicker = false;

    DragTile();
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    bool dragStarted = false;
};

class StepGrid : public juce::Component
{
public:
    explicit StepGrid (DrumVaultProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    int page = 0;
    bool followPlayhead = true;

private:
    DrumVaultProcessor& proc;
    juce::Rectangle<float> cellBounds (int row, int step, int rows, int stepsPerBar) const;
};

class PluginWindow : public juce::DocumentWindow
{
public:
    PluginWindow (juce::AudioPluginInstance& inst, std::function<void()> onClose);
    void closeButtonPressed() override { if (closed) closed(); }
private:
    std::function<void()> closed;
};

class ScanWindow : public juce::DocumentWindow
{
public:
    ScanWindow (DrumVaultProcessor& p, std::function<void()> onClose);
    void closeButtonPressed() override;
private:
    DrumVaultProcessor& proc;
    std::function<void()> closed;
};
} // namespace dvui

class DrumVaultEditor : public juce::AudioProcessorEditor,
                        private juce::ChangeListener,
                        private juce::Timer,
                        private juce::ListBoxModel
{
public:
    explicit DrumVaultEditor (DrumVaultProcessor&);
    ~DrumVaultEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;

    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void selectedRowsChanged (int lastRowSelected) override;

    void refreshAll();
    void refreshUpdate();
    void rebuildGrooveList();
    void showLoadMenu (int layer);
    void showTypeMenu (int layer);
    void showPartMenu (int layer);
    void showFoldersMenu();
    void askToSaveKit (int layer);
    void openPluginWindow (int layer);
    void closePluginWindow (int layer);
    void openScanWindow();
    void setParam (const char* id, int index);

    DrumVaultProcessor& proc;
    dvui::LookAndFeel lnf;
    juce::TooltipWindow tooltipWindow { this, 500 };

    // Top bar
    juce::TextButton auditionButton, updateButton;
    juce::SharedResourcePointer<Updater> updater;

    // Kit stack
    struct LayerRow : public juce::Component
    {
        int index = 0;
        juce::String name, info;
        bool isSelected = false, muted = false, loaded = false, missing = false;
        std::function<void()> onSelect;
        juce::TextButton muteButton { "M" }, removeButton { "x" };
        LayerRow();
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseUp (const juce::MouseEvent&) override { if (onSelect) onSelect(); }
    };
    std::array<LayerRow, DrumVaultProcessor::maxLayers> layerRows;
    juce::TextButton addLayerButton { "+ Add layer" };
    juce::TextButton loadButton { "Load" }, openButton { "Open" }, saveButton { "Save" },
                     typeButton, partButton;

    // Lanes
    struct LaneRow : public juce::Component, public juce::SettableTooltipClient
    {
        int lane = 0;
        juce::String laneText, noteText;
        bool learning = false, off = false;
        std::function<void()> onPreview;
        juce::TextButton learnButton { "Learn" }, offButton { "x" };
        LaneRow();
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseUp (const juce::MouseEvent& e) override { if (e.x < getWidth() - 90 && onPreview) onPreview(); }
    };
    std::array<LaneRow, dv::numLanes> laneRows;

    // Grooves
    juce::ComboBox sourceBox, folderBox;
    juce::TextButton foldersButton { "Folders" };
    juce::ListBox grooveList;
    struct Row { bool midi; int builtin; juce::File file; juce::String name, tag; };
    std::vector<Row> rows;
    juce::TextButton variationButton { "New variation" }, resetButton { "Reset" };
    std::array<juce::TextButton, 4> pageButtons;
    std::array<dvui::DragTile, dv::numLevels> levelTiles;
    dvui::StepGrid grid { proc };
    juce::Slider humaniseSlider, swingSlider;
    juce::ComboBox fillBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> humaniseAtt, swingAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fillAtt;

    // Combat flow + footer
    std::array<dvui::DragTile, 4> sectionTiles;
    std::array<juce::TextButton, 5> lengthButtons;
    std::array<juce::TextButton, 3> feelButtons;
    dvui::DragTile dragGrooveTile;

    std::array<std::unique_ptr<dvui::PluginWindow>, DrumVaultProcessor::maxLayers> pluginWindows;
    std::unique_ptr<dvui::ScanWindow> scanWindow;
    std::unique_ptr<juce::FileChooser> chooser;

    double lastBeatShown = -2.0;
    bool showingMidi = false;
    bool fillingList = false;     // the list is being redrawn, not clicked

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumVaultEditor)
};
