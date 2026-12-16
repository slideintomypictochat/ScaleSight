#pragma once
#include <optional>
#include <string>
#include <vector>
#include "scalesight/PitchClass.h"

namespace scalesight
{
    /** One chord shape, as intervals above its root. */
    struct ChordType
    {
        const char* suffix;          // "", "m", "7", "maj7", "sus4", "add9", ...
        PitchClassSet tones;         // all chord tones, relative to the root (bit 0 = root)
        PitchClassSet optional;      // tones that may be left out (usually the 5th)
        int rank;                    // lower = more common; breaks ties between readings
    };

    int numChordTypes() noexcept;
    const ChordType& chordType (int index) noexcept;

    /** A detected chord. */
    struct Chord
    {
        int root = 0;                // pitch class 0..11
        int bass = 0;                // pitch class of the lowest note (== root unless inverted)
        int type = 0;                // index into chordType()

        /** e.g. "C", "Am7", "C/E", "F#m7b5", "Bbmaj7/D". */
        std::string name (Spelling spelling = Spelling::sharps) const;

        bool isInversion() const noexcept { return bass != root; }

        friend bool operator== (const Chord& a, const Chord& b) noexcept
        {
            return a.root == b.root && a.bass == b.bass && a.type == b.type;
        }
        friend bool operator!= (const Chord& a, const Chord& b) noexcept { return ! (a == b); }
    };

    /** Names the chord made by a set of held MIDI notes (any order, duplicates allowed).

        Recognises triads, 6ths, 7ths, sus, add9, 9/11/13, dim/aug and power chords, any
        inversion ("C/E"), and a chord over a bass note that isn't part of it ("D/C").
        Returns nothing for single notes, most two-note intervals, and clusters that aren't
        a recognisable chord. */
    std::optional<Chord> detectChord (const std::vector<int>& midiNotes);

    /** Same, from a pitch-class set and the pitch class of the lowest note. */
    std::optional<Chord> detectChord (PitchClassSet pitchClasses, int bassPitchClass);
}
