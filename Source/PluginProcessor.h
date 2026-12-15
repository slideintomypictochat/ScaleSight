#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include "NoteBridge.h"
#include "Updater.h"

/*  ScaleSight's audio side. It makes no sound. Every block it:
      1. notes which keys are held and counts note-ons, for the window (via NoteBridge),
      2. adds any notes clicked on the plugin's own keyboard,
      3. if Pass-through is on, copies the MIDI to its output; otherwise outputs no MIDI.

    processBlock is real-time safe: no locks, no allocation (all buffers are sized in
    prepareToPlay), no calls into the window.
*/
class ScaleSightProcessor : public juce::AudioProcessor
{
public:
    ScaleSightProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                  { return true; }

    const juce::String getName() const override      { return "ScaleSight"; }
    bool acceptsMidi() const override                { return true; }
    bool producesMidi() const override               { return true; }
    bool isMidiEffect() const override               { return false; }
    double getTailLengthSeconds() const override     { return 0.0; }

    int getNumPrograms() override                    { return 1; }
    int getCurrentProgram() override                 { return 0; }
    void setCurrentProgram (int) override            {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==== Shared with the window ===============================================
    NoteBridge notes;
    juce::AudioProcessorValueTreeState params;

    /** Called on the message thread when a key on the plugin's keyboard is clicked.
        Lock-free: the note is queued and picked up by the next processBlock. */
    void addUiNote (int note, bool isOn);

    /** Read-only values a DAW controller script can read (e.g. for a Launchkey screen).
        Set from the message thread; filled in from stage 3 onwards. */
    void publishInfo (int key, int mode, int chordRoot, int chordType);

    /** Update checker, shared by all ScaleSight instances (see Updater.h). */
    juce::SharedResourcePointer<Updater> updater;

    /** Window size, saved with the project. Message thread only. */
    int editorWidth = 900, editorHeight = 520;

    static constexpr const char* passThroughId = "passThrough";

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Clicked notes: single-producer (message thread) / single-consumer (audio thread) queue.
    // Each entry packs the note number in bits 0-6 and note-on in bit 7.
    juce::AbstractFifo uiNoteFifo { 256 };
    std::array<std::uint8_t, 256> uiNoteData {};

    juce::MidiBuffer outMidi;   // pre-allocated in prepareToPlay, swapped with the host's buffer

    std::atomic<float>* passThrough = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScaleSightProcessor)
};
