/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <common/log.h>
#include <elf.h>
#include <host/image.h>
#include <machine/machine.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zstd.h>

#include "internal.h"

/*
 * Detect ELF files, zstd-compressed RAM images and raw binaries.
 * Load ELF segments at p_paddr (guest physical address). The entry point
 * is informational; the machine configuration sets the reset PC.
 */

static bool is_zstd(const void *buf, size_t size, const char *path) {
  if (size >= 4 && memcmp(buf, "\x28\xb5\x2f\xfd", 4) == 0)
    return true;
  const char *suffix = strrchr(path, '.');
  return suffix &&
         (strcmp(suffix, ".zstd") == 0 || strcmp(suffix, ".zst") == 0);
}

static bool is_elf(const void *buf, size_t size) {
  /* Recognize the magic first, so a truncated/wrong-class ELF is rejected
   * rather than silently installed as raw bytes. */
  return size >= SELFMAG && memcmp(buf, ELFMAG, SELFMAG) == 0;
}

static paddr_t image_load_raw_buf(const void *buf, size_t size,
                                  paddr_t load_addr) {
  uint8_t *dst = machine_ram_ptr(load_addr, size);
  if (!dst) {
    fprintf(stderr, "raw image does not fit RAM: %zu bytes @ " FMT_PADDR "\n",
            size, paddr_bits(load_addr));
    return paddr_from_bits(0);
  }
  memcpy(dst, buf, size);

  Log("raw image: %zu bytes -> " FMT_PADDR, size, paddr_bits(load_addr));
  return paddr_add(load_addr, size);
}

static paddr_t image_load_zstd(const void *buf, size_t size,
                               paddr_t load_addr) {
  ZSTD_DCtx *decoder = ZSTD_createDCtx();
  if (decoder == NULL) {
    fprintf(stderr, "cannot allocate zstd decoder\n");
    return paddr_from_bits(0);
  }

  /* Validate and size the full input in chunks before touching RAM.
   * This also avoids allocating a second buffer for a 2 GiB image. */
  uint8_t chunk[32 * 1024];
  ZSTD_inBuffer input = {buf, size, 0};
  size_t bytes = 0;
  uint8_t *dst = NULL;
  size_t status;
  do {
    ZSTD_outBuffer out = {chunk, sizeof(chunk), 0};
    status = ZSTD_decompressStream(decoder, &out, &input);
    if (ZSTD_isError(status)) {
      fprintf(stderr, "invalid zstd image: %s\n", ZSTD_getErrorName(status));
      goto fail;
    }
    if (status && input.pos == size && out.pos < out.size) {
      fprintf(stderr, "truncated zstd image\n");
      goto fail;
    }
    if (!out.pos)
      continue;
    if (out.pos > SIZE_MAX - bytes)
      goto too_large;
    bytes += out.pos;
    dst = machine_ram_ptr(load_addr, bytes);
    if (!dst)
      goto too_large;
  } while (status || input.pos < size);

  if (!bytes) {
    fprintf(stderr, "empty zstd RAM image\n");
    goto fail;
  }
  status = ZSTD_decompressDCtx(decoder, dst, bytes, buf, size);
  if (ZSTD_isError(status)) {
    fprintf(stderr, "cannot load zstd image: %s\n", ZSTD_getErrorName(status));
    goto fail;
  }
  ZSTD_freeDCtx(decoder);
  Log("zstd RAM image: %zu bytes -> " FMT_PADDR, bytes, paddr_bits(load_addr));
  return paddr_add(load_addr, bytes);

too_large:
  fprintf(stderr, "zstd image does not fit RAM @ " FMT_PADDR "\n",
          paddr_bits(load_addr));
fail:
  ZSTD_freeDCtx(decoder);
  return paddr_from_bits(0);
}

static bool file_range(size_t size, uint64_t offset, uint64_t length) {
  return offset <= size && length <= size - offset;
}

static Elf64_Phdr program_header(const void *buf, const Elf64_Ehdr *eh,
                                 unsigned i) {
  Elf64_Phdr ph;
  /* File offsets need not have the host alignment of Elf64_Phdr. */
  memcpy(&ph,
         (const uint8_t *)buf + eh->e_phoff + (uint64_t)i * eh->e_phentsize,
         sizeof(ph));
  return ph;
}

static bool init_layout(ImageLayout *layout, size_t capacity) {
  if (!layout)
    return true;
  layout->ranges = calloc(capacity, sizeof(*layout->ranges));
  if (!layout->ranges) {
    fprintf(stderr, "cannot allocate image layout\n");
    return false;
  }
  return true;
}

