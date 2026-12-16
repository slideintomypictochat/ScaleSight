#pragma once
#include <string>
#include "scalesight/PitchClass.h"

namespace scalesight
{
    enum class ScaleType
    {
        major,
        naturalMinor,
        harmonicMinor,
        melodicMinor,
        dorian,
        phrygian,
        lydian,
        mixolydian,
        locrian,
        majorPentatonic,
        minorPentatonic,
        blues
    };

    constexpr int numScaleTypes = 12;

    struct ScaleInfo
    {
        const char* name;            // "Natural Minor"
        PitchClassSet intervals;     // relative to the root (bit 0 = root)
        int relativeMajorOffset;     // semitones from the root down to its relative major key (for spelling)
        bool soundsMajor;            // major 3rd above the root
        int rank;                    // lower = more common; breaks ties
        double prior;                // small score bonus/penalty: common scales win close calls
    };

    const ScaleInfo& scaleInfo (ScaleType) noexcept;
    inline const ScaleInfo& scaleInfo (int index) noexcept { return scaleInfo ((ScaleType) index); }

    /** The pitch classes of a scale on a root, e.g. (9, naturalMinor) -> A B C D E F G. */
    PitchClassSet scaleNotes (int root, ScaleType) noexcept;

    /** Sharps or flats, following the key signature: Bb Major and G Minor use flats,
        E Major and C# Minor use sharps. */
    Spelling spellingFor (int root, ScaleType) noexcept;

    /** A sensible spelling for a chord or note with no key context: Bb, Eb, Ab, Db; but F#. */
    Spelling spellingForRoot (int root) noexcept;

    /** "A Natural Minor", "Eb Major", "F# Blues". */
    std::string scaleName (int root, ScaleType);
}
