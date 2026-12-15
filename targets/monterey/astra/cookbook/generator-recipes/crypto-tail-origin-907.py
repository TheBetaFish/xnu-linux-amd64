from pathlib import Path as P
import json,hashlib,base64,subprocess as S,sys,os,runpy,re
root=P(sys.argv[1]).resolve();h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
p=root/'crypto-tail-origin-907-plan.json';assert h(p)=='f46795275596efc5f5c56337a2271af60b752e779567f44ddf3981aa9e49a42e';v=json.loads(p.read_text())
assert h(root/'mbed-glue-origin-893/RESULT.json')==v['helper_proof_sha256']
out=root/'crypto-tail-origin-907';out.mkdir()
for n,x in v['files'].items():
 f=P(n);assert not f.is_absolute() and '..' not in f.parts
 b=base64.b64decode(x['base64'],validate=True);assert hashlib.sha256(b).hexdigest()==x['sha256']
 f=out/f;f.parent.mkdir(parents=True,exist_ok=True);f.open('xb').write(b)
helper=root/'mbed-glue-origin-893/gen-vectors.py';assert h(helper)==v['helper_sha256']
scratch=out/'fixture-check';scratch.mkdir();os.chdir(scratch);ns=runpy.run_path(str(helper))
values=ns['v'];enc=ns['encrypt']
header=(out/'crypto-tail-abi-01/vectors.h').read_text()
def arr(b):return '{'+(','.join('0x%02x'%x for x in b) or '0')+'}'
prefix='/* Public diagnostics: independent OpenSSL EVP and CLI signatures. */\n'
for n in ('key','iv','nonce','aad','msg','chacha','chacha_tag'):prefix+='static const unsigned char v_'+n+'[]='+arr(values[n])+';\n'
prefix+='static const struct cts_fixture {size_t n;unsigned char ct[64];} cts_vectors[]={\n'
for n in (17,18,31,32,33,47,48,49,63,64):
 ct=enc('aes-256-cbc',values['key'],values['iv'],values['msg'][:n]+bytes((-n)%16));r=n%16 or 16
 cs3=ct[:-32]+ct[-16:]+ct[-32:-32+r] if r<16 else ct[:-32]+ct[-16:]+ct[-32:-16]
 assert len(cs3)==n;prefix+='{%d,%s},\n'%(n,arr(cs3))
prefix+='};\n';assert header.startswith(prefix)
# Verify retained public signatures and digest, not regenerate random keys.
def extract(n):
 m=re.search(r'static const unsigned char '+n+r'\[\]=\{([^}]+)\};',header);assert m
 return bytes(int(x,16) for x in m[1].split(','))
digest=hashlib.sha256(values['msg']).digest();assert extract('rsa_digest')==digest
for bits in (2048,4096):
 m=extract('rsa_mod'+str(bits));sig=extract('rsa_sig'+str(bits));assert len(m)==len(sig)==bits//8
 modulus=int.from_bytes(m,'big');signature=int.from_bytes(sig,'big');assert modulus.bit_length()==bits and 0<signature<modulus
 # Public PKCS#1 v1.5 signature check against fixed SHA-256 DigestInfo.
 recovered=pow(signature,65537,modulus).to_bytes(len(m),'big')
 info=bytes.fromhex('3031300d060960864801650304020105000420')+digest
 assert recovered==b'\x00\x01'+b'\xff'*(len(m)-len(info)-3)+b'\x00'+info
 prefix+='static const unsigned char rsa_mod'+str(bits)+'[]='+arr(m)+';\n'
 prefix+='static const unsigned char rsa_sig'+str(bits)+'[]='+arr(sig)+';\n'
prefix+='static const unsigned char rsa_digest[]='+arr(digest)+';\n';assert prefix==header
r=dict(status='PASS_SCOPED_PUBLIC_FIXTURE',plan_sha256=h(p),files={n:x['sha256'] for n,x in v['files'].items()},verified_public_signatures=2,deterministic_cts_cases=10,scope='Retained public RSA modulus/signatures, independently verified public fixtures; no private keys, no native KAT or registration.')
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],h(out/'RESULT.json'))
