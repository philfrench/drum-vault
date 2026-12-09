#include "Grooves.h"

namespace dv
{
//==============================================================================
const char* styleName (Style s)
{
    switch (s)
    {
        case Style::DrumKit:    return "Drum kit";
        case Style::Percussion: return "Percussion";
        case Style::Orchestral:
        default:                return "Orchestral";
    }
}

const char* laneName (Style s, int lane)
{
    static const char* orch[] = { "Big drums", "Toms", "Snares", "Sticks", "Metal", "Rolls" };
    static const char* kit[]  = { "Kick", "Snare", "Hi-hat", "Open hat", "Crash", "Toms" };
    static const char* perc[] = { "Low drum", "Mid drum", "High drum", "Click", "Shaker", "Bell" };
    lane = juce::jlimit (0, numLanes - 1, lane);
    return s == Style::DrumKit ? kit[lane] : (s == Style::Percussion ? perc[lane] : orch[lane]);
}

const char* laneHint (Style s, int lane)
{
    static const char* orch[] = { "Taiko, gran cassa, big ensemble hits", "Toms, mid drums, ensemble toms",
                                  "Snares, small drums, high taikos", "Rim clicks, sticks, claps, wood",
                                  "Crashes, anvils, metal hits", "Cymbal rolls, swells, drum rolls" };
    static const char* kit[]  = { "Bass drum", "Snare drum", "Closed hi-hat", "Open hi-hat or ride",
                                  "Crash cymbal", "Toms for fills" };
    static const char* perc[] = { "Low conga / tumba, surdo, djembe bass", "Conga, low bongo, djembe tone",
                                  "High bongo, quinto, djembe slap", "Clave, woodblock, rim, sticks",
                                  "Shaker, maracas, guiro, cabasa", "Cowbell, agogo, triangle, tambourine" };
    lane = juce::jlimit (0, numLanes - 1, lane);
    return s == Style::DrumKit ? kit[lane] : (s == Style::Percussion ? perc[lane] : orch[lane]);
}

std::array<int, numLanes> defaultNotes (Style s)
{
    if (s == Style::DrumKit)    return { 36, 38, 42, 46, 49, 45 };   // General MIDI drum map
    if (s == Style::Percussion) return { 64, 63, 60, 75, 70, 56 };   // GM: low conga, conga, hi bongo, claves, maracas, cowbell
    return { 36, 45, 38, 37, 49, 51 };
}

//==============================================================================
static Groove make (Style style, const char* folder, const char* name, int spb, std::initializer_list<const char*> lanes)
{
    Groove g;
    g.name = name;
    g.folder = folder;
    g.style = style;
    g.stepsPerBar = spb;

    int len = spb, i = 0;
    for (auto* l : lanes) len = juce::jmax (len, (int) strlen (l));
    len = ((len + spb - 1) / spb) * spb;

    for (auto* l : lanes)
    {
        // Every pattern written here should be whole bars; flag any typo so the checks catch it.
        const int n = (int) strlen (l);
        if (n % spb != 0)
            g.name << " [check pattern]";
        if (i < numLanes)
            g.lanes[(size_t) i++] = juce::String (l).paddedRight ('.', len);
    }
    for (; i < numLanes; ++i)
        g.lanes[(size_t) i] = juce::String().paddedRight ('.', len);
    return g;
}

const std::vector<Groove>& grooveLibrary()
{
    constexpr auto O = Style::Orchestral;
    constexpr auto K = Style::DrumKit;
    constexpr auto P = Style::Percussion;
    auto S = [] (Style st, const char* f, const char* n, std::initializer_list<const char*> l) { return make (st, f, n, 16, l); };
    auto T = [] (Style st, const char* f, const char* n, std::initializer_list<const char*> l) { return make (st, f, n, 12, l); };

    // Orchestral lanes: Big drums, Toms, Snares, Sticks, Metal, Rolls
    // Drum kit lanes:   Kick, Snare, Hi-hat, Open hat, Crash, Toms
    // Percussion lanes: Low drum, Mid drum, High drum, Click, Shaker, Bell
    // Straight bars are 16 steps; triplet bars are 12 (four beats of three).
    static const std::vector<Groove> lib = {
        // ================= Orchestral =================
        S (O, "Big drums", "Taiko march",      { "X...x.x.X..x.x..", "..x.X..x..x.X.xx", "x.x.x.x.x.x.x.x.", "....X.......X...", "X.......x.......", "" }),
        S (O, "Big drums", "Half-time stomp",  { "X.....x...x.....", "........X.....x.", "x.x.x.x.x.x.x.xx", "........X.......", "........X.......", "X..............." }),
        S (O, "Big drums", "Siege engine",     { "X.......X.x.....", "....X.......X...", "x.x.x.x.x.x.x.x.", "....X.......X...", "X.......X.......", "............x.X." }),
        S (O, "Big drums", "Boss approach",    { "X.......X.......", "......x.......x.", "x...x...x...x...", "", "X...............", "........x.x.xxXX" }),
        S (O, "Big drums", "Battle cry hits",  { "X.....X.....X.X.", "X.....X.....X.X.", "..............xx", "X...............", "X.....X.........", "" }),
        S (O, "Big drums", "Shield wall",      { "X...X...X...X...", "..X...X...X...X.", "x.x.x.x.x.x.x.x.", "", "X.......X.......", "" }),
        S (O, "Big drums", "Heavy march",      { "X.......X...X..." "X.......X.X.X.X.", "....X.......X..." "....X.......XXXX",
                                                 "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.xxxx", "....X.......X..." "....X...........",
                                                 "X..............." "........X.......", "" }),
        S (O, "Big drums", "War drums",        { "X...x.x.X...x.x." "X...x.x.X.x.X.X.", "..x...x...x...x." "..x...x...x.XXXX",
                                                 "x.x.x.x.x.x.x.x." "x.x.x.x.xxxxxxxx", "....X.......X..." "....X...........",
                                                 "X..............." "................", "................" "........x.x.xxXX" }),
        S (O, "Driving",   "War gallop",       { "X.xxX.xxX.xxX.xx", ".x..X.x..x..X.xx", "xxxxxxxxxxxxxxxx", "....X.......X...", "X...............", "" }),
        S (O, "Driving",   "Skirmish 16ths",   { "X..xX..xX..xX..x", "..x...x...x...x.", "xxxxXxxxxxxxXxxx", "....X.......X...", "X.......X.......", "" }),
        S (O, "Driving",   "Cavalry charge",   { "X.xX.xX.xX.xX.xx", "x..x..x..x..x..x", "xxxxxxxxxxxxxxxx", "X.......X.......", "X...X...X...X...", "" }),
        S (O, "Driving",   "Last stand",       { "X.x.X.x.X.x.X.xx", "..X...X...X..XXX", "xxxxxxxxxxxxxxxx", "....X.......X...", "X...X...X...X...", "" }),
        S (O, "Driving",   "Victory march",    { "X...X...X.X.X...", "..x...x.....x.x.", "xxxxxxxxxxxxxxxx", "....X.......X...", "X.......X...X...", "............x.X." }),
        S (O, "Driving",   "Chase scene",      { "X..X..X.X..X..X.", "..x...x...x...x.", "xXxxxXxxxXxxxXxx", "....X.......X...", "X...............", "" }),
        S (O, "Tension",   "Ostinato pulse",   { "X...X...X...X...", "..x...x...x...x.", "x.x.x.x.x.x.x.x.", "", "X...............", "" }),
        S (O, "Tension",   "Heartbeat",        { "X..x........X..x", "", "....x.......x...", "", "", "" }),
        S (O, "Tension",   "Stealth pulse",    { "x.......x.......", "....x.......x...", "..x...x...x...x.", "", "", "" }),
        S (O, "Tension",   "Dungeon crawl",    { "X.....x.........", "........x.....x.", "..x...x...x...x.", "....x.......x...", "", "" }),
        S (O, "Tension",   "Ticking dread",    { "X...............", "........x.......", "x.x.x.x.x.x.x.x.", "X...x...X...x...", "", "" }),
        S (O, "Tension",   "Epic ostinato",    { "X.....X.....X..." "X.....X...X.X...", "..x.x...x.x...x." "..x.x...x.x.x.xx",
                                                 "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x.", "................" "............X.X.",
                                                 "X..............." "................", "" }),
        S (O, "Tribal",    "Tribal tom run",   { "X..x..X..x..X...", ".x..x..x..x..xxx", "x.xx.xx.xx.xx.x.", "..........X.....", "X.......X.......", "" }),
        S (O, "Tribal",    "Ritual drums",     { "X..x.x..X..x.x..", ".x.....x.x.....x", "..x.x.....x.x...", "x.......x.......", "", "" }),
        S (O, "Tribal",    "Euclidean 5/16",   { "X..x..x..x..x...", "..x...x...x...x.", "x.xx.x.xx.x.xx.x", "....X.......X...", "X...............", "" }),
        S (O, "Tribal",    "Euclidean 7/16",   { "X.x.x.x..x.x.x..", "...x...x...x..x.", "x.x.xx.x.x.xx.x.", "..X.....X.......", "X.......x.......", "" }),
        S (O, "Tribal",    "Clan gathering",   { "X.....X...X...X.", "...x.....x...x..", "x.x.x.x.x.x.x.x.", "X..X..X..X..X...", "", "" }),
        S (O, "Builds",    "Thunder rolls",    { "X...............", "X.xxX.xxX.xxXxxx", "xxxxxxxxxxxxxxxx", "", "X...............", "........xxxxxxXX" }),
        S (O, "Builds",    "Rising siege",     { "X.......X......." "X.......X...x..." "X...x...X...x..." "X.x.X.x.X.x.XXXX",
                                                 "................" "....x.......x..." "..x.X...x.x.X..." "..x.X.x.xxxxXXXX",
                                                 "x...x...x...x..." "x.x.x.x.x.x.x.x." "xxxxxxxxxxxxxxxx" "xxxxxxxxxxxxxxxx",
                                                 "................" "................" "....X.......X..." "....X.......X...",
                                                 "X..............." "................" "X..............." "............X...",
                                                 "................" "................" "................" "........x...X..." }),
        T (O, "Triplet",   "War waltz 12/8",   { "X.....X.....", "...x.....x..", "x.xx.xx.xx.x", "", "X...........", "" }),
        T (O, "Triplet",   "Gallop triplets",  { "X.xX.xX.xX.x", "...X.....X..", "xxxxxxxxxxxx", "", "X.....X.....", "" }),
        T (O, "Triplet",   "Pirate 6/8",       { "X..x..X..x..", "...X.....X..", "x.xx.xx.xx.x", "", "X...........", "" }),
        T (O, "Triplet",   "Dark ritual 12/8", { "X.....x..X..", "..x..x.....x", "x..x..x..x..", "X..X..X..X..", "", "......x....." }),
        T (O, "Triplet",   "Charge triplets",  { "XxxXxxXxxXxx", "..X..X..X..X", "xxxxxxxxxxxx", "", "X.....X.....", "" }),

        // ================= Drum kit =================
        S (K, "Rock",      "Straight rock",    { "X.......X.X.....", "....X.......X...", "X.x.X.x.X.x.X.x.", "", "X...............", "" }),
        S (K, "Rock",      "Pop rock 8ths",    { "X..x..X.X.......", "....X.......X...", "X.x.X.x.X.x.X.x.", "", "X...............", "" }),
        S (K, "Rock",      "Four on the floor",{ "X...X...X...X...", "....X.......X...", "X...X...X...X...", "..X...X...X...X.", "X...............", "" }),
        S (K, "Rock",      "Punk drive",       { "X.X.....X.X.X...", "....X.......X...", "XxXxXxXxXxXxXxXx", "", "X...............", "" }),
        S (K, "Rock",      "Tom chorus",       { "X...X...X...X...", "....X.......X...", "", "", "X.......X.......", "x.x...x.x.x...x." }),
        S (K, "Rock",      "Rock with fill",   { "X.......X.X....." "X.......X.......", "....X.......X..." "....X...xxXX....",
                                                 "X.x.X.x.X.x.X.x." "X.x.X.x.........", "", "X...............",
                                                 "................" "............XxXx" }),
        S (K, "Rock",      "Battle rock",      { "X.X...X.X.X...X." "X.X...X.X.X...X." "X.X...X.X.X...X." "X.X.X.X.X.X.X.X.",
                                                 "....X.......X..." "....X.......X..." "....X.......X..." "....X...X.X.XXXX",
                                                 "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x." "X.x.X.x.........",
                                                 "",
                                                 "X..............." "................" "X..............." "................",
                                                 "................" "................" "................" "............XxXx" }),
        S (K, "Funk & breaks", "Breakbeat",    { "X.X.......XX....", "....X..x.x..X..x", "X.x.X.x.X.x.X.x.", "", "", "" }),
        S (K, "Funk & breaks", "Funk 16ths",   { "X..x..X...X..x..", "....X..x.x..X...", "xxXxxxXxxxXxxxXx", "", "", "" }),
        S (K, "Funk & breaks", "Boom bap",     { "X......X..X.....", "....X.......X...", "x.x.x.x.x.x.x.x.", "", "", "" }),
        S (K, "Funk & breaks", "Reggae one drop", { "........X.......", "........X.......", "..x...x...x...x.", "", "", "" }),
        S (K, "Funk & breaks", "Syncopated stab", { "X..X..X...X....." "X..X..X...X.X.X.", "....X.......X..." "....X..x....X...",
                                                 "X.x.X.x.X.x.X.x." "X.x.X.x.X.x.X.x.", "..............X." "..............X.",
                                                 "X...............", "" }),
        S (K, "Metal",     "Double kick chase",{ "XxXxXxXxXxXxXxXx", "....X.......X...", "X...X...X...X...", "", "X.......X.......", "" }),
        S (K, "Metal",     "Blast",            { "X.X.X.X.X.X.X.X.", ".X.X.X.X.X.X.X.X", "", "X.X.X.X.X.X.X.X.", "X...............", "" }),
        S (K, "Metal",     "Metal chug",       { "XXXX....XXXX....", "....X.......X...", "", "X...X...X...X...", "X...............", "" }),
        S (K, "Half-time & electronic", "Half-time heavy", { "X.....X...X.....", "........X.......", "X.x.X.x.X.x.X.x.", "", "X...............", "" }),
        S (K, "Half-time & electronic", "Trap half-time",  { "X......X..X.....", "........X.......", "XxXxXxXxXxXxXxxx", "", "", "" }),
        S (K, "Half-time & electronic", "Drum and bass",   { "X.........X.....", "....X.......X...", "x.xxx.xxx.xxx.xx", "", "X...............", "" }),
        S (K, "Cinematic", "Action chase",     { "X..X..X.X..X..X." "X..X..X.X..X....", "....X.......X..." "....X.......X.XX",
                                                 "XxXxXxXxXxXxXxXx" "XxXxXxXxXxXx....", "", "X...............", "" }),
        S (K, "Cinematic", "Verse build",      { "X.......X......." "X.......X.x....." "X..x....X.x....." "X..x..X.X.x.X.X.",
                                                 "....x.......x..." "....X.......X..." "....X.......X..." "....X..x.xxxXXXX",
                                                 "x...x...x...x..." "x.x.x.x.x.x.x.x." "X.x.X.x.X.x.X.x." "XxXxXxXxXxXx....",
                                                 "",
                                                 "................" "................" "X..............." "................",
                                                 "................" "................" "................" "........xx..X.X." }),
        S (K, "Cinematic", "Stealth pulse",    { "X.........X.....", "............x...", "x.x.x.x.x.x.x.x.", "", "", "" }),
        S (K, "Cinematic", "Tom tribal kit",   { "X.....X...X.....", "", "", "", "X...............", "..X.X..x.XX.X.Xx" }),
        S (K, "Cinematic", "Ride groove",      { "X.......X.x.....", "....X.......X...", "..x...x...x...x.", "X.xXX.xXX.xXX.xX", "", "" }),
        T (K, "Shuffle & triplet", "Blues shuffle",     { "X.....X.....", "...X.....X..", "X.xX.xX.xX.x", "", "X...........", "" }),
        T (K, "Shuffle & triplet", "Half-time shuffle", { "X.......x...", ".x..x.X.x..x", "X.xX.xX.xX.x", "", "X...........", "" }),
        T (K, "Shuffle & triplet", "6/8 ballad",        { "X.....x.....", "......X.....", "XxxXxxXxxXxx", "", "X...........", "" }),
        T (K, "Shuffle & triplet", "Triplet gallop",    { "XxxXxxXxxXxx", "...X.....X..", "", "X..X..X..X..", "X...........", "" }),
        T (K, "Jazz",      "Jazz swing ride",  { "x.....x.....", ".....x....x.", "...X.....X..", "X..X.xX..X.x", "", "" }),
        T (K, "Jazz",      "Brush ballad",     { "x.....x.....", "x.xx.xx.xx.x", "...X.....X..", "X..X..X..X..", "", "" }),
        T (K, "Jazz",      "Up-tempo bebop",   { "x..x.....x..", "..x..X..x..x", "...X.....X..", "X..X.xX..X.x", "", "" }),

        // ================= Percussion =================
        S (P, "Latin",     "Son clave 3-2",    { "X.......X.....X." "X.......X.....X.", "......X.X......." "......X.X.......",
                                                 "..x...x...x...x." "..x...x...x...x.", "X.....X.....X..." "....X...X.......",
                                                 "xXxxxXxxxXxxxXxx" "xXxxxXxxxXxxxXxx", "X...X...X...X..." "X...X...X...X..." }),
        S (P, "Latin",     "Rumba clave 3-2",  { "X.......X......." "X.......X.......", "..........XX...." "..........XX....",
                                                 "x...X...x...X..." "x...X...x...X...", "X.....X.......X." "....X...X.......",
                                                 "xxxxxxxxxxxxxxxx" "xxxxxxxxxxxxxxxx", "" }),
        S (P, "Latin",     "Bossa nova",       { "X..x....X..x....", "", "", "X..X..X...X..X..", "xxxxXxxxxxxxXxxx", "" }),
        S (P, "Latin",     "Samba",            { "x...X...x...X...", "..x...x...x...x.", "X.xXX.xXX.xXX.xX", "", "XxxxXxxxXxxxXxxx", "X.X..X.X..X.X..." }),
        S (P, "Latin",     "Cha-cha",          { "........X.......", "....x.......x.x.", "X.x.X.x.X.x.X.x.", "X.....X...X.....", "x.x.x.x.x.x.x.x.", "X...X...X...X..." }),
        S (P, "Latin",     "Tumbao congas",    { "X...............", "............X.X.", "x...X...x...X...", "", "xxxxxxxxxxxxxxxx", "X.X.X.X.X.X.X.X." }),
        S (P, "Afro",      "Afrobeat",         { "X.....X...X.....", "....X..x....X..x", "..x.x..x..x.x..x", "X..X..X...X..X..", "xXxxxXxxxXxxxXxx", "X.X.XX.X.X.XX.X." }),
        T (P, "Afro",      "West African bell 12/8", { "X.....X.....", "...x..X..x..", "xx.xx.xx.xx.", "", "XxxXxxXxxXxx", "X.X.XX.X.X.X" }),
        T (P, "Afro",      "Djembe 12/8",      { "X.....X..x..", "..x..x..x..x", "x.xx.xx.xx.x", "", "xxxxxxxxxxxx", "X..X..X..X.." }),
        T (P, "Afro",      "Bembe 6/8",        { "X.....X.....", "..x.....x...", "....x.....x.", "", "X..X..X..X..", "X.X.XX.X.X.X" }),
        S (P, "Middle East", "Maqsum",         { "X.......X.......", "", "..X...X.....X...", "", "x.x.x.x.x.x.x.x.", "" }),
        S (P, "Middle East", "Baladi",         { "X.X.....X.......", "", "......X.....X...", "", "x.x.x.x.x.x.x.x.", "" }),
        S (P, "Middle East", "Desert caravan", { "X.....x.X.......", "...x.......x....", "..x...X...x.X.x.", "", "xxxxxxxxxxxxxxxx", "X..............." }),
        S (P, "Cinematic perc", "Shaker pulse",  { "X.......X.......", "", "", "....X.......X...", "xxXxxxXxxxXxxxXx", "" }),
        S (P, "Cinematic perc", "Bongo chase",   { "X.......X.......", "..x...x...x..xx.", "x.xXx.xXx.xXx.xX", "", "xxxxxxxxxxxxxxxx", "" }),
        S (P, "Cinematic perc", "Ticking clave", { "X...............", "", "", "X.x.x.x.X.x.x.x.", "", "........X......." }),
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

juce::StringArray foldersForStyle (Style s)
{
    juce::StringArray f;
    for (auto& g : grooveLibrary())
        if (g.style == s)
            f.addIfNotAlreadyThere (g.folder);
    return f;
}

//==============================================================================
char applyLevel (Style style, int level, int lane, char ch, int step, int spb)
{
    const int beatLen = spb / 4;
    const int inBar = step % spb;
    const int sub = inBar % beatLen;
    const int beatIdx = inBar / beatLen;
    const bool onBeat = sub == 0;
    const bool onHalf = inBar % (spb / 2) == 0;
    const bool lastSub = sub == beatLen - 1;
    const bool evenSub = spb == 16 ? (sub % 2) == 0 : sub != 1;

    if (style == Style::DrumKit)
    {
        if (ch == '.')
        {
            if (level == 4 && lane == 2) return 'x';                                   // busier hats
            if (level == 4 && lane == 1 && lastSub && (beatIdx % 2) == 1) return 'x';  // ghost snares
            if (level <= 3 && lane == 2 && onBeat) return 'x';                         // quiet hat pulse
            return '.';
        }
        switch (level)
        {
            case 0:  if (lane == 0 && ch == 'X' && onHalf) return 'X';
                     return (lane == 2 && onBeat) ? 'x' : '.';
            case 1:  if (lane <= 1 && ch == 'X') return 'X';
                     return (lane == 2 && onBeat) ? ch : '.';
            case 2:  if (lane == 0) return ch;
                     if (lane == 1) return ch == 'X' ? 'X' : '.';
                     if (lane == 2) return evenSub ? ch : '.';
                     if (lane == 4) return inBar == 0 ? ch : '.';
                     return '.';
            case 3:  return lane <= 4 ? ch : (ch == 'X' ? 'X' : '.');
            default: return ch;
        }
    }

    if (style == Style::Percussion)
    {
        // The clave (Click) is the heart of most of these rhythms, so it stays at every level.
        if (ch == '.')
            return (level == 4 && lane == 4) ? 'x' : '.';
        switch (level)
        {
            case 0:  if (lane == 3) return ch;
                     return (lane == 0 && ch == 'X' && onHalf) ? 'X' : '.';
            case 1:  if (lane == 3) return ch;
                     return (lane <= 1 && ch == 'X') ? 'X' : '.';
            case 2:  if (lane == 0 || lane == 1 || lane == 3) return ch;
                     if (lane == 2) return ch == 'X' ? 'X' : '.';
                     if (lane == 4) return onBeat ? ch : '.';
                     return '.';
            case 3:  return lane <= 4 ? ch : (ch == 'X' ? 'X' : '.');
            default: return ch;
        }
    }

    // Orchestral
    if (ch == '.')
    {
        if (level == 4 && lane == 2) return 'x';
        if (level == 4 && lane == 1 && lastSub) return 'x';
        return '.';
    }
    switch (level)
    {
        case 0:  return (lane == 0 && ch == 'X' && onHalf) ? 'X' : '.';
        case 1:  return (lane <= 1 && ch == 'X') ? 'X' : '.';
        case 2:  return lane == 0 ? ch : ((lane <= 3 && ch == 'X') ? 'X' : '.');
        case 3:  return lane <= 4 ? ch : '.';
        default: return ch;
    }
}

// The lanes used for unison hits, builds and cymbals in each style.
struct Roles { int low, mid, high, cymbal, roll; };
static Roles rolesFor (Style s)
{
    if (s == Style::DrumKit)    return { 0, 1, 5, 4, 1 };  // kick, snare, toms, crash, snare roll
    if (s == Style::Percussion) return { 0, 1, 2, 5, 4 };  // low, mid, high drum, bell, shaker
    return { 0, 1, 2, 4, 5 };                               // big drums, toms, snares, metal, rolls
}

static int fillStartFor (int level, int spb) { return level >= 3 ? spb / 2 : spb * 3 / 4; }

// The fill that replaces the end of a bar. Returns 0 when the fill doesn't touch this lane/step.
static char fillChar (Style style, int level, int lane, int s, int spb)
{
    if (s < fillStartFor (level, spb))
        return 0;

    const int beatLen = spb / 4;
    const bool onBeat = s % beatLen == 0;
    const bool lastBeat = s >= spb * 3 / 4;
    const bool odd = (s % 2) == 1;

    if (style == Style::DrumKit)
    {
        switch (lane)
        {
            case 0:  return onBeat ? 'X' : '.';
            case 1:  return lastBeat ? (odd ? 'x' : '.') : (odd ? 'x' : 'X');   // snare run...
            case 5:  return lastBeat ? (odd ? 'x' : 'X') : '.';                 // ...into the toms
            default: return '.';
        }
    }

    // Orchestral and percussion: the mid drums carry it, high drums join for the last beat.
    switch (lane)
    {
        case 0:  return onBeat ? 'X' : '.';
        case 1:  return odd ? 'x' : 'X';
        case 2:  return lastBeat ? 'x' : '.';
        default: return '.';
    }
}

static std::vector<Hit> renderMidiBar (const Groove& g, const PlayOptions& o, int barIndex, bool fill, float velocityScale)
{
    std::vector<Hit> hits;
    juce::Random rng ((juce::int64) o.seed * 7919 + barIndex * 104729 + 23);
    const double start = (barIndex % g.midiBars) * 4.0;
    const double fillStartBeat = fill ? (o.level >= 3 ? 2.0 : 3.0) : 99.0;

    for (auto& n : g.midi)
    {
        const double b = n.beat - start;
        if (b < 0.0 || b >= 4.0 || b >= fillStartBeat)
            continue;

        // Intensity for MIDI grooves: quieter notes drop out at lower levels.
        const double frac = b - std::floor (b);
        const bool onBeat = frac < 0.03 || frac > 0.97;
        bool keep = true;
        switch (o.level)
        {
            case 0:  keep = n.velocity >= 0.7f && onBeat; break;
            case 1:  keep = n.velocity >= 0.75f; break;
            case 2:  keep = n.velocity >= 0.55f; break;
            default: break;
        }
        if (! keep)
            continue;

        const double timing = (rng.nextFloat() * 2.0 - 1.0) * 0.01 * o.humanise;
        Hit h;
        h.beat = juce::jmax (0.0, b + timing);
        h.velocity = juce::jlimit (0.05f, 1.0f, n.velocity * velocityScale);
        h.note = n.note;
        hits.push_back (h);
    }

    if (fill)
    {
        const int spb = 16;
        for (int lane = 0; lane < numLanes; ++lane)
            for (int s = fillStartFor (o.level, spb); s < spb; ++s)
                if (auto ch = fillChar (g.style, o.level, lane, s, spb); ch != 0 && ch != '.')
                {
                    const float v = 0.55f + 0.45f * (float) (s - 8) / 7.0f;
                    hits.push_back ({ s * 0.25, lane, juce::jlimit (0.05f, 1.0f, (ch == 'X' ? v : v * 0.75f) * velocityScale) });
                }
    }

    std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.beat < b.beat; });
    return hits;
}

std::vector<Hit> renderGrooveBar (const Groove& g, const PlayOptions& o, int barIndex, bool isFillBar, float velocityScale)
{
    const bool fill = isFillBar && o.level > 0;
    if (g.isMidi())
        return renderMidiBar (g, o, barIndex, fill, velocityScale);

    std::vector<Hit> hits;
    juce::Random rng ((juce::int64) o.seed * 7919 + barIndex * 104729 + 17);
    const int spb = g.stepsPerBar;
    const int base = (barIndex % g.bars()) * spb;
    const int fillStart = fillStartFor (o.level, spb);
    const double stepBeats = g.stepBeats();

    for (int lane = 0; lane < numLanes; ++lane)
    {
        for (int s = 0; s < spb; ++s)
        {
            const bool inFill = fill && s >= fillStart;
            const char ch = inFill ? fillChar (g.style, o.level, lane, s, spb)
                                   : applyLevel (g.style, o.level, lane, g.at (lane, base + s), s, spb);
            if (ch == '.' || ch == 0)
                continue;

            float vel = (ch == 'X') ? 0.92f : 0.58f;
            if (inFill)
                vel = (0.55f + 0.45f * (float) (s - fillStart) / (float) (spb - 1 - fillStart)) * (ch == 'X' ? 1.0f : 0.8f);

            vel += (rng.nextFloat() * 2.0f - 1.0f) * 0.18f * o.humanise;
            double timing = (rng.nextFloat() * 2.0 - 1.0) * 0.02 * o.humanise;
            if (s == 0 && timing < 0.0)
                timing = 0.0;

            const double swing = (spb == 16 && (s % 2) == 1) ? (double) o.swing * (1.0 / 12.0) : 0.0;
            hits.push_back ({ s * stepBeats + swing + timing, lane, juce::jlimit (0.05f, 1.0f, vel * velocityScale) });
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

juce::StringArray intoStyleNames() { return { "Build and land", "Drum roll", "Tom cascade", "Stop and hit", "Cinematic swell" }; }
juce::StringArray outStyleNames()  { return { "Hit and wind down", "Final hit", "Stinger", "Slow down", "Fade out" }; }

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

// A build bar: subdivisions speed up (8ths, 16ths, then 32nds) and get louder, then a short breath.
// With 'accelerate' off it's a steady 8th-note bar.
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
        add (0.0, r.roll, fromVel + 0.1f);
}

// Everything except half/double time. Landing hits for Into combat go at exactly bars * 4.
static std::vector<Hit> renderCore (Section s, const Groove& g, const PlayOptions& o, int bars)
{
    std::vector<Hit> out;
    juce::Random rng ((juce::int64) o.seed * 31 + 5);
    const auto r = rolesFor (g.style);
    const int lowLevel = juce::jmax (0, o.level - 2);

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
            const bool afterFill = b > 0 ? f (b - 1) : f (total - 1);
            if (afterFill && opts.level >= 2)
                out.push_back ({ b * 4.0, r.cymbal, 0.9f });
        }
    };

    // The groove climbing from Explore's level up to the chosen one, over 'count' bars.
    auto climb = [&] (int count)
    {
        for (int b = 0; b < count; ++b)
        {
            auto c = o;
            const float t = count > 1 ? (float) b / (float) (count - 1) : 1.0f;
            c.level = juce::jlimit (0, 4, lowLevel + juce::roundToInt (t * (float) (o.level - lowLevel)));
            append (out, renderGrooveBar (g, c, b, false, 0.7f + 0.25f * t), b * 4.0);
        }
    };

    auto unison = [&] (double at, float v)
    {
        out.push_back ({ at, r.low, v });
        out.push_back ({ at, r.mid, v * 0.95f });
        out.push_back ({ at, r.cymbal, v });
        if (g.style != Style::DrumKit)
            out.push_back ({ at, r.high, v * 0.9f });
    };

    switch (s)
    {
        case Section::Groove:
            grooveRun (o, bars);
            break;

        case Section::Explore:
        {
            auto e = o;
            e.level = lowLevel;
            for (int b = 0; b < bars; ++b)
                append (out, renderGrooveBar (g, e, b, false, 0.8f), b * 4.0);
            break;
        }

        case Section::CombatLoop:
            grooveRun (o, bars);   // exactly the groove and intensity you picked
            break;

        case Section::IntoCombat:
        {
            const double last = (bars - 1) * 4.0;
            switch (o.intoStyle)
            {
                case 1: // Drum roll: one long crescendo roll over the last bar
                {
                    climb (bars - 1);
                    const int rollLane = g.style == Style::DrumKit ? 1 : 2;
                    for (double t = 0.0; t < 3.875; t += 0.125)
                        out.push_back ({ last + t, rollLane, 0.15f + 0.85f * (float) (t / 3.875) });
                    out.push_back ({ last, r.low, 0.5f });
                    out.push_back ({ last + 2.0, r.low, 0.75f });
                    if (g.style == Style::Orchestral)
                        out.push_back ({ last, r.roll, 0.5f });
                    break;
                }
                case 2: // Tom cascade: the groove for half a bar, then 16ths falling from high to low drums
                {
                    climb (bars);
                    out.erase (std::remove_if (out.begin(), out.end(), [last] (const Hit& h) { return h.beat >= last + 2.0; }), out.end());
                    const int order[] = { r.high, r.high, r.high, r.mid, r.mid, r.mid, r.low, r.low };
                    for (int i = 0; i < 8; ++i)
                        out.push_back ({ last + 2.0 + i * 0.25, order[i], 0.6f + 0.05f * (float) i });
                    break;
                }
                case 3: // Stop and hit: the groove, a sudden gap, then a pickup into the landing
                {
                    climb (bars);
                    out.erase (std::remove_if (out.begin(), out.end(), [last] (const Hit& h) { return h.beat >= last + 2.0; }), out.end());
                    out.push_back ({ last + 3.5, r.mid, 0.85f });
                    out.push_back ({ last + 3.75, r.mid, 0.95f });
                    out.push_back ({ last + 3.75, r.high, 0.9f });
                    break;
                }
                case 4: // Cinematic swell: big hit on each bar, then a long crescendo pulse
                {
                    for (int b = 0; b < bars - 1; ++b)
                        out.push_back ({ b * 4.0, r.low, 0.45f + 0.4f * (float) b / (float) juce::jmax (1, bars - 1) });
                    for (double t = 0.0; t < 4.0; t += 0.5)
                        out.push_back ({ last + t, r.low, 0.35f + 0.6f * (float) (t / 4.0) });
                    if (g.style == Style::Orchestral)
                    {
                        out.push_back ({ juce::jmax (0.0, last - 4.0), r.roll, 0.35f });
                        out.push_back ({ last, r.roll, 0.6f });
                    }
                    else
                    {
                        for (double t = 2.0; t < 4.0; t += 0.25)
                            out.push_back ({ last + t, r.roll, 0.2f + 0.7f * (float) ((t - 2.0) / 2.0) });
                    }
                    break;
                }
                case 0:
                default: // Build and land
                {
                    const int buildBars = bars >= 4 ? 2 : 1;
                    climb (bars - buildBars);
                    for (int i = 0; i < buildBars; ++i)
                    {
                        const bool final = i == buildBars - 1;
                        buildBar (out, g.style, (bars - buildBars + i) * 4.0, final ? (buildBars == 2 ? 0.6f : 0.4f) : 0.35f,
                                  final ? 1.0f : 0.6f, final, rng, o.humanise);
                    }
                    break;
                }
            }
            unison (bars * 4.0, 1.0f);   // the landing, on bar 1 of combat
            break;
        }

        case Section::OutOfCombat:
        {
            switch (o.outStyle)
            {
                case 1: // Final hit
                    unison (0.0, 1.0f);
                    break;

                case 2: // Stinger: a quick pickup into a big hit on beat 2
                    for (int i = 0; i < 4; ++i)
                        out.push_back ({ i * 0.25, r.mid, 0.5f + 0.1f * (float) i });
                    unison (1.0, 1.0f);
                    break;

                case 3: // Slow down: hits get further apart and quieter, then one last hit
                {
                    double t = 0.0, gap = 0.5;
                    float v = 0.85f;
                    int i = 0;
                    const double end = bars * 4.0 - 1.0;
                    while (t + gap < end)
                    {
                        out.push_back ({ t, (i++ % 2) ? r.mid : r.low, v });
                        t += gap;
                        gap *= 1.3;
                        v = juce::jmax (0.35f, v * 0.94f);
                    }
                    unison (t, 0.9f);
                    break;
                }

                case 4: // Fade out: the groove keeps going but fades away
                {
                    for (int b = 0; b < bars; ++b)
                    {
                        const float scale = 1.0f - 0.9f * (float) (b + 1) / (float) bars;
                        append (out, renderGrooveBar (g, o, b, false, juce::jmax (0.08f, scale)), b * 4.0);
                    }
                    break;
                }

                case 0:
                default: // Hit and wind down
                {
                    unison (0.0, 1.0f);
                    if (bars == 1)
                    {
                        out.push_back ({ 1.5, r.low, 0.55f });
                        out.push_back ({ 2.5, r.low, 0.3f });
                        break;
                    }
                    for (int b = 0; b < bars - 1; ++b)
                    {
                        const float t = (float) b / (float) juce::jmax (1, bars - 2);
                        auto c = o;
                        c.level = juce::jlimit (0, 4, juce::roundToInt ((float) o.level * (1.0f - t)) - 1);
                        for (auto h : renderGrooveBar (g, c, b, false, 0.75f - 0.5f * t))
                            if (b > 0 || h.beat >= 1.0)
                            {
                                h.beat += b * 4.0;
                                out.push_back (h);
                            }
                    }
                    const double lastBar = (bars - 1) * 4.0;
                    out.push_back ({ lastBar, r.low, 0.35f });
                    if (g.style == Style::Orchestral)
                        out.push_back ({ lastBar, r.roll, 0.25f });
                    break;
                }
            }
            break;
        }
    }

    std::sort (out.begin(), out.end(), [] (const Hit& a, const Hit& b) { return a.beat < b.beat; });
    return out;
}

std::vector<Hit> renderSection (Section s, const Groove& g, PlayOptions o, int bars)
{
    bars = juce::jmax (1, bars);
    if (o.feel == Feel::Normal)
        return renderCore (s, g, o, bars);

    // Half time: the groove at half speed (each bar of it takes two). Double time: twice as fast.
    const bool half = o.feel == Feel::Half;
    const int inner = half ? (bars + 1) / 2 : bars * 2;
    const double scale = half ? 2.0 : 0.5;
    const double end = bars * 4.0;

    std::vector<Hit> out;
    for (auto h : renderCore (s, g, o, inner))
    {
        const bool landing = s == Section::IntoCombat && h.beat >= inner * 4.0 - 1.0e-6;
        h.beat = landing ? end : h.beat * scale;
        if (landing || h.beat < end)
            out.push_back (h);
    }
    return out;
}

Groove makeVariation (const Groove& g, juce::uint32 seed)
{
    if (g.isMidi())
        return g;

    Groove v = g;
    juce::Random rng ((juce::int64) seed * 2654435761u + 1);
    const int beatLen = g.stepsPerBar / 4;

    for (int lane = 0; lane < numLanes; ++lane)
    {
        juce::String out;
        for (int step = 0; step < g.steps(); ++step)
        {
            auto ch = (juce::juce_wchar) g.at (lane, step);
            const bool downbeat = (step % beatLen) == 0;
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
