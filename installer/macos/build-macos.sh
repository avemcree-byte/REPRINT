#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Build real universal macOS binaries, then a native Installer package.
set -euo pipefail
PROJECT_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD_DIR="${1:-$PROJECT_ROOT/build-macos}"
OUTPUT_DIR="${2:-$PROJECT_ROOT/dist-macos}"
VERSION=0.2.0
command -v xcrun >/dev/null || { echo 'Install Xcode Command Line Tools first.'; exit 1; }
command -v cmake >/dev/null || { echo 'Install CMake first (cmake.org), then run setup again.'; exit 1; }
xcrun --find clang >/dev/null
mkdir -p "$BUILD_DIR" "$OUTPUT_DIR"
CONFIGURE_ARGS=(-S "$PROJECT_ROOT" -B "$BUILD_DIR" -G 'Unix Makefiles' -DCMAKE_BUILD_TYPE=Release '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0)
if [ -d "$PROJECT_ROOT/vendor/JUCE" ]; then CONFIGURE_ARGS+=("-DJUCE_DIR=$PROJECT_ROOT/vendor/JUCE"); fi
cmake "${CONFIGURE_ARGS[@]}"
cmake --build "$BUILD_DIR" --config Release --parallel 3
ctest --test-dir "$BUILD_DIR" -C Release --output-on-failure
ARTIFACTS="$BUILD_DIR/GenLoss_artefacts/Release"
VST="$ARTIFACTS/VST3/REPRINT.vst3"
AU="$ARTIFACTS/AU/REPRINT.component"
APP="$ARTIFACTS/Standalone/REPRINT.app"
for BUNDLE in "$VST" "$AU" "$APP"; do
    [ -d "$BUNDLE" ] || { echo "Missing real native binary: $BUNDLE"; exit 1; }
    EXECUTABLE=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$BUNDLE/Contents/Info.plist")
    lipo "$BUNDLE/Contents/MacOS/$EXECUTABLE" -verify_arch arm64 x86_64
    if [ -n "${REPRINT_APP_SIGN_IDENTITY:-}" ]; then
        codesign --force --deep --options runtime --timestamp --sign "$REPRINT_APP_SIGN_IDENTITY" "$BUNDLE"
    else
        codesign --force --deep --sign - "$BUNDLE"
    fi
    codesign --verify --deep --strict --verbose=2 "$BUNDLE"
done
# Only remove generated staging within this build directory, never installed files.
STAGE="$(mktemp -d "$BUILD_DIR/reprint-stage.XXXXXX")"
mkdir -p "$STAGE/Library/Audio/Plug-Ins/VST3" "$STAGE/Library/Audio/Plug-Ins/Components" "$STAGE/Applications" "$STAGE/Library/Application Support/REPRINT"
ditto "$VST" "$STAGE/Library/Audio/Plug-Ins/VST3/REPRINT.vst3"
ditto "$AU" "$STAGE/Library/Audio/Plug-Ins/Components/REPRINT.component"
ditto "$APP" "$STAGE/Applications/REPRINT.app"
cp "$PROJECT_ROOT/LICENSE" "$PROJECT_ROOT/NOTICE" "$PROJECT_ROOT/README.md" "$PROJECT_ROOT/docs/USER-GUIDE-0.2.md" "$STAGE/Library/Application Support/REPRINT/"
# Include full corresponding source with the binary installer, including JUCE.
SOURCE_ARCHIVE="$OUTPUT_DIR/REPRINT-$VERSION-corresponding-source.zip"
if true; then
    [ -d "$PROJECT_ROOT/vendor/JUCE" ] || { echo 'Supply full corresponding source/vendor/JUCE before packaging a GPL binary release.'; exit 1; }
    python3 - "$PROJECT_ROOT" "$SOURCE_ARCHIVE" <<'PYTHON'
from pathlib import Path
import sys,zipfile
root=Path(sys.argv[1]);output=Path(sys.argv[2])
with zipfile.ZipFile(output,'w',zipfile.ZIP_DEFLATED) as z:
    for f in root.rglob('*'):
        rel=f.relative_to(root)
        if not f.is_file() or f==output or any(p in {'.git','binaries','source-distribution'} or p.startswith('build') or p.startswith('dist') for p in rel.parts[:-1]):continue
        z.write(f,Path('REPRINT')/rel)
PYTHON
fi
cp "$SOURCE_ARCHIVE" "$STAGE/Library/Application Support/REPRINT/"
# Do not relocate a bundle into a similarly named developer build folder.
pkgbuild --analyze --root "$STAGE" "$BUILD_DIR/reprint-components.plist"
python3 - "$BUILD_DIR/reprint-components.plist" <<'PYTHON'
import plistlib,sys
from pathlib import Path
p=Path(sys.argv[1]);items=plistlib.loads(p.read_bytes())
for item in items:
    item['BundleIsRelocatable']=False
    item['BundleHasStrictIdentifier']=True
p.write_bytes(plistlib.dumps(items))
PYTHON
pkgbuild --root "$STAGE" --component-plist "$BUILD_DIR/reprint-components.plist" --identifier audio.magneticmemory.reprint.installer --version "$VERSION" --install-location / "$BUILD_DIR/REPRINT-components.pkg"
RESOURCES="$BUILD_DIR/reprint-installer-resources"
mkdir -p "$RESOURCES"
cp "$PROJECT_ROOT/installer/assets/installer-panel.png" "$RESOURCES/panel.png"
cp "$PROJECT_ROOT/LICENSE" "$RESOURCES/LICENSE.txt"
printf '%s\n' '<html><body><h2>REPRINT</h2><p>Generation tape effect. Installs VST3, Audio Unit and standalone formats, plus GPLv3 notices and full corresponding source.</p><p>Close your DAW, then rescan plugins after installation.</p></body></html>' > "$RESOURCES/Welcome.html"
cat > "$BUILD_DIR/reprint-distribution.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
  <title>REPRINT</title>
  <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
  <background file="panel.png" alignment="center" scaling="proportional"/>
  <welcome file="Welcome.html" mime-type="text/html"/>
  <license file="LICENSE.txt" mime-type="text/plain"/>
  <choices-outline><line choice="reprint"/></choices-outline>
  <choice id="reprint" title="REPRINT"><pkg-ref id="audio.magneticmemory.reprint.installer"/></choice>
  <pkg-ref id="audio.magneticmemory.reprint.installer" version="0.2.0">REPRINT-components.pkg</pkg-ref>
</installer-gui-script>
XML
# macOS ships Bash 3.2: an empty array with nounset can be reported unbound.
# Keep the command array nonempty whether or not signing was requested.
PACKAGE_COMMAND=(productbuild --distribution "$BUILD_DIR/reprint-distribution.xml" --resources "$RESOURCES" --package-path "$BUILD_DIR")
if [ -n "${REPRINT_INSTALLER_SIGN_IDENTITY:-}" ]; then PACKAGE_COMMAND+=(--sign "$REPRINT_INSTALLER_SIGN_IDENTITY"); fi
PACKAGE_COMMAND+=("$OUTPUT_DIR/REPRINT-$VERSION-Setup.pkg")
"${PACKAGE_COMMAND[@]}"
pkgutil --check-signature "$OUTPUT_DIR/REPRINT-$VERSION-Setup.pkg" || true
echo "Built native installer: $OUTPUT_DIR/REPRINT-$VERSION-Setup.pkg"
echo 'Validate the installed AU with: auval -v aufx GnLs MgMm'
echo 'Public distribution still requires Developer ID signing/notarization.'
