#pragma once
#include <bitset>
#include <optional>
#include <vector>
#include "NoteBridge.h"
#include "scalesight/ChordDetector.h"
#include "scalesight/KeyFinder.h"

/*  Turns the raw note data from the audio thread into what the window shows:
    held notes, the current chord, and the scales that fit recent playing.

    Runs on the UI (message) thread, ticked ~30 times a second by the processor, so the scale
    history keeps building even while the ScaleSight window is closed. It only reads the
    NoteBridge atomics: it never waits on the audio thread.
*/
class Analysis
{
public:
    struct Result
    {
        std::bitset<128> held;                     // notes sounding now
        std::vector<int> heldNotes;                // the same, as a sorted list
        bool sustain = false;
        std::optional<scalesight::Chord> chord;    // nothing when no recognisable chord
        std::optional<scalesight::Chord> lastChord;   // the most recent chord, kept after it's released
        std::vector<scalesight::ScaleMatch> matches;   // best first, up to 5
        std::uint32_t serial = 0;                  // bumped whenever anything above changes
    };

    /** Reads the bridge and updates the result. `seconds` = time since the last call. */
    void update (const NoteBridge&, double seconds);

    /** Forgets the scale history (the Reset button). */
    void resetHistory();

    const Result& result() const noexcept { return current; }

    static constexpr int numMatches = 5;

private:
    scalesight::KeyFinder keyFinder;
    Result current;
    std::array<std::uint32_t, 12> lastCounts {};
    bool countsInitialised = false;
    std::uint32_t lastBridgeVersion = ~0u;
    double sinceMatchesUpdate = 0.0;

    // "Where you stopped": the chord root / bass note sounding just before a pause
    int pendingResolution = -1;
    double silentFor = 0.0;
};
