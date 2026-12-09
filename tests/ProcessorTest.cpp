// Quick checks run on CI: grooves render, MIDI files come out right, playback doesn't crash.
#include "../Source/PluginProcessor.h"

using namespace juce;

static int failures = 0;
static void check (bool ok, const String& what)
{
    std::cout << (ok ? "  ok   " : "  FAIL ") << what << std::endl;
    if (! ok) ++failures;
}

int main()
{
    ScopedJuceInitialiser_GUI init;
    DrumVaultProcessor p;

    // Every groove, every level: hits stay inside the bar and get busier with intensity.
    for (auto& g : dv::grooveLibrary())
    {
        size_t prev = 0;
        bool grows = true, inside = true;
        for (int level = 0; level < dv::numLevels; ++level)
        {
            dv::PlayOptions o; o.level = level; o.humanise = 0.0f; o.fillEvery = 0;
            auto hits = dv::renderGrooveBar (g, o, 0, false);
            for (auto& h : hits) inside = inside && h.beat >= 0.0 && h.beat < 4.0;
            if (hits.size() < prev) grows = false;
            prev = hits.size();
        }
        check (inside && grows, g.name + ": in the bar, busier at each level");
    }

    // Every groove is whole bars, all lanes the same length.
    for (auto& g : dv::grooveLibrary())
    {
        bool ok = g.lanes[0].length() % dv::stepsPerBar == 0;
        for (auto& l : g.lanes) ok = ok && l.length() == g.lanes[0].length() && l.containsOnly (".xX");
        check (ok, g.name + String (" is ") + String (g.bars()) + " bar(s), lanes line up");
    }

    // Sections at different lengths, both kit types.
    for (auto style : { dv::Style::Orchestral, dv::Style::DrumKit })
    {
        const auto& g = dv::grooveLibrary()[(size_t) dv::firstGrooveOfStyle (style)];
        for (int bars : { 1, 2, 4, 8 })
        {
            dv::PlayOptions o; o.level = 3;
            auto into = dv::renderSection (dv::Section::IntoCombat, g, o, bars);
            auto out = dv::renderSection (dv::Section::OutOfCombat, g, o, bars);
            const bool lands = ! into.empty() && std::abs (into.back().beat - bars * 4.0) < 0.001;
            bool fits = ! out.empty();
            for (auto& h : out) fits = fits && h.beat < bars * 4.0;
            check (lands && fits, String (dv::styleName (style)) + ": into/out of combat at " + String (bars) + " bars");
        }
    }

    // MIDI export for each section.
    for (auto s : { dv::Section::Groove, dv::Section::Explore, dv::Section::IntoCombat, dv::Section::CombatLoop, dv::Section::OutOfCombat })
    {
        auto f = p.writeMidiFile (s);
        MidiFile mf;
        FileInputStream in (f);
        const bool read = in.openedOk() && mf.readFrom (in);
        int notes = 0;
        if (read)
            for (auto* e : *mf.getTrack (0))
                if (e->message.isNoteOn()) ++notes;
        check (read && notes > 0, String ("MIDI export: ") + dv::sectionName (s) + " (" + String (notes) + " notes) -> " + f.getFileName());
    }

    // Audition playback for 5 seconds of audio with no kit loaded (should be silent, not crash).
    p.setRateAndBufferSizeDetails (48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    p.auditioning = true;
    AudioBuffer<float> buf (2, 512);
    MidiBuffer midi;
    for (int i = 0; i < 48000 * 5 / 512; ++i)
        p.processBlock (buf, midi);
    check (p.loopBeat.load() > 0.0, "audition clock moves (" + String (p.loopBeat.load(), 2) + " beats into the loop)");
    p.auditioning = false;
    p.processBlock (buf, midi);
    check (p.loopBeat.load() < 0.0, "audition stops");

    // Learn: next note played is assigned to the lane.
    p.learnLane = 2;
    midi.addEvent (MidiMessage::noteOn (1, 60, (uint8) 100), 10);
    p.processBlock (buf, midi);
    check (p.getLaneNote (0, 2) == 60 && p.learnLane.load() == -1, "Learn assigns note 60 to High");

    // State round trip.
    MemoryBlock state;
    p.getStateInformation (state);
    DrumVaultProcessor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    check (q.getLaneNote (0, 2) == 60, "saved project restores lanes");

    std::cout << (failures == 0 ? "All checks passed" : String (failures) + " checks failed") << std::endl;
    return failures == 0 ? 0 : 1;
}
