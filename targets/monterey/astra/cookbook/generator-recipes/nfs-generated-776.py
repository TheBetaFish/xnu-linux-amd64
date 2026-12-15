from pathlib import Path as P
import hashlib,json,subprocess as S,shlex,os,sys
host=sys.argv[1]; root=P('/workspace/research/m2' if host=='primary' else '/workspace/research')
repo=P('/workspace/research/m1/xnu');out=root/'nfs-generated-776';out.mkdir(exist_ok=False)
pin='27b03b360a988dfd3dfdf34262bb0042026747cc'
h=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert S.check_output(['git','-C',str(repo),'rev-parse','HEAD'],text=True).strip()==pin
assert not S.check_output(['git','-C',str(repo),'status','--porcelain'])
expected={'syscall.h':'b1f1bcc6d26e5eb8c11820723063ba616fc2822177a178b69cfd3fb7307b7430','gssd_mach.h':'9826b274f70fa4bda0c0916622486a5c50e0f3dace7dfeee5ee366a4d1935de7','lockd_mach.h':'64c038365b597aac4afbe35d140725c1da9ee44244567b4cfe1063a6d67a8f7e','host_priv.h':'abe6c3cf44eba15a680200b57caee12a3a8f25a1206e87e81fb2eae806e73636'}
rows={}
def run(a,d,name,env=None):
 (d/(name+'.command')).write_text(shlex.join(a)+'\n')
 p=S.run(a,cwd=d,capture_output=True,env=env);(d/(name+'.stdout')).write_bytes(p.stdout);(d/(name+'.stderr')).write_bytes(p.stderr)
 return p
def record(name,d,rc,source):
 p=d/name;actual=h(p) if p.is_file() else None
 rows[name]={'status':'MATCH' if rc==0 and actual==expected[name] else 'HOLD','expected':expected[name],'actual':actual,'exit':rc,'source_sha256':h(source)}
d=out/'syscall';d.mkdir();master=d/'bsd.syscalls.master'
p=run(['unifdef','-URC_ENABLE_XNU_PRODUCT_INFO_FILTER',str(repo/'bsd/kern/syscalls.master')],d,'filter');assert p.returncode in (0,1);master.write_bytes(p.stdout)
assert h(master)=='b216ba0bd79748f5299c2c02b40c0fc6793a6ae3e9d3df02209ac604797be2c4'
p=run([str(repo/'bsd/kern/makesyscalls.sh'),str(master),'header'],d,'header',dict(os.environ,TARGET=str(d)));record('syscall.h',d,p.returncode,repo/'bsd/kern/syscalls.master')
migroot=P('/workspace/research/m1.5/mig-122') if host=='primary' else root/'secondary-mig-410'
d=out/'host_priv';d.mkdir();defs=repo/'osfmk/mach/host_priv.defs'
if host=='primary':
 a=shlex.split((migroot/'preprocess/primary-release-kernel-private/logs/host_priv.command').read_text())
 a=[x.replace('@ORIGINAL_ROOT@','/workspace') for x in a]
else:
 a=shlex.split((migroot/'fresh-preprocess/mach_vm.preprocess.command').read_text());a[-1]=str(defs)
assert a[-1]==str(defs)
p=run(a,d,'preprocess');(d/'input.defs').write_bytes(p.stdout)
if p.returncode==0:
 p=run([str(migroot/'prefix/bin/mig'),'-arch','x86_64','-novouchers','-server','/dev/null','-user','/dev/null','-header','host_priv.h',str(d/'input.defs')],d,'mig',dict(os.environ,MIGCOM=str(migroot/'prefix/bin/migcom'),MIGCC='clang'))
