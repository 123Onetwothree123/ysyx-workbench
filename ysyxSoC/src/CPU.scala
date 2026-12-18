package ysyx

import chisel3._
import chisel3.util._

import org.chipsalliance.cde.config.Parameters
import freechips.rocketchip.subsystem._
import freechips.rocketchip.amba.axi4._
import freechips.rocketchip.diplomacy._
import freechips.rocketchip.util._

object CPUAXI4BundleParameters {
  // ysyxSoC 固定为 RV32：CPU AXI4 地址和数据宽度都是 32 位。
  def apply(
      idBits: Int = ChipLinkParam.idBits
  ) = AXI4BundleParameters(
    addrBits = 32,
    dataBits = 32,
    idBits = idBits
  )
}

class RISCV(idBits: Int) extends BlackBox {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Reset())
    val io_interrupt = Input(Bool())
    // UART 中断进入 CPU 内部 PLIC source 10；与外部中断直连端口分离，
    // 避免 full-SoC 把 PLIC 路径伪装成一根 M/S 外部中断线。
    val io_UARTIRQ = Input(Bool())
    val io_master = AXI4Bundle(CPUAXI4BundleParameters(idBits))
    val io_slave = Flipped(AXI4Bundle(CPUAXI4BundleParameters(idBits)))
    // 加的接口，本来以为OSOC代码只要改一个学号就可以的，结果发现居然还得改，因为OSOC的文档讲了要把这个SOC作为顶层模块
    val io_trap_valid = Output(Bool())
    val io_trap_PC = Output(UInt(32.W))
    // sdb
    val io_debug_GPRRaddr = if (Config.enableDebug) Some(Input(UInt(5.W))) else None
    val io_debug_GPRRdata = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_GPRWen = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_debug_GPRWaddr = if (Config.enableDebug) Some(Output(UInt(5.W))) else None
    val io_debug_PC = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_NextPC = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_ArchPC = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_instructions = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    // mtrace
    val io_debug_MTraceValid = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_debug_MTracePC    = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_MTraceWen   = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_debug_MTraceAddress  = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_MTraceWdata = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_MTraceRdata = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_MTraceWidth = if (Config.enableDebug) Some(Output(UInt(2.W))) else None
    // Access Fault
    val io_debug_AccessFault = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_debug_AccessFaultPC = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_AccessFaultResponse = if (Config.enableDebug) Some(Output(UInt(2.W))) else None
    val io_debug_commit = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_debug_TrapValid = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_debug_TrapPC = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_TrapTarget = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_TrapCause = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    // 本次 trap 写入 mtval/stval 的最终值，与 trap_cause 同一拍锁存。
    val io_debug_TrapTval = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_CSRMstatus = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_CSRMtvec = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_CSRMepc = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_CSRMcause = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_TrapMstatus = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_TrapMtvec = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_TrapMepc = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    val io_debug_TrapMcause = if (Config.enableDebug) Some(Output(UInt(32.W))) else None
    // 性能计数器
    val io_perf_ifu_fetch  = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_exu_done   = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_load   = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_store  = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_alu_op     = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_mem_op     = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_csr_op     = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_branch_op  = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_exu_event_kind = if (Config.enableDebug) Some(Output(UInt(3.W))) else None
    val io_perf_ifu_stall_pipeline = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_ifu_stall_axi      = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_ifu_stall_redirect = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_execution_active   = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_active         = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_ifu_stall_ar       = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_ifu_stall_r        = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_ifu_stall_idle     = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_exu_stall_lsu      = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_load_active    = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_store_active   = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_stall_read_ar  = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_stall_read_r   = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_stall_write_req = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_lsu_stall_write_b  = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_icache_hit         = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_icache_miss        = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_idu_stall_raw         = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_idu_stall_raw_loaduse = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_idu_stall_raw_alu     = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_exu_idle_noinput      = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_mem_waitslot          = if (Config.enableDebug) Some(Output(Bool())) else None
    // 完整 DIC 架构计数器事件 ABI：与 npc/src/IO.scala
    // 同名、同宽，full-SoC 不再只导出早期的一小部分事件。
    val io_perf_axi_ar = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_axi_aw = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_axi_r = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_axi_w = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_axi_b = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_load_op = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_store_op = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_branch_taken = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_branch_not_taken = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_fence_op = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_system_op = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_icache_refill = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_timer_irq = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_external_irq = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_interrupt_taken = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_wbuf_full = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_wbuf_drain = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_csr_read = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_csr_write = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_redirect_branch = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_redirect_fence_i = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_redirect_trap = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_redirect_mret = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_illegal_inst = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_axi_stall = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_axi_error = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_csr_illegal = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_plic_claim = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_plic_complete = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_flush_cycle = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_wbuf_count = if (Config.enableDebug) Some(Output(UInt(5.W))) else None
    val io_perf_uncached_access = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_irq_pending = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_wfi_inst = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_bubble_cycle = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_issue_occupancy = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_retire_occupancy = if (Config.enableDebug) Some(Output(Bool())) else None
    val io_perf_icache_line_fill = if (Config.enableDebug) Some(Output(Bool())) else None
  })
}

