/*
 * Copyright (c) 1998-2012 Apple Inc. All rights reserved.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_START@
 *
 * This file contains Original Code and/or Modifications of Original Code
 * as defined in and that are subject to the Apple Public Source License
 * Version 2.0 (the 'License'). You may not use this file except in
 * compliance with the License. The rights granted to you under the License
 * may not be used to create, or enable the creation or redistribution of,
 * unlawful or unlicensed copies of an Apple operating system, or to
 * circumvent, violate, or enable the circumvention or violation of, any
 * terms of an Apple operating system software license agreement.
 *
 * Please obtain a copy of the License at
 * http://www.opensource.apple.com/apsl/ and read it before using this file.
 *
 * The Original Code and all software distributed under the License are
 * distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
 * EXPRESS OR IMPLIED, AND APPLE HEREBY DISCLAIMS ALL SUCH WARRANTIES,
 * INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR NON-INFRINGEMENT.
 * Please see the License for the specific language governing rights and
 * limitations under the License.
 *
 * @APPLE_OSREFERENCE_LICENSE_HEADER_END@
 */
/*
 * NOTICE: This file was modified by SPARTA, Inc. in 2005 to introduce
 * support for mandatory and extensible security protections.  This notice
 * is included in support of clause 2.2 (b) of the Apple Public License,
 * Version 2.0.
 */

const char * gIOKernelConfigTables =
    "("
#if defined(__x86_64__)
    /* BERINGIA (XNULINUX): the hosted platform expert; its probe accepts only a hosted kernel, so no model name */
    "   {"
    "     'IOClass'         = BeringiaPlatform;"
    "     'IOProviderClass' = IOPlatformExpertDevice;"
    "     'IOProbeScore'    = 1000:32;"
    "   },"
    "   {"
    "     'IOClass'         = XNULegacyPlatform;"
    "     'IOProviderClass' = IOPlatformExpertDevice;"
    "     'IOProbeScore'    = 1000:32;"
    "   },"
    /* XNULINUX R112 drivers (Claude, 2026-12-14). Resident IOStorageFamily
     * a944358b, IONetworkingFamily 01cb0c42 and AFK XnuDisk/XnuEthernet are
     * linked into the MH_EXECUTE (no kext collection is admitted), so their
     * original Info.plist personalities are published here, unchanged except
     * that CFBundleIdentifier is omitted: the classes live in the kernel. */
    "   {"
    "     'IOClass'         = IOMediaBSDClient;"
    "     'IOMatchCategory' = IOMediaBSDClient;"
    "     'IOProbeScore'    = 30000:32;"
    "     'IOProviderClass' = IOMedia;"
    "     'IOResourceMatch' = IOBSD;"
    "   },"
    "   {"
    "     'IOClass'         = IOBlockStorageDriver;"
    "     'IOPropertyMatch' = { 'device-type' = Generic; };"
    "     'IOProviderClass' = IOBlockStorageDevice;"
    "   },"
    "   {"
    "     'Content Mask'    = 'GUID_partition_scheme';"
    "     'IOClass'         = IOGUIDPartitionScheme;"
    "     'IOMatchCategory' = IOStorage;"
    "     'IOProbeScore'    = 4000:32;"
    "     'IOPropertyMatch' = { 'Whole' = .true.; };"
    "     'IOProviderClass' = IOMedia;"
    "   },"
    "   {"
    "     'Content Mask'    = 'FDisk_partition_scheme';"
    "     'Content Table'   = {"
    "       '0x01' = 'DOS_FAT_12'; '0x04' = 'DOS_FAT_16_S'; '0x06' = 'DOS_FAT_16';"
    "       '0x07' = 'Windows_NTFS'; '0x0B' = 'DOS_FAT_32'; '0x0C' = 'Windows_FAT_32';"
    "       '0x0E' = 'Windows_FAT_16'; '0x14' = 'DOS_FAT_16_S_Hidden';"
    "       '0x16' = 'DOS_FAT_16_Hidden'; '0x42' = 'Windows_LDM'; '0x82' = 'Linux_Swap';"
    "       '0x83' = 'Linux'; '0x8E' = 'Linux_LVM'; '0xA5' = 'FreeBSD'; '0xA6' = 'OpenBSD';"
    "       '0xA7' = 'Apple_Rhapsody_UFS'; '0xA8' = 'Apple_UFS'; '0xA9' = 'NetBSD';"
    "       '0xAB' = 'Apple_Boot'; '0xAE' = 'Apple_Encrypted'; '0xAF' = 'Apple_HFS';"
    "       '0xFD' = 'Linux_RAID';"
    "     };"
    "     'IOClass'         = IOFDiskPartitionScheme;"
    "     'IOMatchCategory' = IOStorage;"
    "     'IOProbeScore'    = 3000:32;"
    "     'IOPropertyMatch' = { 'Whole' = .true.; };"
    "     'IOProviderClass' = IOMedia;"
    "   },"
    "   {"
    "     'Content Mask'    = 'Apple_partition_scheme';"
    "     'IOClass'         = IOApplePartitionScheme;"
    "     'IOMatchCategory' = IOStorage;"
    "     'IOProbeScore'    = 2000:32;"
    "     'IOPropertyMatch' = ("
    "       { 'Whole' = .true.; },"
    "       { 'Content Hint' = 'CD_ROM_Mode_1'; 'Writable' = .false.; },"
    "       { 'Content Hint' = 'CD_ROM_Mode_2_Form_1'; 'Writable' = .false.; }"
    "     );"
    "     'IOProviderClass' = IOMedia;"
    "   },"
    "   {"
    "     'Content Mask'    = 'Apple_Label';"
    "     'IOClass'         = IOAppleLabelScheme;"
    "     'IOMatchCategory' = IOStorage;"
    "     'IOProbeScore'    = 1000:32;"
    "     'IOPropertyMatch' = ("
    "       { 'Content Hint' = 'Apple_Label'; },"
    "       { 'Content Hint' = '4C616265-6C00-11AA-AA11-00306543ECAC'; }"
    "     );"
    "     'IOProviderClass' = IOMedia;"
    "   },"
    "   {"
    "     'IOClass'         = XnuDisk;"
    "     'IOMatchCategory' = XnuDisk;"
    "     'IOProviderClass' = IOResources;"
    "     'IOResourceMatch' = IOKit;"
    "   },"
    "   {"
    "     'IOClass'         = IONetworkStack;"
    "     'IOMatchCategory' = IONetworkStack;"
    "     'IOProviderClass' = IOResources;"
    "     'IOResourceMatch' = IOBSD;"
    "   },"
    "   {"
    "     'IOClass'         = IOKDP;"
    "     'IOMatchCategory' = IOKDP;"
    "     'IOPropertyMatch' = { 'IOPrimaryDebugPort' = .true.; };"
    "     'IOProviderClass' = IOKernelDebugger;"
    "   },"
    "   {"
    "     'IOClass'         = XnuEthernet;"
    "     'IOMatchCategory' = XnuEthernet;"
    "     'IOProviderClass' = IOResources;"
    "     'IOResourceMatch' = IOBSD;"
    "   },"
#endif
    "   {"
    "     'IOClass'         = IOPanicPlatform;"
    "     'IOProviderClass' = IOPlatformExpertDevice;"
    "     'IOProbeScore'    = 0:32;"
    "   }"
    ")";
