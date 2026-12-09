#!/bin/bash
# Signs the Mac build with Developer ID, makes ORACLE-<version>-mac.dmg, notarizes and staples it.
#   scripts/package-mac.sh <build dir> <out dir>
# Notarization needs a notarytool keychain profile named ORACLE (made once with
#   xcrun notarytool store-credentials ORACLE --apple-id <id> --team-id PN5W3C8CG8 --password <app-specific password>
# or with --key/--key-id/--issuer for an App Store Connect API key). Without it the dmg is signed but not notarized.
set -euo pipefail
BUILD="${1:?build dir}"; OUT="${2:?out dir}"
ID="Developer ID Application: FFUNK Media LLC (PN5W3C8CG8)"
VERSION=$(grep -m1 -oE "project\(ORACLE VERSION [0-9.]+" "$(dirname "$0")/../CMakeLists.txt" | awk '{print $3}')
ART="$BUILD/ORACLE_artefacts/Release"
STAGE="$OUT/stage"; DMG="$OUT/ORACLE-$VERSION-mac.dmg"
rm -rf "$STAGE" "$DMG"; mkdir -p "$STAGE"

cp -R "$ART/VST3/ORACLE.vst3" "$ART/AU/ORACLE.component" "$ART/Standalone/ORACLE.app" "$STAGE/"
for b in "$STAGE/ORACLE.vst3" "$STAGE/ORACLE.component" "$STAGE/ORACLE.app"; do
  xattr -cr "$b"
  codesign --force --deep --options runtime --timestamp --sign "$ID" "$b"
  codesign --verify --strict --verbose=1 "$b"
done

ln -s /Library/Audio/Plug-Ins/VST3 "$STAGE/Drop ORACLE.vst3 here (VST3)"
ln -s /Library/Audio/Plug-Ins/Components "$STAGE/Drop ORACLE.component here (AU)"
ln -s /Applications "$STAGE/Applications"
cat > "$STAGE/HOW TO INSTALL.txt" <<'TXT'
ORACLE - MIDI DRUMS BIBLE

1. Drag ORACLE.vst3 onto "Drop ORACLE.vst3 here (VST3)".
   Ableton, FL Studio, Studio One, Reaper and most DAWs use this one.
2. Logic or GarageBand? Also drag ORACLE.component onto "Drop ORACLE.component here (AU)".
3. Open your DAW and load ORACLE on an instrument track (it is listed under Grind Studio).
4. The first time, show ORACLE where you unzipped MIDI DRUMS BIBLE.

You can also open ORACLE.app on its own (drag it to Applications first).

Tell it the speed and the feeling of your song. Drag the beat onto a track.
GRIND STUDIO
TXT

hdiutil create -volname "ORACLE" -srcfolder "$STAGE" -ov -format UDZO "$DMG" >/dev/null
codesign --force --timestamp --sign "$ID" "$DMG"

if xcrun notarytool history --keychain-profile ORACLE >/dev/null 2>&1; then
  xcrun notarytool submit "$DMG" --keychain-profile ORACLE --wait
  xcrun stapler staple "$DMG"
  spctl -a -t open --context context:primary-signature -v "$DMG"
else
  echo "NOT NOTARIZED: no notarytool profile named ORACLE in the keychain (see the top of this script)."
fi
echo "$DMG"
