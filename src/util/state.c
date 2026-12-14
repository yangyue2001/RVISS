#include <common.h>
#include <util/state.h>

/* 仿真器整体状态 */

SimState sim;

void sim_reset(void) { sim = (SimState){.state = SIM_RUNNING}; }

int sim_exit_code(void) { return sim.state == SIM_ABORTED ? 2 : 0; }
