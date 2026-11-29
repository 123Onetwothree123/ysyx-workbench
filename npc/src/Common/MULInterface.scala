package ysyx_26030103.common
import chisel3._
import chisel3.util._
//MUL适配层使用的操作数符号模式。
object MULSignedMode {
  final val Width: Int = 2
  //bit1：LHS有符号；bit0：RHS有符号。
  val UU: UInt = "b00".U(Width.W)
  val US: UInt = "b01".U(Width.W)
  val SU: UInt = "b10".U(Width.W)
  val SS: UInt = "b11".U(Width.W)
  def LHSSigned(Mode: UInt): Bool = Mode(1)
  def RHSSigned(Mode: UInt): Bool = Mode(0)
}
//MUL指令请求。
class MULInstructionRequest(val XLEN: Int = 32) extends Bundle {
  XLENRequire(XLEN, "MULInstructionRequest")
  val LHS = UInt(XLEN.W) //左操作数
  val RHS = UInt(XLEN.W) //右操作数
  val SignedMode = UInt(MULSignedMode.Width.W) //符号模式
  val TakeHigh = Bool() //选择乘积高 XLEN 位
}
//MUL指令结果。
class MULInstructionResponse(val XLEN: Int = 32) extends MDUResult(XLEN) {
  XLENRequire(XLEN, "MULInstructionResponse")
}
//MUL适配层握手接口；Flush取消在途事务。
class MULAdapterInterface(val XLEN: Int = 32)
    extends MDUHandshake(
      new MULInstructionRequest(XLEN),
      new MULInstructionResponse(XLEN)
    )
//MUL后端接收的无符号幅值。
class MULCoreRequest(val Width: Int = 32) extends Bundle {
  val LHSMagnitude = UInt(Width.W) //左幅值
  val RHSMagnitude = UInt(Width.W) //右幅值
}
//MUL后端返回的2N位乘积；默认N=32时为64位。
class MULCoreResponse(val Width: Int = 32) extends Bundle {
  val Product = UInt((2 * Width).W) //原始乘积
}
//所有MUL算法后端共用的握手接口。
class MULCoreInterface(val Width: Int = 32)
    extends MDUHandshake(
      new MULCoreRequest(Width),
      new MULCoreResponse(Width)
    )
//MUL适配层辅助函数。
object MULAdapterUtils {
  def ResultNegative(LHS: UInt, RHS: UInt, SignedMode: UInt): Bool = {
    val Width = LHS.getWidth
    val LHSNegative = MULSignedMode.LHSSigned(SignedMode) && LHS(Width - 1)
    val RHSNegative = MULSignedMode.RHSSigned(SignedMode) && RHS(Width - 1)
    LHSNegative ^ RHSNegative
  }
  def SelectResult(Product: UInt, TakeHigh: Bool, Width: Int): UInt = {
    Mux(TakeHigh, Product(2 * Width - 1, Width), Product(Width - 1, 0))
  }
}
