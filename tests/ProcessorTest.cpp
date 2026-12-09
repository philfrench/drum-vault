// Quick checks run on CI: grooves render, MIDI files come out right, playback doesn't crash.
#include "../Source/PluginProcessor.h"
#include "../Source/MidiLibrary.h"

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
        bool ok = g.lanes[0].length() % g.stepsPerBar == 0 && ! g.name.contains ("[check pattern]");
        for (auto& l : g.lanes) ok = ok && l.length() == g.lanes[0].length() && l.containsOnly (".xX");
        check (ok, g.name + String (" is ") + String (g.bars()) + " bar(s), lanes line up");
    }

    // Sections at different lengths, every kit type, every intro/outro style, every feel.
    for (auto style : { dv::Style::Orchestral, dv::Style::DrumKit, dv::Style::Percussion })
    {
        const auto& g = dv::grooveLibrary()[(size_t) dv::firstGrooveOfStyle (style)];
        bool ok = true;
        String why;
        for (int bars : { 1, 2, 3, 4, 8, 16 })
            for (int st = 0; st < 5; ++st)
                for (auto feel : { dv::Feel::Half, dv::Feel::Normal, dv::Feel::Double })
                {
                    dv::PlayOptions o; o.level = 2; o.intoStyle = st; o.outStyle = st; o.feel = feel;
                    auto into = dv::renderSection (dv::Section::IntoCombat, g, o, bars);
                    auto out = dv::renderSection (dv::Section::OutOfCombat, g, o, bars);
                    const bool lands = ! into.empty() && std::abs (into.back().beat - bars * 4.0) < 0.001;
                    bool fits = ! out.empty();
                    for (auto& h : out) fits = fits && h.beat >= 0.0 && h.beat < bars * 4.0;
                    for (auto& h : into) fits = fits && h.beat >= 0.0 && h.beat <= bars * 4.0;
                    if (! (lands && fits)) { ok = false; why = String (bars) + " bars, style " + String (st) + ", feel " + String ((int) feel); }
                }
        check (ok, String (dv::styleName (style)) + ": every into/out style, length and feel" + (ok ? String() : " (" + why + ")"));
    }

    // The combat loop plays exactly the chosen groove and intensity.
    {
        const auto& g = dv::grooveLibrary()[0];
        dv::PlayOptions o; o.level = 2; o.fillEvery = 0; o.humanise = 0.0f;
        auto loop = dv::renderSection (dv::Section::CombatLoop, g, o, 1);
        auto bar = dv::renderGrooveBar (g, o, 0, false);
        check (loop.size() == bar.size(), "Combat loop at Medium = the groove at Medium");
    }

    // Half time takes twice as long, double time half.
    {
        const auto& g = dv::grooveLibrary()[0];
        dv::PlayOptions o; o.fillEvery = 0; o.humanise = 0.0f;
        o.feel = dv::Feel::Normal; auto n = dv::renderSection (dv::Section::Groove, g, o, 2);
        o.feel = dv::Feel::Half;   auto h = dv::renderSection (dv::Section::Groove, g, o, 2);
        o.feel = dv::Feel::Double; auto d = dv::renderSection (dv::Section::Groove, g, o, 2);
        check (h.size() * 2 == n.size() && d.size() == n.size() * 2, "half time / double time");
    }

    // A MIDI file groove from a library.
    {
        MidiMessageSequence seq;
        for (int b = 0; b < 8; ++b)
        {
            seq.addEvent (MidiMessage::noteOn (10, 36, (uint8) 120), b * 960.0 * 2);
            seq.addEvent (MidiMessage::noteOn (10, 38, (uint8) 70), b * 960.0 * 2 + 960.0);
        }
        MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (seq);
        auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("dv-test-groove.mid");
        f.deleteFile();
        { FileOutputStream os (f); mf.writeTo (os); }
        dv::Groove g;
        const bool loaded = MidiLibrary::loadGroove (f, dv::Style::DrumKit, g);
        dv::PlayOptions o; o.fillEvery = 0; o.level = 3;
        auto all = dv::renderSection (dv::Section::Groove, g, o, 4);
        o.level = 1;
        auto light = dv::renderSection (dv::Section::Groove, g, o, 4);
        check (loaded && g.bars() == 4 && all.size() == 16 && light.size() == 8 && all[0].note == 36,
               "MIDI groove: " + String (g.bars()) + " bars, " + String ((int) all.size()) + " notes, Light keeps the loud ones");
    }

    // The kit stack.
    {
        DrumVaultProcessor s;
        const int a = s.addLayer(), b = s.addLayer();
        s.setLaneNote (b, 2, 81);                 // layer 3 plays only the third lane, as a triangle
        s.setLayerFollowMain (a, false);
        s.setLayerStyle (a, dv::Style::Percussion);
        s.selectLayer (a);
        s.chooseBuiltinGroove (dv::firstGrooveOfStyle (dv::Style::Percussion));
        MemoryBlock st; s.getStateInformation (st);
        DrumVaultProcessor t; t.setStateInformation (st.getData(), (int) st.getSize());
        check (t.getNumLayers() == 3 && ! t.layer (1).followMain && t.layer (1).style == dv::Style::Percussion
               && t.getLaneNote (2, 2) == 81 && t.getLaneNote (2, 0) == -1, "kit stack: 3 layers saved and restored");
        t.removeLayer (1);
        check (t.getNumLayers() == 2 && t.getLaneNote (1, 2) == 81, "kit stack: removing a layer");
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
