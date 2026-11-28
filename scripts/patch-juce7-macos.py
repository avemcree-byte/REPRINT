#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""REPRINT's documented compatibility patch for pinned JUCE 7 and macOS 15 SDKs.

The obsolete CG window capture is replaced with AppKit rendering of the owned
window's content view. It captures content, not window-server/title-bar pixels.
Original JUCE licensing/copyright headers remain in the patched file.
"""
from pathlib import Path
import sys

path = Path(sys.argv[1]) / "modules/juce_gui_basics/native/juce_Windowing_mac.mm"
source = path.read_text()
marker = "// REPRINT JUCE 7 macOS 15 SDK compatibility: owned-view snapshot."
if marker in source:
    sys.exit(0)
begin = source.index("static Image createNSWindowSnapshot (NSWindow* nsWindow)")
end = source.index("Image createSnapshotOfNativeWindow (void* nativeWindowHandle)", begin)
if "CGWindowListCreateImage" not in source[begin:end]:
    raise RuntimeError("Pinned JUCE snapshot implementation changed; review patch")
replacement = '''static Image createNSWindowSnapshot (NSWindow* nsWindow)
{
    // REPRINT JUCE 7 macOS 15 SDK compatibility: owned-view snapshot.
    JUCE_AUTORELEASEPOOL
    {
        NSView* view = [nsWindow contentView];
        if (view == nil)
            return {};

        const NSRect bounds = [view bounds];
        NSBitmapImageRep* bitmapRep = [view bitmapImageRepForCachingDisplayInRect: bounds];
        if (bitmapRep == nil || [bitmapRep pixelsWide] <= 0 || [bitmapRep pixelsHigh] <= 0)
            return {};

        [view cacheDisplayInRect: bounds toBitmapImageRep: bitmapRep];
        Image result (Image::ARGB, (int) [bitmapRep pixelsWide], (int) [bitmapRep pixelsHigh], true);
        selectImageForDrawing (result);
        [bitmapRep drawInRect: NSMakeRect (0, 0, result.getWidth(), result.getHeight())];
        releaseImageAfterDrawing();
        return result;
    }
}

'''
path.write_text(source[:begin] + replacement + source[end:])
print("Applied REPRINT's JUCE 7 AppKit snapshot compatibility patch")
