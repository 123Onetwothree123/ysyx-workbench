package ysyx

import chisel3._
import chisel3.util._

import freechips.rocketchip.diplomacy._
import org.chipsalliance.cde.config.Parameters
import freechips.rocketchip.subsystem._
import freechips.rocketchip.util._
import freechips.rocketchip.amba.axi4._
import freechips.rocketchip.amba.apb._
import freechips.rocketchip.system.SimAXIMem

object AXI4SlaveNodeGenerator {
  def apply(params: Option[MasterPortParams], address: Seq[AddressSet])(implicit
      valName: ValName
  ) =
    AXI4SlaveNode(
      params
        .map(p =>
          AXI4SlavePortParameters(
            slaves = Seq(
              AXI4SlaveParameters(
                address = address,
                executable = p.executable,
                supportsWrite = TransferSizes(1, p.maxXferBytes),
                supportsRead = TransferSizes(1, p.maxXferBytes)
              )
            ),
            beatBytes = p.beatBytes
          )
        )
        .toSeq
    )
}

class ysyxSoCASIC(implicit p: Parameters) extends LazyModule {
  // ysyxSoC 固定 RV32：内部 fabric、APB 和各外设数据宽度都是 32 位。
  val xbar = AXI4Xbar()
  val xbar2 = AXI4Xbar()
  val apbxbar = LazyModule(new APBFanout).node
  val cpu = LazyModule(new CPU(idBits = ChipLinkParam.idBits))
  val chipMaster =
    if (Config.hasChipLink) Some(LazyModule(new ChipLinkMaster)) else None
  val chiplinkNode =
    if (Config.hasChipLink)
      Some(AXI4SlaveNodeGenerator(p(ExtBus), ChipLinkParam.allSpace))
    else None

  // UART/GPIO/KEYBOARD/VGA/SRAM 地址由 SoCAddressMap 统一导出。
  val luart = LazyModule(
    new APBUart16550(
      AddressSet.misaligned(SoCAddressMap.uartBase, SoCAddressMap.uartSize)
    )
  )
  val lgpio = LazyModule(
    new APBGPIO(
      AddressSet.misaligned(SoCAddressMap.gpioBase, SoCAddressMap.gpioSize)
    )
  )
  val lkeyboard = LazyModule(
    new APBKeyboard(
      AddressSet.misaligned(
        SoCAddressMap.keyboardBase,
        SoCAddressMap.keyboardSize
      )
    )
  )
  val lvga = LazyModule(
    new APBVGA(
      AddressSet.misaligned(SoCAddressMap.vgaBase, SoCAddressMap.vgaSize)
    )
  )
  val lspi = LazyModule(
    new APBSPI(
      AddressSet.misaligned(Config.spiBase, Config.spiSize) ++ // SPI controller
        AddressSet.misaligned(Config.flashBase, Config.flashSize) // XIP flash
    )
  )
  // PSRAM/SDRAM 地址来自固定 RV32E SoC 映射，和 CPU PMA、C++ SoC 模型
  // 保持同一张映射。默认 ACT 布局仍是 0x80000000/0xa0000000。
  val psramAddressSet =
    AddressSet.misaligned(Config.psramBase, Config.psramSize)
  val sdramAddressSet =
    AddressSet.misaligned(Config.sdramBase, Config.sdramSize)
  val lpsram = LazyModule(new APBPSRAM(psramAddressSet))
  val lmrom = LazyModule(
    new AXI4MROM(AddressSet.misaligned(Config.mromBase, Config.mromSize))
  )
  val sramNode = AXI4RAM(
    AddressSet.misaligned(SoCAddressMap.sramBase, SoCAddressMap.sramSize).head,
    false,
    true,
    4,
    None,
    Nil,
    false
  )

  val lsdram_apb =
    if (!Config.sdramUseAXI)
      Some(LazyModule(new APBSDRAM(sdramAddressSet)))
    else None
  val lsdram_axi =
    if (Config.sdramUseAXI)
      Some(LazyModule(new AXI4SDRAM(sdramAddressSet)))
    else None

  List(
    lspi.node,
    luart.node,
    lpsram.node,
    lgpio.node,
    lkeyboard.node,
    lvga.node
  ).map(_ := apbxbar)

  // AXI4ToAPB 的 AXI 侧和 APB 侧都固定为 32 位。
  val ApbAXI4 = AXI4Buffer()
  apbxbar := APBDelayer() := AXI4ToAPB() := ApbAXI4
  ApbAXI4 := xbar2
  lmrom.node := xbar2
  sramNode := xbar2

