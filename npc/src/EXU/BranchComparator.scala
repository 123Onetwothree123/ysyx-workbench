package RISCV
import chisel3._
import chisel3.util._
class BranchComparatorIO extends Bundle {
  val BranchControl = Input(UInt(3.W))
  val OperandA = Input(UInt(32.W))
  val OperandB = Input(UInt(32.W))
  val BranchTaken = Output(Bool())
}
class BranchComparator extends Module {
  val io = IO(new BranchComparatorIO)
  val result = WireDefault(false.B)
  switch(io.BranchControl) {
    is(BranchControl.equal) {
      result := io.OperandA === io.OperandB
    }
    is(BranchControl.NotEqual) {
      result := io.OperandA =/= io.OperandB
    }
    is(BranchControl.LessThan) {
      result := io.OperandA.asSInt < io.OperandB.asSInt
    }
    is(BranchControl.GreaterThanOrEqual) {
      result := io.OperandA.asSInt >= io.OperandB.asSInt
    }
    is(BranchControl.LessThanUnsigned) {
      result := io.OperandA < io.OperandB
    }
    is(BranchControl.GreaterThanOrEqualUnsigned) {
      result := io.OperandA >= io.OperandB
    }
  }
  io.BranchTaken := result
}
