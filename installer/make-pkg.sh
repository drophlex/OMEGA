#!/bin/bash
# Polaris Sound Lab · macOS installer package for a plug-in (VST3 + AU), signed and notarized when the secrets exist.
#   make-pkg.sh NAME VERSION BUNDLEID STAGE_DIR OUT.pkg     (STAGE_DIR holds X.vst3 and X.component)
# Optional env: MAC_APP_IDENTITY ("Developer ID Application: …"), MAC_PKG_IDENTITY ("Developer ID Installer: …"),
#               NOTARY_APPLE_ID, NOTARY_TEAM_ID, NOTARY_PASSWORD (app-specific password)
set -euo pipefail
NAME="$1"; VER="$2"; BID="$3"; STAGE="$4"; OUT="$5"
WORK=$(mktemp -d)
mkdir -p "$WORK/vst3/Library/Audio/Plug-Ins/VST3" "$WORK/au/Library/Audio/Plug-Ins/Components"
cp -R "$STAGE"/*.vst3 "$WORK/vst3/Library/Audio/Plug-Ins/VST3/"
cp -R "$STAGE"/*.component "$WORK/au/Library/Audio/Plug-Ins/Components/" 2>/dev/null || true
for b in "$WORK"/vst3/Library/Audio/Plug-Ins/VST3/*.vst3 "$WORK"/au/Library/Audio/Plug-Ins/Components/*.component; do
  [ -e "$b" ] || continue
  if [ -n "${MAC_APP_IDENTITY:-}" ]; then codesign --force --deep --timestamp --options runtime -s "$MAC_APP_IDENTITY" "$b"; else codesign --force --deep -s - "$b"; fi
done
pkgbuild --root "$WORK/vst3" --identifier "$BID.vst3" --version "$VER" --install-location / "$WORK/vst3.pkg"
COMP=""; if ls "$WORK"/au/Library/Audio/Plug-Ins/Components/*.component >/dev/null 2>&1; then
  pkgbuild --root "$WORK/au" --identifier "$BID.au" --version "$VER" --install-location / "$WORK/au.pkg"; COMP="yes"; fi
cat > "$WORK/dist.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>$NAME $VER · Polaris Sound Lab</title>
  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_localSystem="true"/>
  <choices-outline><line choice="vst3"/>$( [ -n "$COMP" ] && echo '<line choice="au"/>' )</choices-outline>
  <choice id="vst3" title="VST3" description="/Library/Audio/Plug-Ins/VST3"><pkg-ref id="$BID.vst3"/></choice>
  <pkg-ref id="$BID.vst3">vst3.pkg</pkg-ref>
$( [ -n "$COMP" ] && printf '  <choice id="au" title="Audio Unit (Logic, GarageBand, Ableton)" description="/Library/Audio/Plug-Ins/Components"><pkg-ref id="%s.au"/></choice>\n  <pkg-ref id="%s.au">au.pkg</pkg-ref>\n' "$BID" "$BID" )
</installer-gui-script>
XML
if [ -n "${MAC_PKG_IDENTITY:-}" ]; then
  productbuild --distribution "$WORK/dist.xml" --package-path "$WORK" --sign "$MAC_PKG_IDENTITY" --timestamp "$OUT"
else
  productbuild --distribution "$WORK/dist.xml" --package-path "$WORK" "$OUT"
fi
if [ -n "${NOTARY_PASSWORD:-}" ] && [ -n "${MAC_PKG_IDENTITY:-}" ]; then
  xcrun notarytool submit "$OUT" --apple-id "$NOTARY_APPLE_ID" --team-id "$NOTARY_TEAM_ID" --password "$NOTARY_PASSWORD" --wait
  xcrun stapler staple "$OUT"
fi
echo "$OUT"
