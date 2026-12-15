from pathlib import Path
import struct, hashlib, json
p=Path('init.unsigned');h=bytearray(p.read_bytes())
magic,cpu,sub,typ,ncmd,sz,flags,res=struct.unpack_from('<8I',h)
assert (magic,cpu,typ)==(0xfeedfacf,0x1000007,2)
off=32
for i in range(ncmd):
 cmd,size=struct.unpack_from('<II',h,off)
 if cmd==0x19:
  name=h[off+8:off+24].rstrip(b'\0')
  if name==b'__LINKEDIT':le=off
  if name==b'__TEXT':text=off
 off+=size
assert off==32+sz
# Existing file ends in __LINKEDIT; extend without modifying code.
sigoff=(len(h)+15)&~15
h.extend(bytes(sigoff-len(h)))
ident=b'org.xnulinux.test.init\0';n=(sigoff+4095)//4096
cdsize=88+len(ident)+32*n
sigsize=20+cdsize
cmds=struct.pack('<4I',0x1d,16,sigoff,sigsize)+struct.pack('<4I',0x24,16,12<<16,12<<16)
assert not any(h[off:off+len(cmds)])
h[off:off+len(cmds)]=cmds
struct.pack_into('<II',h,16,ncmd+2,sz+len(cmds))
fileoff=struct.unpack_from('<Q',h,le+40)[0]
text_size=struct.unpack_from("<Q",h,text+48)[0]
assert fileoff==text_size==8192
struct.pack_into('<Q',h,le+48,sigoff+sigsize-fileoff)
assert sigoff+sigsize-fileoff<=struct.unpack_from('<Q',h,le+32)[0]
cd=struct.pack('>9I4BI',0xfade0c02,cdsize,0x20400,2,88+len(ident),88,0,n,sigoff,32,2,0,12,0)
cd+=struct.pack('>3I4Q',0,0,0,0,0,text_size,1)
assert len(cd)==88
cd+=ident+b''.join(hashlib.sha256(h[i:i+4096]).digest() for i in range(0,sigoff,4096))
assert len(cd)==cdsize
h+=struct.pack('>5I',0xfade0cc0,sigsize,1,0,20)+cd
Path('init').write_bytes(h)
print(json.dumps(dict(sha256=hashlib.sha256(h).hexdigest(),code_limit=sigoff,signature_size=sigsize,pages=n,cdhash=hashlib.sha256(cd).hexdigest()[:40],adhoc=True),indent=2))
