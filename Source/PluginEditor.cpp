#include "PluginEditor.h"
#include "Theme.h"
#include "scalesight/PitchClass.h"
#include "scalesight/Suggestions.h"

namespace
{
    constexpr int headerHeight = 56;

    juce::LookAndFeel_V4::ColourScheme darkScheme()
    {
        // windowBackground, widgetBackground, menuBackground, outline, defaultText,
        // defaultFill, highlightedText, highlightedFill, menuText
        return { Theme::background, Theme::panel, Theme::panel, Theme::outline, Theme::text,
                 Theme::panelHover, Theme::background, Theme::accent, Theme::text };
    }
}

ScaleSightEditor::ScaleSightEditor (ScaleSightProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      controls (p.params)
{
    lookAndFeel.setColourScheme (darkScheme());
    lookAndFeel.setColour (juce::ComboBox::backgroundColourId, Theme::panel);
    lookAndFeel.setColour (juce::ComboBox::outlineColourId, Theme::outline);
    lookAndFeel.setColour (juce::ComboBox::arrowColourId, Theme::textDim);
    lookAndFeel.setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::accent.withAlpha (0.3f));
    lookAndFeel.setColour (juce::TooltipWindow::backgroundColourId, Theme::panelHover);
    lookAndFeel.setColour (juce::TooltipWindow::textColourId, Theme::text);
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (chordDisplay);
    addAndMakeVisible (finder);
    addAndMakeVisible (controls);
    addAndMakeVisible (keyboard);

    finder.onMatchClicked = [this] (const scalesight::ScaleMatch& m)
    {
        const auto shown = proc.currentScale();
        const bool alreadyShown = shown && shown->root == m.root && shown->type == m.type
                               && proc.params.getRawParameterValue (ScaleSightProcessor::followBestId)->load() < 0.5f;

        // Clicking the scale that's already shown turns the highlight off again.
        proc.chooseScale (alreadyShown ? -1 : m.root, m.type);
        refreshAnalysis();
    };
    finder.onReset = [this]
    {
        proc.analysis.resetHistory();
        refreshAnalysis();
    };

    keyboardState.addListener (this);

    allNamesButton.setTooltip ("Show the name of every key, not just the ones you play.");
    allNamesButton.setColour (juce::ToggleButton::textColourId, Theme::text);
    allNamesButton.setColour (juce::ToggleButton::tickColourId, Theme::accent);
    addAndMakeVisible (allNamesButton);
    allNamesAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        proc.params, ScaleSightProcessor::allNamesId, allNamesButton);

    updateButton.onClick = [this] { updateButtonClicked(); };
    addAndMakeVisible (updateButton);
    proc.updater->addChangeListener (this);
    refreshUpdateButton();
    proc.updater->checkOncePerSession();

    setResizable (true, true);
    setResizeLimits (820, 480, 2400, 1400);
    setSize (proc.editorWidth, proc.editorHeight);

    refreshAnalysis();
    startTimerHz (30);
}

ScaleSightEditor::~ScaleSightEditor()
{
    stopTimer();
    keyboardState.removeListener (this);
    proc.updater->removeChangeListener (this);

    // release any key still held with the mouse, so it doesn't hang
    for (int n = 0; n < 128; ++n)
        if (clickedNotes[(size_t) n])
            proc.addUiNote (n, false);

    setLookAndFeel (nullptr);
}

//==============================================================================
void ScaleSightEditor::handleNoteOn (juce::MidiKeyboardState*, int, int note, float)
{
    if (syncing)
        return;

    clickedNotes.set ((size_t) note);
    proc.addUiNote (note, true);
}

void ScaleSightEditor::handleNoteOff (juce::MidiKeyboardState*, int, int note, float)
{
    if (syncing)
        return;

    clickedNotes.reset ((size_t) note);
    proc.addUiNote (note, false);
}

