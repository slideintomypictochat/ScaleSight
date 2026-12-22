#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

/*  "Recent:" the last few chords you played, oldest first. Click one to see its suggestions
    on the keyboard again (and hear it). */
class RecentChords : public juce::Component,
                     public juce::SettableTooltipClient
{
public:
    RecentChords();

    /** selected = the chord being looked at (-1 = none). */
    void setChords (const juce::StringArray& names, int selected);

    std::function<void (int index)> onClick;
    std::function<void (int index)> onRightClick;   // "make this home"

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> chip (int index) const;
    int chipAt (juce::Point<int>) const;

    juce::StringArray chords;
    int selectedIndex = -1, hover = -1;
    static constexpr float labelWidth = 58.0f, chipWidth = 66.0f, gap = 6.0f;
};
