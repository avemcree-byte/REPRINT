#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Source-build setup launched from the icon-bearing REPRINT Setup.app.
set -euo pipefail
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
SOURCE_ZIP="$1"
WORK_ROOT="$HOME/Library/Application Support/REPRINT/Setup-0.2.0"
mkdir -p "$WORK_ROOT"
LOG="$WORK_ROOT/setup.log"
exec > >(tee -a "$LOG") 2>&1
echo 'REPRINT setup builds the macOS VST3, AU and standalone on this Mac.'
if ! command -v cmake >/dev/null; then
    echo 'CMake is required. Install it from https://cmake.org/download/ and rerun setup.'
    open 'https://cmake.org/download/'
    exit 1
fi
if ! xcrun --find clang >/dev/null 2>&1; then
    echo 'Install Xcode Command Line Tools, then rerun setup.'
    xcode-select --install || true
    exit 1
fi
ditto -x -k "$SOURCE_ZIP" "$WORK_ROOT"
mkdir -p "$WORK_ROOT/packages"
cp "$SOURCE_ZIP" "$WORK_ROOT/packages/REPRINT-0.2.0-corresponding-source.zip"
/bin/bash "$WORK_ROOT/REPRINT/installer/macos/build-macos.sh" "$WORK_ROOT/native-build" "$WORK_ROOT/packages"
open "$WORK_ROOT/packages/REPRINT-0.2.0-Setup.pkg"
echo "Native Installer opened. Build log: $LOG"
