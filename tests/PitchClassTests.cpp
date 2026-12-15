#include <catch2/catch_test_macros.hpp>
#include "scalesight/PitchClass.h"

using namespace scalesight;

TEST_CASE ("pitch classes wrap into 0..11")
{
    CHECK (wrapPitchClass (0) == 0);
    CHECK (wrapPitchClass (13) == 1);
    CHECK (wrapPitchClass (-1) == 11);
    CHECK (wrapPitchClass (-13) == 11);
}

TEST_CASE ("pitch class names use sharps or flats")
{
    CHECK (std::string (pitchClassName (1)) == "C#");
    CHECK (std::string (pitchClassName (1, Spelling::flats)) == "Db");
    CHECK (std::string (pitchClassName (10, Spelling::flats)) == "Bb");
    CHECK (std::string (pitchClassName (4, Spelling::flats)) == "E");
    CHECK (std::string (pitchClassName (61)) == "C#");
}

TEST_CASE ("note names follow FL Studio's octave numbering by default")
{
    CHECK (noteName (60) == "C5");
    CHECK (noteName (61, Spelling::flats) == "Db5");
    CHECK (noteName (59) == "B4");
    CHECK (noteName (0) == "C0");
    CHECK (noteName (60, Spelling::sharps, 4) == "C4");
    CHECK (noteName (0, Spelling::sharps, 4) == "C-1");
}

TEST_CASE ("PitchClassSet stores, counts and transposes pitch classes")
{
    PitchClassSet cMajorTriad;
    cMajorTriad.add (0);
    cMajorTriad.add (64);   // E, any octave
    cMajorTriad.add (7);

    CHECK (cMajorTriad.size() == 3);
    CHECK (cMajorTriad.contains (4));
    CHECK_FALSE (cMajorTriad.contains (5));

    const auto dMajorTriad = cMajorTriad.transposed (2);
    CHECK (dMajorTriad.contains (2));
    CHECK (dMajorTriad.contains (6));
    CHECK (dMajorTriad.contains (9));
    CHECK (dMajorTriad.size() == 3);

    CHECK (cMajorTriad.transposed (12) == cMajorTriad);
    CHECK (cMajorTriad.transposed (-2).contains (10));   // C down a tone is Bb

    cMajorTriad.remove (4);
    CHECK (cMajorTriad.size() == 2);
    CHECK_FALSE (cMajorTriad.contains (4));

    CHECK (PitchClassSet().isEmpty());
    CHECK (PitchClassSet (0xffff).size() == 12);
}
