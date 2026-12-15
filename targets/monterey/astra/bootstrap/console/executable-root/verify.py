from pathlib import Path as P
import hashlib,json,struct
d=P('.')
h=(d/'init').read_bytes()
sha=lambda x:hashlib.sha256(x).hexdigest()
magic,cpu,sub,kind,ncmd,sz,flags,res=struct.unpack_from('<8I',h)
assert (magic,cpu,kind)==(0xfeedfacf,0x1000007,2)
off=32;cmds=[];segments=[]
for _ in range(ncmd):
 cmd,size=struct.unpack_from('<II',h,off);assert size>=8 and off+size<=32+sz
 cmds.append(cmd)
 if cmd==0x19:
  name=h[off+8:off+24].rstrip(b'\0').decode()
  maxprot,initprot=struct.unpack_from('<II',h,off+56)
  assert (initprot&6)!=6
  segments.append({'name':name,'initial_protection':initprot})
 if cmd==0x1d: sigoff,sigsize=struct.unpack_from('<II',h,off+8)
 off+=size
assert off==32+sz and cmds.count(0x1d)==1 and 5 in cmds
assert not any(c in cmds for c in [0xc,0x18,0x80000018,0x8000001f,0x80000023])
assert sigoff+sigsize==len(h)
magic,size,count,slot,offset=struct.unpack_from('>5I',h,sigoff)
assert (magic,size,count,slot)==(0xfade0cc0,sigsize,1,0)
cd=h[sigoff+offset:]
magic,size,ver,flags,hashoff,identoff,special,n,limit,hashsize,typ,platform,page,spare=struct.unpack_from('>9I4BI',cd)
assert (magic,size,flags,special,limit,hashsize,typ,platform,page)==(0xfade0c02,len(cd),2,0,sigoff,32,2,0,12)
assert n==(limit+4095)//4096
for i in range(n): assert cd[hashoff+i*32:hashoff+(i+1)*32]==hashlib.sha256(h[i*4096:min((i+1)*4096,limit)]).digest()
assert all(h.count(m)==1 for m in [b'XNUL_DP361_IPC_PASS GenuineIntel\n',b'XNUL_DP361_IPC_PASS AuthenticAMD\n',b'XNUL_DP361_IPC_FAIL\n'])
result={'status':'PASS_STATIC_OWNED_FIXTURE','source_sha256':sha((d/'init.S').read_bytes()),'signed_sha256':sha(h),'code_slots_verified':n,'segments':segments,'scope':'Compile/link and offline structure/signature page checks only. No trust or runtime qualification.'}
(d/'STATIC.json').write_text(json.dumps(result,sort_keys=True,indent=2)+'\n')
print(sha((d/'STATIC.json').read_bytes()))
