# Changelog

## 1.6.0
- **KILLS page** (a seventh page, after the pager arrow): **Kill Fade** 2 / 5 / 10 / 20 / 25 / 30 ms for the Low band
  (Mid takes half, High a third), **25 ms by default**; **Crossover** LR8 (Mixxx, as before) or LR4 (gentler, 24 dB/oct);
  and **Toggle / Moment.** for the kill buttons, moved here from beside ISOLATOR on REMIX. With the isolator knobs,
  the kills and Filter on the same page. None of these is saved in presets.
- REMIX: the kill buttons are back to their small size (1.5.9 had them grow).

## 1.5.3
- **Kills fade per band:** Low 10 ms, Mid 5 ms, High 3 ms (S-curve). A fast fade on a big bass note spreads a few
  hundred Hz above it: a soft tick that a high-passed Filter still lets through, even with no bass audible. With 10 ms
  on Low that tick is about 6x lower than with 1.5.2's 4 ms, and a kick still cuts dry.

## 1.5.2
- **Cleaner kills.** Kill Low / Mid / High now fade over 4 ms on an S-curve instead of 0.7 ms: still instant to the
  ear, but a bass note cut mid-cycle no longer clicks. On micro-cuts of a bass tone the crackle energy drops about 30x.

## 1.5.1
- **Kill Buttons Toggle / Momentary** (REMIX page, beside ISOLATOR): Momentary makes the three isolator kills follow
  the controller button, on while it is held, for micro-cuts; Release keeps toggling. Works for MPC MIDI Learn and
  for the notes on RMXXXL's own MIDI port. (Switch Mode, in the parameter list, still sets Release and the kills
  together.) Not saved in presets.

## 1.5.0
- **Delay T3-style echo controls** (ECHO page):
  - **Filter:** one knob on the repeats, open in the middle; left a low-pass to 250 Hz, right a high-pass to 4 kHz.
    It filters every repeat and again on each pass, and stays active in Freeze.
  - **Freeze:** closes the echo's input and loops what is in it endlessly (feedback 1, Tone and Drive out, Filter
    in). Echo Beat still works while frozen. Not saved in presets.
  - **Echo Beat 1/32** at the front of the list (REMIX and ECHO). Saves from before 1.5 are moved up one on load, so
    their Echo Beat stays the same.
  - **Tape / Skip** for Free mode: Tape glides (as in 1.4), Skip jumps fast in pitch and rhythm, T3 Free Run style.
- **Isolator First:** the isolator works as if it sat in a slot before RMXXXL: its kills also cut the dry signal
  Release falls back to. Kill all three and everything is silent, Release on or off, while the effect tails ring on.
  Off by default (as before); not saved in presets.
- Four new parameters, appended after the existing ones.

## 1.4.0
- **ECHO page.** A new page for the echo:
  - **Mode Sync / Free.** Sync follows Echo Beat (below). Free uses a **Time** knob in ms (20 ms to 2 s) that glides
    like a tape echo's speed control: turn it while the repeats ring and they slide in pitch, for build-ups. Switching
    from Sync to Free starts Time at the time you were hearing, so the switch makes no jump. The Time readout says
    SYNC in Sync mode. Release FX Echo Out uses the Free time in Free mode.
  - **Master-friendly controls:** Drive (tape saturation in the loop), Tone (loop low-pass, 1 to 12 kHz), Low Cut
    (high-pass on the echo's input, 20 to 600 Hz, default 120 Hz so a master's kick and bass stay dry), Wow (wow and
    flutter depth), Width (0 to 200 %) and Duck (the repeats dip while the music plays and bloom in the gaps).
  - **Echo Thru Release:** with it On, Release cuts the effect chain to dry but the echo keeps ringing on top, so a
    build-up can end on Release with its repeats carrying on. Off by default (Release cuts everything, as before);
    Panic always clears the echo.
  - Nine new parameters, appended after the existing ones: saved projects and presets load as before, with the new
    controls at their defaults.
- **Echo: smooth beat changes for live play.** Changing Echo Beat (or a tempo jump) no longer drags the delay time
  across the repeats, which bent their pitch and pulled them off the beat. The echo now has two read heads and
  crossfades from the old length to the new one in about 46 ms: the repeats already ringing keep their pitch and stay on
  the beat grid, even with the feedback pushed up. Small tempo drift still glides, slowly enough to stay pitch-stable.
