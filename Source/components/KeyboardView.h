#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "scalesight/PitchClass.h"

/*  The on-screen keyboard.

    A juce::MidiKeyboardComponent drawing ScaleSight's colours:
      - held notes light up blue and show their name (C#, Eb...),
      - with a scale shown, its notes are tinted green (its root more strongly), and held notes
        outside the scale turn orange,
      - "colour" notes (outside the scale, but sound good over the last chord) are yellow,
      - "approach" notes (from the last chord's secondary dominant) get a purple bar at the top,
      - optionally every key shows its name.
    Octaves are numbered as in FL Studio (middle C = C5). It shows whole octaves, sized to fit.
*/
class KeyboardView : public juce::MidiKeyboardComponent
{
public:
    explicit KeyboardView (juce::MidiKeyboardState& keyboardState);

    /** Shows `notes` as the scale (pass an empty set for none). */
    void setScale (scalesight::PitchClassSet notes, int root);
    void setSpelling (scalesight::Spelling);

    /** Suggested notes from the last chord (see scalesight::Suggestions). */
    void setSuggestions (scalesight::PitchClassSet colour, scalesight::PitchClassSet approach);

    /** Name every key, not just the held ones. */
    void setShowAllNames (bool);

    /** Shows `octaves` octaves (5, 6 or 7) plus a top C, centred on middle C.
        1 shows a single octave, C5 to B5, with no top C. */
    void setOctaves (int octaves);

    void resized() override;

private:
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour noteFillColour) override;
    juce::String getWhiteNoteText (int note) override;

    juce::Colour fillFor (int note, bool isDown, bool isBlack) const;
    void drawLabel (juce::Graphics&, juce::Rectangle<float> keyArea, int note, bool isBlack, bool isDown) const;
    void drawApproachBar (juce::Graphics&, juce::Rectangle<float> keyArea, int note) const;
    void fitKeys();

    scalesight::PitchClassSet scale, colourNotes, approachNotes;
    int scaleRoot = -1;
    bool showAllNames = false;
    scalesight::Spelling spelling = scalesight::Spelling::sharps;
    int lowest = -1, highest = -1;   // set by setOctaves()
};
