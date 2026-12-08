#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

// The groove library and the pure functions that turn a groove into notes.
// Everything here is used by both live playback and MIDI export, so what you
// hear is exactly what gets dragged into Logic.

namespace dv
{
constexpr int numLanes = 6;   // Low, Mid, High, Rim, Metal, Swell
constexpr int stepsPerBar = 16;
constexpr int numLevels = 5;  // Empty, Light, Medium, Heavy, Intense

inline const char* laneName (int lane)
{
    static const char* names[] = { "Low", "Mid", "High", "Rim", "Metal", "Swell" };
    return names[juce::jlimit (0, numLanes - 1, lane)];
}

inline const char* levelName (int level)
{
    static const char* names[] = { "Empty", "Light", "Medium", "Heavy", "Intense" };
    return names[juce::jlimit (0, numLevels - 1, level)];
}

// One groove = one bar of 16ths per lane. 'X' = accent, 'x' = soft, '.' = rest.
struct Groove
{
    juce::String name, tag;
    std::array<juce::String, numLanes> lanes;
};

const std::vector<Groove>& grooveLibrary();

// A single drum hit, positioned in quarter notes from the start of the sequence.
struct Hit
{
    double beat = 0.0;  // in quarter notes
    int lane = 0;
    float velocity = 1.0f; // 0..1
};

struct PlayOptions
{
    int level = 3;
    float humanise = 0.25f; // 0..1
    float swing = 0.0f;     // 0..1 (0 = straight, 1 = full triplet swing)
    int fillEvery = 2;      // 0 = never, else every N bars on the last bar
    juce::uint32 seed = 1;  // changes when you press New variation
};

// Apply the intensity ladder to a pattern character for a lane and step.
char applyLevel (int level, int lane, char ch, int step);

// One bar of hits for a groove, starting at beat 0.
std::vector<Hit> renderGrooveBar (const Groove& g, const PlayOptions& o, int barIndex, bool isFillBar);

// Whole sequences used for playback loops and MIDI drag.
enum class Section { Groove, Explore, IntoCombat, CombatLoop, OutOfCombat };
const char* sectionName (Section s);
int sectionBars (Section s, int grooveBars);

// Render 'bars' bars of a section. Hits are in quarter notes from 0.
std::vector<Hit> renderSection (Section s, const Groove& g, PlayOptions o, int bars);

// Mutate a groove a little (New variation). Deterministic per seed.
Groove makeVariation (const Groove& g, juce::uint32 seed);
} // namespace dv
