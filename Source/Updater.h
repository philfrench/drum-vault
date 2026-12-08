#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#ifndef DV_BUILD_NUMBER
 #define DV_BUILD_NUMBER 0
#endif

// Checks GitHub for a newer Drum Vault release and installs it in place.
// Logic only loads plugins at launch, so a restart of Logic picks up the new version.
class Updater : public juce::ChangeBroadcaster,
                private juce::Thread
{
public:
    enum class State { idle, checking, upToDate, available, downloading, installed, failed };

    Updater();
    ~Updater() override;

    static int currentBuild() { return DV_BUILD_NUMBER; }
    static juce::String currentVersion() { return "0." + juce::String (currentBuild()); }

    void check();    // safe to call often: only checks once per run
    void install();  // after check() said an update is available

    State getState() const { return (State) state.load(); }
    int getLatestBuild() const { return latestBuild.load(); }
    juce::String getMessage() const;

    // Listeners get a change message (on the message thread) whenever the state changes.

private:
    void run() override;
    bool doCheck();
    bool doInstall();
    void setState (State s, const juce::String& msg = {});
    static bool runTool (const juce::StringArray& args, int timeoutMs = 120000);

    std::atomic<int> state { (int) State::idle };
    std::atomic<int> latestBuild { 0 };
    std::atomic<bool> wantInstall { false };
    juce::CriticalSection lock;
    juce::String message;
    juce::URL zipUrl;
    bool checkedThisRun = false;

};
