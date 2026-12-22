#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <bitset>
#include "scalesight/PitchClass.h"

/*  The on-screen keyboard: plain grey keys (white keys light grey with small dark gaps,
    black keys dark grey), with colour only where it means something:
      - held notes: filled with the playing colour (or the "outside" colour when outside the scale),
        with a bold white name tag; darker for softer notes when velocity shading is on,
      - keys in the shown scale: a thin line along the bottom (thicker on the root), so held keys
        are the ones that stand out,
      - suggestions (outside the scale, but sound good over the last chord): a light yellow tint,
      - the way back home from an outside chord: a purple "->E" tag on the held key and a purple
        bar on the key it goes to,
      - a previewed move (hovering a suggested chord): a dashed yellow outline on its keys.
    Labels: every note name, scale degrees (1-7), or only the C's.
    Hovering a key explains its colour. Octaves are numbered as in FL Studio (middle C = C5).
*/
class KeyboardView : public juce::MidiKeyboardComponent,
                     public juce::TooltipClient
{
public:
    explicit KeyboardView (juce::MidiKeyboardState& keyboardState);

    enum class Labels { noteNames, scaleDegrees, onlyC };

    struct Look
    {
        juce::Colour scale, suggestion, playing, outside;
        float scaleStrength = 0.75f, suggestStrength = 0.3f;   // 0..1
        Labels labels = Labels::noteNames;
        bool velocityShading = true;

        bool operator== (const Look& o) const
        {
            return scale == o.scale && suggestion == o.suggestion && playing == o.playing && outside == o.outside
                && juce::exactlyEqual (scaleStrength, o.scaleStrength) && juce::exactlyEqual (suggestStrength, o.suggestStrength)
                && labels == o.labels && velocityShading == o.velocityShading;
        }
        bool operator!= (const Look& o) const { return ! operator== (o); }
    };

    void setLook (const Look&);

    /** The shown scale (empty for none). degrees[pc] = 1..7 for notes in it, 0 otherwise. */
    void setScale (scalesight::PitchClassSet notes, int root, const std::array<int, 12>& degrees,
                   const juce::String& scaleName);
    void setSpelling (scalesight::Spelling);

    /** Suggested notes over the last chord (yellow), and its name for the hover text. */
    void setSuggestions (scalesight::PitchClassSet colour, const juce::String& chordName);

    /** The way back home: wayBack[pc] = the pitch class that outside note pc resolves to, or -1. */
    void setWayBack (const std::array<int, 12>& wayBack, const juce::String& homeName);

    /** A previewed move: its keys (outlined) and its notes outside the scale (tinted yellow). */
    void setPreview (const std::bitset<128>& keys, scalesight::PitchClassSet outside);

    /** How hard each held note was played (1..127). */
    void setVelocities (const std::array<std::uint8_t, 128>&);

    /** The keys shown, lowest to highest MIDI note. */
    void setRange (int lowestNote, int highestNote);

    /** Black key length, as a proportion of the white keys (0.45..0.75). */
    void setBlackKeyLength (float proportion);

    void resized() override;
    juce::String getTooltip() override;

private:
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour noteFillColour) override;
    juce::String getWhiteNoteText (int note) override;

    juce::Colour fillFor (int note, bool isDown, bool isBlack) const;
    void drawLabel (juce::Graphics&, juce::Rectangle<float> keyArea, int note, bool isBlack, bool isDown,
                    juce::Colour fill) const;
    void drawMarks (juce::Graphics&, juce::Rectangle<float> keyArea, int note, bool isBlack, bool isDown) const;
    void fitKeys();

    Look look;
    scalesight::PitchClassSet scale, colourNotes, landingNotes, previewTint;
    std::array<int, 12> degrees {}, wayBackTo {};
    std::bitset<128> previewKeys;
    juce::String scaleName, target, homeChord;
    std::array<std::uint8_t, 128> velocities {};
    int scaleRoot = -1;
    scalesight::Spelling spelling = scalesight::Spelling::sharps;
    int lowest = -1, highest = -1;
};
