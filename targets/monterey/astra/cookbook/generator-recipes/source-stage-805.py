from pathlib import Path as P
import hashlib,json,shlex,subprocess as S,sys,collections,concurrent.futures,os
root=P(sys.argv[1]).resolve();host=sys.argv[2];out=root/'source-stage-805';out.mkdir();stage=out/'tree';stage.mkdir()
repo=P('/workspace/research/m1/xnu');pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
base=P('/workspace') if host=='primary' else root/'full-repro-439/tree'
original=base/'research/m1.5/full-kernel-build-2026-11-25'
items={'arcade': 474, 'clock_oldops': 509, 'corpse': 519, 'ipc_eventlink': 557, 'ipc_tt': 576, 'ipc_voucher': 577, 'kdp_core': 581, 'machine': 632, 'memory_object': 639, 'out_aea': 650, 'out_buffer': 651, 'out_disk': 652, 'out_net': 654, 'out_progress_notify': 655, 'out_zlib': 657, 'task_policy': 708, 'ux_handler': 730, 'vm_debug': 741, 'vm_pageout': 750, 'vm_user': 756}
origins={n:439 for n in items}
known=json.loads((root/'source-stage-699-v2/RESULT.json').read_text())['rows']
old=json.loads((root/'dependency-closure-699/RESULT.json').read_text())['units'];assert not set(items)&set(old)
cfg=json.loads((root/'config-closure-656/RESULT.json').read_text())['rows'];mig=json.loads((root/'mig-export-657/RESULT.json').read_text())['rows'];generated=json.loads((root/'generated-exports-666/RESULT.json').read_text())['rows']
rows={};recipes={};deps={};errors={};dep_orig={}
def compile_unit(n,a,cwd,prefix):
 (out/(prefix+n+'.command')).write_text(shlex.join(a)+'\n')
 p=S.run(a,cwd=cwd,capture_output=True);(out/(prefix+n+'.stdout')).write_bytes(p.stdout);(out/(prefix+n+'.stderr')).write_bytes(p.stderr)
 return p.returncode
for n,i in items.items():
 family='secondary-expand-428' if n in ('corpse','ipc_eventlink','ipc_voucher','machine','memory_object','task_policy') else 'secondary-remainder-431'
 base=P('/workspace') if host=='primary' else root/family/'tree'
 original=base/'research/m1.5/full-kernel-build-2026-11-25'
 command=original/'osfmk-297-root-build/logs'/(n+'.command') if host=='primary' else root/family/'logs'/(n+'.command')
 cwd=original/'obj/RELEASE_X86_64/osfmk/RELEASE';a=shlex.split(command.read_text())
 sources=[x for x in a if x.startswith(str(base)+'/research/m1/xnu/') and x.endswith('/'+n+'.c')];assert len(sources)==1,(n,sources);src=P(sources[0]);rel=str(src).split('/research/m1/xnu/',1)[1];assert h(src)==h(repo/rel)
 expected=h(root/'commpage-init-602/inputs'/f'{i:04d}'/(n+'.o'));assert h(P(a[a.index('-o')+1]))==expected
 a[a.index('-o')+1]=str(out/('retained-'+n+'.o'));a[a.index('-MF')+1]=str(out/('retained-'+n+'.d'))
 rc=compile_unit(n,a,cwd,'retained-')
 if rc or h(out/('retained-'+n+'.o'))!=expected: errors[n]='retained recipe mismatch';continue
 raw=(out/('retained-'+n+'.d')).read_text().replace('\\\n',' ')
 ordered=[]
 for dep in shlex.split(raw.splitlines()[0].split(':',1)[1]):
  p=P(os.path.normpath(str(cwd/dep)));assert p.is_file() and p.resolve().is_relative_to(P('/workspace'))
  key=str(p.relative_to(base));digest=h(p)
  if key in rows:assert rows[key]['sha256']==digest
  rows[key]={'sha256':digest};ordered.append(key);dep_orig.setdefault(key,p)
 deps[n]=ordered;recipes[n]=(a,cwd,expected,i,rel,base)
