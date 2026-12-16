/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_INTERRUPT_H
#define RVISS_CPU_INTERRUPT_H

#include <common.h>
#include <cpu/cpu.h>

/* 同步异常编号由执行单元和单步调用方共享。 */
typedef enum {
  EXCP_INST_ADDR_MIS = 0x00,
  EXCP_INST_ACCESS_FAULT = 0x01,
  EXCP_ILLEGAL_INST = 0x02,
  EXCP_BREAKPOINT = 0x03,
  EXCP_LOAD_ADDR_MIS = 0x04,
  EXCP_LOAD_ACCESS_FAULT = 0x05,
  EXCP_STORE_AMO_ADDR_MIS = 0x06,
  EXCP_STORE_AMO_ACCESS_FAULT = 0x07,
  EXCP_U_ECALL = 0x08,
  EXCP_S_ECALL = 0x09,
  EXCP_VS_ECALL = 0x0a, /* H */
  EXCP_M_ECALL = 0x0b,
  EXCP_INST_PAGE_FAULT = 0x0c,
  EXCP_LOAD_PAGE_FAULT = 0x0d,
  EXCP_STORE_AMO_PAGE_FAULT = 0x0f,
  EXCP_DOUBLE_TRAP = 0x10, /* Ssdbltrp */
  EXCP_SW_CHECK = 0x12,    /* Zicfilp/Zicfiss */
  EXCP_HW_ERR = 0x13,
  EXCP_INST_GUEST_PAGE_FAULT = 0x14,            /* H */
  EXCP_LOAD_GUEST_PAGE_FAULT = 0x15,            /* H */
  EXCP_VIRT_INSTRUCTION_FAULT = 0x16,           /* H */
  EXCP_STORE_STORE_AMO_GUEST_PAGE_FAULT = 0x17, /* H */
} Exception;

/* CSR 读、中断仲裁和 WFI 共用的挂起位。 */
word_t cpu_read_mip(const CpuState* hart);

#endif /* RVISS_CPU_INTERRUPT_H */
