# ScaleSight

A MIDI note monitor plugin for FL Studio (VST3, Windows 64-bit). It shows what you're playing in
real time: the keys you hold, the chord name, and which keys and scales fit what you've been playing.
It makes no sound. It sits next to your synth in FL Studio's Patcher and listens to the same MIDI.

> **Status: stage 1 of 5.** The plugin loads, receives MIDI, lists the notes you hold, and has the
> MIDI pass-through switch and a built-in updater. The keyboard, chord name and scale finder come in the next stages.

## Quick install (no building)

1. Open the [latest release](https://github.com/slideintomypictochat/ScaleSight/releases/latest) and
   download `ScaleSight-Setup-<version>.exe`.
2. Close FL Studio and run the installer. Windows may say *"Windows protected your PC"* because the
   installer isn't code-signed: click **More info → Run anyway**.
3. It installs `ScaleSight.vst3` into `C:\Program Files\Common Files\VST3` and the standalone app into
   `C:\Program Files\ScaleSight`. Continue with [Step 3](#step-3-set-it-up-in-fl-studio-patcher-recommended).

### Updating

The button at the bottom right of ScaleSight's window checks GitHub when the window first opens
(once per FL session). When a new stage is out it says **Update to v…**. Click it, save your project,
then click **Install now**: ScaleSight downloads the installer, checks it against its published SHA-256
checksum, and starts it. The installer asks you to close FL Studio, because Windows can't replace a plugin
that FL has loaded. Reopen your project afterwards and the new version is loaded with your settings.

## What's in this folder

| Path | What it is |
|---|---|
| `CMakeLists.txt` | The build recipe. Downloads JUCE 8 (the plugin framework) and Catch2 (tests) automatically. |
| `core/` | The music-theory code (note names, and later chords and scales) in plain C++, with no JUCE. |
| `Source/` | The plugin: `PluginProcessor` (audio side), `PluginEditor` (window), `NoteBridge.h` (lock-free hand-over between them), `Theme.h` (colours). |
| `tests/` | Unit tests for `core/`. |
| `installer/ScaleSight.iss` | The Windows installer (Inno Setup). |
| `release-notes/` | The text of each GitHub release, one file per version. |
| `.github/workflows/build.yml` | Builds the plugin, runs the tests and builds the installer on GitHub; publishes releases (see below). |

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

1. Set the new version in `CMakeLists.txt` (`project(ScaleSight VERSION 0.2.0)`). During the v1 build-up
   the middle number is the stage.
2. Add `release-notes/v0.2.0.md`, saying what's new and what to test.
3. Commit and push, then publish a release with a matching tag, either way:
   - **On GitHub**: **Releases → Draft a new release → Choose a tag**, type `v0.2.0`, pick
     **Create new tag on publish**, set **Target** to the branch you pushed, and click **Publish release**.
     The title and text can stay empty: the workflow fills them in from `release-notes/`.
   - **With git**: `git tag v0.2.0 && git push origin v0.2.0`.

The workflow builds everything (about 15 minutes), checks the tag matches the version, and attaches the
installer, the VST3 zip and their `.sha256` files to the release. Plugins already installed will offer the update.

## Good to know

- **Settings are saved in your FL project**: pass-through and window size (from stage 4: the chosen
  scale too). Projects saved with the earlier web-interface version of ScaleSight open with default settings.
- **Network use**: the only connection ScaleSight makes is to GitHub (api.github.com and github.com),
  to check for and download updates. It sends nothing about you or your projects.
- **Real-time safe**: the audio side never locks, allocates or talks to the window. The window
  reads note data from lock-free atomics on a 30 Hz timer.
- **Note names** follow FL Studio's numbering: middle C (MIDI note 60) is **C5**.
- **Info for controller scripts**: ScaleSight publishes four read-only, non-automatable parameters
  (Key, Mode, Chord root, Chord type) for a future FL Studio / Launchkey script.
- **Personal use**: JUCE is free for personal projects like this one.
