#include "ScaleModes.h"
#include "../Theme.h"

namespace
{
    const char* buttonNames[] { "Auto", "Follow Chord", "Manual" };
    const char* tips[] {
        "Auto: the scale that best fits what you've played. Click the name under it for the top 5.",
        "Follow Chord: the bright keys change to a scale that suits each chord as you play it "
        "(e.g. Fmaj7 -> F Lydian), for songs that don't stay in one scale.",
        "Manual: keep one key. Click the name under it to pick the key."
    };
    const juce::String downArrow (juce::CharPointer_UTF8 (" \xe2\x96\xbe"));
}

ScaleModes::ScaleModes()
{
    setRepaintsOnMouseActivity (true);
}

void ScaleModes::setState (Mode m, const juce::String& autoScale, int autoPercent, const juce::String& manualScale)
{
    if (m == mode && autoScale == autoName && autoPercent == autoPct && manualScale == manualName)
        return;
    mode = m;
    autoName = autoScale;
    autoPct = autoPercent;
    manualName = manualScale;
    repaint();
}

juce::Rectangle<int> ScaleModes::column (int i) const
{
    const int w = getWidth() / 3;
    return { i * w, 0, i == 2 ? getWidth() - 2 * w : w, getHeight() };
}

juce::Rectangle<int> ScaleModes::buttonArea (int i) const
{
    return column (i).removeFromTop (24).withSizeKeepingCentre (100, 22);
}

juce::Rectangle<int> ScaleModes::underArea (int i) const
{
    return column (i).removeFromBottom (24).reduced (6, 2);
}

int ScaleModes::hitColumn (juce::Point<int> p, bool& onUnder) const
{
    for (int i = 0; i < 3; ++i)
        if (column (i).contains (p))
        {
            onUnder = i != 1 && underArea (i).contains (p);
            return i;
        }
    onUnder = false;
    return -1;
}

void ScaleModes::drawIcon (juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c) const
{
    g.setColour (c);
    const float s = r.getHeight();
    const float x = r.getCentreX() - s * 0.5f, y = r.getY();
    auto at = [&] (float fx, float fy) { return juce::Point<float> (x + fx * s, y + fy * s); };

    if (i == 0)   // two notes
    {
        g.fillEllipse (juce::Rectangle<float> (s * 0.26f, s * 0.2f).withCentre (at (0.36f, 0.76f)));
        g.fillEllipse (juce::Rectangle<float> (s * 0.22f, s * 0.17f).withCentre (at (0.74f, 0.82f)));
        g.fillRect (juce::Rectangle<float> (at (0.44f, 0.14f), at (0.5f, 0.76f)));
        juce::Path flag;
        flag.addQuadrilateral (at (0.44f, 0.14f).x, at (0.44f, 0.14f).y, at (0.78f, 0.26f).x, at (0.78f, 0.26f).y,
                               at (0.78f, 0.38f).x, at (0.78f, 0.38f).y, at (0.44f, 0.26f).x, at (0.44f, 0.26f).y);
        g.fillPath (flag);
        g.setColour (c.withMultipliedAlpha (0.75f));
        g.fillRect (juce::Rectangle<float> (at (0.81f, 0.44f), at (0.85f, 0.82f)));
    }
    else if (i == 1)   // a stave with a rising chord
    {
        for (int l = 0; l < 4; ++l)
        {
            g.setColour (c.withMultipliedAlpha (l == 0 ? 1.0f : 0.55f));
            g.fillRoundedRectangle (juce::Rectangle<float> (at (0.12f, 0.18f + 0.19f * (float) l), at (0.88f, 0.27f + 0.19f * (float) l)), 1.0f);
        }
        g.setColour (c);
        for (int n = 0; n < 3; ++n)
            g.fillEllipse (juce::Rectangle<float> (s * 0.18f, s * 0.18f).withCentre (at (0.32f + 0.19f * (float) n, 0.71f - 0.19f * (float) n)));
    }
    else   // a little keyboard
    {
        const auto body = juce::Rectangle<float> (at (0.12f, 0.15f), at (0.88f, 0.86f));
        g.setColour (c.withMultipliedAlpha (0.55f));
        g.fillRect (body);
        g.setColour (c);
        g.drawRect (body, 2.0f);
        for (int k = 0; k < 3; ++k)
            g.fillRect (juce::Rectangle<float> (at (0.27f + 0.17f * (float) k, 0.15f), at (0.37f + 0.17f * (float) k, 0.56f)));
        g.setColour (Theme::background);
        for (int k = 1; k < 4; ++k)
            g.fillRect (juce::Rectangle<float> (at (0.12f + 0.19f * (float) k - 0.01f, 0.56f), at (0.12f + 0.19f * (float) k + 0.01f, 0.86f)));
    }
}

