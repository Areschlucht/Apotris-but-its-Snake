#!/usr/bin/env python3
"""Package already-built console executables, without copying personal saves."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import hashlib
ROOT=Path(__file__).resolve().parents[1]
def package(name,files):
 with ZipFile(ROOT/'build'/name,'w',ZIP_DEFLATED) as z:
  for src,dst in files: z.write(ROOT/src,dst)
common=[('docs/console-builds.md','README.md'),('packaging/THIRD_PARTY.md','THIRD_PARTY.md'),('packaging/buildtools-LICENSE.txt','buildtools-LICENSE.txt')]
package('Aposnake-Wii.zip',common+[
 ('build/wii/Aposnake.dol','apps/Aposnake/boot.dol'),('packaging/meta.xml','apps/Aposnake/meta.xml'),('assets/branding/hbc-icon.png','apps/Aposnake/icon.png')])
package('Aposnake-3DS.zip',common+[
 ('build/3ds/Aposnake.cia','Aposnake.cia'),('build/3ds/Aposnake.3dsx','3ds/Aposnake/Aposnake.3dsx'),('build/3ds/Aposnake.smdh','3ds/Aposnake/Aposnake.smdh')])
if (ROOT/'build/windows/Aposnake.exe').is_file():
 package('Aposnake-Windows-x64.zip',[
  ('build/windows/Aposnake.exe','Aposnake.exe'),('build/windows/SDL2.dll','SDL2.dll'),
  ('build/windows/SDL2-LICENSE.txt','SDL2-LICENSE.txt'),('README.md','README.md')])
with ZipFile(ROOT/'build/Aposnake-Source.zip','w',ZIP_DEFLATED) as z:
 for p in sorted(ROOT.rglob('*')):
  r=p.relative_to(ROOT)
  if p.is_file() and not any(x in ('.git','build','__pycache__') for x in r.parts) and p.suffix not in ('.cfg','.tmp'):
   z.write(p,'Aposnake/'+str(r))
files=[ROOT/'build'/x for x in ('Aposnake-Wii.zip','Aposnake-3DS.zip','Aposnake-Source.zip','Aposnake-Windows-x64.zip') if (ROOT/'build'/x).is_file()]
(ROOT/'build/SHA256SUMS-Aposnake.txt').write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name+'\n' for p in files))
for p in files:print(p.name,p.stat().st_size)
