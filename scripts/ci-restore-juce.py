#!/usr/bin/env python3
"""Restore only the pinned JUCE dependency from the full source distribution."""
from pathlib import Path
import zipfile

root = Path(__file__).resolve().parents[1]
archive = root / "source-distribution/REPRINT-0.2.0-corresponding-source.zip"
prefix = "REPRINT/vendor/JUCE/"
count = 0
with zipfile.ZipFile(archive) as source:
    for entry in source.infolist():
        if not entry.filename.startswith(prefix) or entry.is_dir():
            continue
        relative = Path(entry.filename[len(prefix):])
        if relative.is_absolute() or ".." in relative.parts:
            raise ValueError("Unsafe dependency archive path")
        target = root / "vendor/JUCE" / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(source.read(entry))
        if entry.external_attr >> 16 & 0o111:
            target.chmod(0o755)
        count += 1
assert (root / "vendor/JUCE/CMakeLists.txt").is_file()
print(f"Restored {count} pinned JUCE source files.")
