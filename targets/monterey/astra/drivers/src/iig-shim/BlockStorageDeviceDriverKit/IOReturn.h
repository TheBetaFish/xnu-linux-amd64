/*
 * XNULINUX build include mapping (Claude, 2026-12-14). The DriverKit-440
 * portable iig output for IOStorageFamily a944358b
 * (storage-iig/BlockStorageDeviceDriverKit/IOUserBlockStorageDevice.iig.cpp,
 * sha256 0f550ece...) includes <BlockStorageDeviceDriverKit/IOReturn.h>; in a
 * KERNEL compile that framework header is the xnu DriverKit IOReturn.h.
 * No declarations of its own.
 */
#include <DriverKit/IOReturn.h>