void ScaleModes::paint (juce::Graphics& g)
{
    for (int i = 0; i < 3; ++i)
    {
        const bool on = (int) mode == i;
        auto col = column (i);
        if (i > 0)
        {
            g.setColour (Theme::outline);
            g.fillRect (col.getX(), col.getY() + 4, 1, col.getHeight() - 8);
        }

        // the button
        const auto b = buttonArea (i).toFloat();
        const bool overButton = hover == i && ! hoverUnder;
        g.setColour (on ? Theme::modeOn : (overButton ? Theme::chip.brighter (0.12f) : juce::Colour (0xff444b54)));
        g.fillRoundedRectangle (b, 2.0f);
        g.setColour (on ? Theme::modeOn.brighter (0.3f) : juce::Colour (0xff565e68));
        g.drawRoundedRectangle (b.reduced (0.5f), 2.0f, 1.0f);
        g.setColour (on ? juce::Colours::white : juce::Colour (0xffe3e7ec));
        g.setFont (Theme::smallFont().withHeight (12.5f));
        g.drawText (buttonNames[i], b, juce::Justification::centred);

        // the icon
        auto iconArea = col.withTrimmedTop (32).withTrimmedBottom (28).toFloat();
        const float size = juce::jmin (60.0f, iconArea.getHeight());
        drawIcon (g, i, iconArea.withSizeKeepingCentre (size, size), on ? Theme::iconOn : Theme::icon);

        // the text under it
        const auto u = underArea (i);
        const bool overUnder = hover == i && hoverUnder;
        if (i == 0 && autoName.isNotEmpty())
        {
            juce::AttributedString text;
            text.setJustification (juce::Justification::centred);
            text.append (autoName, Theme::boldFont (13.0f), overUnder ? Theme::text : juce::Colour (0xffcfd8e3));
            if (autoPct >= 0)
                text.append ("  " + juce::String (autoPct) + "%", Theme::boldFont (13.0f), Theme::accent);
            text.append (downArrow, Theme::smallFont(), Theme::textDim);
            text.draw (g, u.toFloat());
        }
        else if (i == 0)
        {
            g.setColour (Theme::textDim);
            g.setFont (Theme::smallFont());
            g.drawText ("Play a few notes", u, juce::Justification::centred, true);
        }
        else if (i == 2)
        {
            g.setColour (overUnder ? Theme::text : Theme::textDim.brighter (0.1f));
            g.setFont (Theme::bodyFont().withHeight (14.0f));
            g.drawFittedText ((manualName.isNotEmpty() ? manualName : juce::String ("Pick a key")) + downArrow,
                              u, juce::Justification::centred, 1, 0.8f);
        }
    }
}

void ScaleModes::mouseMove (const juce::MouseEvent& e)
{
    bool under = false;
    const int c = hitColumn (e.getPosition(), under);
    const bool clickable = c >= 0 && (buttonArea (c).contains (e.getPosition()) || under);
    if (c != hover || under != hoverUnder)
    {
        hover = c;
        hoverUnder = under;
        setTooltip (c >= 0 ? tips[c] : "");
        repaint();
    }
    setMouseCursor (clickable ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void ScaleModes::mouseExit (const juce::MouseEvent&)
{
    hover = -1;
    hoverUnder = false;
    repaint();
}

void ScaleModes::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mouseWasClicked())
        return;
    bool under = false;
    const int c = hitColumn (e.getPosition(), under);
    if (c < 0)
        return;

    const auto m = (Mode) c;
    if (under && onMenu)
        onMenu (m, localAreaToGlobal (underArea (c)));
    else if (onMode)
        onMode (m);
}
