#pragma once
#include "PluginProcessor.h"

/*  ScaleSight's window (stage 1).
    Shows the plugin is alive and receiving MIDI: a list of held notes and a MIDI activity light,
    plus the Pass-through switch and the update button.
    The keyboard, chord name and scale finder arrive in stages 2-4.

    It reads the audio side's NoteBridge on a 30 Hz timer; it never blocks the audio thread.
*/
class ScaleSightEditor : public juce::AudioProcessorEditor,
                         private juce::Timer,
                         private juce::ChangeListener
{
public:
    explicit ScaleSightEditor (ScaleSightProcessor&);
    ~ScaleSightEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshHeldNotes();
    void changeListenerCallback (juce::ChangeBroadcaster*) override;   // updater state changed
    void refreshUpdateButton();
    void updateButtonClicked();

    ScaleSightProcessor& proc;

    juce::Label heldLabel;
    juce::ToggleButton passThroughButton { "MIDI pass-through" };
    juce::AudioProcessorValueTreeState::ButtonAttachment passThroughAttachment;
    juce::TextButton updateButton;
    juce::TooltipWindow tooltips { this, 300 };

    std::uint32_t lastVersion = ~0u;
    std::uint32_t lastNoteOnTotal = 0;
    float activity = 0.0f;   // MIDI light brightness, 0..1

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScaleSightEditor)
};
