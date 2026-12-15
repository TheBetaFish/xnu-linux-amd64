from pathlib import Path
import json,re
d=Path(__file__).resolve().parent;b=d.parent
s=(b/'startup-timer-01/build.py').read_text();a=s.index('timer=');z=s.index('def run(item):',a)
edits={}
for n in ('IOPMrootDomain','IOUserServer'):
 orig=Path('/workspace/research/m1/xnu/iokit/Kernel',n+'.cpp').read_text()
 raw=(b/'interrupt-power-01/IOPMrootDomain-candidate/IOPMrootDomain.cpp').read_text() if n=='IOPMrootDomain' else orig
 lines=raw.splitlines(keepends=True)
 for num,start,end,old,new in reversed(json.loads((d/(n+'-format-edits.json')).read_text())):
  assert lines[num-1][start:end]==old
  lines[num-1]=lines[num-1][:start]+new+lines[num-1][end:]
 edits[n]=[(orig,''.join(lines))]
r=edits['IOPMrootDomain'];raw=(b/'interrupt-power-01/IOPMrootDomain-candidate/IOPMrootDomain.cpp').read_text()
for x,y in [('dark wake promotion disabled at %u ms','dark wake promotion disabled at %d ms'),('dark wake power clamped after %u ms','dark wake power clamped after %d ms'),('full wake %s (reason %u) %u ms','full wake %s (reason %u) %d ms')]:r.append((x,y))
# wrap exactly each reported sysctl registration; typed wrapper appears before first static declaration.
lns=sorted({int(x) for x in re.findall(r'IOPMrootDomain.cpp:(\d+):\d+: error: cast from .void \(\*\)\(struct sysctl_oid', (b/'interrupt-power-01/IOPMrootDomain-candidate/compile.stderr').read_text())})
assert len(lns)==23,len(lns)
ls=raw.splitlines(keepends=True)
for i,num in enumerate(lns):
 start=num-1;end=start
 assert 'SYSCTL_' in ls[start],ls[start]
 while ';' not in ls[end]:end+=1
 x=''.join(ls[start:end+1]);r.append((x,('__SYSCTL_WRAP__' if i==0 else '__SYSCTL_NEXT__')))
for typ,method,args in [('thread_call_func_t','fullWakeDelayedWork',''),('IOTimerEventSource::Action','aotEvaluate','sender')]:
 pat=r'OSMemberFunctionCast\('+re.escape(typ)+r',\s*this,\s*&IOPMrootDomain::'+method+r'\)'
 x=re.search(pat,raw).group(0)
 r.append((x,'[](void *target, void *) { static_cast<IOPMrootDomain *>(target)->fullWakeDelayedWork(); }' if typ=='thread_call_func_t' else '[](OSObject *target, IOTimerEventSource *sender) { static_cast<IOPMrootDomain *>(target)->aotEvaluate(sender); }'))
for method,args,ret in [('handleSleepTimerExpiration','',False),('copySleepPreventersList','static_cast<OSArray **>(a), static_cast<OSArray **>(b)',False),('copySleepPreventersListWithID','static_cast<OSArray **>(a), static_cast<OSArray **>(b)',False),('setClamShellSleepDisable','a != nullptr, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(b))',False),('getSystemSleepType','static_cast<uint32_t *>(a), static_cast<uint32_t *>(b)',True),('setThermalState','static_cast<OSObject *>(a)',False),('fullWakeDelayedWork','',False),('configureReportGated','reinterpret_cast<uintptr_t>(a), reinterpret_cast<uintptr_t>(b), c',False),('updateReportGated','reinterpret_cast<uintptr_t>(a), b, static_cast<IOBufferMemoryDescriptor *>(c)',True)]:
 pat=r'OSMemberFunctionCast\(IOWorkLoop::Action,\s*this,\s*&IOPMrootDomain::(?:IOPMrootDomain::)?'+method+r'\)'
 x=re.search(pat,raw).group(0)
 # unnamed unused parameters
 pars=', '.join('void *'+(v if re.search(r'\b'+v+r'\b',args) else '') for v in 'abcd')
 body=('return ' if ret else '')+'static_cast<IOPMrootDomain *>(target)->'+method+'('+args+');'+('' if ret else ' return kIOReturnSuccess;')
 r.append((x,'[](OSObject *target, '+pars+') -> IOReturn { '+body+' }'))
