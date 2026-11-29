package ysyx_26030103.ifu
import _root_.ysyx_26030103.common.XLENRequire
import _root_.ysyx_26030103.common.KconfigDefaults
import chisel3._
import _root_.ysyx_26030103.common.PMAOptions
class PC(
    resetAddress: Long = PMAOptions.Default.SOCResetAddress,
    val XLEN: Int = KconfigDefaults.NpcXlen
) extends Module {
  XLENRequire(XLEN, "PC")
  val io = IO(new Bundle {
    val NextPC = Input(UInt(XLEN.W))
    val PCEnable = Input(Bool())
    val PC = Output(UInt(XLEN.W))
  })
  val PCReg = RegInit(resetAddress.U(XLEN.W))
  when(io.PCEnable) {
    PCReg := io.NextPC
  }
  io.PC := PCReg
}
