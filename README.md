# ORACLE

The beat browser and sampler of **MIDI DRUMS BIBLE** by Grind Studio. The MIDI pack itself is not in this repository: ORACLE only
reads it from the buyer's own disk. Get the pack at https://m.thegrind.studio/midi-drums-bible

Licence: GNU AGPL v3 (see LICENSE). Built with JUCE, used under its AGPLv3 licence.

The beat finder of MIDI DRUMS BIBLE (Grind Studio). A small plugin (VST3 + AU on Mac, VST3 on Windows, plus a standalone app):
tell it the speed and the feeling of your song, it lists the beats of the pack that fit, you listen to them and drag any part
(full song, intro, verse, hook, switch-up, each drum alone, GM one-track) onto a track in your DAW.

- Reads the unzipped pack from disk (it looks in Downloads, Desktop, Music, Documents for a folder named like
  "MIDI DRUMS BIBLE", else the user shows it once; the path is saved in
  `~/Library/Application Support/Grind Studio/ORACLE/ORACLE.settings`). Any folder holding `<Style>/MDK2_<Style>_BeatNN_<bpm>bpm/`
  beat folders works; MP3 previews are matched by the beat's name anywhere in the pack.
- Feelings per style: `Source/BeatLibrary.cpp` (`styleBook`). Ten feelings shared with the web finder.
- Speed: within about 3.5% of the chosen BPM, and with "Half and double time too" also at half or double it
  (a 75 BPM song fits a 150 BPM trap beat). "Use my song's tempo" reads the DAW's tempo.
- Previews play the beat's MP3 through the plugin's own output (it loads as an instrument).

## Build (Mac)

JUCE 8.0.9 is kept outside the repo (pass `-DJUCE_DIR`, or CMake fetches it).

    cmake -S . -B build -G Xcode -DJUCE_DIR=/Volumes/T7/_builds/oracle/JUCE
    cmake --build build --config Release

Builds a universal (arm64 + x86_64) VST3, AU and app in the build directory. Set COPY_AFTER_BUILD=ON to install locally.
`auval -v aumu Orcl Grnd` checks the AU.

Dev check: `-DORACLE_SNAPSHOT=ON` builds `oracle_snapshot <pack folder> <out dir>`, which scans the pack, prints the counts and
saves PNGs of the window rendered off screen.

## Sampler
The external WAV bank and MIDI files are supplied separately. Choose Pack folder and select the extracted MIDI DRUMS BIBLE directory. Load WAV kits accepts ORACLE Kits or its parent. The ten 48 kHz WAV kits share 12 GM pads and a pitched bass on note 60. The pad and input labels show the mapping.

Listen plays an available reference MP3. Play MIDI plays the selected full GM song with the current bank at its original tempo. Use the kit menu to switch sounds during playback. Stop all ends the preview. The tempo button uses the host BPM to filter results.

For DAW playback, drag a GM file into your project. Use Drums only for the drum track, 808 only on a second instance for the separate bass track. If the DAW preserves channels on one track, choose Drums 10 + Bass 1. The session stores kit, input mode and level. The kit location is local to the computer.

For a developer test with the external test library, run oracle_snapshot with paths to the pack, a temporary output directory and ORACLE Kits. It checks all pads at three sample rates, plays a complete GM song through kit changes and checks state recall.
