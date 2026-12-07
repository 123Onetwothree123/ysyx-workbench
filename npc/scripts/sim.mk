# ============================================================================
# Verilator 构建、运行与测试
# ============================================================================

clean:
	-@rm -rf "$(CONFIG_BUILD_DIR)" \
		"$(LEGACY_BIN)" itrace.txt

CACHESIM_DIR  := $(CSRC_DIR)/tools/cachesim
CACHESIM_BIN  := $(CACHESIM_DIR)/build/cachesim

$(CACHESIM_BIN):
	@cmake -B $(CACHESIM_DIR)/build -S $(CACHESIM_DIR) \
		&& cmake --build $(CACHESIM_DIR)/build

.PHONY: cachesim
cachesim: $(CACHESIM_BIN)
	@rm -f itrace.txt
	@$(MAKE) run CONFIG_TRACE=y CONFIG_ITRACE=y CONFIG_ITRACE_WRITE_FILE=y file=$(file)
	@echo ""
	@echo "cachesim 结果："
	@$(CACHESIM_BIN) itrace.txt

.PHONY: cachesim_dse
cachesim_dse: $(CACHESIM_BIN)
	@rm -f itrace.txt
	@$(MAKE) run CONFIG_TRACE=y CONFIG_ITRACE=y CONFIG_ITRACE_WRITE_FILE=y file=$(file)
	@echo ""
	@echo "cachesim DSE 探索中..."
	@$(CACHESIM_BIN) --dse itrace.txt

.PHONY: test verilog help reformat checkformat clean synth perf

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@echo "Write this Makefile by yourself."

simtest: $(NPC_CONFIG_MODULE) $(PERF_GENERATED) $(NPC_VERILOG_PREREQ) $(YSYXSOC_FULL_V) $(CSRCS) $(VERILATOR_BUILD_WRAPPER) $(NVBOARD_AUTOBIND)
	$(VERILATOR) $(VERILATOR_COMPILER) -MMD -cc $(VERILATOR_THREADS) $(VERILATOR_OUTPUT_SPLIT) \
		$(VERILATOR_OPT_FLAG) $(VERILATOR_WARN_FLAGS) $(VERILATOR_X_ASSIGN) $(VERILATOR_X_INITIAL) $(VERILATOR_ASSERT) $(VERILATOR_FLASH_XIP_DEFINE) \
		--timescale "1ns/1ns" --no-timing \
		$(VERILATOR_TRACE) $(VERILATOR_PROF) $(VERILATOR_AUTOFLUSH) $(VERILATOR_COVERAGE) \
		$(addprefix -I,$(VINCDIRS)) \
		--top-module $(SOC_TOPNAME) \
		$(VSRCS) $(CSRCS) $(NVBOARD_AUTOBIND) \
		$(addprefix -CFLAGS , $(VERILATOR_CFLAGS)) \
		-LDFLAGS -lcapstone -LDFLAGS -lreadline -LDFLAGS -ldl $(if $(LTO_CFLAGS),-LDFLAGS $(LTO_CFLAGS),) $(if $(ASAN_CFLAGS),-LDFLAGS $(ASAN_CFLAGS),) $(if $(UBSAN_CFLAGS),-LDFLAGS $(UBSAN_CFLAGS),) $(if $(TSAN_CFLAGS),-LDFLAGS $(TSAN_CFLAGS),) $(if $(COVERAGE_CFLAGS),-LDFLAGS $(COVERAGE_CFLAGS),) $(if $(GPROF_CFLAGS),-LDFLAGS $(GPROF_CFLAGS),) $(if $(STDLIB_FLAG),-LDFLAGS $(STDLIB_FLAG),) $(if $(CONFIG_STDLIB_LIBCXX),-LDFLAGS -lc++ -LDFLAGS -lc++abi,) $(if $(LD_FLAG),-LDFLAGS $(LD_FLAG),) $(if $(GC_SECTIONS_LDFLAGS),-LDFLAGS $(GC_SECTIONS_LDFLAGS),) $(if $(CONFIG_CC_STRIP),-LDFLAGS -s,) $(NVBOARD_LDFLAGS) \
		--Mdir $(OBJ_DIR) \
		--exe -o $(abspath $(BIN))
	$(MAKE) -C $(OBJ_DIR) -f $(VERILATOR_BUILD_WRAPPER) -j $(NPROC) \
		VERILATOR_GENERATED_MK=$(VERILATOR_GENERATED_MK) \
		CXX=$(CXX) LINK=$(CXX) \
		NPC_USER_CXXFLAGS='$(USER_CXXFLAGS)' \
		NPC_CSRC_DIR='$(abspath $(CSRC_DIR))' \
		NPC_CONFIG_MODULE='$(abspath $(NPC_CONFIG_MODULE))' \
		NPC_IMAGE_LAYOUT_MODULE='$(abspath $(NPC_IMAGE_LAYOUT_MODULE))' \
		NPC_CONFIG_EFFECTIVE_JSON='$(abspath $(NPC_CONFIG_EFFECTIVE_JSON))' \
		NPC_PERF_GEN_DIR='$(PERF_GEN_DIR)' \
		default
