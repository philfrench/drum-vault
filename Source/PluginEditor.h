#pragma once
#include "PluginProcessor.h"

namespace dvui
{
// Colours taken from the Drum Vault design.
const juce::Colour bg        { 0xff141518 };
const juce::Colour panel     { 0xff1b1c20 };
const juce::Colour panelDark { 0xff17181b };
const juce::Colour raised    { 0xff232429 };
const juce::Colour selected  { 0xff25211e };
const juce::Colour line      { 0xff2a2c31 };
const juce::Colour text      { 0xffe9e7e2 };
const juce::Colour textDim   { 0xff9a9890 };
const juce::Colour textFaint { 0xff6f6d66 };
const juce::Colour accent    { 0xffe8743b };
const juce::Colour good      { 0xff5fc28a };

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
    bool solid = false;          // the big orange footer button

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
    void openPluginWindow (int slot);
    void closePluginWindow (int slot);
    void openScanWindow();

    DrumVaultProcessor& proc;
    dvui::LookAndFeel lnf;

    // Top bar
    juce::TextButton auditionButton;

    // Kits
    struct KitPanel : public juce::Component
    {
        int slot = 0;
        juce::String title, name, status;
        bool isSelected = false;
        std::function<void()> onSelect;
        juce::TextButton loadButton { "Load" }, openButton { "Open" };
        KitPanel();
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseUp (const juce::MouseEvent&) override { if (onSelect) onSelect(); }
    };
    std::array<KitPanel, DrumVaultProcessor::numSlots> kitPanels;
    juce::ToggleButton layerToggle { "Layer both kits" };

    // Lanes
    struct LaneRow : public juce::Component
    {
        int lane = 0;
        juce::String noteText;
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
