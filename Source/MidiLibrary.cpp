#include "MidiLibrary.h"

using namespace juce;

void dvLog (const String& message);   // PluginProcessor.cpp

static File dvSettingsFolder()
{
   #if JUCE_MAC
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Application Support/Drum Vault");
   #else
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Drum Vault");
   #endif
    f.createDirectory();
    return f;
}

MidiLibrary::MidiLibrary() : Thread ("Drum Vault MIDI library")
{
    roots = StringArray::fromLines (rootsFile().loadFileAsString());
    roots.removeEmptyStrings();
    rescan();
}

MidiLibrary::~MidiLibrary()
{
    stopThread (5000);
}

File MidiLibrary::rootsFile() const { return dvSettingsFolder().getChildFile ("Groove folders.txt"); }

void MidiLibrary::saveRoots() const
{
    const ScopedLock sl (lock);
    rootsFile().replaceWithText (roots.joinIntoString ("\n"));
}

StringArray MidiLibrary::getRoots() const
{
    const ScopedLock sl (lock);
    return roots;
}

void MidiLibrary::addRoot (const File& folder)
{
    {
        const ScopedLock sl (lock);
        roots.addIfNotAlreadyThere (folder.getFullPathName());
    }
    saveRoots();
    rescan();
}

void MidiLibrary::removeRoot (int index)
{
    {
        const ScopedLock sl (lock);
        roots.remove (index);
    }
    saveRoots();
    rescan();
}

void MidiLibrary::findAutomatically()
{
    autoFind = true;
    rescan();
}

void MidiLibrary::rescan()
{
    stopThread (5000);
    startThread (Priority::low);
}

String MidiLibrary::getStatus() const
{
    const ScopedLock sl (lock);
    return status;
}

std::vector<MidiLibrary::Entry> MidiLibrary::getEntries() const
{
    const ScopedLock sl (lock);
    return entries;
}

StringArray MidiLibrary::getFolders() const
{
    const ScopedLock sl (lock);
    StringArray f;
    for (auto& e : entries)
        f.addIfNotAlreadyThere (e.folder);
    return f;
}

void MidiLibrary::run()
{
    {
        const ScopedLock sl (lock);
        status = "Looking for MIDI grooves...";
    }
    sendChangeMessage();

    if (autoFind)
    {
        autoFind = false;
        // Look where drum libraries usually live, for folders that hold MIDI files.
        const File home = File::getSpecialLocation (File::userHomeDirectory);
        Array<File> places { File ("/Users/Shared"), File ("/Library/Application Support/Toontrack"),
                             home.getChildFile ("Documents"), home.getChildFile ("Music"),
                             home.getChildFile ("Library/Application Support/Toontrack") };
        for (auto& v : File ("/Volumes").findChildFiles (File::findDirectories, false))
            places.add (v);

        int visited = 0;
        const auto startMs = Time::getMillisecondCounter();
        StringArray found;
        for (auto& place : places)
        {
            if (! place.isDirectory()) continue;
            for (const auto& entry : RangedDirectoryIterator (place, true, "*.mid;*.midi", File::findFiles))
            {
                // Don't spend forever on huge drives.
                if (threadShouldExit() || ++visited > 200000 || Time::getMillisecondCounter() - startMs > 120000) break;
                // Use the top folder inside 'place' as the root, e.g. /Users/Shared/Abbey Road 60s Drummer
                auto f = entry.getFile();
                auto rel = f.getRelativePathFrom (place);
                auto top = place.getChildFile (rel.upToFirstOccurrenceOf (File::getSeparatorString(), false, false));
                if (top.isDirectory())
                    found.addIfNotAlreadyThere (top.getFullPathName());
            }
        }

        {
            const ScopedLock sl (lock);
            for (auto& f : found)
                roots.addIfNotAlreadyThere (f);
        }
        saveRoots();
        dvLog ("Found " + String (found.size()) + " folders with MIDI grooves");
    }

    std::vector<Entry> found;
    for (auto& r : getRoots())
    {
        const File root (r);
        if (! root.isDirectory()) continue;

        for (const auto& entry : RangedDirectoryIterator (root, true, "*.mid;*.midi", File::findFiles))
        {
            if (threadShouldExit()) return;
            auto f = entry.getFile();
            auto folder = f.getParentDirectory().getRelativePathFrom (root.getParentDirectory())
                              .replace (File::getSeparatorString(), " / ");
            found.push_back ({ f, folder, f.getFileNameWithoutExtension() });
            if (found.size() > 50000) break;
        }
    }

    std::sort (found.begin(), found.end(), [] (const Entry& a, const Entry& b)
    {
        const int c = a.folder.compareNatural (b.folder);
        return c != 0 ? c < 0 : a.name.compareNatural (b.name) < 0;
    });

    {
        const ScopedLock sl (lock);
        entries = std::move (found);
        status = entries.empty() ? String ("No MIDI grooves yet. Add a folder that has MIDI files in it.")
                                 : String ((int) entries.size()) + " MIDI grooves";
    }
    sendChangeMessage();
}

bool MidiLibrary::loadGroove (const File& file, dv::Style style, dv::Groove& out)
{
    FileInputStream in (file);
    MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in))
        return false;

    const double tpq = mf.getTimeFormat() > 0 ? (double) mf.getTimeFormat() : 960.0;
    std::vector<dv::MidiNote> notes;
    double lastBeat = 0.0;

    for (int t = 0; t < mf.getNumTracks(); ++t)
        for (auto* e : *mf.getTrack (t))
            if (e->message.isNoteOn())
            {
                const double beat = e->message.getTimeStamp() / tpq;
                notes.push_back ({ beat, e->message.getNoteNumber(), e->message.getFloatVelocity() });
                lastBeat = jmax (lastBeat, beat);
            }

    if (notes.empty())
        return false;

    std::sort (notes.begin(), notes.end(), [] (const dv::MidiNote& a, const dv::MidiNote& b) { return a.beat < b.beat; });

    out = {};
    out.name = file.getFileNameWithoutExtension();
    out.folder = file.getParentDirectory().getFileName();
    out.style = style;
    out.midi = std::move (notes);
    out.midiBars = jlimit (1, 64, (int) std::floor (lastBeat / 4.0) + 1);
    for (auto& l : out.lanes) l = String().paddedRight ('.', 16);
    return true;
}
