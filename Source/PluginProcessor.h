#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Grooves.h"
#include "MidiLibrary.h"

// Writes to ~/Library/Application Support/Drum Vault/Drum Vault log.txt, so problems can be traced.
// Never call from the audio thread.
void dvLog (const juce::String& message);

// Which groove a layer plays: one of Drum Vault's own, or a MIDI file from your libraries.
struct GrooveRef
{
    int builtin = 0;
    juce::File midiFile;
    bool isMidi() const { return midiFile != juce::File(); }
};

// One layer of the kit stack: a hosted plugin (Superior Drummer 3, Kontakt, a triangle...), what kind
// of kit it is, which note each lane plays on it (-1 = that lane is off), and what it plays.
struct Layer
{
    std::unique_ptr<juce::AudioPluginInstance> instance;
    juce::PluginDescription description;
    juce::String kitName;
    dv::Style style = dv::Style::Orchestral;
    std::array<int, dv::numLanes> notes = dv::defaultNotes (dv::Style::Orchestral);
    bool followMain = true;    // layers after the first: play the main groove, or their own
    bool muted = false;
    GrooveRef groove;
    dv::Groove edited;
    bool grooveEdited = false;
    juce::AudioBuffer<float> scratch;
    juce::MidiBuffer midi, chunkMidi;
    bool paused = false;       // being prepared for new audio settings: don't play it (guarded by audioLock)

    // The plugin this layer is meant to have but hasn't got yet: still loading, or it couldn't load.
    // It's saved with the project in place of the instance, so a kit is never forgotten.
    int loadId = 0;            // 0 = nothing on its way
    bool wanted = false;
    juce::PluginDescription wantedDescription;
    juce::MemoryBlock wantedState;

    Layer() { midi.ensureSize (4096); chunkMidi.ensureSize (4096); }
};

