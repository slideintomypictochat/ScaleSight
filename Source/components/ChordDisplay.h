#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

/*  The big chord name ("Am7", "C/E", or "—"), with the held notes underneath and a
    "Sustain" badge while the pedal is down. */
class ChordDisplay : public juce::Component
{
public:
    /** chordName empty = no recognisable chord (shows "—"). */
    void setContent (const juce::String& chordName, const juce::String& noteNames, bool sustain,
                     const juce::String& scaleName);

    void paint (juce::Graphics&) override;

private:
    juce::String chord, notes, scale;
    bool sustainDown = false;
};
