#include "PluginEditor.h"
#include "Theme.h"
#include "scalesight/Harmony.h"
#include "scalesight/PitchClass.h"
#include "scalesight/Suggestions.h"

using P = ScaleSightProcessor;

namespace
{
    constexpr int headerHeight = 56;
    constexpr int middleHeight = 228, ideasHeight = 46, recentHeight = 30, controlsHeight = 40, legendHeight = 30;
    constexpr int margin = 20;
    constexpr int maxSuggestions = 3;   // the strongest few, so the keyboard doesn't flood with yellow

    juce::LookAndFeel_V4::ColourScheme darkScheme()
    {
        // windowBackground, widgetBackground, menuBackground, outline, defaultText,
        // defaultFill, highlightedText, highlightedFill, menuText
        return { Theme::background, Theme::panel, Theme::panel, Theme::outline, Theme::text,
                 Theme::panelHover, Theme::background, Theme::accent, Theme::text };
    }

    juce::String utf8 (const std::string& s)   { return juce::String (juce::CharPointer_UTF8 (s.c_str())); }

    const juce::String arrow (juce::CharPointer_UTF8 (" \xe2\x86\x92 "));
}

ScaleSightEditor::ScaleSightEditor (ScaleSightProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      controls (p.params),
      settings (p)
{
    lookAndFeel.setColourScheme (darkScheme());
    lookAndFeel.setColour (juce::ComboBox::backgroundColourId, Theme::panel);
    lookAndFeel.setColour (juce::ComboBox::outlineColourId, Theme::outline);
    lookAndFeel.setColour (juce::ComboBox::arrowColourId, Theme::textDim);
    lookAndFeel.setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::accent.withAlpha (0.3f));
    lookAndFeel.setColour (juce::TooltipWindow::backgroundColourId, Theme::panelHover);
    lookAndFeel.setColour (juce::TooltipWindow::textColourId, Theme::text);
    lookAndFeel.setColour (juce::TextButton::buttonColourId, Theme::panel);
    lookAndFeel.setColour (juce::TextButton::textColourOffId, Theme::text);
    setLookAndFeel (&lookAndFeel);

    content.onPaint = [this] (juce::Graphics& g) { paintContent (g); };
    content.onResize = [this] { layoutContent(); };
    addAndMakeVisible (content);

    for (auto* c : std::initializer_list<juce::Component*> { &chordDisplay, &chordIdeas, &finder, &recentChords,
                                                            &controls, &keyboard, &updateButton, &freezeButton,
                                                            &settingsButton })
        content.addAndMakeVisible (c);
    content.addChildComponent (settings);

    finder.onMatchClicked = [this] (const scalesight::ScaleMatch& m)
    {
        const auto shown = proc.currentScale();
        const bool alreadyShown = shown && shown->root == m.root && shown->type == m.type && ! proc.isOn (P::followBestId);

        // Clicking the scale that's already shown turns the highlight off again.
        proc.chooseScale (alreadyShown ? -1 : m.root, m.type);
        refreshAnalysis();
    };
    finder.onReset = [this]
    {
        proc.analysis.resetHistory();
        viewedRecent = -1;
        refreshAnalysis();
    };

    chordIdeas.onClick = [this] (const ChordIdeas::Idea& idea) { playChord (idea.notes); };
    recentChords.onClick = [this] (int index)
    {
        viewedRecent = (index == viewedRecent) ? -1 : index;
        frozenChord.reset();
        refreshFreezeButton();
        refreshAnalysis();
    };
    controls.onOctaveShift = [this] (int delta) { shiftOctave (delta); };

    freezeButton.setTooltip ("Keep the current chord and its suggestions on screen while you try notes.");
    freezeButton.onClick = [this] { toggleFreeze(); };
    settingsButton.setTooltip ("Colours, key size, labels, zoom and more.");
    settingsButton.onClick = [this] { toggleSettings(); };
    settings.onClose = [this] { toggleSettings(); };

    keyboardState.addListener (this);

    updateButton.onClick = [this] { updateButtonClicked(); };
    proc.updater->addChangeListener (this);
    refreshUpdateButton();
    proc.updater->checkOncePerSession();

    setResizable (true, true);
    applyWindowSize();

    refreshAnalysis();
    startTimerHz (30);
}

