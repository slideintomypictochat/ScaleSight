#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <optional>
#include "NoteBridge.h"
#include "Analysis.h"
#include "Updater.h"

/*  ScaleSight's audio side. It makes no sound. Every block it:
      1. tracks which notes sound (including the sustain pedal) and counts note-ons, for the
         window (via NoteBridge),
      2. adds any notes clicked on the plugin's own keyboard,
      3. if Pass-through is on, copies the MIDI to its output; otherwise outputs no MIDI.

    processBlock is real-time safe: no locks, no allocation (all buffers are sized in
    prepareToPlay), no calls into the window.

    The chord and scale analysis runs on the UI thread, on a 30 Hz timer owned by the processor
    (so the scale history keeps building while the window is closed).
*/
class ScaleSightProcessor : public juce::AudioProcessor,
                            private juce::Timer
{
public:
    ScaleSightProcessor();
    ~ScaleSightProcessor() override;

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

    //==== Parameter IDs ========================================================
    static constexpr const char* passThroughId   = "passThrough";
    static constexpr const char* scaleRootId     = "scaleRoot";      // 0 = none, 1..12 = C..B
    static constexpr const char* scaleTypeId     = "scaleType";      // index into the scale list
    static constexpr const char* followBestId    = "followBest";     // highlight the best match
    static constexpr const char* keyboardSizeId  = "keyboardSize";   // 0/1/2/3 = 1/5/6/7 octaves
    static constexpr const char* allNamesId      = "allNoteNames";   // name every key, not just held ones
    static constexpr const char* legacyKeyboardRangeId = "keyboardRange";   // v1.0.0: 0/1/2 = 5/6/7 octaves

    //==== Shared with the window (UI thread only, except `notes`) ==============
    NoteBridge notes;
    juce::AudioProcessorValueTreeState params;
    Analysis analysis;
    juce::SharedResourcePointer<Updater> updater;

    /** Called on the UI thread when a key on the plugin's keyboard is clicked.
        Lock-free: the note is queued and picked up by the next processBlock. */
    void addUiNote (int note, bool isOn);

    struct ScaleChoice { int root; scalesight::ScaleType type; };

    /** The scale shown on the keyboard: the one picked by hand, or the best match when
        "Follow best match" is on. Nothing when no scale is chosen. */
    std::optional<ScaleChoice> currentScale() const;

    /** Picks a scale by hand (turns "Follow best match" off). root -1 = none. */
    void chooseScale (int root, scalesight::ScaleType type);

    /** Sharps or flats for note and chord names right now. */
    scalesight::Spelling currentSpelling() const;

    /** Number of octaves shown on the keyboard (1, 5, 6 or 7). */
    int keyboardOctaves() const;

    /** Window size, saved with the project. UI thread only. */
    int editorWidth = 1000, editorHeight = 600;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;   // runs the analysis
    void publishInfo();

    // audio thread: note on/off with the sustain pedal taken into account
    void handleNoteOn (int note) noexcept;
    void handleNoteOff (int note) noexcept;
    void handleSustain (bool isDown) noexcept;
    void handleAllNotesOff() noexcept;

    std::array<bool, 128> keyDown {}, sustained {};   // audio thread only
    bool sustainDown = false;                        // audio thread only

    // Clicked notes: single-producer (UI thread) / single-consumer (audio thread) queue.
    // Each entry packs the note number in bits 0-6 and note-on in bit 7.
    juce::AbstractFifo uiNoteFifo { 256 };
    std::array<std::uint8_t, 256> uiNoteData {};

    juce::MidiBuffer outMidi;   // pre-allocated in prepareToPlay, swapped with the host's buffer

    std::atomic<float>* passThrough = nullptr;
    std::atomic<bool> resetRequested { false };   // set by releaseResources, applied on the audio thread

    double lastTickMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScaleSightProcessor)
};
