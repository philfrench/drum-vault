#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AUList.h"
#include "Updater.h"

using namespace juce;

static const StringArray fillChoices   { "Off", "1 bar", "2 bars", "4 bars", "8 bars" };
static const StringArray lengthChoices { "1 bar", "2 bars", "4 bars", "8 bars" };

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
        if (file.getSize() > 512 * 1024)   // keep it small: start afresh when it gets big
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
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "length", 1 }, "Length", lengthChoices, 2));
    return l;
}

DrumVaultProcessor::DrumVaultProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "params", createLayout())
{
    formatManager.addDefaultFormats();

    if (auto xml = parseXML (getSettingsFolder().getChildFile ("KnownPlugins.xml")))
        knownPlugins.recreateFromXml (*xml);

    for (auto id : { "level", "humanise", "swing", "fillEvery", "length" })
        params.addParameterListener (id, this);

    dvLog ("Drum Vault started (version " + Updater::currentVersion() + ")");
    rebuildSequence();
}

DrumVaultProcessor::~DrumVaultProcessor()
{
    cancelPendingUpdate();
    for (auto id : { "level", "humanise", "swing", "fillEvery", "length" })
        params.removeParameterListener (id, this);

    const ScopedLock il (instanceLock);
    const SpinLock::ScopedLockType al (audioLock);
    for (auto& s : slots)
        s.instance.reset();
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
    return listInstrumentAudioUnits(); // instant, nothing gets loaded
   #else
    Array<PluginDescription> out;
    for (auto& d : knownPlugins.getTypes())
        if (d.isInstrument && d.name != "Drum Vault")
            out.add (d);
    return out;
   #endif
}

//==============================================================================
void DrumVaultProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sampleRateHz = sampleRate;
    blockSize = samplesPerBlock;
    hostedBlockSize = jmax (64, samplesPerBlock);
    numPendingOffs = 0;
    dvLog ("prepareToPlay " + String (sampleRate) + " Hz, block " + String (samplesPerBlock));

    const ScopedLock il (instanceLock);
    for (auto& s : slots)
    {
        if (s.instance != nullptr)
        {
            s.instance->setRateAndBufferSizeDetails (sampleRate, hostedBlockSize);
            s.instance->prepareToPlay (sampleRate, hostedBlockSize);
            s.scratch.setSize (jmax (2, s.instance->getTotalNumInputChannels(), s.instance->getTotalNumOutputChannels()), hostedBlockSize);
        }
        s.midi.ensureSize (4096);
        s.chunkMidi.ensureSize (4096);
    }
}

void DrumVaultProcessor::releaseResources()
{
    const ScopedLock il (instanceLock);
    for (auto& s : slots)
        if (s.instance != nullptr)
            s.instance->releaseResources();
}

bool DrumVaultProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

int DrumVaultProcessor::getLengthBars() const
{
    const int lengths[] = { 1, 2, 4, 8 };
    return lengths[jlimit (0, 3, (int) params.getRawParameterValue ("length")->load())];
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
    idx = jlimit (0, 7, idx + (direction > 0 ? 1 : -1));
    sectionBars[(size_t) i] = choices[idx];
    rebuildSequence();
    sendChangeMessage();
}

int DrumVaultProcessor::getLoopBars() const
{
    return playingSection == dv::Section::Groove ? dv::grooveLoopBars (currentGroove(), getLengthBars())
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
    o.seed = variationSeed;
    return o;
}

//==============================================================================
dv::Groove DrumVaultProcessor::currentGroove() const
{
    if (grooveEdited)
        return editedGroove;
    auto& lib = dv::grooveLibrary();
    return lib[(size_t) jlimit (0, (int) lib.size() - 1, grooveIndex)];
}

