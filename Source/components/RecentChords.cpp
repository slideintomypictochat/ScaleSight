#include "RecentChords.h"
#include "../Theme.h"

RecentChords::RecentChords()
{
    setTooltip ("The last chords you played. Click one to see its suggestions again. Right-click to make it home.");
}

void RecentChords::setChords (const juce::StringArray& names, int selected)
{
    if (names == chords && selected == selectedIndex)
        return;

    chords = names;
    selectedIndex = selected;
    repaint();
}

juce::Rectangle<float> RecentChords::chip (int index) const
{
    return { labelWidth + (float) index * (chipWidth + gap), 3.0f, chipWidth, (float) getHeight() - 6.0f };
}

int RecentChords::chipAt (juce::Point<int> p) const
{
    for (int i = 0; i < chords.size(); ++i)
        if (chip (i).contains (p.toFloat()))
            return i;
    return -1;
}

void RecentChords::paint (juce::Graphics& g)
{
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont());
    g.drawText ("Recent:", juce::Rectangle<float> (0.0f, 0.0f, labelWidth, (float) getHeight()),
                juce::Justification::centredLeft);

    if (chords.isEmpty())
    {
        g.drawText ("Chords you play will show here.", getLocalBounds().toFloat().withTrimmedLeft (labelWidth),
                    juce::Justification::centredLeft, true);
        return;
    }

    for (int i = 0; i < chords.size(); ++i)
    {
        const auto r = chip (i);
        if (r.getRight() > (float) getWidth())
            break;

        g.setColour (i == hover ? Theme::panelHover : Theme::panel);
        g.fillRoundedRectangle (r, 5.0f);
        if (i == selectedIndex)
        {
            g.setColour (Theme::accent);
            g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
        }

        g.setColour (i == chords.size() - 1 ? Theme::text : Theme::text.withAlpha (0.75f));
        g.setFont (Theme::bodyFont().withHeight (14.0f));
        g.drawFittedText (chords[i], r.toNearestInt().reduced (4, 0), juce::Justification::centred, 1, 0.7f);
    }
}

void RecentChords::mouseMove (const juce::MouseEvent& e)
{
    const int c = chipAt (e.getPosition());
    if (c != hover)
    {
        hover = c;
        setMouseCursor (c >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void RecentChords::mouseExit (const juce::MouseEvent&)
{
    hover = -1;
    repaint();
}

void RecentChords::mouseUp (const juce::MouseEvent& e)
{
    const int c = chipAt (e.getPosition());
    if (c < 0 || ! e.mouseWasClicked())
        return;
    if (e.mods.isPopupMenu())
    {
        if (onRightClick) onRightClick (c);
    }
    else if (onClick)
        onClick (c);
}
