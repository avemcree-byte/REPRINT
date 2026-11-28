#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
cd "$(dirname "$0")"
ROOT="$PWD"
WORK="$HOME/Library/Application Support/REPRINT/Build-0.2.0"
mkdir -p "$WORK"
exec > >(tee "$WORK/build.log") 2>&1
echo 'REPRINT 0.2.0 native Mac build'
echo "Log: $WORK/build.log"
sw_vers
uname -m
if ! command -v cmake >/dev/null; then
    echo 'CMake 3.22+ must be installed and available on the command line. Install it from cmake.org, then rerun this file.'
    exit 1
fi
if ! xcrun --find clang >/dev/null 2>&1; then
    echo 'Install Xcode Command Line Tools, then rerun this file.'
    xcode-select --install || true
    exit 1
fi
/bin/bash "$ROOT/installer/macos/build-macos.sh" "$WORK/native" "$WORK/packages"
cp "$ROOT/installer/macos/validate-installed.command" "$WORK/Validate-REPRINT.command"
chmod +x "$WORK/Validate-REPRINT.command"
open "$WORK/packages/REPRINT-0.2.0-Setup.pkg"
echo 'After installation, run Validate-REPRINT.command beside this build log.'
read -r -p 'Press Return to close.'
