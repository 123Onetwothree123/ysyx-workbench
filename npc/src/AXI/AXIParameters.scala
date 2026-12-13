package RISCV
import chisel3._
object AXIParameters {
  val AddressWidth = 32
  val DataWidth = 32
  val IdWidth = 4
  val StrobeWidth = DataWidth / 8
  val LengthWidth = 8
  val SizeWidth = 3
  val BurstWidth = 2
  val CacheWidth = 4
  val ProtectionWidth = 3
  val QosWidth = 4
  val ResponseWidth = 2
}
object AXIBurst {
  import AXIParameters._
  val fixed = 0.U(BurstWidth.W)
  val increment = 1.U(BurstWidth.W)
  val wrap = 2.U(BurstWidth.W)
}
object AXISize {
  import AXIParameters._
  val byte = 0.U(SizeWidth.W)
  val half = 1.U(SizeWidth.W)
  val word = 2.U(SizeWidth.W)
}
object AXIResponse {
  import AXIParameters._
  val okay = 0.U(ResponseWidth.W)
  val ExclusiveOkay = 1.U(ResponseWidth.W)
  val SlaveError = 2.U(ResponseWidth.W)
  val DecodeError = 3.U(ResponseWidth.W)
}
