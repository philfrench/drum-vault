#include "Grooves.h"

namespace dv
{
//==============================================================================
const char* styleName (Style s)
{
    return s == Style::DrumKit ? "Drum kit" : "Orchestral";
}

const char* laneName (Style s, int lane)
{
    static const char* orch[] = { "Big drums", "Toms", "Snares", "Sticks", "Metal", "Rolls" };
    static const char* kit[]  = { "Kick", "Snare", "Hi-hat", "Open hat", "Crash", "Toms" };
    lane = juce::jlimit (0, numLanes - 1, lane);
    return s == Style::DrumKit ? kit[lane] : orch[lane];
}

const char* laneHint (Style s, int lane)
{
    static const char* orch[] = { "Taiko, gran cassa, big ensemble hits", "Toms, mid drums, ensemble toms",
                                  "Snares, small drums, high taikos", "Rim clicks, sticks, claps, wood",
                                  "Crashes, anvils, metal hits", "Cymbal rolls, swells, drum rolls" };
    static const char* kit[]  = { "Bass drum", "Snare drum", "Closed hi-hat", "Open hi-hat or ride",
                                  "Crash cymbal", "Toms for fills" };
    lane = juce::jlimit (0, numLanes - 1, lane);
    return s == Style::DrumKit ? kit[lane] : orch[lane];
}

std::array<int, numLanes> defaultNotes (Style s)
{
    if (s == Style::DrumKit)
        return { 36, 38, 42, 46, 49, 45 }; // General MIDI drum map
    return { 36, 45, 38, 37, 49, 51 };
}

//==============================================================================
static Groove G (Style style, const char* name, const char* tag, std::initializer_list<const char*> lanes)
{
    Groove g;
    g.name = name;
    g.tag = tag;
    g.style = style;

    int len = stepsPerBar, i = 0;
    for (auto* l : lanes) len = juce::jmax (len, (int) strlen (l));
    len = ((len + stepsPerBar - 1) / stepsPerBar) * stepsPerBar;

    for (auto* l : lanes)
        if (i < numLanes)
            g.lanes[(size_t) i++] = juce::String (l).paddedRight ('.', len);
    for (; i < numLanes; ++i)
        g.lanes[(size_t) i] = juce::String().paddedRight ('.', len);
    return g;
}

const std::vector<Groove>& grooveLibrary()
{
    constexpr auto O = Style::Orchestral;
    constexpr auto K = Style::DrumKit;

    // Lanes, orchestral: Big drums, Toms, Snares, Sticks, Metal, Rolls
    // Lanes, drum kit:   Kick, Snare, Hi-hat, Open hat, Crash, Toms
    static const std::vector<Groove> lib = {
        // ---------------- Orchestral / combat ----------------
        G (O, "Taiko march",      "March",   { "X...x.x.X..x.x..", "..x.X..x..x.X.xx", "x.x.x.x.x.x.x.x.", "....X.......X...", "X.......x.......", "" }),
        G (O, "War gallop",       "Driving", { "X.xxX.xxX.xxX.xx", ".x..X.x..x..X.xx", "xxxxxxxxxxxxxxxx", "....X.......X...", "X...............", "" }),
        G (O, "Half-time stomp",  "Heavy",   { "X.....x...x.....", "........X.....x.", "x.x.x.x.x.x.x.xx", "........X.......", "........X.......", "X..............." }),
        G (O, "Tribal tom run",   "Tribal",  { "X..x..X..x..X...", ".x..x..x..x..xxx", "x.xx.xx.xx.xx.x.", "..........X.....", "X.......X.......", "" }),
        G (O, "Euclidean 5/16",   "Euclid",  { "X..x..x..x..x...", "..x...x...x...x.", "x.xx.x.xx.x.xx.x", "....X.......X...", "X...............", "" }),
        G (O, "Euclidean 7/16",   "Euclid",  { "X.x.x.x..x.x.x..", "...x...x...x..x.", "x.x.xx.x.x.xx.x.", "..X.....X.......", "X.......x.......", "" }),
        G (O, "Ostinato pulse",   "Tension", { "X...X...X...X...", "..x...x...x...x.", "x.x.x.x.x.x.x.x.", "", "X...............", "" }),
        G (O, "Battle cry hits",  "Stabs",   { "X.....X.....X.X.", "X.....X.....X.X.", "..............xx", "X...............", "X.....X.........", "" }),
        G (O, "Heartbeat",        "Tension", { "X..x........X..x", "", "....x.......x...", "", "", "" }),
        G (O, "Siege engine",     "Heavy",   { "X.......X.x.....", "....X.......X...", "x.x.x.x.x.x.x.x.", "....X.......X...", "X.......X.......", "............x.X." }),
        G (O, "Skirmish 16ths",   "Driving", { "X..xX..xX..xX..x", "..x...x...x...x.", "xxxxXxxxxxxxXxxx", "....X.......X...", "X.......X.......", "" }),
        G (O, "Cavalry charge",   "Driving", { "X.xX.xX.xX.xX.xx", "x..x..x..x..x..x", "xxxxxxxxxxxxxxxx", "X.......X.......", "X...X...X...X...", "" }),
        G (O, "Ritual drums",     "Tribal",  { "X..x.x..X..x.x..", ".x.....x.x.....x", "..x.x.....x.x...", "x.......x.......", "", "" }),
        G (O, "Boss approach",    "Heavy",   { "X.......X.......", "......x.......x.", "x...x...x...x...", "", "X...............", "........x.x.xxXX" }),
        G (O, "Dungeon crawl",    "Sneaky",  { "X.....x.........", "........x.....x.", "..x...x...x...x.", "....x.......x...", "", "" }),
        G (O, "Shield wall",      "March",   { "X...X...X...X...", "..X...X...X...X.", "x.x.x.x.x.x.x.x.", "", "X.......X.......", "" }),
        G (O, "Thunder rolls",    "Rolls",   { "X...............", "X.xxX.xxX.xxXxxx", "xxxxxxxxxxxxxxxx", "", "X...............", "........xxxxxxXX" }),
        G (O, "Last stand",       "Heavy",   { "X.x.X.x.X.x.X.xx", "..X...X...X..XXX", "xxxxxxxxxxxxxxxx", "....X.......X...", "X...X...X...X...", "" }),
        G (O, "Stealth pulse",    "Sneaky",  { "x.......x.......", "....x.......x...", "..x...x...x...x.", "", "", "" }),
        G (O, "Victory march",    "March",   { "X...X...X.X.X...", "..x...x.....x.x.", "xxxxxxxxxxxxxxxx", "....X.......X...", "X.......X...X...", "............x.X." }),
        G (O, "War drums",        "2 bars",  { "X...x.x.X...x.x." "X...x.x.X.x.X.X.",
                                               "..x...x...x...x." "..x...x...x.XXXX",
                                               "x.x.x.x.x.x.x.x." "x.x.x.x.xxxxxxxx",
                                               "....X.......X..." "....X...........",
                                               "X..............." "................",
                                               "................" "........x.x.xxXX" }),
        G (O, "Epic ostinato",    "2 bars",  { "X.....X.....X..." "X.....X...X.X...",
                                               "..x.x...x.x...x." "..x.x...x.x.x.xx",
                                               "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x.",
                                               "................" "............X.X.",
                                               "X..............." "................", "" }),
        G (O, "Heavy march",      "2 bars",  { "X.......X...X..." "X.......X.X.X.X.",
                                               "....X.......X..." "....X.......XXXX",
                                               "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.xxxx",
                                               "....X.......X..." "....X...........",
                                               "X..............." "........X.......", "" }),
        G (O, "Rising siege",     "4 bars",  { "X.......X......." "X.......X...x..." "X...x...X...x..." "X.x.X.x.X.x.XXXX",
                                               "................" "....x.......x..." "..x.X...x.x.X..." "..x.X.x.xxxxXXXX",
                                               "x...x...x...x..." "x.x.x.x.x.x.x.x." "xxxxxxxxxxxxxxxx" "xxxxxxxxxxxxxxxx",
                                               "................" "................" "....X.......X..." "....X.......X...",
                                               "X..............." "................" "X..............." "............X...",
                                               "................" "................" "................" "........x...X..." }),

        // ---------------- Drum kit ----------------
        G (K, "Straight rock",    "Basic",   { "X.......X.X.....", "....X.......X...", "X.x.X.x.X.x.X.x.", "", "X...............", "" }),
        G (K, "Half-time heavy",  "Heavy",   { "X.....X...X.....", "........X.......", "X.x.X.x.X.x.X.x.", "", "X...............", "" }),
        G (K, "Four on the floor","Driving", { "X...X...X...X...", "....X.......X...", "X...X...X...X...", "..X...X...X...X.", "X...............", "" }),
        G (K, "Punk drive",       "Driving", { "X.X.....X.X.X...", "....X.......X...", "XxXxXxXxXxXxXxXx", "", "X...............", "" }),
        G (K, "Breakbeat",        "Groove",  { "X.X.......XX....", "....X..x.x..X..x", "X.x.X.x.X.x.X.x.", "", "", "" }),
        G (K, "Funk 16ths",       "Groove",  { "X..x..X...X..x..", "....X..x.x..X...", "xxXxxxXxxxXxxxXx", "", "", "" }),
        G (K, "Shuffle drive",    "Groove",  { "X.....X.X.....X.", "....X.......X...", "X..xX..xX..xX..x", "", "X...............", "" }),
        G (K, "Ride groove",      "Groove",  { "X.......X.x.....", "....X.......X...", "..x...x...x...x.", "X.xXX.xXX.xXX.xX", "", "" }),
        G (K, "Tom tribal kit",   "Tribal",  { "X.....X...X.....", "", "", "", "X...............", "..X.X..x.XX.X.Xx" }),
        G (K, "Double kick chase","Heavy",   { "XxXxXxXxXxXxXxXx", "....X.......X...", "X...X...X...X...", "", "X.......X.......", "" }),
        G (K, "Blast",            "Intense", { "X.X.X.X.X.X.X.X.", ".X.X.X.X.X.X.X.X", "", "X.X.X.X.X.X.X.X.", "X...............", "" }),
        G (K, "Trap half-time",   "Modern",  { "X......X..X.....", "........X.......", "XxXxXxXxXxXxXxxx", "", "", "" }),
        G (K, "Stealth pulse",    "Sneaky",  { "X.........X.....", "............x...", "x.x.x.x.x.x.x.x.", "", "", "" }),
        G (K, "Rock with fill",   "2 bars",  { "X.......X.X....." "X.......X.......",
                                               "....X.......X..." "....X...xxXX....",
                                               "X.x.X.x.X.x.X.x." "X.x.X.x.........",
                                               "", "X...............",
                                               "................" "............XxXx" }),
        G (K, "Action chase",     "2 bars",  { "X..X..X.X..X..X." "X..X..X.X..X....",
                                               "....X.......X..." "....X.......X.XX",
                                               "XxXxXxXxXxXxXxXx" "XxXxXxXxXxXx....",
                                               "", "X...............", "" }),
        G (K, "Syncopated stab",  "2 bars",  { "X..X..X...X....." "X..X..X...X.X.X.",
                                               "....X.......X..." "....X..x....X...",
                                               "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x.",
                                               "..............X." "..............X.",
                                               "X...............", "" }),
        G (K, "Verse build",      "4 bars",  { "X.......X......." "X.......X.x....." "X..x....X.x....." "X..x..X.X.x.X.X.",
                                               "....x.......x..." "....X.......X..." "....X.......X..." "....X..x.xxxXXXX",
                                               "x...x...x...x..." "x.x.x.x.x.x.x.x." "X.x.X.x.X.x.X.x." "XxXxXxXxXxXx....",
                                               "",
                                               "................" "................" "X..............." "................",
                                               "................" "................" "................" "........xx..X.X." }),
        G (K, "Battle rock",      "4 bars",  { "X.X...X.X.X...X." "X.X...X.X.X...X." "X.X...X.X.X...X." "X.X.X.X.X.X.X.X.",
                                               "....X.......X..." "....X.......X..." "....X.......X..." "....X...X.X.XXXX",
                                               "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.........",
                                               "",
                                               "X..............." "................" "X..............." "................",
                                               "................" "................" "................" "............XxXx" }),
    };
    return lib;
}

int firstGrooveOfStyle (Style s)
{
    const auto& lib = grooveLibrary();
    for (int i = 0; i < (int) lib.size(); ++i)
        if (lib[(size_t) i].style == s)
            return i;
    return 0;
}

//==============================================================================
char applyLevel (Style style, int level, int lane, char ch, int step)
{
    const int s16 = step % stepsPerBar;

    if (style == Style::DrumKit)
    {
        // Kick, Snare, Hi-hat, Open hat, Crash, Toms
        if (ch == '.')
        {
            if (level == 4 && lane == 2) return 'x';                      // 16th hats
            if (level == 4 && lane == 1 && (s16 % 8) == 7) return 'x';    // ghost snares
            if (level <= 3 && lane == 2 && (s16 % 4) == 0) return 'x';   // keep a quiet hat pulse
            return '.';
        }
        switch (level)
        {
            case 0:  if (lane == 0 && ch == 'X' && (s16 % 8) == 0) return 'X';
                     if (lane == 2 && (s16 % 4) == 0) return 'x';
                     return '.';
            case 1:  if (lane == 0 && ch == 'X') return 'X';
                     if (lane == 1 && ch == 'X') return 'X';
                     if (lane == 2 && (s16 % 4) == 0) return ch;
                     return '.';
            case 2:  if (lane == 0) return ch;
                     if (lane == 1) return ch == 'X' ? 'X' : '.';
                     if (lane == 2) return (s16 % 2) == 0 ? ch : '.';
                     if (lane == 4) return s16 == 0 ? ch : '.';
                     return '.';
            case 3:  return lane <= 4 ? ch : (ch == 'X' ? 'X' : '.');
            default: return ch;
        }
    }

    // Orchestral: Big drums, Toms, Snares, Sticks, Metal, Rolls
    if (ch == '.')
    {
        if (level == 4 && lane == 2) return 'x';
        if (level == 4 && lane == 1 && (s16 % 4) == 3) return 'x';
        return '.';
    }
    switch (level)
    {
        case 0:  return (lane == 0 && ch == 'X' && (s16 % 8) == 0) ? 'X' : '.';
        case 1:  return (lane <= 1 && ch == 'X') ? 'X' : '.';
        case 2:  return lane == 0 ? ch : ((lane <= 3 && ch == 'X') ? 'X' : '.');
        case 3:  return lane <= 4 ? ch : '.';
        default: return ch;
    }
}

static double swingOffset (int step, float swing)
{
    return (step % 2) == 1 ? (double) swing * (1.0 / 12.0) : 0.0;
}

static int fillStartFor (int level) { return level >= 3 ? 8 : 12; }

// The fill that replaces the end of a bar. Returns 0 when the fill doesn't touch this lane/step.
static char fillChar (Style style, int level, int lane, int s16)
{
    if (s16 < fillStartFor (level))
        return 0;

    if (style == Style::DrumKit)
    {
        // Snare run into a tom run, kick underneath, hats and cymbals drop out.
        const bool tomHalf = s16 >= 12;
        switch (lane)
        {
            case 0:  return (s16 % 4 == 0) ? 'X' : '.';
            case 1:  return tomHalf ? ((s16 % 2) ? 'x' : '.') : ((s16 % 2) ? 'x' : 'X');
            case 5:  return tomHalf ? ((s16 % 2) ? 'x' : 'X') : '.';
            default: return '.';
        }
    }

    // Orchestral: toms and snares take over, big drum on the beat.
    switch (lane)
    {
        case 0:  return (s16 % 4 == 0) ? 'X' : '.';
        case 1:  return (s16 % 2) ? 'x' : 'X';
        case 2:  return s16 >= 12 ? 'x' : '.';
        default: return '.';
    }
}

std::vector<Hit> renderGrooveBar (const Groove& g, const PlayOptions& o, int barIndex, bool isFillBar, float velocityScale)
{
    std::vector<Hit> hits;
    juce::Random rng ((juce::int64) o.seed * 7919 + barIndex * 104729 + 17);
    const int base = (barIndex % g.bars()) * stepsPerBar;
    const bool fill = isFillBar && o.level > 0;
    const int fillStart = fillStartFor (o.level);

    for (int lane = 0; lane < numLanes; ++lane)
    {
        for (int s = 0; s < stepsPerBar; ++s)
        {
            char ch = g.at (lane, base + s);
            const bool inFill = fill && s >= fillStart;

            if (inFill)
                ch = fillChar (g.style, o.level, lane, s);   // the fill plays as written
            else
                ch = applyLevel (g.style, o.level, lane, ch, s);

            if (ch == '.' || ch == 0)
                continue;

            float vel = (ch == 'X') ? 0.92f : 0.58f;
            if (inFill)
                vel = 0.55f + 0.45f * (float) (s - fillStart) / (float) (15 - fillStart); // crescendo

            vel += (rng.nextFloat() * 2.0f - 1.0f) * 0.18f * o.humanise;
            double timing = (rng.nextFloat() * 2.0 - 1.0) * 0.02 * o.humanise;
            if (s == 0 && timing < 0.0)
                timing = 0.0;

            hits.push_back ({ s * 0.25 + swingOffset (s, o.swing) + timing, lane,
                              juce::jlimit (0.05f, 1.0f, vel * velocityScale) });
        }
    }

    std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.beat < b.beat; });
    return hits;
}

