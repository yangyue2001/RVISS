#ifndef RVISS_RISCV64_ZICNTR_ENCODING_H
#define RVISS_RISCV64_ZICNTR_ENCODING_H

#define CSRS_Unprivileged_Zicntr(f) \
  f(cycle, 0xC00)                   \
  f(time, 0xC01)                    \
  f(instret, 0xC02)

#endif
