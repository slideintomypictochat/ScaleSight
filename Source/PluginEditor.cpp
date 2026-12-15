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

    updateButton.onClick = [this] { updateButtonClicked(); };
    addAndMakeVisible (updateButton);
    proc.updater->addChangeListener (this);
    refreshUpdateButton();
    proc.updater->checkOncePerSession();

    setResizable (true, true);
    setResizeLimits (640, 360, 2400, 1400);
    setSize (proc.editorWidth, proc.editorHeight);

    refreshHeldNotes();
    startTimerHz (30);
}

ScaleSightEditor::~ScaleSightEditor()
{
    proc.updater->removeChangeListener (this);
}

void ScaleSightEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    refreshUpdateButton();
}

void ScaleSightEditor::refreshUpdateButton()
{
    using State = Updater::State;
    const auto s = proc.updater->getSnapshot();

    juce::String text, tip;
    bool enabled = true, highlight = false;

    switch (s.state)
    {
        case State::idle:             text = "Check for updates"; break;
        case State::checking:         text = "Checking for updates..."; enabled = false; break;
        case State::upToDate:         text = "Up to date"; tip = "Click to check again."; break;
        case State::updateAvailable:  text = "Update to v" + s.latestVersion; highlight = true; tip = s.releaseName; break;
        case State::downloading:      text = "Downloading " + juce::String (juce::roundToInt (s.progress * 100.0f)) + "%";
                                      enabled = false; break;
        case State::installerStarted: text = "Installer started"; enabled = false;
                                      tip = "Follow the installer. When it asks, close FL Studio, then reopen your project."; break;
        case State::failed:           text = "Update check failed - retry"; tip = s.message; break;
    }

    updateButton.setButtonText (text);
    updateButton.setTooltip (tip);
    updateButton.setEnabled (enabled);
    updateButton.setColour (juce::TextButton::buttonColourId, highlight ? Theme::accent : Theme::panel);
    updateButton.setColour (juce::TextButton::textColourOffId, highlight ? Theme::background : Theme::text);
}

void ScaleSightEditor::updateButtonClicked()
{
    using State = Updater::State;
    const auto s = proc.updater->getSnapshot();

    if (s.state != State::updateAvailable)
    {
        proc.updater->checkForUpdates();
        return;
    }

    const auto pageUrl = s.releasePageUrl;

    if (! s.canInstall)
    {
        juce::URL (pageUrl).launchInDefaultBrowser();
        return;
    }

    const auto message = s.releaseName + " is available (you have v" + Updater::currentVersion() + ").\n\n"
                         "1. Save your FL Studio project first.\n"
                         "2. ScaleSight downloads the installer and starts it. Windows asks for permission.\n"
                         "3. The installer asks you to close FL Studio, because a loaded plugin can't be replaced.\n"
                         "4. Reopen your project: the new version loads, with your settings.";

    auto options = juce::MessageBoxOptions()
                       .withIconType (juce::MessageBoxIconType::InfoIcon)
                       .withTitle ("Update ScaleSight")
                       .withMessage (message)
                       .withButton ("Install now")
                       .withButton ("What's new")
                       .withButton ("Later")
                       .withParentComponent (this);

    juce::Component::SafePointer<ScaleSightEditor> safeThis (this);
    juce::AlertWindow::showAsync (options, [safeThis, pageUrl] (int result)
    {
        if (safeThis == nullptr)
            return;

        if (result == 1)
            safeThis->proc.updater->downloadAndInstall();
        else if (result == 2)
            juce::URL (pageUrl).launchInDefaultBrowser();
    });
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

    const int titleWidth = juce::GlyphArrangement::getStringWidthInt (Theme::titleFont(), "ScaleSight");
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont());
    g.drawText ("v" + Updater::currentVersion(), header.withTrimmedLeft (titleWidth + 10),
                juce::Justification::centredLeft);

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
    updateButton.setBounds (footer.removeFromRight (220));

    heldLabel.setBounds (area.reduced (20));

    proc.editorWidth  = getWidth();
    proc.editorHeight = getHeight();
}
