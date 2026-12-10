# ============================================================================
# 工具链与编译选项：CXX / 标准库 / Verilator / 真实功能开关
# ============================================================================

# C++
CXX ?= g++
USER_CXX_STD ?= c++26
VERILATOR_CXX_STD ?= c++20
USER_CXX_STD_FLAG = -std=$(USER_CXX_STD)
VERILATOR_CXX_STD_FLAG = -std=$(VERILATOR_CXX_STD)

STDLIB_LIBCXX ?= n
ifeq ($(STDLIB_LIBCXX),y)
STDLIB_FLAG = -stdlib=libc++
else
STDLIB_FLAG =
endif

ifneq ($(filter clang% icpx%,$(notdir $(CXX))),)
VERILATOR_COMPILER = --compiler clang
MODULE_CFLAGS =
else
VERILATOR_COMPILER = --compiler gcc
MODULE_CFLAGS = -fmodules
endif

# 真实功能开关；不再使用每个 Kconfig 选项对应的 NPC_* 开关。
# 性能计数器由 NPC_PERF 控制，见 Makefile / run-perf。
SDB ?= n
WATCHPOINT ?= n
NVBOARD ?= n
DIFFTEST ?= n
FTRACE ?= n
ITRACE ?= n
TRACE ?= none
NVBOARD_NXDC ?= csrc/nvboard/gpio.nxdc
FEATURE_CPPFLAGS :=
ifeq ($(SDB),y)
FEATURE_CPPFLAGS += -DNPC_ENABLE_SDB
endif
ifeq ($(WATCHPOINT),y)
FEATURE_CPPFLAGS += -DNPC_ENABLE_WATCHPOINT
endif
ifeq ($(DIFFTEST),y)
FEATURE_CPPFLAGS += -DNPC_ENABLE_DIFFTEST
endif
ifeq ($(FTRACE),y)
FEATURE_CPPFLAGS += -DNPC_ENABLE_FTRACE
endif
ifeq ($(ITRACE),y)
FEATURE_CPPFLAGS += -DNPC_ENABLE_ITRACE
endif
ifneq ($(filter none vcd fst,$(TRACE)),$(TRACE))
$(error TRACE 必须是 none/vcd/fst，当前为 '$(TRACE)')
endif
ifeq ($(TRACE),vcd)
FEATURE_CPPFLAGS += -DNPC_ENABLE_TRACE_VCD
TRACE_VERILATOR_FLAG := --trace
else ifeq ($(TRACE),fst)
FEATURE_CPPFLAGS += -DNPC_ENABLE_TRACE_FST
TRACE_VERILATOR_FLAG := --trace-fst
else
TRACE_VERILATOR_FLAG :=
endif
ifeq ($(NVBOARD),y)
FEATURE_CPPFLAGS += -DNPC_ENABLE_NVBOARD
NVBOARD_HOME ?= $(abspath $(NPC_HOME)/../nvboard)
NVBOARD_ARCHIVE = $(NVBOARD_HOME)/build/nvboard.a
NVBOARD_AUTOBIND = $(OBJ_DIR)/auto_bind.cpp
NVBOARD_CFLAGS = -I$(NVBOARD_HOME)/usr/include $(shell sdl2-config --cflags 2>/dev/null)
NVBOARD_LDADD = $(NVBOARD_ARCHIVE) $(shell sdl2-config --libs 2>/dev/null) -lSDL2_image -lSDL2_ttf
NVBOARD_LDFLAGS = $(addprefix -LDFLAGS ,$(NVBOARD_LDADD))
endif

# 固定 ysyxSoC 平台属性：C++ loader 和 DiffTest 必须与硬连线的 RTL/PMA 一致。
COMMON_INCFLAGS = $(addprefix -I, $(abspath $(CSRC_DIR)) $(abspath $(CSRC_DIR)/sdb) $(abspath $(CSRC_DIR)/sdb/command) $(abspath $(CSRC_DIR)/tools/expressions) $(abspath $(CSRC_DIR)/trace) $(abspath $(OBJ_DIR)))
COMMON_INCFLAGS += $(addprefix -I, $(abspath $(CSRC_DIR)/difftest))
CC_OPT ?= -O3
SHARED_CFLAGS += $(COMMON_INCFLAGS) $(CC_OPT) $(NVBOARD_CFLAGS) $(PERF_CPPFLAGS) $(FEATURE_CPPFLAGS)
VERILATOR_CFLAGS = $(SHARED_CFLAGS) $(VERILATOR_CXX_STD_FLAG)
USER_CXXFLAGS = $(USER_CXX_STD_FLAG) $(MODULE_CFLAGS) $(PERF_CPPFLAGS) $(FEATURE_CPPFLAGS)

# Verilator
VERILATOR_OPT_FLAG ?= -O3
VERILATOR_WARN_FLAGS ?= -Wno-PINMISSING
VERILATOR_TRACE := $(TRACE_VERILATOR_FLAG)
VERILATOR_PROF :=
VERILATOR_AUTOFLUSH :=
VERILATOR_ASSERT := --noassert
VERILATOR_X_ASSIGN := --x-assign fast
VERILATOR_X_INITIAL := --x-initial fast
VERILATOR_COVERAGE :=
VERILATOR_OUTPUT_SPLIT :=

VERILATOR_GENERATED_MK = V$(SOC_TOPNAME).mk
VERILATOR_BUILD_WRAPPER = $(abspath scripts/verilator-build.mk)
ifeq ($(NVBOARD),y)
$(NVBOARD_AUTOBIND): $(NVBOARD_NXDC)
	@mkdir -p $(dir $@)
	python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $< $@
endif
