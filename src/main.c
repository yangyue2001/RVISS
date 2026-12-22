/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <host/config.h>
#include <host/host.h>
#include <signal.h>
#include <stdlib.h>

enum {
  RVISS_EXIT_USAGE = 1,
  RVISS_EXIT_HOST_ERROR = 2,
  RVISS_EXIT_MISMATCH = 3
};

int main(int argc, char *argv[]) {
  const CliResult cli = config_parse(argc, argv);
  if (cli == CLI_HELP)
    return EXIT_SUCCESS;
  if (cli == CLI_ERROR)
    return RVISS_EXIT_USAGE;

  /* Report broken output pipes through the normal host error path. */
  if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)
    return RVISS_EXIT_HOST_ERROR;

  HostResult result = host_init();
  if (result == HOST_OK)
    result = host_run();
  if (!host_shutdown() || result == HOST_ERROR)
    return RVISS_EXIT_HOST_ERROR;
  return result == HOST_MISMATCH ? RVISS_EXIT_MISMATCH : EXIT_SUCCESS;
}
