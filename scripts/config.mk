# Kconfig 生成 .config、auto.conf 和 autoconf.h。

KCONFIG_PATH := $(RVISS_HOME)/tools/kconfig
FIXDEP_PATH  := $(RVISS_HOME)/tools/fixdep
Kconfig      := $(RVISS_HOME)/Kconfig

CONF   := $(KCONFIG_PATH)/build/conf
MCONF  := $(KCONFIG_PATH)/build/mconf
FIXDEP := $(FIXDEP_PATH)/build/fixdep

$(CONF):
	@$(MAKE) -s -C $(KCONFIG_PATH) BUILD_DIR=$(KCONFIG_PATH)/build conf

$(MCONF):
	@$(MAKE) -s -C $(KCONFIG_PATH) BUILD_DIR=$(KCONFIG_PATH)/build mconf

$(FIXDEP):
	@$(MAKE) -s -C $(FIXDEP_PATH) BUILD_DIR=$(FIXDEP_PATH)/build

menuconfig: $(CONF) $(MCONF)
	@$(MCONF) $(Kconfig)
	@$(CONF) -s --syncconfig $(Kconfig)

defconfig: $(CONF)
	@$(CONF) -s --alldefconfig $(Kconfig)
	@$(CONF) -s --syncconfig $(Kconfig)

# 每个对象编译完后调用：把 .d 里出现的 include/config/*.h 转成对配置项的依赖
define call_fixdep
	@$(FIXDEP) $(1) $(2) unused > $(1).tmp
	@mv $(1).tmp $(1)
endef

distclean: clean
	$(RM) -r .config .config.old include/config include/generated

.PHONY: menuconfig defconfig distclean
