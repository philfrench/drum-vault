#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Grooves.h"

// One kit slot: a hosted drum plugin (Superior Drummer 3, Kontakt...) plus which
// MIDI note each Drum Vault lane triggers on it.
struct KitSlot
{
    std::unique_ptr<juce::AudioPluginInstance> instance;
    juce::PluginDescription description;
    std::array<int, dv::numLanes> notes { 36, 45, 38, 37, 49, 51 }; // General MIDI-ish defaults
    juce::AudioBuffer<float> scratch;
    juce::MidiBuffer midi;

    bool isLoaded() const { return instance != nullptr; }
    juce::String displayName() const { return instance ? description.name : juce::String ("Empty"); }
};

class DrumVaultProcessor : public juce::AudioProcessor,
                           public juce::ChangeBroadcaster,
                           private juce::AudioProcessorValueTreeState::Listener,
                           private juce::AsyncUpdater
{
public:
    static constexpr int numSlots = 2;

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
    juce::KnownPluginList knownPlugins;
    juce::File getSettingsFolder() const;
    void saveKnownPlugins();
    juce::Array<juce::PluginDescription> getInstrumentPlugins() const;

    // Set by the editor so it can close a plugin's window before that plugin is swapped out.
    std::function<void (int slot)> onSlotAboutToChange;

    void loadPluginIntoSlot (int slot, const juce::PluginDescription& desc, const juce::MemoryBlock& stateToRestore = {});
    void clearSlot (int slot);
    juce::AudioPluginInstance* getSlotInstance (int slot) const;
    juce::String getSlotName (int slot) const;
    juce::String getSlotStatus (int slot) const { return slotStatus[(size_t) slot]; }
    // Saved kits: a drum plugin + the kit chosen inside it + the lanes, recalled in one click.
    juce::File getKitsFolder() const;
    juce::Array<juce::File> getSavedKits() const;
    bool saveKit (int slot, const juce::String& name);
    bool loadKit (int slot, const juce::File& file);
    juce::String getSlotKitName (int slot) const { return slotKitName[(size_t) slot]; }
    void setSlotKitName (int slot, const juce::String& n) { slotKitName[(size_t) slot] = n; }

    int getLaneNote (int slot, int lane) const;
    void setLaneNote (int slot, int lane, int note);
    void previewLane (int slot, int lane);

    int selectedKit = 0;
    bool layerKits = false;
    void selectKit (int k) { selectedKit = juce::jlimit (0, numSlots - 1, k); sendChangeMessage(); }

    // Learn: the next note you play on your keyboard is assigned to this lane.
    std::atomic<int> learnLane { -1 };
    std::atomic<bool> learnedSomething { false };

    // Grooves
    int grooveIndex = 0;
    dv::Groove currentGroove() const;
    void setGrooveIndex (int index);
    void toggleStep (int lane, int step);
    void newVariation();
    void resetGroove();

    // What is playing: the groove or one of the combat sections.
    dv::Section playingSection = dv::Section::Groove;
    void setPlayingSection (dv::Section s) { playingSection = s; rebuildSequence(); sendChangeMessage(); }

    std::atomic<bool> auditioning { false };
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<double> loopBeat { -1.0 };   // where the playhead is inside the loop, for the grid
    int getLoopBars() const;

    dv::PlayOptions currentOptions() const;
    int getDragBars() const;

    // Writes a temporary .mid file for dragging into Logic. levelOverride < 0 = use current level.
    juce::File writeMidiFile (dv::Section section, int levelOverride = -1, int barsOverride = -1);

private:
    void parameterChanged (const juce::String& id, float value) override;
    void handleAsyncUpdate() override;
    void rebuildSequence();
    void sendAllNotesOff();

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<KitSlot, numSlots> slots;
    std::array<juce::String, numSlots> slotStatus;
    std::array<juce::String, numSlots> slotKitName;
    juce::CriticalSection slotLock;   // held while the audio thread uses the hosted plugins

    dv::Groove editedGroove;
    bool grooveEdited = false;
    juce::uint32 variationSeed = 1;

    // The loop the audio thread plays, rebuilt on the message thread.
    struct Sequence { std::vector<dv::Hit> hits; double lengthBeats = 4.0; };
    std::shared_ptr<const Sequence> sequence;
    juce::SpinLock sequenceLock;

    // Audio-thread state
    double sampleRateHz = 44100.0;
    int blockSize = 512;
    double auditionBeat = 0.0;
    bool wasRunning = false;
    struct PendingOff { int slot, note; double samplesLeft; };
    std::array<PendingOff, 256> pendingOffs {};
    int numPendingOffs = 0;
    std::array<std::atomic<int>, numSlots> previewNote { -1, -1 };

    JUCE_DECLARE_WEAK_REFERENCEABLE (DrumVaultProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumVaultProcessor)
};
