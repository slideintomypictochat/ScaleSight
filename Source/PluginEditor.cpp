#include "PluginEditor.h"
#include "Theme.h"
#include "scalesight/Harmony.h"
#include "scalesight/Moves.h"
#include "scalesight/PitchClass.h"
#include "scalesight/Suggestions.h"

using P = ScaleSightProcessor;

namespace
{
    constexpr int headerHeight = 56;
    constexpr int middleHeight = 228, ideasHeight = 46, recentHeight = 30, controlsHeight = 40, legendHeight = 30;
    constexpr int movesHeight = 44;
    // compact window
    constexpr int compactHeaderHeight = 40, captionHeight = 22, modesHeight = 122, bandHeight = 100, nextHeight = 54;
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

    /** "G# Natural Minor" -> "G# Minor", for the small window. */
    juce::String shortScale (const juce::String& s)   { return s.replace (" Natural Minor", " Minor"); }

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
                                                            &settingsButton, &movesBar, &scaleButton, &homeButton,
                                                            &followChordButton, &modes, &chordBand, &freezeIcon,
                                                            &settingsIcon, &resetIcon })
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
        frozenChord.reset();
        refreshFreezeButton();
        refreshAnalysis();
    };
    resetIcon.setTooltip ("Reset: forget what you've played (the scale match, Home and the chords before), "
                          "e.g. after messing around.");
    resetIcon.onClick = [this] { finder.onReset(); };

    chordIdeas.onClick = [this] (const ChordIdeas::Idea& idea) { playChord (idea.notes); };
    recentChords.onClick = [this] (int index)
    {
        viewedRecent = (index == viewedRecent) ? -1 : index;
        frozenChord.reset();
        refreshFreezeButton();
        refreshAnalysis();
    };
    controls.onOctaveShift = [this] (int delta) { shiftOctave (delta); };
    recentChords.onRightClick = [this] (int index)
    {
        const auto& recent = proc.analysis.result().recentChords;
        if (index >= 0 && index < (int) recent.size())
            proc.analysis.pinHome (recent[(size_t) index]);
        refreshAnalysis();
    };

    movesBar.onHover = [this] (int index) { hoveredMove = index; refreshPreview(); };
    movesBar.onClick = [this] (int index)
    {
        if (index < 0 || index >= (int) plan.moves.size())
            return;
        std::vector<int> pcs;
        for (int n : scalesight::voicing (plan.moves[(size_t) index].chord))
            pcs.push_back (n % 12);
        playChord (pcs);
    };

    scaleButton.setTooltip ("The scale shown on the keys. Click to pick one from what you've played, "
                            "or to follow the best match.");
    scaleButton.onClick = [this] { showScaleMenu(); };
    homeButton.setTooltip ("Home: the chord you keep coming back to. ScaleSight works it out as you play; "
                           "click to pick it yourself.");
    homeButton.onClick = [this] { showHomeMenu(); };
    followChordButton.setClickingTogglesState (true);
    followChordButton.setTooltip ("Follow the chord: the green line shows a scale that suits each chord as you "
                                  "play it (e.g. Fmaj7 -> F Lydian), for songs that don't stay in one scale.");
    followChordButton.setColour (juce::TextButton::buttonOnColourId, Theme::scaleTint.withAlpha (0.25f));
    followChordButton.setColour (juce::TextButton::textColourOnId, Theme::scaleTint);
    followChordAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        proc.params, P::followChordId, followChordButton);
    for (auto* b : { &scaleButton, &homeButton })
        b->setColour (juce::TextButton::textColourOffId, Theme::text);

    freezeButton.setTooltip ("Keep the current chord and its suggestions on screen while you try notes.");
    freezeButton.onClick = [this] { toggleFreeze(); };
    freezeIcon.setTooltip (freezeButton.getTooltip());
    freezeIcon.onClick = [this] { toggleFreeze(); };
    settingsButton.setTooltip ("Colours, key size, labels, zoom and more.");
    settingsButton.onClick = [this] { toggleSettings(); };
    settingsIcon.setTooltip (settingsButton.getTooltip());
    settingsIcon.onClick = [this] { toggleSettings(); };

    modes.onMode = [this] (ScaleModes::Mode m) { setScaleMode (m); };
    modes.onMenu = [this] (ScaleModes::Mode m, juce::Rectangle<int> area)
    {
        showMatchesMenu (m == ScaleModes::Mode::manual, area);
    };
    chordBand.onHome = [this] (juce::Rectangle<int> area) { showHomeMenu (area); };
    chordBand.onSwap = [this] { swapRelative(); };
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
        return compactHeaderHeight + captionHeight + modesHeight + bandHeight + nextHeight;

    return headerHeight + 14 + middleHeight + 8 + movesHeight + 6 + recentHeight + 8 + controlsHeight + 8   // above the keyboard
         + legendHeight + 6;                                                                                  // below it
}

