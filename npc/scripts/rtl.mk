# ============================================================================
# Chisel/FIRRTL/Verilog 生成与 ysyxSoC RTL
# ============================================================================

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
.PHONY: ysyxsoc-verilog-force
ysyxSoC-verilog-force:

$(YSYXSOC_FULL_V): ysyxsoc-verilog-force
	@echo "[ysyxSoC] (re)building ysyxSoC ..."
	@$(MAKE) -C $(YSYXSOC_DIR) \
		NPC_PERF='$(NPC_PERF)' \
		NPC_DEBUG='$(NPC_DEBUG)' \
		verilog
