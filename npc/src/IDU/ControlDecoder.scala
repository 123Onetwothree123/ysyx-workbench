package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._
class ControlDecoder extends Module {
  val io = IO(new Bundle {
    val OpcodeField = Input(UInt(7.W))
    val funct3 = Input(UInt(3.W))
    val funct7 = Input(UInt(7.W))
    val illegal = Output(Bool())
    val ALUControl = Output(UInt(4.W))
    val ALUASelect = Output(UInt(2.W))
    val ALUBSelect = Output(UInt(2.W))
    val BranchControl = Output(UInt(3.W))
    val IsBranch = Output(Bool())
    val IsJal = Output(Bool())
    val IsJalr = Output(Bool())
    val MemoryValid = Output(Bool())
    val MemoryWrite = Output(Bool())
    val MemoryWidth = Output(UInt(2.W))
    val LoadSigned = Output(Bool())
    val RegisterWrite = Output(Bool())
    val WritebackSelect = Output(UInt(2.W))
    val IsCSR = Output(Bool())
    val CSROperation = Output(UInt(2.W))
    val CSRImmediate = Output(Bool())
    val IsFence = Output(Bool())
    val IsFenceI = Output(Bool())
  })
  private val DecodedInstructionType = decoder(QMCMinimizer, io.OpcodeField, OpcodeTable.table)
  private val RegisterOperationControl =
    decoder(QMCMinimizer, Cat(io.funct3, io.funct7), RegisterOperationTable.table)
  private val ImmediateOperationControl =
    decoder(QMCMinimizer, Cat(io.funct3, io.funct7), ImmediateOperationTable.table)
  private val LoadControl = decoder(QMCMinimizer, io.funct3, LoadTable.table)
  private val StoreControl = decoder(QMCMinimizer, io.funct3, StoreTable.table)
  private val BranchControlValue = decoder(QMCMinimizer, io.funct3, BranchTable.table)
  private val SystemControl = decoder(QMCMinimizer, io.funct3, SystemTable.table)
  private val MiscellaneousMemoryControl =
    decoder(QMCMinimizer, io.funct3, MiscellaneousMemoryTable.table)
  private val SimpleInstructionControl =
    decoder(QMCMinimizer, Cat(DecodedInstructionType, io.funct3), SimpleInstructionTable.table)
  private val SelectedControl = MuxCase(1.U(ControlWord.ControlWidth.W), Seq(
    (DecodedInstructionType === InstructionType.RegisterOperation) -> RegisterOperationControl,
    (DecodedInstructionType === InstructionType.ImmediateOperation) -> ImmediateOperationControl,
    (DecodedInstructionType === InstructionType.LoadOperation) -> LoadControl,
    (DecodedInstructionType === InstructionType.StoreOperation) -> StoreControl,
    (DecodedInstructionType === InstructionType.BranchOperation) -> BranchControlValue,
    (DecodedInstructionType === InstructionType.SystemOperation) -> SystemControl,
    (DecodedInstructionType === InstructionType.MiscellaneousMemoryOperation) -> MiscellaneousMemoryControl,
    (DecodedInstructionType === InstructionType.JumpAndLink) -> SimpleInstructionControl,
    (DecodedInstructionType === InstructionType.JumpAndLinkRegister) -> SimpleInstructionControl,
    (DecodedInstructionType === InstructionType.LoadUpperImmediate) -> SimpleInstructionControl,
    (DecodedInstructionType === InstructionType.AddUpperImmediateToProgramCounter) -> SimpleInstructionControl
  ))
  io.illegal := SelectedControl(0).asBool
  io.ALUControl := SelectedControl(4, 1)
  io.ALUASelect := SelectedControl(6, 5)
  io.ALUBSelect := SelectedControl(8, 7)
  io.BranchControl := SelectedControl(11, 9)
  io.IsBranch := SelectedControl(12).asBool
  io.IsJal := SelectedControl(13).asBool
  io.IsJalr := SelectedControl(14).asBool
  io.MemoryValid := SelectedControl(15).asBool
  io.MemoryWrite := SelectedControl(16).asBool
  io.MemoryWidth := SelectedControl(18, 17)
  io.LoadSigned := SelectedControl(19).asBool
  io.RegisterWrite := SelectedControl(20).asBool
  io.WritebackSelect := SelectedControl(22, 21)
  io.IsCSR := SelectedControl(23).asBool
  io.CSROperation := SelectedControl(25, 24)
  io.CSRImmediate := SelectedControl(26).asBool
  io.IsFence := SelectedControl(27).asBool
  io.IsFenceI := SelectedControl(28).asBool
}
