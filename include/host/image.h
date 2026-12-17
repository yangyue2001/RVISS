/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_IMAGE_H
#define RVISS_HOST_IMAGE_H

#include <common.h>

/*
 * Load a raw binary, ELF64 executable or zstd-compressed RAM image.
 * Return the exclusive end address, or zero on failure. Reject malformed
 * ELFs and out-of-range images before writing RAM. The board sets the PC.
 */
paddr_t image_load(const char *path, paddr_t load_addr);

#endif /* RVISS_HOST_IMAGE_H */
