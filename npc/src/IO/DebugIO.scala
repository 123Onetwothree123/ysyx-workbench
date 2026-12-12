package RISCV
import chisel3._
// SDB difftest mtrace 观测口
class DebugIO extends Bundle {
  // GPR
  val GPRRaddr = Input(UInt(5.W))
  val GPRRdata = Output(UInt(32.W))
  val GPRWen = Output(Bool())
  val GPRWaddr = Output(UInt(5.W))
  // PC和指令
  val PC = Output(UInt(32.W))
  val NextPC = Output(UInt(32.W))
  val ArchPC = Output(UInt(32.W))
  val instructions = Output(UInt(32.W))
  // mtrace
  val MTraceValid = Output(Bool())
  val MTracePC = Output(UInt(32.W))
  val MTraceWen = Output(Bool())
  val MTraceAddress = Output(UInt(32.W))
  val MTraceWdata = Output(UInt(32.W))
  val MTraceRdata = Output(UInt(32.W))
  val MTraceWidth = Output(UInt(2.W))
  // Access Fault
  val AccessFault = Output(Bool())
  val AccessFaultPC = Output(UInt(32.W))
  val AccessFaultResponse = Output(UInt(2.W))
  // 提交和trap
  val commit = Output(Bool())
  val TrapValid = Output(Bool())
  val TrapPC = Output(UInt(32.W))
  val TrapTarget = Output(UInt(32.W))
  val TrapCause = Output(UInt(32.W))
  val TrapTval = Output(UInt(32.W))
  // CSR快照
  val CSRMstatus = Output(UInt(32.W))
  val CSRMtvec = Output(UInt(32.W))
  val CSRMepc = Output(UInt(32.W))
  val CSRMcause = Output(UInt(32.W))
  // trap时刻的CSR快照
  val TrapMstatus = Output(UInt(32.W))
  val TrapMtvec = Output(UInt(32.W))
  val TrapMepc = Output(UInt(32.W))
  val TrapMcause = Output(UInt(32.W))
}
