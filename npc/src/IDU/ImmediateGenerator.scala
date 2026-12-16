package RISCV
import chisel3._
import chisel3.util._
import opcode._
class ImmediateGenerator extends Module {
  val io = IO(new Bundle {
    val Instruction = Input(UInt(32.W))
    val Immediate = Output(UInt(32.W))
  })
  val instruction = io.Instruction
  val OpcodeField = instruction(6, 0)
  val immediate =
    Cat(Fill(20, instruction(31)), instruction(31, 20))
  val StoreImmediate =
    Cat(Fill(20, instruction(31)), instruction(31, 25), instruction(11, 7))
  val BranchImmediate =
    Cat(
      Fill(19, instruction(31)),
      instruction(31),
      instruction(7),
      instruction(30, 25),
      instruction(11, 8),
      0.U(1.W)
    )
  val UpperImmediate =
    Cat(instruction(31, 12), 0.U(12.W))
  val JumpImmediate =
    Cat(
      Fill(11, instruction(31)),
      instruction(31),
      instruction(19, 12),
      instruction(20),
      instruction(30, 21),
      0.U(1.W)
    )
  io.Immediate := 0.U(32.W)
  switch(OpcodeField) {
    is(OPCODE_Immediate, OPCODE_Immediate_LOAD, OPCODE_Immediate_jalr) {
      io.Immediate := immediate
    }
    is(OPCODE_Store) {
      io.Immediate := StoreImmediate
    }
    is(OPCODE_Branch) {
      io.Immediate := BranchImmediate
    }
    is(OPCODE_UpperImmediate_lui, OPCODE_UpperImmediate_auipc) {
      io.Immediate := UpperImmediate
    }
    is(OPCODE_Jump) {
      io.Immediate := JumpImmediate
    }
  }
}
