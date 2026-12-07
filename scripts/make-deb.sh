#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="$(sed -nE 's/^project\(VesperB2 VERSION ([0-9.]+).*/\1/p' "$ROOT/CMakeLists.txt")"
NAME="Don-Key Organ B-2"
ARTEFACTS="$ROOT/build/VesperB2_artefacts/Release"
VST3="$ARTEFACTS/VST3/$NAME.vst3"
SO="$VST3/Contents/x86_64-linux/$NAME.so"
STANDALONE="$ARTEFACTS/Standalone/$NAME"
OUT="$ROOT/dist"
P="$OUT/deb-work"

[ -n "$VERSION" ] || { echo "No se pudo leer la version de CMakeLists.txt"; exit 1; }
[ -f "$SO" ] || { echo "Falta $SO (compila primero)"; exit 1; }

rm -rf "$P"
mkdir -p "$P/usr/lib/vst3" "$P/usr/bin" "$P/usr/share/doc/don-key-organ-b2" "$P/usr/share/applications" "$P/usr/share/pixmaps" "$P/DEBIAN"
cp -R "$VST3" "$P/usr/lib/vst3/"
strip --strip-unneeded "$P/usr/lib/vst3/$NAME.vst3/Contents/x86_64-linux/$NAME.so" || true

if [ -f "$STANDALONE" ]; then
    cp "$STANDALONE" "$P/usr/bin/don-key-organ-b2"
    strip --strip-unneeded "$P/usr/bin/don-key-organ-b2" || true
    chmod 755 "$P/usr/bin/don-key-organ-b2"

    cp "$ROOT/assets/branding/don-key-icon-256.png" "$P/usr/share/pixmaps/don-key-organ-b2.png"
    cat > "$P/usr/share/applications/don-key-organ-b2.desktop" <<DESKTOP
[Desktop Entry]
Name=Don-Key Organ B-2
Comment=Emulador open source del organo Hammond B-2 (Don-Key Plugins)
Exec=/usr/bin/don-key-organ-b2
Icon=don-key-organ-b2
Terminal=false
Type=Application
Categories=AudioVideo;Audio;Music;Synthesizer;
DESKTOP
fi

cp "$ROOT/LICENSE" "$P/usr/share/doc/don-key-organ-b2/copyright"
cp "$ROOT/CREDITS.md" "$P/usr/share/doc/don-key-organ-b2/CREDITS.md"
cp "$ROOT/assets/branding/CREDITS.txt" "$P/usr/share/doc/don-key-organ-b2/CREDITS.txt"
cp "$ROOT/assets/samples/LICENSE-SAMPLES.txt" "$P/usr/share/doc/don-key-organ-b2/LICENSE-SAMPLES.txt"

SIZE="$(du -sk "$P" | cut -f1)"
cat > "$P/DEBIAN/control" <<CTRL
Package: don-key-organ-b2
Version: $VERSION
Section: sound
Priority: optional
Architecture: amd64
Depends: libc6, libstdc++6, libfreetype6, libfontconfig1, libasound2 | libasound2t64
Installed-Size: $SIZE
Maintainer: Manuel Camargo (Don-Key Plugins)
Homepage: https://github.com/manueljcamargop/vesper-b2-vst3
Description: Don-Key Organ B-2: instrumento VST3 emulador del Hammond B-2
 Organo electromecanico Hammond B-2 open source (GPLv3) con banco de 91
 muestras CC0 de ruedas fonicas, Key Click, Scanner Vibrato V1-C3, preamp
 a valvulas AO-28, Leslie 122 estereo y 16 presets. by Manuel Camargo.
CTRL

chmod -R a+rX,go-w "$P"
find "$P" -type d -exec chmod 755 {} +
mkdir -p "$OUT"
DEB="$OUT/don-key-organ-b2_${VERSION}_amd64.deb"
dpkg-deb --root-owner-group --build "$P" "$DEB" >/dev/null
rm -rf "$P"

# Also generate portable tar.gz archive containing VST3 + Standalone
TAR_STAGE="$OUT/tar-work"
rm -rf "$TAR_STAGE"
mkdir -p "$TAR_STAGE"
cp -R "$VST3" "$TAR_STAGE/"
if [ -f "$STANDALONE" ]; then
    cp "$STANDALONE" "$TAR_STAGE/"
fi
cp "$ROOT/LICENSE" "$ROOT/CREDITS.md" "$ROOT/README.md" "$TAR_STAGE/"
TAR="$OUT/DonKeyOrganB2-Linux-x64.tar.gz"
tar -czf "$TAR" -C "$TAR_STAGE" .
rm -rf "$TAR_STAGE"

echo "Paquete .deb: $DEB ($(du -h "$DEB" | cut -f1))"
echo "Paquete .tar.gz: $TAR ($(du -h "$TAR" | cut -f1))"
