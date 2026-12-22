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

    const juce::String rightArrow (juce::CharPointer_UTF8 ("\xe2\x86\x92"));
}

KeyboardView::KeyboardView (juce::MidiKeyboardState& keyboardState)
    : juce::MidiKeyboardComponent (keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setOctaveForMiddleC (5);             // FL Studio numbering
    setScrollButtonsVisible (false);
    setWantsKeyboardFocus (false);       // leave the computer keyboard to FL Studio
    setMouseClickGrabsKeyboardFocus (false);
    setVelocity (0.8f, false);
    setBlackNoteLengthProportion (0.6f);

    // The background shows through the gaps between keys.
    setColour (whiteNoteColourId, Theme::keyGap);
    setColour (blackNoteColourId, Theme::blackKey);
    setColour (keySeparatorLineColourId, Theme::keyGap);
    setColour (textLabelColourId, Theme::keyLabel);
    setColour (shadowColourId, juce::Colours::transparentBlack);
    setColour (upDownButtonBackgroundColourId, Theme::panel);
    setColour (upDownButtonArrowColourId, Theme::textDim);

    wayBackTo.fill (-1);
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

void KeyboardView::setSuggestions (scalesight::PitchClassSet colour, const juce::String& chordName)
{
    target = chordName;

    if (colour != colourNotes)
    {
        colourNotes = colour;
        repaint();
    }
}

void KeyboardView::setWayBack (const std::array<int, 12>& wayBack, const juce::String& homeName)
{
    homeChord = homeName;
    if (wayBack == wayBackTo)
        return;

    wayBackTo = wayBack;
    landingNotes = {};
    for (int to : wayBackTo)
        if (to >= 0)
            landingNotes.add (to);
    repaint();
}

void KeyboardView::setPreview (const std::bitset<128>& keys, scalesight::PitchClassSet outside)
{
    if (keys == previewKeys && outside == previewTint)
        return;

    previewKeys = keys;
    previewTint = outside;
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

    const auto bright = isBlack ? Theme::blackKey : Theme::whiteKey;
    const auto dim = isBlack ? Theme::blackKeyDim : Theme::whiteKeyDim;

    // yellow: notes that sound good over the chord, and a previewed move's outside notes
    const bool yellow = previewTint.contains (pc) || (! inScale && colourNotes.contains (pc));
    if (yellow)
    {
        const float amount = previewTint.contains (pc) ? 0.6f : 0.35f + 0.6f * look.suggestStrength;
        return (isBlack ? dim : bright).interpolatedWith (look.suggestion, juce::jlimit (0.0f, 0.9f, amount));
    }

    // the scale stays bright; everything else is dimmed (by the scale strength)
    if (! hasScale || inScale)
        return bright;
    return bright.interpolatedWith (dim, juce::jlimit (0.2f, 1.0f, 0.35f + 0.65f * look.scaleStrength));
}

void KeyboardView::drawLabel (juce::Graphics& g, juce::Rectangle<float> keyArea, int note,
                              bool isBlack, bool isDown, juce::Colour fill) const
{
    const int pc = note % 12;
    const float w = keyArea.getWidth();
    auto bottom = keyArea.withTrimmedBottom (isBlack ? 5.0f : 7.0f);
    const float fontHeight = juce::jlimit (9.0f, 14.0f, w * (isBlack ? 0.6f : 0.42f));

    // held keys: the name in bold white, and above it where the note goes on the way back home
    if (isDown)
    {
        auto nameArea = bottom.removeFromBottom (fontHeight * 1.3f);
        g.setColour (juce::Colours::white);
        g.setFont (Theme::boldFont (fontHeight * 1.05f));
        g.drawFittedText (scalesight::pitchClassName (note, spelling), nameArea.toNearestInt(),
                          juce::Justification::centredBottom, 1, 0.6f);

        if (wayBackTo[(size_t) pc] >= 0)
        {
            const auto text = rightArrow + scalesight::pitchClassName (wayBackTo[(size_t) pc], spelling);
            const float th = fontHeight * 1.2f;
            const float tw = juce::jmin (w - 2.0f, (float) juce::GlyphArrangement::getStringWidthInt (Theme::boldFont (th * 0.75f), text) + 8.0f);
            auto backTag = bottom.withTrimmedBottom (3.0f).removeFromBottom (th).withSizeKeepingCentre (tw, th);
            g.setColour (Theme::approach);
            g.fillRoundedRectangle (backTag, th * 0.5f);
            g.setColour (juce::Colour (0xff140c22));
            g.setFont (Theme::boldFont (th * 0.75f));
            g.drawFittedText (text, backTag.toNearestInt(), juce::Justification::centred, 1, 0.6f);
        }
        return;
    }

    // only the scale (and yellow keys) get labels, so they're what you read
    const bool hasScale = ! scale.isEmpty();
    const bool inScale = hasScale && scale.contains (pc);
    const bool yellow = previewTint.contains (pc) || (! inScale && colourNotes.contains (pc));
    if (hasScale && ! inScale && ! yellow)
        return;

    juce::String text;
    switch (look.labels)
    {
        case Labels::noteNames:
            text = (pc == 0 && ! isBlack) ? juce::String (scalesight::noteName (note, spelling, getOctaveForMiddleC()))
                                          : juce::String (scalesight::pitchClassName (note, spelling));
            break;

        case Labels::scaleDegrees:
            if (degrees[(size_t) pc] > 0)
                text = juce::String (degrees[(size_t) pc]);
            else if (yellow || ! hasScale)
                text = scalesight::pitchClassName (note, spelling);
            break;

        case Labels::onlyC:
            if (pc == 0)
                text = scalesight::noteName (note, spelling, getOctaveForMiddleC());
            break;
    }

    if (text.isEmpty())
        return;

    auto labelArea = bottom.removeFromBottom (fontHeight * 1.3f).reduced (1.0f, 0.0f);
    const auto ink = fill.getPerceivedBrightness() > 0.5f ? Theme::keyLabel : juce::Colour (0xffeef1f4);
    g.setFont (Theme::boldFont (fontHeight));
    g.setColour (ink);
    g.drawFittedText (text, labelArea.toNearestInt(), juce::Justification::centredBottom, 1, 0.6f);
}

void KeyboardView::drawMarks (juce::Graphics& g, juce::Rectangle<float> keyArea, int note, bool isBlack, bool isDown) const
{
    const int pc = note % 12;

    // the way back home: a purple bar where outside notes go
    if (! isDown && landingNotes.contains (pc))
    {
        g.setColour (Theme::approach);
        g.fillRoundedRectangle (keyArea.reduced (keyArea.getWidth() * (isBlack ? 0.12f : 0.1f), 0.0f)
                                       .removeFromBottom (6.0f).withTrimmedBottom (1.0f), 2.0f);
    }

    // a previewed move
    if (previewKeys[(size_t) note])
    {
        juce::Path outline;
        outline.addRoundedRectangle (keyArea.reduced (2.0f).withTrimmedTop (-2.0f), 2.0f);
        juce::Path dashed;
        const float dashes[] { 4.0f, 3.0f };
        juce::PathStrokeType (2.0f).createDashedStroke (dashed, outline, dashes, 2);
        g.setColour (look.suggestion);
        g.fillPath (dashed);
    }
}

void KeyboardView::drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                                  bool isDown, bool, juce::Colour, juce::Colour)
{
    const auto fill = fillFor (note, isDown, false);
    auto key = area.withTrimmedRight (1.0f);

    g.setGradientFill (juce::ColourGradient::vertical (fill.darker (0.1f), key.getY(), fill.brighter (0.03f), key.getBottom()));
    g.fillRoundedRectangle (key.withTrimmedTop (-3.0f), 2.0f);   // square top, rounded bottom

    drawMarks (g, key, note, false, isDown);
    drawLabel (g, key, note, false, isDown, fill);
}

void KeyboardView::drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                                  bool isDown, bool, juce::Colour)
{
    const auto fill = fillFor (note, isDown, true);
    auto key = area.withTrimmedTop (-3.0f);

    g.setColour (Theme::blackKeyEdge);
    g.fillRoundedRectangle (key, 2.0f);
    g.setGradientFill (juce::ColourGradient::vertical (fill, key.getY(), fill.brighter (0.12f), key.getBottom()));
    g.fillRoundedRectangle (key.reduced (1.0f, 0.0f).withTrimmedBottom (1.0f), 1.5f);

    drawMarks (g, area, note, true, isDown);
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
    if (wayBackTo[(size_t) pc] >= 0)
        text << ". On the way back home, goes to " << scalesight::pitchClassName (wayBackTo[(size_t) pc], spelling);
    if (landingNotes.contains (pc) && homeChord.isNotEmpty())
        text << ". Way back home to " << homeChord << " lands here";

    return text;
}