static paddr_t image_load_elf_buf(const void *buf, size_t size,
                                  paddr_t load_addr, ImageLayout *layout) {
  Elf64_Ehdr eh;
  if (size < sizeof(eh)) {
    fprintf(stderr, "truncated ELF header\n");
    return paddr_from_bits(0);
  }
  memcpy(&eh, buf, sizeof(eh));
  if (eh.e_ident[EI_CLASS] != ELFCLASS64 ||
      eh.e_ident[EI_DATA] != ELFDATA2LSB ||
      eh.e_ident[EI_VERSION] != EV_CURRENT || eh.e_version != EV_CURRENT ||
      eh.e_machine != EM_RISCV || eh.e_ehsize != sizeof(eh) ||
      eh.e_phentsize < sizeof(Elf64_Phdr) || eh.e_phnum == 0 ||
      eh.e_phnum == PN_XNUM ||
      !file_range(size, eh.e_phoff, (uint64_t)eh.e_phnum * eh.e_phentsize)) {
    fprintf(stderr, "unsupported or out-of-range RV64 ELF header\n");
    return paddr_from_bits(0);
  }

  /* Validate every segment before writing any RAM: a bad later segment must
   * not leave a partially installed image. Subtraction avoids wraparound. */
  size_t segments = 0;
  paddr_t end = load_addr;
  for (unsigned i = 0; i < eh.e_phnum; i++) {
    Elf64_Phdr ph = program_header(buf, &eh, i);
    if (ph.p_type != PT_LOAD)
      continue;
    if (ph.p_filesz > ph.p_memsz ||
        !file_range(size, ph.p_offset, ph.p_filesz) || ph.p_memsz > SIZE_MAX ||
        (ph.p_memsz &&
         !machine_ram_ptr(paddr_from_bits(ph.p_paddr), (size_t)ph.p_memsz))) {
      fprintf(stderr, "ELF segment %u is outside file/RAM bounds\n", i);
      return paddr_from_bits(0);
    }
    if (ph.p_memsz == 0)
      continue;
    segments++;
    if (ph.p_paddr + ph.p_memsz > paddr_bits(end))
      end = paddr_from_bits(ph.p_paddr + ph.p_memsz);
  }
  if (!segments) {
    fprintf(stderr, "ELF has no nonempty loadable segment\n");
    return paddr_from_bits(0);
  }
  if (!init_layout(layout, segments))
    return paddr_from_bits(0);

  for (unsigned i = 0; i < eh.e_phnum; i++) {
    Elf64_Phdr ph = program_header(buf, &eh, i);
    if (ph.p_type != PT_LOAD || ph.p_memsz == 0)
      continue;
    uint8_t *dst =
        machine_ram_ptr(paddr_from_bits(ph.p_paddr), (size_t)ph.p_memsz);
    if (ph.p_filesz > 0) {
      memcpy(dst, (const uint8_t *)buf + ph.p_offset, (size_t)ph.p_filesz);
      if (layout)
        layout->ranges[layout->count++] =
            (ImageRange){ph.p_paddr - paddr_bits(load_addr), ph.p_filesz};
    }
    if (ph.p_memsz > ph.p_filesz) {
      memset(dst + ph.p_filesz, 0, (size_t)(ph.p_memsz - ph.p_filesz));
    }
  }

  Log("ELF image: entry=" FMT_PADDR ", %u phdrs", eh.e_entry, eh.e_phnum);
  return end;
}

bool image_load(const char *path, ImageLayout *layout) {
  void *buf = NULL;
  size_t size = 0;
  if (!host_read_file(path, &buf, &size))
    return false;
  const paddr_t load_addr = machine_config()->ram_base;
  if (layout)
    *layout = (ImageLayout){0};
  paddr_t end = paddr_from_bits(0);
  const bool compressed = is_zstd(buf, size, path);
  if (!compressed && is_elf(buf, size)) {
    end = image_load_elf_buf(buf, size, load_addr, layout);
  } else if (init_layout(layout, 1)) {
    end = compressed ? image_load_zstd(buf, size, load_addr)
                     : image_load_raw_buf(buf, size, load_addr);
    if (layout && paddr_bits(end))
      layout->ranges[layout->count++] =
          (ImageRange){0, paddr_distance(end, load_addr)};
  }
  free(buf);
  if (!paddr_bits(end)) {
    if (layout)
      free(layout->ranges);
    return false;
  }
  if (layout)
    layout->extent = paddr_distance(end, load_addr);
  Log("image loaded, end = " FMT_PADDR, paddr_bits(end));
  return true;
}
