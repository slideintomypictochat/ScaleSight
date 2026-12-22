#include <catch2/catch_test_macros.hpp>
#include "scalesight/Moves.h"
#include <algorithm>

using namespace scalesight;

namespace
{
    Chord chordOf (std::vector<int> notes)
    {
        const auto c = detectChord (notes);
        REQUIRE (c.has_value());
        return *c;
    }

    const Move* find (const MovePlan& p, const std::string& name)
    {
        for (const auto& m : p.moves)
            if (m.chord.name() == name)
                return &m;
        return nullptr;
    }

    bool hasBack (const MovePlan& p, int from, int to)
    {
        return std::find (p.wayBack.begin(), p.wayBack.end(), std::pair<int, int> { from, to }) != p.wayBack.end();
    }

    const auto em9    = [] { return chordOf ({ 52, 55, 59, 62, 66 }); };
    const auto fmaj7  = [] { return chordOf ({ 53, 57, 60, 64 }); };
    const auto dm9    = [] { return chordOf ({ 50, 53, 57, 60, 64 }); };
    const auto d9sus4 = [] { return chordOf ({ 50, 55, 57, 60, 64 }); };
    const auto c9sus4 = [] { return chordOf ({ 48, 53, 55, 58, 62 }); };
}

TEST_CASE ("new 1.3 chord types are recognised")
{
    CHECK (chordOf ({ 53, 55, 60, 64 }).name() == "Fmaj7sus2");
    CHECK (chordOf ({ 52, 57, 59, 62, 66, 73 }).name() == "E13sus4");
    CHECK (chordOf ({ 41, 55, 59, 60, 64 }).name() == "Fmaj9#11");    // no 3rd
    CHECK (chordOf ({ 54, 56, 61, 64 }).name() == "F#7sus2");
}

TEST_CASE ("Hit the Freeway: half-step slide from home and back")
{
    const auto atHome = planMoves (em9(), em9(), 4, ScaleType::dorian);
    REQUIRE_FALSE (atHome.outside);
    const auto* slide = find (atHome, "Fmaj7");
    REQUIRE (slide != nullptr);
    CHECK (slide->kind == Move::Kind::tension);
    CHECK (slide->description == "half step above home, slides back down");
    CHECK (find (atHome, "A") != nullptr);      // in key
    CHECK (find (atHome, "B7") != nullptr);     // lead-in, D# rises to E

    const auto onF = planMoves (fmaj7(), em9(), 4, ScaleType::dorian);
    CHECK (onF.outside);
    CHECK (hasBack (onF, 5, 4));    // F -> E
    CHECK (hasBack (onF, 0, 11));   // C -> B
    REQUIRE_FALSE (onF.moves.empty());
    CHECK (onF.moves.front().chord.name() == "Em9");
    CHECK (onF.moves.front().kind == Move::Kind::home);
    CHECK (onF.moves.front().description == "slide down a half step");
}

TEST_CASE ("My Life: lead-in to home in D minor")
{
    const auto atHome = planMoves (dm9(), dm9(), 2, ScaleType::naturalMinor);
    const auto* lead = find (atHome, "A7");
    REQUIRE (lead != nullptr);
    CHECK (lead->kind == Move::Kind::tension);
    CHECK (lead->description == "lead-in, C# rises to D");

    const auto c7b9 = chordOf ({ 48, 52, 55, 58, 61 });
    const auto onC = planMoves (c7b9, dm9(), 2, ScaleType::naturalMinor);
    CHECK (onC.outside);
    CHECK (hasBack (onC, 1, 2));    // C# -> D
    REQUIRE_FALSE (onC.moves.empty());
    CHECK (onC.moves.front().chord.name() == "Dm9");
    CHECK (onC.moves.front().description == "C# rises to D");
}

TEST_CASE ("Tape You: same shape a step down, and back")
{
    const auto atHome = planMoves (d9sus4(), d9sus4(), 2, ScaleType::mixolydian);
    const auto* down = find (atHome, "C9sus4");
    REQUIRE (down != nullptr);
    CHECK (down->description == "same shape, down a step");

    const auto onC = planMoves (c9sus4(), d9sus4(), 2, ScaleType::mixolydian);
    CHECK (onC.outside);
    CHECK (hasBack (onC, 10, 9));   // Bb -> A
    CHECK (hasBack (onC, 5, 4));    // F -> E
    CHECK (onC.moves.front().chord.name() == "D9sus4");
}