int ScaleSightEditor::minWidth() const
{
    return compact ? 520 : 960;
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
    for (auto* c : std::initializer_list<juce::Component*> { &modes, &chordBand, &freezeIcon, &settingsIcon, &resetIcon })
        c->setVisible (compact);
    for (auto* c : std::initializer_list<juce::Component*> { &freezeButton, &settingsButton, &homeButton, &followChordButton })
        c->setVisible (! compact);
    scaleButton.setVisible (false);

    if (compact)
    {
        auto area = content.getLocalBounds();
        auto header = area.removeFromTop (compactHeaderHeight).reduced (10, 6);
        settingsIcon.setBounds (header.removeFromRight (28));
        header.removeFromRight (4);
        freezeIcon.setBounds (header.removeFromRight (28));
        header.removeFromRight (4);
        resetIcon.setBounds (header.removeFromRight (28));

        const auto st = proc.updater->getSnapshot().state;
        const bool showUpdate = st == Updater::State::updateAvailable || st == Updater::State::downloading
                             || st == Updater::State::installerStarted || st == Updater::State::failed;
        updateButton.setVisible (showUpdate);
        if (showUpdate)
            updateButton.setBounds (header.withTrimmedLeft (34).removeFromLeft (120).reduced (0, 2));
        compactTextArea = {};

        area.removeFromTop (captionHeight);
        modes.setBounds (area.removeFromTop (modesHeight).withTrimmedTop (5).withTrimmedBottom (6));
        chordBand.setBounds (area.removeFromTop (bandHeight));
        movesBar.setBounds (area.removeFromTop (nextHeight).reduced (12, 9));
        keyboard.setBounds (area);
        legendArea = {};

        settings.setBounds (content.getLocalBounds().withTrimmedTop (compactHeaderHeight + 1)
                                                    .removeFromRight (juce::jmin (SettingsPanel::panelWidth, content.getWidth())));
        for (auto* c : std::initializer_list<juce::Component*> { &chordDisplay, &chordIdeas, &finder, &recentChords, &controls })
            c->setVisible (false);
        return;
    }

    auto area = content.getLocalBounds();
    const int top = compact ? compactHeaderHeight : headerHeight;

    auto header = area.removeFromTop (top).reduced (compact ? 12 : margin, compact ? 9 : 12);
    const bool showUpdate = ! compact || proc.updater->getSnapshot().state == Updater::State::updateAvailable
                                      || proc.updater->getSnapshot().state == Updater::State::downloading
                                      || proc.updater->getSnapshot().state == Updater::State::installerStarted;
    updateButton.setVisible (showUpdate);
    if (showUpdate)
    {
        updateButton.setBounds (header.removeFromRight (compact ? 120 : 170));
        header.removeFromRight (8);
    }
    settingsButton.setBounds (header.removeFromRight (compact ? 72 : 84));
    header.removeFromRight (6);
    freezeButton.setBounds (header.removeFromRight (compact ? 64 : 74));
    header.removeFromRight (compact ? 30 : 76);   // the MIDI light
    followChordButton.setBounds (header.removeFromRight (compact ? 100 : 110));
    header.removeFromRight (6);
    homeButton.setBounds (header.removeFromRight (compact ? 108 : 120));
    scaleButton.setVisible (compact);
    if (compact)
    {
        header.removeFromRight (6);
        scaleButton.setBounds (header.removeFromRight (136));
    }
    compactTextArea = header;

    settings.setBounds (content.getLocalBounds().withTrimmedTop (top + 1)
                                                .removeFromRight (SettingsPanel::panelWidth));

    for (auto* c : std::initializer_list<juce::Component*> { &chordDisplay, &chordIdeas, &finder, &recentChords, &controls })
        c->setVisible (! compact);

    if (compact)
    {
        area.reduce (12, 0);
        area.removeFromTop (6);
        movesBar.setBounds (area.removeFromTop (movesHeight));
        area.removeFromTop (6);
        area.removeFromBottom (10);
        keyboard.setBounds (area);
        legendArea = {};
        return;
    }

    area.reduce (margin, 0);
    area.removeFromTop (14);
    auto middle = area.removeFromTop (middleHeight);
    area.removeFromTop (8);
    movesBar.setBounds (area.removeFromTop (movesHeight));
    area.removeFromTop (6);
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
    freezeIcon.setToggleState (on, juce::dontSendNotification);
}

