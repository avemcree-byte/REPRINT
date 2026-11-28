#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
OUTPUT="$HOME/Desktop/REPRINT-Mac-Validation.txt"
exec > >(tee "$OUTPUT") 2>&1
echo 'REPRINT 0.2.0 - installed Mac validation'
sw_vers
uname -m
for BUNDLE in '/Library/Audio/Plug-Ins/VST3/REPRINT.vst3' '/Library/Audio/Plug-Ins/Components/REPRINT.component' '/Applications/REPRINT.app'; do
    [ -d "$BUNDLE" ] || { echo "Not installed: $BUNDLE"; exit 1; }
    EXECUTABLE=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$BUNDLE/Contents/Info.plist")
    lipo -archs "$BUNDLE/Contents/MacOS/$EXECUTABLE"
    lipo "$BUNDLE/Contents/MacOS/$EXECUTABLE" -verify_arch arm64 x86_64
    codesign --verify --deep --strict --verbose=2 "$BUNDLE"
done
echo 'Running the native Audio Unit validator...'
auval -v aufx GnLs MgMm
echo "PASS. Save this report: $OUTPUT"
read -r -p 'Press Return to close.'
