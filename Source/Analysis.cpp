#include "Analysis.h"
#include <algorithm>

void Analysis::update (const NoteBridge& bridge, double seconds)
{
    seconds = std::clamp (seconds, 0.0, 1.0);   // e.g. after the UI thread was busy
    keyFinder.advance (seconds);

    bool changed = false;

    // 1. Every note-on since last time, from the monotonic per-pitch-class counters.
    for (int pc = 0; pc < 12; ++pc)
    {
        const auto count = bridge.noteOnCount[(size_t) pc].load (std::memory_order_relaxed);
        if (countsInitialised)
        {
            const auto delta = count - lastCounts[(size_t) pc];   // wraps correctly
            if (delta > 0)
                keyFinder.noteOn (pc, (double) std::min<std::uint32_t> (delta, 8));
        }
        lastCounts[(size_t) pc] = count;
    }
    countsInitialised = true;

    // 2. Held notes and the chord, only when the audio side reported a change.
    const auto version = bridge.version.load (std::memory_order_acquire);
    if (version != lastBridgeVersion)
    {
        lastBridgeVersion = version;

        std::bitset<128> held;
        std::vector<int> list;
        for (int n = 0; n < 128; ++n)
            if (bridge.held[(size_t) n].load (std::memory_order_relaxed))
            {
                held.set ((size_t) n);
                list.push_back (n);
            }

        const bool sustain = bridge.sustain.load (std::memory_order_relaxed);
        const auto chord = scalesight::detectChord (list);

        // A new chord is a little evidence for its root being "home" (more comes from how long it's held).
        if (chord && chord != current.chord)
        {
            keyFinder.addTonicEvidence (chord->root, 0.5);
            if (! current.chord || chord->root != current.chord->root || chord->type != current.chord->type)
                homeFinder.chordStarted (*chord);
        }

        // Remember what was sounding when everything is released.
        if (list.empty() && ! current.heldNotes.empty())
        {
            pendingResolution = current.chord ? current.chord->root : current.heldNotes.front() % 12;
            silentFor = 0.0;
        }
        else if (! list.empty())
        {
            pendingResolution = -1;
        }

        if (held != current.held || sustain != current.sustain || chord != current.chord)
        {
            current.held = held;
            current.heldNotes = std::move (list);
            current.sustain = sustain;
            current.chord = chord;
            if (chord)
            {
                current.lastChord = chord;

                auto& recent = current.recentChords;
                if (recent.empty() || recent.back() != *chord)
                {
                    recent.push_back (*chord);
                    if ((int) recent.size() > numRecentChords)
                        recent.erase (recent.begin());
                }
            }
            changed = true;
        }
    }

    // 3. Tonic evidence that grows with time: chords held longer and the bass line count for more.
    //    A pause after a chord or note marks it as a likely "home" (phrases tend to end there).
    homeFinder.advance (seconds, memorySeconds);
    if (current.chord)
    {
        homeFinder.hold (*current.chord, seconds);
        keyFinder.addTonicEvidence (current.chord->root, seconds * 0.8);
        if (current.chord->bass != current.chord->root)
            keyFinder.addTonicEvidence (current.chord->bass, seconds * 0.25);
    }
    if (! current.heldNotes.empty())
        keyFinder.addTonicEvidence (current.heldNotes.front() % 12, seconds * 0.3);   // lowest note

    if (pendingResolution >= 0)
    {
        silentFor += seconds;
        if (silentFor >= 0.5)
        {
            keyFinder.addTonicEvidence (pendingResolution, 1.0);
            pendingResolution = -1;
        }
    }

    // 4. Held notes count for longer the longer they're held.
    {
        std::array<bool, 12> heldPc {};
        for (int n : current.heldNotes)
            heldPc[(size_t) (n % 12)] = true;
        for (int pc = 0; pc < 12; ++pc)
            if (heldPc[(size_t) pc])
                keyFinder.addHeldTime (pc, seconds);
    }

    // 5. Re-rank the scales a few times a second (cheap, but no need to do it every frame).
    sinceMatchesUpdate += seconds;
    if (sinceMatchesUpdate >= 0.2 || changed)
    {
        sinceMatchesUpdate = 0.0;
        auto matches = keyFinder.topMatches (numMatches);

        const auto same = [] (const std::vector<scalesight::ScaleMatch>& a, const std::vector<scalesight::ScaleMatch>& b)
        {
            if (a.size() != b.size())
                return false;
            for (size_t i = 0; i < a.size(); ++i)
                if (a[i].root != b[i].root || a[i].type != b[i].type || a[i].percent != b[i].percent)
                    return false;
            return true;
        };

        if (! same (matches, current.matches))
        {
            current.matches = std::move (matches);
            changed = true;
        }
    }

    {
        const auto before = current.home;
        refreshHome();
        changed |= before != current.home;
    }

    if (changed)
        ++current.serial;
}

void Analysis::refreshHome()
{
    current.home = homeFinder.home();
    current.homePinned = homeFinder.isPinned();
}

void Analysis::pinHome (const scalesight::Chord& c)
{
    homeFinder.pin (c);
    refreshHome();
    ++current.serial;
}

void Analysis::clearHome()
{
    homeFinder.unpin();
    refreshHome();
    ++current.serial;
}

void Analysis::resetHistory()
{
    keyFinder.reset();
    homeFinder.reset();
    current.home.reset();
    current.homePinned = false;
    pendingResolution = -1;
    current.matches.clear();
    current.lastChord.reset();
    current.recentChords.clear();
    ++current.serial;
}
