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
	  '  make run file=<bin> [elf=<elf>] [diff=<ref.so>]' \
	  '                                          构建并运行完整 SoC 仿真器' \
	  '  make run-perf file=<bin> [elf=<elf>] [diff=<ref.so>]' \
	  '                                          同 run，但开启性能计数器/性能 RTL' \
	  '  make difftest file=<bin> diff=<ref.so> [elf=<elf>]' \
	  '                                          同 run，但启用 DiffTest' \
	  '  make simtest                             只构建 Verilator 仿真器，不运行' \
	  '  make cachesim file=<bin>                 运行 cachesim，分析 ICache 行为' \
	  '  make cachesim_dse file=<bin>             运行 cachesim 设计空间探索' \
	  '  make clean                               清理当前配置的构建产物' \
	  '' \
	  '综合/性能：' \
	  '  make synth                               用当前 PDK 做 Yosys 综合并生成面积报告' \
	  '  make yosys-sta                           Yosys + iEDA STA 全流程' \
	  '  make perf file=<bin> [elf=<elf>]         综合后运行性能测试' \
	  '' \
	  '常用变量：' \
	  '  file=<bin>        要运行的镜像' \
	  '  elf=<elf>         镜像对应的 ELF（符号/反汇编）' \
	  '  diff=<ref.so>     DiffTest REF 动态库' \
	  '  DIFFTEST=y        启用 DiffTest（也可直接用 make difftest）' \
	  '  FTRACE=y          启用 ftrace（需要 elf=<elf>）' \
	  '  ITRACE=y          启用 itrace（写 itrace.txt）' \
	  '  TRACE=none|vcd|fst 生成 VCD/FST 波形（默认 none）' \
	  '  SDB=y             启用 SDB' \
	  '  WATCHPOINT=y      启用监视点（需配合 SDB=y 使用）' \
	  '  NVBOARD=y         启用 NVBoard' \
	  '  PDK=<name>        Yosys 工艺库（固定 RV32E 构建默认 icsprout55）' \
	  '  BUILD_THREADS=<n> 编译线程数（默认 nproc）' \
	  '  SIM_THREADS=<n>   仿真线程数（默认 1）' \
	  '  mainargs=<arg>    AM 程序的 mainargs（由 AM 的 Makefile 使用）'
