package RISCV
import chisel3._
import chisel3.util._
class WBUIO extends Bundle {
  val in = Flipped(Decoupled(new LSUMessage))
  val GPRWriteData = Output(UInt(32.W))
  val GPRWriteAddress = Output(UInt(5.W))
  val GPRWriteEnable = Output(Bool())
  val WBUValid = Output(Bool())
  val WBUNextPC = Output(UInt(32.W))
}
class WBU extends Module {
  val io = IO(new WBUIO)
  // 这是AI给的意见
  // WBU是纯组合写出级，没有内部状态也没有额外停顿，因此始终接收上游输入
  // 这意味着只要StageConnect(3)输出有效指令，WBU这一拍就能写出/退休
  io.in.ready := true.B
  val ProgramCounterPlusFour =
    (io.in.bits.ProgramCounter + 4.U)(31, 0)
  val WritebackData =
    MuxLookup(io.in.bits.WritebackSelect, io.in.bits.ALUResult)(
      Seq(
        WritebackSelect.ALUResult -> io.in.bits.ALUResult,
        WritebackSelect.LoadData -> io.in.bits.LoadData,
        WritebackSelect.CSRReadData -> io.in.bits.CSRReadData,
        WritebackSelect.ProgramCounterPlusFour -> ProgramCounterPlusFour
      )
    )
  // !ExceptionValid0是AI建议加上的，正常LSU不会把带异常指令送到WBU，但即使误送了也不能让它退休或写GPR
  io.WBUValid := io.in.valid && io.in.ready && !io.in.bits.ExceptionValid
  io.WBUNextPC := io.in.bits.NextPC
  io.GPRWriteData := WritebackData
  io.GPRWriteAddress := io.in.bits.Rd
  io.GPRWriteEnable := io.WBUValid && io.in.bits.RegisterWrite && io.in.bits.Rd =/= 0.U
}
