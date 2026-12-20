/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "sstc.h"

#include "csr/priv-m/encoding.h"

bool csr_check_stimecmp(const CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return hart->priv == PRV_M || ((hart->csr.menvcfg & MENVCFG_STCE) &&
                                 (hart->csr.mcounteren & MCOUNTEREN_TM));
}
