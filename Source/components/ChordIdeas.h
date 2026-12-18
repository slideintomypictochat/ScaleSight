#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

/*  "Chord ideas": the 7 chords of the shown scale (C Dm Em F G Am Bdim, with I ii iii ...).
    The chord you're on is outlined white, the ones that usually come next are outlined blue.
    Click one to hear it. */
class ChordIdeas : public juce::Component,
                     public juce::SettableTooltipClient
{
public:
    struct Idea
    {
        juce::String name, roman;
        std::vector<int> notes;       // pitch classes, root first
        bool current = false, likely = false;

        bool operator== (const Idea& o) const
        {
            return name == o.name && roman == o.roman && current == o.current && likely == o.likely;
        }
    };

    ChordIdeas();

    /** No ideas shows `emptyText` instead. */
    void setIdeas (const std::vector<Idea>&, const juce::String& emptyText);

    std::function<void (const Idea&)> onClick;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> cell (int index) const;
    int cellAt (juce::Point<int>) const;

    std::vector<Idea> ideas;
    juce::String empty;
    int hover = -1;
};
