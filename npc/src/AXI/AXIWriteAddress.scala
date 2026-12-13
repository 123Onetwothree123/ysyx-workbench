package RISCV
import chisel3._
import AXIParameters._
class AXIWriteAddress extends Bundle {
  val address = UInt(AddressWidth.W)
  val length = UInt(LengthWidth.W)
  val size = UInt(SizeWidth.W)
  val burst = UInt(BurstWidth.W)
  val id = UInt(IdWidth.W)
  val lock = Bool()
  val cache = UInt(CacheWidth.W)
  val protection = UInt(ProtectionWidth.W)
  val qos = UInt(QosWidth.W)
}
