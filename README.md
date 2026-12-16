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
  (a 75 BPM song fits a 150 BPM trap beat). Use DAW copies the current project BPM into the search filter.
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
The external WAV bank and MIDI files are supplied separately. Choose Pack folder and select the extracted MIDI DRUMS BIBLE directory. Load kits accepts ORACLE Kits or its parent. Each of the 10 kits has eight options on each of 12 GM drum pads and the pitched 808 pad, with note 60 as its root. The kit root holds the Classic set. Its seven sibling sounds live in Punch, Dust, Glass, Velvet, Wire, Grain and Air subfolders. The earlier Classic-only bank still works. The display reads the optional Eclipse.png and Grind Studio.png next to Bank.json. The optional Typography directory contains pirataone.ttf for the wordmark, cinzel.ttf for headings and poppins.ttf for action buttons, with their OFL licenses. The editor uses system fonts if they are missing. The art, fonts and sounds are supplied separately from this repository.

The MIDI view shows the selected full GM song in eight-bar pages. The playhead follows Play MIDI. Brightness reflects velocity. The Kit view contains the waveform pads and input mode. Listen plays an available reference MP3 at its recorded tempo.

Sync DAW is the default for Play MIDI when the host supplies tempo. During playback, the plugin uses the host quarter-note position and launches the first note sequence on the next bar. It follows tempo changes and seeks, including loop wraps. A stopped DAW pauses a locked preview. A fresh click while stopped auditions at project speed until the host rolls. Hosts with tempo only cannot align bar position. Source patterns keep their original four-quarter phrasing. Other project meters affect the initial launch boundary.

Original keeps the current position and uses the file BPM independently. The standalone app and a fresh audition without a host clock use the file tempo. Sync mode is stored per project. The search controls are independent of playback.

Click the centre ring to play or stop. Drag the ring vertically to change kits without restarting the song. The moving point follows bar position, the ring responds to the signal, and the kick produces a pulse. Tap a waveform to hear that pad. The arrows below a pad change only its sound. Click the sound name for its menu. Reset pads restores the Classic choices. Use DAW in the Filter row narrows the search by project tempo.

For DAW playback, drag a GM file into your project. Use Drums only for the drum track, 808 only on a second instance for the separate bass track. If the DAW preserves channels on one track, choose Drums 10 + Bass 1. The session stores kit, pad choices, input mode and level. The kit location is local to the computer.

For a developer test with the external test library, run oracle_snapshot with paths to the pack, a temporary output directory and ORACLE Kits. It checks all pads at three sample rates, plays a complete GM song through kit changes and checks state recall.

To render a private demo, pass an optional fourth argument to oracle_snapshot for a new frame directory. The tool writes 30 fps JPEGs and mono 48 kHz float PCM from the loaded local library. The test clock runs at 120 BPM before switching to Original. Keep all generated previews and assets outside the repository.

In the library, click the star on a row to save it on this computer. Saved filters the list. Clear resets the filters. GM rack, Sections and Stems switch between drum-rack MIDI, multitrack song sections and individual instrument parts.
