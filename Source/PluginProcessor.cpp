#include "PluginProcessor.h"
#include "PluginEditor.h"

using scalesight::ScaleType;

namespace
{
    // Information only: hidden from automation so the DAW never records it.
    std::unique_ptr<juce::AudioParameterInt> makeInfoParam (const char* id, const char* name, int maxValue)
    {
        return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, 0, maxValue, 0,
                                                          juce::AudioParameterIntAttributes().withAutomatable (false));
    }

    std::unique_ptr<juce::AudioParameterChoice> makeSetting (const char* id, const char* name,
                                                             const juce::StringArray& choices, int defaultIndex)
    {
        return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, choices, defaultIndex,
                                                             juce::AudioParameterChoiceAttributes().withAutomatable (false));
    }

    int choiceIndex (const juce::AudioProcessorValueTreeState& p, const char* id)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p.getParameter (id)))
            return c->getIndex();
        return 0;
    }

    bool boolValue (const juce::AudioProcessorValueTreeState& p, const char* id)
    {
        return p.getRawParameterValue (id)->load() >= 0.5f;
    }

    void setParam (juce::AudioProcessorValueTreeState& p, const char* id, float plainValue)
    {
        if (auto* param = p.getParameter (id))
        {
            const auto norm = param->convertTo0to1 (plainValue);
            if (! juce::approximatelyEqual (param->getValue(), norm))
                param->setValueNotifyingHost (norm);
        }
    }

    constexpr int maxMidiBytesPerBlock = 8192;
}

juce::AudioProcessorValueTreeState::ParameterLayout ScaleSightProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { passThroughId, 1 },
                                                            "MIDI pass-through", false,
                                                            juce::AudioParameterBoolAttributes().withAutomatable (false)));

    juce::StringArray roots { "None" };
    for (int pc = 0; pc < 12; ++pc)
    {
        juce::String name (scalesight::pitchClassName (pc, scalesight::Spelling::sharps));
        if (name.contains ("#"))
            name << "/" << scalesight::pitchClassName (pc, scalesight::Spelling::flats);
        roots.add (name);
    }

    juce::StringArray scales;
    for (int t = 0; t < scalesight::numScaleTypes; ++t)
        scales.add (scalesight::scaleInfo (t).name);

    layout.add (makeSetting (scaleRootId, "Scale root", roots, 0));
    layout.add (makeSetting (scaleTypeId, "Scale", scales, 0));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { followBestId, 1 },
                                                            "Follow best match", false,
                                                            juce::AudioParameterBoolAttributes().withAutomatable (false)));
    layout.add (makeSetting (keyboardSizeId, "Keyboard size", { "1 octave", "5 octaves", "6 octaves", "7 octaves" }, 2));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { allNamesId, 1 },
                                                            "Show all note names", false,
                                                            juce::AudioParameterBoolAttributes().withAutomatable (false)));

    // For controller scripts (e.g. a Launchkey screen). Read-only information.
    layout.add (makeInfoParam ("key",       "Key",        24));   // 0 none, 1-12 major-type C..B, 13-24 minor-type C..B
    layout.add (makeInfoParam ("mode",      "Mode",        2));   // 0 none, 1 following best match, 2 chosen by hand
    layout.add (makeInfoParam ("chordRoot", "Chord root", 12));   // 0 none, 1-12 C..B
    layout.add (makeInfoParam ("chordType", "Chord type", 63));   // 0 none, else 1 + index in the chord list
    return layout;
}

ScaleSightProcessor::ScaleSightProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "ScaleSight", createLayout())
{
    passThrough = params.getRawParameterValue (passThroughId);
    lastTickMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (30);
}

ScaleSightProcessor::~ScaleSightProcessor()
{
    stopTimer();
}

bool ScaleSightProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void ScaleSightProcessor::prepareToPlay (double, int)
{
    outMidi.ensureSize (maxMidiBytesPerBlock);
}