  xbar2 := AXI4UserYanker(Some(1)) := AXI4Fragmenter() := xbar
  if (Config.sdramUseAXI) {
    lsdram_axi.get.node := ysyx.AXI4Delayer() := xbar
  } else {
    lsdram_apb.get.node := apbxbar
  }
  if (Config.hasChipLink) chiplinkNode.get := xbar

  xbar := cpu.masterNode

  override lazy val module = new Impl
  class Impl extends LazyModuleImp(this) with DontTouch {
    private def connect[T <: Data](target: Option[T], source: Option[T]): Unit =
      if (Config.enableDebug) {
        target.get := source.get
      }
    // generate delayed reset for cpu, since chiplink should finish reset
    // to initialize some async modules before accept any requests from cpu
    cpu.module.reset := SynchronizerShiftReg(reset.asBool, 10) || reset.asBool

    val fpga_io =
      if (Config.hasChipLink)
        Some(IO(chiselTypeOf(chipMaster.get.module.fpga_io)))
      else None

    // 自己加的，停仿真的
    val trap_valid = IO(Output(Bool()))
    val trap_pc = IO(Output(UInt(32.W)))
    trap_valid := cpu.module.trap_valid
    trap_pc := cpu.module.trap_pc
    // SDB debug的
    val debug_gpr_raddr = Option.when(Config.enableDebug)(IO(Input(UInt(5.W))))
    val debug_gpr_rdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_gpr_wen = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_gpr_waddr = Option.when(Config.enableDebug)(IO(Output(UInt(5.W))))
    val debug_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_next_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_arch_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(cpu.module.debug_gpr_raddr, debug_gpr_raddr)
    connect(debug_gpr_rdata, cpu.module.debug_gpr_rdata)
    connect(debug_gpr_wen, cpu.module.debug_gpr_wen)
    connect(debug_gpr_waddr, cpu.module.debug_gpr_waddr)
    connect(debug_pc, cpu.module.debug_pc)
    connect(debug_next_pc, cpu.module.debug_next_pc)
    connect(debug_arch_pc, cpu.module.debug_arch_pc)
    val debug_instructions = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_instructions, cpu.module.debug_instructions)
    // mtrace
    val debug_mtrace_valid = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_mtrace_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_wen = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_mtrace_addr = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_wdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_rdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_width = Option.when(Config.enableDebug)(IO(Output(UInt(2.W))))
    connect(debug_mtrace_valid, cpu.module.debug_mtrace_valid)
    connect(debug_mtrace_pc, cpu.module.debug_mtrace_pc)
    connect(debug_mtrace_wen, cpu.module.debug_mtrace_wen)
    connect(debug_mtrace_addr, cpu.module.debug_mtrace_addr)
    connect(debug_mtrace_wdata, cpu.module.debug_mtrace_wdata)
    connect(debug_mtrace_rdata, cpu.module.debug_mtrace_rdata)
    connect(debug_mtrace_width, cpu.module.debug_mtrace_width)
    // Access Fault
    val debug_access_fault = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(debug_access_fault, cpu.module.debug_access_fault)
    val debug_access_fault_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_access_fault_pc, cpu.module.debug_access_fault_pc)
    val debug_access_fault_resp = Option.when(Config.enableDebug)(IO(Output(UInt(2.W))))
    connect(debug_access_fault_resp, cpu.module.debug_access_fault_resp)
    val debug_commit = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(debug_commit, cpu.module.debug_commit)
    val debug_trap_valid = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_trap_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_target = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_cause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_trap_valid, cpu.module.debug_trap_valid)
    connect(debug_trap_pc, cpu.module.debug_trap_pc)
    connect(debug_trap_target, cpu.module.debug_trap_target)
    connect(debug_trap_cause, cpu.module.debug_trap_cause)
    // trap tval 与 cause 同拍上送，不在 ASIC 层寄存。
    val debug_trap_tval = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_trap_tval, cpu.module.debug_trap_tval)
    val debug_csr_mstatus = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mtvec = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mepc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mcause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mstatus = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mtvec = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mepc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mcause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_csr_mstatus, cpu.module.debug_csr_mstatus)
    connect(debug_csr_mtvec, cpu.module.debug_csr_mtvec)
    connect(debug_csr_mepc, cpu.module.debug_csr_mepc)
    connect(debug_csr_mcause, cpu.module.debug_csr_mcause)
    connect(debug_trap_mstatus, cpu.module.debug_trap_mstatus)
    connect(debug_trap_mtvec, cpu.module.debug_trap_mtvec)
    connect(debug_trap_mepc, cpu.module.debug_trap_mepc)
    connect(debug_trap_mcause, cpu.module.debug_trap_mcause)
    val perf_mem_waitslot = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_mem_waitslot, cpu.module.perf_mem_waitslot)
    val perf_ifu_fetch = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_fetch, cpu.module.perf_ifu_fetch)
    val perf_exu_done = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_done, cpu.module.perf_exu_done)
    val perf_lsu_load = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_load, cpu.module.perf_lsu_load)
    val perf_lsu_store = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_store, cpu.module.perf_lsu_store)
    val perf_alu_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_alu_op, cpu.module.perf_alu_op)
    val perf_mem_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_mem_op, cpu.module.perf_mem_op)
    val perf_csr_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_op, cpu.module.perf_csr_op)
    val perf_branch_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_op, cpu.module.perf_branch_op)
    val perf_exu_event_kind = Option.when(Config.enableDebug)(IO(Output(UInt(3.W))))
    connect(perf_exu_event_kind, cpu.module.perf_exu_event_kind)
    val perf_ifu_stall_pipeline = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_pipeline, cpu.module.perf_ifu_stall_pipeline)
    val perf_ifu_stall_axi = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_axi, cpu.module.perf_ifu_stall_axi)
    val perf_ifu_stall_redirect = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_redirect, cpu.module.perf_ifu_stall_redirect)
    val perf_execution_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_execution_active, cpu.module.perf_execution_active)
    val perf_lsu_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_active, cpu.module.perf_lsu_active)
    val perf_ifu_stall_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_ar, cpu.module.perf_ifu_stall_ar)
    val perf_ifu_stall_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_r, cpu.module.perf_ifu_stall_r)
    val perf_ifu_stall_idle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_idle, cpu.module.perf_ifu_stall_idle)
    val perf_exu_stall_lsu = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_stall_lsu, cpu.module.perf_exu_stall_lsu)
    val perf_lsu_load_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_load_active, cpu.module.perf_lsu_load_active)
    val perf_lsu_store_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_store_active, cpu.module.perf_lsu_store_active)
    val perf_lsu_stall_read_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_read_ar, cpu.module.perf_lsu_stall_read_ar)
    val perf_lsu_stall_read_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_read_r, cpu.module.perf_lsu_stall_read_r)
    val perf_lsu_stall_write_req = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_write_req, cpu.module.perf_lsu_stall_write_req)
    val perf_lsu_stall_write_b = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_write_b, cpu.module.perf_lsu_stall_write_b)
    val perf_icache_hit = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_hit, cpu.module.perf_icache_hit)
    val perf_icache_miss = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_miss, cpu.module.perf_icache_miss)
    val perf_idu_stall_raw = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw, cpu.module.perf_idu_stall_raw)
    val perf_idu_stall_raw_loaduse = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw_loaduse, cpu.module.perf_idu_stall_raw_loaduse)
    val perf_idu_stall_raw_alu = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw_alu, cpu.module.perf_idu_stall_raw_alu)
    val perf_exu_idle_noinput = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_idle_noinput, cpu.module.perf_exu_idle_noinput)
    // 完整 DIC 架构计数器事件 ABI，逐口直连 CPU 黑盒。
    val perf_axi_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_ar, cpu.module.perf_axi_ar)
    val perf_axi_aw = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_aw, cpu.module.perf_axi_aw)
    val perf_axi_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_r, cpu.module.perf_axi_r)
    val perf_axi_w = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_w, cpu.module.perf_axi_w)
    val perf_axi_b = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_b, cpu.module.perf_axi_b)
    val perf_load_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_load_op, cpu.module.perf_load_op)
    val perf_store_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_store_op, cpu.module.perf_store_op)
    val perf_branch_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_taken, cpu.module.perf_branch_taken)
    val perf_branch_not_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_not_taken, cpu.module.perf_branch_not_taken)
    val perf_fence_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_fence_op, cpu.module.perf_fence_op)
    val perf_system_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_system_op, cpu.module.perf_system_op)
    val perf_icache_refill = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_refill, cpu.module.perf_icache_refill)
    val perf_timer_irq = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_timer_irq, cpu.module.perf_timer_irq)
    val perf_external_irq = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_external_irq, cpu.module.perf_external_irq)
    val perf_interrupt_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_interrupt_taken, cpu.module.perf_interrupt_taken)
    val perf_wbuf_full = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wbuf_full, cpu.module.perf_wbuf_full)
    val perf_wbuf_drain = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wbuf_drain, cpu.module.perf_wbuf_drain)
    val perf_csr_read = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_read, cpu.module.perf_csr_read)
    val perf_csr_write = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_write, cpu.module.perf_csr_write)
    val perf_redirect_branch = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_branch, cpu.module.perf_redirect_branch)
    val perf_redirect_fence_i = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_fence_i, cpu.module.perf_redirect_fence_i)
    val perf_redirect_trap = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_trap, cpu.module.perf_redirect_trap)
    val perf_redirect_mret = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_mret, cpu.module.perf_redirect_mret)
    val perf_illegal_inst = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_illegal_inst, cpu.module.perf_illegal_inst)
    val perf_axi_stall = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_stall, cpu.module.perf_axi_stall)
    val perf_axi_error = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_error, cpu.module.perf_axi_error)
    val perf_csr_illegal = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_illegal, cpu.module.perf_csr_illegal)
    val perf_plic_claim = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_plic_claim, cpu.module.perf_plic_claim)
    val perf_plic_complete = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_plic_complete, cpu.module.perf_plic_complete)
    val perf_flush_cycle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_flush_cycle, cpu.module.perf_flush_cycle)
    val perf_wbuf_count = Option.when(Config.enableDebug)(IO(Output(UInt(5.W))))
    connect(perf_wbuf_count, cpu.module.perf_wbuf_count)
    val perf_uncached_access = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_uncached_access, cpu.module.perf_uncached_access)
    val perf_irq_pending = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_irq_pending, cpu.module.perf_irq_pending)
    val perf_wfi_inst = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wfi_inst, cpu.module.perf_wfi_inst)
    val perf_bubble_cycle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_bubble_cycle, cpu.module.perf_bubble_cycle)
    val perf_issue_occupancy = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_issue_occupancy, cpu.module.perf_issue_occupancy)
    val perf_retire_occupancy = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_retire_occupancy, cpu.module.perf_retire_occupancy)
    val perf_icache_line_fill = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_line_fill, cpu.module.perf_icache_line_fill)

    if (Config.hasChipLink) {
      // connect chiplink slave interface to crossbar
      (chipMaster.get.slave zip chiplinkNode.get.in) foreach {
        case (io, (bundle, _)) => io <> bundle
      }

      // connect chiplink dma interface to cpu
      cpu.module.slave <> chipMaster.get.master_mem(0)

      // expose chiplink fpga I/O interface as ports
      fpga_io.get <> chipMaster.get.module.fpga_io
    } else {
      cpu.module.slave := DontCare
    }

    // connect interrupt signal to cpu
    val intr_from_chipSlave = IO(Input(Bool()))
    cpu.module.interrupt := intr_from_chipSlave
    // APBUart16550 的 16550 中断进入 CPU 内部 PLIC source 10。full-SoC
    // 不把 UART 中断接到 intr_from_chipSlave：该端口只表示 ChipLink
    // 外部中断，S 模式软件必须通过标准 PLIC 寄存器 claim/complete。
    cpu.module.uart_irq := luart.module.interrupt

    val sdramBundle =
      if (Config.sdramUseAXI) lsdram_axi.get.module.sdram_bundle
      else lsdram_apb.get.module.sdram_bundle

    // expose slave I/O interface as ports
    val spi = IO(chiselTypeOf(lspi.module.spi_bundle))
    val uart = IO(chiselTypeOf(luart.module.uart))
    val psram = IO(chiselTypeOf(lpsram.module.qspi_bundle))
    val sdram = IO(chiselTypeOf(sdramBundle))
    val gpio = IO(chiselTypeOf(lgpio.module.gpio_bundle))
    val ps2 = IO(chiselTypeOf(lkeyboard.module.ps2_bundle))
    val vga = IO(chiselTypeOf(lvga.module.vga_bundle))
    uart <> luart.module.uart
    spi <> lspi.module.spi_bundle
    psram <> lpsram.module.qspi_bundle
    sdram <> sdramBundle
    gpio <> lgpio.module.gpio_bundle
    ps2 <> lkeyboard.module.ps2_bundle
    vga <> lvga.module.vga_bundle
  }
}