void ScaleSightEditor::toggleSettings()
{
    settings.setVisible (! settings.isVisible());
    if (settings.isVisible())
        settings.toFront (false);
    settingsButton.setColour (juce::TextButton::buttonColourId, settings.isVisible() ? Theme::panelHover : Theme::panel);
    settingsIcon.setToggleState (settings.isVisible(), juce::dontSendNotification);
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

#if JUCE_WINDOWS
namespace juce { bool juce_isRunningInWine(); }   // JUCE's own check: ntdll.dll exports wine_get_version
#endif

void ScaleSightEditor::timerCallback()
{
   #if JUCE_WINDOWS
    // Under Wine, Direct2D draws through DirectComposition, which Wine doesn't really have: the
    // window stays grey. JUCE 9 already picks its software renderer there; this makes sure of it.
    if (! rendererChecked)
        if (auto* peer = getPeer())
        {
            rendererChecked = true;
            if (juce::juce_isRunningInWine() && peer->getCurrentRenderingEngine() != 0)
                peer->setCurrentRenderingEngine (0);   // 0 = "Software Renderer"
        }
   #endif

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
    const auto song = proc.currentScale();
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
    controls.setSnapAvailable (proc.isOn (P::passThroughId) && song.has_value());
    controls.setFollowing (following);
    finder.setShownScale (song ? song->root : -1, song ? song->type : scalesight::ScaleType::major);
    keyboard.setSpelling (spelling);

    songScale = song ? scalesight::scaleNotes (song->root, song->type) : scalesight::PitchClassSet();
    const juce::String songName = song ? utf8 (scalesight::scaleName (song->root, song->type)) : juce::String();

    // Which chord we're on: frozen > picked from Recent > the last one played
    std::optional<scalesight::Chord> onChord;
    if (frozenChord)            onChord = frozenChord;
    else if (viewedRecent >= 0) onChord = r.recentChords[(size_t) viewedRecent];
    else                        onChord = r.lastChord;

    // The scale on the keys: the song's, or with "Follow the chord" one that suits the chord
    const bool followChord = proc.isOn (P::followChordId);
    int shownRoot = song ? song->root : -1;
    auto shownType = song ? song->type : scalesight::ScaleType::major;
    if (followChord && onChord)
    {
        const auto cs = scalesight::chordScaleFor (*onChord, songScale);
        shownRoot = cs.root;
        shownType = cs.type;
    }
    const bool hasShown = shownRoot >= 0;
    const auto shownSet = hasShown ? scalesight::scaleNotes (shownRoot, shownType) : scalesight::PitchClassSet();
    std::array<int, 12> degrees {};
    if (hasShown)
        for (int pc = 0; pc < 12; ++pc)
            degrees[(size_t) pc] = scalesight::scaleDegree (pc, shownRoot, shownType);
    const juce::String shownName = hasShown ? utf8 (scalesight::scaleName (shownRoot, shownType)) : juce::String();
    keyboard.setScale (shownSet, shownRoot, degrees, shownName);

    // Yellow suggestions over the chord (hidden when you let go, if that's set)
    juce::String colourText, wayBackText;
    const bool showYellow = frozenChord || viewedRecent >= 0 || holding || ! proc.isOn (P::hideOnReleaseId);
    if (onChord && showYellow)
    {
        const auto s = scalesight::suggestFor (*onChord, shownSet, maxSuggestions);
        const juce::String target = utf8 (onChord->name (spelling));
        if (! s.colour.isEmpty())
            colourText = "Sounds good over " + target;
        keyboard.setSuggestions (s.colour, target);
    }
    else
    {
        keyboard.setSuggestions ({}, {});
    }

    // Next moves / the way back home (they stay after you let go: that's when you plan the next chord)
    plan = {};
    std::vector<MovesBar::Item> items;
    std::array<int, 12> wayBack;
    wayBack.fill (-1);
    // a home worked out by itself has to fit the scale (one picked by hand is kept as it is)
    auto home = song ? proc.analysis.homeIn (songScale, song->root) : r.home;
    if (! home && song && ! r.homePinned)
    {
        const auto chords = scalesight::diatonicChords (song->root, song->type);
        if (! chords.empty())
            home = chords.front().chord;
    }
    const juce::String homeName = home ? utf8 (home->name (spelling)) : juce::String();
    if (song && onChord)
    {
        plan = scalesight::planMoves (*onChord, home, song->root, song->type, spelling);
        for (const auto& m : plan.moves)
        {
            MovesBar::Item item;
            item.name = utf8 (m.chord.name (spelling));
            item.description = utf8 (m.description);
            item.kind = m.kind == scalesight::Move::Kind::tension ? MovesBar::Item::Kind::tension
                      : m.kind == scalesight::Move::Kind::home    ? MovesBar::Item::Kind::home
                                                                  : MovesBar::Item::Kind::inKey;
            items.push_back (item);
        }
        if (plan.outside)
        {
            juce::StringArray steps;
            for (const auto& [from, to] : plan.wayBack)
            {
                wayBack[(size_t) from] = to;
                steps.add (juce::String (scalesight::pitchClassName (from, spelling)) + arrow.trim()
                           + scalesight::pitchClassName (to, spelling));
            }
            wayBackText = "Way back home: " + steps.joinIntoString (", ");
        }
    }
    movesBar.setItems (items, plan.outside,
                       ! song ? juce::String ("Pick a scale (or follow the best match) to see what to play next.")
                              : juce::String ("Play a chord to see what to try next."));
    keyboard.setWayBack (wayBack, homeName);
    if (hoveredMove >= (int) plan.moves.size())
        hoveredMove = -1;
    refreshPreview();

    setLegend (colourText, wayBackText);

    // header buttons
    homeButton.setButtonText ("Home: " + (homeName.isNotEmpty() ? homeName : juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94"))));
    scaleButton.setButtonText (song ? songName + (following ? " (auto)" : "") : juce::String ("No scale"));

    // The chord card. After you let go, the last chord stays, dimmed.
    juce::String chordName;
    bool dimmed = false;
    if (frozenChord)            chordName = utf8 (frozenChord->name (spelling));
    else if (viewedRecent >= 0) chordName = utf8 (onChord->name (spelling));
    else if (r.chord)           chordName = utf8 (r.chord->name (spelling));
    else if (r.lastChord)     { chordName = utf8 (r.lastChord->name (spelling)); dimmed = true; }

    juce::StringArray names;
    for (int n : r.heldNotes)
        names.add (scalesight::pitchClassName (n, spelling));

    const juce::String showing = followChord && hasShown ? shownName + " (follows the chord)" : songName;
    chordDisplay.setContent (chordName, names.joinIntoString ("  "), r.sustain, showing,
                             homeName.isNotEmpty() ? "Home: " + homeName : juce::String(), dimmed, frozenChord.has_value());

    const auto notesText = names.joinIntoString ("  ");

    // compact: the scale method panel and the wide chord box
    {
        const auto mode = followChord ? ScaleModes::Mode::followChord
                        : following   ? ScaleModes::Mode::autoScale
                                      : ScaleModes::Mode::manual;
        juce::String autoName;
        int autoPct = -1;
        if (! r.matches.empty())
        {
            autoName = shortScale (utf8 (scalesight::scaleName (r.matches.front().root, r.matches.front().type)));
            autoPct = r.matches.front().percent;
        }
        const int manualRoot = juce::roundToInt (proc.setting (P::scaleRootId)) - 1;
        const auto manualType = (scalesight::ScaleType) juce::jlimit (0, scalesight::numScaleTypes - 1,
                                                                      juce::roundToInt (proc.setting (P::scaleTypeId)));
        modes.setState (mode, autoName, autoPct,
                        manualRoot >= 0 ? shortScale (utf8 (scalesight::scaleName (manualRoot, manualType))) : juce::String());

        ChordBand::Content band;
        band.notes = names.joinIntoString (" ");
        if (names.isEmpty() && onChord)
        {
            juce::StringArray chordNotes;
            const auto tones = scalesight::chordType (onChord->type).tones.transposed (onChord->root);
            for (int i = 0; i < 12; ++i)
            {
                const int pc = (onChord->root + i) % 12;
                if (tones.contains (pc))
                    chordNotes.add (scalesight::pitchClassName (pc, spelling));
            }
            band.notes = chordNotes.joinIntoString (" ");
        }

        // the chords before the one shown
        {
            std::vector<scalesight::Chord> before (r.recentChords.begin(), r.recentChords.end());
            int end = viewedRecent >= 0 ? viewedRecent : (int) before.size();
            if (viewedRecent < 0 && onChord && ! before.empty() && before.back().root == onChord->root && before.back().type == onChord->type)
                --end;
            juce::StringArray b;
            for (int i = juce::jmax (0, end - 2); i < end; ++i)
                b.add (utf8 (before[(size_t) i].name (spelling)));
            band.before = b.joinIntoString (juce::String (juce::CharPointer_UTF8 ("  \xe2\x80\xba  ")));
        }

        band.chord = chordName;
        band.dimmed = dimmed;
        band.frozen = frozenChord.has_value();
        band.sustain = r.sustain;
        band.tag = mode == ScaleModes::Mode::autoScale ? "AUTO" : mode == ScaleModes::Mode::followChord ? "CHORD" : "MANUAL";
        band.scale = hasShown ? shortScale (shownName) : juce::String ("No scale");
        if (hasShown && ! followChord)
            for (const auto& m : r.matches)
                if (m.root == shownRoot && m.type == shownType)
                    band.percent = m.percent;
        band.canSwap = ! followChord && song && (song->type == scalesight::ScaleType::major
                                                 || song->type == scalesight::ScaleType::naturalMinor);
        band.home = homeName;
        band.homeHint = r.homePinned ? "picked by you" : (homeName.isNotEmpty() ? "worked out as you play" : "play a few chords");
        chordBand.setContent (band);
    }
    if (compact && (chordName != compactChord || notesText != compactNotes))
    {
        compactChord = chordName;
        compactNotes = notesText;
        content.repaint (compactTextArea);
    }

    // Chord ideas: the chords of the song's scale
    std::vector<ChordIdeas::Idea> ideas;
    if (song)
    {
        const auto chords = scalesight::diatonicChords (song->root, song->type);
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
    chordIdeas.setIdeas (ideas, song ? "This scale has no 7-note chords to suggest."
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

std::vector<int> ScaleSightEditor::previewNotes (const scalesight::Chord& chord) const
{
    const auto range = keyRange();
    const bool folded = proc.keyboardOctaves() == 1;

    // a close voicing in the middle of the keys shown
    const int lowest = folded ? 60 : juce::jlimit (range.getStart(), juce::jmax (range.getStart(), range.getEnd() - 14),
                                                   range.getStart() + (range.getLength() - 12) / 2);
    std::vector<int> notes;
    for (int n : scalesight::voicing (chord, lowest))
    {
        if (folded)
            n = 60 + n % 12;
        if (n >= range.getStart() && n <= range.getEnd())
            notes.push_back (n);
    }
    return notes;
}

void ScaleSightEditor::refreshPreview()
{
    std::bitset<128> keys;
    scalesight::PitchClassSet outside;

    if (hoveredMove >= 0 && hoveredMove < (int) plan.moves.size())
    {
        const auto& chord = plan.moves[(size_t) hoveredMove].chord;
        for (int n : previewNotes (chord))
            keys.set ((size_t) n);
        const auto tones = scalesight::chordType (chord.type).tones.transposed (chord.root);
        for (int pc = 0; pc < 12; ++pc)
            if (tones.contains (pc) && ! songScale.isEmpty() && ! songScale.contains (pc))
                outside.add (pc);
    }
    keyboard.setPreview (keys, outside);
}

void ScaleSightEditor::showScaleMenu()
{
    const auto& matches = proc.analysis.result().matches;
    const auto song = proc.currentScale();
    const bool following = proc.isOn (P::followBestId);

    juce::PopupMenu menu;
    menu.addItem (1, "Follow best match", true, following);
    menu.addSeparator();
    menu.addSectionHeader ("Fits what you played");
    for (int i = 0; i < (int) matches.size(); ++i)
    {
        const auto& m = matches[(size_t) i];
        const bool ticked = ! following && song && song->root == m.root && song->type == m.type;
        menu.addItem (10 + i, utf8 (scalesight::scaleName (m.root, m.type)) + "   " + juce::String (m.percent) + "%", true, ticked);
    }
    if (matches.empty())
        menu.addItem (2, "(play a few notes first)", false);
    menu.addSeparator();
    menu.addItem (3, "No scale", true, ! following && ! song);
    menu.addItem (4, "Other scales... (full view)");

    juce::Component::SafePointer<ScaleSightEditor> safeThis (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&scaleButton), [safeThis, matches] (int result)
    {
        if (safeThis == nullptr || result == 0)
            return;
        auto& p = safeThis->proc;
        if (result == 1)       p.changeSetting (P::followBestId, p.isOn (P::followBestId) ? 0.0f : 1.0f);
        else if (result == 3)  p.chooseScale (-1, scalesight::ScaleType::major);
        else if (result == 4)  p.changeSetting (P::compactId, 0.0f);
        else if (result >= 10 && result - 10 < (int) matches.size())
            p.chooseScale (matches[(size_t) (result - 10)].root, matches[(size_t) (result - 10)].type);
        safeThis->refreshAnalysis();
    });
}

namespace
{
    /** A row in the scale menus: name, match %, and a bar. */
    struct MatchItem : juce::PopupMenu::CustomComponent
    {
        MatchItem (juce::String n, int p, bool shown) : name (std::move (n)), percent (p), isShown (shown) {}

        void getIdealSize (int& w, int& h) override   { w = 240; h = 34; }

        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().reduced (12, 5);
            if (isItemHighlighted())
                g.fillAll (Theme::panelHover);
            auto top = r.removeFromTop (16);
            g.setColour (isShown ? Theme::scaleTint : Theme::text);
            g.setFont (isShown ? Theme::boldFont (13.0f) : Theme::smallFont());
            g.drawText (name, top, juce::Justification::centredLeft, true);
            g.drawText (juce::String (percent) + "%", top, juce::Justification::centredRight, false);
            auto bar = r.withTrimmedTop (5).removeFromTop (3).toFloat();
            g.setColour (Theme::outline);
            g.fillRoundedRectangle (bar, 1.5f);
            g.setColour (isShown ? Theme::scaleTint : Theme::accent);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) juce::jlimit (0, 100, percent) / 100.0f), 1.5f);
        }

        juce::String name;
        int percent;
        bool isShown;
    };
}

void ScaleSightEditor::setScaleMode (ScaleModes::Mode m)
{
    const auto best = proc.analysis.result().matches;
    switch (m)
    {
        case ScaleModes::Mode::autoScale:
            proc.changeSetting (P::followChordId, 0.0f);
            proc.changeSetting (P::followBestId, 1.0f);
            break;

        case ScaleModes::Mode::followChord:
            if (! proc.currentScale())
                proc.changeSetting (P::followBestId, 1.0f);
            proc.changeSetting (P::followChordId, 1.0f);
            break;

        case ScaleModes::Mode::manual:
        {
            proc.changeSetting (P::followChordId, 0.0f);
            const int manualRoot = juce::roundToInt (proc.setting (P::scaleRootId)) - 1;
            if (manualRoot < 0 && ! best.empty())
                proc.chooseScale (best.front().root, best.front().type);   // keep what Auto found
            else
                proc.changeSetting (P::followBestId, 0.0f);
            break;
        }
    }
    refreshAnalysis();
}

void ScaleSightEditor::swapRelative()
{
    const auto song = proc.currentScale();
    if (! song)
        return;
    if (song->type == scalesight::ScaleType::major)
        proc.chooseScale ((song->root + 9) % 12, scalesight::ScaleType::naturalMinor);
    else if (song->type == scalesight::ScaleType::naturalMinor)
        proc.chooseScale ((song->root + 3) % 12, scalesight::ScaleType::major);
    proc.changeSetting (P::followChordId, 0.0f);
    refreshAnalysis();
}

void ScaleSightEditor::showMatchesMenu (bool withAllKeys, juce::Rectangle<int> screenArea)
{
    const auto matches = proc.analysis.result().matches;
    const auto song = proc.currentScale();

    juce::PopupMenu menu;
    menu.addSectionHeader ("Fits what you played");
    for (int i = 0; i < (int) matches.size(); ++i)
    {
        const auto& m = matches[(size_t) i];
        const bool shown = song && song->root == m.root && song->type == m.type;
        menu.addCustomItem (10 + i, std::make_unique<MatchItem> (utf8 (scalesight::scaleName (m.root, m.type)), m.percent, shown),
                            nullptr, "Lock this scale (Manual)");
    }
    if (matches.empty())
        menu.addItem (1, "(play a few notes first)", false);
    menu.addSeparator();
    menu.addItem (3, "Reset: forget what I've played");

    if (withAllKeys)
    {
        menu.addSeparator();
        menu.addSectionHeader ("Pick a key");
        for (int root = 0; root < 12; ++root)
        {
            juce::PopupMenu sub;
            for (int t = 0; t < scalesight::numScaleTypes; ++t)
            {
                const bool ticked = song && ! proc.isOn (P::followBestId) && song->root == root && (int) song->type == t;
                sub.addItem (100 + root * 20 + t, scalesight::scaleInfo (t).name, true, ticked);
            }
            menu.addSubMenu (scalesight::pitchClassName (root, scalesight::spellingForRoot (root)), sub);
        }
        menu.addSeparator();
        menu.addItem (2, "No scale");
    }

    juce::Component::SafePointer<ScaleSightEditor> safeThis (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (screenArea).withMinimumWidth (240),
                        [safeThis, matches] (int result)
    {
        if (safeThis == nullptr || result == 0)
            return;
        auto& p = safeThis->proc;
        if (result == 3)
        {
            safeThis->finder.onReset();
            return;
        }
        if (result == 2)
            p.chooseScale (-1, scalesight::ScaleType::major);
        else if (result >= 100)
            p.chooseScale ((result - 100) / 20, (scalesight::ScaleType) ((result - 100) % 20));
        else if (result >= 10 && result - 10 < (int) matches.size())
            p.chooseScale (matches[(size_t) (result - 10)].root, matches[(size_t) (result - 10)].type);
        p.changeSetting (P::followChordId, 0.0f);
        safeThis->refreshAnalysis();
    });
}

void ScaleSightEditor::showHomeMenu (juce::Rectangle<int> screenArea)
{
    const auto& r = proc.analysis.result();
    const auto spelling = proc.currentSpelling();

    juce::PopupMenu menu;
    menu.addItem (1, "Work it out as I play", true, ! r.homePinned);
    menu.addSeparator();
    menu.addSectionHeader ("Make this home");
    std::vector<scalesight::Chord> choices;
    for (auto it = r.recentChords.rbegin(); it != r.recentChords.rend(); ++it)
    {
        const bool isHome = r.home && r.home->root == it->root && r.home->type == it->type;
        choices.push_back (*it);
        menu.addItem (10 + (int) choices.size() - 1, utf8 (it->name (spelling)), true, isHome && r.homePinned);
    }
    if (choices.empty())
        menu.addItem (2, "(play some chords first)", false);

    juce::Component::SafePointer<ScaleSightEditor> safeThis (this);
    auto options = juce::PopupMenu::Options();
    options = screenArea.isEmpty() ? options.withTargetComponent (&homeButton) : options.withTargetScreenArea (screenArea);
    menu.showMenuAsync (options, [safeThis, choices] (int result)
    {
        if (safeThis == nullptr || result == 0)
            return;
        if (result == 1)
            safeThis->proc.analysis.clearHome();
        else if (result >= 10 && result - 10 < (int) choices.size())
            safeThis->proc.analysis.pinHome (choices[(size_t) (result - 10)]);
        safeThis->refreshAnalysis();
    });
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
        content.repaint (0, 0, content.getWidth(), compact ? compactHeaderHeight : headerHeight);
}

//==============================================================================
void ScaleSightEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    refreshUpdateButton();
    layoutContent();   // compact mode only shows the update button when there's an update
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
                       .withButton ("Install now", 1)
                       .withButton ("What's new", 2)
                       .withButton ("Later", 0)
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

    if (compact)
    {
        const int w = content.getWidth();
        auto header = juce::Rectangle<int> (0, 0, w, compactHeaderHeight);
        g.setColour (Theme::header);
        g.fillRect (header);
        g.setColour (Theme::divider);
        g.fillRect (0, compactHeaderHeight - 1, w, 1);

        // the mark: four bars
        g.setColour (Theme::scaleTint);
        const float bx = 14.0f, cy = (float) compactHeaderHeight * 0.5f;
        const float heights[] { 12.0f, 18.0f, 8.0f, 14.0f };
        for (int i = 0; i < 4; ++i)
            g.fillRoundedRectangle (bx + (float) i * 5.0f, cy - heights[i] * 0.5f, 3.0f, heights[i], 1.0f);

        // the title, centred and widely spaced
        auto titleFont = Theme::bodyFont().withHeight (17.0f).withExtraKerningFactor (0.16f);
        auto versionFont = Theme::bodyFont().withHeight (17.0f);
        const juce::String title ("SCALESIGHT"), version (" " + Updater::currentVersion().upToLastOccurrenceOf (".", false, false));
        const int tw = juce::GlyphArrangement::getStringWidthInt (titleFont, title);
        const int vw = juce::GlyphArrangement::getStringWidthInt (versionFont, version);
        auto t = header.withSizeKeepingCentre (tw + vw + 4, compactHeaderHeight);
        g.setColour (juce::Colour (0xffe9edf2));
        g.setFont (titleFont);
        g.drawText (title, t.removeFromLeft (tw + 2), juce::Justification::centredLeft, false);
        g.setColour (Theme::accent);
        g.setFont (versionFont);
        g.drawText (version, t, juce::Justification::centredLeft, false);

        // MIDI light, left of the icons
        const auto dot = juce::Rectangle<float> ((float) resetIcon.getX() - 16.0f, cy - 4.0f, 8.0f, 8.0f);
        g.setColour (Theme::outline);
        g.fillEllipse (dot);
        g.setColour (proc.colours[P::playingColour].withAlpha (activity));
        g.fillEllipse (dot);

        g.setColour (Theme::textDim);
        g.setFont (Theme::smallFont().withHeight (11.5f));
        g.drawText ("Select Scale Method", juce::Rectangle<int> (0, compactHeaderHeight, w, captionHeight),
                    juce::Justification::centredBottom, false);

        // the Next row's strip and its dividers
        const auto next = movesBar.getBounds().expanded (12, 9);
        g.setColour (Theme::divider);
        g.fillRect (0, next.getBottom() - 1, w, 1);
        return;
    }

    const int top = compact ? compactHeaderHeight : headerHeight;
    auto header = juce::Rectangle<int> (0, 0, content.getWidth(), top).reduced (compact ? 12 : margin, 0);

    if (compact)
    {
        // the chord and the notes you're holding, big and plain
        auto text = compactTextArea.withY (0).withHeight (top);
        const auto chord = compactChord.isNotEmpty() ? compactChord : juce::String (juce::CharPointer_UTF8 ("â"));
        g.setColour (compactChord.isNotEmpty() ? Theme::text : Theme::textDim);
        g.setFont (Theme::boldFont (22.0f));
        const int chordWidth = juce::jmin (text.getWidth(), juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), chord) + 14);
        g.drawText (chord, text.removeFromLeft (chordWidth), juce::Justification::centredLeft, true);
        g.setColour (Theme::text);
        g.setFont (Theme::boldFont (14.0f));
        g.drawText (compactNotes, text, juce::Justification::centredLeft, true);
    }
    else
    {
        g.setColour (Theme::text);
        g.setFont (Theme::titleFont());
        g.drawText ("ScaleSight", header, juce::Justification::centredLeft);

        const int titleWidth = juce::GlyphArrangement::getStringWidthInt (Theme::titleFont(), "ScaleSight");
        g.setColour (Theme::textDim);
        g.setFont (Theme::smallFont());
        g.drawText ("v" + Updater::currentVersion(), header.withTrimmedLeft (titleWidth + 10),
                    juce::Justification::centredLeft);
    }

    // MIDI activity light, left of the Freeze button
    g.setColour (Theme::textDim);
    g.setFont (Theme::smallFont());
    auto light = header.withRight (freezeButton.getX() - 6).removeFromRight (compact ? 22 : 64);
    if (! compact)
        g.drawText ("MIDI", light.removeFromLeft (40), juce::Justification::centredRight);
    const auto dot = light.withSizeKeepingCentre (compact ? 10 : 12, compact ? 10 : 12).toFloat();
    g.setColour (Theme::outline);
    g.fillEllipse (dot);
    g.setColour (proc.colours[P::playingColour].withAlpha (activity));
    g.fillEllipse (dot);

    g.setColour (Theme::outline);
    g.drawHorizontalLine (top, 0.0f, (float) content.getWidth());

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
        const auto swatch = bar ? swatchArea.withSizeKeepingCentre (12, 4).toFloat()
                                : swatchArea.withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (colour);
        g.fillRoundedRectangle (swatch, 2.0f);
        legend.removeFromLeft (5);
        g.setColour (Theme::textDim);
        g.drawText (text, legend.removeFromLeft (textWidth + 2), juce::Justification::centredLeft, false);
        legend.removeFromLeft (16);
    };

    const float suggestStrength = proc.setting (P::suggestStrengthId) / 100.0f;
    const bool hasScale = proc.currentScale().has_value();
    if (hasScale)
        item (Theme::whiteKey, "In the scale (bright keys)", false);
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
