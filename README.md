# ORACLE

The beat browser of **MIDI DRUMS BIBLE** by Grind Studio. The MIDI pack itself is not in this repository: ORACLE only
reads it from the buyer's own disk. Get the pack at https://m.thegrind.studio/midi-drums-bible

Licence: GNU AGPL v3 (see LICENSE). Built with JUCE, used under its AGPLv3 licence.

The beat finder of MIDI DRUMS BIBLE (Grind Studio). A small plugin (VST3 + AU on Mac, VST3 on Windows, plus a standalone app):
tell it the speed and the feeling of your song, it lists the beats of the pack that fit, you listen to them and drag any part
(full song, intro, verse, hook, switch-up, each drum alone, GM one-track) onto a track in your DAW.

- Reads the unzipped pack from disk (it looks in Downloads, Desktop, Music, Documents for a folder named like
  "MIDI DRUMS BIBLE", else the user shows it once; the path is saved in
  `~/Library/Application Support/Grind Studio/ORACLE/ORACLE.settings`). Any folder holding `<Style>/MDK2_<Style>_BeatNN_<bpm>bpm/`
  beat folders works; MP3 previews are matched by the beat's name anywhere in the pack.
- Feelings per style: `Source/BeatLibrary.cpp` (`styleBook`). Six feelings: Sad, Summer, Club, Dark, Chill, Hype.
- Speed: within about 3.5% of the chosen BPM, and with "Half and double time too" also at half or double it
  (a 75 BPM song fits a 150 BPM trap beat). "Use my song's tempo" reads the DAW's tempo.
- Previews play the beat's MP3 through the plugin's own output (it loads as an instrument).

## Build (Mac)

JUCE 8.0.9 is kept outside the repo (pass `-DJUCE_DIR`, or CMake fetches it).

    cmake -S . -B build -G Xcode -DJUCE_DIR=/Volumes/T7/_builds/oracle/JUCE
    cmake --build build --config Release

Builds a universal (arm64 + x86_64) VST3, AU and app and copies the plugins to `~/Library/Audio/Plug-Ins`.
`auval -v aumu Orcl Grnd` checks the AU.

Dev check: `-DORACLE_SNAPSHOT=ON` builds `oracle_snapshot <pack folder> <out dir>`, which scans the pack, prints the counts and
saves PNGs of the window rendered off screen.

## Still to do
- Windows VST3 build (CMake works the same; needs a Windows machine or CI runner).
- Sign with the Developer ID certificate, notarize, and a .pkg installer.
