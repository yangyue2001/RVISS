/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "sstc.h"

#include "csr/priv-m/encoding.h"

bool csr_check_stimecmp(const CpuArchState *arch, const CsrDesc *csr) {
  (void)csr;
  return arch->priv == PRV_M || ((arch->csr.menvcfg & MENVCFG_STCE) &&
                                 (arch->csr.mcounteren & MCOUNTEREN_TM));
}
