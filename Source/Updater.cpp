#include "Updater.h"
#include <juce_cryptography/juce_cryptography.h>
#include "scalesight/Version.h"

namespace
{
    constexpr int timeoutMs = 10000;

    juce::String releaseDownloadPrefix()
    {
        // Only ever download from this repository's own GitHub releases.
        return juce::String ("https://github.com/") + Updater::repo + "/releases/download/";
    }
}

Updater::Updater() : juce::Thread ("ScaleSight updater") {}

Updater::~Updater()
{
    signalThreadShouldExit();
    stopThread (timeoutMs + 2000);
}

juce::String Updater::currentVersion()
{
    return JucePlugin_VersionString;
}

Updater::Snapshot Updater::getSnapshot() const
{
    const std::lock_guard<std::mutex> lock (mutex);
    return snapshot;
}

void Updater::update (const std::function<void (Snapshot&)>& change)
{
    {
        const std::lock_guard<std::mutex> lock (mutex);
        change (snapshot);
    }
    sendChangeMessage();   // async: listeners hear about it on the UI thread
}

void Updater::fail (const juce::String& message)
{
    update ([&] (Snapshot& s)
    {
        s.state = State::failed;
        s.message = message;
        s.progress = 0.0f;
    });
}

void Updater::checkOncePerSession()
{
    JUCE_ASSERT_MESSAGE_THREAD
    if (checkedThisSession)
        return;

    checkedThisSession = true;
    checkForUpdates();
}

void Updater::checkForUpdates()
{
    JUCE_ASSERT_MESSAGE_THREAD
    checkedThisSession = true;
    startJob (Job::check);
}

void Updater::downloadAndInstall()
{
    JUCE_ASSERT_MESSAGE_THREAD
    if (getSnapshot().state == State::updateAvailable)
        startJob (Job::download);
}

void Updater::startJob (Job newJob)
{
    if (isThreadRunning())
        return;   // one job at a time

    job = newJob;
    weakSelf = this;   // created here, on the UI thread; copied (thread-safely) by the worker
    update ([&] (Snapshot& s)
    {
        s.state = newJob == Job::check ? State::checking : State::downloading;
        s.message = {};
        s.progress = 0.0f;
    });
    startThread (juce::Thread::Priority::background);
}

void Updater::run()
{
    if (job == Job::check)
        doCheck();
    else
        doDownload();
}

std::unique_ptr<juce::InputStream> Updater::openStream (const juce::URL& url, int* statusCode,
                                                        const juce::String& accept) const
{
    return url.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                      .withExtraHeaders ("User-Agent: ScaleSight-Updater/" + currentVersion()
                                                         + "\r\nAccept: " + accept)
                                      .withConnectionTimeoutMs (timeoutMs)
                                      .withNumRedirectsToFollow (5)
                                      .withStatusCode (statusCode));
}

//==============================================================================
void Updater::doCheck()
{
    int status = 0;
    const juce::URL url (juce::String ("https://api.github.com/repos/") + repo + "/releases/latest");
    auto stream = openStream (url, &status, "application/vnd.github+json");

    if (threadShouldExit())
        return;

    if (stream == nullptr)
        return fail ("Couldn't reach GitHub. Check your internet connection.");

    if (status == 404)   // no releases published yet
    {
        update ([] (Snapshot& s) { s.state = State::upToDate; });
        return;
    }

    if (status != 200)
        return fail ("GitHub answered with error " + juce::String (status) + ". Try again later.");

    const auto json = juce::JSON::parse (stream->readEntireStreamAsString());
    const auto tag  = json.getProperty ("tag_name", {}).toString();

    if (! scalesight::Version::parse (tag.toStdString()))
        return fail ("The latest release has an unexpected version tag (" + tag + ").");

    // Find the Windows installer and its checksum among the release's files.
    juce::String foundInstallerUrl, foundInstallerName, foundChecksumUrl;

    if (auto* assets = json.getProperty ("assets", {}).getArray())
    {
        for (const auto& asset : *assets)
        {
            const auto name = asset.getProperty ("name", {}).toString();
            const auto link = asset.getProperty ("browser_download_url", {}).toString();

            if (! link.startsWith (releaseDownloadPrefix()))
                continue;

            if (name.startsWith ("ScaleSight-Setup-") && name.endsWithIgnoreCase (".exe"))
            {
                foundInstallerName = name;
                foundInstallerUrl  = link;
            }
        }

        for (const auto& asset : *assets)
        {
            const auto link = asset.getProperty ("browser_download_url", {}).toString();
            if (foundInstallerName.isNotEmpty()
                && asset.getProperty ("name", {}).toString() == foundInstallerName + ".sha256"
                && link.startsWith (releaseDownloadPrefix()))
                foundChecksumUrl = link;
        }
    }

    const auto latest = scalesight::Version::parse (tag.toStdString())->toString();
    const bool newer  = scalesight::isNewerVersion (tag.toStdString(), currentVersion().toStdString());

   #if JUCE_WINDOWS
    const bool canInstall = foundInstallerUrl.isNotEmpty() && foundChecksumUrl.isNotEmpty();
   #else
    const bool canInstall = false;   // other platforms: open the release page instead
   #endif

    {
        const std::lock_guard<std::mutex> lock (mutex);
        installerUrl  = foundInstallerUrl;
        installerName = foundInstallerName;
        checksumUrl   = foundChecksumUrl;
    }

    update ([&] (Snapshot& s)
    {
        s.state          = newer ? State::updateAvailable : State::upToDate;
        s.latestVersion  = latest;
        s.releaseName    = json.getProperty ("name", {}).toString();
        s.releasePageUrl = json.getProperty ("html_url", {}).toString();
        s.canInstall     = canInstall;
        if (s.releaseName.isEmpty())
            s.releaseName = "ScaleSight " + latest;
    });
}

