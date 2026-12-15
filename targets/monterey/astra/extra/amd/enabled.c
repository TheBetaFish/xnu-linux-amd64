/* SPDX-License-Identifier: BSD-2-Clause */
#include "enabled.h"
enum xnul_xstate_status
xnul_xstate_enabled(xnul_read_cpuid rd,xnul_read_xcr0 rx,void *ctx,unsigned hosted,struct xnul_xstate_enabled *out)
{
 if(!out||!rx)return XNUL_XSTATE_INVALID;
 struct xnul_xstate_plan p;
 enum xnul_xstate_status st=xnul_xstate_probe(rd,ctx,hosted,&p);
 if(st!=XNUL_XSTATE_OK)return st;
 struct xnul_xstate_enabled q={0};
 q.osxsave=p.osxsave;q.host_owned=hosted;
 if(!p.osxsave){*out=q;return XNUL_XSTATE_OK;}
 if(!rx(ctx,&q.xcr0))return XNUL_XSTATE_READ;
 uint64_t supported=((uint64_t)p.leaf0[3]<<32)|p.leaf0[0];
 if((q.xcr0&~supported)||(q.xcr0&~0x21fULL)||!(q.xcr0&1)||
    ((q.xcr0&4)&&!(q.xcr0&2))||
    ((q.xcr0&0x18)!=0&&(q.xcr0&0x18)!=0x18))return XNUL_XSTATE_LAYOUT;
 uint32_t size=576;
 if(q.xcr0&4)size=p.standard_avx_size;
 if(q.xcr0&0x18){
  for(unsigned i=3;i<=4;i++){
   struct xnul_regs r;
   if(!rd(ctx,13,i,&r))return XNUL_XSTATE_READ;
   if(r.a!=64||r.b<size||r.b>UINT32_MAX-r.a||(r.c&1))return XNUL_XSTATE_LAYOUT;
   size=r.b+r.a;
  }
 }
 if(q.xcr0&0x200){
  struct xnul_regs r;
  if(!rd(ctx,13,9,&r))return XNUL_XSTATE_READ;
  if(r.a!=8||r.b<size||r.b>UINT32_MAX-r.a||(r.c&1))return XNUL_XSTATE_LAYOUT;
  size=r.b+r.a;
 }
 if(size!=p.leaf0[1])return XNUL_XSTATE_LAYOUT;
 q.standard_size=size;q.valid=1;
 q.xnu_avx_layout_match=q.xcr0==7&&size==832;
 *out=q;return XNUL_XSTATE_OK;
}
