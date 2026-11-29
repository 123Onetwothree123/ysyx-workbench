package ysyx_26030103.ifu
import _root_.ysyx_26030103.common.XLENRequire
import chisel3._
class NextPC(val XLEN: Int = 32) extends Module {
  XLENRequire(XLEN, "NextPC")
  val io = IO(new Bundle {
    val SNPC = Input(UInt(XLEN.W))
    val RedirectTarget = Input(UInt(XLEN.W)) // jal和jalr和branch的目标地址
    val Redirect = Input(Bool())
    val ExceptionTaken = Input(Bool()) // ecall/ebreak异常进入，或mret返回
    val ExceptionTarget = Input(
      UInt(XLEN.W)
    ) // ecall/ebreak跳mtvec，mret跳mepc
    val NextPC = Output(UInt(XLEN.W))
    // 分支预测: 无redirect/exception时,BTB命中则跳到预测目标,否则顺序取指
    val PredHit = Input(Bool())
    val PredTarget = Input(UInt(XLEN.W))
  })
  io.NextPC := NextPCSelect(
    io.SNPC,
    io.Redirect,
    io.RedirectTarget,
    io.ExceptionTaken,
    io.ExceptionTarget,
    io.PredHit,
    io.PredTarget
  )
}

object NextPCSelect {
  def apply(
      snpc: UInt,
      redirect: Bool,
      redirectTarget: UInt,
      exc: Bool,
      excTarget: UInt,
      predHit: Bool,
      predTarget: UInt
  ): UInt =
    Mux(
      exc,
      excTarget,
      Mux(redirect, redirectTarget, Mux(predHit, predTarget, snpc))
    )
}
