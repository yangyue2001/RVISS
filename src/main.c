/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <monitor/monitor.h>

/*
 * 入口只做两件事：初始化 monitor（解析参数、建机器、装镜像）、跑。
 * 退出码：0 表示正常结束，1 表示客户机报告失败，2 表示宿主错误。
 */

int main(int argc, char* argv[]) {
  monitor_init(argc, argv);
  return monitor_run();
}
