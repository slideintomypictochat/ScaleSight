#pragma once
#include <juce_events/juce_events.h>
#include <juce_core/juce_core.h>
#include <mutex>

/*  Checks GitHub for a newer ScaleSight release and installs it.

    - Check: reads https://api.github.com/repos/<repo>/releases/latest and compares its tag
      (e.g. "v0.2.0") with the running version.
    - Install: downloads the release's "ScaleSight-Setup-<version>.exe", verifies it against the
      published "<installer>.sha256" file, then starts it. The installer asks Windows for admin
      rights (the VST3 folder is in Program Files) and asks you to close FL Studio, because
      Windows won't replace a plugin file that FL has loaded.

    All network work runs on a background thread: never the audio thread, never the UI thread.
    One Updater is shared by every ScaleSight instance in the process (juce::SharedResourcePointer),
    so opening several ScaleSight windows checks GitHub only once per session.
    Listeners (the window) get a ChangeBroadcaster message on the UI thread whenever the state changes.
*/
class Updater : public juce::ChangeBroadcaster,
                private juce::Thread
{
public:
    static constexpr const char* repo = "slideintomypictochat/ScaleSight";

    enum class State
    {
        idle,               // not checked yet
        checking,
        upToDate,
        updateAvailable,
        downloading,
        installerStarted,
        failed
    };

    struct Snapshot
    {
        State state = State::idle;
        juce::String latestVersion;    // e.g. "0.2.0"
        juce::String releaseName;      // e.g. "ScaleSight 0.2.0 - Stage 2: live keyboard"
        juce::String releasePageUrl;   // GitHub page with release notes
        juce::String message;          // error text when failed
        float progress = 0.0f;         // download progress, 0..1
        bool canInstall = false;       // an installer for this platform was found
    };

    Updater();
    ~Updater() override;

    static juce::String currentVersion();

    Snapshot getSnapshot() const;

    /** Checks GitHub, unless a check or download is already running. */
    void checkForUpdates();

    /** Checks once per DAW session (the first time any ScaleSight window opens). */
    void checkOncePerSession();

    /** Downloads, verifies and starts the installer. Only does something in State::updateAvailable. */
    void downloadAndInstall();

private:
    enum class Job { check, download };

    void run() override;
    void startJob (Job);
    void doCheck();
    void doDownload();

    void update (const std::function<void (Snapshot&)>& change);
    void fail (const juce::String& message);

    std::unique_ptr<juce::InputStream> openStream (const juce::URL&, int* statusCode,
                                                   const juce::String& accept) const;

    mutable std::mutex mutex;
    Snapshot snapshot;
    juce::String installerUrl, installerName, checksumUrl;
    Job job = Job::check;
    bool checkedThisSession = false;
    juce::WeakReference<Updater> weakSelf;

    JUCE_DECLARE_WEAK_REFERENCEABLE (Updater)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Updater)
};
