package RISCV
import chisel3._
import chisel3.util._
class HazardUnitIO(EnablePerf: Boolean = true) extends Bundle {
  val IDUValid = Input(Bool()) // 如果IDU没有有效指令就不需要停顿
  val IDURs1 = Input(UInt(4.W))
  val IDURs2 = Input(UInt(4.W))
  val IDUCSRImmediate = Input(Bool())
  val IDUExceptionValid = Input(Bool())
  val EXValid = Input(Bool())
  val EXRd = Input(UInt(4.W))
  val EXRegisterWrite = Input(Bool())
  val EXMemoryValid = Input(Bool())
  val EXMemoryWrite = Input(Bool())
  val EXIsCSR = Input(Bool())
  val LSUBusy = Input(Bool())
  val IDUStall = Output(Bool())
  val IDUStallRaw = if (EnablePerf) Some(Output(Bool())) else None
  val IDUStallRawLoadUse = if (EnablePerf) Some(Output(Bool())) else None
}
class HazardUnit(val EnablePerf: Boolean = true) extends Module {
  val io = IO(new HazardUnitIO(EnablePerf))
  val EXLoad =
    io.EXValid && io.EXMemoryValid && !io.EXMemoryWrite &&
      io.EXRegisterWrite && io.EXRd =/= 0.U
  val EXCSR =
    io.EXValid && io.EXIsCSR && io.EXRegisterWrite && io.EXRd =/= 0.U
  val UsesRs1 = !io.IDUCSRImmediate && io.IDURs1 =/= 0.U
  // 没使用的Rs2在IDU已经清零，所以用了肯定不是0，就算是0也不需要检查
  val UsesRs2 = io.IDURs2 =/= 0.U
  val Rs1Match = UsesRs1 && io.IDURs1 === io.EXRd
  val Rs2Match = UsesRs2 && io.IDURs2 === io.EXRd
  // 只要rs1或rs2任意一个命中EX级目标寄存器，就认为存在寄存器依赖
  val Dependency = Rs1Match || Rs2Match
  val LoadUseStall = EXLoad && Dependency
  val CSRRawStall = EXCSR && Dependency
  val BusyStall = io.LSUBusy
  io.IDUStall :=
    io.IDUValid && !io.IDUExceptionValid &&
      (LoadUseStall || CSRRawStall || BusyStall)
  if (EnablePerf) {
    val RawStall =
      io.IDUValid && !io.IDUExceptionValid && (LoadUseStall || CSRRawStall)
    io.IDUStallRaw.get := RawStall
    io.IDUStallRawLoadUse.get := RawStall && LoadUseStall
  }
}
