package RISCV
import chisel3._
import chisel3.util._
class mstatus extends Module {
  val io = IO(new Bundle {
    val WriteEnable = Input(Bool())
    val WriteData = Input(UInt(32.W))
    val TrapRequest = Input(Bool())
    val MretRequest = Input(Bool())
    val ReadData = Output(UInt(32.W))
  })
  val MieBit = 3
  val MpieBit = 7
  val MppShift = 11
  val WriteMask = 0x00001888.U(32.W)
  val TrapMask = 0x00001888.U(32.W)
  val Register = RegInit(0x00001800.U(32.W))
  val WriteValue = (io.WriteData & WriteMask) | (3.U(2.W) << MppShift)
  val TrapValue =
    (Register & ~TrapMask) |
      (Register(MieBit).asUInt << MpieBit) |
      (3.U(2.W) << MppShift)
  val MretValue =
    (Register & ~TrapMask) |
      (Register(MpieBit).asUInt << MieBit) |
      (1.U << MpieBit) |
      (3.U(2.W) << MppShift)
  when(io.TrapRequest) {
    Register := TrapValue
  }.elsewhen(io.MretRequest) {
    Register := MretValue
  }.elsewhen(io.WriteEnable) {
    Register := WriteValue
  }
  io.ReadData := Register
}
