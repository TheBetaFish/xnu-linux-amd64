#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Owner-side 21G83 inventory. No extraction or copying from a Tahoe tree."""
import os, runpy, struct, subprocess, sys, zlib
from pathlib import Path
here=Path(__file__).resolve().parents[1]
p=runpy.run_path(str(here/'controller/platform.py'))
dmg,_,fd,_=p['verify_recovery'](Path(sys.argv[1]))
try:
    m=p['build_map'](fd)
    kind,n,packed=struct.unpack_from('<III',m,8)
    if kind!=0x80000005: raise RuntimeError('first 21G83 extent')
    data=zlib.decompress(os.pread(fd,packed,p['BUILD_21G83']['first_physical']))
    h=data[1024:1536]
    block,blocks,free=struct.unpack_from('>III',h,40)
    if len(data)!=n or h[:4]!=b'H+\0\4' or block*blocks!=p['BUILD_21G83']['hfs_bytes'] or free>blocks:
        raise RuntimeError('invalid HFS+ volume')
    print('Verified 21G83 chunklist, map and HFS+ header. Free bytes',block*free)
    lines=subprocess.check_output(['7z','l','-ba','--',str(dmg)],text=True).splitlines()
    listing={line.split('macOS Base System/',1)[1]:line.split()[2] for line in lines if 'macOS Base System/' in line}
    for name in ('private','private/var/db','private/var/run','private/var/root','private/var/tmp',
                 'Library','Users','System/Volumes/Data','System/Installation/CDIS/Recovery Springboard.app',
                 'System/Applications/Utilities/Terminal.app','System/Applications/Utilities/Disk Utility.app'):
        if not listing.get(name,'').startswith('D'): raise RuntimeError(name)
    for name in ('sbin/launchd','System/Library/LaunchDaemons/com.apple.WindowServer.plist',
                 'System/Library/LaunchDaemons/com.apple.recoveryosd.plist','usr/libexec/init_data_protection'):
        if name not in listing: raise RuntimeError(name)
    print('Original layout, launchd, WindowServer job, Recovery Springboard, Terminal, Disk Utility present')
    print('Templates/Data listed:', 'System/Library/Templates/Data' in listing, 'usr/libexec/seputil listed:', 'usr/libexec/seputil' in listing)
finally:
    os.close(fd)
