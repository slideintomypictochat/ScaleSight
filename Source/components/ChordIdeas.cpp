#include "ChordIdeas.h"
#include "../Theme.h"

ChordIdeas::ChordIdeas()
{
    setTooltip ("Chords in the shown scale. White outline: the chord you're on. Blue: chords that "
                "usually come next. Click one to hear it.");
}

void ChordIdeas::setIdeas (const std::vector<Idea>& newIdeas, const juce::String& emptyText)
{
    if (newIdeas == ideas && emptyText == empty)
        return;

    ideas = newIdeas;
    empty = emptyText;
    setMouseCursor (ideas.empty() ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
    repaint();
}

juce::Rectangle<float> ChordIdeas::cell (int index) const
{
    const int n = juce::jmax (1, (int) ideas.size());
    const float gap = 6.0f;
    const float w = ((float) getWidth() - gap * (float) (n - 1)) / (float) n;
    return { (float) index * (w + gap), 0.0f, w, (float) getHeight() };
}

int ChordIdeas::cellAt (juce::Point<int> p) const
{
    for (int i = 0; i < (int) ideas.size(); ++i)
        if (cell (i).contains (p.toFloat()))
            return i;
    return -1;
}

void ChordIdeas::paint (juce::Graphics& g)
{
    if (ideas.empty())
    {
        g.setColour (Theme::textDim);
        g.setFont (Theme::smallFont());
        g.drawText (empty, getLocalBounds(), juce::Justification::centred, true);
        return;
    }

    for (int i = 0; i < (int) ideas.size(); ++i)
    {
        const auto& idea = ideas[(size_t) i];
        const auto r = cell (i);

        g.setColour (i == hover ? Theme::panelHover.brighter (0.1f) : Theme::panelHover);
        g.fillRoundedRectangle (r, 6.0f);

        if (idea.current || idea.likely)
        {
            g.setColour (idea.current ? Theme::text : Theme::accent);
            g.drawRoundedRectangle (r.reduced (0.75f), 6.0f, 1.5f);
        }

        auto text = r.reduced (4.0f, 3.0f);
        g.setColour (Theme::text);
        g.setFont (Theme::boldFont (14.0f));
        g.drawFittedText (idea.name, text.removeFromTop (text.getHeight() * 0.58f).toNearestInt(),
                          juce::Justification::centredBottom, 1, 0.7f);
        g.setColour (Theme::textDim);
        g.setFont (Theme::smallFont().withHeight (12.0f));
        g.drawFittedText (idea.roman, text.toNearestInt(), juce::Justification::centredTop, 1, 0.7f);
    }
}

void ChordIdeas::mouseMove (const juce::MouseEvent& e)
{
    const int c = cellAt (e.getPosition());
    if (c != hover)
    {
        hover = c;
        repaint();
    }
}

void ChordIdeas::mouseExit (const juce::MouseEvent&)
{
    hover = -1;
    repaint();
}

void ChordIdeas::mouseUp (const juce::MouseEvent& e)
{
    const int c = cellAt (e.getPosition());
    if (c >= 0 && e.mouseWasClicked() && onClick)
        onClick (ideas[(size_t) c]);
}
