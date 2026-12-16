#include "scalesight/ScaleLibrary.h"
#include <array>
#include <initializer_list>

namespace scalesight
{
    namespace
    {
        constexpr PitchClassSet set (std::initializer_list<int> intervals)
        {
            PitchClassSet s;
            for (int i : intervals)
                s.add (i);
            return s;
        }

        const std::array<ScaleInfo, numScaleTypes>& table()
        {
            static const std::array<ScaleInfo, numScaleTypes> t {{
                { "Major",             set ({ 0, 2, 4, 5, 7, 9, 11 }), 0,  true,  0, 0.03 },
                { "Natural Minor",     set ({ 0, 2, 3, 5, 7, 8, 10 }), 9,  false, 1, 0.03 },
                { "Harmonic Minor",    set ({ 0, 2, 3, 5, 7, 8, 11 }), 9,  false, 4, 0.0 },
                { "Melodic Minor",     set ({ 0, 2, 3, 5, 7, 9, 11 }), 9,  false, 5, -0.01 },
                { "Dorian",            set ({ 0, 2, 3, 5, 7, 9, 10 }), 2,  false, 6, 0.0 },
                { "Phrygian",          set ({ 0, 1, 3, 5, 7, 8, 10 }), 4,  false, 8, -0.01 },
                { "Lydian",            set ({ 0, 2, 4, 6, 7, 9, 11 }), 5,  true,  9, -0.01 },
                { "Mixolydian",        set ({ 0, 2, 4, 5, 7, 9, 10 }), 7,  true,  7, 0.0 },
                { "Locrian",           set ({ 0, 1, 3, 5, 6, 8, 10 }), 11, false, 11, -0.03 },
                { "Major Pentatonic",  set ({ 0, 2, 4, 7, 9 }),        0,  true,  2, 0.01 },
                { "Minor Pentatonic",  set ({ 0, 3, 5, 7, 10 }),       9,  false, 3, 0.01 },
                { "Blues",             set ({ 0, 3, 5, 6, 7, 10 }),    9,  false, 10, 0.0 },
            }};
            return t;
        }
    }

    const ScaleInfo& scaleInfo (ScaleType type) noexcept
    {
        return table()[(size_t) type];
    }

    PitchClassSet scaleNotes (int root, ScaleType type) noexcept
    {
        return scaleInfo (type).intervals.transposed (root);
    }

    Spelling spellingFor (int root, ScaleType type) noexcept
    {
        // Major keys with flats in the signature: F Bb Eb Ab Db (Gb/F# is written as F#).
        const int majorKey = wrapPitchClass (root - scaleInfo (type).relativeMajorOffset);
        switch (majorKey)
        {
            case 1: case 3: case 5: case 8: case 10: return Spelling::flats;
            default:                                 return Spelling::sharps;
        }
    }

    Spelling spellingForRoot (int root) noexcept
    {
        switch (wrapPitchClass (root))
        {
            case 1: case 3: case 8: case 10: return Spelling::flats;
            default:                         return Spelling::sharps;
        }
    }

    std::string scaleName (int root, ScaleType type)
    {
        return std::string (pitchClassName (root, spellingFor (root, type))) + " " + scaleInfo (type).name;
    }
}
