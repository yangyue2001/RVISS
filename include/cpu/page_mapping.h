/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_PAGE_MAPPING_H
#define RVISS_CPU_PAGE_MAPPING_H

#include <autoconf.h>
#include <common.h>

#ifdef CONFIG_RV_SVPBMT
typedef enum {
  kPbmtPma = 0, /* No override, including Bare. */
  kPbmtNc = 1,
  kPbmtIo = 2,
  kPbmtReserved = 3,
} Pbmt;
#endif

/* One 4 KiB translation, even when the leaf maps a larger range. */
typedef struct {
  paddr_t pa_base;
  uint8_t permissions; /* R/W/X/U/A/D bits in their PTE positions. */
#ifdef CONFIG_RV_SVPBMT
  Pbmt pbmt;
#endif
} PageMapping;

#endif /* RVISS_CPU_PAGE_MAPPING_H */