ScaleSightEditor::~ScaleSightEditor()
{
    stopTimer();
    keyboardState.removeListener (this);
    proc.updater->removeChangeListener (this);

    // release any key still held with the mouse or by a chord idea, so it doesn't hang
    for (int n = 0; n < 128; ++n)
        if (clickedNotes[(size_t) n])
            proc.addUiNote (n, false);
    for (int n : auditionNotes)
        proc.addUiNote (n, false);

    setLookAndFeel (nullptr);
}

//==============================================================================
int ScaleSightEditor::fixedHeight() const
{
    if (compact)
        return headerHeight + 8 + 12;

    return headerHeight + 14 + middleHeight + 10 + recentHeight + 8 + controlsHeight + 8   // above the keyboard
         + legendHeight + 6;                                                                 // below it
}

int ScaleSightEditor::minWidth() const
{
    return compact ? 560 : 960;
}

void ScaleSightEditor::applyWindowSize()
{
    const juce::ScopedValueSetter<bool> svs (adjustingSize, true);

    zoom = (float) juce::jlimit (75, 150, juce::roundToInt (proc.setting (P::zoomId))) / 100.0f;
    compact = proc.isOn (P::compactId);
    appliedKeyHeight = juce::jlimit (110, 300, juce::roundToInt (proc.setting (P::keyHeightId)));

    const int logicalWidth = juce::jlimit (minWidth(), 2400, proc.editorWidth);
    const int fixed = fixedHeight();

    setResizeLimits (juce::roundToInt ((float) minWidth() * zoom), juce::roundToInt ((float) (fixed + 110) * zoom),
                     juce::roundToInt (2400.0f * zoom), juce::roundToInt ((float) (fixed + 300) * zoom));
    setSize (juce::roundToInt ((float) logicalWidth * zoom), juce::roundToInt ((float) (fixed + appliedKeyHeight) * zoom));
    resized();
}

void ScaleSightEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale (zoom));
    content.setBounds (0, 0, juce::roundToInt ((float) getWidth() / zoom), juce::roundToInt ((float) getHeight() / zoom));

    proc.editorWidth = content.getWidth();
    proc.editorHeight = content.getHeight();

    // Dragging the window taller or shorter changes the key height.
    if (! adjustingSize)
    {
        const int keyHeight = juce::jlimit (110, 300, content.getHeight() - fixedHeight());
        if (keyHeight != appliedKeyHeight)
        {
            appliedKeyHeight = keyHeight;
            proc.changeSetting (P::keyHeightId, (float) keyHeight);
        }
    }
}

void ScaleSightEditor::layoutContent()
{
    auto area = content.getLocalBounds();

    auto header = area.removeFromTop (headerHeight).reduced (margin, 12);
    updateButton.setBounds (header.removeFromRight (170));
    header.removeFromRight (8);
    settingsButton.setBounds (header.removeFromRight (84));
    header.removeFromRight (8);
    freezeButton.setBounds (header.removeFromRight (74));

    settings.setBounds (content.getLocalBounds().withTrimmedTop (headerHeight + 1)
                                                .removeFromRight (SettingsPanel::panelWidth));

    for (auto* c : std::initializer_list<juce::Component*> { &chordDisplay, &chordIdeas, &finder, &recentChords, &controls })
        c->setVisible (! compact);

    area.reduce (margin, 0);

    if (compact)
    {
        area.removeFromTop (8);
        area.removeFromBottom (12);
        keyboard.setBounds (area);
        legendArea = {};
        return;
    }

    area.removeFromTop (14);
    auto middle = area.removeFromTop (middleHeight);
    area.removeFromTop (10);
    recentChords.setBounds (area.removeFromTop (recentHeight));
    area.removeFromTop (8);
    controls.setBounds (area.removeFromTop (controlsHeight));
    area.removeFromTop (8);

    area.removeFromBottom (6);
    legendArea = area.removeFromBottom (legendHeight).withTrimmedTop (6);
    keyboard.setBounds (area);

    finder.setBounds (middle.removeFromRight (300));
    middle.removeFromRight (14);
    chordDisplay.setBounds (middle);
    chordDisplay.setBottomReserve (ideasHeight + 14);
    chordIdeas.setBounds (middle.removeFromBottom (ideasHeight + 12).reduced (12, 0).withTrimmedBottom (12));
}

