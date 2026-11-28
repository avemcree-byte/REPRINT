#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
RESOURCES="$(cd "$(dirname "$0")/../Resources" && pwd)"
/usr/bin/osascript -e 'display dialog "REPRINT Setup builds the macOS plugin on this Mac, then opens the native installer. It requires CMake and Xcode Command Line Tools. Allow several minutes for the build." with title "REPRINT Setup" buttons {"Cancel", "Build REPRINT"} default button "Build REPRINT"' >/dev/null
printf -v COMMAND '/bin/bash %q %q' "$RESOURCES/bootstrap.sh" "$RESOURCES/REPRINT-source.zip"
/usr/bin/osascript - "$COMMAND" <<'APPLESCRIPT'
on run argv
    tell application "Terminal"
        activate
        do script item 1 of argv
    end tell
end run
APPLESCRIPT
