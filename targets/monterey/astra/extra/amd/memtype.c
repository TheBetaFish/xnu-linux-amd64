/* SPDX-License-Identifier: BSD-2-Clause */
#include "memtype.h"
static int valid_type(unsigned t){return t==0||t==1||t==4||t==5||t==6;}
enum xnul_mem_status
xnul_mem_probe(xnul_read_cpuid read,void *ctx,enum xnul_mem_owner owner,struct xnul_mem_caps *out)
{
 struct xnul_mem_caps p={0};struct xnul_regs r;
 if(!read||!out||(owner!=XNUL_MEM_STANDALONE&&owner!=XNUL_MEM_LINUX))return XNUL_MEM_INVALID;
 p.owner=owner;
 if(!read(ctx,0,0,&r))return XNUL_MEM_READ;
 if(r.a<1||r.a>=0x80000000u)return XNUL_MEM_INVALID;
 if(r.b==0x756e6547&&r.d==0x49656e69&&r.c==0x6c65746e)p.vendor=XNUL_INTEL;
 else if(r.b==0x68747541&&r.d==0x69746e65&&r.c==0x444d4163)p.vendor=XNUL_AMD;
 else return XNUL_MEM_UNSUPPORTED;
 if(!read(ctx,1,0,&r))return XNUL_MEM_READ;
 p.pat=(r.d>>16)&1;p.mtrr=(r.d>>12)&1;
 if(!read(ctx,0x80000000,0,&r))return XNUL_MEM_READ;
 p.max_ext=r.a;
 if(p.max_ext<0x80000008u)return XNUL_MEM_UNSUPPORTED;
 if(!read(ctx,0x80000008,0,&r))return XNUL_MEM_READ;
 p.phys_bits=r.a&255;p.linear_bits=(r.a>>8)&255;
 if(p.phys_bits<32||p.phys_bits>52||(p.linear_bits!=48&&p.linear_bits!=57))return XNUL_MEM_INVALID;
 *out=p;return XNUL_MEM_OK;
}
enum xnul_mem_status xnul_pat_decode(uint64_t raw,struct xnul_pat_view *out)
{
 if(!out)return XNUL_MEM_INVALID;
 struct xnul_pat_view v;
 for(unsigned i=0;i<8;i++){
  unsigned t=(raw>>(8*i))&255;
  if(!valid_type(t)&&t!=XNUL_UCM)return XNUL_MEM_INVALID;
  v.type[i]=(uint8_t)t;
 }
 *out=v;return XNUL_MEM_OK;
}
enum xnul_mem_status xnul_pat_index(const struct xnul_pat_view *p,enum xnul_mem_type type,uint32_t *out)
{
 if(!p||!out||(!valid_type(type)&&type!=XNUL_UCM))return XNUL_MEM_INVALID;
 for(unsigned i=0;i<8;i++)if(!valid_type(p->type[i])&&p->type[i]!=XNUL_UCM)return XNUL_MEM_INVALID;
 for(unsigned i=0;i<8;i++)if(p->type[i]==type){*out=i;return XNUL_MEM_OK;}
 return XNUL_MEM_UNSUPPORTED;
}
enum xnul_mem_status xnul_pat_bits(unsigned index,unsigned shift,uint64_t *out)
{
 if(!out||index>7||(shift!=12&&shift!=21&&shift!=30))return XNUL_MEM_INVALID;
 *out=((uint64_t)(index&3)<<3)|((uint64_t)(index>>2)<<(shift==12?7:12));
 return XNUL_MEM_OK;
}
enum xnul_mem_status xnul_mtrr_decode(const struct xnul_mem_caps *c,uint64_t base,uint64_t mask,int wc,struct xnul_mtrr_range *out)
{
 if(!c||!out||c->phys_bits<32||c->phys_bits>52||(wc!=0&&wc!=1))return XNUL_MEM_INVALID;
 if(!c->mtrr)return XNUL_MEM_UNSUPPORTED;
 struct xnul_mtrr_range r={0};
 if(!(mask&0x800)){*out=r;return XNUL_MEM_OK;}
 uint64_t phys=(1ULL<<c->phys_bits)-1,addr=phys&~0xfffULL;
 if((base&~(addr|0xffULL))||(mask&~(addr|0x800ULL)))return XNUL_MEM_INVALID;
 r.type=base&255;
 if(!valid_type(r.type)||(r.type==XNUL_WC&&!wc))return XNUL_MEM_INVALID;
 r.base=base&addr;r.length=((~mask)&addr)+0x1000;
 if(r.length&(r.length-1)||r.base&(r.length-1)||r.base>phys-r.length+1)return XNUL_MEM_INVALID;
 r.valid=1;*out=r;return XNUL_MEM_OK;
}
