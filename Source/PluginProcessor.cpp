#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AUList.h"

using namespace juce;

static const StringArray fillChoices   { "Off", "1 bar", "2 bars", "4 bars", "8 bars" };
static const StringArray lengthChoices { "1 bar", "2 bars", "4 bars", "8 bars" };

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

    auto listFile = getSettingsFolder().getChildFile ("KnownPlugins.xml");
    if (auto xml = parseXML (listFile))
        knownPlugins.recreateFromXml (*xml);

    for (auto id : { "level", "humanise", "swing", "fillEvery", "length" })
        params.addParameterListener (id, this);

    rebuildSequence();
}

DrumVaultProcessor::~DrumVaultProcessor()
{
    cancelPendingUpdate();
    for (auto id : { "level", "humanise", "swing", "fillEvery", "length" })
        params.removeParameterListener (id, this);

    const ScopedLock sl (slotLock);
    for (auto& s : slots)
        s.instance.reset();
}

File DrumVaultProcessor::getSettingsFolder() const
{
   #if JUCE_MAC
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Application Support/Drum Vault");
   #else
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Drum Vault");
   #endif
    f.createDirectory();
    return f;
}

void DrumVaultProcessor::saveKnownPlugins()
{
    if (auto xml = knownPlugins.createXml())
        xml->writeTo (getSettingsFolder().getChildFile ("KnownPlugins.xml"));
}

Array<PluginDescription> DrumVaultProcessor::getInstrumentPlugins() const
{
   #if JUCE_MAC
    return listInstrumentAudioUnits(); // instant, no scanning needed
   #endif

    Array<PluginDescription> out;
    for (auto& d : knownPlugins.getTypes())
        if (d.isInstrument && d.name != "Drum Vault")
            out.add (d);
    return out;
}

//==============================================================================
void DrumVaultProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sampleRateHz = sampleRate;
    blockSize = samplesPerBlock;
    numPendingOffs = 0;

    const ScopedLock sl (slotLock);
    for (auto& s : slots)
    {
        if (s.instance != nullptr)
        {
            s.instance->setRateAndBufferSizeDetails (sampleRate, samplesPerBlock);
            s.instance->prepareToPlay (sampleRate, samplesPerBlock);
            s.scratch.setSize (jmax (2, s.instance->getTotalNumInputChannels(), s.instance->getTotalNumOutputChannels()), samplesPerBlock);
        }
        s.midi.ensureSize (2048);
    }
}

void DrumVaultProcessor::releaseResources()
{
    const ScopedLock sl (slotLock);
    for (auto& s : slots)
        if (s.instance != nullptr)
            s.instance->releaseResources();
}

bool DrumVaultProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

int DrumVaultProcessor::getLoopBars() const
{
    const int lengths[] = { 1, 2, 4, 8 };
    return lengths[jlimit (0, 3, (int) params.getRawParameterValue ("length")->load())];
}

int DrumVaultProcessor::getDragBars() const { return getLoopBars(); }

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
    auto row = g.lanes[(size_t) lane].paddedRight ('.', dv::stepsPerBar);
    auto ch = row[step];
    juce_wchar next = ch == '.' ? 'X' : (ch == 'X' ? 'x' : '.');
    row = row.substring (0, step) + String::charToString (next) + row.substring (step + 1);
    g.lanes[(size_t) lane] = row;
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
    const int bars = dv::sectionBars (playingSection, getLoopBars());
    seq->lengthBeats = bars * 4.0;

    for (auto& h : dv::renderSection (playingSection, currentGroove(), currentOptions(), bars))
        if (h.beat >= 0.0 && h.beat < seq->lengthBeats)
            seq->hits.push_back (h);

    const SpinLock::ScopedLockType sl (sequenceLock);
    sequence = std::move (seq);
}

//==============================================================================
int DrumVaultProcessor::getLaneNote (int slot, int lane) const
{
    return slots[(size_t) slot].notes[(size_t) lane];
}

void DrumVaultProcessor::setLaneNote (int slot, int lane, int note)
{
    slots[(size_t) slot].notes[(size_t) lane] = jlimit (0, 127, note);
}

void DrumVaultProcessor::previewLane (int slot, int lane)
{
    previewNote[(size_t) slot] = getLaneNote (slot, lane);
}

AudioPluginInstance* DrumVaultProcessor::getSlotInstance (int slot) const
{
    return slots[(size_t) slot].instance.get();
}

String DrumVaultProcessor::getSlotName (int slot) const
{
    return slots[(size_t) slot].displayName();
}

