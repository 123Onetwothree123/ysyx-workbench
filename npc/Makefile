NPC_HOME := $(CURDIR)
SHELL := /bin/bash
.DEFAULT_GOAL := help
BUILD_DIR = ./build
PERF_BUILD_METADATA := $(abspath $(BUILD_DIR)/perf_build_metadata.txt)
PERF_SYNTH := $(abspath $(BUILD_DIR)/synth.txt)
YSYXSOC_DIR = ../ysyxSoC
YSYXSOC_PERIP_DIR = $(YSYXSOC_DIR)/perip
YSYXSOC_PERIP_INCDIRS = \
	$(YSYXSOC_PERIP_DIR)/uart16550/rtl \
	$(YSYXSOC_PERIP_DIR)/spi/rtl
YSYXSOC_FULL_V=$(YSYXSOC_DIR)/build/ysyxSoCFull.v
#仿照Verilog版本的makefile
# ../Makefile is included near the end of this file, after make has already
# expanded target names.  Give the local build its canonical default here so
# targets do not accidentally become build/ and build/_npc.
STUID ?= ysyx_26030103
TOPNAME=$(STUID)
SOC_TOPNAME=ysyxSoCFull
# Verilator 中间文件、RTL、可执行文件路径由新的固定 SoC 构建流程展开。

CSRC_DIR=./csrc
CSRCS=$(shell find $(CSRC_DIR) -path "$(CSRC_DIR)/Test" -prune -o -path "$(CSRC_DIR)/tools/cachesim" -prune -o -path "$(CSRC_DIR)/tools/branchsim" -prune -o -path "$(CSRC_DIR)/tools/dcachesim" -prune -o -name "*.cpp" -print 2>/dev/null)
# NW: Kconfig/NPCConfigGEN 已移除。RV32E 参数将直接在 RTL 中固定，
# 构建脚本暂时保留这些空变量，等待新的 tapeout 构建流程接管。
NPC_CONFIG_JSON :=
NPC_CONFIG_AUTOCONF :=
NPC_CONFIG_MODULE :=
NPC_IMAGE_LAYOUT_MODULE :=
NPC_CONFIG_EFFECTIVE_JSON :=
NPC_CONFIG_TYPED_JSON :=
NPC_CONFIG_OVERRIDE_ARGS :=

NPC_BUILD_TOOLS_DIR := $(abspath tools/BuildTools)
NPC_BUILD_TOOLS_SHARED_HEADERS := $(wildcard $(NPC_HOME)/tools/common/*.h) \
	$(wildcard $(NPC_HOME)/tools/common/*.ixx)
NPC_BUILD_TOOLS_SOURCES := $(wildcard $(NPC_BUILD_TOOLS_DIR)/*.cpp) \
	$(NPC_BUILD_TOOLS_SHARED_HEADERS)
NPC_BUILD_TOOLS_MODULE := $(NPC_BUILD_TOOLS_DIR)/npc.buildtools.ixx
NPC_BUILD_TOOLS_CMAKE := $(NPC_BUILD_TOOLS_DIR)/CMakeLists.txt
NPC_BUILD_TOOLS_BUILD_DIR := $(abspath tools/build/BuildTools)
NPC_BUILD_TOOLS_STAMP := $(NPC_BUILD_TOOLS_BUILD_DIR)/.built
NPC_BUILD_TOOLS_JOBS ?= $(shell nproc 2>/dev/null || echo 4)
$(NPC_BUILD_TOOLS_STAMP): $(NPC_BUILD_TOOLS_SOURCES) $(NPC_BUILD_TOOLS_MODULE) $(NPC_BUILD_TOOLS_CMAKE)
	@cmake -S "$(NPC_BUILD_TOOLS_DIR)" -B "$(NPC_BUILD_TOOLS_BUILD_DIR)" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$(CXX)"
	@cmake --build "$(NPC_BUILD_TOOLS_BUILD_DIR)" -j $(NPC_BUILD_TOOLS_JOBS)
	@touch $@

# 完整 SoC 按固定 RV32E 参数生成。

VERILATOR=verilator
remove_quote = $(patsubst "%",%,$(1))
# Kconfig 字符串可能包含空格/逗号（如 bootargs）。patsubst 会按空格拆词，
# 不能用来去掉这类字符串的引号；这里只删除引号并保留原样。
unquote_config = $(strip $(subst ",,$(1)))
NPROC_MAX := $(shell nproc 2>/dev/null || echo 4)
ifneq ($(CONFIG_BUILD_THREADS),)
NPROC_REQ := $(call remove_quote,$(CONFIG_BUILD_THREADS))
else
NPROC_REQ := 0
endif
NPROC := $(shell if [ "$(NPROC_REQ)" -eq 0 ] 2>/dev/null || [ "$(NPROC_REQ)" -gt "$(NPROC_MAX)" ] 2>/dev/null; then echo $(NPROC_MAX); else echo $(NPROC_REQ); fi)
ifneq ($(CONFIG_SIM_THREADS),)
SIM_THREADS_REQ := $(call remove_quote,$(CONFIG_SIM_THREADS))
else
SIM_THREADS_REQ := 1
endif
SIM_THREADS := $(shell if [ "$(SIM_THREADS_REQ)" -eq 0 ] 2>/dev/null; then echo $(NPROC_MAX); elif [ "$(SIM_THREADS_REQ)" -gt "$(NPROC_MAX)" ] 2>/dev/null; then echo $(NPROC_MAX); else echo $(SIM_THREADS_REQ); fi)
VERILATOR_THREADS := $(shell if [ "$(SIM_THREADS)" -gt 1 ] 2>/dev/null; then echo "--threads $(SIM_THREADS)"; fi)

# 编译器、标准库、告警/消毒器与 Verilator 编译选项
include scripts/toolchain.mk

# 性能元数据、综合与 perf
include scripts/perf.mk

# Chisel/FIRRTL/Verilog 生成与 ysyxSoC RTL
include scripts/rtl.mk

# Verilator 构建、运行与测试
include scripts/sim.mk

# 用户命令帮助（必须最后 include，确保能看到所有目标）
include scripts/help.mk

-include ../Makefile
