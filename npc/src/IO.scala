package RISCV
import chisel3._
// 仿真停止口，CPU执行到ebreak和不可恢复异常的时候就拉高
class TrapIO extends Bundle
{
  val valid = Output(Bool())
  val PC    = Output(UInt(32.W))
}
class RISCVIO extends Bundle
{
  val interrupt = Input(Bool())
  val UARTIRQ   = Input(Bool())
  val master    = new AXI4IO
  val slave     = Flipped(new AXI4IO)
  val trap      = new TrapIO
  val debug     = new DebugIO
  val perf      = new PerfIO
}
