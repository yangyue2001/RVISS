# 第三方组件

RVISS 源码树中包含以下组件。下表列出各自的用途和随附声明，仅适用于相应组件。

| 组件 | 用途 | 许可与来源 |
| --- | --- | --- |
| [cJSON 1.7.19](third_party/cJSON/cJSON.h) | 读取板卡 JSON | [MIT 许可原文](third_party/cJSON/LICENSE) |
| [Berkeley SoftFloat](third_party/softfloat/README.md) | 浮点算术、舍入与转换 | [BSD 三条款许可原文](third_party/softfloat/LICENSE)；[来源清单](third_party/softfloat/manifest.json) |
| [Kconfig](tools/kconfig/conf.c) | 生成构建配置及头文件 | 核心源码标注 `GPL-2.0`，部分 [lxdialog 文件](tools/kconfig/lxdialog/dialog.h) 标注 `GPL-2.0+`，见各文件头 |
| [fixdep](tools/fixdep/fixdep.c) | 跟踪对象文件使用的配置项 | GNU GPL，见源文件开头的声明 |

模拟器还链接宿主提供的 `libzstd` 读取压缩镜像。交互式配置工具使用
宿主的 ncurses。两者均由构建环境提供。
