package RISCV
import chisel3._
import AXIParameters._
class AXIWriteData extends Bundle {
  val data = UInt(DataWidth.W)
  val strobe = UInt(StrobeWidth.W)
  val last = Bool()
}
