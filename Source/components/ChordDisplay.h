#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

/*  The big chord name ("Am7", "C/E", or "—"), with the held notes underneath and a
    "Sustain" badge while the pedal is down. After you let go, the last chord stays, dimmed.
    While frozen, a "Frozen" badge shows. The bottom `reserve` pixels are left free (for the
    chord ideas row, which sits on top). */
class ChordDisplay : public juce::Component
{
public:
    /** chordName empty = no recognisable chord (shows "—"). */
    void setContent (const juce::String& chordName, const juce::String& noteNames, bool sustain,
                     const juce::String& scaleName, const juce::String& hint, bool dimmed, bool frozen);

    void setBottomReserve (int pixels)    { reserve = pixels; repaint(); }

    void paint (juce::Graphics&) override;

private:
    juce::String chord, notes, scale, hintText;
    bool sustainDown = false, dim = false, isFrozen = false;
    int reserve = 0;
};
