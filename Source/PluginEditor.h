#pragma once
#include "PluginProcessor.h"
#include "components/ChordBand.h"
#include "components/ChordDisplay.h"
#include "components/IconButton.h"
#include "components/ScaleModes.h"
#include "components/ChordIdeas.h"
#include "components/ControlBar.h"
#include "components/KeyboardView.h"
#include "components/MovesBar.h"
#include "components/RecentChords.h"
#include "components/ScaleFinderPanel.h"
#include "components/SettingsPanel.h"

/*  ScaleSight's window. Compact mode (the default, about 560 x 450):

      header:   |||           SCALESIGHT 1.3                 o  (freeze) (settings)
      modes:    Select Scale Method:  [Auto]  [Follow Chord]  [Manual], big icons,
                "G# Minor 92% v" under Auto, the picked key under Manual
      band:     ( Notes / Before  |  C#m7, [AUTO] G# Minor 92% swap  |  Home G#m )
      moves:    Next  [D#m in key] [B in key] [Amaj7 half step above home] [D#7 lead-in] [G#m home]
      bottom:   the keyboard (scale keys bright, the rest dimmed)

    Full view adds the chord card, chord ideas, the scale finder, Recent, the control bar and a legend:

      header:   ScaleSight v1.3.0   [Home] [Follow chord]  MIDI o  [Freeze] [Settings] [Up to date]
      middle:   [ chord name, notes, hint      ]   [ scales that fit: top 5 ]
                [ chord ideas: C Dm Em F G ... ]
      moves:    Next: ...
      recent:   Recent: C  Am  F  G
      controls: Scale [root] [scale] [x] Follow | Keys < [6 octaves] > | Size --o-- | [x] Snap [x] MIDI thru
      bottom:   the keyboard
      legend:   what the key colours mean

    The Settings panel slides over the right side. Everything sits in one `content` component,
    scaled by the window zoom.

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

    void resized() override;

private:
    bool rendererChecked = false;   // Windows: Wine check done (see timerCallback)
    /** Holds everything, so the whole window can be zoomed with one transform. */
    struct Content : juce::Component
    {
        std::function<void (juce::Graphics&)> onPaint;
        std::function<void()> onResize;
        void paint (juce::Graphics& g) override   { if (onPaint) onPaint (g); }
        void resized() override                   { if (onResize) onResize(); }
    };

    void timerCallback() override;
    void syncKeyboard();
    void refreshAnalysis();
    void refreshMidiLight();
    void refreshFreezeButton();
    void setLegend (const juce::String& colourText, const juce::String& approachText);

    void paintContent (juce::Graphics&);
    void layoutContent();

    // window size: the keyboard height and zoom decide the height
    int fixedHeight() const;
    int minWidth() const;
    void applyWindowSize();

    // which keys the keyboard shows (1..7 octaves, moved by the octave arrows)
    juce::Range<int> keyRange() const;
    void shiftOctave (int delta);

    void playChord (const std::vector<int>& pitchClasses);
    void showScaleMenu();
    void showMatchesMenu (bool withAllKeys, juce::Rectangle<int> screenArea);
    void showHomeMenu (juce::Rectangle<int> screenArea = {});
    void setScaleMode (ScaleModes::Mode);
    void swapRelative();
    void refreshPreview();
    std::vector<int> previewNotes (const scalesight::Chord&) const;
    void toggleFreeze();
    void toggleSettings();

    // clicks on the on-screen keyboard
    void handleNoteOn (juce::MidiKeyboardState*, int channel, int note, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState*, int channel, int note, float velocity) override;

    // updater
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void refreshUpdateButton();
    void updateButtonClicked();

    ScaleSightProcessor& proc;
    juce::LookAndFeel_V4 lookAndFeel;

    Content content;
    ChordDisplay chordDisplay;
    ChordIdeas chordIdeas;
    ScaleFinderPanel finder;
    RecentChords recentChords;
    ControlBar controls;
    juce::MidiKeyboardState keyboardState;   // what the keyboard draws: held notes + clicked keys
    KeyboardView keyboard { keyboardState };
    MovesBar movesBar;
    ScaleModes modes;
    ChordBand chordBand;
    IconButton resetIcon { "Reset", IconButton::Icon::reset };
    IconButton freezeIcon { "Freeze", IconButton::Icon::freeze }, settingsIcon { "Settings", IconButton::Icon::settings };
    juce::TextButton updateButton, freezeButton { "Freeze" }, settingsButton { "Settings" };
    juce::TextButton scaleButton, homeButton, followChordButton { "Follow chord" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> followChordAttachment;
    SettingsPanel settings;

    juce::Rectangle<int> legendArea, compactTextArea;
    juce::String legendColour, legendApproach;   // "" = that legend entry is hidden
    juce::String compactChord, compactNotes;     // shown in the header in compact mode
    juce::TooltipWindow tooltips { this, 500 };

    std::bitset<128> clickedNotes;   // keys held down with the mouse
    bool syncing = false;            // true while copying held notes into keyboardState

    // what the suggestions follow
    std::optional<scalesight::Chord> frozenChord;     // Freeze
    int viewedRecent = -1;                            // a chord clicked in the Recent strip
    std::optional<scalesight::Chord> lastChordSeen;   // a new chord clears viewedRecent

    // next moves
    scalesight::MovePlan plan;
    int hoveredMove = -1;
    scalesight::PitchClassSet songScale;

    // chord-idea audition
    std::vector<int> auditionNotes;
    int auditionId = 0;

    // window size
    float zoom = 1.0f;
    bool compact = false;
    int appliedKeyHeight = -1;
    bool adjustingSize = false;

    std::uint32_t lastSerial = ~0u;
    std::uint32_t lastNoteOnTotal = 0;
    float activity = 0.0f;           // MIDI light brightness, 0..1

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScaleSightEditor)
};
