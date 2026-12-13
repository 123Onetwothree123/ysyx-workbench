package RISCV
import chisel3._
import AXIParameters._
class AXIReadResponse extends Bundle {
  val data = UInt(DataWidth.W)
  val response = UInt(ResponseWidth.W)
  val last = Bool()
  val id = UInt(IdWidth.W)
}
