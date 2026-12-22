/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_HOST_H
#define RVISS_HOST_HOST_H

#include <stdbool.h>

typedef enum { HOST_OK, HOST_ERROR, HOST_MISMATCH } HostResult;

/* Always call host_shutdown to release resources, even if host_init fails. */
HostResult host_init(void);
HostResult host_run(void);
bool host_shutdown(void);

#endif /* RVISS_HOST_HOST_H */
