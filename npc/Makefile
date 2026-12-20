NPC_HOME := $(CURDIR)
SHELL := /bin/bash
.DEFAULT_GOAL := help
BUILD_DIR = ./build
# 总性能计数器开关：只有 run-perf / NPC_PERF=y 才采样并打印性能统计。
NPC_PERF ?= n
SDB ?= n
DIFFTEST ?= n
ifneq ($(filter y,$(SDB) $(DIFFTEST) $(NPC_PERF)),)
NPC_DEBUG ?= y
else
NPC_DEBUG ?= n
endif
ifeq ($(NPC_DEBUG),n)
ifneq ($(filter y,$(SDB) $(DIFFTEST) $(NPC_PERF)),)
$(error SDB=y / DIFFTEST=y / NPC_PERF=y 需要 NPC_DEBUG=y)
endif
endif
ifeq ($(NPC_PERF),y)
PERF_BUILD_SUFFIX := -perf
PERF_CPPFLAGS := -DNPC_ENABLE_PERF
else
PERF_BUILD_SUFFIX :=
PERF_CPPFLAGS :=
endif
PERF_BUILD_METADATA := $(abspath $(BUILD_DIR)/perf_build_metadata.txt)
PERF_SYNTH := $(abspath $(BUILD_DIR)/synth.txt)
YSYXSOC_DIR = ../ysyxSoC
YSYXSOC_PERIP_DIR = $(YSYXSOC_DIR)/perip
YSYXSOC_PERIP_INCDIRS = \
	$(YSYXSOC_PERIP_DIR)/uart16550/rtl \
	$(YSYXSOC_PERIP_DIR)/spi/rtl
YSYXSOC_FULL_V=$(YSYXSOC_DIR)/build/ysyxSoCFull.v
# ysyxSoCFull.v 只实例化外设黑盒，外设 RTL 需要单独加入 Verilator 源列表。
YSYXSOC_PERIP_VSRCS=$(shell find $(YSYXSOC_PERIP_DIR) -type f -name '*.v' | sort)
#仿照Verilog版本的makefile
# ../Makefile is included near the end of this file, after make has already
# expanded target names.  Give the local build its canonical default here so
# targets do not accidentally become build/ and build/_npc.
STUID ?= ysyx_26030103
TOPNAME=$(STUID)
SOC_TOPNAME=ysyxSoCFull

# 固定 RV32E 构建目录与 Verilator 产物路径。perf/非 perf 分开，避免互相覆盖。
RTL_BUILD_DIR = $(BUILD_DIR)/rtl$(PERF_BUILD_SUFFIX)
OBJ_DIR = $(BUILD_DIR)/obj$(PERF_BUILD_SUFFIX)
BIN = $(BUILD_DIR)/$(SOC_TOPNAME)$(PERF_BUILD_SUFFIX)
LEGACY_BIN = $(BUILD_DIR)/$(TOPNAME)$(PERF_BUILD_SUFFIX)
VSRCS = $(YSYXSOC_FULL_V) $(RTL_BUILD_DIR)/RISCV.sv $(YSYXSOC_PERIP_VSRCS)
VINCDIRS = $(YSYXSOC_PERIP_INCDIRS)
VM_PREFIX = $(OBJ_DIR)/V$(SOC_TOPNAME)

CSRC_DIR=./csrc
CSRCS=$(shell find $(CSRC_DIR) -path "$(CSRC_DIR)/tools/cachesim" -prune -o -name "*.cpp" -print 2>/dev/null)
ifeq ($(NPC_PERF),y)
else
CSRCS := $(filter-out $(CSRC_DIR)/sim/PerfCounterAccumulator.cpp $(CSRC_DIR)/sim/PerfCounterDescriptors.cpp,$(CSRCS))
endif

# 完整 SoC 按固定 RV32E 参数生成。

VERILATOR=verilator
remove_quote = $(patsubst "%",%,$(1))
NPROC_MAX := $(shell nproc 2>/dev/null || echo 4)
ifneq ($(BUILD_THREADS),)
NPROC_REQ := $(call remove_quote,$(BUILD_THREADS))
else
NPROC_REQ := 0
endif
NPROC := $(shell if [ "$(NPROC_REQ)" -eq 0 ] 2>/dev/null || [ "$(NPROC_REQ)" -gt "$(NPROC_MAX)" ] 2>/dev/null; then echo $(NPROC_MAX); else echo $(NPROC_REQ); fi)
ifneq ($(SIM_THREADS),)
SIM_THREADS_REQ := $(call remove_quote,$(SIM_THREADS))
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
