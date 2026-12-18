#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

/*  The row of settings above the keyboard:
      Scale [root] [scale] [x] Follow best match | Keys < [6 octaves] > | Size ---o--- | [x] Snap [x] MIDI thru
    Every control is attached to a plugin parameter, so it's saved with the FL project. */
class ControlBar : public juce::Component
{
public:
    explicit ControlBar (juce::AudioProcessorValueTreeState&);

    /** While following the best match, the hand-picked scale boxes are greyed out. */
    void setFollowing (bool following);

    /** The < > octave arrows only work for views of 2 to 4 octaves. Snap needs MIDI thru. */
    void setOctaveArrows (bool canGoDown, bool canGoUp);
    void setSnapAvailable (bool);

    std::function<void (int)> onOctaveShift;   // -1 or +1

    void resized() override;
    void paint (juce::Graphics&) override;

private:
    using Attachment = juce::AudioProcessorValueTreeState;

    juce::Label scaleLabel { {}, "Scale" }, keysLabel { {}, "Keys" }, sizeLabel { {}, "Size" };
    juce::ComboBox rootBox, typeBox, rangeBox;
    juce::TextButton downButton { juce::String (juce::CharPointer_UTF8 ("\xe2\x80\xb9")) },
                     upButton   { juce::String (juce::CharPointer_UTF8 ("\xe2\x80\xba")) };
    juce::Slider sizeSlider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::ToggleButton followButton { "Follow best match" };
    juce::ToggleButton snapButton { "Snap" };
    juce::ToggleButton passThroughButton { "MIDI thru" };

    std::unique_ptr<Attachment::ComboBoxAttachment> rootAttachment, typeAttachment, rangeAttachment;
    std::unique_ptr<Attachment::ButtonAttachment> followAttachment, snapAttachment, passThroughAttachment;
    std::unique_ptr<Attachment::SliderAttachment> sizeAttachment;

    std::array<int, 2> dividers {};
};
