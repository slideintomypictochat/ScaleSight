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

    for (auto* l : { &scaleLabel, &keysLabel, &sizeLabel })
    {
        styleLabel (*l);
        addAndMakeVisible (*l);
    }

    fillFromChoice (rootBox,  params.getParameter (P::scaleRootId));
    fillFromChoice (typeBox,  params.getParameter (P::scaleTypeId));
    fillFromChoice (rangeBox, params.getParameter (P::octavesId));

    rootBox.setTooltip ("The root of the scale to show on the keyboard. \"None\" shows no scale.");
    typeBox.setTooltip ("The scale to show on the keyboard.");
    rangeBox.setTooltip ("How many octaves the keyboard shows. With 1 octave, notes from every octave land on it.");
    downButton.setTooltip ("Move the keyboard down an octave (for views of 2 to 4 octaves).");
    upButton.setTooltip ("Move the keyboard up an octave (for views of 2 to 4 octaves).");
    sizeSlider.setTooltip ("How tall the keys are.");
    followButton.setTooltip ("Always show the best-matching scale from the list on the right.");
    snapButton.setTooltip ("Move notes you play outside the scale to the nearest scale note, in the MIDI "
                           "ScaleSight sends out. Needs MIDI thru and a scale.");
    passThroughButton.setTooltip ("MIDI pass-through: copy incoming MIDI to ScaleSight's MIDI output, so it can be "
                                  "chained to a synth via FL's MIDI ports. Leave off when using Patcher.");

    for (auto* b : { &rootBox, &typeBox, &rangeBox })
        addAndMakeVisible (*b);

    for (auto* b : { &downButton, &upButton })
    {
        b->setColour (juce::TextButton::buttonColourId, Theme::panel);
        b->setColour (juce::TextButton::textColourOffId, Theme::text);
        addAndMakeVisible (*b);
    }
    downButton.onClick = [this] { if (onOctaveShift) onOctaveShift (-1); };
    upButton.onClick   = [this] { if (onOctaveShift) onOctaveShift (1); };

    sizeSlider.setColour (juce::Slider::trackColourId, Theme::accent.withAlpha (0.6f));
    sizeSlider.setColour (juce::Slider::backgroundColourId, Theme::outline);
    sizeSlider.setColour (juce::Slider::thumbColourId, Theme::text);
    addAndMakeVisible (sizeSlider);

    for (auto* t : { &followButton, &snapButton, &passThroughButton })
    {
        styleToggle (*t);
        addAndMakeVisible (*t);
    }

    rootAttachment        = std::make_unique<Attachment::ComboBoxAttachment> (params, P::scaleRootId, rootBox);
    typeAttachment        = std::make_unique<Attachment::ComboBoxAttachment> (params, P::scaleTypeId, typeBox);
    rangeAttachment       = std::make_unique<Attachment::ComboBoxAttachment> (params, P::octavesId, rangeBox);
    followAttachment      = std::make_unique<Attachment::ButtonAttachment> (params, P::followBestId, followButton);
    snapAttachment        = std::make_unique<Attachment::ButtonAttachment> (params, P::snapId, snapButton);
    passThroughAttachment = std::make_unique<Attachment::ButtonAttachment> (params, P::passThroughId, passThroughButton);
    sizeAttachment        = std::make_unique<Attachment::SliderAttachment> (params, P::keyHeightId, sizeSlider);
}

void ControlBar::setFollowing (bool following)
{
    rootBox.setEnabled (! following);
    typeBox.setEnabled (! following);
}

void ControlBar::setOctaveArrows (bool canGoDown, bool canGoUp)
{
    downButton.setEnabled (canGoDown);
    upButton.setEnabled (canGoUp);
}

void ControlBar::setSnapAvailable (bool available)
{
    snapButton.setAlpha (available ? 1.0f : 0.5f);
}

void ControlBar::paint (juce::Graphics& g)
{
    g.setColour (Theme::outline);
    for (int x : dividers)
        if (x > 0)
            g.fillRect (x, 8, 1, getHeight() - 16);
}

void ControlBar::resized()
{
    auto area = getLocalBounds().reduced (0, 4);
    const int gap = 14;

    auto divider = [&] (int index)
    {
        area.removeFromLeft (gap / 2);
        dividers[(size_t) index] = area.getX();
        area.removeFromLeft (gap / 2);
    };

    // right side: toggles
    passThroughButton.setBounds (area.removeFromRight (100));
    snapButton.setBounds (area.removeFromRight (66));

    // left side
    scaleLabel.setBounds (area.removeFromLeft (40));
    area.removeFromLeft (4);
    rootBox.setBounds (area.removeFromLeft (78));
    area.removeFromLeft (4);
    typeBox.setBounds (area.removeFromLeft (148));
    area.removeFromLeft (8);
    followButton.setBounds (area.removeFromLeft (150));
    divider (0);

    keysLabel.setBounds (area.removeFromLeft (34));
    area.removeFromLeft (4);
    downButton.setBounds (area.removeFromLeft (24));
    area.removeFromLeft (2);
    rangeBox.setBounds (area.removeFromLeft (100));
    area.removeFromLeft (2);
    upButton.setBounds (area.removeFromLeft (24));
    divider (1);

    sizeLabel.setBounds (area.removeFromLeft (34));
    sizeSlider.setBounds (area.removeFromLeft (juce::jmax (60, juce::jmin (120, area.getWidth() - 8))));
}