- **Echo: more analog.** Soft tape-style saturation in the loop (high feedback warms up and compresses instead of
  clipping), each repeat a little darker, a light wow and flutter that wanders slightly differently left and right, and
  a 4-point interpolated read so the highs survive the movement.
- **Gen2 (aarch64) build** for the MPC Live III and other 64-bit units (`ARCH=aarch64 ./build.sh`); on Gen2 the samples
  and presets folders go on the drive the plugin is installed on.

## 1.3.0
Asked for in a GitHub issue (benja0496-cmd), plus the bigger knobs and text.
- **EQ Kills:** Kill Low, Kill Mid and Kill High buttons under the Low / Mid / High knobs on REMIX cut a band to zero
  at once (tap on, tap again off). MIDI notes MIDI Root +11 / +12 / +13. They are ordinary parameters, so they map to
  automation.
- **Panic is clean:** it no longer resets with the signal running (that made the artifacts). The effects crossfade out
  to the dry signal in 5 ms, everything goes back to its default behind it (tails cleared, pads faded and stopped), and
  the effects fade back in over 5 ms. The sound keeps passing the whole time. The limiter keeps running through it.
- **Bigger knobs and text:** the knobs are the largest the Force draws right (radius 58 black, 57 grey) and the knob
  names and values use the Meta4MPCXXL 0.1.2 sizes (35.7 / 37.4 px) with small value boxes. Names that don't fit are
  shortened (BUILD, BREAK, RES, FDBACK, VERB, CL VERB, PAD LVL, PAD TUN, LO XOV, HI XOV, BLD HPF, BRK LPF, LIM DRV,
  RISE T, RISE D); SCENE DEPTH is on two lines. The page layout follows the supplied pictures.
- **Also in the engine, not on screen yet:** Switch Mode (Toggle / Momentary: Release and the Kills follow the
  controller button while it is held) and Panic Recall (Factory, Last Used or a preset slot). Both default to the old
  behaviour. The plugin cannot see the MPC's Shift key, so a Shift-held momentary mode is not built.
- Parameters are appended (80 now) and four are renamed to the shortened names; saved projects keep their values.
  Tested on an Akai Force (MPC OS 3.9.1 with MockbaMod).

## 1.2.3
- Built on the latest wrapper and includes the Q-Link and automation fix (mpc-vst-plugins #486-#489): Q-Links now
  move this plugin's parameters on the track's automation screen (MPC no longer rebuilds its parameter screen on every
  write, at most one refresh per 50 ms), and the build keeps every parameter's index fixed (`params.lock`), so saved
  projects, automation and Q-Link maps stay on the right parameters in later versions. Nothing else changed.
- Packaged with the fixed L'Cronx release tools (the ' in the plugin folder name is escaped in install.sh and
  uninstall.sh, and the catalog check no longer flags it). Installs over 1.2.2 in place: no need to uninstall first.

