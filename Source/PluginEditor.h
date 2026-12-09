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

// A neon outline with a soft glow, drawn inside r.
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
};

// A tile you can click, or drag straight into Logic as a MIDI file.
class DragTile : public juce::Component
{
public:
    std::function<juce::File()> makeFile;
    std::function<void()> onClick;
    juce::String title, subtitle, badge;
    std::vector<float> shape;   // little bar graph, 0..1
    bool isSelected = false;
    bool solid = false;          // the big gradient footer button

    // Optional "-" / "+" buttons to change the length (combat sections).
    std::function<void (int direction)> onLengthChange;
    juce::TextButton lessButton { "-" }, moreButton { "+" };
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

    int page = 0;              // which bar of a multi-bar groove is shown
    bool followPlayhead = true;

private:
    DrumVaultProcessor& proc;
    juce::Rectangle<float> cellBounds (int lane, int step) const;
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
    void showLoadMenu (int slot);
    void askToSaveKit (int slot);
    void openPluginWindow (int slot);
    void closePluginWindow (int slot);
    void openScanWindow();

    DrumVaultProcessor& proc;
    dvui::LookAndFeel lnf;
    juce::TooltipWindow tooltipWindow { this, 500 };

    // Top bar
    juce::TextButton auditionButton, updateButton;
    juce::SharedResourcePointer<Updater> updater;
    void refreshUpdate();

    // Kits
    struct KitPanel : public juce::Component
    {
        int slot = 0;
        juce::String title, name, status;
        bool isSelected = false;
        std::function<void()> onSelect;
        juce::TextButton loadButton { "Load" }, openButton { "Open" }, saveButton { "Save" }, typeButton;
        KitPanel();
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseUp (const juce::MouseEvent&) override { if (onSelect) onSelect(); }
    };
    std::array<KitPanel, DrumVaultProcessor::numSlots> kitPanels;
    juce::ToggleButton layerToggle { "Layer both kits" };

    // Lanes
    struct LaneRow : public juce::Component, public juce::SettableTooltipClient
    {
        int lane = 0;
        juce::String laneText, noteText;
        bool learning = false;
        std::function<void()> onPreview;
        juce::TextButton learnButton { "Learn" };
        LaneRow();
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseUp (const juce::MouseEvent& e) override { if (e.x < getWidth() - 70 && onPreview) onPreview(); }
    };
    std::array<LaneRow, dv::numLanes> laneRows;

    // Grooves
    juce::ListBox grooveList;
    juce::TextButton variationButton { "New variation" }, resetButton { "Reset" };
    std::array<juce::TextButton, 4> pageButtons;
    std::vector<int> visibleGrooves;   // library indexes shown in the list (the kit type's grooves)
    void showTypeMenu (int slot);
    std::array<dvui::DragTile, dv::numLevels> levelTiles;
    dvui::StepGrid grid { proc };
    juce::Slider humaniseSlider, swingSlider;
    juce::ComboBox fillBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> humaniseAtt, swingAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fillAtt;

    // Combat flow + footer
    std::array<dvui::DragTile, 4> sectionTiles;
    std::array<juce::TextButton, 4> lengthButtons;
    dvui::DragTile dragGrooveTile;

    std::array<std::unique_ptr<dvui::PluginWindow>, DrumVaultProcessor::numSlots> pluginWindows;
    std::unique_ptr<dvui::ScanWindow> scanWindow;

    juce::Rectangle<int> grooveHeaderArea, combatHeaderArea;
    double lastBeatShown = -2.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumVaultEditor)
};
