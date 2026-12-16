#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>
#include "scalesight/KeyFinder.h"

/*  "Fits what you played": the top 5 keys/scales with their match %.
    Click a row to show that scale on the keyboard; Reset forgets the history. */
class ScaleFinderPanel : public juce::Component
{
public:
    ScaleFinderPanel();

    void setMatches (const std::vector<scalesight::ScaleMatch>&);

    /** Marks the row for the scale shown on the keyboard (root -1 = none). */
    void setShownScale (int root, scalesight::ScaleType);

    std::function<void (const scalesight::ScaleMatch&)> onMatchClicked;
    std::function<void()> onReset;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> rowBounds (int index) const;
    int rowAt (juce::Point<int>) const;

    std::vector<scalesight::ScaleMatch> matches;
    int shownRoot = -1;
    scalesight::ScaleType shownType = scalesight::ScaleType::major;
    int hoverRow = -1;
    juce::TextButton resetButton { "Reset" };
};
