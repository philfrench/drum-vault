#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Lists every instrument Audio Unit installed on this Mac (Superior Drummer 3, Kontakt...)
// by asking macOS directly. Nothing gets loaded, so it's instant and can't hang on a slow plugin.
juce::Array<juce::PluginDescription> listInstrumentAudioUnits();
