#include "Grooves.h"

namespace dv
{
static Groove G (const char* name, const char* tag,
                 const char* low, const char* mid, const char* high,
                 const char* rim, const char* metal, const char* swell)
{
    return { name, tag, { low, mid, high, rim, metal, swell } };
}

const std::vector<Groove>& grooveLibrary()
{
    //                        1   2   3   4         1   2   3   4         1   2   3   4
    static const std::vector<Groove> lib = {
        G ("Taiko march",      "March",   "X...x.x.X..x.x..", "..x.X..x..x.X.xx", "x.x.x.x.x.x.x.x.", "....X.......X...", "X.......x.......", "................"),
        G ("War gallop",       "Driving", "X.xxX.xxX.xxX.xx", ".x..X.x..x..X.xx", "xxxxxxxxxxxxxxxx", "....X.......X...", "X...............", "................"),
        G ("Half-time stomp",  "Heavy",   "X.....x...x.....", "........X.....x.", "x.x.x.x.x.x.x.xx", "........X.......", "........X.......", "X..............."),
        G ("Tribal tom run",   "Tribal",  "X..x..X..x..X...", ".x..x..x..x..xxx", "x.xx.xx.xx.xx.x.", "..........X.....", "X.......X.......", "................"),
        G ("Euclidean 5/16",   "Euclid",  "X..x..x..x..x...", "..x...x...x...x.", "x.xx.x.xx.x.xx.x", "....X.......X...", "X...............", "................"),
        G ("Euclidean 7/16",   "Euclid",  "X.x.x.x..x.x.x..", "...x...x...x..x.", "x.x.xx.x.x.xx.x.", "..X.....X.......", "X.......x.......", "................"),
        G ("Ostinato pulse",   "Tension", "X...X...X...X...", "..x...x...x...x.", "x.x.x.x.x.x.x.x.", "................", "X...............", "................"),
        G ("Battle cry hits",  "Stabs",   "X.....X.....X.X.", "X.....X.....X.X.", "..............xx", "X...............", "X.....X.........", "................"),
        G ("Heartbeat",        "Tension", "X..x........X..x", "................", "....x.......x...", "................", "................", "................"),
        G ("Siege engine",     "Heavy",   "X.......X.x.....", "....X.......X...", "x.x.x.x.x.x.x.x.", "....X.......X...", "X.......X.......", "............x.X."),
        G ("Skirmish 16ths",   "Driving", "X..xX..xX..xX..x", "..x...x...x...x.", "xxxxXxxxxxxxXxxx", "....X.......X...", "X.......X.......", "................"),
        G ("Cavalry charge",   "Driving", "X.xX.xX.xX.xX.xx", "x..x..x..x..x..x", "xxxxxxxxxxxxxxxx", "X.......X.......", "X...X...X...X...", "................"),
        G ("Ritual drums",     "Tribal",  "X..x.x..X..x.x..", ".x.....x.x.....x", "..x.x.....x.x...", "x.......x.......", "................", "................"),
        G ("Boss approach",    "Heavy",   "X.......X.......", "......x.......x.", "x...x...x...x...", "................", "X...............", "........x.x.xxXX"),
        G ("Dungeon crawl",    "Sneaky",  "X.....x.........", "........x.....x.", "..x...x...x...x.", "....x.......x...", "................", "................"),
        G ("Shield wall",      "March",   "X...X...X...X...", "..X...X...X...X.", "x.x.x.x.x.x.x.x.", "................", "X.......X.......", "................"),
        G ("Broken march",     "March",   "X..x..x.X.....x.", "..x.X.....x.X...", "x.x.x.xxx.x.x.xx", "....X.......X...", "X...............", "................"),
        G ("Arena clap",       "Stabs",   "X.......X.......", "................", "....X.......X...", "....X.......X...", "X...............", "................"),
        G ("Thunder rolls",    "Rolls",   "X...............", "X.xxX.xxX.xxXxxx", "xxxxxxxxxxxxxxxx", "................", "X...............", "........xxxxxxXX"),
        G ("Into combat build","Build",   "X.......x...x.xx", "....x...x.x.xxxx", "..x.x.x.xxxxxxxx", "............X.X.", "............x.X.", "x...x...x...XXXX"),
        G ("Last stand",       "Heavy",   "X.x.X.x.X.x.X.xx", "..X...X...X..XXX", "xxxxxxxxxxxxxxxx", "....X.......X...", "X...X...X...X...", "................"),
        G ("Stealth pulse",    "Sneaky",  "x.......x.......", "....x.......x...", "..x...x...x...x.", "................", "................", "................"),
        G ("Pirate shanty 6",  "Groove",  "X.x.X.x.X.x.X.x.", "..x..x..x..x..x.", "x.xx.xx.xx.xx.xx", "....X.......X...", "X...............", "................"),
        G ("Victory march",    "March",   "X...X...X.X.X...", "..x...x.....x.x.", "xxxxxxxxxxxxxxxx", "....X.......X...", "X.......X...X...", "............x.X."),
    };
    return lib;
}

// Intensity ladder: Empty only keeps the big downbeats, Intense fills gaps in.
char applyLevel (int level, int lane, char ch, int step)
{
    if (ch == '.')
    {
        if (level == 4 && lane == 2) return 'x';                    // constant 16ths on High
        if (level == 4 && lane == 1 && (step % 4) == 3) return 'x'; // pickups on Mid
        return '.';
    }

    switch (level)
    {
        case 0:  return (lane == 0 && ch == 'X' && (step % 8) == 0) ? 'X' : '.';
        case 1:  return (lane <= 1 && ch == 'X') ? 'X' : '.';
        case 2:  return lane == 0 ? ch : ((lane <= 3 && ch == 'X') ? 'X' : '.');
        case 3:  return lane <= 4 ? ch : '.';
        default: return ch;
    }
}

static double swingOffset (int step, float swing)
{
    // Delays the off 16th of each 8th. Full swing = triplet feel (1/3 of a 16th... in beats).
    if ((step % 2) == 1)
        return (double) swing * (1.0 / 12.0);
    return 0.0;
}

std::vector<Hit> renderGrooveBar (const Groove& g, const PlayOptions& o, int barIndex, bool isFillBar)
{
    std::vector<Hit> hits;
    juce::Random rng ((juce::int64) o.seed * 7919 + barIndex * 104729 + 17);

    for (int lane = 0; lane < numLanes; ++lane)
    {
        const auto& row = g.lanes[(size_t) lane];

        for (int step = 0; step < stepsPerBar; ++step)
        {
            char ch = step < row.length() ? (char) row[step] : '.';

            if (isFillBar && step >= 12)
            {
                // Roll into the next bar: Mid and High take over the last beat.
                if (lane == 1) ch = (step % 2) ? 'x' : 'X';
                else if (lane == 2) ch = 'x';
                else if (lane == 3 || lane == 4) ch = '.';
                else if (lane == 0) ch = (step == 12) ? 'X' : '.';
            }

            ch = applyLevel (o.level, lane, ch, step);
            if (ch == '.')
                continue;

            float vel = (ch == 'X') ? 0.92f : 0.58f;
            if (isFillBar && step >= 12)
                vel = 0.55f + 0.1f * (float) (step - 12); // crescendo through the fill

            // Humanise: small velocity and timing drift.
            vel += (rng.nextFloat() * 2.0f - 1.0f) * 0.18f * o.humanise;
            double timing = (rng.nextFloat() * 2.0 - 1.0) * 0.02 * o.humanise; // up to ~1/50 beat

            if (step == 0 && timing < 0.0)
                timing = 0.0; // never push the downbeat before the bar start

            hits.push_back ({ step * 0.25 + swingOffset (step, o.swing) + timing, lane,
                              juce::jlimit (0.05f, 1.0f, vel) });
        }
    }

    std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.beat < b.beat; });
    return hits;
}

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

