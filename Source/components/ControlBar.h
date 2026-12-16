#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

/*  The row of settings above the keyboard:
      Scale: [root] [scale]  [x] Follow best match        Keys: [6 octaves]  [x] MIDI pass-through
    Every control is attached to a plugin parameter, so it's saved with the FL project. */
class ControlBar : public juce::Component
{
public:
    explicit ControlBar (juce::AudioProcessorValueTreeState&);

    /** While following the best match, the hand-picked scale boxes are greyed out. */
    void setFollowing (bool following);

    void resized() override;

private:
    using Attachment = juce::AudioProcessorValueTreeState;

    juce::Label scaleLabel { {}, "Scale" }, keysLabel { {}, "Keys" };
    juce::ComboBox rootBox, typeBox, rangeBox;
    juce::ToggleButton followButton { "Follow best match" };
    juce::ToggleButton passThroughButton { "MIDI pass-through" };

    std::unique_ptr<Attachment::ComboBoxAttachment> rootAttachment, typeAttachment, rangeAttachment;
    std::unique_ptr<Attachment::ButtonAttachment> followAttachment, passThroughAttachment;
};
