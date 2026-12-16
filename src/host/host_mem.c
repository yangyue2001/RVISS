/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <device/device.h>
#include <host/host.h>
#include <memory/paddr.h>
#include <util/log.h>

/*
 * 宿主查看客户机物理内存。
 * 不做地址翻译，不做 PMP，也不把失败变成客户机异常。
 * 客户机访问先经过 RISC-V target 策略层，再由物理后端访问对象。
 */

static bool len_ok(int len) {
  return len == 1 || len == 2 || len == 4 || len == 8;
}

word_t host_mem_read(paddr_t addr, int len) {
  if (!len_ok(len)) {
    LogMem("host read unmapped " FMT_PADDR " (len=%d)", paddr_bits(addr), len);
    return 0;
  }
  MemTarget target;
  uint8_t bytes[sizeof(word_t)];
  if (!paddr_prepare(addr, (size_t)len, &target) ||
      !mem_target_read(&target, bytes)) {
    LogMem("host read unmapped " FMT_PADDR " (len=%d)", paddr_bits(addr), len);
    return 0;
  }
  return load_le_word(bytes, (size_t)len);
}
