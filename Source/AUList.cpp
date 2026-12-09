#include "AUList.h"

#if JUCE_MAC
 #include <AudioToolbox/AudioToolbox.h>

static juce::String fourCC (OSType t)
{
    const juce::juce_wchar s[4] = { (juce::juce_wchar) ((t >> 24) & 0xff), (juce::juce_wchar) ((t >> 16) & 0xff),
                                    (juce::juce_wchar) ((t >> 8) & 0xff),  (juce::juce_wchar) (t & 0xff) };
    return juce::String (s, 4);
}
#endif

juce::Array<juce::PluginDescription> listInstrumentAudioUnits()
{
    juce::Array<juce::PluginDescription> out;

   #if JUCE_MAC
    const OSType ourCode = ((OSType) 'P' << 24) | ((OSType) 'h' << 16) | ((OSType) 'f' << 8) | (OSType) 'r';

    AudioComponentDescription want {};
    want.componentType = kAudioUnitType_MusicDevice;

    AudioComponent comp = nullptr;
    while ((comp = AudioComponentFindNext (comp, &want)) != nullptr)
    {
        AudioComponentDescription d {};
        if (AudioComponentGetDescription (comp, &d) != noErr || d.componentManufacturer == ourCode)
            continue;

        juce::String full;
        CFStringRef cf = nullptr;
        if (AudioComponentCopyName (comp, &cf) == noErr && cf != nullptr)
        {
            full = juce::String::fromCFString (cf);
            CFRelease (cf);
        }

        juce::PluginDescription p;
        p.manufacturerName = full.containsChar (':') ? full.upToFirstOccurrenceOf (":", false, false).trim() : fourCC (d.componentManufacturer);
        p.name = full.containsChar (':') ? full.fromFirstOccurrenceOf (":", false, false).trim() : full;
        if (p.name.isEmpty()) p.name = fourCC (d.componentSubType);
        p.descriptiveName = p.name;
        p.pluginFormatName = "AudioUnit";
        p.category = "Synth";
        p.isInstrument = true;
        p.numInputChannels = 0;
        p.numOutputChannels = 2;
        p.fileOrIdentifier = "AudioUnit:Synths/aumu," + fourCC (d.componentSubType) + "," + fourCC (d.componentManufacturer);

        UInt32 v = 0;
        if (AudioComponentGetVersion (comp, &v) == noErr)
            p.version = juce::String ((int) (v >> 16)) + "." + juce::String ((int) ((v >> 8) & 0xff)) + "." + juce::String ((int) (v & 0xff));

        p.uniqueId = p.deprecatedUid = p.fileOrIdentifier.hashCode();
        out.add (p);
    }

    std::sort (out.begin(), out.end(), [] (const juce::PluginDescription& a, const juce::PluginDescription& b)
    {
        return a.manufacturerName.compareIgnoreCase (b.manufacturerName) < 0
            || (a.manufacturerName.equalsIgnoreCase (b.manufacturerName) && a.name.compareIgnoreCase (b.name) < 0);
    });
   #endif

    return out;
}
