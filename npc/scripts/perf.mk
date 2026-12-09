# ============================================================================
# 性能元数据、综合与 perf
# ============================================================================

# 性能计数器/信号表的唯一数据源是 params/perf/*.json；构建时生成普通
# C++ 模块，运行时不解析 JSON，也不生成任何 .def/.inc 宏表。
PERF_JSON_DIR := $(abspath params/perf)
PERF_GEN := $(abspath tools/PerfGen/perf_gen.py)
PERF_GEN_DIR := $(abspath $(BUILD_DIR)/generated/perf)
PERF_GENERATED := $(PERF_GEN_DIR)/PerfSignals.ixx \
	$(PERF_GEN_DIR)/PerfTables.ixx
PERF_JSON_SOURCES := $(PERF_JSON_DIR)/signals.json \
	$(PERF_JSON_DIR)/counters.json

$(PERF_GENERATED) &: $(PERF_JSON_SOURCES) $(PERF_GEN)
	@mkdir -p "$(PERF_GEN_DIR)"
	python3 "$(PERF_GEN)" \
		--signals "$(PERF_JSON_DIR)/signals.json" \
		--counters "$(PERF_JSON_DIR)/counters.json" \
		--out-dir "$(PERF_GEN_DIR)"

.PHONY: perf-gen
perf-gen: $(PERF_GENERATED)
	@python3 "$(PERF_GEN)" \
		--signals "$(PERF_JSON_DIR)/signals.json" \
		--counters "$(PERF_JSON_DIR)/counters.json" --check

# The perf recipe's ordered sub-make reuses the RTL and metadata that its
# successful synth prerequisite just produced.  All ordinary binary targets
# retain the normal PHONY elaboration dependency.
.PHONY: perf-simulator-rebuild
perf-simulator-rebuild:

ifeq ($(PERF_SYNTH_READY),1)
NPC_VERILOG_PREREQ := perf-simulator-rebuild
else
NPC_VERILOG_PREREQ := verilog
endif

# 固定 RV32E 平台的性能摘要；配置来源是手写的 npc/csrc/NPCConfig.ixx。
PERF_CONFIG_SUMMARY = XLEN=32;SOC_XLEN=32;CHIPLINK=n;SDRAM_USE_AXI=y;SYNTH_FREQ=450

.PHONY: perf-build-metadata
perf-build-metadata: verilog
	@set -eu; \
	mkdir -p "$(dir $(PERF_BUILD_METADATA))"; \
	tmp="$(PERF_BUILD_METADATA).tmp.$$$$"; \
	summary='$(PERF_CONFIG_SUMMARY)'; \
	config_sha256=$$(sha256sum "$(abspath $(CSRC_DIR)/NPCConfig.ixx)" | cut -d' ' -f1); \
	soc_rtl="$(abspath $(RTL_BUILD_DIR)/RISCV.sv)"; \
	test -f "$$soc_rtl"; \
	soc_sha256=$$(sha256sum "$$soc_rtl" | cut -d' ' -f1); \
	commit=$$(git -C "$(NPC_HOME)" rev-parse --short=12 HEAD 2>/dev/null || printf '%s' unknown); \
	message=$$(git -C "$(NPC_HOME)" log -1 --format=%s 2>/dev/null || true); \
	if git_status=$$(git -C "$(NPC_HOME)" status --porcelain --untracked-files=normal 2>/dev/null); then \
		if test -z "$$git_status"; then dirty=0; else dirty=1; fi; \
	else \
		dirty=unknown; \
	fi; \
	{ \
		printf 'format=1\n'; \
		printf 'commit=%s\n' "$$commit"; \
		printf 'git_dirty=%s\n' "$$dirty"; \
		printf 'message=%s\n' "$$message"; \
		printf 'config_sha256=%s\n' "$$config_sha256"; \
		printf 'config_summary=%s\n' "$$summary"; \
		printf 'rtl_soc_sha256=%s\n' "$$soc_sha256"; \
		printf 'pdk=%s\n' "$(PDK_VALUE)"; \
	} > "$$tmp"; \
	if test -f "$(PERF_BUILD_METADATA)" && cmp -s "$$tmp" "$(PERF_BUILD_METADATA)"; then \
		rm -f "$$tmp"; \
	else \
		mv -f "$$tmp" "$(PERF_BUILD_METADATA)"; \
	fi


