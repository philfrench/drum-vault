#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_events/juce_events.h>
#include "Grooves.h"

// Your own MIDI grooves: every .mid file inside the folders you add (for example the MIDI folders that
// come with Superior Drummer, Abbey Road drums or any other library), sorted by the folders they're in.
// Shared by every copy of Drum Vault that's open.
class MidiLibrary : public juce::ChangeBroadcaster,
                    private juce::Thread
{
public:
    struct Entry
    {
        juce::File file;
        juce::String folder;   // e.g. "Abbey Road 60s Drummer / Grooves / Rock"
        juce::String name;
    };

    MidiLibrary();
    ~MidiLibrary() override;

    juce::StringArray getRoots() const;
    void addRoot (const juce::File& folder);
    void removeRoot (int index);
    void findAutomatically();   // looks in the usual places libraries are installed
    void rescan();

    bool isScanning() const { return isThreadRunning(); }
    juce::String getStatus() const;
    std::vector<Entry> getEntries() const;
    juce::StringArray getFolders() const;

    // Reads a MIDI file into a groove. Notes are kept as they are (already mapped for that library).
    static bool loadGroove (const juce::File& file, dv::Style style, dv::Groove& out);

private:
    void run() override;
    void saveRoots() const;
    juce::File rootsFile() const;

    mutable juce::CriticalSection lock;
    juce::StringArray roots;
    std::vector<Entry> entries;
    juce::String status;
    bool autoFind = false;
};