void ScaleSightProcessor::releaseResources()
{
    // Audio has stopped: forget held notes. The audio-thread arrays are cleared at the start
    // of the next block, so nothing here touches them.
    resetRequested = true;
    notes.allNotesOff();
    notes.setSustain (false);
}

//==============================================================================
void ScaleSightProcessor::handleNoteOn (int note) noexcept
{
    keyDown[(size_t) note] = true;
    sustained[(size_t) note] = false;
    notes.noteOn (note);
}

void ScaleSightProcessor::handleNoteOff (int note) noexcept
{
    keyDown[(size_t) note] = false;

    if (sustainDown)
        sustained[(size_t) note] = true;   // keeps sounding until the pedal comes up
    else
        notes.noteOff (note);
}

void ScaleSightProcessor::handleSustain (bool isDown) noexcept
{
    if (isDown == sustainDown)
        return;

    sustainDown = isDown;
    notes.setSustain (isDown);

    if (! isDown)
        for (int n = 0; n < 128; ++n)
            if (sustained[(size_t) n])
            {
                sustained[(size_t) n] = false;
                if (! keyDown[(size_t) n])
                    notes.noteOff (n);
            }
}

void ScaleSightProcessor::handleAllNotesOff() noexcept
{
    keyDown.fill (false);
    sustained.fill (false);
    sustainDown = false;
    notes.setSustain (false);
    notes.allNotesOff();
}

void ScaleSightProcessor::addUiNote (int note, bool isOn)
{
    if (note < 0 || note > 127)
        return;

    const auto scope = uiNoteFifo.write (1);
    if (scope.blockSize1 > 0)
        uiNoteData[(size_t) scope.startIndex1] = (std::uint8_t) (note | (isOn ? 0x80 : 0));
    // If the queue is full the click is dropped: harmless, and it never blocks.
}

void ScaleSightProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();   // silent: the sound comes from your synth

    if (resetRequested.exchange (false))
        handleAllNotesOff();

    const bool passMidi = passThrough->load (std::memory_order_relaxed) >= 0.5f;

    // outMidi keeps its pre-allocated storage across blocks (clear() does not free it).
    // It only grows if a single block carries more than maxMidiBytesPerBlock of MIDI.
    outMidi.clear();

    // 1. incoming MIDI, read straight from the raw bytes (building a juce::MidiMessage could
    //    allocate for long SysEx messages, which isn't allowed on the audio thread)
    for (const auto meta : midi)
    {
        if (meta.numBytes >= 3)
        {
            const int status = meta.data[0] & 0xf0;
            const int data1  = meta.data[1] & 0x7f;
            const int data2  = meta.data[2] & 0x7f;

            if (status == 0x90 && data2 > 0)
                handleNoteOn (data1);
            else if (status == 0x80 || status == 0x90)        // note-on with velocity 0 = note-off
                handleNoteOff (data1);
            else if (status == 0xb0)
            {
                if (data1 == 64)                               // sustain pedal
                    handleSustain (data2 >= 64);
                else if (data1 == 121)                         // reset all controllers
                    handleSustain (false);
                else if (data1 == 120 || data1 == 123)         // all sound off / all notes off
                    handleAllNotesOff();
            }
        }

        if (passMidi)
            outMidi.addEvent (meta.data, meta.numBytes, meta.samplePosition);
    }

    // 2. notes clicked on ScaleSight's own keyboard
    const auto scope = uiNoteFifo.read (uiNoteFifo.getNumReady());
    auto handleClick = [&] (int index)
    {
        const auto packed = uiNoteData[(size_t) index];
        const int note = packed & 0x7f;
        const bool isOn = (packed & 0x80) != 0;

        if (isOn) handleNoteOn (note);
        else      handleNoteOff (note);

        if (passMidi)
        {
            const juce::uint8 bytes[3] { (juce::uint8) (isOn ? 0x90 : 0x80), (juce::uint8) note,
                                         (juce::uint8) (isOn ? 100 : 0) };   // MIDI channel 1
            outMidi.addEvent (bytes, 3, 0);
        }
    };
    for (int i = 0; i < scope.blockSize1; ++i) handleClick (scope.startIndex1 + i);
    for (int i = 0; i < scope.blockSize2; ++i) handleClick (scope.startIndex2 + i);

    // 3. hand the result back to the host (a swap, so nothing is copied or allocated)
    midi.swapWith (outMidi);
}

