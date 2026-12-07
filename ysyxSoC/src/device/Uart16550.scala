package ysyx

import chisel3._
import chisel3.util._

import freechips.rocketchip.amba.apb._
import org.chipsalliance.cde.config.Parameters
import freechips.rocketchip.diplomacy._
import freechips.rocketchip.util._

class UARTIO extends Bundle {
  val rx = Input(Bool())
  val tx = Output(Bool())
}

class uart_top_apb extends BlackBox {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val reset = Input(Reset())
    val in = Flipped(new APBBundle(APBBundleParameters(addrBits = 32, dataBits = 32)))
    val uart = new UARTIO
    // opencores 16550 的 int_o：RX/THRE 等中断的电平汇总，接 PLIC。
    val interrupt = Output(Bool())
  })
}

class APBUart16550(
    address: Seq[AddressSet]
)(implicit p: Parameters)
    extends LazyModule {
  val node = APBSlaveNode(Seq(APBSlavePortParameters(
    Seq(APBSlaveParameters(
      address       = address,
      executable    = false,
      supportsRead  = true,
      supportsWrite = true)),
    beatBytes  = 4)))

  lazy val module = new Impl
  class Impl extends LazyModuleImp(this) {
    val (in, _) = node.in(0)
    val uart = IO(new UARTIO)
    val interrupt = IO(Output(Bool()))

    val muart = Module(new uart_top_apb)
    muart.io.clock := clock
    muart.io.reset := reset
    // ysyxSoC 固定 RV32：16550 的 APB 接口始终为 32 位。
    muart.io.in <> in
    uart <> muart.io.uart
    interrupt := muart.io.interrupt
  }
}
