#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build Windows EXE and macOS source-build Setup.app from this project.
Usage: python installer/build-installers.py /path/to/JUCE /path/to/plugin-build /output
Requires Windows .NET Framework C# compiler. No global installation is performed.
"""
from pathlib import Path
import sys,zipfile,hashlib,subprocess,shutil,xml.etree.ElementTree as ET,os,plistlib
root=Path(__file__).resolve().parents[1]
juce=Path(sys.argv[1]).resolve();build=Path(sys.argv[2]).resolve();out=Path(sys.argv[3]).resolve()
version='0.2.0';out.mkdir(parents=True,exist_ok=True)
scratch=build/'installer-build';scratch.mkdir(parents=True,exist_ok=True)
source=out/f'REPRINT-{version}-corresponding-source.zip'
def source_entry(z,f,name):
 info=zipfile.ZipInfo(str(name).replace('\\','/'));info.create_system=3
 info.external_attr=(0o100755 if f.suffix in {'.sh','.command','.py'} else 0o100644)<<16
 info.compress_type=zipfile.ZIP_DEFLATED;z.writestr(info,f.read_bytes())
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for f in sorted(root.rglob('*')):
  rel=f.relative_to(root)
  if not f.is_file() or f.suffix=='.zip' or any(x in {'.git','binaries','vendor','audio','__pycache__','dist-macos'} or x.startswith('build-') for x in rel.parts[:-1]):continue
  source_entry(z,f,Path('REPRINT')/rel)
 for f in sorted(juce.rglob('*')):
  rel=f.relative_to(juce)
  if f.is_file() and '.git' not in rel.parts:source_entry(z,f,Path('REPRINT/vendor/JUCE')/rel)
art=build/'GenLoss_artefacts/Release'
payload=scratch/'payload.zip';manifest=ET.Element('reprint-payload',version=version)
def add(z,path,name):
 data=path.read_bytes();z.writestr(name,data);ET.SubElement(manifest,'file',name=name,sha256=hashlib.sha256(data).hexdigest())
with zipfile.ZipFile(payload,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for f in sorted((art/'VST3/REPRINT.vst3').rglob('*')):
  if f.is_file():add(z,f,'plugin/REPRINT.vst3/'+f.relative_to(art/'VST3/REPRINT.vst3').as_posix())
 add(z,art/'Standalone/REPRINT.exe','app/REPRINT.exe')
 for name in ['LICENSE','NOTICE','README.md']:add(z,root/name,'docs/'+name)
 for f in sorted((root/'docs').glob('*.md')):add(z,f,'docs/'+f.name)
 for f in sorted((root/'docs').glob('*.pdf')):add(z,f,'docs/'+f.name)
 for f in sorted((root/'licenses').rglob('*')):
  if f.is_file():add(z,f,'docs/licenses/'+f.relative_to(root/'licenses').as_posix())
 add(z,source,'docs/'+source.name)
manifest_file=scratch/'payload-manifest.xml';ET.ElementTree(manifest).write(manifest_file,encoding='utf-8',xml_declaration=True)
setup=out/f'REPRINT-{version}-Setup.exe'
csc=Path(os.environ.get('WINDIR','C:/Windows'))/'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
subprocess.run([str(csc),'/nologo','/target:winexe','/platform:x64','/optimize+',f'/out:{setup}',
 f'/win32icon:{root}/installer/assets/reprint.ico',f'/win32manifest:{root}/installer/windows/setup.manifest',
 '/reference:System.Windows.Forms.dll','/reference:System.Drawing.dll','/reference:System.IO.Compression.dll',
 '/reference:System.IO.Compression.FileSystem.dll','/reference:System.Xml.Linq.dll','/reference:Microsoft.CSharp.dll',
 f'/resource:{payload},payload.zip',f'/resource:{manifest_file},payload-manifest.xml',
 f'/resource:{root}/installer/assets/installer-panel.png,panel.png',str(root/'installer/windows/Setup.cs')],check=True)
mac=out/f'REPRINT-{version}-macOS-Source-Build-Setup.zip'
def mac_entry(z,name,data,executable=False):
 info=zipfile.ZipInfo('REPRINT Setup.app/'+name);info.create_system=3;info.external_attr=(0o100755 if executable else 0o100644)<<16;info.compress_type=zipfile.ZIP_DEFLATED;z.writestr(info,data)
with zipfile.ZipFile(mac,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 mac_entry(z,'Contents/Info.plist',(root/'installer/macos/Info.plist').read_bytes())
 mac_entry(z,'Contents/PkgInfo',b'APPL????')
 mac_entry(z,'Contents/MacOS/REPRINT-Setup',(root/'installer/macos/launcher.sh').read_bytes(),True)
 mac_entry(z,'Contents/Resources/bootstrap.sh',(root/'installer/macos/bootstrap.sh').read_bytes(),True)
 mac_entry(z,'Contents/Resources/reprint.icns',(root/'installer/assets/reprint.icns').read_bytes())
 mac_entry(z,'Contents/Resources/REPRINT-source.zip',source.read_bytes())
 z.write(root/'installer/README.md','READ-ME-FIRST.md')
checks=out/'REPRINT-SHA256SUMS.txt'
checks.write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name+'\n' for p in [setup,mac,source]))
for p in [setup,mac,source]:print(p.name,round(p.stat().st_size/1048576,1),'MB')
