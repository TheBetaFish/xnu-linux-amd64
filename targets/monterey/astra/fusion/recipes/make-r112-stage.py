#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Derive an R112 owner stage from the reviewed URET owner stage (Visv5leu).

Claude (Anthropic) candidate recipe. Input: the generated, GPT-reviewed
claude-20261214-uret-integration/recipes/uret-owner-stage.py (86103077...),
which produced build.Visv5leu. Exact counted substitutions and blocks pinned
by their full SHA-256 only; any drift refuses.

Two separately reviewable change sets of one candidate:
  cleanup  Linux worker console (exec/cpu.c), controller, init, GRUB and the
           KVM evidence path. XNU, binding and loader headers are the
           verified Visv5leu ones (950dcd93, nx-binding.json); no relink.
  waits    cleanup plus the relinked XNU with both IOKit wait changes
           (r112-xnu-link.py, r112-binding.py) and its regenerated headers.

Run from fusion-kext; for `waits` after r112-xnu-link.py and r112-binding.py:
  python3 -IB claude-20261214-r112-integration/recipes/make-r112-stage.py SET \
      claude-20261214-uret-integration/recipes/uret-owner-stage.py \
      claude-20261214-r112-integration/recipes/r112-SET-owner-stage.py
The profile is chosen later, once, by `r112-SET-owner-stage.py prepare PROFILE`.
"""
import hashlib
import json
import re
import runpy
import sys
from pathlib import Path

PIN = '86103077818d044a7c6161da4a38c8756fe053a52c74eb743a46246d696e7ce0'
NAME = 'claude-20261214-r112-integration'
CAND = Path(__file__).resolve().parents[1]
GUARD = runpy.run_path(str(Path(__file__).with_name('r112_guard.py')))
GUARD['require_checks']()
PARENT_FW = '950dcd930ab2bdf3f0128639bfda8d7bc61b4a51e9d65a4e457024ae5942adb7'
PARENT_BINDING = '46789cab43e2d3fb8a49c46a5120000947b19929f616ef5583f4a9addf17ed3e'
SETS = ('cleanup', 'waits')
BLOCKS = {
    '#!/usr/bin/python3': '68d037fc8b882d6375494ecbe70146a1020dfce01ea9f9a13043b493ea387c21',
    'def build_script():': '2507a29f9dc08c816ba924c8a1229f170160e715c3970d3540b3a78e3d029a4e',
    'def prepare(check_lock=True):': 'e884d6bc2b948e65392a9fc6c3af1eb081f00bd61a80f909785077192be95e8e',
    'def terminal(e):': '22b68a44ef9d1ea3bdd94ac319a5072bb915335d1954c24552d748ebd2b1fc87',
    'def runtime_pair(api,e,build_runtime):': 'd14ba315cc06ac2886f8afd360f0d7854a1036b0524aafca496fbc6ebabd8a91',
}
ENDS = {
    '#!/usr/bin/python3': 'def require(',
    'def build_script():': 'ENTRY=f',
    'def prepare(check_lock=True):': 'def boot_evidence(',
    'def terminal(e):': "    require(replacements.keys()<=parent['files'].keys(),'unexpected parent payload')",
    'def runtime_pair(api,e,build_runtime):': 'def pack(e,receipt):',
}


def fail(message):
    raise SystemExit(str(message))


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def sub(text, old, new, count):
    if text.count(old) != count:
        fail(f'expected {count} x {old!r}, found {text.count(old)}')
    return text.replace(old, new)


def block(text, start, new):
    i = text.index(start)
    j = text.index(ENDS[start], i)
    if text.count(start) != 1 or hashlib.sha256(text[i:j].encode()).hexdigest() != BLOCKS[start]:
        fail(f'unexpected block at {start!r}')
    return text[:i] + new + text[j:]


def receipts(change_set):
    """XNU identity of the change set, from receipts checked for staleness."""
    if change_set == 'cleanup':
        nb = CAND.parent / 'claude-20261214-pmap-integration/components'
        if sha(nb / 'nx-binding.json') != PARENT_BINDING or sha(nb / 'nx-kernel-x86_64.unstripped') != PARENT_FW:
            fail('the verified Visv5leu XNU and binding are required unchanged')
        return PARENT_FW, PARENT_BINDING
    comp = CAND / 'components'
    verify = json.loads((comp / 'r112-link-verify.json').read_bytes())
    binding = json.loads((comp / 'r112-binding.json').read_bytes())
    GUARD['fresh_relink'](verify, CAND, CAND / 'recipes')
    for name, digest in (binding.get('recipes') or {}).items():
        if sha(CAND / 'recipes' / name) != digest:
            fail(f'stale binding: {name} changed after binding')
    if sorted(binding.get('recipes') or {}) != ['r112-binding.py', 'r112_guard.py']:
        fail('binding receipt does not bind its recipe')
    if not (binding['parent'] == verify['parent'] == PARENT_FW and
            binding['kernel'] == verify['candidate'] == sha(comp / 'r112-kernel-x86_64.unstripped') and
            binding['inputs']['r112-link-verify.json'] == sha(comp / 'r112-link-verify.json')):
        fail('R112 relink and binding receipts disagree')
    return binding['kernel'], sha(comp / 'r112-binding.json')


HEADER = '''#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Build and boot the R112 @SET@ candidate on the Visv5leu inputs.

Claude (Anthropic) candidate recipe, derived by make-r112-stage.py from the
reviewed claude-20261214-uret-integration/recipes/uret-owner-stage.py
(86103077...), which produced build.Visv5leu.
  cleanup  worker console path (exec/cpu.c), controller, init, GRUB, KVM
           evidence; Visv5leu XNU 950dcd93 and nx-binding.json reused.
  waits    cleanup plus the relinked XNU (both IOKit waits) and its headers.
The profile is chosen once: `prepare PROFILE`; production is refused before
anything is written. Rollback keeps the two-layer format: the pinned
Og6GwoE2.tar base plus one cumulative compact delta of the current
canonical out (Visv5leu).
"""
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import stat
import subprocess
import sys
import tarfile

