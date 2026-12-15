// SPDX-License-Identifier: APSL-2.0
/*
 * xnu.ko: the ordinary host services XNU calls through linux64_hook (linux64_abi.h): console, byte channels, host
 * calls, the system disk, the host-file md disk, keystore, input, Ethernet, wall clock and random bytes. One file for
 * Hosted (xnu.ko on an existing Linux) and XNU Fusion (the same payload loader on the dedicated Linux), on FKI's
 * services only (fki.h). Taken out of AFK-surf/xnulinux 583b9a1 xnu-ko/xnu_main.c (xnu_hook_body and its state).
 *
 * The rest of XNU's calls (idle, preemption, CPUs and IPIs, kernel tables and address spaces, user contexts, assert,
 * panic and halt) belong to the machine layer and the run's lifecycle, which are not here (held: long-lived x86
 * execution, memory and clock contracts).
 */
#pragma once

/*
 * One range of XNU's RAM: XNU physical [pa, pa + size), which the host reaches at va (Linux's direct map of the pages
 * fki_contig_alloc gave). On x86_64 every address in a linux64 request is XNU physical (linux64_abi.h), and the
 * services reach it only through these ranges.
 */
struct linux64_mem {
	unsigned long long pa, size;
	void *va;
};

struct linux64_services_cfg {
	const char *hostdisk;	/* the host-file md disk (memdev md0 in host mode), or 0 */
	int hostdisk_rw;	/* 1: XNU may write it */
	const char *disk;	/* the system disk (kexts/XnuDisk), read-write, or 0 */
	const char *keystore;	/* the keystore file (kexts/XnuEAN), or 0 */
	const char *input;	/* the input events file (kexts/XnuInput), or 0 */
	int quiet_console;	/* 1: drop the known high-volume console and kprintf lines */
	const struct linux64_mem *mem;	/* XNU's RAM, ascending by pa, disjoint; copied */
	unsigned int nmem;
};

/*
 * Before XNU starts: takes XNU's RAM ranges, opens the files and the console's channel. 0, or a negative errno
 * (nothing stays open; -EINVAL for ranges that are empty, too many, unsorted or overlapping).
 */
int linux64_services_open(const struct linux64_services_cfg *cfg);
/* Before joining the CPUs, cancel this loader's pending and future host calls. */
void linux64_services_stop(void);
/* Set before cancellation wakes a service caller; reset only before a new run. */
int linux64_services_stopping(void);
/* After the run: closes XNU's channels, the console's channel and the files, and forgets XNU's RAM. */
void linux64_services_close(void);
/*
 * One call of XNU's: 1 when it is one of these services (*ret: the hook's return, 0 to go on), 0 when it is not (the
 * machine layer's). The caller is the host entry behind linux64_hook, in Linux context as FKI requires. a1 and every
 * address inside a request are XNU physical; a request or buffer outside XNU's RAM is not touched (its result: -EFAULT
 * when the request itself is readable).
 */
int linux64_services_call(unsigned long call, unsigned long a1, unsigned long a2, long *ret);
/*
 * The host's events for the channels XNU has open (fki_events() & XNU's channels). The machine layer or'es them into
 * XNU's linux64_host_events and makes a CPU of XNU's look (linux64_host_events_take): its part, held.
 */
unsigned int linux64_services_events(void);