//==============================================================================
juce::Range<int> ScaleSightEditor::keyRange() const
{
    const int octaves = proc.keyboardOctaves();
    if (octaves <= 1)
        return { 60, 71 };   // C5..B5: every octave folds onto it

    // the rest end on a C, around middle C (C5 = MIDI 60 in FL Studio)
    static constexpr int lows[]  { 0, 0, 48, 48, 36, 36, 24, 12 };
    static constexpr int highs[] { 0, 0, 72, 84, 84, 96, 96, 96 };
    int lo = lows[octaves], hi = highs[octaves];

    if (octaves <= 4)   // small views can be moved up and down
    {
        int shift = juce::roundToInt (proc.setting (P::octaveShiftId));
        shift = juce::jlimit (-lo / 12, (127 - hi) / 12, shift);
        lo += 12 * shift;
        hi += 12 * shift;
    }
    return { lo, hi };
}

void ScaleSightEditor::shiftOctave (int delta)
{
    const int now = juce::roundToInt (proc.setting (P::octaveShiftId));
    const auto range = keyRange();
    if ((delta < 0 && range.getStart() < 12) || (delta > 0 && range.getEnd() + 12 > 127))
        return;
    proc.changeSetting (P::octaveShiftId, (float) juce::jlimit (-3, 3, now + delta));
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

void ScaleSightEditor::playChord (const std::vector<int>& pitchClasses)
{
    // end the last one first
    for (int n : auditionNotes)
        proc.addUiNote (n, false);
    auditionNotes.clear();

    // a close voicing, root between C4 and B4
    int prev = -1;
    for (int pc : pitchClasses)
    {
        int n = prev < 0 ? 48 + scalesight::wrapPitchClass (pc) : prev + 1 + scalesight::wrapPitchClass (pc - prev - 1);
        auditionNotes.push_back (n);
        proc.addUiNote (n, true);
        prev = n;
    }

    const int id = ++auditionId;
    juce::Component::SafePointer<ScaleSightEditor> safeThis (this);
    juce::Timer::callAfterDelay (700, [safeThis, id]
    {
        if (safeThis == nullptr || safeThis->auditionId != id)
            return;
        for (int n : safeThis->auditionNotes)
            safeThis->proc.addUiNote (n, false);
        safeThis->auditionNotes.clear();
    });
}

void ScaleSightEditor::toggleFreeze()
{
    if (frozenChord)
    {
        frozenChord.reset();
    }
    else
    {
        const auto& r = proc.analysis.result();
        const auto& recent = r.recentChords;
        if (viewedRecent >= 0 && viewedRecent < (int) recent.size())
            frozenChord = recent[(size_t) viewedRecent];
        else
            frozenChord = r.chord ? r.chord : r.lastChord;
        viewedRecent = -1;
    }
    refreshFreezeButton();
    refreshAnalysis();
}

void ScaleSightEditor::refreshFreezeButton()
{
    const bool on = frozenChord.has_value();
    freezeButton.setColour (juce::TextButton::buttonColourId, on ? Theme::accent : Theme::panel);
    freezeButton.setColour (juce::TextButton::textColourOffId, on ? Theme::background : Theme::text);
    freezeButton.setButtonText (on ? "Frozen" : "Freeze");
}

void ScaleSightEditor::toggleSettings()
{
    settings.setVisible (! settings.isVisible());
    if (settings.isVisible())
        settings.toFront (false);
    settingsButton.setColour (juce::TextButton::buttonColourId, settings.isVisible() ? Theme::panelHover : Theme::panel);
}

void ScaleSightEditor::syncKeyboard()
{
    // Make the keyboard show: notes sounding (from the audio side) + keys held with the mouse.
    // In the 1-octave view, notes from every octave land on that octave (C5..B5).
    const auto& held = proc.analysis.result().held;
    const bool folded = proc.keyboardOctaves() == 1;
    const juce::ScopedValueSetter<bool> svs (syncing, true);

    std::array<bool, 12> heldPc {};
    std::array<std::uint8_t, 128> velocities {};
    for (int n = 0; n < 128; ++n)
        if (held[(size_t) n])
        {
            const auto v = proc.notes.velocity[(size_t) n].load (std::memory_order_relaxed);
            heldPc[(size_t) (n % 12)] = true;
            velocities[(size_t) n] = v;
            if (folded)
                velocities[(size_t) (60 + n % 12)] = juce::jmax (velocities[(size_t) (60 + n % 12)], v);
        }

    for (int n = 0; n < 128; ++n)
    {
        const bool sounding = folded ? (n >= 60 && n <= 71 && heldPc[(size_t) (n % 12)]) : held[(size_t) n];
        const bool want = sounding || clickedNotes[(size_t) n];
        if (clickedNotes[(size_t) n] && velocities[(size_t) n] == 0)
            velocities[(size_t) n] = 100;
        if (want != keyboardState.isNoteOn (1, n))
        {
            if (want) keyboardState.noteOn (1, n, 1.0f);
            else      keyboardState.noteOff (1, n, 0.0f);
        }
    }

    keyboard.setVelocities (velocities);
}

void ScaleSightEditor::timerCallback()
{
    // settings that change the window size
    const bool sizeChanged = juce::jlimit (75, 150, juce::roundToInt (proc.setting (P::zoomId))) != juce::roundToInt (zoom * 100.0f)
                          || proc.isOn (P::compactId) != compact
                          || juce::roundToInt (proc.setting (P::keyHeightId)) != appliedKeyHeight;
    if (sizeChanged)
        applyWindowSize();

    syncKeyboard();
    refreshAnalysis();
    refreshMidiLight();
}

void ScaleSightEditor::refreshAnalysis()
{
    const auto& r = proc.analysis.result();
    const auto spelling = proc.currentSpelling();
    const auto shown = proc.currentScale();
    const bool following = proc.isOn (P::followBestId);
    const bool holding = ! r.heldNotes.empty();

    // A new chord ends looking at an older one from the Recent strip.
    if (r.lastChord != lastChordSeen)
    {
        lastChordSeen = r.lastChord;
        viewedRecent = -1;
    }
    if (viewedRecent >= (int) r.recentChords.size())
        viewedRecent = -1;

    // The keyboard's look, from the settings
    KeyboardView::Look look;
    look.scale = proc.colours[P::scaleColour];
    look.suggestion = proc.colours[P::suggestColour];
    look.playing = proc.colours[P::playingColour];
    look.outside = proc.colours[P::outsideColour];
    look.scaleStrength = proc.setting (P::scaleStrengthId) / 100.0f;
    look.suggestStrength = proc.setting (P::suggestStrengthId) / 100.0f;
    look.labels = (KeyboardView::Labels) juce::jlimit (0, 2, juce::roundToInt (proc.setting (P::labelsId)));
    look.velocityShading = proc.isOn (P::velocityId);
    keyboard.setLook (look);
    keyboard.setBlackKeyLength (proc.setting (P::blackKeyLenId) / 100.0f);

    const auto range = keyRange();
    keyboard.setRange (range.getStart(), range.getEnd());
    const int octaves = proc.keyboardOctaves();
    controls.setOctaveArrows (octaves >= 2 && octaves <= 4 && range.getStart() >= 12,
                              octaves >= 2 && octaves <= 4 && range.getEnd() + 12 <= 127);
    controls.setSnapAvailable (proc.isOn (P::passThroughId) && shown.has_value());

    // The shown scale
    keyboard.setSpelling (spelling);
    const auto scaleSet = shown ? scalesight::scaleNotes (shown->root, shown->type) : scalesight::PitchClassSet();
    std::array<int, 12> degrees {};
    if (shown)
        for (int pc = 0; pc < 12; ++pc)
            degrees[(size_t) pc] = scalesight::scaleDegree (pc, shown->root, shown->type);
    const juce::String scaleName = shown ? utf8 (scalesight::scaleName (shown->root, shown->type)) : juce::String();
    keyboard.setScale (scaleSet, shown ? shown->root : -1, degrees, scaleName);

    // Which chord the suggestions are for: frozen > picked from Recent > the last one played
    // (unless "hide when you let go" is on and nothing is held).
    std::optional<scalesight::Chord> focus;
    if (frozenChord)
        focus = frozenChord;
    else if (viewedRecent >= 0)
        focus = r.recentChords[(size_t) viewedRecent];
    else if (holding || ! proc.isOn (P::hideOnReleaseId))
        focus = r.lastChord;

    juce::String hint, colourText, approachText, target, lead;
    if (focus)
    {
        const auto s = scalesight::suggestFor (*focus, scaleSet, maxSuggestions);
        target = utf8 (focus->name (spelling));
        if (! s.colour.isEmpty())
            colourText = "Sounds good over " + target;
        if (s.approachChord)
        {
            lead = utf8 (s.approachChord->name (spelling));
            approachText = "Leads into " + target + " (" + lead + ")";
            hint = "Lead-in: " + lead + arrow + target;
        }
        keyboard.setSuggestions (s.colour, s.approach, target, lead);
    }
    else
    {
        keyboard.setSuggestions ({}, {}, {}, {});
    }
    setLegend (colourText, approachText);
    controls.setFollowing (following);
    finder.setShownScale (shown ? shown->root : -1, shown ? shown->type : scalesight::ScaleType::major);

    // The chord card. After you let go, the last chord stays, dimmed.
    juce::String chordName;
    bool dimmed = false;
    if (frozenChord)            chordName = utf8 (frozenChord->name (spelling));
    else if (viewedRecent >= 0) chordName = target;
    else if (r.chord)           chordName = utf8 (r.chord->name (spelling));
    else if (r.lastChord)     { chordName = utf8 (r.lastChord->name (spelling)); dimmed = true; }

    juce::StringArray names;
    for (int n : r.heldNotes)
        names.add (scalesight::pitchClassName (n, spelling));

    // Cheap to rebuild every frame; ChordDisplay only repaints when something changed.
    chordDisplay.setContent (chordName, names.joinIntoString ("  "), r.sustain,
                             scaleName, hint, dimmed, frozenChord.has_value());

    if (compact && chordName != compactChord)
    {
        compactChord = chordName;
        content.repaint (0, 0, content.getWidth(), headerHeight);
    }

    // Chord ideas: the chords of the shown scale
    std::vector<ChordIdeas::Idea> ideas;
    if (shown)
    {
        const auto chords = scalesight::diatonicChords (shown->root, shown->type);
        const auto onChord = focus ? focus : r.lastChord;
        int current = -1;
        if (onChord)
            for (const auto& c : chords)
                if (c.chord.root == onChord->root)
                    current = c.degree;
        const auto next = scalesight::likelyNextDegrees (current);

        for (const auto& c : chords)
        {
            ChordIdeas::Idea idea;
            idea.name = utf8 (c.chord.name (spelling));
            idea.roman = utf8 (c.roman);
            idea.notes = c.notes;
            idea.current = c.degree == current;
            idea.likely = std::find (next.begin(), next.end(), c.degree) != next.end();
            ideas.push_back (std::move (idea));
        }
    }
    chordIdeas.setIdeas (ideas, shown ? "This scale has no 7-note chords to suggest."
                                      : "Pick a scale (or tick Follow best match) to see chord ideas.");

    // Recent chords
    juce::StringArray recent;
    for (const auto& c : r.recentChords)
        recent.add (utf8 (c.name (spelling)));
    recentChords.setChords (recent, viewedRecent);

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
    content.repaint (legendArea);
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
        content.repaint (0, 0, content.getWidth(), headerHeight);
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
void ScaleSightEditor::paintContent (juce::Graphics& g)
{
    g.fillAll (Theme::background);

    auto header = juce::Rectangle<int> (0, 0, content.getWidth(), headerHeight).reduced (margin, 0);

    g.setColour (Theme::text);
    g.setFont (Theme::titleFont());
    g.drawText ("ScaleSight", header, juce::Justification::centredLeft);

    const int titleWidth = juce::GlyphArrangement::getStringWidthInt (Theme::titleFont(), "ScaleSight");
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont());
    g.drawText ("v" + Updater::currentVersion(), header.withTrimmedLeft (titleWidth + 10),
                juce::Justification::centredLeft);

    // MIDI activity light, left of the Freeze button
    auto light = header.withRight (freezeButton.getX() - 12).removeFromRight (64);
    g.drawText ("MIDI", light.removeFromLeft (40), juce::Justification::centredRight);
    const auto dot = light.withSizeKeepingCentre (12, 12).toFloat();
    g.setColour (Theme::outline);
    g.fillEllipse (dot);
    g.setColour (proc.colours[P::playingColour].withAlpha (activity));
    g.fillEllipse (dot);

    // compact mode: the chord name in the header
    if (compact && compactChord.isNotEmpty())
    {
        g.setColour (Theme::text);
        g.setFont (Theme::boldFont (22.0f));
        g.drawText (compactChord, header.withTrimmedLeft (titleWidth + 70).withRight (light.getX() - 90),
                    juce::Justification::centred, true);
    }

    g.setColour (Theme::outline);
    g.drawHorizontalLine (headerHeight, 0.0f, (float) content.getWidth());

    if (compact)
        return;

    // legend under the keyboard: what each key colour means
    auto legend = legendArea;
    g.setFont (Theme::smallFont());

    auto item = [&] (juce::Colour colour, const juce::String& text, bool bar)
    {
        if (text.isEmpty())
            return;

        const int textWidth = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text);
        if (legend.getWidth() < textWidth + 20)
            return;

        auto swatchArea = legend.removeFromLeft (14);
        const auto swatch = bar ? swatchArea.withSizeKeepingCentre (12, 5).toFloat()
                                : swatchArea.withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (colour);
        g.fillRoundedRectangle (swatch, 2.0f);
        legend.removeFromLeft (5);
        g.setColour (Theme::textDim);
        g.drawText (text, legend.removeFromLeft (textWidth + 2), juce::Justification::centredLeft, false);
        legend.removeFromLeft (16);
    };

    const float scaleStrength = proc.setting (P::scaleStrengthId) / 100.0f;
    const float suggestStrength = proc.setting (P::suggestStrengthId) / 100.0f;
    const bool hasScale = proc.currentScale().has_value();
    if (hasScale)
        item (Theme::whiteKey.interpolatedWith (proc.colours[P::scaleColour], 0.15f + 0.7f * scaleStrength), "In the scale", false);
    item (proc.colours[P::playingColour], "Playing", false);
    if (hasScale)
        item (proc.colours[P::outsideColour], "Playing, outside the scale", false);
    item (Theme::whiteKey.interpolatedWith (proc.colours[P::suggestColour], 0.06f + 0.5f * suggestStrength), legendColour, false);
    item (Theme::approach, legendApproach, true);

    const juce::String hoverHint ("Hover a key for details");
    if (legend.getWidth() > juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), hoverHint) + 10)
    {
        g.setColour (Theme::textDim.withAlpha (0.6f));
        g.drawText (hoverHint, legend, juce::Justification::centredRight, false);
    }
}
