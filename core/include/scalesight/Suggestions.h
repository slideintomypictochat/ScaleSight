#pragma once
#include <optional>
#include "scalesight/ChordDetector.h"
#include "scalesight/PitchClass.h"

namespace scalesight
{
    /** The chord's own notes plus the tensions that usually sound good over it
        (chord-scale theory), e.g. for C major: C E G + D (9), F# (#11), A (13), B (maj7). */
    PitchClassSet chordColourNotes (const Chord&);

    /** The notes of the dominant 7th chord a fifth above `targetRoot` (its "V7"),
        e.g. targetRoot A -> E7 = E G# B D. */
    PitchClassSet secondaryDominantNotes (int targetRoot);

    /** Out-of-scale notes worth trying, worked out from the last chord played.

          colour:   notes that sound good over the chord but aren't in the scale shown
                    (with no scale shown: the chord's tensions, without its own notes).
          approach: notes of the chord's secondary dominant (the V7 one step clockwise on the
                    circle of fifths) that aren't in the scale: play them just before the chord
                    to lead into it, e.g. G# (from E7) before Am in C major.
                    Only when a scale is shown, and only for major/minor-type chords.
                    A note can be in both sets. */
    struct Suggestions
    {
        PitchClassSet colour;
        PitchClassSet approach;
        std::optional<Chord> approachChord;   // the secondary dominant, e.g. E7; set when `approach` isn't empty
    };

    /** `scale` empty = no scale shown.
        `maxColourNotes` keeps only the strongest few colour notes (chord tones first, then the
        most useful tensions); 0 = no limit. */
    Suggestions suggestFor (const Chord&, PitchClassSet scale, int maxColourNotes = 0);
}
