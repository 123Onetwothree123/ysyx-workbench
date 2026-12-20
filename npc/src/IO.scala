package RISCV
import chisel3._
// 仿真停止口，CPU执行到ebreak和不可恢复异常的时候就拉高
class TrapIO extends Bundle {
  val valid = Output(Bool())
  val PC = Output(UInt(32.W))
}
class RISCVIO(EnableDebug: Boolean = true, EnablePerf: Boolean = true) extends Bundle {
  val interrupt = Input(Bool())
  val UARTIRQ = Input(Bool())
  val master = new AXIIO
  val slave = Flipped(new AXIIO)
  val trap = new TrapIO
  val debug = if (EnableDebug) Some(new DebugIO) else None
  val perf = if (EnableDebug && EnablePerf) Some(new PerfIO) else None
}
