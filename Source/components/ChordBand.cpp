#include "ChordBand.h"
#include "../Theme.h"

namespace
{
    const juce::String swapGlyph (juce::CharPointer_UTF8 ("\xe2\x87\x85"));     // ⇅
    const juce::String downArrow (juce::CharPointer_UTF8 (" \xe2\x96\xbe"));    // ▾
    const juce::String dash (juce::CharPointer_UTF8 ("\xe2\x80\x94"));
}

ChordBand::ChordBand() {}

void ChordBand::setContent (const Content& n)
{
    if (n == c)
        return;
    c = n;
    resized();
    repaint();
}

juce::Rectangle<float> ChordBand::box() const
{
    return getLocalBounds().toFloat().reduced (12.0f, 9.0f);
}

void ChordBand::resized()
{
    const auto b = box().toNearestInt();
    homeArea = b.withTrimmedLeft (b.getWidth() * 70 / 100).reduced (6, 4);
    swapArea = {};
}

void ChordBand::paint (juce::Graphics& g)
{
    g.fillAll (Theme::band);

    const auto b = box();
    // soft blue glow, then the box
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (Theme::accent.withAlpha (0.07f * (float) (4 - i)));
        g.drawRoundedRectangle (b.expanded ((float) i * 1.5f), 12.0f + (float) i, 2.0f);
    }
    g.setColour (Theme::boxFill);
    g.fillRoundedRectangle (b, 12.0f);
    g.setColour (c.frozen ? Theme::accent : Theme::boxEdge);
    g.drawRoundedRectangle (b.reduced (0.75f), 12.0f, 1.5f);

    auto inner = b.reduced (14.0f, 8.0f);
    const float side = inner.getWidth() * 0.29f;
    auto left = inner.removeFromLeft (side).toNearestInt();
    auto right = inner.removeFromRight (side).toNearestInt();
    auto centre = inner.toNearestInt();

    g.setColour (juce::Colour (0xff262c33));
    g.fillRect (centre.getX(), centre.getY() + 4, 1, centre.getHeight() - 8);
    g.fillRect (centre.getRight() - 1, centre.getY() + 4, 1, centre.getHeight() - 8);

    auto label = [&] (juce::Rectangle<int>& area, const juce::String& text, juce::Justification j)
    {
        g.setColour (juce::Colour (0xff6f7a87));
        g.setFont (Theme::smallFont().withHeight (11.0f));
        g.drawText (text, area.removeFromTop (14), j, true);
    };

    // left: notes and the chords before
    {
        auto a = left.withSizeKeepingCentre (left.getWidth(), 62);
        label (a, c.sustain ? "Notes  (sustain)" : "Notes", juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xffd5dde7));
        g.setFont (Theme::boldFont (13.5f));
        g.drawText (c.notes.isNotEmpty() ? c.notes : dash, a.removeFromTop (17), juce::Justification::centredLeft, true);
        a.removeFromTop (2);
        label (a, "Before", juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff8d99a7));
        g.setFont (Theme::smallFont().withHeight (13.0f));
        g.drawText (c.before.isNotEmpty() ? c.before : dash, a.removeFromTop (17), juce::Justification::centredLeft, true);
    }

    // centre: chord, then tag + scale + % + swap
    {
        auto a = centre.reduced (8, 0);
        auto chordArea = a.removeFromTop (a.getHeight() * 58 / 100);
        g.setColour (c.chord.isEmpty() ? Theme::textDim : (c.dimmed ? Theme::chordText.withAlpha (0.55f) : Theme::chordText));
        g.setFont (Theme::boldFont (30.0f));
        g.drawFittedText (c.chord.isNotEmpty() ? c.chord : dash, chordArea, juce::Justification::centredBottom, 1, 0.6f);

        // one centred line: [TAG]  G# Minor 92%  ⇅
        const auto tagFont = Theme::smallFont().withHeight (10.0f);
        const auto scaleFont = Theme::smallFont().withHeight (13.0f);
        const auto pctFont = Theme::boldFont (13.0f);
        const juce::String pct = c.percent >= 0 ? juce::String (c.percent) + "%" : juce::String();
        int tagW = c.tag.isNotEmpty() ? juce::GlyphArrangement::getStringWidthInt (tagFont, c.tag) + 10 : 0;
        const int scaleW = juce::GlyphArrangement::getStringWidthInt (scaleFont, c.scale);
        const int pctW = pct.isNotEmpty() ? juce::GlyphArrangement::getStringWidthInt (pctFont, pct) + 6 : 0;
        const int swapW = c.canSwap ? 20 : 0;
        const int total = tagW + (tagW > 0 ? 8 : 0) + scaleW + pctW + swapW;
        if (total > a.getWidth())   // no room: drop the tag
            tagW = 0;
        auto line = a.removeFromTop (22).withSizeKeepingCentre (juce::jmin (a.getWidth(), tagW + (tagW > 0 ? 8 : 0) + scaleW + pctW + swapW), 22);

        if (tagW > 0)
        {
            auto t = line.removeFromLeft (tagW).withSizeKeepingCentre (tagW, 14).toFloat();
            g.setColour (juce::Colour (0xff3a424c));
            g.drawRoundedRectangle (t, 2.0f, 1.0f);
            g.setColour (juce::Colour (0xff7f8a97));
            g.setFont (tagFont);
            g.drawText (c.tag, t, juce::Justification::centred);
            line.removeFromLeft (8);
        }
        g.setColour (juce::Colour (0xffc8d2de));
        g.setFont (scaleFont);
        g.drawText (c.scale, line.removeFromLeft (scaleW + 1), juce::Justification::centredLeft, true);
        if (pctW > 0)
        {
            g.setColour (Theme::accent);
            g.setFont (pctFont);
            g.drawText (pct, line.removeFromLeft (pctW), juce::Justification::centredRight, false);
        }
        if (c.canSwap)
        {
            swapArea = line.removeFromLeft (swapW);
            g.setColour (hover == 2 ? Theme::text : juce::Colour (0xff7f8a97));
            g.setFont (Theme::boldFont (14.0f));
            g.drawText (swapGlyph, swapArea, juce::Justification::centred);
        }
        else
            swapArea = {};
    }

    // right: home
    {
        auto a = right.withSizeKeepingCentre (right.getWidth(), 62);
        label (a, "Home" + downArrow, juce::Justification::centredRight);
        g.setColour (hover == 1 ? Theme::scaleTint.brighter (0.2f) : Theme::scaleTint);
        g.setFont (Theme::boldFont (21.0f));
        g.drawFittedText (c.home.isNotEmpty() ? c.home : dash, a.removeFromTop (26), juce::Justification::centredRight, 1, 0.7f);
        g.setColour (juce::Colour (0xff6f7a87));
        g.setFont (Theme::smallFont().withHeight (11.0f));
        g.drawText (c.homeHint, a.removeFromTop (16), juce::Justification::centredRight, true);
    }
}

void ChordBand::mouseMove (const juce::MouseEvent& e)
{
    const int h = homeArea.contains (e.getPosition()) ? 1 : (swapArea.contains (e.getPosition()) ? 2 : 0);
    if (h != hover)
    {
        hover = h;
        setTooltip (h == 1 ? "Home: the chord you keep coming back to. Click to pick it yourself."
                  : h == 2 ? "Swap to the relative scale (same notes, the other home note)." : "");
        setMouseCursor (h != 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void ChordBand::mouseExit (const juce::MouseEvent&)
{
    hover = 0;
    repaint();
}

void ChordBand::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mouseWasClicked())
        return;
    if (homeArea.contains (e.getPosition()) && onHome)
        onHome (localAreaToGlobal (homeArea));
    else if (swapArea.contains (e.getPosition()) && onSwap)
        onSwap();
}
