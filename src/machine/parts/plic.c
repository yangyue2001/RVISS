#include <device/intc/plic.h>

#include "../machine.h"

static void plic_map(const MachineNode* node) {
  MemObject object = plic_init();
  machine_map(node->base, PLIC_MMIO_SIZE, &object);
}

static void plic_register(void) __attribute__((constructor));
static void plic_register(void) {
  static const BoardPart part = {
      .name = "plic",
      .map = plic_map,
  };
  machine_add_part(&part);
}
