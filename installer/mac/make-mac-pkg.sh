#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION="$(sed -nE 's/^project\(VesperB2 VERSION ([0-9.]+).*/\1/p' "$ROOT_DIR/CMakeLists.txt")"
NAME="Don-Key Organ B-2"
ARTEFACTS="$ROOT_DIR/build/VesperB2_artefacts/Release"
VST3="$ARTEFACTS/VST3/$NAME.vst3"
AU="$ARTEFACTS/AU/$NAME.component"
APP="$ARTEFACTS/Standalone/$NAME.app"
OUT_DIR="$ROOT_DIR/dist"
OUT="$OUT_DIR/DonKeyOrganB2-${VERSION}-macOS.pkg"

[ -n "$VERSION" ] || { echo "No se pudo leer la version de CMakeLists.txt"; exit 1; }
[ -d "$VST3" ] || { echo "No existe $VST3"; exit 1; }
[ -d "$AU" ] || { echo "No existe $AU"; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/root_vst3" "$WORK/root_au" "$WORK/root_app" "$WORK/resources" "$OUT_DIR"

ditto --norsrc --noextattr --noacl "$VST3" "$WORK/root_vst3/$NAME.vst3"
ditto --norsrc --noextattr --noacl "$AU" "$WORK/root_au/$NAME.component"
if [ -d "$APP" ]; then
    ditto --norsrc --noextattr --noacl "$APP" "$WORK/root_app/$NAME.app"
fi

for item in "$WORK/root_vst3/$NAME.vst3" "$WORK/root_au/$NAME.component" "$WORK/root_app/$NAME.app"; do
    [ -e "$item" ] || continue
    if [ -n "${DEVID_APP:-}" ]; then
        codesign --force --deep --options runtime --timestamp --sign "$DEVID_APP" "$item"
    else
        codesign --force --deep --sign - "$item"
    fi
done

xattr -cr "$WORK/root_vst3" "$WORK/root_au" "$WORK/root_app" 2>/dev/null || true

pkgbuild --analyze --root "$WORK/root_vst3" "$WORK/vst3.plist" >/dev/null
/usr/libexec/PlistBuddy -c "Delete :0:BundleIsRelocatable" "$WORK/vst3.plist" 2>/dev/null || true
/usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$WORK/vst3.plist"
pkgbuild --root "$WORK/root_vst3" --component-plist "$WORK/vst3.plist" \
         --identifier "com.donkey.organb2.vst3" --version "$VERSION" \
         --install-location "/Library/Audio/Plug-Ins/VST3" \
         "$WORK/vst3.pkg" >/dev/null

pkgbuild --analyze --root "$WORK/root_au" "$WORK/au.plist" >/dev/null
/usr/libexec/PlistBuddy -c "Delete :0:BundleIsRelocatable" "$WORK/au.plist" 2>/dev/null || true
/usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$WORK/au.plist"
pkgbuild --root "$WORK/root_au" --component-plist "$WORK/au.plist" \
         --identifier "com.donkey.organb2.au" --version "$VERSION" \
         --install-location "/Library/Audio/Plug-Ins/Components" \
         "$WORK/au.pkg" >/dev/null

APP_CHOICE=""
APP_PKGREF=""
if [ -d "$WORK/root_app/$NAME.app" ]; then
    pkgbuild --analyze --root "$WORK/root_app" "$WORK/app.plist" >/dev/null
    /usr/libexec/PlistBuddy -c "Delete :0:BundleIsRelocatable" "$WORK/app.plist" 2>/dev/null || true
    /usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$WORK/app.plist"
    pkgbuild --root "$WORK/root_app" --component-plist "$WORK/app.plist" \
             --identifier "com.donkey.organb2.app" --version "$VERSION" \
             --install-location "/Applications" \
             "$WORK/app.pkg" >/dev/null
    APP_CHOICE='<line choice="app"/>'
    APP_PKGREF="<choice id=\"app\" title=\"Aplicacion Standalone\"><pkg-ref id=\"com.donkey.organb2.app\"/></choice><pkg-ref id=\"com.donkey.organb2.app\" version=\"$VERSION\" onConclusion=\"none\">app.pkg</pkg-ref>"
fi

cp "$ROOT_DIR/LICENSE" "$WORK/resources/License.txt"
cat > "$WORK/resources/Welcome.txt" <<EOF
$NAME $VERSION
by Manuel Camargo — Don-Key Plugins

Emulador open source del organo electromecanico Hammond B-2 con 91 ruedas fonicas CC0, Key Click, Vibrato Scanner V1-C3, Preamp AO-28 y Leslie 122 estereo.

Se instalaran:
- VST3: /Library/Audio/Plug-Ins/VST3/$NAME.vst3
- Audio Unit: /Library/Audio/Plug-Ins/Components/$NAME.component
- App Standalone: /Applications/$NAME.app

Software libre bajo licencia GPLv3 (muestras CC0-1.0):
https://github.com/manueljcamargop/vesper-b2-vst3
EOF

cat > "$WORK/Distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$NAME $VERSION</title>
    <welcome file="Welcome.txt"/>
    <license file="License.txt"/>
    <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
    <volume-check>
        <allowed-os-versions><os-version min="11.0"/></allowed-os-versions>
    </volume-check>
    <choices-outline>
        <line choice="vst3"/>
        <line choice="au"/>
        $APP_CHOICE
    </choices-outline>
    <choice id="vst3" title="Plugin VST3"><pkg-ref id="com.donkey.organb2.vst3"/></choice>
    <choice id="au" title="Plugin Audio Unit (Logic / GarageBand)"><pkg-ref id="com.donkey.organb2.au"/></choice>
    <pkg-ref id="com.donkey.organb2.vst3" version="$VERSION" onConclusion="none">vst3.pkg</pkg-ref>
    <pkg-ref id="com.donkey.organb2.au" version="$VERSION" onConclusion="none">au.pkg</pkg-ref>
    $APP_PKGREF
</installer-gui-script>
EOF

rm -f "$OUT"
if [ -n "${DEVID_INSTALLER:-}" ]; then
    productbuild --distribution "$WORK/Distribution.xml" --resources "$WORK/resources" \
                 --package-path "$WORK" --sign "$DEVID_INSTALLER" --timestamp "$OUT"
else
    productbuild --distribution "$WORK/Distribution.xml" --resources "$WORK/resources" \
                 --package-path "$WORK" "$OUT"
fi

echo "Listo: $OUT"