class ysyxSoCFPGA(implicit p: Parameters) extends ChipLinkSlave

class ysyxSoCFull(implicit p: Parameters) extends LazyModule {
  val asic = LazyModule(new ysyxSoCASIC)
  ElaborationArtefacts.add("graphml", graphML)

  override lazy val module = new Impl
  class Impl extends LazyModuleImp(this) with DontTouch {
    private def connect[T <: Data](target: Option[T], source: Option[T]): Unit =
      if (Config.enableDebug) {
        target.get := source.get
      }
    val masic = asic.module

    if (Config.hasChipLink) {
      val fpga = LazyModule(new ysyxSoCFPGA)
      val mfpga = Module(fpga.module)
      masic.dontTouchPorts()

      masic.fpga_io.get.b2c <> mfpga.fpga_io.c2b
      mfpga.fpga_io.b2c <> masic.fpga_io.get.c2b

      (fpga.master_mem zip fpga.axi4MasterMemNode.in).map {
        case (io, (_, edge)) =>
          val mem = LazyModule(
            new SimAXIMem(
              edge,
              base = ChipLinkParam.mem.base,
              size = ChipLinkParam.mem.mask + 1
            )
          )
          Module(mem.module)
          mem.io_axi4.head <> io
      }

      fpga.master_mmio.map(_ := DontCare)
      fpga.slave.map(_ := DontCare)
    }

