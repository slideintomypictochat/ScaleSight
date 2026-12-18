#pragma once
#include <array>
#include <vector>
#include "scalesight/ScaleLibrary.h"

namespace scalesight
{
    struct ScaleMatch
    {
        int root = 0;
        ScaleType type = ScaleType::major;
        double score = 0.0;   // 0..1
        int percent = 0;      // score as a whole percentage, for display

        PitchClassSet notes() const noexcept { return scaleNotes (root, type); }
    };

    /** Works out which keys/scales fit what's been played recently.

        Keeps a weight per pitch class that fades over time (half-life ~8 s by default, so a
        note has mostly faded after ~20 s). Every note-on adds weight, held notes add a little
        more for as long as they're held, and chord roots / bass notes add "tonic evidence",
        which decides between scales that share the same notes (C Major vs A Minor vs D Dorian).

        Each of the 12 roots x 12 scales is scored on:
          - fit:      how much of what you played is inside the scale (most important)
          - coverage: how many of the scale's notes you've actually used (so a pentatonic beats
                      the full major scale when you only play pentatonic notes, and vice versa)
          - tonic:    how strongly the scale's root has been played / used as a chord root
          - and a small prior, so Major and Minor win close calls against rarer modes
        Not thread-safe: use from one thread (ScaleSight uses the UI thread). */
    class KeyFinder
    {
    public:
        explicit KeyFinder (double halfLifeSeconds = 8.0);

        void noteOn (int pitchClass, double weight = 1.0);
        void addHeldTime (int pitchClass, double seconds);
        void addTonicEvidence (int pitchClass, double weight = 1.0);

        /** Lets time pass: all weights fade. */
        void advance (double seconds);

        void reset();

        /** At least a few different notes have been played recently. */
        bool hasEnoughData() const;

        /** The best `count` matches, best first. Empty when hasEnoughData() is false. */
        std::vector<ScaleMatch> topMatches (int count) const;

        /** The score for one particular scale (0..1). */
        double score (int root, ScaleType) const;

        double weight (int pitchClass) const noexcept    { return weights[(size_t) wrapPitchClass (pitchClass)]; }
        double halfLife() const noexcept                 { return halfLifeSeconds; }

        /** How fast old notes fade (the "detection memory"). Ignored if not positive. */
        void setHalfLife (double seconds) noexcept       { if (seconds > 0.0) halfLifeSeconds = seconds; }

    private:
        double halfLifeSeconds;
        std::array<double, 12> weights {};
        std::array<double, 12> tonic {};
    };
}
