#include "MovesBar.h"
#include "../Theme.h"

namespace
{
    constexpr float maxChipWidth = 220.0f;
}

MovesBar::MovesBar()
{
    setTooltip ("Chords to try next. Yellow ones leave the scale for tension, green goes home. "
                "Hover to see one on the keys, click to hear it.");
}

void MovesBar::setItems (const std::vector<Item>& newItems, bool wayBack, const juce::String& emptyText)
{
    if (newItems == items && wayBack == isWayBack && emptyText == empty)
        return;

    items = newItems;
    isWayBack = wayBack;
    empty = emptyText;
    if (hover >= (int) items.size())
        setHover (-1);
    repaint();
}

juce::Rectangle<float> MovesBar::chip (int index) const
{
    const int n = juce::jmax (1, (int) items.size());
    const float room = (float) getWidth() - labelWidth;
    const float w = juce::jmin (maxChipWidth, (room - gap * (float) (n - 1)) / (float) n);
    return { labelWidth + (float) index * (w + gap), 1.0f, w, (float) getHeight() - 2.0f };
}

int MovesBar::chipAt (juce::Point<int> p) const
{
    for (int i = 0; i < (int) items.size(); ++i)
        if (chip (i).contains (p.toFloat()))
            return i;
    return -1;
}

void MovesBar::paint (juce::Graphics& g)
{
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont().withHeight (12.0f));
    g.drawText (isWayBack ? "Way back" : "Next", juce::Rectangle<float> (0.0f, 0.0f, labelWidth, (float) getHeight()),
                juce::Justification::centredLeft);

    if (items.empty())
    {
        g.drawText (empty, getLocalBounds().toFloat().withTrimmedLeft (labelWidth), juce::Justification::centredLeft, true);
        return;
    }

    for (int i = 0; i < (int) items.size(); ++i)
    {
        const auto& item = items[(size_t) i];
        const auto r = chip (i);
        const bool over = i == hover;

        g.setColour (over ? Theme::chip.brighter (0.1f) : Theme::chip);
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (over ? Theme::chipEdge.brighter (0.25f) : Theme::chipEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);

        auto text = r.reduced (6.0f, 3.0f);
        g.setColour (item.kind == Item::Kind::tension ? Theme::colourNote
                   : item.kind == Item::Kind::home    ? Theme::scaleTint
                                                      : Theme::text);
        g.setFont (Theme::boldFont (13.5f));
        g.drawFittedText (item.name, text.removeFromTop (text.getHeight() * 0.55f).toNearestInt(), juce::Justification::centredBottom, 1, 0.8f);
        g.setColour (Theme::textDim);
        g.setFont (Theme::smallFont().withHeight (10.5f));
        g.drawFittedText (item.description, text.toNearestInt(), juce::Justification::centredTop, 1, 0.7f);
    }
}

void MovesBar::setHover (int index)
{
    if (index == hover)
        return;
    hover = index;
    setMouseCursor (hover >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    repaint();
    if (onHover)
        onHover (hover);
}

void MovesBar::mouseMove (const juce::MouseEvent& e)   { setHover (chipAt (e.getPosition())); }
void MovesBar::mouseExit (const juce::MouseEvent&)     { setHover (-1); }

void MovesBar::mouseUp (const juce::MouseEvent& e)
{
    const int c = chipAt (e.getPosition());
    if (c >= 0 && e.mouseWasClicked() && onClick)
        onClick (c);
}