void DrumVaultProcessor::loadPluginIntoSlot (int slot, const PluginDescription& desc, const MemoryBlock& stateToRestore)
{
    slotStatus[(size_t) slot] = "Loading " + desc.name + "...";
    sendChangeMessage();

    WeakReference<DrumVaultProcessor> weakThis (this);

    formatManager.createPluginInstanceAsync (desc, sampleRateHz, blockSize,
        [weakThis, slot, desc, stateToRestore] (std::unique_ptr<AudioPluginInstance> inst, const String& error)
        {
            auto* self = weakThis.get();
            if (self == nullptr)
                return;

            if (inst == nullptr)
            {
                self->slotStatus[(size_t) slot] = "Couldn't load: " + error;
                self->sendChangeMessage();
                return;
            }

            inst->enableAllBuses();
            inst->setRateAndBufferSizeDetails (self->sampleRateHz, self->blockSize);
            inst->prepareToPlay (self->sampleRateHz, self->blockSize);

            if (stateToRestore.getSize() > 0)
                inst->setStateInformation (stateToRestore.getData(), (int) stateToRestore.getSize());

            if (self->onSlotAboutToChange)
                self->onSlotAboutToChange (slot); // lets the editor close the old plugin's window

            std::unique_ptr<AudioPluginInstance> old;
            {
                const ScopedLock sl (self->slotLock);
                auto& s = self->slots[(size_t) slot];
                old = std::move (s.instance);
                s.scratch.setSize (jmax (2, inst->getTotalNumInputChannels(), inst->getTotalNumOutputChannels()), self->blockSize);
                s.instance = std::move (inst);
                s.description = desc;
            }

            if (old != nullptr)
                old->releaseResources();
            old.reset();

            self->slotStatus[(size_t) slot] = {};
            self->sendChangeMessage();
        });
}

void DrumVaultProcessor::clearSlot (int slot)
{
    if (onSlotAboutToChange)
        onSlotAboutToChange (slot);

    std::unique_ptr<AudioPluginInstance> old;
    {
        const ScopedLock sl (slotLock);
        old = std::move (slots[(size_t) slot].instance);
        slots[(size_t) slot].description = {};
        slotKitName[(size_t) slot] = {};
    }
    old.reset();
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
    std::unique_ptr<XmlElement> kit;
    {
        const ScopedLock sl (slotLock);
        auto& s = slots[(size_t) slot];
        if (s.instance == nullptr)
            return false;

        kit = std::make_unique<XmlElement> ("DrumVaultKit");
        kit->setAttribute ("name", name);
        StringArray notes;
        for (auto n : s.notes) notes.add (String (n));
        kit->setAttribute ("notes", notes.joinIntoString (","));
        kit->addChildElement (s.description.createXml().release());
        MemoryBlock state;
        s.instance->getStateInformation (state);
        kit->createNewChildElement ("PluginState")->addTextElement (state.toBase64Encoding());
    }

    auto file = getKitsFolder().getChildFile (File::createLegalFileName (name) + ".dvkit");
    if (! kit->writeTo (file))
        return false;

    slotKitName[(size_t) slot] = name;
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

    auto notes = StringArray::fromTokens (kit->getStringAttribute ("notes"), ",", {});
    for (int l = 0; l < jmin (dv::numLanes, notes.size()); ++l)
        slots[(size_t) slot].notes[(size_t) l] = notes[l].getIntValue();

    MemoryBlock state;
    if (auto* st = kit->getChildByName ("PluginState"))
        state.fromBase64Encoding (st->getAllSubText());

    slotKitName[(size_t) slot] = kit->getStringAttribute ("name", file.getFileNameWithoutExtension());
    loadPluginIntoSlot (slot, desc, state);
    return true;
}

//==============================================================================
void DrumVaultProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midiMessages)
{
    ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();

    // ---- Where are we in time? ----
    double bpm = hostBpm.load();
    bool playing = false;
    double ppq = 0.0;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) { ppq = *p; playing = pos->getIsPlaying(); }
        }
    }

    hostBpm = bpm;
    hostPlaying = playing;

    // Audition on: Drum Vault plays its grooves (locked to Logic's position while Logic plays,
    // on its own clock at Logic's tempo while stopped).
    // Audition off: it's just your kit, so MIDI regions on this track play through it.
    const bool running = auditioning.load();
    if (running && ! wasRunning) auditionBeat = 0.0;

    const double beatsPerSample = bpm / 60.0 / sampleRateHz;
    const double startBeat = playing ? ppq : auditionBeat;
    const double endBeat = startBeat + numSamples * beatsPerSample;
    if (running && ! playing) auditionBeat = endBeat;

    const int kitA = selectedKit;
    const int kitB = layerKits ? (1 - selectedKit) : -1;

    auto addToKits = [&] (const MidiMessage& m, int offset)
    {
        slots[(size_t) kitA].midi.addEvent (m, offset);
        if (kitB >= 0) slots[(size_t) kitB].midi.addEvent (m, offset);
    };

    // ---- Note-offs scheduled from earlier blocks ----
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

    // ---- Your keyboard: learn and play-through ----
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
        addToKits (m, meta.samplePosition);
    }
    midiMessages.clear();

    // ---- Lane preview clicks from the editor ----
    for (int s = 0; s < numSlots; ++s)
    {
        const int n = previewNote[(size_t) s].exchange (-1);
        if (n >= 0)
            hit (s, n, 0.85f, 0);
    }

    // ---- The groove ----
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
            {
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

    // ---- Run the hosted drum plugins and mix them ----
    {
        const ScopedLock sl (slotLock);
        for (auto& s : slots)
        {
            if (s.instance == nullptr)
            {
                s.midi.clear();
                continue;
            }

            if (s.scratch.getNumSamples() < numSamples)
                s.scratch.setSize (s.scratch.getNumChannels(), numSamples, false, false, true);

            AudioBuffer<float> view (s.scratch.getArrayOfWritePointers(), s.scratch.getNumChannels(), numSamples);
            view.clear();
            s.instance->setPlayHead (getPlayHead());
            s.instance->processBlock (view, s.midi);

            const int outs = jmin (2, view.getNumChannels());
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.addFrom (ch, 0, view, jmin (ch, outs - 1), 0, numSamples);

            s.midi.clear();
        }
    }
}