void ScaleSightEditor::syncKeyboard()
{
    // Make the keyboard show: notes sounding (from the audio side) + keys held with the mouse.
    // In the 1-octave view, notes from every octave land on that octave (C5..B5).
    const auto& held = proc.analysis.result().held;
    const bool folded = proc.keyboardOctaves() == 1;
    const juce::ScopedValueSetter<bool> svs (syncing, true);

    std::array<bool, 12> heldPc {};
    for (int n = 0; n < 128; ++n)
        if (held[(size_t) n])
            heldPc[(size_t) (n % 12)] = true;

    for (int n = 0; n < 128; ++n)
    {
        const bool sounding = folded ? (n >= 60 && n <= 71 && heldPc[(size_t) (n % 12)]) : held[(size_t) n];
        const bool want = sounding || clickedNotes[(size_t) n];
        if (want != keyboardState.isNoteOn (1, n))
        {
            if (want) keyboardState.noteOn (1, n, 1.0f);
            else      keyboardState.noteOff (1, n, 0.0f);
        }
    }
}

void ScaleSightEditor::timerCallback()
{
    syncKeyboard();
    refreshAnalysis();
    refreshMidiLight();
}

void ScaleSightEditor::refreshAnalysis()
{
    const auto& r = proc.analysis.result();
    const auto spelling = proc.currentSpelling();
    const auto shown = proc.currentScale();
    const bool following = proc.params.getRawParameterValue (ScaleSightProcessor::followBestId)->load() >= 0.5f;

    keyboard.setOctaves (proc.keyboardOctaves());
    keyboard.setSpelling (spelling);
    const auto scaleSet = shown ? scalesight::scaleNotes (shown->root, shown->type) : scalesight::PitchClassSet();
    keyboard.setScale (scaleSet, shown ? shown->root : -1);
    keyboard.setShowAllNames (proc.params.getRawParameterValue (ScaleSightProcessor::allNamesId)->load() >= 0.5f);

    // Out-of-scale notes worth trying, from the last chord played (it stays after you let go).
    juce::String hint, colourText, approachText;
    if (r.lastChord)
    {
        const auto s = scalesight::suggestFor (*r.lastChord, scaleSet);
        keyboard.setSuggestions (s.colour, s.approach);

        const juce::String target (r.lastChord->name (spelling));
        if (! s.colour.isEmpty())
            colourText = shown ? "Outside the scale, works over " + target : "Adds colour to " + target;
        if (s.approachChord)
        {
            const juce::String lead (s.approachChord->name (spelling));
            approachText = "Leads into " + target + " (" + lead + ")";
            hint = "Lead-in: " + lead + juce::String (juce::CharPointer_UTF8 (" \xe2\x86\x92 ")) + target;   // arrow
        }
    }
    else
    {
        keyboard.setSuggestions ({}, {});
    }
    setLegend (colourText, approachText);
    controls.setFollowing (following);
    finder.setShownScale (shown ? shown->root : -1, shown ? shown->type : scalesight::ScaleType::major);

    // Cheap to rebuild every frame; ChordDisplay only repaints when something changed.
    // (The spelling can change without new analysis, e.g. when a different scale is shown.)
    juce::StringArray names;
    for (int n : r.heldNotes)
        names.add (scalesight::pitchClassName (n, spelling));

    chordDisplay.setContent (r.chord ? juce::String (r.chord->name (spelling)) : juce::String(),
                             names.joinIntoString ("  "), r.sustain,
                             shown ? juce::String (scalesight::scaleName (shown->root, shown->type)) : juce::String(),
                             hint);

    if (r.serial != lastSerial)
    {
        lastSerial = r.serial;
        finder.setMatches (r.matches);
    }
}

void ScaleSightEditor::setLegend (const juce::String& colourText, const juce::String& approachText)
{
    if (colourText == legendColour && approachText == legendApproach)
        return;

    legendColour = colourText;
    legendApproach = approachText;
    repaint (legendArea);
}

void ScaleSightEditor::refreshMidiLight()
{
    std::uint32_t total = 0;
    for (auto& c : proc.notes.noteOnCount)
        total += c.load (std::memory_order_relaxed);

    const float before = activity;
    activity = (total != lastNoteOnTotal) ? 1.0f : juce::jmax (0.0f, activity - 0.12f);
    lastNoteOnTotal = total;

    if (! juce::exactlyEqual (activity, before))
        repaint (getLocalBounds().removeFromTop (headerHeight));
}

