package RISCV
import chisel3._
import AXIParameters._
class AXIWriteResponse extends Bundle {
  val response = UInt(ResponseWidth.W)
  val id = UInt(IdWidth.W)
}
