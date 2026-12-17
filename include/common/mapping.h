/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_MAPPING_H
#define RVISS_COMMON_MAPPING_H

#include <stddef.h>

void *host_mmap_anon(size_t size); /* Anonymous mapping or NULL on failure. */
int host_munmap(void *addr, size_t size);

#endif /* RVISS_COMMON_MAPPING_H */
