#include <catch2/catch_test_macros.hpp>
#include "scalesight/Suggestions.h"
#include "scalesight/ScaleLibrary.h"

using namespace scalesight;

namespace
{
    constexpr int C = 0, Db = 1, D = 2, Eb = 3, E = 4, F = 5, Gb = 6, G = 7, Ab = 8, A = 9, Bb = 10, B = 11;

    PitchClassSet pcs (std::initializer_list<int> list)
    {
        PitchClassSet s;
        for (int pc : list)
            s.add (pc);
        return s;
    }

    Chord chordOf (std::vector<int> midiNotes)
    {
        const auto c = detectChord (midiNotes);
        REQUIRE (c.has_value());
        return *c;
    }

    const auto cMajor = scaleNotes (C, ScaleType::major);
}

TEST_CASE ("secondary dominant notes")
{
    CHECK (secondaryDominantNotes (A) == pcs ({ E, Ab, B, D }));   // E7 -> Am
    CHECK (secondaryDominantNotes (C) == pcs ({ G, B, D, F }));    // G7 -> C
}

TEST_CASE ("colour notes over a chord in C major")
{
    // C major chord: only F# (#11, Lydian) is outside the scale.
    auto s = suggestFor (chordOf ({ 60, 64, 67 }), cMajor);
    CHECK (s.colour == pcs ({ Gb }));
    CHECK (s.approach.isEmpty());                 // G7 is all in the scale
    CHECK_FALSE (s.approachChord.has_value());

    // A minor: F# (Dorian 6th) and G# (melodic minor 7th); E7 leads in with G#.
    s = suggestFor (chordOf ({ 57, 60, 64 }), cMajor);
    CHECK (s.colour == pcs ({ Gb, Ab }));
    CHECK (s.approach == pcs ({ Ab }));
    REQUIRE (s.approachChord.has_value());
    CHECK (s.approachChord->name() == "E7");

    // D minor: A7 brings C#.
    s = suggestFor (chordOf ({ 62, 65, 69 }), cMajor);
    CHECK (s.approach == pcs ({ Db }));
    CHECK (s.approachChord->name() == "A7");

    // E minor: B7 brings D# and F#.
    s = suggestFor (chordOf ({ 64, 67, 71 }), cMajor);
    CHECK (s.approach == pcs ({ Eb, Gb }));

    // F major: C7 brings Bb.
    s = suggestFor (chordOf ({ 65, 69, 72 }), cMajor);
    CHECK (s.approach == pcs ({ Bb }));
    CHECK (s.colour == pcs ({}));   // F's #11 is B, already in the scale

    // G7: the altered tensions b9, #9, #11, b13; D7 brings F#.
    s = suggestFor (chordOf ({ 55, 59, 62, 65 }), cMajor);
    CHECK (s.colour == pcs ({ Ab, Bb, Db, Eb }));
    CHECK (s.approach == pcs ({ Gb }));

    // B diminished: no secondary dominant.
    s = suggestFor (chordOf ({ 59, 62, 65 }), cMajor);
    CHECK (s.approach.isEmpty());
}

TEST_CASE ("out-of-scale chord")
{
    // D major in C major: its F# is a chord tone outside the scale, so it's a colour note.
    auto s = suggestFor (chordOf ({ 62, 66, 69 }), cMajor);
    CHECK (s.colour.contains (Gb));
    CHECK_FALSE (s.colour.contains (D));
}

TEST_CASE ("no scale shown: the chord's tensions")
{
    const auto s = suggestFor (chordOf ({ 60, 64, 67 }), PitchClassSet());
    CHECK (s.colour == pcs ({ D, Gb, A, B }));
    CHECK (s.approach.isEmpty());
    CHECK_FALSE (s.approachChord.has_value());

    CHECK (chordColourNotes (chordOf ({ 60, 64, 67 })) == pcs ({ C, D, E, Gb, G, A, B }));
}

TEST_CASE ("never suggests a note that's in the scale")
{
    for (int root = 0; root < 12; ++root)
        for (int t = 0; t < numScaleTypes; ++t)
        {
            const auto scale = scaleNotes (root, (ScaleType) t);
            for (int chordRoot = 0; chordRoot < 12; ++chordRoot)
                for (int type = 0; type < numChordTypes(); ++type)
                {
                    const auto s = suggestFor (Chord { chordRoot, chordRoot, type }, scale);
                    CHECK ((s.colour.mask() & scale.mask()) == 0);
                    CHECK ((s.approach.mask() & scale.mask()) == 0);
                    CHECK (s.approachChord.has_value() == ! s.approach.isEmpty());
                }
        }
}

TEST_CASE ("limited to the strongest few")
{
    // G7 in C major: b9, #9, b13 come first; #11 is dropped.
    auto s = suggestFor (chordOf ({ 55, 59, 62, 65 }), cMajor, 3);
    CHECK (s.colour == pcs ({ Ab, Bb, Eb }));

    // Bm7/A over Bb natural minor (the 1.1 screenshot): at most 3 instead of most of the keyboard.
    const auto bbMinor = scaleNotes (Bb, ScaleType::naturalMinor);
    s = suggestFor (chordOf ({ 57, 59, 62, 66 }), bbMinor, 3);
    CHECK (s.colour.size() == 3);
    CHECK (suggestFor (chordOf ({ 57, 59, 62, 66 }), bbMinor).colour.size() > 3);

    // Chord tones outside the scale come first: D major in C major -> F# first.
    s = suggestFor (chordOf ({ 62, 66, 69 }), cMajor, 1);
    CHECK (s.colour == pcs ({ Gb }));
}
