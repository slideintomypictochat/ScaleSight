#include "scalesight/PitchClass.h"

namespace scalesight
{
    const char* pitchClassName (int pc, Spelling spelling) noexcept
    {
        static const char* const sharpNames[12] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        static const char* const flatNames[12]  { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };

        const int i = wrapPitchClass (pc);
        return spelling == Spelling::flats ? flatNames[i] : sharpNames[i];
    }

    std::string noteName (int midiNote, Spelling spelling, int middleCOctave)
    {
        // Floor division so notes below 0 would still get a sensible octave.
        const int octaveFromC0 = (midiNote >= 0 ? midiNote / 12 : (midiNote - 11) / 12);
        const int octave = octaveFromC0 - 5 + middleCOctave;   // MIDI 60 is in octave 5 counted from 0
        return std::string (pitchClassName (midiNote, spelling)) + std::to_string (octave);
    }

    int PitchClassSet::size() const noexcept
    {
        int n = 0;
        for (auto b = bits; b != 0; b = (std::uint16_t) (b & (b - 1)))
            ++n;
        return n;
    }

    PitchClassSet PitchClassSet::transposed (int semitones) const noexcept
    {
        const int s = wrapPitchClass (semitones);
        const unsigned rotated = ((unsigned) bits << s) | ((unsigned) bits >> (12 - s));
        return PitchClassSet ((std::uint16_t) (rotated & 0x0fff));
    }
}
