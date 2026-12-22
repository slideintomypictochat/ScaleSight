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
    setBlackNoteLengthProportion (0.62f);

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

    const auto base = isBlack ? Theme::blackKey : Theme::whiteKey;

    if (previewTint.contains (pc))
        return base.interpolatedWith (look.suggestion, 0.45f);

    if (! inScale && colourNotes.contains (pc))
        return base.interpolatedWith (look.suggestion, 0.06f + 0.5f * look.suggestStrength);

    // the scale: a soft green tint, plus a line along the bottom (drawMarks)
    if (inScale)
        return base.interpolatedWith (look.scale, (isBlack ? 0.2f : 0.07f) + (isBlack ? 0.2f : 0.14f) * look.scaleStrength
                                                  + (pc == scaleRoot ? 0.1f : 0.0f));
    return base;
}

void KeyboardView::drawLabel (juce::Graphics& g, juce::Rectangle<float> keyArea, int note,
                              bool isBlack, bool isDown, juce::Colour fill) const
{
    const int pc = note % 12;
    const float w = keyArea.getWidth();
    auto bottom = keyArea.withTrimmedBottom (7.0f);   // above the scale line

    // held keys: a bold name tag, and above it where the note goes on the way back home
    if (isDown)
    {
        const juce::String name (scalesight::pitchClassName (note, spelling));
        const float h = juce::jlimit (12.0f, 18.0f, w * (isBlack ? 0.75f : 0.62f));
        const float tagW = juce::jmin (w - 2.0f, juce::jmax (h, (float) juce::GlyphArrangement::getStringWidthInt (Theme::boldFont (h * 0.78f), name) + 8.0f));
        auto tag = bottom.removeFromBottom (h).withSizeKeepingCentre (tagW, h);
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (tag.translated (0.0f, 1.0f), h * 0.5f);
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (tag, h * 0.5f);
        g.setColour (juce::Colour (0xff111111));
        g.setFont (Theme::boldFont (h * 0.78f));
        g.drawFittedText (name, tag.toNearestInt(), juce::Justification::centred, 1, 0.6f);

        if (wayBackTo[(size_t) pc] >= 0)
        {
            const auto text = rightArrow + scalesight::pitchClassName (wayBackTo[(size_t) pc], spelling);
            const float th = h * 0.85f;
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

    juce::String text;
    switch (look.labels)
    {
        case Labels::noteNames:
            text = pc == 0 ? juce::String (scalesight::noteName (note, spelling, getOctaveForMiddleC()))
                           : juce::String (scalesight::pitchClassName (note, spelling));
            break;

        case Labels::scaleDegrees:
            if (degrees[(size_t) pc] > 0)
                text = juce::String (degrees[(size_t) pc]);
            else if (pc == 0 && scale.isEmpty())
                text = scalesight::noteName (note, spelling, getOctaveForMiddleC());
            break;

        case Labels::onlyC:
            if (pc == 0)
                text = scalesight::noteName (note, spelling, getOctaveForMiddleC());
            break;
    }

    if (text.isEmpty())
        return;

    const float fontHeight = juce::jlimit (9.0f, 15.0f, w * (isBlack ? 0.7f : 0.55f));
    auto labelArea = bottom.removeFromBottom (fontHeight * 1.4f).reduced (1.0f, 0.0f);

    const bool tinted = fill != (isBlack ? Theme::blackKey : Theme::whiteKey);
    juce::Colour ink = isBlack ? Theme::keyLabel.brighter (0.15f) : Theme::keyLabel;
    if (tinted)
        ink = fill.getPerceivedBrightness() > 0.55f ? juce::Colour (0xff3a3a3a) : juce::Colour (0xffe0e0e0);

    // notes in the scale: bold and darker; notes outside it: fainter
    const bool inScale = ! scale.isEmpty() && scale.contains (pc);
    if (inScale && ! tinted)
        ink = isBlack ? juce::Colour (0xffeaeaea) : juce::Colour (0xff2a2a2a);
    else if (! scale.isEmpty() && ! tinted)
        ink = ink.withMultipliedAlpha (0.55f);
    const bool strong = inScale || (degrees[(size_t) pc] == 1 && look.labels == Labels::scaleDegrees);
    g.setFont (strong ? Theme::boldFont (fontHeight) : Theme::smallFont().withHeight (fontHeight));
    g.setColour (ink);
    g.drawFittedText (text, labelArea.toNearestInt(), juce::Justification::centredBottom, 1, 0.6f);
}

void KeyboardView::drawMarks (juce::Graphics& g, juce::Rectangle<float> keyArea, int note, bool isBlack, bool isDown) const
{
    const int pc = note % 12;

    // the way back home: a purple bar where outside notes go (instead of the scale line)
    if (! isDown && landingNotes.contains (pc))
    {
        g.setColour (Theme::approach);
        g.fillRoundedRectangle (keyArea.reduced (keyArea.getWidth() * (isBlack ? 0.12f : 0.1f), 0.0f)
                                       .removeFromBottom (8.0f).withTrimmedBottom (2.0f), 2.0f);
    }
    // the scale: a line along the bottom, thicker and brighter on the root
    else if (! isDown && ! scale.isEmpty() && scale.contains (pc))
    {
        const bool root = pc == scaleRoot;
        const float h = root ? 7.0f : 5.0f;
        const float alpha = juce::jlimit (0.25f, 1.0f, 0.3f + 0.7f * look.scaleStrength + (root ? 0.15f : 0.0f));
        g.setColour (look.scale.withAlpha (alpha));
        g.fillRoundedRectangle (keyArea.reduced (keyArea.getWidth() * (isBlack ? 0.16f : 0.14f), 0.0f)
                                       .removeFromBottom (h + 2.0f).withTrimmedBottom (2.0f), 1.5f);
    }

    // a previewed move
    if (previewKeys[(size_t) note])
    {
        juce::Path outline;
        outline.addRoundedRectangle (keyArea.reduced (1.5f).withTrimmedTop (-2.0f), 2.5f);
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
    const float gap = juce::jlimit (1.0f, 2.0f, area.getWidth() * 0.06f);
    auto key = area.withTrimmedRight (gap).withTrimmedBottom (1.0f);

    g.setColour (fill);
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
    g.fillRoundedRectangle (key, 2.5f);
    g.setColour (fill);
    g.fillRoundedRectangle (key.reduced (1.0f), 2.0f);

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