## 1.2.2
- Packed under **L'Cronx**: the plugin folder is now `L'Cronx - VST - RMXXXL` and MPC lists the maker as L'Cronx. Nothing else
  changed from 1.2.1. If you installed 1.2.1, run its `uninstall.sh` first (copy out anything you saved inside the plugin
  folder), then install 1.2.2. The installer handles the ' in the folder name.

## 1.2.1
- **Q-Links follow the screen** on every page: bank 1 = the top row left to right, bank 2 = the bottom row left to
  right, so Force knob N sits under screen column N.
- **On/off switches flip with a small Q-Link turn either way** (Release, Clouds, Freeze, Reverse, Rolls), once per turn.
- **Lists can't race any more**: a Q-Link moves Beats, Echo Beat, Mode and the other lists one option at a time, at
  most one every 0.2 s (Beats used to skip from 1/2 to 4). Screen taps still jump straight to any option.
- **Clouds no longer drops the volume**: switching it on cost 9 dB of dry signal (Clouds' own -3 dB dry crossfade and
  its output stage halving everything). Clouds now runs fully wet and RMXXXL mixes: the dry stays at full level up to
  Blend 50 %, the wet comes in on top; each mode's wet level is trimmed to sit near the dry.
- Fix: the big knobs (Build Up, Break Down, Filter, Low / Mid / High, Reverb on its page, the ADSR, Limit Drive and
  Ceiling) slid up and down on the Force instead of turning. Their 1.2.0 filmstrip was 16384 px tall, MPC's limit;
  they are back to the 1.1.1 size, which draws right on the device.

## 1.2.0
Fixes from the first test on an Akai Force (MPC OS 3.9.1), and the features asked for after it.

**Fixes**
- **Screen pads and buttons fire on every tap.** A trigger kept reading back as pressed, so MPC's next tap only
  released it and every second tap did nothing (it felt like a delay of seconds). Pads, Release FX, Trigger, Reload and
  the new buttons now fire on each tap.
- **Readable option lists.** The open lists (Echo Beat, Mode, Quality, Sound, Roll Beat) were drawn in a tiny dotted
  font; they now use the same font and size as everything else.
- **Q-Links on lists and switches** no longer race past the option you want: a list moves one option per three small
  knob steps, an on/off switch per two. (Needs confirming on hardware.)
- **Release** didn't kill the effect, it only played a release effect for a moment (see below).

**New**
- **Release is a kill switch** (REMIX, ON / OFF): on, the whole effect crossfades to the dry input and stays there; off,
  it comes back exactly as it was. No parameter changes. **Hard** cuts in 5 ms, **Smooth** fades over Beats.
- **RELEASE FX** has its own button (Echo Out / Vinyl Brake / Backspin, as before).
- **PANIC**: every effect control back to factory settings, Release off, pads and rolls stopped, all tails cleared.
  The pad setup (sounds, envelopes, level, tune, roll beat, MIDI root) stays.
- **Presets**: 16 user slots on SETUP (Preset, SAVE, LOAD, status line), stored in `/sdcard/RMXXXL Presets`, pad
  sounds and envelopes included.
- **Noise riser**: Riser Tune (±24 semitones) and Riser Duck (ducks it under the incoming beat).
- **MIDI**: root + 9 switches Release, root + 10 is Panic (root + 8 stays Release FX). The README and the INSTALL.md in
  the release zip now explain the MIDI routing step by step.
- **No more drop-downs covering the page**: Echo Beat, Clouds Mode, Quality and Roll Beat are always-visible button
  grids, and the 16 preset slots are a grid too. Only the 17-entry pad Sound picker is still a list (it closes on a pick).
- **REMIX lower half is a big-button panel** for performance: Echo Beat, Release FX, Beats, RELEASE FX and a red
  PANIC; Feedback moved up next to Echo, Noise to SETUP. CLOUDS shows its six modes as a row of big buttons.
- **Bigger controls**: larger knobs (as large as MPC's filmstrip limit allows), big ON / OFF switches, taller buttons
  and option boxes.

**Under the hood**
- Framework (sd88me/mpc-vst-plugins) updated: one engine call at a time per instance, MIDI CC 20-35 / NRPN control.
- Fixed an undefined integer shift in Clouds' looping sample player (no change in sound).
- Q-Links: REMIX bank 2 now ends with Release and Hard / Smooth (Ceiling and Limit Drive stay on SETUP); SETUP gains
  Riser Tune, Riser Duck, Noise and Preset on bank 2. MIDI CC 20-35 move the REMIX Q-Links.
- The MIDI note table moved off the SETUP page into the docs.

## 1.1.1
- All text on every page is one size (about 24 px), in MPC's own font (Titillium Web).

## 1.1.0
- **PADS page**: four big pads, a latching roll per pad, and one row of Attack / Decay / Sustain / Release that
  edits the pad selected in Edit Pad (each pad keeps its own envelope and sound).
- **Swappable one-shots**: each pad plays its built-in drum or one of 16 sample slots, the `.wav` files in
  `/sdcard/RMXXXL Samples` (sorted by name). Reload re-reads the folder.
- Larger text and buttons across the skin.
- Fix: the sample folder read as empty on 32-bit ARM file systems (64-bit file offsets).

## 1.0.1
- New knob art: BLACK knobs for the main controls, GREY for the rest, on a tick scale.

## 1.0.0
- First version as RMXXXL v.1 by ANDREALPHEUS: isolator, DJ filter, Scene FX (Build Up / Break Down),
  tempo-synced echo, Release FX (Echo Out / Vinyl Brake / Backspin), Clouds (Parasites, six modes),
  Dragonfly Plate / Room / Hall, X-Pad drums, look-ahead brickwall limiter, black skin.
