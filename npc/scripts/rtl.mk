# ============================================================================
# Chisel/FIRRTL/Verilog 生成与 ysyxSoC RTL
# ============================================================================

verilog: $(NPC_CONFIG_MODULE) $(NPC_CONFIG_TYPED_JSON)
	$(call git_commit, "generate verilog")
	mkdir -p $(CONFIG_BUILD_DIR)
	env NPC_CONFIG_JSON='$(NPC_CONFIG_TYPED_JSON)' \
		mill -i runMain Elaborate --target-dir $(CONFIG_BUILD_DIR)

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

$(YSYXSOC_FULL_V): ysyxsoc-verilog-force $(NPC_CONFIG_TYPED_JSON)
	@echo "[ysyxSoC] (re)building ysyxSoC ..."
	@$(MAKE) -C $(YSYXSOC_DIR) \
		NPC_CONFIG_JSON='$(NPC_CONFIG_TYPED_JSON)' \
		$(YSYXSOC_FLASH_XIP_ENV) \
		verilog