//==============================================================================
void Updater::doDownload()
{
    juce::String urlText, name, sumUrlText;
    {
        const std::lock_guard<std::mutex> lock (mutex);
        urlText = installerUrl;
        name = installerName;
        sumUrlText = checksumUrl;
    }

    if (urlText.isEmpty() || sumUrlText.isEmpty())
        return fail ("This release has no installer. Download it from the release page instead.");

    // 1. the expected checksum
    int status = 0;
    auto sumStream = openStream (juce::URL (sumUrlText), &status, "application/octet-stream");
    if (sumStream == nullptr || status != 200)
        return fail ("Couldn't download the installer's checksum. Try again later.");

    const auto expected = sumStream->readEntireStreamAsString().trim()
                              .upToFirstOccurrenceOf (" ", false, false).toLowerCase();
    if (expected.length() != 64 || ! expected.containsOnly ("0123456789abcdef"))
        return fail ("The installer's checksum file is not valid.");

    // 2. the installer itself, into a fresh temp folder
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ScaleSight-Update");
    folder.deleteRecursively();
    folder.createDirectory();
    const auto target = folder.getChildFile (juce::File::createLegalFileName (name));

    status = 0;
    auto in = openStream (juce::URL (urlText), &status, "application/octet-stream");
    if (in == nullptr || status != 200)
        return fail ("Couldn't download the installer. Check your internet connection.");

    {
        juce::FileOutputStream out (target);
        if (! out.openedOk())
            return fail ("Couldn't save the installer to " + folder.getFullPathName());

        const auto total = in->getTotalLength();
        juce::HeapBlock<char> buffer (64 * 1024);
        juce::int64 done = 0;
        float lastReported = 0.0f;

        while (! in->isExhausted())
        {
            if (threadShouldExit())
                return;

            const int got = in->read (buffer, 64 * 1024);
            if (got < 0)
                return fail ("The download was interrupted. Try again.");
            if (got == 0)
                break;

            if (! out.write (buffer, (size_t) got))
                return fail ("Couldn't write the installer to disk. Is the disk full?");

            done += got;
            if (total > 0)
            {
                const float p = (float) ((double) done / (double) total);
                if (p - lastReported >= 0.02f)
                {
                    lastReported = p;
                    update ([p] (Snapshot& s) { s.progress = p; });
                }
            }
        }

        out.flush();
        if (total > 0 && done != total)
            return fail ("The download was incomplete. Try again.");
    }

    // 3. verify, then start it
    const auto actual = juce::SHA256 (target).toHexString().toLowerCase();
    if (actual != expected)
    {
        target.deleteFile();
        return fail ("The downloaded installer didn't match its checksum, so it was not started. Try again.");
    }

    // Start the installer on the UI thread (Windows shell calls prefer it). `self` is a weak
    // reference, so this is safe even if every ScaleSight instance is closed in the meantime.
    juce::MessageManager::callAsync ([self = weakSelf, target]
    {
        const bool started = target.startAsProcess();

        if (self == nullptr)
            return;

        if (started)
            self->update ([] (Snapshot& s) { s.state = State::installerStarted; s.progress = 1.0f; });
        else
            self->fail ("Couldn't start the installer. It's saved at " + target.getFullPathName()
                        + ": close FL Studio and double-click it.");
    });
}
