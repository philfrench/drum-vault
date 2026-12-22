// Draws the plugin window to PNG files, to check the layout without Logic.
#include "../Source/PluginEditor.h"
#include "FakePlugin.h"
static void save (Component& c, const String& path)
{
    File f (path); f.deleteFile();
    FileOutputStream os (f);
    PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f), os);
}
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const String dir = argc > 1 ? argv[1] : ".";
    DrumVaultProcessor p;
    p.formatManager.addFormat (new FakeFormat());
    auto pump = [] (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); };
    p.setLayerKitName (0, "Abbey Road 60s");
    p.loadPluginIntoLayer (0, desc ("Kontakt 8"));
    pump (100);
    std::unique_ptr<AudioProcessorEditor> e (p.createEditor());
    save (*e, dir + "/dv_one.png");
    p.addLayer(); p.setLayerKitName (1, "Taiko ensemble"); p.setLaneNote (1, 0, 36); p.setLaneNote (1, 1, 40);
    p.loadPluginIntoLayer (1, desc ("Superior Drummer 3"));
    p.addLayer(); p.setLayerKitName (2, "Triangle"); p.setLaneNote (2, 4, 81);
    p.loadPluginIntoLayer (2, desc ("Missing"));
    p.setLayerFollowMain (1, false); p.selectLayer (1);
    p.setPlayingSection (dv::Section::CombatLoop);
    pump (100);
    save (*e, dir + "/dv_three.png");
    p.selectLayer (2); pump (50);
    save (*e, dir + "/dv_missing.png");
    while (p.addLayer() >= 0) {}
    MessageManager::getInstance()->runDispatchLoopUntil (100);
    save (*e, dir + "/dv_six.png");
    e.reset();
}
