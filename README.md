# ScaleSight

A MIDI note monitor plugin for FL Studio (VST3, Windows 64-bit). It shows what you're playing in
real time: the keys you hold, the chord name, and which keys and scales fit what you've been playing.
It makes no sound. It sits next to your synth in FL Studio's Patcher and listens to the same MIDI.

> **Status: stage 1 of 5.** The plugin loads, receives MIDI, lists the notes you hold and has the
> MIDI pass-through switch. The keyboard, chord name and scale finder come in the next stages.

## What's in this folder

| Path | What it is |
|---|---|
| `CMakeLists.txt` | The build recipe. Downloads JUCE 8 (the plugin framework) and Catch2 (tests) automatically. |
| `core/` | The music-theory code (note names, and later chords and scales) in plain C++, with no JUCE. |
| `Source/` | The plugin: `PluginProcessor` (audio side), `PluginEditor` (window), `NoteBridge.h` (lock-free hand-over between them), `Theme.h` (colours). |
| `tests/` | Unit tests for `core/`. |
| `.github/workflows/build.yml` | Lets GitHub build the Windows plugin and run the tests for you (Option A below). |

---

## Step 1: Build the plugin

### Option A: let GitHub build it (nothing to install)

Every push to the repository starts a build. Open the **Actions** tab on GitHub, click the newest
**Build ScaleSight** run, and when it shows a green tick download **ScaleSight-Windows** at the bottom
of the page. Unzip it. Inside is `VST3/ScaleSight.vst3` and `ScaleSight.exe` (the standalone app).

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

## Good to know

- **Settings are saved in your FL project**: pass-through and window size (from stage 4: the chosen
  scale too). Projects saved with the earlier web-interface version of ScaleSight open with default settings.
- **Real-time safe**: the audio side never locks, allocates or talks to the window. The window
  reads note data from lock-free atomics on a 30 Hz timer.
- **Note names** follow FL Studio's numbering: middle C (MIDI note 60) is **C5**.
- **Info for controller scripts**: ScaleSight publishes four read-only, non-automatable parameters
  (Key, Mode, Chord root, Chord type) for a future FL Studio / Launchkey script.
- **Personal use**: JUCE is free for personal projects like this one.
