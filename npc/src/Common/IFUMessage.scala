package RISCV
import chisel3._
class IFUMessage extends Bundle {
  val ProgramCounter = UInt(32.W)
  val instruction = UInt(32.W)
  val ExceptionValid = Bool()
  // 取指异常原因
  val ExceptionCause = UInt(4.W)
  // 先定义一个AXI读响应，看看未来有没有可以用于调试报告
  val AccessFaultResponse = UInt(2.W)
  val PredictedTaken = Bool()
  // 预测跳转目标
  val PredictedTarget = UInt(32.W)
}
