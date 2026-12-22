#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

/*  "Next:" the chords worth trying from where you are, or "Way back:" when you're outside the scale.
      grey   = stays in the scale
      yellow = leaves the scale (tension)
      green  = home (with a house mark)
    Hover a move to preview it on the keyboard; click it to hear it. */
class MovesBar : public juce::Component,
                 public juce::SettableTooltipClient
{
public:
    struct Item
    {
        enum class Kind { inKey, tension, home };
        juce::String name, description;
        Kind kind = Kind::inKey;

        bool operator== (const Item& o) const { return name == o.name && description == o.description && kind == o.kind; }
    };

    MovesBar();

    /** wayBack = the chord is outside the scale. No items shows `emptyText`. */
    void setItems (const std::vector<Item>&, bool wayBack, const juce::String& emptyText);

    std::function<void (int index)> onHover;    // -1 = no longer hovering
    std::function<void (int index)> onClick;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> chip (int index) const;
    int chipAt (juce::Point<int>) const;
    void setHover (int);

    std::vector<Item> items;
    bool isWayBack = false;
    juce::String empty;
    int hover = -1;
    static constexpr float labelWidth = 74.0f, gap = 8.0f;
};