//==============================================================================
File DrumVaultProcessor::writeMidiFile (dv::Section section, int levelOverride, int barsOverride)
{
    auto opts = currentOptions();
    if (levelOverride >= 0)
        opts.level = levelOverride;

    const int bars = barsOverride > 0 ? barsOverride : dv::sectionBars (section, getLoopBars());
    const auto hits = dv::renderSection (section, currentGroove(), opts, bars);

    constexpr int ticks = 960;
    MidiMessageSequence track;
    track.addEvent (MidiMessage::tempoMetaEvent ((int) (60000000.0 / hostBpm.load())), 0.0);
    track.addEvent (MidiMessage::timeSignatureMetaEvent (4, 4), 0.0);

    for (auto& h : hits)
    {
        const int note = slots[(size_t) selectedKit].notes[(size_t) h.lane];
        const double t = h.beat * ticks;
        track.addEvent (MidiMessage::noteOn (1, note, (uint8) jlimit (1, 127, (int) (h.velocity * 127.0f))), t);
        track.addEvent (MidiMessage::noteOff (1, note), t + ticks * 0.2);
    }
    track.updateMatchedPairs();
    track.addEvent (MidiMessage::endOfTrack(), bars * 4.0 * ticks);

    MidiFile mf;
    mf.setTicksPerQuarterNote (ticks);
    mf.addTrack (track);

    String name = section == dv::Section::Groove
                    ? currentGroove().name + " - " + dv::levelName (opts.level) + " - " + String (bars) + (bars == 1 ? " bar" : " bars")
                    : String (dv::sectionName (section)) + " - " + currentGroove().name;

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
    root.setProperty ("version", 1, nullptr);
    root.setProperty ("grooveIndex", grooveIndex, nullptr);
    root.setProperty ("selectedKit", selectedKit, nullptr);
    root.setProperty ("layer", layerKits, nullptr);
    root.setProperty ("seed", (int) variationSeed, nullptr);

    if (grooveEdited)
    {
        ValueTree g ("EditedGroove");
        g.setProperty ("name", editedGroove.name, nullptr);
        for (int l = 0; l < dv::numLanes; ++l)
            g.setProperty ("lane" + String (l), editedGroove.lanes[(size_t) l], nullptr);
        root.appendChild (g, nullptr);
    }

    root.appendChild (params.copyState(), nullptr);

    auto xml = root.createXml();

    for (int i = 0; i < numSlots; ++i)
    {
        auto* slotXml = xml->createNewChildElement ("Slot");
        slotXml->setAttribute ("index", i);

        StringArray notes;
        for (auto n : slots[(size_t) i].notes) notes.add (String (n));
        slotXml->setAttribute ("notes", notes.joinIntoString (","));
        slotXml->setAttribute ("kitName", slotKitName[(size_t) i]);

        const ScopedLock sl (slotLock);
        if (auto* inst = slots[(size_t) i].instance.get())
        {
            slotXml->addChildElement (slots[(size_t) i].description.createXml().release());
            MemoryBlock state;
            inst->getStateInformation (state);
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

    grooveIndex = xml->getIntAttribute ("grooveIndex", 0);
    selectedKit = jlimit (0, numSlots - 1, xml->getIntAttribute ("selectedKit", 0));
    layerKits = xml->getBoolAttribute ("layer", false);
    variationSeed = (uint32) jmax (1, xml->getIntAttribute ("seed", 1));

    grooveEdited = false;
    if (auto* g = xml->getChildByName ("EditedGroove"))
    {
        editedGroove.name = g->getStringAttribute ("name");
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

        auto notes = StringArray::fromTokens (slotXml->getStringAttribute ("notes"), ",", {});
        for (int l = 0; l < jmin (dv::numLanes, notes.size()); ++l)
            slots[(size_t) i].notes[(size_t) l] = notes[l].getIntValue();
        slotKitName[(size_t) i] = slotXml->getStringAttribute ("kitName");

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
