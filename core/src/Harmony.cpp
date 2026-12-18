#include "scalesight/Harmony.h"

namespace scalesight
{
    namespace
    {
        const char* romanUpper[] { "I", "II", "III", "IV", "V", "VI", "VII" };
        const char* romanLower[] { "i", "ii", "iii", "iv", "v", "vi", "vii" };

        std::vector<int> scalePitchClasses (int root, ScaleType type)
        {
            std::vector<int> pcs;
            const auto notes = scaleNotes (root, type);
            for (int i = 0; i < 12; ++i)
                if (notes.contains (root + i))
                    pcs.push_back (wrapPitchClass (root + i));
            return pcs;   // in order from the root
        }
    }

    std::vector<DiatonicChord> diatonicChords (int root, ScaleType type)
    {
        std::vector<DiatonicChord> out;
        const auto pcs = scalePitchClasses (wrapPitchClass (root), type);
        if (pcs.size() != 7)
            return out;

        for (int d = 0; d < 7; ++d)
        {
            const int r = pcs[(size_t) d];
            const int third = pcs[(size_t) ((d + 2) % 7)];
            const int fifth = pcs[(size_t) ((d + 4) % 7)];

            PitchClassSet set;
            set.add (r); set.add (third); set.add (fifth);
            const auto chord = detectChord (set, r);
            if (! chord)
                continue;

            const int i3 = wrapPitchClass (third - r), i5 = wrapPitchClass (fifth - r);
            std::string roman = (i3 == 4) ? romanUpper[d] : romanLower[d];
            if (i3 == 3 && i5 == 6) roman += "\xc2\xb0";   // diminished: °
            if (i3 == 4 && i5 == 8) roman += "+";          // augmented

            out.push_back ({ d, *chord, roman, { r, third, fifth } });
        }
        return out;
    }

    std::vector<int> likelyNextDegrees (int degree)
    {
        switch (degree)
        {
            case 0:  return { 3, 4, 5 };   // I   -> IV V vi
            case 1:  return { 4, 6 };      // ii  -> V vii
            case 2:  return { 5, 3 };      // iii -> vi IV
            case 3:  return { 4, 0, 1 };   // IV  -> V I ii
            case 4:  return { 0, 5 };      // V   -> I vi
            case 5:  return { 3, 1, 4 };   // vi  -> IV ii V
            case 6:  return { 0, 2 };      // vii -> I iii
            default: return {};
        }
    }

    int scaleDegree (int pitchClass, int root, ScaleType type)
    {
        const auto pcs = scalePitchClasses (wrapPitchClass (root), type);
        for (size_t i = 0; i < pcs.size(); ++i)
            if (pcs[i] == wrapPitchClass (pitchClass))
                return (int) i + 1;
        return 0;
    }

    int snapToScale (int midiNote, PitchClassSet scale)
    {
        if (scale.isEmpty() || scale.contains (midiNote))
            return midiNote;

        for (int d = 1; d < 12; ++d)
        {
            if (midiNote - d >= 0 && scale.contains (midiNote - d))
                return midiNote - d;
            if (midiNote + d <= 127 && scale.contains (midiNote + d))
                return midiNote + d;
        }
        return midiNote;
    }
}
