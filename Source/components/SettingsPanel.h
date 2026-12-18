#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>

class ScaleSightProcessor;

/*  The Settings panel (the cog button), shown over the right side of the window:
      Highlights:   scale / suggestion strength, the four highlight colours
      Keyboard:     key height, black key length, labels, velocity shading
      Suggestions:  hide when you let go
      Scale finder: memory
      Window:       zoom, compact mode
    Everything is saved with the FL project. */
class SettingsPanel : public juce::Component
{
public:
    explicit SettingsPanel (ScaleSightProcessor&);
    ~SettingsPanel() override;

    std::function<void()> onClose;
    std::function<void()> onColoursChanged;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Updates the colour swatches (e.g. after the colours were reset). */
    void refreshSwatches();

    static constexpr int panelWidth = 346;   // content 300 + edges, padding and scroll bar

private:
    class Content;
    ScaleSightProcessor& proc;
    juce::TextButton closeButton { juce::String (juce::CharPointer_UTF8 ("\xc3\x97")) };   // ×
    juce::Viewport viewport;
    std::unique_ptr<Content> content;
};
