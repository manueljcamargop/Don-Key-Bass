#!/bin/bash
# Crea el instalador de macOS de Don-Key Bass:  dist/Don-Key Bass <versión> (Mac).pkg
#
# Uso:   installer/mac/make-mac-pkg.sh [carpeta-de-build]      (por defecto: build)
#
# Instala "Don-Key Bass.vst3" en /Library/Audio/Plug-Ins/VST3 (todos los usuarios)
# y quita versiones anteriores para evitar duplicados en el DAW.

set -euo pipefail
export COPYFILE_DISABLE=1

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/build}"
NAME="Don-Key Bass"
PKG_ID="com.mj.donkeybass.vst3"
VERSION="$(sed -nE 's/^project\(DonKeyBass VERSION ([0-9.]+).*/\1/p' "$ROOT_DIR/CMakeLists.txt")"
VST3="$BUILD_DIR/DonKeyBass_artefacts/Release/VST3/$NAME.vst3"
OUT_DIR="$ROOT_DIR/dist"
OUT="$OUT_DIR/$NAME $VERSION (Mac).pkg"

[ -d "$VST3" ] || { echo "No existe $VST3 — compila primero."; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/root" "$WORK/scripts" "$WORK/resources" "$OUT_DIR"

# 1) Copia limpia del plugin
ditto --norsrc --noextattr --noacl "$VST3" "$WORK/root/$NAME.vst3"

# 2) Firma: Developer ID si existe; si no, ad-hoc
if [ -n "${DEVID_APP:-}" ]; then
    codesign --force --deep --options runtime --timestamp --sign "$DEVID_APP" "$WORK/root/$NAME.vst3"
else
    codesign --force --deep --sign - "$WORK/root/$NAME.vst3"
fi
xattr -cr "$WORK/root" 2>/dev/null || true
codesign --verify --deep --strict "$WORK/root/$NAME.vst3"

# 3) Preinstall: limpia copias anteriores
cat > "$WORK/scripts/preinstall" <<'EOF'
#!/bin/bash
SYS="/Library/Audio/Plug-Ins/VST3"
rm -rf "$SYS/Don-Key Bass.vst3"
USER_NAME="$(stat -f%Su /dev/console 2>/dev/null || true)"
if [ -n "$USER_NAME" ] && [ "$USER_NAME" != "root" ]; then
    USR="/Users/$USER_NAME/Library/Audio/Plug-Ins/VST3"
    rm -rf "$USR/Don-Key Bass.vst3"
fi
exit 0
EOF
chmod +x "$WORK/scripts/preinstall"

# 4) Paquete de componente no reubicable
pkgbuild --analyze --root "$WORK/root" "$WORK/component.plist" >/dev/null
/usr/libexec/PlistBuddy -c "Delete :0:BundleIsRelocatable" "$WORK/component.plist" 2>/dev/null || true
/usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$WORK/component.plist"
pkgbuild --root "$WORK/root" --component-plist "$WORK/component.plist" \
         --identifier "$PKG_ID" --version "$VERSION" \
         --install-location "/Library/Audio/Plug-Ins/VST3" \
         --scripts "$WORK/scripts" "$WORK/component.pkg" >/dev/null

# 5) Bienvenida y licencia
cp "$ROOT_DIR/LICENSE" "$WORK/resources/License.txt"
cat > "$WORK/resources/Welcome.txt" <<EOF
$NAME $VERSION
by Manuel Camargo (Don-Key)

Bajo eléctrico VST3 de 5 cuerdas tipo Fender (B0-G2) por modelado físico puro,
con dedo/púa móvil, 2 pickups móviles (J/P/H), 12 presets de género y 12 patrones MIDI.

Se instalará "$NAME.vst3" en /Library/Audio/Plug-Ins/VST3 (todos los usuarios).

Después de instalar, abre tu DAW y vuelve a escanear los plugins VST3.

Software libre bajo la licencia AGPLv3.
https://github.com/manueljcamargop/Don-Key-Bass
EOF

cat > "$WORK/Distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$NAME $VERSION</title>
    <welcome file="Welcome.txt"/>
    <license file="License.txt"/>
    <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
    <volume-check>
        <allowed-os-versions><os-version min="11.0"/></allowed-os-versions>
    </volume-check>
    <choices-outline><line choice="vst3"/></choices-outline>
    <choice id="vst3" visible="false"><pkg-ref id="$PKG_ID"/></choice>
    <pkg-ref id="$PKG_ID" version="$VERSION" onConclusion="none">component.pkg</pkg-ref>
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

if [ -n "${DEVID_INSTALLER:-}" ] && [ -n "${NOTARY_PROFILE:-}" ]; then
    xcrun notarytool submit "$OUT" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$OUT"
    spctl --assess --type install -vv "$OUT"
fi

echo "Listo: $OUT"