class CPU(idBits: Int)(implicit p: Parameters) extends LazyModule {
  val masterNode = AXI4MasterNode(
    p(ExtIn)
      .map(params =>
        AXI4MasterPortParameters(
          masters = Seq(
            AXI4MasterParameters(name = "cpu", id = IdRange(0, 1 << idBits))
          )
        )
      )
      .toSeq
  )
  lazy val module = new Impl
  class Impl extends LazyModuleImp(this) {
    private def connect[T <: Data](target: Option[T], source: Option[T]): Unit =
      if (Config.enableDebug) {
        target.get := source.get
      }
    val (master, _) = masterNode.out(0)
    // CPU 黑盒的 AXI4 边界固定为 32 位地址、32 位数据。
    require(
      master.params.dataBits == 32,
      s"CPU AXI4 数据宽度 ${master.params.dataBits} 不是 32 位"
    )
    val interrupt = IO(Input(Bool()))
    val uart_irq = IO(Input(Bool()))
    val slave = IO(Flipped(AXI4Bundle(CPUAXI4BundleParameters(idBits))))

    val cpu = Module(new RISCV(idBits))
    cpu.io.clock := clock
    cpu.io.reset := reset
    cpu.io.io_interrupt := interrupt
    cpu.io.io_UARTIRQ := uart_irq
    cpu.io.io_slave <> slave
    master <> cpu.io.io_master