record('host_priv.h',d,p.returncode,defs)
flags=json.loads("[\"-arch\",\"x86_64\",\"-novouchers\",\"-DAPPLE\",\"-DKERNEL\",\"-DKERNEL_PRIVATE\",\"-DXNU_KERNEL_PRIVATE\",\"-DPRIVATE\",\"-D__MACHO__=1\",\"-Dvolatile=__volatile\",\"-DXNU_KERN_EVENT_DATA_IS_VLA\",\"-DCURRENT_MACHINE_CONFIG_LC=none\",\"-Dx86_64\",\"-DX86_64\",\"-D__X86_64__\",\"-DLP64\",\"-DPAGE_SIZE_FIXED\",\"-DPLATFORM_MacOSX\",\"-DXNU_TARGET_OS_OSX\",\"-DKERNEL_BASE_OFFSET=0xfffffff007004000\",\"-mmacosx-version-min=12.5\",\"-DINET\",\"-DMACH\",\"-DVLAN\",\"-DBOND\",\"-DIF_FAKE\",\"-DAH_ALL_CRYPTO\",\"-DPF\",\"-DPFLOG\",\"-DDUMMYNET\",\"-DTRAFFIC_MGT\",\"-DMULTICAST\",\"-DICMP_BANDLIM\",\"-DIFNET_INPUT_SANITY_CHK\",\"-DMULTIPATH\",\"-DMPTCP\",\"-DSYSV_SEM\",\"-DSYSV_MSG\",\"-DSYSV_SHM\",\"-DPSYNCH\",\"-DFLOW_DIVERT\",\"-DNECP\",\"-DCONTENT_FILTER\",\"-DREMOTE_VIF\",\"-DSKYWALK\",\"-DCONFIG_NEXUS_USER_PIPE\",\"-DCONFIG_NEXUS_KERNEL_PIPE\",\"-DCONFIG_NEXUS_MONITOR\",\"-DCONFIG_NEXUS_FLOWSWITCH\",\"-DCONFIG_NEXUS_NETIF\",\"-DOLD_SEMWAIT_SIGNAL\",\"-DSOCKETS\",\"-DSENDFILE\",\"-DNETWORKING\",\"-DCONFIG_FSE\",\"-DCONFIG_IMAGEBOOT\",\"-DCONFIG_MBUF_JUMBO\",\"-DCONFIG_IMAGEBOOT_CHUNKLIST\",\"-DCONFIG_WORKQUEUE\",\"-DFIFO\",\"-DFDESC\",\"-DDEVFS\",\"-DNULLFS\",\"-DBINDFS\",\"-DFS_COMPRESSION\",\"-DCONFIG_DEV_KMEM\",\"-DQUOTA\",\"-DNAMEDSTREAMS\",\"-DCONFIG_APPLEDOUBLE\",\"-DCONFIG_VOLFS\",\"-DCONFIG_IMGSRC_ACCESS\",\"-DCONFIG_TRIGGERS\",\"-DCONFIG_EXT_RESOLVER\",\"-DCONFIG_SEARCHFS\",\"-DCONFIG_MNT_SUID\",\"-DCONFIG_MNT_ROOTSNAP\",\"-DCONFIG_ROSV_STARTUP\",\"-DCONFIG_FIRMLINKS\",\"-DCONFIG_MOUNT_VM\",\"-DCONFIG_MOUNT_PREBOOTRECOVERY\",\"-DCONFIG_DATALESS_FILES\",\"-DCONFIG_BASESYSTEMROOT\",\"-DCONFIG_UNION_MOUNTS\",\"-DNFSCLIENT\",\"-DNFSSERVER\",\"-DCONFIG_NFS_GSS\",\"-DCONFIG_NFS4\",\"-DCONFIG_NETBOOT\",\"-DIPSEC\",\"-DIPSEC_ESP\",\"-DCRYPTO_SHA2\",\"-DCONFIG_IMG4\",\"-DZLIB\",\"-DIF_BRIDGE\",\"-DCONFIG_KN_HASHSIZE=64\",\"-DCONFIG_VNODES=263168\",\"-DCONFIG_NC_HASH=4096\",\"-DCONFIG_VFS_NAMES=4096\",\"-DCONFIG_MAX_CLUSTERS=8\",\"-DCONFIG_MIN_NBUF=256\",\"-DCONFIG_MIN_NIOBUF=128\",\"-DCONFIG_NMBCLUSTERS=((1024 * 512) / MCLBYTES)\",\"-DCONFIG_TCBHASHSIZE=4096\",\"-DCONFIG_ICMP_BANDLIM=250\",\"-DCONFIG_AIO_MAX=90\",\"-DCONFIG_AIO_PROCESS_MAX=16\",\"-DCONFIG_AIO_THREAD_COUNT=4\",\"-DCONFIG_MAXVIFS=32\",\"-DCONFIG_MFCTBLSIZ=256\",\"-DCONFIG_MSG_BSIZE_REL=131072\",\"-DCONFIG_MSG_BSIZE_DEV=131072\",\"-DCONFIG_MSG_BSIZE=CONFIG_MSG_BSIZE_REL\",\"-DCONFIG_IPC_TABLE_ENTRIES_STEPS=256\",\"-DCONFIG_IPC_KERNEL_MAP_SIZE=64\",\"-DCONFIG_VSPRINTF\",\"-DCONFIG_DYNAMIC_CODE_SIGNING\",\"-DCONFIG_CODE_DECRYPTION\",\"-DCONFIG_PROTECT\",\"-DCONFIG_KEYPAGE_WP\",\"-DCONFIG_MEMORYSTATUS\",\"-DCONFIG_PHYS_WRITE_ACCT\",\"-DVM_PRESSURE_EVENTS\",\"-DCONFIG_BACKGROUND_QUEUE\",\"-DCONFIG_IOSCHED\",\"-DCONFIG_TELEMETRY\",\"-DCONFIG_PROC_UUID_POLICY\",\"-DCONFIG_COREDUMP\",\"-DIOKITCPP\",\"-DIOKITSTATS\",\"-DCONFIG_SLEEP\",\"-DCONFIG_MAX_THREADS=500\",\"-DLIBKERNCPP\",\"-DCONFIG_BLOCKS\",\"-DCONFIG_KEC_FIPS\",\"-DCONFIG_KEXT_BASEMENT\",\"-DCONFIG_PERSONAS\",\"-DCONFIG_MACF\",\"-DCONFIG_MACF_SOCKET_SUBSET\",\"-DCONFIG_AUDIT\",\"-DCONFIG_ARCADE\",\"-DCONFIG_SETUID\",\"-DCONFIG_KAS_INFO\",\"-DMACH_LOCKFREE_SPACE\",\"-DCONFIG_ZLEAKS\",\"-DCONFIG_VOUCHER_DEPRECATED\",\"-DKPERF\",\"-DKPC\",\"-DPGO\",\"-DMACH_BSD\",\"-DIOKIT\",\"-DCONFIG_THREAD_MAX=2560\",\"-DCONFIG_TASK_MAX=1024\",\"-DCONFIG_ZONE_MAP_MIN=120586240\",\"-DCONFIG_ZLEAK_ALLOCATION_MAP_NUM=16384\",\"-DCONFIG_ZLEAK_TRACE_MAP_NUM=8192\",\"-DCONFIG_SCHED_TRADITIONAL\",\"-DCONFIG_SCHED_MULTIQ\",\"-DCONFIG_SCHED_TIMESHARE_CORE\",\"-DCONFIG_SCHED_SFI\",\"-DCONFIG_GZALLOC\",\"-DCONFIG_PROB_GZALLOC\",\"-DCONFIG_KDP_INTERACTIVE_DEBUGGING\",\"-DCONFIG_KDP_COREDUMP_ENCRYPTION\",\"-DCONFIG_TASKWATCH\",\"-DCONFIG_USER_NOTIFICATION\",\"-DCONFIG_ATM\",\"-DCONFIG_COALITIONS\",\"-DCONFIG_SYSDIAGNOSE\",\"-DCONFIG_CSR\",\"-DSERIAL_CONSOLE\",\"-DVIDEO_CONSOLE\",\"-DCONFIG_REQUIRES_U32_MUNGING\",\"-DCOPYOUT_SHIM\",\"-DCONFIG_MACH_BRIDGE_SEND_TIME\",\"-DCONFIG_32BIT_TELEMETRY\",\"-DCONFIG_SERVICE_PORT_INFO\",\"-DCONFIG_DELAY_IDLE_SLEEP\",\"-DCONFIG_PROC_UDATA_STORAGE\",\"-DPAL_I386\",\"-DCONFIG_MCA\",\"-DCONFIG_VMX\",\"-DCONFIG_MTRR\",\"-DCONFIG_MACF_LAZY_VNODE_LABELS\",\"-DHYPERVISOR\",\"-DCONFIG_MACH_APPROXIMATE_TIME\",\"-DMACH_KERNEL_PRIVATE\",\"-DKERNEL_USER=1\",\"-maxonstack\",\"1024\"]")
for group in ('gssd','lockd'):
 n=group+'_mach';d=out/n;d.mkdir();defs=repo/'osfmk'/group/(n+'.defs')
 incs=['-I'+str(repo/x) for x in ('EXTERNAL_HEADERS','osfmk','bsd','pexpert','libkern','iokit','','libsyscall','libsyscall/mach')]
 compiler=P('/workspace/research/toolchain/install-llvm-x86_64/bin/clang') if host=='primary' else P('/workspace/research/secondary-clang24-418/install/bin/clang')
 if not compiler.is_file(): compiler=P('/usr/bin/clang')
 p=run([str(migroot/'prefix/bin/mig'),*flags,*incs,'-user','/dev/null','-header',n+'.h','-server','/dev/null','-sheader','/dev/null',str(defs)],d,'mig',dict(os.environ,MIGCOM=str(migroot/'prefix/bin/migcom'),MIGCC=str(compiler)))
 record(n+'.h',d,p.returncode,defs)
result={'pin':pin,'rows':rows,'scope':'Original kernel-profile declaration generation; no runtime or license qualification.','status':'PASS' if all(x['status']=='MATCH' for x in rows.values()) else 'HOLD'}
(out/'RESULT.json').write_text(json.dumps(result,sort_keys=True,indent=2)+'\n');print(json.dumps(result,indent=2));print(h(out/'RESULT.json'))
