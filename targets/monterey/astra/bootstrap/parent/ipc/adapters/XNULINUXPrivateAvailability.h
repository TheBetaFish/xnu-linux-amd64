/* SPDX-License-Identifier: MIT */
/* XNULINUX internal C declaration adapter. Not Apple private SDK code.
 * Reuse the existing XNULINUX scoped __SPI_AVAILABLE attribute candidate.
 * No public API promotion, Swift SPI visibility claim or runtime permission.
 */
#ifndef XNULINUX_PRIVATE_AVAILABILITY_H
#define XNULINUX_PRIVATE_AVAILABILITY_H
#include <Availability.h>
#ifndef __SPI_AVAILABLE
#error XNULINUX requires the existing SPI availability attribute backend
#endif
#ifndef SPI_AVAILABLE
#define SPI_AVAILABLE(...) __SPI_AVAILABLE(__VA_ARGS__)
#endif
#ifndef API_DEPRECATED
#define API_DEPRECATED(...) __API_DEPRECATED(__VA_ARGS__)
#endif
#endif
