from pathlib import Path
import subprocess,shlex,json,re,difflib,hashlib,struct
d=Path(__file__).resolve().parent;b=d.parent
prior=b/'iig-port-direction-probe-01/monterey/generated/DriverKit'
cwd=b/'obj/RELEASE_X86_64/iokit/RELEASE'
def run(out,name,a):
 (out/(name+'.command')).write_text(shlex.join(a)+'\n')
 r=subprocess.run(a,cwd=cwd,capture_output=True,text=True)
 for k,v in [('stdout',r.stdout),('stderr',r.stderr),('exit',str(r.returncode))]: (out/(name+'.'+k)).write_text(v)
 if r.returncode: print(name,'\n'.join(l for l in r.stderr.splitlines() if 'error:' in l)[-5000:])
 return r.returncode
for c in ('IOUserClient',):
 out=d/c;out.mkdir(exist_ok=True)
 a=shlex.split((b/f'iig-monterey-rpc-probe-01/advisory-retry/iokit/{c}.iig.cpo/compile-0.command').read_text())
 src=next(x for x in a if x.endswith(f'/{c}.iig.cpp'));p=prior/(c+'.iig.cpp');orig=p.read_text()
 first='AsyncCompletion'
 block=orig[orig.index(f'struct {c}_{first}_Msg_Content'):orig.index('#if !KERNEL\nextern OSMetaClass')]
 names=re.findall(r'^struct (\w+_With_Content)\n\{',block,re.M)
 assert len(names)==10
 methods=[n[len(c)+1:-len('_Msg_With_Content')] for n in names if n.endswith('_Msg_With_Content')]
 exprs=[e for n in names for e in [f'sizeof({n})',f'alignof({n})',f'__builtin_offsetof({n},content)']]
 f=out/'layout.cpp';f.write_text(f'#include <DriverKit/{c}.h>\n'+block+'\nextern "C" const unsigned long layout_probe[] = {\n'+',\n'.join(exprs)+'\n};\n')
 def recipe(f,o,dep):
  t=[str(f) if x==src else x for x in a];t[t.index('-o')+1]=str(o);t[t.index('-MF')+1]=str(dep);return t
 t=recipe(f,out/'layout.ll',out/'layout.d');t.remove('-c');t+=['-S','-emit-llvm','-Wno-error=unaligned-access','-Wno-error=missing-variable-declarations']
 assert (out/'layout.exit').read_text()=='0'
 line=next(l for l in (out/'layout.ll').read_text().splitlines() if l.startswith('@layout_probe'))
 vals=[int(x) for x in re.findall(r'i64 (\d+)',line)];assert len(vals)==len(exprs)
 layout=dict(zip(exprs,vals));(out/'layout.json').write_text(json.dumps(layout,indent=2))
 s,n=re.subn(r'/\* XNU 8020 kernel-only compatibility probe\..*?\n#endif\n','#if KERNEL\n#include "client-bounds.h"\n#endif\n',orig,count=1,flags=re.S);assert n==1
 s,n=re.subn(r'#if KERNEL\n    IORPCMessage \* msg = xnulinux_checked_rpc_content\(rpc\);\n#else\n    IORPCMessage \* msg = IORPCMessageFromMach\(rpc.message, false\);\n#endif\n    if \(!msg\) return kIOReturnIPCError;\n\n    switch \(msg->msgid\)', '''#if KERNEL
    XnuWireView view = {};
    if (!xnu_wire_read(rpc.message, rpc.sendSize, false, nullptr, 0, view)) return kIOReturnIPCError;
    switch (view.header.msgid)
#else
    IORPCMessage * msg = IORPCMessageFromMach(rpc.message, false);
    if (!msg) return kIOReturnIPCError;
    switch (msg->msgid)
#endif''',s);assert n==4
 thunks={
 'CreateMemoryDescriptorFromClient':('kern_return_t',['uint64_t options','uint32_t count','const IOAddressSegment * segments','IOMemoryDescriptor ** memory']),
 'CopyClientEntitlements':('kern_return_t',['OSDictionary ** entitlements']),
 '_ExternalMethod':('kern_return_t',['uint64_t selector','const unsigned long long * scalarInput','uint32_t scalarInputCount','OSData * structureInput','IOMemoryDescriptor * structureInputDescriptor','unsigned long long * scalarOutput','uint32_t * scalarOutputCount','uint64_t structureOutputMaximumSize','OSData ** structureOutput','IOMemoryDescriptor * structureOutputDescriptor','OSAction * completion'])}
 for m,(ret,args) in thunks.items():
  old=f'SimpleMemberFunctionCast({c}::{m}_Handler, *self, &{c}::{m}_Impl)'
  assert s.count(old)==1
  decl=', '.join(['OSMetaClassBase *target']+args);params=', '.join(x.split()[-1] for x in args)
  s=s.replace(old,f'+[]({decl}) -> {ret} {{ return static_cast<{c} *>(target)->{m}_Impl({params}); }}')
 old='SimpleMemberFunctionCast(IOUserClient::AsyncCompletion_Handler, *self, &IOUserClient::KernelCompletion_Impl)'
 assert s.count(old)==1
 s=s.replace(old,'+[](OSMetaClassBase *target, OSAction *action, IOReturn status, const unsigned long long *data, uint32_t count) { static_cast<IOUserClient *>(target)->KernelCompletion_Impl(action,status,data,count); }')
 s,n=re.subn(r'^(    )('+c+r'_\w+_(?:Msg|Rpl)_Content) content;$',r'\1unsigned char content[sizeof(\2)];',s,flags=re.M);assert n==len(names)
 checks='\n'.join(f'static_assert({e} == {v}, "wire layout");' for e,v in layout.items())
 checks+='\nstatic_assert(sizeof(IOAddressSegment)==16 && alignof(IOAddressSegment)==8, "segment ABI");'
 checks+='\nstatic_assert(sizeof(((IOUserClient_AsyncCompletion_Msg_Content*)nullptr)->__asyncData)==16*sizeof(uint64_t), "async array");'
 checks+='\nstatic_assert(sizeof(((IOUserClient__ExternalMethod_Msg_Content*)nullptr)->__scalarInput)==16*sizeof(uint64_t), "input array");'
 checks+='\nstatic_assert(sizeof(((IOUserClient__ExternalMethod_Rpl_Content*)nullptr)->__scalarOutput)==16*sizeof(uint64_t), "output array");'
 s=s.replace('#define MESSAGE_CONTENT(__field) (message->content.__field)','#if !KERNEL\n#error Kernel-only experimental implementation\n#endif\n'+checks+'\n#define MESSAGE_CONTENT(__field) (requestContent.__field)')
 for m in methods:
  prefix=c+'_'+m
  wrapper=m
  start=s.index(c+'::'+wrapper+'(');end=s.index('\n}',start)+2;part=s[start:end]
  oneway='1*kIORPCMessageOneway' in part
  assert oneway==(m=='AsyncCompletion')
  assert (' .reply = NULL,' in part)==oneway
  decl=f'    {prefix}_Msg_Content requestContent = {{}};\n'
  if not oneway: decl+=f'    {prefix}_Rpl_Content replyContent = {{}};\n'
  part=part.replace('    memset(msg, 0, sizeof(*msg));',decl+'    memset(msg, 0, sizeof(*msg));',1)
  part=part.replace('msg->content.','requestContent.').replace('rpl->content.','replyContent.')
  if m=='AsyncCompletion':
   part=part.replace('    if (asyncDataCount > (sizeof(requestContent.__asyncData) / sizeof(requestContent.__asyncData[0]))) return;\n    bcopy(asyncData, &requestContent.__asyncData[0], asyncDataCount * sizeof(requestContent.__asyncData[0]));','    if (!action || !xnu_client_scalar_count(asyncDataCount) || (asyncDataCount && !asyncData)) return;\n    if (asyncDataCount) __builtin_memcpy(requestContent.__asyncData,asyncData,asyncDataCount*sizeof(uint64_t));')
  if m=='CreateMemoryDescriptorFromClient':
   part=part.replace('    if (segmentsCount > (sizeof(requestContent.__segments) / sizeof(requestContent.__segments[0]))) return kIOReturnOverrun;\n    bcopy(segments, &requestContent.__segments[0], segmentsCount * sizeof(requestContent.__segments[0]));','    if (segmentsCount>32) return kIOReturnOverrun;\n    if (!memory || !xnu_client_ranges(segments,segmentsCount)) return kIOReturnBadArgument;\n    __builtin_memcpy(requestContent.__segments,segments,segmentsCount*sizeof(IOAddressSegment));')
  if m=='_ExternalMethod':
   part=part.replace('    if (scalarInputCount > (sizeof(requestContent.__scalarInput) / sizeof(requestContent.__scalarInput[0]))) return kIOReturnOverrun;\n    bcopy(scalarInput, &requestContent.__scalarInput[0], scalarInputCount * sizeof(requestContent.__scalarInput[0]));','    if (!xnu_client_scalar_count(scalarInputCount)) return kIOReturnOverrun;\n    if (scalarInputCount && !scalarInput) return kIOReturnBadArgument;\n    if (scalarInputCount) __builtin_memcpy(requestContent.__scalarInput,scalarInput,scalarInputCount*sizeof(uint64_t));')
   part=part.replace('    if (*scalarOutputCount > (sizeof(replyContent.__scalarOutput) / sizeof(replyContent.__scalarOutput[0]))) return kIOReturnOverrun;\n    requestContent.scalarOutputCount = *scalarOutputCount;','    if (!scalarOutputCount || !structureOutput) return kIOReturnBadArgument;\n    const uint32_t capacity=*scalarOutputCount;\n    if (!xnu_client_scalar_count(capacity)) return kIOReturnOverrun;\n    if (capacity && !scalarOutput) return kIOReturnBadArgument;\n    requestContent.scalarOutputCount=capacity;')
   part=part.replace('        if (replyContent.scalarOutputCount < *scalarOutputCount) *scalarOutputCount = replyContent.scalarOutputCount;\n        bcopy(&replyContent.__scalarOutput[0], scalarOutput, *scalarOutputCount * sizeof(replyContent.__scalarOutput[0]));\n        *structureOutput = OSDynamicCast(OSData, (OSObject *) replyContent.structureOutput);\n        if (replyContent.structureOutput && !*structureOutput) ret = kIOReturnBadArgument;','        if (!xnu_client_scalar_result(capacity,replyContent.scalarOutputCount)) return kIOReturnIPCError;\n        auto *output=OSDynamicCast(OSData,(OSObject *)replyContent.structureOutput);\n        if (replyContent.structureOutput && !output) return kIOReturnBadArgument;\n        if (replyContent.scalarOutputCount) __builtin_memmove(scalarOutput,replyContent.__scalarOutput,replyContent.scalarOutputCount*sizeof(uint64_t));\n        *scalarOutputCount=replyContent.scalarOutputCount;\n        *structureOutput=output;')
  assert 'bcopy(' not in part
  assert part.count('    IORPC rpc = ')==1
  part=part.replace('    IORPC rpc = ','    __builtin_memcpy(msg->content, &requestContent, sizeof(requestContent));\n    IORPC rpc = ')
  def types_for(kind):
   body=re.search(r'struct '+prefix+'_'+kind+r'_With_Content\n\{(.*?)\n\};',block,re.S).group(1)
   return [x.upper() for x in re.findall(r'mach_msg_(port|ool)_descriptor_t\s+\w+;',body)]
  types=types_for('Msg');rtypes=types_for('Rpl')
  if not oneway:
   rplcount=len(rtypes);assert rplcount in (0,1) and (not rtypes or rtypes in (['PORT'],['OOL']))
   rt='replyTypes' if rplcount else 'nullptr';rdecl='        const unsigned char replyTypes[] = {MACH_MSG_'+rtypes[0]+'_DESCRIPTOR};\n' if rplcount else ''
   marker='    if (kIOReturnSuccess == ret)\n    do {'
   assert part.count(marker)==1
   part=part.replace(marker,f'''    if (kIOReturnSuccess == ret) {{
        XnuWireView view = {{}};
{rdecl}        if (!xnu_wire_read(rpl, sizeof(buf.rpl), true, {rt}, {rplcount}, view) ||
            view.descriptorCount != {rplcount} || view.wireSize != sizeof(*rpl) ||
            view.contentOffset != __builtin_offsetof({prefix}_Rpl_With_Content, content))
            return kIOReturnIPCError;
        __builtin_memcpy(&replyContent, rpl->content, sizeof(replyContent));
    }}
'''+marker)
  s=s[:start]+part+s[end:]
  # ACTION overload with targetActionClass is the real invoker; preserve forwarding overload.
  start=s.index(c+'::'+m+'_Invoke(const IORPC _rpc,')
  if m=='AsyncCompletion': start=s.index(c+'::'+m+'_Invoke(const IORPC _rpc,',start+1)
  end=s.index('\n}',start)+2;part=s[start:end];sig=part[:part.index('{')+1]
  invoke_marker='    (*func)(' if oneway else '    ret = (*func)('
  invoke=part[part.index(invoke_marker):]
  # Preserve original dynamic cast block verbatim; only discard old structural validation.
  extra=''
  if m in ('AsyncCompletion','_ExternalMethod'):
   decls=re.findall(r'^    (?:IOMemoryDescriptor|OSAction) \* \w+;$',part,re.M)
   assert len(decls)==(1 if m=='AsyncCompletion' else 3),(m,decls)
   marker='    if (reply != NULL && rpc.replySize < sizeof(*reply)) return (kIOReturnIPCError);\n'
   extra='\n'.join(decls)+'\n'+part[part.index(marker)+len(marker):part.index(invoke_marker)]
  desc=', '.join('MACH_MSG_'+x+'_DESCRIPTOR' for x in types)
  target='!target || ' if 'OSMetaClassBase * target' in sig else ''
  replychecks='' if oneway else f'''        !rpc.reply || (reinterpret_cast<uintptr_t>(rpc.reply) % 4) ||
        rpc.replySize < sizeof({prefix}_Rpl_With_Content) ||
'''
  flag='!(view.header.flags & kIORPCMessageOneway)' if oneway else '(view.header.flags & kIORPCMessageOneway)'
  # TARGET action invokers may be reused after IOUserServer::target rewrites the ID.
  # The concrete dispatcher's switch owns method selection; preserve this original contract.
  idcheck='' if m=='AsyncCompletion' else f'view.header.msgid != {prefix}_ID || '
  new=sig+f'''
    const IORPC &rpc = _rpc;
    const unsigned char requestTypes[] = {{{desc}}};
    XnuWireView view = {{}};
    if ({target}!func || !rpc.message || (reinterpret_cast<uintptr_t>(rpc.message) % 4) ||
{replychecks}        !xnu_wire_read(rpc.message, rpc.sendSize, false, requestTypes, {len(types)}, view) ||
        view.wireSize < sizeof({prefix}_Msg_With_Content) ||
        view.contentOffset != __builtin_offsetof({prefix}_Msg_With_Content, content) ||
        view.header.objectRefs != {prefix}_Msg_ObjRefs ||
        {idcheck}{flag})
        return kIOReturnIPCError;
'''
  # Aborted has no payload arguments; no need to create a typed content view.
  if m!='CopyClientEntitlements':
   new+=f'''    const auto *message = reinterpret_cast<const {prefix}_Msg_With_Content *>(rpc.message);
    {prefix}_Msg_Content requestContent;
    __builtin_memcpy(&requestContent, message->content, sizeof(requestContent));
'''
  if not oneway:
   new+=f'''    auto *reply = reinterpret_cast<{prefix}_Rpl_With_Content *>(rpc.reply);
    {prefix}_Rpl_Content replyContent = {{}};
    kern_return_t ret;
'''
  if m=='AsyncCompletion':
   new+='    const uint32_t asyncDataCount=requestContent.asyncDataCount;\n    if (!xnu_client_scalar_count(asyncDataCount)) return kIOReturnOverrun;\n'
   extra=extra.replace('if (!action && MESSAGE_CONTENT(action))','if (!action)')
  if m=='CreateMemoryDescriptorFromClient':
   new+='    const uint32_t segmentsCount=requestContent.segmentsCount;\n    if (segmentsCount>32) return kIOReturnOverrun;\n    if (!xnu_client_ranges(requestContent.__segments,segmentsCount)) return kIOReturnBadArgument;\n'
  if m=='_ExternalMethod':
   new+='    const uint32_t scalarInputCount=requestContent.scalarInputCount, capacity=requestContent.scalarOutputCount;\n    if (!xnu_client_scalar_count(scalarInputCount) || !xnu_client_scalar_count(capacity)) return kIOReturnOverrun;\n    uint32_t scalarOutputCount=capacity;\n'
  new+=extra
  if not oneway:
   invoke=invoke.replace('reply->content.','replyContent.')
   if m=='_ExternalMethod':
    old='    if (kIOReturnSuccess != ret) return (ret);'
    invoke=invoke.replace(old,old+'\n    if (!xnu_client_scalar_result(capacity,scalarOutputCount)) return kIOReturnIPCError;\n    for (uint32_t idx=scalarOutputCount;idx<16;++idx) replyContent.__scalarOutput[idx]=0;')
   if m in ('_ExternalMethod','CopyClientEntitlements'):
    field='structureOutput' if m=='_ExternalMethod' else 'entitlements'
    invoke=invoke.replace(f'    reply->{field}__descriptor.type',f'    reply->{field}__descriptor = {{}};\n    reply->{field}__descriptor.type')
   match=re.search(r'\((\w+) \*\*\)&replyContent\.(\w+)',invoke)
   if match:
    typ,field=match.groups();new+=f'    {typ} *resultObject = nullptr;\n'
    invoke=invoke.replace(match.group(0),'&resultObject')
    invoke=invoke.replace('    replyContent.__hdr.msgid',f'    replyContent.{field} = (OSObjectRef) resultObject;\n    replyContent.__hdr.msgid',1)
    invoke=invoke.replace(f'    reply->{field}__descriptor.type',f'    reply->{field}__descriptor = {{}};\n    reply->{field}__descriptor.type')
   invoke=invoke.replace('    return (ret);\n}', '    __builtin_memcpy(reply->content, &replyContent, sizeof(replyContent));\n    return (ret);\n}')
  s=s[:start]+new+invoke+s[end:]
 s=s.replace('#define MESSAGE_CONTENT(__field) (message->content.__field)','#define MESSAGE_CONTENT(__field) (requestContent.__field)')
 assert '->content.' not in s and 'xnulinux_checked_rpc_content' not in s
 assert not re.search(r'SimpleMemberFunctionCast\(\w+::',s)
 f=out/p.name;f.write_text(s);(out/'source.patch').write_text(''.join(difflib.unified_diff(orig.splitlines(True),s.splitlines(True),fromfile=str(p),tofile=str(f))))
 o=out/(c+'.iig.cpo');t=recipe(f,o,out/'compile.d');t[1:1]=['-I'+str(d),'-I'+str(b/'iig-wire-validation-01'),'-I'+str(prior.parent)]
 rc=run(out,'compile',t);result={'exit':rc,'layout':layout,'source_sha256':hashlib.sha256(f.read_bytes()).hexdigest()}
 if rc==0:
  h=o.read_bytes();assert struct.unpack_from('<II',h)==(0xfeedfacf,0x01000007) and struct.unpack_from('<I',h,12)[0]==1
  result.update(bytes=len(h),sha256=hashlib.sha256(h).hexdigest())
  (out/'nm-global.txt').write_text(subprocess.check_output(['llvm-nm','-g',str(o)],text=True))
 (out/'RESULT.json').write_text(json.dumps(result,indent=2));print(c,{k:v for k,v in result.items() if k!='layout'})
