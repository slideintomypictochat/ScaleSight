#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "scalesight/Harmony.h"

using scalesight::ScaleType;

namespace
{
    // Information only: hidden from automation, and marked as a meter so VST3 hosts see it as
    // read-only (it shows what ScaleSight hears; it is not a setting and isn't restored from a project).
    std::unique_ptr<juce::AudioParameterInt> makeInfoParam (const char* id, const char* name, int maxValue)
    {
        return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, 0, maxValue, 0,
                                                          juce::AudioParameterIntAttributes()
                                                              .withAutomatable (false)
                                                              .withCategory (juce::AudioProcessorParameter::otherMeter));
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

    std::unique_ptr<juce::AudioParameterInt> makeNumber (const char* id, const char* name, int lo, int hi, int def,
                                                         const char* unit)
    {
        return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, lo, hi, def,
                                                          juce::AudioParameterIntAttributes().withAutomatable (false)
                                                                                             .withLabel (unit));
    }

    std::unique_ptr<juce::AudioParameterBool> makeToggle (const char* id, const char* name, bool def)
    {
        return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def,
                                                           juce::AudioParameterBoolAttributes().withAutomatable (false));
    }

    constexpr int maxMidiBytesPerBlock = 8192;
}

std::array<juce::Colour, ScaleSightProcessor::numColours> ScaleSightProcessor::defaultColours()
{
    return { juce::Colour (0xff3ccf91),    // scale: green
             juce::Colour (0xfff5c518),    // suggestions: yellow
             juce::Colour (0xff4fb3ff),    // playing: blue
             juce::Colour (0xffff7a59) };  // playing, outside the scale: orange
}

void ScaleSightProcessor::changeSetting (const char* id, float plainValue)
{
    setParam (params, id, plainValue);
}

juce::AudioProcessorValueTreeState::ParameterLayout ScaleSightProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (makeToggle (passThroughId, "MIDI pass-through", true));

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
    layout.add (makeToggle (followBestId, "Follow best match", true));
    layout.add (makeSetting (octavesId, "Keyboard size", { "1 octave", "2 octaves", "3 octaves", "4 octaves",
                                                           "5 octaves", "6 octaves", "7 octaves" }, 1));
    layout.add (makeNumber (octaveShiftId, "Octave shift", -3, 3, 0, ""));
    layout.add (makeNumber (keyHeightId, "Key height", 110, 300, 120, "px"));
    layout.add (makeNumber (blackKeyLenId, "Black key length", 45, 75, 62, "%"));
    layout.add (makeNumber (scaleStrengthId, "Scale strength", 0, 100, 75, "%"));
    layout.add (makeNumber (suggestStrengthId, "Suggestion strength", 0, 100, 30, "%"));
    layout.add (makeSetting (labelsId, "Key labels", { "Note names", "Scale degrees", "Only C" }, 0));
    layout.add (makeToggle (velocityId, "Velocity shading", true));
    layout.add (makeToggle (hideOnReleaseId, "Hide suggestions when you let go", true));
    layout.add (makeNumber (memoryId, "Scale finder memory", 10, 60, 20, "s"));
    layout.add (makeNumber (zoomId, "Window zoom", 75, 150, 100, "%"));
    layout.add (makeToggle (compactId, "Compact mode", true));
    layout.add (makeToggle (snapId, "Snap to scale", false));
    layout.add (makeToggle (followChordId, "Follow the chord", false));

    // For controller scripts (e.g. a Launchkey screen). Read-only information.
    layout.add (makeInfoParam ("key",       "Key",        24));   // 0 none, 1-12 major-type C..B, 13-24 minor-type C..B
    layout.add (makeInfoParam ("mode",      "Mode",        2));   // 0 none, 1 following best match, 2 chosen by hand
    layout.add (makeInfoParam ("chordRoot", "Chord root", 12));   // 0 none, 1-12 C..B
    layout.add (makeInfoParam ("chordType", "Chord type", 63));   // 0 none, else 1 + index in the chord list
    return layout;
}

