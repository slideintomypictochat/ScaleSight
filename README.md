# ScaleSight

A MIDI note monitor plugin for FL Studio (VST3, Windows 64-bit). It shows what you're playing in
real time: the keys you hold, the chord name, and which keys and scales fit what you've been playing.
It makes no sound. It sits next to your synth in FL Studio's Patcher and listens to the same MIDI.

> **Status: v1.1.0.** Live keyboard, chord names, scale finder, scale highlight, suggested notes outside the
> scale (yellow) and lead-in notes from the circle of fifths (purple), saved settings and a built-in updater.

## Quick install (no building)

1. Open the [latest release](https://github.com/slideintomypictochat/ScaleSight/releases/latest) and
   download `ScaleSight-Setup-<version>.exe`.
2. Close FL Studio and run the installer. Windows may say *"Windows protected your PC"* because the
   installer isn't code-signed: click **More info → Run anyway**.
3. It installs `ScaleSight.vst3` into `C:\Program Files\Common Files\VST3` and the standalone app into
   `C:\Program Files\ScaleSight`. Continue with [Step 3](#step-3-set-it-up-in-fl-studio-patcher-recommended).

### Updating

The button at the top right of ScaleSight's window checks GitHub when the window first opens
(once per FL session). When a new version is out it says **Update to v…**. Click it, save your project,
then click **Install now**: ScaleSight downloads the installer, checks it against its published SHA-256
checksum, and starts it. The installer asks you to close FL Studio, because Windows can't replace a plugin
that FL has loaded. Reopen your project afterwards and the new version is loaded with your settings.

## What's in this folder

| Path | What it is |
|---|---|
| `CMakeLists.txt` | The build recipe. Downloads JUCE 8 (the plugin framework) and Catch2 (tests) automatically. |
| `core/` | The music theory in plain C++ with no JUCE: note names (`PitchClass`), `ChordDetector`, `ScaleLibrary`, `KeyFinder`, `Suggestions` (yellow and purple notes), and `Version` (for the updater). |
| `Source/` | The plugin: `PluginProcessor` (audio side), `NoteBridge.h` (lock-free hand-over to the UI), `Analysis` (runs the chord and scale detection), `PluginEditor` (window), `Updater`, `Theme.h` (colours). |
| `Source/components/` | The parts of the window: `KeyboardView`, `ChordDisplay`, `ScaleFinderPanel`, `ControlBar`. |
| `tests/` | Unit tests for `core/`: chords, scales, the key finder, note names, versions. |
| `installer/ScaleSight.iss` | The Windows installer (Inno Setup). |
| `release-notes/` | The text of each GitHub release, one file per version. |
| `.github/workflows/build.yml` | Builds the plugin, runs the tests and builds the installer on GitHub; publishes releases (see below). |

## Using ScaleSight

- **Compact view** (the default, about 560 x 450):
  - **Select Scale Method**: **Auto** follows what you play and shows the closest scale with its
    match % (click it for the top 5); **Follow Chord** changes the scale with each chord;
    **Manual** keeps the key you picked (click its name to pick another).
  - **Chord box**: notes you hold and the chords before (left), the chord, scale and match % (middle;
    ⇅ swaps to the relative scale), and Home (right; click to pick it).
  - Then the **Next** row and a 2-octave keyboard. Scale keys are bright and labelled; the rest are
    dimmed. The circular arrow is **Reset** (forget what you've played, e.g. after messing around), the
    snowflake is Freeze, the cog is Settings. Untick *Compact mode* in Settings for the
    full view below.
- **Next** row: chords to try next. Grey ones stay in the scale, yellow ones leave it for tension
  (a half step above home that slides back down, a lead-in chord, the same shape a step down), green ⌂
  goes home. Hover one to see it on the keys; click it to hear it.
- **Way back**: on a chord outside the scale, the row shows how to get home. Purple tags on your keys
  (e.g. **→E** on F) show where each outside note goes; purple bars mark where they land.
- **Home**: the chord you keep coming back to, worked out as you play. Click it to pick one yourself
  (or right-click a Recent chord).
- **Follow chord**: the green line shows a scale that suits each chord as you play it
  (e.g. Fmaj7 → F Lydian), for songs that move between keys.
- **Chord** (big, top left in the full view): the chord you're holding, e.g. `Am7`, `C/E` (inversions show the bass note
  after a slash), `Dm7/C`, `C5`. A dash means no recognisable chord: a single note, a bare interval or a
  cluster. The notes you hold are listed underneath. **SUSTAIN** lights up while the pedal is down;
  notes held by the pedal still count. After you let go, the last chord stays, dimmed.
- **Chord ideas** (under the chord): the 7 chords of the scale shown (I, ii, iii...). The chord you're on is
  outlined white; chords that usually come next are outlined blue. Click one to hear it (it is sent out
  like a clicked key, so it needs pass-through or Patcher routing to make a sound).
- **Recent**: the last 8 chords. Click one to see its suggestions on the keyboard again.
- **Freeze** (top): keeps the current chord and its suggestions on screen while you try notes.
- **Fits what you played** (top right): the five keys/scales that best fit the last ~20 seconds of
  playing, with a match %. Notes fade out of the history over time (half every 8 seconds; change the memory in Settings), so it follows
  you when you change key. **Reset** starts afresh. Scales that share the same notes (C Major, A Minor,
  D Dorian...) are told apart by which note feels like home: chords you hold longest, bass notes, and
  where you stop.
- **Showing a scale on the keyboard**: click a row in the list (click it again to turn it off), or pick a
  root and scale under **Scale**, or tick **Follow best match** (on by default) to always show the top
  one. The scale's notes get a green line along the bottom (thicker on the root). Keys you hold are
  filled with a white name tag: **orange** outside the scale, blue inside. Softer notes light up darker
  (velocity shading).
- **Yellow keys**: while you hold a chord, up to 3 notes outside the scale shown that still sound good over
  it (e.g. F# and G# over Am in C major). With no scale shown, yellow marks the chord's colour notes
  (9ths, 11ths, 13ths). To keep them after you let go, untick *Hide when you let go* in Settings.
- **Hover a key** to see its name and what its colour means.
- **Keys**: 1 to 7 octaves. With 1 octave, notes from every octave land on that octave. With 2 to 4
  octaves, the ‹ › arrows move the keyboard up or down. Octaves are numbered as in FL Studio
  (middle C = C5). You can click the keys; with pass-through on, clicked notes are sent on to your synth.
- **Size**: how tall the keys are (you can also drag the window taller or shorter).
- **Snap**: moves notes you play outside the scale to the nearest scale note, in the MIDI ScaleSight
  sends out. Needs **MIDI thru** and a scale.
- **MIDI thru** (pass-through, on by default): copies incoming MIDI to ScaleSight's MIDI output, so
  Snap and clicked keys/chords reach your synth.
- **Settings** (top): highlight strength and colours, key height, black key length, key labels
  (note names, scale degrees 1-7, or only C's), velocity shading, hide suggestions when you let go,
  scale finder memory (10-60 s), window zoom (75-150%) and compact mode. **Save as my default** makes
  new ScaleSight instances start with your settings; **Reset to factory** goes back to the originals.

Note names use sharps or flats to suit the scale shown (Bb Major: flats; E Major: sharps).
Everything you choose here, and the window size, is saved with your FL project.
A legend under the keyboard explains the colours.

---

## Step 1: Build the plugin

### Option A: let GitHub build it (nothing to install)

Every push to the repository starts a build. Open the **Actions** tab on GitHub, click the newest
**Build ScaleSight** run, and when it shows a green tick download **ScaleSight-Windows** at the bottom
of the page. Unzip it. Inside are the installer (`ScaleSight-Setup-<version>.exe`) and a zip of the
`ScaleSight.vst3` plugin folder.

If the build fails (red cross), click it, copy the red error text and send it to Claude.

### Option B: build on your own PC

1. Install **Visual Studio 2022 Community** (free). In the installer, tick **Desktop development with C++**.
2. Install **Git for Windows** (git-scm.com), keeping the default options.
3. Open **Developer PowerShell for VS 2022** from the Start menu, go to this folder and run:
   ```
   cmake -B build
   cmake --build build --config Release --target ScaleSight_VST3 ScaleSight_Standalone ScaleSightTests
   ctest --test-dir build -C Release
   ```
   The first run downloads JUCE and takes a while. The plugin ends up in
   `build\ScaleSight_artefacts\Release\VST3\ScaleSight.vst3`.

To build only the tests (fast, no JUCE download): `cmake -B build-tests -DSCALESIGHT_BUILD_PLUGIN=OFF`.

## Step 2: Install it

Copy the whole `ScaleSight.vst3` folder into `C:\Program Files\Common Files\VST3`
(Windows will ask for permission; click **Continue**). If FL Studio is open, close it first,
so it isn't holding the old version.

To try it without a DAW, run `ScaleSight.exe`, click **Options → Audio/MIDI Settings** and tick your
MIDI keyboard.

---

## Step 3: Set it up in FL Studio (Patcher, recommended)

1. **Options → Manage plugins → Find plugins.** ScaleSight appears under *Generators*.
2. Add **Patcher** to the Channel Rack (or use an existing Patcher channel).
3. Inside Patcher, right-click → add **ScaleSight**, then add your synth.
4. Connect the **From FL Studio** MIDI output (the red/MIDI port) to **both** ScaleSight and your synth.
   Connect your synth's audio to **To FL Studio**. ScaleSight's audio output can stay unconnected; it is silent.
5. Select the Patcher channel in the Channel Rack so your MIDI keyboard plays it, and open
   ScaleSight inside the Patcher so you can see it while playing.
6. Optional: save the whole thing as a Patcher preset (Patcher's menu → **Save preset as…**)
   so you can load "my synth + ScaleSight" in one click next time.

Leave **MIDI pass-through** off in this setup: both plugins already get the MIDI from FL Studio.

### Alternative: MIDI ports (no Patcher)

Turn **MIDI pass-through** on in ScaleSight. Then, with ScaleSight and your synth as separate
Channel Rack channels:

1. ScaleSight's cog (wrapper settings) → **MIDI** → set **Output port** to e.g. `2`.
2. Your synth's cog → **MIDI** → set **Input port** to `2`.
3. Notes played or drawn in ScaleSight's piano roll now go through ScaleSight to the synth.

### Alternative: Ableton Live

1. **Preferences → Plug-Ins**: turn on **Use VST3 Plug-In System Folders**, then **Rescan**.
2. Put ScaleSight and your synth on two MIDI tracks and arm both, or turn on pass-through and set the
   synth track's **MIDI From** to the ScaleSight track.

---

## Publishing a new release

1. Set the new version in `CMakeLists.txt`, e.g. `project(ScaleSight VERSION 1.1.0)`.
2. Add `release-notes/v1.1.0.md`, saying what's new and what to test.
3. Commit and push, then publish a release with a matching tag, either way:
   - **On GitHub**: **Releases → Draft a new release → Choose a tag**, type `v1.1.0`, pick
     **Create new tag on publish**, set **Target** to the branch you pushed, and click **Publish release**.
     The title and text can stay empty: the workflow fills them in from `release-notes/`.
   - **With git**: `git tag v1.1.0 && git push origin v1.1.0`.

The workflow builds everything (about 15 minutes), checks the tag matches the version, and attaches the
installer, the VST3 zip and their `.sha256` files to the release. Plugins already installed will offer the update.

## Good to know

- **Settings are saved in your FL project**: the scale shown, Follow best match, keyboard size,
  pass-through and window size. Projects saved with the earlier web-interface version of ScaleSight open
  with default settings.
- **Network use**: the only connection ScaleSight makes is to GitHub (api.github.com and github.com),
  to check for and download updates. It sends nothing about you or your projects.
- **Real-time safe**: the audio side never locks, allocates or talks to the window. It reads MIDI bytes
  directly, writes held notes into lock-free atomics, and takes clicked keys from a lock-free queue.
  The chord and scale analysis runs on the UI thread on a 30 Hz timer, so the scale history keeps
  building while the window is closed.
- **Note names** follow FL Studio's numbering: middle C (MIDI note 60) is **C5**.
- **Info for controller scripts**: ScaleSight publishes four read-only, non-automatable parameters
  (Key, Mode, Chord root, Chord type) for a future FL Studio / Launchkey script.
- **Personal use**: JUCE is free for personal projects like this one.