class DrumVaultProcessor : public juce::AudioProcessor,
                           public juce::ChangeBroadcaster,
                           private juce::AudioProcessorValueTreeState::Listener,
                           private juce::AsyncUpdater,
                           private juce::ChangeListener
{
public:
    static constexpr int maxLayers = 6;
    static constexpr int numSections = 4; // Explore, Into combat, Combat loop, Out of combat

    DrumVaultProcessor();
    ~DrumVaultProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void setNonRealtime (bool isNonRealtime) noexcept override;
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
    juce::SharedResourcePointer<MidiLibrary> midiLibrary;
    juce::File getSettingsFolder() const;
    void saveKnownPlugins();
    juce::Array<juce::PluginDescription> getInstrumentPlugins() const;
    static bool looksLikeDrumPlugin (const juce::PluginDescription& d);

    std::function<void (int layer)> onLayerAboutToChange; // lets the editor close a plugin's window first

    // The kit stack
    int getNumLayers() const { return numLayers; }
    int addLayer();                    // returns the new layer's index, or -1 if the stack is full
    void removeLayer (int layer);
    const Layer& layer (int i) const { return layers[(size_t) i]; }
    int selectedLayer = 0;
    void selectLayer (int i);

    void loadPluginIntoLayer (int layer, const juce::PluginDescription& desc, const juce::MemoryBlock& stateToRestore = {});
    void clearLayer (int layer);
    bool canRetryLoad (int layer) const { const auto& l = layers[(size_t) layer]; return l.wanted && l.loadId == 0; }
    void retryLoad (int layer);
    juce::AudioPluginInstance* getLayerInstance (int layer) const;
    juce::String getLayerName (int layer) const;
    juce::String getLayerStatus (int layer) const { return layerStatus[(size_t) layer]; }
    void setLayerStyle (int layer, dv::Style style);
    void setLayerFollowMain (int layer, bool follow);
    void setLayerMuted (int layer, bool muted);
    void setLayerKitName (int layer, const juce::String& name) { layers[(size_t) layer].kitName = name; }
    dv::Style activeStyle() const { return layers[(size_t) grooveOwner()].style; }   // style of the groove being shown

    // Saved kits: a plugin + the kit chosen inside it + kit type + lanes, recalled in one click.
    juce::File getKitsFolder() const;
    juce::Array<juce::File> getSavedKits() const;
    static dv::Style savedKitStyle (const juce::File& f);
    bool saveKit (int layer, const juce::String& name);
    bool loadKit (int layer, const juce::File& file);

    int getLaneNote (int layer, int lane) const;
    void setLaneNote (int layer, int lane, int note);   // -1 = off
    void previewLane (int layer, int lane);

    std::atomic<int> learnLane { -1 };
    std::atomic<bool> learnedSomething { false };

    // Grooves (for the selected layer; a layer that follows the main groove shows the main one)
    int grooveOwner() const;           // the layer whose groove the selected layer plays
    dv::Groove grooveFor (int layer) const;
    dv::Groove currentGroove() const { return grooveFor (selectedLayer); }
    GrooveRef currentGrooveRef() const { return layers[(size_t) grooveOwner()].groove; }
    void chooseBuiltinGroove (int index);
    void chooseMidiGroove (const juce::File& file);
    void toggleStep (int lane, int step);
    void newVariation();
    void resetGroove();

    // Combat sections
    dv::Section playingSection = dv::Section::Groove;
    void setPlayingSection (dv::Section s) { playingSection = s; rebuildSequence(); sendChangeMessage(); }
    int getSectionBars (dv::Section s) const;
    void changeSectionBars (dv::Section s, int direction);
    int intoStyle = 0, outStyle = 0;
    void setIntoStyle (int s) { intoStyle = s; rebuildSequence(); sendChangeMessage(); }
    void setOutStyle (int s)  { outStyle = s;  rebuildSequence(); sendChangeMessage(); }

    std::atomic<bool> auditioning { false };
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<double> loopBeat { -1.0 };
    int getLengthBars() const;
    int getLoopBars() const;
    dv::Feel getFeel() const;

    dv::PlayOptions currentOptions() const;

    // MIDI for dragging into Logic: the selected layer's part, with its own notes.
    juce::File writeMidiFile (dv::Section section, int levelOverride = -1);

private:
    void parameterChanged (const juce::String& id, float value) override;
    void handleAsyncUpdate() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void rebuildSequence();
    void processHostedPlugins (juce::AudioBuffer<float>& out, int numSamples);
    void prepareLayer (Layer& l);
    int requestLoad (int layer, const juce::PluginDescription& desc, const juce::MemoryBlock& state);
    void startLoad (int loadId);
    void finishLoad (int loadId, std::unique_ptr<juce::AudioPluginInstance> inst, const juce::String& error);
    int layerForLoad (int loadId) const;
    void askForState (const Layer& l, juce::MemoryBlock& state);
    int noteFor (int layer, const dv::Hit& h, bool fromMainGroove) const;
    std::vector<dv::Hit> renderLayer (int layer, dv::Section s, const dv::PlayOptions& o, int bars) const;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<Layer, maxLayers> layers;
    int numLayers = 1;
    std::array<juce::String, maxLayers> layerStatus;
    std::array<int, numSections> sectionBars { 4, 2, 8, 2 };
    juce::uint32 variationSeed = 1;

    // A cache of MIDI-file grooves already read from disk.
    mutable std::map<juce::String, dv::Groove> midiCache;

    // Two locks, so the audio thread never waits:
    //  - instanceLock: held by non-audio threads while they use or replace a hosted plugin.
    //  - audioLock: held only for the instant plugins are swapped. The audio thread just tries it,
    //    and skips a block if it's busy rather than blocking.
    juce::CriticalSection instanceLock;
    juce::SpinLock audioLock;

    struct SeqHit { double beat; int layer; int note; float velocity; };
    struct Sequence { std::vector<SeqHit> hits; double lengthBeats = 4.0; };
    std::shared_ptr<const Sequence> sequence;                 // newest (message thread writes)
    std::shared_ptr<const Sequence> playingSequence;          // what the audio thread is using
    std::vector<std::shared_ptr<const Sequence>> retired;     // freed on the message thread, never the audio one
    juce::SpinLock sequenceLock;

    int nextLoadId = 1;
    int askingForState = 0;    // > 0 while a hosted plugin is busy giving us its settings

    // Audio-thread state
    double sampleRateHz = 44100.0;
    int hostedBlockSize = 512;
    double auditionBeat = 0.0;
    bool wasRunning = false;
    struct PendingOff { int layer, note; double samplesLeft; };
    std::array<PendingOff, 512> pendingOffs {};
    int numPendingOffs = 0;
    std::array<std::atomic<int>, maxLayers> previewNote { -1, -1, -1, -1, -1, -1 };

    JUCE_DECLARE_WEAK_REFERENCEABLE (DrumVaultProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumVaultProcessor)
};