    masic.intr_from_chipSlave := false.B

    val flash = Module(new flash)
    flash.io <> masic.spi
    flash.io.ss := masic.spi.ss(0)
    // val bitrev = Module(new bitrev)
    val bitrev = Module(new bitrevChisel)
    bitrev.io <> masic.spi
    bitrev.io.ss := masic.spi.ss(7)
    masic.spi.miso := List(bitrev.io, flash.io).map(_.miso).reduce(_ && _)

    // val psram = Module(new psram)
    val psram = Module(new psramChisel)
    psram.io <> masic.psram
    // 位扩展：实例化 2 个 16 位 SDRAM 颗粒，命令广播、dqm/dq 各接一半
    val sdram0 = Module(new sdramChisel)
    val sdram1 = Module(new sdramChisel)
    Seq(sdram0, sdram1).foreach { s =>
      s.io.clk := masic.sdram.clk
      s.io.cke := masic.sdram.cke
      s.io.cs  := masic.sdram.cs
      s.io.ras := masic.sdram.ras
      s.io.cas := masic.sdram.cas
      s.io.we  := masic.sdram.we
      s.io.a   := masic.sdram.a
      s.io.ba  := masic.sdram.ba
    }
    sdram0.io.dqm := masic.sdram.dqm(1, 0)
    sdram1.io.dqm := masic.sdram.dqm(3, 2)
    chisel3.experimental.attach(sdram0.io.dq(0), masic.sdram.dq(0))
    chisel3.experimental.attach(sdram1.io.dq(0), masic.sdram.dq(1))

