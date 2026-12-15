from pathlib import Path as P
import hashlib,json,subprocess as S,os,sys
root=P(sys.argv[1]).resolve();out=root/'version-header-801';out.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
template=repo/'libkern/libkern/version.h.template';dst=out/'version.h';dst.write_bytes(template.read_bytes())
p=S.run(['perl',str(repo/'config/newvers.pl'),str(dst)],cwd=out,env={**os.environ,'SRCROOT':str(repo),'OBJROOT':str(out),'CURRENT_KERNEL_CONFIG_LC':'release'},capture_output=True)
(out/'stdout').write_bytes(p.stdout);(out/'stderr').write_bytes(p.stderr)
expected='f43b5ab004df5978b88def47636813f54dff65fc9e36c3627b9cc35767c7fcd5';actual=h(dst)
r={'status':'PASS' if p.returncode==0 and actual==expected else 'HOLD','exit':p.returncode,'pin':pin,'header':'version.h','expected':expected,'actual':actual,'template_sha256':h(template),'generator_sha256':h(repo/'config/newvers.pl'),'master_version_sha256':h(repo/'config/MasterVersion'),'configuration':'release','scope':'Version header generated from pinned template and MasterVersion, no runtime qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r,h(out/'RESULT.json'))