SET = '@SET@'
CAND = Path(__file__).resolve().parents[1]
HERE = CAND.parent                      # fusion-kext
WS = HERE.parents[3]
OWNER = HERE / 'owner'
RECIPES = HERE / 'recipes'
C = OWNER / 'components'                # retained component link outputs
PMAP = HERE / 'claude-20261214-pmap-integration'   # Visv5leu XNU, binding, headers
URET = HERE / 'claude-20261214-uret-integration'   # Visv5leu owner scripts (sources)
NB = PMAP / 'components'
B = CAND / 'components'                 # R112 relink and binding outputs (waits)
OWN = CAND / 'recipes'
GUARD = runpy.run_path(str(OWN / 'r112_guard.py'))
PROFILES = runpy.run_path(str(OWN / 'r112_profile.py'))
GUARD['require_checks']()
XB, XP = (NB, 'nx-') if SET == 'cleanup' else (B, 'r112-')   # XNU bundle of this set
STAGE = CAND / ('stage-' + SET)
BUILDS = OWNER / 'evidence/owner-linux'
PARENT = BUILDS / 'build.Visv5leu'
OUT = WS / 'FUSION-NOVA/testing/kbuild-shared-runtime/p01/cloud/run/out'
FIRM = XB / (XP + 'kernel-x86_64.unstripped')
FW_KEY = 'lib/firmware/xnu/kernel-x86_64.macho'
RELEASE = '7.3.5-lqx2-p01-dev'
CPU = 'drivers/fki/x86_64/exec/'
NAME = CAND.name
SOURCES = {'terminal.py': CAND / 'controller/terminal.py', 'console.py': CAND / 'controller/console.py',
           'init': CAND / 'boot/init'}
CONTROLLER = {'opt/xnulinux/terminal.py': STAGE / 'controller/terminal.py',
              'opt/xnulinux/console.py': STAGE / 'controller/console.py'}
INIT = STAGE / 'boot/init'              # stamped by prepare
GRUB = CAND / 'boot/grub.cfg'
WORKER = CAND / 'linux' / CPU / 'cpu.c'
CHANGED = (CPU + 'cpu.c',) + (() if SET == 'cleanup' else (CPU + 'bsp_identity.h', CPU + 'xnu_vector_input.h'))
PARENT_TREE = 'ed77b37bdaa402adf2bc49adcf58fa0497c744d50b068db6b372b4a630712414'
PARENT_ISO = '6516816cd311ce97e70939990f3246462b47670ba564c2173a607bbe9cd2146a'
PARENT_FW = '950dcd930ab2bdf3f0128639bfda8d7bc61b4a51e9d65a4e457024ae5942adb7'
PARENT_BINDING = '46789cab43e2d3fb8a49c46a5120000947b19929f616ef5583f4a9addf17ed3e'
PARENT_WORKER = 'cedb1a9a4d6d2d7f'      # prefix of the Visv5leu exec/cpu.c digest
NEW_FW = '@NEW_FW@'
BINDING = '@BINDING@'
ROLLBACK_BASE = BUILDS / 'build.UQFNb8Sa/Og6GwoE2.tar'
ROLLBACK_BASE_SHA = '04dfc410df3bbacb62e66839ad906722551b6f828679c1397fa908f4a3763cd0'

PHYSMAP = 0xffffff8000000000             # XNU_BOOT_PHYSMAP (xnu_boot.c)

