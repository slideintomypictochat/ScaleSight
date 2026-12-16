#include "ScaleFinderPanel.h"
#include "../Theme.h"

namespace
{
    constexpr int headerHeight = 34;
    constexpr int rowGap = 4;
    constexpr int maxRows = 5;
}

ScaleFinderPanel::ScaleFinderPanel()
{
    resetButton.setTooltip ("Forget what you've played and start the scale finder afresh.");
    resetButton.setColour (juce::TextButton::buttonColourId, Theme::panelHover);
    resetButton.setColour (juce::TextButton::textColourOffId, Theme::text);
    resetButton.onClick = [this] { if (onReset) onReset(); };
    addAndMakeVisible (resetButton);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ScaleFinderPanel::setMatches (const std::vector<scalesight::ScaleMatch>& m)
{
    matches = m;
    repaint();
}

void ScaleFinderPanel::setShownScale (int root, scalesight::ScaleType type)
{
    if (root != shownRoot || type != shownType)
    {
        shownRoot = root;
        shownType = type;
        repaint();
    }
}

juce::Rectangle<int> ScaleFinderPanel::rowBounds (int index) const
{
    auto area = getLocalBounds().reduced (12, 10).withTrimmedTop (headerHeight);
    const int rowHeight = juce::jlimit (24, 40, (area.getHeight() - rowGap * (maxRows - 1)) / maxRows);
    return { area.getX(), area.getY() + index * (rowHeight + rowGap), area.getWidth(), rowHeight };
}

int ScaleFinderPanel::rowAt (juce::Point<int> p) const
{
    for (int i = 0; i < (int) matches.size(); ++i)
        if (rowBounds (i).contains (p))
            return i;
    return -1;
}

void ScaleFinderPanel::resized()
{
    resetButton.setBounds (getLocalBounds().reduced (12, 10).removeFromTop (26).removeFromRight (64));
}

void ScaleFinderPanel::paint (juce::Graphics& g)
{
    g.setColour (Theme::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 10.0f);

    auto header = getLocalBounds().reduced (12, 10).removeFromTop (26);
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont());
    g.drawText ("FITS WHAT YOU PLAYED", header, juce::Justification::centredLeft);

    if (matches.empty())
    {
        g.setFont (Theme::bodyFont());
        g.drawFittedText ("Play a few notes and the keys and scales that fit will show here.",
                          getLocalBounds().reduced (20).withTrimmedTop (headerHeight), juce::Justification::centred, 3);
        return;
    }

    for (int i = 0; i < (int) matches.size(); ++i)
    {
        const auto& m = matches[(size_t) i];
        const auto row = rowBounds (i).toFloat();
        const bool shown = m.root == shownRoot && m.type == shownType;

        g.setColour (shown ? Theme::scaleTint.withAlpha (0.16f) : (i == hoverRow ? Theme::panelHover : Theme::background.withAlpha (0.35f)));
        g.fillRoundedRectangle (row, 6.0f);

        if (shown)
        {
            g.setColour (Theme::scaleTint.withAlpha (0.7f));
            g.drawRoundedRectangle (row.reduced (0.5f), 6.0f, 1.0f);
        }

        // match bar along the bottom of the row
        auto bar = row.reduced (8.0f, 0.0f).removeFromBottom (4.0f).translated (0.0f, -4.0f);
        g.setColour (Theme::outline);
        g.fillRoundedRectangle (bar, 2.0f);
        g.setColour ((shown ? Theme::scaleTint : Theme::accent).withAlpha (i == 0 ? 1.0f : 0.7f));
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) juce::jlimit (0.0, 1.0, m.score)), 2.0f);

        auto textArea = row.reduced (10.0f, 0.0f).withTrimmedBottom (6.0f);
        const auto pct = juce::String (m.percent) + "%";

        g.setFont (Theme::bodyFont().withHeight (juce::jmin (16.0f, row.getHeight() * 0.5f)));
        g.setColour (Theme::textDim);
        g.drawText (pct, textArea.removeFromRight (48.0f), juce::Justification::centredRight);

        g.setColour (Theme::text);
        if (i == 0)
            g.setFont (Theme::boldFont (juce::jmin (16.0f, row.getHeight() * 0.5f)));
        g.drawText (juce::String (scalesight::scaleName (m.root, m.type)), textArea, juce::Justification::centredLeft, true);
    }
}

void ScaleFinderPanel::mouseMove (const juce::MouseEvent& e)
{
    const int row = rowAt (e.getPosition());
    if (row != hoverRow)
    {
        hoverRow = row;
        repaint();
    }
}

void ScaleFinderPanel::mouseExit (const juce::MouseEvent&)
{
    hoverRow = -1;
    repaint();
}

void ScaleFinderPanel::mouseUp (const juce::MouseEvent& e)
{
    const int row = rowAt (e.getPosition());
    if (row >= 0 && e.mouseWasClicked() && onMatchClicked)
        onMatchClicked (matches[(size_t) row]);
}
