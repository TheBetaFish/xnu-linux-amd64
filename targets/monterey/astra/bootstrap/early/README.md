# The first 25 XNU experiments

[Original image history](../../../../../docs/kernel-history.md) · [Link arguments and order](links.json) · [Object identities and compiler arguments](objects.json)

Use the zero-based indices in each order array to look up objects. New means the first occurrence of an object path and digest in this series. The last two columns count only newly introduced inputs. A recipe can exist without the source it requires.

The original command digests preserve a comparison point. Substitute the original build root for @EARLY@ and the historical research tree for @RESEARCH@ in argv. The working directory and earlier build dependencies must be restored separately. Treat these as records for comparison. They do not run in a new checkout.

| Image | Checkpoint | Purpose | Inputs | Compiler recipes | Local sources or deltas |
| ---: | ---: | --- | ---: | ---: | --- |
| 1 | 68 | First strict executable | 993 | 0 | See inventory |
| 2 | 74 | Legacy platform adapter | 993 | 1 | [model_dep.c.patch](sources/02/model_dep.c.patch) |
| 3 | 75 | Measured clock adapter | 993 | 1 | [tsc.c.patch](sources/03/tsc.c.patch) |
| 4 | 83 | ACPI parser candidate | 993 | 1 | [acpi.c.patch](sources/04/acpi.c.patch) |
| 5 | 89 | Scalar early console | 993 | 1 | [upstream](../../upstream) |
| 6 | 98 | Standalone typed allocation consumer | 993 | 1 | [kalloc.c.patch](sources/06/kalloc.c.patch) |
| 7 | 100 | Bounded typed-zone capacity | 993 | 1 | [kalloc.c.patch](sources/07/kalloc.c.patch) |
| 8 | 118 | ACPI PM reference | 993 | 1 | [tsc.c.patch](sources/08/tsc.c.patch) |
| 9 | 120 | Legacy UP platform personality | 993 | 2 | [KernelConfigTables.cpp.patch](sources/09/KernelConfigTables.cpp.patch), [IOPlatformExpert.cpp.patch](sources/09/IOPlatformExpert.cpp.patch) |
| 10 | 123 | BearSSL diagnostic KAT | 1000 | 8 | [IOPlatformExpert.cpp.patch](sources/10/IOPlatformExpert.cpp.patch) |
| 11 | 125 | NetBSD DRBG diagnostic KAT | 1002 | 3 | [IOPlatformExpert.cpp.patch](sources/11/IOPlatformExpert.cpp.patch), [guest-test.c](sources/11/guest-test.c) |
| 12 | 126 | Native PRNG lifecycle integration | 998 | 5 | [entropy.c.patch](sources/12/entropy.c.patch), [prng_random.c.patch](sources/12/prng_random.c.patch), [startup.c.patch](sources/12/startup.c.patch), [provider.c](sources/12/provider.c) |
| 13 | 131 | Static pthread integration | 1001 | 4 | [startup.c.patch](sources/13/startup.c.patch) |
| 14 | 132 | Mbed TLS primitive tests | 1014 | 14 | [startup.c.patch](sources/14/startup.c.patch), [guest-test.c](sources/14/guest-test.c) |
| 15 | 133 | Digest/HMAC ABI tests | 1015 | 2 | [startup.c.patch](sources/15/startup.c.patch), [digest.c](sources/15/digest.c) |
| 16 | 135 | Scalar AES ABI tests | 1022 | 8 | [startup.c.patch](sources/16/startup.c.patch), [aes-adapter.c](sources/16/aes-adapter.c), [kat.c](sources/16/kat.c) |
| 17 | 137 | GCM ABI tests | 1025 | 4 | [startup.c.patch](sources/17/startup.c.patch), [gcm-adapter.c](sources/17/gcm-adapter.c), [kat.c](sources/17/kat.c) |
| 18 | 139 | DES/TDES ABI tests | 1029 | 5 | [startup.c.patch](sources/18/startup.c.patch), [des-adapter.c](sources/18/des-adapter.c), [kat.c](sources/18/kat.c) |
| 19 | 141 | Remaining crypto candidates | 1048 | 21 | [prng_random.c.patch](sources/19/prng_random.c.patch), [startup.c.patch](sources/19/startup.c.patch), [tail-adapter.c](sources/19/tail-adapter.c), [kat.c](sources/19/kat.c) |
| 20 | 142 | Diagnostic crypto registration | 1049 | 4 | [corecrypto_aesxts.c.patch](sources/20/corecrypto_aesxts.c.patch), [startup.c.patch](sources/20/startup.c.patch), [gss_krb5_mech.c.patch](sources/20/gss_krb5_mech.c.patch), [provider.c](sources/20/provider.c) |
| 21 | 146 | Root media correction | 1049 | 1 | [IOService.cpp.patch](sources/21/IOService.cpp.patch) |
| 22 | 149 | Block I/O probe | 1049 | 1 | [vfs_subr.c.patch](sources/22/vfs_subr.c.patch) |
| 23 | 150-151 | First HFS+ root mount | 1089 | 41 | [vfs_subr.c.patch](sources/23/vfs_subr.c.patch), [hfs_vfsops.c.patch](sources/23/hfs_vfsops.c.patch), [hfs_iokit.cpp.patch](sources/23/hfs_iokit.cpp.patch) |
| 24 | 152 | Integer-only HFS regression | 1089 | 1 | [hfs_vfsops.c.patch](sources/24/hfs_vfsops.c.patch) |
| 25 | 153-154 | Named file read | 1089 | 1 | [bsd_init.c.patch](sources/25/bsd_init.c.patch) |

## Scope

The first image contributes its original link recipe and all 993 object identities. Where the same digest exists in the later R112 compile inventory, r112_matches lists the slots. A missing match means that the later checkout does not establish that object. For the first 993 objects, 950 match either a standalone slot or an R112 object by digest. The remaining 43 historical objects have no proven source match in these two sets. The original per-object commands for the first 993 are outside this capture.

For the later images, apply an individual patch with patch -p1 in a disposable copy of the upstream directory. Use the listed base digest for that file. Each delta is relative to that base, independent of the previous experiment. Compare the result with source_sha256. Project test and adapter sources are selected separately. All 132 later object records have a source, a zero-fuzz delta or a reference to the same source by hash. The five added BearSSL and NetBSD files retain their source notices. Generated includes, build products and runtime prerequisites remain separate. No original hardware data or guest payload is needed to inspect these records. None of the historical kernels was rebuilt or booted during extraction.


Run python3 -IB bootstrap/early/check.py --tree "$HOME/astra-src" from Astra after restore.py. The checker reads all 25 link orders and compares source digests without compiling or linking. Use the standalone slot when present, then r112_matches. Mapped sources use the same repo/ and tree/ prefixes as the [later kernel profiles](../../HISTORY.md).
