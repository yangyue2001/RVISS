/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <host/config.h>
#include <host/host.h>
#include <stdlib.h>

enum { RVISS_EXIT_USAGE = 1, RVISS_EXIT_HOST_ERROR = 2 };

int main(int argc, char *argv[]) {
  const CliResult cli = config_parse(argc, argv);
  if (cli == CLI_HELP)
    return EXIT_SUCCESS;
  if (cli == CLI_ERROR)
    return RVISS_EXIT_USAGE;

  bool ok = host_init();
  if (ok)
    ok = host_run();
  if (!host_shutdown())
    ok = false;
  return ok ? EXIT_SUCCESS : RVISS_EXIT_HOST_ERROR;
}