//==============================================================================
const char* sectionName (Section s)
{
    switch (s)
    {
        case Section::Explore:     return "Explore";
        case Section::IntoCombat:  return "Into combat";
        case Section::CombatLoop:  return "Combat loop";
        case Section::OutOfCombat: return "Out of combat";
        case Section::Groove:
        default:                   return "Groove";
    }
}

int grooveLoopBars (const Groove& g, int lengthBars)
{
    const int gb = g.bars();
    const int bars = juce::jmax (lengthBars, gb);
    return ((bars + gb - 1) / gb) * gb;
}

static void append (std::vector<Hit>& out, const std::vector<Hit>& bar, double startBeat)
{
    for (auto h : bar)
    {
        h.beat += startBeat;
        out.push_back (h);
    }
}

// The lanes used for big unison hits, builds and cymbals in each style.
struct Roles { int low, mid, high, cymbal, roll; };
static Roles rolesFor (Style s)
{
    if (s == Style::DrumKit) return { 0, 1, 5, 4, 1 };  // kick, snare, toms, crash, snare roll
    return { 0, 1, 2, 4, 5 };                            // big drums, toms, snares, metal, rolls
}

// A build bar: the subdivisions speed up (8ths, then 16ths, then 32nds) and get louder, then a
// short breath before the downbeat. With 'accelerate' off it's a steady 8th-note bar (an earlier build bar).
static void buildBar (std::vector<Hit>& out, Style style, double start, float fromVel, float toVel,
                      bool accelerate, juce::Random& rng, float humanise)
{
    const auto r = rolesFor (style);
    auto add = [&] (double t, int lane, float v)
    {
        v += (rng.nextFloat() * 2.0f - 1.0f) * 0.1f * humanise;
        out.push_back ({ start + t, lane, juce::jlimit (0.05f, 1.0f, v) });
    };
    auto velAt = [&] (double t) { return fromVel + (toVel - fromVel) * (float) (t / 4.0); };

    for (int beat = 0; beat < 4; ++beat)
        add (beat, r.low, velAt (beat) + 0.05f);

    if (! accelerate)
    {
        for (double t = 0.0; t < 4.0; t += 0.5)
            add (t, r.mid, velAt (t));
        return;
    }

    for (double t = 0.0; t < 2.0; t += 0.5)    add (t, r.mid, velAt (t));
    for (double t = 2.0; t < 3.0; t += 0.25)   { add (t, r.mid, velAt (t)); add (t, r.high, velAt (t) - 0.15f); }
    for (double t = 3.0; t < 3.75; t += 0.125) { add (t, r.mid, velAt (t)); add (t, r.high, velAt (t) - 0.1f); }
    add (3.5, r.low, toVel);

    if (style == Style::Orchestral)
        add (0.0, r.roll, fromVel + 0.1f);   // a roll or swell under the whole bar
}

