# RVISS 构建入口
#   make defconfig / menuconfig    生成默认配置或交互配置
#   make -j                       编译 rviss
#   make ref                      编译 librviss_ref.so
#   make run IMG=xxx.elf          运行镜像
#   make gdb IMG=xxx.elf          用 gdb 调试镜像

RVISS_HOME := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))

# Kconfig 产出的配置（首次构建前不存在，靠 defconfig/menuconfig 生成）
-include $(RVISS_HOME)/include/config/auto.conf
-include $(RVISS_HOME)/include/config/auto.conf.cmd

ifeq ($(wildcard $(RVISS_HOME)/.config),)
$(warning 未找到 .config —— 请先运行 `make menuconfig` 或 `make defconfig`)
endif

remove_quote = $(patsubst "%",%,$(1))

# ---------------------------------------------------------------- 目标与引擎
ISA    ?= riscv64
ENGINE ?= $(call remove_quote,$(CONFIG_ENGINE))

# ---------------------------------------------------------------- 头文件路径
INC_DIR  = $(RVISS_HOME)/include
INC_DIR += $(RVISS_HOME)/src/target/$(ISA)
INC_DIR += $(RVISS_HOME)/src/target/$(ISA)/local_include

# ---------------------------------------------------------------- 源文件收集
# 目录整体收集（NEMU 风格：新增文件不用改 Makefile）
DIRS-y  = src/util src/host src/memory src/machine src/monitor
DIRS-y += src/engine/$(ENGINE)
DIRS-y += src/target/$(ISA)
ifdef CONFIG_RV_F
DIRS-y += third_party/softfloat
INC_DIR += $(RVISS_HOME)/third_party/softfloat
endif

# 逐文件收集：这里体现 Kconfig 的作用 —— 改配置会改变编进去的设备
# 设备按类别分子目录（QEMU 风格：char/timer/intc），device.c 是设备框架本身
SRCS-y  = src/main.c
SRCS-y += src/device/device.c
SRCS-y += src/device/ram/ram.c
SRCS-$(CONFIG_HAS_CLINT)     += src/device/timer/clint.c src/machine/parts/clint.c
SRCS-$(CONFIG_HAS_UART16550) += src/device/char/uart16550.c src/machine/parts/uart16550.c
SRCS-$(CONFIG_HAS_PLIC)      += src/device/intc/plic.c src/machine/parts/plic.c
SRCS-$(CONFIG_HAS_TEST_FINISHER) += src/device/misc/test_finisher.c src/machine/parts/test_finisher.c

# 板级部件和浮点实现按 Kconfig 单独收集。
FP_DIR = src/target/$(ISA)/instr
FP_SRCS = $(FP_DIR)/f/exec.c $(FP_DIR)/d/exec.c
SRCS-$(CONFIG_RV_F) += $(FP_DIR)/f/exec.c
SRCS-$(CONFIG_RV_D) += $(FP_DIR)/d/exec.c
SRCS = $(SRCS-y) $(filter-out $(FP_SRCS),$(shell find $(DIRS-y) -name "*.c" ! -path "src/machine/parts/*"))

# ---------------------------------------------------------------- 编译选项
CFLAGS += $(call remove_quote,$(CONFIG_CC_OPT))
CFLAGS += $(if $(CONFIG_CC_DEBUG),-ggdb3,)
CFLAGS += $(if $(CONFIG_CC_LTO),-flto=auto,)
CFLAGS += $(if $(CONFIG_CC_STRICT),-Werror,)
CFLAGS += $(if $(CONFIG_CC_NATIVE),-march=native,)

NAME = rviss

include $(RVISS_HOME)/scripts/config.mk
include $(RVISS_HOME)/scripts/build.mk

# fixdep 必须先于并行编译的第一个对象完成。
$(OBJS): | $(FIXDEP)

# ---------------------------------------------------------------- 运行
IMG  ?=
ARGS ?= -b

run: $(BINARY)
	$(BINARY) $(ARGS) $(IMG)

gdb: $(BINARY)
	gdb -q --args $(BINARY) $(ARGS) $(IMG)

# ---------------------------------------------------------------- 开发辅助
# 生成 clangd 用的编译数据库。
# 参数直接取自本 Makefile 的真实编译配置（CC/CFLAGS/-I），所以永不与构建脱节。
# 收录全部 src/ 下的 .c —— 包括被当前 Kconfig 排除的文件，
# 这样 clangd 对"当前没编进去"的源文件也能正确索引（否则只能靠 inferred flags）。
ALL_SRCS = $(shell find $(RVISS_HOME)/src -name "*.c")

compiledb:
	@python3 $(RVISS_HOME)/scripts/gen_compiledb.py \
	  --dir $(RVISS_HOME) \
	  --cc "$(CC)" \
	  --flags "$(CFLAGS)" \
	  --files "$(ALL_SRCS)" \
	  --out $(RVISS_HOME)/compile_commands.json

# ---------------------------------------------------------------- 清理
clean-all: distclean
	$(RM) -r $(KCONFIG_PATH)/build $(FIXDEP_PATH)/build

# ---------------------------------------------------------------- ref 库
# 不含 main。对象单独放，避免和可执行文件的非 PIC 对象混用。
REF_LIB := $(BUILD_DIR)/librviss_ref.so
REF_OBJ_DIR := $(BUILD_DIR)/obj-rviss-ref
REF_SRCS := $(filter-out src/main.c,$(SRCS)) src/difftest/ref/ref.c
REF_OBJS := $(REF_SRCS:%.c=$(REF_OBJ_DIR)/%.o)
REF_CFLAGS := $(CFLAGS) -fPIC -fvisibility=hidden

$(REF_OBJ_DIR)/%.o: %.c | $(FIXDEP)
	@echo + CC $<
	@mkdir -p $(dir $@)
	@$(CC) $(REF_CFLAGS) -c -o $@ $<
	$(call call_fixdep, $(@:.o=.d), $@)

-include $(REF_OBJS:.o=.d)

$(REF_LIB): $(REF_OBJS)
	@echo + LD $@
	@mkdir -p $(dir $@)
	@$(CC) -shared -Wl,--no-undefined -o $@ $(REF_OBJS)

ref: $(REF_LIB)

.PHONY: run gdb clean-all compiledb ref
