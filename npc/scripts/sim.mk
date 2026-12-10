# ============================================================================
# Verilator 构建、运行与测试
# ============================================================================

clean:
	-@rm -rf "$(BUILD_DIR)" itrace.txt

CACHESIM_DIR  := $(CSRC_DIR)/tools/cachesim
CACHESIM_BIN  := $(CACHESIM_DIR)/build/cachesim

$(CACHESIM_BIN):
	@cmake -B $(CACHESIM_DIR)/build -S $(CACHESIM_DIR) \
		&& cmake --build $(CACHESIM_DIR)/build

.PHONY: cachesim
cachesim: $(CACHESIM_BIN)
	@rm -f itrace.txt
	@$(MAKE) run ITRACE=y file=$(file)
	@echo ""
	@echo "cachesim 结果："
	@$(CACHESIM_BIN) itrace.txt

.PHONY: cachesim_dse
cachesim_dse: $(CACHESIM_BIN)
	@rm -f itrace.txt
	@$(MAKE) run ITRACE=y file=$(file)
	@echo ""
	@echo "cachesim DSE 探索中..."
	@$(CACHESIM_BIN) --dse itrace.txt

.PHONY: verilog help reformat checkformat clean synth perf run-perf difftest sim simtest

# 与 run 完全相同的参数/运行流程，但打开性能计数器并生成 perf RTL。
run-perf:
	@$(MAKE) --no-print-directory run NPC_PERF=y \
		file='$(file)' elf='$(elf)' diff='$(diff)' NPC_BATCH='$(NPC_BATCH)'

# 启用 DiffTest 运行；等价于 make run DIFFTEST=y diff=<ref.so>。
difftest:
	@$(MAKE) --no-print-directory run DIFFTEST=y \
		file='$(file)' elf='$(elf)' diff='$(diff)' NPC_BATCH='$(NPC_BATCH)'

# 2607 讲义 E4 要求的默认 sim 入口：保留 git_commit 追踪。
# 无 file= 时只构建仿真器；带 file= 时构建后直接运行。
sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@$(MAKE) --no-print-directory simtest
	@if [ -n "$(file)" ]; then \
		$(MAKE) --no-print-directory run file='$(file)' elf='$(elf)' diff='$(diff)'; \
	else \
		printf 'simulator built: %s\n' '$(BIN)'; \
		printf 'run: make sim file=<bin> [elf=<elf>] [diff=<ref.so>]\n'; \
	fi

$(RTL_BUILD_DIR)/RISCV.sv: $(NPC_VERILOG_PREREQ)
	@test -f $@ || { \
		echo "错误：缺少 $@；Elaborate 没有生成 RISCV.sv" >&2; \
		exit 1; \
	}

simtest: $(NPC_VERILOG_PREREQ) $(VSRCS) $(CSRCS) $(VERILATOR_BUILD_WRAPPER) $(NVBOARD_AUTOBIND)
	$(VERILATOR) $(VERILATOR_COMPILER) -MMD -cc $(VERILATOR_THREADS) $(VERILATOR_OUTPUT_SPLIT) \
		$(VERILATOR_OPT_FLAG) $(VERILATOR_WARN_FLAGS) $(VERILATOR_X_ASSIGN) $(VERILATOR_X_INITIAL) $(VERILATOR_ASSERT) \
		--timescale "1ns/1ns" --no-timing \
		$(VERILATOR_TRACE) $(VERILATOR_PROF) $(VERILATOR_AUTOFLUSH) $(VERILATOR_COVERAGE) \
		$(addprefix -I,$(VINCDIRS)) \
		--top-module $(SOC_TOPNAME) \
		$(VSRCS) $(CSRCS) $(NVBOARD_AUTOBIND) \
		$(addprefix -CFLAGS , $(VERILATOR_CFLAGS)) \
		-LDFLAGS -lcapstone -LDFLAGS -lreadline -LDFLAGS -ldl $(if $(STDLIB_FLAG),-LDFLAGS $(STDLIB_FLAG),) $(if $(filter y,$(STDLIB_LIBCXX)),-LDFLAGS -lc++ -LDFLAGS -lc++abi,) $(NVBOARD_LDFLAGS) \
		--Mdir $(OBJ_DIR) \
		--exe -o $(abspath $(BIN))
	$(MAKE) -C $(OBJ_DIR) -f $(VERILATOR_BUILD_WRAPPER) -j $(NPROC) \
		VERILATOR_GENERATED_MK=$(VERILATOR_GENERATED_MK) \
		CXX=$(CXX) LINK=$(CXX) \
		NPC_USER_CXXFLAGS='$(USER_CXXFLAGS)' \
		NPC_CSRC_DIR='$(abspath $(CSRC_DIR))' \
		STDLIB_LIBCXX='$(STDLIB_LIBCXX)' \
		default
