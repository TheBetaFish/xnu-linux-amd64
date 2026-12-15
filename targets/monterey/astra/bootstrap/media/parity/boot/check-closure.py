from pathlib import Path as P
import hashlib,gzip,subprocess,sys,os
from pack import check
import json
p=P.cwd()
archive=gzip.decompress((p/'runtime.cpio.gz').read_bytes())
members=json.loads((p/'runtime.cpio.gz.json').read_text())
check(archive,members)
root=p/'userlib'
root.mkdir(exist_ok=True)
if root.is_symlink() or any(root.iterdir()):raise SystemExit('expected empty userlib')
# Extract only the reviewed regular Python runtime, no device nodes.
q=subprocess.run(['cpio','-id','--no-absolute-filenames','usr/*','opt/xnulinux/*.py','opt/xnulinux/md0.so'],input=archive,cwd=root,check=True)
for f in root.rglob('*'):
    if f.is_file():
        assert not f.is_symlink() and hashlib.sha256(f.read_bytes()).hexdigest()==members[str(f.relative_to(root))]['sha256']
script="""import sys,os
from pathlib import Path
root=Path.cwd()
assert Path(sys.prefix)==root/'usr',sys.prefix
for file in ['../init','opt/xnulinux/console.py','opt/xnulinux/terminal.py']:
    ns={'__name__':'package_only','__file__':file}
    exec(compile(Path(file).read_bytes(),file,'exec'),ns)
for mod in list(sys.modules.values()):
    name=getattr(mod,'__file__',None)
    if name and name.startswith('/'):assert Path(name).is_relative_to(root),name
ns['library'](root/'opt/xnulinux/md0.so')
ns['verify'](root/'opt/xnulinux/console.py',ns['PINS']['console.py'])
assert ns['grant_id'](b'submitted 0000000000000001\\n')==b'0000000000000001'
print('Selected interpreter and Python closure loaded from the runtime archive, imports and md0 ABI available. Host shared libraries. No init, devices or submission.')
"""
subprocess.run([root/'usr/bin/python3','-ISB','-c',script],cwd=root,env={'PATH':'/bin:/usr/bin'},check=True)