YOSYS_STA_HOME ?= $(abspath $(NPC_HOME)/../yosys-sta)
# Never place synthesis products in yosys-sta's repository-global result/
# directory.  Besides keeping custom BUILD_DIR builds self-contained, the
# identity subdirectory prevents two concurrent builds (or two synthesis
# strategies for the same RTL) from sharing a synth_stat.txt.
SYNTH_OUTPUT_BASE ?= $(abspath $(BUILD_DIR)/yosys-sta)
SYNTH_FREQ ?= 450
PDK ?= icsprout55
PDK_VALUE = $(PDK)
SYNTH_STRATEGY_TYPE ?= AREA
SYNTH_STRATEGY_IDX ?= 0
SYNTH_NOMAP ?= 0
SYNTH_NOABC ?= 0

SYNTH_DESIGN = RISCV
SYNTH_RTL_FILES = $(abspath $(RTL_BUILD_DIR)/RISCV.sv)

# The identity directory is deliberately reusable.  Publish an invalid
# manifest and delete the exact old area report before each run, so a failed
# synthesis or a missing new report cannot inherit a valid old measurement.
synth: verilog perf-build-metadata
	@echo "[perf] 综合 ($(SYNTH_DESIGN), $(SYNTH_FREQ)MHz, $(PDK_VALUE), strategy=$(SYNTH_STRATEGY_TYPE) $(SYNTH_STRATEGY_IDX), nomap=$(SYNTH_NOMAP), noabc=$(SYNTH_NOABC)) ..."

	@set -eu; \
	config_sha256=$$(sed -n 's/^config_sha256=//p' "$(PERF_BUILD_METADATA)"); \
	target=soc; \
	rtl_sha256=$$(sed -n 's/^rtl_soc_sha256=//p' "$(PERF_BUILD_METADATA)"); \
	test -n "$$config_sha256"; \
	test -n "$$rtl_sha256"; \
	synth_output="$(SYNTH_OUTPUT_BASE)/$$target-$$config_sha256-$$rtl_sha256"; \
	SYNTH_STAT="$$synth_output/$(SYNTH_DESIGN)-$(SYNTH_FREQ)MHz-$(PDK_VALUE)/synth_stat.txt"; \
	mkdir -p "$(dir $(PERF_SYNTH))"; \
	tmp="$(PERF_SYNTH).tmp.$$$$"; \
	{ \
		printf 'format=2\n'; \
		printf 'target=%s\n' "$$target"; \
		printf 'pdk=%s\n' "$(PDK_VALUE)"; \
		printf 'config_sha256=%s\n' "$$config_sha256"; \
		printf 'rtl_sha256=%s\n' "$$rtl_sha256"; \
		printf 'measurement_valid=0\n'; \
		printf 'frequency_mhz=%s\n' "$(SYNTH_FREQ)"; \
		printf 'area_um2=0\n'; \
	} > "$$tmp"; \
	mv -f "$$tmp" "$(PERF_SYNTH)"; \
	rm -f "$$SYNTH_STAT"; \
	export SYNTH_STRATEGY_TYPE=$(SYNTH_STRATEGY_TYPE); \
	export SYNTH_STRATEGY_IDX=$(SYNTH_STRATEGY_IDX); \
	export SYNTH_NOMAP=$(SYNTH_NOMAP); \
	export SYNTH_NOABC=$(SYNTH_NOABC); \
	$(MAKE) -C $(YOSYS_STA_HOME) syn \
		PDK=$(PDK_VALUE) \
		DESIGN=$(SYNTH_DESIGN) \
		RTL_FILES="$(SYNTH_RTL_FILES)" \
		CLK_FREQ_MHZ=$(SYNTH_FREQ) \
		O="$$synth_output"
	@set -eu; \
	config_sha256=$$(sed -n 's/^config_sha256=//p' "$(PERF_BUILD_METADATA)"); \
	target=soc; \
	rtl_sha256=$$(sed -n 's/^rtl_soc_sha256=//p' "$(PERF_BUILD_METADATA)"); \
	test -n "$$config_sha256"; \
	test -n "$$rtl_sha256"; \
	synth_output="$(SYNTH_OUTPUT_BASE)/$$target-$$config_sha256-$$rtl_sha256"; \
	SYNTH_STAT="$$synth_output/$(SYNTH_DESIGN)-$(SYNTH_FREQ)MHz-$(PDK_VALUE)/synth_stat.txt"; \
	area=0; \
	measurement_valid=0; \
	if test -f "$$SYNTH_STAT"; then \
		candidate=$$(awk '/Chip area/ {print $$6; exit}' "$$SYNTH_STAT"); \
		if test -n "$$candidate"; then \
			area="$$candidate"; \
			measurement_valid=1; \
		fi; \
	fi; \
	mkdir -p "$(dir $(PERF_SYNTH))"; \
	tmp="$(PERF_SYNTH).tmp.$$$$"; \
	{ \
		printf 'format=2\n'; \
		printf 'target=%s\n' "$$target"; \
		printf 'pdk=%s\n' "$(PDK_VALUE)"; \
		printf 'config_sha256=%s\n' "$$config_sha256"; \
		printf 'rtl_sha256=%s\n' "$$rtl_sha256"; \
		printf 'measurement_valid=%s\n' "$$measurement_valid"; \
		printf 'frequency_mhz=%s\n' "$(SYNTH_FREQ)"; \
		printf 'area_um2=%s\n' "$$area"; \
	} > "$$tmp"; \
	mv -f "$$tmp" "$(PERF_SYNTH)"

