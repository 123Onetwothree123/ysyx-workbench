# ============================================================================
# 用户命令入口：make help
# ============================================================================
.PHONY: help

help:
	@printf '%s\n' \
	  'NPC 常用 make 命令' \
	  '' \
	  'RTL：' \
	  '  make verilog                             Chisel/FIRRTL 生成 SoC RTL' \
	  '  make reformat                            scalafmt 格式化 Scala 源码' \
	  '  make checkformat                         检查 Scala 格式' \
	  '  make bsp                                 生成 Mill BSP 配置，供编辑器使用' \
	  '' \
	  '仿真/运行：' \
	  '  make run file=<bin> [diff=<ref.so>]' \
	  '                                          构建并运行完整 SoC 仿真器' \
	  '  make sim file=<bin> [diff=<ref.so>]' \
	  '                                          无 file 只构建；带 file 继续运行（E4 入口）' \
	  '  make clean                               清理当前配置的构建产物' \
	  '' \
	  '综合/性能：' \
	  '  make synth                               用当前 PDK 做 Yosys 综合并生成面积报告' \
	  '  make yosys-sta                           Yosys + iEDA STA 全流程' \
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
	  '  BUILD_THREADS=<n> 编译线程数（默认 nproc）' \
	  '  SIM_THREADS=<n>   仿真线程数（默认 1）' \
	  '  mainargs=<arg>    AM 程序的 mainargs（由 AM 的 Makefile 使用）'
