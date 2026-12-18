#include "ChordDisplay.h"
#include "../Theme.h"

void ChordDisplay::setContent (const juce::String& chordName, const juce::String& noteNames, bool sustain,
                               const juce::String& scaleName, const juce::String& hint, bool dimmed, bool frozen)
{
    if (chordName == chord && noteNames == notes && sustain == sustainDown && scaleName == scale && hint == hintText
         && dimmed == dim && frozen == isFrozen)
        return;

    dim = dimmed;
    isFrozen = frozen;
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

    auto inner = area.withTrimmedBottom ((float) reserve).reduced (18.0f, 12.0f);

    // top row: label + sustain badge
    auto top = inner.removeFromTop (20.0f);
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont());
    g.drawText ("CHORD", top, juce::Justification::centredLeft);

    auto badge = [&] (const juce::String& text, juce::Colour c)
    {
        auto r = top.removeFromRight (72.0f);
        top.removeFromRight (6.0f);
        g.setColour (c.withAlpha (0.18f));
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (c);
        g.drawText (text, r, juce::Justification::centred);
    };
    if (sustainDown)
        badge ("SUSTAIN", Theme::sustain);
    if (isFrozen)
        badge ("FROZEN", Theme::accent);

    // bottom rows: notes, then the shown scale
    auto scaleRow = inner.removeFromBottom (18.0f);
    auto notesRow = inner.removeFromBottom (22.0f);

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
    g.drawText (bottom.joinIntoString (juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  "))), scaleRow,
                juce::Justification::centred, true);

    // the chord name, as large as fits
    const bool none = chord.isEmpty();
    const auto text = none ? juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94")) : chord;   // em dash
    float size = juce::jmin (inner.getHeight() * 0.85f, 96.0f);
    auto font = Theme::boldFont (size);
    while (size > 20.0f && juce::GlyphArrangement::getStringWidth (font, text) > inner.getWidth())
    {
        size -= 4.0f;
        font = Theme::boldFont (size);
    }

    g.setFont (font);
    g.setColour (none ? Theme::textDim.withAlpha (0.6f) : (dim ? Theme::text.withAlpha (0.4f) : Theme::text));
    g.drawText (text, inner, juce::Justification::centred);
}
