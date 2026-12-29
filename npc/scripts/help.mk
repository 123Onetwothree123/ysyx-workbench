# ============================================================================
# 用户命令入口：make help
# ============================================================================
.PHONY: help

help:
	@printf '%s\n' \
	  'NPC 常用 make 命令' \
	  'RTL：'
	@$(foreach t,$(HELP_TARGETS_RTL),printf '  %-42s %s\n' '$(HELP_USAGE_$(t))' '$(HELP_DESC_$(t))';)
	@printf '\n%s\n' '仿真/运行：'
	@$(foreach t,$(HELP_TARGETS_SIM),printf '  %-42s %s\n' '$(HELP_USAGE_$(t))' '$(HELP_DESC_$(t))';)
	@printf '\n%s\n' '综合/性能：'
	@$(foreach t,$(HELP_TARGETS_PERF),printf '  %-42s %s\n' '$(HELP_USAGE_$(t))' '$(HELP_DESC_$(t))';)
	@printf '%s\n' \
	  '' \
	  '常用变量：' \
	  '  file=<bin>        要运行的镜像' \
	  '  diff=<ref.so>     DiffTest REF 动态库' \
	  '  DIFFTEST=y        启用 DiffTest（配合 make run）' \
	  '  TRACE=none|vcd|fst 生成 VCD/FST 波形（默认 none）' \
	  '  NPC_DEBUG=y        开启 debug/perf 端口与内部观测逻辑（默认关闭；SDB/DIFFTEST/NPC_PERF=y 时自动开启）' \
	  '  NPC_PERF=y         开启性能计数器/性能 RTL' \
	  '  SDB=y             启用 SDB' \
	  '  WATCHPOINT=y      启用监视点（需配合 SDB=y 使用）' \
	  '  NVBOARD=y         启用 NVBoard' \
	  '  PDK=<name>        Yosys 工艺库（固定 RV32E 构建默认 icsprout55）' \
	  '  BUILD_THREADS=<n> 编译线程数（默认 nproc）'
