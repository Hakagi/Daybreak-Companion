from pathlib import Path
import zipfile, subprocess, re, struct, hashlib, xml.etree.ElementTree as ET
exe=Path('DaybreakCompanion.exe')
data=exe.read_bytes()
assert 'https://github.com/Hakagi/Daybreak-Companion/issues/new?template=windows.yml'.encode('utf-16le') in data
assert data[:2]==b'MZ'
off=struct.unpack_from('<I',data,0x3c)[0]
assert data[off:off+6]==b'PE\0\0\x64\x86'
assert struct.unpack_from('<H',data,off+24+68)[0]==2
dump=subprocess.check_output(['objdump','-p',exe],text=True)
assert set(re.findall(r'DLL Name: (\S+)',dump))=={x+'.dll' for x in ['ADVAPI32','COMDLG32','USER32','KERNEL32','GDI32','SHELL32','version']}
assert dump.count('Leaf: Addr:')==9
assert data.count(b'\x89PNG\r\n\x1a\n')==6
ET.fromstring(data[data.index(b'<?xml'):data.index(b'</assembly>')+len(b'</assembly>')])
assert b'/workspace' not in data
assert b'asInvoker' in data
assert '2.4.0.0'.encode('utf-16le') in data
assert Path('integrations.ps1').read_text().encode('utf-16le') in data
assert b'OnlineFix64.dll\0' not in data
for literal in ['E:\\Games','C:\\Users\\','E:\\Daybreak','E:\\me3-windows-amd64']:
 assert literal.encode('utf-16le') not in data
rel=subprocess.check_output(['objdump','-r','win.o'],text=True)
assert set(re.findall(r'R_X86_64_\w+',rel))=={'R_X86_64_PC32','R_X86_64_PLT32'}
assert not re.search('DLL Name: .*msvcr',dump,re.I)
imports=[x.split('.')[1] for x in Path("imports.def").read_text().splitlines()[1:]]
for imp in imports: assert imp.encode()+b'\0' in data
print('x64 GUI header, version resources, icon sizes, manifest and',len(imports),'imports checked')
out=Path('../DaybreakCompanion-v2.4.0-win64.zip')
with zipfile.ZipFile(out,'x',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 def entry(name,data):
  # Do not inherit timestamps or mode bits from local checkouts.
  info=zipfile.ZipInfo(name,(2026,1,1,0,0,0))
  info.create_system=3
  info.external_attr=(0o100755 if name.endswith('.exe') else 0o100644)<<16
  z.writestr(info,data,compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
 entry(exe.name,data)
 entry('LICENSE.txt',Path('LICENSE.txt').read_bytes())
 entry('Kurzanleitung.txt',Path('Kurzanleitung.txt').read_text(encoding='utf-8-sig').replace('\n','\r\n').encode('utf-8-sig'))
 entry('SHA256.txt',hashlib.sha256(data).hexdigest()+'  '+exe.name+'\r\n')
 entry('Readme.txt',Path('Readme.txt').read_text(encoding='utf-8-sig').replace('\n','\r\n').encode('utf-8-sig'))
 for n in ('main.c','win.h','util.h','profile.h','discovery.h','ops.h','ui.h','test.c','test.sh','compile.sh','badge.svg','resource.py','Build.txt','release.py','state.h','saves.h','live.h','actions.h','extras.h','maintenance.ps1','Test-Maintenance.ps1','interaction.h','integrations.ps1','Test-Zip.ps1','embed.py','packages.h'):
  entry('Source/'+n,Path(n).read_bytes())
with zipfile.ZipFile(out) as z:
 assert z.read(exe.name)==data and z.testzip() is None
 print(z.namelist(),out.stat().st_size,hashlib.sha256(data).hexdigest())
Path('../SHA256SUMS.txt').write_text(hashlib.sha256(out.read_bytes()).hexdigest()+'  '+out.name+'\n'+hashlib.sha256(data).hexdigest()+'  '+exe.name+'\n')
