#include "KeyboardView.h"
#include "../Theme.h"

namespace
{
    bool isBlackKey (int note)
    {
        return juce::MidiMessage::isMidiNoteBlack (note);
    }

    int countWhiteKeys (int from, int to)
    {
        int n = 0;
        for (int i = from; i <= to; ++i)
            if (! isBlackKey (i))
                ++n;
        return n;
    }

    const char* degreeNames[] { "", "1st (root)", "2nd", "3rd", "4th", "5th", "6th", "7th" };
}

KeyboardView::KeyboardView (juce::MidiKeyboardState& keyboardState)
    : juce::MidiKeyboardComponent (keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setOctaveForMiddleC (5);             // FL Studio numbering
    setScrollButtonsVisible (false);
    setWantsKeyboardFocus (false);       // leave the computer keyboard to FL Studio
    setMouseClickGrabsKeyboardFocus (false);
    setVelocity (0.8f, false);
    setBlackNoteLengthProportion (0.62f);

    // The background shows through the gaps between keys.
    setColour (whiteNoteColourId, Theme::keyGap);
    setColour (blackNoteColourId, Theme::blackKey);
    setColour (keySeparatorLineColourId, Theme::keyGap);
    setColour (textLabelColourId, Theme::keyLabel);
    setColour (shadowColourId, juce::Colours::transparentBlack);
    setColour (upDownButtonBackgroundColourId, Theme::panel);
    setColour (upDownButtonArrowColourId, Theme::textDim);

    setRange (36, 96);
}

void KeyboardView::setLook (const Look& l)
{
    if (l != look)
    {
        look = l;
        repaint();
    }
}

void KeyboardView::setScale (scalesight::PitchClassSet notes, int root, const std::array<int, 12>& newDegrees,
                             const juce::String& name)
{
    const int newRoot = notes.isEmpty() ? -1 : root;
    if (notes == scale && newRoot == scaleRoot && newDegrees == degrees && name == scaleName)
        return;

    scale = notes;
    scaleRoot = newRoot;
    degrees = newDegrees;
    scaleName = name;
    repaint();
}

void KeyboardView::setSuggestions (scalesight::PitchClassSet colour, scalesight::PitchClassSet approach,
                                   const juce::String& targetChord, const juce::String& leadInChord)
{
    target = targetChord;
    leadIn = leadInChord;

    if (colour == colourNotes && approach == approachNotes)
        return;

    colourNotes = colour;
    approachNotes = approach;
    repaint();
}

void KeyboardView::setVelocities (const std::array<std::uint8_t, 128>& v)
{
    if (v != velocities)
    {
        velocities = v;
        if (look.velocityShading)
            repaint();
    }
}

void KeyboardView::setSpelling (scalesight::Spelling s)
{
    if (s != spelling)
    {
        spelling = s;
        repaint();
    }
}

void KeyboardView::setRange (int lowestNote, int highestNote)
{
    lowestNote = juce::jlimit (0, 127, lowestNote);
    highestNote = juce::jlimit (lowestNote, 127, highestNote);

    if (lowestNote == lowest && highestNote == highest)
        return;

    lowest = lowestNote;
    highest = highestNote;
    setAvailableRange (lowest, highest);
    fitKeys();
}

void KeyboardView::setBlackKeyLength (float proportion)
{
    proportion = juce::jlimit (0.45f, 0.75f, proportion);
    if (! juce::approximatelyEqual (proportion, getBlackNoteLengthProportion()))
        setBlackNoteLengthProportion (proportion);
}

void KeyboardView::resized()
{
    fitKeys();
    juce::MidiKeyboardComponent::resized();
}

void KeyboardView::fitKeys()
{
    const int whites = countWhiteKeys (lowest, highest);
    if (whites > 0 && getWidth() > 0)
        setKeyWidth ((float) getWidth() / (float) whites);
    setLowestVisibleKey (lowest);
}

juce::Colour KeyboardView::fillFor (int note, bool isDown, bool isBlack) const
{
    const int pc = note % 12;
    const bool hasScale = ! scale.isEmpty();
    const bool inScale = hasScale && scale.contains (pc);

    if (isDown)
    {
        const auto c = (hasScale && ! inScale) ? look.outside : look.playing;
        if (! look.velocityShading)
            return c;

        // soft notes darker, hard notes full colour
        const float v = velocities[(size_t) note] > 0 ? (float) velocities[(size_t) note] / 127.0f : 0.8f;
        return juce::Colour (0xff101010).interpolatedWith (c, 0.55f + 0.45f * v);
    }

    const auto base = isBlack ? Theme::blackKey : Theme::whiteKey;

    if (! inScale && colourNotes.contains (pc))
        return base.interpolatedWith (look.suggestion, 0.06f + 0.5f * look.suggestStrength);

    if (! inScale)
        return base;

    float amount = 0.15f + 0.7f * look.scaleStrength + (pc == scaleRoot ? 0.12f : 0.0f);
    return base.interpolatedWith (look.scale, juce::jlimit (0.0f, 1.0f, amount));
}

