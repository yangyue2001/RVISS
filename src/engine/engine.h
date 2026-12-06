#ifndef RVISS_ENGINE_ENGINE_H
#define RVISS_ENGINE_ENGINE_H

#include <cpu/step.h>

void engine_init(void); /* 译码表；若已配置镜像则装入 RAM。不复位机器 */
bool engine_step(StepResult *result);
/* 至多 n 个解释器步。 */
uint64_t engine_exec(uint64_t n);

#endif /* RVISS_ENGINE_ENGINE_H */
