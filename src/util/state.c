#include <common.h>
#include <util/state.h>

/* 仿真器整体状态 */

SimState sim;

void sim_reset(void) { sim = (SimState){.state = SIM_RUNNING}; }

int sim_exit_code(void) {
  switch (sim.state) {
    case SIM_FAILED:
      return 1;
    case SIM_ABORTED:
      return 2;
    default:
      return 0;
  }
}