void KeyboardView::drawLabel (juce::Graphics& g, juce::Rectangle<float> keyArea, int note,
                              bool isBlack, bool isDown, juce::Colour fill) const
{
    const int pc = note % 12;
    const bool tinted = fill != (isBlack ? Theme::blackKey : Theme::whiteKey);

    juce::String text;
    switch (look.labels)
    {
        case Labels::noteNames:
            text = pc == 0 ? juce::String (scalesight::noteName (note, spelling, getOctaveForMiddleC()))
                           : juce::String (scalesight::pitchClassName (note, spelling));
            break;

        case Labels::scaleDegrees:
            if (isDown && degrees[(size_t) pc] == 0)
                text = scalesight::pitchClassName (note, spelling);
            else if (degrees[(size_t) pc] > 0)
                text = juce::String (degrees[(size_t) pc]);
            else if (pc == 0 && scale.isEmpty())
                text = scalesight::noteName (note, spelling, getOctaveForMiddleC());
            break;

        case Labels::onlyC:
            if (isDown)
                text = scalesight::pitchClassName (note, spelling);
            else if (pc == 0)
                text = scalesight::noteName (note, spelling, getOctaveForMiddleC());
            break;
    }

    if (text.isEmpty())
        return;

    const float w = keyArea.getWidth();
    const float fontHeight = juce::jlimit (7.0f, 14.0f, w * (isBlack ? 0.6f : 0.45f));
    auto labelArea = keyArea.removeFromBottom (fontHeight * 1.6f).reduced (1.0f, 2.0f);

    juce::Colour ink = Theme::keyLabel;
    if (isDown || tinted)
        ink = fill.getPerceivedBrightness() > 0.55f ? juce::Colour (0xff1c1c1c) : juce::Colour (0xfff0f0f0);
    else if (isBlack)
        ink = Theme::keyLabel.brighter (0.15f);

    g.setFont (isDown || (degrees[(size_t) pc] == 1 && look.labels == Labels::scaleDegrees)
                   ? Theme::boldFont (fontHeight) : Theme::smallFont().withHeight (fontHeight));
    g.setColour (ink);
    g.drawFittedText (text, labelArea.toNearestInt(), juce::Justification::centredBottom, 1, 0.6f);
}

void KeyboardView::drawApproachBar (juce::Graphics& g, juce::Rectangle<float> keyArea, int note) const
{
    if (! approachNotes.contains (note % 12))
        return;

    const float h = juce::jlimit (4.0f, 7.0f, keyArea.getHeight() * 0.04f);
    g.setColour (Theme::approach);
    g.fillRoundedRectangle (keyArea.reduced (keyArea.getWidth() * 0.18f, 0.0f).withHeight (h).translated (0.0f, 3.0f), 2.0f);
}

void KeyboardView::drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                                  bool isDown, bool, juce::Colour, juce::Colour)
{
    const auto fill = fillFor (note, isDown, false);
    const float gap = juce::jlimit (1.0f, 2.0f, area.getWidth() * 0.06f);
    auto key = area.withTrimmedRight (gap).withTrimmedBottom (1.0f);

    g.setColour (fill);
    g.fillRoundedRectangle (key.withTrimmedTop (-3.0f), 2.0f);   // square top, rounded bottom

    drawApproachBar (g, key, note);
    drawLabel (g, key, note, false, isDown, fill);
}

void KeyboardView::drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                                  bool isDown, bool, juce::Colour)
{
    const auto fill = fillFor (note, isDown, true);
    auto key = area.withTrimmedTop (-3.0f);

    g.setColour (Theme::blackKeyEdge);
    g.fillRoundedRectangle (key, 2.5f);
    g.setColour (fill);
    g.fillRoundedRectangle (key.reduced (1.0f), 2.0f);

    drawApproachBar (g, area, note);
    drawLabel (g, area, note, true, isDown, fill);
}

juce::String KeyboardView::getWhiteNoteText (int)
{
    return {};   // labels are drawn by drawLabel
}

juce::String KeyboardView::getTooltip()
{
    const auto note = getNoteAndVelocityAtPosition (getMouseXYRelative().toFloat()).note;
    if (note < 0)
        return {};

    const int pc = note % 12;
    juce::String text (scalesight::noteName (note, spelling, getOctaveForMiddleC()));

    if (! scale.isEmpty())
    {
        if (scale.contains (pc))
            text << ": " << degreeNames[juce::jlimit (0, 7, degrees[(size_t) pc])] << " of " << scaleName;
        else
            text << ": not in " << scaleName;
    }

    if (colourNotes.contains (pc) && target.isNotEmpty())
        text << ". Sounds good over " << target;
    if (approachNotes.contains (pc) && leadIn.isNotEmpty())
        text << ". Part of " << leadIn << ", which leads into " << target;

    return text;
}
