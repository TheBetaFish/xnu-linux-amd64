/* SPDX-License-Identifier: APSL-2.0 */
#ifndef XNUFUSION_ROOT_OWNER_H
#define XNUFUSION_ROOT_OWNER_H

/* Only the legacy callback transport borrows these last two GiB of the
 * kernel's high PDPT. Its host entry must be executable in that window.
 * The checked fields are in the common prefix from ABI version 1. */
static inline int
xnufusion_legacy_root_slots(unsigned int abi, unsigned long long hook,
                            unsigned long long slot510, unsigned long long slot511)
{
	unsigned long long target;

	if (!abi || hook < 0xffffffff80000000ULL ||
	    !(slot510 & 1) || !(slot511 & 1))
		return 0;
	target = hook < 0xffffffffc0000000ULL ? slot510 : slot511;
	return !(target >> 63);
}
#endif