std::vector<Hit> renderSection (Section s, const Groove& g, PlayOptions o, int bars)
{
    std::vector<Hit> out;
    bars = juce::jmax (1, bars);
    juce::Random rng ((juce::int64) o.seed * 31 + 5);
    const auto r = rolesFor (g.style);

    auto isFill = [&o] (int bar, int total)
    {
        if (o.fillEvery <= 0) return false;
        return ((bar + 1) % o.fillEvery) == 0 || bar == total - 1;
    };

    // The groove with fills, plus a cymbal on the bar after each fill.
    auto grooveRun = [&] (const PlayOptions& opts, int total)
    {
        auto f = [&] (int b) { return isFill (b, total) && opts.level > 0; };
        for (int b = 0; b < total; ++b)
        {
            append (out, renderGrooveBar (g, opts, b, f (b)), b * 4.0);
            const bool afterFill = b > 0 ? f (b - 1) : f (total - 1); // the loop wraps round
            if (afterFill && opts.level >= 2)
                out.push_back ({ b * 4.0, r.cymbal, 0.9f });
        }
    };

    switch (s)
    {
        case Section::Groove:
            grooveRun (o, bars);
            break;

        case Section::Explore:
        {
            auto e = o;
            e.level = juce::jmin (o.level, 1);
            for (int b = 0; b < bars; ++b)
                append (out, renderGrooveBar (g, e, b, false, 0.8f), b * 4.0);
            break;
        }

        case Section::CombatLoop:
        {
            auto c = o;
            c.level = juce::jmax (o.level, 3);
            grooveRun (c, bars);
            break;
        }

        case Section::IntoCombat:
        {
            // The groove climbs in intensity, then one or two build bars, a breath, and a big
            // landing on the first beat of combat.
            const int target = juce::jmax (o.level, 3);
            const int buildBars = bars >= 4 ? 2 : 1;
            const int climbBars = bars - buildBars;

            for (int b = 0; b < climbBars; ++b)
            {
                auto c = o;
                const float t = climbBars > 1 ? (float) b / (float) (climbBars - 1) : 1.0f;
                c.level = juce::jlimit (1, target - 1, 1 + juce::roundToInt (t * (float) (target - 2)));
                append (out, renderGrooveBar (g, c, b, false, 0.65f + 0.25f * t), b * 4.0);
            }

            for (int i = 0; i < buildBars; ++i)
            {
                const bool last = i == buildBars - 1;
                const float from = last ? (buildBars == 2 ? 0.6f : 0.4f) : 0.35f;
                const float to = last ? 1.0f : 0.6f;
                buildBar (out, g.style, (climbBars + i) * 4.0, from, to, last, rng, o.humanise);
            }

            const double land = bars * 4.0;
            out.push_back ({ land, r.low, 1.0f });
            out.push_back ({ land, r.mid, 1.0f });
            out.push_back ({ land, r.cymbal, 1.0f });
            if (g.style == Style::Orchestral)
                out.push_back ({ land, r.high, 0.95f });
            break;
        }

        case Section::OutOfCombat:
        {
            // A final unison hit, then the groove winds down - fewer drums, quieter - until it's gone.
            out.push_back ({ 0.0, r.low, 1.0f });
            out.push_back ({ 0.0, r.mid, 0.95f });
            out.push_back ({ 0.0, r.high, 0.9f });
            out.push_back ({ 0.0, r.cymbal, 1.0f });

            if (bars == 1)
            {
                out.push_back ({ 1.5, r.low, 0.55f });
                out.push_back ({ 2.5, r.low, 0.3f });
                break;
            }

            const int start = juce::jmax (o.level, 2);
            for (int b = 0; b < bars - 1; ++b)
            {
                const float t = (float) b / (float) juce::jmax (1, bars - 2);
                auto c = o;
                c.level = juce::jlimit (0, 4, start - 1 - juce::roundToInt (t * (float) (start - 1)));
                const float scale = 0.75f - 0.5f * t;

                for (auto h : renderGrooveBar (g, c, b, false, scale))
                    if (b > 0 || h.beat >= 1.0)   // leave room after the final hit
                        out.push_back ({ h.beat + b * 4.0, h.lane, h.velocity });
            }

            const double lastBar = (bars - 1) * 4.0;
            out.push_back ({ lastBar, r.low, 0.35f });
            if (g.style == Style::Orchestral)
                out.push_back ({ lastBar, r.roll, 0.25f });
            break;
        }
    }

    std::sort (out.begin(), out.end(), [] (const Hit& a, const Hit& b) { return a.beat < b.beat; });
    return out;
}

Groove makeVariation (const Groove& g, juce::uint32 seed)
{
    Groove v = g;
    juce::Random rng ((juce::int64) seed * 2654435761u + 1);

    for (int lane = 0; lane < numLanes; ++lane)
    {
        juce::String out;
        for (int step = 0; step < g.steps(); ++step)
        {
            auto ch = (juce::juce_wchar) g.at (lane, step);
            const bool downbeat = (step % 4) == 0;
            const float r = rng.nextFloat();

            if (ch == 'x' && r < 0.18f)                                  ch = '.';
            else if (ch == '.' && ! downbeat && r < 0.10f && lane <= 2)  ch = 'x';
            else if (ch == 'x' && downbeat && r < 0.25f)                 ch = 'X';
            out << juce::String::charToString (ch);
        }
        v.lanes[(size_t) lane] = out;
    }

    v.name = g.name + " (variation)";
    return v;
}
} // namespace dv
