#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include "scalesight/PitchClass.h"

/*  The on-screen keyboard: plain grey keys (white keys light grey with small dark gaps,
    black keys dark grey), with colour only where it means something:
      - keys in the shown scale: the scale colour (the root a little stronger),
      - suggestions (outside the scale, but sound good over the last chord): the suggestion colour,
      - held notes: the playing colour, or the "outside" colour when they're outside the scale,
        darker for softer notes when velocity shading is on,
      - "approach" notes (from the last chord's secondary dominant): a small purple bar on top.
    Labels: every note name, scale degrees (1-7), or only the C's. Held keys always show their name.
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

    /** Suggested notes, and the chords they relate to (for the hover text). */
    void setSuggestions (scalesight::PitchClassSet colour, scalesight::PitchClassSet approach,
                         const juce::String& targetChord, const juce::String& leadInChord);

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
    void drawApproachBar (juce::Graphics&, juce::Rectangle<float> keyArea, int note) const;
    void fitKeys();

    Look look;
    scalesight::PitchClassSet scale, colourNotes, approachNotes;
    std::array<int, 12> degrees {};
    juce::String scaleName, target, leadIn;
    std::array<std::uint8_t, 128> velocities {};
    int scaleRoot = -1;
    scalesight::Spelling spelling = scalesight::Spelling::sharps;
    int lowest = -1, highest = -1;
};
