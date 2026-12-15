#pragma once
#include <cstdint>
#include <string>

namespace scalesight
{
    /** How to name black keys: C# or Db. */
    enum class Spelling { sharps, flats };

    /** Wraps any integer into 0..11 (works for negatives too). */
    constexpr int wrapPitchClass (int pc) noexcept { return ((pc % 12) + 12) % 12; }

    /** "C", "C#"/"Db", ... for a pitch class (any integer, wrapped to 0..11). */
    const char* pitchClassName (int pc, Spelling spelling = Spelling::sharps) noexcept;

    /** Note name with octave, e.g. MIDI 60 -> "C5" when middleCOctave is 5.
        FL Studio calls middle C "C5"; many other programs call it "C4". */
    std::string noteName (int midiNote, Spelling spelling = Spelling::sharps, int middleCOctave = 5);

    /** A set of pitch classes (C..B), stored as 12 bits. Bit 0 = C. */
    class PitchClassSet
    {
    public:
        constexpr PitchClassSet() noexcept = default;
        constexpr explicit PitchClassSet (std::uint16_t bitMask) noexcept : bits (bitMask & 0x0fff) {}

        constexpr void add (int pc) noexcept        { bits = (std::uint16_t) (bits | (1u << wrapPitchClass (pc))); }
        constexpr void remove (int pc) noexcept     { bits = (std::uint16_t) (bits & ~(1u << wrapPitchClass (pc))); }
        constexpr bool contains (int pc) const noexcept { return (bits >> wrapPitchClass (pc)) & 1u; }
        constexpr bool isEmpty() const noexcept     { return bits == 0; }
        constexpr std::uint16_t mask() const noexcept { return bits; }

        int size() const noexcept;

        /** Every pitch class moved up by `semitones` (negative moves down). */
        PitchClassSet transposed (int semitones) const noexcept;

        constexpr bool operator== (PitchClassSet o) const noexcept { return bits == o.bits; }
        constexpr bool operator!= (PitchClassSet o) const noexcept { return bits != o.bits; }

    private:
        std::uint16_t bits = 0;
    };
}
