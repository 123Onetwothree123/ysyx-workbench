# ============================================================================
# Chisel/FIRRTL/Verilog 生成与 ysyxSoC RTL
# ============================================================================

HELP_TARGETS_RTL := verilog reformat checkformat bsp
HELP_USAGE_verilog := make verilog
HELP_DESC_verilog := Chisel/FIRRTL 生成 SoC RTL
HELP_USAGE_reformat := make reformat
HELP_DESC_reformat := scalafmt 格式化 Scala 源码
HELP_USAGE_checkformat := make checkformat
HELP_DESC_checkformat := 检查 Scala 格式
HELP_USAGE_bsp := make bsp
HELP_DESC_bsp := 生成 Mill BSP 配置，供编辑器使用

verilog:
	$(call git_commit, "generate verilog")
	mkdir -p $(RTL_BUILD_DIR)
	env NPC_PERF='$(NPC_PERF)' NPC_DEBUG='$(NPC_DEBUG)' \
		mill -i runMain RISCV.Elaborate --target-dir $(RTL_BUILD_DIR)

reformat:
	mill -i __.reformat

checkformat:
	mill -i __.checkFormat

bsp:
	mill -i mill.bsp.BSP/install

# Always enter the SoC sub-build.  Its own config stamp and Scala dependencies
# decide whether regeneration is necessary; checking only for the final file
# here would otherwise reuse stale RTL after a CPU port or CHIPLINK change.
.PHONY: verilog reformat checkformat bsp ysyxSoC-verilog-force
ysyxSoC-verilog-force:

$(YSYXSOC_FULL_V): ysyxSoC-verilog-force
	@echo "[ysyxSoC] (re)building ysyxSoC ..."
	@$(MAKE) -C $(YSYXSOC_DIR) \
		NPC_PERF='$(NPC_PERF)' \
		NPC_DEBUG='$(NPC_DEBUG)' \
		verilog
