#include "PluginEditor.h"
#include "Theme.h"
#include "scalesight/PitchClass.h"

ScaleSightEditor::ScaleSightEditor (ScaleSightProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      passThroughAttachment (p.params, ScaleSightProcessor::passThroughId, passThroughButton)
{
    heldLabel.setFont (Theme::bodyFont().withHeight (20.0f));
    heldLabel.setColour (juce::Label::textColourId, Theme::text);
    heldLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (heldLabel);

    passThroughButton.setColour (juce::ToggleButton::textColourId, Theme::text);
    passThroughButton.setColour (juce::ToggleButton::tickColourId, Theme::accent);
    passThroughButton.setColour (juce::ToggleButton::tickDisabledColourId, Theme::textDim);
    passThroughButton.setTooltip ("Copy incoming MIDI to ScaleSight's MIDI output, "
                                  "so it can be chained to a synth via FL's MIDI ports.");
    addAndMakeVisible (passThroughButton);

    setResizable (true, true);
    setResizeLimits (640, 360, 2400, 1400);
    setSize (proc.editorWidth, proc.editorHeight);

    refreshHeldNotes();
    startTimerHz (30);
}

void ScaleSightEditor::timerCallback()
{
    // MIDI activity light: lights up on any new note-on, then fades.
    std::uint32_t total = 0;
    for (auto& c : proc.notes.noteOnCount)
        total += c.load (std::memory_order_relaxed);

    const float before = activity;
    if (total != lastNoteOnTotal)
        activity = 1.0f;
    else
        activity = juce::jmax (0.0f, activity - 0.12f);
    lastNoteOnTotal = total;

    if (! juce::exactlyEqual (activity, before))
        repaint (getLocalBounds().removeFromTop (56));

    if (proc.notes.version.load (std::memory_order_acquire) != lastVersion)
        refreshHeldNotes();
}

void ScaleSightEditor::refreshHeldNotes()
{
    lastVersion = proc.notes.version.load (std::memory_order_acquire);

    juce::StringArray names;
    for (int n = 0; n < 128; ++n)
        if (proc.notes.held[(size_t) n].load (std::memory_order_relaxed))
            names.add (scalesight::noteName (n));

    heldLabel.setText (names.isEmpty() ? juce::String ("Play something...")
                                       : "Held: " + names.joinIntoString ("  "),
                       juce::dontSendNotification);
    heldLabel.setColour (juce::Label::textColourId, names.isEmpty() ? Theme::textDim : Theme::text);
}

void ScaleSightEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    auto header = getLocalBounds().removeFromTop (56).reduced (20, 0);

    g.setColour (Theme::text);
    g.setFont (Theme::titleFont());
    g.drawText ("ScaleSight", header, juce::Justification::centredLeft);

    // MIDI activity light, top right
    auto light = header.removeFromRight (70);
    g.setFont (Theme::smallFont());
    g.setColour (Theme::textDim);
    g.drawText ("MIDI", light.removeFromLeft (40), juce::Justification::centredRight);
    const auto dot = light.withSizeKeepingCentre (12, 12).toFloat();
    g.setColour (Theme::outline);
    g.fillEllipse (dot);
    g.setColour (Theme::accent.withAlpha (activity));
    g.fillEllipse (dot);

    g.setColour (Theme::outline);
    g.drawHorizontalLine (56, 0.0f, (float) getWidth());

    g.setColour (Theme::panel);
    g.fillRoundedRectangle (heldLabel.getBounds().toFloat(), 8.0f);
}

void ScaleSightEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (56);

    auto footer = area.removeFromBottom (48).reduced (20, 8);
    passThroughButton.setBounds (footer.removeFromLeft (220));

    heldLabel.setBounds (area.reduced (20));

    proc.editorWidth  = getWidth();
    proc.editorHeight = getHeight();
}
