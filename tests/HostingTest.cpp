// Stress checks for the kit stack, using a stand-in drum plugin that can be slow, fail to load,
// or be busy, the way big sample players are. No real plugins are needed.
#include "FakePlugin.h"
#include <thread>


static int failures = 0;
static void check (bool ok, const String& what)
{
    std::cout << (ok ? "  ok   " : "  FAIL ") << what << std::endl;
    if (! ok) ++failures;
}

static MemoryBlock text (const String& s) { return { s.toRawUTF8(), s.getNumBytesAsUTF8() }; }
static void pump (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static FakeDrums* inst (DrumVaultProcessor& p, int i) { return dynamic_cast<FakeDrums*> (p.getLayerInstance (i)); }
static String kitIn (DrumVaultProcessor& p, int i) { auto* f = inst (p, i); return f == nullptr ? String ("(nothing)") : f->name + "/" + f->kit; }

// Wait until nothing is loading any more, however slow the machine is.
template <typename V> static void settle (V& v)
{
    for (int t = 0; t < 1000; ++t)
    {
        bool busy = false;
        for (int i = 0; i < v.getNumLayers(); ++i) busy = busy || v.layer (i).loadId != 0;
        if (! busy) break;
        pump (10);
    }
    pump (20);
}

struct Vault : DrumVaultProcessor
{
    Vault() { formatManager.addFormat (new FakeFormat()); setRateAndBufferSizeDetails (48000, 512); prepareToPlay (48000, 512); }
};

int main()
{
    ScopedJuceInitialiser_GUI init;

    // A project with one kit, as Logic would save it.
    MemoryBlock project;
    {
        Vault v;
        v.loadPluginIntoLayer (0, desc ("Slow"), text ("Abbey Road"));
        settle (v); pump (300);
        check (kitIn (v, 0) == "Slow/Abbey Road", "a kit loads with its settings");
        v.getStateInformation (project);
    }
    {
        Vault v;
        v.setStateInformation (project.getData(), (int) project.getSize());
        MemoryBlock again;
        v.getStateInformation (again);            // Logic autosaves before the kit has finished loading
        Vault w;
        w.setStateInformation (again.getData(), (int) again.getSize());
        settle (w); pump (400);
        check (kitIn (w, 0) == "Slow/Abbey Road", "saving while the kit is still loading keeps the kit: " + kitIn (w, 0));

        MemoryBlock mid;
        Vault x;
        x.setStateInformation (project.getData(), (int) project.getSize());
        pump (60);
        x.getStateInformation (mid);
        Vault y;
        y.setStateInformation (mid.getData(), (int) mid.getSize());
        settle (y); pump (400);
        check (kitIn (y, 0) == "Slow/Abbey Road", "saving half way through loading keeps the kit: " + kitIn (y, 0));
    }

    // The plugin can't be loaded (not installed, licence, drive unplugged): the project must not forget it.
    {
        Vault v;
        v.loadPluginIntoLayer (0, desc ("Missing"), text ("My kit"));
        settle (v);
        MemoryBlock m;
        v.getStateInformation (m);
        const auto xml = AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize());
        auto* layer = xml->getChildByName ("Layer");
        auto* st = layer->getChildByName ("PluginState");
        MemoryBlock kept;
        if (st != nullptr) kept.fromBase64Encoding (st->getAllSubText());
        check (layer->getChildByName ("PLUGIN") != nullptr && kept.toString() == "My kit", "a kit that couldn't load is still in the saved project");
    }

    // Two loads into the same layer finishing in the wrong order: the last one picked wins.
    {
        Vault v;
        v.loadPluginIntoLayer (0, desc ("Slow"));
        v.loadPluginIntoLayer (0, desc ("Quick"));
        settle (v); pump (400);
        check (kitIn (v, 0).startsWith ("Quick"), "picking another plugin while one loads: the last pick wins: " + kitIn (v, 0));
    }

    // A layer removed or emptied while loading, and a layer that moves up while loading.
    {
        Vault v;
        v.addLayer(); v.addLayer();
        v.loadPluginIntoLayer (1, desc ("Quick"), text ("one"));
        v.loadPluginIntoLayer (2, desc ("Slow"), text ("two"));
        pump (5);                       // both still on their way
        v.removeLayer (1);
        settle (v); pump (400);
        check (v.getNumLayers() == 2 && kitIn (v, 1) == "Slow/two", "a layer that moves up while loading gets its own kit: " + kitIn (v, 1));

        v.loadPluginIntoLayer (0, desc ("Slow"));
        v.clearLayer (0);
        settle (v); pump (400);
        check (inst (v, 0) == nullptr, "emptying a layer cancels its load: " + kitIn (v, 0));
    }

    // Opening a second project state straight after the first: nothing from the first leaks in.
    {
        MemoryBlock empty;
        { Vault e; e.getStateInformation (empty); }
        Vault v;
        v.setStateInformation (project.getData(), (int) project.getSize());
        pump (60);
        v.setStateInformation (empty.getData(), (int) empty.getSize());
        settle (v); pump (400);
        check (inst (v, 0) == nullptr, "undo / reopening: a late kit doesn't land in the wrong project: " + kitIn (v, 0));
    }

    // Removing a layer mid-groove leaves no note hanging on the others.
    {
        Vault v;
        v.addLayer();
        v.loadPluginIntoLayer (0, desc ("A")); v.loadPluginIntoLayer (1, desc ("B"));
        settle (v);
        for (int l = 0; l < dv::numLanes; ++l) v.setLaneNote (1, l, 60 + l);
        v.setLayerMuted (1, false);
        v.addLayer();
        AudioBuffer<float> b (2, 64); MidiBuffer m;
        for (int l = 0; l < dv::numLanes; ++l) { v.previewLane (0, l); v.previewLane (1, l); }
        v.processBlock (b, m);
        const bool ringing = inst (v, 0)->heldNotes() > 0 && inst (v, 1)->heldNotes() > 0;
        v.removeLayer (2);
        for (int i = 0; i < 1000; ++i) v.processBlock (b, m);
        check (ringing && inst (v, 0)->heldNotes() == 0 && inst (v, 1)->heldNotes() == 0,
               "removing a layer leaves no hanging notes: " + String (inst (v, 0)->heldNotes() + inst (v, 1)->heldNotes()) + " stuck");
    }

    // Bouncing: hosted plugins are told it's offline, so sample players wait for their samples.
    {
        Vault v;
        v.loadPluginIntoLayer (0, desc ("A"));
        settle (v);
        v.setNonRealtime (true);
        v.loadPluginIntoLayer (0, desc ("B"));
        AudioBuffer<float> b (2, 64); MidiBuffer m;
        v.processBlock (b, m);
        const bool first = inst (v, 0)->sawOffline;
        settle (v);
        v.processBlock (b, m);
        check (first && inst (v, 0)->sawOffline, "bouncing in Logic: kits are told it's an offline bounce");
    }

    // A plugin that runs its own message loop while saving, just as another load finishes.
    {
        Vault v;
        v.loadPluginIntoLayer (0, desc ("A"));
        settle (v);
        auto* a = inst (v, 0);
        bool survived = false;
        const int before = alive.load();
        a->whileSaving = [&] { pump (80); survived = alive.load() >= before && inst (v, 0) == a; };
        v.loadPluginIntoLayer (0, desc ("B"));
        MemoryBlock m;
        v.saveKit (0, "zz stress test");
        for (auto& f : v.getSavedKits()) if (f.getFileNameWithoutExtension() == "zz stress test") f.deleteFile();
        check (survived, "a plugin isn't swapped out while it's being asked for its settings");
        settle (v);
        check (kitIn (v, 0).startsWith ("B"), "... and the new one arrives afterwards");
    }

    // Looking at a layer in the window doesn't change what it plays.
    {
        Vault v;
        v.addLayer(); v.addLayer(); v.selectLayer (0);
        std::unique_ptr<AudioProcessorEditor> e (v.createEditor());
        for (int i : { 1, 2, 0, 1 }) { v.selectLayer (i); pump (20); }
        check (v.layer (1).followMain && v.layer (2).followMain, "clicking a layer leaves it following the main groove");
    }

    // Everything at once: audio running on its own thread while layers come, go and get saved.
    {
        Vault v;
        v.auditioning = true;
        std::atomic<bool> stop { false };
        std::atomic<int> blocks { 0 };
        std::atomic<double> worst { 0 };
        std::thread audio ([&]
        {
            AudioBuffer<float> b (2, 256); MidiBuffer m;
            while (! stop)
            {
                const auto t = Time::getMillisecondCounterHiRes();
                v.processBlock (b, m);
                const auto took = Time::getMillisecondCounterHiRes() - t;
                if (took > worst) worst = took;
                ++blocks;
                Thread::sleep (1);
            }
        });
        Random r (3);
        for (int i = 0; i < 1500; ++i)
        {
            const int layer = r.nextInt (v.getNumLayers());
            switch (r.nextInt (10))
            {
                case 0: v.addLayer(); break;
                case 1: v.removeLayer (layer); break;
                case 2: v.loadPluginIntoLayer (layer, desc ("Slow")); break;
                case 3: case 4: v.loadPluginIntoLayer (layer, desc (r.nextBool() ? "A" : "Missing")); break;
                case 5: { MemoryBlock m; v.getStateInformation (m); if (r.nextInt (4) == 0) v.setStateInformation (m.getData(), (int) m.getSize()); break; }
                case 6: v.clearLayer (layer); break;
                case 7: v.newVariation(); break;
                case 8: v.prepareToPlay (48000, r.nextBool() ? 128 : 1024); break;
                default: v.selectLayer (layer); break;
            }
            pump (3);
        }
        stop = true;
        audio.join();
        settle (v); pump (400);
        check (blocks > 500, "1,500 random changes with audio running: " + String (blocks.load()) + " blocks, slowest " + String (worst.load(), 2) + " ms");
    }
    pump (300);
    check (alive == 0, "every hosted plugin was closed: " + String (alive.load()) + " left over");

    std::cout << (failures == 0 ? "All hosting checks passed" : String (failures) + " hosting checks failed") << std::endl;
    return failures == 0 ? 0 : 1;
}
