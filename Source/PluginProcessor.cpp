#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Information only: hidden from automation so the DAW never records it.
    std::unique_ptr<juce::AudioParameterInt> makeInfoParam (const char* id, const char* name, int maxValue)
    {
        return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, 0, maxValue, 0,
                                                          juce::AudioParameterIntAttributes().withAutomatable (false));
    }

    constexpr int maxMidiBytesPerBlock = 8192;
}

juce::AudioProcessorValueTreeState::ParameterLayout ScaleSightProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { passThroughId, 1 },
                                                            "MIDI pass-through", false));

    // For controller scripts. Their exact meaning is defined in stages 3 and 4.
    layout.add (makeInfoParam ("key",       "Key",        24));   // 0 none, 1-12 major C..B, 13-24 minor C..B
    layout.add (makeInfoParam ("mode",      "Mode",        2));   // 0 none, 1 detected, 2 locked
    layout.add (makeInfoParam ("chordRoot", "Chord root", 12));   // 0 none, 1-12 C..B
    layout.add (makeInfoParam ("chordType", "Chord type", 63));   // 0 none, else chord-type index
    return layout;
}

ScaleSightProcessor::ScaleSightProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "ScaleSight", createLayout())
{
    passThrough = params.getRawParameterValue (passThroughId);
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

    const bool passMidi = passThrough->load (std::memory_order_relaxed) >= 0.5f;

    // outMidi keeps its pre-allocated storage across blocks (clear() does not free it).
    // It only grows if a single block carries more than maxMidiBytesPerBlock of MIDI.
    outMidi.clear();

    // 1. incoming MIDI
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();

        if (m.isNoteOn())
            notes.noteOn (m.getNoteNumber());
        else if (m.isNoteOff())
            notes.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            notes.allNotesOff();

        if (passMidi)
            outMidi.addEvent (m, meta.samplePosition);
    }

    // 2. notes clicked on ScaleSight's own keyboard
    const auto scope = uiNoteFifo.read (uiNoteFifo.getNumReady());
    auto handleClick = [&] (int index)
    {
        const auto packed = uiNoteData[(size_t) index];
        const int note = packed & 0x7f;
        const bool isOn = (packed & 0x80) != 0;

        if (isOn) notes.noteOn (note);
        else      notes.noteOff (note);

        if (passMidi)
            outMidi.addEvent (isOn ? juce::MidiMessage::noteOn (1, note, (juce::uint8) 100)
                                   : juce::MidiMessage::noteOff (1, note),
                              0);
    };
    for (int i = 0; i < scope.blockSize1; ++i) handleClick (scope.startIndex1 + i);
    for (int i = 0; i < scope.blockSize2; ++i) handleClick (scope.startIndex2 + i);

    // 3. hand the result back to the host (a swap, so nothing is copied or allocated)
    midi.swapWith (outMidi);
}

void ScaleSightProcessor::publishInfo (int key, int mode, int chordRoot, int chordType)
{
    auto set = [this] (const char* id, int v)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterInt*> (params.getParameter (id)))
        {
            v = juce::jlimit (p->getRange().getStart(), p->getRange().getEnd(), v);
            if (p->get() != v)
                *p = v;
        }
    };
    set ("key", key);
    set ("mode", mode);
    set ("chordRoot", chordRoot);
    set ("chordType", chordType);
}

void ScaleSightProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = params.copyState();
    state.setProperty ("stateVersion", 1,            nullptr);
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
    params.replaceState (state);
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
