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
# Updating = just install the new pkg. Older copies the user may have in their own ~/Library (manual installs) would be
# loaded by the host instead of the new one, so the preinstall MOVES them (never deletes) to
# ~/Library/Audio/Plug-Ins/Polaris old versions/, which no host scans; the postinstall refreshes the AU cache.
mk_scripts () {   # $1 = scripts dir, $2 = bundle extension this package installs (vst3 | component)
  mkdir -p "$1"
  local names=""; for b in "$STAGE"/*."$2"; do [ -e "$b" ] && names="$names \"$(basename "$b")\""; done
  local sub="Components"; [ "$2" = vst3 ] && sub="VST3"
  cat > "$1/preinstall" <<PRE
#!/bin/bash
U=\$(stat -f%Su /dev/console 2>/dev/null)
H=\$(dscl . -read "/Users/\$U" NFSHomeDirectory 2>/dev/null | awk '{print \$2}')
[ -n "\$H" ] && [ -d "\$H/Library/Audio/Plug-Ins/$sub" ] || exit 0
OLD="\$H/Library/Audio/Plug-Ins/Polaris old versions/\$(date +%Y%m%d-%H%M%S)"
for n in $names; do
  if [ -e "\$H/Library/Audio/Plug-Ins/$sub/\$n" ]; then
    mkdir -p "\$OLD" && mv "\$H/Library/Audio/Plug-Ins/$sub/\$n" "\$OLD/" && chown -R "\$U" "\$OLD"
  fi
done
exit 0
PRE
  cat > "$1/postinstall" <<'POST'
#!/bin/bash
killall -9 AudioComponentRegistrar 2>/dev/null || true
exit 0
POST
  chmod +x "$1/preinstall" "$1/postinstall"
}
mk_scripts "$WORK/scripts-vst3" vst3
mk_scripts "$WORK/scripts-au" component
pkgbuild --root "$WORK/vst3" --identifier "$BID.vst3" --version "$VER" --install-location / --scripts "$WORK/scripts-vst3" "$WORK/vst3.pkg"
COMP=""; if ls "$WORK"/au/Library/Audio/Plug-Ins/Components/*.component >/dev/null 2>&1; then
  pkgbuild --root "$WORK/au" --identifier "$BID.au" --version "$VER" --install-location / --scripts "$WORK/scripts-au" "$WORK/au.pkg"; COMP="yes"; fi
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