byhash=collections.defaultdict(list)
for line in S.check_output(['git','-C',str(repo),'ls-tree','-r','HEAD'],text=True).splitlines():
 meta,k=line.split('\t',1);mode,kind,oid=meta.split()
 if mode in ('100644','100755'):
  f=repo/k;assert f.is_file() and not f.is_symlink();byhash[h(f)].append(k)
aliases=collections.defaultdict(list);unresolved={}
for key,v in sorted(rows.items()):
 p=P(key);assert not p.is_absolute() and '..' not in p.parts
 src=None;origin=None;ref=None
 if key.startswith('research/m1/xnu/'): ref=str(p.relative_to('research/m1/xnu'));src=repo/ref;origin='pinned_source'
 elif p.name in ('mach_vm.h','thread_act.h') and '/obj/EXPORT_HDRS/osfmk/mach/' in key:
  src=root/'intel-monterey-mig-header-regeneration-01/generated'/p.name/p.name if host=='primary' else root/'secondary-mig-410/fresh-preprocess'/p.name
  origin='fresh_mig';ref=p.name
 elif key=='research/m1.5/full-kernel-build-2026-11-25/obj/EXPORT_HDRS/osfmk/mach/mach_host.h':
  src=root/'mach-host-export-771/mach_host.h';origin='fresh_mig';ref=p.name;assert json.loads((root/'mach-host-export-771/RESULT.json').read_text())['status']=='MATCH'
 elif key=='research/m1.5/full-kernel-build-2026-11-25/obj/EXPORT_HDRS/osfmk/mach/mach_port.h':
  src=root/'mach-port-export-774/mach_port.h';origin='fresh_mig';ref=p.name;assert json.loads((root/'mach-port-export-774/RESULT.json').read_text())['status']=='MATCH'
 elif p.name in ('syscall.h','host_priv.h','gssd_mach.h','lockd_mach.h') and '/obj/EXPORT_HDRS/' in key:
  d=json.loads((root/'nfs-generated-776/RESULT.json').read_text());assert d['rows'][p.name]['status']=='MATCH' and d['rows'][p.name]['actual']==v['sha256']
  src=root/'nfs-generated-776'/p.stem/p.name;origin='fresh_generated';ref=p.name
 elif key in generated:
  src=root/'generated-exports-666'/p.stem/p.name;origin='fresh_sysproto' if p.name=='sysproto.h' else 'fresh_mig';ref=p.name;assert generated[key]['status']=='MATCH'
 elif key in json.loads((root/'osfmk-config-793/RESULT.json').read_text())['rows']:
  d=json.loads((root/'osfmk-config-793/RESULT.json').read_text());assert d['rows'][key]['status']=='MATCH' and d['rows'][key]['actual']==v['sha256']
  src=root/'osfmk-config-793'/'osfmk'/p.name;origin='fresh_config';ref=p.name
 elif '/obj/RELEASE_X86_64/osfmk/RELEASE/libsa/' in key:
  ref='osfmk/libsa/'+key.split('/RELEASE/libsa/',1)[1];src=repo/ref;origin='pinned_content_export'
 elif key=='research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/osfmk/RELEASE/mach/resource_notify.h':
  d=json.loads((root/'resource-header-795/RESULT.json').read_text());assert d['status']=='PASS' and d['actual']==v['sha256']
  src=root/'resource-header-795'/p.name;origin='fresh_mig';ref=p.name
 elif key=='research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/osfmk/RELEASE/mach/task.h':
  d=json.loads((root/'task-header-796/RESULT.json').read_text());assert d['status']=='PASS' and d['actual']==v['sha256']
  src=root/'task-header-796'/p.name;origin='fresh_mig';ref=p.name
 elif key=='research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/osfmk/RELEASE/mach/vm_map.h':
  d=json.loads((root/'vm-map-header-797/RESULT.json').read_text());assert d['status']=='PASS' and d['actual']==v['sha256']
  src=root/'vm-map-header-797'/p.name;origin='fresh_mig';ref=p.name
 elif key.startswith('research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/osfmk/RELEASE/mach/') and p.name in ('processor.h','thread_act.h','mach_vm.h'):
  d=json.loads((root/'mach-headers-798/RESULT.json').read_text());assert d['status']=='PASS' and d['rows'][p.name]['actual']==v['sha256']
  src=root/'mach-headers-798'/p.stem/p.name;origin='fresh_mig';ref=p.name
 elif key.startswith('research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/osfmk/RELEASE/mach/') and p.name in ('mach_host.h','mach_port.h','memory_object_control.h','upl.h','mach_voucher_attr_control.h'):
  d=json.loads((root/'mach-headers-799/RESULT.json').read_text());assert d['status']=='PASS' and d['rows'][p.name]['actual']==v['sha256']
  src=root/'mach-headers-799'/p.stem/p.name;origin='fresh_mig';ref=p.name
 elif key=='research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/osfmk/RELEASE/mach/host_priv.h':
  d=json.loads((root/'nfs-generated-776/RESULT.json').read_text());assert d['status']=='PASS' and d['rows'][p.name]['status']=='MATCH' and d['rows'][p.name]['actual']==v['sha256']
  src=root/'nfs-generated-776'/p.stem/p.name;origin='fresh_mig';ref=p.name
 elif key=='research/m1.5/full-kernel-build-2026-11-25/obj/EXPORT_HDRS/osfmk/libkern/version.h':
  d=json.loads((root/'version-header-801/RESULT.json').read_text());assert d['status']=='PASS' and d['actual']==v['sha256']
  src=root/'version-header-801'/p.name;origin='fresh_generated';ref=p.name
 elif key.startswith('research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/osfmk/RELEASE/mach/') and p.name in ('host_priv_server.h','mach_host_server.h','mach_port_server.h','thread_act_server.h'):
  d=json.loads((root/'server-headers-802/RESULT.json').read_text());assert d['status']=='PASS' and d['rows'][p.name]['actual']==v['sha256']
  src=root/'server-headers-802'/p.stem.removesuffix('_server')/p.name;origin='fresh_mig';ref=p.name
 elif key.startswith('research/m1.5/full-kernel-build-2026-11-25/obj/RELEASE_X86_64/osfmk/RELEASE/mach/') and p.name in ('clock.h','clock_priv.h','host_security.h','lock_set.h','processor_set.h','ktrace_background.h','clock_reply_server.h','notify_server.h','coalition_notification_server.h','telemetry_notification_server.h'):
  d=json.loads((root/'preprocessed-mig-803/RESULT.json').read_text());assert d['rows'][p.name]['status']=='MATCH' and d['rows'][p.name]['actual']==v['sha256']
  src=root/'preprocessed-mig-803'/p.stem/p.name;origin='fresh_mig';ref=p.name
 elif ('/obj/RELEASE_X86_64/osfmk/RELEASE/' in key) and p.name in ('host_notify_reply.h','mach_notify.h','exc.h','mach_exc.h','memory_object.h','memory_object_default.h','clock_reply.h','sysdiagnose_notification.h','UNDRequest.h','fairplayd_notification.h','arcade_upcall.h'):
  d=json.loads((root/'direct-mig-804/RESULT.json').read_text());assert d['rows'][p.name]['status']=='MATCH' and d['rows'][p.name]['actual']==v['sha256']
  src=root/'direct-mig-804'/p.stem/p.name;origin='fresh_mig';ref=p.name
 elif ('/obj/RELEASE_X86_64/osfmk/RELEASE/' in key) and p.name in ('processor_server.h','mach_eventlink_server.h','mach_voucher_attr_control_server.h','mach_voucher_server.h','memory_object_control_server.h','memory_object_default_server.h','vm32_map_server.h','vm_map_server.h','mach_vm_server.h','memory_entry_server.h','clock_priv_server.h','clock_server.h','exc_server.h','mach_exc_server.h','arcade_register_server.h','task_server.h'):
  d=json.loads((root/'direct-mig-805/RESULT.json').read_text());assert d['rows'][p.name]['status']=='MATCH' and d['rows'][p.name]['actual']==v['sha256']
  src=root/'direct-mig-805'/p.stem/p.name;origin='fresh_mig';ref=p.name
 elif key in cfg:
  c=key.split('/obj/RELEASE_X86_64/')[1].split('/')[0];src=root/'config-closure-656'/c/p.name;origin='fresh_config';ref=c+'/'+p.name;assert cfg[key]['status']=='MATCH'
 elif key in mig:
  src=root/'mig-export-657'/p.stem/p.name;origin='fresh_mig';ref=p.name;assert mig[key]['status']=='MATCH'
 elif '/obj/EXPORT_HDRS/' in key or 'iokit-release-config-2026-11-25/' in key:
  matches=sorted(byhash[v['sha256']])
  if matches:ref=matches[0];src=repo/ref;origin='pinned_content_export'
 if src is None or not src.is_file() or h(src)!=v['sha256']:
  unresolved[key]=v['sha256'];continue
 if key in known:assert known[key]['sha256']==v['sha256']
 dest=stage/p;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(src.read_bytes());assert h(dest)==v['sha256'];v.update(origin=origin,reference=ref)
 st=dep_orig[key].stat();aliases[(st.st_dev,st.st_ino)].append(key)
