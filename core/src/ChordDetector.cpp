#include "scalesight/ChordDetector.h"
#include <algorithm>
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

        // Ordered roughly by how common the chord is; `rank` is the position in this list.
        // Where two readings of the same notes tie (C6 = Am7/C), the lower rank wins unless
        // the other reading has its root in the bass.
        const std::vector<ChordType>& types()
        {
            static const std::vector<ChordType> list = []
            {
                struct Def { const char* suffix; std::initializer_list<int> tones; std::initializer_list<int> optional; };
                const Def defs[] {
                    { "",        { 0, 4, 7 },             {} },
                    { "m",       { 0, 3, 7 },             {} },
                    { "7",       { 0, 4, 7, 10 },         { 7 } },
                    { "maj7",    { 0, 4, 7, 11 },         { 7 } },
                    { "m7",      { 0, 3, 7, 10 },         { 7 } },
                    { "sus4",    { 0, 5, 7 },             {} },
                    { "sus2",    { 0, 2, 7 },             {} },
                    { "dim",     { 0, 3, 6 },             {} },
                    { "aug",     { 0, 4, 8 },             {} },
                    { "6",       { 0, 4, 7, 9 },          {} },
                    { "m6",      { 0, 3, 7, 9 },          {} },
                    { "m7b5",    { 0, 3, 6, 10 },         {} },
                    { "dim7",    { 0, 3, 6, 9 },          {} },
                    { "add9",    { 0, 2, 4, 7 },          {} },
                    { "madd9",   { 0, 2, 3, 7 },          {} },
                    { "7sus4",   { 0, 5, 7, 10 },         { 7 } },
                    { "9",       { 0, 2, 4, 7, 10 },      { 7 } },
                    { "maj9",    { 0, 2, 4, 7, 11 },      { 7 } },
                    { "m9",      { 0, 2, 3, 7, 10 },      { 7 } },
                    { "6/9",     { 0, 2, 4, 7, 9 },       { 7 } },
                    { "mMaj7",   { 0, 3, 7, 11 },         { 7 } },
                    { "7#5",     { 0, 4, 8, 10 },         {} },
                    { "maj7#5",  { 0, 4, 8, 11 },         {} },
                    { "7b5",     { 0, 4, 6, 10 },         {} },
                    { "7b9",     { 0, 1, 4, 7, 10 },      { 7 } },
                    { "7#9",     { 0, 3, 4, 7, 10 },      { 7 } },
                    { "9sus4",   { 0, 2, 5, 7, 10 },      { 7 } },
                    { "m11",     { 0, 2, 3, 5, 7, 10 },   { 7, 2 } },
                    { "13",      { 0, 2, 4, 7, 9, 10 },   { 7, 2 } },
                    { "maj13",   { 0, 2, 4, 7, 9, 11 },   { 7, 2 } },
                    { "7#11",    { 0, 4, 6, 7, 10 },      {} },
                    { "maj7#11", { 0, 4, 6, 7, 11 },      {} },
                    { "5",       { 0, 7 },                {} },
                    // added in 1.3 (after "5" so the older chord numbers stay the same)
                    { "13sus4",  { 0, 2, 5, 7, 9, 10 },   { 7, 2 } },
                    { "maj7sus2", { 0, 2, 7, 11 },        { 7 } },
                    { "7sus2",   { 0, 2, 7, 10 },         { 7 } },
                    { "maj9#11", { 0, 2, 4, 6, 7, 11 },   { 7, 2, 4 } },
                };

                std::vector<ChordType> out;
                int rank = 0;
                for (const auto& d : defs)
                    out.push_back ({ d.suffix, set (d.tones), set (d.optional), rank++ });
                return out;
            }();
            return list;
        }

        int countBits (PitchClassSet s) { return s.size(); }

        struct Candidate { Chord chord; int score; };

        std::optional<Candidate> bestReading (PitchClassSet pcs, int bass)
        {
            std::optional<Candidate> best;

            for (int root = 0; root < 12; ++root)
            {
                if (! pcs.contains (root))
                    continue;   // the root must be played

                const auto rel = pcs.transposed (-root);

                for (int t = 0; t < (int) types().size(); ++t)
                {
                    const auto& type = types()[(size_t) t];

                    // every played note must be a chord tone...
                    if ((rel.mask() & ~type.tones.mask()) != 0)
                        continue;

                    // ...and every required tone must be played
                    const auto required = PitchClassSet ((std::uint16_t) (type.tones.mask() & ~type.optional.mask()));
                    if ((required.mask() & ~rel.mask()) != 0)
                        continue;

                    const int omitted = countBits (type.tones) - countBits (rel);
                    const int score = (root == bass ? 50 : 0) - type.rank - 6 * omitted;

                    if (! best || score > best->score)
                        best = Candidate { Chord { root, bass, t }, score };
                }
            }

            return best;
        }
    }

    int numChordTypes() noexcept                   { return (int) types().size(); }
    const ChordType& chordType (int index) noexcept { return types()[(size_t) index]; }

    std::string Chord::name (Spelling spelling) const
    {
        std::string s = pitchClassName (root, spelling);
        s += chordType (type).suffix;

        if (bass != root)
        {
            s += "/";
            s += pitchClassName (bass, spelling);
        }
        return s;
    }

    std::optional<Chord> detectChord (PitchClassSet pcs, int bass)
    {
        bass = wrapPitchClass (bass);

        if (pcs.size() < 2 || ! pcs.contains (bass))
            return std::nullopt;

        if (auto c = bestReading (pcs, bass))
            return c->chord;

        return std::nullopt;
    }

    std::optional<Chord> detectChord (const std::vector<int>& midiNotes)
    {
        if (midiNotes.empty())
            return std::nullopt;

        PitchClassSet pcs;
        for (int n : midiNotes)
            pcs.add (n);

        const int lowest = *std::min_element (midiNotes.begin(), midiNotes.end());
        const int bass = wrapPitchClass (lowest);

        if (auto c = detectChord (pcs, bass))
            return c;

        // A chord over a "foreign" bass note, e.g. D in the bass under a C triad -> "C/D".
        // Only when the bass pitch class doesn't appear anywhere above the bass.
        PitchClassSet upper;
        int upperLowest = 128;
        for (int n : midiNotes)
        {
            if (wrapPitchClass (n) == bass)
                continue;
            upper.add (n);
            upperLowest = std::min (upperLowest, n);
        }

        if (upper.size() >= 3)
        {
            if (auto c = detectChord (upper, wrapPitchClass (upperLowest)))
            {
                if (chordType (c->type).tones.size() >= 3)   // not a bare power chord
                {
                    c->bass = bass;
                    return c;
                }
            }
        }

        return std::nullopt;
    }
}
