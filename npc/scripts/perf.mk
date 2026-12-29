# ============================================================================
# 性能元数据与综合
# ============================================================================

# 性能计数器由 C++ 侧固定实现，不再依赖 JSON/PerfGen。

# 固定 RV32E 平台的性能摘要；配置来源是手写的 npc/csrc/NPCConfig.ixx。
PERF_CONFIG_SUMMARY = XLEN=32;SOC_XLEN=32;CHIPLINK=n;SDRAM_USE_AXI=y;SYNTH_FREQ=$(SYNTH_FREQ)

.PHONY: perf-build-metadata synth yosys-sta

HELP_TARGETS_PERF := synth yosys-sta
HELP_USAGE_synth := make synth
HELP_DESC_synth := 用当前 PDK 做 Yosys 综合并生成面积报告
HELP_USAGE_yosys-sta := make yosys-sta
HELP_DESC_yosys-sta := Yosys + iEDA STA 全流程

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
		printf 'pdk=%s\n' "$(PDK)"; \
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
SYNTH_STRATEGY_TYPE ?= AREA
SYNTH_STRATEGY_IDX ?= 0
SYNTH_NOMAP ?= 0
SYNTH_NOABC ?= 0

SYNTH_DESIGN = RISCV
SYNTH_RTL_FILES = $(abspath $(RTL_BUILD_DIR)/RISCV.sv)

PERF_LOAD_METADATA = config_sha256=$$(sed -n 's/^config_sha256=//p' "$(PERF_BUILD_METADATA)"); target=soc; rtl_sha256=$$(sed -n 's/^rtl_soc_sha256=//p' "$(PERF_BUILD_METADATA)"); test -n "$$config_sha256"; test -n "$$rtl_sha256"; synth_output="$(SYNTH_OUTPUT_BASE)/$$target-$$config_sha256-$$rtl_sha256"; SYNTH_STAT="$$synth_output/$(SYNTH_DESIGN)-$(SYNTH_FREQ)MHz-$(PDK)/synth_stat.txt"
PERF_STRATEGY_EXPORTS = export SYNTH_STRATEGY_TYPE=$(SYNTH_STRATEGY_TYPE); export SYNTH_STRATEGY_IDX=$(SYNTH_STRATEGY_IDX); export SYNTH_NOMAP=$(SYNTH_NOMAP); export SYNTH_NOABC=$(SYNTH_NOABC)
PERF_YOSYS_STA_ARGS = PDK=$(PDK) DESIGN=$(SYNTH_DESIGN) RTL_FILES="$(SYNTH_RTL_FILES)" CLK_FREQ_MHZ=$(SYNTH_FREQ) O="$$synth_output"
PERF_SYNTH_BASE_FIELDS = printf 'format=2\n'; printf 'target=%s\n' "$$target"; printf 'pdk=%s\n' "$(PDK)"; printf 'config_sha256=%s\n' "$$config_sha256"; printf 'rtl_sha256=%s\n' "$$rtl_sha256"

# The identity directory is deliberately reusable.  Publish an invalid
# manifest and delete the exact old area report before each run, so a failed
# synthesis or a missing new report cannot inherit a valid old measurement.
synth: verilog perf-build-metadata
	@echo "[perf] 综合 ($(SYNTH_DESIGN), $(SYNTH_FREQ)MHz, $(PDK), strategy=$(SYNTH_STRATEGY_TYPE) $(SYNTH_STRATEGY_IDX), nomap=$(SYNTH_NOMAP), noabc=$(SYNTH_NOABC)) ..."

	@set -eu; \
	$(PERF_LOAD_METADATA); \
	mkdir -p "$(dir $(PERF_SYNTH))"; \
	tmp="$(PERF_SYNTH).tmp.$$$$"; \
	{ \
		$(PERF_SYNTH_BASE_FIELDS); \
		printf 'measurement_valid=0\n'; \
		printf 'frequency_mhz=%s\n' "$(SYNTH_FREQ)"; \
		printf 'area_um2=0\n'; \
	} > "$$tmp"; \
	mv -f "$$tmp" "$(PERF_SYNTH)"; \
	rm -f "$$SYNTH_STAT"; \
	$(PERF_STRATEGY_EXPORTS); \
	$(MAKE) -C $(YOSYS_STA_HOME) syn $(PERF_YOSYS_STA_ARGS)
	@set -eu; \
	$(PERF_LOAD_METADATA); \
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
		$(PERF_SYNTH_BASE_FIELDS); \
		printf 'measurement_valid=%s\n' "$$measurement_valid"; \
		printf 'frequency_mhz=%s\n' "$(SYNTH_FREQ)"; \
		printf 'area_um2=%s\n' "$$area"; \
	} > "$$tmp"; \
	mv -f "$$tmp" "$(PERF_SYNTH)"

YOSYS_STA_RESULT = $(NPC_HOME)/yosys-sta-result

yosys-sta: verilog perf-build-metadata
	@echo "[yosys-sta] 全流程 syn+sta ($(SYNTH_DESIGN), $(SYNTH_FREQ)MHz, $(PDK)) ..."
	@set -eu; \
	$(PERF_LOAD_METADATA); \
	$(PERF_STRATEGY_EXPORTS); \
	$(MAKE) -C $(YOSYS_STA_HOME) syn sta $(PERF_YOSYS_STA_ARGS)
	@set -eu; \
	$(PERF_LOAD_METADATA); \
	SRC_DIR="$$synth_output/$(SYNTH_DESIGN)-$(SYNTH_FREQ)MHz-$(PDK)"; \
	TS_DIR="$(YOSYS_STA_RESULT)/$$(date +%Y%m%d-%H%M%S)"; \
	set -o pipefail; \
	mkdir -p "$$TS_DIR" && \
	tar -C "$$SRC_DIR" --exclude='yosys.log' --exclude='sta.log' --exclude='*.v' --exclude='*.v.sim' -cf - . | tar -C "$$TS_DIR" -xf - && \
	find "$$SRC_DIR" -type f \( -name '*.v' -o -name '*.v.sim' \) -delete && \
	echo "[yosys-sta] 结果已保存到 $$TS_DIR"
