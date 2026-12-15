alignas(8) static unsigned char token[8];
static int calls;
static kern_return_t ranges_handler(OSMetaClassBase *,uint64_t opt,uint32_t n,const IOAddressSegment *r,IOMemoryDescriptor **out) {
 ++calls;
 if (opt!=0xabcdef0123456789ULL || n!=32 || reinterpret_cast<uintptr_t>(r)%8 || r[31].address!=0x10000001fULL || r[31].length!=0x100000001ULL) return kIOReturnBadArgument;
 *out=reinterpret_cast<IOMemoryDescriptor *>(token);return kIOReturnSuccess;
}
static kern_return_t ent_handler(OSMetaClassBase *,OSDictionary **out) {
 ++calls;*out=reinterpret_cast<OSDictionary *>(token);return kIOReturnSuccess;
}
static void async_handler(OSMetaClassBase *,OSAction *,IOReturn,const unsigned long long *,uint32_t) {}
static kern_return_t ext_handler(OSMetaClassBase *,uint64_t,const unsigned long long *,uint32_t,OSData *,IOMemoryDescriptor *,unsigned long long *,uint32_t *,uint64_t,OSData **,IOMemoryDescriptor *,OSAction *) {return kIOReturnUnsupported;}
extern "C" int client_tests(void);
extern "C" int client_tests(void) {
 int n=0;
#define CHECK(e) do { ++n; if (!(e)) return -n; } while(0)
 for(unsigned shift=0;shift<=4;shift+=4) {
  alignas(8) unsigned char a[1024]={},z[1024]={};auto *req=a+shift;auto *rep=z+shift;
  auto *target=reinterpret_cast<OSMetaClassBase *>(token);
  IOUserClient_CreateMemoryDescriptorFromClient_Msg_With_Content m={};IOUserClient_CreateMemoryDescriptorFromClient_Msg_Content c={};
  c.__hdr.msgid=IOUserClient_CreateMemoryDescriptorFromClient_ID;c.__hdr.objectRefs=1;c.segmentsCount=32;c.memoryDescriptorCreateOptions=0xabcdef0123456789ULL;
  for(uint32_t i=0;i<32;i++){c.__segments[i].address=0x100000000ULL+i;c.__segments[i].length=0x100000001ULL;}
  m.mach.msgh.msgh_id=kIORPCVersion190615;m.mach.msgh.msgh_size=sizeof(m);m.mach.msgh_body.msgh_descriptor_count=1;m.__object__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;
  __builtin_memcpy(m.content,&c,sizeof(c));__builtin_memcpy(req,&m,sizeof(m));
  IORPC rpc={reinterpret_cast<IORPCMessageMach *>(reinterpret_cast<uintptr_t>(req)),reinterpret_cast<IORPCMessageMach *>(reinterpret_cast<uintptr_t>(rep)),sizeof(m),84};
  int before=calls;XnuWireView v={};
  CHECK(IOUserClient::CreateMemoryDescriptorFromClient_Invoke(rpc,target,ranges_handler)==kIOReturnSuccess && calls==before+1);
  CHECK(xnu_wire_read(rep,84,true,nullptr,0,v)&&v.header.objectRefs==1);
  before=calls;const uint32_t counts[]={0,33,0xffffffffU};
  for(auto count:counts){c.segmentsCount=count;__builtin_memcpy(m.content,&c,sizeof(c));__builtin_memcpy(req,&m,sizeof(m));CHECK(IOUserClient::CreateMemoryDescriptorFromClient_Invoke(rpc,target,ranges_handler)==(count?kIOReturnOverrun:kIOReturnBadArgument)&&calls==before);}
  c.segmentsCount=32;c.__segments[0].address=~0ULL;__builtin_memcpy(m.content,&c,sizeof(c));__builtin_memcpy(req,&m,sizeof(m));
  CHECK(IOUserClient::CreateMemoryDescriptorFromClient_Invoke(rpc,target,ranges_handler)==kIOReturnBadArgument&&calls==before);
  c.__segments[0].address=0;c.__segments[0].length=~0ULL;__builtin_memcpy(m.content,&c,sizeof(c));__builtin_memcpy(req,&m,sizeof(m));
  CHECK(IOUserClient::CreateMemoryDescriptorFromClient_Invoke(rpc,target,ranges_handler)==kIOReturnBadArgument&&calls==before);
  IOUserClient_CopyClientEntitlements_Msg_With_Content em={};IOUserClient_CopyClientEntitlements_Msg_Content ec={};
  ec.__hdr.msgid=IOUserClient_CopyClientEntitlements_ID;ec.__hdr.objectRefs=1;em.mach.msgh.msgh_id=kIORPCVersion190615;em.mach.msgh.msgh_size=sizeof(em);em.mach.msgh_body.msgh_descriptor_count=1;em.__object__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;
  __builtin_memcpy(em.content,&ec,sizeof(ec));__builtin_memcpy(req,&em,sizeof(em));rpc.sendSize=sizeof(em);
  CHECK(IOUserClient::CopyClientEntitlements_Invoke(rpc,target,ent_handler)==kIOReturnSuccess&&calls==before+1);
  const unsigned char ool[]={MACH_MSG_OOL_DESCRIPTOR};
  CHECK(xnu_wire_read(rep,84,true,ool,1,v)&&v.header.msgid==IOUserClient_CopyClientEntitlements_ID);
  IOUserClient_CopyClientEntitlements_Rpl_With_Content er;IOUserClient_CopyClientEntitlements_Rpl_Content erc;
  __builtin_memcpy(&er,rep,sizeof(er));__builtin_memcpy(&erc,er.content,sizeof(erc));
  CHECK(erc.entitlements==reinterpret_cast<OSDictionary *>(token));
  CHECK(er.entitlements__descriptor.size==0&&er.entitlements__descriptor.copy==MACH_MSG_VIRTUAL_COPY);
  IOUserClient__ExternalMethod_Msg_With_Content xm={};IOUserClient__ExternalMethod_Msg_Content xc={};
  xc.__hdr.msgid=IOUserClient__ExternalMethod_ID;xc.__hdr.objectRefs=5;xm.mach.msgh.msgh_id=kIORPCVersion190615;xm.mach.msgh.msgh_size=sizeof(xm);xm.mach.msgh_body.msgh_descriptor_count=5;
  xm.__object__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;xm.structureInput__descriptor.type=MACH_MSG_OOL_DESCRIPTOR;xm.structureInputDescriptor__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;xm.structureOutputDescriptor__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;xm.completion__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;
  rpc.sendSize=sizeof(xm);rpc.replySize=228;const uint32_t sc[]={0,16,17,0xffffffffU};
  for(auto count:sc){xc.scalarInputCount=count;xc.scalarOutputCount=count;__builtin_memcpy(xm.content,&xc,sizeof(xc));__builtin_memcpy(req,&xm,sizeof(xm));CHECK(preflight_ExternalMethod(rpc,target,ext_handler)==(count<=16?kIOReturnSuccess:kIOReturnOverrun));}
  xc.scalarInputCount=16;xc.scalarOutputCount=17;__builtin_memcpy(xm.content,&xc,sizeof(xc));__builtin_memcpy(req,&xm,sizeof(xm));
  CHECK(preflight_ExternalMethod(rpc,target,ext_handler)==kIOReturnOverrun);
  xc.scalarOutputCount=16;xm.structureInput__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;__builtin_memcpy(xm.content,&xc,sizeof(xc));__builtin_memcpy(req,&xm,sizeof(xm));
  CHECK(preflight_ExternalMethod(rpc,target,ext_handler)==kIOReturnIPCError);
  IOUserClient_AsyncCompletion_Msg_With_Content am={};IOUserClient_AsyncCompletion_Msg_Content ac={};
  ac.__hdr.msgid=IOUserClient_KernelCompletion_ID;ac.__hdr.objectRefs=2;ac.__hdr.flags=kIORPCMessageOneway;am.mach.msgh.msgh_id=kIORPCVersion190615;am.mach.msgh.msgh_size=sizeof(am);am.mach.msgh_body.msgh_descriptor_count=2;am.__object__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;am.action__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;
  rpc.sendSize=sizeof(am);rpc.reply=nullptr;rpc.replySize=0;
  for(auto count:sc){ac.asyncDataCount=count;__builtin_memcpy(am.content,&ac,sizeof(ac));__builtin_memcpy(req,&am,sizeof(am));CHECK(preflightAsyncCompletion(rpc,target,async_handler,nullptr)==(count<=16?kIOReturnSuccess:kIOReturnOverrun));}
  ac.asyncDataCount=0;ac.__hdr.flags=0;__builtin_memcpy(am.content,&ac,sizeof(ac));__builtin_memcpy(req,&am,sizeof(am));
  CHECK(preflightAsyncCompletion(rpc,target,async_handler,nullptr)==kIOReturnIPCError);
  CHECK(xnu_client_scalar_result(0,0));
  CHECK(xnu_client_scalar_result(16,16));
  CHECK(!xnu_client_scalar_result(1,2));
  CHECK(!xnu_client_scalar_result(16,17));
  CHECK(!xnu_client_scalar_result(17,1));
  CHECK(!xnu_client_scalar_result(16,0xffffffffU));
  CHECK(!xnu_client_ranges(nullptr,1));
  IOAddressSegment one={0,0};CHECK(xnu_client_ranges(&one,1));
 }
#undef CHECK
 return n;
}
