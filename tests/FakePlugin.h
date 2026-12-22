// A stand-in drum plugin for the checks: it can be slow, fail to load, or be busy.
#pragma once
#include "../Source/PluginProcessor.h"
using namespace juce;

static std::atomic<int> alive { 0 };

struct FakeDrums : public AudioPluginInstance
{
    explicit FakeDrums (const String& n) : AudioPluginInstance (BusesProperties().withOutput ("Out", AudioChannelSet::stereo(), true)), name (n) { ++alive; }
    ~FakeDrums() override { --alive; }
    const String getName() const override { return name; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (AudioBuffer<float>& b, MidiBuffer& m) override
    {
        for (const auto meta : m)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn()) { ++held[(size_t) msg.getNoteNumber()]; ++noteOns; }
            else if (msg.isNoteOff()) held[(size_t) msg.getNoteNumber()] = 0;
            else if (msg.isAllNotesOff()) held.fill (0);
        }
        sawOffline = sawOffline || isNonRealtime();
        for (int ch = 0; ch < b.getNumChannels(); ++ch) FloatVectorOperations::fill (b.getWritePointer (ch), 0.1f, b.getNumSamples());
    }
    int heldNotes() const { int n = 0; for (auto h : held) n += h > 0; return n; }
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const String getProgramName (int) override { return {}; }
    void changeProgramName (int, const String&) override {}
    void getStateInformation (MemoryBlock& m) override
    {
        if (whileSaving) whileSaving();
        m.replaceAll (kit.toRawUTF8(), kit.getNumBytesAsUTF8());
    }
    void setStateInformation (const void* d, int n) override { kit = String::fromUTF8 ((const char*) d, n); }
    void fillInPluginDescription (PluginDescription& d) const override { d.name = name; d.pluginFormatName = "Fake"; d.fileOrIdentifier = "fake:" + name; }

    String name, kit { "default kit" };
    std::array<int, 128> held {};
    int noteOns = 0;
    bool sawOffline = false;
    std::function<void()> whileSaving;
};

// "Slow" takes 150 ms to load, "Missing" fails, anything else takes 10 ms.
struct FakeFormat : public AudioPluginFormat
{
    String getName() const override { return "Fake"; }
    void findAllTypesForFile (OwnedArray<PluginDescription>&, const String&) override {}
    bool fileMightContainThisPluginType (const String& f) override { return f.startsWith ("fake:"); }
    String getNameOfPluginFromIdentifier (const String& f) override { return f; }
    bool pluginNeedsRescanning (const PluginDescription&) override { return false; }
    bool doesPluginStillExist (const PluginDescription&) override { return true; }
    bool canScanForPlugins() const override { return false; }
    bool isTrivialToScan() const override { return true; }
    StringArray searchPathsForPlugins (const FileSearchPath&, bool, bool) override { return {}; }
    FileSearchPath getDefaultLocationsToSearch() override { return {}; }
    void createPluginInstance (const PluginDescription& d, double, int, PluginCreationCallback cb) override
    {
        const auto n = d.name;
        Timer::callAfterDelay (n == "Slow" ? 150 : 10, [n, cb]
        {
            if (n == "Missing") cb (nullptr, "not installed");
            else cb (std::make_unique<FakeDrums> (n), {});
        });
    }
    bool requiresUnblockedMessageThreadDuringCreation (const PluginDescription&) const override { return false; }
};

static PluginDescription desc (const String& n)
{
    PluginDescription d; d.name = n; d.pluginFormatName = "Fake"; d.fileOrIdentifier = "fake:" + n; d.isInstrument = true; return d;
}
