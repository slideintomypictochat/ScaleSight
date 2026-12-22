#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

/*  The wide box in the middle of the compact window:
      left    Notes you're holding, and the chords before this one
      centre  the chord (big), the scale method tag, the scale and its match %, and a swap button
              for the relative scale (G# Minor <-> B Major)
      right   Home (click to pick it), and whether it was worked out or picked */
class ChordBand : public juce::Component,
                  public juce::SettableTooltipClient
{
public:
    struct Content
    {
        juce::String notes, before, chord, tag, scale, home, homeHint;
        int percent = -1;          // -1: no %
        bool dimmed = false;       // the last chord, after you let go
        bool frozen = false;
        bool sustain = false;
        bool canSwap = false;

        bool operator== (const Content& o) const
        {
            return notes == o.notes && before == o.before && chord == o.chord && tag == o.tag && scale == o.scale
                && home == o.home && homeHint == o.homeHint && percent == o.percent && dimmed == o.dimmed
                && frozen == o.frozen && sustain == o.sustain && canSwap == o.canSwap;
        }
    };

    ChordBand();
    void setContent (const Content&);

    std::function<void (juce::Rectangle<int> screenArea)> onHome;
    std::function<void()> onSwap;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> box() const;
    juce::Rectangle<int> homeArea, swapArea;
    Content c;
    int hover = 0;   // 1 = home, 2 = swap
};
