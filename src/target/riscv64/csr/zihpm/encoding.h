/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ZIHPM_ENCODING_H
#define RVISS_RISCV64_ZIHPM_ENCODING_H

#define CSRS_Unprivileged_Zihpm(f)                                             \
  f(hpmcounter3, 0xC03)                                                        \
  f(hpmcounter4, 0xC04)                                                        \
  f(hpmcounter5, 0xC05)                                                        \
  f(hpmcounter6, 0xC06)                                                        \
  f(hpmcounter7, 0xC07)                                                        \
  f(hpmcounter8, 0xC08)                                                        \
  f(hpmcounter9, 0xC09)                                                        \
  f(hpmcounter10, 0xC0A)                                                       \
  f(hpmcounter11, 0xC0B)                                                       \
  f(hpmcounter12, 0xC0C)                                                       \
  f(hpmcounter13, 0xC0D)                                                       \
  f(hpmcounter14, 0xC0E)                                                       \
  f(hpmcounter15, 0xC0F)                                                       \
  f(hpmcounter16, 0xC10)                                                       \
  f(hpmcounter17, 0xC11)                                                       \
  f(hpmcounter18, 0xC12)                                                       \
  f(hpmcounter19, 0xC13)                                                       \
  f(hpmcounter20, 0xC14)                                                       \
  f(hpmcounter21, 0xC15)                                                       \
  f(hpmcounter22, 0xC16)                                                       \
  f(hpmcounter23, 0xC17)                                                       \
  f(hpmcounter24, 0xC18)                                                       \
  f(hpmcounter25, 0xC19)                                                       \
  f(hpmcounter26, 0xC1A)                                                       \
  f(hpmcounter27, 0xC1B)                                                       \
  f(hpmcounter28, 0xC1C)                                                       \
  f(hpmcounter29, 0xC1D)                                                       \
  f(hpmcounter30, 0xC1E)                                                       \
  f(hpmcounter31, 0xC1F)

#endif
