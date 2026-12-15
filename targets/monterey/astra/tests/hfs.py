#!/usr/bin/python3
# Test only the actual changed copy statements against guard bytes, not a guest.
from pathlib import Path
import subprocess, tempfile
content=Path(__import__('sys').argv[1]).read_text()
lines=[x.strip() for x in content.splitlines() if x.strip().startswith('bcopy(') and 'ca_finderinfo' in x]
if len(lines)!=10: raise SystemExit('unexpected Finder copy set')
source='''
#include <assert.h>
#include <string.h>
#include <stdint.h>
struct record { uint8_t guard[11], userInfo[16], finderInfo[16], tail[13]; };
struct cat_attr { uint8_t guard[7], ca_finderinfo[32], tail[5]; };
#define bcopy(s,d,n) do { assert((n)==16); assert(__builtin_object_size(d,1)>=(n)); memmove(d,s,n); } while(0)
int main(void) {
 for(unsigned i=0;i<256;i++){
  struct cat_attr in,expected,*attrp=&in;
  memset(&in,0x77,sizeof in);
  for(unsigned j=0;j<32;j++) in.ca_finderinfo[j]=(i+j*19)&255;
  expected=in;
  struct record rec,*dir=&rec,*file=&rec;
  struct {struct record hfsPlusFolder,hfsPlusFile;} catalog,*crp=&catalog;
'''
for index,item in enumerate(('rec','rec','catalog.hfsPlusFolder','catalog.hfsPlusFile')):
    source+='memset(&catalog,0x55,sizeof catalog);memset(&rec,0x55,sizeof rec);\n'
    source+='\n'.join(lines[index*2:index*2+2])+'\n'
    source+='''{struct record *crp=&'''+item+''';
    for(int j=0;j<11;j++)assert(crp->guard[j]==0x55);
    for(int j=0;j<13;j++)assert(crp->tail[j]==0x55);
    assert(!memcmp(crp->userInfo,expected.ca_finderinfo,16));
    assert(!memcmp(crp->finderInfo,expected.ca_finderinfo+16,16));
    memset(in.ca_finderinfo,0,32);
    '''+'\n'.join(lines[8:])+'''
    assert(!memcmp(&in,&expected,sizeof in));}
    '''
source+='}}'
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'fields'
    subprocess.run(['clang','-std=c11','-O2','-Wall','-Werror','-x','c','-','-o',exe],input=source,text=True,check=True)
    subprocess.run([exe],check=True)
print('PASS: 1024 isolated field round trips, both halves and guard bytes')
