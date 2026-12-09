#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Grooves.h"

// Writes to ~/Library/Application Support/Drum Vault/Drum Vault log.txt, so problems can be traced.
// Never call from the audio thread.
void dvLog (const juce::String& message);

// One kit slot: a hosted drum plugin (Superior Drummer 3, Kontakt...) plus which MIDI note
// each lane triggers on it, and whether it's an orchestral or a drum kit.
struct KitSlot
{
    std::unique_ptr<juce::AudioPluginInstance> instance;
    juce::PluginDescription description;
    dv::Style style = dv::Style::Orchestral;
    std::array<int, dv::numLanes> notes = dv::defaultNotes (dv::Style::Orchestral);
    juce::String kitName;
    juce::AudioBuffer<float> scratch;
    juce::MidiBuffer midi, chunkMidi;
};

class DrumVaultProcessor : public juce::AudioProcessor,
                           public juce::ChangeBroadcaster,
                           private juce::AudioProcessorValueTreeState::Listener,
                           private juce::AsyncUpdater
{
public:
    static constexpr int numSlots = 2;
    static constexpr int numSections = 4; // Explore, Into combat, Combat loop, Out of combat

    DrumVaultProcessor();
    ~DrumVaultProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Drum Vault"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- Used by the editor (message thread) ----
    juce::AudioProcessorValueTreeState params;
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;   // only used off the Mac
    juce::File getSettingsFolder() const;
    void saveKnownPlugins();
    juce::Array<juce::PluginDescription> getInstrumentPlugins() const;

    std::function<void (int slot)> onSlotAboutToChange; // lets the editor close a plugin's window first

    void loadPluginIntoSlot (int slot, const juce::PluginDescription& desc, const juce::MemoryBlock& stateToRestore = {});
    void clearSlot (int slot);
    juce::AudioPluginInstance* getSlotInstance (int slot) const;
    juce::String getSlotName (int slot) const;
    juce::String getSlotStatus (int slot) const { return slotStatus[(size_t) slot]; }

    dv::Style getSlotStyle (int slot) const { return slots[(size_t) slot].style; }
    void setSlotStyle (int slot, dv::Style style);
    dv::Style activeStyle() const { return getSlotStyle (selectedKit); }

    // Saved kits: a drum plugin + the kit chosen inside it + kit type + lanes, recalled in one click.
    juce::File getKitsFolder() const;
    juce::Array<juce::File> getSavedKits() const;
    bool saveKit (int slot, const juce::String& name);
    bool loadKit (int slot, const juce::File& file);
    juce::String getSlotKitName (int slot) const { return slots[(size_t) slot].kitName; }
    void setSlotKitName (int slot, const juce::String& n) { slots[(size_t) slot].kitName = n; }

    int getLaneNote (int slot, int lane) const;
    void setLaneNote (int slot, int lane, int note);
    void previewLane (int slot, int lane);

    int selectedKit = 0;
    bool layerKits = false;
    void selectKit (int k);

    std::atomic<int> learnLane { -1 };
    std::atomic<bool> learnedSomething { false };

    // Grooves
    int grooveIndex = 0;
    dv::Groove currentGroove() const;
    void setGrooveIndex (int index);
    void toggleStep (int lane, int step);   // step counts across all bars of the groove
    void newVariation();
    void resetGroove();

    // Combat sections and their lengths in bars.
    dv::Section playingSection = dv::Section::Groove;
    void setPlayingSection (dv::Section s) { playingSection = s; rebuildSequence(); sendChangeMessage(); }
    int getSectionBars (dv::Section s) const;
    void changeSectionBars (dv::Section s, int direction);

    std::atomic<bool> auditioning { false };
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<double> loopBeat { -1.0 };
    int getLengthBars() const;   // the Length buttons
    int getLoopBars() const;     // what's actually looping now

    dv::PlayOptions currentOptions() const;

    juce::File writeMidiFile (dv::Section section, int levelOverride = -1);

private:
    void parameterChanged (const juce::String& id, float value) override;
    void handleAsyncUpdate() override;
    void rebuildSequence();
    void processHostedPlugins (juce::AudioBuffer<float>& out, int numSamples);

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<KitSlot, numSlots> slots;
    std::array<juce::String, numSlots> slotStatus;
    std::array<int, numSections> sectionBars { 4, 2, 8, 2 };

    // Two locks, so the audio thread never waits:
    //  - instanceLock: held by non-audio threads while they use or replace a hosted plugin
    //    (asking it for its settings, saving a kit, swapping it out).
    //  - audioLock: held only for the instant a plugin pointer is swapped. The audio thread just
    //    tries it and skips a block if it's busy, instead of blocking.
    juce::CriticalSection instanceLock;
    juce::SpinLock audioLock;

    dv::Groove editedGroove;
    bool grooveEdited = false;
    juce::uint32 variationSeed = 1;

    struct Sequence { std::vector<dv::Hit> hits; double lengthBeats = 4.0; };
    std::shared_ptr<const Sequence> sequence;
    juce::SpinLock sequenceLock;

    // Audio-thread state
    double sampleRateHz = 44100.0;
    int blockSize = 512;
    int hostedBlockSize = 2048;   // the biggest block we ever hand to a hosted plugin
    double auditionBeat = 0.0;
    bool wasRunning = false;
    struct PendingOff { int slot, note; double samplesLeft; };
    std::array<PendingOff, 256> pendingOffs {};
    int numPendingOffs = 0;
    std::array<std::atomic<int>, numSlots> previewNote { -1, -1 };

    JUCE_DECLARE_WEAK_REFERENCEABLE (DrumVaultProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumVaultProcessor)
};