for typ,method,extra in [
 ('IOPMActionPowerChangeStart','handleOurPowerChangeStart','const IOPMRequest *request, IOPMPowerStateIndex state, IOPMPowerChangeFlags *flags'),
 ('IOPMActionPowerChangeDone','handleOurPowerChangeDone','const IOPMRequest *request, IOPMPowerStateIndex state, IOPMPowerChangeFlags flags'),
 ('IOPMActionPowerChangeOverride','overrideOurPowerChange','const IOPMRequest *request, IOPMPowerStateIndex *state, IOPMPowerChangeFlags *flags'),
 ('IOPMActionPowerChangeOverride','overridePowerChangeForService','const IOPMRequest *request, IOPMPowerStateIndex *state, IOPMPowerChangeFlags *flags'),
 ('IOPMActionActivityTickle','handleActivityTickleForDisplayWrangler',''),
 ('IOPMActionUpdatePowerClient','handleUpdatePowerClientForDisplayWrangler','const OSSymbol *client, IOPMPowerStateIndex oldState, IOPMPowerStateIndex newState'),
 ('IOPMActionPowerChangeStart','handlePowerChangeStartForPCIDevice','const IOPMRequest *request, IOPMPowerStateIndex state, IOPMPowerChangeFlags *flags'),
 ('IOPMActionPowerChangeDone','handlePowerChangeDoneForPCIDevice','const IOPMRequest *request, IOPMPowerStateIndex state, IOPMPowerChangeFlags flags')]:
 x=re.search(r'OSMemberFunctionCast\(\s*'+typ+r',\s*this,\s*&IOPMrootDomain::'+method+r'\)',raw).group(0)
 args=', '.join(q.split()[-1].lstrip('*') for q in extra.split(', ')) if extra else ''
 r.append((x,'[](void *target, IOService *service, IOPMActions *actions'+(', '+extra if extra else '')+') { static_cast<IOPMrootDomain *>(target)->'+method+'(service, actions'+(', '+args if args else '')+'); }'))
x=re.search(r'OSMemberFunctionCast\(\s*IOWorkLoop::Action,\s*this,\s*&PMAssertionsTracker::handleSetUserAssertionLevels\)',raw).group(0)
r.append((x,'[](OSObject *target, void *a, void *, void *, void *) -> IOReturn { return static_cast<PMAssertionsTracker *>(target)->handleSetUserAssertionLevels(a); }'))
# Code-address comparisons / logging only; macros preserve legacy identity.
scope='#pragma clang diagnostic push\n#pragma clang diagnostic ignored "-Wcast-function-type-strict"\n#pragma clang diagnostic ignored "-Wcast-function-type-mismatch"\n'
popdiag='\n#pragma clang diagnostic pop\n'
for x in re.findall(r'^.*OSMemberFunctionCast\((?:const )?void \*,.*&IOService::systemWillShutdown\).*$',raw,re.M):
 r.append((x,scope+x+popdiag))
u=edits['IOUserServer'];u.append(('TUNABLE(SInt64, gIODKDebug, "dk", kIODKEnable);','__TUNABLE_WRAP__'))
# Declaration-only diagnostic suppression on exact packed wire records, no layout changes.
overlay=d/'overlay/IOKit';overlay.mkdir(parents=True,exist_ok=True)
for name,record in [('IORPC.h','IORPCMessageErrorReturn'),('IOUserServer.h','OSObject_Instantiate_Rpl')]:
 path=b/'obj/EXPORT_HDRS/iokit/IOKit'/name;t=path.read_text()
 x='struct '+record+' {'
 assert t.count(x)==1
 st=t.index(x);en=t.index('};',st)+2
 t=t[:st]+'// Conditional Intel wire-layout probe: actual unaligned accesses remain a gate.\n#pragma clang diagnostic push\n#pragma clang diagnostic ignored "-Wunaligned-access"\n'+t[st:en]+'\n#pragma clang diagnostic pop'+t[en:]
 (overlay/name).write_text(t)
s=s[:a]+'edits='+repr(edits)+'\n'+s[z:]
s=s.replace('assert s.count(x)==1,(n,x);s=s.replace(x,y)', '''assert s.count(x)==1,(n,x[:150],s.count(x))
  if y=='__SYSCTL_WRAP__':y=syswrap+push+x+pop
  if y=='__SYSCTL_NEXT__':y=push+x+pop
  if y=='__TUNABLE_WRAP__':y=tunwrap+push+x+'\\n'+pop
  s=s.replace(x,y)''')
s=s.replace("['-I'+str(b/'knote-abi-01/overlay')","['-I'+str(b/'statistics-nvram-01/overlay'),'-I'+str(b/'knote-abi-01/overlay')")
s=s.replace("a[a.index(str(src))]=str(sp);a[1:1]", "a[a.index(str(src))]=str(sp);a[1:1]")
s=s.replace("obj=p/t;", "if n=='IOUserServer':a[1:1]=['-I'+str(d/'overlay')]\n obj=p/t;")
(d/'build.py').write_text(s)
