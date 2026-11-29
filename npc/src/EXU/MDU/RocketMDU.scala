package ysyx_26030103.exu

import chisel3._
import chisel3.util._
import _root_.ysyx_26030103.common.MDUOperation
import _root_.ysyx_26030103.config._

class RocketMDU(
    override val config: NPCConfig = NPCConfig()
) extends MDU(config) {
  import RocketALU._

  private val core = Module(new RocketMulDiv(
    config.XLEN,
    config.MDUProfile.Rocket
  ))
  private val fn = MuxLookup(io.Request.bits.MDUOp, FN_MUL)(Seq(
    MDUOperation.MUL -> FN_MUL,
    MDUOperation.MULH -> FN_MULH,
    MDUOperation.MULHSU -> FN_MULHSU,
    MDUOperation.MULHU -> FN_MULHU,
    MDUOperation.DIV -> FN_DIV,
    MDUOperation.DIVU -> FN_DIVU,
    MDUOperation.REM -> FN_REM,
    MDUOperation.REMU -> FN_REMU
  ))
  core.io.request.valid := io.Request.valid && !io.Flush
  core.io.request.bits.fn := fn
  core.io.request.bits.dw := (if (config.XLEN == 64) DW_64 else DW_32)
  core.io.request.bits.in1 := io.Request.bits.LHS
  core.io.request.bits.in2 := io.Request.bits.RHS
  core.io.request.bits.tag := 0.U
  core.io.kill := io.Flush
  io.Request.ready := core.io.request.ready && !io.Flush
  core.io.response.ready := io.Response.ready && !io.Flush
  io.Response.valid := core.io.response.valid && !io.Flush
  io.Response.bits.Result := core.io.response.bits.data
  io.PerfDivIterations := core.io.DivIterations
  io.PerfDivEarlyOut := core.io.DivEarlyOut
}
