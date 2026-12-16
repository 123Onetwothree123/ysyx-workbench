package RISCV
import chisel3._
import chisel3.util._
class ALUIO extends Bundle {
  val ALUControl = Input(UInt(4.W))
  val OperandA = Input(UInt(32.W))
  val OperandB = Input(UInt(32.W))
  val Result = Output(UInt(32.W))
}
class ALU extends Module {
  val io = IO(new ALUIO)
  val shiftAmount = io.OperandB(4, 0)
  val result = WireDefault(0.U(32.W))
  switch(io.ALUControl) {
    is(ALUControl.add) {
      result := (io.OperandA + io.OperandB)(31, 0)
    }
    is(ALUControl.subtract) {
      result := (io.OperandA - io.OperandB)(31, 0)
    }
    is(ALUControl.ShiftLeftLogical) {
      result := (io.OperandA << shiftAmount)(31, 0)
    }
    is(ALUControl.SetLessThan) {
      result := Mux(
        io.OperandA.asSInt < io.OperandB.asSInt,
        1.U(32.W),
        0.U(32.W)
      )
    }
    is(ALUControl.SetLessThanUnsigned) {
      result := Mux(io.OperandA < io.OperandB, 1.U(32.W), 0.U(32.W))
    }
    is(ALUControl.ExclusiveOr) {
      result := io.OperandA ^ io.OperandB
    }
    is(ALUControl.ShiftRightLogical) {
      result := (io.OperandA >> shiftAmount)(31, 0)
    }
    is(ALUControl.ShiftRightArithmetic) {
      result := (io.OperandA.asSInt >> shiftAmount)(31, 0).asUInt
    }
    is(ALUControl.or) {
      result := io.OperandA | io.OperandB
    }
    is(ALUControl.and) {
      result := io.OperandA & io.OperandB
    }
  }
  io.Result := result
}
