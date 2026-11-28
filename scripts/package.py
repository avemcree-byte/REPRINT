#!/usr/bin/env python3
"""GPL distribution: source archive includes pinned framework sources/notices.
Usage: python scripts/package.py /path/to/JUCE /path/to/build /destination
"""
from pathlib import Path
import sys, zipfile, shutil, hashlib
root=Path(__file__).resolve().parents[1]
juce=Path(sys.argv[1]).resolve(); build=Path(sys.argv[2]).resolve(); destination=Path(sys.argv[3]).resolve()
destination.mkdir(parents=True,exist_ok=True)
source=destination/'REPRINT-0.2.0-corresponding-source.zip'
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for f in sorted(root.rglob('*')):
        rel=f.relative_to(root)
        if not f.is_file() or any(x in {'.git','binaries','vendor','audio','__pycache__'} or x.startswith('build') for x in rel.parts[:-1]) or f.suffix=='.zip':continue
        z.write(f,Path('REPRINT')/rel)
    for f in sorted(juce.rglob('*')):
        rel=f.relative_to(juce)
        if f.is_file() and '.git' not in rel.parts:z.write(f,Path('REPRINT/vendor/JUCE')/rel)
binary=root/'binaries/Windows';binary.mkdir(parents=True,exist_ok=True)
shutil.copytree(build/'GenLoss_artefacts/Release/VST3/REPRINT.vst3',binary/'REPRINT.vst3',dirs_exist_ok=True)
shutil.copy2(build/'GenLoss_artefacts/Release/Standalone/REPRINT.exe',binary/'REPRINT.exe')
package=destination/'REPRINT-0.2.0-Windows-complete.zip'
with zipfile.ZipFile(package,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for f in sorted(binary.rglob('*')):
        if f.is_file():z.write(f,Path('REPRINT')/f.relative_to(root))
    for name in ['LICENSE','NOTICE','README.md']:
        z.write(root/name,'REPRINT/'+name)
    z.write(source,'REPRINT/'+source.name)
    for area in ['licenses','docs','design','audio']:
        for f in sorted((root/area).rglob('*')):
            if f.is_file():z.write(f,Path('REPRINT')/f.relative_to(root))
checksum=destination/'SHA256SUMS.txt'
checksum.write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name+'\n' for p in [source,package]),encoding='utf8')
print('\n'.join(f'{p.name}: {p.stat().st_size/1048576:.1f} MB' for p in [source,package]))