//==============================================================================
void ScaleSightProcessor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double seconds = (now - lastTickMs) * 0.001;
    lastTickMs = now;

    analysis.update (notes, seconds);
    publishInfo();
}

std::optional<ScaleSightProcessor::ScaleChoice> ScaleSightProcessor::currentScale() const
{
    if (boolValue (params, followBestId))
    {
        const auto& matches = analysis.result().matches;
        if (matches.empty())
            return std::nullopt;
        return ScaleChoice { matches.front().root, matches.front().type };
    }

    const int root = choiceIndex (params, scaleRootId) - 1;
    if (root < 0)
        return std::nullopt;

    return ScaleChoice { root, (ScaleType) juce::jlimit (0, scalesight::numScaleTypes - 1,
                                                         choiceIndex (params, scaleTypeId)) };
}

void ScaleSightProcessor::chooseScale (int root, ScaleType type)
{
    setParam (params, followBestId, 0.0f);
    setParam (params, scaleRootId, (float) (root + 1));
    if (root >= 0)
        setParam (params, scaleTypeId, (float) (int) type);
}

scalesight::Spelling ScaleSightProcessor::currentSpelling() const
{
    if (const auto scale = currentScale())
        return scalesight::spellingFor (scale->root, scale->type);

    if (const auto& chord = analysis.result().chord)
        return scalesight::spellingForRoot (chord->root);

    return scalesight::Spelling::sharps;
}

int ScaleSightProcessor::keyboardOctaves() const
{
    static constexpr int sizes[] { 1, 5, 6, 7 };
    return sizes[juce::jlimit (0, 3, choiceIndex (params, keyboardSizeId))];
}

void ScaleSightProcessor::publishInfo()
{
    int key = 0, mode = 0;
    if (const auto scale = currentScale())
    {
        key = 1 + scale->root + (scalesight::scaleInfo (scale->type).soundsMajor ? 0 : 12);
        mode = boolValue (params, followBestId) ? 1 : 2;
    }

    int chordRoot = 0, chordTypeIndex = 0;
    if (const auto& chord = analysis.result().chord)
    {
        chordRoot = 1 + chord->root;
        chordTypeIndex = 1 + chord->type;
    }

    setParam (params, "key", (float) key);
    setParam (params, "mode", (float) mode);
    setParam (params, "chordRoot", (float) chordRoot);
    setParam (params, "chordType", (float) chordTypeIndex);
}

//==============================================================================
void ScaleSightProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = params.copyState();
    state.setProperty ("stateVersion", 2,            nullptr);
    state.setProperty ("width",        editorWidth,  nullptr);
    state.setProperty ("height",       editorHeight, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void ScaleSightProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);

    // Projects saved by the old web-UI version have no "stateVersion": start fresh for those.
    if (! state.hasType (params.state.getType()) || ! state.hasProperty ("stateVersion"))
        return;

    editorWidth  = state.getProperty ("width",  editorWidth);
    editorHeight = state.getProperty ("height", editorHeight);

    // v1.0.0 saved the keyboard size as "keyboardRange" (0/1/2 = 5/6/7 octaves).
    // The new list adds "1 octave" in front, so the old index moves up by one.
    const auto legacy = state.getChildWithProperty ("id", legacyKeyboardRangeId);
    const bool hasNew = state.getChildWithProperty ("id", keyboardSizeId).isValid();

    params.replaceState (state);

    if (legacy.isValid() && ! hasNew)
        setParam (params, keyboardSizeId, (float) (1 + juce::jlimit (0, 2, (int) legacy.getProperty ("value", 1))));
}

juce::AudioProcessorEditor* ScaleSightProcessor::createEditor()
{
    return new ScaleSightEditor (*this);
}

// Entry point the DAW calls to create the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ScaleSightProcessor();
}
