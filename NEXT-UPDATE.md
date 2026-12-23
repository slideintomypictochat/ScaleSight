# Next update: to-do list

Collected from testing feedback. Nothing here is built or released until Malachi says so.

**Look: keep it plain.** Same dark layout as 1.1. No XMB/PSP theme, no Aero/glossy keys, no
badges or glows (all tried in mockups and dropped: "too AI-made").

## Done (v1.2.0, released)

Everything that was on the list:

- Plain Scaler-style grey keyboard.
- Settings panel (cog/"Settings" button): strength sliders, 4 colour pickers, key height,
  black-key length, labels (names / scale degrees / only C), velocity shading, hide suggestions on
  release, scale finder memory, zoom, compact mode.
- Keys 1 to 7 octaves, octave arrows for 2-4 octave views, Size slider in the main bar.
- Fixes: green stronger / yellow fainter, max 3 suggestions, finder rows and legend no longer cut off.
- Extras: scale degrees, Recent chords strip, compact mode, hover info, Snap to scale, chord ideas row,
  Freeze, memory slider, zoom, velocity shading.

## Built for v1.3.1 (on the branch, NOT released yet)

1.3.0 was never released; it becomes 1.3.1 with these fixes (see release-notes/v1.3.1.md):
- JUCE 9 (software renderer under Wine: fixes the grey window in FL Studio on Linux).
- Static MSVC runtime (/MT): no MSVCP140/VCRUNTIME140 needed.
- Audio input + pass-through (no more silent output); read-only info params; preset named "Default".
- Passes pluginval at strictness 10 (Linux build).

Everything below is built. Waiting for Malachi to test and say "release".

## v1.3.0 list (as planned)

Feedback after testing 1.2.0:

- **Notes being played should be easier to read**, while the window stays compact and not
  "in your face" next to other plugins. Mockup with 3 options shown (A: bold played notes with
  name tags and the scale as a thin line; B: big note strip above the keyboard; C: mini folded
  octave). **Picked: A** (closest to Scaler, which Malachi likes most). Played keys filled solid
  with a white name tag; scale shown as a thin green line along the bottom of each key instead of
  filling it; compact header with chord name + notes; about 760 x 190 by default.
- **MIDI thru on by default** for new ScaleSight instances (saved projects keep their setting).
  Toggle lives in Settings → MIDI (also in the full view).
- **Save as my default**: one button (in Settings) that makes the current settings (colours,
  size, layout, labels, MIDI thru...) what every new ScaleSight instance opens with.
  Saved projects keep their own settings. Include a "Reset to factory" option.
- **"Follow the chord" scale mode**: a third choice next to Song scale / Follow best match. The green
  keys switch to a scale that suits each chord as it's played (e.g. Bm9 -> B Dorian, Fm9 -> F Dorian),
  for progressions that don't stay in one scale (example: Frontin' bridge, if the chords are
  Bm9 Dm9 Fm9 Cm9 - not verified).
- **Suggestions that plan the next chord (tension, then back home)** - proposal, waiting for OK:
  - While on an in-scale chord, suggest a few out-of-scale notes that lead somewhere good next, each
    with the chord it leads to and where it resolves. E.g. C major, on C: Ab (-> Fm, falls to G),
    G# (-> E7, rises to A), Bb (-> C7, leads to F).
  - Once you're on an out-of-scale chord, show the way back: the scale note each outside note
    resolves to (a half step away) and the chord to return on (Fm -> C, E7 -> Am, C7 -> F).
  - Test case: Usher ft. Pharrell "Wifey" (from Malachi's video, chord names read from frames):
    D7sus2, C(add2)/D, E7sus2, E9sus4, Fmaj7sus2, Gmaj7sus2, Amaj9, F#7sus2, Fmaj7sus2, then a
    D9sus4 <-> E9sus4 vamp, ending Fmaj9#11(no3), Fmaj9. Home = G major notes (E9sus4/D9sus4 vamp).
    Outside moves: F (Fmaj7, slides down a half step to E9sus4), A major / F#7 (bring in C# and G#),
    and sus/maj7 shapes sliding by whole steps (F -> G -> A). ScaleSight should suggest F over the
    E/D vamp (1.2 doesn't: it offers C# and D#), and show F -> E / F# -> F -> E as the way back.
    "Follow the chord" should give F Lydian on the F chords (the song even plays the #11, B).
  - More test cases (chord names read from Malachi's videos, 1 frame/s; not checked against the records):
    - Latrelle "My Life": Dm9/Dm7 vamp, Am7, Bbmaj7, Gm7, C7(b9), back to Dm9. Home D minor.
      Only outside note: Db/C# in C7(b9), which rises a half step back to D (tension -> home).
    - Toni Braxton "Hit the Freeway": Em9, A13sus, B9sus4, Fmaj7, Em9 ... G13sus. Home E Dorian.
      Fmaj7 = the chord a half step above home, slides straight back down to Em9 (same trick as Wifey).
    - Latrelle "Infatuated": Cmaj7(13), Em7, F#m7 vamp (C Lydian / G major notes), then Bm, Gmaj7/9,
      Fmaj9(13), Bm7, Bbmaj7, Gmaj9#11, Fmaj13, Bm7, Cmaj9. Outside: F and Bb major 7ths, returning
      to Bm7 / G.
    - Justin Timberlake "Senorita" bridge: E13sus -> Amaj9, then the same move a whole step down:
      D13sus -> Gmaj9. The key itself moves A major -> G major.
    - N.E.R.D "Tape You" bridge: D9sus4, E9sus4, C9sus4, back to D9sus4. Same sus shape sliding a whole
      step up and down around home.
  - Patterns these songs share (what the suggestions should know about):
    1. Half-step slide home: the maj7 chord a half step above home (Fmaj7 over E) slides back down.
    2. b9 lead-in: a dominant 7(b9) a step below home (C7b9 -> Dm); the b9 rises to the root.
    3. Planing: the same chord shape moved by a whole step (sus9: D-E-C, maj7: F-G-A), each chord
       with its own scale (sus9 -> Mixolydian, m7/m9 -> Dorian, maj7/maj9 -> Lydian or Major).
    4. Moving key: a V -> I pair repeated a whole step lower (Senorita).
  - Idea from this: remember the "home" chord (the vamp you keep returning to), suggest the moves above
    as named next chords ("try Fmaj7, slides back to Em9"), and always show the way back home.
  - **Approved (mockup v11 on the design page).** In the plugin, all of it works live from what you play:
    - Top bar: chord, notes, "Home: Em9" (worked out from the chord you keep returning to;
      clicking a Recent chord can make it home).
    - "Next:" row of named moves under the top bar: grey = stays in the scale, yellow = tension
      (e.g. "Fmaj7 - half step up, slides back down"), green with a house icon = home.
    - Hover a move: its keys get a dashed outline; its out-of-scale notes tint yellow.
    - On an outside chord the row becomes "Way back:"; played keys get purple "->E" tags showing
      where each note goes, and the landing keys get a purple bar.
    - "Follow the chord" toggle in the top bar.
    - NOT in the plugin: the mockup's Song / Chords buttons (demo only).
