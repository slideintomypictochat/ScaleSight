#include "ControlBar.h"
#include "../Theme.h"
#include "../PluginProcessor.h"

namespace
{
    void fillFromChoice (juce::ComboBox& box, juce::RangedAudioParameter* param)
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
            box.addItemList (choice->choices, 1);
    }

    void styleLabel (juce::Label& l)
    {
        l.setFont (Theme::smallFont());
        l.setColour (juce::Label::textColourId, Theme::textDim);
        l.setJustificationType (juce::Justification::centredRight);
    }

    void styleToggle (juce::ToggleButton& b)
    {
        b.setColour (juce::ToggleButton::textColourId, Theme::text);
        b.setColour (juce::ToggleButton::tickColourId, Theme::accent);
        b.setColour (juce::ToggleButton::tickDisabledColourId, Theme::textDim);
    }
}

ControlBar::ControlBar (juce::AudioProcessorValueTreeState& params)
{
    using P = ScaleSightProcessor;

    for (auto* l : { &scaleLabel, &keysLabel })
    {
        styleLabel (*l);
        addAndMakeVisible (*l);
    }

    fillFromChoice (rootBox,  params.getParameter (P::scaleRootId));
    fillFromChoice (typeBox,  params.getParameter (P::scaleTypeId));
    fillFromChoice (rangeBox, params.getParameter (P::keyboardSizeId));

    rootBox.setTooltip ("The root of the scale to show on the keyboard. \"None\" shows no scale.");
    typeBox.setTooltip ("The scale to show on the keyboard.");
    rangeBox.setTooltip ("How many octaves the keyboard shows. With 1 octave, notes from every octave land on it.");
    followButton.setTooltip ("Always show the best-matching scale from the list on the right.");
    passThroughButton.setTooltip ("Copy incoming MIDI to ScaleSight's MIDI output, so it can be chained "
                                  "to a synth via FL's MIDI ports. Leave off when using Patcher.");

    for (auto* b : { &rootBox, &typeBox, &rangeBox })
        addAndMakeVisible (*b);

    for (auto* t : { &followButton, &passThroughButton })
    {
        styleToggle (*t);
        addAndMakeVisible (*t);
    }

    rootAttachment        = std::make_unique<Attachment::ComboBoxAttachment> (params, P::scaleRootId, rootBox);
    typeAttachment        = std::make_unique<Attachment::ComboBoxAttachment> (params, P::scaleTypeId, typeBox);
    rangeAttachment       = std::make_unique<Attachment::ComboBoxAttachment> (params, P::keyboardSizeId, rangeBox);
    followAttachment      = std::make_unique<Attachment::ButtonAttachment> (params, P::followBestId, followButton);
    passThroughAttachment = std::make_unique<Attachment::ButtonAttachment> (params, P::passThroughId, passThroughButton);
}

void ControlBar::setFollowing (bool following)
{
    rootBox.setEnabled (! following);
    typeBox.setEnabled (! following);
}

void ControlBar::resized()
{
    auto area = getLocalBounds().reduced (0, 4);

    // right side
    passThroughButton.setBounds (area.removeFromRight (170));
    area.removeFromRight (12);
    rangeBox.setBounds (area.removeFromRight (110));
    keysLabel.setBounds (area.removeFromRight (42));

    // left side
    scaleLabel.setBounds (area.removeFromLeft (44));
    area.removeFromLeft (4);
    rootBox.setBounds (area.removeFromLeft (86));
    area.removeFromLeft (6);
    typeBox.setBounds (area.removeFromLeft (164));
    area.removeFromLeft (12);
    followButton.setBounds (area.removeFromLeft (juce::jmin (170, area.getWidth())));
}
