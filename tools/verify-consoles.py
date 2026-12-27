#!/usr/bin/env python3
"""Check console artifact boundaries, load addresses, title identity and hashes."""
from pathlib import Path
import hashlib
import struct
root=Path(__file__).resolve().parents[1]
dol=(root/'build/wii/Aposnake.dol').read_bytes()
u32=lambda at:struct.unpack_from('>I',dol,at)[0]
sections=[]
for i in range(18):
 offset=u32(i*4);address=u32(0x48+i*4);size=u32(0x90+i*4)
 if not size:continue
 assert offset>=0x100 and offset+size<=len(dol)
 assert 0x80000000<=address<address+size<=0x81800000
 sections.append((i,offset,address,size))
entry=u32(0xe0)
assert any(i<7 and address<=entry<address+size for i,offset,address,size in sections)
for i,a in enumerate(sections):
 for b in sections[:i]:assert a[2]+a[3]<=b[2] or b[2]+b[3]<=a[2]
print(f'Wii DOL: {len(sections)} sections, valid entry {entry:#x}, all file/load ranges valid')
cia=(root/'build/3ds/Aposnake.cia').read_bytes()
header,kind,version,cert_size,tik_size,tmd_size,meta_size,content_size=struct.unpack_from('<IHHIIIIQ',cia)
align=lambda n:(n+63)&~63
cert=align(header);ticket=align(cert+cert_size);tmd=align(ticket+tik_size);content=align(tmd+tmd_size)
assert content+content_size<=len(cia) and header==0x2020 and kind==version==0
# Generated TMD uses RSA2048 SHA256, whose signature header takes 0x140 bytes.
assert struct.unpack_from('>I',cia,tmd)[0]==0x10004
body=tmd+0x140
assert struct.unpack_from('>Q',cia,body+0x4c)[0]==0x000400000F205700
save_size=struct.unpack_from('<I',cia,body+0x5a)[0]
assert save_size==128*1024
assert struct.unpack_from('>H',cia,body+0x9e)[0]==1
record=body+0x9c4
size=struct.unpack_from('>Q',cia,record+8)[0]
assert size==content_size
assert hashlib.sha256(cia[content:content+size]).digest()==cia[record+16:record+48]
ncch=cia[content:content+size]
assert ncch[0x100:0x104]==b'NCCH'
assert struct.unpack_from('<Q',ncch,0x118)[0]==0x000400000F205700
assert hashlib.sha256(ncch[0x200:0x600]).digest()==ncch[0x160:0x180]
assert struct.unpack_from('<Q',ncch,0x3c0)[0]==save_size
logo_offset,logo_units=struct.unpack_from('<II',ncch,0x198)
logo_start,logo_size=logo_offset*512,logo_units*512
assert logo_start>=0xa00 and logo_size==0x2000 and logo_start+logo_size<=len(ncch)
assert hashlib.sha256(ncch[logo_start:logo_start+logo_size]).digest()==ncch[0x130:0x150]
start,length=struct.unpack_from('<II',ncch,0x1a0);start*=512;length*=512
exefs=ncch[start:start+length]
assert hashlib.sha256(exefs[:512]).digest()==ncch[0x1c0:0x1e0]
files={}
for i in range(10):
 name=exefs[i*16:i*16+8].rstrip(b'\0').decode();offset,size=struct.unpack_from('<II',exefs,i*16+8)
 if not name:continue
 data=exefs[512+offset:512+offset+size];assert len(data)==size
 assert hashlib.sha256(data).digest()==exefs[0x1e0-i*32:0x200-i*32]
 files[name]=data
assert {'.code','icon','banner'}<=files.keys()
assert files['icon']==(root/'build/3ds/Aposnake.smdh').read_bytes()
assert files['banner']==(root/'build/3ds/Aposnake.bnr').read_bytes()
assert files['icon'][:4]==b'SMDH' and files['banner'][:4]==b'CBMD'
assert (root/'build/3ds/Aposnake.3dsx').read_bytes()[:4]==b'3DSX'
print('3DS CIA: title ID, title save size, TMD content hash, NCCH logo/exheader/ExeFS hashes, icon/banner identity and 3DSX header valid')
