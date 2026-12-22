#pragma once
#include <bitset>
#include <optional>
#include <vector>
#include "NoteBridge.h"
#include "scalesight/ChordDetector.h"
#include "scalesight/KeyFinder.h"
#include "scalesight/Moves.h"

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
        std::vector<scalesight::Chord> recentChords;   // the last few different chords, oldest first
        std::optional<scalesight::Chord> home;         // the chord you keep coming back to
        bool homePinned = false;                       // home was picked by hand
        std::uint32_t serial = 0;                  // bumped whenever anything above changes
    };

    /** Reads the bridge and updates the result. `seconds` = time since the last call. */
    void update (const NoteBridge&, double seconds);

    /** Forgets the scale history (the Reset button). */
    void resetHistory();

    /** How long the scale finder remembers what you played, in seconds (the "memory" setting).
        Notes fade to half their weight in 0.4 of that time. */
    void setMemorySeconds (double seconds) noexcept   { keyFinder.setHalfLife (seconds * 0.4); memorySeconds = seconds; }

    /** Makes `chord` home (until clearHome or Reset). */
    void pinHome (const scalesight::Chord&);
    /** Goes back to working home out automatically. */
    void clearHome();
    /** Home among the chords that fit `scale` (or the picked one). */
    std::optional<scalesight::Chord> homeIn (scalesight::PitchClassSet scale, int tonic) const   { return homeFinder.home (scale, tonic); }

    const Result& result() const noexcept { return current; }

    static constexpr int numMatches = 5;
    static constexpr int numRecentChords = 8;

private:
    scalesight::KeyFinder keyFinder;
    scalesight::HomeFinder homeFinder;
    double memorySeconds = 20.0;
    void refreshHome();
    Result current;
    std::array<std::uint32_t, 12> lastCounts {};
    bool countsInitialised = false;
    std::uint32_t lastBridgeVersion = ~0u;
    double sinceMatchesUpdate = 0.0;

    // "Where you stopped": the chord root / bass note sounding just before a pause
    int pendingResolution = -1;
    double silentFor = 0.0;
};
