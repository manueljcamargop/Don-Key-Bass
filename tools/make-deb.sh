#!/bin/sh
# Empaqueta Don-Key Bass para Debian/Ubuntu/Linux Mint.
# Instala el plugin en /usr/lib/vst3/Don-Key Bass.vst3 y los patrones MIDI en /usr/share/doc/don-key-bass/MIDI/.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT/build}"
VERSION="$(sed -n 's/^project(DonKeyBass VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
VST3="$BUILD_DIR/DonKeyBass_artefacts/Release/VST3/Don-Key Bass.vst3"
SO="$VST3/Contents/x86_64-linux/Don-Key Bass.so"
OUT="$ROOT/dist"
P="$OUT/deb-work"

[ -n "$VERSION" ] || { echo "No se pudo leer la versión de CMakeLists.txt"; exit 1; }
[ -f "$SO" ] || { echo "Falta $SO (compila primero)"; exit 1; }

rm -rf "$P"
mkdir -p "$P/usr/lib/vst3" "$P/usr/share/doc/don-key-bass/MIDI" "$P/DEBIAN"
cp -R "$VST3" "$P/usr/lib/vst3/"
strip --strip-unneeded "$P/usr/lib/vst3/Don-Key Bass.vst3/Contents/x86_64-linux/Don-Key Bass.so" || true
cp "$ROOT/LICENSE" "$P/usr/share/doc/don-key-bass/copyright"
cp "$ROOT/README.md" "$P/usr/share/doc/don-key-bass/README.md"
if [ -d "$ROOT/Resources/MIDI" ]; then
    cp "$ROOT/Resources/MIDI/"*.mid "$P/usr/share/doc/don-key-bass/MIDI/"
fi

SIZE="$(du -sk "$P" | cut -f1)"
cat > "$P/DEBIAN/control" <<CTRL
Package: don-key-bass
Version: $VERSION
Section: sound
Priority: optional
Architecture: amd64
Depends: libc6, libstdc++6, libfreetype6, libfontconfig1, libasound2 | libasound2t64
Installed-Size: $SIZE
Maintainer: Manuel Camargo (Don-Key)
Homepage: https://github.com/manueljcamargop/Don-Key-Bass
Description: Don-Key Bass: instrumento VST3 de bajo eléctrico de 5 cuerdas tipo Fender
 Modelado físico puro de 5 cuerdas (B0-G2) con posición móvil de dedo/púa,
 2 pickups móviles (J/P/H), 12 presets por género y 12 patrones MIDI. by Manuel Camargo.
CTRL

chmod -R a+rX,go-w "$P"
find "$P" -type d -exec chmod 755 {} +
mkdir -p "$OUT"
DEB="$OUT/don-key-bass_${VERSION}_amd64.deb"
dpkg-deb --root-owner-group --build "$P" "$DEB" > /dev/null
rm -rf "$P"
echo "Paquete: $DEB ($(du -h "$DEB" | cut -f1))"