TEST_CASE ("moves never repeat the chord you're on, and stay within 5")
{
    for (int root = 0; root < 12; ++root)
        for (int t = 0; t < numChordTypes(); ++t)
        {
            const Chord c { root, root, t };
            const auto plan = planMoves (c, std::nullopt, 0, ScaleType::major);
            CHECK (plan.moves.size() <= 5);
            for (const auto& m : plan.moves)
                CHECK_FALSE ((m.chord.root == c.root && m.chord.type == c.type));
        }
}

TEST_CASE ("with no home yet, the scale's first chord is home")
{
    const auto g7 = chordOf ({ 55, 59, 62, 65 });
    const auto plan = planMoves (g7, std::nullopt, 0, ScaleType::major);
    const auto* home = find (plan, "C");
    REQUIRE (home != nullptr);
    CHECK (home->kind == Move::Kind::home);
}

TEST_CASE ("chord scales for Follow the chord")
{
    const auto eDorian = scaleNotes (4, ScaleType::dorian);
    auto cs = chordScaleFor (fmaj7(), eDorian);
    CHECK ((cs.root == 5 && cs.type == ScaleType::lydian));

    cs = chordScaleFor (em9(), eDorian);
    CHECK ((cs.root == 4 && cs.type == ScaleType::dorian));

    cs = chordScaleFor (dm9(), scaleNotes (2, ScaleType::naturalMinor));
    CHECK ((cs.root == 2 && cs.type == ScaleType::naturalMinor));

    cs = chordScaleFor (chordOf ({ 48, 52, 55, 58, 61 }), {});   // C7b9
    CHECK ((cs.root == 5 && cs.type == ScaleType::harmonicMinor));

    cs = chordScaleFor (chordOf ({ 48, 52, 55, 59 }), scaleNotes (7, ScaleType::major));   // Cmaj7 in G
    CHECK ((cs.root == 0 && cs.type == ScaleType::lydian));
    cs = chordScaleFor (chordOf ({ 48, 52, 55, 59 }), scaleNotes (0, ScaleType::major));
    CHECK ((cs.root == 0 && cs.type == ScaleType::major));

    cs = chordScaleFor (d9sus4(), {});
    CHECK ((cs.root == 2 && cs.type == ScaleType::mixolydian));

    // every chord's own notes fit its chord scale
    for (int root = 0; root < 12; ++root)
        for (int t = 0; t < numChordTypes(); ++t)
        {
            const Chord c { root, root, t };
            const auto s = chordScaleFor (c, {});
            const auto notes = scaleNotes (s.root, s.type);
            const auto tones = chordType (t).tones.transposed (root);
            int missing = 0;
            for (int pc = 0; pc < 12; ++pc)
                missing += (tones.contains (pc) && ! notes.contains (pc)) ? 1 : 0;
            INFO (c.name() << " -> " << scaleName (s.root, s.type));
            CHECK (missing <= (std::string (chordType (t).suffix) == "7#9" ? 1 : 0));
        }
}

TEST_CASE ("home finder: the chord you keep coming back to")
{
    HomeFinder h;
    CHECK_FALSE (h.home().has_value());

    auto play = [&] (const Chord& c, double seconds)
    {
        h.chordStarted (c);
        h.hold (c, seconds);
        h.advance (seconds, 16.0);
    };

    const auto a = chordOf ({ 57, 61, 64 }), b = chordOf ({ 59, 62, 66 });
    for (int i = 0; i < 3; ++i)
    {
        play (em9(), 2.0);
        play (a, 1.0);
        play (b, 1.0);
        play (fmaj7(), 1.0);
    }
    REQUIRE (h.home().has_value());
    CHECK (h.home()->name() == "Em9");

    h.pin (fmaj7());
    CHECK (h.home()->name() == "Fmaj7");
    h.unpin();
    CHECK (h.home()->name() == "Em9");
    h.reset();
    CHECK_FALSE (h.home().has_value());
}