    // 新加的，为了实现仿真停止的，和上面注释一样，接上去的
    val trap_valid = IO(Output(Bool()))
    val trap_pc = IO(Output(UInt(32.W)))
    trap_valid := cpu.io.io_trap_valid
    trap_pc := cpu.io.io_trap_PC
    // sdb
    val debug_gpr_raddr = Option.when(Config.enableDebug)(IO(Input(UInt(5.W))))
    val debug_gpr_rdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_gpr_wen = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_gpr_waddr = Option.when(Config.enableDebug)(IO(Output(UInt(5.W))))
    val debug_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_next_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_arch_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))

    connect(cpu.io.io_debug_GPRRaddr, debug_gpr_raddr)
    connect(debug_gpr_rdata, cpu.io.io_debug_GPRRdata)
    connect(debug_gpr_wen, cpu.io.io_debug_GPRWen)
    connect(debug_gpr_waddr, cpu.io.io_debug_GPRWaddr)
    connect(debug_pc, cpu.io.io_debug_PC)
    connect(debug_next_pc, cpu.io.io_debug_NextPC)
    connect(debug_arch_pc, cpu.io.io_debug_ArchPC)
    val debug_instructions = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_instructions, cpu.io.io_debug_instructions)
    // mtrace
    val debug_mtrace_valid = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_mtrace_pc    = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_wen   = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_mtrace_addr  = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_wdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_rdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_width = Option.when(Config.enableDebug)(IO(Output(UInt(2.W))))
    connect(debug_mtrace_valid, cpu.io.io_debug_MTraceValid)
    connect(debug_mtrace_pc, cpu.io.io_debug_MTracePC)
    connect(debug_mtrace_wen, cpu.io.io_debug_MTraceWen)
    connect(debug_mtrace_addr, cpu.io.io_debug_MTraceAddress)
    connect(debug_mtrace_wdata, cpu.io.io_debug_MTraceWdata)
    connect(debug_mtrace_rdata, cpu.io.io_debug_MTraceRdata)
    connect(debug_mtrace_width, cpu.io.io_debug_MTraceWidth)
    // Access Fault
    val debug_access_fault = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(debug_access_fault, cpu.io.io_debug_AccessFault)
    val debug_access_fault_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_access_fault_pc, cpu.io.io_debug_AccessFaultPC)
    val debug_access_fault_resp = Option.when(Config.enableDebug)(IO(Output(UInt(2.W))))
    connect(debug_access_fault_resp, cpu.io.io_debug_AccessFaultResponse)
    val debug_commit = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(debug_commit, cpu.io.io_debug_commit)
    val debug_trap_valid = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_trap_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_target = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_cause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_trap_valid, cpu.io.io_debug_TrapValid)
    connect(debug_trap_pc, cpu.io.io_debug_TrapPC)
    connect(debug_trap_target, cpu.io.io_debug_TrapTarget)
    connect(debug_trap_cause, cpu.io.io_debug_TrapCause)
    // tval 与 cause 同拍直连，不在 SoC 侧拼接。
    val debug_trap_tval = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_trap_tval, cpu.io.io_debug_TrapTval)
    val debug_csr_mstatus = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mtvec = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mepc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mcause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mstatus = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mtvec = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mepc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mcause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_csr_mstatus, cpu.io.io_debug_CSRMstatus)
    connect(debug_csr_mtvec, cpu.io.io_debug_CSRMtvec)
    connect(debug_csr_mepc, cpu.io.io_debug_CSRMepc)
    connect(debug_csr_mcause, cpu.io.io_debug_CSRMcause)
    connect(debug_trap_mstatus, cpu.io.io_debug_TrapMstatus)
    connect(debug_trap_mtvec, cpu.io.io_debug_TrapMtvec)
    connect(debug_trap_mepc, cpu.io.io_debug_TrapMepc)
    connect(debug_trap_mcause, cpu.io.io_debug_TrapMcause)
    // 性能计数器
    val perf_mem_waitslot = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_mem_waitslot, cpu.io.io_perf_mem_waitslot)
    val perf_ifu_fetch = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_fetch, cpu.io.io_perf_ifu_fetch)
    val perf_exu_done = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_done, cpu.io.io_perf_exu_done)
    val perf_lsu_load = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_load, cpu.io.io_perf_lsu_load)
    val perf_lsu_store = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_store, cpu.io.io_perf_lsu_store)
    val perf_alu_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_alu_op, cpu.io.io_perf_alu_op)
    val perf_mem_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_mem_op, cpu.io.io_perf_mem_op)
    val perf_csr_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_op, cpu.io.io_perf_csr_op)
    val perf_branch_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_op, cpu.io.io_perf_branch_op)
    val perf_exu_event_kind = Option.when(Config.enableDebug)(IO(Output(UInt(3.W))))
    connect(perf_exu_event_kind, cpu.io.io_perf_exu_event_kind)
    val perf_ifu_stall_pipeline = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_pipeline, cpu.io.io_perf_ifu_stall_pipeline)
    val perf_ifu_stall_axi = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_axi, cpu.io.io_perf_ifu_stall_axi)
    val perf_ifu_stall_redirect = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_redirect, cpu.io.io_perf_ifu_stall_redirect)
    val perf_execution_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_execution_active, cpu.io.io_perf_execution_active)
    val perf_lsu_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_active, cpu.io.io_perf_lsu_active)
    val perf_ifu_stall_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_ar, cpu.io.io_perf_ifu_stall_ar)
    val perf_ifu_stall_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_r, cpu.io.io_perf_ifu_stall_r)
    val perf_ifu_stall_idle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_idle, cpu.io.io_perf_ifu_stall_idle)
    val perf_exu_stall_lsu = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_stall_lsu, cpu.io.io_perf_exu_stall_lsu)
    val perf_lsu_load_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_load_active, cpu.io.io_perf_lsu_load_active)
    val perf_lsu_store_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_store_active, cpu.io.io_perf_lsu_store_active)
    val perf_lsu_stall_read_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_read_ar, cpu.io.io_perf_lsu_stall_read_ar)
    val perf_lsu_stall_read_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_read_r, cpu.io.io_perf_lsu_stall_read_r)
    val perf_lsu_stall_write_req = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_write_req, cpu.io.io_perf_lsu_stall_write_req)
    val perf_lsu_stall_write_b = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_write_b, cpu.io.io_perf_lsu_stall_write_b)
    val perf_icache_hit = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_hit, cpu.io.io_perf_icache_hit)
    val perf_icache_miss = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_miss, cpu.io.io_perf_icache_miss)
    val perf_idu_stall_raw = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw, cpu.io.io_perf_idu_stall_raw)
    val perf_idu_stall_raw_loaduse = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw_loaduse, cpu.io.io_perf_idu_stall_raw_loaduse)
    val perf_idu_stall_raw_alu = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw_alu, cpu.io.io_perf_idu_stall_raw_alu)
    val perf_exu_idle_noinput = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_idle_noinput, cpu.io.io_perf_exu_idle_noinput)
    // 完整 DIC 架构计数器事件 ABI，逐口直连 NPC 顶层，不在 SoC 层寄存。
    val perf_axi_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_ar, cpu.io.io_perf_axi_ar)
    val perf_axi_aw = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_aw, cpu.io.io_perf_axi_aw)
    val perf_axi_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_r, cpu.io.io_perf_axi_r)
    val perf_axi_w = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_w, cpu.io.io_perf_axi_w)
    val perf_axi_b = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_b, cpu.io.io_perf_axi_b)
    val perf_load_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_load_op, cpu.io.io_perf_load_op)
    val perf_store_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_store_op, cpu.io.io_perf_store_op)
    val perf_branch_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_taken, cpu.io.io_perf_branch_taken)
    val perf_branch_not_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_not_taken, cpu.io.io_perf_branch_not_taken)
    val perf_fence_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_fence_op, cpu.io.io_perf_fence_op)
    val perf_system_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_system_op, cpu.io.io_perf_system_op)
    val perf_icache_refill = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_refill, cpu.io.io_perf_icache_refill)
    val perf_timer_irq = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_timer_irq, cpu.io.io_perf_timer_irq)
    val perf_external_irq = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_external_irq, cpu.io.io_perf_external_irq)
    val perf_interrupt_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_interrupt_taken, cpu.io.io_perf_interrupt_taken)
    val perf_wbuf_full = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wbuf_full, cpu.io.io_perf_wbuf_full)
    val perf_wbuf_drain = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wbuf_drain, cpu.io.io_perf_wbuf_drain)
    val perf_csr_read = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_read, cpu.io.io_perf_csr_read)
    val perf_csr_write = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_write, cpu.io.io_perf_csr_write)
    val perf_redirect_branch = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_branch, cpu.io.io_perf_redirect_branch)
    val perf_redirect_fence_i = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_fence_i, cpu.io.io_perf_redirect_fence_i)
    val perf_redirect_trap = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_trap, cpu.io.io_perf_redirect_trap)
    val perf_redirect_mret = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_mret, cpu.io.io_perf_redirect_mret)
    val perf_illegal_inst = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_illegal_inst, cpu.io.io_perf_illegal_inst)
    val perf_axi_stall = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_stall, cpu.io.io_perf_axi_stall)
    val perf_axi_error = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_error, cpu.io.io_perf_axi_error)
    val perf_csr_illegal = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_illegal, cpu.io.io_perf_csr_illegal)
    val perf_plic_claim = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_plic_claim, cpu.io.io_perf_plic_claim)
    val perf_plic_complete = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_plic_complete, cpu.io.io_perf_plic_complete)
    val perf_flush_cycle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_flush_cycle, cpu.io.io_perf_flush_cycle)
    val perf_wbuf_count = Option.when(Config.enableDebug)(IO(Output(UInt(5.W))))
    connect(perf_wbuf_count, cpu.io.io_perf_wbuf_count)
    val perf_uncached_access = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_uncached_access, cpu.io.io_perf_uncached_access)
    val perf_irq_pending = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_irq_pending, cpu.io.io_perf_irq_pending)
    val perf_wfi_inst = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wfi_inst, cpu.io.io_perf_wfi_inst)
    val perf_bubble_cycle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_bubble_cycle, cpu.io.io_perf_bubble_cycle)
    val perf_issue_occupancy = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_issue_occupancy, cpu.io.io_perf_issue_occupancy)
    val perf_retire_occupancy = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_retire_occupancy, cpu.io.io_perf_retire_occupancy)
    val perf_icache_line_fill = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_line_fill, cpu.io.io_perf_icache_line_fill)
  }
}
