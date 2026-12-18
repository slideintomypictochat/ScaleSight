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

    setColour (whiteNoteColourId, Theme::whiteKey);
    setColour (blackNoteColourId, Theme::blackKey);
    setColour (keySeparatorLineColourId, Theme::keyLine);
    setColour (textLabelColourId, juce::Colour (0xff5b6574));
    setColour (shadowColourId, juce::Colours::transparentBlack);
    setColour (upDownButtonBackgroundColourId, Theme::panel);
    setColour (upDownButtonArrowColourId, Theme::textDim);

    setOctaves (6);
}

void KeyboardView::setScale (scalesight::PitchClassSet notes, int root)
{
    if (notes == scale && root == scaleRoot)
        return;

    scale = notes;
    scaleRoot = notes.isEmpty() ? -1 : root;
    repaint();
}

void KeyboardView::setSuggestions (scalesight::PitchClassSet colour, scalesight::PitchClassSet approach)
{
    if (colour == colourNotes && approach == approachNotes)
        return;

    colourNotes = colour;
    approachNotes = approach;
    repaint();
}

void KeyboardView::setShowAllNames (bool show)
{
    if (show != showAllNames)
    {
        showAllNames = show;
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

void KeyboardView::setOctaves (int octaves)
{
    octaves = octaves <= 1 ? 1 : juce::jlimit (5, 7, octaves);

    // 1: C5..B5 (12 keys)
    // 5: C3..C8 (61 keys)   6: C2..C8 (73)   7: C1..C8 (85), with FL's middle C = C5.
    const int newLowest = octaves == 1 ? 60 : 60 - 12 * (octaves == 5 ? 2 : octaves == 6 ? 3 : 4);
    const int newHighest = octaves == 1 ? 71 : newLowest + 12 * octaves;

    if (newLowest == lowest && newHighest == highest)
        return;

    lowest = newLowest;
    highest = newHighest;
    setAvailableRange (lowest, highest);
    fitKeys();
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
        return (hasScale && ! inScale) ? Theme::outOfScale : Theme::accent;

    const auto base = isBlack ? Theme::blackKey : Theme::whiteKey;

    if (! inScale && colourNotes.contains (pc))
        return base.interpolatedWith (Theme::colourNote, isBlack ? 0.85f : 0.75f);

    if (! inScale)
        return base;

    const float amount = (pc == scaleRoot) ? (isBlack ? 0.75f : 0.6f) : (isBlack ? 0.45f : 0.38f);
    return base.interpolatedWith (Theme::scaleTint, amount);
}

void KeyboardView::drawLabel (juce::Graphics& g, juce::Rectangle<float> keyArea, int note,
                              bool isBlack, bool isDown) const
{
    const int pc = note % 12;
    const bool isRoot = ! scale.isEmpty() && pc == scaleRoot;
    if (! isDown && ! isRoot && ! showAllNames)
        return;

    const float w = keyArea.getWidth();
    const float fontHeight = juce::jlimit (8.0f, 18.0f, w * (isBlack ? 0.62f : 0.5f));
    auto labelArea = keyArea.removeFromBottom (fontHeight * 1.7f).reduced (1.0f, 2.0f);

    // dark text on light keys (white, or tinted yellow/green); white text on dark keys
    const bool lightKey = isDown ? ! isBlack : (! isBlack || colourNotes.contains (pc));
    const auto ink = lightKey ? Theme::background : juce::Colours::white;

    if (! isDown && isRoot)
    {
        // the scale's root: a small dot (above the name when names are shown)
        const float d = juce::jlimit (4.0f, 8.0f, w * 0.3f);
        auto dotArea = showAllNames ? labelArea.translated (0.0f, -fontHeight * 1.2f) : labelArea;
        g.setColour (isBlack ? juce::Colours::white.withAlpha (0.85f) : Theme::background.withAlpha (0.65f));
        g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (dotArea.getCentre()));
        if (! showAllNames)
            return;
    }

    // On a C, show the octave too ("C5"), as the plain keyboard does.
    const auto text = pc == 0 ? juce::String (scalesight::noteName (note, spelling, getOctaveForMiddleC()))
                              : juce::String (scalesight::pitchClassName (note, spelling));

    g.setFont (Theme::boldFont (fontHeight));
    g.setColour (isDown || isRoot ? ink : ink.withAlpha (0.6f));
    g.drawFittedText (text, labelArea.toNearestInt(), juce::Justification::centredBottom, 1, 0.6f);
}

void KeyboardView::drawApproachBar (juce::Graphics& g, juce::Rectangle<float> keyArea, int note) const
{
    if (! approachNotes.contains (note % 12))
        return;

    const float h = juce::jlimit (5.0f, 9.0f, keyArea.getHeight() * 0.06f);
    g.setColour (Theme::approach);
    g.fillRoundedRectangle (keyArea.reduced (keyArea.getWidth() * 0.12f, 0.0f).withHeight (h).translated (0.0f, 2.0f), 2.0f);
}

void KeyboardView::drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                                  bool isDown, bool, juce::Colour lineColour, juce::Colour textColour)
{
    g.setColour (fillFor (note, isDown, false));
    g.fillRect (area);

    g.setColour (lineColour);
    g.fillRect (area.withWidth (1.0f).withX (area.getRight() - 1.0f));

    // octave label on every C (when the C isn't showing a held-note name, or all names)
    if (note % 12 == 0 && ! isDown && ! showAllNames)
    {
        const float fontHeight = juce::jlimit (8.0f, 12.0f, area.getWidth() * 0.45f);
        g.setColour (textColour);
        g.setFont (Theme::smallFont().withHeight (fontHeight));
        const bool isRoot = ! scale.isEmpty() && scaleRoot == 0;
        auto textArea = area.withTrimmedBottom (isRoot ? fontHeight * 1.7f : 2.0f).reduced (1.0f, 2.0f);
        g.drawFittedText (getWhiteNoteText (note), textArea.toNearestInt(), juce::Justification::centredBottom, 1, 0.7f);
    }

    drawApproachBar (g, area, note);
    drawLabel (g, area, note, false, isDown);
}

void KeyboardView::drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                                  bool isDown, bool, juce::Colour)
{
    g.setColour (fillFor (note, isDown, true));
    g.fillRoundedRectangle (area.withTrimmedTop (-3.0f), 2.5f);

    if (! isDown)
    {
        // a little shine, so black keys read as keys
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (area.reduced (area.getWidth() * 0.18f, 0.0f).withTrimmedBottom (area.getHeight() * 0.15f));
    }

    drawApproachBar (g, area, note);
    drawLabel (g, area, note, true, isDown);
}

juce::String KeyboardView::getWhiteNoteText (int note)
{
    if (note % 12 != 0)
        return {};
    return juce::String (scalesight::noteName (note, spelling, getOctaveForMiddleC()));
}