ScaleSightProcessor::ScaleSightProcessor()
    // An audio input too: whatever comes in goes straight out (ScaleSight never makes or mutes sound).
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "ScaleSight", createLayout())
{
    passThrough = params.getRawParameterValue (passThroughId);
    for (auto& ch : snappedTo)
        ch.fill (-1);
    loadSavedDefault();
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
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return in.isDisabled() || in == out;   // no input, or the same as the output (audio passes through)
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
void ScaleSightProcessor::handleNoteOn (int note, int velocity) noexcept
{
    keyDown[(size_t) note] = true;
    sustained[(size_t) note] = false;
    notes.noteOn (note, velocity);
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
    for (auto& ch : snappedTo)
        ch.fill (-1);
    for (auto& ch : snappedCount)
        ch.fill (0);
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
    // Audio passes through untouched (the sound comes from your synth); only output channels
    // with no matching input are cleared.
    for (int ch = getTotalNumInputChannels(); ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    if (resetRequested.exchange (false))
        handleAllNotesOff();

    const bool passMidi = passThrough->load (std::memory_order_relaxed) >= 0.5f;
    const auto snapScale = scalesight::PitchClassSet (passMidi ? snapMask.load (std::memory_order_relaxed) : std::uint16_t (0));

    // outMidi keeps its pre-allocated storage across blocks (clear() does not free it).
    // It only grows if a single block carries more than maxMidiBytesPerBlock of MIDI.
    outMidi.clear();

    // 1. incoming MIDI, read straight from the raw bytes (building a juce::MidiMessage could
    //    allocate for long SysEx messages, which isn't allowed on the audio thread)
    //    With "Snap to scale" on, notes outside the scale are moved to the nearest scale note.
    for (const auto meta : midi)
    {
        bool sent = false;

        if (meta.numBytes >= 3)
        {
            const int status  = meta.data[0] & 0xf0;
            const int channel = meta.data[0] & 0x0f;
            const int data1   = meta.data[1] & 0x7f;
            const int data2   = meta.data[2] & 0x7f;

            auto send = [&] (int note)
            {
                if (! passMidi)
                    return;
                const juce::uint8 bytes[3] { meta.data[0], (juce::uint8) note, meta.data[2] };
                outMidi.addEvent (bytes, 3, meta.samplePosition);
            };

            if (status == 0x90 && data2 > 0)
            {
                int note = data1;
                auto& to = snappedTo[(size_t) channel];
                auto& count = snappedCount[(size_t) channel];

                if (to[(size_t) data1] >= 0)                   // played again without a note-off
                {
                    auto& c = count[(size_t) to[(size_t) data1]];
                    if (c > 0) --c;
                    to[(size_t) data1] = -1;
                }

                if (! snapScale.isEmpty())
                {
                    note = scalesight::snapToScale (data1, snapScale);
                    to[(size_t) data1] = (std::int8_t) note;
                    auto& c = count[(size_t) note];
                    if (c < 255) ++c;
                }

                handleNoteOn (note, data2);
                send (note);
                sent = true;
            }
            else if (status == 0x80 || status == 0x90)        // note-on with velocity 0 = note-off
            {
                int note = data1;
                bool release = true;
                auto& to = snappedTo[(size_t) channel];

                if (to[(size_t) data1] >= 0)                   // this key was snapped: end the note it played
                {
                    note = to[(size_t) data1];
                    to[(size_t) data1] = -1;
                    auto& c = snappedCount[(size_t) channel][(size_t) note];
                    if (c > 0) --c;
                    release = (c == 0);                        // another key still plays that note
                }

                if (release)
                {
                    handleNoteOff (note);
                    send (note);
                }
                sent = true;
            }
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

        if (passMidi && ! sent)
            outMidi.addEvent (meta.data, meta.numBytes, meta.samplePosition);
    }

    // 2. notes clicked on ScaleSight's own keyboard
    const auto scope = uiNoteFifo.read (uiNoteFifo.getNumReady());
    auto handleClick = [&] (int index)
    {
        const auto packed = uiNoteData[(size_t) index];
        const int note = packed & 0x7f;
        const bool isOn = (packed & 0x80) != 0;

        if (isOn) handleNoteOn (note, 100);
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

    analysis.setMemorySeconds (setting (memoryId));
    analysis.update (notes, seconds);
    publishInfo();

    // Snap to scale works on the MIDI sent out, so only with pass-through on and a scale shown.
    std::uint16_t mask = 0;
    if (isOn (snapId) && isOn (passThroughId))
        if (const auto scale = currentScale())
            mask = scalesight::scaleNotes (scale->root, scale->type).mask();
    snapMask.store (mask, std::memory_order_relaxed);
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
    return 1 + juce::jlimit (0, 6, choiceIndex (params, octavesId));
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
juce::File ScaleSightProcessor::defaultsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("ScaleSight").getChildFile ("default-settings.xml");
}

bool ScaleSightProcessor::hasSavedDefault()
{
    return defaultsFile().existsAsFile();
}

bool ScaleSightProcessor::isPersonalSetting (const juce::String& id)
{
    // not part of "my default": the scale picked for one song, and read-only info
    for (auto* skip : { scaleRootId, scaleTypeId, octaveShiftId, "key", "mode", "chordRoot", "chordType" })
        if (id == skip)
            return false;
    return true;
}

bool ScaleSightProcessor::saveAsDefault()
{
    juce::XmlElement xml ("ScaleSightDefault");
    xml.setAttribute ("version", 1);
    xml.setAttribute ("width", editorWidth);

    juce::StringArray colourText;
    for (auto c : colours)
        colourText.add (c.toString());
    xml.setAttribute ("colours", colourText.joinIntoString (","));

    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (isPersonalSetting (ranged->getParameterID()))
            {
                auto* e = xml.createNewChildElement ("setting");
                e->setAttribute ("id", ranged->getParameterID());
                e->setAttribute ("value", ranged->convertFrom0to1 (ranged->getValue()));
            }

    const auto file = defaultsFile();
    file.getParentDirectory().createDirectory();
    return xml.writeTo (file);
}

void ScaleSightProcessor::loadSavedDefault()
{
    const auto xml = juce::XmlDocument::parse (defaultsFile());
    if (xml == nullptr || ! xml->hasTagName ("ScaleSightDefault"))
        return;

    editorWidth = xml->getIntAttribute ("width", editorWidth);

    const auto colourText = juce::StringArray::fromTokens (xml->getStringAttribute ("colours"), ",", {});
    for (int i = 0; i < juce::jmin ((int) numColours, colourText.size()); ++i)
        colours[(size_t) i] = juce::Colour::fromString (colourText[i]);

    for (auto* e : xml->getChildWithTagNameIterator ("setting"))
    {
        const auto id = e->getStringAttribute ("id");
        if (isPersonalSetting (id) && params.getParameter (id) != nullptr)
            setParam (params, id.toRawUTF8(), (float) e->getDoubleAttribute ("value"));
    }
}

void ScaleSightProcessor::resetToFactory()
{
    defaultsFile().deleteFile();
    colours = defaultColours();
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (isPersonalSetting (ranged->getParameterID()))
                ranged->setValueNotifyingHost (ranged->getDefaultValue());
    editorWidth = 560;
}

void ScaleSightProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = params.copyState();
    state.setProperty ("stateVersion", 3,            nullptr);

    juce::StringArray colourText;
    for (auto c : colours)
        colourText.add (c.toString());
    state.setProperty ("colours", colourText.joinIntoString (","), nullptr);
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

    colours = defaultColours();
    const auto colourText = juce::StringArray::fromTokens (state.getProperty ("colours").toString(), ",", {});
    for (int i = 0; i < juce::jmin ((int) numColours, colourText.size()); ++i)
        colours[(size_t) i] = juce::Colour::fromString (colourText[i]);

    // Older versions saved some settings under other names.
    auto oldValue = [&] (const char* id) -> std::optional<int>
    {
        const auto child = state.getChildWithProperty ("id", id);
        if (! child.isValid())
            return std::nullopt;
        return (int) child.getProperty ("value", 0);
    };
    const bool hasOctaves = state.getChildWithProperty ("id", octavesId).isValid();
    const bool hasLabels  = state.getChildWithProperty ("id", labelsId).isValid();
    const auto v110Size   = oldValue (legacyKeyboardSizeId);    // 0/1/2/3 = 1/5/6/7 octaves
    const auto v100Range  = oldValue (legacyKeyboardRangeId);   // 0/1/2 = 5/6/7 octaves
    const auto v110Names  = oldValue (legacyAllNamesId);

    params.replaceState (state);

    if (! hasOctaves)
    {
        static constexpr int v110Octaves[] { 1, 5, 6, 7 };
        if (v110Size)
            setParam (params, octavesId, (float) (v110Octaves[juce::jlimit (0, 3, *v110Size)] - 1));
        else if (v100Range)
            setParam (params, octavesId, (float) (4 + juce::jlimit (0, 2, *v100Range)));
    }

    // v1.1.0 showed C's and held notes only, unless "All note names" was ticked.
    if (! hasLabels && v110Names)
        setParam (params, labelsId, *v110Names != 0 ? 0.0f : 2.0f);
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
