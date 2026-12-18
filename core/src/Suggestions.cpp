#include "scalesight/Suggestions.h"
#include <cstring>
#include <initializer_list>
#include <vector>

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
            if (m3 && b5 && ! P5)            return b7 ? Quality::halfDiminished : Quality::diminished;   // dim, dim7, m7b5
            if (m3)                          return Quality::minor;
            if (tones.contains (5) || tones.contains (2))
                                             return Quality::suspended;
            return Quality::power;
        }

        // Tensions above the root that usually work over each kind of chord, most useful first.
        std::vector<int> tensionsFor (Quality q)
        {
            switch (q)
            {
                case Quality::major:          return { 2, 9, 6, 11 };          // 9, 13, #11 (Lydian), maj7
                case Quality::minor:          return { 2, 5, 10, 9, 11 };      // 9, 11, b7, 13 (Dorian), maj7 (melodic minor)
                case Quality::dominant:       return { 1, 3, 8, 6, 2, 9 };     // b9, #9, b13, #11, 9, 13
                case Quality::halfDiminished: return { 2, 5, 8 };              // 9, 11, b13
                case Quality::diminished:     return { 2, 5, 8, 11 };          // whole-half diminished
                case Quality::augmented:      return { 2, 6, 10 };             // whole tone
                case Quality::suspended:      return { 2, 9, 5, 10 };          // 9, 13, 11, b7
                case Quality::power:          return { 2, 5, 10 };             // 9, 11, b7
            }
            return {};
        }

        PitchClassSet asSet (const std::vector<int>& intervals)
        {
            PitchClassSet s;
            for (int i : intervals)
                s.add (i);
            return s;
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
        return setUnion (tones, asSet (tensionsFor (qualityOf (tones)))).transposed (chord.root);
    }

    PitchClassSet secondaryDominantNotes (int targetRoot)
    {
        return set ({ 0, 4, 7, 10 }).transposed (targetRoot + 7);
    }

    Suggestions suggestFor (const Chord& chord, PitchClassSet scale, int maxColourNotes)
    {
        Suggestions s;
        const auto& type = chordType (chord.type);
        const auto chordTones = type.tones.transposed (chord.root);

        // Candidates in order of preference: the chord's own notes first (they always fit the
        // chord), then its tensions, most useful first.
        std::vector<int> order;
        for (int i = 0; i < 12; ++i)
            if (type.tones.contains (i))
                order.push_back (wrapPitchClass (chord.root + i));
        for (int i : tensionsFor (qualityOf (type.tones)))
            order.push_back (wrapPitchClass (chord.root + i));

        const auto excluded = scale.isEmpty() ? chordTones : scale;
        int count = 0;
        for (int pc : order)
        {
            if (excluded.contains (pc) || s.colour.contains (pc))
                continue;
            if (maxColourNotes > 0 && count >= maxColourNotes)
                break;
            s.colour.add (pc);
            ++count;
        }

        if (scale.isEmpty())
            return s;

        // Secondary dominants lead into major and minor chords (not diminished ones).
        const auto q = qualityOf (type.tones);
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
