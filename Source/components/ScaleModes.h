#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

/*  "Select Scale Method": three columns, each a small button with a big icon under it.
      Auto         follows what you play. Under it: the closest scale and its match % (click: top 5).
      Follow Chord the scale changes with each chord.
      Manual       the key you picked. Under it: its name (click to pick another). */
class ScaleModes : public juce::Component,
                   public juce::SettableTooltipClient
{
public:
    enum class Mode { autoScale, followChord, manual };

    ScaleModes();

    void setState (Mode, const juce::String& autoScale, int autoPercent, const juce::String& manualScale);

    std::function<void (Mode)> onMode;
    std::function<void (Mode, juce::Rectangle<int> screenArea)> onMenu;   // the text under Auto or Manual

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> column (int i) const;
    juce::Rectangle<int> buttonArea (int i) const;
    juce::Rectangle<int> underArea (int i) const;
    int hitColumn (juce::Point<int>, bool& onUnder) const;
    void drawIcon (juce::Graphics&, int i, juce::Rectangle<float>, juce::Colour) const;

    Mode mode = Mode::autoScale;
    juce::String autoName, manualName;
    int autoPct = -1;
    int hover = -1;
    bool hoverUnder = false;
};
