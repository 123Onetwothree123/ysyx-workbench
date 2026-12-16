package RISCV
import chisel3._
import chisel3.util._
object ControlWord {
  val ControlWidth = 29
  private def flag(value: Boolean): BitPat =
    BitPat(if (value) 1.U(1.W) else 0.U(1.W))
  def encode(
      illegal: Boolean = false,
      ALUControl: UInt = RISCV.ALUControl.add,
      ALUASelect: UInt = RISCV.ALUASelect.register,
      ALUBSelect: UInt = RISCV.ALUBSelect.register,
      BranchControl: UInt = RISCV.BranchControl.equal,
      IsBranch: Boolean = false,
      IsJal: Boolean = false,
      IsJalr: Boolean = false,
      MemoryValid: Boolean = false,
      MemoryWrite: Boolean = false,
      MemoryWidth: UInt = RISCV.MemoryWidth.byte,
      LoadSigned: Boolean = false,
      RegisterWrite: Boolean = false,
      WritebackSelect: UInt = RISCV.WritebackSelect.ALUResult,
      IsCSR: Boolean = false,
      CSROperation: UInt = RISCV.CSROperation.ReadWrite,
      CSRImmediate: Boolean = false,
      IsFence: Boolean = false,
      IsFenceI: Boolean = false
  ): BitPat =
    flag(IsFenceI) ## flag(IsFence) ## flag(CSRImmediate) ##
      BitPat(CSROperation) ## flag(IsCSR) ## BitPat(WritebackSelect) ##
      flag(RegisterWrite) ## flag(LoadSigned) ## BitPat(MemoryWidth) ##
      flag(MemoryWrite) ## flag(MemoryValid) ## flag(IsJalr) ##
      flag(IsJal) ## flag(IsBranch) ## BitPat(BranchControl) ##
      BitPat(ALUBSelect) ## BitPat(ALUASelect) ## BitPat(ALUControl) ##
      flag(illegal)
}
