#pragma once
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "scalesight/ChordDetector.h"
#include "scalesight/ScaleLibrary.h"

/*  "Next moves": where to go from the chord you're on, and how to get back home.

    Built from moves that come up again and again in R&B / Neptunes-style progressions:
      - staying in the key (the usual next chords),
      - the major 7th chord a half step above home, which slides straight back down (Fmaj7 -> Em9),
      - the dominant 7th a fifth above home, whose leading note rises into it (A7 -> Dm),
      - the same chord shape moved a whole step (D9sus4 -> C9sus4 -> D9sus4),
    and, once you're outside the scale, the note each outside note resolves to (F -> E).
*/
namespace scalesight
{
    /** The index of a chord type by its suffix ("maj7", "7", "9sus4"...), or -1. */
    int chordTypeIndex (const char* suffix) noexcept;

    /** The chord's notes as MIDI notes in a close voicing, root at or above `lowest`. */
    std::vector<int> voicing (const Chord&, int lowest = 48);

    /** True when any of the chord's notes is outside `scale` (false when no scale). */
    bool isOutside (const Chord&, PitchClassSet scale) noexcept;

    /** A scale that suits the chord on its own ("Follow the chord"): m7 -> Dorian, sus/7 -> Mixolydian,
        maj7 -> Lydian or Major, 7b9 -> harmonic minor a fifth below, m7b5 -> Locrian...
        The song's scale (may be empty) breaks ties, e.g. Dorian or Aeolian for a minor chord. */
    struct ChordScale { int root; ScaleType type; };
    ChordScale chordScaleFor (const Chord&, PitchClassSet songScale);

    struct Move
    {
        enum class Kind { inKey, tension, home };
        Chord chord;
        Kind kind = Kind::inKey;
        std::string description;   // "half step above home, slides back down"
    };

    struct MovePlan
    {
        bool outside = false;                          // the chord leaves the scale: show the way back
        std::vector<Move> moves;                       // in key first, then tension, then home; at most 5
        std::vector<std::pair<int, int>> wayBack;      // outside pitch class -> the scale note it resolves to
    };

    /** The moves to suggest from `current`. `home` is the chord you keep coming back to (if
        nothing yet, the scale's first chord is used). Empty without a scale. */
    MovePlan planMoves (const Chord& current, std::optional<Chord> home,
                        int scaleRoot, ScaleType scaleType, Spelling = Spelling::sharps);

    /** Works out "home": the chord you keep coming back to and hold longest.
        Each new arrival counts 1, each second held 1, and everything fades over time (use a slow
        fade, e.g. the scale finder's memory, so the chord you just played doesn't win by recency). */
    class HomeFinder
    {
    public:
        void chordStarted (const Chord&);
        void hold (const Chord&, double seconds);
        void advance (double seconds, double halfLifeSeconds);

        /** The home chord: the one you picked, else the strongest once it's clear enough. */
        /** With `scale`, only chords that fit it count, and chords on `tonic` (the scale's root)
            count half as much again. A picked home is always kept. */
        std::optional<Chord> home (PitchClassSet scale = {}, int tonic = -1) const;

        void pin (const Chord&);     // "make this home"
        void unpin();
        bool isPinned() const noexcept   { return pinned.has_value(); }
        void reset();

    private:
        double& weightFor (const Chord&);
        std::vector<std::pair<Chord, double>> weights;   // bass ignored: C/E counts as C
        std::optional<Chord> pinned;
    };
}
