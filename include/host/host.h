/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_HOST_H
#define RVISS_HOST_HOST_H

#include <common.h>
#include <autoconf.h>

struct MachineConfig;
bool host_load_board(const char* path, struct MachineConfig* cfg);

#ifdef CONFIG_HAS_UART16550
void host_console_init(void);
bool host_console_poll(void);
#endif

/* Nonblocking pipe/terminal input; 0=no data/EOF, -1=host error. */
int host_stdin_read(uint8_t* bytes, unsigned capacity);

void* host_mmap_anon(size_t size); /* 匿名映射，失败返回 NULL */
int host_munmap(void* addr, size_t size);

/* 调试读取不触发 MMIO 副作用；无法观察时返回 false，保持 *value 不变。 */
bool host_mem_peek(paddr_t addr, int len, word_t* value);

/* 读整个文件到堆内存（调用方 free）；*size 返回字节数 */
bool host_read_file(const char* path, void** buf, size_t* size);

#endif /* RVISS_HOST_HOST_H */
