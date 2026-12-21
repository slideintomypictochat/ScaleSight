# Next update (v1.2.0): to-do list

Collected from testing feedback. Nothing here is built or released until Malachi says so.

**Look: keep it plain.** Same dark layout as 1.1. No XMB/PSP theme, no Aero/glossy keys, no
badges or glows (all tried in mockups and dropped: "too AI-made").

## Done (built for v1.2.0, waiting for release)

Everything that was on the list:

- Plain Scaler-style grey keyboard.
- Settings panel (cog/"Settings" button): strength sliders, 4 colour pickers, key height,
  black-key length, labels (names / scale degrees / only C), velocity shading, hide suggestions on
  release, scale finder memory, zoom, compact mode.
- Keys 1 to 7 octaves, octave arrows for 2-4 octave views, Size slider in the main bar.
- Fixes: green stronger / yellow fainter, max 3 suggestions, finder rows and legend no longer cut off.
- Extras: scale degrees, Recent chords strip, compact mode, hover info, Snap to scale, chord ideas row,
  Freeze, memory slider, zoom, velocity shading.

## Next (v1.3.0) to-do

Feedback after testing 1.2.0:

- **Notes being played should be easier to read**, while the window stays compact and not
  "in your face" next to other plugins. Mockup with 3 options shown (A: bold played notes with
  name tags and the scale as a thin line; B: big note strip above the keyboard; C: mini folded
  octave). **Picked: A** (closest to Scaler, which Malachi likes most). Played keys filled solid
  with a white name tag; scale shown as a thin green line along the bottom of each key instead of
  filling it; compact header with chord name + notes; about 760 x 190 by default.
- **MIDI thru on by default** for new ScaleSight instances (saved projects keep their setting).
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