//==============================================================================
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
        case State::checking:         text = "Checking..."; enabled = false; break;
        case State::upToDate:         text = "Up to date"; tip = "Click to check again."; break;
        case State::updateAvailable:  text = "Update to v" + s.latestVersion; highlight = true; tip = s.releaseName; break;
        case State::downloading:      text = "Downloading " + juce::String (juce::roundToInt (s.progress * 100.0f)) + "%";
                                      enabled = false; break;
        case State::installerStarted: text = "Installer started"; enabled = false;
                                      tip = "Follow the installer. When it asks, close FL Studio, then reopen your project."; break;
        case State::failed:           text = "Update check failed"; tip = s.message + " Click to try again."; break;
    }

    updateButton.setButtonText (text);
    updateButton.setTooltip (tip);
    updateButton.setEnabled (enabled);
    updateButton.setColour (juce::TextButton::buttonColourId, highlight ? Theme::accent : Theme::panel);
    updateButton.setColour (juce::TextButton::textColourOffId, highlight ? Theme::background : Theme::textDim);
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

//==============================================================================
void ScaleSightEditor::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    auto header = getLocalBounds().removeFromTop (headerHeight).reduced (20, 0);

    g.setColour (Theme::text);
    g.setFont (Theme::titleFont());
    g.drawText ("ScaleSight", header, juce::Justification::centredLeft);

    const int titleWidth = juce::GlyphArrangement::getStringWidthInt (Theme::titleFont(), "ScaleSight");
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont());
    g.drawText ("v" + Updater::currentVersion(), header.withTrimmedLeft (titleWidth + 10),
                juce::Justification::centredLeft);

    // MIDI activity light, left of the update button
    auto light = header.withTrimmedRight (updateButton.getWidth() + 16).removeFromRight (64);
    g.drawText ("MIDI", light.removeFromLeft (40), juce::Justification::centredRight);
    const auto dot = light.withSizeKeepingCentre (12, 12).toFloat();
    g.setColour (Theme::outline);
    g.fillEllipse (dot);
    g.setColour (Theme::accent.withAlpha (activity));
    g.fillEllipse (dot);

    g.setColour (Theme::outline);
    g.drawHorizontalLine (headerHeight, 0.0f, (float) getWidth());

    // legend under the keyboard: what each key colour means
    auto legend = legendArea;
    g.setFont (Theme::smallFont());

    auto item = [&] (juce::Colour colour, const juce::String& text, bool bar)
    {
        if (text.isEmpty() || legend.getWidth() < 40)
            return;

        const int textWidth = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text);
        auto swatchArea = legend.removeFromLeft (14);
        const auto swatch = bar ? swatchArea.withSizeKeepingCentre (12, 5).toFloat()
                                : swatchArea.withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (colour);
        g.fillRoundedRectangle (swatch, 2.0f);
        legend.removeFromLeft (5);
        g.setColour (Theme::textDim);
        g.drawText (text, legend.removeFromLeft (textWidth + 2), juce::Justification::centredLeft, true);
        legend.removeFromLeft (16);
    };

    const bool hasScale = proc.currentScale().has_value();
    if (hasScale)
        item (Theme::whiteKey.interpolatedWith (Theme::scaleTint, 0.6f), "In the scale", false);
    item (Theme::accent, "Playing", false);
    if (hasScale)
        item (Theme::outOfScale, "Playing, outside the scale", false);
    item (Theme::colourNote, legendColour, false);
    item (Theme::approach, legendApproach, true);
}

void ScaleSightEditor::resized()
{
    auto area = getLocalBounds();

    auto header = area.removeFromTop (headerHeight).reduced (20, 12);
    updateButton.setBounds (header.removeFromRight (180));

    area.reduce (20, 0);
    area.removeFromTop (14);

    // keyboard: about 35% of the height, at least 110 px
    auto keyboardArea = area.removeFromBottom (juce::jmax (130, (int) (getHeight() * 0.38f)));
    area.removeFromBottom (14);

    auto legendRow = keyboardArea.removeFromBottom (30).withTrimmedTop (6).withTrimmedBottom (2);
    allNamesButton.setBounds (legendRow.removeFromRight (140));
    legendArea = legendRow;
    keyboard.setBounds (keyboardArea);

    auto controlArea = area.removeFromBottom (36);
    area.removeFromBottom (12);
    controls.setBounds (controlArea);

    auto finderArea = area.removeFromRight (juce::jlimit (260, 380, area.getWidth() / 3));
    area.removeFromRight (14);
    finder.setBounds (finderArea);
    chordDisplay.setBounds (area);

    proc.editorWidth  = getWidth();
    proc.editorHeight = getHeight();
}