def macho_span(path):
    """Lowest and highest VM address of the loaded segments (LC_SEGMENT_64)."""
    import struct
    data=Path(path).read_bytes()
    magic,_,_,_,ncmds,_,_,_=struct.unpack_from('<IiiIIIII',data,0)
    require(magic==0xfeedfacf,'not a 64-bit Mach-O')
    at,low,high=32,None,0
    for _ in range(ncmds):
        cmd,size=struct.unpack_from('<II',data,at)
        if cmd==0x19:
            name=data[at+8:at+24].rstrip(b'\\0')
            vmaddr,vmsize=struct.unpack_from('<QQ',data,at+24)
            if vmsize and name!=b'__PAGEZERO':
                low=vmaddr if low is None else min(low,vmaddr)
                high=max(high,vmaddr+vmsize)
        at+=size
    require(low is not None,'no segments')
    return low,high

def expectations(image,mapfile,placement,source):
    """xnu_boot.c: args_offset = page_up(vmhigh - PHYSMAP) (= kend - slide);
    ksize = tables_end - (vmlow - PHYSMAP). The binding's placement record
    (layout.c on the bound image) must agree on _vstart and args."""
    vstart=re.findall(r'^(0x[0-9A-Fa-f]+)\\s+0x[0-9A-Fa-f]+\\s+\\[\\s*\\d+\\]\\s+_vstart$',Path(mapfile).read_text(errors='replace'),re.M)
    require(len(vstart)==1,'_vstart in the link map')
    m=re.search(r'native (0x[0-9a-f]+) .* args (0x[0-9a-f]+) tables \\[(0x[0-9a-f]+),(0x[0-9a-f]+)\\)',placement)
    require(m,'placement record')
    native,args,tables_end=int(m[1],16),int(m[2],16),int(m[4],16)
    low,high=macho_span(image)
    page=lambda v:(v+0xfff)&~0xfff
    require(int(vstart[0],16)==native,'link map _vstart differs from the placement record')
    require(page(high-PHYSMAP)==args,'args offset differs from the Mach-O segments')
    require(tables_end>args and low>PHYSMAP,'placement bounds')
    return dict(vstart_unslid=native,args_offset=args,tables_end=tables_end,hib_offset=low-PHYSMAP,
                ksize=tables_end-(low-PHYSMAP),source=source)

def profile():
    """The one profile recorded by prepare."""
    return PROFILES['select'](read(STAGE / 'selection.json')['profile'])

