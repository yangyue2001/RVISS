/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_HOST_H
#define RVISS_HOST_HOST_H

#include <autoconf.h>
#include <common.h>

/* Always call host_shutdown to release resources, even if host_init fails. */
bool host_init(void);
bool host_run(void);
bool host_shutdown(void);

struct MachineConfig;
bool host_dump_dts(void);
bool host_load_board(const char *path, struct MachineConfig *cfg);

#ifdef CONFIG_HAS_UART16550
void host_console_init(void);
bool host_console_poll(void);
#endif

/* Nonblocking pipe/terminal input; 0=no data/EOF, -1=host error. */
int host_stdin_read(uint8_t *bytes, unsigned capacity);

/* Read without MMIO side effects. On failure return false and leave *value
 * intact. */
bool host_mem_peek(paddr_t addr, int len, word_t *value);

/* Read the entire file. The caller frees the buffer; *size counts bytes. */
bool host_read_file(const char *path, void **buf, size_t *size);

#endif /* RVISS_HOST_HOST_H */
