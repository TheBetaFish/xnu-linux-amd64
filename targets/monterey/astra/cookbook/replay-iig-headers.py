from pathlib import Path as P
import hashlib,json,subprocess as S,sys,os
import argparse,shutil
ap=argparse.ArgumentParser()
for n in ('vanilla','iig-source','dependency-root','resource-dir','llvm-lib','output'):ap.add_argument('--'+n,type=P,required=True)
args=ap.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=False)
cookbook=P(__file__).resolve().parent
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
repo=args.vanilla.resolve();pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD']).decode().strip()==pin and not S.check_output(['git','-C',str(repo),'status','--porcelain'])
gen=out/'tool';gen.mkdir();g=json.loads((cookbook/'generator-recipes/iig-generator-839-RESULT.json').read_text());assert g['status']=='PASS' and g['source_sha256']=='716c229248505c5b76b8aa91554f29239c0e612a8ab3bf151279de7d3ea94300'
dep=args.dependency_root.resolve()/'usr/lib/x86_64-linux-gnu';back=args.llvm_lib.resolve()
env=dict(os.environ,LD_LIBRARY_PATH=str(dep)+':'+str(back))
assert h(dep/'libclang-19.so.19')==g['library_sha256'] and h(back/'libLLVM.so.19.1')==g['llvm_sha256']
rd=args.resource_dir.resolve()
assert all(h(rd/p)==v for p,v in g['resource_headers'].items())
# Read pinned original bytes, not the existing modified source or tool.
source=args.iig_source.resolve();source_pin=g['source_pin']
assert S.check_output(['git','-C',str(source),'rev-parse','HEAD'],text=True).strip()==source_pin
for n,w in g['licenses'].items():
 data=S.check_output(['git','-C',str(source),'show',source_pin+':'+n]);assert hashlib.sha256(data).hexdigest()==w;(gen/n).write_bytes(data)
f=gen/'iig.cpp';f.write_bytes(S.check_output(['git','-C',str(source),'show',source_pin+':iig.cpp']))
assert h(f)=='d0184312dfa77dc83c41f5cead494ddde9bf822597a38e79e22d476ae68ad194'
patch=cookbook/'generator-recipes/iig-generator-839-historical-host.patch';assert h(patch)==g['patch_sha256']
S.run(['patch','--batch','--forward','-p1','-i',str(patch)],cwd=gen,check=True,capture_output=True)
assert h(f)==g['source_sha256']
lib=args.dependency_root.resolve()/'usr/lib/llvm-19'
cmd=['c++','-I'+str(lib/'include'),'-std=c++17','-fno-exceptions','-funwind-tables','-D_GNU_SOURCE','-D__STDC_CONSTANT_MACROS','-D__STDC_FORMAT_MACROS','-D__STDC_LIMIT_MACROS','-L'+str(lib/'lib'),'-std=c++17',str(f),'-lclang','-Wl,-rpath-link,'+str(back),'-o',str(gen/'iig')]
p=S.run(cmd,cwd=gen,env=env,capture_output=True,timeout=40)
(gen/'build.stderr').write_bytes(p.stderr);(gen/'build.stdout').write_bytes(p.stdout);(gen/'build.command.json').write_text(json.dumps(cmd))
assert p.returncode==0
version=S.check_output([str(gen/'iig'),'--version'],env=env,text=True);assert 'DriverKit-440' in version
(gen/'version.txt').write_text(version)
pre=out/'prelude.h';pre.write_text('/* Parser-only environment; real XNU types, not replacement declarations. */\n#define KERNEL 1\n#include <stdint.h>\n#include <stddef.h>\n#include <mach/port.h>\n#include <DriverKit/IOReturn.h>\n#undef KERNEL\n')
assert h(pre)=='63a6538b472ec5156de7f6153ceb255812eea6968d64280e45ec82e0977acf22'
bsd=out/'obj/bsd';(bsd/'sys').mkdir(parents=True);pos=bsd/'sys/_posix_availability.h'
S.run(['sh',str(repo/'bsd/sys/make_posix_availability.sh'),str(pos)],check=True);assert h(pos)=='452bff9ae32655a49b65802e29b21c67a546be1446553f908ef9850a694746bd'
sdk=out/'sdkroot';kernel=sdk/'usr/local/include/kernel';kernel.mkdir(parents=True);(kernel/'san').mkdir()
alias={}
for n,p in [('string.h','osfmk/libsa/string.h'),('types.h','osfmk/libsa/types.h')]+[('san/'+p.name,str(p.relative_to(repo))) for d in ('memory','coverage') for p in (repo/'san'/d).glob('*.h') if p.name in ('kasan-classic.h','kasan-tbi.h','kasan.h','kcov.h','kcov_data.h','kcov_ksancov.h','kcov_ksancov_data.h','kcov_stksz.h','kcov_stksz_data.h','memintrinsics.h','ubsan_minimal.h')]:
 src=repo/p;assert src.read_bytes()==S.check_output(['git','-C',str(repo),'show',pin+':'+p]);(kernel/n).symlink_to(src);alias[n]=h(src)
