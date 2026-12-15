#!/usr/bin/env python3
"""Rebuild the nine open XNU symbol sets from config/ in a new output directory.
Derived from the original R112 final-link-metadata-01 generator. Run with Python -IB.
"""
import sys
if not __debug__:
    raise SystemExit("Checks require normal Python mode")
from pathlib import Path
import os,subprocess,json,shlex,hashlib,plistlib,shutil
if len(sys.argv)!=2:raise SystemExit("usage: python3 -IB link/symbolsets.py NEW_DIR")
here=Path(__file__).resolve().parent
d=Path(sys.argv[1]).absolute()
d.mkdir(mode=0o700)
s=here.parent/'upstream/xnu'
c=s/'config'
groups=['BSDKernel','IOKit','Libkern','Mach','MACFramework','Unsupported','Private']
exports={n:[c/(n+'.exports'),c/(n+'.x86_64.exports')]+([c/(n+'.x86_64.MacOSX.exports')] if (c/(n+'.x86_64.MacOSX.exports')).exists() else []) for n in groups}
exports.update(Kasan=[c/'Kasan_disabled.exports'],Kcov=[c/'Kcov_disabled.exports'])
allfiles=[x for n in groups for x in exports[n]]+[c/'Unused.exports']+exports['Kasan']+exports['Kcov']
assert all(x.is_file() for x in allfiles)
env=dict(PATH='/usr/bin:/bin',LC_ALL='C',SRCROOT=str(s),OBJROOT=str(d),TARGET=str(d/'RELEASE_X86_64'),CURRENT_KERNEL_CONFIG_LC='release')
for k in ('RC_XBS','RC_ProjectNameAndSourceVersion','RC_ProjectBuildVersion'):env.pop(k,None)
def run(n,a):
 (d/(n+'.command')).write_text(shlex.join(a)+'\n')
 r=subprocess.run(a,cwd=c,env=env,capture_output=True,text=True,timeout=60)
 for k,v in [('stdout',r.stdout),('stderr',r.stderr),('exit',str(r.returncode))]:(d/(n+'.'+k)).write_text(v)
 print(n,r.returncode,r.stderr[:500],flush=True);assert r.returncode==0
for name,script in [('all-kpi.exp','generate_linker_exports.sh'),('all-alias.exp','generate_linker_aliases.sh')]:
 run(name,['sh',str(c/script),str(d/name),*map(str,allfiles)])
plists=[]
for n in groups+['Kasan','Kcov']:
 p=c/'System.kext/PlugIns'/(n+'.kext')/'Info.plist';out=d/(n+'.Info.plist');shutil.copyfile(p,out)
 run(n+'-newvers',['perl',str(c/'newvers.pl'),str(out)])
 data=plistlib.loads(out.read_bytes());assert all(k in data for k in ('CFBundleIdentifier','CFBundleVersion','OSBundleCompatibleVersion'))
 dest=d/(n+'.symbolset.plist');run(n+'-symbolset',['sh',str(c/'generate_symbolset_plist.sh'),str(dest),str(out),*map(str,exports[n])])
 v=plistlib.loads(dest.read_bytes());assert v['CFBundleIdentifier']==data['CFBundleIdentifier'];plists.append(dest)
run('combined',['sh',str(c/'generate_combined_symbolsets_plist.sh'),str(d/'symbolsets.xml.plist'),*map(str,plists)])
v=plistlib.loads((d/'symbolsets.xml.plist').read_bytes());assert len(v['SymbolsSets'])==9
# plistlib replaces unavailable Apple plutil binary conversion, compare parsed objects.
out=d/'symbolsets.plist';out.write_bytes(plistlib.dumps(v,fmt=plistlib.FMT_BINARY,sort_keys=False));assert plistlib.loads(out.read_bytes())==v
manifest={str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in allfiles}
(d/'source-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print('exports',len((d/'all-kpi.exp').read_text().splitlines()),'aliases',len((d/'all-alias.exp').read_text().splitlines()),'symbolsets',len(v['SymbolsSets']),'bytes',out.stat().st_size)

plan=json.loads((here/'ld64.json').read_bytes())
assert hashlib.sha256(out.read_bytes()).hexdigest()==plan['symbolsets_sha256']
assert (d/'all-alias.exp').read_bytes()==(here/'all-alias.exp').read_bytes()
print('Verified symbolsets.plist and linker aliases',plan['symbolsets_sha256'])
