# Extracted from the original IIG fixture recipe, through C++ generation.
# Run only on temporary copies through verify-fixtures.py.
from pathlib import Path
import shlex,subprocess,re
d=Path(__file__).resolve().parent;b=d.parent;p=d/'IOUserClient'
s=(p/'IOUserClient.iig.cpp').read_text()
block=s[s.index('struct IOUserClient_AsyncCompletion_Msg_Content'):s.index('#if !KERNEL\nextern OSMetaClass')]
parts=[]
for m in ('CreateMemoryDescriptorFromClient','CopyClientEntitlements','_ExternalMethod','AsyncCompletion'):
 start=s.index('kern_return_t\nIOUserClient::'+m+'_Invoke')
 if m=='AsyncCompletion':start=s.index('kern_return_t\nIOUserClient::'+m+'_Invoke',start+1)
 end=s.index('\n}',start)+2
 q=s[start:end]
 if m in ('_ExternalMethod','AsyncCompletion'):
  cut='    uint32_t scalarOutputCount=capacity;' if m=='_ExternalMethod' else '    OSAction * action;'
  q=q[:q.index(cut)].replace('IOUserClient::'+m+'_Invoke','preflight'+m).replace(m+'_Handler func','IOUserClient::'+m+'_Handler func')
  if m=='_ExternalMethod':q+='    (void)reply; (void)replyContent; (void)ret;\n'
  else:q+='    (void)targetActionClass;\n'
  q='static '+q+'    return kIOReturnSuccess;\n}'
 parts.append(q)
f=d/'fixture.cpp';f.write_text('#include <DriverKit/IOUserClient.h>\n#include <DriverKit/IOReturn.h>\n#include "client-bounds.h"\n'+block+'\n#define MESSAGE_CONTENT(__field) (requestContent.__field)\n'+'\n'.join(parts)+'\n'+(d/'fixture-tail.cpp').read_text())
