#pragma once
#include "PluginProcessor.h"
#include "components/ChordDisplay.h"
#include "components/ControlBar.h"
#include "components/KeyboardView.h"
#include "components/ScaleFinderPanel.h"

/*  ScaleSight's window.

      header:   ScaleSight v1.0.0                       MIDI o   [Up to date]
      middle:   [ chord name + held notes ]   [ scales that fit: top 5 ]
      controls: Scale [root] [scale] [x] Follow best match     Keys [6 octaves] [x] Pass-through
      bottom:   the keyboard
      legend:   what the key colours mean                              [x] All note names

    Everything is refreshed from the processor's analysis on a 30 Hz timer. The window never
    talks to the audio thread directly except through Processor::addUiNote (a lock-free queue).
*/
class ScaleSightEditor : public juce::AudioProcessorEditor,
                         private juce::Timer,
                         private juce::ChangeListener,
                         private juce::MidiKeyboardState::Listener
{
public:
    explicit ScaleSightEditor (ScaleSightProcessor&);
    ~ScaleSightEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void syncKeyboard();
    void refreshAnalysis();
    void refreshMidiLight();
    void setLegend (const juce::String& colourText, const juce::String& approachText);

    // clicks on the on-screen keyboard
    void handleNoteOn (juce::MidiKeyboardState*, int channel, int note, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState*, int channel, int note, float velocity) override;

    // updater
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void refreshUpdateButton();
    void updateButtonClicked();

    ScaleSightProcessor& proc;
    juce::LookAndFeel_V4 lookAndFeel;

    ChordDisplay chordDisplay;
    ScaleFinderPanel finder;
    ControlBar controls;
    juce::MidiKeyboardState keyboardState;   // what the keyboard draws: held notes + clicked keys
    KeyboardView keyboard { keyboardState };
    juce::TextButton updateButton;
    juce::ToggleButton allNamesButton { "All note names" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> allNamesAttachment;

    juce::Rectangle<int> legendArea;
    juce::String legendColour, legendApproach;   // "" = that legend entry is hidden
    juce::TooltipWindow tooltips { this, 400 };

    std::bitset<128> clickedNotes;   // keys held down with the mouse
    bool syncing = false;            // true while copying held notes into keyboardState

    std::uint32_t lastSerial = ~0u;
    std::uint32_t lastNoteOnTotal = 0;
    float activity = 0.0f;           // MIDI light brightness, 0..1

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScaleSightEditor)
};
