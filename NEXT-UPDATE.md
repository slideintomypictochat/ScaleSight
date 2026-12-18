# Next update (v1.2.0): to-do list

Collected from testing feedback. Nothing here is built or released until Malachi says so.
Design first: mockups are shown and approved before anything is built into the plugin.

## To add

- **New look, PSP/XMB style** (Sony XrossMediaBar, closer to the PSP): wave background, clean white
  type, while keeping the slim plugin layout. Mockups first.
- **Keyboard redraw, Scaler 2 style** (reference screenshot from Malachi): soft grey white keys
  (#d6d6d6) with small dark gaps between them, dark grey black keys (#3b3b3b) with a darker outline,
  small grey labels along the bottom (C1 D E ...), slightly rounded bottom corners. Highlights colour
  the key itself. No badges, glows or 3D (tried in mockup v2: too busy).
- **Key style: Frutiger Aero** (glossy gel keys: shiny highlight over the top third, soft sky-blue
  reflection at the bottom, rounder corners, dark-teal surround). Plain labels, no badges.
  Offered next to the flat Scaler style; which is the default is still to decide.
- **Keys match the theme** (option, on by default): white keys, black keys, lines and labels
  lightly tinted to the theme (cream for PSP Gold, cool for XMB Blue...). Subtle.
- **Key size settings**: key height and black-key length adjustable (keyboard height grows the window).
- **Colour settings**: strength sliders for the scale (green) and suggestion (yellow) highlights,
  and a way to change the colours themselves.
- **Keys: 1 to 7 octaves** (currently 1, 5, 6, 7).
- **Option: hide suggestions when you let go.** Yellow/purple notes only while a chord or note is
  held, instead of staying until the next chord.
- QoL ideas (to agree on): see "Suggested" below.

## To fix

- **Too many colours at once.** Green should stand out more, yellow should be fainter, so they don't
  blend together.
- **Yellow floods the keyboard when the chord is outside the scale.** Bm7/A over Bb Natural Minor lit
  almost every key yellow. Limit suggestions to the strongest few.
- **"Fits what you played" list is cut off** at the bottom (5th row) at the default window size.
- **Legend text is cut off** ("Lead...") when the window is narrow.

## Suggested (not agreed yet)

- Settings page behind one cog button (colours, strengths, hide-on-release, theme).
- At most 3 ranked yellow suggestions.
- Scale degrees (1-7 / I-VII) as key labels.
- Chord history strip (last 8 chords, click to revisit).
- Octave shift arrows for 1-3 octave views.
- Compact mode (keyboard only).
- Theme presets saved per project.
- Hover a key for its name and role.
- Snap to scale: with MIDI thru, out-of-scale notes moved to the nearest scale note.
- Chord ideas row: the scale's chords, likely next ones lit, click to hear.
- Freeze button: keep the current chord and suggestions on screen.
- Detection memory slider (about 10 s to 60 s).
- Window zoom 75-150%.
- Velocity shading on played keys.

## Done (waiting for release)

_(nothing yet)_
