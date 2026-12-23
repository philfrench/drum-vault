#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AUList.h"
#include "Updater.h"

using namespace juce;

static const StringArray fillChoices   { "Off", "1 bar", "2 bars", "4 bars", "8 bars" };
static const StringArray lengthChoices { "1 bar", "2 bars", "4 bars", "8 bars", "16 bars" };
static const StringArray feelChoices   { "Half time", "Normal", "Double time" };

static File settingsFolder()
{
   #if JUCE_MAC
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Application Support/Drum Vault");
   #else
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Drum Vault");
   #endif
    f.createDirectory();
    return f;
}

void dvLog (const String& message)
{
    static CriticalSection cs;
    static bool started = false;
    const ScopedLock sl (cs);

    auto file = settingsFolder().getChildFile ("Drum Vault log.txt");
    if (! started)
    {
        started = true;
        if (file.getSize() > 512 * 1024)
            file.deleteFile();
        file.appendText ("\n---- Drum Vault " + Updater::currentVersion() + " ----\n");
    }

    file.appendText (Time::getCurrentTime().formatted ("%Y-%m-%d %H:%M:%S  ")
                     + (MessageManager::existsAndIsCurrentThread() ? "" : "[other thread] ") + message + "\n");
}

AudioProcessorValueTreeState::ParameterLayout DrumVaultProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterInt>   (ParameterID { "level", 1 }, "Intensity", 0, dv::numLevels - 1, 3,
                                                  AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return String (dv::levelName (v)); })));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "humanise", 1 }, "Humanise", 0.0f, 1.0f, 0.25f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "swing", 1 }, "Swing", 0.0f, 1.0f, 0.0f));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "fillEvery", 1 }, "Fill every", fillChoices, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "length", 2 }, "Length", lengthChoices, 2));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "feel", 1 }, "Feel", feelChoices, 1));
    return l;
}

static const char* paramIds[] = { "level", "humanise", "swing", "fillEvery", "length", "feel" };

DrumVaultProcessor::DrumVaultProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "params", createLayout())
{
    formatManager.addDefaultFormats();

    if (auto xml = parseXML (getSettingsFolder().getChildFile ("KnownPlugins.xml")))
        knownPlugins.recreateFromXml (*xml);

    for (auto id : paramIds)
        params.addParameterListener (id, this);
    midiLibrary->addChangeListener (this);

    layers[0].groove.builtin = dv::firstGrooveOfStyle (dv::Style::Orchestral);
    dvLog ("Drum Vault started (version " + Updater::currentVersion() + ")");
    rebuildSequence();
}

DrumVaultProcessor::~DrumVaultProcessor()
{
    cancelPendingUpdate();
    midiLibrary->removeChangeListener (this);
    for (auto id : paramIds)
        params.removeParameterListener (id, this);

    const ScopedLock il (instanceLock);
    const SpinLock::ScopedLockType al (audioLock);
    for (auto& l : layers)
        l.instance.reset();
}

File DrumVaultProcessor::getSettingsFolder() const { return settingsFolder(); }

void DrumVaultProcessor::saveKnownPlugins()
{
    if (auto xml = knownPlugins.createXml())
        xml->writeTo (getSettingsFolder().getChildFile ("KnownPlugins.xml"));
}

Array<PluginDescription> DrumVaultProcessor::getInstrumentPlugins() const
{
   #if JUCE_MAC
    return listInstrumentAudioUnits();
   #else
    Array<PluginDescription> out;
    for (auto& d : knownPlugins.getTypes())
        if (d.isInstrument && d.name != "Drum Vault")
            out.add (d);
    return out;
   #endif
}

bool DrumVaultProcessor::looksLikeDrumPlugin (const PluginDescription& d)
{
    static const StringArray words { "drum", "perc", "kit", "kontakt", "battery", "superior", "ezdrummer", "toontrack",
                                     "bfd", "ssd", "slate", "addictive", "xln", "abbey", "taiko", "strike", "storm",
                                     "opus", "eastwest", "east west", "groove agent", "damage", "heavyocity", "spitfire",
                                     "drummer", "getgood", "mt power", "ujam", "beat", "rhythm", "maschine", "sitala",
                                     "8dio", "cinesamples", "orchestral tools", "sine", "native instruments" };
    const auto text = (d.name + " " + d.manufacturerName + " " + d.descriptiveName).toLowerCase();
    for (auto& w : words)
        if (text.contains (w))
            return true;
    return false;
}

//==============================================================================
void DrumVaultProcessor::prepareLayer (Layer& l)
{
    if (l.instance == nullptr)
        return;
    l.instance->setRateAndBufferSizeDetails (sampleRateHz, hostedBlockSize);
    l.instance->prepareToPlay (sampleRateHz, hostedBlockSize);

    AudioBuffer<float> scratch (jmax (2, l.instance->getTotalNumInputChannels(), l.instance->getTotalNumOutputChannels()), hostedBlockSize);
    const SpinLock::ScopedLockType al (audioLock);
    std::swap (l.scratch, scratch);
}

void DrumVaultProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    dvLog ("prepareToPlay " + String (sampleRate) + " Hz, block " + String (samplesPerBlock));

    // Audio can still be running when the settings change. Pause the kits first, so nothing is
    // played through a plugin or a buffer that's half way through changing.
    const ScopedLock il (instanceLock);
    {
        const SpinLock::ScopedLockType al (audioLock);
        sampleRateHz = sampleRate;
        hostedBlockSize = jmax (64, samplesPerBlock);
        numPendingOffs = 0;
        for (auto& l : layers) l.paused = true;
    }
    for (auto& l : layers)
        prepareLayer (l);

    const SpinLock::ScopedLockType al (audioLock);
    for (auto& l : layers) l.paused = false;
}

void DrumVaultProcessor::setNonRealtime (bool offline) noexcept
{
    // Bouncing: sample players need to know, so they wait for their samples instead of dropping them.
    AudioProcessor::setNonRealtime (offline);
    const ScopedLock il (instanceLock);
    for (auto& l : layers)
        if (l.instance != nullptr)
            l.instance->setNonRealtime (offline);
}

void DrumVaultProcessor::releaseResources()
{
    const ScopedLock il (instanceLock);
    {
        const SpinLock::ScopedLockType al (audioLock);
        for (auto& l : layers) l.paused = true;      // until the next prepareToPlay
    }
    for (auto& l : layers)
        if (l.instance != nullptr)
            l.instance->releaseResources();
}

bool DrumVaultProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

int DrumVaultProcessor::getLengthBars() const
{
    const int lengths[] = { 1, 2, 4, 8, 16 };
    return lengths[jlimit (0, 4, (int) params.getRawParameterValue ("length")->load())];
}

dv::Feel DrumVaultProcessor::getFeel() const
{
    return (dv::Feel) jlimit (0, 2, (int) params.getRawParameterValue ("feel")->load());
}

int DrumVaultProcessor::getSectionBars (dv::Section s) const
{
    const int i = (int) s - 1;
    return isPositiveAndBelow (i, numSections) ? sectionBars[(size_t) i] : getLengthBars();
}

void DrumVaultProcessor::changeSectionBars (dv::Section s, int direction)
{
    static const int choices[] = { 1, 2, 3, 4, 6, 8, 12, 16 };
    const int i = (int) s - 1;
    if (! isPositiveAndBelow (i, numSections))
        return;

    int idx = 0;
    while (idx < 7 && choices[idx] < sectionBars[(size_t) i]) ++idx;
    sectionBars[(size_t) i] = choices[jlimit (0, 7, idx + (direction > 0 ? 1 : -1))];
    rebuildSequence();
    sendChangeMessage();
}

int DrumVaultProcessor::getLoopBars() const
{
    return playingSection == dv::Section::Groove ? dv::grooveLoopBars (grooveFor (0), getLengthBars())
                                                 : getSectionBars (playingSection);
}

dv::PlayOptions DrumVaultProcessor::currentOptions() const
{
    const int fills[] = { 0, 1, 2, 4, 8 };
    dv::PlayOptions o;
    o.level = (int) params.getRawParameterValue ("level")->load();
    o.humanise = params.getRawParameterValue ("humanise")->load();
    o.swing = params.getRawParameterValue ("swing")->load();
    o.fillEvery = fills[jlimit (0, 4, (int) params.getRawParameterValue ("fillEvery")->load())];
    o.feel = getFeel();
    o.intoStyle = intoStyle;
    o.outStyle = outStyle;
    o.seed = variationSeed;
    return o;
}

//==============================================================================
int DrumVaultProcessor::grooveOwner() const
{
    return (selectedLayer == 0 || layers[(size_t) selectedLayer].followMain) ? 0 : selectedLayer;
}

dv::Groove DrumVaultProcessor::grooveFor (int layerIndex) const
{
    const int owner = (layerIndex == 0 || layers[(size_t) layerIndex].followMain) ? 0 : layerIndex;
    const auto& l = layers[(size_t) owner];

    if (l.grooveEdited)
        return l.edited;

    if (l.groove.isMidi())
    {
        const auto key = l.groove.midiFile.getFullPathName() + "|" + String ((int) l.style);
        auto it = midiCache.find (key);
        if (it != midiCache.end())
            return it->second;

        dv::Groove g;
        if (MidiLibrary::loadGroove (l.groove.midiFile, l.style, g))
        {
            if (midiCache.size() > 200) midiCache.clear();
            midiCache[key] = g;
            return g;
        }
    }

    const auto& lib = dv::grooveLibrary();
    return lib[(size_t) jlimit (0, (int) lib.size() - 1, l.groove.builtin)];
}

static int takeOwnership (std::array<Layer, DrumVaultProcessor::maxLayers>& layers, int selected)
{
    if (selected > 0 && layers[(size_t) selected].followMain)
        layers[(size_t) selected].followMain = false;
    return selected;
}