    val externalPins = IO(new Bundle {
      val gpio = chiselTypeOf(masic.gpio)
      val ps2 = chiselTypeOf(masic.ps2)
      val vga = chiselTypeOf(masic.vga)
      val uart = chiselTypeOf(masic.uart)
    })
    externalPins.gpio <> masic.gpio
    externalPins.ps2 <> masic.ps2
    externalPins.vga <> masic.vga
    externalPins.uart <> masic.uart

    // 停仿真的
    val trap_valid = IO(Output(Bool()))
    val trap_pc = IO(Output(UInt(32.W)))
    trap_valid := masic.trap_valid
    trap_pc := masic.trap_pc
    // SDB debug
    val debug_gpr_raddr = Option.when(Config.enableDebug)(IO(Input(UInt(5.W))))
    val debug_gpr_rdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_gpr_wen = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_gpr_waddr = Option.when(Config.enableDebug)(IO(Output(UInt(5.W))))
    val debug_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_next_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_arch_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(masic.debug_gpr_raddr, debug_gpr_raddr)
    connect(debug_gpr_rdata, masic.debug_gpr_rdata)
    connect(debug_gpr_wen, masic.debug_gpr_wen)
    connect(debug_gpr_waddr, masic.debug_gpr_waddr)
    connect(debug_pc, masic.debug_pc)
    connect(debug_next_pc, masic.debug_next_pc)
    connect(debug_arch_pc, masic.debug_arch_pc)
    val debug_instructions = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_instructions, masic.debug_instructions)
    // mtrace
    val debug_mtrace_valid = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_mtrace_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_wen = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_mtrace_addr = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_wdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_rdata = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_mtrace_width = Option.when(Config.enableDebug)(IO(Output(UInt(2.W))))
    connect(debug_mtrace_valid, masic.debug_mtrace_valid)
    connect(debug_mtrace_pc, masic.debug_mtrace_pc)
    connect(debug_mtrace_wen, masic.debug_mtrace_wen)
    connect(debug_mtrace_addr, masic.debug_mtrace_addr)
    connect(debug_mtrace_wdata, masic.debug_mtrace_wdata)
    connect(debug_mtrace_rdata, masic.debug_mtrace_rdata)
    connect(debug_mtrace_width, masic.debug_mtrace_width)
    // Access Fault
    val debug_access_fault = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(debug_access_fault, masic.debug_access_fault)
    val debug_access_fault_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_access_fault_pc, masic.debug_access_fault_pc)
    val debug_access_fault_resp = Option.when(Config.enableDebug)(IO(Output(UInt(2.W))))
    connect(debug_access_fault_resp, masic.debug_access_fault_resp)
    // IPC
    val debug_commit = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(debug_commit, masic.debug_commit)
    val debug_trap_valid = Option.when(Config.enableDebug)(IO(Output(Bool())))
    val debug_trap_pc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_target = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_cause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_trap_valid, masic.debug_trap_valid)
    connect(debug_trap_pc, masic.debug_trap_pc)
    connect(debug_trap_target, masic.debug_trap_target)
    connect(debug_trap_cause, masic.debug_trap_cause)
    // trap tval 与 cause 同拍上送，供 DiffTest 注入 REF。
    val debug_trap_tval = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_trap_tval, masic.debug_trap_tval)
    val debug_csr_mstatus = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mtvec = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mepc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_csr_mcause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mstatus = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mtvec = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mepc = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    val debug_trap_mcause = Option.when(Config.enableDebug)(IO(Output(UInt(32.W))))
    connect(debug_csr_mstatus, masic.debug_csr_mstatus)
    connect(debug_csr_mtvec, masic.debug_csr_mtvec)
    connect(debug_csr_mepc, masic.debug_csr_mepc)
    connect(debug_csr_mcause, masic.debug_csr_mcause)
    connect(debug_trap_mstatus, masic.debug_trap_mstatus)
    connect(debug_trap_mtvec, masic.debug_trap_mtvec)
    connect(debug_trap_mepc, masic.debug_trap_mepc)
    connect(debug_trap_mcause, masic.debug_trap_mcause)
    val perf_mem_waitslot = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_mem_waitslot, masic.perf_mem_waitslot)
    val perf_ifu_fetch = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_fetch, masic.perf_ifu_fetch)
    val perf_exu_done = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_done, masic.perf_exu_done)
    val perf_lsu_load = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_load, masic.perf_lsu_load)
    val perf_lsu_store = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_store, masic.perf_lsu_store)
    val perf_alu_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_alu_op, masic.perf_alu_op)
    val perf_mem_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_mem_op, masic.perf_mem_op)
    val perf_csr_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_op, masic.perf_csr_op)
    val perf_branch_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_op, masic.perf_branch_op)
    val perf_exu_event_kind = Option.when(Config.enableDebug)(IO(Output(UInt(3.W))))
    connect(perf_exu_event_kind, masic.perf_exu_event_kind)
    val perf_ifu_stall_pipeline = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_pipeline, masic.perf_ifu_stall_pipeline)
    val perf_ifu_stall_axi = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_axi, masic.perf_ifu_stall_axi)
    val perf_ifu_stall_redirect = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_redirect, masic.perf_ifu_stall_redirect)
    val perf_execution_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_execution_active, masic.perf_execution_active)
    val perf_lsu_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_active, masic.perf_lsu_active)
    val perf_ifu_stall_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_ar, masic.perf_ifu_stall_ar)
    val perf_ifu_stall_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_r, masic.perf_ifu_stall_r)
    val perf_ifu_stall_idle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_ifu_stall_idle, masic.perf_ifu_stall_idle)
    val perf_exu_stall_lsu = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_stall_lsu, masic.perf_exu_stall_lsu)
    val perf_lsu_load_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_load_active, masic.perf_lsu_load_active)
    val perf_lsu_store_active = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_store_active, masic.perf_lsu_store_active)
    val perf_lsu_stall_read_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_read_ar, masic.perf_lsu_stall_read_ar)
    val perf_lsu_stall_read_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_read_r, masic.perf_lsu_stall_read_r)
    val perf_lsu_stall_write_req = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_write_req, masic.perf_lsu_stall_write_req)
    val perf_lsu_stall_write_b = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_lsu_stall_write_b, masic.perf_lsu_stall_write_b)
    val perf_icache_hit = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_hit, masic.perf_icache_hit)
    val perf_icache_miss = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_miss, masic.perf_icache_miss)
    val perf_idu_stall_raw = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw, masic.perf_idu_stall_raw)
    val perf_idu_stall_raw_loaduse = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw_loaduse, masic.perf_idu_stall_raw_loaduse)
    val perf_idu_stall_raw_alu = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_idu_stall_raw_alu, masic.perf_idu_stall_raw_alu)
    val perf_exu_idle_noinput = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_exu_idle_noinput, masic.perf_exu_idle_noinput)
    // 完整 DIC 架构计数器事件 ABI，逐口直连 ASIC 包装层。
    val perf_axi_ar = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_ar, masic.perf_axi_ar)
    val perf_axi_aw = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_aw, masic.perf_axi_aw)
    val perf_axi_r = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_r, masic.perf_axi_r)
    val perf_axi_w = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_w, masic.perf_axi_w)
    val perf_axi_b = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_b, masic.perf_axi_b)
    val perf_load_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_load_op, masic.perf_load_op)
    val perf_store_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_store_op, masic.perf_store_op)
    val perf_branch_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_taken, masic.perf_branch_taken)
    val perf_branch_not_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_branch_not_taken, masic.perf_branch_not_taken)
    val perf_fence_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_fence_op, masic.perf_fence_op)
    val perf_system_op = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_system_op, masic.perf_system_op)
    val perf_icache_refill = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_refill, masic.perf_icache_refill)
    val perf_timer_irq = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_timer_irq, masic.perf_timer_irq)
    val perf_external_irq = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_external_irq, masic.perf_external_irq)
    val perf_interrupt_taken = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_interrupt_taken, masic.perf_interrupt_taken)
    val perf_wbuf_full = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wbuf_full, masic.perf_wbuf_full)
    val perf_wbuf_drain = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wbuf_drain, masic.perf_wbuf_drain)
    val perf_csr_read = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_read, masic.perf_csr_read)
    val perf_csr_write = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_write, masic.perf_csr_write)
    val perf_redirect_branch = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_branch, masic.perf_redirect_branch)
    val perf_redirect_fence_i = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_fence_i, masic.perf_redirect_fence_i)
    val perf_redirect_trap = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_trap, masic.perf_redirect_trap)
    val perf_redirect_mret = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_redirect_mret, masic.perf_redirect_mret)
    val perf_illegal_inst = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_illegal_inst, masic.perf_illegal_inst)
    val perf_axi_stall = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_stall, masic.perf_axi_stall)
    val perf_axi_error = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_axi_error, masic.perf_axi_error)
    val perf_csr_illegal = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_csr_illegal, masic.perf_csr_illegal)
    val perf_plic_claim = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_plic_claim, masic.perf_plic_claim)
    val perf_plic_complete = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_plic_complete, masic.perf_plic_complete)
    val perf_flush_cycle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_flush_cycle, masic.perf_flush_cycle)
    val perf_wbuf_count = Option.when(Config.enableDebug)(IO(Output(UInt(5.W))))
    connect(perf_wbuf_count, masic.perf_wbuf_count)
    val perf_uncached_access = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_uncached_access, masic.perf_uncached_access)
    val perf_irq_pending = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_irq_pending, masic.perf_irq_pending)
    val perf_wfi_inst = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_wfi_inst, masic.perf_wfi_inst)
    val perf_bubble_cycle = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_bubble_cycle, masic.perf_bubble_cycle)
    val perf_issue_occupancy = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_issue_occupancy, masic.perf_issue_occupancy)
    val perf_retire_occupancy = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_retire_occupancy, masic.perf_retire_occupancy)
    val perf_icache_line_fill = Option.when(Config.enableDebug)(IO(Output(Bool())))
    connect(perf_icache_line_fill, masic.perf_icache_line_fill)
  }
}
