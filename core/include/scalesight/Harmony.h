#pragma once
#include <string>
#include <vector>
#include "scalesight/ChordDetector.h"
#include "scalesight/ScaleLibrary.h"

namespace scalesight
{
    /** One chord built on a degree of a scale, e.g. "Dm" / "ii" in C Major. */
    struct DiatonicChord
    {
        int degree = 0;          // 0..6
        Chord chord;
        std::string roman;       // "I", "ii", "vii°" (UTF-8)
        std::vector<int> notes;  // pitch classes, root first
    };

    /** The triads on each degree of a 7-note scale (stacked thirds within the scale).
        Empty for scales that don't have 7 notes (pentatonics, blues). */
    std::vector<DiatonicChord> diatonicChords (int root, ScaleType);

    /** Degrees (0..6) that usually follow a chord on `degree` (common progressions:
        I -> IV V vi, ii -> V vii, V -> I vi, vi -> IV ii V ...). */
    std::vector<int> likelyNextDegrees (int degree);

    /** The scale degree of a pitch class, 1-based (1 = root). 0 when it's not in the scale. */
    int scaleDegree (int pitchClass, int root, ScaleType);

    /** Moves a MIDI note into the scale: unchanged when its pitch class is in `scale`, otherwise
        to the nearest scale note (a tie goes down). Unchanged when `scale` is empty. */
    int snapToScale (int midiNote, PitchClassSet scale);
}
