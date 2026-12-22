/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "internal.h"

FILE *host_open_log(const char *path, const char *board, const char *image) {
  /* Compare file identities before truncation to catch path aliases. */
  const int fd = open(path, O_WRONLY | O_CREAT, 0666);
  if (fd < 0) {
    perror(path);
    return NULL;
  }

  struct stat log;
  if (fstat(fd, &log) < 0)
    goto fail;
  const char *inputs[] = {board, image};
  for (size_t i = 0; i < ARRLEN(inputs); i++) {
    if (!inputs[i])
      continue;
    struct stat input;
    if (stat(inputs[i], &input) < 0) {
      perror(inputs[i]);
      close(fd);
      return NULL;
    }
    if (log.st_dev == input.st_dev && log.st_ino == input.st_ino) {
      fprintf(stderr, "--log refers to input file %s\n", inputs[i]);
      close(fd);
      return NULL;
    }
  }
  if (S_ISREG(log.st_mode) && ftruncate(fd, 0) < 0)
    goto fail;
  FILE *stream = fdopen(fd, "w");
  if (stream)
    return stream;
fail:
  perror(path);
  close(fd);
  return NULL;
}

bool host_read_file(const char *path, void **buf, size_t *size) {
  Assert(path != NULL && buf != NULL && size != NULL,
         "host_read_file: missing path or output");
  FILE *fp = fopen(path, "rb");
  if (fp == NULL) {
    perror(path);
    return false;
  }

  if (fseek(fp, 0, SEEK_END) != 0) {
    perror(path);
    fclose(fp);
    return false;
  }
  const long sz = ftell(fp);
  if (sz < 0) {
    perror(path);
    fclose(fp);
    return false;
  }
  rewind(fp);

  /* Return a freeable pointer even for empty files. */
  void *p = malloc(sz ? (size_t)sz : 1);
  if (!p) {
    fprintf(stderr, "cannot allocate %ld bytes for %s\n", sz, path);
    fclose(fp);
    return false;
  }

  if (sz > 0 && fread(p, 1, (size_t)sz, fp) != (size_t)sz) {
    fprintf(stderr, "cannot read %ld bytes from %s\n", sz, path);
    fclose(fp);
    free(p);
    return false;
  }
  fclose(fp);

  *buf = p;
  *size = (size_t)sz;
  return true;
}

int host_stdin_read(uint8_t *bytes, unsigned capacity) {
  if (!capacity)
    return 0;
  Assert(bytes != NULL, "host_stdin_read: missing input buffer");
  struct pollfd fd = {.fd = STDIN_FILENO, .events = POLLIN};
  int ready = poll(&fd, 1, 0);
  if (ready < 0)
    return errno == EINTR ? 0 : -1;
  if (fd.revents & (POLLERR | POLLNVAL)) {
    errno = fd.revents & POLLNVAL ? EBADF : EIO;
    return -1;
  }
  if (!ready || !(fd.revents & (POLLIN | POLLHUP)))
    return 0;
  ssize_t n = read(STDIN_FILENO, bytes, capacity);
  return n < 0 ? ((errno == EINTR || errno == EAGAIN) ? 0 : -1) : (int)n;
}
