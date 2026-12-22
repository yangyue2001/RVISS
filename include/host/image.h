/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_IMAGE_H
#define RVISS_HOST_IMAGE_H

#include <stdbool.h>
#include <stddef.h>

/* File-backed bytes in the final RAM image, relative to its base. */
typedef struct {
  size_t offset, size;
} ImageRange;

typedef struct {
  size_t extent; /* Total RAM span, including holes and zero-filled tails. */
  ImageRange *ranges;
  size_t count;
} ImageLayout;

/*
 * Load a raw binary, ELF64 executable or zstd-compressed image into board RAM.
 * Reject malformed ELFs and out-of-range images before writing RAM.
 * On success the caller frees layout->ranges if a layout was requested.
 */
bool image_load(const char *path, ImageLayout *layout);

#endif /* RVISS_HOST_IMAGE_H */
