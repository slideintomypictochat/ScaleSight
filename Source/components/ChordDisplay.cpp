#include "ChordDisplay.h"
#include "../Theme.h"

void ChordDisplay::setContent (const juce::String& chordName, const juce::String& noteNames, bool sustain,
                               const juce::String& scaleName, const juce::String& hint)
{
    if (chordName == chord && noteNames == notes && sustain == sustainDown && scaleName == scale && hint == hintText)
        return;

    hintText = hint;
    chord = chordName;
    notes = noteNames;
    sustainDown = sustain;
    scale = scaleName;
    repaint();
}

void ChordDisplay::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    g.setColour (Theme::panel);
    g.fillRoundedRectangle (area, 10.0f);

    auto inner = area.reduced (18.0f, 12.0f);

    // top row: label + sustain badge
    auto top = inner.removeFromTop (20.0f);
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont());
    g.drawText ("CHORD", top, juce::Justification::centredLeft);

    if (sustainDown)
    {
        auto badge = top.removeFromRight (72.0f);
        g.setColour (Theme::sustain.withAlpha (0.18f));
        g.fillRoundedRectangle (badge, 9.0f);
        g.setColour (Theme::sustain);
        g.drawText ("SUSTAIN", badge, juce::Justification::centred);
    }

    // bottom rows: notes, then the shown scale
    auto scaleRow = inner.removeFromBottom (20.0f);
    auto notesRow = inner.removeFromBottom (24.0f);

    g.setFont (Theme::bodyFont());
    g.setColour (notes.isEmpty() ? Theme::textDim : Theme::text);
    g.drawText (notes.isEmpty() ? juce::String ("Play something...") : notes, notesRow, juce::Justification::centred);

    g.setFont (Theme::smallFont());
    g.setColour (Theme::textDim);
    juce::StringArray bottom;
    if (scale.isNotEmpty())
        bottom.add ("Showing: " + scale);
    if (hintText.isNotEmpty())
        bottom.add (hintText);
    g.drawText (bottom.joinIntoString ("     "), scaleRow, juce::Justification::centred, true);

    // the chord name, as large as fits
    const bool none = chord.isEmpty();
    const auto text = none ? juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94")) : chord;   // em dash
    float size = juce::jmin (inner.getHeight() * 0.8f, 96.0f);
    auto font = Theme::boldFont (size);
    while (size > 20.0f && juce::GlyphArrangement::getStringWidth (font, text) > inner.getWidth())
    {
        size -= 4.0f;
        font = Theme::boldFont (size);
    }

    g.setFont (font);
    g.setColour (none ? Theme::textDim.withAlpha (0.6f) : Theme::text);
    g.drawText (text, inner, juce::Justification::centred);
}
