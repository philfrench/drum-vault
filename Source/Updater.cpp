#include "Updater.h"

using namespace juce;

static const char* releasesUrl = "https://api.github.com/repos/philfrench/drum-vault/releases/latest";

static File componentsFolder()
{
    return File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Library/Audio/Plug-Ins/Components");
}

Updater::Updater() : Thread ("Drum Vault updater")
{
    // Tidy up the previous version left behind by the last update.
    componentsFolder().getChildFile ("Drum Vault.component.old").deleteRecursively();
}

Updater::~Updater()
{
    stopThread (15000);
}

String Updater::getMessage() const
{
    const ScopedLock sl (lock);
    return message;
}

void Updater::setState (State s, const String& msg)
{
    {
        const ScopedLock sl (lock);
        message = msg;
    }
    state = (int) s;
    sendChangeMessage();
}

void Updater::check()
{
   #if JUCE_MAC
    if (checkedThisRun || currentBuild() <= 0 || isThreadRunning())
        return; // local developer builds never ask to update
    checkedThisRun = true;
    wantInstall = false;
    startThread();
   #endif
}

void Updater::install()
{
    if (getState() != State::available && getState() != State::failed)
        return;
    if (isThreadRunning())
        return;
    wantInstall = true;
    startThread();
}

void Updater::run()
{
    if (wantInstall)
    {
        setState (State::downloading, "Downloading Drum Vault 0." + String (latestBuild.load()) + "...");
        if (doInstall())
            setState (State::installed, "Updated to 0." + String (latestBuild.load()) + ". Restart Logic to use it.");
        return;
    }

    setState (State::checking);
    if (doCheck())
        setState (latestBuild.load() > currentBuild() ? State::available : State::upToDate);
}

bool Updater::doCheck()
{
    auto stream = URL (releasesUrl).createInputStream (
        URL::InputStreamOptions (URL::ParameterHandling::inAddress)
            .withExtraHeaders ("User-Agent: DrumVault\r\nAccept: application/vnd.github+json")
            .withConnectionTimeoutMs (8000));

    if (stream == nullptr)
    {
        setState (State::idle); // offline: say nothing
        return false;
    }

    auto json = JSON::parse (stream->readEntireStreamAsString());
    const auto tag = json.getProperty ("tag_name", {}).toString();      // e.g. "v0.12"
    const int build = tag.fromLastOccurrenceOf (".", false, false).getIntValue();

    if (auto* assets = json.getProperty ("assets", {}).getArray())
        for (auto& asset : *assets)
            if (asset.getProperty ("name", {}).toString() == "Drum-Vault-mac.zip")
                zipUrl = URL (asset.getProperty ("browser_download_url", {}).toString());

    if (build <= 0 || zipUrl.isEmpty())
    {
        setState (State::idle);
        return false;
    }

    latestBuild = build;
    return true;
}

bool Updater::runTool (const StringArray& args, int timeoutMs)
{
    ChildProcess p;
    if (! p.start (args, ChildProcess::wantStdOut | ChildProcess::wantStdErr))
        return false;
    if (! p.waitForProcessToFinish (timeoutMs))
    {
        p.kill();
        return false;
    }
    return p.getExitCode() == 0;
}

bool Updater::doInstall()
{
    auto work = File::getSpecialLocation (File::tempDirectory).getChildFile ("Drum Vault Update");
    work.deleteRecursively();
    work.createDirectory();
    auto zip = work.getChildFile ("Drum-Vault-mac.zip");

    // ---- Download ----
    {
        auto in = zipUrl.createInputStream (URL::InputStreamOptions (URL::ParameterHandling::inAddress)
                                                .withExtraHeaders ("User-Agent: DrumVault")
                                                .withConnectionTimeoutMs (15000)
                                                .withNumRedirectsToFollow (8));
        FileOutputStream out (zip);
        if (in == nullptr || ! out.openedOk())
        {
            setState (State::failed, "Couldn't download the update. Check your internet and try again.");
            return false;
        }

        HeapBlock<char> buf (65536);
        for (;;)
        {
            if (threadShouldExit())
                return false;
            const int n = in->read (buf.get(), 65536);
            if (n <= 0) break;
            out.write (buf.get(), (size_t) n);
        }
        out.flush();
    }

    // ---- Unzip (ditto keeps the bundle's signature and permissions intact) ----
    if (! runTool ({ "/usr/bin/ditto", "-x", "-k", zip.getFullPathName(), work.getFullPathName() }))
    {
        setState (State::failed, "The download looks damaged. Try again.");
        return false;
    }

    auto newComponent = work.getChildFile ("Drum Vault/Drum Vault.component");
    if (! newComponent.isDirectory())
    {
        setState (State::failed, "The update didn't contain the plugin. Try again later.");
        return false;
    }

    // ---- Swap the plugin in. The old one is kept until next launch in case Logic still has it open. ----
    auto dest = componentsFolder().getChildFile ("Drum Vault.component");
    auto old = componentsFolder().getChildFile ("Drum Vault.component.old");
    componentsFolder().createDirectory();
    old.deleteRecursively();

    if (dest.exists() && ! dest.moveFileTo (old))
    {
        setState (State::failed, "Couldn't replace the plugin file.");
        return false;
    }

    if (! runTool ({ "/usr/bin/ditto", newComponent.getFullPathName(), dest.getFullPathName() }))
    {
        old.moveFileTo (dest); // put the old one back
        setState (State::failed, "Couldn't install the new plugin.");
        return false;
    }

    // ---- The standalone app too, if it's installed ----
    auto app = File ("/Applications/Drum Vault.app");
    auto newApp = work.getChildFile ("Drum Vault/Drum Vault.app");
    if (app.isDirectory() && newApp.isDirectory())
    {
        auto oldApp = work.getChildFile ("old.app");
        if (app.moveFileTo (oldApp))
            if (! runTool ({ "/usr/bin/ditto", newApp.getFullPathName(), app.getFullPathName() }))
                oldApp.moveFileTo (app);
    }

    runTool ({ "/usr/bin/xattr", "-dr", "com.apple.quarantine", dest.getFullPathName() }, 20000);
    runTool ({ "/usr/bin/killall", "-9", "AudioComponentRegistrar" }, 10000);
    return true;
}
