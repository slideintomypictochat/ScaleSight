#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "scalesight/KeyFinder.h"

using namespace scalesight;

namespace
{
    constexpr int C = 0, Db = 1, D = 2, Eb = 3, E = 4, F = 5, Gb = 6, G = 7, Ab = 8, A = 9, Bb = 10, B = 11;

    void play (KeyFinder& k, std::initializer_list<int> pcs, int times = 1)
    {
        for (int i = 0; i < times; ++i)
            for (int pc : pcs)
            {
                k.noteOn (pc);
                k.addHeldTime (pc, 0.25);
                k.advance (0.25);
            }
    }

    bool isTop (const KeyFinder& k, int root, ScaleType type)
    {
        const auto top = k.topMatches (1);
        return ! top.empty() && top[0].root == root && top[0].type == type;
    }
}

TEST_CASE ("scale table")
{
    CHECK (scaleNotes (C, ScaleType::major) == scaleNotes (A, ScaleType::naturalMinor));
    CHECK (scaleNotes (C, ScaleType::major) == scaleNotes (D, ScaleType::dorian));
    CHECK (scaleNotes (C, ScaleType::major) == scaleNotes (G, ScaleType::mixolydian));
    CHECK (scaleNotes (A, ScaleType::harmonicMinor).contains (Ab));    // G#
    CHECK (scaleNotes (A, ScaleType::minorPentatonic).size() == 5);
    CHECK (scaleNotes (A, ScaleType::blues).contains (Eb));            // the blue note
    CHECK (scaleName (A, ScaleType::naturalMinor) == "A Natural Minor");
    CHECK (scaleName (Bb, ScaleType::major) == "Bb Major");
    CHECK (scaleName (Db, ScaleType::naturalMinor) == "C# Natural Minor");
    CHECK (spellingFor (G, ScaleType::naturalMinor) == Spelling::flats);      // G minor: 2 flats
    CHECK (spellingFor (E, ScaleType::major) == Spelling::sharps);
    CHECK (spellingFor (D, ScaleType::dorian) == Spelling::sharps);           // same notes as C major
    CHECK (spellingFor (F, ScaleType::mixolydian) == Spelling::flats);        // Bb major's notes
}

TEST_CASE ("not enough data gives no matches")
{
    KeyFinder k;
    CHECK_FALSE (k.hasEnoughData());
    CHECK (k.topMatches (5).empty());

    k.noteOn (C);
    k.noteOn (E);
    CHECK_FALSE (k.hasEnoughData());   // only two different notes
}

TEST_CASE ("a C major scale with C as the home note is C Major")
{
    KeyFinder k;
    play (k, { C, D, E, F, G, A, B, C }, 2);
    k.addTonicEvidence (C, 2.0);

    REQUIRE (k.hasEnoughData());
    CHECK (isTop (k, C, ScaleType::major));
    CHECK (k.topMatches (1)[0].percent >= 90);
    CHECK (k.topMatches (5).size() == 5);
}

TEST_CASE ("the same notes centred on A are A Natural Minor")
{
    KeyFinder k;
    play (k, { A, B, C, D, E, F, G, A }, 2);
    k.addTonicEvidence (A, 2.0);
    k.addTonicEvidence (E, 0.5);
    CHECK (isTop (k, A, ScaleType::naturalMinor));

    const auto top = k.topMatches (5);
    CHECK (top[0].score > k.score (C, ScaleType::major));
}

TEST_CASE ("only pentatonic notes favours the pentatonic")
{
    KeyFinder k;
    play (k, { C, D, E, G, A }, 3);
    k.addTonicEvidence (C, 2.0);
    CHECK (isTop (k, C, ScaleType::majorPentatonic));
    CHECK (k.score (C, ScaleType::majorPentatonic) > k.score (C, ScaleType::major));
}

TEST_CASE ("G# over A minor points to A Harmonic Minor")
{
    KeyFinder k;
    play (k, { A, B, C, D, E, F, Ab, A, E, Ab, A }, 2);
    k.addTonicEvidence (A, 2.0);
    CHECK (isTop (k, A, ScaleType::harmonicMinor));
}

TEST_CASE ("the blue note points to Blues")
{
    KeyFinder k;
    play (k, { A, C, D, Eb, E, G, A, Eb, D, C, A }, 2);
    k.addTonicEvidence (A, 2.0);
    CHECK (isTop (k, A, ScaleType::blues));
}

TEST_CASE ("wrong notes lower the match percentage")
{
    KeyFinder clean, messy;
    play (clean, { C, D, E, F, G, A, B }, 2);
    play (messy, { C, D, E, F, G, A, B, Gb, Db }, 2);
    CHECK (messy.score (C, ScaleType::major) < clean.score (C, ScaleType::major));
}

TEST_CASE ("old notes fade: the newest key takes over")
{
    KeyFinder k (8.0);
    play (k, { C, D, E, F, G, A, B, C }, 4);
    k.addTonicEvidence (C, 3.0);
    REQUIRE (isTop (k, C, ScaleType::major));

    k.advance (30.0);   // nearly 4 half-lives: about 7% left
    play (k, { E, Gb, Ab, A, B, Db, Eb, E }, 2);
    k.addTonicEvidence (E, 2.0);
    CHECK (isTop (k, E, ScaleType::major));
}

TEST_CASE ("weights halve every half-life")
{
    KeyFinder k (10.0);
    k.noteOn (C, 4.0);
    k.advance (10.0);
    CHECK_THAT (k.weight (C), Catch::Matchers::WithinRel (2.0, 1e-9));
    k.advance (20.0);
    CHECK_THAT (k.weight (C), Catch::Matchers::WithinRel (0.5, 1e-9));
}

TEST_CASE ("reset clears everything")
{
    KeyFinder k;
    play (k, { C, D, E, F, G, A, B }, 2);
    REQUIRE (k.hasEnoughData());

    k.reset();
    CHECK_FALSE (k.hasEnoughData());
    CHECK (k.topMatches (5).empty());
    CHECK (k.weight (C) == 0.0);
}

TEST_CASE ("a I-IV-V progression reads as the major key, not a mode")
{
    KeyFinder k;
    for (int rep = 0; rep < 3; ++rep)
        for (int root : { C, F, G, C })
        {
            play (k, { root, root + 4, root + 7 });
            k.addTonicEvidence (root, 1.0);
        }
    k.addTonicEvidence (C, 1.0);   // ending on C
    CHECK (isTop (k, C, ScaleType::major));
    CHECK (k.score (C, ScaleType::major) > k.score (G, ScaleType::mixolydian));
    CHECK (k.score (C, ScaleType::major) > k.score (F, ScaleType::lydian));
}
