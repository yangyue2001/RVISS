/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MEMORY_IMAGE_H
#define RVISS_MEMORY_IMAGE_H

#include <common.h>

/*
 * 镜像加载：支持裸二进制、ELF64 和 zstd 压缩的 RAM 镜像。
 * 返回实际写入区间的末尾地址（不含该地址）；0 表示失败。
 * 拒绝坏 ELF 或越出 RAM 的镜像，失败不改 RAM；复位 PC 由板级决定。
 */
paddr_t image_load(const char* path, paddr_t load_addr);

#endif /* RVISS_MEMORY_IMAGE_H */