expected={'IOBufferMemoryDescriptor':'5a1763c741675125db28741bc4a2be8f785cb95eb6679d4e30763dc5c7cb2dc9','IODMACommand':'dc3ae31495892f94ef89955e9edcd346f6aa28c02c2bb1fd1a073becd1d3a70f','IODataQueueDispatchSource':'d1828ea0b3854a04b43cf5da2ad693a85612a0d0e575a093d1b0850e5d2a83b2','IODispatchQueue':'4a22330fec5c5c37fca33279551a8b758676b108885e59ace7f5e717a442b4bc','IODispatchSource':'b527b4ae5f66e9ef1575ba24d0691236127c811df7f4641ec1c8a9c0d43e23c6','IOEventLink':'004820803ef805b16c2d22405bd91bc1465c2864651f8c3d9f07856f7cf1762c','IOInterruptDispatchSource':'d4da9b4d594a2256290539d1d0658c189807711a16bf6783e26d834fca18f2a3','IOMemoryDescriptor':'d7f0f003267a841dff6a0fb3839d735873e36e23d88e097271b6811fe9f7fe57','IOMemoryMap':'6ef8f7b33cf4b4bbfd1021fbad2ea7c73bec53ed80109074ce98a076f6a299a6','IOService':'504a11bd409ed0ede114455a31168511d8a5dc58734bd718aa5564f0b8f7e9c5','IOServiceNotificationDispatchSource':'4ea8ea486a4667c5e5009461f5029619576a1f8ad0bd8c705c202818005bed63','IOServiceStateNotificationDispatchSource':'953e17e7596bd0c0a9d471dc778dcae1a3392224a88fc8c9ec3dedfbf791c830','IOUserClient':'abf7589bb8010825e082c91d810c483f14e684a16aee0065f9d7880d6276fbce','IOUserServer':'090c39add3434a97121e68dfea01f930ce255328ceca117013147ef18a63ebc0','IOWorkGroup':'7d0e6dfe922fd99bcb8810459f1836ddff68e1a38e8043c750fa660afee3df6d','OSAction':'f9bbf8cf179baa5c9b47b0c18311e66503269bcd5d617f66832c28de5990ee0c','OSObject':'49dcb513190f2627651ce0be4a27998cac6415798fba49491e9bf140e634a8d5'}
generated=out/'generated';generated.mkdir();rows={}
for n,want in sorted(expected.items()):
 src=repo/'iokit/DriverKit'/(n+'.iig');assert src.read_bytes()==S.check_output(['git','-C',str(repo),'show',pin+':'+str(src.relative_to(repo))])
 flags=['-I'+str(repo/'iokit'),'-I'+str(repo/'osfmk'),'-I'+str(repo/'bsd'),'-I'+str(bsd),'-I'+str(repo/'EXTERNAL_HEADERS'),'-isysroot',str(sdk),'-x','c++','-std=gnu++1z','-D__IIG=1','-DDRIVERKIT_PRIVATE=1','-DPRIVATE_WIFI_ONLY=1','-DPLATFORM_MacOSX','--target=x86_64-apple-macos12.5','-include',str(pre),'-I'+str(repo/'libkern'),'-resource-dir',str(rd)]
 dest=generated/(n+'.h');a=[str(gen/'iig'),'--def',str(src),'--header',str(dest),'--impl',str(generated/(n+'.iig.cpp')),'--framework-name','DriverKit','--',*flags]
 p=S.run(a,env=env,cwd=generated,capture_output=True,timeout=30)
 (out/(n+'.command.json')).write_text(json.dumps(a)+'\n');(out/(n+'.stdout')).write_bytes(p.stdout);(out/(n+'.stderr')).write_bytes(p.stderr)
 actual=h(dest) if dest.exists() else None;rows[n]={'exit':p.returncode,'expected':want,'actual':actual,'source_sha256':h(src),'status':'MATCH' if p.returncode==0 and actual==want else 'HOLD'}
 print(n,rows[n]['status'],p.returncode,flush=True)
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
r={'status':'PASS' if all(x['status']=='MATCH' for x in rows.values()) else 'HOLD','pin':pin,'prelude_sha256':h(pre),'posix_availability_sha256':h(pos),'aliases':alias,'rows':rows,'scope':'Exact generated header identity from pinned Monterey definitions with historical parser prelude and explicitly reconstructed include overlay. Implementation outputs not admitted; no kernel compile or runtime qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],h(out/'RESULT.json'),sum(x['status']=='MATCH' for x in rows.values()),'/17')

assert r['status']=='PASS'
m=json.loads((cookbook/'BUILD-DEPENDENCIES.json').read_text());records=[]
for i,v in enumerate(m['files']):
 n=P(v['path']).name;f=generated/n
 if v['origin']=='iig':
  assert f.is_file() and h(f)==v['sha256'];records.append(dict(index=i,sha256=v['sha256'],generator='IIG DriverKit-440 historical port',outputs=[str(f)]))
assert len(records)==26
(out/'MANIFEST-RESULT.json').write_text(json.dumps(records,indent=2)+'\n')
(gen/'TOOL-RESULT.json').write_text(json.dumps(dict(pin=source_pin,source_sha256=h(gen/'iig.cpp'),binary_sha256=h(gen/'iig'),version=version,libclang_sha256=g['library_sha256'],llvm_sha256=g['llvm_sha256']),indent=2)+'\n')
