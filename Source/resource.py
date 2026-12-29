"""Embed the application icon, version information and an asInvoker manifest."""
import struct as st, subprocess, pathlib, re
def pack(fmt,*args):return st.pack('<'+fmt,*args)
def pad(data):return data+b'\0'*(-len(data)%4)
def wide(key):return (key+'\0').encode('utf-16-le')
def record(name, value=b'', children=b'', text=True):
    content=pad(pack('HHH',0,len(value)//(2 if text else 1),int(text))+wide(name))+pad(value)+children
    return pack('H',len(content))+content[2:]
fields={'CompanyName':'Hakagi','Comments':'Discord: Hakav','ProductName':'Daybreak Companion','FileDescription':'Unofficial Nightreign co-op launcher','FileVersion':'2.4.0.0','ProductVersion':'2.4.0.0','OriginalFilename':'DaybreakCompanion.exe'}
strings=record('StringFileInfo',children=record('040904B0',children=b''.join(record(k,wide(v)) for k,v in fields.items())))
lang=record('VarFileInfo',children=record('Translation',pack('HH',1033,1200),text=False))
ver=record('VS_VERSION_INFO',pack('13I',0xfeef04bd,0x10000,0x20004,0,0x20004,0,0x3f,0,0x40004,1,0,0,0),strings+lang,False)
manifest=b'''<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
<assemblyIdentity version="2.4.0.0" processorArchitecture="amd64" name="DaybreakCompanion" type="win32"/>
<description>Daybreak Companion</description>
<trustInfo xmlns="urn:schemas-microsoft-com:asm.v3"><security><requestedPrivileges>
<requestedExecutionLevel level="asInvoker" uiAccess="false"/>
</requestedPrivileges></security></trustInfo>
<compatibility xmlns="urn:schemas-microsoft-com:compatibility.v1"><application>
<supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}"/>
</application></compatibility>
<application xmlns="urn:schemas-microsoft-com:asm.v3"><windowsSettings>
<dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">true</dpiAware>
<longPathAware xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">true</longPathAware>
</windowsSettings></application>
</assembly>'''
sizes=[16,32,48,64,128,256]
icons={}
entries=pack('HHH',0,1,len(sizes))
for idx,n in enumerate(sizes,1):
    # PNG icon images are supported by modern Windows.
    img=subprocess.check_output(['inkscape','badge.svg',f'--export-width={n}','--export-type=png','--export-filename=-'])
    # Remove the non-deterministic export date.
    start=8;blob=img[:8]
    while start<len(img):
        length=12+int.from_bytes(img[start:start+4],'big')
        if img[start+4:start+8] not in [b'tEXt',b'tIME',b'zTXt',b'iTXt']:blob+=img[start:start+length]
        start+=length
    icons[idx]={1033:blob};entries+=pack('BBBBHHIH',n%256,n%256,0,0,1,32,len(blob),idx)
tree={3:icons,14:{1:{1033:entries}},16:{1:{1033:ver}},24:{1:{1033:manifest}}}
header=subprocess.check_output(['objdump','-h','DaybreakCompanion.exe'],text=True)
sec=re.findall(r'^\s*\d+\s+(\.\w+)\s+([0-9a-f]+)\s+([0-9a-f]+)',header,re.M)
rva=(max(int(a,16)+int(n,16) for name,n,a in sec if name != '.reloc')-0x140000000+4095)&~4095
out=bytearray()
def emit(node):
    pos=len(out)
    if isinstance(node,bytes):
        out.extend(pack('IIII',rva+pos+16,len(node),0,0)+pad(node))
        return pos
    out.extend(pack('IIHHHH',0,0,0,0,0,len(node))+bytes(8*len(node)))
    for i,(k,v) in enumerate(sorted(node.items())):
        dst=emit(v)
        st.pack_into('<II',out,pos+16+8*i,k,dst)
    return pos|0x80000000
emit(tree)
pathlib.Path('resource.bin').write_bytes(out)
pathlib.Path('resource.s').write_text('.section .rsrc,"a"\n.incbin "resource.bin"\n')
print('Resource base',hex(rva))