YOSYS_STA_RESULT = $(NPC_HOME)/yosys-sta-result

yosys-sta: verilog perf-build-metadata
	@echo "[yosys-sta] 全流程 syn+sta ($(SYNTH_DESIGN), $(SYNTH_FREQ)MHz, $(PDK_VALUE)) ..."
	@set -eu; \
	config_sha256=$$(sed -n 's/^config_sha256=//p' "$(PERF_BUILD_METADATA)"); \
	target=soc; \
	rtl_sha256=$$(sed -n 's/^rtl_soc_sha256=//p' "$(PERF_BUILD_METADATA)"); \
	test -n "$$config_sha256"; \
	test -n "$$rtl_sha256"; \
	synth_output="$(SYNTH_OUTPUT_BASE)/$$target-$$config_sha256-$$rtl_sha256"; \
	export SYNTH_STRATEGY_TYPE=$(SYNTH_STRATEGY_TYPE); \
	export SYNTH_STRATEGY_IDX=$(SYNTH_STRATEGY_IDX); \
	export SYNTH_NOMAP=$(SYNTH_NOMAP); \
	export SYNTH_NOABC=$(SYNTH_NOABC); \
	$(MAKE) -C $(YOSYS_STA_HOME) syn sta \
		PDK=$(PDK_VALUE) \
		DESIGN=$(SYNTH_DESIGN) \
		RTL_FILES="$(SYNTH_RTL_FILES)" \
		CLK_FREQ_MHZ=$(SYNTH_FREQ) \
		O="$$synth_output"
	@config_sha256=$$(sed -n 's/^config_sha256=//p' "$(PERF_BUILD_METADATA)"); \
	target=soc; \
	rtl_sha256=$$(sed -n 's/^rtl_soc_sha256=//p' "$(PERF_BUILD_METADATA)"); \
	SRC_DIR="$(SYNTH_OUTPUT_BASE)/$$target-$$config_sha256-$$rtl_sha256/$(SYNTH_DESIGN)-$(SYNTH_FREQ)MHz-$(PDK_VALUE)"; \
	TS_DIR="$(YOSYS_STA_RESULT)/$$(date +%Y%m%d-%H%M%S)"; \
	set -o pipefail; \
	mkdir -p "$$TS_DIR" && \
	tar -C "$$SRC_DIR" --exclude='yosys.log' --exclude='sta.log' --exclude='*.v' --exclude='*.v.sim' -cf - . | tar -C "$$TS_DIR" -xf - && \
	find "$$SRC_DIR" -type f \( -name '*.v' -o -name '*.v.sim' \) -delete && \
	echo "[yosys-sta] 结果已保存到 $$TS_DIR"

perf:
	@$(MAKE) --no-print-directory NPC_PERF=y perf-run \
		file='$(file)' elf='$(elf)' diff='$(diff)'

.PHONY: perf-run
perf-run: synth
	@$(MAKE) --no-print-directory run-perf PERF_SYNTH_READY=1 \
		file='$(file)' elf='$(elf)' diff='$(diff)'
