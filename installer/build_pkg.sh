#!/bin/bash
# Uso: installer/build_pkg.sh VERSION objetivo "Nombre" slug  (tras compilar en Release)
set -euo pipefail
VERSION="$1"; TARGET="$2"; NAME="$3"; SLUG="$4"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$(mktemp -d)"
ID="com.asthomhb.$SLUG.vst3"
mkdir -p "$WORK/root" "$WORK/resources" "$WORK/scripts" "$ROOT/dist"
ditto "$ROOT/build/${TARGET}_artefacts/Release/VST3/$NAME.vst3" "$WORK/root/$NAME.vst3"

# Quita la marca de cuarentena para que el DAW cargue el plugin sin avisos
printf '#!/bin/sh\n/usr/bin/xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/%s.vst3" 2>/dev/null\nexit 0\n' "$NAME" > "$WORK/scripts/postinstall"
chmod +x "$WORK/scripts/postinstall"

pkgbuild --analyze --root "$WORK/root" "$WORK/component.plist"
/usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$WORK/component.plist" || true
pkgbuild --root "$WORK/root" --component-plist "$WORK/component.plist" \
    --identifier "$ID" --version "$VERSION" \
    --install-location /Library/Audio/Plug-Ins/VST3 \
    --scripts "$WORK/scripts" "$WORK/component.pkg"

cp "$ROOT/installer/LICENSE.txt" "$ROOT/installer/welcome.txt" "$WORK/resources/"
cp "$ROOT/installer/art/$SLUG.png" "$WORK/resources/background.png"
cat > "$WORK/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$NAME</title>
    <welcome file="welcome.txt"/>
    <license file="LICENSE.txt"/>
    <background file="background.png" alignment="bottomleft" scaling="none"/>
    <background-darkAqua file="background.png" alignment="bottomleft" scaling="none"/>
    <options customize="never" require-scripts="false" hostArchitectures="x86_64,arm64"/>
    <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
    <volume-check><allowed-os-versions><os-version min="10.15"/></allowed-os-versions></volume-check>
    <choices-outline><line choice="plugin"/></choices-outline>
    <choice id="plugin" title="$NAME VST3"><pkg-ref id="$ID"/></choice>
    <pkg-ref id="$ID">component.pkg</pkg-ref>
</installer-gui-script>
XML
productbuild --distribution "$WORK/distribution.xml" \
    --resources "$WORK/resources" --package-path "$WORK" "$ROOT/dist/$SLUG-$VERSION-Mac.pkg"