void DrumVaultProcessor::setGrooveIndex (int index)
{
    grooveIndex = jlimit (0, (int) dv::grooveLibrary().size() - 1, index);
    grooveEdited = false;
    playingSection = dv::Section::Groove;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::toggleStep (int lane, int step)
{
    auto g = currentGroove();
    auto row = g.lanes[(size_t) lane].paddedRight ('.', g.steps());
    if (! isPositiveAndBelow (step, row.length()))
        return;

    const auto ch = row[step];
    const juce_wchar next = ch == '.' ? 'X' : (ch == 'X' ? 'x' : '.');
    g.lanes[(size_t) lane] = row.substring (0, step) + String::charToString (next) + row.substring (step + 1);
    editedGroove = g;
    grooveEdited = true;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::newVariation()
{
    variationSeed = (uint32) Random::getSystemRandom().nextInt (1 << 30) + 1;
    auto& lib = dv::grooveLibrary();
    editedGroove = dv::makeVariation (lib[(size_t) jlimit (0, (int) lib.size() - 1, grooveIndex)], variationSeed);
    grooveEdited = true;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::resetGroove()
{
    grooveEdited = false;
    variationSeed = 1;
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::selectKit (int k)
{
    selectedKit = jlimit (0, numSlots - 1, k);
    if (currentGroove().style != activeStyle())
    {
        grooveIndex = dv::firstGrooveOfStyle (activeStyle());
        grooveEdited = false;
    }
    rebuildSequence();
    sendChangeMessage();
}

void DrumVaultProcessor::setSlotStyle (int slot, dv::Style style)
{
    auto& s = slots[(size_t) slot];
    if (s.notes == dv::defaultNotes (s.style))   // untouched lanes follow the kit type
        s.notes = dv::defaultNotes (style);
    s.style = style;
    dvLog ("Kit " + String (slot + 1) + " set to " + dv::styleName (style));
    selectKit (selectedKit); // picks a matching groove if needed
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

void DrumVaultProcessor::rebuildSequence()
{
    auto seq = std::make_shared<Sequence>();
    const int bars = getLoopBars();
    seq->lengthBeats = bars * 4.0;

    for (auto& h : dv::renderSection (playingSection, currentGroove(), currentOptions(), bars))
        if (h.beat >= 0.0 && h.beat < seq->lengthBeats)
            seq->hits.push_back (h);

    const SpinLock::ScopedLockType sl (sequenceLock);
    sequence = std::move (seq);
}

//==============================================================================
int DrumVaultProcessor::getLaneNote (int slot, int lane) const { return slots[(size_t) slot].notes[(size_t) lane]; }
void DrumVaultProcessor::setLaneNote (int slot, int lane, int note) { slots[(size_t) slot].notes[(size_t) lane] = jlimit (0, 127, note); }
void DrumVaultProcessor::previewLane (int slot, int lane) { previewNote[(size_t) slot] = getLaneNote (slot, lane); }
AudioPluginInstance* DrumVaultProcessor::getSlotInstance (int slot) const { return slots[(size_t) slot].instance.get(); }

String DrumVaultProcessor::getSlotName (int slot) const
{
    return slots[(size_t) slot].instance != nullptr ? slots[(size_t) slot].description.name : String ("Empty");
}

void DrumVaultProcessor::loadPluginIntoSlot (int slot, const PluginDescription& desc, const MemoryBlock& stateToRestore)
{
    slotStatus[(size_t) slot] = "Loading " + desc.name + "...";
    dvLog ("Loading " + desc.name + " (" + desc.fileOrIdentifier + ") into kit " + String (slot + 1));
    sendChangeMessage();

    WeakReference<DrumVaultProcessor> weakThis (this);

    formatManager.createPluginInstanceAsync (desc, sampleRateHz, hostedBlockSize,
        [weakThis, slot, desc, stateToRestore] (std::unique_ptr<AudioPluginInstance> inst, const String& error)
        {
            auto* self = weakThis.get();
            if (self == nullptr)
                return;

            if (inst == nullptr)
            {
                self->slotStatus[(size_t) slot] = "Couldn't load: " + error;
                dvLog ("Load failed: " + error);
                self->sendChangeMessage();
                return;
            }

            inst->enableAllBuses();
            inst->setRateAndBufferSizeDetails (self->sampleRateHz, self->hostedBlockSize);
            inst->prepareToPlay (self->sampleRateHz, self->hostedBlockSize);

            if (stateToRestore.getSize() > 0)
            {
                dvLog ("Restoring " + desc.name + " settings (" + String ((int) stateToRestore.getSize()) + " bytes)");
                inst->setStateInformation (stateToRestore.getData(), (int) stateToRestore.getSize());
            }

            if (self->onSlotAboutToChange)
                self->onSlotAboutToChange (slot);

            const int channels = jmax (2, inst->getTotalNumInputChannels(), inst->getTotalNumOutputChannels());
            AudioBuffer<float> scratch (channels, self->hostedBlockSize);
            std::unique_ptr<AudioPluginInstance> old;
            {
                const ScopedLock il (self->instanceLock);
                const SpinLock::ScopedLockType al (self->audioLock);
                auto& s = self->slots[(size_t) slot];
                old = std::move (s.instance);
                s.scratch = std::move (scratch);
                s.instance = std::move (inst);
                s.description = desc;
            }

            if (old != nullptr)
            {
                old->releaseResources();
                old.reset();
            }

            self->slotStatus[(size_t) slot] = {};
            dvLog ("Loaded " + desc.name + " with " + String (channels) + " channels");
            self->sendChangeMessage();
        });
}

void DrumVaultProcessor::clearSlot (int slot)
{
    if (onSlotAboutToChange)
        onSlotAboutToChange (slot);

    std::unique_ptr<AudioPluginInstance> old;
    {
        const ScopedLock il (instanceLock);
        const SpinLock::ScopedLockType al (audioLock);
        old = std::move (slots[(size_t) slot].instance);
        slots[(size_t) slot].description = {};
        slots[(size_t) slot].kitName = {};
    }
    old.reset();
    dvLog ("Cleared kit " + String (slot + 1));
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

bool DrumVaultProcessor::saveKit (int slot, const String& name)
{
    auto kit = std::make_unique<XmlElement> ("DrumVaultKit");
    {
        const ScopedLock il (instanceLock);
        auto& s = slots[(size_t) slot];
        if (s.instance == nullptr)
            return false;

        kit->setAttribute ("name", name);
        kit->setAttribute ("style", (int) s.style);
        StringArray notes;
        for (auto n : s.notes) notes.add (String (n));
        kit->setAttribute ("notes", notes.joinIntoString (","));
        kit->addChildElement (s.description.createXml().release());

        dvLog ("Saving kit '" + name + "': asking " + s.description.name + " for its settings");
        MemoryBlock state;
        s.instance->getStateInformation (state);
        kit->createNewChildElement ("PluginState")->addTextElement (state.toBase64Encoding());
    }

    auto file = getKitsFolder().getChildFile (File::createLegalFileName (name) + ".dvkit");
    if (! kit->writeTo (file))
        return false;

    slots[(size_t) slot].kitName = name;
    dvLog ("Saved kit to " + file.getFullPathName());
    sendChangeMessage();
    return true;
}

bool DrumVaultProcessor::loadKit (int slot, const File& file)
{
    auto kit = parseXML (file);
    if (kit == nullptr || ! kit->hasTagName ("DrumVaultKit"))
        return false;

    auto* descXml = kit->getChildByName ("PLUGIN");
    PluginDescription desc;
    if (descXml == nullptr || ! desc.loadFromXml (*descXml))
        return false;

    auto& s = slots[(size_t) slot];
    s.style = kit->getIntAttribute ("style", 0) == 1 ? dv::Style::DrumKit : dv::Style::Orchestral;
    auto notes = StringArray::fromTokens (kit->getStringAttribute ("notes"), ",", {});
    for (int l = 0; l < jmin (dv::numLanes, notes.size()); ++l)
        s.notes[(size_t) l] = notes[l].getIntValue();

    MemoryBlock state;
    if (auto* st = kit->getChildByName ("PluginState"))
        state.fromBase64Encoding (st->getAllSubText());

    s.kitName = kit->getStringAttribute ("name", file.getFileNameWithoutExtension());
    dvLog ("Loading saved kit '" + s.kitName + "'");
    selectKit (slot);
    loadPluginIntoSlot (slot, desc, state);
    return true;
}

//==============================================================================
void DrumVaultProcessor::processHostedPlugins (AudioBuffer<float>& out, int numSamples)
{
    // Never wait here: if a plugin is being swapped right now, skip this block.
    const SpinLock::ScopedTryLockType al (audioLock);
    if (! al.isLocked())
    {
        for (auto& s : slots) s.midi.clear();
        return;
    }

    for (auto& s : slots)
    {
        if (s.instance == nullptr)
        {
            s.midi.clear();
            continue;
        }

        s.instance->setPlayHead (getPlayHead());

        // Hand the plugin blocks no bigger than it was prepared for.
        for (int done = 0; done < numSamples;)
        {
            const int n = jmin (hostedBlockSize, numSamples - done, s.scratch.getNumSamples());
            if (n <= 0) break;

            AudioBuffer<float> view (s.scratch.getArrayOfWritePointers(), s.scratch.getNumChannels(), n);
            view.clear();
            s.chunkMidi.clear();
            s.chunkMidi.addEvents (s.midi, done, n, -done);
            s.instance->processBlock (view, s.chunkMidi);

            const int outs = jmin (2, view.getNumChannels());
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addFrom (ch, done, view, jmin (ch, outs - 1), 0, n);

            done += n;
        }

        s.midi.clear();
    }
}

void DrumVaultProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midiMessages)
{
    ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();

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

    // Audition on: Drum Vault plays its grooves (locked to Logic's position while Logic plays,
    // on its own clock at Logic's tempo while stopped). Audition off: it's just your kit, so
    // MIDI regions on this track play through it.
    const bool running = auditioning.load();
    if (running && ! wasRunning) auditionBeat = 0.0;

    const double beatsPerSample = bpm / 60.0 / sampleRateHz;
    const double startBeat = playing ? ppq : auditionBeat;
    const double endBeat = startBeat + numSamples * beatsPerSample;
    if (running && ! playing) auditionBeat = endBeat;

    const int kitA = selectedKit;
    const int kitB = layerKits ? (1 - selectedKit) : -1;

    // Note-offs left over from earlier blocks.
    for (int i = 0; i < numPendingOffs;)
    {
        auto& p = pendingOffs[(size_t) i];
        if (p.samplesLeft < numSamples)
        {
            slots[(size_t) p.slot].midi.addEvent (MidiMessage::noteOff (1, p.note), jlimit (0, numSamples - 1, (int) p.samplesLeft));
            pendingOffs[(size_t) i] = pendingOffs[(size_t) --numPendingOffs];
        }
        else
        {
            p.samplesLeft -= numSamples;
            ++i;
        }
    }

    const double offLengthSamples = 0.2 / beatsPerSample;

    auto hit = [&] (int slot, int note, float velocity, int offset)
    {
        slots[(size_t) slot].midi.addEvent (MidiMessage::noteOn (1, note, (uint8) jlimit (1, 127, (int) (velocity * 127.0f))), offset);
        const double off = offset + offLengthSamples;
        if (off < numSamples)
            slots[(size_t) slot].midi.addEvent (MidiMessage::noteOff (1, note), (int) off);
        else if (numPendingOffs < (int) pendingOffs.size())
            pendingOffs[(size_t) numPendingOffs++] = { slot, note, off - numSamples };
    };

    // Your keyboard (and MIDI regions on the track): learn, and play straight through to the kit.
    for (const auto meta : midiMessages)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            const int lane = learnLane.load();
            if (lane >= 0)
            {
                setLaneNote (kitA, lane, m.getNoteNumber());
                learnLane = -1;
                learnedSomething = true;
            }
        }
        slots[(size_t) kitA].midi.addEvent (m, meta.samplePosition);
        if (kitB >= 0) slots[(size_t) kitB].midi.addEvent (m, meta.samplePosition);
    }
    midiMessages.clear();

    for (int s = 0; s < numSlots; ++s)
    {
        const int n = previewNote[(size_t) s].exchange (-1);
        if (n >= 0)
            hit (s, n, 0.85f, 0);
    }

    if (running)
    {
        std::shared_ptr<const Sequence> seq;
        {
            const SpinLock::ScopedLockType sl (sequenceLock);
            seq = sequence;
        }

        if (seq != nullptr && seq->lengthBeats > 0.0)
        {
            const double L = seq->lengthBeats;
            const double firstLoop = std::floor (startBeat / L);
            const double lastLoop = std::floor (endBeat / L);

            for (double k = firstLoop; k <= lastLoop; k += 1.0)
                for (auto& h : seq->hits)
                {
                    const double t = k * L + h.beat;
                    if (t < startBeat || t >= endBeat)
                        continue;

                    const int offset = jlimit (0, numSamples - 1, (int) ((t - startBeat) / beatsPerSample));
                    hit (kitA, slots[(size_t) kitA].notes[(size_t) h.lane], h.velocity, offset);
                    if (kitB >= 0)
                        hit (kitB, slots[(size_t) kitB].notes[(size_t) h.lane], h.velocity, offset);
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
        for (auto& s : slots)
            for (int ch = 1; ch <= 16; ++ch)
                s.midi.addEvent (MidiMessage::allNotesOff (ch), 0);
        numPendingOffs = 0;
    }
    wasRunning = running;

    processHostedPlugins (buffer, numSamples);
}

//==============================================================================
File DrumVaultProcessor::writeMidiFile (dv::Section section, int levelOverride)
{
    auto opts = currentOptions();
    if (levelOverride >= 0)
        opts.level = levelOverride;

    const auto groove = currentGroove();
    const int bars = section == dv::Section::Groove ? dv::grooveLoopBars (groove, getLengthBars()) : getSectionBars (section);
    const auto hits = dv::renderSection (section, groove, opts, bars);

    constexpr int ticks = 960;
    MidiMessageSequence track;
    track.addEvent (MidiMessage::tempoMetaEvent ((int) (60000000.0 / hostBpm.load())), 0.0);
    track.addEvent (MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);

    double lastBeat = bars * 4.0;
    for (auto& h : hits)
    {
        const int note = slots[(size_t) selectedKit].notes[(size_t) h.lane];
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
    String name = section == dv::Section::Groove
                    ? groove.name + " - " + dv::levelName (opts.level) + " - " + barsText
                    : String (dv::sectionName (section)) + " - " + groove.name + " - " + barsText;

    auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("Drum Vault MIDI");
    dir.createDirectory();
    auto file = dir.getChildFile (File::createLegalFileName (name) + ".mid");
    file.deleteFile();

    if (auto out = file.createOutputStream())
        mf.writeTo (*out);

    return file;
}

//==============================================================================
void DrumVaultProcessor::getStateInformation (MemoryBlock& destData)
{
    ValueTree root ("DrumVault");
    root.setProperty ("version", 2, nullptr);
    root.setProperty ("grooveIndex", grooveIndex, nullptr);
    root.setProperty ("selectedKit", selectedKit, nullptr);
    root.setProperty ("layer", layerKits, nullptr);
    root.setProperty ("seed", (int) variationSeed, nullptr);

    StringArray sections;
    for (auto b : sectionBars) sections.add (String (b));
    root.setProperty ("sections", sections.joinIntoString (","), nullptr);

    if (grooveEdited)
    {
        ValueTree g ("EditedGroove");
        g.setProperty ("name", editedGroove.name, nullptr);
        g.setProperty ("style", (int) editedGroove.style, nullptr);
        for (int l = 0; l < dv::numLanes; ++l)
            g.setProperty ("lane" + String (l), editedGroove.lanes[(size_t) l], nullptr);
        root.appendChild (g, nullptr);
    }

    root.appendChild (params.copyState(), nullptr);
    auto xml = root.createXml();

    // Ask each hosted plugin for its settings. No audio lock is held, so the plugin can take as long
    // as it likes (or wait for its own audio) without freezing anything.
    const ScopedLock il (instanceLock);
    for (int i = 0; i < numSlots; ++i)
    {
        auto& s = slots[(size_t) i];
        auto* slotXml = xml->createNewChildElement ("Slot");
        slotXml->setAttribute ("index", i);
        slotXml->setAttribute ("style", (int) s.style);
        slotXml->setAttribute ("kitName", s.kitName);

        StringArray notes;
        for (auto n : s.notes) notes.add (String (n));
        slotXml->setAttribute ("notes", notes.joinIntoString (","));

        if (s.instance != nullptr)
        {
            slotXml->addChildElement (s.description.createXml().release());
            MemoryBlock state;
            dvLog ("Saving project: asking " + s.description.name + " for its settings");
            s.instance->getStateInformation (state);
            dvLog ("... got " + String ((int) state.getSize()) + " bytes");
            slotXml->createNewChildElement ("PluginState")->addTextElement (state.toBase64Encoding());
        }
    }

    copyXmlToBinary (*xml, destData);
}

void DrumVaultProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName ("DrumVault"))
        return;

    dvLog ("Restoring project settings");
    grooveIndex = xml->getIntAttribute ("grooveIndex", 0);
    selectedKit = jlimit (0, numSlots - 1, xml->getIntAttribute ("selectedKit", 0));
    layerKits = xml->getBoolAttribute ("layer", false);
    variationSeed = (uint32) jmax (1, xml->getIntAttribute ("seed", 1));

    auto sections = StringArray::fromTokens (xml->getStringAttribute ("sections", "4,2,8,2"), ",", {});
    for (int i = 0; i < jmin (numSections, sections.size()); ++i)
        sectionBars[(size_t) i] = jlimit (1, 16, sections[i].getIntValue());

    grooveEdited = false;
    if (auto* g = xml->getChildByName ("EditedGroove"))
    {
        editedGroove.name = g->getStringAttribute ("name");
        editedGroove.style = g->getIntAttribute ("style", 0) == 1 ? dv::Style::DrumKit : dv::Style::Orchestral;
        for (int l = 0; l < dv::numLanes; ++l)
            editedGroove.lanes[(size_t) l] = g->getStringAttribute ("lane" + String (l), "................");
        grooveEdited = true;
    }

    if (auto* p = xml->getChildByName (params.state.getType()))
        params.replaceState (ValueTree::fromXml (*p));

    for (auto* slotXml : xml->getChildWithTagNameIterator ("Slot"))
    {
        const int i = slotXml->getIntAttribute ("index", -1);
        if (! isPositiveAndBelow (i, numSlots))
            continue;

        auto& s = slots[(size_t) i];
        s.style = slotXml->getIntAttribute ("style", 0) == 1 ? dv::Style::DrumKit : dv::Style::Orchestral;
        s.kitName = slotXml->getStringAttribute ("kitName");
        auto notes = StringArray::fromTokens (slotXml->getStringAttribute ("notes"), ",", {});
        for (int l = 0; l < jmin (dv::numLanes, notes.size()); ++l)
            s.notes[(size_t) l] = notes[l].getIntValue();

        if (auto* descXml = slotXml->getChildByName ("PLUGIN"))
        {
            PluginDescription desc;
            if (desc.loadFromXml (*descXml))
            {
                MemoryBlock state;
                if (auto* st = slotXml->getChildByName ("PluginState"))
                    state.fromBase64Encoding (st->getAllSubText());

                MessageManager::callAsync ([weakThis = WeakReference<DrumVaultProcessor> (this), i, desc, state]
                {
                    if (auto* self = weakThis.get())
                        self->loadPluginIntoSlot (i, desc, state);
                });
            }
        }
    }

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