'''

SCRIPTS = '''def build_script():
    s=source('uret-owner-build.sh','93a5495416b06c6989e4d6408e224304b1c9b0782283bd2176b96126f1ba7ec1')
    s=sub(s,'# Owner incremental build for the XNUURET1 RFLAGS candidate on build.ecKZAjlb (claude-20261214-uret-integration).',
          f'# Owner incremental build for the R112 {SET} candidate ({profile()}) on build.Visv5leu ({NAME}).',1)
    case='    drivers/fki/x86_64/exec/cpu.c)\\n      cp "$next/'+NAME+'/linux/$rel" "$dst"\\n'
    if SET=='waits':
        # The regenerated worker headers come from the R112 binding bundle.
        case+='    ;;\\n    drivers/fki/x86_64/exec/bsp_identity.h|drivers/fki/x86_64/exec/xnu_vector_input.h)\\n      cp "$bundle/r112-${rel##*/}" "$dst"\\n'
    s=sub(s,\'\'\'    arch/x86/kernel/fki_cpu.c)
      cp "$next/claude-20261214-uret-integration/overlay/$rel" "$dst"
\'\'\',case,1)
    s=derived(s,[('claude-20261214-uret-integration/stage',f'{NAME}/stage-{SET}',2),
                 ('claude-20261214-uret-integration',NAME,2),('uret-owner-',f'r112-{SET}-owner-',2),
                 ('  obj=arch/x86/kernel/fki_cpu.o\\n','  obj=drivers/fki/x86_64/exec/cpu.o\\n',1),
                 ('ecKZAjlb','Visv5leu',6)])
    if SET=='waits':
        s=derived(s,[('bundle=$next/claude-20261214-pmap-integration/components',f'bundle=$next/{NAME}/components',1),
                     ('nx-xnu_owned_input.h','r112-xnu_owned_input.h',1),('nx-xnu_vector_input.h','r112-xnu_vector_input.h',1),
                     ('nx-binding.json','r112-binding.json',1),('nx-xnu.o','r112-xnu.o',1)])
        return clean(s,'ecKZAjlb','uret-owner-','claude-20261214-uret-integration','claude-20261214-pmap-integration','nx-')
    return clean(s,'ecKZAjlb','uret-owner-','claude-20261214-uret-integration','arch/x86/kernel/fki_cpu.c)')

def media_script():
    s=source('uret-owner-media.sh','b4eae1ab37aae6e1203c8bd2f2d3599c64a5b450c00620e75c97a01f8b7d1619')
    s=derived(s,[('build.ecKZAjlb/media','build.Visv5leu/media',1),('claude-20261214-uret-integration',NAME,2),
                 ('uret-owner-',f'r112-{SET}-owner-',2),
                 ('5577e22266252fbd2b680bc1c0311522f0136ab9c6109d1313fceca5a64fd412',PARENT_ISO,1)])
    return clean(s,'ecKZAjlb','uret-owner-','claude-20261214-uret-integration','5577e222')

def boot_script():
    s=source('uret-owner-kvm.sh','e86259cc26fb071facccb4cbf05627853883bc609f897a2e4e0cbd81fdd8c97c')
    t=f'"$astra/{NAME}/tools'
    s=derived(s,[('claude-20261214-uret-integration/stage',f'{NAME}/stage-{SET}',3),
                 ('"$astra/recipes/og6-range.py" "$astra/pmap-6891/receipt.py"',
                  f'{t}/receipt.py" {t}/ttybridge.py" {t}/tty-timeline.py" "$astra/{NAME}/stage-{SET}/expect.json"',1),
                 ('claude-20261214-uret-integration',NAME,1),('uret-owner-kvm.sh',f'r112-{SET}-owner-kvm.sh',1),
                 ('cmp "$media/readback/boot/grub/grub.cfg" "$pkg/boot/grub.cfg"',
                  f'cmp "$media/readback/boot/grub/grub.cfg" "$astra/{NAME}/boot/grub.cfg"',1),
                 # ttyS0 is the user terminal, ttyS1 the Linux kernel log; the bridge reads both (FIFO
                 # klog.out), writes kernel.log and timestamps every chunk on the host.
                 ('     -chardev "stdio,id=tty,signal=on,logfile=$run/serial.log,logappend=off" -serial chardev:tty\\n',
                  '     -chardev "stdio,id=tty,signal=on,logfile=$run/serial.log,logappend=off" -serial chardev:tty\\n'
                  '     -chardev "pipe,id=klog,path=$run/klog" -serial chardev:klog\\n',1),
                 # The outer 210 s guard is unchanged; the bridge only relays and timestamps.
                 ('timeout --foreground --kill-after=5s 210s "${cmd[@]}" 2>"$run/qemu.err" || code=$?',
                  f'python3 -IB {t}/ttybridge.py" --probe --kernel "$run/klog" "$run" -- timeout --foreground --kill-after=5s 210s "${{cmd[@]}}" 2>"$run/qemu.err" || code=$?',1),
                 ('python3 -IB "$astra/pmap-6891/receipt.py" "$run/serial.log" >"$run/range.json" 2>"$run/range.err" || echo "Check range.err and serial.log" >&2',
                  f'python3 -IB {t}/receipt.py" "$run/kernel.log" "$run/serial.log" "$astra/{NAME}/stage-{SET}/expect.json" >"$run/range.json" 2>"$run/range.err" || echo "Check range.err, kernel.log and serial.log" >&2\\n'
                  f'python3 -IB {t}/tty-timeline.py" "$run" >"$run/timeline.json" 2>"$run/timeline.err" || echo "Check timeline.err" >&2',1),
                 ('    files=(argv inputs.sha256 qemu.version started finished qemu.err qemu.rc range.json range.err)\\n    if [[ -f serial.log ]]; then files+=(serial.log); fi\\n',
                  '    files=(argv inputs.sha256 qemu.version started finished qemu.err qemu.rc range.json range.err timeline.json timeline.err)\\n'
                  '    for f in serial.log kernel.log tty.timed probe.json; do if [[ -f $f ]]; then files+=("$f"); fi; done\\n',1),
                 ('if [[ -s "$run/serial.log" ]]; then\\n    grep -aE \\'fki: (view rejected |resume |first failure |failed worker |BSP stop |XNU debugger|XNU panic)\\' "$run/serial.log" || true\\nfi',
                  'if [[ -s "$run/kernel.log" ]]; then\\n    grep -aE \\'fki: (view rejected |resume |first failure |failed worker |BSP stop |XNU debugger|XNU panic|console: )\\' "$run/kernel.log" || true\\nfi',1),
                 ("echo 'GRUB -> Linux -> FKI -> 950dcd93. When the highlighted XNULINUX Nova entry appears, press Enter once. Wait for dsh$'",
                  f"echo 'GRUB -> Linux -> FKI -> {NEW_FW[:8]}. When the highlighted XNU Fusion entry appears, press Enter once.'",1),
                 ("echo 'Try id, cat /motd, echo FKI-OK and exit. Ctrl-] requests stop. Ctrl-C ends QEMU.'",
                  "echo 'Wait for automatic echo and a second dsh$ prompt. Pause one second. Enter status, id, pwd, ls /bin, cat /motd and exit separately, each followed by Enter. After DP361 session ended status 0, press Ctrl-] once to request stop. Wait for the controller result before Ctrl-C ends QEMU.'",1)])
    if SET=='waits':
        s=derived(s,[('expected_kernel='+PARENT_FW,'expected_kernel='+NEW_FW,1),
                     ('claude-20261214-pmap-integration/components',f'{NAME}/components',2),
                     ('nx-kernel-x86_64.unstripped','r112-kernel-x86_64.unstripped',1),('nx-xnu.o','r112-xnu.o',1)])
        return clean(s,'uret-owner-','claude-20261214-uret-integration','claude-20261214-pmap-integration','950dcd93','nx-','og6-range','pmap-6891')
    return clean(s,'uret-owner-','claude-20261214-uret-integration','og6-range','pmap-6891','XNULINUX Nova')

'''

PREPARE = '''def prepare(selected, check_lock=True):
    selected=PROFILES['select'](selected)        # production refuses here, before any write
    if check_lock:
        require_lock()
    require(sha(PARENT/'tree.sha256')==PARENT_TREE,'wrong overlay parent')
    require(sha(PARENT/'xnu.o')==read(NB/'nx-binding.json')['outputs']['xnu.o'],'parent loader')
    require(sha(PARENT/'private'/FW_KEY)==PARENT_FW,'parent firmware')
    require(sha(NB/'nx-binding.json')==PARENT_BINDING,'parent binding')
    require(sha(XB/(XP+'binding.json'))==BINDING,'binding receipt of this set')
    binding=read(XB/(XP+'binding.json'))
    require(sha(FIRM)==binding['kernel']==NEW_FW,'XNU of this set')
    products=[]
    if SET=='waits':
        verify=read(B/'r112-link-verify.json')
        GUARD['fresh_relink'](verify,CAND,OWN)
        require(NEW_FW!=PARENT_FW and binding['parent']==verify['parent']==PARENT_FW and verify['candidate']==NEW_FW,'R112 relink')
        require(verify['undefined_symbols']==[] and verify['segment_protections_preserved'],'R112 relink receipt')
        require(verify.get('profile')==selected,'the relink was made for another profile')
        require(sha(B/'r112-link-verify.json')==binding['inputs']['r112-link-verify.json'],'relink receipt binding')
        require(binding['inputs']['nx-binding.json']==PARENT_BINDING,'binding parent')
        for n,h in binding['recipes'].items():
            require(sha(OWN/n)==h,'stale binding recipe '+n)
        products+=[B/'r112-link-verify.json',NB/'nx-binding.json']
        products+=[CAND/'xnu'/n for n in ('bsd_init.c','IOStartIOKit.cpp','IOPlatformExpert.cpp','IOKitBSDInit.cpp','IOService.cpp','BeringiaPlatform.cpp')]
        products+=[OWNER/'src/loader/xnu-ko/xnu_boot.c',OWN/'r112-xnu-link.py',OWN/'r112-binding.py']
    else:
        require(NEW_FW==PARENT_FW,'cleanup reuses the verified Visv5leu XNU')
    STAGE.mkdir(exist_ok=True)
    for name in ('bsp_identity.h','xnu_owned_input.h','xnu_vector_input.h','xnu.o','xnu_loader.o'):
        p=XB/(XP+name)
        require(sha(p)==binding['outputs'][name],p)
        products.append(p)
    tree=manifest(PARENT/'tree.sha256')
    linux=manifest(PARENT/'linux-inputs.sha256')
    loader=manifest(PARENT/'loader-inputs.sha256')
    require(tree[CPU+'cpu.c']==linux[CPU+'cpu.c'] and tree[CPU+'cpu.c'].startswith(PARENT_WORKER),'parent worker source')
    tree[CPU+'cpu.c']=linux[CPU+'cpu.c']=sha(WORKER)
    for name in ('bsp_identity.h','xnu_vector_input.h'):
        path=CPU+name
        require(path in tree and path in linux and tree[path]==linux[path]==sha(NB/('nx-'+name)),path)
        tree[path]=linux[path]=sha(XB/(XP+name))
    for name in ('xnu_vector_input.h','xnu_owned_input.h'):
        require(loader.get('xnu-ko/'+name)==sha(NB/('nx-'+name)),name)
        loader['xnu-ko/'+name]=sha(XB/(XP+name))
    for name,m in [('tree.sha256',tree),('linux-inputs.sha256',linux),('loader-inputs.sha256',loader)]:
        save(STAGE/name,lines(m))
    old_tree=manifest(PARENT/'tree.sha256')
    modified=[r for r,h in tree.items() if old_tree[r]!=h]
    require(CPU+'cpu.c' in modified and set(modified)<=set(CHANGED),'unexpected tree changes')
    if SET=='waits':
        require(CPU+'xnu_vector_input.h' in modified,'the new image changes the vector header')
    # Controller and init, stamped with the selected profile (single source).
    parent=read(PARENT/'terminal.json')
    console=SOURCES['console.py'].read_bytes()
    term=PROFILES['stamp_controller'](SOURCES['terminal.py'].read_bytes(),selected,hashlib.sha256(console).hexdigest())
    PROFILES['check_args'](term,parent['bootargs'])
    init=PROFILES['stamp_init'](SOURCES['init'].read_bytes(),term)
    for path,data in ((CONTROLLER['opt/xnulinux/terminal.py'],term),(CONTROLLER['opt/xnulinux/console.py'],console),(INIT,init)):
        path.parent.mkdir(exist_ok=True)
        save(path,data)
        products.append(path)
    for name,src in CONTROLLER.items():
        require(name in parent['files'] and sha(src)!=parent['files'][name],name)
    # Expected loader values for the range receipt, derived from the bound
    # artifacts, never from a log: the link map (pinned by the binding), the
    # binding's placement record and the Mach-O segments.
    mapfile=(B/'r112-map.txt') if SET=='waits' else (NB/'nx-map.txt')
    require(sha(mapfile)==binding['inputs']['map.txt'],'link map is not the bound one')
    save_json(STAGE/'expect.json',expectations(FIRM,mapfile,binding['placement'],source=str(mapfile.relative_to(HERE))))
    products+=[mapfile,STAGE/'expect.json']
    sel=dict(base=PARENT_TREE,tree=sha(STAGE/'tree.sha256'),monterey=sha(FIRM),profile=selected,set=SET,
             modified=modified)
    save_json(STAGE/'selection.json',sel)
    for name,data in [('build',build_script()),('media',media_script()),('kvm',boot_script())]:
        path=OWN/(f'r112-{SET}-owner-'+name+'.sh')
        save(path,data)
        subprocess.run(['bash','-n',str(path)],check=True)
        products.append(path)
    entry=CAND/f'owner-{SET}.sh'
    save(entry,ENTRY)
    subprocess.run(['bash','-n',str(entry)],check=True)
    pins={
        'image.SHA256':'80d213786b1a5fda7d84483442b657e961cf9a37da5e5adf45ad106474fa9242',
        'recompiled.SHA256':'8dbaffe4f46d8a2b6bce2dcb6b6c74d85d24eea0a225c18a3175a499b8ba1cb6',
        'module.SHA256':'7f94d3b1864898ea73f4b57dcd989d9e3814b073af9d97a689827862d910e7b2',
        'terminal.SHA256':'b0110594fdefc54187c7b46b5ba1ee7e54e30a52003f76047a4d00be72c8f7a3',
        'owner-boot.sha256':'bd6286401d753036a93a687ca7e56beb21044f0ea2a65493b08a01393179c73e',
    }
    for name,pin in pins.items():
        require(sha(PARENT/name)==pin,name)
        products.append(PARENT/name)
    products += [entry,Path(__file__).resolve(),FIRM,XB/(XP+'binding.json'),GRUB,WORKER,
                 OWN/'r112_guard.py',OWN/'r112_profile.py',OWN/'make-r112-stage.py',*SOURCES.values(),
                 CAND/'tools/ttybridge.py',CAND/'tools/receipt.py',CAND/'tools/tty-timeline.py',
                 URET/'recipes/uret-owner-build.sh',URET/'recipes/uret-owner-media.sh',URET/'recipes/uret-owner-kvm.sh']
    products += [STAGE/name for name in ('tree.sha256','linux-inputs.sha256','loader-inputs.sha256','selection.json')]
    save(STAGE/'inputs.sha256',lines({str(p.relative_to(HERE)):sha(p) for p in dict.fromkeys(products)}))
    print('Candidate ready for read-only owner preflight.',SET,selected,sha(FIRM),sel['tree'])

'''

TERMINAL = '''def terminal(e):
    require_lock()
    fw=sha(FIRM)
    binding=read(XB/(XP+'binding.json'))
    require(sha(XB/(XP+'binding.json'))==BINDING and fw==binding['kernel']==NEW_FW and sha(e/'xnu.o')==binding['outputs']['xnu.o'], 'loader identity')
    module=(e/'xnu.ko').read_bytes()
    require(module.count(bytes.fromhex(fw))==1,'module firmware identity')
    if SET=='waits':
        require(bytes.fromhex(PARENT_FW) not in module,'stale parent firmware identity in module')
    require(sha(e/'Module.symvers')==sha(OUT/'Module.symvers'),'target module exports')
    hdr=(XB/(XP+'xnu_vector_input.h')).read_text()
    rx=[bytes(int(k,16) for k in re.findall('0x[0-9a-f]+',line.split('{ ')[-1])) for line in hdr.splitlines() if line.startswith('\\t{ ') and line.count(',')>=31]
    require(len(rx)==binding['rx_spans'] and all(len(x)==32 for x in rx),'RX identities')
    for exe in (OUT/(CPU+'cpu.o'),OUT/'vmlinux'):
        data=exe.read_bytes()
        require(all(x in data for x in rx),f'missing RX identity in {exe}')
    parent=read(PARENT/'terminal.json')
    def build_id(p):
        notes=subprocess.check_output(['readelf','-n',p],text=True)
        ids=re.findall(r'Build ID:\\s*([0-9a-f]{40})\\b',notes)
        require(len(ids)==1,p)
        return ids[0]
    terms=dict(parent)
    terms.update(provider_tree=sha(e/'tree.sha256'),monterey_sha256=fw,linux_build_id=build_id(OUT/'vmlinux'),xnu_module_build_id=build_id(e/'xnu.ko'),profile=profile(),change_set=SET)
    # The worker change always changes Linux. The module changes with the
    # relinked XNU; with the parent XNU it may be identical.
    require(terms['linux_build_id']!=parent['linux_build_id'],'Linux identity did not change')
    if SET=='waits':
        require(terms['xnu_module_build_id']!=parent['xnu_module_build_id'],'module identity did not change')
    require(terms['release']==RELEASE and terms['bootargs']=='rd=md0 serial=3' and terms['direct']=='HOLD' and not terms['runtime'],'parent configuration')
    PROFILES['check_args'](CONTROLLER['opt/xnulinux/terminal.py'].read_bytes(),terms['bootargs'])
    replacements={'boot/vmlinuz-'+RELEASE:OUT/'arch/x86/boot/bzImage','lib/modules/'+RELEASE+'/extra/xnu.ko':e/'xnu.ko',**CONTROLLER}
    if SET=='waits':
        replacements[FW_KEY]=FIRM
'''

RUNTIME = '''def runtime_pair(api,e,build_runtime):
    old=PARENT/'media'
    require(sha(old/'readback/boot/runtime.cpio.gz')=='f270999e7a1a1bdaa8a095cf863eb0941e6ffc76212178410cd7b30ca52d6286','parent runtime archive')
    require(sha(old/'runtime.cpio.gz.json')=='63ea86a8b814b5d860fed10ba04bd7bb9ac2e387ccd28d13e162b35bbdb0ed64','parent runtime members')
    prev=gzip.decompress((old/'readback/boot/runtime.cpio.gz').read_bytes())
    old_members=read(old/'runtime.cpio.gz.json')
    old_meta=api['check'](prev,old_members)
    firmware=e/'private'/FW_KEY
    require(old_members[FW_KEY]['sha256']==PARENT_FW and sha(firmware)==sha(FIRM),'firmware selection')
    replace={n:e/'private'/n for n in CONTROLLER}
    if SET=='waits':
        replace[FW_KEY]=firmware
    for name,src in CONTROLLER.items():
        require(sha(e/'private'/name)==sha(src),name)
    members={k:dict(v) for k,v in old_members.items()}
    for name,src in replace.items():
        require(name in members,name)
        members[name]['sha256']=sha(src)
    m=e/'media'
    if build_runtime:
        # Same newc entries, order, modes and inodes; only the replaced
        # bodies and their sizes change. Offsets move by multiples of 4.
        out=bytearray()
        at=0
        done=set()
        while True:
            header=prev[at:at+110]
            size=int(header[54:62],16)
            length=int(header[94:102],16)
            name=prev[at+110:at+109+length].decode()
            body=(at+110+length+3)&~3
            after=(body+size+3)&~3
            if name=='TRAILER!!!':
                out+=prev[at:]
                break
            if name in replace:
                data=replace[name].read_bytes()
                out+=header[:54]+f'{len(data):08x}'.encode()+header[62:]+prev[at+110:body]+data
                out+=bytes((-len(out))%4)
                done.add(name)
            else:
                out+=prev[at:after]
            at=after
        require(done==set(replace),'runtime members')
        updated=bytes(out)+bytes((-len(out))%512)
        require(api['check'](updated,members)==old_meta,'runtime layout')
        save(m/'stage/boot/runtime.cpio.gz',gzip.compress(updated,compresslevel=3,mtime=0))
        save_json(m/'runtime.cpio.gz.json',members)
    else:
        data=gzip.decompress((m/'readback/boot/runtime.cpio.gz').read_bytes())
        require(api['check'](data,members)==old_meta,'runtime readback')

'''

LOCK = ("""def require_lock():
    require(os.path.samefile('/proc/self/fd/9', WS/'.xnulinux-storage.lock'),'workspace lock required')
""", """def require_lock():
    # fd 9 must be the workspace lock and held exclusively (flock), not just open.
    GUARD['require_lock'](9, WS/'.xnulinux-storage.lock')
""")


def derive(s, change_set, new_fw, binding_sha):
    s = block(s, '#!/usr/bin/python3', HEADER.replace('@SET@', change_set).replace('@NEW_FW@', new_fw)
              .replace('@BINDING@', binding_sha))
    s = sub(s, "    p=NESTED/'recipes'/name\n", "    p=URET/'recipes'/name\n", 1)
    s = sub(s, LOCK[0], LOCK[1], 1)
    s = block(s, 'def build_script():', SCRIPTS)
    s = sub(s, '$c/recipes/uret-owner-', f'$c/recipes/r112-{change_set}-owner-', 5)
    s = sub(s, 'tag=$(cat $c/stage/owner-build)', f'tag=$(cat $c/stage-{change_set}/owner-build)', 1)
    s = block(s, 'def prepare(check_lock=True):', PREPARE)
    s = block(s, 'def terminal(e):', TERMINAL)
    s = block(s, 'def runtime_pair(api,e,build_runtime):', RUNTIME)
    s = sub(s, "OWNER/'boot/init'", 'INIT', 2)
    s = sub(s, "def pack(e,receipt):\n    require_lock()\n",
            "def pack(e,receipt):\n    require_lock()\n"
            "    # Every staged input, the candidate init and GRUB, the generator and the applied recipes,\n"
            "    # checked again under the lock immediately before packing.\n"
            "    subprocess.run(['sha256sum','--quiet','--strict','-c',str(STAGE/'inputs.sha256')],cwd=HERE,check=True)\n"
            "    require(profile()=='development','only the development profile has a userspace')\n", 1)
    s = sub(s, """    for name in ('early-microcode.cpio','grub/grub.cfg'):
        src=PARENT/'media/readback/boot'/name
        shutil.copyfile(src,boot/name)
""", """    shutil.copyfile(PARENT/'media/readback/boot/early-microcode.cpio',boot/'early-microcode.cpio')
    shutil.copyfile(GRUB,boot/'grub/grub.cfg')
""", 1)
    s = sub(s, "    require(sha(boot/'grub/grub.cfg')==sha(OWNER/'boot/grub.cfg'),'GRUB configuration')",
            "    require(sha(boot/'grub/grub.cfg')==sha(GRUB) and profile()=='development','GRUB configuration')", 1)
    s = sub(s, "    if sys.argv[1:] in ([],['prepare']): prepare()",
            "    if len(sys.argv)==3 and sys.argv[1]=='prepare': prepare(sys.argv[2])", 1)
    i, j = s.index('def rollback('), s.index('def pack_api(')
    s = s[:i] + sub(s[i:j], 'ecKZAjlb', 'Visv5leu', 8) + s[j:]
    tail = s[s.index('ENTRY=f'):]
    for word in ('ecKZAjlb', 'NESTED', 'uret-rflags', '$c/recipes/uret-owner-', "OWNER/'boot/init'",
                 'nx-kernel', '5577e222', "OWNER/'boot/grub.cfg'", '/stage/'):
        if word in tail:
            fail(f'stale reference {word}')
    if re.search(r"(?<![A-Za-z])B/'nx-", tail):       # the parent bundle is NB, never B
        fail('stale reference to the parent bundle')
    return s


def main():
    if len(sys.argv) != 4 or sys.argv[1] not in SETS:
        fail(__doc__)
    change_set, src, dst = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
    if dst.name != f'r112-{change_set}-owner-stage.py':
        fail(f'the {change_set} stage must be named r112-{change_set}-owner-stage.py')
    data = src.read_bytes()
    if hashlib.sha256(data).hexdigest() != PIN:
        fail(f'{src}: not the reviewed URET owner stage')
    new_fw, binding_sha = receipts(change_set)
    out = derive(data.decode(), change_set, new_fw, binding_sha).encode()
    compile(out, str(dst), 'exec')
    if dst.exists():
        if dst.read_bytes() != out:
            fail(f'conflicting file: {dst}')
    else:
        with dst.open('xb') as f:
            f.write(out)
    print(dst, hashlib.sha256(out).hexdigest())


if __name__ == '__main__':
    main()