$(BIN): $(NPC_CONFIG_MODULE) $(PERF_GENERATED) $(NPC_VERILOG_PREREQ) $(CSRCS) $(VERILATOR_BUILD_WRAPPER) $(NVBOARD_AUTOBIND) $(YSYXSOC_FULL_V)
	$(VERILATOR) $(VERILATOR_COMPILER) -MMD -cc $(VERILATOR_THREADS) $(VERILATOR_OUTPUT_SPLIT) \
		$(VERILATOR_OPT_FLAG) $(VERILATOR_WARN_FLAGS) $(VERILATOR_X_ASSIGN) $(VERILATOR_X_INITIAL) $(VERILATOR_ASSERT) $(VERILATOR_FLASH_XIP_DEFINE) \
		--timescale "1ns/1ns" --no-timing \
		$(VERILATOR_TRACE) $(VERILATOR_PROF) $(VERILATOR_AUTOFLUSH) $(VERILATOR_COVERAGE) \
		$(addprefix -I,$(VINCDIRS)) \
		--top-module $(SOC_TOPNAME) \
		$(VSRCS) $(CSRCS) $(NVBOARD_AUTOBIND) \
		$(addprefix -CFLAGS , $(VERILATOR_CFLAGS)) \
		-LDFLAGS -lcapstone -LDFLAGS -lreadline -LDFLAGS -ldl $(if $(LTO_CFLAGS),-LDFLAGS $(LTO_CFLAGS),) $(if $(ASAN_CFLAGS),-LDFLAGS $(ASAN_CFLAGS),) $(if $(UBSAN_CFLAGS),-LDFLAGS $(UBSAN_CFLAGS),) $(if $(TSAN_CFLAGS),-LDFLAGS $(TSAN_CFLAGS),) $(if $(COVERAGE_CFLAGS),-LDFLAGS $(COVERAGE_CFLAGS),) $(if $(GPROF_CFLAGS),-LDFLAGS $(GPROF_CFLAGS),) $(if $(STDLIB_FLAG),-LDFLAGS $(STDLIB_FLAG),) $(if $(CONFIG_STDLIB_LIBCXX),-LDFLAGS -lc++ -LDFLAGS -lc++abi,) $(if $(LD_FLAG),-LDFLAGS $(LD_FLAG),) $(if $(GC_SECTIONS_LDFLAGS),-LDFLAGS $(GC_SECTIONS_LDFLAGS),) $(if $(CONFIG_CC_STRIP),-LDFLAGS -s,) $(NVBOARD_LDFLAGS) \
		--Mdir $(OBJ_DIR) \
		--exe -o $(abspath $(BIN))
	$(MAKE) -C $(OBJ_DIR) -f $(VERILATOR_BUILD_WRAPPER) -j $(NPROC) \
		VERILATOR_GENERATED_MK=$(VERILATOR_GENERATED_MK) \
		CXX=$(CXX) LINK=$(CXX) \
		NPC_USER_CXXFLAGS='$(USER_CXXFLAGS)' \
		NPC_CSRC_DIR='$(abspath $(CSRC_DIR))' \
		NPC_CONFIG_MODULE='$(abspath $(NPC_CONFIG_MODULE))' \
		NPC_IMAGE_LAYOUT_MODULE='$(abspath $(NPC_IMAGE_LAYOUT_MODULE))' \
		NPC_CONFIG_EFFECTIVE_JSON='$(abspath $(NPC_CONFIG_EFFECTIVE_JSON))' \
		NPC_PERF_GEN_DIR='$(PERF_GEN_DIR)' \
		default
# arch-test / CI 通过递归 make 调用 run 时没有交互终端。SDB 在 EOF 上会
# 立刻退出并报告“未触发陷阱”，程序实际根本没跑；这里在非 tty 下自动加
# --batch。NPC_BATCH=y/n 可强制批处理或强制交互（例如要手工喂 SDB 命令）。
ifeq ($(CONFIG_SDB),y)
NPC_BATCH ?= auto
ifeq ($(NPC_BATCH),auto)
NPC_BATCH_FLAG = $$(if [ -t 0 ]; then :; else printf '%s' --batch; fi)
else ifeq ($(filter y Y yes YES true TRUE 1,$(NPC_BATCH)),)
NPC_BATCH_FLAG =
else
NPC_BATCH_FLAG = --batch
endif
else
NPC_BATCH_FLAG =
endif

run: $(BIN)
	$(BIN) $(file) $(if $(elf),--elf $(elf),) $(if $(diff),--diff $(diff),) $(NPC_BATCH_FLAG) 2>&1
