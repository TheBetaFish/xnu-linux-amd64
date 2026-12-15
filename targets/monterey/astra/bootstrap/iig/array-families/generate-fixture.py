# Extracted from the original IIG fixture recipe, through C++ generation.
# Run only on temporary copies through verify-fixtures.py.
from pathlib import Path
import subprocess,shlex,re
d=Path(__file__).resolve().parent;b=d.parent
parts=[];decls=[]
for c,m,first,cut in [('IOMemoryDescriptor','CreateWithMemoryDescriptors','_CopyState','    IOMemoryDescriptor *withDescriptors[32]'),('IODMACommand','PrepareForDMA','Create','    uint32_t segmentsCount=capacity;')]:
 s=(d/c/(c+'.iig.cpp')).read_text()
 decls.append(s[s.index(f'struct {c}_{first}_Msg_Content'):s.index('#if !KERNEL\nextern OSMetaClass')])
 start=s.index(f'kern_return_t\n{c}::{m}_Invoke');end=s.index(cut,start)
 # Exact preflight prefix, stop before metadata-dependent casts/handler.
 prefix=s[start:end].replace(f'{c}::{m}_Invoke(',f'preflight_{m}(',1).replace(f'        {m}_Handler func',f'        {c}::{m}_Handler func')
 parts.append('static '+prefix+'    (void)reply; (void)replyContent; (void)ret;\n    return kIOReturnSuccess;\n}\n')
f=d/'fixture.cpp'
f.write_text('#include <DriverKit/IODMACommand.h>\n#include <DriverKit/IOMemoryDescriptor.h>\n#include <DriverKit/IOReturn.h>\n#include "array-bounds.h"\n'+''.join(decls)+''.join(parts)+(d/'fixture-tail.cpp').read_text())
