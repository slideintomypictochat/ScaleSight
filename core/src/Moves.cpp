#include "scalesight/Moves.h"
#include "scalesight/Harmony.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace scalesight
{
    namespace
    {
        PitchClassSet tonesOf (const Chord& c)   { return chordType (c.type).tones.transposed (c.root); }

        bool sameChord (const Chord& a, const Chord& b)   { return a.root == b.root && a.type == b.type; }

        Chord makeChord (int root, int type)
        {
            const int r = wrapPitchClass (root);
            return Chord { r, r, type };
        }

        struct Shape { bool m3, M3, P4, b5, P5, s5, b7, M7, b9, s9, s11, b13, M13; };

        Shape shapeOf (const Chord& c)
        {
            const auto t = chordType (c.type).tones;
            return { t.contains (3), t.contains (4), t.contains (5), t.contains (6), t.contains (7), t.contains (8),
                     t.contains (10), t.contains (11), t.contains (1), t.contains (3) && t.contains (4),
                     t.contains (6) && t.contains (7), t.contains (8) && t.contains (7), t.contains (9) };
        }

        std::string pcName (int pc, Spelling s)   { return pitchClassName (pc, s); }
    }

    int chordTypeIndex (const char* suffix) noexcept
    {
        for (int i = 0; i < numChordTypes(); ++i)
            if (std::strcmp (chordType (i).suffix, suffix) == 0)
                return i;
        return -1;
    }

    std::vector<int> voicing (const Chord& c, int lowest)
    {
        std::vector<int> notes;
        const auto tones = chordType (c.type).tones;
        const int root = lowest + wrapPitchClass (c.root - lowest);
        for (int i = 0; i < 12; ++i)
            if (tones.contains (i))
                notes.push_back (root + i);
        return notes;
    }

    bool isOutside (const Chord& c, PitchClassSet scale) noexcept
    {
        if (scale.isEmpty())
            return false;
        const auto tones = tonesOf (c);
        for (int pc = 0; pc < 12; ++pc)
            if (tones.contains (pc) && ! scale.contains (pc))
                return true;
        return false;
    }

    ChordScale chordScaleFor (const Chord& c, PitchClassSet song)
    {
        const int r = c.root;
        const auto s = shapeOf (c);
        auto inSong = [&] (int interval) { return ! song.isEmpty() && song.contains (r + interval); };

        if (s.m3 && s.b5 && ! s.P5)
            return s.b7 && ! chordType (c.type).tones.contains (9) ? ChordScale { r, ScaleType::locrian }                 // m7b5
                                                                   : ChordScale { wrapPitchClass (r + 1), ScaleType::harmonicMinor };   // dim, dim7

        if (s.M3 && s.b7)   // dominant
        {
            if (s.s9)                                    // the "blue" #9: no 7-note scale in the list holds it all
                return { r, ScaleType::mixolydian };
            if (s.b5 && s.P5)                            // 7#11 -> melodic minor a fifth up (Lydian dominant)
                return { wrapPitchClass (r + 7), ScaleType::melodicMinor };
            if ((s.b5 || s.s5) && ! s.P5)                // 7b5, 7#5 -> melodic minor a half step up (altered)
                return { wrapPitchClass (r + 1), ScaleType::melodicMinor };
            if (s.b9 || s.b13 || inSong (1))             // C7b9 -> F harmonic minor
                return { wrapPitchClass (r + 5), ScaleType::harmonicMinor };
            return { r, ScaleType::mixolydian };
        }

        if (s.M3 && s.s5 && ! s.P5)
            return { wrapPitchClass (r + 9), ScaleType::melodicMinor };                                                  // augmented

        if (s.M3)           // major
        {
            if (s.s11 || s.b5)                return { r, ScaleType::lydian };
            if (inSong (5))                   return { r, ScaleType::major };
            if (inSong (6))                   return { r, ScaleType::lydian };
            return { r, ScaleType::major };
        }

        if (s.m3)           // minor
        {
            if (s.M7)                                      return { r, ScaleType::melodicMinor };
            if (chordType (c.type).tones.contains (9))     return { r, ScaleType::dorian };
            if (inSong (1) && ! inSong (2))                return { r, ScaleType::phrygian };
            if (inSong (8) && ! inSong (9))                return { r, ScaleType::naturalMinor };
            return { r, ScaleType::dorian };
        }

        // no third: sus and power chords follow the song where it says major or minor
        if (inSong (3) && ! inSong (4))
            return { r, inSong (8) && ! inSong (9) ? ScaleType::naturalMinor : ScaleType::dorian };
        if (s.M7 || (inSong (11) && ! s.b7))
            return { r, ScaleType::major };
        return { r, ScaleType::mixolydian };
    }

    //==============================================================================
    MovePlan planMoves (const Chord& current, std::optional<Chord> home, int scaleRoot, ScaleType scaleType, Spelling sp)
    {
        MovePlan plan;
        const auto scale = scaleNotes (scaleRoot, scaleType);
        const auto diatonic = diatonicChords (scaleRoot, scaleType);

        if (! home)
        {
            if (! diatonic.empty())
                home = diatonic.front().chord;
            else
                home = makeChord (scaleRoot, scaleInfo (scaleType).soundsMajor ? 0 : 1);   // "" or "m"
        }

        const auto homeTones = tonesOf (*home);
        const bool atHome = current.root == home->root;
        plan.outside = isOutside (current, scale);

        auto add = [&] (const Chord& c, Move::Kind kind, std::string text)
        {
            if (sameChord (c, current) || (int) plan.moves.size() >= 5)
                return;
            for (const auto& m : plan.moves)
                if (sameChord (m.chord, c))
                    return;
            plan.moves.push_back ({ c, kind, std::move (text) });
        };

        auto homeDescription = [&]() -> std::string
        {
            const int step = wrapPitchClass (current.root - home->root);
            if (step == 1)  return "slide down a half step";
            if (step == 11) return "slide up a half step";
            if (current.type == home->type && (step == 2 || step == 10))
                return step == 10 ? "same shape, up a step" : "same shape, down a step";
            if (plan.wayBack.size() == 1)
            {
                const auto [from, to] = plan.wayBack.front();
                return pcName (from, sp) + std::string (wrapPitchClass (to - from) == 1 ? " rises to " : " falls to ") + pcName (to, sp);
            }
            return plan.outside ? "back home" : "home";
        };

        if (plan.outside)
        {
            // Each outside note resolves to a scale note a half step away: preferably one of home's
            // main notes (root, 3rd/4th, 5th), then any of home's notes; down a half step on a tie.
            const auto tones = tonesOf (current);
            auto score = [&] (int pc)
            {
                if (! scale.contains (pc)) return -1;
                const int iv = wrapPitchClass (pc - home->root);
                if (homeTones.contains (pc) && (iv == 0 || iv == 3 || iv == 4 || iv == 5 || iv == 7)) return 2;
                if (homeTones.contains (pc)) return 1;
                return 0;
            };

            for (int pc = 0; pc < 12; ++pc)
            {
                if (! tones.contains (pc) || scale.contains (pc))
                    continue;
                const int down = wrapPitchClass (pc - 1), up = wrapPitchClass (pc + 1);
                const int sd = score (down), su = score (up);
                if (sd < 0 && su < 0)
                    continue;
                plan.wayBack.push_back ({ pc, su > sd ? up : down });
            }

            add (*home, Move::Kind::home, homeDescription());

            // also: the in-key chord that takes in most of the landing notes
            int bestHits = 0;
            std::optional<Chord> landing;
            for (const auto& d : diatonic)
            {
                int hits = 0;
                const auto t = tonesOf (d.chord);
                for (const auto& wb : plan.wayBack)
                    hits += t.contains (wb.second) ? 1 : 0;
                if (hits > bestHits && d.chord.root != home->root)
                {
                    bestHits = hits;
                    landing = d.chord;
                }
            }
            if (landing && bestHits >= 2)
                add (*landing, Move::Kind::inKey, "lands in the key");
            return plan;
        }

        // 1. the usual next chords in the key
        int degree = -1;
        for (const auto& d : diatonic)
            if (d.chord.root == current.root)
                degree = d.degree;

        int inKey = 0;
        for (int next : likelyNextDegrees (degree))
            for (const auto& d : diatonic)
                if (d.degree == next && d.chord.root != home->root && inKey < 2)
                {
                    const auto before = plan.moves.size();
                    add (d.chord, Move::Kind::inKey, "in key");
                    inKey += plan.moves.size() > before ? 1 : 0;
                }

        // 2. tension
        const int maj7 = chordTypeIndex ("maj7"), dom7 = chordTypeIndex ("7");
        int tension = 0;
        const int maxTension = atHome ? 3 : 2;
        auto addTension = [&] (const Chord& c, const std::string& text)
        {
            if (tension >= maxTension || ! isOutside (c, scale))
                return;
            const auto before = plan.moves.size();
            add (c, Move::Kind::tension, text);
            tension += plan.moves.size() > before ? 1 : 0;
        };

        const auto slide = makeChord (home->root + 1, maj7);
        const auto leadIn = makeChord (home->root + 7, dom7);
        const auto shapeDown = makeChord (current.root - 2, current.type);
        const auto shapeUp = makeChord (current.root + 2, current.type);

        const std::string leadText = "lead-in, " + pcName (home->root - 1, sp) + " rises to " + pcName (home->root, sp);
        if (atHome)
        {
            addTension (slide, "half step above home, slides back down");
            addTension (leadIn, leadText);
            addTension (shapeDown, "same shape, down a step");
        }
        else
        {
            addTension (shapeDown, "same shape, down a step");
            addTension (shapeUp, "same shape, up a step");
            addTension (slide, "half step above home, slides back down");
            addTension (leadIn, leadText);
        }

        // 3. home
        if (! atHome)
            add (*home, Move::Kind::home, homeDescription());

        return plan;
    }

    //==============================================================================
    double& HomeFinder::weightFor (const Chord& c)
    {
        for (auto& w : weights)
            if (sameChord (w.first, c))
                return w.second;
        weights.push_back ({ makeChord (c.root, c.type), 0.0 });
        return weights.back().second;
    }

    void HomeFinder::chordStarted (const Chord& c)   { weightFor (c) += 1.0; }
    void HomeFinder::hold (const Chord& c, double seconds)   { weightFor (c) += std::max (0.0, seconds); }

    void HomeFinder::advance (double seconds, double halfLife)
    {
        if (halfLife <= 0.0 || seconds <= 0.0)
            return;
        const double factor = std::exp2 (-seconds / halfLife);
        for (auto& w : weights)
            w.second *= factor;
        weights.erase (std::remove_if (weights.begin(), weights.end(), [] (const auto& w) { return w.second < 0.01; }),
                       weights.end());
    }

    std::optional<Chord> HomeFinder::home (PitchClassSet scale, int tonic) const
    {
        if (pinned)
            return pinned;

        const Chord* best = nullptr;
        double bestWeight = 0.0, total = 0.0;
        for (const auto& w : weights)
        {
            total += w.second;
            if (! scale.isEmpty() && isOutside (w.first, scale))
                continue;
            const double weight = w.second * (w.first.root == tonic ? 1.5 : 1.0);
            if (best == nullptr || weight > bestWeight)
            {
                best = &w.first;
                bestWeight = weight;
            }
        }

        // clear enough: played a couple of times and a fair share of everything
        if (best == nullptr || bestWeight < 2.0 || bestWeight < 0.25 * total)
            return std::nullopt;
        return *best;
    }

    void HomeFinder::pin (const Chord& c)   { pinned = makeChord (c.root, c.type); }
    void HomeFinder::unpin()                 { pinned.reset(); }
    void HomeFinder::reset()                 { weights.clear(); pinned.reset(); }
}
