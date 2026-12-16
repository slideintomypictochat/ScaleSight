#include <catch2/catch_test_macros.hpp>
#include "scalesight/ChordDetector.h"

using namespace scalesight;

namespace
{
    // MIDI note numbers, middle C = 60 (FL Studio calls it C5)
    enum : int { C4 = 48, C5 = 60 };
    constexpr int C = 0, Db = 1, D = 2, Eb = 3, E = 4, F = 5, Gb = 6, G = 7, Ab = 8, A = 9, Bb = 10, B = 11;

    std::string chord (std::vector<int> notes, Spelling s = Spelling::sharps)
    {
        const auto c = detectChord (notes);
        return c ? c->name (s) : "-";
    }

    int n (int pc, int octaveBase = C5) { return octaveBase + pc; }
}

TEST_CASE ("triads")
{
    CHECK (chord ({ n (C), n (E), n (G) }) == "C");
    CHECK (chord ({ n (A), n (C) + 12, n (E) + 12 }) == "Am");
    CHECK (chord ({ n (B), n (D) + 12, n (F) + 12 }) == "Bdim");
    CHECK (chord ({ n (C), n (E), n (Ab) }) == "Caug");
    CHECK (chord ({ n (C), n (D), n (G) }) == "Csus2");
    CHECK (chord ({ n (C), n (F), n (G) }) == "Csus4");
    CHECK (chord ({ n (Bb), n (D) + 12, n (F) + 12 }, Spelling::flats) == "Bb");
    CHECK (chord ({ n (Gb), n (Bb), n (Db) + 12 }, Spelling::sharps) == "F#");
}

TEST_CASE ("note order, doubling and spread voicings don't matter")
{
    CHECK (chord ({ n (G), n (C), n (E), n (C) + 12, n (C, C4) }) == "C");
    CHECK (chord ({ n (C, C4), n (G, C4), n (E) + 12 }) == "C");
}

TEST_CASE ("inversions get a slash bass")
{
    CHECK (chord ({ n (E), n (G), n (C) + 12 }) == "C/E");
    CHECK (chord ({ n (G), n (C) + 12, n (E) + 12 }) == "C/G");
    CHECK (chord ({ n (C), n (F), n (A) }) == "F/C");
    CHECK (chord ({ n (B, C4), n (G), n (D) + 12, n (F) + 12 }) == "G7/B");
    CHECK (chord ({ n (F, C4), n (A), n (D) + 12 }) == "Dm/F");
}

TEST_CASE ("sevenths and sixths")
{
    CHECK (chord ({ n (G), n (B), n (D) + 12, n (F) + 12 }) == "G7");
    CHECK (chord ({ n (C), n (E), n (G), n (B) }) == "Cmaj7");
    CHECK (chord ({ n (D), n (F), n (A), n (C) + 12 }) == "Dm7");
    CHECK (chord ({ n (B), n (D) + 12, n (F) + 12, n (A) + 12 }) == "Bm7b5");
    CHECK (chord ({ n (C), n (Eb), n (Gb), n (A) }, Spelling::flats) == "Cdim7");
    CHECK (chord ({ n (C), n (E), n (G), n (A) }) == "C6");
    CHECK (chord ({ n (C), n (Eb), n (G), n (A) }, Spelling::flats) == "Cm6");
    CHECK (chord ({ n (C), n (Eb), n (G), n (B) }, Spelling::flats) == "CmMaj7");
    CHECK (chord ({ n (G), n (C) + 12, n (D) + 12, n (F) + 12 }) == "G7sus4");
}

TEST_CASE ("ambiguous note sets are decided by the bass")
{
    // C E G A: C6 with C in the bass, Am7 with A in the bass
    CHECK (chord ({ n (C), n (E), n (G), n (A) }) == "C6");
    CHECK (chord ({ n (A, C4), n (C), n (E), n (G) }) == "Am7");
    // E G Bb D: Em7b5 over E, Gm6 over G
    CHECK (chord ({ n (E), n (G), n (Bb), n (D) + 12 }, Spelling::flats) == "Em7b5");
    CHECK (chord ({ n (G), n (Bb), n (D) + 12, n (E) + 12 }, Spelling::flats) == "Gm6");
}

TEST_CASE ("the 5th can be left out of sevenths and extended chords")
{
    CHECK (chord ({ n (C), n (E), n (Bb) }, Spelling::flats) == "C7");
    CHECK (chord ({ n (C), n (E), n (B) }) == "Cmaj7");
    CHECK (chord ({ n (A, C4), n (C), n (G) }) == "Am7");
}

TEST_CASE ("add9 and extended chords")
{
    CHECK (chord ({ n (C), n (D), n (E), n (G) }) == "Cadd9");
    CHECK (chord ({ n (C), n (E), n (G), n (D) + 12 }) == "Cadd9");
    CHECK (chord ({ n (C), n (Eb), n (G), n (D) + 12 }, Spelling::flats) == "Cmadd9");
    CHECK (chord ({ n (C), n (E), n (G), n (Bb), n (D) + 12 }, Spelling::flats) == "C9");
    CHECK (chord ({ n (C), n (E), n (G), n (B), n (D) + 12 }) == "Cmaj9");
    CHECK (chord ({ n (D), n (F), n (A), n (C) + 12, n (E) + 12 }) == "Dm9");
    CHECK (chord ({ n (G, C4), n (B, C4), n (F), n (E) + 12 }) == "G13");
    CHECK (chord ({ n (C), n (E), n (G), n (A), n (D) + 12 }) == "C6/9");
}

TEST_CASE ("power chords")
{
    CHECK (chord ({ n (E, C4), n (B, C4) }) == "E5");
    CHECK (chord ({ n (E, C4), n (B, C4), n (E) }) == "E5");
}

TEST_CASE ("a triad over a foreign bass note")
{
    CHECK (chord ({ n (Gb, C4), n (C), n (E), n (G) }) == "C/F#");
    CHECK (chord ({ n (Eb, C4), n (C), n (E), n (G) }, Spelling::flats) == "C/Eb");
    // When the bass makes a real chord with the notes above, that chord wins:
    CHECK (chord ({ n (C, C4), n (D), n (F), n (A) }) == "Dm7/C");      // C is the 7th of Dm7
    CHECK (chord ({ n (C, C4), n (D), n (Gb), n (A) }) == "D7/C");
    CHECK (chord ({ n (D, C4), n (C), n (E), n (G) }) == "D9sus4");     // often written C/D
}

TEST_CASE ("nothing recognisable gives no chord")
{
    CHECK (chord ({}) == "-");
    CHECK (chord ({ n (C) }) == "-");
    CHECK (chord ({ n (C), n (C) + 12 }) == "-");       // octave
    CHECK (chord ({ n (C), n (E) }) == "-");            // a bare 3rd
    CHECK (chord ({ n (C), n (Db), n (D) }) == "-");    // cluster
    CHECK (chord ({ n (C), n (Db), n (D), n (Eb), n (E) }) == "-");
}

TEST_CASE ("chord equality and inversion flag")
{
    const auto a = detectChord ({ n (E), n (G), n (C) + 12 });
    const auto b = detectChord ({ n (E) - 12, n (G), n (C) + 24 });
    REQUIRE (a);
    REQUIRE (b);
    CHECK (*a == *b);
    CHECK (a->isInversion());
    CHECK (a->root == C);
    CHECK (a->bass == E);
}