for g in aliases.values():
 g.sort()
 for key in g[1:]:
  p=stage/key;q=stage/g[0];assert h(p)==h(q);p.unlink();p.hardlink_to(q)
result={}
for n,(a,cwd,expected,i,rel,base) in recipes.items():
 if any(k in unresolved for k in deps[n]):errors[n]='unstaged dependency';continue
 a=a.copy();a[a.index('-o')+1]=str(out/(n+'.o'));a[a.index('-MF')+1]=str(out/(n+'.d'))
 for j,x in enumerate(a):
  if x.startswith('-ffile-prefix-map='):
   assert x=='-ffile-prefix-map='+str(base)+'=/workspace';a[j]='-ffile-prefix-map='+str(stage)+'=/workspace'
  elif x.startswith('-I'+str(base)+'/'):
   a[j]='-I'+str(stage)+x[len('-I'+str(base)):];P(a[j][2:]).mkdir(parents=True,exist_ok=True)
  elif x.startswith(str(base)+'/research/m1/xnu/'):a[j]=str(stage)+x[len(str(base)):]
 if host=='primary':a.insert(1,'-ffile-prefix-map='+str(stage)+'=/workspace')
 newcwd=stage/cwd.relative_to(base);newcwd.mkdir(parents=True,exist_ok=True)
 rc=compile_unit(n,a,newcwd,'');actual=h(out/(n+'.o')) if (out/(n+'.o')).is_file() else None;order=[]
 if rc==0:
  raw=(out/(n+'.d')).read_text().replace('\\\n',' ')
  for f in shlex.split(raw.splitlines()[0].split(':',1)[1]):
   p=P(os.path.normpath(str(newcwd/f)));key=str(p.relative_to(stage));assert h(p)==rows[key]['sha256'];order.append(key)
 result[n]={'link_index':i,'source':rel,'expected':expected,'actual':actual,'exit':rc,'dependency_order_equal':order==deps[n]}
 print(n,result[n],flush=True)
assert all(h(stage/k)==v['sha256'] for k,v in rows.items() if k not in unresolved)
r={'status':'PASS' if len(result)==len(items) and all(x['exit']==0 and x['expected']==x['actual'] and x['dependency_order_equal'] for x in result.values()) else 'HOLD','objects':result,'unresolved':unresolved,'errors':errors,'paths':rows,'ordered_dependencies':deps,'alias_groups':sorted(sorted(g) for g in aliases.values() if len(g)>1),'scope':'Independent source staging and fresh compilation of OSFMK original-source units with independently generated kernel-server MIG declarations; retained historical compiler, no runtime or license qualification.'}
(out/'RESULT.json').write_text(json.dumps(r,sort_keys=True,indent=2)+'\n');print(r['status'],len(result),len(rows),len(unresolved),h(out/'RESULT.json'))