# 功能开关变化时强制重新生成 Verilator 模型。
FEATURE_STAMP := $(BUILD_DIR)/.feature_flags
.PHONY: feature-stamp-force
feature-stamp-force:
$(FEATURE_STAMP): feature-stamp-force
	@mkdir -p $(@D)
	@printf '%s\n' \
		'SDB=$(SDB)' \
		'WATCHPOINT=$(WATCHPOINT)' \
		'DIFFTEST=$(DIFFTEST)' \
		'FTRACE=$(FTRACE)' \
		'ITRACE=$(ITRACE)' \
		'NVBOARD=$(NVBOARD)' \
		'TRACE=$(TRACE)' > $@.tmp
	@if test -f $@ && cmp -s $@.tmp $@; then rm -f $@.tmp; else mv -f $@.tmp $@; fi

$(BIN): $(NPC_VERILOG_PREREQ) $(VSRCS) $(CSRCS) $(VERILATOR_BUILD_WRAPPER) $(NVBOARD_AUTOBIND) $(FEATURE_STAMP)
	$(VERILATOR) $(VERILATOR_COMPILER) -MMD -cc $(VERILATOR_THREADS) $(VERILATOR_OUTPUT_SPLIT) \
		$(VERILATOR_OPT_FLAG) $(VERILATOR_WARN_FLAGS) $(VERILATOR_X_ASSIGN) $(VERILATOR_X_INITIAL) $(VERILATOR_ASSERT) \
		--timescale "1ns/1ns" --no-timing \
		$(VERILATOR_TRACE) $(VERILATOR_PROF) $(VERILATOR_AUTOFLUSH) $(VERILATOR_COVERAGE) \
		$(addprefix -I,$(VINCDIRS)) \
		--top-module $(SOC_TOPNAME) \
		$(VSRCS) $(CSRCS) $(NVBOARD_AUTOBIND) \
		$(addprefix -CFLAGS , $(VERILATOR_CFLAGS)) \
		-LDFLAGS -lcapstone -LDFLAGS -lreadline -LDFLAGS -ldl $(if $(STDLIB_FLAG),-LDFLAGS $(STDLIB_FLAG),) $(if $(filter y,$(STDLIB_LIBCXX)),-LDFLAGS -lc++ -LDFLAGS -lc++abi,) $(NVBOARD_LDFLAGS) \
		--Mdir $(OBJ_DIR) \
		--exe -o $(abspath $(BIN))
	$(MAKE) -C $(OBJ_DIR) -f $(VERILATOR_BUILD_WRAPPER) -j $(NPROC) \
		VERILATOR_GENERATED_MK=$(VERILATOR_GENERATED_MK) \
		CXX=$(CXX) LINK=$(CXX) \
		NPC_USER_CXXFLAGS='$(USER_CXXFLAGS)' \
		NPC_CSRC_DIR='$(abspath $(CSRC_DIR))' \
		STDLIB_LIBCXX='$(STDLIB_LIBCXX)' \
		default
# arch-test / CI 通过递归 make 调用 run 时没有交互终端。SDB 在 EOF 上会
# 立刻退出并报告“未触发陷阱”，程序实际根本没跑；这里在非 tty 下自动加
# --batch。NPC_BATCH=y/n 可强制批处理或强制交互（例如要手工喂 SDB 命令）。
ifeq ($(SDB),y)
ifeq ($(strip $(NPC_BATCH)),)
NPC_BATCH := auto
endif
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
