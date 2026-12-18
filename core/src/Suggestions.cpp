#include "scalesight/Suggestions.h"
#include <cstring>
#include <initializer_list>

namespace scalesight
{
    namespace
    {
        PitchClassSet set (std::initializer_list<int> intervals)
        {
            PitchClassSet s;
            for (int i : intervals)
                s.add (i);
            return s;
        }

        PitchClassSet setUnion (PitchClassSet a, PitchClassSet b)       { return PitchClassSet ((std::uint16_t) (a.mask() | b.mask())); }
        PitchClassSet setMinus (PitchClassSet a, PitchClassSet b)       { return PitchClassSet ((std::uint16_t) (a.mask() & ~b.mask())); }

        enum class Quality { major, minor, dominant, halfDiminished, diminished, augmented, suspended, power };

        Quality qualityOf (PitchClassSet tones)   // tones relative to the root
        {
            const bool m3 = tones.contains (3), M3 = tones.contains (4);
            const bool b5 = tones.contains (6), s5 = tones.contains (8), P5 = tones.contains (7);
            const bool b7 = tones.contains (10);

            if (M3 && b7)                    return s5 && ! P5 ? Quality::augmented : Quality::dominant;   // 7, 9, 13, 7b9, 7#9, 7b5, 7#11 ...
            if (M3 && s5 && ! P5)            return Quality::augmented;
            if (M3)                          return Quality::major;
            if (m3 && b5 && ! P5)            return b7 ? Quality::halfDiminished : Quality::diminished;   // dim, dim7 (bb7), m7b5
            if (m3)                          return Quality::minor;
            if (tones.contains (5) || tones.contains (2))
                                             return Quality::suspended;
            return Quality::power;
        }

        // Tensions above the root that usually work over each kind of chord.
        PitchClassSet tensionsFor (Quality q)
        {
            switch (q)
            {
                case Quality::major:          return set ({ 2, 6, 9, 11 });         // 9, #11 (Lydian), 13, maj7
                case Quality::minor:          return set ({ 2, 5, 9, 10, 11 });     // 9, 11, 13 (Dorian), b7, maj7 (melodic minor)
                case Quality::dominant:       return set ({ 1, 2, 3, 6, 8, 9 });    // b9, 9, #9, #11, b13, 13
                case Quality::halfDiminished: return set ({ 2, 5, 8 });             // 9, 11, b13
                case Quality::diminished:     return set ({ 2, 5, 8, 11 });         // whole-half diminished
                case Quality::augmented:      return set ({ 2, 6, 10 });            // whole tone
                case Quality::suspended:      return set ({ 2, 5, 9, 10 });         // 9, 11, 13, b7
                case Quality::power:          return set ({ 2, 5, 10 });            // 9, 11, b7
            }
            return {};
        }

        std::optional<int> dominantSeventhType()
        {
            for (int i = 0; i < numChordTypes(); ++i)
                if (std::strcmp (chordType (i).suffix, "7") == 0)
                    return i;
            return std::nullopt;
        }
    }

    PitchClassSet chordColourNotes (const Chord& chord)
    {
        const auto tones = chordType (chord.type).tones;
        return setUnion (tones, tensionsFor (qualityOf (tones))).transposed (chord.root);
    }

    PitchClassSet secondaryDominantNotes (int targetRoot)
    {
        return set ({ 0, 4, 7, 10 }).transposed (targetRoot + 7);
    }

    Suggestions suggestFor (const Chord& chord, PitchClassSet scale)
    {
        Suggestions s;
        const auto chordTones = chordType (chord.type).tones.transposed (chord.root);
        const auto colour = chordColourNotes (chord);

        if (scale.isEmpty())
        {
            s.colour = setMinus (colour, chordTones);
            return s;
        }

        s.colour = setMinus (colour, scale);

        // Secondary dominants lead into major and minor chords (not diminished ones).
        const auto q = qualityOf (chordType (chord.type).tones);
        const bool canBeTarget = q == Quality::major || q == Quality::minor || q == Quality::suspended
                              || q == Quality::power || q == Quality::dominant;

        if (canBeTarget && scale.contains (chord.root))
        {
            s.approach = setMinus (secondaryDominantNotes (chord.root), scale);

            if (! s.approach.isEmpty())
                if (const auto seventh = dominantSeventhType())
                {
                    const int r = wrapPitchClass (chord.root + 7);
                    s.approachChord = Chord { r, r, *seventh };
                }
        }

        return s;
    }
}
