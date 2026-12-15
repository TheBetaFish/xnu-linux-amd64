alignas(8) static unsigned char token[8];
static kern_return_t md_handler(uint64_t,uint32_t,IOMemoryDescriptor **,IOMemoryDescriptor **) { return kIOReturnUnsupported; }
static kern_return_t dma_handler(OSMetaClassBase *,uint64_t,IOMemoryDescriptor *,uint64_t,uint64_t,uint64_t *,uint32_t *,IOAddressSegment *) { return kIOReturnUnsupported; }
extern "C" int array_tests(void);
extern "C" int array_tests(void)
{
 int n=0;
 const uint32_t counts[]={0U,1U,32U,33U,0xffffffffU};
#define CHECK(e) do { ++n; if (!(e)) return -n; } while(0)
 for(unsigned shift=0;shift<=4;shift+=4) {
  alignas(8) unsigned char a[1024]={},z[1024]={};
  auto *req=a+shift;auto *rep=z+shift;
  auto *target=reinterpret_cast<OSMetaClassBase *>(token);
  IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_With_Content m={};
  IOMemoryDescriptor_CreateWithMemoryDescriptors_Msg_Content c={};
  c.__hdr.msgid=IOMemoryDescriptor_CreateWithMemoryDescriptors_ID;c.__hdr.objectRefs=33;
  m.mach.msgh.msgh_id=kIORPCVersion190615;m.mach.msgh.msgh_size=sizeof(m);
  m.mach.msgh_body.msgh_descriptor_count=33;m.__object__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;
  for(auto &desc:m.withDescriptors__descriptor) desc.type=MACH_MSG_PORT_DESCRIPTOR;
  IORPC rpc={reinterpret_cast<IORPCMessageMach *>(reinterpret_cast<uintptr_t>(req)),reinterpret_cast<IORPCMessageMach *>(reinterpret_cast<uintptr_t>(rep)),sizeof(m),sizeof(IOMemoryDescriptor_CreateWithMemoryDescriptors_Rpl_With_Content)};
  for(uint32_t count: counts) {
   c.withDescriptorsCount=count;__builtin_memcpy(m.content,&c,sizeof(c));__builtin_memcpy(req,&m,sizeof(m));
   auto expected=count==0?kIOReturnBadArgument:count>32?kIOReturnOverrun:kIOReturnSuccess;
   CHECK(preflight_CreateWithMemoryDescriptors(rpc,md_handler)==expected);
  }
  c.withDescriptorsCount=32;__builtin_memcpy(m.content,&c,sizeof(c));
  m.withDescriptors__descriptor[31].type=MACH_MSG_OOL_DESCRIPTOR;__builtin_memcpy(req,&m,sizeof(m));
  CHECK(preflight_CreateWithMemoryDescriptors(rpc,md_handler)==kIOReturnIPCError);
  m.withDescriptors__descriptor[31].type=MACH_MSG_PORT_DESCRIPTOR;m.mach.msgh_body.msgh_descriptor_count=32;__builtin_memcpy(req,&m,sizeof(m));
  CHECK(preflight_CreateWithMemoryDescriptors(rpc,md_handler)==kIOReturnIPCError);
  m.mach.msgh_body.msgh_descriptor_count=33;__builtin_memcpy(req,&m,sizeof(m));rpc.sendSize=sizeof(m)-1;
  CHECK(preflight_CreateWithMemoryDescriptors(rpc,md_handler)==kIOReturnIPCError);
  rpc.sendSize=sizeof(m);rpc.replySize--;
  CHECK(preflight_CreateWithMemoryDescriptors(rpc,md_handler)==kIOReturnIPCError);
  IODMACommand_PrepareForDMA_Msg_With_Content dm={};IODMACommand_PrepareForDMA_Msg_Content dc={};
  dc.__hdr.msgid=IODMACommand_PrepareForDMA_ID;dc.__hdr.objectRefs=2;
  dm.mach.msgh.msgh_id=kIORPCVersion190615;dm.mach.msgh.msgh_size=sizeof(dm);dm.mach.msgh_body.msgh_descriptor_count=2;
  dm.__object__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;dm.memory__descriptor.type=MACH_MSG_PORT_DESCRIPTOR;
  rpc.sendSize=sizeof(dm);rpc.replySize=sizeof(IODMACommand_PrepareForDMA_Rpl_With_Content);
  for(uint32_t count: counts) {
   dc.segmentsCount=count;__builtin_memcpy(dm.content,&dc,sizeof(dc));__builtin_memcpy(req,&dm,sizeof(dm));
   auto expected=count==0?kIOReturnBadArgument:count>32?kIOReturnOverrun:kIOReturnSuccess;
   CHECK(preflight_PrepareForDMA(rpc,target,dma_handler)==expected);
  }
  dc.segmentsCount=32;__builtin_memcpy(dm.content,&dc,sizeof(dc));__builtin_memcpy(req,&dm,sizeof(dm));
  rpc.replySize--;CHECK(preflight_PrepareForDMA(rpc,target,dma_handler)==kIOReturnIPCError);rpc.replySize++;
  rpc.sendSize--;CHECK(preflight_PrepareForDMA(rpc,target,dma_handler)==kIOReturnIPCError);rpc.sendSize++;
  CHECK(preflight_PrepareForDMA(rpc,nullptr,dma_handler)==kIOReturnIPCError);
  CHECK(preflight_PrepareForDMA(rpc,target,nullptr)==kIOReturnIPCError);
  IOAddressSegment source[32]={},dest[34]={};
  for(uint32_t i=0;i<32;i++){source[i].address=0x123456789abcdef0ULL+i;source[i].length=0xfedcba9876543210ULL-i;}
  dest[0].address=7;dest[33].address=9;
  CHECK(xnu_array_copy(dest+1,source,32,32));
  bool same=true;for(uint32_t i=0;i<32;i++) same=same&&dest[i+1].address==source[i].address&&dest[i+1].length==source[i].length;
  CHECK(same && dest[0].address==7 && dest[33].address==9);
  CHECK(!xnu_array_copy(dest+1,source,32,33));
  CHECK(!xnu_array_copy(dest+1,source,1,2));
  CHECK(!xnu_array_copy(dest+1,source,32,0xffffffffU));
  CHECK(!xnu_array_copy(dest+1,source,0,0));
  CHECK(!xnu_array_copy(dest+1,source,33,1));
  CHECK(!xnu_array_copy(static_cast<IOAddressSegment *>(nullptr),source,32,1));
  CHECK(xnu_array_copy(dest+1,source,32,0));
  CHECK(dest[0].address==7 && dest[33].address==9 && dest[1].address==source[0].address);
  CHECK(xnu_array_copy(dest+2,dest+1,31,31));
  CHECK(dest[2].address==source[0].address && dest[32].address==source[30].address);
  CHECK(xnu_array_result(1,1) && !xnu_array_result(1,32));
  CHECK(xnu_array_result(32,0) && !xnu_array_result(0,0));
  CHECK(!xnu_array_copy(dest+1,static_cast<const IOAddressSegment *>(nullptr),32,1));
 }
#undef CHECK
 return n;
}
