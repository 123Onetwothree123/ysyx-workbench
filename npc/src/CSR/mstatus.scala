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
  val MIEBit = 3
  val MPIEBit = 7
  val MPPShift = 11
  val WriteMask = 0x00001888.U(32.W)
  val TrapMask = 0x00001888.U(32.W)
  val Register = RegInit(0x00001800.U(32.W))
  val WriteValue =
    (io.WriteData & WriteMask) | (3.U(2.W) << MPPShift) // 强制MPP=3
  val TrapValue =
    (Register & ~TrapMask) | // 清掉MIE MPIE MPP
      (Register(MIEBit).asUInt << MPIEBit) | // 把现在的MIE搬到MIPE上去
      (3.U(2.W) << MPPShift) // 跟之前一样也是强制MPP=3
  val MretValue =
    (Register & ~TrapMask) |
      (Register(MPIEBit).asUInt << MIEBit) |
      (1.U << MPIEBit) | //强制改成MPIE为1
      (3.U(2.W) << MPPShift)
  when(io.TrapRequest) {
    Register := TrapValue
  }.elsewhen(io.MretRequest) {
    Register := MretValue
  }.elsewhen(io.WriteEnable) {
    Register := WriteValue
  }
  io.ReadData := Register
}
