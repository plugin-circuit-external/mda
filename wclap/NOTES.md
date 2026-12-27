# The MDA plugins

WCLAP ports of the 24 plugins in [mda-plugins-juce](https://github.com/hollance/mda-plugins-juce), Matthijs Hollemans' JUCE version of
Paul Kellett's MDA plugins (MIT). They are not official builds. The base is the repository's last commit: v1.1.0 and four more, which add
Dither and Ambience's handling of very small numbers.

Build: `scripts/build-port.sh ../mda mda-jx10` in `circuit-forge`, and the other names in `CMakeLists.txt` alike. Each plugin is a bundle
of its own. No submodules are needed.

## The editor

The originals have JUCE's generic editor, and so do these. DejaVu Sans replaces the system's font. The window has a corner to resize it
with. The module sends the sample rate to the page, because some plugins show times and frequencies that depend on it.

## What was changed

- `createEditor()` returns nothing in `module.wasm` (`MDA_HEADLESS`).
- A guard before and after each plugin: samples that aren't finite numbers become 0, the others stay within ±100 (+40 dBFS). When the output
  needed it, the plugin's state is cleared, so nothing stays loud or silent. The four instruments have no input, only the output is guarded.
- A state with a value that isn't a number is refused. It got into the filters and silenced the plugin until it was started again.
- RezFilter, JX10: at some high settings the filter gets unstable, and stayed silent for good after reaching infinity. It starts anew now.
- JX10: a change from a POLY to a MONO mode while keys were held left notes that nothing ended. So did the same key pressed twice.
- DX10, EPiano, JX10, Piano: room for 1000 events per block instead of 40. The ones beyond that were lost, note-offs too. Of more than 1000
  only note-ons are lost now.
- DX10, EPiano, JX10, Piano: "all sound off" (CC 120) ends all notes, as "all notes off" does, also those that began in the same block.
- BeatBox: a reset also clears the envelope. TestTone: a reset also starts the sweep again.
- BeatBox: the hi-hat was silent at 192 kHz with a high rate, its sound was longer than the memory for it.
- Detune: after a reset, or a second start, the two copies weren't crossfaded any more.
- Ambience: the memory of the delays was allocated again with each start and never freed, and a reset before the first start crashed.
- Bandisto, BeatBox, Detune, Stereo, SubSynth: the sample rate has a value before the first start, some texts depend on it.

Beside these cases the sound is the same as the original's, bit for bit, in 1540 native renders.

## Factory programs

Those of DX10, EPiano, JX10 and Piano are in the menu above the editor and in the parameter Program, as in JUCE's VST3 version.

## What doesn't work, as in the original

- Program changes by MIDI do nothing in EPiano and Piano.
- TestTone is silent until a mode is chosen, and RezFilter with a low Freq and no modulation.
- EPiano's modulation wheel only works for the block that it arrives in.
- Loudness: below 0 dB the right channel's filter also hears the left one.
- Degrade, Dynamics, Envelope, Image, Loudness and RezFilter can get very loud at extreme settings. The guard only stops them at +40 dBFS.
- BeatBox plays only its trigger filter for 2 seconds after it was started or reset, as it does after the filter's setting was changed.
- Envelope puts out a constant voltage in some modes, as its README says.