int sectionBars (Section s, int grooveBars)
{
    switch (s)
    {
        case Section::Explore:     return 4;
        case Section::IntoCombat:  return 2;
        case Section::CombatLoop:  return 8;
        case Section::OutOfCombat: return 2;
        case Section::Groove:
        default:                   return grooveBars;
    }
}

static void appendBar (std::vector<Hit>& out, const std::vector<Hit>& bar, int barIndex)
{
    for (auto h : bar)
    {
        h.beat += barIndex * 4.0;
        out.push_back (h);
    }
}

std::vector<Hit> renderSection (Section s, const Groove& g, PlayOptions o, int bars)
{
    std::vector<Hit> out;
    juce::Random rng ((juce::int64) o.seed * 31 + 5);

    auto isFill = [&o] (int bar, int total)
    {
        if (o.fillEvery <= 0) return false;
        return ((bar + 1) % o.fillEvery) == 0 || bar == total - 1;
    };

    switch (s)
    {
        case Section::Groove:
            for (int b = 0; b < bars; ++b)
                appendBar (out, renderGrooveBar (g, o, b, isFill (b, bars)), b);
            break;

        case Section::Explore:
        {
            auto e = o;
            e.level = juce::jmin (o.level, 1);
            e.fillEvery = 0;
            for (int b = 0; b < bars; ++b)
                appendBar (out, renderGrooveBar (g, e, b, false), b);
            break;
        }

        case Section::CombatLoop:
        {
            auto c = o;
            c.level = juce::jmax (o.level, 3);
            for (int b = 0; b < bars; ++b)
                appendBar (out, renderGrooveBar (g, c, b, isFill (b, bars)), b);
            break;
        }

        case Section::IntoCombat:
        {
            // Bar 1: the groove at Medium. Bar 2: a rising roll that gets denser and louder.
            auto m = o;
            m.level = 2;
            appendBar (out, renderGrooveBar (g, m, 0, false), 0);

            const double start = 4.0;
            for (int i = 0; i < 16; ++i)
            {
                const float ramp = (float) i / 15.0f;
                out.push_back ({ start + i * 0.25, 1, 0.45f + 0.5f * ramp });     // Mid 16ths
                if (i >= 8)  out.push_back ({ start + i * 0.25 + 0.125, 2, 0.4f + 0.5f * ramp }); // High 32nds
                if (i % 4 == 0) out.push_back ({ start + i * 0.25, 0, 0.6f + 0.35f * ramp });   // Low on beats
            }
            out.push_back ({ start, 5, 0.6f });            // Swell starts the build
            // The landing hit on the next downbeat, so it lands right when combat starts.
            out.push_back ({ 8.0, 0, 1.0f });
            out.push_back ({ 8.0, 4, 1.0f });
            break;
        }

        case Section::OutOfCombat:
        {
            // One big final hit, then a few hits that die away.
            out.push_back ({ 0.0, 0, 1.0f });
            out.push_back ({ 0.0, 1, 0.95f });
            out.push_back ({ 0.0, 4, 1.0f });
            const double tails[] = { 1.5, 2.5, 3.75, 5.5 };
            float v = 0.7f;
            for (auto t : tails)
            {
                out.push_back ({ t, 0, v });
                v *= 0.65f;
            }
            juce::ignoreUnused (rng);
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
        auto row = v.lanes[(size_t) lane];
        juce::String out;

        for (int step = 0; step < stepsPerBar; ++step)
        {
            juce::juce_wchar ch = step < row.length() ? row[step] : '.';
            const bool downbeat = (step % 4) == 0;
            const float r = rng.nextFloat();

            if (ch == 'x' && r < 0.18f)                 ch = '.';  // drop some ghost notes
            else if (ch == '.' && !downbeat && r < 0.10f && lane <= 2) ch = 'x'; // add a few
            else if (ch == 'x' && downbeat && r < 0.25f) ch = 'X'; // promote
            out << juce::String::charToString (ch);
        }
        v.lanes[(size_t) lane] = out;
    }

    v.name = g.name + " (var)";
    return v;
}
} // namespace dv
