#include <catch2/catch_test_macros.hpp>
#include "scalesight/Harmony.h"

using namespace scalesight;

namespace { constexpr int C = 0, D = 2, E = 4, F = 5, G = 7, A = 9, B = 11, Bb = 10; }

TEST_CASE ("diatonic chords of C major")
{
    const auto chords = diatonicChords (C, ScaleType::major);
    REQUIRE (chords.size() == 7);
    const char* names[] { "C", "Dm", "Em", "F", "G", "Am", "Bdim" };
    const char* romans[] { "I", "ii", "iii", "IV", "V", "vi", "vii\xc2\xb0" };
    for (int i = 0; i < 7; ++i)
    {
        CHECK (chords[(size_t) i].chord.name() == names[i]);
        CHECK (chords[(size_t) i].roman == romans[i]);
    }
    CHECK (chords[1].notes == std::vector<int> { D, F, A });
}

TEST_CASE ("diatonic chords of A natural minor and harmonic minor")
{
    auto chords = diatonicChords (A, ScaleType::naturalMinor);
    REQUIRE (chords.size() == 7);
    CHECK (chords[0].chord.name() == "Am");
    CHECK (chords[0].roman == "i");
    CHECK (chords[2].chord.name() == "C");
    CHECK (chords[2].roman == "III");

    chords = diatonicChords (A, ScaleType::harmonicMinor);
    REQUIRE (chords.size() == 7);
    CHECK (chords[4].chord.name() == "E");     // major V in harmonic minor
    CHECK (chords[2].roman == "III+");          // C augmented
}

TEST_CASE ("pentatonic scales have no diatonic triads")
{
    CHECK (diatonicChords (C, ScaleType::majorPentatonic).empty());
    CHECK (diatonicChords (A, ScaleType::blues).empty());
}

TEST_CASE ("likely next chords")
{
    CHECK (likelyNextDegrees (4) == std::vector<int> { 0, 5 });   // V -> I, vi
    CHECK (likelyNextDegrees (7).empty());
}

TEST_CASE ("scale degrees")
{
    CHECK (scaleDegree (C, C, ScaleType::major) == 1);
    CHECK (scaleDegree (B, C, ScaleType::major) == 7);
    CHECK (scaleDegree (Bb, C, ScaleType::major) == 0);
    CHECK (scaleDegree (C, A, ScaleType::naturalMinor) == 3);
}

TEST_CASE ("snap to scale")
{
    const auto cMajor = scaleNotes (C, ScaleType::major);
    CHECK (snapToScale (60, cMajor) == 60);    // C stays
    CHECK (snapToScale (61, cMajor) == 60);    // C# -> C (tie goes down)
    CHECK (snapToScale (66, cMajor) == 65);    // F# -> F
    CHECK (snapToScale (70, cMajor) == 69);    // Bb -> A
    CHECK (snapToScale (61, PitchClassSet()) == 61);

    const auto cPent = scaleNotes (C, ScaleType::majorPentatonic);   // C D E G A
    CHECK (snapToScale (65, cPent) == 64);     // F -> E (1 down) rather than G (2 up)
    CHECK (snapToScale (71, cPent) == 72);     // B -> C (1 up) rather than A (2 down)
}
