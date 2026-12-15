# OpenAI Codex GPT-6, build host. Private offline Monterey component build.
from pathlib import Path as P
import sys,os,json,hashlib,subprocess as sp,struct,shlex,difflib,runpy,shutil,re,collections
if not __debug__:raise SystemExit('assertions required')
w=P(__file__).resolve().parents[1]
root=w.parents[2]
assert root==P('/workspace') and P.cwd()==root and w.name=='astra-r94-parity-20261212'
assert os.path.samefile('/proc/self/fd/9',root/'.xnulinux-storage.lock')
os.umask(0o077)
os.environ.update(TMPDIR=str(w/'tmp'),LC_ALL='C',PYTHONDONTWRITEBYTECODE='1')
m=w.parent/'shared-monterey-entry-mailbox-20261211'
k=m/'owned-entry-normal-20261212/terminal-owner-20261212/kaby'
g=k/'selected'
b=k/'evidence/owner-linux/build.RHrsdDoq'
a=w.parent/'astra-terminal-experiment-20261212'
cb=root/'XNULINUX-COOKBOOK'
c=cb/'full-build-relocation-20261205'
s=m/'system-integration'
wm=s/'graphics/wm1'
media=wm/'medium'
e=w/'evidence'
x=w/'components'
pkg=w/'owner'
y=pkg/'selected'
kn='kernel-x86_64.unstripped'
r94='574ec2e4bd50dff273b408a2646c7efc2b47b813e441eda64a6ac323dc8071de'
r99='8ab04401df15d5a9fe6126eb1d141b7dfb399679bb59eb97e495bd7f95e25a18'
hfs='0de76801b53ab815a9d381e6c9e2c7cfd8f1bb4f9a5b397808951237ac34a7c2'
iso='2c5ddb9f24f0fb54f01dc0fdd6b064f09441205525250e80b239e60f382c25e2'
oldroot='11065987fa01cf66db241ad9228a89aee57eef0c271e993c493167e11764aa73'
def H(p):
    with P(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def sha(data):return hashlib.sha256(data).hexdigest()
def read(p):return json.loads(P(p).read_text())
def write(p,obj):P(p).write_text(json.dumps(obj,indent=2,default=str)+'\n')
def check(p,h):assert H(p)==h,(p,H(p),h)
def call(argv,cwd=root):return sp.check_output(argv,text=True,cwd=cwd,stderr=sp.STDOUT,timeout=50)
def run(dest,stem,cmd,cwd=root,env=None):
    write(dest/(stem+'.json'),dict(argv=cmd,cwd=cwd,env=env))
    with (dest/(stem+'.log')).open('w') as log:
        t=sp.run(cmd,cwd=cwd,env={**os.environ,**(env or {})},stdout=log,stderr=sp.STDOUT,timeout=50)
    (dest/(stem+'.rc')).write_text(str(t.returncode)+'\n')
    if t.returncode:print((dest/(stem+'.log')).read_text()[-1800:])
    t.check_returncode()
def bind(p):return dict(path=str(p),sha256=H(p))
def replace(v,flag,path):
    assert v.count(flag)==1
    v[v.index(flag)+1]=str(path)
def delta(old,new,path):return ''.join(difflib.unified_diff(old.splitlines(True),new.splitlines(True),'a/'+path,'b/'+path))
def once(s,old,new):
    assert s.count(old)==1,old
    return s.replace(old,new)

