#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

// The groove library and the pure functions that turn a groove into notes.
// Live playback and MIDI export both use these, so what you hear is exactly what you drag into Logic.

namespace dv
{
constexpr int numLanes = 6;
constexpr int stepsPerBar = 16;
constexpr int numLevels = 5;  // Empty, Light, Medium, Heavy, Intense

// What kind of kit is loaded. It decides what the six lanes mean and which grooves are offered.
enum class Style { Orchestral = 0, DrumKit = 1 };

const char* styleName (Style s);
const char* laneName (Style s, int lane);
const char* laneHint (Style s, int lane);
std::array<int, numLanes> defaultNotes (Style s);

inline const char* levelName (int level)
{
    static const char* names[] = { "Empty", "Light", "Medium", "Heavy", "Intense" };
    return names[juce::jlimit (0, numLevels - 1, level)];
}

// One groove: 1, 2 or 4 bars of 16ths per lane. 'X' = accent, 'x' = soft, '.' = rest.
struct Groove
{
    juce::String name, tag;
    Style style = Style::Orchestral;
    std::array<juce::String, numLanes> lanes;

    int bars() const { return juce::jmax (1, lanes[0].length() / stepsPerBar); }
    int steps() const { return bars() * stepsPerBar; }
    char at (int lane, int step) const
    {
        const auto& r = lanes[(size_t) lane];
        return step < r.length() ? (char) r[step] : '.';
    }
};

const std::vector<Groove>& grooveLibrary();
int firstGrooveOfStyle (Style s);

struct Hit
{
    double beat = 0.0;    // quarter notes from the start
    int lane = 0;
    float velocity = 1.0f;
};

struct PlayOptions
{
    int level = 3;
    float humanise = 0.25f;
    float swing = 0.0f;
    int fillEvery = 2;     // 0 = never
    juce::uint32 seed = 1;
};

// The intensity ladder, per style.
char applyLevel (Style style, int level, int lane, char ch, int step);

// One bar of the groove (bar index wraps round multi-bar grooves). Hits start at beat 0.
std::vector<Hit> renderGrooveBar (const Groove& g, const PlayOptions& o, int barIndex, bool isFillBar, float velocityScale = 1.0f);

enum class Section { Groove = 0, Explore = 1, IntoCombat = 2, CombatLoop = 3, OutOfCombat = 4 };
const char* sectionName (Section s);

// Bars of the groove loop: at least the groove's own length, rounded up to whole repeats of it.
int grooveLoopBars (const Groove& g, int lengthBars);

// Render a whole section. 'bars' is the section length. IntoCombat also adds the landing hit at the
// start of the bar after it, so it lands right where combat begins.
std::vector<Hit> renderSection (Section s, const Groove& g, PlayOptions o, int bars);

// A slightly different version of a groove (New variation). Same seed = same result.
Groove makeVariation (const Groove& g, juce::uint32 seed);
} // namespace dv