void DrumVaultProcessor::chooseBuiltinGroove (int index)
{
    auto& l = layers[(size_t) takeOwnership (layers, selectedLayer)];
    l.groove = { jlimit (0, (int) dv::grooveLibrary().size() - 1, index), {} };
    l.grooveEdited = false;
    playingSection = dv::Section::Groove;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::chooseMidiGroove (const File& file)
{
    auto& l = layers[(size_t) takeOwnership (layers, selectedLayer)];
    l.groove = { l.groove.builtin, file };
    l.grooveEdited = false;
    playingSection = dv::Section::Groove;
    dvLog ("Chose MIDI groove " + file.getFullPathName());
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::toggleStep (int lane, int step)
{
    auto& l = layers[(size_t) grooveOwner()];
    auto g = grooveFor (grooveOwner());
    if (g.isMidi())
        return;

    auto row = g.lanes[(size_t) lane].paddedRight ('.', g.steps());
    if (! isPositiveAndBelow (step, row.length()))
        return;

    const auto ch = row[step];
    const juce_wchar next = ch == '.' ? 'X' : (ch == 'X' ? 'x' : '.');
    g.lanes[(size_t) lane] = row.substring (0, step) + String::charToString (next) + row.substring (step + 1);
    l.edited = g;
    l.grooveEdited = true;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::newVariation()
{
    auto& l = layers[(size_t) grooveOwner()];
    if (l.groove.isMidi())
        return;
    variationSeed = (uint32) Random::getSystemRandom().nextInt (1 << 30) + 1;
    const auto& lib = dv::grooveLibrary();
    l.edited = dv::makeVariation (lib[(size_t) jlimit (0, (int) lib.size() - 1, l.groove.builtin)], variationSeed);
    l.grooveEdited = true;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::resetGroove()
{
    layers[(size_t) grooveOwner()].grooveEdited = false;
    variationSeed = 1;
    rebuildSequence();
    sendChangeMessage();
}

//==============================================================================
void DrumVaultProcessor::selectLayer (int i)
{
    selectedLayer = jlimit (0, numLayers - 1, i);
    learnLane = -1;
    sendChangeMessage();
}

int DrumVaultProcessor::addLayer()
{
    if (numLayers >= maxLayers)
        return -1;

    const int i = numLayers;
    {
        const ScopedLock il (instanceLock);
        const SpinLock::ScopedLockType al (audioLock);
        auto& l = layers[(size_t) i];
        l = Layer();
        l.style = layers[0].style;
        l.notes.fill (-1);       // nothing plays until you Learn which lanes this layer should play
        l.groove.builtin = dv::firstGrooveOfStyle (l.style);
        layerStatus[(size_t) i] = {};
        numLayers++;
    }
    dvLog ("Added layer " + String (i + 1));
    selectLayer (i);
    rebuildSequence();
    return i;
}

void DrumVaultProcessor::removeLayer (int index)
{
    if (! isPositiveAndBelow (index, numLayers))
        return;

    if (numLayers == 1)
    {
        clearLayer (0);
        return;
    }

    if (onLayerAboutToChange)
        for (int i = index; i < numLayers; ++i)
            onLayerAboutToChange (i);

    std::unique_ptr<AudioPluginInstance> old;
    {
        const ScopedLock il (instanceLock);
        const SpinLock::ScopedLockType al (audioLock);
        old = std::move (layers[(size_t) index].instance);
        for (int j = index; j < numLayers - 1; ++j)
        {
            layers[(size_t) j] = std::move (layers[(size_t) j + 1]);
            layerStatus[(size_t) j] = layerStatus[(size_t) j + 1];
        }
        layers[(size_t) numLayers - 1] = Layer();
        layerStatus[(size_t) numLayers - 1] = {};
        numLayers--;
        if (index == 0)
            layers[0].followMain = false;  // the new first layer is the main one

        // Notes still sounding on the other layers keep their note-offs (their layer may have moved up).
        for (int i = 0; i < numPendingOffs;)
        {
            auto& o = pendingOffs[(size_t) i];
            if (o.layer == index) { o = pendingOffs[(size_t) --numPendingOffs]; continue; }
            if (o.layer > index) --o.layer;
            ++i;
        }
        selectedLayer = jlimit (0, numLayers - 1, selectedLayer);
    }
    old.reset();
    dvLog ("Removed layer " + String (index + 1));
    selectLayer (jmin (selectedLayer, numLayers - 1));
    rebuildSequence();
}

void DrumVaultProcessor::setLayerStyle (int i, dv::Style style)
{
    auto& l = layers[(size_t) i];
    if (l.notes == dv::defaultNotes (l.style))
        l.notes = dv::defaultNotes (style);
    l.style = style;

    if (! l.groove.isMidi() && dv::grooveLibrary()[(size_t) l.groove.builtin].style != style)
    {
        l.groove.builtin = dv::firstGrooveOfStyle (style);
        l.grooveEdited = false;
    }
    midiCache.clear();
    dvLog ("Layer " + String (i + 1) + " set to " + dv::styleName (style));
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::setLayerFollowMain (int i, bool follow)
{
    if (i == 0) return;
    layers[(size_t) i].followMain = follow;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::setLayerMuted (int i, bool muted)
{
    layers[(size_t) i].muted = muted;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::parameterChanged (const String&, float)
{
    triggerAsyncUpdate(); // may be called from the audio thread (automation)
}

void DrumVaultProcessor::handleAsyncUpdate()
{
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::changeListenerCallback (ChangeBroadcaster*)
{
    sendChangeMessage(); // the MIDI library finished scanning
}

int DrumVaultProcessor::noteFor (int layerIndex, const dv::Hit& h, bool fromMainGroove) const
{
    const auto& l = layers[(size_t) layerIndex];
    if (h.note < 0)
        return l.notes[(size_t) jlimit (0, dv::numLanes - 1, h.lane)];

    if (! fromMainGroove || layerIndex == 0)
        return h.note;   // a MIDI groove's own note, on the kit it came from

    // A MIDI groove on the main kit, followed by another layer: translate through the lanes.
    for (int lane = 0; lane < dv::numLanes; ++lane)
        if (layers[0].notes[(size_t) lane] == h.note)
            return l.notes[(size_t) lane];
    return -1;
}

void DrumVaultProcessor::rebuildSequence()
{
    auto seq = std::make_shared<Sequence>();
    const int bars = getLoopBars();
    const auto opts = currentOptions();
    seq->lengthBeats = bars * 4.0;

    const auto mainHits = dv::renderSection (playingSection, grooveFor (0), opts, bars);

    for (int i = 0; i < numLayers; ++i)
    {
        const auto& l = layers[(size_t) i];
        if (l.muted)
            continue;

        const bool viaMain = i == 0 || l.followMain;
        const auto own = viaMain ? std::vector<dv::Hit>() : dv::renderSection (playingSection, grooveFor (i), opts, bars);

        for (auto& h : (viaMain ? mainHits : own))
        {
            if (h.beat < 0.0 || h.beat >= seq->lengthBeats)
                continue;
            const int note = noteFor (i, h, viaMain);
            if (note >= 0)
                seq->hits.push_back ({ h.beat, i, note, h.velocity });
        }
    }

    std::sort (seq->hits.begin(), seq->hits.end(), [] (const SeqHit& a, const SeqHit& b) { return a.beat < b.beat; });

    {
        const SpinLock::ScopedLockType sl (sequenceLock);
        retired.push_back (std::move (sequence));
        sequence = std::move (seq);
    }
    // Anything only we still hold can go now.
    retired.erase (std::remove_if (retired.begin(), retired.end(), [] (auto& r) { return r == nullptr || r.use_count() == 1; }), retired.end());
}

//==============================================================================
int DrumVaultProcessor::getLaneNote (int i, int lane) const { return layers[(size_t) i].notes[(size_t) lane]; }

void DrumVaultProcessor::setLaneNote (int i, int lane, int note)
{
    layers[(size_t) i].notes[(size_t) lane] = note < 0 ? -1 : jlimit (0, 127, note);
}

void DrumVaultProcessor::previewLane (int i, int lane)
{
    const int n = getLaneNote (i, lane);
    if (n >= 0)
        previewNote[(size_t) i] = n;
}

AudioPluginInstance* DrumVaultProcessor::getLayerInstance (int i) const { return layers[(size_t) i].instance.get(); }

String DrumVaultProcessor::getLayerName (int i) const
{
    const auto& l = layers[(size_t) i];
    if (l.instance == nullptr && ! l.wanted) return "Empty";
    if (l.kitName.isNotEmpty()) return l.kitName;
    return l.wanted ? l.wantedDescription.name : l.description.name;
}

void DrumVaultProcessor::loadPluginIntoLayer (int index, const PluginDescription& desc, const MemoryBlock& stateToRestore)
{
    startLoad (requestLoad (index, desc, stateToRestore));
}

// Loading takes a moment (seconds, for big sample players), and anything can happen meanwhile: the
// project is saved, layers move, another plugin is picked. So each load has a ticket that lives in
// its layer. A finished plugin goes to whichever layer holds its ticket, or nowhere.
int DrumVaultProcessor::requestLoad (int index, const PluginDescription& desc, const MemoryBlock& state)
{
    auto& l = layers[(size_t) index];
    l.loadId = nextLoadId++;
    l.wanted = true;
    l.wantedDescription = desc;
    l.wantedState = state;
    layerStatus[(size_t) index] = "Loading " + desc.name + "...";
    return l.loadId;
}

int DrumVaultProcessor::layerForLoad (int loadId) const
{
    for (int i = 0; i < numLayers; ++i)
        if (loadId != 0 && layers[(size_t) i].loadId == loadId)
            return i;
    return -1;
}

void DrumVaultProcessor::startLoad (int loadId)
{
    const int index = layerForLoad (loadId);
    if (index < 0)
        return;

    const auto desc = layers[(size_t) index].wantedDescription;
    dvLog ("Loading " + desc.name + " (" + desc.fileOrIdentifier + ") into layer " + String (index + 1));
    sendChangeMessage();

    WeakReference<DrumVaultProcessor> weakThis (this);
    formatManager.createPluginInstanceAsync (desc, sampleRateHz, hostedBlockSize,
        [weakThis, loadId] (std::unique_ptr<AudioPluginInstance> inst, const String& error)
        {
            if (auto* self = weakThis.get())
                self->finishLoad (loadId, std::move (inst), error);
        });
}

void DrumVaultProcessor::finishLoad (int loadId, std::unique_ptr<AudioPluginInstance> inst, const String& error)
{
    if (askingForState > 0)
    {
        // A plugin is in the middle of handing over its settings: don't change the stack under it.
        auto held = std::make_shared<std::unique_ptr<AudioPluginInstance>> (std::move (inst));
        Timer::callAfterDelay (20, [weakThis = WeakReference<DrumVaultProcessor> (this), loadId, held, error]
        {
            if (auto* self = weakThis.get())
                self->finishLoad (loadId, std::move (*held), error);
        });
        return;
    }

    int index = layerForLoad (loadId);
    if (index < 0)
    {
        dvLog ("A plugin finished loading but isn't wanted any more; closing it");
        return;
    }

    const auto desc = layers[(size_t) index].wantedDescription;

    if (inst == nullptr)
    {
        auto& l = layers[(size_t) index];
        l.loadId = 0;
        if (l.instance != nullptr)      // what was there before is still there, so carry on with it
        {
            l.wanted = false;
            l.wantedState.reset();
        }
        layerStatus[(size_t) index] = "Couldn't load " + desc.name + ": " + error;
        dvLog ("Load failed: " + error);
        sendChangeMessage();
        return;
    }

    inst->enableAllBuses();
    inst->setNonRealtime (isNonRealtime());
    inst->setRateAndBufferSizeDetails (sampleRateHz, hostedBlockSize);
    inst->prepareToPlay (sampleRateHz, hostedBlockSize);

    const auto state = layers[(size_t) index].wantedState;
    if (state.getSize() > 0)
    {
        dvLog ("Restoring " + desc.name + " settings (" + String ((int) state.getSize()) + " bytes)");
        inst->setStateInformation (state.getData(), (int) state.getSize());
    }

    index = layerForLoad (loadId);      // restoring can take a while too
    if (index < 0)
        return;

    if (onLayerAboutToChange)
        onLayerAboutToChange (index);

    const int channels = jmax (2, inst->getTotalNumInputChannels(), inst->getTotalNumOutputChannels());
    AudioBuffer<float> scratch (channels, hostedBlockSize);
    std::unique_ptr<AudioPluginInstance> old;
    {
        const ScopedLock il (instanceLock);
        const SpinLock::ScopedLockType al (audioLock);
        auto& l = layers[(size_t) index];
        old = std::move (l.instance);
        std::swap (l.scratch, scratch);
        l.instance = std::move (inst);
        l.paused = false;
        l.description = desc;
        l.loadId = 0;
        l.wanted = false;
    }
    layers[(size_t) index].wantedState.reset();

    if (old != nullptr)
    {
        old->releaseResources();
        old.reset();
    }

    layerStatus[(size_t) index] = {};
    dvLog ("Loaded " + desc.name + " with " + String (channels) + " channels");
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::retryLoad (int index)
{
    if (! canRetryLoad (index))
        return;
    const auto& l = layers[(size_t) index];
    const auto desc = l.wantedDescription;
    const auto state = l.wantedState;
    loadPluginIntoLayer (index, desc, state);
}

// Call with instanceLock held.
void DrumVaultProcessor::askForState (const Layer& l, MemoryBlock& state)
{
    const ScopedValueSetter<int> busy (askingForState, askingForState + 1);
    l.instance->getStateInformation (state);
}

void DrumVaultProcessor::clearLayer (int i)
{
    if (onLayerAboutToChange)
        onLayerAboutToChange (i);

    std::unique_ptr<AudioPluginInstance> old;
    {
        const ScopedLock il (instanceLock);
        const SpinLock::ScopedLockType al (audioLock);
        old = std::move (layers[(size_t) i].instance);
        auto& l = layers[(size_t) i];
        l.description = {};
        l.kitName = {};
        l.loadId = 0;           // cancels a load that's on its way
        l.wanted = false;
        l.wantedState.reset();
        layerStatus[(size_t) i] = {};
    }
    old.reset();
    dvLog ("Cleared layer " + String (i + 1));
    sendChangeMessage();
}

//==============================================================================
File DrumVaultProcessor::getKitsFolder() const
{
    auto f = getSettingsFolder().getChildFile ("Kits");
    f.createDirectory();
    return f;
}

Array<File> DrumVaultProcessor::getSavedKits() const
{
    auto files = getKitsFolder().findChildFiles (File::findFiles, false, "*.dvkit");
    files.sort();
    return files;
}

dv::Style DrumVaultProcessor::savedKitStyle (const File& f)
{
    if (auto xml = parseXML (f))
        return (dv::Style) jlimit (0, dv::numStyles - 1, xml->getIntAttribute ("style", 0));
    return dv::Style::Orchestral;
}

bool DrumVaultProcessor::saveKit (int i, const String& name)
{
    auto kit = std::make_unique<XmlElement> ("DrumVaultKit");
    {
        const ScopedLock il (instanceLock);
        auto& l = layers[(size_t) i];
        if (l.instance == nullptr)
            return false;

        kit->setAttribute ("name", name);
        kit->setAttribute ("style", (int) l.style);
        StringArray notes;
        for (auto n : l.notes) notes.add (String (n));
        kit->setAttribute ("notes", notes.joinIntoString (","));
        kit->addChildElement (l.description.createXml().release());

        dvLog ("Saving kit '" + name + "': asking " + l.description.name + " for its settings");
        MemoryBlock state;
        askForState (l, state);
        kit->createNewChildElement ("PluginState")->addTextElement (state.toBase64Encoding());
    }

    auto file = getKitsFolder().getChildFile (File::createLegalFileName (name) + ".dvkit");
    if (! kit->writeTo (file))
        return false;

    layers[(size_t) i].kitName = name;
    dvLog ("Saved kit to " + file.getFullPathName());
    sendChangeMessage();
    return true;
}

bool DrumVaultProcessor::loadKit (int i, const File& file)
{
    auto kit = parseXML (file);
    if (kit == nullptr || ! kit->hasTagName ("DrumVaultKit"))
        return false;

    auto* descXml = kit->getChildByName ("PLUGIN");
    PluginDescription desc;
    if (descXml == nullptr || ! desc.loadFromXml (*descXml))
        return false;

    auto& l = layers[(size_t) i];
    const auto style = (dv::Style) jlimit (0, dv::numStyles - 1, kit->getIntAttribute ("style", 0));
    auto notes = StringArray::fromTokens (kit->getStringAttribute ("notes"), ",", {});
    for (int n = 0; n < jmin (dv::numLanes, notes.size()); ++n)
        l.notes[(size_t) n] = notes[n].getIntValue();
    l.kitName = kit->getStringAttribute ("name", file.getFileNameWithoutExtension());

    MemoryBlock state;
    if (auto* st = kit->getChildByName ("PluginState"))
        state.fromBase64Encoding (st->getAllSubText());

    dvLog ("Loading saved kit '" + l.kitName + "'");
    const auto keepNotes = l.notes;
    setLayerStyle (i, style);
    l.notes = keepNotes;
    loadPluginIntoLayer (i, desc, state);
    return true;
}

//==============================================================================
void DrumVaultProcessor::processHostedPlugins (AudioBuffer<float>& out, int numSamples)
{
    for (int i = 0; i < numLayers; ++i)
    {
        auto& l = layers[(size_t) i];
        if (l.instance == nullptr || l.paused)
        {
            l.midi.clear();
            continue;
        }

        l.instance->setPlayHead (getPlayHead());

        // Hand the plugin blocks no bigger than it was prepared for.
        for (int done = 0; done < numSamples;)
        {
            const int n = jmin (hostedBlockSize, numSamples - done, l.scratch.getNumSamples());
            if (n <= 0) break;

            AudioBuffer<float> view (l.scratch.getArrayOfWritePointers(), l.scratch.getNumChannels(), n);
            view.clear();
            l.chunkMidi.clear();
            l.chunkMidi.addEvents (l.midi, done, n, -done);
            l.instance->processBlock (view, l.chunkMidi);

            const int outs = jmin (2, view.getNumChannels());
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addFrom (ch, done, view, jmin (ch, outs - 1), 0, n);

            done += n;
        }
        l.midi.clear();
    }
}

void DrumVaultProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midiMessages)
{
    ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();

    // Never wait: if the stack is being changed right now, skip this block. (A bounce isn't in a
    // hurry, so there it waits and nothing goes missing from the file.)
    if (isNonRealtime()) audioLock.enter();
    else if (! audioLock.tryEnter())
    {
        midiMessages.clear();
        return;
    }
    struct Unlock { SpinLock& l; ~Unlock() { l.exit(); } } unlock { audioLock };

    double bpm = hostBpm.load();
    bool playing = false;
    double ppq = 0.0;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) { ppq = *p; playing = pos->getIsPlaying(); }
        }

    hostBpm = bpm;
    hostPlaying = playing;

    // Audition on: Drum Vault plays its grooves (locked to Logic while it plays, at Logic's tempo
    // while it's stopped). Audition off: it's just your kit, so MIDI on this track plays through it.
    const bool running = auditioning.load();
    if (running && ! wasRunning) auditionBeat = 0.0;

    const double beatsPerSample = bpm / 60.0 / sampleRateHz;
    const double startBeat = playing ? ppq : auditionBeat;
    const double endBeat = startBeat + numSamples * beatsPerSample;
    if (running && ! playing) auditionBeat = endBeat;

    for (int i = 0; i < numPendingOffs;)
    {
        auto& p = pendingOffs[(size_t) i];
        if (p.samplesLeft < numSamples)
        {
            if (p.layer < numLayers)
                layers[(size_t) p.layer].midi.addEvent (MidiMessage::noteOff (1, p.note), jlimit (0, numSamples - 1, (int) p.samplesLeft));
            pendingOffs[(size_t) i] = pendingOffs[(size_t) --numPendingOffs];
        }
        else
        {
            p.samplesLeft -= numSamples;
            ++i;
        }
    }

    const double offLengthSamples = 0.2 / beatsPerSample;

    auto hit = [&] (int layerIndex, int note, float velocity, int offset)
    {
        auto& m = layers[(size_t) layerIndex].midi;
        m.addEvent (MidiMessage::noteOn (1, note, (uint8) jlimit (1, 127, (int) (velocity * 127.0f))), offset);
        const double off = offset + offLengthSamples;
        if (off < numSamples)
            m.addEvent (MidiMessage::noteOff (1, note), (int) off);
        else if (numPendingOffs < (int) pendingOffs.size())
            pendingOffs[(size_t) numPendingOffs++] = { layerIndex, note, off - numSamples };
    };

    // Your keyboard (and MIDI regions on the track) go to the selected layer, and can Learn a lane.
    const int target = jlimit (0, numLayers - 1, selectedLayer);
    for (const auto meta : midiMessages)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            const int lane = learnLane.load();
            if (lane >= 0)
            {
                setLaneNote (target, lane, m.getNoteNumber());
                learnLane = -1;
                learnedSomething = true;
            }
        }
        layers[(size_t) target].midi.addEvent (m, meta.samplePosition);
    }
    midiMessages.clear();

    for (int i = 0; i < numLayers; ++i)
    {
        const int n = previewNote[(size_t) i].exchange (-1);
        if (n >= 0)
            hit (i, n, 0.85f, 0);
    }

    if (running)
    {
        {
            const SpinLock::ScopedTryLockType sl (sequenceLock);
            if (sl.isLocked())
                playingSequence = sequence;     // (the old one is freed on the message thread)
        }
        const auto* seq = playingSequence.get();

        if (seq != nullptr && seq->lengthBeats > 0.0)
        {
            const double L = seq->lengthBeats;
            for (double k = std::floor (startBeat / L); k <= std::floor (endBeat / L); k += 1.0)
                for (auto& h : seq->hits)
                {
                    const double t = k * L + h.beat;
                    if (t < startBeat || t >= endBeat || h.layer >= numLayers)
                        continue;
                    hit (h.layer, h.note, h.velocity, jlimit (0, numSamples - 1, (int) ((t - startBeat) / beatsPerSample)));
                }

            double pos = std::fmod (startBeat, L);
            if (pos < 0.0) pos += L;
            loopBeat = pos;
        }
    }
    else
    {
        loopBeat = -1.0;
    }

    if (wasRunning && ! running)
    {
        for (auto& l : layers)
            for (int ch = 1; ch <= 16; ++ch)
                l.midi.addEvent (MidiMessage::allNotesOff (ch), 0);
        numPendingOffs = 0;
    }
    wasRunning = running;

    processHostedPlugins (buffer, numSamples);
}

//==============================================================================
std::vector<dv::Hit> DrumVaultProcessor::renderLayer (int i, dv::Section s, const dv::PlayOptions& o, int bars) const
{
    const bool viaMain = i == 0 || layers[(size_t) i].followMain;
    return dv::renderSection (s, grooveFor (viaMain ? 0 : i), o, bars);
}

File DrumVaultProcessor::writeMidiFile (dv::Section section, int levelOverride)
{
    auto opts = currentOptions();
    if (levelOverride >= 0)
        opts.level = levelOverride;

    const int i = selectedLayer;
    const bool viaMain = i == 0 || layers[(size_t) i].followMain;
    const auto groove = grooveFor (i);
    const int bars = section == dv::Section::Groove ? dv::grooveLoopBars (groove, getLengthBars()) : getSectionBars (section);
    const auto hits = renderLayer (i, section, opts, bars);

    constexpr int ticks = 960;
    MidiMessageSequence track;
    track.addEvent (MidiMessage::tempoMetaEvent ((int) (60000000.0 / hostBpm.load())), 0.0);
    track.addEvent (MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);

    double lastBeat = bars * 4.0;
    for (auto& h : hits)
    {
        const int note = noteFor (i, h, viaMain);
        if (note < 0) continue;
        const double t = h.beat * ticks;
        track.addEvent (MidiMessage::noteOn (1, note, (uint8) jlimit (1, 127, (int) (h.velocity * 127.0f))), t);
        track.addEvent (MidiMessage::noteOff (1, note), t + ticks * 0.2);
        lastBeat = jmax (lastBeat, h.beat + 1.0);
    }
    track.updateMatchedPairs();
    track.addEvent (MidiMessage::endOfTrack(), lastBeat * ticks);

    MidiFile mf;
    mf.setTicksPerQuarterNote (ticks);
    mf.addTrack (track);

    const String barsText = String (bars) + (bars == 1 ? " bar" : " bars");
    const String feel = opts.feel == dv::Feel::Half ? " half time" : (opts.feel == dv::Feel::Double ? " double time" : "");
    String name = section == dv::Section::Groove
                    ? groove.name + " - " + dv::levelName (opts.level) + feel + " - " + barsText
                    : String (dv::sectionName (section)) + " - " + groove.name + " - " + barsText;
    if (numLayers > 1)
        name = getLayerName (i) + " - " + name;

    auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("Drum Vault MIDI");
    dir.createDirectory();
    auto file = dir.getChildFile (File::createLegalFileName (name) + ".mid");
    file.deleteFile();

    if (auto out = file.createOutputStream())
        mf.writeTo (*out);

    return file;
}

//==============================================================================
static void writeGroove (XmlElement& parent, const dv::Groove& g)
{
    auto* e = parent.createNewChildElement ("EditedGroove");
    e->setAttribute ("name", g.name);
    e->setAttribute ("folder", g.folder);
    e->setAttribute ("style", (int) g.style);
    e->setAttribute ("steps", g.stepsPerBar);
    for (int l = 0; l < dv::numLanes; ++l)
        e->setAttribute ("lane" + String (l), g.lanes[(size_t) l]);
}

static dv::Groove readGroove (const XmlElement& e)
{
    dv::Groove g;
    g.name = e.getStringAttribute ("name");
    g.folder = e.getStringAttribute ("folder");
    g.style = (dv::Style) jlimit (0, dv::numStyles - 1, e.getIntAttribute ("style", 0));
    g.stepsPerBar = e.getIntAttribute ("steps", 16) == 12 ? 12 : 16;
    for (int l = 0; l < dv::numLanes; ++l)
        g.lanes[(size_t) l] = e.getStringAttribute ("lane" + String (l), String().paddedRight ('.', g.stepsPerBar));
    return g;
}

void DrumVaultProcessor::getStateInformation (MemoryBlock& destData)
{
    XmlElement root ("DrumVault");
    root.setAttribute ("version", 3);
    root.setAttribute ("selectedLayer", selectedLayer);
    root.setAttribute ("seed", (int) variationSeed);
    root.setAttribute ("intoStyle", intoStyle);
    root.setAttribute ("outStyle", outStyle);

    StringArray sections;
    for (auto b : sectionBars) sections.add (String (b));
    root.setAttribute ("sections", sections.joinIntoString (","));

    if (auto p = params.copyState().createXml())
        root.addChildElement (p.release());

    // Ask each hosted plugin for its settings with no audio lock held, so a plugin that takes its
    // time (or waits for its own audio) can't freeze anything.
    const ScopedLock il (instanceLock);
    for (int i = 0; i < numLayers; ++i)
    {
        const auto& l = layers[(size_t) i];
        auto* x = root.createNewChildElement ("Layer");
        x->setAttribute ("index", i);
        x->setAttribute ("style", (int) l.style);
        x->setAttribute ("kitName", l.kitName);
        x->setAttribute ("followMain", l.followMain);
        x->setAttribute ("muted", l.muted);
        x->setAttribute ("groove", l.groove.builtin);
        x->setAttribute ("midiGroove", l.groove.midiFile.getFullPathName());

        StringArray notes;
        for (auto n : l.notes) notes.add (String (n));
        x->setAttribute ("notes", notes.joinIntoString (","));

        if (l.grooveEdited)
            writeGroove (*x, l.edited);

        if (l.wanted)
        {
            // Still loading, or it couldn't load today: save what it should be.
            x->addChildElement (l.wantedDescription.createXml().release());
            x->createNewChildElement ("PluginState")->addTextElement (l.wantedState.toBase64Encoding());
        }
        else if (l.instance != nullptr)
        {
            x->addChildElement (l.description.createXml().release());
            MemoryBlock state;
            dvLog ("Saving project: asking " + l.description.name + " for its settings");
            askForState (l, state);
            dvLog ("... got " + String ((int) state.getSize()) + " bytes");
            x->createNewChildElement ("PluginState")->addTextElement (state.toBase64Encoding());
        }
    }

    copyXmlToBinary (root, destData);
}

void DrumVaultProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName ("DrumVault"))
        return;

    dvLog ("Restoring project settings");
    variationSeed = (uint32) jmax (1, xml->getIntAttribute ("seed", 1));
    intoStyle = xml->getIntAttribute ("intoStyle", 0);
    outStyle = xml->getIntAttribute ("outStyle", 0);

    auto sections = StringArray::fromTokens (xml->getStringAttribute ("sections", "4,2,8,2"), ",", {});
    for (int i = 0; i < jmin (numSections, sections.size()); ++i)
        sectionBars[(size_t) i] = jlimit (1, 16, sections[i].getIntValue());

    if (auto* p = xml->getChildByName (params.state.getType()))
        params.replaceState (ValueTree::fromXml (*p));

    // Take out whatever is loaded now (safely), then rebuild the stack from the saved settings.
    if (onLayerAboutToChange)
        for (int i = 0; i < maxLayers; ++i)
            onLayerAboutToChange (i);
    {
        std::vector<std::unique_ptr<AudioPluginInstance>> old;
        {
            const ScopedLock il (instanceLock);
            const SpinLock::ScopedLockType al (audioLock);
            for (auto& l : layers)
            {
                old.push_back (std::move (l.instance));
                l = Layer();
            }
            numLayers = 1;
            numPendingOffs = 0;
        }
    }
    for (auto& st : layerStatus) st = {};
    midiCache.clear();

    // Older versions saved "Slot"s and a single groove index; newer ones save "Layer"s.
    const int oldGroove = xml->getIntAttribute ("grooveIndex", -1);
    int count = 0;
    for (auto* x : xml->getChildIterator())
    {
        if (! (x->hasTagName ("Layer") || x->hasTagName ("Slot")) || count >= maxLayers)
            continue;

        const int i = count++;
        numLayers = count;
        auto& l = layers[(size_t) i];
        l.style = (dv::Style) jlimit (0, dv::numStyles - 1, x->getIntAttribute ("style", 0));
        l.kitName = x->getStringAttribute ("kitName");
        l.followMain = x->getBoolAttribute ("followMain", true);
        l.muted = x->getBoolAttribute ("muted", false);
        l.groove.builtin = x->getIntAttribute ("groove", oldGroove >= 0 ? oldGroove : dv::firstGrooveOfStyle (l.style));
        if (auto path = x->getStringAttribute ("midiGroove"); path.isNotEmpty())
            l.groove.midiFile = File (path);

        auto notes = StringArray::fromTokens (x->getStringAttribute ("notes"), ",", {});
        for (int n = 0; n < jmin (dv::numLanes, notes.size()); ++n)
            l.notes[(size_t) n] = notes[n].getIntValue();

        if (auto* g = x->getChildByName ("EditedGroove"))
        {
            l.edited = readGroove (*g);
            l.grooveEdited = true;
        }

        if (auto* descXml = x->getChildByName ("PLUGIN"))
        {
            PluginDescription desc;
            if (desc.loadFromXml (*descXml))
            {
                MemoryBlock state;
                if (auto* st = x->getChildByName ("PluginState"))
                    state.fromBase64Encoding (st->getAllSubText());

                const int loadId = requestLoad (i, desc, state);
                MessageManager::callAsync ([weakThis = WeakReference<DrumVaultProcessor> (this), loadId]
                {
                    if (auto* self = weakThis.get())
                        self->startLoad (loadId);
                });
            }
        }
    }

    numLayers = jmax (1, count);
    selectedLayer = jlimit (0, numLayers - 1, xml->getIntAttribute ("selectedLayer", xml->getIntAttribute ("selectedKit", 0)));
    rebuildSequence();
    sendChangeMessage();
}

AudioProcessorEditor* DrumVaultProcessor::createEditor()
{
    return new DrumVaultEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DrumVaultProcessor();
}
